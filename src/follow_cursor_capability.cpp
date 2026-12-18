#include "follow_cursor_capability.h"
#include "physics.h"

#include <algorithm>
#include <cmath>

namespace Spider {

namespace {
constexpr double kOffsetAbovePx = 48.0;     // Keep spider ~48 px above cursor
constexpr double kSideOffsetPx = 30.0;      // Slight side tuck when near top edge
constexpr double kLazyAnchorTauSec = 0.56;  // Lazy horizontal anchor glide
constexpr double kLazyDepthTauSec = 0.48;   // Lazy vertical thread adjust
constexpr double kMaxFollowSpeed = 320.0;   // Calm, unhurried max chase speed
} // namespace

FollowCursorCapability::FollowCursorCapability(bool enabled)
    : m_enabled(enabled) {}

void FollowCursorCapability::setEnabled(bool enabled) {
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    if (!enabled) {
        m_hasTarget = false;
    }
}

void FollowCursorCapability::setCursorTarget(const QPointF &localPos) {
    m_cursorLocal = localPos;
    m_hasTarget = true;
}

void FollowCursorCapability::clearTarget() {
    m_hasTarget = false;
}

void FollowCursorCapability::onTick(double dtSeconds, SpiderPhysics &physics) {
    if (!m_enabled || !m_hasTarget || physics.isDragging()) {
        return;
    }

    const double dt = std::clamp(dtSeconds, 0.0001, 0.05);
    const double curX = physics.anchorX();
    const double curY = physics.restLength();

    const double margin = std::min(SpiderPhysics::kEdgeMargin + 4.0, physics.boundsWidth() * 0.2);
    const double maxY = std::max(SpiderPhysics::kCrawlBarY + 20.0,
                                 physics.boundsHeight() - SpiderPhysics::kSpiderRadius - 18.0);

    // Offset ~48 px above the pointer so it stays clearly visible without covering what
    // the user is reading or clicking. When the pointer is near the top panel, tuck off
    // to the side rather than getting squished behind the bar.
    double targetX = m_cursorLocal.x();
    double targetY = m_cursorLocal.y() - kOffsetAbovePx;

    if (targetY < SpiderPhysics::kCrawlBarY) {
        const double side = (curX <= m_cursorLocal.x()) ? -1.0 : 1.0;
        targetX = m_cursorLocal.x() + side * (kOffsetAbovePx + kSideOffsetPx * 0.35);
        targetY = std::max(SpiderPhysics::kCrawlBarY, m_cursorLocal.y() + 18.0);
    }

    targetX = std::clamp(targetX, margin, std::max(margin, physics.boundsWidth() - margin));
    targetY = std::clamp(targetY, SpiderPhysics::kCrawlBarY, maxY);

    // Lazy exponential smoothing toward target
    const double alphaX = 1.0 - std::exp(-dt / kLazyAnchorTauSec);
    const double alphaY = 1.0 - std::exp(-dt / kLazyDepthTauSec);

    double stepX = (targetX - curX) * alphaX;
    double stepY = (targetY - curY) * alphaY;

    // Gentle speed cap so flicking the mouse across the screen still produces a playful lazy chase
    const double maxStep = kMaxFollowSpeed * dt;
    const double stepLen = std::hypot(stepX, stepY);
    if (stepLen > maxStep && stepLen > 0.001) {
        const double scale = maxStep / stepLen;
        stepX *= scale;
        stepY *= scale;
    }

    const double nextX = curX + stepX;
    const double nextY = curY + stepY;
    const double moveSpeed = std::hypot(stepX, stepY) / dt;

    // Gentle climbing/walking leg animation while actively chasing
    CrawlAnimMode mode = CrawlAnimMode::None;
    double facing = 0.0;
    if (moveSpeed > 22.0) {
        m_walkPhase += dt * std::clamp(moveSpeed / 22.0, 4.0, 12.0);
        if (nextY <= SpiderPhysics::kCrawlBarY + 6.0 && std::abs(stepX) >= std::abs(stepY)) {
            mode = CrawlAnimMode::WalkBar;
            facing = (stepX >= 0.0) ? 1.0 : -1.0;
        } else {
            mode = CrawlAnimMode::ClimbVertical;
            facing = 0.0;
        }
    }

    physics.setFollowTarget(nextX, nextY, stepX / dt, stepY / dt, mode, facing, m_walkPhase);
    physics.setLookTarget(m_cursorLocal);
}

} // namespace Spider
