#!/usr/bin/env python3
"""Local XWayland controls and evidence capture for SIGNAL / 47 playtests."""

import argparse
import ctypes as c
import os
from pathlib import Path
import re
import signal
import subprocess
import time


DEFAULT_BUILD = Path.home() / "Games/Signal47/Linux/Signal47/Binaries/Linux/Signal47"


def run(*args):
    return subprocess.check_output(args, text=True).strip()


def session_pid(session):
    pid = int((session / "pid").read_text())
    executable = (session / "build").read_text().strip()
    if os.readlink(f"/proc/{pid}/exe") != executable:
        raise RuntimeError("Spillprosessen samsvarer ikke med denne økten.")
    command_line = Path(f"/proc/{pid}/cmdline").read_bytes().split(b"\0")
    if os.fsencode(f"-UserDir={session / 'profile'}") not in command_line:
        raise RuntimeError("Spillprosessen bruker en annen profil.")
    return pid


def focused_window(pid):
    result = run("xprop", "-root", "_NET_ACTIVE_WINDOW")
    match = re.search(r"0x[0-9a-f]+", result)
    if match and match[0] != "0x0":
        window = match[0]
        owner = run("xprop", "-id", window, "_NET_WM_PID")
        if owner.endswith(f" = {pid}"):
            return window
    raise RuntimeError("Sett SIGNAL / 47-vinduet fra denne økten i forgrunnen.")


def function(library, name, result, *args):
    method = getattr(library, name)
    method.restype = result
    method.argtypes = args
    return method


def input_action(args):
    x11 = c.CDLL("libX11.so.6")
    xtest = c.CDLL("libXtst.so.6")
    display = function(x11, "XOpenDisplay", c.c_void_p, c.c_char_p)(None)
    if not display:
        raise RuntimeError("Kunne ikke åpne X11-displayet.")
    flush = function(x11, "XSync", c.c_int, c.c_void_p, c.c_int)
    close = function(x11, "XCloseDisplay", c.c_int, c.c_void_p)
    try:
        if args.action == "look":
            move = function(xtest, "XTestFakeRelativeMotionEvent", c.c_int,
                            c.c_void_p, c.c_int, c.c_int, c.c_ulong)
            move(display, args.dx, args.dy, 0)
            flush(display, 0)
            return
        if args.action == "key":
            symbol = function(x11, "XStringToKeysym", c.c_ulong, c.c_char_p)(args.key.encode())
            code = function(x11, "XKeysymToKeycode", c.c_uint8, c.c_void_p, c.c_ulong)(display, symbol)
            if not code:
                raise RuntimeError(f"Ukjent X11-tast: {args.key}")
            event_name = "XTestFakeKeyEvent"
        else:
            code = args.button
            event_name = "XTestFakeButtonEvent"
        event = function(xtest, event_name, c.c_int, c.c_void_p, c.c_uint, c.c_int, c.c_ulong)
        event(display, code, 1, 0)
        try:
            flush(display, 0)
            time.sleep(args.seconds if args.action == "key" else 0.08)
        finally:
            event(display, code, 0, 0)
            flush(display, 0)
    finally:
        close(display)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("session", type=Path, help="Fresh session directory under /tmp")
    subcommands = parser.add_subparsers(dest="action", required=True)
    start = subcommands.add_parser("start")
    start.add_argument("--build", type=Path, default=DEFAULT_BUILD, help="Packaged Linux executable")
    subcommands.add_parser("stop")
    shot = subcommands.add_parser("shot")
    shot.add_argument("name")
    key = subcommands.add_parser("key")
    key.add_argument("key", help="X11 keysym such as w, Escape or Return")
    key.add_argument("--seconds", type=float, default=0.12)
    look = subcommands.add_parser("look")
    look.add_argument("dx", type=int)
    look.add_argument("dy", type=int)
    click = subcommands.add_parser("click")
    click.add_argument("button", type=int, choices=(1, 2, 3), default=1, nargs="?")
    audio = subcommands.add_parser("audio")
    audio.add_argument("name")
    audio.add_argument("--source", required=True, help="Dedicated Pulse monitor name")
    audio.add_argument("--seconds", type=int, default=6)
    args = parser.parse_args()
    session = args.session.resolve()

    if args.action == "start":
        guard = Path(__file__).with_name("unreal_guard.py")
        subprocess.run(["python3", str(guard), "require-idle"], check=True)
        build = args.build.expanduser().resolve(strict=True)
        if not os.environ.get("DISPLAY"):
            parser.error("start requires an X11/XWayland display")
        session.mkdir(parents=True)
        (session / "build").write_text(str(build))
        with (session / "game.log").open("wb") as log:
            process = subprocess.Popen(
                [str(build), "Signal47", f"-UserDir={session / 'profile'}",
                 "-windowed", "-ResX=1280", "-ResY=720"],
                env={**os.environ, "SDL_VIDEODRIVER": "x11"}, cwd=build.parent,
                stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                start_new_session=True,
            )
        (session / "pid").write_text(str(process.pid))
        print(f"PID {process.pid}, logg: {session / 'game.log'}")
        return

    pid = session_pid(session)
    if args.action == "stop":
        os.kill(pid, signal.SIGTERM)
        return

    window = focused_window(pid)
    if args.action in {"shot", "audio"}:
        if not re.fullmatch(r"[a-zA-Z0-9_-]+", args.name):
            parser.error("use a simple evidence name")
        if args.action == "shot":
            target = session / f"{args.name}.png"
            capture = ["-f", "x11grab", "-window_id", str(int(window, 16)),
                       "-i", os.environ["DISPLAY"], "-frames:v", "1", "-threads", "1"]
        else:
            if not 1 <= args.seconds <= 30:
                parser.error("audio duration must be 1–30 seconds")
            target = session / f"{args.name}.wav"
            capture = ["-f", "pulse", "-i", args.source, "-t", str(args.seconds)]
        subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-n", *capture, str(target)],
                       check=True, timeout=45)
        print(target)
    else:
        if args.action == "key" and not 0 < args.seconds <= 5:
            parser.error("key duration must be greater than zero and at most five seconds")
        input_action(args)


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, subprocess.SubprocessError, ValueError) as exc:
        raise SystemExit(str(exc)) from exc
