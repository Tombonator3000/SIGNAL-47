#!/usr/bin/env python3
"""PreToolUse guard for Claude Code in SIGNAL-47 (Tom, 26 Nov 2026: «hvordan kan vi sørge for at disse reglene faktisk blir fulgt?»).

Blocks, with a reason the model sees:
  Agent: a fresh agent without an explicit model (rule model-choice-guide: haiku sorting/logs, sonnet scoped code/review, opus hard debugging).
  Bash:  wait loops on `pgrep -f` (they match their own command line and never end);
         `git add` of a directory, `.`, -A/--all or -u in the main copy (rule git-add-named-files-only);
         proof30.sh without S47_PROOF_OK=1 (parked by Tom 26 Nov).
Anything else passes. Reads the hook JSON on stdin; prints a PreToolUse decision JSON only when it denies.
"""
import json
import os
import re
import shlex
import sys

MAIN = "/home/tom/SIGNAL-47"


def deny(reason):
    print(json.dumps({"hookSpecificOutput": {"hookEventName": "PreToolUse", "permissionDecision": "deny",
                                             "permissionDecisionReason": "S47 rule guard: " + reason}}))
    sys.exit(0)


def check_agent(inp):
    if inp.get("subagent_type") == "fork":
        return
    if not inp.get("model"):
        deny("give the Agent call an explicit model (haiku: sorting, logs, test runs; sonnet: scoped code, critics, review; "
             "opus: hard debugging, cross-file work, measurements). Fable only for the Hive.")


def git_add_targets(cmd):
    """Yield (cwd-hint, args) for each `git add` in a shell command (rough split on ; && || |)."""
    for part in re.split(r"&&|\|\||;|\|", cmd):
        part = part.strip()
        m = re.search(r"\bgit\s+(?:-C\s+(\S+)\s+)?add\b(.*)", part)
        if m:
            try:
                args = shlex.split(m.group(2))
            except ValueError:
                args = m.group(2).split()
            yield m.group(1), args


def gate_running():
    for d in os.listdir("/proc"):
        if not d.isdigit():
            continue
        try:
            argv = open(f"/proc/{d}/cmdline", "rb").read().split(b"\0")
        except OSError:
            continue
        if any(a.endswith(b"gate.py") for a in argv) and b"merge" in argv and b"--dry" not in argv:
            return True
    return False


