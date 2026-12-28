# uses-cert: stamp-file GOLD E13A-99AA-63DC-3344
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
import disassembly  # noqa: E402
import stack_budget  # noqa: E402


# uses-cert: stamp GOLD 1780-610F-1016-4EE2
def _outcome(text, loaded, stack=samples.STACK):
    """The outcome of the sample task on a disassembly and a table."""
    task = budget_config.TaskBudget(samples.TASK, (samples.ROOT,), stack)
    return _task_outcome(text, loaded, task)


# uses-cert: stamp GOLD 304B-E033-EAC5-9379
def _task_outcome(text, loaded, task):
    """The outcome of one task on a disassembly and a table."""
    budget = budget_config.Budget(samples.MARGIN_PERCENT, (task,))
    table = budget_config.indirect_table(loaded)
    (outcome,) = stack_budget.check(text.splitlines(), budget, table)
    return outcome


# uses-cert: stamp GOLD 7116-6C85-EA0B-75CD
def _kinds(outcome):
    """The kinds of the problems of an outcome."""
    return {problem.kind for problem in outcome.problems}


# uses-cert: stamp GOLD 1BF7-3C1D-86CC-2C9D
def _frames(text):
    """{name: frame} of the functions of a disassembly."""
    functions = disassembly.read_functions(text.splitlines())
    return {function.name: function.frame for function in functions}


# uses-cert: stamp GOLD BD02-C3B8-0507-725C
def _dynamic(text, name):
    """Times the named function moves the stack by an unknown amount."""
    functions = disassembly.read_functions(text.splitlines())
    (function,) = [found for found in functions if found.name == name]
    return function.dynamic


# uses-cert: stamp GOLD 1684-A173-6639-4E9E
class FrameTest(unittest.TestCase):
    """The frame of a function is read from its prologue."""

    # uses-cert: stamp GOLD 2A6B-AA18-3932-6581
    def test_large_frame_of_add_counts(self):
        """lui and add sp,sp,t0 reserve 8 KB past the addi; the add of
        the epilogue gives it back and takes nothing."""
        frames = _frames(samples.LARGE_ADD)
        self.assertEqual(frames[samples.LARGE_ADD_NAME],
                         samples.LARGE_ADD_FRAME)

    # uses-cert: stamp GOLD 39E2-FF9C-9A04-1F14
    def test_large_frame_forms_count(self):
        """lui and addi, li, or a positive sub reserve the frame too."""
        frames = _frames(samples.LARGE_FORMS + samples.COMPRESSED_FORMS)
        self.assertEqual(frames, samples.LARGE_FRAMES)

    # uses-cert: stamp GOLD 4721-006D-5DD6-0A4C
    def test_add_of_unknown_register_is_dynamic(self):
        """add sp,sp,REG with no known REG moves the stack by an unknown
        amount, and the task fails."""
        text = samples.DISASSEMBLY.replace(samples.LEAF_FRAME_LINE,
                                           samples.UNKNOWN_ADD_LINE)
        self.assertEqual(_dynamic(text, samples.LEAF), 1)
        outcome = _outcome(text, samples.INDIRECT)
        self.assertFalse(outcome.passed())
        self.assertIn(const.DYNAMIC, _kinds(outcome))

    # uses-cert: stamp GOLD 0F48-EF09-3149-B2BB
    def test_call_forgets_the_constants(self):
        """A constant loaded before a call is unknown after it."""
        self.assertEqual(_dynamic(samples.CLOBBERED,
                                  samples.CLOBBERED_NAME), 1)

    # uses-cert: stamp GOLD B93D-F7FB-FEE2-10ED
    def test_overwritten_register_forgets_the_constant(self):
        """A constant overwritten by an unknown value (mv) is forgotten:
        the add of that register to sp is dynamic."""
        self.assertEqual(_dynamic(samples.OVERWRITTEN,
                                  samples.OVERWRITTEN_NAME), 1)

    # uses-cert: stamp GOLD EC7D-2F36-05DA-6ED3
    def test_add_of_another_register_takes_nothing(self):
        """add a5,a5,a0 does not move the stack."""
        text = samples.DISASSEMBLY.replace(
            samples.LEAF_FRAME_LINE,
            samples.LEAF_FRAME_LINE + samples.OTHER_ADD_LINE)
        self.assertEqual(_dynamic(text, samples.LEAF), 0)
        self.assertEqual(_frames(text), _frames(samples.DISASSEMBLY))

    # uses-cert: stamp GOLD D54C-9CFB-9190-BF21
    def test_sub_of_unknown_register_is_dynamic(self):
        """sub sp,sp,REG with no known REG (alloca) fails the task."""
        text = samples.DISASSEMBLY.replace(samples.LEAF_FRAME_LINE,
                                           samples.UNKNOWN_SUB_LINE)
        self.assertEqual(_dynamic(text, samples.LEAF), 1)
        outcome = _outcome(text, samples.INDIRECT)
        self.assertFalse(outcome.passed())
        self.assertIn(const.DYNAMIC, _kinds(outcome))

    # uses-cert: stamp GOLD 15BD-B392-E540-7318
    def test_declared_dynamic_part_counts(self):
        """A bound in the table adds the variable part to the frame."""
        text = samples.DISASSEMBLY.replace(samples.LEAF_FRAME_LINE,
                                           samples.UNKNOWN_SUB_LINE)
        outcome = _outcome(text, {**samples.INDIRECT,
                                  **samples.DYNAMIC_BOUND})
        self.assertTrue(outcome.passed())
        self.assertEqual(outcome.chain.depth, samples.DEEPEST_DYNAMIC)

    # uses-cert: stamp GOLD 98EF-5EAF-1576-F2B9
    def test_push_frame_counts(self):
        """cm.push reserves the bytes it names."""
        self.assertEqual(_frames(samples.PUSH), samples.PUSH_FRAMES)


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


