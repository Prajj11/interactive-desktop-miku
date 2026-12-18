#include "crawl_capability.h"
#include "physics.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace Spider {

namespace {
constexpr double kMaxDropRatio = 0.65;      // Upper ~65% of the desktop
constexpr double kAtBarThresholdY = 30.0;   // Considered perched on menu bar
constexpr double kMinBarMoveDist = 140.0;   // Avoid tiny awkward shuffles
constexpr double kMinVertMoveDist = 55.0;   // Noticeable climb/drop
constexpr double kCrawlSpeedMin = 35.0;     // Lazy & chill px/s
constexpr double kCrawlSpeedMax = 46.0;
constexpr double kClimbSpeedMin = 42.0;
constexpr double kClimbSpeedMax = 58.0;
constexpr double kRestMinSec = 8.0;         // Calm pauses between moves
constexpr double kRestMaxSec = 20.0;
constexpr double kPostDragRestMinSec = 9.0; // Give user room after dragging
constexpr double kPostDragRestMaxSec = 15.0;
} // namespace

CrawlCapability::CrawlCapability(bool enabled)
    : m_enabled(enabled)
    , m_rng(std::random_device{}()) {
    m_idleRemaining = randomRange(5.0, 8.0);
}

void CrawlCapability::setEnabled(bool enabled) {
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    m_state = State::Idle;
    m_waitingForSettle = false;
    m_facingDir = 0.0;
    if (enabled) {
        m_idleRemaining = randomRange(3.5, 6.5);
    }
}

double CrawlCapability::randomRange(double lo, double hi) {
    if (hi <= lo) {
        return lo;
    }
    std::uniform_real_distribution<double> dist(lo, hi);
    return dist(m_rng);
}

double CrawlCapability::maxDropY(const SpiderPhysics &physics) const {
    const double capByRatio = physics.boundsHeight() * kMaxDropRatio;
    const double capByScreen = std::max(SpiderPhysics::kCrawlBarY + 20.0,
                                        physics.boundsHeight() - SpiderPhysics::kSpiderRadius - 24.0);
    return std::max(SpiderPhysics::kDefaultRestLength, std::min(capByRatio, capByScreen));
}

void CrawlCapability::enterIdle(double minSec, double maxSec, SpiderPhysics &physics) {
    m_state = State::Idle;
    m_facingDir = 0.0;
    m_idleRemaining = randomRange(minSec, maxSec);
    physics.clearCrawlAnim();
}

void CrawlCapability::onDragStarted(SpiderPhysics &physics) {
    m_state = State::Idle;
    m_waitingForSettle = false;
    m_facingDir = 0.0;
    physics.clearCrawlAnim();
}

void CrawlCapability::onReleased(SpiderPhysics &physics, double velX, double velY) {
    Q_UNUSED(physics);
    Q_UNUSED(velX);
    Q_UNUSED(velY);
    m_state = State::Idle;
    m_waitingForSettle = true;
    m_facingDir = 0.0;
    m_idleRemaining = randomRange(kPostDragRestMinSec, kPostDragRestMaxSec);
}

void CrawlCapability::chooseNextAction(const SpiderPhysics &physics) {
    const double curX = physics.anchorX();
    const double curY = physics.restLength();
    const double margin = std::min(SpiderPhysics::kEdgeMargin + 12.0, physics.boundsWidth() * 0.15);
    const double minX = margin;
    const double maxX = std::max(minX + 1.0, physics.boundsWidth() - margin);
    const double maxY = maxDropY(physics);

    const bool onMenuBar = (curY <= kAtBarThresholdY);

    if (onMenuBar) {
        // From the menu bar: either crawl along it (60%) or lower down into the desktop (40%)
        if (randomRange(0.0, 1.0) < 0.60 && (maxX - minX) > kMinBarMoveDist) {
            double nextX = curX;
            for (int tries = 0; tries < 8; ++tries) {
                nextX = randomRange(minX, maxX);
                if (std::abs(nextX - curX) >= kMinBarMoveDist) {
                    break;
                }
            }
            if (std::abs(nextX - curX) >= 8.0) {
                m_state = State::CrawlingBar;
                m_targetX = nextX;
                m_targetY = SpiderPhysics::kCrawlBarY;
                m_moveSpeed = randomRange(kCrawlSpeedMin, kCrawlSpeedMax);
                m_facingDir = (nextX >= curX) ? 1.0 : -1.0;
                return;
            }
        }

        // Lower straight down on the silk thread
        const double minDrop = std::min(maxY, std::max(80.0, physics.boundsHeight() * 0.12));
        m_state = State::LoweringDown;
        m_targetX = curX;
        m_targetY = randomRange(minDrop, maxY);
        m_moveSpeed = randomRange(kClimbSpeedMin, kClimbSpeedMax);
        m_facingDir = 0.0;
        return;
    }

    // Hanging below the menu bar: either climb back up to the bar (65%),
    // or shift further down / slightly up vertically.
    const double roll = randomRange(0.0, 1.0);
    if (roll < 0.62 || curY >= maxY - 24.0) {
        // Climb up (usually all the way to the menu bar)
        const bool toBar = (randomRange(0.0, 1.0) < 0.78) || (curY < 130.0);
        m_state = State::ClimbingUp;
        m_targetX = curX;
        m_targetY = toBar ? SpiderPhysics::kCrawlBarY : randomRange(SpiderPhysics::kCrawlBarY, std::max(SpiderPhysics::kCrawlBarY + 10.0, curY - kMinVertMoveDist));
        m_moveSpeed = randomRange(kClimbSpeedMin, kClimbSpeedMax);
        m_facingDir = 0.0;
    } else {
        // Lower down deeper into the upper 65% of the desktop
        const double nextMin = std::min(maxY, curY + kMinVertMoveDist);
        m_state = State::LoweringDown;
        m_targetX = curX;
        m_targetY = randomRange(nextMin, maxY);
        m_moveSpeed = randomRange(kClimbSpeedMin, kClimbSpeedMax);
        m_facingDir = 0.0;
    }
}

