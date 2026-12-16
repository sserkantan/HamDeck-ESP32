#!/usr/bin/env python3
"""Validate Code/cevrimler.csv (Turkish nets list read by 63_yarismalar.ino).

Checks: strict UTF-8, exact header, column count per row, days (1..7, ';' separated),
time (HH:MM or empty = all day), duration (5..1440 or empty), non-empty name and source,
row count within firmware NT_MAX (48). Warns when folded fields exceed the firmware buffers.
"""
import csv
import re
import sys
from pathlib import Path

HEADER = ["name", "days", "time", "duration_min", "where", "mode", "tone", "callsign", "organizer", "city", "note", "source"]
NT_MAX = 48
LIMITS = {"name": 37, "where": 25, "callsign": 11, "tone": 7}


def main() -> int:
    path = Path(__file__).resolve().parent.parent / "Code" / "cevrimler.csv"
    text = path.read_bytes().decode("utf-8", errors="strict")
    rows = list(csv.reader(text.splitlines()))
    errors, warnings = [], []
    if not rows or rows[0] != HEADER:
        errors.append("header must be: " + ",".join(HEADER))
    body = rows[1:]
    if len(body) > NT_MAX:
        errors.append(f"{len(body)} rows, firmware reads at most {NT_MAX}")
    for n, r in enumerate(body, start=2):
        if len(r) != len(HEADER):
            errors.append(f"line {n}: {len(r)} columns, expected {len(HEADER)}")
            continue
        row = dict(zip(HEADER, r))
        if not row["name"].strip():
            errors.append(f"line {n}: empty name")
        if not re.fullmatch(r"[1-7](;[1-7])*", row["days"]):
            errors.append(f"line {n}: days '{row['days']}' (1 = Monday ... 7 = Sunday, ';' between)")
        if row["time"] and not re.fullmatch(r"([01]\d|2[0-3]):[0-5]\d", row["time"]):
            errors.append(f"line {n}: time '{row['time']}' (HH:MM Turkey time, or empty for all day)")
        if row["duration_min"] and not (row["duration_min"].isdigit() and 5 <= int(row["duration_min"]) <= 1440):
            errors.append(f"line {n}: duration_min '{row['duration_min']}'")
        if row["tone"] and not re.fullmatch(r"\d{2,3}\.\d", row["tone"]):
            errors.append(f"line {n}: tone '{row['tone']}' (e.g. 88.5)")
        if not row["source"].strip():
            errors.append(f"line {n}: empty source")
        for k, lim in LIMITS.items():
            if len(row[k]) > lim:
                warnings.append(f"line {n}: {k} is {len(row[k])} characters, the screen shows {lim}")
    for w in warnings:
        print("warning:", w)
    for e in errors:
        print("ERROR:", e)
    print(f"{len(body)} nets, {len(errors)} errors, {len(warnings)} warnings")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
