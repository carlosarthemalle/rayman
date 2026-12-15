#include "relative.h"
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"Falha na linha %d\n",__LINE__); return 1; } } while(0)
int stack_loaded(const Memory *,uint64_t);
#ifndef BOOT_DEMO
#include "init_trace.h"
#endif
static int inspect(FILE *pkg,Memory *m,uint64_t bias,FILE *layout) {
    uint64_t entry,physical,total=0,zero=0;
    unsigned count;
    REQUIRE(fscanf(layout,"%u %"SCNu64" %"SCNu64,&count,&entry,&physical)==3 && count==5);
    for(unsigned i=0;i<count;i++) {
        uint64_t va,pos,v=0;
        size_t size,mem;
        unsigned flags;
        REQUIRE(fscanf(layout,"%"SCNu64" %"SCNu64" %zu %zu %u",&va,&pos,&size,&mem,&flags)==5);
        REQUIRE(va<=UINT64_MAX-bias && size && size<=mem && mem<=268435456 && pos<=INT64_MAX);
        uint64_t base=bias+va;
        uint8_t *buf=calloc(mem,1);
        REQUIRE(buf);
        if(vm_segment(m,base,buf,mem,flags)!=VM_OK) { free(buf); return 1; }
        REQUIRE(fseek(pkg,(long)pos,SEEK_SET)==0 && fread(buf,1,size,pkg)==size);
        REQUIRE(vm_fetch(m,base,0,1,&v)==((flags&VM_X)?VM_OK:VM_DENIED));
        REQUIRE(vm_read(m,base,0,1,&v)==((flags&VM_R)?VM_OK:VM_DENIED));
        for(size_t j=size;j<mem;j++) REQUIRE(buf[j]==0);
        #ifndef BOOT_DEMO
        uint8_t last=buf[mem-1];
        REQUIRE(vm_write(m,base,mem-1,1,last^255)==((flags&VM_W)?VM_OK:VM_DENIED));
        if(flags&VM_W) {
            REQUIRE(vm_read(m,base,mem-1,1,&v)==VM_OK && v==(unsigned)(last^255));
            REQUIRE(vm_write(m,base,mem-1,1,last)==VM_OK);
        }
        REQUIRE(buf[mem-1]==last);
        #endif
        total+=mem;
        zero+=mem-size;
        #ifndef BOOT_DEMO
        printf("0x%"PRIx64" %zu bytes flags=%u\n",base,mem,flags);
        #endif
    }
    uint64_t v;
    REQUIRE(fseek(pkg,(long)physical,SEEK_SET)==0);
    for(unsigned j=0;j<10;j++) {
        REQUIRE(vm_fetch(m,bias,entry+j,1,&v)==VM_OK);
        REQUIRE((int)v==fgetc(pkg));
    }
    REQUIRE(entry==0x80 && vm_fetch(m,bias,entry,4,&v)==VM_OK && v==0xe5894855);
#ifdef BOOT_DEMO
    printf("  01   Imagem ELF         %u segmentos • %.2f MiB em RAM\n",count,total/1048576.0);
    (void)zero;
#else
    printf("OK: %u segmentos, %"PRIu64" bytes, %"PRIu64" zerados, entrada 0x%"PRIx64"\n",count,total,zero,bias+entry);
#endif
    uint64_t va,n;
    REQUIRE(fscanf(layout,"%"SCNu64" %"SCNu64,&va,&n)==2 && n && n<=SIZE_MAX/sizeof(Rela));
    REQUIRE(va<=UINT64_MAX-bias);
    /* Os metadados pertencem ao carregador, fora das permissões do programa. */
    const uint8_t *table=NULL;
    for(unsigned i=0;i<m->count;i++) {
        const Region *r=&m->regions[i];
        if(!r->flags && bias+va>=r->base && r->size>=n*sizeof(Rela) &&
           bias+va-r->base<=r->size-n*sizeof(Rela))
            table=r->bytes+(bias+va-r->base);
    }
    REQUIRE(table && !relative(m,bias,table,n));
#ifndef BOOT_DEMO
    REQUIRE(trace_startup(m,bias)==0);
#endif
#ifdef BOOT_DEMO
    printf("  02   Relocações         %"PRIu64" endereços verificados\n",n);
#else
    printf("OK: %"PRIu64" relocações relativas verificadas na base 0x%"PRIx64"\n",n,bias);
#endif
    return 0;
}
#ifdef BOOT_DEMO
#include "demo_layout.h"
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    if(argc!=2) return 1;
    FILE *pkg=fopen(argv[1],"rb");
    if(!pkg) {perror("Não foi possível abrir o PKG"); return 1;}
    REQUIRE(fseek(pkg,0,SEEK_END)==0 && ftell(pkg)==PKG_LENGTH);
    FILE *layout=fmemopen(layout_data,sizeof layout_data-1,"r");
    REQUIRE(layout);
    Memory m={0};
    const uint64_t bias=0x100000000ULL;
    int status=inspect(pkg,&m,bias,layout);
    fclose(layout);
    fclose(pkg);
    if(!status) status=stack_loaded(&m,bias);
    for(unsigned i=0;i<m.count;i++) free((void *)m.regions[i].bytes);
    if(status) fprintf(stderr,"Inicialização interrompida. Código %d\n",status);
    return status;
}
#else
int main(int argc,char **argv) {
    if(argc!=3) return 1;
    uint64_t bias=strtoull(argv[2],NULL,10);
    REQUIRE(bias==0x100000000ULL || bias==0x400000000ULL);
    FILE *pkg=fopen(argv[1],"rb");
    if(!pkg) return 1;
    Memory m={0};
    int status=inspect(pkg,&m,bias,stdin);
    if (!status) {
        status=stack_loaded(&m,bias);
        if (!status) {
            /* Retira X apenas da cópia dos descritores. Nenhum byte é modificado. */
            Memory denied=m;
            for(unsigned i=0;i<denied.count;i++) denied.regions[i].flags &= ~VM_X;
            if(stack_loaded(&denied,bias)==0) {
                fprintf(stderr,"Controle negativo falhou\n");
                status=1;
            } else puts("OK: busca de instruções bloqueada sem permissão X");
        }
        if(status) fprintf(stderr,"Falha em stack.c, linha %d\n",status);
    }
    for(unsigned i=0;i<m.count;i++) free((void *)m.regions[i].bytes);
    fclose(pkg);
    return status;
}

#endif
