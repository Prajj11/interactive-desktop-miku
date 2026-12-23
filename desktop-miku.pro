QT += core gui widgets dbus
CONFIG += c++20 release
TARGET = desktop-miku
TEMPLATE = app
LIBS += -lLayerShellQtInterface
HEADERS += src/cursor_tracker.h src/motion.h src/art.h src/settings.h
SOURCES += src/main.cpp src/cursor_tracker.cpp src/art.cpp src/settings.cpp
