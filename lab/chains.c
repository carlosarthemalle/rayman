#include <stdint.h>
extern uint64_t translated63(const uint8_t *);
uint64_t chain0(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q,p+48,sizeof q);
    return translated63(q);
}
extern uint64_t translated63(const uint8_t *);
uint64_t chain1(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q,p+64,sizeof q);
    return translated63(q);
}
extern uint64_t translated63(const uint8_t *);
uint64_t chain2(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q,p+56,sizeof q);
    return translated63(q);
}
extern uint64_t translated5(const uint8_t *);
uint64_t chain3(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q,p+0,sizeof q);
    return translated5(q);
}
extern uint64_t translated70(const uint8_t *);
uint64_t chain4(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q,p+8,sizeof q);
    return translated70(q);
}
extern uint64_t translated32(const uint8_t *);
uint64_t chain5(const uint8_t *p) {
    const uint8_t *q;
    __builtin_memcpy(&q,p+0,sizeof q);
    return translated32(q);
}
extern uint64_t translated5(const uint8_t *);
uint64_t chain6(const uint8_t *p) {
    return translated5(p);
}
