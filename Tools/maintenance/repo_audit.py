#!/usr/bin/env python3
"""Read-only local Git audit. Use --full only for private, local reports."""
import argparse
from collections import Counter
import json
import os
import subprocess


def git(*args):
    return subprocess.check_output(['git', *args], env={**os.environ, 'GIT_OPTIONAL_LOCKS': '0'},
                                   text=True, errors='replace').rstrip('\n')


def snapshot():
    fmt = '%(refname)%09%(objectname)%09%(committerdate:short)%09%(upstream)%09%(worktreepath)'
    return (git('rev-parse', 'HEAD'), git('for-each-ref', '--format=' + fmt, 'refs/heads').splitlines(),
            git('stash', 'list', '--format=%H%x09%gd%x09%gs').splitlines())


def changed(a, b):
    return set(git('diff', '--no-renames', '--name-only', '-z', a, b).split('\0')) - {''}


def inventory():
    initial = snapshot()
    head, branches, saves = initial
    merged = set(git('for-each-ref', '--merged=' + head, '--format=%(refname)', 'refs/heads').splitlines())
    result = []
    for line in branches:
        ref, tip, date, upstream, path = line.split('\t', 4)
        name = ref.removeprefix('refs/heads/')
        if path:
            group = 'worktree'
        elif name in ('main', 'master', 'develop') or name.startswith(('recovery/', 'backup/', 'release/', 'archive/')):
            group = 'protected'
        elif ref not in merged:
            group = 'unmerged'
        elif upstream:
            group = 'merged_with_upstream'
        elif name.startswith(('claude/', 'codex/', 'worktree-agent-')):
            group = 'merged_review'
        else:
            group = 'other'
        row = dict(branch=name, tip=tip, date=date, upstream=upstream, worktree=path,
                   merged=ref in merged, category=group)
        if ref not in merged:
            common = subprocess.run(['git', 'merge-base', head, tip], capture_output=True, text=True)
            if common.returncode not in (0, 1):
                common.check_returncode()
            base = common.stdout.strip()
            paths = changed(base, tip) if base else set()
            row.update(ahead=int(git('rev-list', '--count', head + '..' + tip)), base=base or None,
                       areas=dict(Counter(f.split('/')[0] for f in paths)), subject=git('log', '-1', '--format=%s', tip))
        result.append(row)
    stash = []
    for line in saves:
        tip, slot, subject = line.split('\t', 2)
        parents = git('show', '-s', '--format=%P', tip).split()
        paths = changed(parents[0], tip) | changed(parents[0], parents[1])
        if len(parents) >= 3:
            paths.update(git('ls-tree', '-r', '--name-only', '-z', parents[2]).split('\0'))
        stash.append(dict(tip=tip, slot=slot, subject=subject, base=parents[0], files=sorted(paths - {''})))
    return dict(head=head, stable=initial == snapshot(), counts=dict(Counter(r['category'] for r in result)),
                branches=result, stashes=stash)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--full', action='store_true', help='include names, local paths and hashes')
    opts = parser.parse_args()
    data = inventory()
    if not opts.full:
        data['branches'] = len(data['branches'])
        data['stashes'] = len(data['stashes'])
    print(json.dumps(data, indent=2, ensure_ascii=False))
    if not data['stable']:
        raise SystemExit('References changed during scan. Repeat before using the report.')
