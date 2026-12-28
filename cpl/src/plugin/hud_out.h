/* The factory head-up display (and the cluster's own arrow area): the phone's turn arrows and, as an experiment, CarPlay's
 * picture. All of it is here and in hud_arrow.h, hud_view.h; the plugin calls hud_install, hud_restore, hud_tick and
 * hud_needs_tick. Two switches, read at each Connect: arrows.on, hudview.on. Without them nothing is looked for or hooked.
 *
 * Sent through HmiMain's own proxy of the cluster's drawing terminal (CPxyHUD_Terminal, FBlock 0x82, which
 * HmiMain uses for the HUD's settings): a message is made and addressed as its setters do, then gets our function number.
 * Operation 6 (start with result), whose sender handle is the area's number: that is how BMW's navigation here sends it
 * (CicHighEceUsaSecond, SetVisibility at 0x089e70c4) and how the cluster finds the area. HmiMain knows no
 * such functions: their answers end in its "unknown function" entry (vtable entry 11), which is wrapped only to count
 * them for the log. BMW's navigation draws from another process into the same areas and goes first: nothing is sent
 * while HmiMain says its guidance is on (CRG_GuidanceActive), or as long as that is not known.
 * Only in the builds whose code was read (fingerprints), only on the HMI thread. */
#ifndef CPL_HUD_OUT_H
#define CPL_HUD_OUT_H
#include "hud_view.h"
static const HudCode kHudCode1123B[] = {
    {0x08ce691cUL, 0x3a, 0xf3ddadc0u},    /* the proxy, 0 if there is none */
    {0x08d1e904UL, 0x2a, 0x8bc69e75u},    /* message: make */
    {0x08d1a3a8UL, 0xc2, 0xa4112d55u},    /*          address */
    {0x08d1df84UL, 0x20, 0x86584b49u},    /*          add 16 bits */
    {0x08d1de34UL, 0x20, 0x16478591u},    /*          add 8 bits */
    {0x08d1a490UL, 0xa6, 0xe98ef3e2u},    /*          send */
    {0x0820cac0UL, 0x14, 0xed2848d2u},    /*          end */
    {0x08d15dccUL, 0xe8, 0xed3900e7u},    /* a message comes in: entry 11 is called with it in r11 */
    {0x08c103ccUL, 0x3a, 0xc10c1b1eu},    /* the navigation's proxy, as BMW's menus get it; 0 if there is none */
    {0x08d08108UL, 0x3ac, 0xf7330806u},   /* CSvcPlatformHB: a MOST message to the gateway (vtable entry 18) */
    {0x08d07060UL, 0x52, 0xd9eec5fau},    /* the gateway's channel: open? */
    {0x08d070bcUL, 0x90, 0x0e9fcb70u},    /*                        write */
};
/* The same functions in B1107-501-1123S, found by the fingerprints above (same length, same bytes), except the gateway's
 * (entry 9): its own bytes, with the same channel (+2320) and the same open / write (entries 10, 11) as in 1123B. Its
 * "unknown function" entry is 0x08d0dd28 (1123B: 0x08d0c960); +1736 is CHUDSelection in both. */
static const HudCode kHudCode1123S[] = {
    {0x08ce7ce4UL, 0x3a, 0xf3ddadc0u},
    {0x08d1fcccUL, 0x2a, 0x8bc69e75u},
    {0x08d1b770UL, 0xc2, 0xa4112d55u},
    {0x08d1f34cUL, 0x20, 0x86584b49u},
    {0x08d1f1fcUL, 0x20, 0x16478591u},
    {0x08d1b858UL, 0xa6, 0xe98ef3e2u},
    {0x0820cc80UL, 0x14, 0xed2848d2u},
    {0x08d17194UL, 0xe8, 0xed3900e7u},
    {0x08c11640UL, 0x3a, 0xc10c1b1eu},
    {0x08d094d0UL, 0x3ac, 0x6d1ef3c3u},
    {0x08d08428UL, 0x52, 0xd9eec5fau},
    {0x08d08484UL, 0x90, 0x0e9fcb70u},
};
static const HudCode* g_hud_code = kHudCode1123B;   /* the build's table, chosen in hud_install */
static unsigned long g_hud_unknown_fn = 0x08d0c960UL;
enum { HUD_PROXY_FN = 1736, HUD_NAV_ACTIVE = 5312, HUD_PER_TICK = 14 };
static volatile int g_hud_ok = 0;                  /* code checked, areas found, switch on */
static unsigned long g_hud_vptr = 0, g_hud_nav_vptr = 0;
static HudQueue g_hud_q;
static int g_hud_shown = 0, g_hud_why = -1, g_hud_logged = 0;
static unsigned g_hud_buf = 0; static int g_hud_kind = -1, g_hud_deg = 0;
static char g_hud_dist[8], g_hud_unit[4];
static unsigned long* g_hud_slot = 0; static unsigned long g_hud_orig = 0;
static volatile unsigned g_hud_sent = 0, g_hud_good = 0, g_hud_bad = 0;
static volatile unsigned g_hud_bad_fkt = 0, g_hud_bad_op = 0;
static volatile unsigned g_hvb_frame = 0, g_hvb_area = 0, g_hvb_answers = 0;   /* hud_view.h, modes 8 to 10: the numbers of the areas made for us */
static volatile unsigned long g_hud_buffer_vt = 0;  /* a message's data: a buffer object at +12 (its vtable, the data at +4, how much at +12) */
static HvBitmap g_hvb;                             /* the picture; not changed while its pieces are being sent */
static void hvb_answer(const unsigned char* d, unsigned n) {   /* to 200: our number and the area's */
    g_hvb_answers = g_hvb_answers + 1;
    /* HmiMain sends the message with our number's high byte set to 0 (seen in its MOST messages), so it comes back as 0 */
    if (n >= 4 && (!d[0] || d[0] == HVB_HANDLE) && !d[2] && d[3]) { if (d[1] == 8) g_hvb_frame = d[3]; else if (d[1] == 4) g_hvb_area = d[3]; }
}
typedef int (*HudUnknown)(void*, unsigned);
extern "C" int cpl_hud_answer(void* self, unsigned fkt, const unsigned char* msg) {
    if (msg && *(const unsigned short*)(msg + 6) == fkt && fkt >= 0x200) {
        unsigned op = msg[8];
        const unsigned long* b = (const unsigned long*)(msg + 12);
        if (op == 0x0d && fkt == 0x200 && g_hud_buffer_vt && b[0] == g_hud_buffer_vt && b[1] && b[3] < 256) hvb_answer((const unsigned char*)b[1], (unsigned)b[3]);
        if (op == 0x0d || op == 0x0c) g_hud_good = g_hud_good + 1;
        else { g_hud_bad = g_hud_bad + 1; g_hud_bad_fkt = fkt; g_hud_bad_op = op; }
        return 1;                                  /* known: HmiMain makes no error of it */
    }
    return ((HudUnknown)g_hud_orig)(self, fkt);
}
#if defined(__SH4__) || defined(__sh__)
/* The caller keeps the message in r11 (checked by fingerprint): pass it on as the third argument. */
extern "C" int cpl_hud_unknown(void*, unsigned);
__asm__(".text\n\t.align 2\n\t.globl cpl_hud_unknown\n\t.type cpl_hud_unknown,@function\n"
        "cpl_hud_unknown:\n\tmov.l 1f,r0\n\tbraf r0\n\tmov r11,r6\n\tnop\n"
        "1:\t.long cpl_hud_answer-cpl_hud_unknown-6\n");
