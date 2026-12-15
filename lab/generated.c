#include <stdint.h>
uint32_t translated(uint32_t edi) {
    uint32_t eax = 0;
    int zf = 0;
    /* 0000  xor eax,eax */ eax = 0; zf = 1;
    /* 0002  test edi,edi */ zf = edi == 0;
    /* 0004  jz 0xc */ if (zf) goto L12;
L6:
    /* 0006  add eax,edi */ eax += edi; zf = eax == 0;
    /* 0008  dec edi */ --edi; zf = edi == 0;
    /* 000a  jnz 0x6 */ if (!zf) goto L6;
L12:
    /* 000c  ret */ return eax;
}
