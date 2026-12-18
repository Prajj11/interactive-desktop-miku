#pragma once

#include "capability.h"
#include "physics.h"
#include "spider_renderer.h"

#include <QElapsedTimer>
#include <QRasterWindow>
#include <QRect>
#include <QTimer>

#include <memory>
#include <vector>

class QScreen;

namespace LayerShellQt {
class Window;
}

namespace Spider {

class AppSettings;

class SpiderWindow : public QRasterWindow {
    Q_OBJECT

public:
    explicit SpiderWindow(AppSettings &settings, QWindow *parent = nullptr);
    ~SpiderWindow() override;

    void initializeAndShow();
    void resetPosition();
    void moveToScreen(QScreen *screen);
    void setInputPassthrough(bool enabled);
    QScreen *targetScreen() const { return m_targetScreen; }

    void addCapability(std::unique_ptr<Capability> capability);

    bool isUsingLayerShell() const { return m_usingLayerShell; }
    SpiderPhysics &physics() { return m_physics; }
    const SpiderPhysics &physics() const { return m_physics; }

Q_SIGNALS:
    void contextMenuRequested(const QPoint &globalPos);
    void screensChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private Q_SLOTS:
    void onTick();
    void onScreenAdded(QScreen *screen);
    void onScreenRemoved(QScreen *screen);
    void onPrimaryScreenChanged(QScreen *screen);

private:
    void configureWindowFlagsAndFormat();
    void configureLayerShell(QScreen *screen);
    void applyFallbackGeometry(QScreen *screen);
    QScreen *resolveInitialScreen() const;
    void updateInputMask(bool force = false);
    void persistPosition();

    AppSettings &m_settings;
    SpiderPhysics m_physics;
    SpiderRenderer m_renderer;
    std::vector<std::unique_ptr<Capability>> m_capabilities;

    QTimer m_timer;
    QElapsedTimer m_elapsed;
    qint64 m_lastTickNs = 0;

    QScreen *m_targetScreen = nullptr;
    LayerShellQt::Window *m_layerWindow = nullptr;
    bool m_usingLayerShell = false;

    QRect m_lastMaskRect;
    bool m_maskExpanded = false;
    bool m_inputPassthrough = false;
    bool m_activeLeftDrag = false;
    bool m_needsSaveAfterSettle = false;
    int m_ticksSinceSaveCheck = 0;
};

} // namespace Spider
