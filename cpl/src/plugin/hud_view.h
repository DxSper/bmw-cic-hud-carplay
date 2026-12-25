/* EXPERIMENT: the CarPlay picture itself on the head-up display, as far as the cluster's drawing terminal allows.
 * The terminal takes no video and shows no bitmap in the arrow area: only filled polygons, in an area of 126 x 126. So the
 * 1280 x 480 UYVY picture (or a part of it) is made smaller, turned into lit / not lit, and cut into rectangles, each sent
 * as one polygon (21D) in one colour. Drawn into the hidden arrow buffer, then switched. No HmiMain in here. */
#ifndef CPL_HUD_VIEW_H
#define CPL_HUD_VIEW_H
#include "hud_arrow.h"
/* Seen on an F30's windscreen (25 Dec 2026): of the 126 lines only those down to about 76 show; the test card's third row and
 * the stem of our straight arrow (40 .. 107) both end there. Above 16 nothing was drawn yet. So the picture goes in 16 .. 76. */
enum { HV_SIDE = 126, HV_TOP = 16, HV_HIGH = 60, HV_MAX_RECT = 400 };
struct HvCrop { int x, y, w, h; };                      /* the part of the 1280 x 480 picture */
struct HvRect { unsigned char x, y, w, h, red; };
/* The terminal's colour numbers (0 .. 19) for white and red: 7 and 8 on an F30 (hv_palette, 25 Dec 2026); 2 .. 6 and 11 are oranges, the others stay dark. */
struct HvInk { int white, red; };
struct HvWork { unsigned char lum[HV_SIDE * HV_SIDE], cr[HV_SIDE * HV_SIDE], cb[HV_SIDE * HV_SIDE], lit[HV_SIDE * HV_SIDE]; unsigned char a[HV_SIDE * HV_SIDE], b[HV_SIDE * HV_SIDE];
                HvRect r[HV_MAX_RECT]; int n, w, h, lost; };
/* The part, with its shape kept, as large as the part that shows allows: mean brightness of each cell. UYVY: Y at the odd bytes. */
static void hv_scale(HvWork* k, const unsigned char* uyvy, int stride, HvCrop c, int every = 1) {   /* every: only each n-th line is there */
    k->w = HV_SIDE; k->h = HV_SIDE * c.h / c.w;
    if (k->h > HV_HIGH) { k->h = HV_HIGH; k->w = HV_HIGH * c.w / c.h; }
    for (int y = 0; y < k->h; ++y) for (int x = 0; x < k->w; ++x) {
        int x0 = c.x + x * c.w / k->w, x1 = c.x + (x + 1) * c.w / k->w, y0 = c.y + y * c.h / k->h, y1 = c.y + (y + 1) * c.h / k->h;
        unsigned s = 0, n = 0, blue = 0; int most = 0;
        for (int v = y0 + (every - y0 % every) % every; v < y1; v += every) { const unsigned char* p = uyvy + v * stride; for (int u = x0; u < x1; ++u) { s += p[2 * u + 1]; blue += p[(u & ~1) * 2]; ++n; if (p[(u & ~1) * 2 + 2] > most) most = p[(u & ~1) * 2 + 2]; } }
        k->cr[y * HV_SIDE + x] = (unsigned char)most; k->cb[y * HV_SIDE + x] = (unsigned char)(n ? blue / n : 0);
        k->lum[y * HV_SIDE + x] = (unsigned char)(n ? s / n : 0);
    }
}
/* The largest (or smallest) value within `reach` cells, across and then down. */
static void hv_reach(const HvWork* k, const unsigned char* from, unsigned char* to, unsigned char* mid, int reach, int largest) {
    for (int pass = 0; pass < 2; ++pass) {
        const unsigned char* a = pass ? mid : from; unsigned char* b = pass ? to : mid; int st = pass ? HV_SIDE : 1;
        for (int y = 0; y < k->h; ++y) for (int x = 0; x < k->w; ++x) {
            int at = pass ? y : x, end = pass ? k->h : k->w, lo = at > reach ? -reach : -at, hi = at + reach < end ? reach : end - 1 - at;
            const unsigned char* p = a + y * HV_SIDE + x; int m = p[lo * st];
            for (int i = lo + 1; i <= hi; ++i) { int v = p[i * st]; if (largest ? v > m : v < m) m = v; }
            b[y * HV_SIDE + x] = (unsigned char)m;
        }
    }
}
/* Lit: the strokes (letters, roads, icons) narrower than 2 * reach + 1: dark ones on a bright picture, bright ones on a dark
 * one. (Both on a bright one was tried with real pictures: labels and icons became blobs.) What is much bluer than the
 * picture as a whole (the own position, the route) or redder is filled. The background stays off, it would light the whole
 * windscreen. */
