#!/usr/bin/env bash
# Изолированный запуск под Ubuntu 24.04. Требуются bubblewrap и xvfb.
set -euo pipefail
app=$(realpath dist/linux)
args=(--ro-bind / / --dev /dev --proc /proc --tmpfs /opt --ro-bind "$app" /opt/app --bind "$PWD" /opt/results --chdir /opt/results)
for file in /usr/lib/x86_64-linux-gnu/libQt6*.so.*; do
    if [[ ! -L "$file" ]]; then
        args+=(--ro-bind /dev/null "$file")
    fi
done
args+=(--tmpfs /usr/lib/x86_64-linux-gnu/qt6 --unsetenv QT_PLUGIN_PATH --unsetenv LD_LIBRARY_PATH)
export QT_QPA_PLATFORM=xcb
xvfb-run -a bwrap "${args[@]}" /opt/app/bin/DeployDemo --check --shots
