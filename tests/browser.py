"""Run with Python Playwright and installed Chrome against a real binary."""
from playwright.sync_api import sync_playwright
from pathlib import Path
import subprocess
import sys

app = subprocess.Popen([sys.argv[1], "--headless"], stdout=subprocess.PIPE, text=True)
try:
    url = app.stdout.readline().strip()
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(channel="chrome")
        page = browser.new_page(viewport={"width": 1360, "height": 900})
        errors = []
        requests = []
        page.on("pageerror", lambda exc: errors.append(str(exc)))
        page.on("request", lambda req: requests.append(req.url))
        page.goto(url)
        def wait_for(expression):
            for _ in range(180):
                if page.evaluate(expression):
                    return
                page.wait_for_timeout(100)
            raise AssertionError((expression, errors, page.locator("body").inner_text()))
        wait_for("samples.length >= 12")
        print(page.locator("#pct").inner_text())
        assert page.evaluate("new Set(samples.map(s=>s.available)).size > 1")
        assert page.evaluate("document.querySelector('#plot').getContext('2d').getImageData(0,0,600,180).data.some(x=>x)")
        page.screenshot(path="docs/windows.png", full_page=True)
        page.locator("#pause").click()
        before = page.locator("#stamp").inner_text()
        page.wait_for_timeout(2100)
        assert before == page.locator("#stamp").inner_text()
        page.locator("#limit").fill("0")
        assert page.locator("body.warn").count()
        page.locator("#lang").click()
        assert page.locator("html[dir=rtl]").count()
        assert "מושהה" in page.locator("#state").inner_text()
        page.locator("#pause").click()
        wait_for("samples.at(-1).threshold === 0 && samples.at(-1).warning")
        page.wait_for_timeout(500)
        page.screenshot(path="docs/hebrew.png", full_page=True)
        page.set_viewport_size({"width": 375, "height": 820})
        assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
        page.locator("#limit").fill("80")
        wait_for("samples.at(-1).threshold === 80")
        assert page.evaluate("document.body.classList.contains('warn')===samples.at(-1).warning")
        page.locator("#lang").click()
        page.locator("#exit").click()
        assert app.wait(5) == 0
        page.get_by_text("Session ended").wait_for()
        assert not errors, errors
        assert all(r.startswith(url) for r in requests), requests
        browser.close()
        print("Live UI passed")
finally:
    if app.poll() is None:
        app.kill()
        app.wait()

