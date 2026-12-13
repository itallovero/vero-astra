from pathlib import Path
p=Path('build/web/index.html')
sizes=[Path('build/VERO-CITY-Windows-x64-Setup.exe').stat().st_size,Path('build/VERO-CITY-Windows-x64-Portable.zip').stat().st_size,sum(f.stat().st_size for f in Path('build/web/play').iterdir())]
html=p.read_text()
for token,value in zip(['SETUP_MB','ZIP_MB','WEB_MB'],sizes):
 html=html.replace(token, f'{value/1e6:.2f}'.replace('.',',')+' MB')
p.write_text(html)
# Do not offer unverified public downloads in a local preview.
import os,re
if os.getenv('RELEASE_READY')!='1':
 html=re.sub('href="https://github.com/itallovero/vero-astra/releases/download/v1.0.0/VERO-CITY-Windows-x64-Setup.exe"','href="#windows" aria-label="Windows • ver situação da distribuição"',html)
 html=html.replace('BAIXAR PARA WINDOWS','Versão Windows').replace('<h3>Desktop Edition</h3>','<h3 id="windows">Desktop Edition</h3><p><strong>Publicação pendente.</strong> Os pacotes para Windows foram testados localmente. O download público ainda não está disponível.</p>')
 html=re.sub('<a class="under" href="https://github.com/itallovero/vero-astra/releases/.*?</a>','',html)
p.write_text(html)
