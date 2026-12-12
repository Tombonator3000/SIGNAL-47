import json, os, tempfile, time, unittest
import gate

FX = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fixtures')
CH = gate.load_checks()


def fx(n):
    with open(os.path.join(FX, n)) as f:
        return f.read()


class Logs(unittest.TestCase):
    def test_hitch_replay_does_not_count(self):
        for key, log in [('rx', 'rx_ok.log'), ('regress', 'regress_ok.log'),
                         ('self', 'self_ok.log'), ('evidence', 'evidence_ok.log')]:
            with self.subTest(key=key):
                text = fx(log)
                replay = 'LogS47Play: Display: S47 PLAY: HITCH | log: ' + text.replace('\n', ' ')
                self.assertEqual(gate.judge(CH[key], replay)['pass_count'], 0)
                r = gate.judge(CH[key], text + '\n' + replay)
                self.assertEqual(r['pass_count'], gate.judge(CH[key], text)['pass_count'])
                self.assertEqual(gate.judge(CH[key], text + '\nS47 FAIL')['verdict'], 'FAIL')

    def test_freeform_report_requires_direct_results(self):
        for key, scope, stage in [('rx', 'internal-control-native', 84), ('regress', 'full', 31)]:
            with self.subTest(key=key):
                body = 'LogTemp: Display: S47 Freeform PASS stage0: initial\n'
                body += f'LogTemp: Display: S47 Freeform PASS stage{stage}: checked\n'
                end = 'LogTemp: Display: S47 Freeform result PASS: OK\n'
                row = {'pass': True, 'check': 'checked', 'stage': stage}
                report = {'scope': scope, 'status': 'PASS', 'checks': 2, 'evidence': [dict(row, stage=0, check='initial'), row]}
                self.assertIsNone(gate.report_error(key, body + end, report))
                self.assertTrue(gate.report_error(key, body, report))
                self.assertTrue(gate.report_error(key, end + body, report))
                self.assertTrue(gate.report_error(key, body + end + end, report))
                self.assertTrue(gate.report_error(key, body + end, dict(report, scope='field-and-events')))
                self.assertTrue(gate.report_error(key, body + body + end, report))
                self.assertTrue(gate.report_error(key, end, report))
                self.assertTrue(gate.report_error(key, body + end, dict(report, evidence=[dict(row, **{'pass': False})])))

    def test_evidence_report_requires_continue(self):
        points = [{'crossPoint': i} for i in range(5)]
        report = {'stage': 78, 'ordinaryContinues': 1, 'status': 'PASS', 'checks': 2, 'crossPointsObserved': 5,
                  'evidence': [{'pass': True, 'check': 'start', 'stage': 0}, *points,
                               {'pass': True, 'check': 'filed', 'stage': 77}]}
        line = ('LogTemp: Display: S47 Evidence PASS: start\n'
                'LogTemp: Display: S47 Evidence PASS: filed\n'
                'LogTemp: Display: S47 Evidence PASS stage78 checks2 walked81.15: OK\n')
        self.assertTrue(gate.report_error('evidence', line + 'LogTemp: Display: S47 Evidence PASS stage78 checks1 walked81.15: OK\n', report))
        self.assertTrue(gate.report_error('evidence', line.replace('checks2', 'checks3'), report))
        self.assertTrue(gate.report_error('evidence', line, dict(report, crossPointsObserved=4)))
        self.assertTrue(gate.report_error('evidence', line, dict(report, evidence=report['evidence'][::6])))
        self.assertIsNone(gate.report_error('evidence', line, report))
        self.assertTrue(gate.report_error('evidence', line, dict(report, ordinaryContinues=0)))
        self.assertTrue(gate.report_error('evidence', line, dict(report, stage=77)))

    def test_missing_report_cannot_pass(self):
        from unittest.mock import patch
        with tempfile.TemporaryDirectory() as path:
            rule = dict(CH['rx'], min_matches=3)
            def success(cmd, stdout, **kwargs):
                stdout.write(fx('rx_ok.log'))
                return gate.subprocess.CompletedProcess(cmd, 0)
            with patch.object(gate, 'probe_command', return_value=[]), patch.object(gate.subprocess, 'run', success):
                result = gate.run_probe('rx', rule, path, None, path, str(time.time_ns()))
            self.assertEqual(result['verdict'], 'FAIL')
            self.assertEqual(result['pass_count'], 3)
            self.assertTrue(result['why'])

    def test_build(self):
        self.assertEqual(gate.judge(CH['build'], fx('build_ok.log'))['verdict'], 'PASS')
        self.assertEqual(gate.judge(CH['build'], 'Result: Failed\n')['verdict'], 'FAIL')

    def test_self(self):
        self.assertEqual(gate.judge(CH['self'], fx('self_ok.log'))['verdict'], 'PASS')
        self.assertEqual(gate.judge(CH['self'], fx('self_ok.log'), rc=1)['verdict'], 'FAIL')
        self.assertEqual(gate.judge(CH['self'], 'ingenting\n')['verdict'], 'FAIL')

    def test_evidence(self):
        self.assertEqual(gate.judge(CH['evidence'], fx('evidence_ok.log'))['verdict'], 'PASS')
        self.assertEqual(gate.judge(CH['evidence'], 'S47 Evidence PASS: x\n')['verdict'], 'FAIL')

    def test_counts(self):
        rule = dict(CH['rx'], min_matches=3)
        self.assertEqual(gate.judge(rule, fx('rx_ok.log'))['verdict'], 'PASS')
        self.assertEqual(gate.judge(CH['rx'], fx('rx_ok.log'))['verdict'], 'FAIL')  # for få

    def test_fail_line(self):
        rule = dict(CH['regress'], min_matches=1)
        r = gate.judge(rule, fx('regress_fail.log'))
        self.assertEqual(r['verdict'], 'FAIL')
        self.assertEqual(r['fail_count'], 1)
        self.assertIn('stage9011', r['fail_lines'][0])

    def test_benign_failed_not_s47(self):
        txt = fx('self_ok.log') + 'LogShaderCompilers: Display: Failed to delete old shader\n'
        self.assertEqual(gate.judge(CH['self'], txt)['verdict'], 'PASS')


