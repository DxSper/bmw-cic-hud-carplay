"""Runs the plugin's own hud view code (cut out of src/plugin/cpl_hmi.cpp, not a copy) with a simulated car, and gives its
messages to the virtual head-up display. Needs testpic.uyvy (testpic.py) and g++. Exit status 0: all checks hold."""
import re, subprocess, sys, tempfile
from pathlib import Path
from vhud import VHud
here = Path(__file__).resolve().parent; src = here / "../../src/plugin"
s = (src / "cpl_hmi.cpp").read_text(encoding="utf-8")
a = s.index('extern "C" int l1_peek('); b = s.index("/* HMI thread, every tick. */\nstatic void hud_tick(")
STUB = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "hud_view.h"
#define CPL_HUDVIEW_ON "hudview.on"
#define CPL_LOGDIR "."
static HudAreas g_hud_frames[2]; static unsigned g_hud_pair[2] = {27, 28};
static int g_hv_mode = 0, g_hv_on = 0, g_hud_ok = 1, g_logs = 1, bmw = 0, session = 1, frames = 0; static unsigned g_hud_bad = 0, g_hud_bad_fkt = 0;
static int g_speed_cm_s = 0; static long g_speed_ms = 0; static HudQueue g_hud_q; static int busy() { return session; }
static int (*g_cp_busy)() = busy; static unsigned char pic[2560 * 480]; static FILE* out; static int sent, no_pic;
extern "C" int l1_peek(unsigned char* to, int every) { if (no_pic) return -1; for (int y = 0; y < 480; y += every) memcpy(to + y * 2560, pic + y * 2560, 2560); return 0; }
static void clog(const char* m) { printf("log: %s\n", m); }
static void clog_val(const char* m, int v) { printf("log: %s %d\n", m, v); }
static int spawn(void* (*f)(void*)) { f(0); return 0; }
static int hud_bmw() { return bmw; }
static char* hud_proxy() { static char c; return &c; }
static void hud_forget() { g_hud_q.at = g_hud_q.n = 0; }
static int answers = 1;
static int hud_send(char*, const HudCmd* c) { if (c->fkt == 0x200) {      /* goes the normal way; the cluster's answer, or none */
      unsigned n = 12 + c->len; unsigned char h[12] = {0, (unsigned char)n, 2, 0, 1, 2, 0x82, 0, 2, 0, 6, 1}; fwrite(h, 1, 12, out); fwrite(c->b, 1, c->len, out); ++sent;
      if (answers) { unsigned char d[4] = {0 /* as HmiMain sends it */, c->b[1], 0, (unsigned char)(c->b[1] == 8 ? 16 : 19)}; hvb_answer(d, 4); } return 1; }
  unsigned char m[HUD_GATE_BYTES + HVB_PIECE]; unsigned n = hud_is_drawing(0x82, c->fkt, 6) ? hud_gate_message(m, 0x0102, 0x82, 0, c->fkt, 6, c->b, c->len) : 0; if (n && c->fkt == 0xc05) n = hvb_whole(m, n, c->b, c->len); if (!n) { printf("BAD\n"); exit(2); } fwrite(m, 1, n, out); ++sent; return 1; }
