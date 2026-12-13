#!/usr/bin/env python3
"""Vis og kontroller arbeidskøen i unreal/OPPGAVER.md uten å skrive til den."""
import argparse
from pathlib import Path, PurePosixPath
import re
import sys

TITLE = "## Etappe 6 | Arbeidskø"
HEADER = "ID | Eier | P | Status | Oppgave | Avhenger av | Filområde | Aksept og test | Resultat"
LOCK = {"IN_PROGRESS", "REVIEW", "TESTING"}
DONE = {"VERIFIED", "INTEGRATED"}
STATES = LOCK | DONE | {"BACKLOG", "READY", "BLOCKED"}


def rows(text):
    lines = [line.strip() for line in text.splitlines()]
    if lines.count(TITLE) != 1:
        raise ValueError(f"Forventet én overskrift {TITLE}")
    table = []
    ended = False
    for line in lines[lines.index(TITLE) + 1:]:
        if re.match(r"^#{1,2}\s", line):
            break
        if "|" not in line:
            if table and line and not ended:
                raise ValueError(f"Ugyldig rad {line}")
            ended = bool(table)
            continue
        if ended:
            raise ValueError(f"Brudd i arbeidskøen før {line}")
        table.append([v.strip() for v in line.removeprefix("|").removesuffix("|").split("|")])
    if len(table) < 3 or table[0] != HEADER.split(" | ") or len(table[1]) != 9 or not all(
            re.fullmatch(r":?-+:?", col) for col in table[1]):
        raise ValueError("Tom kø eller feil tabellhode")
    for row in table[2:]:
        if len(row) != 9 or not all(row[:8]) or "-" in (row[4], row[7]):
            raise ValueError(f"Ugyldig rad {row}")
        yield row


def check(text):
    queue = list(rows(text))
    states = {}
    locks = []
    errors = []
    for key, owner, priority, state, task, deps, scope, *_ in queue:
        print(f"{priority} {key:<10} {state:<12} {owner}  {task}  [{deps}]")
        if key in states:
            errors.append(f"{key} duplikat-ID")
        if state not in STATES:
            errors.append(f"{key} ukjent status {state}")
        states[key] = state
        for item in scope.split(","):
            name = item.strip().strip("`")
            if name == "READ":
                continue
            path = PurePosixPath(name)
            if not path.parts or path.is_absolute() or ".." in path.parts or any(c in name for c in "*?[]\\"):
                errors.append(f"{key} ugyldig filområde {name!r}")
            elif state in LOCK:
                for other, held in locks:
                    if key != other and (path == held or path in held.parents or held in path.parents):
                        errors.append(f"{key} og {other} skrivekonflikt {path} / {held}")
                locks.append((key, path))
    for key, _, _, state, _, deps, *_ in queue:
        if deps == "-":
            continue
        for dep in map(str.strip, deps.split(",")):
            if dep not in states:
                errors.append(f"{key} ukjent avhengighet {dep!r}")
            elif state == "IN_PROGRESS" and states[dep] not in DONE:
                errors.append(f"{key} uavklart avhengighet {dep} ({states[dep]})")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("oppgavefil", nargs="?", type=Path,
                        default=Path(__file__).resolve().parents[2] / "unreal/OPPGAVER.md")
    try:
        errors = check(parser.parse_args().oppgavefil.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    for error in errors:
        print("FEIL", error, file=sys.stderr)
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main())
