#!/usr/bin/env python3
"""pinedra_idle.py - Every other program at the lowest priority while one of Pinedra's games runs, and
back afterwards (ports/launcher/pinedrad.sh starts it).

    pinedra_idle.py hold DAEMON_PID     every other program's threads into SCHED_IDLE
    pinedra_idle.py go                  those back to the class they had

A thread in Linux's SCHED_IDLE class gets a processor core only when no other thread wants it, and
does not take one from a running game. A daemon that wakes up on a timer keeps working, but only in
the time the game leaves. Measured with a shell daemon that took 15 to 19 % of a core, in a game
that kept both cores busy: 138 frames over 33 ms in 30 seconds with the daemon as it was, 3 with it
in SCHED_IDLE, 8 with it stopped.

Left as they are: the daemon and everything it started (the game, Pinedra Collection), MiSTer's main
program and everything it started (found by the command pipe it reads, or as a MiSTer* program at the
card's top: the main programs of ports that bring their own, and their games), init, the kernel's threads, programs in a real-time class or already in SCHED_IDLE,
the server of a FUSE file system (a game's files on an NTFS drive are read through it), and the system
programs of KEEP_NAMES (controllers plugged in or connecting, the network).

hold writes what it changed into /tmp/pinedra_idle: a first line "since TICKS" (when the first hold
ran, in clock ticks after the boot), then a line "PID START CLASS" for each program (START its own
start in ticks, which tells a process number used again apart). A second hold for the same game adds
what started since. Extra lines "z PID START TID THREAD_START CLASS" store the
original class of each changed Zaparoo service thread. go restores those threads individually and puts
every program the file lists back into its class, and every program in
SCHED_IDLE that started after the first hold (it inherited the class from one put there), then
removes the file (and the daemon's mark, /tmp/pinedra_idle.on). Both hold one lock (/tmp/pinedra_idle.lock): a go waits for a hold that has not
finished. Prints one line for the daemon's log.
"""
import fcntl
import os
import sys

STATE = "/tmp/pinedra_idle"
MARK = "/tmp/pinedra_idle.on"           # the daemon's, before it starts a hold: go removes it
LOCK = "/tmp/pinedra_idle.lock"
PF_KTHREAD = 0x00200000
# system programs that keep their pace though they take little: a controller plugged in or connecting over
# Bluetooth (udev, bluetoothd), the network a game plays online over (Wi-Fi's keys, the address's lease)
KEEP_NAMES = {"udevd", "systemd-udevd", "bluetoothd", "wpa_supplicant", "dhcpcd"}
SCHED_OTHER, SCHED_BATCH, SCHED_IDLE = 0, 3, 5


def procs():
    """{pid: (name, parent, flags, start, class)} of every process, from /proc/PID/stat."""
    out = {}
    for d in os.listdir("/proc"):
        if not d.isdigit():
            continue
        try:
            with open("/proc/%s/stat" % d, "rb") as f:
                s = f.read().decode("latin-1")
        except OSError:
            continue
        a, b = s.find("("), s.rfind(")")
        if a < 0 or b < a:
            continue
        f = s[b + 2:].split()           # f[k - 3] is field k: the parent 4, the flags 9, the start 22, the class 41
        try:
            out[int(d)] = (s[a + 1:b], int(f[1]), int(f[6]), int(f[19]), int(f[38]))
        except (IndexError, ValueError):
            continue
    return out


def opened(pid):
    """What the process holds open: "cmd" MiSTer's command pipe (a main program reads it), "fuse" a FUSE file
    system's device (its server)."""
    out = set()
    try:
        fds = os.listdir("/proc/%d/fd" % pid)
    except OSError:
        return out
    for fd in fds:
        try:
            t = os.readlink("/proc/%d/fd/%s" % (pid, fd))
        except OSError:
            continue
        if t == "/dev/MiSTer_cmd":
            out.add("cmd")
        elif t == "/dev/fuse":
            out.add("fuse")
    return out


def main_program(pid, holds):
    """MiSTer's main program, or one in its place: it reads the command pipe, or it is a MiSTer* program at the
    card's top (/media/fat/MiSTer, the main programs ports bring along: MiSTer_MVC2). Not by name alone: a
    daemon's script may be called MiSTer_SAM_MCP."""
    if "cmd" in holds:
        return True
    try:
        exe = os.readlink("/proc/%d/exe" % pid)
    except OSError:
        return False
    return os.path.dirname(exe) == "/media/fat" and os.path.basename(exe).startswith("MiSTer")


def spared(ps, daemon, fds):
    """The processes left as they are: init, the system programs of KEEP_NAMES, FUSE servers, and the daemon and
    the main programs with everything they started."""
    roots = {daemon} | {p for p in ps if main_program(p, fds.get(p, ()))}
    keep = {1} | {p for p, v in ps.items() if v[0] in KEEP_NAMES} | {p for p in ps if "fuse" in fds.get(p, ())}
    for p in ps:
        q = p
        for _ in range(64):
            if q in roots:
                keep.add(p)
                break
            if q not in ps or q <= 1:
                break
            q = ps[q][1]
    return keep


