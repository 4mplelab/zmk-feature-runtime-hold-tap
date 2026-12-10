#pragma once

#include <stdbool.h>
#include <stdint.h>

/* The hold-tap settings that can change at runtime (a subset of ZMK's behavior_hold_tap_config). */
struct zmk_rht_params {
    int32_t tapping_term_ms;
    int32_t quick_tap_ms;
    int32_t require_prior_idle_ms;
    uint8_t flavor; /* 0 hold-preferred, 1 balanced, 2 tap-preferred, 3 tap-unless-interrupted */
    bool retro_tap;
    bool hold_while_undecided;
    bool hold_while_undecided_linger;
    bool hold_trigger_on_release;
};

#define ZMK_RHT_MIN_MS 50
#define ZMK_RHT_MAX_MS 2000

/* Implemented in the hold-tap code generated from ZMK's behavior_hold_tap.c (see CMakeLists.txt). */
int zmk_rht_count(void);
const char *zmk_rht_name(int i);
void zmk_rht_defaults(int i, struct zmk_rht_params *out);
void zmk_rht_apply(int i, const struct zmk_rht_params *p);

/* Settings + Studio side (runtime_hold_tap.c). Index i is the hold-tap's place in zmk_rht_*. */
void zmk_rht_get(int i, struct zmk_rht_params *out);
int zmk_rht_set(int i, const struct zmk_rht_params *p, bool persist);
int zmk_rht_reset(int i, bool persist);
int zmk_rht_save(void);
int zmk_rht_discard(void);
bool zmk_rht_unsaved(void);
int zmk_rht_find(const char *name);
