"""Tradutor didático de um subconjunto x86-64 para C11."""
from pathlib import Path
import sys

# Soma de 1 até n, módulo 2^32. Entrada EDI, retorno EAX.
DEMO = bytes.fromhex("31 c0 85 ff 74 06 01 f8 ff cf 75 fa c3")
OPS = {
    b'\x31\xc0': ('xor eax,eax', 'eax = 0; zf = 1;'),
    b'\x85\xff': ('test edi,edi', 'zf = edi == 0;'),
    b'\x01\xf8': ('add eax,edi', 'eax += edi; zf = eax == 0;'),
    b'\xff\xcf': ('dec edi', '--edi; zf = edi == 0;'),
    b'\xc3': ('ret', 'return eax;'),
}

def translate(data):
    rows = {}
    targets = set()
    pc = 0
    while pc < len(data):
        op = data[pc:pc+2]
        if op[0] in (0x74, 0x75):
            if len(op) != 2:
                raise ValueError(f"salto incompleto em {pc:#x}")
            dst = pc + 2 + int.from_bytes(op[1:], 'little', signed=True)
            targets.add(dst)
            mnemonic, cond = ('jz', 'zf') if op[0] == 0x74 else ('jnz', '!zf')
            name, stmt = f'{mnemonic} {dst:#x}', f'if ({cond}) goto L{dst};'
        else:
            if op[0] == 0xc3:
                op = op[:1]
            if op not in OPS:
                raise ValueError(f"instrução desconhecida em {pc:#x}: {op.hex()}")
            name, stmt = OPS[op]
        rows[pc] = f'    /* {pc:04x}  {name} */ {stmt}'
        pc += len(op)
    if not data or op != b'\xc3':
        raise ValueError("faltou ret final")
    if targets.difference(rows):
        raise ValueError("destino fora dos limites ou no meio de uma instrução")
    lines = ['#include <stdint.h>', 'uint32_t translated(uint32_t edi) {',
             '    uint32_t eax = 0;', '    int zf = 0;']
    for addr, row in rows.items():
        if addr in targets:
            lines.append(f'L{addr}:')
        lines.append(row)
    return '\n'.join(lines + ['}', ''])

if __name__ == '__main__':
    data = DEMO if len(sys.argv) == 1 else Path(sys.argv[1]).read_bytes()
    Path('generated.c').write_text(translate(data))
