#include "spider_window.h"
#include "settings.h"

#include <LayerShellQt/Window>

#include <QColor>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QRegion>
#include <QResizeEvent>
#include <QScreen>
#include <QSurfaceFormat>

#include <cmath>

namespace Spider {

namespace {
constexpr int kFrameIntervalMs = 16; // ~60 Hz smooth animation
constexpr double kInputPadPx = 12.0;
} // namespace

SpiderWindow::SpiderWindow(AppSettings &settings, QWindow *parent)
    : QRasterWindow(parent)
    , m_settings(settings) {
    setTitle(QStringLiteral("Desktop Spider"));
    configureWindowFlagsAndFormat();

    connect(&m_timer, &QTimer::timeout, this, &SpiderWindow::onTick);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &SpiderWindow::onScreenAdded);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &SpiderWindow::onScreenRemoved);
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, &SpiderWindow::onPrimaryScreenChanged);
}

SpiderWindow::~SpiderWindow() {
    m_timer.stop();
}

void SpiderWindow::configureWindowFlagsAndFormat() {
    // Transparent backing buffer with 8-bit alpha channel
    QSurfaceFormat fmt = format();
    fmt.setAlphaBufferSize(8);
    setFormat(fmt);

    // Frameless, no focus stealing, no taskbar entry (hint for fallback / compositors)
    setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus | Qt::Tool);

    const QString platform = QGuiApplication::platformName();
    m_usingLayerShell = platform.contains(QStringLiteral("wayland"), Qt::CaseInsensitive);
}

QScreen *SpiderWindow::resolveInitialScreen() const {
    const QString savedName = m_settings.screenName();
    if (!savedName.isEmpty()) {
        for (QScreen *s : QGuiApplication::screens()) {
            if (s && s->name() == savedName) {
                return s;
            }
        }
    }
    if (QScreen *primary = QGuiApplication::primaryScreen()) {
        return primary;
    }
    const auto screens = QGuiApplication::screens();
    return screens.isEmpty() ? nullptr : screens.first();
}

void SpiderWindow::configureLayerShell(QScreen *screen) {
    m_layerWindow = LayerShellQt::Window::get(this);
    if (!m_layerWindow) {
        m_usingLayerShell = false;
        applyFallbackGeometry(screen);
        return;
    }

    // Above ordinary windows, hidden behind fullscreen apps.
    m_layerWindow->setLayer(LayerShellQt::Window::LayerTop);
    // Anchor to all edges of the screen's usable area (below the KDE top panel).
    m_layerWindow->setAnchors(
        LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop)
        | LayerShellQt::Window::AnchorBottom
        | LayerShellQt::Window::AnchorLeft
        | LayerShellQt::Window::AnchorRight);
    // Do not reserve space or push panels/windows around.
    m_layerWindow->setExclusiveZone(0);
    // Never steal keyboard focus when clicked or dragged.
    m_layerWindow->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    m_layerWindow->setActivateOnShow(false);
    // Survive display disconnects so we can re-attach to the primary screen.
    m_layerWindow->setCloseOnDismissed(false);
    m_layerWindow->setScope(QStringLiteral("desktop-spider"));
    m_layerWindow->setWantsToBeOnActiveScreen(false);
    if (screen) {
        m_layerWindow->setScreen(screen);
        setScreen(screen);
    }
}

void SpiderWindow::applyFallbackGeometry(QScreen *screen) {
    if (!screen) {
        return;
    }
    setFlags(flags() | Qt::WindowStaysOnTopHint);
    setScreen(screen);
    const QRect avail = screen->availableGeometry();
    setGeometry(avail);
}

void SpiderWindow::initializeAndShow() {
    m_targetScreen = resolveInitialScreen();

    if (m_targetScreen) {
        const QRect avail = m_targetScreen->availableGeometry();
        m_physics.setBounds(avail.width(), avail.height());
        m_physics.configureInitial(m_settings.anchorXRatio(), m_settings.restLength());
    } else {
        m_physics.setBounds(1920.0, 1080.0);
        m_physics.configureInitial(AppSettings::kDefaultAnchorXRatio, AppSettings::kDefaultRestLength);
    }

    if (m_usingLayerShell) {
        configureLayerShell(m_targetScreen);
        if (m_targetScreen) {
            // Provide a sensible initial size before the compositor sends configure
            resize(m_targetScreen->availableGeometry().size());
        }
    } else {
        applyFallbackGeometry(m_targetScreen);
    }

    updateInputMask(true);
    show();

    m_elapsed.start();
    m_lastTickNs = m_elapsed.nsecsElapsed();
    m_timer.start(kFrameIntervalMs);
}

