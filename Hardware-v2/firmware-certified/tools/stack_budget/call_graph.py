# uses-cert: stamp-file GOLD 80B4-2B51-82F1-72E3
"""The call graph of one task: the direct branches read from the ELF plus
the indirect calls resolved by the hand-written table. A node is the
address of a function, or the name of a symbol outside the disassembly
(ROM code). What the table does not cover is kept as a problem."""

import re
from typing import NamedTuple

import budget_constants as const
from program import name_pattern


# uses-cert: stamp GOLD 3733-219E-012E-3DE7
class Problem(NamedTuple):
    """Something the check cannot measure: kind and function name."""

    kind: str
    name: str


# uses-cert: stamp GOLD 55A9-A36B-321F-230C
class Graph(NamedTuple):
    """Reachable nodes with their successors, frames and problems."""

    edges: dict
    frames: dict
    labels: dict
    problems: tuple


# uses-cert: stamp GOLD F44E-78AE-B2AA-D2AF
class Lookup:
    """Values by function name, where a key may hold "*"."""

    # uses-cert: stamp GOLD 2D81-FE50-8DDE-B4E3
    def __init__(self, pairs):
        """Keeps exact names in a dictionary, patterns in a list. Pairs
        with the same name join their values."""
        self._exact = {}
        self._patterns = []
        for key, value in pairs:
            if const.WILDCARD in key:
                self._patterns.append((re.compile(name_pattern(key)), value))
            else:
                self._exact.setdefault(key, []).append(value)

    # uses-cert: stamp GOLD D95C-EA99-4000-BC89
    def values(self, name):
        """Every value whose key matches the name, exact ones first."""
        found = list(self._exact.get(name, ()))
        found += [value for pattern, value in self._patterns
                  if pattern.fullmatch(name)]
        return found


# uses-cert: stamp GOLD 9CE0-C1AB-B882-C4DC
class Routes(NamedTuple):
    """Where the indirect calls of one task go: the task's own entries,
    the common ones, and the calls cut from the graph."""

    own: Lookup
    common: Lookup
    cuts: Lookup


# uses-cert: stamp GOLD B000-7F20-9AA0-406F
def _site_lookup(sites):
    """The targets of the sites, by caller."""
    return Lookup((site.caller, site.targets) for site in sites)


# uses-cert: stamp GOLD 029B-5517-0B7C-608F
def task_routes(table, task):
    """The routes of one task, with its own entries first."""
    cuts = Lookup((cut.caller, re.compile(name_pattern(cut.targets[0])))
                  for cut in table.cuts)
    return Routes(_site_lookup(table.task_sites.get(task, ())),
                  _site_lookup(table.sites), cuts)


# uses-cert: stamp GOLD B438-17FF-5CDB-B6CA
class Declared:
    """What the table declares by hand: the bytes of bounded functions,
    the variable part of frames and the depth of recursions."""

    # uses-cert: stamp GOLD 7C00-4363-677D-FDC7
    def __init__(self, table):
        """Indexes the three declarations of the table."""
        self._bounded = Lookup(table.bounded.items())
        self._depths = Lookup(table.recursion.items())
        self._dynamic = Lookup(table.dynamic.items())

    # uses-cert: stamp GOLD 4555-A2CA-985A-D380
    def bounded(self, name):
        """Bytes declared by hand for the function and everything it
        calls, or None. A bounded function is not followed."""
        values = self._bounded.values(name)
        return max(values) if values else None

    # uses-cert: stamp GOLD 9605-4B4C-8754-8F55
    def variable(self, name):
        """Bytes declared for the variable part of the function's frame,
        or None."""
        values = self._dynamic.values(name)
        return max(values) if values else None

    # uses-cert: stamp GOLD 9D05-784B-C263-1C84
    def depth(self, name):
        """Recursion depth declared by hand for the function, or None."""
        values = self._depths.values(name)
        return max(values) if values else None