def check_bash(cmd, cwd):
    if re.search(r"\b(until|while)\b", cmd):
        for pat in re.findall(r"pgrep\s+-[a-zA-Z]*f[a-zA-Z]*\s+(\"[^\"]*\"|'[^']*'|\S+)", cmd):
            if "[" not in pat:
                deny("a wait loop on `pgrep -f \"text\"` matches its own command line and never ends; wait on a PID (kill -0), a file, "
                     "`pgrep -x <name>`, or a bracketed pattern like \"[r]un.py\".")
    if re.search(r"\bproof30\.sh\b", cmd) and not re.search(r"\bS47_PROOF_OK=1\b", cmd) and not re.search(r"\b(cat|sed|grep|head|tail|less|vi|nano|bash -n|git)\b[^;&|]*proof30\.sh", cmd):
        deny("the 30-night proof is parked (Tom 26 Nov: «kutt test 30 nights inntil spillet er mer ferdig»); only with Tom's yes and S47_PROOF_OK=1.")
    cds = re.findall(r"\bcd\s+(\S+)", cmd)
    for m in re.finditer(r"\bgit\s+(?:-C\s+(\S+)\s+)?(checkout|switch)\b([^;&|]*)", cmd):
        where = os.path.expanduser(m.group(1) or (cds[-1] if cds else cwd) or "")
        try:
            real = os.path.realpath(where) if where else ""
        except OSError:
            real = ""
        if (real == MAIN or real.startswith(MAIN + "/")) and "claude/freeform-20261112" not in m.group(3):
            deny("never check out or switch branches in the main copy (26 Nov a reviewer left it detached and the delivery refused); "
                 "read other branches with `git show <ref>:<path>` / `git diff`, or use a worktree.")
    # GATE-BUSY (1 Dec 2026): a commit, merge or reset in the main copy while the merge gate runs makes it refuse
    # («NEKTET: hovedkopien er ikke ren») or corrupts its reset; wait for the gate to end.
    if re.search(r"\bgit\s+(?:-C\s+\S+\s+)?(commit|merge|reset|rebase|cherry-pick|stash)\b", cmd) and not re.search(r"merge-base|gate\.py", cmd):
        m2 = re.search(r"\bgit\s+-C\s+(\S+)", cmd)
        where = os.path.expanduser(m2.group(1) if m2 else (cds[-1] if cds else cwd) or "")
        try:
            real = os.path.realpath(where) if where else ""
        except OSError:
            real = ""
        if (real == MAIN or real.startswith(MAIN + "/")) and gate_running():
            deny("the merge gate is running on the main copy; no commit/merge/reset there until it ends (it would refuse or reset over it). "
                 "Wait on its PID, or work in a worktree.")
    for m4 in re.finditer(r"\bgit\s+(?:-C\s+(\S+)\s+)?(checkout|switch|restore|stash|pull)\b|\bgit\s+(?:-C\s+(\S+)\s+)?reset\s+--hard\b", cmd):
        where = os.path.expanduser(m4.group(1) or m4.group(3) or (cds[-1] if cds else cwd) or "")
        real = os.path.realpath(where) if where else ""
        if real == MAIN or real.startswith(MAIN + "/"):
            continue
        content = os.path.join(real, "unreal/Signal47/Content")
        try:
            links = [e for e in os.listdir(content) if os.path.islink(os.path.join(content, e))]
        except OSError:
            links = []
        if links:
            deny(f"this git command rewrites files in a worktree whose Content has {len(links)} symlinks into the main copy; it could write "
                 "through them into the main copy. Run Tools/worktree/engine-setup.sh <wt> --down first, then set up again.")
    # SPARSE-LINKS (1 Dec 2026): `git sparse-checkout` in a worktree with Content symlinks deleted the main copy's Content (20 Nov).
    for m3 in re.finditer(r"\bgit\s+(?:-C\s+(\S+)\s+)?sparse-checkout\s+(\w+)", cmd):
        where = os.path.expanduser(m3.group(1) or (cds[-1] if cds else cwd) or "")
        content = os.path.join(where, "unreal/Signal47/Content")
        try:
            links = [e for e in os.listdir(content) if os.path.islink(os.path.join(content, e))]
        except OSError:
            links = []
        if links and m3.group(2) != "list":
            deny(f"`git sparse-checkout {m3.group(2)}` in a worktree with {len(links)} Content symlinks would delete the main copy's Content "
                 "(20 Nov incident). Run Tools/worktree/engine-setup.sh <wt> --down first.")
    for c_dir, args in git_add_targets(cmd):
        where = c_dir or (cds[-1] if cds else cwd)
        where = os.path.expanduser(where or "")
        if not where:
            continue
        try:
            real = os.path.realpath(where)
        except OSError:
            continue
        if real != MAIN and not real.startswith(MAIN + "/"):
            continue
        for a in args:
            if a in ("-A", "--all", "-u", "--update", ".", "./", "*"):
                deny(f"`git add {a}` in the main copy; add files by name (rule git-add-named-files-only: 24 Nov a directory add pushed Tripo GLBs).")
            if a.startswith("-"):
                continue
            p = a if os.path.isabs(a) else os.path.join(real, a)
            if os.path.isdir(p):
                deny(f"`git add {a}` adds a whole directory in the main copy; add files by name (rule git-add-named-files-only).")


def main():
    try:
        data = json.load(sys.stdin)
    except Exception:
        return
    tool = data.get("tool_name", "")
    inp = data.get("tool_input") or {}
    if tool == "Agent":
        check_agent(inp)
    elif tool == "Bash":
        check_bash(inp.get("command", ""), data.get("cwd", ""))


if __name__ == "__main__":
    main()
