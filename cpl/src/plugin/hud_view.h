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
/* ---- modes 8 to 10: real pictures (ImageAddBitmap, C05) ----
 * BMW's navigation on this CIC has a junction view for the colour head-up display ("FCHUD"): the areas "TopFrame3" (kind 8) and
 * "1.JunctionView" (kind 4), made only if JUNCTION_VIEW_HUD is coded, and pictures cut into pieces. nguyentoron/nbtevo-hud-sport
 * showed whole pictures that way on an F30's head-up display (NBT Evo, an M3's 6WA cluster): area 19, 250 x 116, and read in that
 * cluster's program that only 19 and 20 take pictures. A piece:
 *   [area][x][y][type][piece, from 1][pieces][1][data]       (areas and places 2 bytes each)
 * type 1: NBT_RLE32, [0x80 | n][A B G R] a run or [n][n * A B G R], filled up with zeros to 8 bytes (this CIC's own; JayJay3071).
 * type 0x83: width and height (2 bytes each), then NBT_RLE16 (Continental clusters; described by nbtevo-hud-sport, MIT; own code). */
enum { HVB_W = 250, HVB_H = 116, HVB_FRAME = 16, HVB_AREA = 19, HVB_HANDLE = 0x7c, HVB_HEAD = 10, HVB_PIECE = 200,
       HVB_ROOM = 24000, HVB_PER_TICK = 8 };
struct HvBitmap { unsigned px[HVB_W * HVB_H]; unsigned char out[HVB_ROOM + 16]; unsigned short h[(HVB_W + 3) * HVB_H]; unsigned char lum[HVB_W * HVB_H]; int n, wide, loss; };
static void hvb_make(HudQueue* q, int kind, const char* name) {      /* the answer: our number (HVB_HANDLE, kind) and the area's */
    HudCmd* c = hud_cmd(q, 0x200, HVB_HANDLE << 8 | kind);
    hud_u8(c, kind); hud_u8(c, 0); hud_u8(c, 1); for (const char* s = name; ; ++s) { hud_u8(c, *s); if (!*s) break; }
}
static void hvb_put(HudQueue* q, unsigned frame, unsigned area) {    /* as BMW puts all its pictures into its frames */
    HudCmd* c = hud_cmd(q, 0x22b, frame); hud_u16(c, (int)area); hud_u8(c, 0); hud_u16(c, 4);
}
static void hvb_box(HvBitmap* b, int x0, int y0, int x1, int y1, unsigned c) {
    for (int y = y0 < 0 ? 0 : y0; y < y1 && y < HVB_H; ++y) for (int x = x0 < 0 ? 0 : x0; x < x1 && x < HVB_W; ++x) b->px[y * HVB_W + x] = c;
}
/* The part of the 1280 x 480 picture in its own colours (0xAARRGGBB, 0: nothing), its shape kept, in the middle. Of a bright
 * picture's pale parts only what differs from the points around it stays (roads, letters), as light: its background would light
 * the whole windscreen. Best with CarPlay's dark appearance. */
