#ifndef LAB_TIMER_OPS_H
#define LAB_TIMER_OPS_H
/* Formas VEX específicas do conversor uint64 -> double da rotina do relógio. */
static double as_double(uint64_t bits) {
    double x;
    __builtin_memcpy(&x,&bits,8);
    return x;
}
static uint64_t as_bits(double x) {
    uint64_t bits;
    __builtin_memcpy(&bits,&x,8);
    return bits;
}
static Status timer_vector(Cpu *c) {
    uint64_t op,d,lo,hi;
    uint64_t pc=c->rip;
    TRY(vm_fetch(&mem,pc,0,4,&op));
    unsigned length=4;
    switch(op) {
    case 0x2cfbe1c4: case 0x2cfb61c4: {
        TRY(vm_fetch(&mem,pc,4,1,&d));
        if(d!=(op==0x2cfbe1c4?0xc0:0xf0)) return VM_INVALID;
        double x=as_double(c->xmm[0][0]);
        uint64_t val=(x>=-0x1p63 && x<0x1p63)?(uint64_t)(int64_t)x:1ULL<<63;
        if(d==0xc0) c->rax=val; else c->r14=val;
        length=5;
        break;
    }
    case 0x0510fbc5: case 0x0559fbc5: case 0x055cfbc5:
        TRY(vm_fetch(&mem,pc,4,4,&d));
        TRY(vm_read(&mem,pc+8+(int32_t)d,0,8,&lo));
        if(op==0x0510fbc5) {c->xmm[0][0]=lo; c->xmm[0][1]=0;}
        else if(op==0x0559fbc5) c->xmm[0][0]=as_bits(as_double(c->xmm[0][0])*as_double(lo));
        else c->xmm[0][0]=as_bits(as_double(c->xmm[0][0])-as_double(lo));
        length=8;
        break;
    case 0x6ef9e1c4: /* vmovq xmm0,rax */
        TRY(vm_fetch(&mem,pc,4,1,&d));
        if(d!=0xc0) return VM_INVALID;
        c->xmm[0][0]=c->rax; c->xmm[0][1]=0;
        length=5;
        break;
    case 0xc8c6f9c5: /* vshufpd */
        TRY(vm_fetch(&mem,pc,4,1,&d));
        if(d!=1) return VM_INVALID;
        c->xmm[1][0]=c->xmm[0][1]; c->xmm[1][1]=c->xmm[0][0];
        length=5;
        break;
    case 0xc058f3c5: /* vaddsd */
        c->xmm[0][0]=as_bits(as_double(c->xmm[1][0])+as_double(c->xmm[0][0]));
        c->xmm[0][1]=c->xmm[1][1];
        break;
    case 0xc05eebc5: /* vdivsd */
        if(as_double(c->xmm[0][0])==0) return VM_INVALID;
        c->xmm[0][0]=as_bits(as_double(c->xmm[2][0])/as_double(c->xmm[0][0]));
        c->xmm[0][1]=c->xmm[2][1];
        break;
    case 0x0514f8c5: case 0x0562f9c5: case 0x1510fbc5: case 0x055cf9c5: case 0x0511fbc5: {
        TRY(vm_fetch(&mem,pc,4,4,&d));
        uint64_t addr=pc+8+(int32_t)d;
        length=8;
        if(op==0x0511fbc5) {
            TRY(vm_write(&mem,addr,0,8,c->xmm[0][0]));
            break;
        }
        TRY(vm_read(&mem,addr,0,8,&lo));
        if(op==0x1510fbc5) {
            c->xmm[2][0]=lo; c->xmm[2][1]=0;
        } else if(op==0x0562f9c5 || op==0x0514f8c5) {
            uint64_t src=c->xmm[0][0];
            c->xmm[0][0]=(uint32_t)src | (lo<<32);
            c->xmm[0][1]=(src>>32) | (lo&0xffffffff00000000ULL);
        } else {
            TRY(vm_read(&mem,addr,8,8,&hi));
            c->xmm[0][0]=as_bits(as_double(c->xmm[0][0])-as_double(lo));
            c->xmm[0][1]=as_bits(as_double(c->xmm[0][1])-as_double(hi));
        }
        break;
    }
    default: return VM_INVALID;
    }
    c->rip+=length;
    return VM_OK;
}
#endif
