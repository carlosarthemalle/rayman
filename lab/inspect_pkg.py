"""Inventário somente leitura. Não interpreta nem executa segmentos."""
import sys, zipfile, struct, json
from pathlib import Path

def inspect(path):
    result = dict(file=path.name, size=path.stat().st_size)
    with path.open('rb') as f:
        result['magic'] = f.read(4).hex()
        f.seek(0)
        hits = {s: [] for s in (b'\x7fELF', b'eboot.bin', b'param.json')}
        tail = b''
        while chunk := f.read(16 << 20):
            data = tail + chunk
            for sig, offsets in hits.items():
                pos = len(tail)-len(sig)+1
                while (idx := data.find(sig, max(0,pos))) >= 0:
                    offsets.append(f.tell()-len(data)+idx)
                    pos = idx+1
            tail = data[-10:]
        result['signatures'] = {s.decode():v for s,v in hits.items()}
        result['elf64_x86'] = []
        for off in hits[b'\x7fELF']:
            f.seek(off)
            header = f.read(64)
            if len(header)!=64 or header[:7]!=b'\x7fELF\x02\x01\x01': continue
            _,kind,machine,ver,entry,ph,_,_,size,stride,count,*_ = struct.unpack('<16sHHIQQQIHHHHHH',header)
            if (machine,ver,size,stride)!=(62,1,64,56) or off+ph+count*stride>result['size']:continue
            result['elf64_x86'].append(dict(offset=hex(off),type=hex(kind),entry=hex(entry),program_headers=count))
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            result['zip_entries']=z.namelist()
    return result

if __name__=='__main__':
    print(json.dumps(inspect(Path(sys.argv[1])),indent=2))
