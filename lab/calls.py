"""Reconhece dois padrões de chamada protegida por teste de ponteiro."""
import json
import sys
from pathlib import Path
from batch import generate
from elf_map import analyze

SUFFIXES = {
    bytes.fromhex('4885c00f95c05dc331c0c3'): False,
    bytes.fromhex('4889c131c04885c90f94c05dc3b801000000c3'): True,
}

def match(va, code, targets):
    if code[:3] != bytes.fromhex('488b7f') or len(code)<18 or code[3]>=128:
        return
    if code[4:8]!=bytes.fromhex('4885ff74') or code[9:14]!=bytes.fromhex('554889e5e8'):
        return
    tail=code[18:]
    if tail not in SUFFIXES:
        return
    reverse=SUFFIXES[tail]
    if 9+code[8] != len(code)-(6 if reverse else 3):
        return
    dest=va+18+int.from_bytes(code[14:18],'little',signed=True)
    if dest not in targets:
        return
    return dest,reverse

def build(path):
    generate(path)
    targets={int(a,16):r for r in json.loads(Path('batch.json').read_text())
             if r['op']=='load' and r['width']==8 for a in r['addresses']}
    index=[]
    seg,=[s for s in analyze(path,index=index)['segments'].values() if s['flags']&1]
    with path.open('rb') as f:
        f.seek(seg['pkg'])
        data=f.read(seg['size'])
    asm=['.text']
    c=['#include <stdint.h>']
    cases=[]
    rows=[]
    for va,end in zip(index,index[1:]):
        if end-va>48:
            continue
        code=data[va-seg['va']:end-seg['va']].rstrip(b'\xcc')
        result=match(va,code,targets)
        if not result:
            continue
        dest,reverse=result
        r=targets[dest]
        n=r['id']
        i=len(rows)
        off=code[3]
        # Mantém o tamanho de CALL rel32 e o salto curto original.
        asm += [f'.globl _callref{i}', f'_callref{i}:',
                '.byte '+','.join(map(str,code[:13])),f'call _fn{n}',
                '.byte '+','.join(map(str,code[18:]))]
        op='==' if reverse else '!='
        c += [f'extern uint64_t translated{n}(const uint8_t *);',
              f'uint8_t caller{i}(const uint8_t *p) {{',
              '    const uint8_t *q;',f'    __builtin_memcpy(&q, p+{off}, sizeof q);',
              f'    if (!q) return {int(reverse)};',
              f'    return translated{n}(q) {op} 0;', '}']
        cases.append(f"CALLER({i},{off},{r['offset']},{int(reverse)})")
        rows.append(dict(id=i,source=hex(va),target=hex(dest),batch_id=n,raw=code.hex()))
    if not rows:
        raise ValueError('nenhum padrão reconhecido')
    for ext,lines in [('s',asm),('c',c),('inc',cases)]:
        Path('calls.'+ext).write_text('\n'.join(lines)+'\n')
    Path('calls.json').write_text(json.dumps(rows,indent=2)+'\n')
    print(len(rows),'chamadores')
if __name__=='__main__':
    build(Path(sys.argv[1]))
