/* Interpretador restrito aos padrões do teste. Não executa bytes no host. */
#include "arena.h"
#ifndef FREESTANDING
#include <stdio.h>
#endif
typedef struct {
    uint64_t rip,rsp,rbp,rax,rcx,rdi,rbx,rsi,r12,r13,r14,r15,rdx,r8,r9;
    unsigned zf,cf;
#ifdef LOADED_TEST
    uint64_t xmm[5][2],ymm0_upper[2];
#endif
} Cpu;
static Memory mem;
static const uint64_t low=0x300000000ULL, top=0x300001000ULL;
static uint8_t stack[4096],heap[1024];
static Status push(Cpu *c,uint64_t v) {
    if(c->rsp<low+8 || c->rsp>top) return VM_RANGE;
    Status s=vm_write(&mem,c->rsp-8,0,8,v);
    if(s==VM_OK) c->rsp-=8;
    return s;
}
static Status pop(Cpu *c,uint64_t *v) {
    if(c->rsp<low || c->rsp>top-8) return VM_RANGE;
    Status s=vm_read(&mem,c->rsp,0,8,v);
    if(s==VM_OK) c->rsp+=8;
    return s;
}
#define TRY(x) do {Status s=(x); if(s!=VM_OK) return s;} while(0)
#ifdef LOADED_TEST
#include "startup.h"
#include "timer_ops.h"
#include "calibration.h"
static void packed_pair(uint64_t out[2],uint64_t a,uint64_t b) {
    out[0]=(uint32_t)a | (b<<32);
    out[1]=(a>>32) | (b&0xffffffff00000000ULL);
}
static Status compiled_end(Cpu *c,uint64_t bias) {
    if(c->rip!=bias+0x16051f2) return VM_INVALID;
    uint64_t (*x)[2]=c->xmm;
#include "calibration_end.inc"
}
#endif
static Status step(Cpu *c) {
    uint64_t op,x,pc=c->rip;
    TRY(vm_fetch(&mem,pc,0,1,&op));
#ifdef LOADED_TEST
    if(op==0xc4 || op==0xc5) return timer_vector(c);
#endif
    if(op==0xc3) return pop(c,&c->rip);
    if(op==0x55) {TRY(push(c,c->rbp)); c->rip++; return VM_OK;}
    if(op==0x5b) {TRY(pop(c,&c->rbx)); c->rip++; return VM_OK;}
    if(op==0x5d) {TRY(pop(c,&c->rbp)); c->rip++; return VM_OK;}
    if(op==0xe9) {
        TRY(vm_fetch(&mem,pc,1,4,&x));
        c->rip=pc+5+(int32_t)x;
        return VM_OK;
    }
    if(op==0xe8 || op==0xb8) {
        TRY(vm_fetch(&mem,pc,1,4,&x));
        if(op==0xe8) {
            TRY(push(c,pc+5));
            c->rip=pc+5+(int32_t)x;
        } else {c->rax=x; c->rip+=5;}
        return VM_OK;
    }
    TRY(vm_fetch(&mem,pc,1,1,&x));
    if(op==0x41 && x==0x5e) {TRY(pop(c,&c->r14)); c->rip+=2; return VM_OK;}
    if(op==0x53 || op==0x50) {
        TRY(push(c,op==0x53?c->rbx:c->rax));
        c->rip++;
        return VM_OK;
    }
    if(op==0x41 && (x==0x57 || x==0x56)) {
        TRY(push(c,x==0x57?c->r15:c->r14));
        c->rip+=2;
        return VM_OK;
    }
    if(op==0xeb || op==0x73) {
        c->rip=pc+2+((op==0xeb || !c->cf)?(int8_t)x:0);
        return VM_OK;
    }
    if(op==0xff && x==0xd0) {
        uint64_t byte;
        TRY(vm_fetch(&mem,c->rax,0,1,&byte));
        TRY(push(c,pc+2));
        c->rip=c->rax;
        return VM_OK;
    }
    if(op==0x74 || op==0x75) {
        c->rip=pc+2+((c->zf==(op==0x74))?(int8_t)x:0);
        return VM_OK;
    }
    if(op==0x80 && x==0x3d) {
        uint64_t d,imm,value;
        TRY(vm_fetch(&mem,pc,2,4,&d));
        TRY(vm_fetch(&mem,pc,6,1,&imm));
        TRY(vm_read(&mem,pc+7+(int32_t)d,0,1,&value));
        c->zf=value==imm; c->cf=value<imm; c->rip+=7;
        return VM_OK;
    }
    if(op==0xc6 && x==5) {
        uint64_t d,imm;
        TRY(vm_fetch(&mem,pc,2,4,&d));
        TRY(vm_fetch(&mem,pc,6,1,&imm));
        TRY(vm_write(&mem,pc+7+(int32_t)d,0,1,imm));
        c->rip+=7;
        return VM_OK;
    }
    if((op==0x84 || op==0x85) && x==0xc0) {
        c->zf=op==0x84 ? !(uint8_t)c->rax : !(uint32_t)c->rax;
        c->cf=0; c->rip+=2; return VM_OK;
    }
    if(op==0x41 && x==0xb8) {
        TRY(vm_fetch(&mem,pc,2,4,&c->r8));
        c->rip+=6; return VM_OK;
    }
    if(op==0x31 && (x==0xdb || x==0xd2 || x==0xc9)) {
        if(x==0xdb) c->rbx=0;
        else if(x==0xd2) c->rdx=0;
        else c->rcx=0;
        c->zf=1; c->cf=0; c->rip+=2; return VM_OK;
    }
    if(op==0x31 && x==0xc0) {c->rax=0; c->zf=1; c->rip+=2; return VM_OK;}
    uint64_t mod;
    TRY(vm_fetch(&mem,pc,2,1,&mod));
    if(op==0x48 && mod==5 && (x==0x2b || x==0x89)) {
        uint64_t d,v;
        TRY(vm_fetch(&mem,pc,3,4,&d));
        uint64_t addr=pc+7+(int32_t)d;
        if(x==0x89) {
            TRY(vm_write(&mem,addr,0,8,c->rax));
        } else {
            TRY(vm_read(&mem,addr,0,8,&v));
            c->cf=c->rax<v; c->rax-=v; c->zf=!c->rax;
        }
        c->rip+=7;
        return VM_OK;
    }
    if(op==0x0f && x==0xb6 && mod==5) {
        uint64_t d;
        TRY(vm_fetch(&mem,pc,3,4,&d));
        TRY(vm_read(&mem,pc+7+(int32_t)d,0,1,&c->rax));
        c->rip+=7; return VM_OK;
    }
    if(op==0x49 && x==0x8d && mod==0x3c) {
        uint64_t sib;
        TRY(vm_fetch(&mem,pc,3,1,&sib));
        if(sib!=0x1e) return VM_INVALID;
        c->rdi=c->r14+c->rbx; c->rip+=4; return VM_OK;
    }
    if(op==0x48 && x==0x8d && mod==0x7b) {
        uint64_t d;
        TRY(vm_fetch(&mem,pc,3,1,&d));
        c->rdi=c->rbx+(int8_t)d; c->rip+=4; return VM_OK;
    }
    if(op==0x48 && x==0xc7 && mod==3) {
        uint64_t imm;
        TRY(vm_fetch(&mem,pc,3,4,&imm));
        TRY(vm_write(&mem,c->rbx,0,8,(uint64_t)(int32_t)imm));
        c->rip+=7; return VM_OK;
    }
    if(op==0x48 && x==0x81 && mod==0xfb) {
        uint64_t imm;
        TRY(vm_fetch(&mem,pc,3,4,&imm));
        uint64_t rhs=(uint64_t)(int32_t)imm;
        c->zf=c->rbx==rhs; c->cf=c->rbx<rhs; c->rip+=7; return VM_OK;
    }
    if(op==0x48 && x==0x83 && mod==0xc3) {
        uint64_t imm,old=c->rbx;
        TRY(vm_fetch(&mem,pc,3,1,&imm));
        c->rbx+=(int8_t)imm; c->cf=c->rbx<old; c->zf=!c->rbx;
        c->rip+=4; return VM_OK;
    }
    if(op==0x48 && x==0x83 && mod==0xc7) {
        uint64_t raw,old=c->rdi;
        TRY(vm_fetch(&mem,pc,3,1,&raw));
        c->rdi+=(int8_t)raw; c->cf=c->rdi<old; c->zf=!c->rdi;
        c->rip+=4; return VM_OK;
    }
    if(op==0x48 && x==0x8b && (mod==0x7f || mod==0x47)) {
        uint64_t d;
        TRY(vm_fetch(&mem,pc,3,1,&d));
        if(d>=128) return VM_INVALID;
        TRY(vm_read(&mem,c->rdi,d,8,mod==0x7f?&c->rdi:&c->rax));
        c->rip+=4;
        return VM_OK;
    }
    if(op==0x4c && x==0x8d && mod==0x7f) {
        uint64_t d;
        TRY(vm_fetch(&mem,pc,3,1,&d));
        c->r15=c->rdi+(int8_t)d;
        c->rip+=4;
        return VM_OK;
    }
    if((op==0x48 && x==0x8d && (mod==0x3d || mod==0x1d)) ||
       (op==0x4c && x==0x8d && mod==0x35) ||
       (op==0x48 && x==0x3b && mod==0x1d)) {
        uint64_t disp;
        TRY(vm_fetch(&mem,pc,3,4,&disp));
        uint64_t addr=pc+7+(int32_t)disp;
        if(x==0x3b) {
            uint64_t rhs;
            TRY(vm_read(&mem,addr,0,8,&rhs));
            c->cf=c->rbx<rhs; c->zf=c->rbx==rhs;
        } else if(mod==0x3d) c->rdi=addr;
        else if(mod==0x35) c->r14=addr;
        else c->rbx=addr;
        c->rip+=7;
        return VM_OK;
    }
    if(op==0x48 && x==0x83 && mod==0xf8) {
        uint64_t raw;
        TRY(vm_fetch(&mem,pc,3,1,&raw));
        uint64_t rhs=(uint64_t)(int8_t)raw;
        c->cf=c->rax<rhs; c->zf=c->rax==rhs;
        c->rip+=4;
        return VM_OK;
    }
    if(op==0x48 && x==0x89 && mod==0xfb) c->rbx=c->rdi;
    else if(op==0x4c && x==0x89 && mod==0xf6) c->rsi=c->r14;
    else if(op==0x45 && x==0x31 && mod==0xc9) {c->r9=0; c->zf=1; c->cf=0;}
    else if(op==0x48 && x==0x89 && mod==0xdf) c->rdi=c->rbx;
    else if(op==0x48 && x==0x8b && mod==0x03) {
        TRY(vm_read(&mem,c->rbx,0,8,&c->rax));
    }
    else if(op==0x44 && x==0x8b && mod==0x37) {
        TRY(vm_read(&mem,c->rdi,0,4,&c->r14));
    }
    else if(op==0x48 && x==0x89 && mod==0xf3) c->rbx=c->rsi;
    else if(op==0x48 && x==0x89 && mod==0xe5) c->rbp=c->rsp;
    else if(op==0x48 && x==0x89 && mod==0xc1) c->rcx=c->rax;
    else if(op==0x48 && x==0x85 && mod==0xff) c->zf=!c->rdi;
    else if(op==0x48 && x==0x85 && mod==0xc0) c->zf=!c->rax;
    else if(op==0x48 && x==0x85 && mod==0xc9) c->zf=!c->rcx;
    else if(op==0x0f && (x==0x94 || x==0x95) && mod==0xc0)
        c->rax=(c->rax & ~255ULL) | (x==0x94?c->zf:!c->zf);
#ifdef LOADED_TEST
    else return calibration_step(c,pc);
#else
    else return VM_INVALID;
#endif
    c->rip+=3;
    return VM_OK;
}
#define CHECK(x) do {if(!(x)) return __LINE__;} while(0)
#ifdef LOADED_TEST
#include "objects.h"
#ifndef BOOT_DEMO
#include "pool.h"
#endif
#endif
#define CALLER(i,a,b,r) [i]={a,b},
static const struct { unsigned ptr,field; } fields[]={
#include "calls.inc"
};
static const uint64_t pcs[]={
#include "stack_pc.inc"
};
#ifdef LOADED_TEST
int stack_loaded(const Memory *image,uint64_t bias) {
    /* Copia somente os descritores. Os segmentos pertencem ao carregador. */
    mem=*image;
#else
int main(void) {
    const uint64_t bias=0x100000000ULL;
#define SLICE(addr,...) do {static uint8_t bytes[]={__VA_ARGS__}; CHECK(vm_segment(&mem,bias+addr,bytes,sizeof bytes,VM_X)==VM_OK);} while(0);
#include "stack_data.inc"
#endif
    const uint64_t ret=0xabcdefULL;
    Arena arena;
    uint64_t a,b,unused=17;
    CHECK(arena_init(&arena,&mem,0x200000003ULL,heap,sizeof heap)==VM_OK);
    CHECK(arena_alloc(&arena,256,16,&a)==VM_OK && !(a&15));
    CHECK(arena_alloc(&arena,256,64,&b)==VM_OK && !(b&63) && b>=a+256);
    #ifndef BOOT_DEMO
    size_t before=arena.used;
    CHECK(arena_alloc(&arena,1,3,&unused)==VM_INVALID);
    CHECK(arena_alloc(&arena,SIZE_MAX,8,&unused)==VM_FULL);
    CHECK(arena.used==before && unused==17);
    CHECK(arena_alloc(&arena,arena.size-arena.used,1,&unused)==VM_OK);
    CHECK(arena_alloc(&arena,1,1,&unused)==VM_FULL);
    #else
    (void)unused;
    #endif
    CHECK(vm_segment(&mem,low,stack,sizeof stack,VM_R|VM_W)==VM_OK);
    #ifndef BOOT_DEMO
    Cpu probe={.rsp=low,.rip=low};
    CHECK(push(&probe,1)==VM_RANGE && probe.rsp==low);
    probe.rsp=top;
    CHECK(pop(&probe,&probe.rax)==VM_RANGE && probe.rsp==top);
    CHECK(step(&probe)==VM_DENIED);
    #endif
#ifdef LOADED_TEST
    /* Argumentos sintéticos e marcador de callback, sem ponteiro nativo. */
    CHECK(vm_write(&mem,a,0,4,2)==VM_OK);
    const uint64_t marker=0xfeed0000ULL;
    Cpu start={.rip=bias+0x80,.rsp=top,.rdi=a,.rsi=marker,.r14=14,.r15=15};
    for(unsigned n=0;n<10;n++) CHECK(step(&start)==VM_OK);
    CHECK(start.rip==bias+0x5252c20 && start.rsp==top-48);
    CHECK(start.r14==2 && start.r15==a+8 && start.rbx==marker && start.rbp==top-8);
    uint64_t saved,op,disp;
    CHECK(vm_read(&mem,start.rsp,0,8,&saved)==VM_OK && saved==bias+0x99);
    CHECK(vm_fetch(&mem,start.rip,0,2,&op)==VM_OK && op==0x25ff);
    CHECK(vm_fetch(&mem,start.rip,2,4,&disp)==VM_OK);
    CHECK(start.rip+6+(int32_t)disp==bias+0x72a9aa0);
#ifdef BOOT_DEMO
    printf("  03   Entrada            0x80 → _init_env\n");
#else
    printf("PLT_SLOT=0x%llx\n",(unsigned long long)(start.rip+6+(int32_t)disp-bias));
#endif
    Startup rt={0};
    CHECK(dispatch(&start,&rt,bias)==VM_OK && rt.args==a && start.rip==bias+0x99);
    for(unsigned i=0;i<2;i++) {
        CHECK(step(&start)==VM_OK);
        CHECK(step(&start)==VM_OK);
        CHECK(dispatch(&start,&rt,bias)==VM_OK && rt.count==i+1);
    }
    CHECK(rt.callbacks[0]==marker && rt.callbacks[1]==bias+0x5257dc0);
    CHECK(start.rip==bias+0xad && start.rsp==top-40);
    CHECK(step(&start)==VM_OK && start.rip==bias+0x20);
    for(unsigned n=0;n<32 && start.rip!=bias+0x72;n++) CHECK(step(&start)==VM_OK);
    CHECK(start.rip==bias+0x72 && start.rbx==bias+0x72b13e0);
    CHECK(start.rax==bias+0x1607b20);
    CHECK(step(&start)==VM_OK && start.rip==bias+0x1607b20);
    CHECK(vm_read(&mem,start.rsp,0,8,&saved)==VM_OK && saved==bias+0x74);
#ifdef BOOT_DEMO
    puts("  04   libc simulada      Dois registros atexit • 0x1607B20");
#else
    puts("OK: libc simulada, primeira chamada indireta para 0x1607b20");
#endif
    const uint64_t flag=bias+0x79e3930,guard=flag+8;
    Cpu repeat=start;
    uint8_t repeat_stack[sizeof stack];
    __builtin_memcpy(repeat_stack,stack,sizeof stack);
    CHECK(vm_read(&mem,flag,0,1,&saved)==VM_OK && !saved);
    CHECK(vm_read(&mem,guard,0,1,&saved)==VM_OK && !saved);
    for(unsigned i=0;i<20 && start.rip!=bias+0x5252c60;i++) CHECK(step(&start)==VM_OK);
    CHECK(start.rip==bias+0x5252c60 && start.rdi==guard);
    CHECK(vm_read(&mem,flag,0,1,&saved)==VM_OK && saved==1);
    CHECK(dispatch(&start,&rt,bias)==VM_OK && rt.guard==guard && start.rax==1);
    for(unsigned i=0;i<48 && start.rip!=bias+0x5253960;i++) CHECK(step(&start)==VM_OK);
    CHECK(start.rip==bias+0x5253960);
    CHECK(vm_fetch(&mem,start.rip,0,2,&op)==VM_OK && op==0x25ff);
    CHECK(vm_fetch(&mem,start.rip,2,4,&disp)==VM_OK);
    CHECK(start.rip+6+(int32_t)disp==bias+SEMA_SLOT);
    CHECK(start.rdi==bias+0x79e2120 && start.rsi==bias+0x743d82f);
    CHECK(!start.rdx && !start.rcx && start.r8==0x7fffffff && !start.r9);
    for(unsigned n=0;n<15000 && start.rip!=bias+0x1607ac6;n++) {
        if(start.rip==bias+0x5253960) {
            CHECK(dispatch(&start,&rt,bias)==VM_OK && start.rax==0);
        } else CHECK(step(&start)==VM_OK);
    }
    CHECK(start.rip==bias+0x1607ac6 && rt.sems.used==514);
    for(unsigned i=0;i<257;i++) {
        uint64_t base=bias+0x79e2118+24*i;
        CHECK(vm_read(&mem,base,0,8,&saved)==VM_OK && saved==0);
        for(unsigned j=0;j<2;j++) {
            unsigned idx=i*2+j;
            CHECK(vm_read(&mem,base,8+8*j,8,&saved)==VM_OK && saved==idx+1);
            CHECK(rt.sems.items[idx].value==0 && rt.sems.items[idx].limit==INT32_MAX);
        }
    }
    CHECK(step(&start)==VM_OK && start.rip==bias+0x1607330);
    CHECK(vm_read(&mem,start.rsp,0,8,&saved)==VM_OK && saved==bias+0x1607acb);
#ifdef BOOT_DEMO
    puts("  05   Sincronização      514 semáforos virtuais");
#else
    puts("OK: 257 pares de semaforos virtuais, destino 0x1607330");
#endif
    /* Repete o trecho com frequências sintéticas. O último caso fica ativo. */
    Cpu timer_entry=start;
    const uint64_t rates[]={1,1000000,0xffffffffULL,0x100000001ULL,
                            0x20000000000001ULL,UINT64_MAX,1000000000};
    uint64_t initial_ticks;
    CHECK(vm_read(&mem,bias,0x79e20f0,8,&initial_ticks)==VM_OK);
#ifdef BOOT_DEMO
    const unsigned first_rate=sizeof rates/sizeof rates[0]-1, first_pass=1;
#else
    const unsigned first_rate=0, first_pass=0;
#endif
    for(unsigned i=first_rate;i<sizeof rates/sizeof rates[0];i++) {
        start=timer_entry;
        rt.hz=rates[i]; rt.ticks=9876543210ULL;
        uint64_t previous=i==0 ? UINT64_MAX : (i+1==sizeof rates/sizeof rates[0]?initial_ticks:123);
        CHECK(vm_write(&mem,bias,0x79e20f0,8,previous)==VM_OK);
        for(unsigned j=0;j<32 && start.rip!=bias+0x1607acb;j++) {
            if(start.rip==bias+0x5253930 || start.rip==bias+0x5253290) {
                CHECK(dispatch(&start,&rt,bias)==VM_OK);
            } else CHECK(step(&start)==VM_OK);
        }
        CHECK(start.rip==bias+0x1607acb && start.rsp==timer_entry.rsp+8);
        CHECK(start.rbp==timer_entry.rbp);
        CHECK(vm_read(&mem,bias,0x79e20f0,8,&saved)==VM_OK && saved==rt.ticks-previous);
        CHECK(vm_read(&mem,bias,0x79e20f8,8,&saved)==VM_OK && saved==rt.hz);
        CHECK(vm_read(&mem,bias,0x79e2100,8,&saved)==VM_OK && saved==as_bits(1.0/(double)rt.hz));
    }
    CHECK(step(&start)==VM_OK && start.rip==bias+0x1605100);
#ifdef BOOT_DEMO
    puts("  06   Relógio simulado   1 GHz • 0x1605100");
#else
    puts("OK: 7 frequencias simuladas, destino 0x1605100");
#endif
    Cpu cal=start;
    uint8_t cal_stack[sizeof stack];
    __builtin_memcpy(cal_stack,stack,sizeof stack);
    uint64_t mode=bias+0x16051ae + 0x5e3867a;
    uint64_t original;
    CHECK(vm_read(&mem,mode,0,1,&original)==VM_OK);
    uint64_t initial=rt.ticks;
    for(unsigned pass=first_pass;pass<2;pass++) {
        __builtin_memcpy(stack,cal_stack,sizeof stack);
        start=cal; rt.ticks=initial; rt.sleeps=0;
        unsigned pauses=0;
        unsigned spin=(original&1)^(pass==0);
        if(!pass || !first_pass) CHECK(vm_write(&mem,mode,0,1,original^(pass==0))==VM_OK);
        for(unsigned n=0;n<2000 && start.rip!=bias+0x16051f2;n++) {
            if(start.rip==bias+0x5253930 || start.rip==bias+0x5253230) {
                CHECK(dispatch(&start,&rt,bias)==VM_OK);
            } else {
                if(start.rip==bias+0x16051a0) {rt.ticks+=500; pauses++;}
                Status status=step(&start);
                if(status!=VM_OK) fprintf(stderr,"Parada %llx (%d)\n",(unsigned long long)(start.rip-bias),status);
                CHECK(status==VM_OK);
            }
        }
        CHECK(start.rip==bias+0x16051f2 && start.r14==10000);
        CHECK(vm_read(&mem,start.rbp-56,0,8,&saved)==VM_OK && saved==100000);
        CHECK(start.r13==(spin?32:16) && start.rax==16000);
        CHECK(pauses==(spin?48:0) && rt.sleeps==(spin?0:16));
#ifndef BOOT_DEMO
        /* Referência inteira independente, com intervalos ao redor dos limites. */
        for(unsigned n=1;n<=4096;n++) {
            Cpu sample=start;
            sample.r13=n;
            sample.rax=16000;
            CHECK(compiled_end(&sample,bias)==VM_OK);
            unsigned ratio=(n*10000u)/16000u, expected=16;
            while(expected<ratio) expected*=2;
            CHECK(vm_read(&mem,mode,0,4,&saved)==VM_OK && saved==expected-1);
        }
        Cpu invalid=start;
        invalid.rax=0;
        CHECK(compiled_end(&invalid,bias)==VM_INVALID);
#endif
        CHECK(compiled_end(&start,bias)==VM_OK);
        CHECK(start.rip==bias+0x1607ad0 && start.rsp==cal.rsp+8);
        CHECK(start.rbp==cal.rbp && start.rbx==cal.rbx && start.r12==cal.r12);
        CHECK(start.r13==cal.r13 && start.r14==cal.r14 && start.r15==cal.r15);
        CHECK(vm_read(&mem,mode,0,4,&saved)==VM_OK && saved==(spin?31:15));
        for(unsigned j=0;j<4;j++) CHECK(step(&start)==VM_OK);
        CHECK(start.rip==bias+0x1cf7570);
#ifndef BOOT_DEMO
        CHECK(verify_objects(start,bias)==0);
#endif
        uint64_t before_objects=start.rsp,back;
        uint8_t object_snapshot[0x10500];
        if(pass==0) for(unsigned j=0;j<sizeof object_snapshot;j++) {
            CHECK(vm_read(&mem,bias+0x7a18400,j,1,&back)==VM_OK);
            object_snapshot[j]=(uint8_t)back;
        }
        CHECK(compiled_objects(&start,bias)==VM_OK);
        CHECK(start.rip==bias+0x205dac0 && start.r12==bias+0x7a1ce00 && start.r13==bias+0x7a1d200);
        CHECK(start.rsp==before_objects-128);
        CHECK(vm_read(&mem,start.rsp,96,8,&back)==VM_OK && back==bias+0x1cf7592);
        CHECK(vm_read(&mem,start.rsp,0,8,&back)==VM_OK && back==bias+0x1f6304b);
        CHECK(vm_read(&mem,start.rsp,32,8,&back)==VM_OK && back==bias+0x1f5f94a);
        CHECK(start.rdi==0x200410000ULL && !start.rsi && !start.rdx);
#ifndef BOOT_DEMO
        CHECK(verify_pool(start,bias)==0);
#endif
        if(pass==0) for(unsigned j=0;j<sizeof object_snapshot;j++)
            CHECK(vm_write(&mem,bias+0x7a18400,j,1,object_snapshot[j])==VM_OK);
#ifdef BOOT_DEMO
        printf("  07   Calibração         41 instruções recompiladas • máscara %llu\n",(unsigned long long)saved);
        puts("  08   Memória            26 blocos recompilados • 2.011 iterações");
        printf("\n  Fim da demonstração em 0x%llX\n",(unsigned long long)(start.rip-bias));
        return 0;
#endif
        printf("OK: 4096 casos, máscara %llu, 26 blocos e destino 0x205DAC0\n",(unsigned long long)saved);
    }
    /* Fluxo alternativo com marca já definida, em outra pilha lógica. */
    __builtin_memcpy(stack,repeat_stack,sizeof stack);
    for(unsigned i=0;i<10 && repeat.rip!=bias+0x74;i++) CHECK(step(&repeat)==VM_OK);
    CHECK(repeat.rip==bias+0x74);
    /* Exercita encerramento separadamente, sem supor que o jogo terminou. */
    Startup test=rt;
    CHECK(model(&test,UINT64_MAX,0)==VM_UNMAPPED);
    CHECK(model(&test,EXIT_SLOT,7)==VM_OK && test.status==7);
    CHECK(next_callback(&test,&saved)==VM_OK && saved==bias+0x5257dc0);
    CHECK(next_callback(&test,&saved)==VM_OK && saved==marker);
    CHECK(next_callback(&test,&saved)==VM_INVALID);
    CHECK(model(&test,ATEXIT_SLOT,marker)==VM_INVALID);
#endif
    unsigned count=sizeof pcs/sizeof pcs[0];
    for(unsigned i=0;i<count;i++) for(unsigned k=0;k<4098;k++) {
        uint64_t value=k==1?0:k>=2 && k<66?1ULL<<(k-2):k*6364136223846793005ULL;
        CHECK(vm_write(&mem,a,fields[i].ptr,8,k?b:0)==VM_OK);
        CHECK(vm_write(&mem,b,fields[i].field,8,value)==VM_OK);
        uint8_t expected;
        CHECK(vm_call(&mem,i,a,&expected)==VM_OK);
        Cpu cpu={.rip=bias+pcs[i],.rsp=top,.rbp=0x987654321ULL,.rdi=a};
        CHECK(push(&cpu,ret)==VM_OK);
        uint64_t min=cpu.rsp;
        for(unsigned n=0;cpu.rip!=ret && n<32;n++) {
            CHECK(step(&cpu)==VM_OK);
            if(cpu.rsp<min) min=cpu.rsp;
        }
        CHECK(cpu.rip==ret && cpu.rsp==top && cpu.rbp==0x987654321ULL);
        CHECK(min==top-(k?24:8));
        CHECK((uint8_t)cpu.rax==expected);
    }
#ifndef FREESTANDING
    printf("OK: %u casos de pilha\n",count*4098);
#endif
    return 0;
}
