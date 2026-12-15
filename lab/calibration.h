#ifndef LAB_CALIBRATION_H
#define LAB_CALIBRATION_H
/* Formas observadas na calibração. Mantém apenas os flags usados no trecho. */
static Status calibration_step(Cpu *c,uint64_t pc) {
    uint64_t inst,d,v;
    TRY(vm_fetch(&mem,pc,0,4,&inst));
    uint32_t op=inst;
    unsigned len=3;
    if((op&0xffff)==0x5541 || (op&0xffff)==0x5441) {
        TRY(push(c,(op&0xffff)==0x5541?c->r13:c->r12));
        len=2;
    } else if((op&0xffff)==0xbd41) {
        TRY(vm_fetch(&mem,pc,2,4,&c->r13)); len=6;
    } else if((op&255)==0xbf) {
        TRY(vm_fetch(&mem,pc,1,4,&c->rdi)); len=5;
    } else if((op&0xffff)==0x90f3) {
        len=2;
    } else if((op&255)==0x72 || (op&255)==0x76) {
        c->rip+=2+((c->cf || ((op&255)==0x76 && c->zf))?(int8_t)(op>>8):0);
        return VM_OK;
    } else if(op==0x18ec8348) {
        if(c->rsp<low+24) return VM_RANGE;
        c->rsp-=24; len=4;
    } else if(op==0x3ff9c148) {
        c->rcx=0-(c->rcx>>63); len=4;
    } else if(op==0x36048d4b || op==0x80048d48) {
        c->rax=op==0x36048d4b?2*c->r14:5*c->rax; len=4;
    } else if(op==0xc8458948) {
        TRY(vm_write(&mem,c->rbp-56,0,8,c->rax)); len=4;
    } else if(op==0xc8453b48) {
        TRY(vm_read(&mem,c->rbp-56,0,8,&v));
        c->cf=c->rax<v; c->zf=c->rax==v; len=4;
    } else if((op&0xffff)==0x05f6) {
        TRY(vm_fetch(&mem,pc,2,4,&d));
        TRY(vm_read(&mem,pc+7+(int32_t)d,0,1,&v));
        TRY(vm_fetch(&mem,pc,6,1,&d));
        c->zf=!(v&d); c->cf=0; len=7;
    } else switch(op&0xffffff) {
        case 0xd445c7:
            TRY(vm_fetch(&mem,pc,3,4,&d));
            TRY(vm_write(&mem,c->rbp-44,0,4,d)); len=7; break;
        case 0x258b4c:
            TRY(vm_fetch(&mem,pc,3,4,&d));
            TRY(vm_read(&mem,pc+7+(int32_t)d,0,8,&c->r12)); len=7; break;
        case 0xce2149: c->r14&=c->rcx; break;
        case 0xc60949: c->r14|=c->rax; break;
        case 0xed014d: c->r13*=2; break;
        case 0xc38948: c->rbx=c->rax; break;
        case 0xef894d: c->r15=c->r13; break;
        case 0xed854d: c->zf=!c->r13; c->cf=0; break;
        case 0xcfff49: c->r15--; c->zf=(c->r15==0); break;
        case 0xdc2949: c->r12-=c->rbx; break;
        case 0xe0014c: c->rax+=c->r12; break;
        case 0xf0394c: c->cf=c->rax<c->r14; c->zf=c->rax==c->r14; break;
        default: return VM_INVALID;
    }
    c->rip+=len;
    return VM_OK;
}
#endif
