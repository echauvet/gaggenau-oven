"""Pictures of the captive portal (the page a phone opens on the oven's own Wi-Fi), without the oven.

    python tests/portal_shots.py

The real page (esphome_ext/captive_portal/www/index.html) is opened in a headless browser with example
networks instead of the oven's answers. Writes, for the user guide,
docs/user-guide/screenshots/portal_<fr|en>_<list|password>.png, and for the README docs/images/portal.png.
Needs: pip install playwright pillow, then python -m playwright install --only-shell chromium
"""
import io
import json
from pathlib import Path

from PIL import Image, ImageDraw
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
PAGE = ROOT / "esphome_ext/captive_portal/www/index.html"
GUIDE = ROOT / "docs/user-guide/screenshots"
W, H, SCALE = 390, 900, 2           # phone screen, in CSS pixels, and pixels per CSS pixel
NETWORKS = [("Home", -48, True), ("Network 2", -61, True), ("Guest", -70, False), ("Garden", -84, True)]
OVEN = {"fr": "Cuisine", "en": "Kitchen"}


def shots(browser, lang: str) -> dict:
    """{step: PNG bytes} for list, password and saved."""
    config = {"name": "four-g", "oven": OVEN[lang], "lang": ["fr", "en"].index(lang),
              "aps": [{"ssid": s, "rssi": r, "lock": lock} for s, r, lock in NETWORKS]}
    page = browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    page.route("http://oven/**", lambda route: route.fulfill(
        body=json.dumps(config) if "config.json" in route.request.url else PAGE.read_text(encoding="utf-8"),
        content_type="application/json" if "config.json" in route.request.url else "text/html; charset=utf-8"))
    page.goto("http://oven/")
    page.wait_for_selector(".net")
    page.wait_for_timeout(5000)     # logo shine and fades finished
    out = {"list": page.screenshot()}
    page.click(".net")
    page.fill("#psk", "example1234")
    page.evaluate("document.activeElement.blur()")
    out["password"] = page.screenshot()
    page.click("#go")
    page.wait_for_selector(".msg.ok")
    page.evaluate("scrollTo(0, 1e6)")
    out["saved"] = page.screenshot()
    page.close()
    return out


def side_by_side(pngs: list) -> Image.Image:
    """Phone screens with round corners, on a transparent background."""
    gap, w, h = 24 * SCALE, W * SCALE, H * SCALE
    mask = Image.new("L", (w, h))
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), 24 * SCALE, fill=255)
    sheet = Image.new("RGBA", (len(pngs) * (w + gap) - gap, h))
    for n, png in enumerate(pngs):
        sheet.paste(Image.open(io.BytesIO(png)).convert("RGB"), (n * (w + gap), 0), mask)
    return sheet


def main():
    with sync_playwright() as p:
        browser = p.chromium.launch()
        for lang in OVEN:
            steps = shots(browser, lang)
            for step in ("list", "password"):
                Image.open(io.BytesIO(steps[step])).convert("RGB").save(GUIDE / f"portal_{lang}_{step}.png", optimize=True)
            if lang == "en":
                sheet = side_by_side(list(steps.values()))
                sheet.resize((sheet.width * 3 // 5, sheet.height * 3 // 5), Image.LANCZOS).save(
                    ROOT / "docs/images/portal.png", optimize=True)
        browser.close()


if __name__ == "__main__":
    main()