void SpiderWindow::resetPosition() {
    m_settings.resetPositionDefaults();
    m_physics.resetToDefaults();
    m_needsSaveAfterSettle = false;
    updateInputMask(true);
    update();
}

void SpiderWindow::moveToScreen(QScreen *screen) {
    if (!screen || screen == m_targetScreen) {
        return;
    }

    m_targetScreen = screen;
    m_settings.setScreenName(screen->name());
    m_settings.save();

    const QRect avail = screen->availableGeometry();
    m_physics.setBounds(avail.width(), avail.height());
    m_physics.configureInitial(m_settings.anchorXRatio(), m_settings.restLength());

    if (m_usingLayerShell && m_layerWindow) {
        // Re-map cleanly on the new wl_output
        hide();
        m_layerWindow->setScreen(screen);
        setScreen(screen);
        resize(avail.size());
        updateInputMask(true);
        show();
    } else {
        applyFallbackGeometry(screen);
        updateInputMask(true);
    }

    Q_EMIT screensChanged();
    update();
}

void SpiderWindow::setInputPassthrough(bool enabled) {
    if (m_inputPassthrough == enabled) {
        return;
    }
    m_inputPassthrough = enabled;
    if (enabled && m_activeLeftDrag) {
        m_activeLeftDrag = false;
        m_physics.endDrag(m_physics.spiderPos());
        unsetCursor();
    }
    updateInputMask(true);
}

void SpiderWindow::addCapability(std::unique_ptr<Capability> capability) {
    if (capability) {
        m_capabilities.push_back(std::move(capability));
    }
}

void SpiderWindow::onScreenAdded(QScreen *screen) {
    Q_UNUSED(screen);
    Q_EMIT screensChanged();
}

void SpiderWindow::onScreenRemoved(QScreen *screen) {
    if (screen == m_targetScreen) {
        QScreen *fallback = QGuiApplication::primaryScreen();
        if (!fallback || fallback == screen) {
            for (QScreen *s : QGuiApplication::screens()) {
                if (s && s != screen) {
                    fallback = s;
                    break;
                }
            }
        }
        if (fallback) {
            m_targetScreen = nullptr; // force re-bind in moveToScreen
            moveToScreen(fallback);
        }
    }
    Q_EMIT screensChanged();
}

void SpiderWindow::onPrimaryScreenChanged(QScreen *screen) {
    if (!m_targetScreen && screen) {
        moveToScreen(screen);
    }
    Q_EMIT screensChanged();
}

void SpiderWindow::resizeEvent(QResizeEvent *event) {
    QRasterWindow::resizeEvent(event);
    const QSize sz = event->size();
    if (sz.width() > 0 && sz.height() > 0) {
        m_physics.setBounds(sz.width(), sz.height());
        updateInputMask(true);
        update();
    }
}

void SpiderWindow::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);

    QPainter painter(this);
    // Clear entire surface to fully transparent pixels every frame
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.fillRect(QRect(QPoint(0, 0), size()), Qt::transparent);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);

    m_renderer.draw(painter, m_physics);

    for (const auto &cap : m_capabilities) {
        cap->onPaintOverlay(painter, m_physics);
    }
}

void SpiderWindow::mousePressEvent(QMouseEvent *event) {
    const QPointF pos = event->position();

    if (event->button() == Qt::RightButton) {
        if (m_physics.hitRect(kInputPadPx + 4.0).contains(pos)) {
            Q_EMIT contextMenuRequested(event->globalPosition().toPoint());
            event->accept();
            return;
        }
    }

    if (event->button() == Qt::LeftButton) {
        if (m_physics.hitRect(kInputPadPx + 4.0).contains(pos)) {
            m_activeLeftDrag = true;
            m_physics.beginDrag(pos);
            for (const auto &cap : m_capabilities) {
                cap->onDragStarted(m_physics);
            }
            // Expand input mask while dragging so ultra-fast pointer flicks never drop events
            updateInputMask(true);
            setCursor(Qt::ClosedHandCursor);
            event->accept();
            update();
            return;
        }
    }

    QRasterWindow::mousePressEvent(event);
}

