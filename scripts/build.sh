#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
if command -v qmake6 >/dev/null && command -v g++ >/dev/null; then
    (cd build && qmake6 ../desktop-miku.pro && make -j2)
    g++ -std=c++20 -fPIC tests/motion.cpp $(pkg-config --cflags --libs Qt6Core) -o build/check
    build/check
elif [[ -x build/sys/usr/bin/g++ ]]; then
    # Local Fedora toolchain extracted into the ignored build directory.
    u="$PWD/build/sys/usr"
    export PATH="$u/bin:$PATH" LIBRARY_PATH="$u/lib64"
    export CPLUS_INCLUDE_PATH="$u/include/qt6:$u/include/qt6/QtCore:$u/include/qt6/QtWidgets:$u/include/qt6/QtDBus:$u/include/qt6/QtGui"
    "$u/lib64/qt6/libexec/moc" src/cursor_tracker.h -o build/moc.cpp
    g++ -idirafter "$u/include" -std=c++20 -O2 -Wall -fPIC src/*.cpp build/moc.cpp \
        -o build/desktop-miku -l:libLayerShellQtInterface.so.6 -l:libQt6Widgets.so.6 \
        -l:libQt6Gui.so.6 -l:libQt6DBus.so.6 -l:libQt6Core.so.6
    g++ -idirafter "$u/include" -std=c++20 -fPIC tests/motion.cpp -l:libQt6Core.so.6 -o build/check
    build/check
else
    echo "Install gcc-c++ make qt6-qtbase-devel layer-shell-qt-devel using dnf." >&2
    exit 1
fi
(cd build && QT_QPA_PLATFORM=offscreen ./desktop-miku --preview)
