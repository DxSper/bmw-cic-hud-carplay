/*
 * The phone's route guidance (iAP2 0x5201 / 0x5202), for the head-up display (plugin/hud_out.h).
 *
 * Writer: the iAP2 control thread, through cpl_meta_on_iap2_message. Reader: HmiMain's HMI thread.
 */
#ifndef CPL_GUIDANCE_H
#define CPL_GUIDANCE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The next maneuver. type: its kind as the phone numbers it; angle: the way out, clockwise from straight on; unit: 0 km,
 * 1 mi, 2 m, 3 yd, 4 ft; metres: the distance to it, -1 not known; distance: the same as the phone's text; road: the street
 * it leads into (UTF-8), empty without one. */
struct cpl_guidance {
    int active, type, has_angle, angle, left_hand, unit, metres;
    char distance[12], road[64];
};

/* Returns 1 with *g filled; g->active 0: the phone guides nowhere, or has said nothing for 10 s. */
int cicplay_guidance(struct cpl_guidance *g);

void cpl_guidance_message(uint16_t id, const uint8_t *body, size_t len);
void cpl_guidance_reset(void);
/* 1 once per change: the navigation app on the phone and whether it gives maneuvers. For the log. */
int cpl_guidance_app(char *name, size_t size, int *gives);

#ifdef __cplusplus
}
#endif

#endif
