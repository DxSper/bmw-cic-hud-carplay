/*
 * hup: the 720 / 800 -> 1280 widening of a blob in the simulator against the same C on the PC, with random pictures.
 * usage: hup DIR [N]      (N: an interrupt about every N cycles)        c++ -std=c++17 -O2 -w hup.cpp c64sim.cpp -o hup
 */
#include "blob.h"
#include <random>
#define restrict __restrict
#define _rotl host_rotl         /* Windows has one of its own */
extern "C" {
#include "../../shim/c64x/hup.c"
}
int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: hup DIR [N]\n"); return 1; }
    static Sim m; load(m, argv[1]); m.host = [](Sim &m, u32 pc) { m.r[4] = 0; return pc >= 0x81900000u && pc < 0x82000000u; }; m.call(sym("blob_init"), {});
    if (argc > 2) m.irq = (u32)atoi(argv[2]);
    const u32 SRC = 0x800, DST = 0x1000; std::mt19937 g(5); int bad = 0;
    for (u32 sw : {720u, 800u}) {
        alignas(8) static u8 s[HUP_TMP_STRD + 64], d[2 * HUP_TILE_D]; u64 cyc = 0; const u32 rows = 240;
        for (u32 r = 0; r < rows; r++) for (u32 k = 0; k < HUP_TILES; k++) {
            for (u8 &b : s) b = r % 3 ? (u8)g() : (g() & 1 ? 255 : 0);              /* every third row: only the extremes */
            memcpy(m.p(SRC, sizeof s), s, sizeof s);
            hup_tile(sw, k, s, d); u64 c = m.cyc; m.call(sym("hup_tile"), {sw, k, SRC, DST}); if (r) cyc += m.cyc - c;
            bad += memcmp(d, m.p(DST, sizeof d), sizeof d) || memcmp(s, m.p(SRC, sizeof s), sizeof s);
        }
        double px = (double)cyc / ((rows - 1) * 1280.0); u32 h = sw == 720 ? 240 : 320;
        printf("%u -> 1280: %.2f cycles per pixel written, %.2f ms of 600 MHz per 1280x%u\n", sw, px, px * 1280 * h / 600e3, h);
    }
    printf(bad ? "%d tiles DIFFERENT\n" : "all the same\n", bad); return bad != 0;
}
