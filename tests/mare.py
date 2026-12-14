"""Open only the standalone HTML extracted from the archive, without network access."""

from zipfile import ZipFile
import os
from playwright.sync_api import sync_playwright

with ZipFile("VERO-CITY-Web.zip") as archive:
    standalone = archive.read("VERO-CITY-Jogar.html")
with sync_playwright() as pw:
    b = pw.chromium.launch(
        executable_path=os.environ.get("CHROME", "/usr/bin/chromium"),
        args=["--enable-unsafe-swiftshader", "--use-angle=swiftshader", "--no-sandbox"],
    )
    p = b.new_page(viewport={"width": 960, "height": 540})
    errors = []
    p.on("pageerror", lambda e: errors.append(str(e)))
    p.context.set_offline(True)
    url = "http://localhost/teste"
    p.route(url, lambda r: r.fulfill(body=standalone, content_type="text/html"))
    p.goto(url)
    p.wait_for_selector("#loading", state="hidden", timeout=45000)

    def key(name):
        p.keyboard.press(name, delay=80)
        p.evaluate(
            "()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r(true))))"
        )

    for button in ["m", "s", "s", "s", "s"]:
        key(button)
    p.screenshot(path="mapa-ferry.jpg")
    key("Enter")
    p.screenshot(path="ferry.jpg")
    key("p")
    assert p.evaluate("localStorage.getItem('vero-city.v4')").startswith("VC4 ")
    assert not errors, errors
    print("OK HTML do ZIP em contexto offline, menu e gravação")
    b.close()
