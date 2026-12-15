#include <stdint.h>
uint64_t leaf(uint64_t rdi, uint64_t rsi) {
    uint64_t rax = (uint32_t)rsi;
    rax = rax + rax * 2 + (0);
    rax = rdi + rax * 8 + (24);
    return rax;
}
