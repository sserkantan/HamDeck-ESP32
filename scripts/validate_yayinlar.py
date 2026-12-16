#!/usr/bin/env python3
"""Validate Code/yayinlar.csv (Turkish shortwave broadcasts read by 63_yarismalar.ino).

Checks: strict UTF-8, exact header, column count, frequency 150..30000 kHz, start/end HH:MM,
tz TR or UTC, season dates YYYY-MM-DD (from <= to) or empty, non-empty station and source,
row count within firmware SW_MAX (40). Warns when a season has ended.
"""
import csv
import datetime
import re
import sys
from pathlib import Path

HEADER = ["station", "language", "khz", "start", "end", "tz", "target", "site", "season_from", "season_to", "note", "source"]
SW_MAX = 40


def main() -> int:
    path = Path(__file__).resolve().parent.parent / "Code" / "yayinlar.csv"
    rows = list(csv.reader(path.read_bytes().decode("utf-8", errors="strict").splitlines()))
    errors, warnings = [], []
    if not rows or rows[0] != HEADER:
        errors.append("header must be: " + ",".join(HEADER))
    body = rows[1:]
    if len(body) > SW_MAX:
        errors.append(f"{len(body)} rows, firmware reads at most {SW_MAX}")
    today = datetime.date.today()
    for n, r in enumerate(body, start=2):
        if len(r) != len(HEADER):
            errors.append(f"line {n}: {len(r)} columns, expected {len(HEADER)}")
            continue
        row = dict(zip(HEADER, r))
        if not row["station"].strip() or not row["source"].strip():
            errors.append(f"line {n}: empty station or source")
        if not (row["khz"].isdigit() and 150 <= int(row["khz"]) <= 30000):
            errors.append(f"line {n}: khz '{row['khz']}'")
        for k in ("start", "end"):
            if not re.fullmatch(r"([01]\d|2[0-3]):[0-5]\d|24:00", row[k]):
                errors.append(f"line {n}: {k} '{row[k]}' (HH:MM)")
        if row["tz"] not in ("TR", "UTC"):
            errors.append(f"line {n}: tz '{row['tz']}' (TR or UTC)")
        dates = []
        for k in ("season_from", "season_to"):
            if row[k]:
                try:
                    dates.append(datetime.date.fromisoformat(row[k]))
                except ValueError:
                    errors.append(f"line {n}: {k} '{row[k]}' (YYYY-MM-DD)")
        if len(dates) == 2 and dates[0] > dates[1]:
            errors.append(f"line {n}: season_from is after season_to")
        if row["season_to"] and dates and dates[-1] < today:
            warnings.append(f"line {n}: season ended on {row['season_to']} - update the schedule")
    for w in warnings:
        print("warning:", w)
    for e in errors:
        print("ERROR:", e)
    print(f"{len(body)} broadcasts, {len(errors)} errors, {len(warnings)} warnings")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
