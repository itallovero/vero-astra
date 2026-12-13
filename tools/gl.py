from pathlib import Path
import re
gl=set(re.findall(r'\bgl[A-Z]\w+(?=\()', '\n'.join(p.read_text() for p in Path("src").glob("*.hpp"))))
gl-=set('glBindTexture glBlendFunc glClear glDeleteTextures glDisable glDrawArrays glDrawElements glEnable glGenTextures glGetError glGetString glReadBuffer glReadPixels glTexImage2D glTexParameteri glViewport glPixelStorei glClearColor glGetIntegerv glFinish'.split())
with open("src/gl.inc","w") as f:
 for n in sorted(gl):print(f'PFN{n.upper()}PROC {n};',file=f)
 print('void loadGL(){',file=f)
 for n in sorted(gl):print(f'{n}=(decltype({n}))glfwGetProcAddress("{n}");if(!{n}) exit(4);',file=f)
 print('}',file=f)
