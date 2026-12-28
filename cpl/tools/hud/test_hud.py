"""Test of the head-up display's code on a PC: python test_hud.py (needs g++, gcc, Pillow). Runs the plugin's own hud_out.h with
a simulated phone and car (test_hud.cpp) and shows what it sends on a virtual head-up display (vhud.py). Exit status 0: all well."""
import re, subprocess, sys, tempfile
from pathlib import Path
from vhud import VHud
here = Path(__file__).resolve().parent; src = here / "../../src"; bad = 0
if not (here / "testpic.uyvy").exists(): subprocess.run([sys.executable, "testpic.py"], cwd=here, check=True)
def feed(h, t, name): h.feed((Path(t) / name).read_bytes()); return h
def expect(what, ok):
    global bad; print(("ok      " if ok else "FAILED  ") + what); bad += not ok
with tempfile.TemporaryDirectory() as t:
    s = (src / "plugin/hud_out.h").read_text(encoding="utf-8")
    for f in ("static char* hud_proxy() {", "static int hud_send(char* fn, const HudCmd* c) {", "static int hud_bmw() {"):     # HmiMain's side: ours in test_hud.cpp
        assert s.count(f) == 1, f; a = s.index(f); s = s[:a] + s[s.index("\n}\n", a) + 3:]
    a = s.index("static void* hud_look_thread(void*) {"); s = s[:a] + "static void* hud_look_thread(void*) { return 0; }\n" + s[s.index("\n}\n", a) + 3:]
    (Path(t) / "hud_out_test.h").write_text(s)
    inc = ["-I" + str(src / d) for d in ("plugin", "cic", "", "common", "iap2")] + ["-I" + t]
    s = (src / "cic/cpl_guidance.c").read_text(encoding="utf-8"); assert s.count("clock_gettime(") == 1      # with the simulated clock
    (Path(t) / "cpl_guidance.c").write_text(s.replace("static time_t seconds", "int test_clock(clockid_t, struct timespec *);\nstatic time_t seconds").replace("clock_gettime(", "test_clock("), encoding="utf-8")
    for f in (Path(t) / "cpl_guidance.c", src / "iap2/iap2_wire.c"): subprocess.run(["gcc", "-O1", "-w", *inc, "-c", str(f), "-o", str(Path(t) / (f.stem + ".o"))], check=True)
    exe = Path(t) / "t.exe"
    subprocess.run(["g++", "-O1", "-w", "-fpermissive", *inc, str(here / "test_hud.cpp"), str(Path(t) / "cpl_guidance.o"), str(Path(t) / "iap2_wire.o"), "-o", str(exe)], check=True)
    for answers in (True, False):
        for f in ("arrows.on", "hudview.on"): (Path(t) / f).unlink(missing_ok=True)
        r = subprocess.run([str(exe), str(here / "testpic.uyvy")] + ["n"] * (not answers), cwd=t, capture_output=True, text=True)
        if r.returncode: print(r.stdout[-2000:], r.stderr); sys.exit("the program ended with %d" % r.returncode)
        print("== the cluster", "gives the areas' numbers" if answers else "gives no numbers")
        print("   ", re.search(r"longest .*", r.stdout)[0])
        for what, ok in re.findall(r"CHECK (\S+) (\d)", r.stdout): expect(what, ok == "1")
        if answers:
            h = VHud(); h.ARROW = (14, 15); h.items = {14: {}, 15: {}}
            for name in ("arrow", "arrow2", "arrow3"):
                if name == "arrow2": feed(h, t, "silent.bin")
                if name == "arrow3":
                    feed(h, t, "waze.bin"); expect("Waze without maneuvers after another app's turn: the display is empty", not h.picture().getbbox() and not h.vis.get(1) and not h.text.get(2) and not h.errors)
                    feed(h, t, "waze2.bin")
                feed(h, t, name + ".bin"); im = h.picture()
                expect("%s: seen %d x, distance %r, bar %s, no error %s" % (name, len(h.shown), (h.text.get(3), h.text.get(7)), h.vis.get(22), h.errors[:2]) + ", street %r" % h.text.get(2), bool(im.getbbox()) and not h.errors and h.vis.get(1) and h.text.get(3) == {"arrow": "0.4", "arrow2": "200", "arrow3": "900"}[name] and h.text.get(2) == {"arrow": "RUE DE L'\u00c9GLISE", "arrow2": "RUE DE L'\u00c9GLISE", "arrow3": "BOULEVARD DU MAR\u00c9..."}[name] and h.vis.get(22))
                im.save(here / (name + ".bin.png"))
            feed(h, t, "bmw.bin"); feed(h, t, "arrived.bin")
            expect("arrived: the display is empty", not h.text.get(2) and not h.picture().getbbox() and not h.vis.get(1) and not h.vis.get(22) and not h.errors)
            feed(h, t, "next.bin"); feed(h, t, "lost.bin"); expect("session lost while guiding: the display is empty", not h.picture().getbbox() and not h.vis.get(1) and not h.errors)
            feed(h, t, "std0.bin"); drawn = bool(h.picture().getbbox()); feed(h, t, "std1.bin"); feed(h, t, "std2.bin")
            expect("back to the standard set after an arrow: the display is empty", drawn and not h.picture().getbbox() and not h.vis.get(1) and not h.vis.get(22) and not h.errors)
        for mode in ("32", "16", "0"):
            for packing in ("rle32", "rle16"):
                h = feed(VHud(packing=packing), t, "pic%s.bin" % mode); takes = mode == "0" or (mode == "16") == (packing == "rle16")
                views = {i.tobytes() for _, i in h.pics if i.getbbox()}
                ok = not h.errors and (len(views) == (3 if mode == "0" else 1) if takes else not h.pics)
                ok = ok and h.signs >= 2 * (mode == "0") and (mode == "0") == bool(h.signs)
                if h.pics and mode != "0": h.pics[0][1].save(here / ("picture-%s.bin.png" % packing))
                feed(h, t, "gone%s.bin" % mode)
                expect("hudview.on %s on a cluster that takes %s: %d pictures, %d refused, gone when moving" % (mode, packing, len(h.pics), h.refused), ok and not h.bmp and not h.vis.get(19) and not h.windscreen().getbbox())
        h = feed(VHud(), t, "busy.bin"); expect("the gateway busy for a moment: %d pictures, no error %s" % (len(h.pics), h.errors[:2]), bool(h.pics) and not h.errors)

        for packing in ("rle32", "rle16"): h = feed(VHud(packing=packing), t, "dark.bin"); expect("no CarPlay on the screen: %d triangles and %d test cards (%s) all the same" % (h.signs, len(h.pics), packing), h.signs > 1 and h.pics and not h.errors)
print("FAILED" if bad else "ALL OK"); sys.exit(bool(bad))