static void hv_lit(HvWork* k, int reach, int least) {
    unsigned s = 0, r = 0, u = 0, all = k->w * k->h; int bright, red, blue;
    for (int y = 0; y < k->h; ++y) for (int x = 0; x < k->w; ++x) { int i = y * HV_SIDE + x; s += k->lum[i]; r += k->cr[i]; u += k->cb[i]; }
    red = r / all + 48; blue = u / all + 50; bright = s / all >= 100;
    hv_reach(k, k->lum, k->a, k->b, reach, bright);
    hv_reach(k, k->a, k->lit, k->b, reach, !bright);
    for (int y = 0; y < k->h; ++y) for (int x = 0; x < k->w; ++x) {
        int i = y * HV_SIDE + x, d = k->lit[i] - k->lum[i];
        k->lit[i] = (unsigned char)(k->cr[i] > red ? 2 : k->cb[i] > blue || (bright ? d : -d) > least);
    }
    /* specks: a lit cell with fewer than two lit ones around it */
    for (unsigned i = 0; i < sizeof k->a; ++i) k->a[i] = k->lit[i];
    for (int y = 0; y < k->h; ++y) for (int x = 0; x < k->w; ++x) {
        int n = 0;
        for (int v = y - 1; v <= y + 1; ++v) for (int t = x - 1; t <= x + 1; ++t) if (v >= 0 && t >= 0 && v < k->h && t < k->w) n += k->a[v * HV_SIDE + t] != 0;
        if (n < 3) k->lit[y * HV_SIDE + x] = 0;
    }
}
/* Into rectangles: the larger of "wide first" and "tall first" at each corner; past `most` the smallest are left out. */
static void hv_cut(HvWork* k, int most) {
    k->n = k->lost = 0; if (most > HV_MAX_RECT) most = HV_MAX_RECT;
    for (int y = 0; y < k->h; ++y) for (int x = 0; x < k->w; ++x) {
        int ink = k->lit[y * HV_SIDE + x];
        if (!ink) continue;
        int bw = 0, bh = 0, lim = k->w;
        for (int v = y; v < k->h; ++v) {
            int u = x; while (u < lim && k->lit[v * HV_SIDE + u] == ink) ++u;
            if (u == x) break;
            lim = u; if ((u - x) * (v - y + 1) > bw * bh) { bw = u - x; bh = v - y + 1; }
        }
        for (int v = y; v < y + bh; ++v) for (int u = x; u < x + bw; ++u) k->lit[v * HV_SIDE + u] = 0;
        int to = k->n;
        if (k->n >= most) { to = 0; for (int i = 1; i < k->n; ++i) if (k->r[i].w * k->r[i].h < k->r[to].w * k->r[to].h) to = i;
                            ++k->lost; if (k->r[to].w * k->r[to].h >= bw * bh) continue; }
        else ++k->n;
        HvRect q = {(unsigned char)x, (unsigned char)y, (unsigned char)bw, (unsigned char)bh, (unsigned char)(ink == 2)}; k->r[to] = q;
    }
}
static void hv_box(HudQueue* q, unsigned area, int item, int a, int b, int c, int d) {
    HudCmd* m = hud_cmd(q, 0x21d, area);
    hud_u16(m, item); hud_u8(m, 3); hud_u8(m, 4);
    hud_u16(m, a); hud_u16(m, b); hud_u16(m, c); hud_u16(m, b); hud_u16(m, c); hud_u16(m, d); hud_u16(m, a); hud_u16(m, d);
}
/* The commands, at most `room` (4 or more) at a time. pos from 0; 1 while there is more. White first, then red. */
static int hv_send(HudQueue* q, const HvWork* k, HvInk ink, unsigned shown, unsigned next, int* pos, int room) {
    int ox = (HV_SIDE - k->w) / 2, oy = HV_TOP + (HV_HIGH - k->h) / 2;
    if (*pos == 0) { hud_clear(q, next); --room; }
    for (; *pos < 2 * k->n; ++*pos) {
        int red = *pos >= k->n, i = red ? *pos - k->n : *pos;
        if (room < 2) return 1;
        if (i == 0) { hud_u8(hud_cmd(q, 0x21b, next), red ? ink.red : ink.white); --room; }
        const HvRect& r = k->r[i];
        if (r.red != red) continue;
        hv_box(q, next, i + 1, ox + r.x, oy + r.y, ox + r.x + r.w, oy + r.y + r.h); --room;
    }
    if (room < 2) return 1;
    hud_switch(q, shown, next); hud_clear(q, shown);
    return 0;
}
/* ---- mode 6: what do BMW's other areas take, and how large are they? ----
 * Dots of 6 x 6 each 40 units, red where x or y is a multiple of 200, so that a photograph gives an area's size and place;
 * the area's number twice between them. The small coordinates come first. In pieces like hv_send. */
