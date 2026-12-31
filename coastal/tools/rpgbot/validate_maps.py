#!/usr/bin/env python3
"""Validate maps in a patch with gecko-cli. Adapted from the v14 validator."""
import argparse
import concurrent.futures
import json
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dat
from settings import gecko, gecko_data, patch, need, check_output


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--dat", help="patch to check (default: MFW_PATCH or coastal/Game-Data/patch001.dat)")
    ap.add_argument("--map", action="append", dest="maps", help="check only this map; repeatable")
    ap.add_argument("--report", help="write a JSON report to a new file")
    ap.add_argument("--jobs", type=int, default=8)
    a = ap.parse_args()
    archive = need(Path(a.dat).expanduser().resolve()) if a.dat else need(patch())
    g = gecko()
    entries = dat.read_dat_entries(archive)
    has_pal = any(e[1] == "color.pal" or e[1].endswith("/color.pal") for e in entries)
    maps = sorted(e[1] for e in entries if e[1].startswith("maps/") and e[1].endswith(".map"))
    if a.maps:
        wanted = [("maps/" + Path(m).name.lower().removesuffix(".map") + ".map") for m in a.maps]
        unknown = set(wanted) - set(maps)
        if unknown:
            raise SystemExit(f"maps not in {archive}: {sorted(unknown)}")
        maps = sorted(set(wanted))
    if not maps:
        raise SystemExit("no maps found")
    report_path = check_output(a.report, (archive,)) if a.report else None
    data = gecko_data(archive)
    print(f"DAT entries={len(entries)}, maps={len(maps)}, has_color_pal={has_pal}")

    p = subprocess.run([g, "map", "analyze", "--json"] + data + maps, capture_output=True, text=True, check=True)
    analyzed = json.loads(p.stdout).get("maps", [])
    problems = [[m.get("map"), pr] for m in analyzed for pr in m.get("problems", [])]

    def call(args):
        p = subprocess.run([g] + args + data, capture_output=True, text=True)
        if p.returncode:
            return None, p.stderr[-500:] or f"exit code {p.returncode}"
        try:
            return json.loads(p.stdout), None
        except json.JSONDecodeError as e:
            return None, f"invalid JSON: {e}"

    def check(mp):
        missing = reach = None
        j, err = call(["resource", "missing", mp])
        if err:
            missing = err
        else:
            tiles = j.get("missingTiles", [])
            art = j.get("missingObjectArt", j.get("missingArt", j.get("missingObjects", []))) + j.get("missingScripts", [])
            if tiles or art:
                missing = {"tiles": len(tiles), "art": len(art)}
        j, err = call(["map", "reachability", "--map", mp])
        if err:
            reach = err
        else:
            for ev in j.get("elevations", []):
                if ev.get("elevation") != 0:
                    continue
                if ev.get("startBlocked"):
                    reach = "startBlocked"
                elif ev.get("unreachableExits"):
                    reach = f"unreachableExits={len(ev['unreachableExits'])}"
        return mp, missing, reach

    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, a.jobs)) as ex:
        results = list(ex.map(check, maps))
    missing = [[m, x] for m, x, _ in results if x]
    reach = [[m, x] for m, _, x in results if x]
    print(f"analyze: {len(analyzed)}/{len(maps)} maps checked, problems={len(problems)}")
    print(f"missing resources: {len(missing)} maps; reachability: {len(reach)} maps")
    for label, items in (("analyze", problems), ("missing", missing), ("reachability", reach)):
        for item in items[:10]:
            print(f"  {label}: {item}")
    report = dict(dat=str(archive), entries=len(entries), maps_total=len(maps), has_color_pal=has_pal,
                  analyze_checked=len(analyzed), analyze_problems=problems,
                  missing_resources=missing, reachability=reach)
    if report_path:
        with open(report_path, "x") as f:
            json.dump(report, f, indent=2)
    if has_pal:
        print("warning: this archive contains color.pal. Keep local copies out of Git.")
    failed = problems or missing or reach or len(analyzed) != len(maps)
    return 1 if failed else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except subprocess.CalledProcessError as e:
        print(e.stderr or e, file=sys.stderr)
        sys.exit(1)
