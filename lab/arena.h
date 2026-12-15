#ifndef LAB_ARENA_H
#define LAB_ARENA_H
#include "vm.h"
/* Alocações temporárias. O dono do buffer controla a vida da arena. */
typedef struct { uint64_t base; size_t size,used; } Arena;
static inline Status arena_init(Arena *a,Memory *m,uint64_t base,uint8_t *buf,size_t size) {
    if(!a) return VM_INVALID;
    Status s=vm_segment(m,base,buf,size,VM_R|VM_W);
    if(s==VM_OK) *a=(Arena){base,size,0};
    return s;
}
static inline Status arena_alloc(Arena *a,size_t size,size_t align,uint64_t *out) {
    if(!a || !out || !size || !align || (align & (align-1))) return VM_INVALID;
    if(a->used>=a->size) return VM_FULL;
    uint64_t addr=a->base+a->used;
    size_t pad=(-addr)&(align-1),left=a->size-a->used;
    if(pad>left || size>left-pad) return VM_FULL;
    *out=addr+pad;
    a->used+=pad+size;
    return VM_OK;
}
#endif