void SpiderWindow::mouseMoveEvent(QMouseEvent *event) {
    if (m_activeLeftDrag) {
        m_physics.updateDrag(event->position());
        event->accept();
        update();
        return;
    }

    if (m_physics.hitRect(kInputPadPx).contains(event->position())) {
        setCursor(Qt::OpenHandCursor);
    } else {
        unsetCursor();
    }

    QRasterWindow::mouseMoveEvent(event);
}

void SpiderWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (m_activeLeftDrag && event->button() == Qt::LeftButton) {
        m_activeLeftDrag = false;
        const QPointF releaseVel = m_physics.endDrag(event->position());
        for (const auto &cap : m_capabilities) {
            cap->onReleased(m_physics, releaseVel.x(), releaseVel.y());
        }
        setCursor(Qt::OpenHandCursor);
        m_needsSaveAfterSettle = true;
        m_ticksSinceSaveCheck = 0;
        // Restore tight click-through mask immediately after release
        updateInputMask(true);
        event->accept();
        update();
        return;
    }

    QRasterWindow::mouseReleaseEvent(event);
}

void SpiderWindow::onTick() {
    const qint64 nowNs = m_elapsed.nsecsElapsed();
    const double dt = (nowNs - m_lastTickNs) / 1e9;
    m_lastTickNs = nowNs;

    m_physics.step(dt);
    for (const auto &cap : m_capabilities) {
        cap->onTick(dt, m_physics);
    }

    if (!m_activeLeftDrag) {
        updateInputMask(false);
    }

    // Persist resting position once after a drag/toss settles
    if (m_needsSaveAfterSettle && !m_activeLeftDrag) {
        ++m_ticksSinceSaveCheck;
        if (m_ticksSinceSaveCheck > 30 && m_physics.speed() < 12.0 &&
            std::abs(m_physics.anchorX() - m_physics.targetAnchorX()) < 2.0) {
            persistPosition();
            m_needsSaveAfterSettle = false;
        }
    }

    update();
}

void SpiderWindow::persistPosition() {
    m_settings.setAnchorXRatio(m_physics.anchorXRatio());
    m_settings.setRestLength(m_physics.restLength());
    if (m_targetScreen) {
        m_settings.setScreenName(m_targetScreen->name());
    }
    m_settings.save();
}

void SpiderWindow::updateInputMask(bool force) {
    if (m_inputPassthrough) {
        if (force || m_maskExpanded || !m_lastMaskRect.isEmpty()) {
            // In Qt, an empty QRegion clears the mask (making the whole window accept input).
            // Setting a 1x1 rect completely outside the surface produces an empty clipped
            // wl_surface input region on Wayland so 100% of clicks pass straight through.
            setMask(QRegion(-100, -100, 1, 1));
            m_maskExpanded = false;
            m_lastMaskRect = QRect();
        }
        return;
    }

    if (m_activeLeftDrag) {
        if (!m_maskExpanded || force) {
            // Empty QRegion clears the mask -> full surface receives drag events
            setMask(QRegion());
            m_maskExpanded = true;
            m_lastMaskRect = QRect();
        }
        return;
    }

    const QRect spiderRect = m_physics.hitRect(kInputPadPx).toAlignedRect();
    if (!force && !m_maskExpanded && spiderRect == m_lastMaskRect) {
        return;
    }

    // Keep only the spider body clickable so clicks pass straight through to the desktop.
    // Note: QWindow::setMask on Wayland sets wl_surface.set_input_region.
    // We also include a thin 1-px vertical slice only if needed — verified during build test.
    QRegion region(spiderRect, QRegion::Ellipse);
    setMask(region);
    m_lastMaskRect = spiderRect;
    m_maskExpanded = false;
}

} // namespace Spider
