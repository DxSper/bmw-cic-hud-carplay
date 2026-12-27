"""Test of CarPlay's dark look on a PC: python test_dark_mode.py [source folder] (needs g++). It takes the plugin's decision
(dark_mode.h, cpl_hmi.cpp) and the sending (cicplay.c, airplay.c, ap_session.c) out of the sources and plays a car and a
phone around them: what is the phone told, and when? What an app on the phone makes of it is not tested. Exit status 0: all well."""
import re, subprocess, sys, tempfile
from pathlib import Path
src = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).resolve().parent / "../src")
def body(file, start, end="\n}\n"):
    s = (src / file).read_text(encoding="utf-8"); assert s.count(start) == 1, (file, start); a = s.index(start); return s[a:s.index(end, a)] + end
hmi = "plugin/cpl_hmi.cpp"; install = body(hmi, "static void dark_install(void* self) {", "    const DarkBuild* db = 0;").replace("    const DarkBuild* db = 0;", "    g_dark_ok = self != 0;\n}\n")
s = (src / hmi).read_text(encoding="utf-8"); waits = "static int dark_waits() { return"
waits = "static int g_dark_waited = 0;\n" + s[s.index(waits):s.index("\n", s.index(waits))] + "\n" if waits in s else "static int dark_waits() { return 0; }\n"      # before the fix: never
loop = body("cic/cicplay.c", "        int night_now = g_night;", "\n        }\n")
CODE = r'''
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include "plugin/dark_mode.h"
using namespace std;
template <class... A> static void LOGI(A...) {}        /* a function: the sending happens in an argument */
#define atomic_load(p) (p)->load()
#define atomic_store(p, v) (p)->store(v)
#define pthread_mutex_lock(m) (void)0
#define pthread_mutex_unlock(m) (void)0
struct ap_pl { int night = -1; ap_pl* params = 0; };
static ap_pl* ap_pl_dict() { return new ap_pl; }
static ap_pl* ap_pl_bool(bool b) { ap_pl* p = new ap_pl; p->night = b; return p; }
static ap_pl* ap_pl_str(const char*) { return new ap_pl; }
static void ap_pl_set(ap_pl* d, const char* k, ap_pl* v) { if (!strcmp(k, "nightMode")) d->night = v->night; if (!strcmp(k, "params")) d->params = v; }
static string told; static int channel = 0;            /* what the phone was told, in order; its event connection is up */
struct airplay_server { atomic<int> night_mode{-1}; int lock; };
struct ap_session { airplay_server* server; };
static int send_command(airplay_server*, ap_pl* c) { if (!channel) return -1; told += c->params->night ? 'D' : 'L'; return 0; }
static int ap_session_command(ap_session*, ap_pl* c) { return send_command(0, c); }
static void wake_worker() {}
static void clog(const char*) {} static void clog_val(const char*, int) {} static void dark_line() {}
struct DarkSignal { int raw, last, pushed, refused; long ask; char* told; };
static DarkSignal g_dark_s[2];
static int g_dark_ok = 0, g_dark_why, g_dark = -1, g_dark_mode, g_dark_told, g_dark_day_gone; static long g_dark_read, g_dark_since;
static int g_file = DARK_NEVER; static int dark_file() { return g_file; }
#define TAG ""
static volatile int g_night = -1;
@CODE@
static airplay_server* airplay = 0; static int night_was;
static void loop() {
@LOOP@
}
static int bad = 0;
static void expect(const char* what, const string& want) { bool ok = told == want; printf("%s %s: the phone was told \"%s\"%s%s\n", ok ? "ok     " : "FAILED ", what, told.c_str(), ok ? "" : ", expected ", ok ? "" : want.c_str()); bad += !ok; told.clear(); }
static void check(const char* what, int ok) { printf("%s %s\n", ok ? "ok     " : "FAILED ", what); bad += !ok; }
static void car(int beam, int day) { if (!g_dark_ok) return; if (beam >= 0) g_dark_s[0].last = beam; if (day >= 0) g_dark_s[1].last = day; dark_decide(); if (airplay) loop(); }
static void connect(int mode) {                        /* Connect: the plugin first, then libcicplay's session */
    g_file = mode; channel = 0; told.clear(); dark_install((void*)1);
    if (dark_mode_of(dark_word(mode), (int)strlen(dark_word(mode))) == DARK_NEVER) g_night = -1;      /* cicplay.c, session start */
    airplay = new airplay_server; night_was = -1; loop();
}
static void phone() { channel = 1; ap_session s = {airplay}; send_night_mode(&s); loop(); }
int main() {
    for (int m = 0; m < DARK_MODES; ++m) check("the saved word is read back", dark_mode_of(dark_word(m), (int)strlen(dark_word(m))) == m);
    connect(DARK_NEVER); phone(); car(1, 2); expect("never: the phone keeps its own look", "");
    connect(DARK_ALWAYS); phone(); expect("always: dark from the first message on", "D"); car(0, 1); car(1, 2); expect("always: the car's light changes nothing", "");
    connect(DARK_WITH_LIGHTS); check("the car is asked before the phone's session", dark_waits()); phone(); expect("lights, after an always session: nothing old is told before the car has answered", "");
    car(0, 1); expect("lights: off", "L"); check("asked no more", !dark_waits());
    car(1, -1); car(1, -1); car(3, -1); car(0, -1); expect("lights: on, on, invalid, off", "DL");
    connect(DARK_WITH_LIGHTS); car(1, 2); phone(); expect("lights on before the phone comes: one message, dark", "D");
    connect(DARK_AT_NIGHT); car(1, -1); phone(); expect("at night, only the beam known: nothing yet", ""); car(-1, 1); car(0, 2); car(-1, 1); expect("at night: day, night, day whatever the beam does", "LDL");
    connect(DARK_AT_NIGHT); car(1, -1); g_dark_day_gone = 1; car(1, -1); phone(); expect("at night in a car that does not say so: the beam decides", "D");
    dark_set(DARK_ALWAYS); loop(); expect("always chosen while dark: no second message", ""); dark_set(DARK_NEVER); loop(); expect("never chosen during a session: light", "L");
    connect(DARK_NEVER); phone(); expect("never at the next Connect: the phone's own look again", "");
    connect(DARK_WITH_LIGHTS); int n = 0; while (dark_waits() && n < 1000) ++n; check("a car that never answers is not asked for ever", n > 0 && n < 100);
    puts(bad ? "FAILED" : "ALL OK"); return bad != 0;
}
'''
code = "\n".join((body("cic/cicplay.c", "void cicplay_night(int night)"), body(hmi, "static void dark_decide() {"), waits, body(hmi, "static void dark_set(int mode) {"), install,
                  body("airplay/airplay.c", "int airplay_set_night_mode("), body("airplay/ap_session.c", "static void send_night_mode(")))
with tempfile.TemporaryDirectory() as t:
    (Path(t) / "t.cpp").write_text(CODE.replace("@CODE@", code).replace("@LOOP@", loop), encoding="utf-8")
    subprocess.run(["g++", "-w", "-O1", "-I" + str(src), str(Path(t) / "t.cpp"), "-o", str(Path(t) / "t.exe")], check=True)
    sys.exit(subprocess.run([str(Path(t) / "t.exe")]).returncode)
