#include <stdint.h>
extern uint64_t translated63(const uint8_t *);
uint8_t caller0(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q, p+48, sizeof q);
    if (!q) return 0;
    return translated63(q) != 0;
}
extern uint64_t translated63(const uint8_t *);
uint8_t caller1(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q, p+56, sizeof q);
    if (!q) return 0;
    return translated63(q) != 0;
}
extern uint64_t translated17(const uint8_t *);
uint8_t caller2(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q, p+32, sizeof q);
    if (!q) return 1;
    return translated17(q) == 0;
}