'''
MAIN = r'''
static long T = 1000; static int most;
static int run(long ms, int guides) { int s0 = sent; for (long e = T + ms; T < e; T += 50) { if (g_speed_cm_s >= 0) g_speed_ms = T; int b = sent; hv_tick(T, guides); if (sent - b > most) most = sent - b; } return sent - s0; }
int main(int c, char** v) {
    FILE* f = fopen(v[1], "rb"); if (!f || fread(pic, 1, sizeof pic, f) != sizeof pic) return 3; fclose(f);
    HudAreas a = {1,3,7,4,5,4,63,63,0,31,2,0,0,6,1}; g_hud_at = a; HudAreas o = {21,23,24,25,26,4,63,63,1,31,22,29,30,20,1}; g_hud_frames[0] = a; g_hud_frames[1] = o; answers = !(c > 2 && v[2][0] == 'n'); if (c > 2 && answers) g_hud_at = o; else { g_hud_frames[0].street = 22; g_hud_frames[0].la = 29; g_hud_frames[0].lb = 30; g_hud_frames[0].bar = 20; }
#define PART(name) fclose(out); out = fopen(name, "wb")
    out = fopen("mid.bin", "wb"); hv_read();
    if (g_hv_mode == 6 || g_hv_mode >= 8) for (int i = 0; i < 12; ++i) {      /* taken away in the middle of looking at the areas */
        run(9000, 0); if (i & 1) bmw = 1; else g_speed_cm_s = 500;
        run(6000, 0); int quiet = run(3000, 0) == 0 && !g_hv_on; if (!quiet) printf("CHECK taken_away_in_the_middle_%d 0\n", i);
        bmw = 0; g_speed_cm_s = 0; fclose(out); out = fopen("mid.bin", "ab"); fflush(out); char c[40]; sprintf(c, "mid%d.bin", i); FILE* m = fopen("mid.bin", "rb"); FILE* w = fopen(c, "wb"); int b; while ((b = fgetc(m)) != EOF) fputc(b, w); fclose(m); fclose(w); }
    fclose(out); hv_read(); out = fopen("show.bin", "wb"); int n = run(g_hv_mode == 6 || g_hv_mode >= 8 ? 200000 : g_hv_mode == 5 ? 60000 : 15000, 0); printf("CHECK shows %d\n", n > 0);
    PART("gone.bin"); g_speed_cm_s = 500; n = run(2000, 0); printf("CHECK moving_takes_it_away %d\n", n > 0 && !g_hv_on && run(5000, 0) == 0);
    g_speed_cm_s = -1; printf("CHECK speed_unknown_silent %d\n", run(9000, 0) == 0);
    g_speed_cm_s = 0; printf("CHECK phone_guides_silent %d\n", run(3000, 1) == 0);
    session = 0; printf("CHECK no_session_silent %d\n", run(3000, 0) == 0); session = 1;
    PART("again.bin"); printf("CHECK comes_back %d\n", run(15000, 0) > 0);
    PART("bmw.bin"); bmw = 1; if (g_hv_mode >= 8) run(2000, 0); printf("CHECK bmw_silent %d\n", run(3000, 0) == 0 && !g_hv_on); bmw = 0;
    g_hud_at.native = 0; printf("CHECK small_area_silent %d\n", run(3000, 0) == 0); g_hud_at.native = 1;
    if (g_hv_mode > 1) { no_pic = 1; run(12000, 0); n = run(5000, 0); printf("CHECK no_picture_silent %d\n", n == 0); no_pic = 0; }
    run(3000, 0); g_hud_bad += 9; run(6000, 0); printf("CHECK refused_goes_off %d\n", g_hv_mode == 8 || g_hv_mode == 0 && run(5000, 0) == 0 && !g_hv_on);
    printf("CHECK at_most_%d_per_tick %d\n", HV_ROOM, most <= HV_ROOM); fclose(out); return 0; }
