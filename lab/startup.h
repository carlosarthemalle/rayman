#ifndef LAB_STARTUP_H
#define LAB_STARTUP_H
#include "sema.h"
/* Modelo de teste. Não chama a libc do host nem executa os callbacks. */
typedef struct {
    Semaphores sems;
    uint64_t ticks,hz,sleeps;
    uint64_t guard,args,callbacks[16];
    unsigned initialized,count,finished;
    uint32_t status;
} Startup;

static Status model(Startup *rt,uint64_t slot,uint64_t arg) {
    if(rt->finished) return VM_INVALID;
    if(slot==INIT_SLOT) {
        if(rt->initialized || !arg) return VM_INVALID;
        rt->args=arg;
        rt->initialized=1;
        return VM_OK;
    }
    if(!rt->initialized) return VM_INVALID;
    if(slot==ATEXIT_SLOT) {
        if(!arg) return VM_INVALID;
        if(rt->count>=16) return VM_FULL;
        rt->callbacks[rt->count++]=arg;
        return VM_OK;
    }
    if(slot==EXIT_SLOT) {
        rt->finished=1;
        rt->status=(uint32_t)arg;
        return VM_OK;
    }
    return VM_UNMAPPED;
}
static Status next_callback(Startup *rt,uint64_t *out) {
    if(!rt->finished || !rt->count) return VM_INVALID;
    *out=rt->callbacks[--rt->count];
    return VM_OK;
}

static Status dispatch(Cpu *cpu,Startup *rt,uint64_t bias) {
    uint64_t op,d,return_pc;
    TRY(vm_fetch(&mem,cpu->rip,0,2,&op));
    if(op!=0x25ff) return VM_INVALID;
    TRY(vm_fetch(&mem,cpu->rip,2,4,&d));
    uint64_t slot=cpu->rip+6+(int32_t)d-bias;
    if(cpu->rsp<low || cpu->rsp>top-8) return VM_RANGE;
    TRY(vm_read(&mem,cpu->rsp,0,8,&return_pc));
    uint64_t result=0;
    if(slot==USLEEP_SLOT) {
        if(!rt->initialized || rt->finished || rt->hz!=1000000000 || cpu->rdi!=1) return VM_INVALID;
        rt->ticks+=1000;
        rt->sleeps++;
    } else if(slot==TICKS_SLOT || slot==FREQ_SLOT) {
        if(!rt->initialized || rt->finished || !rt->hz) return VM_INVALID;
        result=slot==TICKS_SLOT?rt->ticks:rt->hz;
    } else if(slot==SEMA_SLOT) {
        if(!rt->initialized || rt->finished || cpu->rdx || cpu->r9) return VM_INVALID;
        uint64_t ch;
        unsigned i=0;
        for(;i<64;i++) {
            TRY(vm_read(&mem,cpu->rsi,i,1,&ch));
            if(!ch) break;
        }
        if(i==64) return VM_INVALID;
        TRY(sem_create_virtual(&rt->sems,&mem,cpu->rdi,cpu->rcx,cpu->r8));
    } else if(slot==ACQUIRE_SLOT) {
        /* Modelo de aquisição em uma única thread. */
        uint64_t flag;
        if(!rt->initialized || rt->finished || rt->guard) return VM_INVALID;
        TRY(vm_read(&mem,cpu->rdi,0,1,&flag));
        if(!flag) {
            rt->guard=cpu->rdi;
            result=1;
        }
    } else {
        TRY(model(rt,slot,cpu->rdi));
    }
    if(!rt->finished) {
        cpu->rsp+=8;
        cpu->rip=return_pc;
        cpu->rax=result;
    }
    return VM_OK;
}
#endif
