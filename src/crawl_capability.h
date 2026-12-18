#pragma once

#include "capability.h"

#include <random>

namespace Spider {

// Autonomous lazy crawling capability with strictly three movements:
//   1. Crawl horizontally along the underside of the top menu bar.
//   2. Move vertically down on its silk thread (up to upper ~65% of desktop).
//   3. Move vertically back up on its silk thread toward the menu bar.
//
// Yields immediately when the user grabs, drags, or tosses the spider.
class CrawlCapability : public Capability {
public:
    enum class State {
        Idle,
        CrawlingBar,
        LoweringDown,
        ClimbingUp,
    };

    explicit CrawlCapability(bool enabled = true);

    QString id() const override { return QStringLiteral("crawl"); }

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }
    State state() const { return m_state; }

    void onTick(double dtSeconds, SpiderPhysics &physics) override;
    void onDragStarted(SpiderPhysics &physics) override;
    void onReleased(SpiderPhysics &physics, double velX, double velY) override;

private:
    void chooseNextAction(const SpiderPhysics &physics);
    void enterIdle(double minSec, double maxSec, SpiderPhysics &physics);
    double randomRange(double lo, double hi);
    double maxDropY(const SpiderPhysics &physics) const;

    bool m_enabled = true;
    State m_state = State::Idle;
    bool m_waitingForSettle = false;

    double m_idleRemaining = 6.0; // First lazy stroll starts after ~5–8 s
    double m_targetX = 0.0;
    double m_targetY = 0.0;
    double m_moveSpeed = 40.0;
    double m_walkPhase = 0.0;
    double m_facingDir = 0.0;

    std::mt19937 m_rng;
};

} // namespace Spider