#else
extern "C" int cpl_hud_unknown(void* self, unsigned fkt) { return cpl_hud_answer(self, fkt, 0); }
#endif
/* Every MOST message of HmiMain comes by here, on its way to the gateway and under the caller's lock. Only our drawing
 * commands are sent by us, with the area kept (hud_gate_message); all others go on as they were. */
enum { HUD_GATE_CHANNEL = 2320 };                  /* the channel, in CSvcPlatformHB */
typedef int (*HudGate)(void*, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, const unsigned char*);
/* A picture's piece: the data after the head. */
static unsigned hvb_whole(unsigned char* m, unsigned n, const unsigned char* head, unsigned len) {
    const unsigned char* d = 0; int more = hvb_piece(&g_hvb, head, len, &d);
    for (int i = 0; i < more; ++i) m[n++] = d[i];
    m[0] = (unsigned char)(n >> 8); m[1] = (unsigned char)n;
    return more ? n : 0;
}
static unsigned long* g_hud_gate_slot = 0; static unsigned long g_hud_gate_orig = 0;
static volatile unsigned g_hud_kept = 0, g_hud_lost = 0;
extern "C" int cpl_hud_gate(void* self, unsigned own, unsigned device, unsigned block, unsigned instance, unsigned fkt, unsigned op,
                            unsigned len, const unsigned char* data) {
    if (hud_is_drawing(block & 255, fkt & 0xffff, op)) {
        unsigned char m[HUD_GATE_BYTES + HVB_PIECE];
        char* channel = (char*)self + HUD_GATE_CHANNEL;
        unsigned n = hud_gate_message(m, device & 0xffff, block & 255, instance & 255, fkt & 0xffff, op, data, len);
        if (n && (fkt & 0xffff) == 0xc05) n = hvb_whole(m, n, data, len);
        int ok = n && ((int (*)(void*))g_hud_code[10].at)(channel) &&
                 ((int (*)(void*, const void*, unsigned))g_hud_code[11].at)(channel, m, n);
        if (ok) g_hud_kept = g_hud_kept + 1; else g_hud_lost = g_hud_lost + 1;
        return ok;
    }
    return ((HudGate)g_hud_gate_orig)(self, own, device, block, instance, fkt, op, len, data);
}
static void hud_log(int why) {
    static const char* const t[] = {"drawing", "no guidance from the phone", "BMW's navigation guides: ours steps aside",
                                    "BMW's guidance state not known yet", "no channel to the cluster", "channel not connected"};
    if (why == g_hud_why) return;
    g_hud_why = why;
    clog("hud:"); clog(t[why]);
}
/* HmiMain's proxy if it can send, else 0. */
static char* hud_proxy() {
    char* p = (char*)((void* (*)(int))g_hud_code[0].at)(0);
    if (!p || *(unsigned long*)p != g_hud_vptr) { hud_log(4); return 0; }
    char* fn = p + HUD_PROXY_FN;
    if (*(char**)(fn + 20) != p || *(int*)(p + 88) != 2 || !*(void**)(p + 52)) { hud_log(5); return 0; }
    return fn;
}
static HudAddress g_hud_bmw_at;                    /* BMW's navigation's address of the cluster */
static int hud_send(char* fn, const HudCmd* c) {
    unsigned long m[16] = {0};
    ((void (*)(void*, int))g_hud_code[1].at)(m, -1);
    g_hud_buffer_vt = m[3];
    int ok = ((int (*)(void*, void*, int))g_hud_code[2].at)(fn, m, 6);
    unsigned char* h = (unsigned char*)m;
    if (g_logs && !g_hud_logged) {
        g_hud_logged = 1;
        char t[120]; unsigned n = put_str(t, 0, "hud: channel device="); n = put_hex(t, n, *(unsigned short*)(h + 2));
        n = put_str(t, n, " block="); n = put_int(t, n, h[4]); n = put_str(t, n, "."); n = put_int(t, n, h[5]);
        n = put_str(t, n, " addressed="); n = put_int(t, n, ok); t[n] = 0; clog(t);
    }
    if (ok && h[4] == 0x82) {
        if (g_hud_bmw_at.known && h[5] != g_hud_bmw_at.instance) {     /* as BMW's navigation says it */
            static int told = 0;
            if (!told) { told = 1; clog_val("hud: BMW's instance used instead of", h[5]); }
            h[5] = (unsigned char)g_hud_bmw_at.instance;
        }
        *(unsigned short*)(h + 6) = c->fkt;
        ok = ((int (*)(void*, unsigned))g_hud_code[3].at)(m, (unsigned)c->b[0] << 8 | c->b[1]);      /* the area */
        for (int i = 2; ok && i < c->len; ++i) ok = ((int (*)(void*, unsigned))g_hud_code[4].at)(m, c->b[i]);
        if (ok) ok = ((int (*)(void*, void*))g_hud_code[5].at)(fn, m);
        if (ok) g_hud_sent = g_hud_sent + 1;
    } else ok = 0;
    ((void (*)(void*))g_hud_code[6].at)(m);
    return ok;
}
/* BMW's own guidance: 1 on, 0 off, -1 not known. Asked of the navigation BMW's menus use. */
static int hud_bmw() {
    char* nav = (char*)((void* (*)(int))g_hud_code[8].at)(0);
    char* a = nav + HUD_NAV_ACTIVE;
    if (!nav || *(unsigned long*)a != g_hud_nav_vptr || !((int (*)(void*))iba_a(0x08d1ae64UL))(a)) return -1;
    return *(int*)(a + 124) != 0;
}
static int g_hud_exit = 0, g_hud_left = 0;         /* the exit's number and the traffic's side in the picture */
static int g_hud_bar_sent = -1;                    /* the countdown bar's value on show, -1: it is hidden */
static int g_hud_bar_span = 0, g_hud_bar_m = 0;    /* the distance at which it is full, for this turn; the last distance */
static char g_hud_road[64];                        /* the street on show */
static HudAreas g_hud_own, g_hud_frames[2];        /* the frame for the guidance; both as read */
static int g_hud_arrows = 0;                       /* arrows.on */
static int g_hv_mode = 0, g_hv_on = 0;             /* hudview.on; below: CarPlay's picture */
static void hud_forget() { g_hud_bar_sent = -1; g_hud_q.n = 0; g_hud_shown = 0; g_hud_kind = -1; g_hud_dist[0] = g_hud_unit[0] = 1; g_hud_dist[1] = g_hud_unit[1] = 0; g_hud_road[0] = 1; g_hud_road[1] = 0; }
static int hud_session() { return g_cp_busy && g_cp_busy(); }
static int hud_guides(struct cpl_guidance* g) { return g_hud_arrows && cicplay_guidance(g) && g->active; }
/* Guidance counts only in a session: after an abrupt end it stays "active", and the worker then never finished, so
 * Connect said "Closing..." for ever. An arrow still up or queued is cleared by the ticks. */
