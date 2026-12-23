#include "art.h"
#include <QPainterPath>
#include <QStandardPaths>

Art::Art() {
    QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/sprites/";
    for (int i = 0; i < poses.size(); ++i) {
        QImage img(root + poses[i] + ".png");
        if (!img.isNull() && img.width() % img.height() == 0)
            sheets.insert(i, img);
    }
}
void Art::draw(QPainter &p, const Motion &m) {
    const auto a = m.pose == Jump && !sheets.contains(Jump) ? Air : m.pose;
    const double t = m.time;
    if (sheets.contains(a)) {
        const auto &img = sheets[a];
        int h = img.height(), frame = int(t * 10) % (img.width() / h);
        p.save();
        if ((a == Walk || a == Run) && m.direction < 0) {
            p.translate(120, 0);
            p.scale(-1, 1);
        }
        p.drawImage(QRect(0, 0, 120, 120), img, QRect(frame * h, 0, h, h));
        p.restore();
        return;
    }
    const QColor ink("#281c43"), mint("#63f5d5"), cream("#fff2cf"), rose("#ff799a"), skin("#ffdac1");
    p.setRenderHint(QPainter::Antialiasing);
    auto pen = [&](QColor c, double w) {
        p.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    };
    auto oval = [&](double x, double y, double w, double h, QColor c, double stroke = 2) {
        pen(ink, stroke);
        if (!stroke)
            p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(QPointF(x, y), w, h);
    };
    auto line = [&](double x, double y, double X, double Y, QColor c, double w) {
        pen(c, w);
        p.drawLine(QPointF(x, y), QPointF(X, Y));
    };
    auto star = [&](double x, double y, double r) {
        QPolygonF poly;
        for (int i = 0; i < 10; i++) {
            double angle = i * .62831853 - 1.571, R = i % 2 ? r * .48 : r;
            poly << QPointF(x + R * cos(angle), y + R * sin(angle));
        }
        pen(ink, 1.6);
        p.setBrush(QColor("#ffcf50"));
        p.drawPolygon(poly);
    };
    bool dance = a == Groove, walk = a == Walk || a == Run, sit = a == Nap || a == Sit;
    double beat = sin(t * (a == Run ? 17
                           : dance  ? 8 + m.variant * 2
                                    : 10)),
           sway = sin(t * 3), step = walk ? beat * m.direction : 0;
    double bob = sit ? 13 : a == Land ? 7 : walk ? -4 * abs(beat) : dance ? -6 * abs(beat) : 1.4 * sway;
    p.translate(60, 60 + bob);
    if (dance)
        p.rotate(9 * beat);
    for (int d : {-1, 1}) {
        double x = d * (sit ? 16 : 10) + step * d * 10;
        double y = 54 - (sit ? 13 : std::max(0., step * d * 9)) - bob * (sit ? 0 : 1);
        if (a == Grab) {
            x += sway * 6;
            y = 55;
        }
        if (a == Air)
            y -= 7;
        line(d * 8, 30, x, y, ink, 11);
        line(d * 8, 32, x, y - 5, cream, 6);
        oval(x, y, 7, 4, mint);
    }
    oval(0, 25, 19, 14, ink);
    line(-14, 34, 14, 34, rose, 3);
    for (int d : {-1, 1}) {
        double y = (a == Stretch || a == Grab || (a == Wave && d == 1)) ? -9
                   : dance                                              ? 11 + d * beat * 20
                                                                        : 24 - step * d * 8;
        double x = d * (dance ? 32 : 25) + (a == Wave ? beat * 4 : 0);
        line(d * 10, 14, x, y, ink, 13);
        line(d * 10, 14, x, y, mint, 9);
        oval(x, y, 5, 5, skin);
    }
    oval(0, 17, 15, 14, mint);
    line(0, 12, 0, 28, ink, 2);
    star(7, 20, 5);
    p.translate(m.look * 2, 0);
    p.rotate(a == Nap ? 12 : a == Curious ? -10 : 2 * sway);
    // Asymmetrical violet bob, moon headphones and a star beret.
    oval(0, -14, 34, 31, QColor("#6642ad"));
    for (int d : {-1, 1})
        oval(d * 26 + sway * 2, 0, 9, 14, QColor("#9960dd"));
    oval(0, -10, 28, 23, skin);
    QPainterPath fringe;
    fringe.moveTo(-30, -9);
    fringe.cubicTo(-32, -52, 30, -54, 30, -9);
    fringe.quadTo(15, -13, 8, -23);
    fringe.quadTo(-1, -10, -13, -13);
    fringe.lineTo(-9, -20);
    fringe.quadTo(-19, -11, -30, -9);
    p.setBrush(QColor("#8850ce"));
    pen(ink, 2);
    p.drawPath(fringe);
    for (int d : {-1, 1}) {
        oval(d * 32, -9, 6, 11, ink);
        line(d * 33, -13, d * 33, -5, mint, 4);
        oval(d * 18, 1, 5, 2.5, rose, 0);
        double x = d * 12;
        if (a == Happy || a == Nap || a == Yawn || fmod(t + 1., 4.3) < .14) {
            double b = a == Happy ? -3 : 2;
            line(x - 4, -5, x, -5 + b, ink, 2.6);
            line(x, -5 + b, x + 4, -5, ink, 2.6);
        } else {
            oval(x, -6, 5, 7, ink, 0);
            oval(x + m.look * 2, -4, 3, 4, mint, 0);
            oval(x - 1 + m.look * 2, -9, 2, 2, Qt::white, 0);
            if (a == Annoyed)
                line(x - d * 5, -11, x + d * 5, -16, ink, 3);
        }
    }
    if (a == Yawn || a == Grab || a == Air || dance || a == Happy)
        oval(0, 4, 3, a == Yawn ? 5 : 3, rose, 1.5);
    else
        line(-2, 4, 2, 4, ink, 2);
    p.rotate(-12);
    oval(-3, -38, 26, 10, QColor("#392964"));
    line(-21, -33, 14, -33, mint, 3);
    star(-20, -37, 9);
    if (a == Happy || dance || a == Wave)
        star(40, -29 + sway * 4, 7);
    if (a == Nap) {
        pen(ink, 2);
        p.setFont(QFont("Sans", 11, QFont::Bold));
        p.drawText(QPointF(30, -29 + sway * 4), "zZ");
    }
}
