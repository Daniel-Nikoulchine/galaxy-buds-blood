"""Exercise the compositor worker against a private Unix socket, never the desktop."""
import ctypes as c
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import threading
import time

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    os.environ.update(XDG_RUNTIME_DIR=tmp, HYPRLAND_INSTANCE_SIGNATURE="mock")
    path = root / "hypr/mock/.socket.sock"
    path.parent.mkdir(parents=True)
    server = socket.socket(socket.AF_UNIX)
    server.bind(str(path))
    server.listen()
    server.settimeout(4)
    stub = root / "stub.c"
    stub.write_text("""
#include <glib.h>
#include <string.h>
static int reloads;
void buds_hypr_reloaded(void) { ++reloads; }
int poll_reloads(void) { g_main_context_iteration(NULL, FALSE); return reloads; }
void media(const char *method) { (void)method; }
void desktop_event(int code) { (void)code; }
static GData *store;
guintptr buds_store_get(const char *key) { return (guintptr)g_datalist_get_data(&store, key); }
void buds_store_set(const char *key, guintptr value) { g_datalist_set_data(&store, key, (gpointer)value); }
static int reports;
static char busy[128];
void buds_hypr_result(const char *text) {
    ++reports;
    g_strlcpy(busy, text, sizeof busy);
}
int poll_report(void) { g_main_context_iteration(NULL, FALSE); return reports; }
const char *conflicts(void) { return busy; }
""")
    flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", "gio-2.0", "gio-unix-2.0"], text=True)
    so = root / "hypr.so"
    subprocess.run(["sh", "tests/blood-lib.sh", str(root / "lib"), "hypr"], check=True)
    subprocess.run(["clang", "-std=c23", "-shared", "-fPIC", str(stub), "-Wl,--whole-archive",
                    str(root / "lib/callbacks.a"), "-Wl,--no-whole-archive", "-lm",
                    "-o", str(so), *flags.split()], check=True)
    api = c.CDLL(str(so))
    api.conflicts.restype = c.c_char_p
    requests = []
    stop = threading.Event()
    entered = threading.Event()
    resume = threading.Event()

    def compositor():
        while not stop.is_set():
            conn, _ = server.accept()
            with conn:
                cmd = conn.recv(65536).decode()
                if not cmd:
                    continue
                requests.append(cmd)
                if cmd == "j/binds":
                    entered.set()
                    assert resume.wait(2)
                    reply = '[{"modmask":65,"key":"X"}]'
                elif cmd.startswith("[[BATCH]]"):
                    reply = "\n\n\n".join("ok" for _ in cmd.split(";"))
                elif cmd.startswith("/eval hl.bind") and 'F9' in cmd:
                    reply = "unsupported"
                else:
                    reply = "ok"
                conn.sendall(reply.encode())

    thread = threading.Thread(target=compositor, daemon=True)
    thread.start()
    def wait(n):
        until = time.monotonic() + 3
        while api.poll_report() < n:
            assert time.monotonic() < until, requests
            time.sleep(.002)

    plan = b"65\tnoise\tSUPER + SHIFT + N\n65\teq\tSUPER + SHIFT + E\n"
    api.buds_hypr_set(plan, 0)
    assert entered.wait(1) and not requests[1:]
    resume.set()
    wait(1)
    assert len(requests) == 2 and requests[1].startswith("[[BATCH]]") and requests[1].count("hl.bind") == 2
    api.buds_hypr_set(plan, 0)
    wait(2)
    assert len(requests) == 2
    api.buds_hypr_set(plan.replace(b"+ E", b"+ F9"), 0)
    wait(3)
    assert len(requests) == 6 and "hl.unbind" in requests[2] and " + E" in requests[2]
    assert requests[5].startswith("/keyword bind SUPER SHIFT, F9")
    api.buds_hypr_set(plan + b"65\ttouch\tSUPER + SHIFT + X\n", 1)
    wait(4)
    assert api.conflicts() == b"SUPER + SHIFT + X"
    assert len(requests) == 8 and " + X" not in requests[-1]
    # Changing what an active combination does frees it before it is bound again.
    api.buds_hypr_set(plan.replace(b"eq", b"touch"), 0)
    wait(5)
    assert len(requests) == 11 and requests[8].startswith("/eval hl.unbind") and "Action touch" in requests[10]
    # The same key twice: only the first one is bound.
    api.buds_hypr_set(plan.replace(b"eq", b"touch") + b"64\tanc\tSUPER + F1\n64\teq\tSUPER + f1\nbroken\n", 0)
    wait(6)
    assert api.conflicts() == b"SUPER + f1" and len(requests) == 13 and "Action anc" in requests[12]
    api.buds_hypr_set(b"", 0)
    api.buds_hypr_finish()
    assert len(requests) == 14 and requests[-1].count("hl.unbind") == 3

    # Events: a reload counts at the start of a line, also when it arrives in pieces.
    news = socket.socket(socket.AF_UNIX)
    news.bind(str(path.with_name(".socket2.sock")))
    news.listen()
    news.settimeout(4)
    def reloads(n, seconds=.6):
        until = time.monotonic() + seconds
        while time.monotonic() < until:
            api.poll_reloads()
            time.sleep(.002)
        assert api.poll_reloads() == n, (api.poll_reloads(), n)
    api.buds_hypr_watch()
    api.buds_hypr_watch()
    events, _ = news.accept()
    events.sendall(b"activewindow>>configreloaded\nconfigre")
    reloads(0)
    events.sendall(b"loaded>>\nworkspace>>2\n")
    reloads(1)
    events.sendall(b"window>>" + b"x" * 20000 + b"\nconfigreloaded>>\nconfigreloaded>>\n")
    reloads(2)
    # After a restart of the compositor the next start connects again.
    events.close()
    reloads(2)
    api.buds_hypr_watch()
    events, _ = news.accept()
    events.sendall(b"configreloaded>>\n")
    reloads(3)
    news.settimeout(.1)
    try:
        news.accept()
        raise AssertionError("a second connection for events")
    except TimeoutError:
        pass
    stop.set()
    with socket.socket(socket.AF_UNIX) as wake:
        wake.connect(str(path))
    thread.join(2)
    server.close()
    # Without a compositor nothing is bound and nobody waits.
    api.buds_hypr_set(plan, 0)
    wait(7)
    assert api.conflicts() == b""
    api.buds_hypr_finish()
    print("Hyprland: async, batch, unchanged, single edit, fallback, reload, conflict, events and teardown passed")
