from playwright.sync_api import sync_playwright
from pathlib import Path
import os
with sync_playwright() as pl:
 b=pl.chromium.launch(executable_path=os.getenv('CHROME','/usr/bin/chromium'),args=['--enable-unsafe-swiftshader','--use-angle=swiftshader','--no-sandbox'])
 p=b.new_page(viewport={'width':960,'height':540})
 errors=[]
 p.on('pageerror',lambda e:errors.append(str(e)))
 p.on('console',lambda m:print(m.type,m.text[:110]))
 p.context.set_offline(True)
 p.route('http://localhost/standalone',lambda r:r.fulfill(path='VERO-CITY-Jogar.html',content_type='text/html'))
 p.goto('http://localhost/standalone')
 p.wait_for_selector('#loading',state='hidden',timeout=20000)
 p.keyboard.press('f');p.wait_for_timeout(2000);p.keyboard.press('p');p.wait_for_timeout(700)
 saved=p.evaluate('localStorage.getItem("vero-city.v4")')
 assert saved and saved.split()[12]=='0',str(saved)[:110]
 p.reload();p.wait_for_selector('#loading',state='hidden')
 p.wait_for_timeout(1000);p.screenshot(path='offline.jpg')
 p.keyboard.press('f');p.wait_for_timeout(2000);p.keyboard.press('p');p.wait_for_timeout(700)
 assert p.evaluate('localStorage.getItem("vero-city.v4")').split()[12]=='-1'
 assert not errors,errors
 print('OK offline reload, car saved, exit saved')
 b.close()
