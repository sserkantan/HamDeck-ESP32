#!/usr/bin/env python3
"""Validate Code/sstv_etkinlik.csv (SSTV events read by 64_sstv_etkinlik.ino).

Checks: strict UTF-8, exact header, column count, start/end "YYYY-MM-DD HH:MM" (UTC) or "YYYY-MM-DD"
(hours not announced; both ends must use the same form), start before end, frequency 1800..1300000 kHz,
non-empty name / mode / source, https source address, field lengths and row count within the firmware's
limits. Warns when every event is over.
"""
import csv
import datetime
import re
import sys
from pathlib import Path

HEADER = ["name", "station", "start", "end", "khz", "mode", "source", "url", "checked", "note"]
SE_MAX = 24
LENGTHS = {"name": 35, "station": 9, "mode": 15, "source": 15}


def when(text: str):
    """(time, has_hours), or None when the text is not a date in one of the two forms."""
    for fmt, pattern, timed in (("%Y-%m-%d %H:%M", r"\d{4}-\d\d-\d\d \d\d:\d\d", True), ("%Y-%m-%d", r"\d{4}-\d\d-\d\d", False)):
        if re.fullmatch(pattern, text):
            try:
                return datetime.datetime.strptime(text, fmt), timed
            except ValueError:
                return None
    return None


def main() -> int:
    path = Path(__file__).resolve().parent.parent / "Code" / "sstv_etkinlik.csv"
    rows = list(csv.reader(path.read_bytes().decode("utf-8", errors="strict").splitlines()))
    errors, warnings = [], []
    if not rows or rows[0] != HEADER:
        errors.append("header must be: " + ",".join(HEADER))
    body = rows[1:]
    if len(body) > SE_MAX:
        errors.append(f"{len(body)} rows, firmware reads at most {SE_MAX}")
    now = datetime.datetime.now(datetime.timezone.utc).replace(tzinfo=None)
    alive = 0
    for n, r in enumerate(body, start=2):
        if len(r) != len(HEADER):
            errors.append(f"line {n}: {len(r)} columns, expected {len(HEADER)}")
            continue
        row = dict(zip(HEADER, r))
        for k in ("name", "mode", "source"):
            if not row[k].strip():
                errors.append(f"line {n}: empty {k}")
        for k, size in LENGTHS.items():
            if len(row[k]) > size:
                errors.append(f"line {n}: {k} is longer than {size} characters")
        if not (row["khz"].isdigit() and 1800 <= int(row["khz"]) <= 1300000):
            errors.append(f"line {n}: khz '{row['khz']}'")
        if not row["url"].startswith("https://"):
            errors.append(f"line {n}: url '{row['url']}'")
        if not re.fullmatch(r"\d{4}-\d\d-\d\d", row["checked"]):
            errors.append(f"line {n}: checked '{row['checked']}' (YYYY-MM-DD)")
        start, end = when(row["start"]), when(row["end"])
        if start is None or end is None or start[1] != end[1]:
            errors.append(f"line {n}: start '{row['start']}' / end '{row['end']}' (both YYYY-MM-DD HH:MM or both YYYY-MM-DD)")
            continue
        finish = end[0] if end[1] else end[0] + datetime.timedelta(days=1)
        if start[0] >= finish:
            errors.append(f"line {n}: start is not before end")
        alive += finish > now
    if not alive:
        warnings.append("every event is over - look for new ones")
    for w in warnings:
        print("warning:", w)
    for e in errors:
        print("ERROR:", e)
    print(f"{len(body)} events ({alive} not over), {len(errors)} errors, {len(warnings)} warnings")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
