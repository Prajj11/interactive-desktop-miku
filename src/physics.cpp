#include "physics.h"

#include <algorithm>
#include <cmath>

namespace Spider {

namespace {
constexpr double kGravity = 1350.0;          // px/s^2 for lively pendulum & bounce
constexpr double kRopeStiffness = 115.0;     // crisp silk bungee spring when stretched
constexpr double kRopeDamping = 12.2;        // settles bounce smoothly and naturally
constexpr double kStaticSag = kGravity / kRopeStiffness;
constexpr double kAirDragX = 1.65;           // gentle air damping horizontally
constexpr double kAirDragY = 0.9;            // vertical air drag
constexpr double kAnchorFollowDrag = 5.2;    // anchor trails slightly while dragging
constexpr double kAnchorFollowRelease = 4.6; // anchor glides smoothly to release spot
constexpr double kSampleWindowSec = 0.11;    // 110 ms velocity estimation window
constexpr double kSpinneretOffsetY = -16.0;  // local offset from body center to silk knot
constexpr double kMaxDt = 0.05;
constexpr double kMaxAngleRad = 1.05;        // ~60 deg visual tilt cap
constexpr double kPi = 3.14159265358979323846;

double clampDouble(double v, double lo, double hi) {
    if (hi < lo) {
        return lo;
    }
    return std::clamp(v, lo, hi);
}
} // namespace

SpiderPhysics::SpiderPhysics() = default;

double SpiderPhysics::maxRestLength() const {
    return std::max(kMinRestLength, m_boundsH - kSpiderRadius - 24.0);
}

void SpiderPhysics::setBounds(double width, double height) {
    const double prevW = m_boundsW;
    const double ratio = (prevW > 1.0) ? (m_targetAnchorX / prevW) : 0.5;

    m_boundsW = std::max(120.0, width);
    m_boundsH = std::max(120.0, height);

    if (prevW > 1.0 && std::abs(prevW - m_boundsW) > 1.0) {
        // Keep horizontal anchor proportionally positioned when screen changes
        m_targetAnchorX = ratio * m_boundsW;
        m_anchorX = m_targetAnchorX;
        m_posX = m_targetAnchorX;
    }

    m_restLength = clampDouble(m_restLength, kMinRestLength, maxRestLength());
    clampAllToBounds();
}

void SpiderPhysics::configureInitial(double anchorXRatio, double restLength) {
    const double margin = std::min(kEdgeMargin, m_boundsW * 0.25);
    m_targetAnchorX = clampDouble(anchorXRatio * m_boundsW, margin, m_boundsW - margin);
    m_anchorX = m_targetAnchorX;
    m_restLength = clampDouble(restLength, kMinRestLength, maxRestLength());

    m_posX = m_anchorX;
    m_posY = m_restLength;
    m_velX = 0.0;
    m_velY = 0.0;
    m_angle = 0.0;
    m_angularVel = 0.0;
    m_isDragging = false;
    m_excitement = 0.0;
    m_crawlMode = CrawlAnimMode::None;
    m_crawlPhase = 0.0;
    m_crawlFacing = 0.0;
    m_samples.clear();
    clampAllToBounds();
}

void SpiderPhysics::resetToDefaults() {
    configureInitial(0.5, kDefaultRestLength);
}

double SpiderPhysics::anchorXRatio() const {
    if (m_boundsW <= 1.0) {
        return 0.5;
    }
    return clampDouble(m_targetAnchorX / m_boundsW, 0.04, 0.96);
}

double SpiderPhysics::speed() const {
    return std::hypot(m_velX, m_velY);
}

void SpiderPhysics::beginDrag(const QPointF &pointerPos) {
    m_isDragging = true;
    m_crawlMode = CrawlAnimMode::None;
    m_crawlFacing = 0.0;
    m_grabOffset = QPointF(m_posX - pointerPos.x(), m_posY - pointerPos.y());
    // Gently pull grab point closer if user clicked on the outer edge of the hit area
    const double offsetLen = std::hypot(m_grabOffset.x(), m_grabOffset.y());
    if (offsetLen > 16.0) {
        m_grabOffset *= (16.0 / offsetLen);
    }

    m_velX = 0.0;
    m_velY = 0.0;
    m_samples.clear();
    recordSample(m_posX, m_posY);
}

void SpiderPhysics::updateDrag(const QPointF &pointerPos) {
    if (!m_isDragging) {
        return;
    }

    const double margin = std::min(kEdgeMargin, m_boundsW * 0.25);
    const double nextX = clampDouble(pointerPos.x() + m_grabOffset.x(), margin, m_boundsW - margin);
    const double nextY = clampDouble(pointerPos.y() + m_grabOffset.y(), kMinRestLength * 0.65, m_boundsH - kSpiderRadius - 14.0);

    // Smoothly estimate instantaneous drag velocity for tilt/eye feedback
    if (!m_samples.empty()) {
        const auto &prev = m_samples.back();
        const double dt = m_simTime - prev.timeSec;
        if (dt > 0.002) {
            const double instVx = (nextX - prev.x) / dt;
            const double instVy = (nextY - prev.y) / dt;
            m_velX = m_velX * 0.5 + instVx * 0.5;
            m_velY = m_velY * 0.5 + instVy * 0.5;
        }
    }

    m_posX = nextX;
    m_posY = nextY;
    m_targetAnchorX = m_posX;
    m_restLength = clampDouble(m_posY, kMinRestLength, maxRestLength());
    recordSample(m_posX, m_posY);
}

QPointF SpiderPhysics::endDrag(const QPointF &pointerPos) {
    if (!m_isDragging) {
        return QPointF(0.0, 0.0);
    }

    updateDrag(pointerPos);
    const QPointF releaseVel = estimateReleaseVelocity();
    m_isDragging = false;
    m_velX = clampDouble(releaseVel.x(), -kMaxTossSpeed, kMaxTossSpeed);
    m_velY = clampDouble(releaseVel.y(), -kMaxTossSpeed, kMaxTossSpeed);

    // Keep the resting thread length at the released vertical position
    m_restLength = clampDouble(m_posY, kMinRestLength, maxRestLength());

    // Slide the top anchor to where the user released (plus a bounded horizontal lead
    // when tossed briskly, creating a playful arc before settling right below it).
    const double margin = std::min(kEdgeMargin, m_boundsW * 0.25);
    const double tossLead = clampDouble(m_velX * 0.20, -240.0, 240.0);
    m_targetAnchorX = clampDouble(m_posX + tossLead, margin, m_boundsW - margin);

    // Subtle angular kick from horizontal velocity
    m_angularVel += clampDouble(-m_velX / 420.0, -4.5, 4.5);

    m_samples.clear();
    return QPointF(m_velX, m_velY);
}

void SpiderPhysics::setCrawlTarget(double anchorX, double restLength, CrawlAnimMode mode, double facingDir, double phase) {
    if (m_isDragging) {
        return;
    }

    const double margin = std::min(kEdgeMargin, m_boundsW * 0.25);
    const double clampedX = clampDouble(anchorX, margin, m_boundsW - margin);
    const double clampedY = clampDouble(restLength, kCrawlBarY, maxRestLength());

    m_anchorX = clampedX;
    m_targetAnchorX = clampedX;
    m_restLength = clampedY;

    // Track position directly during calm crawling so the spider moves smoothly
    // without triggering spring bounce.
    m_posX = clampedX;
    m_posY = clampedY;
    m_velX = (mode == CrawlAnimMode::WalkBar) ? (facingDir * 42.0) : 0.0;
    m_velY = 0.0;

    m_crawlMode = mode;
    m_crawlFacing = facingDir;
    m_crawlPhase = phase;
}

void SpiderPhysics::clearCrawlAnim() {
    m_crawlMode = CrawlAnimMode::None;
    m_crawlFacing = 0.0;
}

void SpiderPhysics::setFollowTarget(double anchorX, double restLength, double velX, double velY,
                                    CrawlAnimMode mode, double facingDir, double phase) {
    if (m_isDragging) {
        return;
    }

    const double margin = std::min(kEdgeMargin, m_boundsW * 0.25);
    const double clampedX = clampDouble(anchorX, margin, m_boundsW - margin);
    const double clampedY = clampDouble(restLength, kCrawlBarY, maxRestLength());

    m_anchorX = clampedX;
    m_targetAnchorX = clampedX;
    m_restLength = clampedY;
    m_posX = clampedX;
    m_posY = clampedY;
    m_velX = velX;
    m_velY = velY;

    m_crawlMode = mode;
    m_crawlFacing = facingDir;
    m_crawlPhase = phase;
}

void SpiderPhysics::setLookTarget(const QPointF &localPos) {
    m_lookTarget = localPos;
    m_hasLookTarget = true;
}

void SpiderPhysics::clearLookTarget() {
    m_hasLookTarget = false;
}

void SpiderPhysics::recordSample(double x, double y) {
    m_samples.push_back(MotionSample{m_simTime, x, y});
    while (m_samples.size() > 2 && (m_simTime - m_samples.front().timeSec) > kSampleWindowSec) {
        m_samples.pop_front();
    }
}

QPointF SpiderPhysics::estimateReleaseVelocity() const {
    if (m_samples.size() < 2) {
        return QPointF(0.0, 0.0);
    }

    const auto &newest = m_samples.back();
    // If pointer sat nearly still before release, treat as a calm drop (no toss)
    if ((m_simTime - newest.timeSec) > 0.09) {
        return QPointF(0.0, 0.0);
    }

    const auto &oldest = m_samples.front();
    const double dt = newest.timeSec - oldest.timeSec;
    if (dt < 0.008) {
        return QPointF(0.0, 0.0);
    }

    return QPointF((newest.x - oldest.x) / dt, (newest.y - oldest.y) / dt);
}

void SpiderPhysics::step(double dtSeconds) {
    const double dt = clampDouble(dtSeconds, 0.0001, kMaxDt);
    m_simTime += dt;
    m_idleTime += dt;

    // Blink animation (every ~3.5 - 6.5s)
    if (m_blinkProgress >= 0.0) {
        m_blinkProgress += dt / 0.16;
        if (m_blinkProgress >= 1.0) {
            m_blinkProgress = -1.0;
            m_blinkAmount = 0.0;
            const double wave = 0.5 + 0.5 * std::sin(m_simTime * 1.73);
            m_nextBlinkIn = 3.2 + wave * 3.4;
        } else {
            m_blinkAmount = std::sin(m_blinkProgress * kPi);
        }
    } else {
        m_nextBlinkIn -= dt;
        if (m_nextBlinkIn <= 0.0 && !m_isDragging) {
            m_blinkProgress = 0.0;
        }
    }

    if (m_isDragging) {
        // Anchor gently trails horizontally behind the dragged spider for tactile silk tilt
        const double alpha = 1.0 - std::exp(-kAnchorFollowDrag * dt);
        m_anchorX += (m_targetAnchorX - m_anchorX) * alpha;

        // Slight body tilt away from anchor line while dragged
        const double dx = m_posX - m_anchorX;
        const double dy = std::max(28.0, m_posY);
        const double targetAngle = clampDouble(std::atan2(-dx, dy) * 0.72, -kMaxAngleRad, kMaxAngleRad);
        const double angleAlpha = 1.0 - std::exp(-12.0 * dt);
        m_angle += (targetAngle - m_angle) * angleAlpha;
        m_angularVel = 0.0;

        // Decay drag velocity if pointer pauses while holding
        if (!m_samples.empty() && (m_simTime - m_samples.back().timeSec) > 0.05) {
            m_velX *= std::exp(-10.0 * dt);
            m_velY *= std::exp(-10.0 * dt);
        }

        // Raised excitement while held
        m_excitement += (0.85 - m_excitement) * (1.0 - std::exp(-10.0 * dt));
        clampAllToBounds();
        return;
    }

    // Smoothly glide the anchor to the release target position along the top edge
    const double anchorAlpha = 1.0 - std::exp(-kAnchorFollowRelease * dt);
    m_anchorX += (m_targetAnchorX - m_anchorX) * anchorAlpha;

    // Force accumulation: gravity + soft elastic silk thread constraint
    double accX = 0.0;
    double accY = kGravity;

    const double dx = m_posX - m_anchorX;
    const double dy = m_posY; // relative to top edge y = 0
    const double dist = std::hypot(dx, dy);

    if (dist > 0.001) {
        const double nx = dx / dist;
        const double ny = dy / dist;

        // Pull radially toward restLength; offset by staticSag so gravity equilibrium
        // lands exactly at restLength (both at launch and where the user releases).
        const double equilibriumDist = std::max(8.0, m_restLength - kStaticSag);
        const double stretch = dist - equilibriumDist;
        const double radialVel = m_velX * nx + m_velY * ny;

        if (stretch > 0.0) {
            const double pullForce = kRopeStiffness * stretch + kRopeDamping * radialVel;
            accX -= pullForce * nx;
            accY -= pullForce * ny;
        } else {
            // Very gentle upward restoring spring so an upward toss drops back smoothly
            // onto the hanging line without floating weightlessly
            const double slackPull = 4.2 * stretch + 1.8 * radialVel;
            accX -= slackPull * nx;
            accY -= slackPull * ny;
        }
    }

    // Air drag
    accX -= kAirDragX * m_velX;
    accY -= kAirDragY * m_velY;

    // Semi-implicit Euler integration (stable and responsive)
    m_velX += accX * dt;
    m_velY += accY * dt;

    // Clamp peak speed for safety
    const double spd = std::hypot(m_velX, m_velY);
    if (spd > kMaxTossSpeed) {
        const double s = kMaxTossSpeed / spd;
        m_velX *= s;
        m_velY *= s;
    }

    m_posX += m_velX * dt;
    m_posY += m_velY * dt;

    // Softly bounce off screen edges so the spider never gets stuck or lost
    const double margin = std::min(kEdgeMargin, m_boundsW * 0.25);
    const double minY = kMinRestLength * 0.55;
    const double maxY = m_boundsH - kSpiderRadius - 14.0;

    if (m_posX < margin) {
        m_posX = margin;
        if (m_velX < 0.0) {
            m_velX = -m_velX * 0.48;
            m_targetAnchorX = std::max(margin, m_targetAnchorX);
        }
    } else if (m_posX > m_boundsW - margin) {
        m_posX = m_boundsW - margin;
        if (m_velX > 0.0) {
            m_velX = -m_velX * 0.48;
            m_targetAnchorX = std::min(m_boundsW - margin, m_targetAnchorX);
        }
    }

    if (m_posY < minY) {
        m_posY = minY;
        if (m_velY < 0.0) {
            m_velY = -m_velY * 0.35;
        }
    } else if (m_posY > maxY) {
        m_posY = maxY;
        if (m_velY > 0.0) {
            m_velY = -m_velY * 0.42;
        }
    }

    // Body pendulum tilt follows the rope direction + subtle idle sway (or gentle walk/chase lean)
    const double swayAngle = std::sin(m_idleTime * 1.45) * 0.036; // ~2.1 deg calm sway
    const double ropeAngle = (dist > 4.0) ? std::atan2(-(m_posX - m_anchorX), std::max(18.0, m_posY)) : 0.0;
    double motionLean = 0.0;
    if (m_crawlMode == CrawlAnimMode::WalkBar) {
        motionLean = -m_crawlFacing * 0.22 + std::sin(m_crawlPhase * 2.0) * 0.045;
    } else if (m_hasLookTarget) {
        // Gentle playful lean trailing behind fast cursor chases
        motionLean = clampDouble(m_velX / 1100.0, -0.45, 0.45);
    }
    const double targetAngle = clampDouble(ropeAngle * 0.88 + swayAngle + motionLean, -kMaxAngleRad, kMaxAngleRad);

    const double angAccel = 42.0 * (targetAngle - m_angle) - 7.8 * m_angularVel;
    m_angularVel += angAccel * dt;
    m_angle += m_angularVel * dt;

    // Excitement rises briefly when moving briskly and fades gently back to calm
    const double motionExcitement = clampDouble(std::hypot(m_velX, m_velY) / 700.0, 0.0, 1.0);
    const double targetExcite = motionExcitement;
    const double exciteRate = (targetExcite > m_excitement) ? 8.0 : 2.8;
    m_excitement += (targetExcite - m_excitement) * (1.0 - std::exp(-exciteRate * dt));

    clampAllToBounds();
}

void SpiderPhysics::clampAllToBounds() {
    const double margin = std::min(kEdgeMargin, m_boundsW * 0.25);
    m_anchorX = clampDouble(m_anchorX, margin, m_boundsW - margin);
    m_targetAnchorX = clampDouble(m_targetAnchorX, margin, m_boundsW - margin);
    m_posX = clampDouble(m_posX, margin, m_boundsW - margin);
    m_posY = clampDouble(m_posY, kCrawlBarY, std::max(kCrawlBarY, m_boundsH - kSpiderRadius - 14.0));
}

QPointF SpiderPhysics::renderedPos() const {
    if (m_isDragging) {
        return QPointF(m_posX, m_posY);
    }
    // Very subtle living micro-bob while calm
    const double calm = 1.0 - std::clamp(speed() / 160.0, 0.0, 1.0);
    const double bobY = std::sin(m_idleTime * 2.15) * 1.4 * calm;
    const double bobX = std::sin(m_idleTime * 1.45) * 1.3 * calm;
    return QPointF(m_posX + bobX, m_posY + bobY);
}

QPointF SpiderPhysics::spinneretWorldPos() const {
    const QPointF p = renderedPos();
    const double ox = -std::sin(m_angle) * kSpinneretOffsetY;
    const double oy = std::cos(m_angle) * kSpinneretOffsetY;
    return QPointF(p.x() + ox, p.y() + oy);
}

QRectF SpiderPhysics::hitRect(double padding) const {
    const QPointF p = renderedPos();
    const double halfW = 24.0 + padding;
    const double halfH = 22.0 + padding;
    return QRectF(p.x() - halfW, p.y() - halfH, halfW * 2.0, halfH * 2.0);
}

} // namespace Spider
