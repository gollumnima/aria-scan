#!/usr/bin/env python3
"""Continuously record ESP32 serial output and PMS5003T readings locally."""

import argparse
import csv
from datetime import datetime
import fcntl
import os
from pathlib import Path
import re
import signal
import threading

import serial

ROOT = Path(__file__).resolve().parents[1]
ANSI = re.compile(r"\x1b\[[0-?]*[ -/]*[@-~]")
READING = re.compile(
    r"PMS5003T: (?P<warmup>WARMUP )?"
    r"PM2\.5=(?P<pm25>[\d.]+) ug/m3 \| PM1\.0=(?P<pm1>[\d.]+)"
    r" \| PM10=(?P<pm10>[\d.]+)"
    r"(?: \| T=(?P<temperature>-?[\d.]+) C \| RH=(?P<humidity>[\d.]+)%)?"
)
FIELDS = ["timestamp", "port", "warmup", "pm25_ug_m3", "pm1_ug_m3",
          "pm10_ug_m3", "temperature_c", "humidity_pct"]


def save_line(directory, port, line):
    now = datetime.now().astimezone()
    stamp, day = now.isoformat(timespec="milliseconds"), now.date().isoformat()
    with (directory / f"serial-{day}.log").open("a", encoding="utf-8") as stream:
        stream.write(f"{stamp} {line}\n")
    match = READING.search(line)
    if not match:
        return
    csv_path = directory / f"measurements-{day}.csv"
    needs_header = not csv_path.exists() or csv_path.stat().st_size == 0
    with csv_path.open("a", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream)
        if needs_header:
            writer.writerow(FIELDS)
        writer.writerow([
            stamp, port, bool(match["warmup"]), match["pm25"], match["pm1"],
            match["pm10"], match["temperature"] or "", match["humidity"] or "",
        ])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="/dev/cu.usbmodem101")
    parser.add_argument("--output", type=Path, default=ROOT / "log")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    stop = threading.Event()
    for sig in (signal.SIGINT, signal.SIGTERM):
        signal.signal(sig, lambda *_: stop.set())

    # The lock is released by the OS even after a crash; stale PID files are harmless.
    with (args.output / "recorder.lock").open("a") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise SystemExit("A recorder is already running for this log directory.")
        pid_path = args.output / "recorder.pid"
        pid_path.write_text(str(os.getpid()) + "\n")
        try:
            while not stop.is_set():
                try:
                    # Open without toggling the board's reset/boot control signals.
                    with serial.Serial(port=None, baudrate=115200, timeout=1,
                                       exclusive=True) as connection:
                        connection.dtr = False
                        connection.rts = False
                        connection.port = args.port
                        connection.open()
                        save_line(args.output, args.port, f"[recorder] connected to {args.port}")
                        pending = bytearray()
                        while not stop.is_set():
                            chunk = connection.read(connection.in_waiting or 1)
                            pending.extend(chunk)
                            while b"\n" in pending:
                                raw, _, pending = pending.partition(b"\n")
                                line = ANSI.sub("", raw.decode("utf-8", errors="replace")).strip()
                                if line:
                                    save_line(args.output, args.port, line)
                            if len(pending) > 16384:
                                pending.clear()
                except (serial.SerialException, OSError) as exc:
                    save_line(args.output, args.port, f"[recorder] disconnected: {exc}; retrying in 3s")
                    stop.wait(3)
        finally:
            save_line(args.output, args.port, "[recorder] stopped")
            pid_path.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
