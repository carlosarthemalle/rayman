"""Inventário ELF64 local. Resolve destinos PLT, sem executar bibliotecas."""
from collections import Counter
import json
from pathlib import Path
import struct
import sys
from elf_map import analyze
from resolver import resolve

def inspect(path):
    info=analyze(path)
    with path.open('rb') as f:
        def data(va,n):
            s,=[s for s in info['segments'].values()
                if s['va']<=va and va+n<=s['va']+s['size']]
            f.seek(s['pkg']+va-s['va'])
            buf=f.read(n)
            if len(buf)!=n: raise ValueError('leitura incompleta')
            return buf
        def get(va,fmt):
            return struct.unpack('<'+fmt,data(va,struct.calcsize('<'+fmt)))
        f.seek(0x301a0+32)
        ph,=struct.unpack('<Q',f.read(8))
        f.seek(0x301a0+ph)
        dyn,=[h for h in struct.iter_unpack('<II6Q',f.read(14*56)) if h[0]==2]
        tags=[]
        for t,v in struct.iter_unpack('<QQ',data(dyn[3],dyn[5])):
            if not t: break
            tags.append((t,v))
        dt=dict(tags)
        if (dt[9],dt[11],dt[20])!=(24,24,7): raise ValueError('formato dinâmico')
        strings=data(dt[5],dt[10])
        def name(pos):
            return strings[pos:strings.index(b'\0',pos)].decode('ascii')
        libs=[name(v) for t,v in tags if t==1]
        slots={}
        for addr,r,_ in struct.iter_unpack('<QQq',data(dt[23],dt[2])):
            if r&0xffffffff!=7 or addr in slots: raise ValueError('slot inesperado')
            pos,=get(dt[6]+24*(r>>32),'I')
            slots[addr]=name(pos)
        counts=Counter()
        refs=Counter()
        globals_by_id={}
        for addr,r,_ in struct.iter_unpack('<QQq',data(dt[7],dt[8])):
            kind=r&0xffffffff
            counts[kind]+=1
            if kind==6: globals_by_id.setdefault(r>>32,[]).append(hex(addr))
            if kind!=8:
                refs[r>>32]+=1
        undefined={}
        for index,count in refs.items():
            pos,_,_,section=get(dt[6]+index*24,'IBBH')
            if not section:
                undefined[name(pos)]=undefined.get(name(pos),0)+count
        if dt[0x6ffffff9]!=counts[8]:
            raise ValueError('prefixo relativo inconsistente')
        bindings=resolve(tags,name,slots,undefined)
        calls=[]
        entry=int(info['entry'],16)
        # Limites das instruções CALL revisados para esta versão.
        for delta in (20,28,40,45,58,67,74):
            pc=entry+delta
            op,rel=get(pc,'Bi')
            if op!=0xe8: raise ValueError(f'CALL ausente em {pc:#x}')
            target=pc+5+rel
            item=dict(pc=hex(pc),target=hex(target))
            if data(target,2)==b'\xff\x25':
                slot=target+6+get(target+2,'i')[0]
                binding=bindings[slots[slot]]
                item.update(slot=hex(slot),symbol=slots[slot],library=binding['library'],name=binding['name'])
            calls.append(item)
        return dict(global_slots={name(get(dt[6]+idx*24,"I")[0]):slots for idx,slots in globals_by_id.items()},bindings=bindings,entry=hex(entry),calls=calls,needed=libs,plt_slots=len(slots),
                    rela_va=dt[7],rela_types=dict(counts),undefined_rela=undefined,relative_prefix=dt.get(0x6ffffff9))

if __name__=='__main__':
    report=inspect(Path(sys.argv[1]))
    Path('bindings.json').write_text(json.dumps(report.pop('bindings'),indent=2)+'\n')
    Path('imports.json').write_text(json.dumps(report,indent=2)+'\n')
    print(len(report['needed']),report['plt_slots'],report['rela_types'],report['calls'])