def set_class(pid, cls):
    """Every thread of the process into the class; how many."""
    try:
        tids = os.listdir("/proc/%d/task" % pid)
    except OSError:
        return 0
    n = 0
    for t in tids:
        try:
            os.sched_setscheduler(int(t), cls, os.sched_param(0))
            n += 1
        except OSError:
            pass
    return n


def zaparoo_pid():
    """Only the running Zaparoo Core service. Never target the MiSTer_Zaparoo frontend."""
    try:
        with open("/tmp/zaparoo/core.pid") as f:
            pid = int(f.read().strip())   # written without a newline on some versions
        if pid > 1:
            exe = os.readlink("/proc/%d/exe" % pid)
            with open("/proc/%d/cmdline" % pid, "rb") as f:
                args = f.read().split(b"\0")
            if (os.path.dirname(exe) == "/media/fat/zaparoo"
                    and os.path.basename(exe).split(".")[0] == "zaparoo"
                    and args[1:3] == [b"-service", b"exec"]):
                return pid
    except (OSError, ValueError):
        pass
    return None


def zaparoo_threads(pid, start, workers, restore=False):
    """The leader can already be IDLE even when the busy reader threads are OTHER.
    Preserve separate classes and guard both process and thread IDs against reuse."""
    root = "/proc/%d/task" % pid
    try:
        tids = os.listdir(root)
    except OSError:
        return 0
    changed = 0
    for tid in tids:
        try:
            with open("%s/%s/stat" % (root, tid), "rb") as f:
                fields = f.read().rsplit(b") ", 1)[1].split()
            key = (pid, start, int(tid), int(fields[19]))
            cls = os.sched_getscheduler(int(tid))
            if restore:
                target = workers.get(key)
                if cls != SCHED_IDLE or target not in (SCHED_OTHER, SCHED_BATCH):
                    continue
            else:
                if cls not in (SCHED_OTHER, SCHED_BATCH):
                    continue
                target = SCHED_IDLE
            os.sched_setscheduler(int(tid), target, os.sched_param(0))
            if not restore:
                workers.setdefault(key, cls)
            changed += 1
        except (OSError, ValueError, IndexError):
            continue
    return changed


def read_state():
    since, rec, workers = None, {}, {}
    try:
        with open(STATE) as f:
            for line in f:
                w = line.split()
                if len(w) == 2 and w[0] == "since":
                    since = int(w[1])
                elif len(w) == 6 and w[0] == "z":
                    workers[tuple(map(int, w[1:5]))] = int(w[5])
                elif len(w) == 3:
                    rec[int(w[0])] = (int(w[1]), int(w[2]))
    except (OSError, ValueError):
        pass
    return since, rec, workers


def write_state(since, rec, workers):
    with open(STATE + ".new", "w") as f:
        f.write("since %d\n" % since)
        for p, (start, cls) in sorted(rec.items()):
            f.write("%d %d %d\n" % (p, start, cls))
        for key, cls in sorted(workers.items()):
            f.write("z %d %d %d %d %d\n" % (*key, cls))
    os.rename(STATE + ".new", STATE)


def hold(daemon):
    ps = procs()
    keep = spared(ps, daemon, {p: opened(p) for p in ps})
    since, rec, workers = read_state()
    if since is None:
        with open("/proc/uptime") as f:
            since = int(float(f.read().split()[0]) * os.sysconf("SC_CLK_TCK")) - 1
    service = zaparoo_pid()
    threads = 0
    for p, (name, parent, flags, start, cls) in ps.items():
        if p in keep or flags & PF_KTHREAD:
            continue
        if p == service and p not in rec:
            threads += zaparoo_threads(p, start, workers)
            continue
        if cls not in (SCHED_OTHER, SCHED_BATCH):
            continue
        n = set_class(p, SCHED_IDLE)
        if n:
            rec[p] = (start, cls)
            threads += n
    write_state(since, rec, workers)
    return "%d other programs at the lowest priority while the game runs (pinedra_idle.py, %d threads now)" % (
        len(rec) + bool(workers), threads)


def go():
    since, rec, workers = read_state()
    for f in (STATE, MARK):
        try:
            os.remove(f)
        except OSError:
            pass
    if since is None and not rec and not workers:
        return ""
    ps = procs()
    back = 0
    # The PID file can disappear during shutdown. Match the saved process identity.
    services = {p for p, start, _, _ in workers if p in ps and ps[p][3] == start}
    for service in services:
        back += zaparoo_threads(service, ps[service][3], workers, restore=True) > 0
    for p, (start, cls) in rec.items():
        v = ps.get(p)
        if v and v[3] == start and set_class(p, cls):
            back += 1
    for p, (name, parent, flags, start, cls) in ps.items():
        if (p not in services and p not in rec and cls == SCHED_IDLE
                and since is not None and start >= since and not flags & PF_KTHREAD):
            back += set_class(p, SCHED_OTHER) > 0
    return "%d other programs back to their priority (pinedra_idle.py)" % back


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "hold" and sys.argv[2].isdigit():
        what = lambda: hold(int(sys.argv[2]))
    elif len(sys.argv) in (2, 3) and sys.argv[1] == "go":      # (the daemon passes its number to both)
        what = go
    else:
        sys.stderr.write(__doc__)
        return 2
    with open(LOCK, "w") as lk:
        fcntl.flock(lk, fcntl.LOCK_EX)
        line = what()
    if line:
        print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
