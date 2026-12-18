#include "settings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

#include <algorithm>

namespace Spider {

namespace {
constexpr const char *kOrgFolder = "desktop-spider";
constexpr const char *kSettingsFile = "settings.ini";
constexpr const char *kDesktopFile = "desktop-spider.desktop";

QString modeToString(SpiderMode mode) {
    switch (mode) {
    case SpiderMode::Still: return QStringLiteral("still");
    case SpiderMode::Crawl: return QStringLiteral("crawl");
    case SpiderMode::FollowCursor: return QStringLiteral("follow");
    }
    return QStringLiteral("crawl");
}

SpiderMode stringToMode(const QString &str, bool fallbackCrawl) {
    const QString s = str.trimmed().toLower();
    if (s == QLatin1String("still")) return SpiderMode::Still;
    if (s == QLatin1String("crawl")) return SpiderMode::Crawl;
    if (s == QLatin1String("follow") || s == QLatin1String("followcursor")) return SpiderMode::FollowCursor;
    return fallbackCrawl ? SpiderMode::Crawl : SpiderMode::Still;
}
} // namespace

AppSettings::AppSettings() {
    const QString configRoot = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    m_configPath = QDir(configRoot).filePath(QString::fromLatin1(kOrgFolder) + QLatin1Char('/') + QString::fromLatin1(kSettingsFile));
    load();
}

void AppSettings::load() {
    QSettings settings(m_configPath, QSettings::IniFormat);
    m_anchorXRatio = std::clamp(
        settings.value(QStringLiteral("position/anchorXRatio"), kDefaultAnchorXRatio).toDouble(),
        0.04, 0.96);
    m_restLength = std::clamp(
        settings.value(QStringLiteral("position/restLength"), kDefaultRestLength).toDouble(),
        36.0, 2000.0);
    m_screenName = settings.value(QStringLiteral("position/screenName"), QString()).toString();

    const bool legacyCrawl = settings.value(QStringLiteral("behavior/crawlEnabled"), true).toBool();
    const QString modeStr = settings.value(QStringLiteral("behavior/mode"), QString()).toString();
    m_mode = stringToMode(modeStr, legacyCrawl);
}

void AppSettings::save() {
    QDir().mkpath(QFileInfo(m_configPath).absolutePath());
    QSettings settings(m_configPath, QSettings::IniFormat);
    settings.setValue(QStringLiteral("position/anchorXRatio"), m_anchorXRatio);
    settings.setValue(QStringLiteral("position/restLength"), m_restLength);
    settings.setValue(QStringLiteral("position/screenName"), m_screenName);
    settings.setValue(QStringLiteral("behavior/mode"), modeToString(m_mode));
    settings.sync();
}

void AppSettings::resetPositionDefaults() {
    m_anchorXRatio = kDefaultAnchorXRatio;
    m_restLength = kDefaultRestLength;
    save();
}

void AppSettings::setAnchorXRatio(double ratio) {
    m_anchorXRatio = std::clamp(ratio, 0.04, 0.96);
}

void AppSettings::setRestLength(double length) {
    m_restLength = std::clamp(length, 36.0, 2000.0);
}

void AppSettings::setScreenName(const QString &name) {
    m_screenName = name;
}

void AppSettings::setMode(SpiderMode mode) {
    m_mode = mode;
}

QString AppSettings::configFilePath() const {
    return m_configPath;
}

QString AppSettings::autostartFilePath() const {
    const QString configRoot = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    return QDir(configRoot).filePath(QStringLiteral("autostart/") + QString::fromLatin1(kDesktopFile));
}

bool AppSettings::launchAtLogin() const {
    const QString path = autostartFilePath();
    if (!QFileInfo::exists(path)) {
        return false;
    }
    QSettings desktop(path, QSettings::IniFormat);
    return !desktop.value(QStringLiteral("Desktop Entry/Hidden"), false).toBool();
}

bool AppSettings::setLaunchAtLogin(bool enabled, const QString &executablePath) {
    const QString path = autostartFilePath();
    if (!enabled) {
        if (!QFileInfo::exists(path)) {
            return true;
        }
        return QFile::remove(path);
    }

    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);
    out << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Name=Desktop Spider\n"
        << "Comment=Lightweight interactive hanging spider companion\n"
        << "Exec=\"" << executablePath << "\"\n"
        << "Terminal=false\n"
        << "X-KDE-autostart-phase=2\n"
        << "StartupNotify=false\n";
    file.close();
    return true;
}

} // namespace Spider
