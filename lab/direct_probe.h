#ifndef LAB_DIRECT_PROBE_H
#define LAB_DIRECT_PROBE_H
/* Modelo isolado das escritas observadas. Somente os metadados têm RAM local. */
static int check_plt(const Memory *m,uint64_t bias,uint64_t pc,uint64_t slot) {
    uint64_t op,d;
    REQUIRE(vm_fetch(m,bias,pc,1,&op)==VM_OK && op==0xe8);
    REQUIRE(vm_fetch(m,bias,pc+1,4,&d)==VM_OK);
    uint64_t target=bias+pc+5+(int32_t)d;
    REQUIRE(vm_fetch(m,target,0,2,&op)==VM_OK && op==0x25ff);
    REQUIRE(vm_fetch(m,target,2,4,&d)==VM_OK && target+6+(int32_t)d==bias+slot);
    return 0;
}

static int check_layout(const Memory *m,uint64_t bias) {
    REQUIRE(!check_plt(m,bias,0x205deef,DIRECT_SIZE_SLOT));
    REQUIRE(!check_plt(m,bias,0x205df12,DIRECT_ALLOC_SLOT));
    REQUIRE(!check_plt(m,bias,0x205df4a,DIRECT_MAP_SLOT));
    const unsigned after[]={0x205df88,0x205dfc4,0x205dfdb,0x205dff7};
    const unsigned lea[]={0x205df6e,0x205df9f,0x205dfc4,0x205dfa9};
    uint64_t d,v;
    for(unsigned i=0;i<4;i++) {
        REQUIRE(vm_fetch(m,bias,after[i]-5,1,&v)==VM_OK && v==0xe8);
        REQUIRE(vm_fetch(m,bias,after[i]-4,4,&d)==VM_OK);
        REQUIRE(after[i]+(int32_t)d==0x205ce00);
        REQUIRE(vm_fetch(m,bias,lea[i]+3,4,&d)==VM_OK);
        REQUIRE(lea[i]+7+(int32_t)d==0x7a422c0+80*((i+1)%4));
    }
    REQUIRE(vm_fetch(m,bias,0x205ce36,4,&v)==VM_OK && v==0x18478948);
    REQUIRE(vm_fetch(m,bias,0x205deae,4,&v)==VM_OK && v==0xf9300000);
    REQUIRE(vm_fetch(m,bias,0x205deb4,8,&v)==VM_OK && v==0xfff000fff000fff1ULL);
    return 0;
}

static Status direct_size(uint64_t bytes,uint64_t *pages,uint64_t *length) {
    if(bytes<0x6d00000 || bytes>(1ULL<<36)) return VM_RANGE;
    __uint128_t product=(__uint128_t)(bytes-0x6d00000)*0xfff000fff000fff1ULL;
    *pages=(uint64_t)(product>>80);
    *length=(*pages*16+0xd0ffff)&~65535ULL;
    return VM_OK;
}

/* Reproduz o prefixo de 0x205CE00, sem presumir o sucesso das chamadas seguintes. */
static Status setup_ranges(Memory *m,uint64_t record,uint64_t pages,uint64_t *cursor,uint64_t end) {
    uint64_t n;
    Status status=vm_read(m,record,40,4,&n);
    if(status!=VM_OK) return status;
    if(!n || n>INT32_MAX || pages>INT32_MAX || *cursor>end ||
       8*n+4*pages>end-*cursor) return VM_RANGE;
    const unsigned fields[]={24,32,48};
    for(unsigned i=0;i<3;i++) {
        uint64_t len=4*(i==2?pages:n);
        status=vm_write(m,record,fields[i],8,*cursor);
        if(status!=VM_OK) return status;
        status=vm_fill(m,*cursor,i==1?255:0,len);
        if(status!=VM_OK) return status;
        if(!i) {
            status=vm_write(m,*cursor,0,4,0-n);
            if(status!=VM_OK) return status;
        }
        *cursor+=len;
    }
    return VM_OK;
}

