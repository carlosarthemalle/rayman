#include <stdint.h>
#ifndef FREESTANDING
#include <stdio.h>
#endif
typedef uint64_t (*routine)(const uint8_t *);
#define CASE(i,m,o,w) extern uint64_t fn##i(const uint8_t *) __asm__("_fn" #i); extern uint64_t translated##i(const uint8_t *);
#include "batch.inc"
#undef CASE
#define CASE(i,m,o,w) {fn##i,translated##i,m,o,w},
static const struct { routine original, translated; uint64_t mask; unsigned offset,width; } tests[] = {
#include "batch.inc"
};
int main(void) {
    uint8_t data[256];
    uint32_t seed = 173;
    for (unsigned id=0;id<sizeof tests/sizeof tests[0];id++) {
        unsigned seen=0;
        for (unsigned k=0;k<1536;k++) {
            for (unsigned j=0;j<sizeof data;j++) {
                seed=1664525u*seed+1013904223u;
                data[j]=k<256?k:seed>>24;
            }
            if (k>=1280) {
                uint64_t value=(uint64_t)(int64_t)((int)k-1408);
                for (unsigned n=0;n<tests[id].width;n++)
                    data[tests[id].offset+n]=(uint8_t)(value>>(8*n));
            }
            uint64_t ref=tests[id].original(data)&tests[id].mask;
            uint64_t got=tests[id].translated(data);
            if (ref!=got) return 2;
            seen |= got ? 2 : 1;
        }
        if (tests[id].mask==255 && seen!=3) {
#ifndef FREESTANDING
            printf("Sem cobertura completa: %u\n",id);
#endif
            return 3;
        }
    }
#ifndef FREESTANDING
    printf("OK: %zu rotinas\n",sizeof tests/sizeof tests[0]);
#endif
    return 0;
}
