#pragma once

#include "capability.h"

#include <QPointF>

namespace Spider {

// Smoothly glides the spider on its hanging silk thread toward the user's cursor,
// keeping a ~48 px offset so it peeks playfully nearby without sitting on top of
// the pointer. The window is made click-through while this mode is active.
class FollowCursorCapability : public Capability {
public:
    explicit FollowCursorCapability(bool enabled = false);

    QString id() const override { return QStringLiteral("follow_cursor"); }

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    // Updated from CursorTracker (in screen-local logical pixels)
    void setCursorTarget(const QPointF &localPos);
    void clearTarget();

    void onTick(double dtSeconds, SpiderPhysics &physics) override;

private:
    bool m_enabled = false;
    bool m_hasTarget = false;
    QPointF m_cursorLocal;
    double m_walkPhase = 0.0;
};

} // namespace Spider
