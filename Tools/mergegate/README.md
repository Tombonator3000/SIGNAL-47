# mergegate

Flettemanus: hver oppgave har egen gren og eget budsjett; grenen flettes bare hvis prøvene består.

    python3 Tools/mergegate/gate.py budget start <oppgave> --hours 3 --rounds 4
    python3 Tools/mergegate/gate.py merge claude/<gren> --dry
    python3 Tools/mergegate/gate.py merge claude/<gren> [--into claude/freeform-20261112] [--extra "navn:args:pass-regex"] [--budget-min N] [--push]
    python3 Tools/mergegate/gate.py budget tick|status [<oppgave>]

`merge` kjører i hovedkopien (`--repo`, standard ~/SIGNAL-47). Den nekter hvis hovedkopien er skitten eller ikke står på `--into`, hvis budsjettet er brukt, eller hvis den nyeste leveransemappa (høyeste d<N, uten "failed") har freeze.json uten installed.json og enten en leveranse kjører eller freeze er yngre enn 6 timer. Deretter kjører den `git merge --no-ff`, bygg og fire prøver (self, rx, evidence, regress) via `q.py`. Reglene ligger i `checks.json`. Ved FAIL: `reset --hard` til forrige HEAD, men bare hvis HEAD fortsatt er flettecommiten. Ved PASS beholdes fletten (ingen push uten `--push`).

Rapport: `~/scratch-bm/mergegate/<dato>-<gren>/report.md` og `report.json`, logger i `logs/`. Budsjett: `~/scratch-bm/mergegate/budgets.json`. Penger og tokens måles ikke; `estimated_cost` fylles av hovedøkten. Hver `merge` teller som en runde. OPPGAVER føres av hovedøkten.

Tester: `cd Tools/mergegate && python3 -m unittest test_gate`.
