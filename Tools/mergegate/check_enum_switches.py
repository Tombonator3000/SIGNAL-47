"""Report Clang enum-switch diagnostics on lines added by a Git diff."""

import re
import sys
from collections import defaultdict
from pathlib import Path


def changed_lines(diff: str, root: Path) -> dict[Path, list[range]]:
    changed: dict[Path, list[range]] = defaultdict(list)
    path: Path | None = None
    for line in diff.splitlines():
        if line.startswith("diff --git "):
            path = None
        elif path is None and line.startswith("+++ "):
            path = (root / line[4:].rstrip("\t")).resolve()
        elif path is not None and (hunk := re.match(r"^@@ -[0-9,]+ \+(\d+)(?:,(\d+))? @@", line)):
            start, count = hunk.groups()
            first = int(start)
            changed[path].append(range(first, first + int(count or "1")))
    return changed


if __name__ == "__main__":
    root, diff = map(Path, sys.argv[1:])
    added = changed_lines(diff.read_text(), root)
    errors: set[str] = set()
    for line in sys.stdin:
        match = re.match(r"^(.+?):(\d+):\d+: warning: .+ \[-Wswitch(?:-enum)?\]$", line.rstrip())
        if match:
            path, number = match.groups()
            if any(int(number) in span for span in added.get(Path(path).resolve(), ())):
                errors.add(line.rstrip().replace("warning:", "error:", 1))
    for error in sorted(errors):
        print(error)
    sys.exit(bool(errors))
