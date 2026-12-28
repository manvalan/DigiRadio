# uses-cert: stamp-file GOLD C813-F389-3E43-3F0E
"""Reads the text of objdump -d -C into functions: where each one starts
and ends, the frame its prologue reserves and the branches that leave
it. Nothing here knows about tasks or tables."""

import re
from typing import NamedTuple

import budget_constants as const


# uses-cert: stamp GOLD 39FE-E024-E991-81E3
class Branch(NamedTuple):
    """One call, jump or return, as objdump prints it."""

    op: str
    args: str


# uses-cert: stamp GOLD 6086-00C8-9EF1-BA73
class Function(NamedTuple):
    """One function of the ELF: its address range, its frame in bytes,
    how many times it moves the stack by an unknown amount, and the
    branches that may leave it."""

    address: int
    last: int
    name: str
    frame: int
    dynamic: int
    branches: tuple


# uses-cert: stamp GOLD 75BE-F066-22CF-8654
def _reserved(op, args, constants):
    """Bytes the instruction takes from the stack: 0 when it takes none,
    None when it takes an amount that is not known here."""
    if op == const.OP_ADDI:
        found = re.match(const.FRAME_ADDI, args)
        return int(found.group(1)) if found else 0
    if op in const.PUSH_OPS:
        found = re.match(const.FRAME_PUSH, args)
        return int(found.group(1)) if found else None
    if op in const.ADD_OPS | const.SUB_OPS:
        return _moved(op, args, constants)
    return 0


# uses-cert: stamp GOLD F3AA-1123-C1F1-79AE
def _moved(op, args, constants):
    """Bytes an add or sub of a register takes from the stack: 0 when it
    gives bytes back or writes another register, None when the register
    holds no known constant."""
    if _written(args) != const.STACK_POINTER:
        return 0
    found = re.match(const.FRAME_REGISTER, args)
    amount = constants.get(found.group(1)) if found else None
    if amount is None:
        return None
    taken = amount if op in const.SUB_OPS else -amount
    return max(taken, 0)


# uses-cert: stamp GOLD 3032-E940-491E-7215
def _upper(args):
    """The register and value that a lui loads, or None. The value is
    signed, as the 32-bit register holds it."""
    found = re.match(const.LOAD_UPPER, args)
    if not found:
        return None
    value = int(found.group(2), 0) << const.LUI_SHIFT
    word = 1 << const.REGISTER_BITS
    signed = value - word if value >= word >> 1 else value
    return found.group(1), signed


# uses-cert: stamp GOLD 7891-4B9A-5EF3-AEB9
def _loaded(op, args, constants):
    """The register and the constant the instruction leaves in it, or
    None when it leaves no known constant."""
    if op in const.UPPER_OPS:
        return _upper(args)
    if op in const.IMMEDIATE_OPS:
        found = re.match(const.LOAD_IMMEDIATE, args)
        return (found.group(1), int(found.group(2))) if found else None
    if op in const.ADD_IMMEDIATE_OPS:
        found = re.match(const.ADD_IMMEDIATE, args)
        if found and found.group("base") in constants:
            base = constants[found.group("base")]
            return found.group("target"), base + int(found.group("offset"))
    return None


# uses-cert: stamp GOLD BF4D-FA56-1F72-AACF
def _written(args):
    """The register an instruction writes first: its first operand."""
    return re.split(const.REGISTER_SEPARATORS, args)[0]


# uses-cert: stamp GOLD 9F82-A85F-37BD-AC4C
class _Body:
    """Collects the instructions of the function being read."""

    # uses-cert: stamp GOLD 5A90-0F51-410A-2C42
    def __init__(self, head):
        """Starts an empty function at head, its (address, name)."""
        self._head = head
        self._last = head[0]
        self._frame = 0
        self._dynamic = 0
        self._branches = []
        self._constants = {}

    # uses-cert: stamp GOLD 8A07-8775-F517-B9A5
    def add(self, address, op, args):
        """Takes one instruction into the function."""
        self._last = address
        operands = re.sub(const.COMMENT, "", args)
        self._take_frame(op, operands)
        self._keep_constant(op, operands)
        if op in const.CALL_OPS | const.JUMP_OPS | const.RETURN_OPS:
            self._branches.append(Branch(op, args))

    # uses-cert: stamp GOLD 341A-0060-9203-537C
    def _take_frame(self, op, args):
        """Adds the bytes the instruction reserves to the frame."""
        reserved = _reserved(op, args, self._constants)
        if reserved is None:
            self._dynamic += 1
        else:
            self._frame += reserved

    # uses-cert: stamp GOLD F06A-A2C3-3DD3-052E
    def _keep_constant(self, op, args):
        """Remembers a constant loaded in a register, forgets one that an
        instruction overwrites. A call may overwrite any of them."""
        if op in const.CALL_OPS:
            self._constants.clear()
        loaded = _loaded(op, args, self._constants)
        if loaded is None:
            self._constants.pop(_written(args), None)
        else:
            self._constants[loaded[0]] = loaded[1]

    # uses-cert: stamp GOLD 7811-83E8-CD9F-04C9
    def finish(self):
        """The function as read."""
        address, name = self._head
        return Function(address, self._last, name, self._frame,
                        self._dynamic, tuple(self._branches))


# uses-cert: stamp GOLD E065-9D65-0461-D38E
def _instruction(line):
    """(address, op, args) of an instruction line, or None."""
    found = re.match(const.INSTRUCTION, line)
    if not found:
        return None
    address = int(found.group("address"), const.HEX_BASE)
    return address, found.group("op"), found.group("args").strip()


# uses-cert: stamp GOLD 4646-6324-5773-F856
def read_functions(lines):
    """Every function of the disassembly, in the order of the text."""
    functions = []
    body = None
    for line in lines:
        header = re.match(const.HEADER, line.rstrip("\n"))
        if header:
            if body is not None:
                functions.append(body.finish())
            address = int(header.group(1), const.HEX_BASE)
            body = _Body((address, header.group(2)))
            continue
        instruction = _instruction(line)
        if instruction and body is not None:
            body.add(*instruction)
    if body is not None:
        functions.append(body.finish())
    return tuple(functions)
