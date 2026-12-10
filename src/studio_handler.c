/*
 * ZMK Studio custom RPC "keeb__hold_tap": read and change each runtime hold-tap's settings.
 * Needs Studio unlocked (secured), like the keymap.
 * SPDX-License-Identifier: MIT
 */
#include <pb_decode.h>
#include <pb_encode.h>
#include <keeb/hold_tap/hold_tap.pb.h>
#include <zmk/studio/custom.h>
#include <zmk/runtime_hold_tap.h>
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

BUILD_ASSERT(CONFIG_ZMK_RUNTIME_HOLD_TAP_MAX_INSTANCES <= 8, "hold_tap.options: State.hold_taps max_count is 8");

static struct zmk_rpc_custom_subsystem_meta hold_tap_meta = {
    ZMK_RPC_CUSTOM_SUBSYSTEM_UI_URLS("http://localhost:5173"),
    .security = ZMK_STUDIO_RPC_HANDLER_SECURED,
};

static bool hold_tap_handle(const zmk_custom_CallRequest *raw, pb_callback_t *encode_response);
ZMK_RPC_CUSTOM_SUBSYSTEM(keeb__hold_tap, &hold_tap_meta, hold_tap_handle);
ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(keeb__hold_tap, keeb_hold_tap_Response);

static void error(keeb_hold_tap_Response *resp, const char *message) {
    resp->which_response_type = keeb_hold_tap_Response_error_tag;
    strncpy(resp->response_type.error.message, message, sizeof(resp->response_type.error.message) - 1);
}

static keeb_hold_tap_Params to_wire(const struct zmk_rht_params *p) {
    return (keeb_hold_tap_Params){
        .tapping_term_ms = p->tapping_term_ms, .quick_tap_ms = p->quick_tap_ms,
        .require_prior_idle_ms = p->require_prior_idle_ms, .flavor = (keeb_hold_tap_Flavor)p->flavor,
        .retro_tap = p->retro_tap, .hold_while_undecided = p->hold_while_undecided,
        .hold_while_undecided_linger = p->hold_while_undecided_linger,
        .hold_trigger_on_release = p->hold_trigger_on_release,
    };
}

static struct zmk_rht_params from_wire(const keeb_hold_tap_Params *w) {
    return (struct zmk_rht_params){
        .tapping_term_ms = w->tapping_term_ms, .quick_tap_ms = w->quick_tap_ms,
        .require_prior_idle_ms = w->require_prior_idle_ms, .flavor = (uint8_t)w->flavor,
        .retro_tap = w->retro_tap, .hold_while_undecided = w->hold_while_undecided,
        .hold_while_undecided_linger = w->hold_while_undecided_linger,
        .hold_trigger_on_release = w->hold_trigger_on_release,
    };
}

static bool hold_tap_handle(const zmk_custom_CallRequest *raw, pb_callback_t *encode_response) {
    keeb_hold_tap_Response *resp = ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER_ALLOCATE(keeb__hold_tap, encode_response);
    keeb_hold_tap_Request req = keeb_hold_tap_Request_init_zero;
    pb_istream_t stream = pb_istream_from_buffer(raw->payload.bytes, raw->payload.size);
    if (!pb_decode(&stream, keeb_hold_tap_Request_fields, &req)) {
        error(resp, "Failed to decode request");
        return true;
    }
    int rc = 0;
    switch (req.which_request_type) {
    case keeb_hold_tap_Request_list_tag:
        break;
    case keeb_hold_tap_Request_set_tag: {
        int i = zmk_rht_find(req.request_type.set.name);
        if (i < 0) {
            error(resp, "No such hold-tap");
            return true;
        }
        struct zmk_rht_params p = from_wire(&req.request_type.set.params);
        rc = zmk_rht_set(i, &p, req.request_type.set.persist);
        if (rc == -EINVAL) {
            error(resp, "Value out of range");
            return true;
        }
        break;
    }
    case keeb_hold_tap_Request_reset_tag: {
        int i = zmk_rht_find(req.request_type.reset.name);
        if (i < 0) {
            error(resp, "No such hold-tap");
            return true;
        }
        rc = zmk_rht_reset(i, req.request_type.reset.persist);
        break;
    }
    case keeb_hold_tap_Request_save_tag:
        rc = zmk_rht_save();
        break;
    case keeb_hold_tap_Request_discard_tag:
        rc = zmk_rht_discard();
        break;
    default:
        error(resp, "Unsupported request");
        return true;
    }
    if (rc) {
        error(resp, "Failed to save");
        return true;
    }
    keeb_hold_tap_State *st = &resp->response_type.state;
    resp->which_response_type = keeb_hold_tap_Response_state_tag;
    *st = (keeb_hold_tap_State)keeb_hold_tap_State_init_zero;
    for (int i = 0; i < zmk_rht_count() && i < CONFIG_ZMK_RUNTIME_HOLD_TAP_MAX_INSTANCES; i++) {
        keeb_hold_tap_HoldTap *h = &st->hold_taps[st->hold_taps_count++];
        struct zmk_rht_params cur, def;
        zmk_rht_get(i, &cur);
        zmk_rht_defaults(i, &def);
        strncpy(h->name, zmk_rht_name(i), sizeof(h->name) - 1);
        h->has_current = true;
        h->current = to_wire(&cur);
        h->has_defaults = true;
        h->defaults = to_wire(&def);
    }
    st->has_unsaved_changes = zmk_rht_unsaved();
    st->min_ms = ZMK_RHT_MIN_MS;
    st->max_ms = ZMK_RHT_MAX_MS;
    return true;
}
