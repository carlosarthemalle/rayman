"""Tradutor estático restrito ao bloco final da calibração."""
from pathlib import Path
from elf_map import analyze

START=0x16051f2
END=0x160528f
# Cada padrão tem uma semântica fixa. Recusar variantes desconhecidas.
OPS = {
 'c4c1f96ec5':'x[0][0]=c->r13; x[0][1]=0;',
 'c4c1f96ede':'x[3][0]=c->r14; x[3][1]=0;',
 'c4e1f96ee0':'x[4][0]=c->rax; x[4][1]=0;',
 'c5e359c0':'x[0][0]=as_bits(as_double(x[3][0])*as_double(x[0][0])); x[0][1]=x[3][1];',
 'c5fb5ec1':'if(!as_double(x[1][0])) return VM_INVALID;\n    x[0][0]=as_bits(as_double(x[0][0])/as_double(x[1][0]));',
 'c4e1fb2cc0':'double v=as_double(x[0][0]);\n    c->rax=(v>=-0x1p63 && v<0x1p63)?(uint64_t)(int64_t)v:1ULL<<63;',
 'ffc8':'c->rax=(uint32_t)(c->rax-1);',
 'f30fbdc8':'c->rcx=c->rax ? __builtin_clz((uint32_t)c->rax) : 32;',
 'f6d9':'c->rcx=(uint8_t)(0-c->rcx);',
 'c4e271f7ca':'c->rcx=(uint32_t)c->rdx << (c->rcx&31);',
 '0f43d1':'if(!c->cf) c->rdx=(uint32_t)c->rcx;',
 'ffca':'c->rdx=(uint32_t)(c->rdx-1);',
 '85c0':'c->zf=!(uint32_t)c->rax; c->cf=0;',
 '0f45ca':'if(!c->zf) c->rcx=(uint32_t)c->rdx;',
 '4883c418':'if(c->rsp>top-24) return VM_RANGE;\n    c->rsp+=24; c->cf=0; c->zf=0;',
 'c3':'return pop(c,&c->rip);',
}
for op,reg in [('5b','rbx'),('415c','r12'),('415d','r13'),('415e','r14'),('415f','r15'),('5d','rbp')]:
    OPS[op]=f'TRY(pop(c,&c->{reg}));'
for op,d,s in [('c5f962c1',0,0),('c5e162d9',3,3),('c5d962c9',1,4)]:
    OPS[op]=f'packed_pair(x[{d}],x[{s}][0],x[1][0]);'
for op,d in [('c5f95cc2',0),('c5e15cda',3),('c5f15cca',1)]:
    OPS[op]=f'for(int i=0;i<2;i++) x[{d}][i]=as_bits(as_double(x[{d}][i])-as_double(x[2][i]));'
for op,d,s in [('c5f9c6d801',3,0),('c5e1c6e301',4,3),('c5f1c6d101',2,1)]:
    OPS[op]=f'x[{d}][0]=x[{s}][1]; x[{d}][1]=x[{s}][0];'
for op,d,s in [('c5e358c0',0,3),('c5db58db',3,4),('c5eb58c9',1,2)]:
    OPS[op]=f'x[{d}][0]=as_bits(as_double(x[{s}][0])+as_double(x[{d}][0])); x[{d}][1]=x[{s}][1];'

def translate(data):
    rows=[]
    i=0
    while i<len(data):
        pos=START+i
        def take(n):
            nonlocal i
            chunk=data[i:i+n]
            if len(chunk)!=n: raise ValueError('instrução truncada')
            i+=n
            return chunk
        if data[i:i+4] in (bytes.fromhex('c5fa7e0d'),bytes.fromhex('c5f91015')) or data[i:i+2]==b'\x89\x0d':
            op=take(2 if data[i]==0x89 else 4)
            disp=int.from_bytes(take(4),'little',signed=True)
            addr=START+i+disp
            if op[0]==0x89:
                stmt=f'TRY(vm_write(&mem,bias,{addr:#x},4,c->rcx));'
            elif op[1]==0xfa:
                stmt=f'TRY(vm_read(&mem,bias,{addr:#x},8,&x[1][0])); x[1][1]=0;'
            else:
                stmt=f'for(int i=0;i<2;i++) TRY(vm_read(&mem,bias,{addr:#x}+8*i,8,&x[2][i]));'
        elif data[i] in (0xba,0xb9):
            reg='rdx' if take(1)==b'\xba' else 'rcx'
            stmt=f'c->{reg}={int.from_bytes(take(4),"little")}u;'
        elif data[i:i+2]==b'\x83\xf9':
            imm=int.from_bytes(take(3)[2:],'little',signed=True)&0xffffffff
            stmt=f'c->cf=(uint32_t)c->rcx<{imm}u; c->zf=(uint32_t)c->rcx=={imm}u;'
        else:
            for op,stmt in OPS.items():
                pattern=bytes.fromhex(op)
                if data.startswith(pattern,i):
                    take(len(pattern))
                    break
            else: raise ValueError(f'operação desconhecida em {pos:#x}')
        rows.append(f'    /* {pos:#x} */ {stmt}')
    if len(rows)!=41 or not data.endswith(b'\xc3'): raise ValueError((len(rows),data[-1]))
    return '\n'.join(rows)

def build(path):
    seg=analyze(path)['segments'][0]
    with path.open('rb') as f:
        f.seek(seg['pkg']+START-seg['va'])
        data=f.read(END-START)
    text=translate(data)
    Path(__file__).with_name('calibration_end.inc').write_text('/* Gerado por compile_calibration.py */\n'+text+'\n')
if __name__=='__main__':
    import sys
    build(Path(sys.argv[1]))