# uses-cert: stamp GOLD C8C9-28DB-94F8-EEDD
class Resolver:
    """Answers, for one task, where indirect calls go; declared holds
    the frames and recursion depths written by hand."""

    # uses-cert: stamp GOLD 7044-3712-C0D0-DF7E
    def __init__(self, program, table, task):
        """Uses the task entries before the common ones."""
        self._program = program
        self._routes = task_routes(table, task)
        self.declared = Declared(table)
        self._missing = []

    # uses-cert: stamp GOLD 8BDE-61A0-2815-71E4
    def targets(self, caller):
        """Addresses the indirect calls of the caller may reach, or None
        when the table has no entry for it."""
        lists = self._routes.own.values(caller) or \
            self._routes.common.values(caller)
        if not lists:
            return None
        return tuple(address for targets in lists for target in targets
                     for address in self._addresses(target))

    # uses-cert: stamp GOLD 175F-5BCC-AD08-9111
    def _addresses(self, target):
        """Functions named by a target; an unknown one is a problem."""
        found = self._program.find(target)
        if not found:
            self._missing.append(Problem(const.NO_TARGET, target))
        return found

    # uses-cert: stamp GOLD 592D-CFC8-1BBF-7B1B
    def kept(self, caller, callees):
        """The callees whose call from the caller is not cut."""
        cuts = self._routes.cuts.values(caller)
        return tuple(callee for callee in callees
                     if not any(cut.fullmatch(callee[1]) for cut in cuts))

    # uses-cert: stamp GOLD 1BEE-CB5D-F069-0245
    def missing(self):
        """Targets of the table that name no function of the ELF."""
        return tuple(dict.fromkeys(self._missing))


# uses-cert: stamp GOLD 982C-E20C-4A9E-287F
class _Walk:
    """Follows the graph of one task from its roots."""

    # uses-cert: stamp GOLD BB67-C3BF-887A-73F6
    def __init__(self, program, resolver):
        """Starts with nothing reached."""
        self._program = program
        self._resolver = resolver
        self._edges = {}
        self._problems = []

    # uses-cert: stamp GOLD 260A-C414-BEA5-75D8
    def follow(self, roots):
        """Reaches every node from the roots."""
        pending = list(roots)
        while pending:
            node = pending.pop()
            if node not in self._edges:
                self._edges[node] = self._successors(node)
                pending.extend(self._edges[node])

    # uses-cert: stamp GOLD E6C7-1B5F-8A91-70F9
    def _successors(self, node):
        """Functions and outside symbols the node may branch to, less
        the calls the table cuts."""
        if isinstance(node, str):
            return ()
        function = self._program.function(node)
        if self._resolver.declared.bounded(function.name) is not None:
            return ()
        named = [(callee, self._label(callee))
                 for callee in self._callees(function)]
        kept = self._resolver.kept(function.name, named)
        return tuple(callee for callee, _ in kept)

    # uses-cert: stamp GOLD F7E2-05AF-C2A9-59E3
    def _callees(self, function):
        """Direct and resolved indirect callees of the function."""
        exits = self._program.exits(function)
        if not exits.indirect:
            return exits.functions + exits.outside
        resolved = self._resolver.targets(function.name)
        if resolved is None:
            self._problems.append(Problem(const.UNRESOLVED, function.name))
            resolved = ()
        return tuple(dict.fromkeys(
            exits.functions + exits.outside + resolved))

    # uses-cert: stamp GOLD 50EE-7820-0BFA-F0E2
    def graph(self):
        """The reached graph with its frames and problems."""
        frames, labels = {}, {}
        for node in self._edges:
            labels[node] = self._label(node)
            frames[node] = self._frame(node, labels[node])
        problems = self._problems + list(self._resolver.missing())
        return Graph(self._edges, frames, labels, tuple(problems))

    # uses-cert: stamp GOLD D3FB-E4A0-997C-B3F2
    def _label(self, node):
        """The name shown for the node."""
        if isinstance(node, str):
            return node
        return self._program.function(node).name

    # uses-cert: stamp GOLD 664E-02BC-84A8-6969
    def _frame(self, node, label):
        """Bytes of the node's frame; 0 and a problem when unknown."""
        declared = self._resolver.declared.bounded(label)
        if declared is not None:
            return declared
        if isinstance(node, str):
            self._problems.append(Problem(const.NO_FRAME, label))
            return 0
        return self._own_frame(self._program.function(node))

    # uses-cert: stamp GOLD BC9A-B41F-30D1-A557
    def _own_frame(self, function):
        """Bytes of a function's prologue, plus the declared bound of
        the part that grows at run time; a problem when that is not
        declared."""
        if not function.dynamic:
            return function.frame
        variable = self._resolver.declared.variable(function.name)
        if variable is None:
            self._problems.append(Problem(const.DYNAMIC, function.name))
            variable = 0
        return function.frame + variable


# uses-cert: stamp GOLD 1897-7184-2381-22FB
def task_graph(program, resolver, roots):
    """The graph a task can reach from its root addresses."""
    walk = _Walk(program, resolver)
    walk.follow(roots)
    return walk.graph()
