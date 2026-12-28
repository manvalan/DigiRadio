# uses-cert: stamp-file GOLD 5FE3-3442-9BB5-72A4
"""The functions of the ELF by address and by name, and where each branch
of a function goes: to another function, to a symbol outside the
disassembly (ROM), back to the caller, or to an address held in a
register (an indirect call)."""

import bisect
import functools
import re
from typing import NamedTuple

import budget_constants as const


# uses-cert: stamp GOLD A212-D7E9-BC3A-4A5C
class Exits(NamedTuple):
    """Where one function may go: functions by address, symbols outside
    the disassembly by name, and the number of indirect branches."""

    functions: tuple
    outside: tuple
    indirect: int


# uses-cert: stamp GOLD 838A-FC86-6871-D421
def name_pattern(text):
    """The regular expression of a table name, where only "*" is special
    and stands for any text."""
    pieces = text.split(const.WILDCARD)
    return const.ANY_TEXT.join(re.escape(piece) for piece in pieces)


# uses-cert: stamp GOLD A3AE-C094-7567-C540
def _target(args):
    """(address, symbol) named by a branch, or None for a register."""
    found = re.search(const.TARGET, args)
    if not found:
        return None
    return int(found.group(1), const.HEX_BASE), found.group(2)


# uses-cert: stamp GOLD C065-46D0-90AA-19A4
def _is_return(branch):
    """True for a branch back to the caller."""
    if branch.op in const.RETURN_OPS:
        return True
    register = re.split(const.REGISTER_SEPARATORS, branch.args)[0]
    return branch.op in const.JUMP_OPS and register == const.RETURN_REGISTER


# uses-cert: stamp GOLD 5240-7402-79CE-614A
def _by_name(functions):
    """{name: [addresses]} of the functions."""
    found = {}
    for function in functions:
        found.setdefault(function.name, []).append(function.address)
    return found


# uses-cert: stamp GOLD C73E-BDBB-E245-0BEB
class Program:
    """The functions of one ELF, looked up by address or by name."""

    # uses-cert: stamp GOLD E6FF-1761-E3AF-1577
    def __init__(self, functions):
        """Indexes the functions read from the disassembly."""
        ordered = sorted(functions, key=lambda function: function.address)
        self._functions = tuple(ordered)
        self._starts = [function.address for function in ordered]
        self._by_name = _by_name(ordered)

    # uses-cert: stamp GOLD 0531-3EF2-2937-9C6E
    def function(self, address):
        """The function that starts at the address."""
        index = bisect.bisect_left(self._starts, address)
        return self._functions[index]

    # uses-cert: stamp GOLD 9BFB-A8AA-72DD-64BE
    def owner(self, address):
        """The function that holds the address, or None."""
        index = bisect.bisect_right(self._starts, address) - 1
        if index < 0 or address > self._functions[index].last:
            return None
        return self._functions[index]

    # uses-cert: stamp GOLD 20FC-31AB-9D5A-7259
    def find(self, text):
        """Addresses of the functions whose name matches the table name."""
        if const.WILDCARD not in text:
            return tuple(self._by_name.get(text, ()))
        return self._matching(text)

    # uses-cert: stamp GOLD 3977-4B24-C0AE-DD6C
    @functools.lru_cache(maxsize=None)
    def _matching(self, text):
        """Addresses of the functions a wildcard name matches; kept, as
        the same names come back for every task."""
        pattern = re.compile(name_pattern(text))
        return tuple(function.address for function in self._functions
                     if pattern.fullmatch(function.name))

    # uses-cert: stamp GOLD B524-CA80-C1D2-91AA
    def exits(self, function):
        """Where the function may go when it calls or jumps away."""
        inside, outside, indirect = [], [], 0
        for branch in function.branches:
            target = _target(branch.args)
            if target is None:
                indirect += 0 if _is_return(branch) else 1
                continue
            if target[0] == 0:
                # A guarded call of an undefined weak symbol.
                continue
            owner = self.owner(target[0])
            if owner is None:
                outside.append(target[1])
            elif self._leaves(function, branch, owner, target[0]):
                inside.append(owner.address)
        return Exits(tuple(dict.fromkeys(inside)),
                     tuple(dict.fromkeys(outside)), indirect)

    # uses-cert: stamp GOLD 8A35-6C63-CBBF-C1C8
    @staticmethod
    def _leaves(function, branch, owner, address):
        """True when the branch enters another function, or calls the
        start of its own (recursion)."""
        if owner.address != function.address:
            return True
        return branch.op in const.CALL_OPS and address == owner.address
