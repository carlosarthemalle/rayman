"""Reconhece funções completas com uma leitura limitada a 256 bytes."""
from pathlib import Path
import json
import sys
from elf_map import analyze

# Prefixo, largura da leitura, operação. ModRM mod=01, base RDI.
FORMS = {
    '48837f': (8, 'cmp'), '837f': (4, 'cmp'), '807f': (1, 'cmp'),
    'f647': (1, 'test'), '488b47': (8, 'load'), '8b47': (4, 'load'),
    '0fb747': (2, 'load'), '0fb647': (1, 'load'),
}
FRAME = bytes.fromhex('554889e5')
def decode(raw):
    code = raw.rstrip(b'\xcc')
    if code.startswith(FRAME) and code.endswith(b'\x5d\xc3'):
        body = code[4:-2]
    elif code.endswith(b'\xc3'):
        body = code[:-1]
    else:
        return
    for prefix,(width,op) in FORMS.items():
        head = bytes.fromhex(prefix)
        if not body.startswith(head):
            continue
        args = body[len(head):]
        if not args or args[0] >= 128:
            return
        off = args[0]
        expr = f'read_le(p + {off}, {width})'
        if op == 'load' and len(args)==1:
            return code,expr,op,off,width
        if op != 'load' and len(args)==5 and args[2:] in (b'\x0f\x94\xc0',b'\x0f\x95\xc0'):
            imm = int.from_bytes(args[1:2],'little',signed=True) % (1 << (8*width))
            cond = '==' if args[3]==0x94 else '!='
            if op == 'test':
                expr = f'({expr} & {imm}ULL)'
                imm = 0
            return code,f'{expr} {cond} {imm}ULL',op,off,width

def generate(path):
    starts = []
    info = analyze(path,index=starts)
    [seg] = [s for s in info['segments'].values() if s['flags'] & 1]
    with path.open('rb') as f:
        f.seek(seg['pkg'])
        data = f.read(seg['size'])
    found = {}
    for va,end in zip(starts,starts[1:]):
        if end-va > 32:
            continue
        result = decode(data[va-seg['va']:end-seg['va']])
        if result:
            found.setdefault(result,[]).append(hex(va))
    if not found:
        raise ValueError('nenhuma rotina reconhecida')
    asm = ['.text']
    c = ['#include <stdint.h>', 'static uint64_t read_le(const uint8_t *p, unsigned n) {',
         '    uint64_t v = 0;', '    for (unsigned i=0; i<n; i++) v |= (uint64_t)p[i] << (8*i);',
         '    return v;', '}']
    report = []
    for i,((code,expr,op,off,width),addresses) in enumerate(found.items()):
        name = f'fn{i}'
        asm += [f'.globl _{name}',f'_{name}:','.byte '+','.join(map(str,code))]
        c += [f'uint64_t translated{i}(const uint8_t *p) {{ return {expr}; }}']
        report.append(dict(id=i,op=op,offset=off,width=width,addresses=addresses))
    tests = []
    for i,row in enumerate(report):
        mask = 'UINT64_MAX' if row['op']=='load' else '255'
        tests.append(f"CASE({i}, {mask}, {row['offset']}, {row['width']})")
    Path('batch.inc').write_text('\n'.join(tests)+'\n')
    Path('batch.s').write_text('\n'.join(asm)+'\n')
    Path('batch.c').write_text('\n'.join(c)+'\n')
    Path('batch.json').write_text(json.dumps(report,indent=2)+'\n')
    print(len(report), 'sequências,',sum(map(len,found.values())), 'endereços,',
          sum(r['op']!='load' for r in report),'condicionais')
if __name__=='__main__':
    generate(Path(sys.argv[1]))
