import os,sys
from playwright.sync_api import sync_playwright
url=os.getenv("VERO_URL","http://127.0.0.1:4173/vero-astra/")
with sync_playwright() as pl:
 b=pl.chromium.launch(executable_path=os.environ.get("CHROME","/usr/bin/chromium"),args=["--no-sandbox","--enable-unsafe-swiftshader","--use-angle=swiftshader","--disable-dev-shm-usage"])
 p=b.new_page(viewport={"width":960,"height":540})
 errs=[]
 p.on("pageerror",lambda e:(print('ERROR',e),errs.append(str(e))))
 p.on("console",lambda m:print(m.type,m.text[:300]))
 p.on("response",lambda r:print(r.status,r.url))
 def shot(n):
  p.wait_for_timeout(800);p.screenshot(path=n+'.jpg',quality=92,timeout=25000)
 def key(k):
  p.keyboard.press(k,delay=80);p.wait_for_timeout(540)
 p.goto(url+'play/')
 try:
  p.wait_for_selector('#loading',state='hidden',timeout=22000)
  shot('walking')
  key('f');p.wait_for_timeout(1600);shot('driving')
  key('c');shot('cockpit-web');key('c')
  p.keyboard.down('w');p.wait_for_timeout(2650);p.keyboard.up('w');shot('moving')
  key('p');shot('paused')
  s=p.evaluate('localStorage.getItem("vero-city.v4")');print('SAVE',str(s)[:180])
  if not s:
   key('p');p.wait_for_timeout(9000);s=p.evaluate('localStorage.getItem("vero-city.v4")')
  assert s and int(s.split()[12])==0 and float(s.split()[11])<49.2, str(s)[:200]
  assert not errs
 finally:
  print(p.locator("aside").inner_text())
  shot('end');b.close()
