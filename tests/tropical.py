"""Run on a local or public copy with an isolated Chromium profile."""
import os
from playwright.sync_api import sync_playwright

with sync_playwright() as pl:
    browser = pl.chromium.launch(
        executable_path=os.getenv("CHROME", "/usr/bin/chromium"),
        args=["--enable-unsafe-swiftshader", "--use-angle=swiftshader", "--no-sandbox"],
    )
    tab = browser.new_page(viewport={"width": 960, "height": 540})
    errors = []
    tab.on("pageerror", lambda error: errors.append(str(error)))
    tab.goto(os.getenv("VERO_URL", "http://127.0.0.1:4173/vero-astra/") + "play/")
    tab.wait_for_selector("#loading", state="hidden")

    def key(name):
        tab.keyboard.press(name, delay=80)
        tab.evaluate(
            "() => new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve(true))))"
        )

    def saved():
        return tab.evaluate('localStorage.getItem("vero-city.v4")').split()

    for name in ("m", "s", "s", "s"):
        key(name)
    tab.screenshot(path="mapa-sprint.jpg")
    key("Enter")
    key("f")
    tab.wait_for_timeout(1900)
    tab.screenshot(path="sprint.jpg")
    key("p")
    state = saved()
    assert int(state[12]) == 0
    state[2] = "60"
    state[10:14] = ["17.45", "39", "-1", "1.57"]
    tab.evaluate('s=>localStorage.setItem("vero-city.v4",s)', " ".join(state))
    tab.reload()
    tab.wait_for_selector("#loading", state="hidden")
    key("e")
    key("p")
    result = saved()
    assert int(result[1]) == int(state[1]) - 20 and float(result[2]) == 85, result[:13]
    key("p")
    tab.screenshot(path="quiosque.jpg")
    assert not errors, errors
    print("OK entrada no Uno, compra no quiosque, saúde e saldo persistidos")
    browser.close()
