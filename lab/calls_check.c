#include <stdint.h>
#ifndef FREESTANDING
#include <stdio.h>
#endif
typedef uint8_t (*routine)(const uint8_t *);
#define CALLER(i,a,b,r) extern uint8_t ref##i(const uint8_t *) __asm__("_callref" #i); extern uint8_t caller##i(const uint8_t *);
#include "calls.inc"
#undef CALLER
#define CALLER(i,a,b,r) {ref##i,caller##i,a,b,r},
static const struct {routine ref,translated; unsigned ptr,field,invert;} tests[]={
#include "calls.inc"
};
int main(void) {
    uint8_t root[256], child[256];
    unsigned count=sizeof tests/sizeof tests[0];
    uint64_t seed=13;
    for(unsigned i=0;i<count;i++) {
        for(unsigned k=0;k<4098;k++) {
            for(unsigned j=0;j<256;j++) {
                root[j]=(uint8_t)(k+j);
                child[j]=(uint8_t)(k-j);
            }
            const uint8_t *q=k==0 ? 0 : child;
            seed=seed*6364136223846793005ULL+1;
            uint64_t value=k==1 ? 0 : k<66 && k>=2 ? 1ULL<<(k-2) : seed;
            __builtin_memcpy(root+tests[i].ptr,&q,sizeof q);
            __builtin_memcpy(child+tests[i].field,&value,sizeof value);
            unsigned expected=(q && value)^tests[i].invert;
            if(tests[i].ref(root)!=expected) return 2;
            if(tests[i].translated(root)!=expected) return 3;
        }
    }
#ifndef FREESTANDING
    printf("OK: %u chamadas, %u casos\n",count,count*4098);
#endif
    return 0;
}