/* Caso isolado: primeira faixa livre. Não implementa busca em tabelas fragmentadas. */
static Status split_first(Memory *m,uint64_t pool,uint64_t bytes,uint64_t *result) {
    uint64_t n,ptr,tag,start;
    if(!bytes || bytes%65536 || bytes/65536>INT32_MAX) return VM_INVALID;
    if(vm_read(m,pool,40,4,&n)!=VM_OK || vm_read(m,pool,24,8,&ptr)!=VM_OK ||
       vm_read(m,pool,8,8,&start)!=VM_OK || vm_read(m,ptr,0,4,&tag)!=VM_OK) return VM_UNMAPPED;
    if(!n || n>INT32_MAX || tag!=(uint32_t)(0-n)) return VM_INVALID;
    uint64_t blocks=bytes>>16;
    if(blocks>n) return VM_FULL;
    if(blocks<n && vm_write(m,ptr,4*blocks,4,blocks-n)!=VM_OK) return VM_RANGE;
    if(vm_write(m,ptr,0,4,blocks)!=VM_OK) return VM_RANGE;
    *result=start;
    return VM_OK;
}

static int check_profile(const Memory *src,uint64_t table,unsigned gib) {
    const uint64_t bytes=(uint64_t)gib<<30,base=0x6000000000ULL;
    uint64_t pages,length,val;
    REQUIRE(direct_size(bytes,&pages,&length)==VM_OK);
    REQUIRE(pages==(bytes-0x6d00000)/65552);
    REQUIRE(length%65536==0 && length>=0xd00000+16*pages);
    uint8_t regs[480];
    for(unsigned i=0;i<sizeof regs;i++) {
        REQUIRE(vm_read(src,table,i,1,&val)==VM_OK);
        regs[i]=(uint8_t)val;
    }
    Memory m={0};
    REQUIRE(vm_segment(&m,table,regs,sizeof regs,VM_R|VM_W)==VM_OK);
    uint8_t *buffer=malloc(length);
    REQUIRE(buffer);
    memset(buffer,0x5a,length);
    REQUIRE(vm_segment(&m,base,buffer,length,VM_R|VM_W)==VM_OK);
    uint64_t cursor=base,pool=table+32;
    REQUIRE(setup_ranges(&m,pool,pages,&cursor,base+8)==VM_RANGE && cursor==base);
    for(unsigned i=0;i<4;i++) {
        uint64_t r=pool+80*((i+1)%4),n,first=cursor;
        REQUIRE(setup_ranges(&m,r,pages,&cursor,base+length)==VM_OK);
        REQUIRE(vm_read(&m,r,40,4,&n)==VM_OK);
        REQUIRE(vm_read(&m,r,24,8,&val)==VM_OK && val==first);
        REQUIRE(vm_read(&m,r,32,8,&val)==VM_OK && val==first+4*n);
        REQUIRE(vm_read(&m,r,48,8,&val)==VM_OK && val==first+8*n);
        REQUIRE(vm_read(&m,first,0,4,&val)==VM_OK && val==(uint32_t)(0-n));
        for(uint64_t j=4;j<cursor-first;j++)
            REQUIRE(buffer[first-base+j]==(j>=4*n && j<8*n?255:0));
    }
    REQUIRE(cursor==base+0xd00000+16*pages);
    for(uint64_t i=cursor-base;i<length;i++) REQUIRE(buffer[i]==0x5a);
    uint64_t first;
    REQUIRE(vm_read(&m,pool,24,8,&first)==VM_OK);
    REQUIRE(vm_read(&m,first,0,4,&val)==VM_OK && val==0xfff00000);
    uint64_t address=0;
    REQUIRE(split_first(&m,pool,0x1000000000ULL+65536,&address)==VM_FULL);
    REQUIRE(split_first(&m,pool,1,&address)==VM_INVALID && !address);
    REQUIRE(vm_read(&m,first,0,4,&val)==VM_OK && val==0xfff00000);
    REQUIRE(split_first(&m,pool,0x200410000ULL,&address)==VM_OK && address==0x2000000000ULL);
    uint64_t busy,rest;
    REQUIRE(vm_read(&m,first,0,4,&busy)==VM_OK && busy==131137);
    REQUIRE(vm_read(&m,first,busy*4,4,&rest)==VM_OK);
    REQUIRE((uint32_t)(0-rest)+busy==1048576);
    REQUIRE(vm_read(&m,first,4*busy-4,4,&val)==VM_OK && !val);
    REQUIRE(vm_read(&m,first,4*busy+4,4,&val)==VM_OK && !val);
    printf("Perfil %u GiB: %llu bytes de metadados, ponteiro +24 = 0x%llx\n",
           gib,(unsigned long long)length,(unsigned long long)first);
    free(buffer);
    return 0;
}
#endif
