"""Run under a private session bus and Xvfb via make desktop-test."""
import ctypes
import json
import os
import subprocess
import tempfile
import time
from gi.repository import Gio, GLib

assert os.environ.get("BUDS_TEST_BUS") == "private"
os.environ["DBUS_SYSTEM_BUS_ADDRESS"] = os.environ["DBUS_SESSION_BUS_ADDRESS"]
bus = Gio.bus_get_sync(Gio.BusType.SESSION)
watcher = "org.kde.StatusNotifierWatcher"
service = "io.github.blood.GalaxyBuds"
path = "/StatusNotifierItem"
registered = []
def register(conn, sender, obj, interface, method, params, invocation):
    registered.append(params.unpack()[0])
    invocation.return_value(None)

xml = f"""<node><interface name="{watcher}">
<method name="RegisterStatusNotifierItem"><arg type="s" direction="in"/></method>
</interface></node>"""
info = Gio.DBusNodeInfo.new_for_xml(xml)
bus.register_object("/StatusNotifierWatcher", info.interfaces[0], register, None, None)
Gio.bus_own_name_on_connection(bus, watcher, 0, None, None)
ctx = GLib.MainContext.default()

# Two MPRIS players on separate connections. Only the running one may react.
PLAYER = "org.mpris.MediaPlayer2"
player_xml = f"""<node><interface name="{PLAYER}.Player"><method name="PlayPause"/>
<property name="PlaybackStatus" type="s" access="read"/></interface></node>"""
pressed = []
def add_player(name, state):
    conn = Gio.DBusConnection.new_for_address_sync(
        os.environ["DBUS_SESSION_BUS_ADDRESS"],
        Gio.DBusConnectionFlags.AUTHENTICATION_CLIENT |
        Gio.DBusConnectionFlags.MESSAGE_BUS_CONNECTION, None, None)
    def pressed_key(c, sender, obj, interface, method, params, invocation):
        pressed.append((name, method))
        invocation.return_value(None)
    conn.register_object("/org/mpris/MediaPlayer2",
                         Gio.DBusNodeInfo.new_for_xml(player_xml).interfaces[0], pressed_key,
                         lambda *_: GLib.Variant("s", state), None)
    Gio.bus_own_name_on_connection(conn, f"{PLAYER}.{name}", 0, None, None)
    return conn
players = [add_player("aaa", "Paused"), add_player("bbb", "Playing")]

def call(method, params=None):
    return bus.call_sync(service, path, *method.rsplit(".", 1), params, None, 0, 2000, None).unpack()

def control(action):
    subprocess.run(["packaging/buds-control", action], check=True)

x11 = ctypes.CDLL("libX11.so.6")
x11.XOpenDisplay.restype = ctypes.c_void_p
x11.XDefaultRootWindow.argtypes = [ctypes.c_void_p]
x11.XDefaultRootWindow.restype = ctypes.c_ulong
x11.XQueryTree.argtypes = [ctypes.c_void_p, ctypes.c_ulong] + [ctypes.c_void_p] * 4
x11.XFetchName.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_void_p]
x11.XFree.argtypes = [ctypes.c_void_p]
display = x11.XOpenDisplay(None)
def windows():
    """Titles of the top level windows. A hidden application has none."""
    root, parent, count = ctypes.c_ulong(), ctypes.c_ulong(), ctypes.c_uint()
    children = ctypes.POINTER(ctypes.c_ulong)()
    x11.XQueryTree(display, x11.XDefaultRootWindow(display), ctypes.byref(root), ctypes.byref(parent),
                   ctypes.byref(children), ctypes.byref(count))
    titles = []
    for i in range(count.value):
        name = ctypes.c_char_p()
        if x11.XFetchName(display, children[i], ctypes.byref(name)) and name.value:
            titles.append(name.value.decode())
            x11.XFree(name)
    if children:
        x11.XFree(children)
    return titles

def wait_windows(open_):
    until = time.monotonic() + 5
    while bool(windows()) != open_ and time.monotonic() < until:
        ctx.iteration(False)
        time.sleep(.02)
    assert bool(windows()) == open_, windows()

def status():
    return json.loads(call(service + ".Status")[0])

