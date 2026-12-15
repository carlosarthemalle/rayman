#ifndef LAB_INIT_TRACE_H
#define LAB_INIT_TRACE_H
#include "preinit.h"
/* Sonda isolada: não altera a imagem nem injeta uma ordem de inicialização. */
static int trace_startup(const Memory *m,uint64_t bias) {
    uint64_t v,op,d;
    const uint64_t pool=bias+0x7a422c0;
    REQUIRE(vm_read(m,bias,0x72ada10,8,&v)==VM_OK && v==bias+0x205e3e0);
    uint64_t pc=v+4;
    for(unsigned i=0;i<5;i++) {
        REQUIRE(vm_fetch(m,pc,0,4,&op)==VM_OK && (op&0xffffff)==0x3d8d48);
        REQUIRE(vm_fetch(m,pc,3,4,&d)==VM_OK && pc+7+(int32_t)d==pool+80*i);
        pc+=7;
        if(i==4) {
            REQUIRE(vm_fetch(m,pc,0,1,&op)==VM_OK && op==0x5d);
            pc++;
        }
        REQUIRE(vm_fetch(m,pc,0,1,&op)==VM_OK && op==(i==4?0xe9:0xe8));
        REQUIRE(vm_fetch(m,pc,1,4,&d)==VM_OK && pc+5+(int32_t)d==bias+0x16042b0);
        pc+=5;
    }
    REQUIRE(vm_fetch(m,bias,0x16042b0,4,&op)==VM_OK && (op&65535)==0x07c7);
    REQUIRE(vm_fetch(m,bias,0x16042b2,4,&v)==VM_OK && v==0x7ff00);
    REQUIRE(vm_fetch(m,bias,0x16042b6,1,&op)==VM_OK && op==0xc3);
    puts("0x205E3E0: cinco escritas de 32 bits no início dos registros. Nenhuma no contador +40.");
    uint64_t param,callbacks,entry;
    REQUIRE(vm_read(m,bias,0x72b1438,8,&param)==VM_OK && param==bias+0x6680020);
    REQUIRE(vm_read(m,param,48,8,&callbacks)==VM_OK && callbacks==bias+0x6680128);
    REQUIRE(vm_read(m,callbacks,16,8,&entry)==VM_OK && entry==bias+0x5010);
    REQUIRE(vm_fetch(m,entry,0,1,&op)==VM_OK && op==0xbf);
    REQUIRE(vm_fetch(m,entry,1,4,&v)==VM_OK && v==160);
    REQUIRE(vm_fetch(m,entry,5,1,&op)==VM_OK && op==0xe9);
    REQUIRE(vm_fetch(m,entry,6,4,&d)==VM_OK);
    pc=entry+10+(int32_t)d;
    REQUIRE(pc==bias+0x205dd40);
    REQUIRE(vm_fetch(m,pc,17,4,&op)==VM_OK && (op&0xffffff)==0x358b4c);
    REQUIRE(vm_fetch(m,pc,20,4,&d)==VM_OK);
    uint64_t slot=pc+24+(int32_t)d;
    REQUIRE(slot==bias+GUARD_DATA && vm_read(m,slot,0,8,&v)==VM_OK && !v);
    REQUIRE(vm_fetch(m,pc,35,2,&op)==VM_OK && op==0x8b49);
    REQUIRE(vm_fetch(m,pc,37,1,&op)==VM_OK && op==0x06);
    puts("Parâmetros -> 0x5010 -> 0x205DD40: __stack_chk_guard pendente antes da leitura em 0x205DD63.");
    return probe_preinit(m,bias,slot);
}
#endif
