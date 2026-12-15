#include "sema.h"
#define CHECK(x) do {if(!(x)) return __LINE__;} while(0)
#ifndef FREESTANDING
#include <stdio.h>
#endif
int main(void) {
    static Memory m={0};
    static Semaphores p={0};
    uint8_t buf[16]={0};
    uint64_t id;
    CHECK(vm_segment(&m,256,buf,sizeof buf,VM_R|VM_W)==VM_OK);
    CHECK(vm_map(&m,512,buf,sizeof buf)==VM_OK);
    CHECK(sem_create_virtual(&p,&m,512,0,1)==VM_DENIED);
    CHECK(sem_create_virtual(&p,&m,265,0,1)==VM_RANGE);
    CHECK(sem_create_virtual(&p,&m,256,2,1)==VM_INVALID);
    CHECK(sem_create_virtual(&p,&m,256,0,0)==VM_INVALID);
    CHECK(p.used==0);
    CHECK(sem_create_virtual(&p,&m,256,0,INT32_MAX)==VM_OK);
    CHECK(vm_read(&m,256,0,8,&id)==VM_OK && id==1);
    CHECK(sem_change(&p,id,1,0)==SEM_WOULD_BLOCK);
    CHECK(sem_change(&p,id,INT32_MAX,1)==SEM_OK);
    CHECK(sem_change(&p,id,1,1)==SEM_LIMIT);
    CHECK(sem_change(&p,id,INT32_MAX,0)==SEM_OK);
    CHECK(sem_change(&p,id,0,1)==SEM_BAD);
    CHECK(sem_change(&p,0,1,0)==SEM_BAD);
    CHECK(sem_change(&p,2,1,0)==SEM_BAD);
    for(unsigned i=1;i<SEMA_CAPACITY;i++)
        CHECK(sem_create_virtual(&p,&m,264,1,2)==VM_OK);
    CHECK(sem_create_virtual(&p,&m,256,0,1)==VM_FULL);
    CHECK(vm_read(&m,256,0,8,&id)==VM_OK && id==1);
    CHECK(p.items[0].value==0 && p.items[1].value==1);
#ifndef FREESTANDING
    puts("OK: semaforos virtuais");
#endif
    return 0;
}
