"""Gera blocos C para a sequência linear e as chamadas do inicializador."""
from pathlib import Path
from elf_map import analyze

START=0x1cf7570
STOP=0x205dac0
LOOPS=(0x1ce6f20,0x1f62fe0)
MEMSET=0x5252d30
FIXED={
 '4889e5':'c->rbp=c->rsp;', '4889df':'c->rdi=c->rbx;',
 '4889fb':'c->rbx=c->rdi;', '4c89ff':'c->rdi=c->r15;',
 '4c89f7':'c->rdi=c->r14;', '4c89e7':'c->rdi=c->r12;',
 '31f6':'c->rsi=0; c->zf=1; c->cf=0;',
 '4883c708':'c->rdi+=8; c->zf=!c->rdi; c->cf=c->rdi<8;',
 '488903':'TRY(vm_write(&mem,c->rbx,0,8,c->rax));',
 'c5f857c0':'c->xmm[0][0]=c->xmm[0][1]=c->ymm0_upper[0]=c->ymm0_upper[1]=0;',
 '4883c408':'if(c->rsp>top-8) return VM_RANGE;\n        c->rsp+=8; c->zf=c->cf=0;',
 '4c89ef':'c->rdi=c->r13;',
 '660f1f840000000000':'/* nop */',
 '4a8d3c33':'c->rdi=c->rbx+c->r14;',
 '415e':'TRY(pop(c,&c->r14));',
 '4889c7':'c->rdi=c->rax;',
 '448d4c16ff':'c->r9=(uint32_t)(c->rsi+c->rdx-1);',
 '89d6':'c->rsi=(uint32_t)c->rdx;',
 'f7de':'c->rsi=(uint32_t)(0-c->rsi);',
 '4421ce':'c->rsi=(uint32_t)(c->rsi & c->r9);',
 '83fe03':'c->cf=(uint32_t)c->rsi<3;',
 '8937':'TRY(vm_write(&mem,c->rdi,0,4,c->rsi));',
 '0f924704':'TRY(vm_write(&mem,c->rdi,4,1,c->cf));',
 '83fa10':'c->cf=(uint32_t)c->rdx<16;',
 '400f92c7':'c->rdi=(c->rdi & ~255ULL) | c->cf;',
 '4401c6':'c->rsi=(uint32_t)(c->rsi+c->r8);',
 '4189f0':'c->r8=(uint32_t)c->rsi;',
 'c4e241f7d2':'c->rdx=(uint32_t)c->rdx << (c->rdi&31);',
 '89cf':'c->rdi=(uint32_t)c->rcx;',
 '41c1e802':'c->r8=(uint32_t)c->r8>>2;',
 '48c1e706':'c->rdi<<=6;',
 '41ffc0':'c->r8=(uint32_t)(c->r8+1);',
 '4801c7':'c->rdi+=c->rax;',
 '4183e0fe':'c->r8&=0xfffffffeu;',
 '4183f801':'c->cf=(uint32_t)c->r8<1;',
 '4183d000':'c->r8=(uint32_t)(c->r8+c->cf);',
 'ffc1':'c->rcx=(uint32_t)(c->rcx+1);',
 '458d0c30':'c->r9=(uint32_t)(c->r8+c->rsi);',
 '4181f900010000':'c->cf=(uint32_t)c->r9<256; c->zf=(uint32_t)c->r9==256;',
 '31d2':'c->rdx=0; c->zf=1; c->cf=0;',
 'c3':'TRY(pop(c,&c->rip));',
}
for k,r in [('55','rbp'),('53','rbx'),('50','rax'),('4157','r15'),('4156','r14'),('4155','r13'),('4154','r12')]:
    FIXED[k]=f'TRY(push(c,c->{r}));'
for k,r in [('5b','rbx'),('5d','rbp')]:
    FIXED[k]=f'TRY(pop(c,&c->{r}));'

