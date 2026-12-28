# uses-cert: stamp-file GOLD 23B6-D346-DC4F-5846
"""Stack budget of the firmware tasks (K5), read from the release ELF.

For every task of stack_budget.yaml the check follows the calls from the
task's entry functions, takes each function's frame from its prologue
(addi sp,sp,-N, cm.push, or add/sub of sp by a register loaded with a
constant for frames past 2 KB), resolves the indirect calls with the
hand-written table stack_budget_indirect.yaml and adds the frames of the
deepest chain. The task passes when that chain fits in its stack minus
the margin, a declared share of that stack. An indirect call without an
entry, a frame of unknown size, a ROM symbol without a declared size or a
recursion without a declared depth fails the task.

Usage: stack_budget.py --elf FILE [--objdump TOOL]
       stack_budget.py --disassembly FILE   (text of objdump -d -C)
       [--budget FILE] [--indirect FILE] [--project FOLDER]
Exit status 0 when every task fits, 1 otherwise, 2 on a bad setup.
"""

import argparse
import subprocess
import sys
from pathlib import Path
from typing import NamedTuple

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
# Isolated mode (python3 -I) does not put the script's folder on the path.
sys.path.insert(0, str(HERE))

import budget_config  # noqa: E402
import budget_constants as const  # noqa: E402
from call_graph import Problem, Resolver, task_graph  # noqa: E402
from deepest_path import Weights, deepest_chain, is_recursive  # noqa: E402
from disassembly import read_functions  # noqa: E402
from program import Program  # noqa: E402


# uses-cert: stamp GOLD FB0B-7C4D-F2AF-49F4
class Outcome(NamedTuple):
    """The result of one task: the deepest chain, the names and frames
    to show it, and what could not be measured."""

    task: object
    margin: int
    chain: object
    graph: object
    problems: tuple

    # uses-cert: stamp GOLD 4F2C-633D-CF2A-5788
    def spare(self):
        """Bytes left between the deepest chain and the budget."""
        return self.task.stack - self.margin - self.chain.depth

    # uses-cert: stamp GOLD 0610-72AA-4CAB-B577
    def passed(self):
        """True when the chain fits and nothing was left unmeasured. A
        summary has no stack of its own to fit in."""
        if self.problems or self.chain is None:
            return False
        return self.task.stack is None or self.spare() >= 0


# uses-cert: stamp GOLD A74F-9E61-C80E-BE68
class _Times:
    """How many times the frames of a group count: once, or the depth
    declared for a recursion. A recursion without one is a problem."""

    # uses-cert: stamp GOLD 1009-37BD-0AF7-EC2B
    def __init__(self, resolver, graph):
        """Keeps what the groups are judged against."""
        self._resolver = resolver
        self._graph = graph
        self.problems = []

    # uses-cert: stamp GOLD B806-E676-CD75-CC67
    def __call__(self, group):
        """The times of one group."""
        if not is_recursive(group, self._graph.edges):
            return 1
        labels = [self._graph.labels[node] for node in group]
        depths = [self._resolver.declared.depth(label) for label in labels]
        if None in depths:
            self.problems += [Problem(const.CYCLE, label)
                              for label in labels]
            return 1
        return max(depths)


# uses-cert: stamp GOLD BD55-01A1-07CF-F9A8
class _Roots(NamedTuple):
    """Addresses of a task's entry functions, and the names not found."""

    addresses: tuple
    missing: list


# uses-cert: stamp GOLD 23C8-544D-24AD-F322
class Measured(NamedTuple):
    """The deepest chain of a task, its graph and what could not be
    measured."""

    chain: object
    graph: object
    problems: tuple


# uses-cert: stamp GOLD B81E-2C88-ACEF-3085
def _roots(program, task):
    """Addresses of the task's entry functions, and the missing ones."""
    found = {name: program.find(name) for name in task.roots}
    addresses = tuple(address for name in task.roots
                      for address in found[name])
    missing = [Problem(const.NO_ROOT, name)
               for name in task.roots if not found[name]]
    return _Roots(addresses, missing)


# uses-cert: stamp GOLD 3DA3-18B4-AC14-4ED1
def _measured(graph, times, roots):
    """The deepest chain of the graph and every problem met."""
    weights = Weights(graph.edges, graph.frames, times)
    chain = deepest_chain(weights, roots.addresses) \
        if roots.addresses else None
    found = roots.missing + list(graph.problems) + times.problems
    return Measured(chain, graph, tuple(dict.fromkeys(found)))


# uses-cert: stamp GOLD 1A53-BEF2-172C-85DF
def measure(program, table, task):
    """Measures one task."""
    resolver = Resolver(program, table, task.name)
    roots = _roots(program, task)
    graph = task_graph(program, resolver, roots.addresses)
    return _measured(graph, _Times(resolver, graph), roots)


