#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build=build/release
out=dist/linux
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --parallel 4
if [[ -e "$out" ]]; then
    [[ ! -e dist/linux.previous ]] || { echo "Move dist/linux.previous first"; exit 1; }
    mv "$out" dist/linux.previous
fi
cmake --install "$build" --prefix "$out"

# В Qt 6.4 Linux требует отдельной упаковки динамических зависимостей.
stage=$(mktemp -d)
mkdir -p "$stage/usr/plugins"
plugins=$(qtpaths6 --plugin-dir)
for plugin in platforms/libqxcb.so sqldrivers/libqsqlite.so tls/libqopensslbackend.so imageformats/libqsvg.so iconengines/libqsvgicon.so; do
    install -D "$plugins/$plugin" "$stage/usr/plugins/$plugin"
done
export APPIMAGE_EXTRACT_AND_RUN=1
linuxdeploy --appdir "$stage" --executable "$out/bin/DeployDemo" \
    --deploy-deps-only "$stage/usr/plugins" --desktop-file packaging/DeployDemo.desktop \
    --icon-file icons/app.svg
cp -a "$stage/usr/." "$out/"
printf '[Paths]\nPrefix=..\nPlugins=plugins\n' > "$out/bin/qt.conf"
echo "Ready: $out/bin/DeployDemo"
