#include "settings.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <QSaveFile>
#include <QScreen>
#include <QSpinBox>
#include <QStandardPaths>

static QString startup() {
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) +
           "/autostart/desktop-miku.desktop";
}
Settings::Settings() {
    size = qBound(72, data.value("size", 120).toInt(), 240);
    speed = qBound(40, data.value("speed", 100).toInt(), 180);
    frequency = qBound(25, data.value("frequency", 100).toInt(), 200);
    sensitivity = qBound(25, data.value("sensitivity", 100).toInt(), 200);
    display = data.value("display").toString();
    sound = data.value("sound").toBool();
    mode = Mode(qBound(0, data.value("mode").toInt(), 5));
}
void Settings::save() {
    data.setValue("size", size);
    data.setValue("speed", speed);
    data.setValue("frequency", frequency);
    data.setValue("sensitivity", sensitivity);
    data.setValue("display", display);
    data.remove("top");
    data.setValue("sound", sound);
    data.setValue("mode", int(mode));
    data.sync();
}
void Settings::reset() {
    size = 120;
    speed = frequency = sensitivity = 100;
    mode = Roam;
    display.clear();
    sound = false;
    data.clear();
    QFile::remove(startup());
    save();
}
bool Settings::edit(QWidget *parent) {
    QDialog dlg(parent);
    dlg.setWindowTitle("Desktop Miku");
    QFormLayout form(&dlg);
    form.addRow(new QLabel("<h2 style='color:#13b69e'>Companion settings</h2>"));
    auto spin = [&](QString label, int value, int min, int max, QString unit = " %") {
        auto field = new QSpinBox;
        field->setRange(min, max);
        field->setValue(value);
        field->setSuffix(unit);
        form.addRow(label, field);
        return field;
    };
    auto scale = spin("Character size", size, 72, 240, " px");
    auto animation = spin("Animation speed", speed, 40, 180);
    auto moves = spin("Movement frequency", frequency, 25, 200);
    auto toss = spin("Throw sensitivity", sensitivity, 25, 200);
    QComboBox choice, monitor;
    choice.addItems(modes);
    choice.setCurrentIndex(mode);
    for (auto *s : qApp->screens())
        monitor.addItem(s->name());
    monitor.setCurrentText(display);
    form.addRow("Mode", &choice);
    form.addRow("Display", &monitor);
    form.addRow("Show / hide", new QLabel("Meta + Shift + M"));
    QCheckBox beep("System sound on click"), login("Launch at login");
    beep.setChecked(sound);
    login.setChecked(QFile::exists(startup()));
    form.addRow(&beep);
    form.addRow(&login);
    QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (!dlg.exec())
        return false;
    size = scale->value();
    speed = animation->value();
    frequency = moves->value();
    sensitivity = toss->value();
    display = monitor.currentText();
    mode = Mode(choice.currentIndex());
    sound = beep.isChecked();
    save();
    if (login.isChecked()) {
        QDir().mkpath(QFileInfo(startup()).absolutePath());
        QSaveFile f(startup());
        if (!f.open(QIODevice::WriteOnly) ||
            f.write(("[Desktop Entry]\nType=Application\nName=Desktop Miku\nExec=\"" +
                     qApp->applicationFilePath() + "\"\n")
                        .toUtf8()) < 0 ||
            !f.commit())
            QMessageBox::warning(parent, "Desktop Miku", "Could not save autostart entry.");
    } else
        QFile::remove(startup());
    return true;
}
