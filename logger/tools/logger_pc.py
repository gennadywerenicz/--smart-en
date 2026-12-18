#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
LOGGER: laptop program.
Receives the log over USB CDC, writes it to a file, checks CRC16,
filters by type/ID, sensor plots, commands to the device,
charging-connector check instruction.

Install:  pip install pyserial matplotlib
Receive:      python logger_pc.py --port COM5 --out log1.csv
            python logger_pc.py --port /dev/ttyACM0 --out log1.csv
Analyse:     python logger_pc.py --analyze log1.csv
Plots:    python logger_pc.py --analyze log1.csv --plot
Command:    while receiving, type lines: DIAG ON / DIAG OFF /
            OBD 0C / DID 7E0 F190 / DTC 7E0 / STATUS
"""
import argparse, sys, threading, time
from collections import Counter, defaultdict

def crc16(s: str) -> int:
    crc = 0xFFFF
    for ch in s.encode():
        crc ^= ch << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc

def parse_line(line: str):
    """Line of the form t,TYPE,fields*CRC -> (t, TYPE, fields), or None if corrupted."""
    line = line.strip()
    if "*" not in line:
        return None
    body, crc_hex = line.rsplit("*", 1)
    try:
        if crc16(body) != int(crc_hex, 16):
            return None
    except ValueError:
        return None
    parts = body.split(",")
    if len(parts) < 2:
        return None
    return int(parts[0]), parts[1], parts[2:]

def receive(port, out_path, baud=115200):
    import serial
    ser = serial.Serial(port, baud, timeout=1)
    print(f"Connected to {port}, writing to {out_path}. Commands from the keyboard, Ctrl+C to stop.")
    stop = threading.Event()
    def sender():
        while not stop.is_set():
            try:
                cmd = input()
            except EOFError:
                return
            if cmd.strip():
                ser.write((cmd.strip() + "\n").encode())
    threading.Thread(target=sender, daemon=True).start()
    good = bad = 0
    with open(out_path, "a", encoding="utf-8") as f:
        try:
            while True:
                raw = ser.readline().decode(errors="ignore")
                if not raw.strip():
                    continue
                f.write(raw if raw.endswith("\n") else raw + "\n")
                f.flush()
                if parse_line(raw):
                    good += 1
                    print(raw.strip())
                else:
                    bad += 1
                    print(f"[corrupted line, CRC mismatch] {raw.strip()}")
        except KeyboardInterrupt:
            stop.set()
            print(f"\nStop. Good lines: {good}, corrupted: {bad}, file: {out_path}")

def analyze(path, plot=False, can_id=None):
    rows, bad = [], 0
    with open(path, encoding="utf-8", errors="ignore") as f:
        for line in f:
            p = parse_line(line)
            if p:
                rows.append(p)
            elif line.strip():
                bad += 1
    print(f"Lines: {len(rows)}, corrupted (CRC): {bad}")
    types = Counter(t for _, t, _ in rows)
    print("By type:", dict(types))
    can_ids = Counter()
    sens = []
    for t, typ, fields in rows:
        if typ == "CAN" and len(fields) >= 2:
            can_ids[(fields[0], fields[1])] += 1
        if typ == "SENS":
            sens.append((t, fields))
        if can_id and typ == "CAN" and len(fields) >= 2 and fields[1].upper() == can_id.upper():
            print(t, "CAN", fields)
    print("\nTop CAN IDs (bus, ID, frames):")
    for (bus, cid), n in can_ids.most_common(30):
        print(f"  bus {bus}  ID {cid}  {n}")
    if sens:
        def col(i):
            return [float(f[i]) for _, f in sens if len(f) > i and f[i] != "NA"]
        for name, i, unit in [("Battery current", 0, "A"), ("12 V", 1, "V"),
                              ("Temp.1", 2, "C"), ("Temp.2", 3, "C"),
                              ("Temp.3", 4, "C"), ("Vibration RMS", 5, "g")]:
            v = col(i)
            if v:
                print(f"{name}: min {min(v):.2f} max {max(v):.2f} {unit}, points {len(v)}")
    if plot:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        t0 = sens[0][0] if sens else 0
        for name, i in [("Battery current, A", 0), ("12 V", 1), ("Vibration, g", 5)]:
            pts = [((t - t0) / 1000, float(f[i])) for t, f in sens
                   if len(f) > i and f[i] != "NA"]
            if pts:
                plt.figure(figsize=(10, 3))
                plt.plot([p[0] for p in pts], [p[1] for p in pts])
                plt.title(name); plt.xlabel("sec"); plt.grid(True)
                fn = f"plot_{i}.png"; plt.savefig(fn); plt.close()
                print("Plot:", fn)
    connector_instruction()

def connector_instruction():
    print("""
=== CHARGING CONNECTOR CHECK ===
1. Charging finished, remove the connector from the socket.
2. Wait 30 seconds.
3. Touch the portable DS18B20 to the pins one by one, record the temperatures.
4. Difference between pins over 10 degrees - a pin is overheated, do not charge.
5. A pin is black, melted, smells burnt - the connector needs repair.
6. If you have a thermal camera, take a picture; the pins should be one colour.""")

if __name__ == "__main__":
    ap = argparse.ArgumentParser(description="LOGGER: log reception and analysis")
    ap.add_argument("--port", help="device COM port, e.g. COM5 or /dev/ttyACM0")
    ap.add_argument("--out", default="logger_log.csv")
    ap.add_argument("--analyze", help="log file to analyse")
    ap.add_argument("--plot", action="store_true")
    ap.add_argument("--can-id", help="show only frames with this ID, hex")
    a = ap.parse_args()
    if a.port:
        receive(a.port, a.out)
    elif a.analyze:
        analyze(a.analyze, a.plot, a.can_id)
    else:
        ap.print_help()
