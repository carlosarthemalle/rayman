#ifndef LAB_RELATIVE_H
#define LAB_RELATIVE_H
#include "vm.h"
#include <string.h>

/* ELF64 little-endian, variante local com destinos positivos e ordenados. */
typedef struct { uint64_t offset,info,addend; } Rela;
_Static_assert(sizeof(Rela)==24,"ELF64 Rela");
static int relative(Memory *m,uint64_t bias,const uint8_t *table,size_t count) {
    uint64_t prev=0;
    for(unsigned pass=0;pass<3;pass++) {
        for(size_t i=0;i<count;i++) {
            Rela r;
            memcpy(&r,table+i*sizeof r,sizeof r);
            if(pass==0) {
                if(r.info!=8 || r.offset%8 || (i && r.offset<=prev) ||
                   r.offset>UINT64_MAX-bias || r.addend>UINT64_MAX-bias) return 1;
                prev=r.offset;
                int ok=0;
                for(unsigned j=0;j<m->count;j++) {
                    const Region *s=&m->regions[j];
                    if((s->flags&6)==6 && s->size>=8 && bias+r.offset>=s->base &&
                       bias+r.offset-s->base<=s->size-8) ok=1;
                }
                if(!ok) return 1;
            } else if(pass==1) {
                if(vm_write(m,bias,r.offset,8,bias+r.addend)!=VM_OK) return 1;
            } else {
                uint64_t got;
                if(vm_read(m,bias,r.offset,8,&got)!=VM_OK || got<bias || got-bias!=r.addend)
                    return 1;
            }
        }
    }
    return 0;
}
#endif
