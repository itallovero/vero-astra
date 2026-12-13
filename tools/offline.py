"""Export the same WebGL game as one self-contained HTML file."""
import base64
from pathlib import Path
src=Path('build/web/play')
head=(src/'index.html').read_text().split('async function start()')[0]
head=head.replace('url(../orla.webp) 50% / cover','#101522')
head=head.replace("link.href='../';link.textContent='Voltar ao site'","link.href=location.href;link.textContent='Reabrir'")
wasm=base64.b64encode((src/'city.wasm').read_bytes()).decode()
js=(src/'city.js').read_text().replace('location.href="../"','location.reload()')
license_text='\n'.join(f.read_text() for f in sorted(Path('licenses').iterdir()) if f.name in {'ART.txt','CC-BY-4.0.txt','EMSCRIPTEN.txt','GLFW.md','GLM.txt','OpenSans.txt','Apache-2.0.txt'})
head+='window.meshPack=Uint8Array.from(atob("'+base64.b64encode((src/'orla.bin').read_bytes()).decode()+'"),c=>c.charCodeAt(0));'
head+='\nModule.wasmBinary=Uint8Array.from(atob("'+wasm+'"),c=>c.charCodeAt(0));progressVC(.65);\n</script><script>\n'
Path('build/VERO-CITY-Jogar.html').write_text(head+js+'\n</script>\n<!--'+license_text.replace('--','- -')+'-->\n</body></html>')
