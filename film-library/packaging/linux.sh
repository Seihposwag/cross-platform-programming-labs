#!/usr/bin/env bash
# Комплект Ubuntu 24.04 x86-64 с динамическими библиотеками Qt.
set -eu
build=${1:-build}
dest="$build/dist/linux"
cmake --install "$build" --prefix "$dest"
cd "$dest"
mkdir -p plugins/{imageformats,iconengines,platforms,sqldrivers,tls} lib
d=/usr/lib/x86_64-linux-gnu
for f in imageformats/libq{jpeg,svg} iconengines/libqsvgicon platforms/libqxcb sqldrivers/libqsqlite tls/libqopensslbackend; do
    cp "$d/qt6/plugins/$f.so" "plugins/$f.so"
done
for f in Core Gui Widgets Sql Network Svg XcbQpa OpenGL DBus; do
    cp -L "$d/libQt6$f.so.6" lib/
done
cp /usr/share/common-licenses/{LGPL-3,GPL-3} .
cp /usr/share/doc/libqt6core6t64/copyright Qt-Copyright.txt
