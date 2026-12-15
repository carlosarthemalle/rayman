#ifndef LAB_OBJECTS_H
#define LAB_OBJECTS_H
static Status broadcast32(Cpu *c,uint64_t address) {
    uint64_t v;
    TRY(vm_read(&mem,address,0,4,&v));
    v|=v<<32;
    c->xmm[0][0]=c->xmm[0][1]=c->ymm0_upper[0]=c->ymm0_upper[1]=v;
    return VM_OK;
}
static Status store_ymm0(const Cpu *c,uint64_t offset) {
    if(c->rbx>UINT64_MAX-offset-31) return VM_RANGE;
    for(unsigned i=0;i<4;i++) {
        uint64_t v=i<2?c->xmm[0][i]:c->ymm0_upper[i-2];
        TRY(vm_write(&mem,c->rbx,offset+8*i,8,v));
    }
    return VM_OK;
}
static Status compiled_objects(Cpu *c,uint64_t bias) {
    unsigned fills=0,iterations=0;
    for(unsigned i=0;i<6200;i++) {
        if(c->rip==bias+0x1ce6f20) iterations++;
        switch(c->rip-bias) {
#include "objects.inc"
        case 0x5252d30: {
            uint64_t op,disp;
            TRY(vm_fetch(&mem,c->rip,0,2,&op));
            TRY(vm_fetch(&mem,c->rip,2,4,&disp));
            if(op!=0x25ff || c->rip+6+(int32_t)disp!=bias+MEMSET_SLOT) return VM_INVALID;
            if(c->rdx!=0x1818 || c->rsi!=0) return VM_INVALID;
            TRY(vm_fill(&mem,c->rdi,(uint8_t)c->rsi,c->rdx));
            c->rax=c->rdi;
            TRY(pop(c,&c->rip));
            fills++;
            break;
        }
        case 0x205dac0: return fills==2 && iterations==2011 ? VM_OK : VM_INVALID;
        default: return VM_INVALID;
        }
    }
    return VM_RANGE;
}
#ifndef BOOT_DEMO
/* Confere inclusive as lacunas nos três registros, em uma VM descartável. */
static int verify_objects(Cpu initial,uint64_t bias) {
    uint8_t actual[0x10500],expected[sizeof actual],scratch[4096];
    uint64_t base=bias+0x7a18400;
    Memory original=mem;
    mem=(Memory){0};
    for(unsigned i=0;i<original.count;i++)
        if(original.regions[i].flags==VM_R || original.regions[i].flags==VM_X) mem.regions[mem.count++]=original.regions[i];
    CHECK(vm_segment(&mem,base,actual,sizeof actual,6)==VM_OK);
    CHECK(vm_segment(&mem,low,scratch,sizeof scratch,6)==VM_OK);
    for(unsigned i=0;i<sizeof actual;i++) actual[i]=expected[i]=(uint8_t)(1+i%255);
    CHECK(vm_fill(&mem,base+sizeof actual-1,0,2)==VM_RANGE);
    CHECK(vm_fill(&mem,bias+0x80,0,1)==VM_DENIED);
    CHECK(vm_fill(&mem,UINT64_MAX,0,2)==VM_RANGE);
    CHECK(compiled_objects(&initial,bias)==VM_OK);
    uint64_t first=0x3fffff,tag=0xffffff000000ULL;
    uint32_t field=0x7ff00;
    __builtin_memcpy(expected+64,&first,8);
    const unsigned offsets[]={0x1898,0x18f8,0x3170,0x4e00};
    for(unsigned i=0;i<4;i++) {
        uint8_t *p=expected+offsets[i];
        __builtin_memcpy(p,&tag,8);
        __builtin_memcpy(p+8,&field,4);
        __builtin_memset(p+12,0,8);
        __builtin_memset(p+24,0,32);
        __builtin_memset(p+64,0,5);
        __builtin_memset(p+72,0,4);
        if(i==1 || i==2) __builtin_memset(p+0x60,0,0x1818);
    }
    uint8_t *records=expected+0x4a00;
    __builtin_memset(records,0,8);
    __builtin_memcpy(records+128,&field,4);
    uint64_t sentinel=UINT32_MAX;
    for(unsigned i=0;i<13;i++) {
        uint8_t *record=records+192+i*64;
        __builtin_memset(record,0,5);
        for(unsigned j=1;j<=3;j++) __builtin_memcpy(record+8*j,&sentinel,8);
    }
    for(unsigned i=0;i<2011;i++)
        __builtin_memcpy(expected+0x4e60+16*i,&field,4);
    uint8_t *obj=expected+128;
    obj[0xcb90]=0;
    __builtin_memset(obj+0xcb94,0,4);
    __builtin_memset(obj+0xeb98,0,8);
    __builtin_memcpy(obj+0xeba0,&field,4);
    uint32_t lane=3;
    for(unsigned i=0;i<1536;i++) __builtin_memcpy(obj+0xeba4+4*i,&lane,4);
    __builtin_memset(obj+0x103a4,0,12);
    uint8_t *table=records+192;
    const uint32_t sizes[]={1,2,4,8,16,32,48,64,80,112,144,192,256};
    const uint32_t header=0xb00;
    __builtin_memcpy(records+32,&header,4);
    for(unsigned i=0;i<13;i++) {
        __builtin_memcpy(table+64*i,&sizes[i],4);
        if(i<12) table[64*i+4]=(sizes[i]<3);
    }
    CHECK(!__builtin_memcmp(actual,expected,sizeof actual));
    mem=original;
    return 0;
}
#endif
#endif
