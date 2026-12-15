"""Traduz uma rotina aritmética indexada. Só aceita MOV, LEA e RET."""
from pathlib import Path
import struct
import sys
from elf_map import analyze

VA = 0xa9050
EXPECTED = bytes.fromhex('89 f0 48 8d 04 40 48 8d 44 c7 18 c3')

def decode(data):
    if not data.startswith(b'\x89\xf0'):
        raise ValueError('esperado mov eax, esi')
    lines = ['uint64_t rax = (uint32_t)rsi;']
    pc = 2
    while data[pc:] != b'\xc3':
        if data[pc:pc+3] not in (b'\x48\x8d\x04', b'\x48\x8d\x44') or pc+4 > len(data):
            raise ValueError(f'operação não suportada em {pc}')
        sib = data[pc+3]
        base = {0:'rax',7:'rdi'}.get(sib & 7)
        if base is None or (sib >> 3) & 7:
            raise ValueError('LEA exige índice RAX e base RAX ou RDI')
        scale = 1 << (sib >> 6)
        disp = 0
        if data[pc+2] == 0x44:
            if pc+5 > len(data):
                raise ValueError('deslocamento ausente')
            disp = struct.unpack_from('b',data,pc+4)[0]
            pc += 1
        lines.append(f'rax = {base} + rax * {scale} + ({disp});')
        pc += 4
    return '#include <stdint.h>\nuint64_t leaf(uint64_t rdi, uint64_t rsi) {\n    ' + '\n    '.join(lines) + '\n    return rax;\n}\n'

def generate(path):
    info = analyze(path)
    [code] = [s for s in info['segments'].values() if s['flags'] & 1 and s['va'] <= VA < s['va']+s['size']]
    offset = code['pkg'] + VA-code['va']
    with path.open('rb') as f:
        f.seek(offset)
        data = f.read(len(EXPECTED))
    if data != EXPECTED:
        raise ValueError('rotina diferente da sequência revisada')
    source = decode(data)
    Path('leaf.c').write_text(source)
    Path('leaf.s').write_text('.text\n.globl _original\n_original:\n.byte '+','.join(map(str,data))+'\n')
    print(f'VA {VA:#x}, PKG {offset:#x}, {len(data)} bytes')

if __name__ == '__main__':
    generate(Path(sys.argv[1]))
