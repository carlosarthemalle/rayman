#include "vm.h"
#ifndef FREESTANDING
#include <stdio.h>
#endif
#define CALLER(i,a,b,r) extern uint8_t caller##i(const uint8_t *);
#include "calls.inc"
#undef CALLER
#define CALLER(i,a,b,r) {caller##i,a,b},
static const struct { uint8_t (*native)(const uint8_t *); unsigned ptr,field; } tests[]={
#include "calls.inc"
};
static Memory mem;
static uint8_t root[256],native_root[256],child[256];
static const uint8_t pattern[]={1,2,3,4,5,6,7,8};
#define CHECK(x) do {if (!(x)) return __LINE__;} while(0)
int main(void) {
    const uint64_t a=0x100000003ULL,b=0x200000007ULL;
    CHECK(vm_segment(&mem,a,root,sizeof root,VM_R|VM_W)==VM_OK);
    CHECK(vm_segment(&mem,b,child,sizeof child,VM_R|VM_W)==VM_OK);
    CHECK(vm_map(&mem,0,pattern,8)==VM_INVALID);
    CHECK(vm_map(&mem,a-1,pattern,2)==VM_OVERLAP);
    CHECK(vm_map(&mem,a+255,pattern,2)==VM_OVERLAP);
    CHECK(vm_map(&mem,UINT64_MAX-6,pattern,8)==VM_RANGE);
    CHECK(vm_map(&mem,UINT64_MAX-7,pattern,8)==VM_OK);
    uint64_t v=0;
    CHECK(vm_read(&mem,UINT64_MAX-7,0,8,&v)==VM_OK && v==0x0807060504030201ULL);
    CHECK(vm_read(&mem,UINT64_MAX-7,1,4,&v)==VM_OK && v==0x05040302);
    CHECK(vm_read(&mem,UINT64_MAX-7,1,2,&v)==VM_OK && v==0x0302);
    CHECK(vm_read(&mem,UINT64_MAX,0,1,&v)==VM_OK && v==8);
    CHECK(vm_read(&mem,UINT64_MAX,1,1,&v)==VM_RANGE);
    CHECK(vm_read(&mem,UINT64_MAX,0,2,&v)==VM_RANGE);
    CHECK(vm_read(&mem,a,249,8,&v)==VM_RANGE);
    CHECK(vm_read(&mem,a,256,8,&v)==VM_UNMAPPED);
    CHECK(vm_read(&mem,a,0,3,&v)==VM_INVALID && v==8);
    CHECK(vm_write(&mem,UINT64_MAX,0,1,0)==VM_DENIED);
    CHECK(vm_fetch(&mem,a,0,1,&v)==VM_DENIED);
    CHECK(vm_write(&mem,a,249,8,UINT64_MAX)==VM_RANGE);
    CHECK(vm_read(&mem,a,248,8,&v)==VM_OK && v==0);
    CHECK(vm_write(&mem,UINT64_MAX,1,1,0)==VM_RANGE);
    for(unsigned width=1;width<=8;width*=2) {
        CHECK(vm_write(&mem,a,3,width,0x0807060504030201ULL)==VM_OK);
        CHECK(vm_read(&mem,a,3,width,&v)==VM_OK);
        for(unsigned j=0;j<width;j++) CHECK(root[3+j]==j+1 && ((v>>(8*j))&255)==j+1);
    }
    uint8_t got=42;
    CHECK(vm_call(&mem,999,a,&got)==VM_INVALID);
    CHECK(vm_call(&mem,0,0,&got)==VM_INVALID);
    unsigned count=sizeof tests/sizeof tests[0];
    for(unsigned i=0;i<count;i++) {
        unsigned p=tests[i].ptr,f=tests[i].field;
        uint64_t bad=b+1024;
        __builtin_memcpy(root+p,&bad,8);
        CHECK(vm_call(&mem,i,a,&got)==VM_UNMAPPED && got==42);
        bad=b+249-f;
        __builtin_memcpy(root+p,&bad,8);
        CHECK(vm_call(&mem,i,a,&got)==VM_RANGE && got==42);
        for(unsigned k=0;k<4098;k++) {
            uint64_t addr=k?b:0;
            const uint8_t *q=k?child:NULL;
            uint64_t value=k==1?0:k>=2 && k<66?1ULL<<(k-2):k*6364136223846793005ULL;
            CHECK(vm_write(&mem,a,p,8,addr)==VM_OK);
            __builtin_memcpy(native_root+p,&q,sizeof q);
            CHECK(vm_write(&mem,b,f,8,value)==VM_OK);
            CHECK(vm_call(&mem,i,a,&got)==VM_OK);
            CHECK(got==tests[i].native(native_root));
        }
        got=42;
    }
    for(unsigned i=0;i<13;i++) CHECK(vm_map(&mem,1+i*8,pattern,8)==VM_OK);
    CHECK(vm_map(&mem,105,pattern,8)==VM_FULL);
#ifndef FREESTANDING
    printf("OK: %u comparacoes e limites validados\n",count*4098);
#endif
    return 0;
}
