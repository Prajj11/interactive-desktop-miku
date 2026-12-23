#include "art.h"
#include "cursor_tracker.h"
#include "settings.h"
#include <LayerShellQt/Window>
#include <QElapsedTimer>
#include <QLockFile>
#include <QFileInfo>
#include <QMenu>
#include <QMouseEvent>
#include <QRasterWindow>
#include <QStandardPaths>
#include <QSystemTrayIcon>
#include <QTimer>

#include <QApplication>
#include <QCommandLineParser>
#include <QScreen>
#include <QSocketNotifier>

#include <csignal>
#include <memory>
#include <sys/socket.h>
#include <unistd.h>

namespace {
int g_signalFd[2] = {-1, -1};

void handleUnixSignal(int signal) {
    const char byte = signal == SIGUSR1 ? 2 : 1;
    if (g_signalFd[0] >= 0) {
        [[maybe_unused]] const ssize_t n = ::write(g_signalFd[0], &byte, sizeof(byte));
    }
}

bool installUnixSignalHandlers() {
    if (::socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0, g_signalFd) != 0) {
        return false;
    }
    struct sigaction sa{};
    sa.sa_handler = handleUnixSignal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    ::sigaction(SIGINT, &sa, nullptr);
    ::sigaction(SIGUSR1, &sa, nullptr);
    ::sigaction(SIGTERM, &sa, nullptr);
    return true;
}
} // namespace

using Layer = LayerShellQt::Window;
class Sprite : public QRasterWindow {
    Layer *layer = nullptr;
    QImage frame;
    QPointF press, last, velocity;
    QElapsedTimer clock;
    bool down = false, moved = false;
    QTimer hold;

