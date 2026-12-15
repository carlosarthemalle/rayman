"""Recalcula o mapa e testa uma cópia privada em memória, interpretando três rotinas isoladas."""
from pathlib import Path
import subprocess
import os
import sys
import tempfile
from elf_map import analyze
from imports import inspect
from compile_calibration import build
from compile_objects import build as build_objects
from compile_preinit import build as build_preinit
from compile_pool import build as build_pool

def manifest(path):
    build(path)
    if build_preinit(path)!=22: raise ValueError("pré-inicialização divergente")
    if build_objects(path)!=(26,433): raise ValueError("blocos de inicialização divergentes")
    if build_pool(path)!=(7,32): raise ValueError("blocos da tabela divergentes")
    info=analyze(path)
    segments=info['segments']
    rows=[f"{len(segments)} {int(info['entry'],16)} {int(info['entry_pkg'],16)}"]
    for s in segments.values():
        rows.append(' '.join(str(s[k]) for k in ('va','pkg','size','memory','flags')))
    dynamic=inspect(path)
    rows.append(f"{dynamic['rela_va']} {dynamic['relative_prefix']}")
    by_slot={slot:(symbol,binding) for symbol,binding in dynamic['bindings'].items()
             for slot in binding['slots']}
    if len(by_slot)!=dynamic['plt_slots']:
        raise ValueError('índice PLT incompleto')
    from resolver import nid
    guard,=dynamic['global_slots'][nid('__stack_chk_guard')+'#9#M']
    flags=[f'-DGUARD_DATA={int(guard,16)}ULL']
    for name,macro in [('_init_env','INIT'),('atexit','ATEXIT'),('exit','EXIT'),('__cxa_guard_acquire','ACQUIRE'),('sceKernelCreateSema','SEMA'),
                       ('memset','MEMSET'),('sceKernelGetDirectMemorySize','DIRECT_SIZE'),('sceKernelAllocateDirectMemory','DIRECT_ALLOC'),('sceKernelMapDirectMemory','DIRECT_MAP'),
                       ('sceKernelUsleep','USLEEP'),('sceKernelGetProcessTimeCounter','TICKS'),
                       ('sceKernelGetProcessTimeCounterFrequency','FREQ')]:
        slot,=[slot for slot,(_,binding) in by_slot.items()
               if binding['name']==name]
        flags.append(f'-D{macro}_SLOT={int(slot,16)}ULL')
    return rows,flags,dynamic,by_slot

def check(path):
    rows,flags,dynamic,by_slot=manifest(path)
    with tempfile.TemporaryDirectory() as tmp:
        if os.getenv('LAB_UBSAN')=='1':
            flags.extend(['-fsanitize=undefined','-fno-sanitize-recover=all'])
        exe=Path(tmp)/'check'
        subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','-DLOADED_TEST',*flags,'vm.c','stack.c','load_check.c','-o',exe],
                       cwd=Path(__file__).resolve().parent,check=True)
        for bias in (0x100000000,0x400000000):
            test=subprocess.run([exe,path.resolve(),str(bias)],input='\n'.join(rows)+'\n',text=True,stdout=subprocess.PIPE)
            print(test.stdout,end='')
            test.check_returncode()
            slot,=[line.split('=',1)[1] for line in test.stdout.splitlines() if line.startswith('PLT_SLOT=')]
            symbol,binding=by_slot[slot]
            if symbol!=dynamic['calls'][0]['symbol']:
                raise ValueError('o salto interpretado diverge da análise estática')
            print('Primeira importação simulada:',binding['library'],binding['name'] or symbol)

if __name__=='__main__':
    check(Path(sys.argv[1]))
