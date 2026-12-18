#pragma once

#include <QObject>
#include <QPointer>

class QAction;
class QMenu;
class QScreen;
class QSystemTrayIcon;

namespace Spider {

class AppSettings;
class SpiderWindow;

class TrayController : public QObject {
    Q_OBJECT

public:
    TrayController(AppSettings &settings, SpiderWindow &window, QObject *parent = nullptr);
    ~TrayController() override;

    void show();
    void showContextMenuAt(const QPoint &globalPos);

private Q_SLOTS:
    void onToggleLaunchAtLogin(bool checked);
    void rebuildDisplaysMenu();

private:
    void buildMenu();

    AppSettings &m_settings;
    SpiderWindow &m_window;
    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_menu = nullptr;
    QMenu *m_displaysMenu = nullptr;
    QAction *m_autostartAction = nullptr;
};

} // namespace Spider
