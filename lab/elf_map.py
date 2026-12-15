"""Mapa de leitura do candidato específico do PKG local."""
import json
import struct
import sys
from pathlib import Path

def analyze(path, *, index=None):
    base = 0x30000
    with path.open('rb') as f:
        def read(at, fmt):
            f.seek(at)
            return struct.unpack('<'+fmt, f.read(struct.calcsize('<'+fmt)))
        magic, length, count = read(base,'4s12xQH')
        if magic != bytes.fromhex('5414f5ee') or count != 12 or base+length > path.stat().st_size:
            raise ValueError('contêiner inesperado')
        elf = base + 32*(1+count)
        ident, kind, machine, entry, ph, stride, num = read(elf,'7s9xHH4xQQ14xHH')
        if (ident,kind,machine,stride,num) != (b'\x7fELF\x02\x01\x01',0xfe10,62,56,14):
            raise ValueError('layout ELF desconhecido')
        headers = [read(elf+ph+i*stride,'II6Q') for i in range(num)]
        segments = {}
        for i in range(count):
            tag,off,size,expanded = read(base+32*(1+i),'4Q')
            if tag & 0xfffff != 0x2804:
                continue
            idx = tag >> 20
            typ,flags,_,va,_,filesz,memsz,_ = headers[idx]
            if typ != 1:
                continue
            if idx in segments or not (size == expanded == filesz <= memsz and off+size <= length):
                raise ValueError('registro incompatível')
            segments[idx] = dict(va=va,pkg=base+off,size=size,memory=memsz,flags=flags)
        if set(segments) != {i for i,h in enumerate(headers) if h[0]==1}:
            raise ValueError('mapa incompleto')

        def locate(addr,n,mask):
            matches = [s['pkg']+addr-s['va'] for s in segments.values()
                       if s['flags'] & mask and s['va'] <= addr and addr+n <= s['va']+s['size']]
            if len(matches)!=1:
                raise ValueError(f'endereço sem mapeamento único: {addr:#x}')
            return matches[0]

        hdr = next(h for h in headers if h[0]==0x6474e550)
        va = hdr[3]
        pos = locate(va,hdr[5],4)
        encoding, total = read(pos,'4s4xI')
        if encoding!=bytes.fromhex('011b033b') or 12+8*total > hdr[5]:
            raise ValueError('índice de desenrolamento desconhecido')
        f.seek(pos+12)
        table = f.read(8*total)
        if len(table)!=8*total:
            raise ValueError('índice truncado')
        starts = []
        for delta,record in struct.iter_unpack('<ii',table):
            locate(va+delta,1,1)
            locate(va+record,4,4)
            starts.append(va+delta)
        if starts!=sorted(starts):
            raise ValueError('índice fora de ordem')
        if index is not None:
            index.extend(starts)
        return dict(segments=segments,entry=hex(entry),entry_pkg=hex(locate(entry,1,1)),
                    unwind_records=total,distinct_starts=len(set(starts)),
                    entry_indexed=entry in starts,first_starts=list(map(hex,starts[:6])))

if __name__=='__main__':
    print(json.dumps(analyze(Path(sys.argv[1])),indent=2))
