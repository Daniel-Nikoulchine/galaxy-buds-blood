#!/bin/sh
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
sh tests/blood-lib.sh "$dir" tools
python3 tools/pack_languages.py "$dir"
clang -I"$dir" -std=c23 -Wall -Wextra -Werror tests/tools.c native/tools.c native/i18n.c native/spatial.c $(pkg-config --cflags --libs gio-2.0 gio-unix-2.0 cairo json-glib-1.0 libpipewire-0.3) "$dir/callbacks.a" -lm -o "$dir/test"
cat > "$dir/curl" <<'SCRIPT'
#!/bin/sh
echo "$*" >> "$XDG_CACHE_HOME/../requests"
case "$*" in
*download/R177XXU0AYF1) printf 'fixture';;
*/firmware/Buds2) printf '%s' '[{"model":"Buds2","buildName":"R177XXU0AYF1"},{"model":"Buds2","buildName":"../danger"},{"model":"BudsPro","buildName":"MISMATCH"}]';;
*) exit 1;;
esac
SCRIPT
chmod +x "$dir/curl"
mkdir -p "$dir/cache"
env -u WAYLAND_DISPLAY -u DISPLAY XDG_CURRENT_DESKTOP=generic dbus-run-session -- env PATH="$dir:$PATH" G_DEBUG=fatal-criticals XDG_CONFIG_HOME="$dir/config" XDG_STATE_HOME="$dir/state" XDG_CACHE_HOME="$dir/cache" "$dir/test"
test "$(grep -c /firmware/ "$dir/requests")" = 2
sh tests/blood-lib.sh "$dir/bus" bus
clang -std=c23 -Wall -Wextra -Werror tests/bus.c $(pkg-config --cflags --libs gio-2.0) "$dir/bus/callbacks.a" -lm -o "$dir/bus/test"
dbus-run-session -- env G_DEBUG=fatal-criticals "$dir/bus/test"
python3 tests/hypr.py
clang -std=c23 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections tests/window.c native/linux.c $(pkg-config --cflags --libs gio-2.0) -o "$dir/window"
"$dir/window"
