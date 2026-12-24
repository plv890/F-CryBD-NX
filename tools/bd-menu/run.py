"""Build and run the settings menu check on the laptop. Usage: python tools/bd-menu/run.py [OUT_DIR]"""
import glob, os, subprocess, sys
raiz = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sal = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(raiz, 'work', 'menu', 'preview'))
os.makedirs(sal, exist_ok=True)
stb = next(p for p in glob.glob(os.path.join(raiz, '**', 'imstb_truetype.h'), recursive=True))
exe = os.path.join(sal, 'preview.exe')
cxx = os.environ.get('CXX') or next(iter(glob.glob(os.path.join(raiz, '_tools/llvm/bin/clang++.exe')) + glob.glob(os.path.join(raiz, '../_tools/llvm/bin/clang++.exe'))), 'clang++')
import re
tubo = open(os.path.join(raiz, 'sdk/include/rex/ui/bd_tubo.h'), encoding='utf-8').read().split('//--- shared')[1].split('\n', 1)[1].split('//--- to here')[0]
with open(os.path.join(sal, 'tubo_gen.h'), 'w') as g:
    g.write(re.sub(r'(?<![\w.])(\d+\.\d+)(?!\w)', r'\1f', tubo))
subprocess.run([cxx, '-std=c++20', '-O2', '-Wall', '-DFC3_GAME_BD=1', '-D_CRT_SECURE_NO_WARNINGS', '-I' + os.path.join(raiz, 'sdk/include'), '-I' + os.path.dirname(stb), '-I' + sal,
                os.path.join(raiz, 'sdk/src/ui/bd_menu.cpp'), os.path.join(raiz, 'tools/bd-menu/preview.cpp'), '-o', exe], check=True)
r = subprocess.run([exe, sal] + sys.argv[2:])
from PIL import Image
for f in glob.glob(os.path.join(sal, '*.ppm')):
    Image.open(f).save(f[:-4] + '.png')
    os.remove(f)
sys.exit(r.returncode)
