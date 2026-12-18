#include "tray_controller.h"
#include "spider_renderer.h"
#include "spider_window.h"

#include <QAction>
#include <QActionGroup>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QMenu>
#include <QScreen>
#include <QSignalBlocker>
#include <QSystemTrayIcon>

namespace Spider {

TrayController::TrayController(AppSettings &settings, SpiderWindow &window, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_window(window) {
    m_menu = new QMenu();
    buildMenu();

    m_trayIcon = new QSystemTrayIcon(SpiderRenderer::renderTrayIcon(64), this);
    m_trayIcon->setToolTip(QStringLiteral("Desktop Spider — right-click for modes"));
    m_trayIcon->setContextMenu(m_menu);

    connect(&m_window, &SpiderWindow::contextMenuRequested, this, &TrayController::showContextMenuAt);
    connect(&m_window, &SpiderWindow::screensChanged, this, &TrayController::rebuildDisplaysMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) {
            m_window.resetPosition();
        }
    });
}

TrayController::~TrayController() {
    delete m_menu;
    m_menu = nullptr;
}

void TrayController::buildMenu() {
    m_menu->clear();

    QAction *resetAction = m_menu->addAction(QStringLiteral("Reset Position"));
    connect(resetAction, &QAction::triggered, &m_window, &SpiderWindow::resetPosition);

    m_modeMenu = m_menu->addMenu(QStringLiteral("Mode"));
    m_modeGroup = new QActionGroup(m_modeMenu);
    m_modeGroup->setExclusive(true);

    m_stillAction = m_modeMenu->addAction(QStringLiteral("Still"));
    m_stillAction->setCheckable(true);
    m_modeGroup->addAction(m_stillAction);
    connect(m_stillAction, &QAction::triggered, this, [this]() {
        onModeSelected(SpiderMode::Still);
    });

    m_crawlAction = m_modeMenu->addAction(QStringLiteral("Lazy Crawl"));
    m_crawlAction->setCheckable(true);
    m_modeGroup->addAction(m_crawlAction);
    connect(m_crawlAction, &QAction::triggered, this, [this]() {
        onModeSelected(SpiderMode::Crawl);
    });

    m_followAction = m_modeMenu->addAction(QStringLiteral("Follow Cursor"));
    m_followAction->setCheckable(true);
    m_modeGroup->addAction(m_followAction);
    connect(m_followAction, &QAction::triggered, this, [this]() {
        onModeSelected(SpiderMode::FollowCursor);
    });

    syncModeActions();

    m_displaysMenu = m_menu->addMenu(QStringLiteral("Move to Display"));
    rebuildDisplaysMenu();

    m_autostartAction = m_menu->addAction(QStringLiteral("Launch at Login"));
    m_autostartAction->setCheckable(true);
    m_autostartAction->setChecked(m_settings.launchAtLogin());
    connect(m_autostartAction, &QAction::toggled, this, &TrayController::onToggleLaunchAtLogin);

    m_menu->addSeparator();

    QAction *quitAction = m_menu->addAction(QStringLiteral("Quit"));
    connect(quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);
}

void TrayController::syncModeActions() {
    const SpiderMode mode = m_settings.mode();
    if (m_stillAction) {
        const QSignalBlocker b(m_stillAction);
        m_stillAction->setChecked(mode == SpiderMode::Still);
    }
    if (m_crawlAction) {
        const QSignalBlocker b(m_crawlAction);
        m_crawlAction->setChecked(mode == SpiderMode::Crawl);
    }
    if (m_followAction) {
        const QSignalBlocker b(m_followAction);
        m_followAction->setChecked(mode == SpiderMode::FollowCursor);
    }
}

void TrayController::rebuildDisplaysMenu() {
    if (!m_displaysMenu) {
        return;
    }
    m_displaysMenu->clear();

    const auto screens = QGuiApplication::screens();
    const bool hasMultiple = screens.size() > 1;
    m_displaysMenu->menuAction()->setVisible(hasMultiple);

    if (!hasMultiple) {
        return;
    }

    QScreen *current = m_window.targetScreen();
    for (QScreen *screen : screens) {
        const QString label = QStringLiteral("%1 (%2×%3)")
            .arg(screen->name())
            .arg(screen->geometry().width())
            .arg(screen->geometry().height());
        QAction *action = m_displaysMenu->addAction(label);
        action->setCheckable(true);
        action->setChecked(screen == current);
        connect(action, &QAction::triggered, this, [this, screen]() {
            m_window.moveToScreen(screen);
        });
    }
}

void TrayController::onModeSelected(SpiderMode mode) {
    m_settings.setMode(mode);
    m_settings.save();
    syncModeActions();
    Q_EMIT modeChanged(mode);
}

void TrayController::onToggleLaunchAtLogin(bool checked) {
    const QString exePath = QCoreApplication::applicationFilePath();
    if (!m_settings.setLaunchAtLogin(checked, exePath)) {
        const QSignalBlocker blocker(m_autostartAction);
        m_autostartAction->setChecked(m_settings.launchAtLogin());
    }
}

void TrayController::show() {
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_trayIcon->show();
    }
}

void TrayController::showContextMenuAt(const QPoint &globalPos) {
    syncModeActions();
    if (m_autostartAction) {
        const QSignalBlocker blocker(m_autostartAction);
        m_autostartAction->setChecked(m_settings.launchAtLogin());
    }
    rebuildDisplaysMenu();
    m_menu->popup(globalPos);
}

} // namespace Spider
