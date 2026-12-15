#ifndef LAB_VM_H
#define LAB_VM_H
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint64_t base;
    size_t size;
    const uint8_t *bytes;
    uint8_t *writable;
    unsigned flags;
} Region;
typedef struct {
    Region regions[16];
    unsigned count;
} Memory;
typedef enum { VM_OK, VM_INVALID, VM_OVERLAP, VM_FULL, VM_RANGE, VM_UNMAPPED, VM_DENIED } Status;

/* Borrow a read-only buffer. Its owner must keep it alive for the mapping. */
Status vm_map(Memory *, uint64_t base, const uint8_t *, size_t);
enum { VM_X=1, VM_W=2, VM_R=4 };
Status vm_segment(Memory *, uint64_t, uint8_t *, size_t, unsigned);
Status vm_fill(Memory *,uint64_t,uint8_t,uint64_t);
Status vm_write(Memory *, uint64_t, uint64_t, unsigned, uint64_t);
Status vm_fetch(const Memory *, uint64_t, uint64_t, unsigned, uint64_t *);
Status vm_read(const Memory *, uint64_t base, uint64_t offset, unsigned width, uint64_t *);
Status vm_call(const Memory *, unsigned id, uint64_t root, uint8_t *result);
#endif
