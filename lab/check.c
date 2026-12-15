#include <stdint.h>
#ifndef FREESTANDING
#include <stdio.h>
#endif
uint32_t translated(uint32_t);
#ifdef COMPARE_NATIVE
uint32_t original(uint32_t);
#endif
int main(void) {
    for (uint32_t n = 0; n <= 1025; ++n) {
        uint32_t input = n == 1025 ? 100000 : n;
        uint32_t expected = (uint32_t)((uint64_t)input * (input + 1) / 2);
        uint32_t result = translated(input);
#ifdef COMPARE_NATIVE
        if (original(input) != result) return 2;
#endif
        if (result != expected) return 1;
    }
#ifndef FREESTANDING
    puts("OK: 1026 casos");
#endif
    return 0;
}
