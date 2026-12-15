#include <stdint.h>
#ifndef FREESTANDING
#include <stdio.h>
#endif
uint64_t leaf(uint64_t, uint64_t);
uint64_t original(uint64_t, uint64_t);

static int compare(uint64_t base, uint64_t index) {
    uint64_t result = leaf(base,index);
    if (result != original(base,index)) return 2;
    if (result != base + 24ULL * ((uint64_t)(uint32_t)index + 1)) return 1;
    return 0;
}

int main(void) {
    const uint64_t edges[] = {0,1,23,24,0x7fffffff,0xffffffff,0x100000000ULL,UINT64_MAX};
    for (int i=0;i<8;i++) for (int j=0;j<8;j++) {
        int error = compare(edges[i],edges[j]);
        if (error) return error;
    }
    uint64_t x=17;
    for (int i=0;i<100000;i++) {
        x = x * 6364136223846793005ULL + 1;
        uint64_t base=x;
        x = x * 6364136223846793005ULL + 1;
        int error = compare(base,x);
        if (error) return error;
    }
#ifndef FREESTANDING
    puts("OK: 100064 casos");
#endif
    return 0;
}
