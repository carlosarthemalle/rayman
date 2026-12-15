#ifndef LAB_PREINIT_H
#define LAB_PREINIT_H
#include "direct_probe.h"
/* Ensaio separado do fluxo normal. Não há acesso à TLS nem à libc do host. */
static int probe_preinit(const Memory *image,uint64_t bias,uint64_t slot) {
    uint8_t data[480],tls[8192]={0},frame[128]={0},link[8]={0};
    const uint64_t guard=0x900000000ULL,thread=guard+0x10000,fp=guard+0x20080;
    const uint64_t table=bias+0x7a422a0;
    Memory local={0};
    uint64_t sample=0x123456789abcde00ULL,v,addr,d,op;
    REQUIRE(vm_map(&local,guard,(const uint8_t *)&sample,8)==VM_OK);
    REQUIRE(vm_segment(&local,slot,link,8,6)==VM_OK);
    REQUIRE(vm_segment(&local,thread-sizeof tls,tls,sizeof tls,6)==VM_OK);
    REQUIRE(vm_segment(&local,fp-sizeof frame,frame,sizeof frame,6)==VM_OK);
    REQUIRE(vm_segment(&local,table,data,sizeof data,6)==VM_OK);
    for(unsigned i=0;i<sizeof data;i++) {
        REQUIRE(vm_read(image,table,i,1,&v)==VM_OK);
        data[i]=(uint8_t)v;
    }
    REQUIRE(vm_write(&local,slot,0,8,guard)==VM_OK);
    REQUIRE(vm_read(&local,slot,0,8,&addr)==VM_OK);
    REQUIRE(vm_read(&local,addr,0,8,&v)==VM_OK && v==sample);
    REQUIRE(vm_write(&local,fp-48,0,8,v)==VM_OK);
    REQUIRE(vm_read(&local,fp-48,0,8,&v)==VM_OK && v==sample);
    REQUIRE(vm_write(&local,guard,0,8,0)==VM_DENIED);
    REQUIRE(vm_read(image,bias,0x72a9700,8,&v)==VM_OK && !v);
    REQUIRE(vm_fetch(image,bias,0x205dd6a,2,&op)==VM_OK && op==0x0574);
    REQUIRE(vm_fetch(image,bias,0x205dd71,8,&op)==VM_OK && op==0x25048b4864ULL);
    REQUIRE(vm_fetch(image,bias,0x205dd79,1,&op)==VM_OK && op==0);
    REQUIRE(vm_fetch(image,bias,0x205dd7d,4,&d)==VM_OK);
    addr=thread+(int32_t)d;
    REQUIRE(addr==thread-6603);
    REQUIRE(vm_read(&local,table,72,4,&v)==VM_OK && v==0);
#include "preinit.inc"
    const uint32_t sizes[]={1048576,65536,524288,65536};
    for(unsigned i=0;i<4;i++) {
        REQUIRE(vm_read(&local,table,72+80*i,4,&v)==VM_OK && v==sizes[i]);
        REQUIRE(vm_read(&local,table,40+80*i,8,&v)==VM_OK && v==(0x2000000000ULL+i*0x1000000000ULL));
    }
    REQUIRE(vm_fetch(image,bias,0x205dea3,2,&op)==VM_OK && op==0x00c6);
    REQUIRE(vm_fetch(image,bias,0x205dea5,1,&v)==VM_OK && v==1);
    REQUIRE(vm_write(&local,addr,0,1,v)==VM_OK);
    REQUIRE(vm_read(&local,addr,0,1,&v)==VM_OK && v==1);
    REQUIRE(vm_read(&local,table,56,8,&v)==VM_OK && !v);
    REQUIRE(vm_fetch(image,bias,0x205dea6,1,&op)==VM_OK && op==0xe8);
    REQUIRE(vm_fetch(image,bias,0x205dea7,4,&d)==VM_OK);
    uint64_t target=bias+0x205deab+(int32_t)d;
    REQUIRE(vm_fetch(image,target,0,2,&op)==VM_OK && op==0x25ff);
    REQUIRE(vm_fetch(image,target,2,4,&d)==VM_OK && target+6+(int32_t)d==bias+DIRECT_SIZE_SLOT);
    REQUIRE(vm_read(image,slot,0,8,&v)==VM_OK && !v);
    REQUIRE(vm_read(image,table,72,4,&v)==VM_OK && !v);
    REQUIRE(!check_layout(image,bias));
    for(unsigned gib=4;gib<=12;gib+=4) REQUIRE(!check_profile(&local,table,gib));
    REQUIRE(vm_read(&local,table,56,8,&v)==VM_OK && !v);
    REQUIRE(vm_read(image,table,72,4,&v)==VM_OK && !v);
    return 0;
}
#endif
