#pragma once

#include "settings.h"

#include <QObject>
#include <QPointer>

class QAction;
class QActionGroup;
class QMenu;
class QScreen;
class QSystemTrayIcon;

namespace Spider {

class SpiderWindow;

class TrayController : public QObject {
    Q_OBJECT

public:
    TrayController(AppSettings &settings, SpiderWindow &window, QObject *parent = nullptr);
    ~TrayController() override;

    void show();
    void showContextMenuAt(const QPoint &globalPos);

Q_SIGNALS:
    void modeChanged(Spider::SpiderMode mode);

private Q_SLOTS:
    void onModeSelected(Spider::SpiderMode mode);
    void onToggleLaunchAtLogin(bool checked);
    void rebuildDisplaysMenu();

private:
    void buildMenu();
    void syncModeActions();

    AppSettings &m_settings;
    SpiderWindow &m_window;
    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_menu = nullptr;
    QMenu *m_modeMenu = nullptr;
    QActionGroup *m_modeGroup = nullptr;
    QAction *m_stillAction = nullptr;
    QAction *m_crawlAction = nullptr;
    QAction *m_followAction = nullptr;
    QMenu *m_displaysMenu = nullptr;
    QAction *m_autostartAction = nullptr;
};

} // namespace Spider