static int hud_needs_tick() {
    struct cpl_guidance g;
    return g_hud_ok && (g_hud_shown || g_hud_q.n || g_hv_on || (hud_session() && (g_hv_mode || hud_guides(&g))));
}
/* The areas' numbers, from the memory of BMW's navigation (another process): only read, once per Connect, on a thread of
 * its own. 0 not looked yet, 1 looking, 2 done. The object's place is kept for the next Connect. */
static volatile int g_hud_look = 0;
/* Not found (seen when connected while driving) -> looked for
 * again every HUD_RETRY_MS while the phone guides, HUD_RETRIES times a session at most. */
static volatile int g_hud_unfound = 0;
static long g_hud_retry_ms = 0; static int g_hud_retries = 0;
enum { HUD_RETRY_MS = 60000, HUD_RETRIES = 20 };
static int g_hud_nav_pid = 0; static unsigned long g_hud_nav_at = 0;
static int hud_peek(int fd, unsigned long at, void* to, unsigned n) {
    return lseek(fd, (long)at, 0) == (long)at ? read(fd, to, n) : -1;
}
static int hud_open_as(int pid) {
    char p[32]; unsigned n = put_str(p, 0, "/proc/"); n = put_int(p, n, pid); n = put_str(p, n, "/as"); p[n] = 0;
    return open(p, 0 /* O_RDONLY */);
}
static void* hud_look_thread(void*) {
    static unsigned char block[16384], o[HUDR_BYTES];
    static const unsigned char code[8] = {0x86, 0x2f, 0x53, 0x68, 0x96, 0x2f, 0x63, 0x69};   /* at 0x089cda2c: this program, this build */
    int fd = -1, found = 0; long t0 = mono_ms(); unsigned long read_kb = 0, seen_kb = 0;
    if (g_hud_nav_pid) {
        fd = hud_open_as(g_hud_nav_pid);
        found = fd >= 0 && g_hud_nav_at && hud_peek(fd, g_hud_nav_at, o, sizeof o) == (int)sizeof o && hud_is_renderer(o);
        if (!found) { if (fd >= 0) close(fd); fd = -1; g_hud_nav_pid = 0; g_hud_nav_at = 0; }
    }
    for (int pid = 2; fd < 0 && pid < 128; ++pid) {
        unsigned char c[8];
        int f = hud_open_as(pid);
        if (f < 0) continue;
        int same = hud_peek(f, 0x089cda2cUL, c, 8) == 8;
        for (int i = 0; i < 8; ++i) same &= c[i] == code[i];
        if (same) { fd = f; g_hud_nav_pid = pid; } else close(f);
    }
    for (unsigned long at = 0x0a000000UL; fd >= 0 && !found && at < 0x14000000UL;) {
        int n = hud_peek(fd, at, block, sizeof block);
        if (n < 4) { at += 4096; continue; }                   /* nothing there */
        for (int i = 0; i + 4 <= n && !found; i += 4)
            if (hud_word(block + i) == HUDR_VPTR && hud_peek(fd, at + i, o, sizeof o) == (int)sizeof o) {
                if (hud_is_renderer(o)) { found = 1; g_hud_nav_at = at + i; }
            }
        at += n & ~3; read_kb += n >> 10;
        if (read_kb - seen_kb >= 256) { seen_kb = read_kb; struct timespec ts = {0, 5000000}; nanosleep(&ts, 0); }   /* the CIC goes first */
    }
    int frame = found ? hud_frame_of(o) : 1, own = 0;
    for (int i = 0; found && i < 2; ++i) {
        g_hud_frames[i] = g_hud_at; g_hud_frames[i].area = 0;
        if (hud_areas_from(o, i + 1, &g_hud_frames[i]) && i + 1 == frame) own = 1;
    }
    if (found && !own && frame == 2 && g_hud_frames[0].area) { frame = 1; own = 1; }
    if (own) g_hud_at = g_hud_frames[frame - 1];
    else {
        g_hud_ok = 0; g_hud_unfound = 1;
        clog("hud: off, the cluster's areas were not found in BMW's navigation (looked for again while it guides)");
    }
    if (own && g_hud_unfound) { g_hud_unfound = 0; g_hud_ok = 1; clog_val("hud: found on a later look, on again; look", g_hud_retries); }
    unsigned char mid[8] = {0}, size[8] = {0};
    int middle = fd >= 0 && hud_peek(fd, HUDD_MIDDLE, mid, 8) == 8 && hud_middle_from(mid, &g_hud_at);
    if (fd >= 0 && hud_peek(fd, HUDD_SIZE, size, 8) == 8 && middle && own && o[HUDR_KIND] == 2) hud_square_from(size, &g_hud_at);
    for (int i = 0; i < 2; ++i) { g_hud_frames[i].cx = g_hud_at.cx; g_hud_frames[i].cy = g_hud_at.cy; g_hud_frames[i].half = g_hud_at.half; g_hud_frames[i].native = g_hud_at.native; }
    g_hud_own = g_hud_at;
    HudAddress bmw = {0, 0, 0, 0};
    {
        unsigned char b[HUDT_BYTES]; unsigned long to = found ? hud_word(o + HUDR_DEVICE) : 0;
        if (to && hud_peek(fd, to + HUDT_VISIBLE, b, HUDT_BYTES) == HUDT_BYTES && (to = hud_connection_of(b)) != 0 &&
            hud_peek(fd, to, b, HUDC_BYTES) == HUDC_BYTES) hud_address_from(b, &bmw);
    }
    g_hud_bmw_at = bmw;
    if (g_logs) {
        char t[160]; unsigned n = put_str(t, 0, "hud: BMW's address known="); n = put_int(t, n, bmw.known);
        n = put_str(t, n, " device="); n = put_hex(t, n, bmw.device); n = put_str(t, n, " block="); n = put_int(t, n, (int)bmw.block);
        n = put_str(t, n, "."); n = put_int(t, n, (int)bmw.instance); t[n] = 0; clog(t);
    }
    if (g_logs) {
        char t[240]; unsigned n = put_str(t, 0, "hud: BMW's navigation pid="); n = put_int(t, n, g_hud_nav_pid);
        n = put_str(t, n, " object="); n = put_hex(t, n, g_hud_nav_at); n = put_str(t, n, " ms="); n = put_int(t, n, (int)(mono_ms() - t0));
        n = put_str(t, n, " KB="); n = put_int(t, n, (int)read_kb); t[n] = 0; clog(t);
        n = put_str(t, 0, own ? "hud: areas from this cluster:" : "hud: areas not read:");
        n = put_str(t, n, " frame="); n = put_int(t, n, HUD_AREA); n = put_str(t, n, " arrow="); n = put_int(t, n, HUD_BUF_A);
        n = put_str(t, n, "/"); n = put_int(t, n, HUD_BUF_B); n = put_str(t, n, " distance="); n = put_int(t, n, HUD_DIST);
        n = put_str(t, n, " unit="); n = put_int(t, n, HUD_UNIT); n = put_str(t, n, " instead of frame="); n = put_int(t, n, g_hud_at.other); n = put_str(t, n, " colour="); n = put_int(t, n, g_hud_at.colour);
        n = put_str(t, n, "; frame 1: area="); n = put_int(t, n, g_hud_frames[0].area); n = put_str(t, n, " bar="); n = put_int(t, n, g_hud_frames[0].bar); n = put_str(t, n, " street="); n = put_int(t, n, g_hud_frames[0].road); n = put_str(t, n, " native="); n = put_int(t, n, g_hud_at.native); t[n] = 0; clog(t);
        n = put_str(t, 0, middle ? "hud: drawn around " : "hud: drawn, not read, around "); n = put_int(t, n, g_hud_at.cx);
        n = put_str(t, n, ","); n = put_int(t, n, g_hud_at.cy); n = put_str(t, n, " display="); n = put_int(t, n, (int)hud_word(size));
        n = put_str(t, n, "x"); n = put_int(t, n, (int)hud_word(size + 4)); t[n] = 0; clog(t);
    }
    if (fd >= 0) close(fd);
    g_hud_look = 2;
    return 0;
}
/* The countdown bar's value for the phone's distance, -1 without one. Full at 800 m in town, 1600 m above 70 km/h; which of
 * them is settled when a turn comes up, so the bar does not jump on the way. */
