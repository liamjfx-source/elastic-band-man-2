import math,unittest
from brake_run import brake_run,grades
from RivercrestGrandCoasterBrake import _route
from northern_reach_plan import height
class BrakeRunTests(unittest.TestCase):
    def fixture(self):
        return _route(996.,height,lambda x,y:-40000.)
    def test_grade_and_level_train(self):
        p=self.fixture()
        q,r=brake_run(p,lambda p:p[2]-height(*p[:2])>95.)
        self.assertLessEqual(r['new_max_grade'],.17)
        self.assertGreaterEqual(r['flat_lead_m'],13.)
        self.assertLess(r['new_max_grade'],r['old_max_grade'])
        self.assertEqual(p[:r['start_index']],q[:r['start_index']])
        self.assertEqual([a[:2] for a in p],[a[:2] for a in q])
        self.assertEqual(q[-1][2],q[0][2])
    def test_correct_steep_spike(self):
        p=self.fixture()
        p[-4]=(p[-4][0],p[-4][1],p[-4][2]+1100.)
        q,r=brake_run(p)
        self.assertGreater(r['old_max_grade'],1.)
        self.assertLessEqual(r['new_max_grade'],.17)
        self.assertEqual(q[-4][2],q[0][2])
    def test_blocker_fails_closed(self):
        with self.assertRaises(RuntimeError):
            brake_run(self.fixture(),lambda p:False)
if __name__=='__main__':unittest.main()