'''
bad = 0; pic = str((here / "testpic.uyvy").resolve())
with tempfile.TemporaryDirectory() as t:
    (Path(t) / "t.cpp").write_text(STUB.replace("static int answers", s[s.index("static volatile unsigned g_hvb_frame"):s.index("typedef int (*HudUnknown)")] + s[s.index("/* A picture's piece: the data"):s.index("static unsigned long* g_hud_gate_slot")] + "static int answers") + s[a:b] + MAIN, encoding="utf-8")
    exe = Path(t) / "t.exe"; subprocess.run(["g++", "-O1", "-w", "-I" + str(src), str(Path(t) / "t.cpp"), "-o", str(exe)], check=True)
    for conf in ("1 7 8 120", "2 7 8 120", "3 7 8 400", "4 7 8 400", "5 7 8 120", "6 7 8 160", "6 7 8 160 frame 2", "7 7 8 160", "8 7 8 160", "8 7 8 160 no answers", "9 7 8 160", "10 7 8 160"):
        (Path(t) / "hudview.on").write_bytes(conf.encode() + b"\n")
        o = subprocess.run([str(exe), pic] + ["2"] * ("frame" in conf) + ["n"] * ("answers" in conf), cwd=t, capture_output=True, text=True, check=True).stdout
        print("==", conf); print("\n".join("  " + l for l in o.splitlines() if not l.startswith("log")))
        bad += len(re.findall(r"CHECK \S+ 0", o))
        if conf[0] == "6": print("\n".join("  " + l for l in o.splitlines() if "looking" in l or "areas are" in l)); bad += "areas are done" not in o
        real = conf[0] in "891"  and conf[:2] != "1 "
        if real: print("\n".join("  " + l for l in o.splitlines() if "number" in l or "  bytes" in l or "coarser" in l)[:700])
        for i in range(12 if conf[0] == "6" or real else 0):
            h = VHud(); h.feed((Path(t) / f"mid{i}.bin").read_bytes()); left = {x: len(v) for x, v in h.items.items() if v and not (i & 1 and x in ((25, 26) if "frame" in conf else h.ARROW))}   # BMW's own arrow areas are its
            h.errors = [e for e in h.errors if e != "outside"]                       # the dots go past an area's end on purpose
            if left or h.errors or h.bmp or h.vis.get(19): print("  left in the middle", i, left, h.errors[:2], list(h.bmp)); bad += 1
        if real:                                             # on both kinds of cluster
            for packing in ("rle32", "rle16"):
                h = VHud(packing=packing); h.feed((Path(t) / "show.bin").read_bytes()); takes = conf[0] == "8" or (conf[0] == "9") == (packing == "rle32")
                views = {i.tobytes() for _, i in h.pics if i.getbbox()}; size = (Path(t) / "show.bin").stat().st_size
                print("  cluster", packing, "pictures", len(h.pics), "different", len(views), "of the other kind", h.refused, "bytes/s", size // 200, "errors", h.errors[:3])
                bad += bool(h.errors) + (len(views) != (3 if conf[0] == "8" else 1) if takes else len(h.pics) != 0)
                for k, name in enumerate(("card", "whole", "closer") if conf == "8 7 8 160" else ()): h.pics[k][1].save(here / f"plugin-{packing}-{name}.png")
                h.feed((Path(t) / "gone.bin").read_bytes()); bad += bool(h.windscreen().getbbox()) + bool(h.bmp) + bool(h.vis.get(19))
            continue
        h = VHud(); h.ARROW = (25, 26) if "frame" in conf else h.ARROW; h.feed((Path(t) / "show.bin").read_bytes())
        if conf[0] == "6": h.errors = [e for e in h.errors if e != "outside"]
        im = h.shown[-1][1]
        if conf[0] == "5": pics = {i.tobytes() for _, i in h.shown}; print("  different views", len(pics)); bad += len(pics) != 4
        low = max((q[1] for x in h.ARROW for p, _ in h.items[x].values() for q in p), default=0); bad += conf[0] != "1" and low > 76
        lit = sum(im.resize((126, 126), 0).convert("L").histogram()[1:]); size = (Path(t) / "show.bin").stat().st_size
        h.feed((Path(t) / "gone.bin").read_bytes()); left = any(h.vis.get(x) and h.items[x] for x in h.items)
        print("  pictures", len(h.shown), "lit cells", lit, "bytes/s", size // (60 if conf[0] == "5" else 15), "lowest line", low, "errors", h.errors[:3], "left after moving", left)
        bad += bool(h.errors) + (lit == 0) + left; im.save(here / ("plugin-mode%s.bin.png" % conf[0]))
print("FAILED" if bad else "ALL OK", bad); sys.exit(bool(bad))
