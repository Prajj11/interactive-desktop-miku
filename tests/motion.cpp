#include "../src/motion.h"
#include <cassert>
int main() {
    Motion m;
    QPointF limit(800, 500), ballLimit(896, 596);
    auto advance = [&](int frames) {
        while (frames--) {
            m.tick(.016, limit, ballLimit, 120);
            assert(m.pet.p.x() >= 0 && m.pet.p.x() <= 800);
            assert(m.pet.p.y() >= 0 && m.pet.p.y() <= 500);
        }
    };
    m.mode = Stay;
    m.pet = {{40, 390}, {-900, 1600}};
    advance(100);
    assert(m.pet.p.y() == 0);
    m.mode = Follow;
    m.tracking = true;
    m.target = {750, 200};
    m.act(Idle);
    advance(500);
    assert(m.pet.p.x() > 600 && m.pose == Curious);
    m.mode = Play;
    m.ball.p = {200, 0};
    for (int i = 0; i < 400 && m.ball.v.isNull(); ++i)
        advance(1);
    assert(m.ball.v.y() > 0 && m.pose == Happy);
    m.mode = Dance;
    m.act(Idle);
    advance(1);
    assert(m.pose == Groove);
    m.mode = Sleep;
    advance(150);
    assert(m.pose == Nap);
    m.mode = Roam;
    m.wake();
    advance(8000);
    assert(m.pose == Nap);
}
