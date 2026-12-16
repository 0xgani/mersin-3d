"""Run after tools/build.sh with Playwright, Pillow and GPU-enabled Chromium."""

import io
import os
import shutil
import threading
from contextlib import contextmanager
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from PIL import Image, ImageStat
from playwright.sync_api import expect, sync_playwright

build = Path(__file__).resolve().parents[1] / "build"
proof = build / "previews"
proof.mkdir(parents=True, exist_ok=True)


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(build / "site"), **kwargs)

    def log_message(self, *args):
        pass


def run(browser, url, mobile=False):
    page = browser.new_page(
        viewport={"width": 390, "height": 844}
        if mobile
        else {"width": 1366, "height": 768},
        has_touch=mobile,
        is_mobile=mobile,
    )
    errors, maps = [], []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.on(
        "console",
        lambda m: (
            errors.append(m.text)
            if m.type == "error" or "GL_INVALID" in m.text
            else None
        ),
    )
    page.on(
        "request",
        lambda request: (
            maps.append(request.url.split("/")[-1])
            if ".bin.gz" in request.url
            else None
        ),
    )
    page.goto(url)
    expect(page.locator("#hud")).to_be_visible(timeout=60000)
    assert maps == ["mersin.bin.gz"], maps

    def snapshot(name):
        page.wait_for_timeout(600)
        data = page.screenshot(type="jpeg", quality=93)
        (proof / (name + ".jpg")).write_bytes(data)
        im = Image.open(io.BytesIO(data)).convert("L")
        w, h = im.size
        histogram = ImageStat.Stat(im.crop((w // 4, h // 4, 3 * w // 4, 3 * h // 4)))
        assert histogram.stddev[0] > 4, name
        return histogram.mean[0]

    def teleport(index):
        page.click('[aria-controls="places"]')
        page.click(f'[data-id="{index}"]')
        expect(page.locator("#loading")).to_be_hidden()
        expect(page.locator(f'[data-id="{index}"]')).to_have_attribute(
            "aria-current", "true"
        )

    def height():
        return int(page.inner_text("#altitude").split()[0])

    if mobile:
        expect(page.locator("#quality-btn")).to_be_visible()
        snapshot("touch")
        expect(page.locator("#stick")).to_be_visible()
        lift = page.get_by_role("button", name="Climb", exact=True).bounding_box()
        start = height()
        session = page.context.new_cdp_session(page)
        session.send(
            "Input.dispatchTouchEvent",
            {
                "type": "touchStart",
                "touchPoints": [{"x": lift["x"] + 12, "y": lift["y"] + 12}],
            },
        )
        page.wait_for_timeout(430)
        session.send(
            "Input.dispatchTouchEvent", {"type": "touchEnd", "touchPoints": []}
        )
        assert height() > start
        teleport(19)
        snapshot("touch-apartments")
        teleport(0)
        teleport(9)
        snapshot("touch-castle")
        page.tap("#back")
        expect(page.locator("#title")).to_have_text("Mersin Sahil")
    else:
        expect(page.locator("#quality-btn")).to_be_hidden()
        day = snapshot("sahil")
        page.click('[aria-controls="credits"]')
        expect(page.locator("#credits")).to_be_visible()
        page.keyboard.press("Escape")
        expect(page.locator("#credits")).to_be_hidden()
        page.click('[aria-controls="guide"]')
        expect(page.locator("#guide")).to_be_visible()
        page.click("#reset")
        expect(page.locator("#guide")).to_be_hidden()
        assert height() == 44
        page.keyboard.down("e")
        page.wait_for_timeout(420)
        page.keyboard.up("e")
        assert height() > 44
        heading = page.get_attribute("#dial", "transform")
        page.mouse.move(450, 330)
        page.mouse.down()
        page.mouse.move(580, 400, steps=5)
        page.mouse.up()
        page.wait_for_timeout(200)
        assert page.get_attribute("#dial", "transform") != heading
        page.click("#compass")
        page.keyboard.press("r")
        expect(page.locator("#altitude")).to_have_text("44 m")
        page.keyboard.down("w")
        page.wait_for_timeout(480)
        page.keyboard.up("w")
        assert height() < 44
        page.keyboard.press("r")
        page.keyboard.press("h")
        expect(page.locator("#hud")).to_be_hidden()
        page.keyboard.press("h")
        for name in ("Morning", "Evening", "Night", "Afternoon"):
            b = page.get_by_role("button", name=name, exact=True)
            b.click()
            expect(b).to_have_attribute("aria-pressed", "true")
            page.wait_for_timeout(650)
            brightness = snapshot(name.lower())
            if name == "Night":
                assert brightness < day * 0.6
        for i in [19, 1, 2, 3, 4, 5, 15, 16, 17, 18, 6, 7, 11, 13, 14, 8]:
            teleport(i)
            snapshot("place-" + str(i))
            if i == 5:
                page.get_by_role("button", name="Night", exact=True).click()
                page.wait_for_timeout(800)
                snapshot("sayapark-night")
                page.get_by_role("button", name="Afternoon", exact=True).click()
        page.click('[aria-controls="sea"]')
        page.click('[data-level="25"]')
        expect(page.locator("#level")).to_have_text("Calm")
        page.click('[data-level="165"]')
        expect(page.locator("#level")).to_have_text("High waves")
        page.click("#waterline")
        snapshot("swell")
        teleport(9)
        expect(page.locator("#title")).to_have_text("Kızkalesi")
        snapshot("castle")
        teleport(10)
        snapshot("aerial")
        page.click('[aria-controls="sea"]')
        expect(page.locator("#swell")).to_have_value("165")
        page.click("#waterline")
        expect(page.locator("#title")).to_have_text("Castle waters")
        snapshot("breakers")
        page.click("#back")
        expect(page.locator("#title")).to_have_text("Open Sea")
        teleport(9)
        page.click("#back")
        expect(page.locator("#title")).to_have_text("Open Sea")
    assert maps == ["mersin.bin.gz", "kizkalesi.bin.gz"], maps
    gl_aa = page.evaluate(
        'document.querySelector("canvas").getContext("webgl2").getContextAttributes().antialias'
    )
    assert gl_aa is (not mobile), (mobile, gl_aa)
    assert (
        page.evaluate(
            'document.querySelector("canvas").getContext("webgl2").getError()'
        )
        == 0
    )
    if mobile:
        # Switch phone quality to High and verify the place and higher renderer settings apply.
        teleport(19)
        page.click("#quality-btn")
        expect(page.locator("#quality")).to_be_visible()
        expect(page.locator('#tiers [data-tier="2"]')).to_have_attribute("aria-pressed", "true")
        snapshot("touch-quality-panel")
        with page.expect_navigation():
            page.click('#tiers [data-tier="1"]')
        expect(page.locator("#hud")).to_be_visible(timeout=60000)
        expect(page.locator("#title")).to_have_text("Seafront Apartments")
        assert page.evaluate(
            'document.querySelector("canvas").getContext("webgl2").getContextAttributes().antialias'
        ) is True
        snapshot("touch-high-apartments")
        page.click("#quality-btn")
        expect(page.locator('#tiers [data-tier="1"]')).to_have_attribute("aria-pressed", "true")
        # Simulate an interrupted Full-quality boot and verify automatic fallback to Standard.
        page.evaluate('localStorage.setItem("mersin-quality", "full"); localStorage.setItem("mersin-booting", "0");')
        page.reload()
        expect(page.locator("#hud")).to_be_visible(timeout=60000)
        assert page.evaluate(
            'document.querySelector("canvas").getContext("webgl2").getContextAttributes().antialias'
        ) is False
        page.click("#quality-btn")
        expect(page.locator('#tiers [data-tier="2"]')).to_have_attribute("aria-pressed", "true")
        expect(page.locator("#quality-note")).to_be_visible()
        assert (
            page.evaluate(
                'document.querySelector("canvas").getContext("webgl2").getError()'
            )
            == 0
        )
    assert not errors, errors[:3]
    print("Passed touch" if mobile else "Passed desktop", flush=True)
    page.close()


@contextmanager
def site():
    if url := os.environ.get("SITE_URL"):
        yield url
        return
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            yield f"http://127.0.0.1:{server.server_port}/"
        finally:
            server.shutdown()


with site() as url, sync_playwright() as p:
    browser = p.chromium.launch(
        executable_path=os.environ.get("CHROMIUM", shutil.which("chromium")),
        args=["--use-angle=gl", "--enable-gpu", "--ignore-gpu-blocklist"],
    )
    shaders = build.parent / "engine"
    test = browser.new_page()
    test.evaluate(
        Path(__file__).with_name("depth.js").read_text(),
        [(shaders / name).read_text() for name in ("scene.vert", "sky.glsl")],
    )
    test.close()
    print("Passed depth ordering", flush=True)
    run(browser, url)
    run(browser, url, True)
    browser.close()
