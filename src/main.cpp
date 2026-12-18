#include "settings.h"
#include "spider_window.h"
#include "tray_controller.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QSocketNotifier>

#include <csignal>
#include <sys/socket.h>
#include <unistd.h>

namespace {
int g_signalFd[2] = {-1, -1};

void handleUnixSignal(int) {
    const char byte = 1;
    if (g_signalFd[0] >= 0) {
        [[maybe_unused]] const ssize_t n = ::write(g_signalFd[0], &byte, sizeof(byte));
    }
}

bool installUnixSignalHandlers() {
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, g_signalFd) != 0) {
        return false;
    }
    struct sigaction sa{};
    sa.sa_handler = handleUnixSignal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    ::sigaction(SIGINT, &sa, nullptr);
    ::sigaction(SIGTERM, &sa, nullptr);
    return true;
}
} // namespace

int main(int argc, char *argv[]) {
    // Crisp fractional/integer scaling on Wayland HiDPI displays
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("desktop-spider"));
    app.setApplicationDisplayName(QStringLiteral("Desktop Spider"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setOrganizationName(QStringLiteral("desktop-spider"));
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Lightweight interactive hanging spider companion for KDE Plasma on Wayland."));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption resetOption(
        QStringLiteral("reset"),
        QStringLiteral("Reset the spider to the center top position below the panel on launch."));
    parser.addOption(resetOption);
    parser.process(app);

    QSocketNotifier *sigNotifier = nullptr;
    if (installUnixSignalHandlers()) {
        sigNotifier = new QSocketNotifier(g_signalFd[1], QSocketNotifier::Read, &app);
        QObject::connect(sigNotifier, &QSocketNotifier::activated, &app, [&app](int) {
            char buf[8];
            [[maybe_unused]] const ssize_t n = ::read(g_signalFd[1], buf, sizeof(buf));
            app.quit();
        });
    }

    Spider::AppSettings settings;
    if (parser.isSet(resetOption)) {
        settings.resetPositionDefaults();
    }

    Spider::SpiderWindow window(settings);
    Spider::TrayController tray(settings, window);

    window.initializeAndShow();
    tray.show();

    const int rc = app.exec();
    delete sigNotifier;
    if (g_signalFd[0] >= 0) ::close(g_signalFd[0]);
    if (g_signalFd[1] >= 0) ::close(g_signalFd[1]);
    return rc;
}
