#include "vm.h"

static Status add(Memory *m, uint64_t base, const uint8_t *bytes, size_t size,
                  uint8_t *writable, unsigned flags) {
    if (flags & ~7u) return VM_INVALID;
    if (!m || !bytes || !size || !base) return VM_INVALID;
    if (size-1 > UINT64_MAX-base) return VM_RANGE;
    for (unsigned i=0;i<m->count;i++) {
        const Region *r=&m->regions[i];
        if (base<=r->base+(r->size-1) && r->base<=base+(size-1))
            return VM_OVERLAP;
    }
    if (m->count>=sizeof m->regions/sizeof m->regions[0]) return VM_FULL;
    m->regions[m->count++]=(Region){base,size,bytes,writable,flags};
    return VM_OK;
}

Status vm_map(Memory *m, uint64_t base, const uint8_t *bytes, size_t size) {
    return add(m,base,bytes,size,NULL,VM_R);
}

Status vm_segment(Memory *m, uint64_t base, uint8_t *bytes, size_t size, unsigned flags) {
    return add(m,base,bytes,size,(flags & VM_W) ? bytes : NULL,flags);
}

static Status access_value(const Memory *m, uint64_t base, uint64_t offset,
                           unsigned width, unsigned mode, uint64_t *out) {
    if (!m || !out || !base || (width!=1 && width!=2 && width!=4 && width!=8))
        return VM_INVALID;
    if (offset>UINT64_MAX-base || width-1>UINT64_MAX-(base+offset)) return VM_RANGE;
    uint64_t address=base+offset;
    for (unsigned i=0;i<m->count;i++) {
        const Region *r=&m->regions[i];
        if (address<r->base || address-r->base>=r->size) continue;
        size_t pos=address-r->base;
        if (width>r->size-pos) return VM_RANGE;
        if (!(r->flags & mode)) return VM_DENIED;
        if (mode==VM_W) {
            for (unsigned j=0;j<width;j++) r->writable[pos+j]=(uint8_t)(*out>>(8*j));
            return VM_OK;
        }
        uint64_t value=0;
        for (unsigned j=0;j<width;j++) value|=(uint64_t)r->bytes[pos+j]<<(8*j);
        *out=value;
        return VM_OK;
    }
    return VM_UNMAPPED;
}

Status vm_read(const Memory *m,uint64_t base,uint64_t off,unsigned width,uint64_t *out) {
    return access_value(m,base,off,width,VM_R,out);
}

Status vm_fetch(const Memory *m,uint64_t base,uint64_t off,unsigned width,uint64_t *out) {
    return access_value(m,base,off,width,VM_X,out);
}

Status vm_write(Memory *m,uint64_t base,uint64_t off,unsigned width,uint64_t value) {
    return access_value(m,base,off,width,VM_W,&value);
}

#define CALLER(i,a,b,r) [i]={a,b,r},
static const struct { unsigned pointer,field,invert; } specs[]={
#include "calls.inc"
};
Status vm_call(const Memory *m, unsigned id, uint64_t root, uint8_t *result) {
    if (!result || id>=sizeof specs/sizeof specs[0]) return VM_INVALID;
    uint64_t child,field=0;
    Status status=vm_read(m,root,specs[id].pointer,8,&child);
    if (status!=VM_OK) return status;
    if (child) {
        status=vm_read(m,child,specs[id].field,8,&field);
        if (status!=VM_OK) return status;
    }
    *result=(field!=0)^specs[id].invert;
    return VM_OK;
}

Status vm_fill(Memory *m,uint64_t addr,uint8_t value,uint64_t size) {
    if(!m || !addr) return VM_INVALID;
    if(!size) return VM_OK;
    if(size-1>UINT64_MAX-addr) return VM_RANGE;
    for(unsigned i=0;i<m->count;i++) {
        Region *r=&m->regions[i];
        if(addr<r->base || addr-r->base>=r->size) continue;
        size_t offset=addr-r->base;
        if(size>r->size-offset) return VM_RANGE;
        if(!(r->flags&VM_W)) return VM_DENIED;
        for(size_t j=0;j<size;j++) r->writable[offset+j]=value;
        return VM_OK;
    }
    return VM_UNMAPPED;
}
