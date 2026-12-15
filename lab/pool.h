#ifndef LAB_POOL_H
#define LAB_POOL_H
/* Sem concorrência: a VM pertence a uma única thread. */
static Status pool_cas(Cpu *c,uint64_t address,uint32_t replacement) {
    uint64_t old;
    TRY(vm_read(&mem,address,0,4,&old));
    uint32_t expected=(uint32_t)c->rax;
    if(old==expected) {
        TRY(vm_write(&mem,address,0,4,replacement));
    } else c->rax=old;
    c->zf=old==expected;
    c->cf=expected<old;
    return VM_OK;
}
static Status compiled_pool(Cpu *c,uint64_t bias) {
    for(unsigned n=0;n<16;n++) {
        switch(c->rip-bias) {
#include "pool.inc"
        case 0x16042f2: case 0x205daf4: case 0x205e6d0: case 0x205e6ee:
            return VM_OK;
        default:return VM_INVALID;
        }
    }
    return VM_RANGE;
}
static int verify_pool(Cpu initial,uint64_t bias) {
    const uint64_t base=bias+0x7a422c0;
    Memory original=mem;
    uint8_t scratch[4096],table[512];
    for(unsigned test=0;test<4;test++) {
        Cpu c=initial;
        mem=original;
        if(test) {
            mem=(Memory){0};
            __builtin_memset(table,0,sizeof table);
            CHECK(vm_segment(&mem,base,table,sizeof table,6)==VM_OK);
            CHECK(vm_segment(&mem,low,scratch,sizeof scratch,6)==VM_OK);
            if(test==1) CHECK(vm_write(&mem,base,40,4,12)==VM_OK);
            if(test==2) CHECK(vm_write(&mem,base,0,4,1)==VM_OK);
            if(test==3) CHECK(vm_write(&mem,base,424,4,9)==VM_OK);
        }
        uint64_t lock,code;
        CHECK(vm_read(&mem,base,0,4,&lock)==VM_OK);
        CHECK(vm_read(&mem,base,424,4,&code)==VM_OK);
        CHECK(compiled_pool(&c,bias)==VM_OK);
        uint64_t v;
        CHECK(vm_read(&mem,base,0,4,&v)==VM_OK && v==1);
        CHECK(c.r14==0x200410000ULL && c.rbx==base);
        if(test==1) CHECK(c.rip==bias+0x205daf4 && c.rdx==12);
        else if(test==2) CHECK(c.rip==bias+0x16042f2);
        else if(test==3) CHECK(c.rip==bias+0x205e6d0 && c.rax==9);
        else {
            CHECK(c.rip==bias+0x205e6ee && c.rdi==2);
            CHECK(vm_read(&mem,base,424,4,&v)==VM_OK && v==2);
            CHECK(vm_read(&mem,c.rsp,8,8,&v)==VM_OK && v==bias+0x205db74);
            uint64_t op,d,target;
            CHECK(vm_fetch(&mem,c.rip,0,2,&op)==VM_OK && op==0x15ff);
            CHECK(vm_fetch(&mem,c.rip,2,4,&d)==VM_OK);
            uint64_t callback=c.rip+6+(int32_t)d;
            CHECK(callback==base+416);
            CHECK(vm_read(&mem,callback,0,8,&target)==VM_OK && !target);
            CHECK(vm_write(&mem,base,0,4,lock)==VM_OK);
            CHECK(vm_write(&mem,base,424,4,code)==VM_OK);
            printf("Pool: contador zero, código 2, callback nulo em 0x%llx. Parada antes de 0x205E6EE.\n",(unsigned long long)(callback-bias));
        }
    }
    mem=original;
    return 0;
}
#endif
