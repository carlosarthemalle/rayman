"""Traduz blocos de consulta e o caminho de tabela vazia do pacote local."""
from compile_objects import decode
from elf_map import analyze
from pathlib import Path

START=0x205dac0
STOPS={0x16042f2,0x205daf4,0x205db74,0x205e6d0,0x205e6ee}
FIX={
 '89f0':'c->rax=(uint32_t)c->rsi;',
 '4989fe':'c->r14=c->rdi;',
 '4c8d3c80':'c->r15=5*c->rax;',
 '49c1e704':'c->r15<<=4;',
 '4b8d1c3c':'c->rbx=c->r12+c->r15;',
 '8b07':'TRY(vm_read(&mem,c->rdi,0,4,&c->rax));',
 '84c0':'c->zf=!(uint8_t)c->rax; c->cf=0;',
 '89c1':'c->rcx=(uint32_t)c->rax;',
 '83c901':'c->rcx=(uint32_t)c->rcx|1; c->zf=c->cf=0;',
 'f00fb10f':'TRY(pool_cas(c,c->rdi,c->rcx));',
 '438b542728':'TRY(vm_read(&mem,c->r12+c->r15,40,4,&c->rdx));',
 '85d2':'c->zf=!(uint32_t)c->rdx; c->cf=0;',
 '31c0':'c->rax=0; c->zf=1; c->cf=0;',
}
def translate(pc,b):
    for pattern,stmt in FIX.items():
        op=bytes.fromhex(pattern)
        if b.startswith(op):return len(op),stmt,None
    if b.startswith(b'\x4c\x8d\x25'):
        va=pc+7+int.from_bytes(b[3:7],'little',signed=True)
        return 7,f'c->r12=bias+{va:#x};',None
    if b.startswith(b'\xf0\x0f\xb1\x3d'):
        va=pc+8+int.from_bytes(b[4:8],'little',signed=True)
        return 8,f'TRY(pool_cas(c,bias+{va:#x},c->rdi));',None
    if b[0]==0x74:
        va=pc+2+int.from_bytes(b[1:2],'little',signed=True)
        return 2,f'c->rip=bias+(c->zf ? {va:#x} : {pc+2:#x});',va
    if b[0]==0xbf:return 5,f'c->rdi={int.from_bytes(b[1:5],"little")}u;',None
    return decode(pc,b)

def build(path):
    seg=analyze(path)['segments'][0]
    queue=[START]
    blocks={}
    count=0
    with path.open('rb') as f:
        while queue:
            pc=queue.pop()
            if pc in STOPS or pc in blocks:continue
            if len(blocks)>=24:raise ValueError('limite de blocos')
            lines=blocks[pc]=[]
            for _ in range(32):
                if not 0<=pc-seg['va']<seg['size']-16:raise ValueError('PC inválido')
                f.seek(seg['pkg']+pc-seg['va'])
                b=f.read(16)
                n,stmt,dest=translate(pc,b)
                lines.append(f'        /* {pc:#x} */ {stmt}')
                count+=1
                pc+=n
                if dest is not None:
                    queue.extend((dest,pc))
                    break
                if b[0]==0xc3: break
            else: raise ValueError('bloco sem saída')
    out=['/* Gerado por compile_pool.py */']
    for addr,lines in sorted(blocks.items()):
        out.extend([f'case {addr:#x}:',*lines,'        break;'])
    Path(__file__).with_name('pool.inc').write_text('\n'.join(out)+'\n')
    return len(blocks),count
if __name__=='__main__':
    import sys
    print(build(Path(sys.argv[1])))
