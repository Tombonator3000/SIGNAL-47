"""Validate the project and selected local engine before starting Unreal."""
import json
from pathlib import Path
import sys


def main(project, root):
    association = json.loads(project.read_bytes())['EngineAssociation'].removeprefix('UE_')
    engine = json.loads((root / 'Engine/Build/Build.version').read_bytes())
    build = tuple(engine[k] for k in ('MajorVersion', 'MinorVersion', 'PatchVersion', 'Changelist'))
    supported = {'5.8': (5, 8, 4, 58902052), '5.9': (5, 9, 0, 61469031)}
    if supported.get(association) != build:
        raise SystemExit(f'Project requires the approved Unreal {association} build. Check UE_ROOT ({root}, {build}).')


if __name__ == '__main__':
    main(Path(sys.argv[1]), Path(sys.argv[2]))
