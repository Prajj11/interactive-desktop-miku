#pragma once

#include <QString>

class QPainter;

namespace Spider {

class SpiderPhysics;

// Lightweight extension point for future capabilities (e.g., idle reactions,
// ambient animations, desktop hooks, or sound cues) without modifying the
// core rendering, physics, or Wayland window integration.
//
// No speculative capabilities are enabled in v1.
class Capability {
public:
    virtual ~Capability() = default;

    virtual QString id() const = 0;
    virtual void onTick(double dtSeconds, SpiderPhysics &physics) {
        Q_UNUSED(dtSeconds);
        Q_UNUSED(physics);
    }
    virtual void onDragStarted(SpiderPhysics &physics) {
        Q_UNUSED(physics);
    }
    virtual void onReleased(SpiderPhysics &physics, double velX, double velY) {
        Q_UNUSED(physics);
        Q_UNUSED(velX);
        Q_UNUSED(velY);
    }
    virtual void onPaintOverlay(QPainter &painter, const SpiderPhysics &physics) {
        Q_UNUSED(painter);
        Q_UNUSED(physics);
    }
};

} // namespace Spider
