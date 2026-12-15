"""Tradução especializada da sequência de gravações antes da consulta de memória."""
from pathlib import Path
from elf_map import analyze

START=0x205dd81
END=0x205dea3

def generate(data):
    i=0
    regs={}
    writes=[]
    def take(n):
        nonlocal i
        if i+n>len(data): raise ValueError('instrução incompleta')
        b=data[i:i+n]
        i+=n
        return b
    while i<len(data):
        pc=START+i
        key=data[i:i+2].hex()
        if key in ('48ba','48b9','49bd'):
            take(2)
            regs[key]=int.from_bytes(take(8),'little')
            continue
        op=take(3).hex()
        if op in ('488915','48890d','4c892d'):
            reg={'488915':'48ba','48890d':'48b9','4c892d':'49bd'}[op]
            disp=int.from_bytes(take(4),'little',signed=True)
            width,value=8,regs[reg]
        elif op=='66c705' or op.startswith('c705'):
            if op.startswith('c705'): i-=1
            width=2 if op=='66c705' else 4
            disp=int.from_bytes(take(4),'little',signed=True)
            value=int.from_bytes(take(width),'little')
        else: raise ValueError(f'operação desconhecida em {pc:#x}')
        dest=START+i+disp
        if not 0x7a422a0<=dest<=0x7a42450-width: raise ValueError((hex(pc),hex(dest),width))
        writes.append((pc,dest,width,value))
    return writes

def build(pkg):
    seg=analyze(pkg)['segments'][0]
    with pkg.open('rb') as f:
        f.seek(seg['pkg']+START-seg['va'])
        data=f.read(END-START)
    if len(data)!=END-START: raise ValueError('segmento incompleto')
    writes=generate(data)
    rows=[f'/* {pc:#x} */ REQUIRE(vm_write(&local,table,{dest-0x7a422a0},{width},{value:#x}ULL)==VM_OK);'
          for pc,dest,width,value in writes]
    Path(__file__).with_name('preinit.inc').write_text('\n'.join(rows)+'\n')
    return len(writes)

if __name__=='__main__':
    import sys
    print(build(Path(sys.argv[1])))
