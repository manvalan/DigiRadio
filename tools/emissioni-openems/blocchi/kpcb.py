"""Minimal .kicad_pcb reader for the EMS model (throwaway tooling)."""
import re, sys, math

def tokenize(s):
    return re.findall(r'\(|\)|"(?:\\.|[^"\\])*"|[^\s()]+', s)

def parse(path):
    toks = tokenize(open(path, encoding='utf-8').read())
    stack = [[]]
    for t in toks:
        if t == '(':
            stack.append([])
        elif t == ')':
            e = stack.pop(); stack[-1].append(e)
        else:
            stack[-1].append(t[1:-1] if t.startswith('"') else t)
    return stack[0][0]

def kids(node, name):
    return [c for c in node if isinstance(c, list) and c and c[0] == name]

def kid(node, name):
    k = kids(node, name); return k[0] if k else None

def val(node, name, i=1):
    k = kid(node, name); return k[i] if k else None