static void hvb_scale(HvBitmap* b, const unsigned char* uyvy, int stride, HvCrop c, int every) {
    int w = HVB_W, h = HVB_W * c.h / c.w;
    if (h > HVB_H) { h = HVB_H; w = HVB_H * c.w / c.h; }
    int ox = (HVB_W - w) / 2, oy = (HVB_H - h) / 2; unsigned total = 0;
    for (int i = 0; i < HVB_W * HVB_H; ++i) b->px[i] = 0;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        int x0 = c.x + x * c.w / w, x1 = c.x + (x + 1) * c.w / w, y0 = c.y + y * c.h / h, y1 = c.y + (y + 1) * c.h / h;
        unsigned l = 0, u = 0, v = 0, n = 0;
        for (int t = y0 + (every - y0 % every) % every; t < y1; t += every) { const unsigned char* p = uyvy + t * stride;
            for (int k = x0; k < x1; ++k) { l += p[2 * k + 1]; u += p[(k & ~1) * 2]; v += p[(k & ~1) * 2 + 2]; ++n; } }
        if (!n) n = 1;
        l /= n; total += l; b->px[(y + oy) * HVB_W + x + ox] = 1u << 24 | l << 16 | u / n << 8 | v / n;
    }
    for (int i = 0; i < HVB_W * HVB_H; ++i) b->lum[i] = (unsigned char)(b->px[i] >> 16);
    int bright = total / (unsigned)(w * h) >= 100;
    for (int i = 0; i < HVB_W * HVB_H; ++i) {
        unsigned q = b->px[i]; if (!q) continue;
        int l = q >> 16 & 255, u = (int)(q >> 8 & 255) - 128, v = (int)(q & 255) - 128, grey = (u < 0 ? -u : u) + (v < 0 ? -v : v) < 24;
        if (bright && (u < 0 ? -u : u) + (v < 0 ? -v : v) < 64) {
            int sum = 0, n = 0, x = i % HVB_W, y = i / HVB_W;
            for (int t = y - 3; t <= y + 3; ++t) for (int k = x - 3; k <= x + 3; ++k) if (t >= 0 && k >= 0 && t < HVB_H && k < HVB_W && b->lum[t * HVB_W + k]) { sum += b->lum[t * HVB_W + k]; ++n; }
            int d = l - (n ? sum / n : l); l = 16 + 6 * (d < 0 ? -d : d); if (l > 235) l = 235;
            if (l < 80) { b->px[i] = 0; continue; }
            u /= 2; v /= 2;
        }
        if (l < 56 && grey) { b->px[i] = 0; continue; }
        l = (l - 16) * 298; int r = (l + 409 * v + 128) >> 8, g = (l - 100 * u - 208 * v + 128) >> 8, e = (l + 516 * u + 128) >> 8;
        r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; e = e < 0 ? 0 : e > 255 ? 255 : e;
        b->px[i] = 0xff000000u | (unsigned)r << 16 | (unsigned)g << 8 | (unsigned)e;
    }
}
/* Six colours, a frame around the whole area, and the bits per point as a large number. */
static void hvb_card(HvBitmap* b, int bits) {
    static const unsigned ink[6] = {0xffff0000u, 0xff00ff00u, 0xff0000ffu, 0xffffff00u, 0xff00ffffu, 0xffffffffu};
    static HudPicture d; d.n = 0; hud_number(&d, 20, 12, bits);
    hvb_box(b, 0, 0, HVB_W, HVB_H, 0xffffffffu); hvb_box(b, 2, 2, HVB_W - 2, HVB_H - 2, 0);
    for (int i = 0; i < 6; ++i) hvb_box(b, 5 + i * 40, 6, 45 + i * 40, 36, ink[i]);
    for (int i = 0; i < d.n; ++i) hvb_box(b, 65 + 3 * d.p[i].xy[0], 38 + 3 * d.p[i].xy[1], 65 + 3 * d.p[i].xy[4], 38 + 3 * d.p[i].xy[5], 0xffff8000u);
}
static int hvb_near(unsigned a, unsigned b, int d) {
    if (!a || !b) return a == b;
    for (int s = 0; s < 24; s += 8) { int e = (int)(a >> s & 255) - (int)(b >> s & 255); if (e > d || e < -d) return 0; }
    return 1;
}
static int hvb_rle32(HvBitmap* b) {        /* byte for byte what BMW's own CIC navigation makes: runs go past a line's end, the last point stands alone */
    enum { ALL = HVB_W * HVB_H };
    int at = 0;
    for (int i = 0; i < ALL;) {
        const unsigned* p = b->px + i; int n = 1, same;
        while (n < 127 && i + n < ALL && p[n] == p[0]) ++n;
        same = n > 1;
        if (!same) while (n < 127 && i + n + 1 < ALL && p[n] != p[n + 1]) ++n;
        if (at + 1 + 4 * (same ? 1 : n) + 8 > HVB_ROOM) return 0;
        b->out[at++] = (unsigned char)(same ? 0x80 | n : n);
        for (int k = 0; k < (same ? 1 : n); ++k) { unsigned c = p[k]; b->out[at++] = (unsigned char)(c >> 24); b->out[at++] = (unsigned char)c; b->out[at++] = (unsigned char)(c >> 8); b->out[at++] = (unsigned char)(c >> 16); }
        i += n;
    }
    do b->out[at++] = 0; while (at & 7);
    return at;
}
static int hvb_rle16(HvBitmap* b) {
    enum { WIDE = (HVB_W + 3) & ~3, ALL = WIDE * HVB_H };
    for (int y = 0; y < HVB_H; ++y) for (int x = 0; x < WIDE; ++x) {
        unsigned c = b->px[y * HVB_W + (x < HVB_W ? x : HVB_W - 1)], v = (c >> 24 ? 0x8000u : 0) | (c >> 9 & 0x7c00) | (c >> 6 & 0x3e0) | (c >> 3 & 31);
        b->h[(y * WIDE + x) ^ 1] = (unsigned short)(v >> 8 | v << 8);  /* each pair turned round, byte by byte */
    }
    int at = 4; b->out[0] = 0; b->out[1] = HVB_W; b->out[2] = 0; b->out[3] = HVB_H;
    for (int i = 0; i < ALL;) {
        int n = 1, same;
        while (n < 128 && i + n < ALL && b->h[i + n] == b->h[i]) ++n;
        same = n > 1;
        if (!same) while (n < 128 && i + n < ALL && !(i + n + 1 < ALL && b->h[i + n] == b->h[i + n + 1])) ++n;
        if (at + 1 + 2 * (same ? 1 : n) + 4 > HVB_ROOM) return 0;
        b->out[at++] = (unsigned char)(same ? 0x80 | (n - 1) : n - 1);
        for (int k = 0; k < (same ? 1 : n); ++k) { b->out[at++] = (unsigned char)b->h[i + k]; b->out[at++] = (unsigned char)(b->h[i + k] >> 8); }
        i += n;
    }
    while (at & 3) b->out[at++] = 0;
    for (int i = 4; i < at; i += 4) for (int k = 0; k < 2; ++k) { unsigned char t = b->out[i + k]; b->out[i + k] = b->out[i + 3 - k]; b->out[i + 3 - k] = t; }
    return at;
}
/* Into bytes, at most HVB_ROOM: coarser step by step until it fits. n = 0: it did not. */
static void hvb_pack(HvBitmap* b, int bits) {
    static const struct { unsigned char near, colours, wide; } step[] = {      /* same colour as the point before if within; steps of a colour; points across taken together */
        {0, 1, 1}, {10, 1, 1}, {20, 32, 1}, {32, 64, 1}, {32, 64, 2}, {64, 64, 2}, {64, 85, 4}, {100, 128, 4}, {255, 255, 8}};
    b->n = 0; b->wide = bits;
    for (unsigned k = 0; k < sizeof step / sizeof step[0] && !b->n; ++k) {
        int c = step[k].colours, w = step[k].wide; b->loss = (int)k;
        for (int y = 0; k && y < HVB_H; ++y) { unsigned* p = b->px + y * HVB_W;
            for (int x = 0; w > 1 && x < HVB_W; x += w) {        /* the brightest of them: strokes stay */
                unsigned best = 0, most = 0;
                for (int i = x; i < x + w && i < HVB_W; ++i) { unsigned l = (p[i] >> 16 & 255) + 2 * (p[i] >> 8 & 255) + (p[i] & 255); if (p[i] && l >= most) { most = l; best = p[i]; } }
                for (int i = x; i < x + w && i < HVB_W; ++i) p[i] = best;
            }
            for (int x = 0; c > 1 && x < HVB_W; ++x) if (p[x]) {
                unsigned v = 0xff;
                for (int t = 16; t >= 0; t -= 8) { int e = ((int)(p[x] >> t & 255) + c / 2) / c * c; v = v << 8 | (unsigned)(e > 255 ? 255 : e); }
                p[x] = v == 0xff000000u ? 0 : v;
            }
            for (int x = 1; x < HVB_W; ++x) if (hvb_near(p[x], p[x - 1], step[k].near)) p[x] = p[x - 1];
        }
        b->n = bits == 16 ? hvb_rle16(b) : hvb_rle32(b);
    }
}
static int hvb_pieces(const HvBitmap* b) { return (b->n + HVB_PIECE - 1) / HVB_PIECE; }
/* A piece's head; its data is added where the message leaves (hvb_piece), it is too long for a queue's command. */
static void hvb_send(HudQueue* q, const HvBitmap* b, unsigned area, int piece) {
    HudCmd* c = hud_cmd(q, 0xc05, area);
    hud_u16(c, 0); hud_u16(c, 0); hud_u8(c, b->wide == 16 ? 0x83 : 1); hud_u8(c, piece + 1); hud_u8(c, hvb_pieces(b)); hud_u8(c, 1);
}
static int hvb_piece(const HvBitmap* b, const unsigned char* head, unsigned len, const unsigned char** data) {
    int at = len == HVB_HEAD ? (head[7] - 1) * HVB_PIECE : -1;
    if (at < 0 || at >= b->n) return 0;
    *data = b->out + at; return b->n - at < HVB_PIECE ? b->n - at : (int)HVB_PIECE;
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
