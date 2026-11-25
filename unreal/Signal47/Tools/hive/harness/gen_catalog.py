#!/usr/bin/env python3
"""HIVE-20261125: the rhythm's events as S47HiveCore::FRaw rows, for the console harness (harness.cpp).

Reads the same sources the game reads: Source/Signal47/Private/S47RhythmDefaults.inl (generated from Content/Director/director.json)
and the agenda's id-to-pull table in S47AlienAgenda.cpp. Mirrors S47Hive.cpp's RawOf. Usage: gen_catalog.py <Signal47 dir> > catalog.inc
"""
import json, re, sys
from pathlib import Path

root = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).resolve().parents[3])
src = root / "Source" / "Signal47" / "Private"
text = (src / "S47RhythmDefaults.inl").read_text(encoding="utf-8")
data = json.loads(text[text.index("{"):text.rindex("}") + 1])
agenda = (src / "S47AlienAgenda.cpp").read_text(encoding="utf-8")
pull_names = ["Errand", "Peek", "Touch", "FarLight", "Animal", "Missing", "Signal", "AtSaro", "Retrieve", "Crab", "Cryptid", "Eyes", "EyesAway"]
pulls = {m.group(1): pull_names.index(m.group(2)) for m in re.finditer(r'\{TEXT\("([a-z0-9_]+)"\),ES47AgendaPull::([A-Za-z]+)\}', agenda)}
sources = {"director": "SDirector", "night": "SNight", "indoor": "SIndoor", "site": "SSite", "sky": "SSky", "highway": "SHighway", "taken": "STaken", "week": "SWeek"}
levels = {"hint": "LHint", "observation": "LObservation", "presence": "LPresence", "danger": "LDanger"}

def night_hour(h):
    return h + 24 if h < 12 else h

for e in data["events"]:
    needs = e.get("needs", [])
    draw = e.get("draw", {})
    at = draw.get("at")
    cool = e.get("cooldown_days") or [0, 0]
    b = lambda v: "true" if v else "false"
    print('{TEXT("%s"),%s,%s,%d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%sf,%sf,%sf},' % (
        e["id"], sources.get(e.get("system"), "SOther"), levels[e["level"]], pulls.get(e["id"], 255),
        b(e.get("areas") == ["saro"]), b("driving" in needs), b("on_foot" in needs), b("outdoors" in needs), b("indoors" in needs),
        b(e.get("schedule") == "fixed_table"), e.get("from_day", 1), cool[0], cool[1], e.get("min_nights_between", 0),
        float(night_hour(at[0])) if at else -1.0, float(night_hour(at[1])) if at else -1.0, float(draw.get("per_night", -1))))
