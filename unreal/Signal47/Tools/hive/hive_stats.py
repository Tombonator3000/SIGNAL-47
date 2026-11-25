#!/usr/bin/env python3
"""HIVE-20261125: read many hive journals and say what worked (Docs/Design/World/HIVE.md).

The game writes one journal a save to Saved/S47Hive/game-<seed>.jsonl with s47.alien.Hive 1 (and s47.alien.HiveJournal 1):
one JSON object a line, kinds plan, act, skip, outcome, learn, night, emission. This prints, over all the journals given:

  per act     how often it was planned, how often it came (planned or not), why it did not, what came of it, the mean reaction
  per tactic  nights it led, acts that came on them, the mean reaction
  suggested   changes to the base table (S47HiveCore.h, Notes: the Attention column; and the knobs), where the journals disagree with it

Usage:  hive_stats.py [journal.jsonl | directory] ...        (default: every Saved/S47Hive under ~/.config and the project)
        hive_stats.py --min 5 --json out.json path ...
Nothing is changed by this script: the suggestions are for a person to read and put into the table.
"""
import argparse
import collections
import glob
import json
import os
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve()
CORE = HERE.parents[2] / "Source" / "Signal47" / "Public" / "S47HiveCore.h"
KINDS = {"plan", "act", "skip", "outcome", "learn", "night", "emission"}


def journal_files(paths):
    out = []
    for p in paths:
        p = Path(p).expanduser()
        if p.is_dir():
            out += sorted(p.rglob("*.jsonl"))
        else:
            out += [Path(g) for g in sorted(glob.glob(str(p)))]
    return out


def default_paths():
    found = [HERE.parents[2] / "Saved" / "S47Hive"]
    found += [Path(g) for g in glob.glob(os.path.expanduser("~/.config/Epic/Signal47*/Saved/S47Hive"))]
    return [p for p in found if p.is_dir()]


def read_lines(path):
    """Every well-formed line of one journal; malformed ones are counted, never fatal (a file cut off by a crash)."""
    good, bad = [], 0
    with open(path, encoding="utf-8", errors="replace") as f:
        for raw in f:
            raw = raw.strip()
            if not raw:
                continue
            try:
                o = json.loads(raw)
            except ValueError:
                bad += 1
                continue
            if isinstance(o, dict) and o.get("t") in KINDS and isinstance(o.get("night"), int):
                good.append(o)
            else:
                bad += 1
    return good, bad


def table_attention():
    """The Attention column of S47HiveCore::Notes as it stands, by id (empty when the source is not beside the tool)."""
    try:
        text = CORE.read_text(encoding="utf-8")
    except OSError:
        return {}
    rows = re.findall(r'\{TEXT\("([a-z0-9_]+)"\),(\d),([A-Za-z|0]+),([0-9.]+)f,([0-9.]+)f,([0-9.]+)f,([0-9.]+)f\}', text)
    return {r[0]: {"tier": int(r[1]), "risk": float(r[3]), "attention": float(r[4]), "fear": float(r[5]), "evidence": float(r[6])} for r in rows}


def collect(files):
    acts = collections.defaultdict(lambda: {"planned": 0, "came": 0, "came_planned": 0, "skips": collections.Counter(),
                                            "outcomes": collections.Counter(), "scores": [], "unseen": 0, "tier": None, "system": None})
    tactics = collections.defaultdict(lambda: {"nights": 0, "planned": 0, "came": 0, "scores": []})
    totals = {"files": 0, "lines": 0, "bad": 0, "nights": 0, "dead_nights": 0, "learned": collections.Counter(), "seeds": set(),
              "leaks": collections.Counter(), "heard": collections.Counter()}
    for path in files:
        lines, bad = read_lines(path)
        totals["files"] += 1
        totals["lines"] += len(lines)
        totals["bad"] += bad
        tactic_of = {}
        for o in lines:
            t, night = o["t"], o["night"]
            if t == "plan":
                totals["seeds"].add(o.get("seed"))
                if o.get("replan", 0) == 0 and o.get("tactic") not in (None, "none"):
                    tactics[o["tactic"]]["nights"] += 1
                tactic_of[night] = o.get("tactic")
                if o.get("replan", 0) == 0:
                    for e in o.get("emissions", []):
                        totals["leaks"][e.get("pattern", "?")] += 1
                for a in o.get("acts", []):
                    row = acts[a["id"]]
                    row["tier"], row["system"] = a.get("tier"), a.get("system")
                    if o.get("replan", 0) == 0:
                        row["planned"] += 1
                        if o.get("tactic") in tactics:
                            tactics[o["tactic"]]["planned"] += 1
            elif t == "act":
                row = acts[o["id"]]
                row["came"] += 1
                row["tier"], row["system"] = o.get("tier", row["tier"]), o.get("system", row["system"])
                if o.get("planned"):
                    row["came_planned"] += 1
                    if tactic_of.get(night) in tactics:
                        tactics[tactic_of[night]]["came"] += 1
            elif t == "skip":
                acts[o["id"]]["skips"][o.get("why", "never_came")] += 1
            elif t == "outcome":
                row = acts[o["id"]]
                row["outcomes"][o.get("outcome", "?")] += 1
                if o.get("reach"):
                    row["scores"].append(float(o.get("score", 0)))
                    if o.get("tactic") in tactics:
                        tactics[o["tactic"]]["scores"].append(float(o.get("score", 0)))
                else:
                    row["unseen"] += 1
            elif t == "emission":
                totals["heard"][(o.get("pattern", "?"), o.get("heard", "?"))] += 1
            elif t == "learn":
                totals["learned"][(o.get("id"), o.get("belief"))] += 1
            elif t == "night":
                totals["nights"] += 1
                if o.get("planned", 0) > 0 and o.get("shown", 0) == 0:
                    totals["dead_nights"] += 1
    return acts, tactics, totals


