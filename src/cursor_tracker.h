#pragma once

#include <QObject>
#include <QPointF>
#include <QString>

namespace Miku {

// Tracks the global pointer position on KDE Plasma Wayland by loading a tiny,
// temporary KWin script over D-Bus (org.kde.kwin.Scripting) ONLY while Follow
// Cursor mode is enabled. Cleanly unloads the script and deletes the temporary
// file on stop() or destruction.
//
// Falls back gracefully without crashing if KWin scripting is unavailable.
class CursorTracker : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.local.DesktopMiku.Cursor")

  public:
    explicit CursorTracker(QObject *parent = nullptr);
    ~CursorTracker() override;

    bool start();
    void stop();
    bool isRunning() const { return m_running; }

  public Q_SLOTS:
    Q_SCRIPTABLE void updateCursor(const QString &coords);

  Q_SIGNALS:
    void cursorMoved(const QPointF &globalPos);

  private:
    bool registerDBusEndpoint();
    void unregisterDBusEndpoint();
    bool writeScriptFile();
    void removeScriptFile();
    void unloadKWinScript();

    bool m_running = false;
    bool m_dbusRegistered = false;
    QString m_scriptPath;
    QString m_pluginName;
};

} // namespace Miku