# uses-cert: stamp GOLD 7EFB-FEFB-0AF4-075C
class _Run(NamedTuple):
    """What every task of one check is measured against."""

    program: object
    table: object
    budget: object

    # uses-cert: stamp GOLD 7CB1-3CA3-90B2-93C9
    def outcome(self, task):
        """The outcome of one task."""
        return Outcome(task, self.budget.margin(task),
                       *measure(self.program, self.table, task))


# uses-cert: stamp GOLD DC7F-E7D6-61AB-6CC9
def _summarized(table, summaries):
    """The table with each summary's depth declared for its roots."""
    bounded = dict(table.bounded)
    for outcome in summaries:
        depth = outcome.chain.depth if outcome.chain else 0
        bounded.update({root: depth for root in outcome.task.roots})
    return table._replace(bounded=bounded)


# uses-cert: stamp GOLD 6AD6-9F1B-0537-9044
def check(lines, budget, table):
    """Measures the summaries, then every task of the budget, on the
    disassembly lines."""
    run = _Run(Program(read_functions(lines)), table, budget)
    summaries = tuple(run.outcome(task) for task in budget.summaries)
    run = run._replace(table=_summarized(table, summaries))
    return summaries + tuple(run.outcome(task) for task in budget.tasks)


# uses-cert: stamp GOLD 0DD8-1B3E-C313-1568
def _short(name):
    """The name cut to the width of the report."""
    if len(name) <= const.NAME_WIDTH:
        return name
    return name[:const.NAME_WIDTH] + const.ELLIPSIS


# uses-cert: stamp GOLD 7BA4-92AB-93E9-1C6B
def _chain_lines(outcome):
    """The lines of the deepest chain, root first."""
    lines = [const.CHAIN_HEAD]
    for group in outcome.chain.groups:
        mark = const.RECURSION_MARK.format(depth=group.times) \
            if group.times > 1 else ""
        for node in group.nodes:
            lines.append(const.CHAIN_LINE.format(
                frame=outcome.graph.frames[node],
                name=_short(outcome.graph.labels[node]) + mark))
    return lines


# uses-cert: stamp GOLD CCEA-3328-7F4E-44E4
def _headline(outcome):
    """The first line of a task's or a summary's outcome."""
    depth = outcome.chain.depth if outcome.chain else 0
    task = outcome.task
    verdict = const.PASS if outcome.passed() else const.FAIL
    if task.stack is None:
        return const.SUMMARY_OF.format(task=task.name, depth=depth,
                                       roots=", ".join(task.roots),
                                       verdict=verdict)
    return const.SUMMARY.format(
        task=task.name, stack=task.stack, margin=outcome.margin,
        budget=task.stack - outcome.margin, depth=depth,
        spare=task.stack - outcome.margin - depth, verdict=verdict)


# uses-cert: stamp GOLD 3D7E-8648-C452-F088
def report(outcome):
    """The lines that describe one task's outcome."""
    lines = [_headline(outcome)]
    lines += [const.PROBLEM_LINE.format(kind=problem.kind,
                                        name=_short(problem.name))
              for problem in outcome.problems]
    return lines + (_chain_lines(outcome) if outcome.chain else [])


# uses-cert: stamp GOLD 561E-7AB8-A398-752D
def _arguments(argv):
    """The command line."""
    parser = argparse.ArgumentParser(description="Stack budget (K5).")
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--elf", help="release ELF of the firmware")
    source.add_argument("--disassembly", help="text of objdump -d -C")
    parser.add_argument("--objdump", default=const.OBJDUMP)
    parser.add_argument("--budget", default=str(HERE / const.BUDGET_FILE))
    parser.add_argument("--indirect",
                        default=str(HERE / const.INDIRECT_FILE))
    parser.add_argument("--project",
                        default=str(HERE / const.PROJECT_FROM_TOOLS))
    return parser.parse_args(argv)


# uses-cert: stamp GOLD B1E6-9909-713B-CE6B
def _lines(arguments):
    """The disassembly, from the file or from objdump on the ELF."""
    if arguments.disassembly:
        return Path(arguments.disassembly).read_text(
            encoding="utf-8").splitlines()
    command = [arguments.objdump, *const.OBJDUMP_FLAGS, arguments.elf]
    return subprocess.run(command, capture_output=True, text=True,
                          check=True).stdout.splitlines()


# uses-cert: stamp GOLD 9545-BFE3-D55D-A3E1
def main(argv=None):
    """Runs the check and prints one block per task."""
    arguments = _arguments(argv)
    try:
        budget = budget_config.load_budget(arguments.budget,
                                           arguments.project)
        table = budget_config.load_indirect(arguments.indirect)
        outcomes = check(_lines(arguments), budget, table)
    except (budget_config.BudgetError, OSError,
            subprocess.CalledProcessError) as error:
        print(f"stack budget: {error}", file=sys.stderr)
        return 2
    for outcome in outcomes:
        print("\n".join(report(outcome)))
    return 0 if all(outcome.passed() for outcome in outcomes) else 1


if __name__ == "__main__":
    sys.exit(main())
