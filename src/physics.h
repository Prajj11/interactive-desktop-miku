#pragma once

#include <QPointF>
#include <QRectF>

#include <deque>

namespace Spider {

struct MotionSample {
    double timeSec = 0.0;
    double x = 0.0;
    double y = 0.0;
};

class SpiderPhysics {
public:
    static constexpr double kMinRestLength = 36.0;
    static constexpr double kDefaultRestLength = 88.0;
    static constexpr double kSpiderRadius = 22.0;
    static constexpr double kEdgeMargin = 28.0;
    static constexpr double kMaxTossSpeed = 1900.0;

    SpiderPhysics();

    void setBounds(double width, double height);
    void configureInitial(double anchorXRatio, double restLength);
    void resetToDefaults();

    // Pointer interaction (coordinates in screen-local logical pixels)
    void beginDrag(const QPointF &pointerPos);
    void updateDrag(const QPointF &pointerPos);
    // Returns release velocity (px/s) for any capability listeners
    QPointF endDrag(const QPointF &pointerPos);

    // Advance simulation by dtSeconds
    void step(double dtSeconds);

    // State getters
    double boundsWidth() const { return m_boundsW; }
    double boundsHeight() const { return m_boundsH; }

    QPointF anchorPos() const { return QPointF(m_anchorX, 0.0); }
    double anchorX() const { return m_anchorX; }
    double targetAnchorX() const { return m_targetAnchorX; }
    double anchorXRatio() const;

    double restLength() const { return m_restLength; }
    QPointF spiderPos() const { return QPointF(m_posX, m_posY); }
    QPointF velocity() const { return QPointF(m_velX, m_velY); }
    double bodyAngleRad() const { return m_angle; }

    bool isDragging() const { return m_isDragging; }
    double idleTime() const { return m_idleTime; }
    double blinkAmount() const { return m_blinkAmount; } // 0 = open, 1 = closed
    double excitement() const { return m_excitement; }   // 0 = calm, 1 = grabbed/tossed
    double speed() const;

    // Logical hit area around the spider body for input masking and clicks
    QRectF hitRect(double padding = 10.0) const;

    // Visual spinneret attachment point (top of abdomen, rotated with body)
    QPointF spinneretWorldPos() const;

    // Current rendered body position (includes subtle idle micro-bob)
    QPointF renderedPos() const;

private:
    void recordSample(double x, double y);
    QPointF estimateReleaseVelocity() const;
    void clampAllToBounds();
    double maxRestLength() const;

    double m_boundsW = 1920.0;
    double m_boundsH = 1080.0;

    double m_anchorX = 960.0;
    double m_targetAnchorX = 960.0;
    double m_restLength = kDefaultRestLength;

    double m_posX = 960.0;
    double m_posY = kDefaultRestLength;
    double m_velX = 0.0;
    double m_velY = 0.0;

    double m_angle = 0.0;
    double m_angularVel = 0.0;

    bool m_isDragging = false;
    QPointF m_grabOffset;
    double m_simTime = 0.0;
    double m_idleTime = 0.0;

    // Blink state machine
    double m_nextBlinkIn = 3.2;
    double m_blinkProgress = -1.0;
    double m_blinkAmount = 0.0;

    // Excitement / wide-eye / leg-flutter state
    double m_excitement = 0.0;

    // Ring buffer of recent drag samples for smooth toss velocity
    std::deque<MotionSample> m_samples;
};

} // namespace Spider