class Freeze(unittest.TestCase):
    def mk(self, t, n, inst, age_h=0):
        os.makedirs(os.path.join(t, n))
        p = os.path.join(t, n, 'freeze.json')
        with open(p, 'w') as f:
            f.write('{}')
        os.utime(p, (time.time() - age_h * 3600,) * 2)
        if inst:
            with open(os.path.join(t, n, 'installed.json'), 'w') as f:
                f.write('{}')

    def test_freeze(self):
        with tempfile.TemporaryDirectory() as t:
            pat = t + '/d*/freeze.json'
            self.mk(t, 'd44', False, age_h=48)
            self.mk(t, 'd9', True)
            self.mk(t, 'd73', True)
            self.assertEqual(gate.frozen_deliveries(pat, running=False), [])
            self.mk(t, 'd74', False)  # ny, fersk, uten installed
            self.assertEqual([os.path.basename(x) for x in gate.frozen_deliveries(pat, running=False)], ['d74'])
            self.mk(t, 'd99-failed-1', False)  # ignoreres
            self.assertEqual(len(gate.frozen_deliveries(pat, running=False)), 1)

    def test_old_unfinished_not_locked_unless_running(self):
        with tempfile.TemporaryDirectory() as t:
            self.mk(t, 'd10', False, age_h=10)
            pat = t + '/d*/freeze.json'
            self.assertEqual(gate.frozen_deliveries(pat, running=False), [])
            self.assertEqual(len(gate.frozen_deliveries(pat, running=True)), 1)


class Budget(unittest.TestCase):
    def test_budget(self):
        with tempfile.TemporaryDirectory() as t:
            p = os.path.join(t, 'b.json')
            now = time.time()
            self.assertIsNone(gate.budget_check('x', p))  # intet budsjett = ikke nektet
            gate.budget_start('x', 1, 2, p, now=now)
            self.assertIsNone(gate.budget_check('x', p, now + 60))
            self.assertIn('budsjett brukt', gate.budget_check('x', p, now + 3700))
            gate.budget_tick('x', p)
            self.assertIsNone(gate.budget_check('x', p, now + 60))
            gate.budget_tick('x', p)
            self.assertIn('budsjett brukt', gate.budget_check('x', p, now + 60))
            with open(p) as f:
                self.assertIsNone(json.load(f)['x']['estimated_cost'])


class Plan(unittest.TestCase):
    def test_missing_probe_rejected(self):
        with self.assertRaises(KeyError):
            gate.build_plan({'build': CH['build']}, [])

    def test_quick_and_full_plan(self):
        self.assertEqual([n for n, _, _ in gate.build_plan(CH, [])], ['build', 'self', 'rx', 'evidence', 'regress'])
        self.assertEqual([n for n, _, _ in gate.build_plan(CH, [], quick=True)], ['build', 'self'])
        self.assertEqual(
            [n for n, _, _ in gate.build_plan(CH, ['extra1:-S47Foo:PASS'], quick=True)],
            ['build', 'self', 'extra1'],
        )


if __name__ == '__main__':
    unittest.main()