static int hud_bar_now(long now, const struct cpl_guidance* g) {
    int m = g->metres > 100000 ? 100000 : g->metres;
    if (m <= 0) return -1;
    if (!g_hud_bar_span || m > g_hud_bar_m + 150)
        g_hud_bar_span = g_speed_cm_s >= 1950 && now - g_speed_ms < 5000 ? 1600 : 800;
    g_hud_bar_m = m;
    return hud_bar_of(m, g_hud_bar_span);
}
/* ---- CarPlay's picture (hud_view.h), hudview.on: an experiment, not seen on a windshield yet ----
 * Only on a head-up display's 126 x 126 kind, only while the car is known to stand (a fresh speed under 1 m/s), and only
 * while neither BMW nor the phone guides. A thread reads and packs the picture; the HMI thread only sends.
 * hudview.on holds the way of packing: 32 (or empty) as BMW's own CIC navigation, 16 as Continental clusters take it, 0 tries
 * both in turn, each with a test card, the whole picture and a closer part. Before each card a triangle is drawn into the same
 * area with the arrows' commands: seen without the card after it, the area shows and it is the picture that is not taken. The
 * areas are asked for at each Connect, by BMW's names; without an answer the numbers seen on other cars are used. They stay,
 * empty and hidden, until the cluster sleeps. */
