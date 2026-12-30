#!/bin/sh
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
sh tests/blood-lib.sh "$dir" tools
clang -std=c23 -Wall -Wextra -Werror tests/tools.c native/tools.c native/i18n.c native/spatial.c $(pkg-config --cflags --libs gtk4-layer-shell-0 gtk4 json-glib-1.0 libpipewire-0.3) "$dir/callbacks.a" -lm -o "$dir/test"
cat > "$dir/curl" <<'SCRIPT'
#!/bin/sh
case "$*" in
*download/R177XXU0AYF1) printf 'fixture';;
*/firmware/Buds2) printf '%s' '[{"model":"Buds2","buildName":"R177XXU0AYF1"},{"model":"Buds2","buildName":"../danger"},{"model":"BudsPro","buildName":"MISMATCH"}]';;
*) exit 1;;
esac
SCRIPT
chmod +x "$dir/curl"
env -u WAYLAND_DISPLAY XDG_CURRENT_DESKTOP=generic xvfb-run -a dbus-run-session -- env PATH="$dir:$PATH" GTK_A11Y=none GDK_BACKEND=x11 GSK_RENDERER=cairo GDK_DISABLE=gl,vulkan G_DEBUG=fatal-criticals XDG_CONFIG_HOME="$dir/config" XDG_STATE_HOME="$dir/state" XDG_CACHE_HOME="$dir/cache" "$dir/test"
