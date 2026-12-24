"""List distinct files supplied by a chosen archive in an engine trace."""

import argparse
from collections import Counter, defaultdict
from pathlib import Path

SOURCE_MARKER = "MFW asset source\t"
PHASE_MARKER = "MFW trace phase: "


def normalize(path):
    return path.replace("\\", "/").casefold()


def read_trace(lines, archive):
    archive = normalize(archive).rsplit("/", 1)[-1]
    dependencies = defaultdict(set)
    missing = set()
    phase = "startup"
    records = 0
    for line in lines:
        if PHASE_MARKER in line:
            phase = line.split(PHASE_MARKER, 1)[1].strip()
        if SOURCE_MARKER not in line:
            continue
        fields = line.rstrip("\r\n").split(SOURCE_MARKER, 1)[1].split("\t", 2)
        if len(fields) != 3 or not fields[2]:
            continue
        kind, source, path = fields
        path = normalize(path)
        records += 1
        if kind == "archive" and normalize(source).rsplit("/", 1)[-1] == archive:
            dependencies[phase].add(path)
        elif kind == "missing":
            missing.add(path)
    return records, dependencies, missing


def category(path):
    first, separator, rest = path.partition("/")
    if not separator:
        return "root"
    if first in {"art", "proto", "text"}:
        return first + "/" + rest.partition("/")[0]
    return first


def write_report(records, phases, missing, archive, output):
    all_paths = set().union(*phases.values())
    print(f"{archive}: {len(all_paths)} distinct files from {records} trace records", file=output)
    for phase, paths in phases.items():
        print(f"  {phase}: {len(paths)}", file=output)
    print(f"Optional or unresolved probes across all sources: {len(missing)}", file=output)
    counts = Counter(map(category, all_paths))
    for name, count in sorted(counts.items(), key=lambda item: (-item[1], item[0])):
        print(f"{count:4}  {name}", file=output)
    for path in sorted(all_paths):
        print(path, file=output)


def main():
    import sys

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("--archive", default="master.dat")
    args = parser.parse_args()
    with args.trace.open(encoding="utf-8", errors="replace") as source:
        records, phases, missing = read_trace(source, args.archive)
    if records == 0:
        parser.exit(1, "No asset-source records found. Launch with TraceAssetSources=1.\n")
    write_report(records, phases, missing, args.archive, sys.stdout)


if __name__ == "__main__":
    main()
