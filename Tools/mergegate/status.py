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


def overlaps(path, held):
    return path == held or path in held.parents or held in path.parents


def check(text, *, order=None, active=False, ready=False):
    queue = list(rows(text))
    states = {}
    locks = []
    errors = []
    paths = {}
    for key, owner, priority, state, task, deps, scope, *_ in queue:
        paths[key] = []
        if priority not in ("P0", "P1", "P2", "P3"):
            errors.append(f"{key} ukjent prioritet {priority}")
        if key in states:
            errors.append(f"{key} duplikat-ID")
        if state not in STATES:
            errors.append(f"{key} ukjent status {state}")
        states[key] = state
        for item in scope.split(","):
            name = item.strip().strip("`")
            if name == "READ":
                if "," in scope:
                    errors.append(f"{key} READ kan ikke kombineres med andre filområder")
                continue
            path = PurePosixPath(name)
            if not path.parts or path.is_absolute() or ".." in path.parts or any(c in name for c in "*?[]\\"):
                errors.append(f"{key} ugyldig filområde {name!r}")
                continue
            paths[key].append(path)
            if state in LOCK:
                for other, held in locks:
                    if key != other and overlaps(path, held):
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
    if order is not None and order not in states:
        errors.append(f"Ukjent arbeidsordre {order!r}")
    if errors:
        return errors

    if order is not None:
        row = next(row for row in queue if row[0] == order)
        for field, value in zip(HEADER.split(" | "), row):
            print(f"{field}: {value}")
        print("Ramme: AGENTS.md og gjeldende vedtak. Kun oppgitt filområde, READ er kun lesing.")
        print("Stopp ved levert prøve, konflikt eller blokkering. Returner diff, grunnlag, testbevis og avvik.")
        return []

    for key, owner, priority, state, task, deps, *_ in (sorted(queue, key=lambda r: r[2]) if ready else queue):
        if active and state not in LOCK:
            continue
        if ready:
            if priority == "P3" or state != "READY" or (deps != "-" and any(states[d.strip()] not in DONE for d in deps.split(","))):
                continue
            if any(overlaps(p, held) for p in paths[key] for _, held in locks):
                continue
        print(f"{priority} {key:<10} {state:<12} {owner}  {task}  [{deps}]")
    return []


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("oppgavefil", nargs="?", type=Path,
                        default=Path(__file__).resolve().parents[2] / "unreal/OPPGAVER.md")
    view = parser.add_mutually_exclusive_group()
    view.add_argument("--order", metavar="ID", help="Vis én arbeidsordre, også historiske")
    view.add_argument("--active", action="store_true", help="Pågående arbeid, gjennomgang og test")
    view.add_argument("--next", action="store_true", help="Ledige READY-forslag for Etappe 6 (P0–P2), ingen reservasjon")
    args = parser.parse_args()
    try:
        errors = check(args.oppgavefil.read_text(encoding="utf-8"), order=args.order,
                       active=args.active, ready=args.next)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    for error in errors:
        print("FEIL", error, file=sys.stderr)
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main())
