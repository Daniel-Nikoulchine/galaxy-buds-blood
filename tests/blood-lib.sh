#!/bin/sh
# Link the same Blood callbacks into isolated GTK tests without the app entry point.
set -eu
mkdir -p "$1/src"
cp src/actions.blood "$1/src/"
if [ "$2" = tools ]; then
  for module in chart popup keybindings tools console devices audio spatial_ui i18n; do
    if [ -f "src/$module.blood" ]; then cp "src/$module.blood" "$1/src/"; fi
  done
  cp src/history.blood src/catalog.blood src/shortcuts.blood src/monitor.blood src/tracking.blood src/settings.blood src/translation.blood src/keybindings.blood "$1/src/"
else
  for module in compat storage tray; do
    if [ -f "src/$module.blood" ]; then cp "src/$module.blood" "$1/src/"; fi
  done
fi
cat > "$1/package.blood" <<'BLOOD'
Package {
    name: "buds"
    version: "0.6.1"
    caps: [.Env, .Fs]
    ffi: .Some { value: Ffi { symbols: ["buds_*", "lua_*", "luaL_*", "luaopen_*", "gtk_*", "g_*", "gdk_*", "cairo_*", "json_*", "desktop_event", "media", "pref", "levels", "keys_*", "action_*", "tools_action", "chart_*", "console_*", "hidden_open", "pair_open", "popup_*", "compat_*", "socket", "connect", "send", "recv", "close", "poll", "getsockopt", "sdp_*", "str2ba"] } }
}
BLOOD
(cd "$1" && blood build buds.dispatch_action --emit staticlib -o callbacks.a)
