# uses-cert: stamp-file GOLD BE85-89A3-1099-A7CF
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

# Frames past the 12-bit immediate of addi, as objdump -d -C of the
# riscv32-esp-elf toolchain prints them. The first function is cut from
# the firmware ELF (8 KB of locals below the 304 B of the addi); its
# epilogue gives the 8 KB back with a positive add.
LARGE_ADD = """\
400aee50 <radio_api::TunerControlAdapter::services() const>:
400aee50:\t7169                \taddi\tsp,sp,-304
400aee52:\t12112623          \tsw\tra,300(sp)
400aee62:\t72f9                \tlui\tt0,0xffffe
400aee64:\t9116                \tadd\tsp,sp,t0
400aef50:\t6289                \tlui\tt0,0x2
400aef52:\t9116                \tadd\tsp,sp,t0
400aef64:\t6155                \taddi\tsp,sp,304
400aef66:\t8082                \tret
"""
LARGE_ADD_NAME = "radio_api::TunerControlAdapter::services() const"
LARGE_ADD_FRAME = 8496

# The same frame from lui and addi, then add; li and add; lui and sub.
LARGE_FORMS = """\
0000000c <big_addi>:
   c:\t72f9                \tlui\tt0,0xffffe
   e:\ted028293          \taddi\tt0,t0,-304 # ffffded0 <push+0xffffdea0>
  12:\t9116                \tadd\tsp,sp,t0
  14:\t8082                \tret

00000016 <big_li>:
  16:\t80000293          \tli\tt0,-2048
  1a:\t9116                \tadd\tsp,sp,t0
  1c:\t8082                \tret

0000001e <big_sub>:
  1e:\t6289                \tlui\tt0,0x2
  20:\t40510133          \tsub\tsp,sp,t0
  24:\t8082                \tret
"""
# The compressed forms, as objdump -M no-aliases prints them.
COMPRESSED_FORMS = """\
00000000 <big_add>:
   2:\t72f9                \tc.lui\tt0,0xffffe
   4:\t9116                \tc.add\tsp,t0
   6:\t6289                \tc.lui\tt0,0x2
   8:\t9116                \tc.add\tsp,t0
   a:\t8082                \tc.jr\tra

00000010 <small_li>:
  10:\t52c1                \tc.li\tt0,-16
  12:\t9116                \tc.add\tsp,t0
  14:\t8082                \tc.jr\tra
"""
LARGE_FRAMES = {"big_addi": 8496, "big_li": 2048, "big_sub": 8192,
                "big_add": 8192, "small_li": 16}

# The leaf moves the stack by a register whose value is not known.
LEAF_FRAME_LINE = "40000020:\t7139                \taddi\tsp,sp,-48\n"
UNKNOWN_ADD_LINE = "40000020:\t913e                \tadd\tsp,sp,a5\n"
UNKNOWN_SUB_LINE = "40000020:\t40f10133          \tsub\tsp,sp,a5\n"
LEAF = "leaf"

# A call may overwrite the temporaries: the lui before it says nothing of
# t0 after it, and the add moves the stack by an unknown amount.
CLOBBERED = """\
00000000 <work>:
   0:\t8082                \tret

00000002 <clobbered>:
   2:\t72f9                \tlui\tt0,0xffffe
   4:\tffdff0ef          \tjal\t0 <work>
   8:\t9116                \tadd\tsp,sp,t0
   a:\t8082                \tret
"""
CLOBBERED_NAME = "clobbered"

# A register overwritten by a value the script cannot know (mv, lw) no
# longer holds the constant loaded before: the add is of unknown size.
OVERWRITTEN = """\
00000000 <overwritten>:
   0:\t72f9                \tlui\tt0,0xffffe
   2:\t82aa                \tmv\tt0,a0
   4:\t9116                \tadd\tsp,sp,t0
   6:\t8082                \tret
"""
OVERWRITTEN_NAME = "overwritten"

# An add that writes another register, as the firmware ELF has it, takes
# nothing from the stack.
OTHER_ADD_LINE = "40000021:\t97aa                \tadd\ta5,a5,a0\n"

# The leaf grows its frame at run time by at most this many bytes, as the
# table declares; the deepest chain then goes through the leaf.
DYNAMIC_BOUND = {"dynamic": [{"function": "leaf", "bytes": 200}]}
DEEPEST_DYNAMIC = 248

# A stack whose budget (stack less a quarter) is exactly the deepest
# chain of the good text: 149 - 37 = 112.
EXACT_STACK = 149

# The leaf calls a ROM function, a symbol outside the disassembly (a real
# line of the firmware ELF), and the size the table may declare for it.
LEAF_EPILOGUE_LINE = "40000022:\t6145                \taddi\tsp,sp,48\n"
ROM_CALL_LINE = ("40000022:\t872080e7          \tjalr\t-1934(ra)"
                 " # 2f0184ec <multi_heap_in_rom_init>\n")
ROM_BOUND = {"bounded": [{"function": "multi_heap_in_rom_init",
                          "bytes": 32}]}
# Entry, worker, leaf and the ROM function: 16 + 32 + 48 + 32.
DEEPEST_ROM = 128

# cm.push of Zcmp reserves the frame and saves the registers.
PUSH = """\
00000030 <push>:
  30:\tb866                \tcm.push\t{ra,s0-s1},-32
  32:\t8082                \tret
"""
PUSH_FRAMES = {"push": 32}

# Two roots: the leaf alone, and the entry whose chain is deeper.
TWO_ROOTS = ("leaf", "task_entry")