def mean(v):
    return sum(v) / len(v) if v else None


def suggest(acts, tactics, minimum):
    table = table_attention()
    out = []
    for name, r in sorted(acts.items()):
        n, m = len(r["scores"]), mean(r["scores"])
        if r["planned"] >= minimum and r["came_planned"] / r["planned"] < 0.25:
            why = r["skips"].most_common(1)
            out.append(f"{name}: planned {r['planned']} times, came {r['came_planned']}"
                       + (f" (mostly {why[0][0]})" if why else "")
                       + ": the plan cannot make it happen; look at its own rule, or let the hive want it less (ActOf's Exec, or Intents 0 in Notes)")
        if n >= minimum and m is not None:
            cur = table.get(name, {}).get("attention")
            if cur is not None and abs(cur - m) >= 0.15:
                out.append(f"{name}: players react {m:.2f} over {n} (the table says Attention {cur:.2f}): set Attention to {round((cur + m) / 2, 2):.2f}")
            if m <= 0.2:
                out.append(f"{name}: ignored ({m:.2f} over {n}): make it plainer in the game, or lower its tier's use (it is spent as a beat for nothing)")
        if r["came"] >= minimum and r["unseen"] / max(1, sum(r["outcomes"].values())) >= 0.6:
            out.append(f"{name}: came {r['came']} times but the player was elsewhere for {r['unseen']}: check its Where against where it really shows")
    scored = {k: mean(v["scores"]) for k, v in tactics.items() if len(v["scores"]) >= minimum}
    if len(scored) >= 2:
        best, worst = max(scored, key=scored.get), min(scored, key=scored.get)
        if scored[best] - scored[worst] >= 0.2:
            out.append(f"tactics: '{best}' draws {scored[best]:.2f}, '{worst}' {scored[worst]:.2f}: raise TacticBase for the first or lower it for the second by about 0.05")
    return out


def main():
    ap = argparse.ArgumentParser(description="Per-act and per-tactic statistics from hive journals, with suggested table changes.")
    ap.add_argument("paths", nargs="*", help="journal files or directories (default: the known Saved/S47Hive directories)")
    ap.add_argument("--min", type=int, default=5, help="least observations before anything is suggested (default 5)")
    ap.add_argument("--json", help="also write the numbers to this file")
    args = ap.parse_args()
    files = journal_files(args.paths or default_paths())
    if not files:
        print("no journals found (play with s47.alien.Hive 1; they are written to Saved/S47Hive)")
        return 1
    acts, tactics, totals = collect(files)
    nights = max(1, totals["nights"])
    print(f"{totals['files']} journals, {len(totals['seeds'] - {None})} games, {totals['nights']} nights, {totals['lines']} lines"
          + (f", {totals['bad']} malformed lines skipped" if totals["bad"] else ""))
    print(f"nights where nothing of the plan came: {totals['dead_nights']} ({100 * totals['dead_nights'] / nights:.1f}%)\n")
    print(f"{'act':24} {'sys':9} {'t':>1} {'plan':>5} {'came':>5} {'of plan':>7} {'react':>6} {'n':>4}  outcomes / why not")
    for name, r in sorted(acts.items(), key=lambda kv: (-kv[1]["planned"], kv[0])):
        m = mean(r["scores"])
        share = f"{100 * r['came_planned'] / r['planned']:.0f}%" if r["planned"] else "-"
        what = ", ".join(f"{k} {v}" for k, v in r["outcomes"].most_common(4))
        skips = ", ".join(f"{k} {v}" for k, v in r["skips"].most_common(2))
        print(f"{name:24} {str(r['system'] or '-'):9} {r['tier'] or '-':>1} {r['planned']:5d} {r['came']:5d} {share:>7} "
              f"{(f'{m:.2f}' if m is not None else '-'):>6} {len(r['scores']):4d}  {what}{' / ' + skips if skips else ''}")
    print(f"\n{'tactic':24} {'nights':>6} {'planned':>7} {'came':>5} {'react':>6} {'n':>4}")
    for name, r in sorted(tactics.items(), key=lambda kv: -kv[1]["nights"]):
        m = mean(r["scores"])
        print(f"{name:24} {r['nights']:6d} {r['planned']:7d} {r['came']:5d} {(f'{m:.2f}' if m is not None else '-'):>6} {len(r['scores']):4d}")
    if totals["learned"]:
        print("\nwhat the hives learned in play:")
        for (name, belief), n in totals["learned"].most_common(15):
            print(f"  {belief} {name}: in {n} games or turns")
    if totals["leaks"]:
        print("\nemissions leaked, by pattern (and what the player made of them):")
        for pattern, n in totals["leaks"].most_common():
            heard = ", ".join(f"{h} {c}" for (p, h), c in sorted(totals["heard"].items()) if p == pattern)
            print(f"  {pattern:9} {n:5d}  {heard or 'none heard'}")
    hints = suggest(acts, tactics, args.min)
    print("\nsuggested changes (S47HiveCore.h):" if hints else f"\nno changes suggested yet (fewer than {args.min} observations, or the table agrees)")
    for h in hints:
        print("  - " + h)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump({"acts": {k: {**v, "skips": dict(v["skips"]), "outcomes": dict(v["outcomes"]), "mean": mean(v["scores"])} for k, v in acts.items()},
                       "tactics": {k: {**v, "mean": mean(v["scores"])} for k, v in tactics.items()},
                       "nights": totals["nights"], "dead_nights": totals["dead_nights"], "suggested": hints}, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
