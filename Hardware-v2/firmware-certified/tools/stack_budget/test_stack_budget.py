# uses-cert: stamp-file GOLD 4626-5003-509F-FB3E
"""Tests of the stack budget check on a synthetic disassembly."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))

import budget_config  # noqa: E402
import budget_constants as const  # noqa: E402
import budget_samples as samples  # noqa: E402
import stack_budget  # noqa: E402


# uses-cert: stamp GOLD 9F7F-2661-D471-AB8F
def _outcome(text, loaded, stack=samples.STACK):
    """The outcome of the sample task on a disassembly and a table."""
    task = budget_config.TaskBudget(samples.TASK, (samples.ROOT,), stack)
    budget = budget_config.Budget(samples.MARGIN_PERCENT, (task,))
    table = budget_config.indirect_table(loaded)
    (outcome,) = stack_budget.check(text.splitlines(), budget, table)
    return outcome


# uses-cert: stamp GOLD 7116-6C85-EA0B-75CD
def _kinds(outcome):
    """The kinds of the problems of an outcome."""
    return {problem.kind for problem in outcome.problems}


# uses-cert: stamp GOLD 4304-88BA-02A2-1CC5
class StackBudgetTest(unittest.TestCase):
    """The check passes the good text and fails each damage."""

    # uses-cert: stamp GOLD C919-1462-B976-F78F
    def test_good_text_passes(self):
        """The deepest chain goes through the indirect target."""
        outcome = _outcome(samples.DISASSEMBLY, samples.INDIRECT)
        self.assertTrue(outcome.passed())
        self.assertEqual(outcome.chain.depth, samples.DEEPEST)

    # uses-cert: stamp GOLD 17CA-86F8-3479-0417
    def test_inflated_frame_fails(self):
        """A frame that grows past the budget fails the task."""
        text = samples.DISASSEMBLY.replace(samples.LEAF_FRAME,
                                           samples.INFLATED_LEAF_FRAME)
        outcome = _outcome(text, samples.INDIRECT)
        self.assertFalse(outcome.passed())
        self.assertLess(outcome.spare(), 0)

    # uses-cert: stamp GOLD 24DA-B95B-639E-2B05
    def test_missing_indirect_entry_fails(self):
        """An indirect call that the table does not resolve fails."""
        outcome = _outcome(samples.DISASSEMBLY, {})
        self.assertFalse(outcome.passed())
        self.assertIn(const.UNRESOLVED, _kinds(outcome))

    # uses-cert: stamp GOLD 92D5-648C-F8F3-4CFF
    def test_recursion_without_depth_fails(self):
        """A call cycle with no declared depth fails the task."""
        text = samples.DISASSEMBLY.replace(samples.HANDLER_RETURN,
                                           samples.HANDLER_CALLS_BACK)
        outcome = _outcome(text, samples.INDIRECT)
        self.assertFalse(outcome.passed())
        self.assertIn(const.CYCLE, _kinds(outcome))

    # uses-cert: stamp GOLD E5E0-7382-ED42-D6AD
    def test_recursion_with_depth_counts_twice(self):
        """A declared depth multiplies the frames of the cycle."""
        text = samples.DISASSEMBLY.replace(samples.HANDLER_RETURN,
                                           samples.HANDLER_CALLS_BACK)
        outcome = _outcome(text, {**samples.INDIRECT, **samples.RECURSION})
        self.assertTrue(outcome.passed())
        self.assertEqual(outcome.chain.depth, samples.DEEPEST_RECURSIVE)

    # uses-cert: stamp GOLD 60F4-60F4-F13B-93EE
    def test_stack_read_from_source(self):
        """The stack of a task comes from the firmware constant."""
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / samples.STACK_FILE
            source.write_text(samples.STACK_SOURCE, encoding="utf-8")
            found = budget_config.stack_bytes(folder, samples.STACK_ENTRY)
        self.assertEqual(found, samples.STACK_VALUE)

    # uses-cert: stamp GOLD 8146-A32B-8CB4-054E
    def test_margin_is_a_share_of_the_stack(self):
        """An 8 KB stack keeps a quarter of it free, not a fixed 4 KB."""
        outcome = _outcome(samples.DISASSEMBLY, samples.INDIRECT,
                           samples.LARGE_STACK)
        self.assertEqual(outcome.margin, samples.LARGE_MARGIN)
        self.assertEqual(outcome.spare(), samples.LARGE_STACK
                         - samples.LARGE_MARGIN - samples.DEEPEST)

    # uses-cert: stamp GOLD DF15-48C8-FF07-E34B
    def test_budget_file_declares_the_share(self):
        """The budget file gives the margin as a share of each stack."""
        with tempfile.TemporaryDirectory() as folder:
            Path(folder, samples.STACK_FILE).write_text(
                samples.STACK_SOURCE, encoding="utf-8")
            budget_file = Path(folder, samples.BUDGET_FILE)
            budget_file.write_text(samples.BUDGET_TEXT, encoding="utf-8")
            budget = budget_config.load_budget(budget_file, folder)
        (task,) = budget.tasks
        self.assertEqual(budget.margin(task), samples.STACK_VALUE_MARGIN)


if __name__ == "__main__":
    unittest.main()
