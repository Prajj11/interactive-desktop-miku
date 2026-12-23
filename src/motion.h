#pragma once
#include <QPointF>
#include <QRandomGenerator>
#include <QStringList>
#include <cmath>

enum Mode { Roam, Follow, Stay, Play, Dance, Sleep };
inline const QStringList modes{"Free Roam", "Follow Cursor", "Stay Here",
                               "Play Mode", "Dance Mode",    "Sleep Mode"};
enum Pose {
    Idle,
    Walk,
    Run,
    Happy,
    Wave,
    Stretch,
    Yawn,
    Sit,
    Nap,
    Groove,
    Grab,
    Air,
    Land,
    Annoyed,
    Curious,
    Jump
};
inline const QStringList poses{"idle",  "walk",  "run",  "happy", "wave", "stretch", "yawn",   "sit",
                               "sleep", "dance", "grab", "air",   "land", "annoyed", "curious","jump"};

// Coordinates in logical pixels from the lower left, positive y upwards.
struct Body {
    QPointF p, v;
    void bound(QPointF limit) {
        for (int i = 0; i < 2; i++) {
            auto &x = i ? p.ry() : p.rx();
            auto &speed = i ? v.ry() : v.rx();
            double max = i ? limit.y() : limit.x();
            if (x < 0 || x > max) {
                x = std::clamp(x, 0., max);
                speed *= -.42;
            }
        }
    }
    void fall(double dt, QPointF limit, bool bounce) {
        v.ry() -= 1450 * dt;
        p += v * dt;
        bound(limit);
        if (p.y() == 0) {
            if (!bounce || v.y() < 42)
                v.setY(0);
            v.rx() *= std::exp(-6 * dt);
            if (!bounce || std::abs(v.x()) < 3)
                v.setX(0);
        }
    }
};
struct Motion {
    Body pet, ball;
    Mode mode = Roam;
    Pose pose = Idle;
    double time = 0, remaining = 0, quiet = 0, look = 0, rate = 1, frequency = 1;
    int direction = 1, variant = 0;
    bool dragging = false, holdingBall = false;
    QPointF target;
    bool tracking = false;
    static int random(int n) { return QRandomGenerator::global()->bounded(n); }
    void act(Pose next, double duration = 0) {
        pose = next;
        remaining = duration;
    }
    void wake() {
        quiet = 0;
        if (pose == Nap)
            act(Stretch, 1);
    }
    void tick(double dt, QPointF limit, QPointF ballLimit, double size) {
        time += dt * rate;
        quiet += dt;
        if (mode == Play && !holdingBall)
            ball.fall(dt, ballLimit, true);
        if (dragging)
            return;
        if (pet.p.y() > 0 || pet.v.y() != 0) {
            pet.fall(dt, limit, false);
            if (pet.p.y() == 0)
                act(Land, .22);
            else
                act(pet.v.y() > 0 ? Jump : Air);
            return;
        }
        if ((remaining -= dt * rate) > 0 && pose != Walk && pose != Run)
            return;
        if (mode == Sleep || (quiet > 100 && (mode == Roam || mode == Stay))) {
            if (pose != Nap && pose != Yawn)
                act(Yawn, 1.6);
            else
                act(Nap);
            return;
        }
        if (mode == Dance) {
            act(Groove);
            return;
        }
        if (mode == Play || mode == Follow) {
            if (mode == Follow && !tracking) {
                act(Idle);
                return;
            }
            double dx = (mode == Play ? ball.p.x() + 12 : target.x()) - pet.p.x() - size / 2;
            look = std::clamp(dx / size, -1., 1.);
            if (std::abs(dx) < size * .53) {
                if (mode == Play && !holdingBall && ball.p.y() < size * .6) {
                    ball.v = {double(dx > 0 ? 360 : -360), 520};
                    act(Happy, .55);
                } else
                    act(Curious);
                return;
            }
            direction = dx > 0 ? 1 : -1;
            act(std::abs(dx) > size * 2 ? Run : Walk);
        } else if (remaining <= 0) {
            direction = random(2) ? 1 : -1;
            look = direction * .4;
            int choice = random(12);
            if (mode == Roam && choice < 5)
                act(choice == 0 ? Run : Walk, 1 + random(3));
            else if (choice == 5) {
                pet.v.setY(445);
                act(pet.v.y() > 0 ? Jump : Air);
            } else if (choice < 10)
                act(Pose(Wave + random(4)), 2);
            else
                act(Idle, (3 + random(6)) / frequency);
        }
        if (pose == Walk || pose == Run) {
            pet.p.rx() += direction * (pose == Run ? 195 : 67) * rate * dt;
            pet.bound(limit);
            if (pet.p.x() == 0 || pet.p.x() == limit.x())
                direction *= -1;
        }
    }
};
