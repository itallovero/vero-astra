"""Exercise the new poses in the shipping WebAssembly build through keyboard events."""
from playwright.sync_api import sync_playwright
import os

with sync_playwright() as pl:
    browser = pl.chromium.launch(
        executable_path=os.getenv("CHROME", "/usr/bin/chromium"),
        args=["--enable-unsafe-swiftshader", "--use-angle=swiftshader", "--no-sandbox"])
    tab = browser.new_page(viewport={"width": 960, "height": 540})
    errors = []
    tab.on("pageerror", lambda error: errors.append(str(error)))
    tab.on("response", lambda reply: errors.append(reply.url) if reply.status >= 400 else None)
    tab.goto(os.getenv("VERO_URL", "http://127.0.0.1:4173/vero-astra/") + "play/")
    tab.wait_for_selector("#loading", state="hidden")

    def frames(n=3):
        tab.evaluate("""async n => {
          for(let i=0;i<n;i++)await new Promise(r=>requestAnimationFrame(r))
        }""", n)

    def key(name, n=3):
        tab.keyboard.press(name, delay=70)
        frames(n)
        tab.wait_for_timeout(500)

    def snapshot(name):
        tab.screenshot(path="acao-" + name + ".jpg", quality=90)

    def saved():
        return tab.evaluate('localStorage.getItem("vero-city.v4")').split()

    def visit(x, z, yaw):
        key("p")
        state = saved()
        state[10:14] = [str(x), str(z), "-1", str(yaw)]
        tab.evaluate('s=>localStorage.setItem("vero-city.v4",s)', " ".join(state))
        tab.reload()
        tab.wait_for_selector("#loading", state="hidden")
        frames()

    key("c")
    key("j")
    snapshot("celular")
    key("i")
    snapshot("pulso")
    key("x")
    key("c")
    tab.keyboard.down("z")
    tab.wait_for_timeout(350)
    frames()
    snapshot("agachar")
    tab.keyboard.up("z")
    visit(14.45, -4, 2.9)
    key("v")
    snapshot("banco")
    key("v")
    visit(31, -46, 1.55)
    tab.keyboard.down("w")
    tab.wait_for_timeout(1400)
    frames(9)
    tab.keyboard.up("w")
    snapshot("nado")
    key("p")
    assert float(saved()[10]) > 33.4
    key("p")
    visit(-4.92, -17, 0)
    key("f", 7)
    key("p")
    assert saved()[12] == '16', saved()[:15]
    key("p")
    snapshot("moto")
    key("t")
    key("y")
    snapshot("chuva")
    key("q")
    snapshot("radial")
    key("2")
    key("g")
    key("p")
    assert int(saved()[3]) == 90
    assert not errors, errors
    print("OK poses, natação, moto, câmera, tempo, menu radial e escudo")
    browser.close()
