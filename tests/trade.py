"""Inject a valid local save at each entrance, then exercise the real keyboard and purchase UI."""
from playwright.sync_api import sync_playwright
from pathlib import Path
import os
with sync_playwright() as pl:
 b=pl.chromium.launch(executable_path=os.getenv('CHROME','/usr/bin/chromium'),args=['--enable-unsafe-swiftshader','--use-angle=swiftshader','--no-sandbox'])
 p=b.new_page(viewport={'width':960,'height':540})
 errors=[]
 p.on('pageerror',lambda e:errors.append(str(e)))
 p.goto('http://127.0.0.1:4173/VERO-CITY-Jogar.html')
 def key(k):
  p.keyboard.press(k,delay=65)
  p.evaluate('() => new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r(true))))')
 def save():return p.evaluate('localStorage.getItem("vero-city.v4")').split()
 p.wait_for_selector('#loading',state='hidden')
 key('p')
 for z,choice,cost in [(52,1,95),(26,0,2400),(-26,0,90),(-52,1,75),(108,1,60),(134,0,0)]:
  a=save()
  a[10:14]=['-16',str(z),'-1','-1.57']
  p.evaluate('s=>localStorage.setItem("vero-city.v4",s)',' '.join(a))
  p.reload()
  p.wait_for_selector('#loading',state='hidden')
  key('e')
  if choice:key('s')
  p.screenshot(path='loja'+str(z)+'.jpg')
  key('Enter')
  result=save()
  assert int(result[1])==int(a[1])-cost,(z,a[:14],result[:14])
  if z==134:assert result[46]=='1',result[:60]
  print('OK loja',z,'saldo',result[1])
 key('q');key('2');key('g');key('p')
 assert int(save()[3])==90
 key('p');key('m');key('Enter');p.screenshot(path='job.jpg')
 assert not errors, errors
 print('OK equipamento, escudo')
 b.close()
