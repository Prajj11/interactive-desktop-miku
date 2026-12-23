#pragma once
#include "motion.h"
#include <QHash>
#include <QPainter>
struct Art {
    QHash<int, QImage> sheets;
    Art();
    void draw(QPainter &p, const Motion &m);
};
