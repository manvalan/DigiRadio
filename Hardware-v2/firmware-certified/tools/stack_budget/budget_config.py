# uses-cert: stamp-file GOLD 5C55-8133-5E79-9AB1
"""The two hand-written files of the check: the tasks with their roots and
the share of each stack kept as margin (stack_budget.yaml), and the table
of the indirect calls, the functions of a declared size and the bounded
recursions (stack_budget_indirect.yaml). The stack of each task is read from the
constant that the firmware passes to the system, never copied here."""

import re
from pathlib import Path
from typing import NamedTuple

import yaml

import budget_constants as const


# uses-cert: stamp GOLD 1DFF-0FE7-AEB9-4471
class BudgetError(Exception):
    """A configuration the check cannot use: the check fails."""


# uses-cert: stamp GOLD ED81-CF93-ACE2-1AE6
class TaskBudget(NamedTuple):
    """A task: its name, its entry functions and its stack in bytes.
    A summary has no stack: its depth becomes the declared size of its
    root for the tasks."""

    name: str
    roots: tuple
    stack: int


# uses-cert: stamp GOLD CF8F-AA4A-CBD8-99E4
class Budget(NamedTuple):
    """The share of every stack kept free (in percent), the tasks and the
    summaries, measured first."""

    margin_percent: int
    tasks: tuple
    summaries: tuple = ()

    # uses-cert: stamp GOLD 9C29-CE39-6425-EF96
    def margin(self, task):
        """Bytes kept free on the task's stack: the declared share of it.
        A summary has no stack of its own and keeps nothing."""
        if task.stack is None:
            return 0
        return task.stack * self.margin_percent // const.PERCENT


# uses-cert: stamp GOLD 16FC-F1C7-8F9A-56AB
class Site(NamedTuple):
    """The functions an indirect call in the caller may reach."""

    caller: str
    targets: tuple


# uses-cert: stamp GOLD B62F-2356-71EB-011C
class IndirectTable(NamedTuple):
    """Indirect calls, declared sizes, declared recursion depths, the
    calls cut from the graph and the bound of the variable frames
    (alloca, VLA). task_sites holds, per task, entries that replace the
    common ones."""

    sites: tuple
    bounded: dict
    recursion: dict
    task_sites: dict
    cuts: tuple
    dynamic: dict


# uses-cert: stamp GOLD 77F3-C574-D2DF-3784
def _yaml(path):
    """The mapping held by a YAML file."""
    with open(path, encoding="utf-8") as stream:
        loaded = yaml.safe_load(stream)
    if not isinstance(loaded, dict):
        raise BudgetError(f"{path}: not a mapping")
    return loaded


# uses-cert: stamp GOLD DA92-F5FC-02C0-0C5A
def stack_bytes(project, source):
    """The value of the named constant in the named source file."""
    text = (Path(project) / source[const.KEY_FILE]).read_text(
        encoding="utf-8")
    name = source[const.KEY_CONSTANT]
    found = re.search(const.STACK_CONSTANT.format(name=re.escape(name)), text)
    if not found:
        raise BudgetError(f"{name} not found in {source[const.KEY_FILE]}")
    return int(found.group(1))


# uses-cert: stamp GOLD F719-68BC-CA2D-B8B0
def _task(project, entry):
    """One task of the budget file."""
    return TaskBudget(entry[const.KEY_NAME], tuple(entry[const.KEY_ROOTS]),
                      stack_bytes(project, entry[const.KEY_STACK]))


# uses-cert: stamp GOLD DF7C-F815-BA63-E656
def load_budget(path, project):
    """The budget file, with the stacks read from the project sources."""
    loaded = _yaml(path)
    tasks = tuple(_task(project, entry) for entry in loaded[const.KEY_TASKS])
    summaries = tuple(
        TaskBudget(entry[const.KEY_NAME], tuple(entry[const.KEY_ROOTS]), None)
        for entry in loaded.get(const.KEY_SUMMARIES) or ())
    return Budget(int(loaded[const.KEY_MARGIN]), tasks, summaries)


# uses-cert: stamp GOLD 9F24-0BF6-CD4E-29D9
def _sites(entries):
    """The site entries of a list."""
    return tuple(Site(entry[const.KEY_CALLER],
                      tuple(entry.get(const.KEY_TARGETS) or ()))
                 for entry in entries or ())


# uses-cert: stamp GOLD B9D1-731D-EBFA-BBA7
def _numbers(entries, key):
    """{function: number} of a list of entries."""
    return {entry[const.KEY_FUNCTION]: int(entry[key])
            for entry in entries or ()}


# uses-cert: stamp GOLD EB07-D96B-92D1-D1E3
def _cuts(entries):
    """The cut calls of a list, as (caller, callee) sites."""
    return tuple(Site(entry[const.KEY_CALLER], (entry[const.KEY_CALLEE],))
                 for entry in entries or ())


# uses-cert: stamp GOLD 868D-CA92-956D-4243
def indirect_table(loaded):
    """The table from its parsed YAML mapping."""
    per_task = loaded.get(const.KEY_TASK_SITES) or {}
    return IndirectTable(
        _sites(loaded.get(const.KEY_SITES)),
        _numbers(loaded.get(const.KEY_BOUNDED), const.KEY_BYTES),
        _numbers(loaded.get(const.KEY_RECURSION), const.KEY_DEPTH),
        {task: _sites(entries) for task, entries in per_task.items()},
        _cuts(loaded.get(const.KEY_CUTS)),
        _numbers(loaded.get(const.KEY_DYNAMIC), const.KEY_BYTES))


# uses-cert: stamp GOLD DF71-FA10-2109-7CAE
def load_indirect(path):
    """The table of the indirect calls from its file."""
    return indirect_table(_yaml(path))
