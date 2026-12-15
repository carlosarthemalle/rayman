#include "relative.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Memory m={0};
    uint8_t bytes[16]={0};
    const uint64_t bias=0x100000000ULL;
    assert(vm_segment(&m,bias,bytes,sizeof bytes,VM_R|VM_W)==VM_OK);
    Rela bad[]={{8,1,1},{0,8,0},{9,8,0},{16,8,1},{8,8,UINT64_MAX},{UINT64_MAX-7,8,0}};
    Rela pair[]={{0,8,32},{8,8,64}};
    for(size_t i=0;i<sizeof bad/sizeof bad[0];i++) {
        pair[1]=bad[i];
        assert(relative(&m,bias,(const uint8_t *)pair,2));
        for(unsigned j=0;j<sizeof bytes;j++) assert(!bytes[j]);
    }
    pair[1]=(Rela){8,8,64};
    m.regions[0].flags=VM_R;
    assert(relative(&m,bias,(const uint8_t *)pair,2));
    for(unsigned j=0;j<sizeof bytes;j++) assert(!bytes[j]);
    m.regions[0].flags=VM_R|VM_W;
    assert(!relative(&m,bias,(const uint8_t *)pair,2));
    assert(bytes[0]==32 && bytes[4]==1 && bytes[8]==64 && bytes[12]==1);
    puts("OK: 7 rejeições sem escrita e 1 tabela válida");
}
