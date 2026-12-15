"""Confere um candidato específico deste pacote, sem executar os bytes."""
import struct, sys
from pathlib import Path

def check(file):
    with file.open('rb') as f:
        def read(pos, fmt):
            f.seek(pos)
            return struct.unpack(fmt, f.read(struct.calcsize(fmt)))
        base = 0x30000
        magic, count = read(base, '<4s20xH')
        if magic != bytes.fromhex('5414f5ee') or count != 12:
            raise ValueError('contêiner inesperado')
        elf = base + 32 + count*32
        ident, kind, machine, entry, ph = read(elf, '<7s9xHH4xQQ')
        if (ident,kind,machine) != (b'\x7fELF\x02\x01\x01',0xfe10,62):
            raise ValueError('ELF inesperado')
        typ, flags, _, vaddr, _, size = read(elf+ph,'<IIQQQQ')
        _, offset, stored, expanded = read(base+64,'<QQQQ')
        if not (typ == 1 and flags & 1 and stored == expanded == size and vaddr <= entry <= vaddr+size-10):
            raise ValueError('segmentos incompatíveis')
        pos = base + offset + entry - vaddr
        prefix = read(pos,'10s')[0]
        print(f'ELF {elf:#x}, entrada virtual {entry:#x}, posição estimada no PKG {pos:#x}')
        print(f'Segmento executável de {size} bytes. Início: {prefix.hex(" ")}')
        if prefix != bytes.fromhex('55 48 89 e5 41 57 41 56 53 50'):
            raise ValueError('prólogo diferente do observado')

if __name__ == '__main__':
    check(Path(sys.argv[1]))
