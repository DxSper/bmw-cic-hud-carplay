/*
 * The phone's route guidance: see cpl_guidance.h.
 *
 * 0x5202: one maneuver of the route: 1 its number, 3 its kind, 8 the side of the road (1 left), 11 the way out's angle.
 * 0x5201: 1 the state (0 none, 2 arrived), 10 / 11 / 12 the distance to the next maneuver (m, as text, its unit), 13 the
 * numbers of the next maneuvers. The phone sends a whole route's maneuvers again when it changes.
 */
#include "cpl_guidance.h"

#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "iap2/iap2_messages.h"

#define MANEUVERS 64

struct maneuver { uint8_t known, type, has_angle, left; int16_t angle; };

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static struct maneuver g_route[MANEUVERS];
static int g_state, g_next = -1, g_unit, g_metres = -1;
static char g_distance[12];

/* g_lock held. */
static void nowhere(void)
{
    g_next = g_metres = -1;
    g_distance[0] = '\0';
}

void cpl_guidance_reset(void)
{
    pthread_mutex_lock(&g_lock);
    memset(g_route, 0, sizeof(g_route));
    g_state = g_unit = 0;
    nowhere();
    pthread_mutex_unlock(&g_lock);
}

static void maneuver_update(const uint8_t *body, size_t len)
{
    struct iap2_param p;
    struct maneuver *m;
    uint16_t v;
    uint8_t b;
    if (iap2_param_find(body, len, 1, &p) != 1 || iap2_param_u16(&p, &v) != 0 || v >= MANEUVERS)
        return;
    m = &g_route[v];
    memset(m, 0, sizeof(*m));
    if (iap2_param_find(body, len, 3, &p) == 1 && iap2_param_u8(&p, &b) == 0) {
        m->type = b;
        m->known = 1;
    }
    if (iap2_param_find(body, len, 8, &p) == 1 && iap2_param_u8(&p, &b) == 0)
        m->left = b == 1;
    if (iap2_param_find(body, len, 11, &p) == 1 && iap2_param_u16(&p, &v) == 0) {
        m->angle = (int16_t)v;
        m->has_angle = 1;
    }
}

static void state_update(const uint8_t *body, size_t len)
{
    struct iap2_param p;
    uint8_t b;
    if (iap2_param_find(body, len, 1, &p) == 1 && iap2_param_u8(&p, &b) == 0)
        g_state = b;
    if (iap2_param_find(body, len, 10, &p) == 1)
        g_metres = p.len == 4 && !p.data[0] ? p.data[1] << 16 | p.data[2] << 8 | p.data[3] : -1;
    if (iap2_param_find(body, len, 11, &p) == 1 && iap2_param_string(&p, g_distance, sizeof(g_distance)) != 0)
        g_distance[0] = '\0';
    if (iap2_param_find(body, len, 12, &p) == 1 && iap2_param_u8(&p, &b) == 0)
        g_unit = b;
    if (iap2_param_find(body, len, 13, &p) == 1)
        g_next = p.len >= 2 ? (p.data[0] << 8 | p.data[1]) : -1;
    if (g_state == 0)
        nowhere();
}

void cpl_guidance_message(uint16_t id, const uint8_t *body, size_t len)
{
    if (!body || iap2_params_validate(body, len) != 0)
        return;
    pthread_mutex_lock(&g_lock);
    if (id == IAP2_MSG_ROUTE_GUIDANCE_MANEUVER_UPDATE)
        maneuver_update(body, len);
    else
        state_update(body, len);
    pthread_mutex_unlock(&g_lock);
}

int cicplay_guidance(struct cpl_guidance *g)
{
    memset(g, 0, sizeof(*g));
    pthread_mutex_lock(&g_lock);
    if (g_state != 0 && g_state != 2 && g_next >= 0 && g_next < MANEUVERS && g_route[g_next].known) {
        const struct maneuver *m = &g_route[g_next];
        g->active = 1;
        g->type = m->type;
        g->has_angle = m->has_angle;
        g->angle = m->angle;
        g->left_hand = m->left;
        g->unit = g_unit;
        g->metres = g_metres;
        memcpy(g->distance, g_distance, sizeof(g->distance));
    }
    pthread_mutex_unlock(&g_lock);
    return 1;
}