  public:
    std::function<void(QPointF)> drag, release;
    std::function<void()> click, dbl;
    std::function<void(double)> hover;
    QMenu *menu = nullptr;
    Sprite() {
        hold.setSingleShot(true);
        connect(&hold, &QTimer::timeout, this, [this] {
            if (down && !moved) {
                moved = true;
                drag({});
            }
        });
        QSurfaceFormat f = format();
        f.setAlphaBufferSize(8);
        setFormat(f);
        setFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    }
    void setup(QScreen *s, int side) {
        if (screen() != s) {
            hide();
            destroy();
            setScreen(s);
        }
        resize(side, side);
        layer = Layer::get(this);
        // KWin keeps dock surfaces visible while Peek at Desktop hides normal windows.
        layer->setScope("dock");
        layer->setScreen(s);
        layer->setLayer(Layer::LayerOverlay);
        layer->setAnchors(Layer::Anchors(Layer::AnchorBottom) | Layer::AnchorLeft);
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(Layer::KeyboardInteractivityNone);
        layer->setActivateOnShow(false);
        layer->setCloseOnDismissed(false);
        layer->setDesiredSize(size());
    }
    void render(QPointF pos, Art &art, const Motion &m, bool ball = false) {
        QMargins margins(qRound(pos.x()), 0, 0, qRound(pos.y()));
        if (layer->margins() != margins)
            layer->setMargins(margins);
        double scale = devicePixelRatio();
        if (frame.size() != size() * scale)
            frame = QImage(size() * scale, QImage::Format_ARGB32_Premultiplied);
        frame.setDevicePixelRatio(scale);
        frame.fill(Qt::transparent);
        QPainter p(&frame);
        if (ball) {
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(QColor("#301c50"), 2));
            p.setBrush(QColor("#ff807e"));
            p.drawEllipse(1, 1, 22, 22);
            p.setBrush(Qt::white);
            p.setPen(Qt::NoPen);
            p.drawEllipse(6, 5, 7, 5);
        } else {
            p.scale(width() / 120., height() / 120.);
            art.draw(p, m);
        }
        p.end();
        // Build the Wayland input region from visible pixels, including custom PNGs.
        QVector<QRect> runs;
        runs.reserve(height() * 2);
        for (int y = 0; y < height(); ++y) {
            auto row = reinterpret_cast<const QRgb *>(frame.constScanLine(int(y * scale)));
            int start = -1;
            for (int x = 0; x <= width(); ++x) {
                bool solid = x < width() && qAlpha(row[int(x * scale)]) > 30;
                if (solid && start < 0)
                    start = x;
                if (!solid && start >= 0) {
                    runs.emplaceBack(start, y, x - start, 1);
                    start = -1;
                }
            }
        }
        QRegion region;
        if (!runs.isEmpty())
            region.setRects(runs.constData(), runs.size());
        if (region.isEmpty())
            region = QRect(-2, -2, 1, 1);
        if (mask() != region)
            setMask(region);
        update();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.drawImage(0, 0, frame);
    }
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::RightButton) {
            menu->popup(e->globalPosition().toPoint());
            return;
        }
        if (e->button() != Qt::LeftButton)
            return;
        hold.start(300);
        down = true;
        moved = false;
        press = last = e->globalPosition();
        velocity = {};
        clock.start();
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton) {
            down = false;
            dbl();
        }
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (!down) {
            hover(e->position().x() / width());
            return;
        }
        auto now = e->globalPosition();
        if (!moved && (now - press).manhattanLength() < 4)
            return;
        moved = true;
        auto delta = now - last;
        delta.setY(-delta.y());
        velocity = velocity * .55 + delta * (450. / qMax<qint64>(5, clock.restart()));
        last = now;
        drag(delta);
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if (!down || e->button() != Qt::LeftButton)
            return;
        down = false;
        if (moved)
            release(clock.elapsed() > 90 ? QPointF() : velocity);
        else
            click();
    }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("desktop-miku");
    app.setOrganizationName("local");
    app.setApplicationDisplayName("Desktop Miku");
    app.setQuitOnLastWindowClosed(false);
    Art art;
    Motion m;
    QImage icon(120, 120, QImage::Format_ARGB32_Premultiplied);
    icon.fill(Qt::transparent);
    {
        QPainter p(&icon);
        art.draw(p, m);
    }
    if (app.arguments().contains("--preview"))
        return !icon.save("preview.png");
    if (!app.platformName().startsWith("wayland")) {
        qWarning("Select the Wayland Qt platform.");
        return 1;
    }
    QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) +
                   "/desktop-miku.lock");
    const bool toggle = app.arguments().contains("--toggle");
    if (!lock.tryLock(0)) {
        qint64 pid = 0;
        QString host, name;
        if (toggle && lock.getLockInfo(&pid, &host, &name) && pid > 1 &&
            QFileInfo(QString("/proc/%1/exe").arg(pid)).symLinkTarget() == app.applicationFilePath())
            return ::kill(pid, SIGUSR1) == 0 ? 0 : 1;
        qWarning("Desktop Miku already running");
        return 1;
    }
    app.setWindowIcon(QIcon(QPixmap::fromImage(icon)));
    Settings cfg;
    Sprite pet, ball;
    QMenu menu;
    QSystemTrayIcon tray(app.windowIcon());
    tray.setContextMenu(&menu);
    tray.setToolTip("Desktop Miku");
    pet.menu = ball.menu = &menu;
    Miku::CursorTracker tracker;
    QTimer timer;
    QElapsedTimer elapsed, clicks;
    int streak = 0;
    QPointF limit, ballLimit;
    auto bounds = [&] {
        auto sz = pet.screen()->availableGeometry().size();
        limit = {double(qMax(0, sz.width() - cfg.size)), double(qMax(0, sz.height() - cfg.size))};
        ballLimit = limit + QPointF(cfg.size - 24, cfg.size - 24);
        m.pet.bound(limit);
        m.ball.bound(ballLimit);
    };
    auto resetPosition = [&] {
        m.pet = {QPointF(limit.x() * .73, 0), {}};
        m.ball = {QPointF(limit.x() * .35, 90), {}};
    };
    QList<QAction *> actions;
    bool hidden = false;
    auto apply = [&] {
        auto s = app.primaryScreen();
        for (auto screen : app.screens())
            if (screen->name() == cfg.display)
                s = screen;
        if (!s)
            return;
        cfg.display = s->name();
        pet.setup(s, cfg.size);
        ball.setup(s, 24);
        bounds();
        m.mode = cfg.mode;
        m.rate = cfg.speed * .01;
        m.frequency = cfg.frequency * .01;
        m.tracking = false;
        m.quiet = 0;
        m.act(Idle);
        if (cfg.mode == Follow && !hidden) {
            if (!tracker.start()) {
                tray.showMessage("Desktop Miku", "KWin cursor tracking unavailable.");
            }
        } else
            tracker.stop();
        for (int i = 0; i < actions.size(); ++i)
            actions[i]->setChecked(i == cfg.mode);
        if (hidden) {
            pet.hide();
            ball.hide();
            timer.stop();
            cfg.save();
            return;
        }
        pet.render(m.pet.p, art, m);
        pet.show();
        if (cfg.mode == Play) {
            ball.render(m.ball.p, art, m, true);
            ball.show();
        } else
            ball.hide();
        cfg.save();
    };
    QObject::connect(&tracker, &Miku::CursorTracker::cursorMoved, &app, [&](QPointF point) {
        if (pet.screen()) {
            m.tracking = true;
            m.target = point - pet.screen()->availableGeometry().topLeft();
        }
    });
    auto toggleMiku = [&] {
        hidden = !hidden;
        apply();
        if (!hidden) {
            elapsed.restart();
            timer.start(25);
        }
    };
    if (installUnixSignalHandlers()) {
        auto notifier = new QSocketNotifier(g_signalFd[1], QSocketNotifier::Read, &app);
        QObject::connect(notifier, &QSocketNotifier::activated, &app, [&](int fd) {
            char command;
            while (::read(fd, &command, 1) == 1) {
                if (command == 2) toggleMiku();
                else app.quit();
            }
        });
    }
    auto shortcutHint = menu.addAction("Show / hide: Meta + Shift + M");
    shortcutHint->setEnabled(false);
    auto submenu = menu.addMenu("Mode");
    for (int i = 0; i < modes.size(); ++i) {
        auto a = submenu->addAction(modes[i], [&, i] {
            cfg.mode = Mode(i);
            apply();
        });
        a->setCheckable(true);
        actions << a;
    }
    menu.addAction("Settings…", [&] {
        if (cfg.edit())
            apply();
    });
    menu.addAction("Reset position", resetPosition);
    menu.addAction("Reset preferences", [&] {
        cfg.reset();
        apply();
        resetPosition();
    });
    menu.addSeparator();
    menu.addAction("Quit", &app, &QApplication::quit);
    tray.show();
    auto wake = [&] {
        if (cfg.mode == Sleep) {
            cfg.mode = Roam;
            apply();
        }
        m.wake();
    };
    pet.hover = [&](double x) {
        if (cfg.mode != Sleep) {
            m.look = x * 2 - 1;
            m.wake();
            if (m.pose == Idle || m.pose == Curious)
                m.act(Curious, .7);
        }
    };
    pet.click = [&] {
        wake();
        streak = clicks.isValid() && clicks.elapsed() < 850 ? streak + 1 : 1;
        clicks.restart();
        m.act(streak > 3 ? Annoyed : Happy, 1.1);
        if (cfg.sound)
            app.beep();
    };
    pet.dbl = [&] {
        wake();
        m.variant = Motion::random(3);
        m.act(Groove, 3.6);
    };
    pet.drag = [&](QPointF d) {
        wake();
        m.dragging = true;
        m.pet.v = {};
        m.pet.p += d;
        m.pet.bound(limit);
        m.act(Grab);
    };
    pet.release = [&](QPointF v) {
        m.dragging = false;
        m.pet.v = v * (cfg.sensitivity * .01);
        if (m.pet.v.manhattanLength() > 1800)
            m.pet.v *= 1800 / m.pet.v.manhattanLength();
        m.act(Land, .2);
    };
    ball.hover = [](double) {};
    ball.click = ball.dbl = [&] { m.ball.v = {double(Motion::random(2) ? 450 : -450), 580}; };
    ball.drag = [&](QPointF d) {
        m.holdingBall = true;
        m.ball.p += d;
        m.ball.bound(ballLimit);
    };
    ball.release = [&](QPointF v) {
        m.holdingBall = false;
        m.ball.v = v * (cfg.sensitivity * .01);
    };
    QObject::connect(&app, &QGuiApplication::screenRemoved, &app,
                     [&] { QTimer::singleShot(0, &app, apply); });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [&] {
        timer.stop();
        tracker.stop();
        cfg.data.setValue("position", m.pet.p);
        cfg.save();
    });
    pet.setScreen(app.primaryScreen());
    bounds();
    resetPosition();
    if (cfg.data.contains("position"))
        m.pet.p = cfg.data.value("position").toPointF();
    apply();
    elapsed.start();
    QObject::connect(&timer, &QTimer::timeout, &app, [&] {
        if (!pet.screen())
            return;
        bounds();
        double dt = qMin(.25, elapsed.restart() * .001);
        while (dt > 0) {
            double h = qMin(dt, .016);
            m.tick(h, limit, ballLimit, cfg.size);
            dt -= h;
        }
        pet.render(m.pet.p, art, m);
        if (cfg.mode == Play)
            ball.render(m.ball.p, art, m, true);
        bool resting = m.pose == Idle || m.pose == Sit || m.pose == Curious;
        int interval = m.pose == Nap ? 250 : (resting && cfg.mode != Play ? 100 : 33);
        if (timer.interval() != interval)
            timer.setInterval(interval);
    });
    timer.start(25);
    return app.exec();
}
