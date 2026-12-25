"""Validate the portable timetable evidence parser with both published trips."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'Tools/Alpine'))
from check_rail_clock import Journey, check, SAMPLE, CALL


class ClockLog(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original = (ROOT / 'Design/Alpine/portable_timetable_20261224.txt').read_text()
        cls.rows = cls.original.splitlines()
        cls.survey = Journey.load()

    def test_prior_record(self):
        report = check(self.original, self.survey)
        self.assertEqual((report['seconds'], report['steps'], report['samples']), (4008.019178, 242904, 201))
        self.assertEqual(report['worst_ms'], 16)
        self.assertLess(report['max_error_m'], .03)
        self.assertEqual([row['station'] for row in report['calls']][4::5], ['Gornergrat', 'Zermatt GGB'])
        self.assertEqual(check(self.original.replace('\n', '\r\n'), self.survey), report)

    def test_repeat_record(self):
        raw = (ROOT / 'Design/Alpine/portable_timetable_c13d6e4.txt').read_text()
        result = check(raw, self.survey)
        self.assertEqual((result['seconds'], result['steps'], result['samples']), (4008.017112, 225118, 187))
        self.assertEqual((result['max_error_m'], result['worst_ms']), (.02770, 32))
        self.assertEqual([r['delta_ms'] for r in result['calls']], [15, 9, 32, 11, 12, 5, 6, 4, 3, 5])
        split = raw.index('Portable stop 5,')
        self.bad(self.original[:self.original.index('Portable stop 5,')] + raw[split:])
        self.bad(raw.replace('225118', '225117', 1))

    def bad(self, raw):
        with self.assertRaises(ValueError):
            check(raw, self.survey)

    def test_no_deleted_or_repeated_lines(self):
        for n, line in enumerate(self.rows):
            self.bad('\n'.join(self.rows[:n] + self.rows[n + 1:]))
            self.bad('\n'.join(self.rows[:n] + [line] + self.rows[n:]))

    def test_every_coordinate_and_clock(self):
        for row in self.rows:
            point = SAMPLE.fullmatch(row)
            if point:
                for key in (1, 2, 3):
                    start, end = point.span(key)
                    for error in (-.1, .1):
                        change = f'{float(point[key]) + error:.2f}'
                        self.bad(self.original.replace(row, row[:start] + change + row[end:], 1))
            call = CALL.fullmatch(row)
            if call:
                for key, replacement in enumerate(('8', '11', '100.000', '1999.000', '2', '501.170'), 1):
                    first, last = call.span(key)
                    self.bad(self.original.replace(row, row[:first] + replacement + row[last:], 1))

    def test_completion(self):
        self.bad('')
        self.bad(self.original + 'SKIP\n')
        for before, after in (('fare 4', 'fare 0'), ('242904', '242900'), ('4008.019178', '4008.500000'),
                              ('Live portable monotonic', 'Synthetic delta'), ('509.398', 'nan'),
                              ('chainage 32.65', 'chainage 0.00')):
            self.assertIn(before, self.original)
            self.bad(self.original.replace(before, after, 1))

    def test_kinematics(self):
        for reverse in (False, True):
            for a, b, start, end in self.survey.sections(reverse):
                self.assertAlmostEqual(self.survey.metres(reverse, start), a)
                self.assertAlmostEqual(self.survey.metres(reverse, end), b)
                self.assertAlmostEqual(self.survey.metres(reverse, end + 1.59), b)
                speed = self.survey.speed * (-1 if reverse else 1)
                self.assertAlmostEqual(self.survey.metres(reverse, start + 12), a + speed * 6)
                self.assertAlmostEqual(self.survey.metres(reverse, end - 12), b - speed * 6)
                self.assertAlmostEqual(self.survey.metres(reverse, (start + end) / 2), (a + b) / 2)


if __name__ == '__main__':
    unittest.main()
