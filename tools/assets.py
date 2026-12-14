from pathlib import Path
import struct
src=Path('assets/packed')
for platform,filename in [('web','build/web/play/orla.bin'),('desktop','build/orla.bin')]:
 dest=Path(filename)
 dest.parent.mkdir(exist_ok=True,parents=True)
 names=['rest','human','human-mid','human-far']+(['GT-mid','GT-far','day-mid'] if platform=='web' else ['GT','GT-far','day'])
 suffix='-web' if platform=='web' else ''
 names[-1:-1]=['Uno'+suffix,'UnoDoorL','UnoDoorR','UnoWheel'+suffix,'Viajante'+suffix]
 with dest.open('wb') as f:
  f.write(b'VC06')
  for name in names:f.write((src/name).read_bytes())
Path('build/orla.rc').write_text('97 RCDATA "'+str(Path('build/orla.bin').resolve())+'"\n')