def decode(pc,b):
    def imm(i,n,signed=False):
        if len(b)<i+n: raise ValueError('instrução truncada')
        return int.from_bytes(b[i:i+n],'little',signed=signed)
    for key,stmt in FIXED.items():
        op=bytes.fromhex(key)
        if b.startswith(op): return len(op),stmt,None
    if b[0]==0x72:
        dest=pc+2+imm(1,1,True)
        return 2,f'c->rip=bias+(c->cf ? {dest:#x} : {pc+2:#x});',dest
    if b.startswith(bytes.fromhex('488d87')):
        return 7,f'c->rax=c->rdi+({imm(3,4,True)});',None
    if b[0]==0x75:
        dest=pc+2+imm(1,1,True)
        return 2,f'c->rip=bias+(c->zf ? {pc+2:#x} : {dest:#x});',dest
    if b.startswith(bytes.fromhex('4983c6')):
        inc=imm(3,1,True)
        if inc<=0: raise ValueError('incremento não suportado')
        return 4,f'c->r14+={inc}; c->cf=c->r14<{inc}; c->zf=!c->r14;',None
    if b.startswith(bytes.fromhex('4981fe')):
        val=imm(3,4,True)%(1<<64)
        return 7,f'c->zf=c->r14=={val}ULL; c->cf=c->r14<{val}ULL;',None
    for key,reg in [('488983','rax'),('48898b','rcx'),('488b83','rax'),('488b8b','rcx')]:
        if b.startswith(bytes.fromhex(key)):
            off=imm(3,4,True)
            if off<0: raise ValueError('offset negativo')
            if b[1]==0x8b: return 7,f'TRY(vm_read(&mem,c->rbx,{off},8,&c->{reg}));',None
            return 7,f'TRY(vm_write(&mem,c->rbx,{off},8,c->{reg}));',None
    if b[0] in (0xe8,0xe9):
        to=pc+5+imm(1,4,True)
        stmt=f'TRY(push(c,bias+{pc+5:#x})); ' if b[0]==0xe8 else ''
        return 5,stmt+f'c->rip=bias+{to:#x};',to
    for key,reg,base in [('488d1d','rbx','rip'),('488d3d','rdi','rip'),
                         ('4c8dbb','r15','rbx'),('488dbb','rdi','rbx'),
                         ('4c8db3','r14','rbx'),('4c8da3','r12','rbx'),('4c8dab','r13','rbx')]:
        if b.startswith(bytes.fromhex(key)):
            d=imm(3,4,True)
            addr=f'bias+{pc+7+d:#x}' if base=='rip' else f'c->rbx+({d})'
            return 7,f'c->{reg}={addr};',None
    if b.startswith(bytes.fromhex('4881c7')):
        d=imm(3,4,True)
        if d<0: raise ValueError('deslocamento negativo')
        return 7,f'c->rdi+={d}; c->zf=!c->rdi; c->cf=c->rdi<{d};',None
    for key,reg,size in [('48b8','rax',8),('48bf','rdi',8),('b9','rcx',4),('41b8','r8',4),('be','rsi',4),('ba','rdx',4),('b8','rax',4),('41be','r14',4)]:
        if b.startswith(bytes.fromhex(key)):
            n=len(key)//2
            return n+size,f'c->{reg}={imm(n,size):#x}ULL;',None
    for key,base,width,disp in [('48c783','rbx',8,4),('c747','rdi',4,1),('48c707','rdi',8,0),('c707','rdi',4,0),
            ('48c703','rbx',8,0),('48c743','rbx',8,1),('c743','rbx',4,1),('c643','rbx',1,1),('c683','rbx',1,4),('c783','rbx',4,4)]:
        if b.startswith(bytes.fromhex(key)):
            n=len(key)//2
            off=imm(n,disp,True) if disp else 0
            if off<0: raise ValueError('offset negativo')
            value=imm(n+disp,min(width,4),width==8)%(1<<64)
            return n+disp+min(width,4),f'TRY(vm_write(&mem,c->{base},{off}, {width},{value:#x}ULL));',None
    if b.startswith(bytes.fromhex('c5fc1143')):
        if imm(4,1)>=128: raise ValueError('offset negativo')
        return 5,f'TRY(vm_fill(&mem,c->rbx+{imm(4,1)},0,32));',None
    raise ValueError(f'forma não suportada em {pc:#x}: {b.hex()}')

def build(path):
    seg=analyze(path)['segments'][0]
    queue=[START]
    blocks={}
    count=0
    with path.open('rb') as f:
        while queue:
            addr=queue.pop()
            if addr in blocks or addr in (STOP,MEMSET,0x1cf7592,0x1f6304b,0x1f5f94a): continue
            if len(blocks)>=32: raise ValueError('limite de blocos')
            pc=addr
            rows=[]
            zero=False
            for _ in range(128):
                if pc==STOP:
                    rows.append(f'        c->rip=bias+{pc:#x};')
                    break
                if pc in LOOPS and pc!=addr:
                    queue.append(pc)
                    rows.append(f'        c->rip=bias+{pc:#x};')
                    break
                if not seg['va']<=pc<seg['va']+seg['size']-16: raise ValueError('PC inválido')
                f.seek(seg['pkg']+pc-seg['va'])
                b=f.read(16)
                if b.startswith(bytes.fromhex('c4e27d1905')):
                    source=pc+9+int.from_bytes(b[5:9],'little',signed=True)
                    rows.append(f'        TRY(broadcast32(c,bias+{source:#x}));')
                    pc+=9
                    count+=1
                    continue
                if b.startswith(bytes.fromhex('c5fc1183')):
                    if pc!=0x1f5f330 or addr!=0x1f5f324:
                        raise ValueError('origem vetorial desconhecida')
                    offsets=[]
                    while b.startswith(bytes.fromhex('c5fc1183')):
                        offsets.append(int.from_bytes(b[4:8],'little',signed=True))
                        pc+=8
                        if pc>=seg['va']+seg['size'] or len(offsets)>256:
                            raise ValueError('sequência vetorial inválida')
                        f.seek(seg['pkg']+pc-seg['va'])
                        b=f.read(8)
                    if offsets!=[0xeba4+32*(j^1) for j in range(192)]:
                        raise ValueError('ordem de gravação inesperada')
                    rows.append('        for(unsigned j=0;j<192;j++) TRY(store_ymm0(c,0xeba4+32*(j^1)));')
                    count+=len(offsets)
                    continue
                n,stmt,target=decode(pc,b)
                if b.startswith(bytes.fromhex('c5f857c0')): zero=True
                if b.startswith(bytes.fromhex('c5fc1143')) and not zero: raise ValueError('YMM0 desconhecido')
                rows.append(f'        /* {pc:#x} */ {stmt}')
                count+=1
                pc+=n
                if target is not None:
                    queue.append(target)
                    if b[0] in (0xe8,0x75,0x72): queue.append(pc)
                    break
                if b[0]==0xc3: break
            else: raise ValueError('bloco sem saída')
            blocks[addr]=rows
    text=['/* Gerado por compile_objects.py */']
    for addr,rows in sorted(blocks.items()):
        text.extend([f'case {addr:#x}:',*rows,'        break;'])
    Path(__file__).with_name('objects.inc').write_text('\n'.join(text)+'\n')
    return len(blocks),count
if __name__=='__main__':
    import sys
    print(build(Path(sys.argv[1])))