enum { HV_DOTS_X = 11, HV_DOTS_Y = 7 };
static int hv_dots(HudQueue* q, unsigned area, int* pos, int room) {
    if (*pos == 0) {
        static HudPicture d; d.n = 0; hud_number(&d, 60, 60, (int)area % 100); hud_number(&d, 140, 20, (int)area % 100);
        hud_clear(q, area); hud_u8(hud_cmd(q, 0x21b, area), 4);
        for (int i = 0; i < d.n; ++i) hv_box(q, area, 200 + i, d.p[i].xy[0], d.p[i].xy[1], d.p[i].xy[4], d.p[i].xy[5]);
        *pos = 1; return 1;
    }
    for (; *pos <= HV_DOTS_X * HV_DOTS_Y; ++*pos) {
        if (room < 2) return 1;
        int i = *pos - 1, x = i % HV_DOTS_X * 40, y = i / HV_DOTS_X * 40;
        hud_u8(hud_cmd(q, 0x21b, area), x % 200 && y % 200 ? 7 : 8); hv_box(q, area, i + 1, x, y, x + 6, y + 6); room -= 2;
    }
    return 0;
}
/* The picture twice as large, straight into an area that has no second buffer. */
static int hv_twice(HudQueue* q, const HvWork* k, HvInk ink, unsigned area, int* pos, int room) {
    if (*pos == 0) { hud_clear(q, area); --room; }
    for (; *pos < k->n; ++*pos) {
        if (room < 2) return 1;
        const HvRect& r = k->r[*pos];
        hud_u8(hud_cmd(q, 0x21b, area), r.red ? ink.red : ink.white);
        hv_box(q, area, *pos + 1, 2 * r.x, 2 * r.y, 2 * (r.x + r.w), 2 * (r.y + r.h)); room -= 2;
    }
    return 0;
}
/* ---- mode 8: where in the head-up display can a drawing area be put? ----
 * BMW's navigation makes its areas itself (200: a number to answer to, kind, name) and puts each into a place of the frame
 * (22B); command formats from Pedro98XX's patch 12 for the E60 (GPL-3.0). A place's position and size are the cluster's. */
enum { HVP_HANDLE = 0x7c, HVP_PLACES = 16, HVP_ARROW = 4 /* the arrow's place on an E60; taken for an F30, too */ };
static void hvp_make(HudQueue* q) {
    HudCmd* c = hud_cmd(q, 0x200, 2); if (c) c->b[0] = HVP_HANDLE;
    hud_u8(c, 4); hud_u8(c, 0); hud_u8(c, 1); for (const char* s = "CplView"; ; ++s) { hud_u8(c, *s); if (!*s) break; }
}
static void hvp_put(HudQueue* q, unsigned frame, unsigned area, int place) {
    HudCmd* c = hud_cmd(q, 0x22b, frame); hud_u16(c, (int)area); hud_u8(c, 1); hud_u16(c, place);
}
/* 8 x 5 dots each 40 units, red at x = 0 and 200, and the place's number. 60 commands at most. */
static void hvp_card(HudQueue* q, unsigned area, int place) {
    static HudPicture d; d.n = 0; hud_number(&d, 60, 60, place);
    hud_clear(q, area); hud_u8(hud_cmd(q, 0x21b, area), 7);
    for (int i = 0; i < d.n; ++i) hv_box(q, area, 200 + i, d.p[i].xy[0], d.p[i].xy[1], d.p[i].xy[4], d.p[i].xy[5]);
    for (int red = 0; red < 2; ++red) {
        if (red) hud_u8(hud_cmd(q, 0x21b, area), 8);
        for (int i = 0; i < 40; ++i) { int x = i % 8 * 40, y = i / 8 * 40; if ((x % 200 == 0) == red) hv_box(q, area, i + 1, x, y, x + 6, y + 6); }
    }
}
/* A test card: the 20 colour numbers as squares, 0 .. 4 in the top row, 15 .. 19 in the bottom one. 43 commands. */
static void hv_palette(HudQueue* q, unsigned shown, unsigned next) {
    hud_clear(q, next);
    for (int c = 0; c < 20; ++c) {
        int x = 4 + c % 5 * 24, y = 16 + c / 5 * 24;
        hud_u8(hud_cmd(q, 0x21b, next), c); hv_box(q, next, c + 1, x, y, x + 20, y + 20);
    }
    hud_switch(q, shown, next); hud_clear(q, shown);
}
#endif
