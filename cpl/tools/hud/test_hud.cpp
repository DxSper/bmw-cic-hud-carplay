/* test_hud.py: the plugin's own hud_out.h and libcicplay's own cpl_guidance.c, driven by a simulated phone and car. What it
 * sends to the cluster goes to files, for the virtual head-up display (vhud.py). */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "cpl_guidance.h"
#define CPL_ARROWS_ON "arrows.on"
#define CPL_HUDVIEW_ON "hudview.on"
#define IBA_N(a) (sizeof(a) / sizeof(a)[0])
#ifndef O_BINARY
#define O_BINARY 0
#endif
enum { JOB_VOICE = 2 };
static long g_longest = 0; static int g_logs = 1, g_session = 1, g_bmw = 0, g_no_pic = 0, g_sent = 0, g_most = 0, g_answers = 1, g_speed_cm_s = 0, g_not_taken = 0;
static long T = 1000, g_speed_ms = 0; static FILE* g_out; static unsigned char g_pic[2560 * 480];
extern "C" int test_clock(clockid_t, struct timespec* t) { t->tv_sec = T / 1000; t->tv_nsec = 0; return 0; }      /* cpl_guidance.c's */
static unsigned char g_state[256]; static unsigned g_state_n = 0; static int g_phone = 1;      /* the phone says its state every second */
static int busy() { return g_session; }
static int (*g_cp_busy)() = busy;
static long mono_ms() { return T; }
static int clog(const char* s) { printf("log: %s\n", s); return 0; }
static void clog_val(const char* s, int v) { printf("log: %s %d\n", s, v); }
static unsigned put_str(char* b, unsigned n, const char* s) { while (*s) b[n++] = *s++; return n; }
static unsigned put_int(char* b, unsigned n, int v) { return n + (unsigned)sprintf(b + n, "%d", v); }
static unsigned put_hex(char* b, unsigned n, unsigned long v) { return n + (unsigned)sprintf(b + n, "%lx", v); }
static void copy_str(char* to, const char* from, unsigned cap) { snprintf(to, cap, "%s", from); }
static int str_eq(const char* a, const char* b) { return !strcmp(a, b); }
static int file_exists(const char* p) { return access(p, 0) == 0; }
static void* (*g_late)(void*) = 0; static int g_hold = 0;      /* g_hold: a thread that has not run yet */
static int spawn(void* (*f)(void*)) { if (g_hold) g_late = f; else f(0); return 0; }
static int hmi_post(int) { return 1; }
static unsigned long iba_a(unsigned long a) { return a; }
static void* dlsym(void*, const char*) { return 0; }
struct timespec_t { long a, b; };
struct HudCmd; struct HudQueue;
static char* hud_proxy() { static char c; return &c; }
static int hud_bmw() { return g_bmw; }
static int hud_send(char*, const HudCmd* c);
#include "hud_out_test.h"
extern "C" int l1_peek(unsigned char* to, int every) {
    if (g_no_pic) return -1;
    for (int y = 0; y < 480; y += every) memcpy(to + y * 2560, g_pic + y * 2560, 2560);
    return 0;
}
static int hud_send(char*, const HudCmd* c) {
    if (g_not_taken) { --g_not_taken; return 0; }
    unsigned char m[HUD_GATE_BYTES + HVB_PIECE]; ++g_sent;
    if (c->fkt == 0x200) {                             /* goes the normal way; the cluster's answer, or none */
        unsigned char h[12] = {0, (unsigned char)(12 + c->len), 2, 0, 1, 2, 0x82, 0, 2, 0, 6, 1};
        fwrite(h, 1, 12, g_out); fwrite(c->b, 1, c->len, g_out);
        if (g_answers) { unsigned char d[4] = {0, c->b[1], 0, (unsigned char)(c->b[1] == 8 ? 16 : 19)}; hvb_answer(d, 4); }
        return 1;
    }
    unsigned n = hud_is_drawing(0x82, c->fkt, 6) ? hud_gate_message(m, 0x0102, 0x82, 0, c->fkt, 6, c->b, c->len) : 0;
    if (n && c->fkt == 0xc05) n = hvb_whole(m, n, c->b, c->len);
    fwrite(m, 1, n, g_out);
    return n != 0;
}
static int run(long ms) {                              /* the plugin's tick, 4 times a second; returns what was sent */
    int s0 = g_sent;
    for (long e = T + ms; T < e; T += 250) {
        if (g_speed_cm_s >= 0) g_speed_ms = T;
        if (g_phone && g_state_n && T % 1000 == 0) cpl_guidance_message(0x5201, g_state, g_state_n);
        int b = g_sent; if (hud_needs_tick()) hud_tick(T);
        if (g_sent - b > g_most) g_most = g_sent - b;
    }
    return g_sent - s0;
}
static void check(const char* what, int ok) { printf("CHECK %s %d\n", what, ok); }
static void part(const char* name) { if (g_out) fclose(g_out); g_out = fopen(name, "wb"); }
/* The phone's messages: [length][id][data] each. */
static unsigned char g_b[256]; static unsigned g_n;
static void p(int id, const void* d, unsigned n) { g_b[g_n++] = 0; g_b[g_n++] = (unsigned char)(n + 4); g_b[g_n++] = 0; g_b[g_n++] = (unsigned char)id; memcpy(g_b + g_n, d, n); g_n += n; }
static void maneuver(int no, int type, int angle, const char* road = "") {
    unsigned char a[2] = {0, (unsigned char)no}, t = (unsigned char)type, w[2] = {(unsigned char)(angle >> 8), (unsigned char)angle};
    g_n = 0; p(1, a, 2); p(3, &t, 1); if (*road) p(4, road, strlen(road) + 1); p(11, w, 2); cpl_guidance_message(0x5202, g_b, g_n);
}
static void guide(int state, int metres, const char* text, int unit, int next) {
    unsigned char s = (unsigned char)state, m[4] = {0, (unsigned char)(metres >> 16), (unsigned char)(metres >> 8), (unsigned char)metres}, u = (unsigned char)unit, n[2] = {0, (unsigned char)next};
    g_n = 0; p(1, &s, 1); p(10, m, 4); p(11, text, strlen(text) + 1); p(12, &u, 1); p(13, n, 2); cpl_guidance_message(0x5201, g_b, g_n); memcpy(g_state, g_b, g_state_n = g_n);
}
static void connect() {                                /* what hud_install does once HmiMain's code is recognised */
    HudAreas one = {1, 3, 7, 14, 15, 4, 63, 63, 11, 31, 22, 1, 2}, two = {11, 12, 13, 24, 25, 4, 63, 63, 1, 31, 0, 1, 0};
    g_hud_frames[0] = one; g_hud_frames[1] = two; g_hud_own = g_hud_at = two;
    g_hud_arrows = file_exists(CPL_ARROWS_ON); hv_read(); g_hud_ok = g_hud_arrows || g_hv_mode; g_hud_look = 2;
}
int main(int c, char** v) {
    FILE* f = fopen(v[1], "rb"); if (!f || fread(g_pic, 1, sizeof g_pic, f) != sizeof g_pic) return 3;
    fclose(f); g_answers = c < 3;
    {   /* small letters of central and eastern Europe become capitals (Lithuanian reported from an F10), capitals stay */
        static const unsigned char want[] = {1, 4, 1, 0x0c, 1, 0x18, 1, 0x16, 1, 0x2e, 1, 0x60, 1, 0x72, 1, 0x6a, 1, 0x7d, 1, 0x41, 1, 0x79, 1, 0x18, 0, 0};
        HudQueue q; memset(&q, 0, sizeof q); hud_road(&q, 2, "\xc4\x85\xc4\x8d\xc4\x99\xc4\x97\xc4\xaf\xc5\xa1\xc5\xb3\xc5\xab\xc5\xbe\xc5\x82\xc5\xba\xc4\x98");
        check("street_in_capitals_beyond_latin_1", q.n == 1 && q.c[0].len == 3 + sizeof want && !memcmp(q.c[0].b + 3, want, sizeof want));
    }
    part("off.bin"); connect(); maneuver(3, 2, 90); guide(1, 400, "400", 2, 3);
    check("without_switches_silent", run(5000) == 0);
    cpl_guidance_reset(); fclose(fopen("arrows.on", "wb")); connect();
    check("no_guidance_silent", run(5000) == 0);
    part("arrow.bin"); maneuver(3, 2, 90, "Rue de l\xe2\x80\x99\xc3\x89glise"); guide(1, 400, "0,4", 0, 3); check("arrow_comes", run(5000) > 0);
    check("arrow_stays_quiet", run(5000) == 0);
    part("silent.bin"); g_phone = 0; check("phone_silent_arrow_stays_a_while", run(8000) == 0); check("phone_silent_arrow_goes", run(5000) > 0 && !g_hud_shown); g_phone = 1; check("phone_back_arrow_back", run(3000) > 0 && g_hud_shown);
    part("arrow2.bin"); guide(1, 200, "200", 2, 3); check("distance_only", run(5000) < 6);
    /* Waze (up to 5.30): its name and "gives no maneuvers", nothing else. Another app's turn must not stay. Then the kind of data
     * its December 2026 beta is said to send, numbered beyond 64. */
    part("waze.bin"); g_n = 0; { unsigned char id[2] = {0, 42}, no = 0; p(0, id, 2); p(19, "Waze", 5); p(20, &no, 1); }
    check("waze_message_is_20_bytes_as_in_the_car_log", g_n == 20); cpl_guidance_message(0x5201, g_b, g_n); g_phone = 0;
    check("waze_without_maneuvers_clears_the_old_turn", run(3000) > 0 && !g_hud_shown && run(5000) == 0);
    { char a[32]; int gives = -1; check("waze_named_for_the_log", cpl_guidance_app(a, sizeof a, &gives) && !strcmp(a, "Waze") && !gives && !cpl_guidance_app(a, sizeof a, &gives)); }
    part("waze2.bin"); g_phone = 1; maneuver(6, 1, -90, "Rue B"); maneuver(70, 2, 90, "Rue A"); guide(1, 300, "300", 2, 70); check("waze_with_maneuvers_draws", run(5000) > 0 && g_hud_shown && g_hud_kind == HUD_TURN && g_hud_deg == 90);
    guide(1, 300, "300", 2, 6 + 64 * 2); run(3000); check("a_number_never_sent_shows_nothing", !g_hud_shown);
    guide(1, 200, "200", 2, 3); maneuver(3, 2, 90, "Rue de l\xe2\x80\x99\xc3\x89glise"); run(3000);
    part("arrow3.bin"); maneuver(4, 1, -90, "Boulevard du Mar\xc3\xa9""chal de Lattre de Tassigny, ancienne route nationale"); guide(1, 900, "900", 2, 4); check("next_turn", run(5000) > 0);
    part("bmw.bin"); g_bmw = 1; check("bmw_goes_first", run(5000) == 0); g_bmw = 0; run(5000);
    part("arrived.bin"); guide(2, 0, "0", 2, 4); check("arrival_takes_it_away", run(5000) > 0 && run(5000) == 0 && !hud_needs_tick());
    part("next.bin"); guide(1, 900, "900", 2, 4); run(5000); part("lost.bin"); g_session = 0; cpl_guidance_reset(); check("session_end_takes_it_away", run(5000) > 0 && !hud_needs_tick());
    g_session = 1; connect(); check("comes_back_after_reconnect", run(3000) == 0);
    /* From the head-up display back to the standard set: the session ends with an arrow shown, the switches go, the phone returns. */
    /* Guidance cut while the arrow's commands are still waiting: they are not sent any more, only what takes it away. */
    for (int t = 1; t < 12; ++t) {
        char n[24]; sprintf(n, "cut%d.bin", t); part(n); maneuver(3, 2, 90); guide(1, 400, "400", 2, 3); run(t * 250);
        sprintf(n, "after%d.bin", t); part(n); long t0 = T; guide(2, 0, "0", 2, 3); while (hud_needs_tick() && T - t0 < 20000) run(250);
        if (T - t0 > g_longest) g_longest = T - t0;
    }
    printf("longest time to an empty display: %ld ms\n", g_longest); check("cut_guidance_goes_at_once", g_longest <= 1000);
    part("std0.bin"); maneuver(3, 2, 90); guide(1, 400, "400", 2, 3); check("arrow_again", run(5000) > 0);
    part("std1.bin"); g_session = 0; run(5000); cpl_guidance_reset(); run(5000);
    part("std2.bin"); unlink("arrows.on"); g_session = 1; connect(); maneuver(3, 2, 90); guide(1, 400, "400", 2, 3); g_speed_cm_s = 0;
    check("standard_again_silent", run(60000) == 0 && !hud_needs_tick() && !g_hud_ok);
    cpl_guidance_reset(); static const char* const kind[3] = {"32", "16", "0"};
    for (int k = 0; k < 3; ++k) {
        char n[24]; f = fopen("hudview.on", "wb"); fputs(kind[k], f); fclose(f); connect(); g_speed_cm_s = 0;
        sprintf(n, "pic%s.bin", kind[k]); part(n); g_most = 0; check("picture_comes", run(k == 2 ? 200000 : 40000) > 0);
        sprintf(n, "gone%s.bin", kind[k]); part(n); g_speed_cm_s = 500; run(6000); check("moving_takes_it_away", run(5000) == 0 && !g_hv_on);
        g_speed_cm_s = -1; check("speed_unknown_silent", run(9000) == 0); g_speed_cm_s = 0;
        part("x.bin"); g_bmw = 1; check("bmw_silent", run(5000) == 0); g_bmw = 0;
        run(20000); g_no_pic = 1; run(20000); check(k == 2 ? "no_picture_cards_go_on" : "no_picture_silent", (run(9000) == 0) == (k < 2)); g_no_pic = 0;
        run(20000); g_session = 0; run(9000); check("session_end", run(5000) == 0 && !hud_needs_tick()); g_session = 1;
        check("not_too_much_at_once", g_most <= HV_ROOM);
        if (k < 2) { run(5000); g_hud_bad += 9; run(9000); check("refused_goes_off", run(5000) == 0 && !g_hv_mode); }
        printf("most %d\n", g_most);
    }
    /* The gateway takes nothing for a moment: tried again, nothing is lost. For longer: off, and the next Connect is a new start. */
    f = fopen("hudview.on", "wb"); fputs("32", f); fclose(f); connect(); g_speed_cm_s = 0; g_session = 1; part("busy.bin");
    run(1500); g_not_taken = 5; run(30000); check("not_taken_for_a_moment_goes_on", g_hud_ok && g_hvb_seen);
    g_speed_cm_s = 500; run(1000); g_speed_cm_s = 0; g_not_taken = 1000; run(9000); check("never_taken_goes_off", !g_hud_ok && !g_hud_q.n && g_not_taken >= 990); g_not_taken = 0;
    connect(); part("again.bin"); run(30000); check("on_again_after_a_connect", g_hud_ok && g_hvb_seen);
    if (g_answers) {                                   /* the numbers come after the wait, and others than those taken */
        connect(); g_speed_cm_s = 500; run(3000); g_speed_cm_s = 0; g_hvb_frame = g_hvb_area = 0; g_answers = 0; run(30000);
        check("without_numbers_the_usual_ones", g_hvb_to == HVB_AREA && g_hvb_seen);
        part("late.bin"); unsigned char d[4] = {0, 4, 0, 20}; hvb_answer(d, 4); run(30000); check("late_number_is_used", g_hvb_to == 20 && g_hvb_seen && !g_hud_q.n);
        d[3] = 19; hvb_answer(d, 4); g_answers = 1; run(30000);
    }
    g_no_pic = 1; f = fopen("hudview.on", "wb"); fputs("0", f); fclose(f); connect(); g_speed_cm_s = 500; run(3000); g_speed_cm_s = 0; part("dark.bin"); run(60000); g_no_pic = 0;
    /* The session ends while a picture is being made, which is only done in the next session: it is not shown there. */
    f = fopen("hudview.on", "wb"); fputs("32", f); fclose(f); connect(); g_speed_cm_s = 0; g_session = 1; run(3000); g_hold = 1;
    for (int i = 0; i < 40 && !g_late; ++i) run(250);
    int had = g_late != 0; g_session = 0; run(5000); g_session = 1; connect(); run(2000);
    void* (*late)(void*) = g_late; g_late = 0; if (late) late(0);
    g_hold = 0; unsigned stale = g_hvb_sum; for (unsigned i = 0; i < sizeof g_pic; i += 2) { g_pic[i] = 0x80; g_pic[i + 1] = 235; } part("stale.bin"); unsigned first = 0; g_hvb_seen = 0; for (int i = 0; i < 80 && !first; ++i) { run(250); first = g_hvb_seen; }
    check("late_picture_not_shown", had && first && first != stale);
    return 0;
}