extern "C" int l1_peek(unsigned char* to, int every);
enum { HV_STRIDE = 2560, HV_LINES = 480, HV_SKIP = 2, HV_EVERY_MS = 100, HV_ROOM = 20, HV_REST_MS = 500, HV_BAD = 4,
       HVB_ANSWER_MS = 3000, HVB_LOOK_MS = 6000, HVB_SIGN_MS = 4000 };
static long g_hv_at = 0, g_hv_rest = 0, g_hv_none = 0, g_hvb_since = 0;
static unsigned g_hv_bad0 = 0, g_hvb_sum = 0, g_hvb_seen = 0;      /* fingerprints: of the picture packed last, of the one on show (0: none) */
static volatile int g_hv_state = 0;                    /* 0 nothing, 1 the thread works, 2 a picture is ready, 3 none could be read */
static unsigned g_hv_show = 0, g_hv_for = 0;           /* counts the times the picture was turned on, and for which of them the thread works: one made
                                                        * for an earlier session is not shown in the next */
static int g_hvb_step = 0, g_hvb_asked = 0, g_hvb_what = 0, g_hvb_at = -1, g_hvb_sign = 0;      /* sign: the triangle was drawn for this card */
static unsigned g_hvb_in = 0, g_hvb_to = 0;            /* the frame and the area in use: a late answer may give others */
static int hvb_bits() { return g_hv_mode == 16 || (g_hv_mode == 1 && g_hvb_what >= 3) ? 16 : 32; }      /* mode 1: both in turn */
static unsigned hvb_area() { return g_hvb_area ? g_hvb_area : (unsigned)HVB_AREA; }
static unsigned hvb_frame() { return g_hvb_frame ? g_hvb_frame : (unsigned)HVB_FRAME; }
static void* hv_thread(void*) {
    static const HvCrop part[2] = {{0, 0, 1280, 480}, {120, 0, 720, 480}};
    int bits = hvb_bits(), what = g_hv_mode == 1 ? g_hvb_what % 3 : 1, ok = 1;
    if (what == 0) hvb_card(&g_hvb, bits);                 /* needs nothing from the screen */
    else {
        unsigned char* p = (unsigned char*)malloc(HV_STRIDE * HV_LINES);
        ok = p && l1_peek(p, HV_SKIP) == 0;
        if (ok) hvb_scale(&g_hvb, p, HV_STRIDE, part[what - 1], HV_SKIP);
        free(p);
    }
    if (ok) { hvb_pack(&g_hvb, bits); ok = g_hvb.n > 0; g_hvb_sum = hud_fnv(g_hvb.out, g_hvb.n) | 1; }
    __asm__ __volatile__("" : : : "memory");
    g_hv_state = ok ? 2 : 3;
    return 0;
}
/* Sends what is queued, room commands at most. One not taken stays the first and is tried again in the next ticks; 0: not taken
 * HUD_TRIES times in a row, the display is left alone until the next Connect. */
