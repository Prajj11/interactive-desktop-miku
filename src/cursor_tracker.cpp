#include "cursor_tracker.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTextStream>

namespace Miku {

namespace {
constexpr const char *kDBusService = "org.local.DesktopMiku";
constexpr const char *kDBusPath = "/Cursor";
constexpr const char *kKWinService = "org.kde.KWin";
constexpr const char *kKWinScriptingPath = "/Scripting";
constexpr const char *kKWinScriptingIface = "org.kde.kwin.Scripting";
} // namespace

CursorTracker::CursorTracker(QObject *parent)
    : QObject(parent), m_pluginName(QStringLiteral("desktop_miku_cursor")) {}

CursorTracker::~CursorTracker() { stop(); }

bool CursorTracker::registerDBusEndpoint() {
    if (m_dbusRegistered) {
        return true;
    }

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        return false;
    }

    if (!bus.registerService(QString::fromLatin1(kDBusService)))
        return false;
    const bool ok =
        bus.registerObject(QString::fromLatin1(kDBusPath), this, QDBusConnection::ExportScriptableSlots);
    if (!ok)
        bus.unregisterService(QString::fromLatin1(kDBusService));
    m_dbusRegistered = ok;
    return ok;
}

void CursorTracker::unregisterDBusEndpoint() {
    if (!m_dbusRegistered) {
        return;
    }
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.unregisterObject(QString::fromLatin1(kDBusPath));
    bus.unregisterService(QString::fromLatin1(kDBusService));
    m_dbusRegistered = false;
}

bool CursorTracker::writeScriptFile() {
    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty()) {
        runtimeDir = QDir::tempPath();
    }
    QDir().mkpath(runtimeDir);
    m_scriptPath = QDir(runtimeDir).filePath(QStringLiteral("desktop-miku-cursor.js"));

    QFile file(m_scriptPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        m_scriptPath.clear();
        return false;
    }

    QTextStream out(&file);
    out << "var lastSent = 0;\n"
        << "function sendCursor() {\n"
        << "    var now = Date.now();\n"
        << "    if (now - lastSent < 16) return;\n"
        << "    lastSent = now;\n"
        << "    var p = workspace.cursorPos;\n"
        << "    callDBus(\"org.local.DesktopMiku\", \"/Cursor\", \"org.local.DesktopMiku.Cursor\", "
           "\"updateCursor\", p.x + \",\" + p.y);\n"
        << "}\n"
        << "workspace.cursorPosChanged.connect(sendCursor);\n"
        << "sendCursor();\n";
    out.flush();
    file.close();
    return true;
}

void CursorTracker::removeScriptFile() {
    if (!m_scriptPath.isEmpty()) {
        QFile::remove(m_scriptPath);
        m_scriptPath.clear();
    }
}

void CursorTracker::unloadKWinScript() {
    QDBusInterface scripting(QString::fromLatin1(kKWinService), QString::fromLatin1(kKWinScriptingPath),
                             QString::fromLatin1(kKWinScriptingIface), QDBusConnection::sessionBus());
    if (scripting.isValid()) {
        scripting.call(QStringLiteral("unloadScript"), m_pluginName);
    }
}

bool CursorTracker::start() {
    if (m_running) {
        return true;
    }

    if (!registerDBusEndpoint()) {
        return false;
    }

    if (!writeScriptFile()) {
        unregisterDBusEndpoint();
        return false;
    }

    QDBusInterface scripting(QString::fromLatin1(kKWinService), QString::fromLatin1(kKWinScriptingPath),
                             QString::fromLatin1(kKWinScriptingIface), QDBusConnection::sessionBus());

    if (!scripting.isValid()) {
        removeScriptFile();
        unregisterDBusEndpoint();
        return false;
    }

    // Remove any stale script instance before loading fresh
    scripting.call(QStringLiteral("unloadScript"), m_pluginName);

    QDBusReply<int> loadReply = scripting.call(QStringLiteral("loadScript"), m_scriptPath, m_pluginName);
    if (!loadReply.isValid() || loadReply.value() < 0) {
        removeScriptFile();
        unregisterDBusEndpoint();
        return false;
    }

    scripting.call(QStringLiteral("start"));
    m_running = true;
    return true;
}

void CursorTracker::stop() {
    if (!m_running && !m_dbusRegistered && m_scriptPath.isEmpty()) {
        return;
    }
    unloadKWinScript();
    removeScriptFile();
    unregisterDBusEndpoint();
    m_running = false;
}

void CursorTracker::updateCursor(const QString &coords) {
    const int comma = coords.indexOf(QLatin1Char(','));
    if (comma <= 0) {
        return;
    }
    bool okX = false;
    bool okY = false;
    const double x = coords.left(comma).toDouble(&okX);
    const double y = coords.mid(comma + 1).toDouble(&okY);
    if (okX && okY) {
        Q_EMIT cursorMoved(QPointF(x, y));
    }
}

} // namespace Miku
