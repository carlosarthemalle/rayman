from pathlib import Path
import tempfile, json, subprocess
from load_check import manifest

root=Path(__file__).resolve().parent
pkg,=root.parent.glob('*.pkg')
rows,flags,_,_=manifest(pkg)
with tempfile.TemporaryDirectory() as tmp:
    header=Path(tmp)/'demo_layout.h'
    header.write_text('#define PKG_LENGTH '+str(pkg.stat().st_size)+'LL\nstatic char layout_data[]='+json.dumps('\n'.join(rows)+'\n')+';\n')
    subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','-DLOADED_TEST','-DBOOT_DEMO',
                    '-I',tmp,*flags,'vm.c','stack.c','load_check.c','-o','demo-inicio'],cwd=root,check=True)
