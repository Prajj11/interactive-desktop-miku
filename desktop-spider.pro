QT       += core gui widgets

CONFIG   += c++20 release
TARGET    = desktop-spider
TEMPLATE  = app

INCLUDEPATH += src
LIBS        += -lLayerShellQtInterface

HEADERS += \
    src/capability.h \
    src/settings.h \
    src/physics.h \
    src/spider_renderer.h \
    src/spider_window.h \
    src/tray_controller.h

SOURCES += \
    src/main.cpp \
    src/settings.cpp \
    src/physics.cpp \
    src/spider_renderer.cpp \
    src/spider_window.cpp \
    src/tray_controller.cpp

# Output compiled binary cleanly into build/
DESTDIR = $$PWD/build
OBJECTS_DIR = $$PWD/build/obj
MOC_DIR = $$PWD/build/moc
