#pragma once

#include <QString>

namespace Spider {

class AppSettings {
public:
    static constexpr double kDefaultAnchorXRatio = 0.5;
    static constexpr double kDefaultRestLength = 88.0;

    AppSettings();

    void load();
    void save();
    void resetPositionDefaults();

    double anchorXRatio() const { return m_anchorXRatio; }
    void setAnchorXRatio(double ratio);

    double restLength() const { return m_restLength; }
    void setRestLength(double length);

    QString screenName() const { return m_screenName; }
    void setScreenName(const QString &name);

    bool launchAtLogin() const;
    bool setLaunchAtLogin(bool enabled, const QString &executablePath);

    QString configFilePath() const;
    QString autostartFilePath() const;

private:
    double m_anchorXRatio = kDefaultAnchorXRatio;
    double m_restLength = kDefaultRestLength;
    QString m_screenName;
    QString m_configPath;
};

} // namespace Spider
