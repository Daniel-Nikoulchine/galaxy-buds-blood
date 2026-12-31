#!/bin/sh
# Link the same Blood callbacks into isolated tests without the app entry point.
set -eu
mkdir -p "$1/src"
cp src/actions.blood "$1/src/"
if [ "$2" = tools ]; then
  for module in page chart popup keybindings tools console devices updates audio spatial_ui i18n \
    history catalog shortcuts monitor tracking settings translation held dbus theme media hypr; do
    cp "src/$module.blood" "$1/src/"
  done
elif [ "$2" = hypr ]; then
  cp src/held.blood src/hypr.blood "$1/src/"
elif [ "$2" = bus ]; then
  for module in held dbus theme media dialog; do
    cp "src/$module.blood" "$1/src/"
  done
else
  for module in compat storage tray held page; do
    cp "src/$module.blood" "$1/src/"
  done
fi
cat > "$1/package.blood" <<'BLOOD'
Package {
    name: "buds"
    version: "0.7.0"
    caps: [.Env, .Fs]
    ffi: .Some { value: Ffi { symbols: ["buds_*", "lua_*", "luaL_*", "luaopen_*", "g_*", "cairo_*", "json_*", "desktop_event", "media", "pref", "levels", "keys_*", "action_*", "tools_action", "chart_*", "console_*", "hidden_open", "pair_open", "popup_*", "compat_*", "socket", "connect", "send", "recv", "close", "poll", "getsockopt", "setsockopt", "sdp_*", "str2ba"] } }
}
BLOOD
(cd "$1" && blood build buds.dispatch_action --emit staticlib -o callbacks.a)