void CrawlCapability::onTick(double dtSeconds, SpiderPhysics &physics) {
    if (!m_enabled || physics.isDragging()) {
        if (!m_enabled && physics.crawlAnimMode() != CrawlAnimMode::None) {
            physics.clearCrawlAnim();
        }
        return;
    }

    const double dt = std::clamp(dtSeconds, 0.0001, 0.05);

    if (m_waitingForSettle) {
        // Let any user toss swing settle calmly before starting the idle countdown
        if (physics.speed() > 14.0 || std::abs(physics.anchorX() - physics.targetAnchorX()) > 3.0) {
            return;
        }
        m_waitingForSettle = false;
    }

    if (m_state == State::Idle) {
        m_idleRemaining -= dt;
        if (m_idleRemaining <= 0.0) {
            chooseNextAction(physics);
        }
        return;
    }

    const double curX = physics.anchorX();
    const double curY = physics.restLength();

    if (m_state == State::CrawlingBar) {
        const double margin = std::min(SpiderPhysics::kEdgeMargin + 12.0, physics.boundsWidth() * 0.15);
        m_targetX = std::clamp(m_targetX, margin, std::max(margin, physics.boundsWidth() - margin));

        const double dx = m_targetX - curX;
        const double dist = std::abs(dx);
        const double step = m_moveSpeed * dt;

        // Smooth gentle ease-in/out near destination
        const double ease = std::clamp(dist / 28.0, 0.35, 1.0);
        const double move = std::min(dist, step * ease);

        if (dist <= 1.5) {
            physics.setCrawlTarget(m_targetX, SpiderPhysics::kCrawlBarY, CrawlAnimMode::None, 0.0, m_walkPhase);
            enterIdle(kRestMinSec, kRestMaxSec, physics);
            return;
        }

        const double dir = (dx >= 0.0) ? 1.0 : -1.0;
        m_facingDir = dir;
        m_walkPhase += dt * (8.5 * ease);
        const double nextX = curX + dir * move;
        // Gently keep perched right beneath the top menu bar
        const double nextY = curY + (SpiderPhysics::kCrawlBarY - curY) * std::min(1.0, dt * 8.0);
        physics.setCrawlTarget(nextX, nextY, CrawlAnimMode::WalkBar, dir, m_walkPhase);
        return;
    }

    if (m_state == State::LoweringDown || m_state == State::ClimbingUp) {
        // Re-clamp target inside current screen's upper 65% in case monitor resized
        const double maxY = maxDropY(physics);
        m_targetY = std::clamp(m_targetY, SpiderPhysics::kCrawlBarY, maxY);

        const double dy = m_targetY - curY;
        const double dist = std::abs(dy);
        const double ease = std::clamp(dist / 36.0, 0.35, 1.0);
        const double move = std::min(dist, m_moveSpeed * dt * ease);

        if (dist <= 1.5) {
            physics.setCrawlTarget(curX, m_targetY, CrawlAnimMode::None, 0.0, m_walkPhase);
            enterIdle(kRestMinSec, kRestMaxSec, physics);
            return;
        }

        const double dir = (dy >= 0.0) ? 1.0 : -1.0;
        m_walkPhase += dt * (7.2 * ease);
        const double nextY = curY + dir * move;
        physics.setCrawlTarget(curX, nextY, CrawlAnimMode::ClimbVertical, 0.0, m_walkPhase);
        return;
    }
}

} // namespace Spider
