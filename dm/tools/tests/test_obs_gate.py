import ast
from pathlib import Path
import sys
import unittest

TOOLS = Path(__file__).resolve().parents[1]
SOURCE = TOOLS / 'patch_nso.py'
sys.path.insert(0, str(TOOLS))
from nso_asm import B, BLR, LDP_POST, STP_PRE
BASE = 0x2000
SITE = 0x1000
RET = 0xD65F03C0
NOP = 0xD503201F


class Instruction:
    def __init__(self, word, address):
        self.mnemonic = 'ret' if word == RET else 'mov'
        self.op_str = ''
        self.address = address


def observation_block(word, oid=32):
    code = []
    gate_rows = []

    def here():
        return BASE + len(code) * 4

    def emit(value):
        code.append(value)

    def emit_gate_call():
        emit(NOP)

    scope = {
        'B': B,
        'BLR': BLR,
        'LDP_POST': LDP_POST,
        'STP_PRE': STP_PRE,
        'dis': lambda value, address: Instruction(value, address),
        'emit': emit,
        'emit_gate_call': emit_gate_call,
        'gates': gate_rows,
        'has18': lambda instruction: False,
        'here': here,
    }
    tree = ast.parse(SOURCE.read_text())
    function = next(node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == 'site_obs')
    exec(compile(ast.Module(body=[function], type_ignores=[]), str(SOURCE), 'exec'), scope)
    start = scope['site_obs'](SITE, oid, word)
    return start, code, gate_rows


class ObservationGate(unittest.TestCase):
    def test_terminal_ret_is_executed_after_observers_without_branch_back(self):
        start, code, gates = observation_block(RET, [32, 33])
        self.assertEqual(start, BASE)
        self.assertEqual(len(code), 9)
        self.assertEqual(code[-1], RET)
        self.assertEqual([row[2] for row in gates], [32, 33])
        self.assertEqual([row[0] for row in gates], [BASE + 12, BASE + 28])
        self.assertEqual(gates[0][3], SITE)

    def test_nonterminal_instruction_still_branches_back(self):
        _, code, _ = observation_block(0xAA0003E0)
        self.assertEqual(code[-2], 0xAA0003E0)
        self.assertEqual(code[-1], B(BASE + len(code) * 4 - 4, SITE + 4))


if __name__ == '__main__':
    unittest.main()