enum { HUD_TRIES = 8 };
static int hud_flush(char* fn, int room) {
    static int failed = 0;
    for (int i = 0; i < room && g_hud_q.n; ++i) {
        const HudCmd* c = &g_hud_q.c[g_hud_q.at];
        if (!hud_send(fn, c)) {
            if (!failed) clog_val("hud: not sent, tried again; function", c->fkt);
            if (++failed < HUD_TRIES) return 1;
            failed = 0; clog("hud: not sent, off until the next Connect"); hud_forget(); g_hud_ok = 0; return 0;
        }
        failed = 0; g_hud_q.at = (g_hud_q.at + 1) % HUD_MAX_CMD; --g_hud_q.n;
    }
    return 1;
}
static void hvb_drop() { g_hvb_step = 0; g_hvb_at = -1; g_hvb_seen = 0; g_hvb_sign = 0; }
static void hvb_clean(HudQueue* q) {
    if (g_hvb_step == 2) { hud_clear(q, g_hvb_to); hud_show(q, g_hvb_to, 0); hud_show(q, g_hvb_in, 0); }
    hvb_drop();
}
static void hvb_told(const char* what) {                       /* with what the cluster has said so far */
    static int lines = 0;
    if (!g_logs || lines >= 60) return;
    ++lines;
    char t[240]; unsigned n = put_str(t, 0, "hud view: "); n = put_str(t, n, what);
    n = put_str(t, n, " what="); n = put_int(t, n, g_hvb_what); n = put_str(t, n, " bits="); n = put_int(t, n, hvb_bits());
    n = put_str(t, n, " bytes="); n = put_int(t, n, g_hvb.n); n = put_str(t, n, " coarser="); n = put_int(t, n, g_hvb.loss);
    n = put_str(t, n, " sent="); n = put_int(t, n, (int)g_hud_sent); n = put_str(t, n, " accepted="); n = put_int(t, n, (int)g_hud_good);
    n = put_str(t, n, " refused="); n = put_int(t, n, (int)g_hud_bad); n = put_str(t, n, " kept="); n = put_int(t, n, (int)g_hud_kept);
    n = put_str(t, n, " lost="); n = put_int(t, n, (int)g_hud_lost);
    if (g_hud_bad) { n = put_str(t, n, " last refused="); n = put_hex(t, n, g_hud_bad_fkt); n = put_str(t, n, " op="); n = put_int(t, n, (int)g_hud_bad_op); }
    t[n] = 0; clog(t);
}
static void hvb_triangle(HudQueue* q) {
    static const short at[6] = {60, 8, 112, 104, 8, 104};
    hud_clear(q, g_hvb_to); hud_u8(hud_cmd(q, 0x21b, g_hvb_to), g_hud_at.colour);
    HudCmd* c = hud_cmd(q, 0x21d, g_hvb_to); hud_u16(c, 1); hud_u8(c, 3); hud_u8(c, 3);
    for (int i = 0; i < 6; ++i) hud_u16(c, at[i]);
}
static void hvb_tick(HudQueue* q, long now) {                  /* the queue is empty */
    if (g_hvb_step == 0) {
        if (!g_hvb_asked) { g_hvb_asked = 1; g_hvb_since = now; hvb_make(q, 8, "TopFrame3"); hvb_make(q, 4, "1.JunctionView"); }
        g_hvb_step = 1; return;
    }
    if (g_hvb_step == 1) {
        if (!(g_hvb_frame && g_hvb_area) && now - g_hvb_since < HVB_ANSWER_MS) return;
        clog_val("hud view: answers to the making", (int)g_hvb_answers); clog_val("hud view: the frame's number (0: none given, 16 taken)", (int)g_hvb_frame);
        clog_val("hud view: the picture's number (0: none given, 19 taken)", (int)g_hvb_area);
        g_hvb_in = hvb_frame(); g_hvb_to = hvb_area();
        hvb_put(q, g_hvb_in, g_hvb_to);
        hud_show(q, HUD_BUF_A, 0); hud_show(q, HUD_BUF_B, 0); hud_show(q, HUD_AREA, 0);     /* BMW's frame hides a picture under it */
        hud_clear(q, g_hvb_to); hud_show(q, g_hvb_in, 1); hud_show(q, g_hvb_to, 1);
        g_hvb_step = 2; g_hvb_at = -1; return;
    }
    if (g_hvb_in != hvb_frame() || g_hvb_to != hvb_area()) {   /* answered after all: again, with the right numbers */
        clog("hud view: the numbers came late, again with them");
        hvb_clean(q); g_hvb_step = 1; g_hv_rest = 0; return;
    }
    if (g_hvb_at >= 0) {
        for (int i = 0; i < HVB_PER_TICK && g_hvb_at < hvb_pieces(&g_hvb); ++i) hvb_send(q, &g_hvb, g_hvb_to, g_hvb_at++);
        if (g_hvb_at < hvb_pieces(&g_hvb)) return;
        hvb_told("a picture sent,");
        g_hvb_at = -1; g_hv_state = 0; g_hv_rest = now; g_hvb_seen = g_hvb_sum;
        if (g_hv_mode == 1) { g_hvb_what = (g_hvb_what + 1) % 6; g_hvb_sign = 0; g_hv_rest = now + HVB_LOOK_MS; }
        return;
    }
    if (g_hv_mode == 1 && g_hvb_what % 3 == 0 && !g_hvb_sign) {
        hvb_triangle(q); g_hvb_sign = 1; g_hv_rest = now + HVB_SIGN_MS; hvb_told("the triangle,"); return;
    }
    if (g_hvb_sign == 1) { hud_clear(q, g_hvb_to); g_hvb_sign = 2; }      /* gone before the card: what is seen then is the card */
    if (g_hv_state > 1 && g_hv_for != g_hv_show) g_hv_state = 0;
    if (g_hv_state == 0) { g_hv_state = 1; g_hv_for = g_hv_show; if (spawn(&hv_thread) != 0) g_hv_state = 3; }
    else if (g_hv_state == 2) {
        g_hv_none = 0;
        if (g_hv_mode == 1 || g_hvb_sum != g_hvb_seen) g_hvb_at = 0; else { g_hv_state = 0; g_hv_rest = now + 1000; }      /* nothing has changed: the bus stays free, the next look comes later */
    }
    else if (g_hv_state == 3) {                                /* CarPlay is not on the screen: its last picture does not stay */
        g_hv_state = 0; g_hv_rest = now;
        if (!g_hv_none) g_hv_none = now;
        else if (g_hv_none > 0 && now - g_hv_none >= 2000) { hud_clear(q, g_hvb_to); g_hvb_seen = 0; g_hv_none = -1; clog("hud view: no picture on the screen, cleared"); }
        if (g_hv_mode == 1 && g_hv_none < 0) { g_hvb_what = g_hvb_what < 3 ? 3 : 0; g_hvb_sign = 0; g_hv_none = 0; }      /* on to the other card */
    }
}
static void hv_read() {
    char b[8]; int fd = open(CPL_HUDVIEW_ON, 0 /* O_RDONLY */), n = fd >= 0 ? (int)read(fd, b, sizeof b - 1) : -1;
    if (fd >= 0) close(fd);
    g_hv_mode = 0; if (n < 0) return;
    g_hv_mode = n >= 2 && b[0] == '1' && b[1] == '6' ? 16 : n >= 1 && b[0] == '0' ? 1 : 32; g_hvb_what = 0; g_hvb_asked = 0; g_hvb_sign = 0;
    clog_val("hud view: on, bits (1: both in turn)", g_hv_mode);
}
/* HMI thread, from hud_tick when the arrows have nothing to show. 1: the area is ours in this tick. */
static int hv_tick(long now, int guides) {
    static int why = -1;
    int fresh = g_speed_cm_s >= 0 && now - g_speed_ms < 5000;
    int no = !g_hv_mode ? 1 : guides ? 2 : !g_hud_at.native ? 3 : !hud_session() ? 4 : !fresh ? 5 : g_speed_cm_s >= 100 ? 6 : hud_bmw() ? 7 : 0;
    if (g_hv_mode && no != why) { why = no; clog_val("hud view: 0 may show, else not: 2 guidance 3 no 126 x 126 area 4 no session 5 speed not known 6 moving 7 BMW", no); }
    if (no && !g_hv_on) return 0;
    char* fn = hud_proxy();
    if (!fn) { g_hv_on = 0; hvb_drop(); hud_forget(); return 1; }
    if (no) {                                              /* taken away at once, whatever was still to be sent */
        if (g_hv_on == 1) { g_hud_q.at = g_hud_q.n = 0; hvb_clean(&g_hud_q); if (no != 7) hud_end(&g_hud_q); g_hv_on = 2; }
    } else if (g_hv_on != 1) {
        if (g_hud_q.n && !g_hv_on) return 0;               /* what was there goes first */
        if (!g_hud_q.n) { hud_begin(&g_hud_q); g_hv_on = 1; ++g_hv_show; g_hv_rest = 0; g_hv_none = 0; g_hv_bad0 = g_hud_bad; if (g_hv_state != 1) g_hv_state = 0; }
    } else if (!g_hud_q.n && (g_hvb_at >= 0 || now - g_hv_rest >= HV_REST_MS)) {
        if (g_hv_mode != 1 && g_hud_bad - g_hv_bad0 > (unsigned)HV_BAD) { clog_val("hud view: off, the cluster refuses, function", (int)g_hud_bad_fkt); g_hv_mode = 0; return 1; }
        hvb_tick(&g_hud_q, now);
    }
    if (now - g_hv_at < HV_EVERY_MS && g_hv_on == 1) return 1;
    g_hv_at = now;
    if (!hud_flush(fn, HV_ROOM)) { g_hv_on = 0; hvb_drop(); return 1; }
    if (g_hv_on == 2 && !g_hud_q.n) { g_hv_on = 0; hud_forget(); }
    return 1;
}
/* HMI thread, every tick. */
static void hud_tick(long now) {
    struct cpl_guidance g;
    if (g_hud_unfound && g_hud_look == 2 && g_hud_retries < HUD_RETRIES && (!g_hud_retry_ms || now - g_hud_retry_ms >= HUD_RETRY_MS) &&
        hud_session() && (g_hv_mode || hud_guides(&g))) {
        g_hud_retry_ms = now | 1; ++g_hud_retries;
        g_hud_look = 1; if (spawn(&hud_look_thread) != 0) g_hud_look = 2;
    }
    if (!g_hud_ok || g_hud_look != 2) return;
    int deg = 0, want = hud_session() && hud_guides(&g);
    int kind = want ? hud_kind(g.type, g.has_angle, g.angle, g.left_hand, &deg) : HUD_NOTHING;
    if (kind == HUD_NOTHING) want = 0;
    const HudAreas* use = g_hud_frames[0].area && g_hud_frames[0].bar ? &g_hud_frames[0] : &g_hud_own;   /* the frame with the bar */
    if (g_hud_at.area != use->area) {                      /* another frame: the one on show goes first */
        if (g_hud_shown) want = 0;
        else if (!g_hud_q.n) { g_hud_at = *use; if (g_logs) clog_val("hud: now in frame area", g_hud_at.area); }
    }
    if (!g_hud_shown && hv_tick(now, want)) return;
    if (!want && !g_hud_shown && !g_hud_q.n) { hud_log(1); return; }
    int bmw = hud_bmw();
    if (bmw) { hud_log(bmw > 0 ? 2 : 3); hud_forget(); return; }   /* what is there is BMW's now */
    char* fn = hud_proxy();
    if (!fn) { hud_forget(); return; }
    if (!g_hud_q.n && want) {                              /* the last change is out */
        hud_log(0);
        if (!g_hud_shown) { hud_begin(&g_hud_q); g_hud_shown = 1; g_hud_buf = HUD_BUF_B; g_hud_kind = -1; }
        int exit = kind == HUD_ROUND ? hud_exit(g.type) : 0, left = kind == HUD_ROUND && g.left_hand;
        if (kind != g_hud_kind || deg != g_hud_deg || exit != g_hud_exit || left != g_hud_left) {
            HudPicture d; hud_draw(&d, kind, deg, exit, left);
            g_hud_buf = hud_picture(&g_hud_q, g_hud_buf, &d);
            g_hud_kind = kind; g_hud_deg = deg; g_hud_exit = exit; g_hud_left = left;
            if (g_logs) { clog_val("hud: maneuver kind of the phone", g.type); clog_val("  its angle (999: none)", g.has_angle ? g.angle : 999); clog_val("  picture", kind); clog_val("  drawn at degrees", deg); }
        }
        if (!str_eq(g.road, g_hud_road)) { hud_road(&g_hud_q, g_hud_at.road, g.road); copy_str(g_hud_road, g.road, sizeof g_hud_road); }
        char s[8]; hud_distance(s, g.distance);
        if (g.type == 11) s[0] = 0;                        /* "start": the phone gives 0 or a few yards to the road, no turn to count down to */
        const char* u = s[0] ? hud_unit(g.unit) : "";
        if (!str_eq(s, g_hud_dist) || !str_eq(u, g_hud_unit)) {        /* both: a new distance takes the unit off the display */
            hud_text(&g_hud_q, HUD_DIST, s); hud_text(&g_hud_q, HUD_UNIT, u);
            if (HUD_UNIT) hud_show(&g_hud_q, HUD_UNIT, 1);             /* as BMW's setDistance (0x089cbb18) */
            copy_str(g_hud_dist, s, sizeof g_hud_dist); copy_str(g_hud_unit, u, sizeof g_hud_unit);
        }
        if (g_hud_at.bar) {
            int v = g.type != 11 ? hud_bar_now(now, &g) : -1, step = v - g_hud_bar_sent; if (step < 0) step = -step;
            if (v < 0 ? g_hud_bar_sent >= 0 : g_hud_bar_sent < 0 || step >= 3 || (!v && g_hud_bar_sent)) {
                if (v >= 0) hud_bar_value(&g_hud_q, g_hud_at.bar, v);
                if ((v < 0) != (g_hud_bar_sent < 0)) hud_show(&g_hud_q, g_hud_at.bar, v >= 0);
                g_hud_bar_sent = v < 0 ? -1 : v;
            }
        }
    } else if (!g_hud_q.n) {
        if (g_hud_bar_sent >= 0) { hud_bar_value(&g_hud_q, g_hud_at.bar, 0); hud_show(&g_hud_q, g_hud_at.bar, 0); }
        g_hud_bar_span = 0;
        hud_end(&g_hud_q);
        int n = g_hud_q.n; hud_forget(); g_hud_q.n = n;    /* all but what is still to be sent */
        hud_log(1);
    }
    if (!hud_flush(fn, HUD_PER_TICK)) return;
    static unsigned told = 0, lines = 0; static long told_at = 0;      /* also when the cluster does not answer */
    if (g_logs && !g_hud_q.n && lines < 40 && now - told_at >= 5000 && g_hud_sent + g_hud_good + g_hud_bad != told) {
        told = g_hud_sent + g_hud_good + g_hud_bad; told_at = now; ++lines;
        char t[160]; unsigned n = put_str(t, 0, "hud: sent "); n = put_int(t, n, (int)g_hud_sent);
        n = put_str(t, n, " accepted "); n = put_int(t, n, (int)g_hud_good); n = put_str(t, n, " refused "); n = put_int(t, n, (int)g_hud_bad);
        n = put_str(t, n, " area kept "); n = put_int(t, n, (int)g_hud_kept); n = put_str(t, n, " lost "); n = put_int(t, n, (int)g_hud_lost);
        if (g_hud_bad) { n = put_str(t, n, " last function "); n = put_hex(t, n, g_hud_bad_fkt); n = put_str(t, n, " op "); n = put_int(t, n, (int)g_hud_bad_op); }
        t[n] = 0; clog(t);
    }
}
static void hud_install(void* self) {
    g_hud_why = -1;
    g_hud_arrows = file_exists(CPL_ARROWS_ON); hv_read();
    if (!self || (!g_hud_arrows && !g_hv_mode)) { g_hud_ok = 0; return; }
    /* No version name is asked for: the code itself is compared. HmiMain's code is between _btext and _fini, so nothing
     * outside of this program is read in a build where it is elsewhere. */
    unsigned long* vt = (unsigned long*)dlsym(self, "_ZTV16CPxyHUD_Terminal");
    unsigned long* nt = (unsigned long*)dlsym(self, "_ZTVN14CPxyNavigation18CRG_GuidanceActiveE");
    unsigned long* gt = (unsigned long*)dlsym(self, "_ZTV14CSvcPlatformHB");
    unsigned long lo = (unsigned long)dlsym(self, "_btext"), hi = (unsigned long)dlsym(self, "_fini");
    /* The table of the build that runs: 1123S if its gateway is there, else 1123B's (whose fingerprints then decide). */
    if (!g_hud_slot && !g_hud_gate_slot) {
        int s = gt && lo && hud_code_in(kHudCode1123S[9].at, kHudCode1123S[9].bytes, lo, hi) &&
                hud_fnv((const unsigned char*)kHudCode1123S[9].at, kHudCode1123S[9].bytes) == kHudCode1123S[9].fnv;
        g_hud_code = s ? kHudCode1123S : kHudCode1123B; g_hud_unknown_fn = s ? 0x08d0dd28UL : 0x08d0c960UL;
        clog(s ? "hud: the code of B1107-501-1123S" : "hud: the code of B1107-501-1123B, if it matches");
    }
    int ok = vt && nt && gt && lo && hi > lo && (g_hud_slot || vt[11] == g_hud_unknown_fn) && (g_hud_gate_slot || gt[18] == g_hud_code[9].at);
    for (unsigned i = 0; ok && i < IBA_N(kHudCode1123B); ++i)
        ok = hud_code_in(g_hud_code[i].at, g_hud_code[i].bytes, lo, hi) &&
             hud_fnv((const unsigned char*)g_hud_code[i].at, g_hud_code[i].bytes) == g_hud_code[i].fnv;
    ok = ok && hud_code_in(iba_a(0x08d1ae64UL), 4, lo, hi);
    if (ok && !g_hud_slot) { g_hud_orig = vt[11]; g_hud_slot = vt + 11; *g_hud_slot = (unsigned long)&cpl_hud_unknown; }
    if (ok && !g_hud_gate_slot) { g_hud_gate_orig = gt[18]; g_hud_gate_slot = gt + 18; *g_hud_gate_slot = (unsigned long)&cpl_hud_gate; }
    if (ok) { g_hud_vptr = (unsigned long)(vt + 2); g_hud_nav_vptr = (unsigned long)(nt + 2); }
    g_hud_ok = ok; g_hud_logged = 0;
    clog_val("hud ready", ok);
    g_hud_bar_sent = -1; g_hud_bar_span = 0;
    if (g_hud_own.area) g_hud_at = g_hud_own; else g_hud_own = g_hud_at;
    g_hud_unfound = 0; g_hud_retry_ms = 0; g_hud_retries = 0;
    if (ok && g_hud_look != 1) { g_hud_look = 1; if (spawn(&hud_look_thread) != 0) g_hud_look = 2; }
}
/* Session end: the phone's guidance is over (cicplay), one more tick takes the arrow away. The wrapped entry stays: answers
 * may still come, and it only counts. */
static void hud_restore() { if (g_hv_on || g_hud_shown || g_hud_q.n) hmi_post(JOB_VOICE); }
#endif
