#!/usr/bin/env python3
"""The merge gate with the quick daytime plan: build and self-test only.
Tom, 17 Nov 2026: «vil ha rask vei om dagen, som gir omtrent halv leveringstid». The receiver, evidence and regression
probes (and the normal journey) run once in the evening on the day's last build, with the full gate.py.
It loads the repository's own Tools/mergegate/gate.py and only shortens its ORDER, so there is one gate, not two."""
import importlib.util, os, sys
GATE = os.path.expanduser('~/SIGNAL-47/Tools/mergegate/gate.py')
spec = importlib.util.spec_from_file_location('s47_gate', GATE)
gate = importlib.util.module_from_spec(spec); spec.loader.exec_module(gate)
QUICK = [n for n in gate.ORDER if n in ('build', 'self')]
assert QUICK == ['build', 'self'], QUICK
gate.ORDER = QUICK
sys.exit(gate.main())
