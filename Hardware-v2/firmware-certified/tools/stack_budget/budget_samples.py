# uses-cert: stamp-file GOLD 8DD0-8C7C-DA7E-2C76
"""A synthetic objdump -d -C text for the stack budget tests, and the
ways it is damaged. Values only, no function."""

# A task entry that calls a worker; the worker calls a leaf directly and
# a handler through a register (an indirect call).
DISASSEMBLY = """\
40000000 <task_entry>:
40000000:\t1141                \taddi\tsp,sp,-16
40000002:\t2039                \tjal\t40000010 <worker>
40000004:\t0141                \taddi\tsp,sp,16
40000006:\t8082                \tret

40000010 <worker>:
40000010:\t7179                \taddi\tsp,sp,-32
40000012:\t2039                \tjal\t40000020 <leaf>
40000014:\t9782                \tjalr\ta5
40000016:\t6145                \taddi\tsp,sp,32
40000018:\t8082                \tret

40000020 <leaf>:
40000020:\t7139                \taddi\tsp,sp,-48
40000022:\t6145                \taddi\tsp,sp,48
40000024:\t8082                \tret

40000030 <handler>:
40000030:\t7121                \taddi\tsp,sp,-64
40000032:\t6145                \taddi\tsp,sp,64
40000034:\t8082                \tret
"""

# The leaf with a frame that no longer fits the budget.
LEAF_FRAME = "addi\tsp,sp,-48\n"
INFLATED_LEAF_FRAME = "addi\tsp,sp,-4000\n"

# The handler calls the worker again: a recursion.
HANDLER_RETURN = "40000034:\t8082                \tret\n"
HANDLER_CALLS_BACK = (
    "40000034:\t2039                \tjal\t40000010 <worker>\n"
    "40000036:\t8082                \tret\n")

# The task, its stack and the share of it kept free as the margin.
TASK = "sample_task"
ROOT = "task_entry"
STACK = 1024
MARGIN_PERCENT = 25

# A stack of 8 KB keeps a quarter free: 2 KB, not the old fixed 4 KB.
LARGE_STACK = 8192
LARGE_MARGIN = 2048

# Deepest chain of the good text: entry, worker and handler.
DEEPEST = 112
# Deepest chain when the cycle of worker and handler nests twice: the
# entry, the cycle's frames twice, and the leaf it calls.
DEEPEST_RECURSIVE = 256
RECURSION_DEPTH = 2

# The table entry of the indirect call in the worker.
INDIRECT = {"sites": [{"caller": "worker", "targets": ["handler"]}]}
RECURSION = {"recursion": [{"function": "worker", "depth": 2},
                           {"function": "handler", "depth": 2}]}

# A source that declares a task stack, and the entry that names it.
STACK_SOURCE = "constexpr std::uint32_t kSampleStackBytes = 6144;\n"
STACK_FILE = "sample_constants.hpp"
STACK_ENTRY = {"file": STACK_FILE, "constant": "kSampleStackBytes"}
STACK_VALUE = 6144

# A budget file that keeps a quarter of the sample stack free, and the
# margin it gives on that stack.
BUDGET_FILE = "sample_budget.yaml"
BUDGET_TEXT = """\
margin_percent: 25
tasks:
  - name: sample_task
    roots: ["task_entry"]
    stack: {file: sample_constants.hpp, constant: kSampleStackBytes}
"""
STACK_VALUE_MARGIN = 1536