with tempfile.TemporaryDirectory() as tmp:
    env = dict(os.environ, XDG_CONFIG_HOME=tmp, XDG_STATE_HOME=tmp)
    os.mkdir(os.path.join(tmp, "galaxy-buds-blood"))
    with open(os.path.join(tmp, "galaxy-buds-blood", "desktop.ini"), "w") as f:
        f.write("[Desktop]\nmiddle=4\ncompat=1\n")
    # Scripts in the configuration directory load on their own.
    os.mkdir(os.path.join(tmp, "galaxy-buds-blood", "scripts"))
    with open(os.path.join(tmp, "galaxy-buds-blood", "scripts", "auto.lua"), "w") as f:
        f.write("function on_status(s) if s.left then print('autoloaded') end end")
    script = os.path.join(tmp, "test.lua")
    with open(script, "w") as f:
        f.write("""
function on_raw(dir, data) seen = dir == 'in' and #data > 0 end
function on_packet(dir, id, data)
    if seen and dir == 'in' and #data > 0 then print('decoded', id) end
end
function on_status(s)
    if s.equalizer == 'clear' and s.noise == 'ambient' then command('off') end
end
""")
    args = ["./buds", "--script", script]
    decoded = subprocess.check_output(args + ["--decode", "Galaxy Buds2",
                                      "tests/fixtures/Buds2_rev10.bin"], env=env)
    assert b"decoded" in decoded, decoded
    # A script that keeps allocating is stopped, the program goes on.
    greedy = os.path.join(tmp, "greedy.lua")
    with open(greedy, "w") as f:
        f.write("t = {} while true do t[#t + 1] = string.rep('x' .. #t, 1000000) end")
    result = subprocess.run(["./buds", "--script", greedy, "--decode", "Galaxy Buds2",
                             "tests/fixtures/Buds2_rev10.bin"], env=env, capture_output=True, timeout=20)
    assert result.returncode == 1 and b"not enough memory" in result.stderr, result
    app = subprocess.Popen(args + ["--demo"], env=env)
    try:
        until = time.monotonic() + 8
        while not registered and time.monotonic() < until:
            ctx.iteration(False)
            time.sleep(.01)
        assert registered == [path], registered
        subprocess.run(["./buds"], env=env, check=True, timeout=3)
        assert app.poll() is None
        props = call("org.freedesktop.DBus.Properties.GetAll",
                     GLib.Variant("(s)", ("org.kde.StatusNotifierItem",)))[0]
        assert "83 %" in props["Title"] and props["Status"] == "Active"
        assert status()["noise"] == "anc"
        control("noise")
        assert status()["noise"] == "ambient"
        control("eq")
        assert status()["equalizer"] == "clear"
        until = time.monotonic() + 3
        while status()["noise"] != "off" and time.monotonic() < until:
            time.sleep(.02)
        assert status()["noise"] == "off"
        # The interface of the original, for its plasmoid and scripts.
        old, root = "me.timschneeberger.GalaxyBudsClient", "/me/timschneeberger/galaxybudsclient"
        def original(member, params=None, sub="Device"):
            obj = root + ("/device" if sub == "Device" else "")
            ctx.iteration(False)
            return bus.call_sync(old, obj, f"{old}.{sub}", member, params, None, 0, 4000, None).unpack()
        def prop(name):
            return bus.call_sync(old, root + "/device", "org.freedesktop.DBus.Properties", "Get",
                                 GLib.Variant("(ss)", (old + ".Device", name)), None, 0, 2000, None).unpack()[0]
        assert prop("BatteryLeft") == status()["left"] and prop("Model") == "Buds2", prop("Model")
        assert (prop("NoiseControlMode"), prop("WearStateLeft")) == ("Off", "Idle")
        assert "EqualizerToggle" in original("ListActions", None, "Application")[0]
        # Returns only after the device confirmed the new mode.
        original("SetNoiseControlMode", GLib.Variant("(s)", ("NoiseReduction",)))
        assert prop("NoiseControlMode") == "NoiseReduction"
        for bad in (("(s)", ("Loud",), "SetNoiseControlMode"), ("(i)", (99,), "SetAmbientSoundVolume")):
            try:
                original(bad[2], GLib.Variant(bad[0], bad[1]))
                raise AssertionError(bad)
            except GLib.Error as e:
                assert "InvalidArgument" in str(e), e
        original("SetNoiseControlMode", GLib.Variant("(s)", ("AmbientSound",)))
        original("SetAmbientSoundVolume", GLib.Variant("(i)", (1,)))
        assert prop("AmbientSoundVolume") == 1
        control("anc")
        assert status()["noise"] == "anc"
        control("ambient-up")
        assert status()["noise"] == "ambient"
        bus.call(service, path, "org.kde.StatusNotifierItem", "SecondaryActivate",
                 GLib.Variant("(ii)", (0, 0)), None, 0, 2000, None, None)
        until = time.monotonic() + 3
        while not pressed and time.monotonic() < until:
            ctx.iteration(False)
            time.sleep(.01)
        assert pressed == [("bbb", "PlayPause")], pressed
        wait_windows(True)
        control("hide")
        wait_windows(False)
        call("org.kde.StatusNotifierItem.Activate", GLib.Variant("(ii)", (0, 0)))
        wait_windows(True)
        control("quit")
        assert app.wait(timeout=3) == 0
    finally:
        if app.poll() is None:
            app.kill()
            app.wait()
