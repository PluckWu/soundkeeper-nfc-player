import gzip,re
from pathlib import Path
web=Path('web')
original=(web/'original.html').read_text('utf8')
css=original.split('<style>')[1].split('</style>')[0]
logo=original.split('<!-- Custom Mini Turntable SVG Mark -->')[1].split('</svg>')[0]+'</svg>'
colors='const LABEL_COLORS = '+original.split('const LABEL_COLORS = ')[1].split(';')[0]+';'
page=(web/'body.html').read_text('utf8').replace('/* ORIGINAL */',css).replace('<!-- LOGO -->',logo).replace('/* PALETTE */',colors).replace('/* SCRIPT */',(web/'client.js').read_text('utf8'))
(web/'index.html').write_text(page,'utf8')
b=gzip.compress(page.encode(),mtime=0)
with Path('SoundKeeper/page.h').open('w') as f:
 f.write('const uint8_t page[] PROGMEM={\n')
 for n in range(0,len(b),40):f.write(','.join(map(str,b[n:n+40]))+',\n')
 f.write('};\n')
print('Embedded page:',len(b))
