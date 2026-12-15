"""Resolve saltos de cauda E9 para funções do lote validado."""
from batch import generate, analyze
from pathlib import Path
import json
import sys

def prefix_offset(prefix):
    if not prefix:
        return -1
    if prefix == bytes.fromhex('488b3f'):
        return 0
    if len(prefix)==4 and prefix[:3]==bytes.fromhex('488b7f') and prefix[3]<128:
        return prefix[3]
    return None

def build(path):
    generate(path)
    starts=[]
    seg, = [s for s in analyze(path,index=starts)['segments'].values() if s['flags']&1]
    with path.open('rb') as f:
        f.seek(seg['pkg'])
        data=f.read(seg['size'])
    targets={int(addr,16):r for r in json.loads(Path('batch.json').read_text())
             for addr in r['addresses']}
    asm=['.text']
    c=['#include <stdint.h>']
    cases=[]
    report=[]
    for va,end in zip(starts,starts[1:]):
        if end-va>32:
            continue
        body=data[va-seg['va']:end-seg['va']].rstrip(b'\xcc')
        if len(body)<5 or body[-5]!=0xe9:
            continue
        prefix=body[:-5]
        off=prefix_offset(prefix)
        dest=va+len(body)+int.from_bytes(body[-4:],'little',signed=True)
        if off is None or dest not in targets:
            continue
        r=targets[dest]
        i=len(report)
        target=r['id']
        asm.extend([f'.globl _refchain{i}',f'_refchain{i}:'])
        if prefix:
            asm.append('.byte '+','.join(map(str,prefix)))
        # O linker recalcula o deslocamento até a função original realocada.
        asm.append(f'jmp _fn{target}')
        c += [f'extern uint64_t translated{target}(const uint8_t *);',
              f'uint64_t chain{i}(const uint8_t *p) {{']
        if prefix:
            c += ['    const uint8_t *q;',f'    __builtin_memcpy(&q,p+{off},sizeof q);']
        arg='q' if prefix else 'p'
        c.append(f'    return translated{target}({arg});\n}}')
        mask='UINT64_MAX' if r['op']=='load' else '255'
        cases.append(f'PAIR({i},{off},{mask})')
        report.append(dict(id=i,source=hex(va),destination=hex(dest),batch_id=target,
                           pointer_offset=None if off<0 else off,raw=body.hex()))
    if not report:
        raise ValueError('nenhuma ligação')
    for ext,lines in [('s',asm),('c',c),('inc',cases)]:
        Path('chains.'+ext).write_text('\n'.join(lines)+'\n')
    Path('chains.json').write_text(json.dumps(report,indent=2)+'\n')
    print(len(report),'ligações,',len({r['destination'] for r in report}),'destinos')
if __name__=='__main__':
    build(Path(sys.argv[1]))
