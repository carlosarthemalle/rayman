#include <stdint.h>
#ifndef FREESTANDING
#include <stdio.h>
#endif
typedef uint64_t (*routine)(const uint8_t *);
#define PAIR(i,o,m) extern uint64_t ref##i(const uint8_t *) __asm__("_refchain" #i); extern uint64_t chain##i(const uint8_t *);
#include "chains.inc"
#undef PAIR
#define PAIR(i,o,m) {ref##i, chain##i,o,m},
static const struct {routine ref,translated; int offset; uint64_t mask;} pairs[]={
#include "chains.inc"
};
int main(void) {
    uint8_t root[256], child[256];
    uint32_t state=71;
    unsigned count=sizeof pairs/sizeof pairs[0];
    for(unsigned i=0;i<count;i++) {
        for(unsigned k=0;k<4096;k++) {
            for(unsigned j=0;j<256;j++) {
                state=state*1664525u+1013904223u;
                child[j]= k<256 ? k : state>>24;
                root[j]= k<256 ? 255-k : state>>16;
            }
            const uint8_t *q=child;
            if(pairs[i].offset>=0)
                __builtin_memcpy(root+pairs[i].offset,&q,sizeof q);
            uint64_t expected=pairs[i].ref(root)&pairs[i].mask;
            if(pairs[i].translated(root)!=expected) return 2;
        }
    }
#ifndef FREESTANDING
    printf("OK: %u pares, %u casos\n",count,count*4096);
#endif
    return 0;
}
