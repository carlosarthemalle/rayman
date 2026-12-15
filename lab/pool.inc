/* Gerado por compile_pool.py */
case 0x16042e0:
        /* 0x16042e0 */ TRY(vm_read(&mem,c->rdi,0,4,&c->rax));
        /* 0x16042e2 */ c->zf=!(uint8_t)c->rax; c->cf=0;
        /* 0x16042e4 */ c->rip=bias+(c->zf ? 0x16042e6 : 0x16042f2);
        break;
case 0x16042e6:
        /* 0x16042e6 */ c->rcx=(uint32_t)c->rax;
        /* 0x16042e8 */ c->rcx=(uint32_t)c->rcx|1; c->zf=c->cf=0;
        /* 0x16042eb */ TRY(pool_cas(c,c->rdi,c->rcx));
        /* 0x16042ef */ c->rip=bias+(c->zf ? 0x16042f1 : 0x16042e0);
        break;
case 0x16042f1:
        /* 0x16042f1 */ TRY(pop(c,&c->rip));
        break;
case 0x205dac0:
        /* 0x205dac0 */ TRY(push(c,c->rbp));
        /* 0x205dac1 */ c->rbp=c->rsp;
        /* 0x205dac4 */ TRY(push(c,c->r15));
        /* 0x205dac6 */ TRY(push(c,c->r14));
        /* 0x205dac8 */ TRY(push(c,c->r12));
        /* 0x205daca */ TRY(push(c,c->rbx));
        /* 0x205dacb */ c->rax=(uint32_t)c->rsi;
        /* 0x205dacd */ c->r12=bias+0x7a422c0;
        /* 0x205dad4 */ c->r14=c->rdi;
        /* 0x205dad7 */ c->r15=5*c->rax;
        /* 0x205dadb */ c->r15<<=4;
        /* 0x205dadf */ c->rbx=c->r12+c->r15;
        /* 0x205dae3 */ c->rdi=c->rbx;
        /* 0x205dae6 */ TRY(push(c,bias+0x205daeb)); c->rip=bias+0x16042e0;
        break;
case 0x205daeb:
        /* 0x205daeb */ TRY(vm_read(&mem,c->r12+c->r15,40,4,&c->rdx));
        /* 0x205daf0 */ c->zf=!(uint32_t)c->rdx; c->cf=0;
        /* 0x205daf2 */ c->rip=bias+(c->zf ? 0x205db6a : 0x205daf4);
        break;
case 0x205db6a:
        /* 0x205db6a */ c->rdi=2u;
        /* 0x205db6f */ TRY(push(c,bias+0x205db74)); c->rip=bias+0x205e6c0;
        break;
case 0x205e6c0:
        /* 0x205e6c0 */ TRY(push(c,c->rbp));
        /* 0x205e6c1 */ c->rbp=c->rsp;
        /* 0x205e6c4 */ c->rax=0; c->zf=1; c->cf=0;
        /* 0x205e6c6 */ TRY(pool_cas(c,bias+0x7a42468,c->rdi));
        /* 0x205e6ce */ c->rip=bias+(c->zf ? 0x205e6ee : 0x205e6d0);
        break;
