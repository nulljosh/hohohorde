"""Opens the page in headless Chrome, wide and as a phone, starts a night and says PASS or FAIL.
Usage: uv run --with playwright python tools/web_test.py [URL] [DIR for pictures]"""
import http.server, sys, threading, functools
from pathlib import Path
from playwright.sync_api import sync_playwright
site = Path(__file__).resolve().parent.parent / "site"
url = sys.argv[1] if len(sys.argv) > 1 and sys.argv[1].startswith("http") else None
out = Path(sys.argv[-1]) if len(sys.argv) > 1 and not sys.argv[-1].startswith("http") else None
if not url:
    class H(http.server.SimpleHTTPRequestHandler):
        def log_message(self, *a): pass
    s = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(H, directory=str(site)))
    threading.Thread(target=s.serve_forever, daemon=True).start()
    url = f"http://127.0.0.1:{s.server_port}/"
bad = 0
def want(ok, what):
    global bad
    print("PASS" if ok else "FAIL", what); bad += not ok
with sync_playwright() as p:
    b = p.chromium.launch(channel="chrome", headless=True)
    for name, opt in (("wide", dict(viewport=dict(width=1440, height=810))), ("phone", dict(viewport=dict(width=390, height=844), device_scale_factor=3, is_mobile=True, has_touch=True))):
        c = b.new_context(**opt); g = c.new_page(); errs = []
        g.on("pageerror", lambda e: errs.append(str(e))); g.on("console", lambda m: m.type == "error" and errs.append(m.text))
        g.goto(url); g.wait_for_function("window.game && game.stats.frames > 30")
        look = lambda n: g.evaluate(f"game.g.hh_look({n})")
        shot = lambda n: out and g.screenshot(path=str(out / f"web_{name}_{n}.png"))
        want(look(0) == 0, f"{name}: the title comes up"); shot("title")
        def press():
            if name == "phone":
                g.touchscreen.tap(195, 420)
            else:
                g.keyboard.press("Enter", delay=60)
        press(); g.wait_for_timeout(700); want(look(0) == 1, f"{name}: the hero screen"); shot("pick")
        press(); g.wait_for_timeout(600); want(look(0) == 2, f"{name}: the night starts")
        g.evaluate("game.stats.frames=game.stats.slow=0;game.stats.worst=0")
        if name == "wide": g.keyboard.down("d")
        g.wait_for_timeout(4000); shot("play")
        if name == "wide": g.keyboard.up("d")
        st = g.evaluate("game.stats"); want(st["frames"] > 150 and st["slow"] < st["frames"] * .05, f"{name}: smooth, {st['frames']} frames in 4 s, {st['slow']} slow, worst {st['worst']:.1f} ms")
        want(g.evaluate("document.documentElement.scrollWidth <= innerWidth"), f"{name}: nothing sticks out sideways")
        want(not errs, f"{name}: no errors {errs[:3]}")
        c.close()
    b.close()
sys.exit(bad != 0)
