#pragma once

#include <QIcon>

class QPainter;

namespace Spider {

class SpiderPhysics;

class SpiderRenderer {
public:
    SpiderRenderer() = default;

    // Draws the hanging silk thread, top anchor knot, soft shadow, and friendly spider
    void draw(QPainter &painter, const SpiderPhysics &physics) const;

    // Generates a crisp local vector icon for the KDE system tray (StatusNotifierItem)
    static QIcon renderTrayIcon(int pixelSize = 64);

private:
    void drawThread(QPainter &painter, const SpiderPhysics &physics) const;
    void drawSpiderBody(QPainter &painter, const SpiderPhysics &physics) const;
    void drawLegs(QPainter &painter, const SpiderPhysics &physics) const;
    void drawEyes(QPainter &painter, const SpiderPhysics &physics) const;
};

} // namespace Spider
