# uses-cert: stamp-file GOLD A513-7AE5-F049-E54B
"""Values of the stack budget check (K5): the shapes of the objdump lines,
the instructions that move the stack pointer or leave the function, and
the texts of the report. Values only, no function."""

# objdump -d -C of riscv32-esp-elf: a function header, an instruction, and
# the "<symbol>" that names the target of a branch with a known address.
HEADER = r"^([0-9a-f]+) <(.*)>:$"
INSTRUCTION = (r"^\s*(?P<address>[0-9a-f]+):\t[0-9a-f ]+\t(?P<op>\S+)\t?"
               r"(?P<args>.*)$")
TARGET = r"([0-9a-f]+) <(.*)>\s*$"
HEX_BASE = 16

# The prologue reserves the frame: "addi sp,sp,-N", "cm.push {...},-N" or,
# for frames past the 12-bit immediate, "sub sp,sp,REG" with REG loaded by
# li or lui (+ addi) just before.
FRAME_ADDI = r"^sp,sp,-(\d+)$"
FRAME_PUSH = r"^\{[^}]*\},\s*-(\d+)$"
FRAME_SUB = r"^sp,sp,(\w+)$"
LOAD_IMMEDIATE = r"^(\w+),(-?\d+)$"
LOAD_UPPER = r"^(\w+),(0x[0-9a-f]+|\d+)$"
ADD_IMMEDIATE = r"^(?P<target>\w+),(?P<base>\w+),(?P<offset>-?\d+)$"
LUI_SHIFT = 12
OP_ADDI = "addi"
OP_SUB = "sub"
OP_LI = "li"
OP_LUI = "lui"
PUSH_OPS = frozenset({"cm.push"})

# Branches that leave the function: calls keep the return address, jumps
# do not (a jump to another function is a tail call).
CALL_OPS = frozenset({"jal", "jalr", "c.jal", "c.jalr", "call"})
JUMP_OPS = frozenset({"j", "jr", "c.j", "c.jr", "tail"})
RETURN_OPS = frozenset({"ret"})
RETURN_REGISTER = "ra"
REGISTER_SEPARATORS = r"[,(]"

# Names in the tables: "*" stands for any text, everything else is literal.
WILDCARD = "*"
ANY_TEXT = ".*"

# Default tools and files, relative to the folder of the script.
OBJDUMP = "riscv32-esp-elf-objdump"
OBJDUMP_FLAGS = ("-d", "-C")
BUDGET_FILE = "stack_budget.yaml"
INDIRECT_FILE = "stack_budget_indirect.yaml"
PROJECT_FROM_TOOLS = "../.."
STACK_CONSTANT = r"\b{name}\b[^;=]*?(?:=\s*|\{{)\s*(\d+)"

# Keys of the two YAML files.
KEY_MARGIN = "margin_percent"
# The margin is declared in hundredths of each stack.
PERCENT = 100
KEY_TASKS = "tasks"
KEY_NAME = "name"
KEY_ROOTS = "roots"
KEY_STACK = "stack"
KEY_FILE = "file"
KEY_CONSTANT = "constant"
KEY_SITES = "sites"
KEY_CALLER = "caller"
KEY_TARGETS = "targets"
KEY_BOUNDED = "bounded"
KEY_FUNCTION = "function"
KEY_BYTES = "bytes"
KEY_RECURSION = "recursion"
KEY_DEPTH = "depth"
KEY_TASK_SITES = "task_sites"
KEY_CUTS = "cuts"
KEY_SUMMARIES = "summaries"
KEY_DYNAMIC = "dynamic"
KEY_CALLEE = "callee"

# Report.
NAME_WIDTH = 150
ELLIPSIS = "..."
PASS = "PASS"
FAIL = "FAIL"
SUMMARY = ("{task}: stack {stack} B, margin {margin} B, budget {budget} B,"
           " deepest {depth} B, spare {spare} B: {verdict}")
SUMMARY_OF = ("{task}: summary of {roots}, deepest {depth} B, declared"
              " as their size for the tasks: {verdict}")
CHAIN_LINE = "  {frame:>6}  {name}"
CHAIN_HEAD = "  deepest chain (frame in bytes, root first):"
RECURSION_MARK = " (recursion x{depth})"
PROBLEM_LINE = "  {kind}: {name}"
UNRESOLVED = "indirect call without an entry in the table"
NO_FRAME = "function not in the ELF and not bounded"
DYNAMIC = "frame of unknown size (alloca or VLA) and not bounded"
CYCLE = "recursion without a declared depth"
NO_ROOT = "root not found in the ELF"
NO_TARGET = "target in the table not found in the ELF"
