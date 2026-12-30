#!/bin/sh
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
mkdir "$dir/src"
cp src/routing.blood "$dir/src/"
cat > "$dir/src/main.blood" <<'BLOOD'
namespace buds

pub fn main() {
    provide { std.sys.SystemProcess } {
        assert route_audio("").is_empty()
        let routes = route_audio("11:22:33:44:55:66")
        assert routes.len() == 2
        restore_routes(mut routes)
        assert routes.is_empty()
        // The second pass fails to disconnect the right channel.
        let partial = route_audio("11:22:33:44:55:66")
        assert partial.len() == 1
        restore_routes(mut partial)
    }
}
BLOOD
cat > "$dir/package.blood" <<'BLOOD'
Package {
    name: "buds"
    version: "0.6.0"
    entry: "buds.main"
    caps: [.Process]
}
BLOOD
(cd "$dir" && blood build --dev -o test)
cat > "$dir/pw-link" <<'SCRIPT'
#!/bin/sh
case "$1" in
-Ii) printf ' 25 buds-spatial:in_L\n 26 buds-spatial:in_R\n 30 bluez_output.11_22_33_44_55_66.1:playback_FL\n 31 bluez_output.11_22_33_44_55_66.1:playback_FR\n';;
-Io) printf ' 20 buds-spatial:out_L\n 21 buds-spatial:out_R\n 41 My Player:L\n 42 My Player:R\n';;
-Il) printf '41 My Player:L\n 70  |-> 30 bluez_output.11_22_33_44_55_66.1:playback_FL\n42 My Player:R\n 71 |-> 31 bluez_output.11_22_33_44_55_66.1:playback_FR\n 72 |-> 40 bluez_output.00_00_00_00_00_00.1:playback_FR\n';;
*) echo "$@" >> "$log"
   if [ "$*" = "-d 42 31" ]; then
       if [ -e "$log.once" ]; then exit 1; fi
       touch "$log.once"
   fi;;
esac
SCRIPT
chmod +x "$dir/pw-link"
PATH="$dir:$PATH" log="$dir/log" "$dir/test"
diff - "$dir/log" <<'DATA'
20 30
41 25
-d 41 30
21 31
42 26
-d 42 31
41 30
42 31
-d 41 25
-d 20 30
-d 42 26
-d 21 31
20 30
41 25
-d 41 30
21 31
42 26
-d 42 31
-d 42 26
-d 21 31
41 30
-d 41 25
-d 20 30
DATA
