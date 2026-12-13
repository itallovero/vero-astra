from playwright.sync_api import sync_playwright
import os
url=os.getenv("VERO_URL","http://127.0.0.1:4173/vero-astra/")
with sync_playwright() as pl:
 b=pl.chromium.launch(executable_path=os.getenv("CHROME","/usr/bin/chromium"),args=["--no-sandbox","--enable-unsafe-swiftshader"])
 p=b.new_page()
 errors=[]
 p.on("pageerror",lambda e:errors.append(str(e)))
 p.on("response",lambda r:errors.append(r.url) if r.status>=400 else None)
 for w,h in [(1440,900),(390,844)]:
  p.set_viewport_size({"width":w,"height":h})
  p.goto(url)
  p.evaluate("document.fonts.ready")
  assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
  assert p.locator('h1').inner_text().upper().startswith('VERO')
  assert p.locator('.links a').all_text_contents()==['JOGAR NO NAVEGADOR','BAIXAR PARA WINDOWS']
  assert p.locator('.links a').first.get_attribute('href')=='play/'
  p.screenshot(path=f"site{w}.jpg",quality=86)
  p.locator('#show').click()
  p.wait_for_function('document.querySelector("video").currentTime>0.1')
  p.locator('#close').click()
  assert p.locator("dialog").is_hidden()
  p.locator('[data-id="inside"]').click()
  p.locator('.comparison input').press('ArrowRight')
  p.wait_for_function('document.querySelector("#before").naturalWidth>0 && document.querySelector("#after").naturalWidth>0')
  assert p.locator('#before').get_attribute('src')=='antes/inside.webp'
  assert p.locator('.comparison input').input_value()=='46'
  p.locator('.comparison').screenshot(path=f'compare{w}.jpg')
 assert not errors,errors
 print('OK site, resolução, galeria e vídeo')
 b.close()
