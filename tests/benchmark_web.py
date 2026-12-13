from playwright.sync_api import sync_playwright
import os
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.getenv("CHROME","/usr/bin/chromium"),args=['--enable-unsafe-swiftshader','--use-angle=swiftshader','--no-sandbox'])
 page=b.new_page(viewport={"width":960,"height":540})
 rows=[]
 page.on('console',lambda m:(print(m.text,flush=True),rows.append(m.text) if m.text.startswith('BENCH ') else None))
 page.on('pageerror',lambda e:print('EXCEPTION',e,flush=True))
 page.goto(os.getenv("VERO_URL","http://127.0.0.1:4173/vero-astra/")+'play/')
 page.wait_for_selector('#loading',state='hidden')
 def key(k):
  page.keyboard.press(k,delay=65);page.evaluate('() => new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r(true))))')
 for no in range(2):
  key('p');key('s');key('s');key('Enter')
  for j in range(3 if no else 1):key('d')
  page.screenshot(path=f'options{no}.jpg')
  key('p');key('p')
  page.screenshot(path=f'profile{no}.jpg')
  key('b')
  for j in range(280):
   if len(rows)>=8*(no+1): break
   page.wait_for_timeout(500)
  assert len(rows)==8*(no+1),rows
  page.screenshot(path=f'report{no}.jpg')
  key('Enter');key('p')
 b.close()