# uses-cert: stamp GOLD A811-B2A9-FCB0-9314
class BudgetEdgeTest(unittest.TestCase):
    """The verdict at the edges: the last byte of the budget, symbols
    without a frame and tasks with more than one root."""

    # uses-cert: stamp GOLD 9FCF-9014-93FA-8BEE
    def test_exactly_zero_spare_passes(self):
        """A chain that fills the budget to the byte passes."""
        outcome = _outcome(samples.DISASSEMBLY, samples.INDIRECT,
                           samples.EXACT_STACK)
        self.assertEqual(outcome.spare(), 0)
        self.assertTrue(outcome.passed())

    # uses-cert: stamp GOLD 2B48-5174-CD26-98C8
    def test_one_byte_over_fails(self):
        """One byte less of stack leaves the chain one byte over."""
        outcome = _outcome(samples.DISASSEMBLY, samples.INDIRECT,
                           samples.EXACT_STACK - 1)
        self.assertEqual(outcome.spare(), -1)
        self.assertFalse(outcome.passed())

    # uses-cert: stamp GOLD AD72-D18F-17E7-98D1
    def test_outside_symbol_without_size_fails(self):
        """A ROM function with no size in the table fails the task."""
        text = samples.DISASSEMBLY.replace(
            samples.LEAF_EPILOGUE_LINE,
            samples.ROM_CALL_LINE + samples.LEAF_EPILOGUE_LINE)
        outcome = _outcome(text, samples.INDIRECT)
        self.assertFalse(outcome.passed())
        self.assertIn(const.NO_FRAME, _kinds(outcome))

    # uses-cert: stamp GOLD 011B-66C5-EB06-74F0
    def test_outside_symbol_with_size_passes(self):
        """The size the table declares for a ROM function is used."""
        text = samples.DISASSEMBLY.replace(
            samples.LEAF_EPILOGUE_LINE,
            samples.ROM_CALL_LINE + samples.LEAF_EPILOGUE_LINE)
        outcome = _outcome(text, {**samples.INDIRECT, **samples.ROM_BOUND})
        self.assertTrue(outcome.passed())
        self.assertEqual(outcome.chain.depth, samples.DEEPEST_ROM)

    # uses-cert: stamp GOLD 2F50-292A-803A-EAD1
    def test_deepest_of_several_roots(self):
        """With several roots the task takes the deepest chain."""
        task = budget_config.TaskBudget(samples.TASK, samples.TWO_ROOTS,
                                        samples.STACK)
        outcome = _task_outcome(samples.DISASSEMBLY, samples.INDIRECT, task)
        self.assertEqual(outcome.chain.depth, samples.DEEPEST)


if __name__ == "__main__":
    unittest.main()
