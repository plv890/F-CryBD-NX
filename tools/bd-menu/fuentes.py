"""Rebuild sdk/include/rex/ui/play_{regular,bold}_ttf.h with the letters of the six menu languages.
Usage: python tools/bd-menu/fuentes.py DIR_WITH_Play-Regular.ttf_AND_Play-Bold.ttf"""
import io, os, re, sys
from fontTools import subset
from fontTools.ttLib import TTFont
raiz = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
menu = set(range(0x20, 0x7F)) | set(range(0xA0, 0x100)) | set(range(0x400, 0x460)) | {0x152, 0x153, 0x2039, 0x203A, 0x2026, 0x2014, 0x2013}
for n in ('Regular', 'Bold'):
    h = f'{raiz}/sdk/include/rex/ui/play_{n.lower()}_ttf.h'
    s = open(h, encoding='utf8').read()
    ini = s.index('{', s.index('Ttf')); cuerpo = s[ini:s.index('}', ini)]
    antes = set(TTFont(io.BytesIO(bytes(int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]{2}', cuerpo)))).getBestCmap())
    f = TTFont(f'{sys.argv[1]}/Play-{n}.ttf')
    hay = set(f.getBestCmap())
    print(n, 'missing in the full font:', [hex(c) for c in sorted((menu | antes) - hay)])
    o = subset.Options(); o.hinting = False; o.layout_features = ['kern']
    sub = subset.Subsetter(o); sub.populate(unicodes=(menu | antes) & hay); sub.subset(f)
    b = io.BytesIO(); f.save(b); b = b.getvalue()
    lineas = ''.join('  ' + ', '.join(f'0x{x:02X}' for x in b[i:i + 16]) + ',\n' for i in range(0, len(b), 16))
    nuevo = s[:ini] + '{\n' + lineas + s[s.index('}', ini):]
    nuevo = re.sub(r'Ttf\[\d+\]', f'Ttf[{len(b)}]', nuevo)
    open(h, 'w', encoding='utf8', newline='\n').write(nuevo)
    print(n, len(antes), 'letters before,', len((menu | antes) & hay), 'now,', len(b), 'bytes')
