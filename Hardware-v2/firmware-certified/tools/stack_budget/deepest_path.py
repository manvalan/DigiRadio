# uses-cert: stamp-file GOLD 60D1-07B5-FEC2-92C6
"""The deepest chain of frames from a root. Recursive functions form
strongly connected groups: a group counts its frames as many times as
its declared depth, and a group without a declared depth is a problem."""

from typing import NamedTuple


# uses-cert: stamp GOLD B243-6D51-C053-EBEC
class Chain(NamedTuple):
    """Total bytes and the groups of the deepest chain, root first."""

    depth: int
    groups: tuple


# uses-cert: stamp GOLD 153B-0C22-F072-3BE8
class Group(NamedTuple):
    """A function, or functions calling one another, and how many times
    their frames are counted."""

    nodes: tuple
    times: int


# uses-cert: stamp GOLD AE78-4D7D-A39D-5FC1
class _Components:
    """Tarjan's strongly connected components, without recursion so a
    deep graph does not exhaust the Python stack. The groups come out
    callees first."""

    # uses-cert: stamp GOLD D29B-F5E8-750A-0ACE
    def __init__(self, edges):
        """Prepares the search over the edges."""
        self._edges = edges
        self._index = {}
        self._low = {}
        self._open = []
        self._opened = set()
        self._groups = []

    # uses-cert: stamp GOLD E108-08CC-C98C-7EF7
    def search(self, root):
        """Finds the groups reachable from the root."""
        if root in self._index:
            return
        self._number(root)
        work = [self._item(root)]
        while work:
            self._step(work)

    # uses-cert: stamp GOLD 28A3-C708-41DC-9CDE
    def _number(self, node):
        """Numbers the node and opens it."""
        self._index[node] = self._low[node] = len(self._index)
        self._open.append(node)
        self._opened.add(node)

    # uses-cert: stamp GOLD 8F95-825D-B734-DE31
    def _item(self, node):
        """The work item of a node: the node and its callees to visit."""
        return node, iter(self._edges.get(node, ()))

    # uses-cert: stamp GOLD AE89-F45A-AF31-90B6
    def _step(self, work):
        """Advances the search by one edge, or closes a node."""
        node, children = work[-1]
        child = next(children, None)
        if child is None:
            work.pop()
            self._close(node, work)
        elif child not in self._index:
            self._number(child)
            work.append(self._item(child))
        elif child in self._opened:
            self._low[node] = min(self._low[node], self._index[child])

    # uses-cert: stamp GOLD 2A8A-ADF7-D5FE-9E6D
    def _close(self, node, work):
        """Passes the low link up and emits a finished group."""
        if work:
            parent = work[-1][0]
            self._low[parent] = min(self._low[parent], self._low[node])
        if self._low[node] == self._index[node]:
            self._emit(node)

    # uses-cert: stamp GOLD E526-FAB7-1753-75B3
    def _emit(self, node):
        """Takes the group rooted at the node off the open stack."""
        at = self._open.index(node)
        group = tuple(self._open[at:])
        self._groups.append(group)
        self._opened.difference_update(group)
        del self._open[at:]

    # uses-cert: stamp GOLD 9BBB-FE15-1AA5-F373
    def groups(self):
        """The groups found, callees before callers."""
        return tuple(self._groups)


# uses-cert: stamp GOLD E24E-DE8F-FEED-AD18
def components(edges, roots):
    """Strongly connected groups reachable from the roots, callees
    first."""
    search = _Components(edges)
    for root in roots:
        search.search(root)
    return search.groups()


# uses-cert: stamp GOLD BD86-5C90-E86B-5A68
def is_recursive(group, edges):
    """True when the group calls itself: more than one node, or a node
    that calls itself."""
    first = group[0]
    return len(group) > 1 or first in edges.get(first, ())


# uses-cert: stamp GOLD 8256-7D23-D414-C5E9
class Weights(NamedTuple):
    """The graph to measure: successors and frame bytes of each node,
    and times(group), how many times a group's frames count."""

    edges: dict
    frames: dict
    times: object


# uses-cert: stamp GOLD F473-2337-1645-F5CA
class _Longest:
    """Longest chain over the groups, which come callees first."""

    # uses-cert: stamp GOLD F110-67F9-0C2C-870E
    def __init__(self, weights):
        """Starts with no group measured."""
        self._weights = weights
        self._member = {}
        self._best = {}
        self._next = {}

    # uses-cert: stamp GOLD CE67-4A07-B0CD-115F
    def add(self, group):
        """Measures a group whose callees are already measured."""
        for node in group:
            self._member[node] = group
        deepest = self._deepest_callee(group)
        below = self._best[deepest] if deepest else 0
        self._best[group] = self._cost(group) + below
        self._next[group] = deepest

    # uses-cert: stamp GOLD C4C9-8036-F855-5867
    def _deepest_callee(self, group):
        """The measured group below this one with the deepest chain."""
        edges = self._weights.edges
        callees = {self._member[child] for node in group
                   for child in edges.get(node, ())} - {group}
        return max(callees, key=self._best.get, default=None)

    # uses-cert: stamp GOLD 28F9-F06F-1B6E-C4E3
    def _cost(self, group):
        """Bytes of the group's own frames, times its count."""
        frames = self._weights.frames
        return sum(frames[node] for node in group) * \
            self._weights.times(group)

    # uses-cert: stamp GOLD 5734-D37B-8308-F733
    def chain(self, root):
        """The deepest chain from the root."""
        group = self._member[root]
        return Chain(self._best[group], self._groups_from(group))

    # uses-cert: stamp GOLD B7FF-1F8B-A74A-ACF6
    def _groups_from(self, group):
        """The group and the deepest groups below it, in call order."""
        groups = []
        while group:
            groups.append(Group(group, self._weights.times(group)))
            group = self._next[group]
        return tuple(groups)


# uses-cert: stamp GOLD 080F-179A-1962-CC46
def deepest_chain(weights, roots):
    """The deepest of the chains that start at the roots."""
    longest = _Longest(weights)
    for group in components(weights.edges, roots):
        longest.add(group)
    chains = [longest.chain(root) for root in roots]
    return max(chains, key=lambda chain: chain.depth)
