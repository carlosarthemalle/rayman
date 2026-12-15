#include <stdint.h>
static uint64_t read_le(const uint8_t *p, unsigned n) {
    uint64_t v = 0;
    for (unsigned i=0; i<n; i++) v |= (uint64_t)p[i] << (8*i);
    return v;
}
uint64_t translated0(const uint8_t *p) { return read_le(p + 32, 4); }
uint64_t translated1(const uint8_t *p) { return read_le(p + 64, 8) != 0ULL; }
uint64_t translated2(const uint8_t *p) { return read_le(p + 80, 8); }
uint64_t translated3(const uint8_t *p) { return read_le(p + 12, 4); }
uint64_t translated4(const uint8_t *p) { return read_le(p + 32, 8); }
uint64_t translated5(const uint8_t *p) { return read_le(p + 40, 8); }
uint64_t translated6(const uint8_t *p) { return read_le(p + 96, 8); }
uint64_t translated7(const uint8_t *p) { return read_le(p + 88, 4); }
uint64_t translated8(const uint8_t *p) { return read_le(p + 100, 4); }
uint64_t translated9(const uint8_t *p) { return read_le(p + 104, 4); }
uint64_t translated10(const uint8_t *p) { return read_le(p + 108, 4); }
uint64_t translated11(const uint8_t *p) { return read_le(p + 28, 4); }
uint64_t translated12(const uint8_t *p) { return read_le(p + 40, 8) != 0ULL; }
uint64_t translated13(const uint8_t *p) { return read_le(p + 80, 8) != 0ULL; }
uint64_t translated14(const uint8_t *p) { return read_le(p + 8, 1); }
uint64_t translated15(const uint8_t *p) { return read_le(p + 8, 4); }
uint64_t translated16(const uint8_t *p) { return read_le(p + 48, 4); }
uint64_t translated17(const uint8_t *p) { return read_le(p + 24, 8); }
uint64_t translated18(const uint8_t *p) { return read_le(p + 18, 2); }
uint64_t translated19(const uint8_t *p) { return read_le(p + 16, 2); }
uint64_t translated20(const uint8_t *p) { return read_le(p + 32, 1); }
uint64_t translated21(const uint8_t *p) { return read_le(p + 50, 2); }
uint64_t translated22(const uint8_t *p) { return read_le(p + 96, 4); }
uint64_t translated23(const uint8_t *p) { return read_le(p + 44, 4); }
uint64_t translated24(const uint8_t *p) { return read_le(p + 72, 4); }
uint64_t translated25(const uint8_t *p) { return read_le(p + 16, 8) != 0ULL; }
uint64_t translated26(const uint8_t *p) { return read_le(p + 48, 1); }
uint64_t translated27(const uint8_t *p) { return read_le(p + 20, 1); }
uint64_t translated28(const uint8_t *p) { return read_le(p + 16, 4); }
uint64_t translated29(const uint8_t *p) { return read_le(p + 108, 1); }
uint64_t translated30(const uint8_t *p) { return read_le(p + 112, 4); }
uint64_t translated31(const uint8_t *p) { return read_le(p + 80, 1); }
uint64_t translated32(const uint8_t *p) { return read_le(p + 16, 8); }
uint64_t translated33(const uint8_t *p) { return read_le(p + 4, 4); }
uint64_t translated34(const uint8_t *p) { return read_le(p + 56, 4); }
uint64_t translated35(const uint8_t *p) { return read_le(p + 56, 8); }
uint64_t translated36(const uint8_t *p) { return read_le(p + 28, 1); }
uint64_t translated37(const uint8_t *p) { return read_le(p + 112, 8); }
uint64_t translated38(const uint8_t *p) { return read_le(p + 116, 1); }
uint64_t translated39(const uint8_t *p) { return read_le(p + 24, 4); }
uint64_t translated40(const uint8_t *p) { return read_le(p + 13, 1); }
uint64_t translated41(const uint8_t *p) { return read_le(p + 12, 1); }
uint64_t translated42(const uint8_t *p) { return read_le(p + 88, 8); }
uint64_t translated43(const uint8_t *p) { return read_le(p + 64, 8); }
uint64_t translated44(const uint8_t *p) { return read_le(p + 72, 8); }
uint64_t translated45(const uint8_t *p) { return read_le(p + 32, 4) == 0ULL; }
uint64_t translated46(const uint8_t *p) { return read_le(p + 52, 4); }
uint64_t translated47(const uint8_t *p) { return read_le(p + 120, 8) != 0ULL; }
uint64_t translated48(const uint8_t *p) { return read_le(p + 104, 4) == 1ULL; }
uint64_t translated49(const uint8_t *p) { return read_le(p + 40, 4); }
uint64_t translated50(const uint8_t *p) { return read_le(p + 36, 2); }
uint64_t translated51(const uint8_t *p) { return read_le(p + 16, 1); }
uint64_t translated52(const uint8_t *p) { return read_le(p + 8, 8); }
uint64_t translated53(const uint8_t *p) { return read_le(p + 48, 8); }
uint64_t translated54(const uint8_t *p) { return read_le(p + 96, 1); }
uint64_t translated55(const uint8_t *p) { return read_le(p + 97, 1); }
uint64_t translated56(const uint8_t *p) { return read_le(p + 8, 4) != 0ULL; }
uint64_t translated57(const uint8_t *p) { return read_le(p + 24, 4) != 4294967295ULL; }
uint64_t translated58(const uint8_t *p) { return read_le(p + 112, 1); }
uint64_t translated59(const uint8_t *p) { return read_le(p + 40, 1) != 0ULL; }
uint64_t translated60(const uint8_t *p) { return read_le(p + 68, 1); }
uint64_t translated61(const uint8_t *p) { return (read_le(p + 59, 1) & 7ULL) == 0ULL; }
uint64_t translated62(const uint8_t *p) { return read_le(p + 45, 1); }
uint64_t translated63(const uint8_t *p) { return read_le(p + 120, 8); }
uint64_t translated64(const uint8_t *p) { return read_le(p + 24, 8) != 0ULL; }
uint64_t translated65(const uint8_t *p) { return read_le(p + 88, 8) != 0ULL; }
uint64_t translated66(const uint8_t *p) { return read_le(p + 48, 8) != 0ULL; }
uint64_t translated67(const uint8_t *p) { return read_le(p + 80, 4); }
uint64_t translated68(const uint8_t *p) { return read_le(p + 92, 4); }
uint64_t translated69(const uint8_t *p) { return read_le(p + 64, 1); }
uint64_t translated70(const uint8_t *p) { return read_le(p + 64, 4); }
uint64_t translated71(const uint8_t *p) { return read_le(p + 8, 8) != 0ULL; }
uint64_t translated72(const uint8_t *p) { return read_le(p + 72, 1); }
uint64_t translated73(const uint8_t *p) { return read_le(p + 24, 1); }
uint64_t translated74(const uint8_t *p) { return read_le(p + 65, 1); }
uint64_t translated75(const uint8_t *p) { return read_le(p + 41, 1); }
uint64_t translated76(const uint8_t *p) { return read_le(p + 36, 4); }
uint64_t translated77(const uint8_t *p) { return read_le(p + 20, 4); }
uint64_t translated78(const uint8_t *p) { return read_le(p + 104, 8); }
uint64_t translated79(const uint8_t *p) { return read_le(p + 56, 8) != 0ULL; }
uint64_t translated80(const uint8_t *p) { return read_le(p + 54, 1); }
uint64_t translated81(const uint8_t *p) { return read_le(p + 52, 2); }
uint64_t translated82(const uint8_t *p) { return read_le(p + 96, 8) != 0ULL; }
uint64_t translated83(const uint8_t *p) { return read_le(p + 85, 1) == 4ULL; }
uint64_t translated84(const uint8_t *p) { return read_le(p + 34, 1); }
uint64_t translated85(const uint8_t *p) { return read_le(p + 16, 4) != 0ULL; }
uint64_t translated86(const uint8_t *p) { return read_le(p + 28, 4) != 0ULL; }
uint64_t translated87(const uint8_t *p) { return read_le(p + 8, 4) == 2ULL; }
uint64_t translated88(const uint8_t *p) { return read_le(p + 8, 4) == 4ULL; }
uint64_t translated89(const uint8_t *p) { return read_le(p + 57, 1); }
uint64_t translated90(const uint8_t *p) { return read_le(p + 49, 1); }
uint64_t translated91(const uint8_t *p) { return read_le(p + 33, 1); }
uint64_t translated92(const uint8_t *p) { return read_le(p + 32, 4) != 0ULL; }
uint64_t translated93(const uint8_t *p) { return read_le(p + 8, 4) == 1ULL; }
uint64_t translated94(const uint8_t *p) { return read_le(p + 58, 1); }
uint64_t translated95(const uint8_t *p) { return read_le(p + 40, 1); }
uint64_t translated96(const uint8_t *p) { return read_le(p + 24, 8) == 0ULL; }
uint64_t translated97(const uint8_t *p) { return read_le(p + 5, 1) != 2ULL; }
uint64_t translated98(const uint8_t *p) { return read_le(p + 20, 4) != 4294967295ULL; }
uint64_t translated99(const uint8_t *p) { return read_le(p + 32, 8) != 0ULL; }
uint64_t translated100(const uint8_t *p) { return read_le(p + 64, 2); }
uint64_t translated101(const uint8_t *p) { return read_le(p + 28, 2); }
uint64_t translated102(const uint8_t *p) { return read_le(p + 8, 4) == 3ULL; }
uint64_t translated103(const uint8_t *p) { return read_le(p + 8, 4) == 6ULL; }
uint64_t translated104(const uint8_t *p) { return read_le(p + 8, 4) == 8ULL; }
uint64_t translated105(const uint8_t *p) { return read_le(p + 124, 4); }
uint64_t translated106(const uint8_t *p) { return read_le(p + 109, 1); }
uint64_t translated107(const uint8_t *p) { return read_le(p + 60, 1) != 0ULL; }
uint64_t translated108(const uint8_t *p) { return read_le(p + 64, 4) == 1ULL; }
uint64_t translated109(const uint8_t *p) { return read_le(p + 64, 4) == 2ULL; }
uint64_t translated110(const uint8_t *p) { return read_le(p + 24, 4) != 0ULL; }
uint64_t translated111(const uint8_t *p) { return read_le(p + 64, 4) != 0ULL; }
uint64_t translated112(const uint8_t *p) { return read_le(p + 72, 8) != 0ULL; }
uint64_t translated113(const uint8_t *p) { return read_le(p + 120, 1); }
uint64_t translated114(const uint8_t *p) { return read_le(p + 8, 4) == 0ULL; }
uint64_t translated115(const uint8_t *p) { return read_le(p + 25, 1); }
uint64_t translated116(const uint8_t *p) { return read_le(p + 92, 1); }
uint64_t translated117(const uint8_t *p) { return read_le(p + 52, 1); }
uint64_t translated118(const uint8_t *p) { return read_le(p + 75, 1); }
uint64_t translated119(const uint8_t *p) { return read_le(p + 36, 1); }
uint64_t translated120(const uint8_t *p) { return read_le(p + 44, 1); }
uint64_t translated121(const uint8_t *p) { return read_le(p + 42, 1); }
uint64_t translated122(const uint8_t *p) { return read_le(p + 76, 4); }
uint64_t translated123(const uint8_t *p) { return read_le(p + 81, 1); }
uint64_t translated124(const uint8_t *p) { return read_le(p + 82, 1); }
uint64_t translated125(const uint8_t *p) { return read_le(p + 60, 4); }
uint64_t translated126(const uint8_t *p) { return read_le(p + 88, 1); }
uint64_t translated127(const uint8_t *p) { return read_le(p + 60, 1); }
uint64_t translated128(const uint8_t *p) { return read_le(p + 50, 1); }
uint64_t translated129(const uint8_t *p) { return read_le(p + 105, 1); }
uint64_t translated130(const uint8_t *p) { return read_le(p + 104, 1); }
uint64_t translated131(const uint8_t *p) { return read_le(p + 51, 1); }
uint64_t translated132(const uint8_t *p) { return read_le(p + 73, 1); }
uint64_t translated133(const uint8_t *p) { return read_le(p + 56, 1); }
uint64_t translated134(const uint8_t *p) { return read_le(p + 77, 1); }
uint64_t translated135(const uint8_t *p) { return read_le(p + 76, 1); }
uint64_t translated136(const uint8_t *p) { return read_le(p + 68, 4); }
uint64_t translated137(const uint8_t *p) { return read_le(p + 84, 4); }
uint64_t translated138(const uint8_t *p) { return read_le(p + 107, 1); }
uint64_t translated139(const uint8_t *p) { return read_le(p + 106, 1); }
uint64_t translated140(const uint8_t *p) { return read_le(p + 91, 1); }
uint64_t translated141(const uint8_t *p) { return read_le(p + 90, 1); }
uint64_t translated142(const uint8_t *p) { return read_le(p + 89, 1); }
uint64_t translated143(const uint8_t *p) { return read_le(p + 18, 1); }
uint64_t translated144(const uint8_t *p) { return read_le(p + 26, 1); }
uint64_t translated145(const uint8_t *p) { return read_le(p + 27, 1); }
uint64_t translated146(const uint8_t *p) { return read_le(p + 17, 1); }
uint64_t translated147(const uint8_t *p) { return read_le(p + 100, 1); }
uint64_t translated148(const uint8_t *p) { return read_le(p + 101, 1); }
uint64_t translated149(const uint8_t *p) { return read_le(p + 102, 1); }
uint64_t translated150(const uint8_t *p) { return read_le(p + 69, 1); }
uint64_t translated151(const uint8_t *p) { return read_le(p + 70, 1); }
uint64_t translated152(const uint8_t *p) { return read_le(p + 61, 1); }
uint64_t translated153(const uint8_t *p) { return read_le(p + 63, 1); }
uint64_t translated154(const uint8_t *p) { return read_le(p + 62, 1); }
uint64_t translated155(const uint8_t *p) { return read_le(p + 40, 4) != 0ULL; }
uint64_t translated156(const uint8_t *p) { return read_le(p + 104, 8) != 0ULL; }
uint64_t translated157(const uint8_t *p) { return read_le(p + 56, 4) != 0ULL; }
uint64_t translated158(const uint8_t *p) { return read_le(p + 60, 1) == 0ULL; }
uint64_t translated159(const uint8_t *p) { return read_le(p + 4, 4) == 0ULL; }
uint64_t translated160(const uint8_t *p) { return read_le(p + 4, 1); }
