#ifndef LAB_SEMA_H
#define LAB_SEMA_H
#include "vm.h"
/* Identificadores locais, válidos durante uma única sessão. */
enum { SEMA_CAPACITY=1024 };
typedef struct { uint32_t value,limit; } Counter;
typedef struct { unsigned used; Counter items[SEMA_CAPACITY]; } Semaphores;
typedef enum { SEM_OK, SEM_BAD, SEM_LIMIT, SEM_WOULD_BLOCK } SemResult;

static inline Status sem_create_virtual(Semaphores *pool,Memory *m,uint64_t output,
                                        uint64_t initial,uint64_t limit) {
    if(!pool || !m || initial>limit || limit>INT32_MAX || !limit) return VM_INVALID;
    if(pool->used>=SEMA_CAPACITY) return VM_FULL;
    Status s=vm_write(m,output,0,8,pool->used+1);
    if(s!=VM_OK) return s;
    pool->items[pool->used++]=(Counter){(uint32_t)initial,(uint32_t)limit};
    return VM_OK;
}
static inline SemResult sem_change(Semaphores *pool,uint64_t id,uint32_t n,int signal) {
    if(!pool || !id || id>pool->used || !n) return SEM_BAD;
    Counter *c=&pool->items[id-1];
    if(n>c->limit) return SEM_LIMIT;
    if(signal) {
        if(n>c->limit-c->value) return SEM_LIMIT;
        c->value+=n;
    } else {
        if(n>c->value) return SEM_WOULD_BLOCK;
        c->value-=n;
    }
    return SEM_OK;
}
#endif
