"""Prepara fatias pequenas para o interpretador de teste."""
import json
from pathlib import Path
import sys
from elf_map import analyze

def build(path):
    seg=analyze(path)['segments'][0]
    lines=[]
    seen=set()
    with path.open('rb') as f:
        for row in json.loads(Path('calls.json').read_text()):
            for key,size in [('source',len(row['raw'])//2),('target',5)]:
                va=int(row[key],16)
                if va in seen:
                    continue
                seen.add(va)
                if not seg['va']<=va<=seg['va']+seg['size']-size:
                    raise ValueError('fora do segmento')
                f.seek(seg['pkg']+va-seg['va'])
                data=f.read(size)
                if key=='source' and data.hex()!=row['raw']:
                    raise ValueError('origem divergente')
                if key=='target' and (data[:3]!=bytes.fromhex('488b47') or data[4:]!=b'\xc3'):
                    raise ValueError('destino inesperado')
                lines.append(f"SLICE({va}, "+','.join(map(str,data))+")")
    Path('stack_data.inc').write_text('\n'.join(lines)+'\n')
    Path('stack_pc.inc').write_text(''.join(f"[{r['id']}]={r['source']},\n" for r in json.loads(Path('calls.json').read_text())))

if __name__=='__main__':
    build(Path(sys.argv[1]))
