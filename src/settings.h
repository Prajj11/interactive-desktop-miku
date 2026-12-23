#pragma once
#include "motion.h"
#include <QSettings>
#include <QWidget>
struct Settings {
    QSettings data;
    int size = 120, speed = 100, frequency = 100, sensitivity = 100;
    bool sound = false;
    QString display;
    Mode mode = Roam;
    Settings();
    void save();
    bool edit(QWidget *parent = nullptr);
    void reset();
};
