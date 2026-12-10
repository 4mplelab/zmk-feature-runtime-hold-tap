/*
 * Runtime hold-tap settings: the live values of each hold-tap, and the ones kept in settings
 * ("rht/<device name>", e.g. rht/mod_tap). A hold-tap without saved settings uses its devicetree values.
 * SPDX-License-Identifier: MIT
 */
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>
#include <zephyr/logging/log.h>
#include <zmk/runtime_hold_tap.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define RHT_MAX CONFIG_ZMK_RUNTIME_HOLD_TAP_MAX_INSTANCES

static struct zmk_rht_params live[RHT_MAX], saved[RHT_MAX];
static bool ready;

/* Live and saved start as the devicetree values. */
static void init_once(void) {
    if (ready) {
        return;
    }
    for (int i = 0; i < zmk_rht_count() && i < RHT_MAX; i++) {
        zmk_rht_defaults(i, &live[i]);
        saved[i] = live[i];
    }
    ready = true;
}

int zmk_rht_find(const char *name) {
    for (int i = 0; i < zmk_rht_count() && i < RHT_MAX; i++) {
        if (strcmp(zmk_rht_name(i), name) == 0) {
            return i;
        }
    }
    return -ENOENT;
}

void zmk_rht_get(int i, struct zmk_rht_params *out) {
    init_once();
    *out = live[i];
}

static bool valid(const struct zmk_rht_params *p) {
    return p->tapping_term_ms >= ZMK_RHT_MIN_MS && p->tapping_term_ms <= ZMK_RHT_MAX_MS &&
           /* -1 turns quick tap / prior idle off, as in ZMK's devicetree defaults */
           p->quick_tap_ms >= -1 && p->quick_tap_ms <= ZMK_RHT_MAX_MS &&
           p->require_prior_idle_ms >= -1 && p->require_prior_idle_ms <= ZMK_RHT_MAX_MS && p->flavor <= 3;
}

static int store(int i) {
#if IS_ENABLED(CONFIG_SETTINGS)
    char key[48];
    snprintf(key, sizeof(key), "rht/%s", zmk_rht_name(i));
    struct zmk_rht_params def;
    zmk_rht_defaults(i, &def);
    /* Back at the devicetree values: nothing to keep. */
    int rc = memcmp(&live[i], &def, sizeof(def)) == 0 ? settings_delete(key)
                                                       : settings_save_one(key, &live[i], sizeof(live[i]));
    if (rc) {
        LOG_ERR("runtime hold-tap: saving %s failed (%d)", key, rc);
        return rc;
    }
#endif
    saved[i] = live[i];
    return 0;
}

int zmk_rht_set(int i, const struct zmk_rht_params *p, bool persist) {
    init_once();
    if (i < 0 || i >= zmk_rht_count() || i >= RHT_MAX || !valid(p)) {
        return -EINVAL;
    }
    live[i] = *p;
    zmk_rht_apply(i, p);
    return persist ? store(i) : 0;
}

int zmk_rht_reset(int i, bool persist) {
    struct zmk_rht_params def;
    if (i < 0 || i >= zmk_rht_count() || i >= RHT_MAX) {
        return -EINVAL;
    }
    zmk_rht_defaults(i, &def);
    return zmk_rht_set(i, &def, persist);
}

bool zmk_rht_unsaved(void) {
    init_once();
    for (int i = 0; i < zmk_rht_count() && i < RHT_MAX; i++) {
        if (memcmp(&live[i], &saved[i], sizeof(live[i])) != 0) {
            return true;
        }
    }
    return false;
}

int zmk_rht_save(void) {
    init_once();
    for (int i = 0; i < zmk_rht_count() && i < RHT_MAX; i++) {
        if (memcmp(&live[i], &saved[i], sizeof(live[i])) != 0) {
            int rc = store(i);
            if (rc) {
                return rc;
            }
        }
    }
    return 0;
}

int zmk_rht_discard(void) {
    init_once();
    for (int i = 0; i < zmk_rht_count() && i < RHT_MAX; i++) {
        live[i] = saved[i];
        zmk_rht_apply(i, &live[i]);
    }
    return 0;
}

#if IS_ENABLED(CONFIG_SETTINGS)
static int rht_settings_set(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg) {
    init_once();
    int i = zmk_rht_find(name);
    struct zmk_rht_params p;
    if (i < 0) {
        return 0; /* a hold-tap that no longer exists: ignore */
    }
    if (len != sizeof(p) || read_cb(cb_arg, &p, sizeof(p)) != sizeof(p) || !valid(&p)) {
        LOG_WRN("runtime hold-tap: ignoring bad saved settings of %s", name);
        return 0;
    }
    live[i] = saved[i] = p;
    zmk_rht_apply(i, &p);
    return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(rht, "rht", NULL, rht_settings_set, NULL, NULL);
#endif
