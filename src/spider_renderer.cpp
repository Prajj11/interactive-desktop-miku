#include "spider_renderer.h"
#include "physics.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QRadialGradient>

#include <algorithm>
#include <cmath>

namespace Spider {

namespace {
constexpr double kRadToDeg = 57.29577951308232;

// Color palette tuned for high contrast on the user's light off-white wallpaper,
// dark top panel, and crimson wallpaper accents.
QColor bodyCharcoal() { return QColor(36, 39, 48); }
QColor bodyHighlight() { return QColor(68, 74, 90); }
QColor bodyDeep() { return QColor(22, 24, 30); }
QColor rimLight() { return QColor(245, 247, 252, 92); }
QColor legColor() { return QColor(30, 32, 40); }
QColor legHighlight() { return QColor(255, 255, 255, 45); }
} // namespace

void SpiderRenderer::draw(QPainter &painter, const SpiderPhysics &physics) const {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    drawThread(painter, physics);

    const QPointF pos = physics.renderedPos();
    painter.translate(pos);
    painter.rotate(physics.bodyAngleRad() * kRadToDeg);

    // Subtle playful squash/stretch reaction when grabbed or bouncing fast
    const double vy = std::clamp(physics.velocity().y(), -1200.0, 1200.0);
    const double stretch = physics.isDragging() ? 1.035 : (1.0 + std::abs(vy) / 14000.0);
    const double squash = 1.0 / std::sqrt(stretch);
    painter.scale(squash, stretch);

    drawLegs(painter, physics);
    drawSpiderBody(painter, physics);
    drawEyes(painter, physics);

    painter.restore();
}

void SpiderRenderer::drawThread(QPainter &painter, const SpiderPhysics &physics) const {
    const QPointF top = physics.anchorPos();
    const QPointF bottom = physics.spinneretWorldPos();

    // Subtle organic curve when moving horizontally so the silk feels light and alive
    const double midX = (top.x() + bottom.x()) * 0.5;
    const double midY = (top.y() + bottom.y()) * 0.5;
    const double speedSag = std::clamp(-physics.velocity().x() * 0.018, -14.0, 14.0);
    const double idleSag = std::sin(physics.idleTime() * 1.45) * 1.8 * (physics.isDragging() ? 0.0 : 1.0);
    const QPointF ctrl(midX + speedSag + idleSag, midY);

    QPainterPath path;
    path.moveTo(top.x(), top.y() + 1.0);
    path.quadTo(ctrl, bottom);

    // Soft pale edge halo so the thread stays visible over dark app windows
    QPen haloPen(QColor(255, 255, 255, 92), 2.2, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(haloPen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(path);

    // Crisp translucent charcoal silk thread
    QPen silkPen(QColor(42, 46, 58, 190), 1.35, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(silkPen);
    painter.drawPath(path);

    // Tiny silk attachment bead right under the KDE top panel
    painter.setPen(QPen(QColor(255, 255, 255, 130), 0.9));
    painter.setBrush(QColor(46, 50, 62, 220));
    painter.drawEllipse(QPointF(top.x(), 2.2), 2.8, 2.2);
}

void SpiderRenderer::drawLegs(QPainter &painter, const SpiderPhysics &physics) const {
    const double t = physics.idleTime();
    const double excite = physics.excitement();
    const double dragFactor = physics.isDragging() ? 1.0 : 0.0;
    const double speed = std::clamp(physics.speed() / 650.0, 0.0, 1.0);
    const CrawlAnimMode crawlMode = physics.crawlAnimMode();
    const double crawlPhase = physics.crawlPhase();
    const double crawlFacing = physics.crawlFacing();

    // 4 pairs of graceful articulated 2-segment legs radiating from the waist/cephalothorax
    struct LegSpec {
        double startX, startY;
        double kneeX, kneeY;
        double footX, footY;
        double phase;
    };

    const LegSpec rightLegs[4] = {
        // Upper pair (wraps up alongside abdomen)
        {  7.2,  -1.5,  17.0, -10.5,  22.5,  -4.0, 0.0 },
        // Mid-upper pair
        {  8.0,   1.8,  20.0,  -4.2,  24.5,   4.5, 1.2 },
        // Mid-lower pair
        {  7.6,   5.2,  19.0,   3.0,  22.0,  12.2, 2.3 },
        // Lower pair (frames the face warmly)
        {  5.8,   8.0,  14.2,  10.8,  16.2,  18.8, 3.5 },
    };

    for (int i = 0; i < 4; ++i) {
        const auto &leg = rightLegs[i];
        auto drawWithGait = [&](double side) {
            double gaitKneeX = 0.0;
            double gaitKneeY = 0.0;
            double gaitFootX = 0.0;
            double gaitFootY = 0.0;

            if (crawlMode == CrawlAnimMode::WalkBar) {
                // Alternating spider walking stride along the menu bar edge
                const double offset = ((i % 2 == 0) ? 0.0 : 3.14159265) + (side < 0 ? 1.5707963 : 0.0);
                const double stride = std::sin(crawlPhase + offset);
                const double lift = std::max(0.0, std::cos(crawlPhase + offset));
                gaitKneeX = stride * 2.1 * crawlFacing;
                gaitFootX = stride * 3.4 * crawlFacing;
                gaitKneeY = -lift * 1.9;
                gaitFootY = -lift * 2.8;
            } else if (crawlMode == CrawlAnimMode::ClimbVertical) {
                // Alternating vertical pulling/rappelling motion along the silk thread
                const double offset = (i * 1.55) + (side < 0 ? 3.14159265 : 0.0);
                const double climbWave = std::sin(crawlPhase + offset);
                gaitKneeY = climbWave * 2.3;
                gaitFootY = climbWave * 3.6;
                gaitFootX = -std::abs(climbWave) * 1.2 * side;
            }

            const double twitchAmp = 1.0 + excite * 1.9 + dragFactor * 0.8;
            const double twitchRate = 2.0 + excite * 5.0;
            const double wave = std::sin(t * twitchRate + leg.phase * 1.4 + (side < 0 ? 0.8 : 0.0));
            const double splay = speed * 2.2 - dragFactor * 1.1;

            const QPointF start(leg.startX * side, leg.startY);
            const QPointF knee(
                (leg.kneeX + splay * 0.65) * side + gaitKneeX,
                leg.kneeY + wave * 1.15 * twitchAmp + gaitKneeY);
            const QPointF foot(
                (leg.footX + splay) * side + gaitFootX,
                leg.footY + wave * 2.0 * twitchAmp + (dragFactor * -1.4) + gaitFootY);

            QPainterPath p;
            p.moveTo(start);
            p.lineTo(knee);
            p.lineTo(foot);

            // Very subtle light outer stroke so legs read crisply on dark windows too
            painter.setPen(QPen(QColor(255, 255, 255, 58), 3.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(p);

            // Main leg stroke
            painter.setPen(QPen(legColor(), 2.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.drawPath(p);

            // Delicate top sheen
            painter.setPen(QPen(legHighlight(), 0.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.drawLine(start, knee);
        };

        drawWithGait(-1.0);
        drawWithGait( 1.0);
    }

    // Tiny friendly pedipalps near the face
    const double palpWave = std::sin(t * 2.6) * 0.7;
    for (double side : {-1.0, 1.0}) {
        QPainterPath palp;
        palp.moveTo(4.0 * side, 13.5);
        palp.quadTo(6.2 * side, 17.5, 3.6 * side, 19.6 + palpWave * side * 0.4);
        painter.setPen(QPen(bodyCharcoal(), 2.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawPath(palp);
    }
}

void SpiderRenderer::drawSpiderBody(QPainter &painter, const SpiderPhysics &physics) const {
    Q_UNUSED(physics);

    // Subtle soft ambient drop shadow underneath the body
    painter.setPen(Qt::NoPen);
    QRadialGradient shadowGrad(QPointF(1.2, 4.0), 18.0);
    shadowGrad.setColorAt(0.0, QColor(18, 20, 28, 52));
    shadowGrad.setColorAt(0.7, QColor(18, 20, 28, 18));
    shadowGrad.setColorAt(1.0, QColor(18, 20, 28, 0));
    painter.setBrush(shadowGrad);
    painter.drawEllipse(QPointF(1.2, 3.0), 16.5, 20.5);

    // Little spinneret nub at top where the silk thread connects
    painter.setPen(QPen(QColor(255, 255, 255, 80), 1.0));
    painter.setBrush(bodyDeep());
    painter.drawEllipse(QPointF(0.0, -15.6), 3.0, 2.4);

    // Abdomen (larger upper oval since the spider hangs upside-down)
    QRadialGradient abdGrad(QPointF(-3.8, -8.5), 16.0);
    abdGrad.setColorAt(0.0, bodyHighlight());
    abdGrad.setColorAt(0.55, bodyCharcoal());
    abdGrad.setColorAt(1.0, bodyDeep());

    painter.setPen(QPen(QColor(255, 255, 255, 60), 1.15));
    painter.setBrush(abdGrad);
    painter.drawEllipse(QPointF(0.0, -4.5), 11.4, 12.2);

    // Soft satin rim highlight on abdomen top-left
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 42));
    painter.save();
    painter.translate(-4.2, -9.2);
    painter.rotate(-26.0);
    painter.drawEllipse(QPointF(0.0, 0.0), 4.0, 2.2);
    painter.restore();

    // Very subtle matte chevron-like sheen dot (friendly minimal detail)
    painter.setBrush(QColor(255, 255, 255, 22));
    painter.drawEllipse(QPointF(-1.5, -1.5), 1.8, 1.3);

    // Head / cephalothorax (slightly smaller rounded lower dome facing forward)
    QRadialGradient headGrad(QPointF(-2.6, 5.5), 12.5);
    headGrad.setColorAt(0.0, QColor(74, 80, 96));
    headGrad.setColorAt(0.6, bodyCharcoal());
    headGrad.setColorAt(1.0, bodyDeep());

    painter.setPen(QPen(QColor(255, 255, 255, 60), 1.1));
    painter.setBrush(headGrad);
    painter.drawEllipse(QPointF(0.0, 8.6), 9.4, 8.0);

    // Subtle crisp inner edge ring to prevent harsh blending
    painter.setPen(QPen(rimLight(), 0.7));
    painter.setBrush(Qt::NoBrush);
    painter.drawArc(QRectF(-8.6, 1.4, 17.2, 14.4), 50 * 16, 110 * 16);
}

void SpiderRenderer::drawEyes(QPainter &painter, const SpiderPhysics &physics) const {
    const double blink = physics.blinkAmount();
    const double widen = 1.0 + physics.excitement() * 0.14;

    // Pupils glance gently toward cursor (when following) or movement direction
    double lookX = 0.0;
    double lookY = 0.0;
    if (physics.hasLookTarget()) {
        const QPointF delta = physics.lookTarget() - physics.renderedPos();
        const double len = std::hypot(delta.x(), delta.y());
        if (len > 1.0) {
            const double strength = std::min(1.0, len / 42.0);
            lookX = (delta.x() / len) * 1.25 * strength;
            lookY = (delta.y() / len) * 1.05 * strength;
        }
    } else {
        const double walkLookX = (physics.crawlAnimMode() == CrawlAnimMode::WalkBar)
            ? (physics.crawlFacing() * 0.9)
            : 0.0;
        lookX = std::clamp(physics.velocity().x() / 520.0 + walkLookX, -1.0, 1.0) * 1.15;
        lookY = std::clamp(physics.velocity().y() / 650.0, -1.0, 1.0) * 0.9;
    }

    const QPointF eyeCenters[2] = {
        QPointF(-3.6, 10.6),
        QPointF( 3.6, 10.6),
    };

    for (int i = 0; i < 2; ++i) {
        const QPointF c = eyeCenters[i];
        const double rX = 3.15 * widen;
        const double rY = std::max(0.45, 3.35 * widen * (1.0 - blink * 0.88));

        // Expressive warm-white sclera
        painter.setPen(QPen(QColor(18, 20, 26, 200), 0.7));
        painter.setBrush(QColor(250, 251, 254));
        painter.drawEllipse(c, rX, rY);

        if (blink < 0.72) {
            // Dark pupil
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(22, 24, 32));
            const double pR = 1.72;
            painter.drawEllipse(c + QPointF(lookX, lookY), pR, std::min(pR, rY * 0.85));

            // Glossy sparkle highlight
            painter.setBrush(QColor(255, 255, 255, 245));
            painter.drawEllipse(c + QPointF(lookX - 0.65, lookY - 0.68), 0.68, 0.68);
        }
    }

    // Two tiny secondary side eyes for unmistakable spider charm
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(240, 243, 250, 205));
    painter.drawEllipse(QPointF(-7.1, 8.8), 1.05, 1.05);
    painter.drawEllipse(QPointF( 7.1, 8.8), 1.05, 1.05);
}

QIcon SpiderRenderer::renderTrayIcon(int pixelSize) {
    QPixmap pixmap(pixelSize, pixelSize);
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);

    const double s = pixelSize / 48.0;
    p.scale(s, s);
    p.translate(24.0, 25.0);

    // Subtle thread line
    p.setPen(QPen(QColor(240, 244, 250, 210), 1.8, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(0.0, -25.0), QPointF(0.0, -10.0));

    // Light haloed silhouette so it reads cleanly on the dark KDE panel
    auto drawLegPair = [&](double y0, double kx, double ky, double fx, double fy) {
        for (double side : {-1.0, 1.0}) {
            QPainterPath path;
            path.moveTo(6.0 * side, y0);
            path.lineTo(kx * side, ky);
            path.lineTo(fx * side, fy);
            p.setPen(QPen(QColor(245, 247, 252, 235), 2.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
        }
    };

    drawLegPair(-3.0, 14.5, -10.0, 19.5, -5.0);
    drawLegPair( 1.0, 16.5,  -2.5, 20.5,  5.0);
    drawLegPair( 4.0, 15.0,   4.5, 17.5, 12.5);
    drawLegPair( 7.0, 11.5,  10.5, 13.0, 17.5);

    p.setPen(QPen(QColor(245, 247, 252, 240), 1.4));
    p.setBrush(QColor(34, 38, 48));
    p.drawEllipse(QPointF(0.0, -4.0), 8.5, 9.2);
    p.drawEllipse(QPointF(0.0,  6.5), 7.0, 6.2);

    // Bright little eyes
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255));
    p.drawEllipse(QPointF(-2.8, 7.6), 2.1, 2.2);
    p.drawEllipse(QPointF( 2.8, 7.6), 2.1, 2.2);

    p.end();
    return QIcon(pixmap);
}

} // namespace Spider
