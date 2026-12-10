# Runtime hold-tap: ZMK's own hold-tap, with a tapping term that can change at runtime.
#
# The behavior is generated at build time from ZMK's app/src/behaviors/behavior_hold_tap.c, so it
# follows the ZMK version in use. Only names and the config's constness change; if ZMK's file no
# longer contains what is replaced below, the build stops with a message instead of guessing.

zephyr_include_directories(include)

# Behaviors run on the central only (as in ZMK's own CMakeLists).
if(CONFIG_ZMK_RUNTIME_HOLD_TAP AND ((NOT CONFIG_ZMK_SPLIT) OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL))
    set(RHT_SOURCE ${APPLICATION_SOURCE_DIR}/src/behaviors/behavior_hold_tap.c)
    file(READ ${RHT_SOURCE} RHT_BODY)

    macro(rht_replace from to)
        string(FIND "${RHT_BODY}" "${from}" RHT_AT)
        if(RHT_AT EQUAL -1)
            message(FATAL_ERROR "zmk-feature-runtime-hold-tap: ZMK's behavior_hold_tap.c has changed ('${from}' not found). Update this module.")
        endif()
        string(REPLACE "${from}" "${to}" RHT_BODY "${RHT_BODY}")
    endmacro()

    rht_replace("#define DT_DRV_COMPAT zmk_behavior_hold_tap"
        "#define DT_DRV_COMPAT zmk_behavior_runtime_hold_tap\n#include <zmk/runtime_hold_tap.h>\n/* Own copies of ZMK's hold-tap globals, so both can be built together. */\n#define undecided_hold_tap rht_undecided_hold_tap\n#define active_hold_taps rht_active_hold_taps\n#define captured_events rht_captured_events\n#define last_tapped rht_last_tapped\n#define behavior_hold_tap_listener rht_listener\n#define behavior_hold_tap_timer_work_handler rht_timer_work_handler")
    rht_replace("CONFIG_ZMK_BEHAVIOR_HOLD_TAP_MAX_HELD" "CONFIG_ZMK_RUNTIME_HOLD_TAP_MAX_HELD")
    rht_replace("CONFIG_ZMK_BEHAVIOR_HOLD_TAP_MAX_CAPTURED_EVENTS" "CONFIG_ZMK_RUNTIME_HOLD_TAP_MAX_CAPTURED_EVENTS")
    rht_replace("ZMK_LISTENER(behavior_hold_tap," "ZMK_LISTENER(behavior_runtime_hold_tap,")
    rht_replace("ZMK_SUBSCRIPTION(behavior_hold_tap, zmk_position_state_changed)" "ZMK_SUBSCRIPTION(behavior_runtime_hold_tap, zmk_position_state_changed)")
    rht_replace("ZMK_SUBSCRIPTION(behavior_hold_tap, zmk_keycode_state_changed)" "ZMK_SUBSCRIPTION(behavior_runtime_hold_tap, zmk_keycode_state_changed)")
    # Captured events are raised again "at" the hold-tap's own listener. With the listener renamed, these must
    # name it too: an unregistered listener drops the events (the keys pressed while a hold-tap was undecided).
    rht_replace("const struct zmk_listener zmk_listener_behavior_hold_tap;" "const struct zmk_listener zmk_listener_behavior_runtime_hold_tap;")
    rht_replace("ZMK_EVENT_RAISE_AT(captured_event->data.keycode, behavior_hold_tap);" "ZMK_EVENT_RAISE_AT(captured_event->data.keycode, behavior_runtime_hold_tap);")
    rht_replace("ZMK_EVENT_RAISE_AT(captured_event->data.position, behavior_hold_tap);" "ZMK_EVENT_RAISE_AT(captured_event->data.position, behavior_runtime_hold_tap);")
    # The config lives in RAM so the tapping term can be written.
    rht_replace("static const struct behavior_hold_tap_config behavior_hold_tap_config_##n ="
        "static struct behavior_hold_tap_config behavior_hold_tap_config_##n =")
    rht_replace("DT_INST_FOREACH_STATUS_OKAY(KP_INST)" "DT_INST_FOREACH_STATUS_OKAY(KP_INST)

/* Every runtime hold-tap: its config (in RAM), its devicetree values and its device name. */
#define RHT_ENTRY(n) {&behavior_hold_tap_config_##n, DEVICE_DT_NAME(DT_DRV_INST(n)), {.tapping_term_ms = DT_INST_PROP(n, tapping_term_ms), .quick_tap_ms = DT_INST_PROP(n, quick_tap_ms), .require_prior_idle_ms = DT_INST_PROP(n, global_quick_tap) ? DT_INST_PROP(n, quick_tap_ms) : DT_INST_PROP(n, require_prior_idle_ms), .flavor = DT_ENUM_IDX(DT_DRV_INST(n), flavor), .retro_tap = DT_INST_PROP(n, retro_tap), .hold_while_undecided = DT_INST_PROP(n, hold_while_undecided), .hold_while_undecided_linger = DT_INST_PROP(n, hold_while_undecided_linger), .hold_trigger_on_release = DT_INST_PROP(n, hold_trigger_on_release)}},
static const struct {
    struct behavior_hold_tap_config *config;
    const char *name;
    struct zmk_rht_params defaults;
} rht_instances[] = {DT_INST_FOREACH_STATUS_OKAY(RHT_ENTRY)};

int zmk_rht_count(void) { return ARRAY_SIZE(rht_instances); }
const char *zmk_rht_name(int i) { return rht_instances[i].name; }
void zmk_rht_defaults(int i, struct zmk_rht_params *out) { *out = rht_instances[i].defaults; }
void zmk_rht_apply(int i, const struct zmk_rht_params *p) {
    struct behavior_hold_tap_config *c = rht_instances[i].config;
    c->tapping_term_ms = p->tapping_term_ms;
    c->quick_tap_ms = p->quick_tap_ms;
    c->require_prior_idle_ms = p->require_prior_idle_ms;
    c->flavor = (enum flavor)p->flavor;
    c->retro_tap = p->retro_tap;
    c->hold_while_undecided = p->hold_while_undecided;
    c->hold_while_undecided_linger = p->hold_while_undecided_linger;
    c->hold_trigger_on_release = p->hold_trigger_on_release;
}")

    string(REGEX MATCH "[^_a-z]behavior_hold_tap[,);]" RHT_LEFT "${RHT_BODY}")
    if(RHT_LEFT)
        message(FATAL_ERROR "zmk-feature-runtime-hold-tap: ZMK's behavior_hold_tap.c still names its listener (${RHT_LEFT}) after renaming. Update this module.")
    endif()

    set(RHT_GENERATED ${CMAKE_CURRENT_BINARY_DIR}/behavior_runtime_hold_tap.c)
    file(WRITE ${RHT_GENERATED}.tmp "/* Generated from ZMK's behavior_hold_tap.c (MIT, The ZMK Contributors) by zmk-feature-runtime-hold-tap. Do not edit. */\n${RHT_BODY}")
    file(COPY_FILE ${RHT_GENERATED}.tmp ${RHT_GENERATED} ONLY_IF_DIFFERENT)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${RHT_SOURCE})
    target_sources(app PRIVATE ${RHT_GENERATED} src/runtime_hold_tap.c)

    # ZMK calls event listeners in link order. Modules are added before ZMK's own sources, which would put
    # this hold-tap before the module listeners (runtime combos…) and after none of ZMK's own, unlike ZMK's
    # hold-tap. So once ZMK's app sources are in, move it to exactly where ZMK's hold-tap is in
    # app/CMakeLists.txt: right after behavior_key_toggle.c (or behavior_key_press.c), so it also comes
    # before sticky keys, caps word and key repeat for keycode events.
    function(rht_take_zmk_place generated)
        get_property(sources TARGET app PROPERTY SOURCES)
        list(REMOVE_ITEM sources ${generated})
        set(at -1)
        foreach(anchor behavior_key_toggle.c behavior_key_press.c)
            foreach(form ${APPLICATION_SOURCE_DIR}/src/behaviors/${anchor} src/behaviors/${anchor})
                if(at EQUAL -1)
                    list(FIND sources ${form} at)
                endif()
            endforeach()
        endforeach()
        if(at EQUAL -1)
            message(FATAL_ERROR "zmk-feature-runtime-hold-tap: ZMK's behavior_key_press.c not found in the app sources; cannot place the hold-tap like ZMK does. Update this module.")
        endif()
        math(EXPR at "${at} + 1")
        list(INSERT sources ${at} ${generated})
        set_property(TARGET app PROPERTY SOURCES ${sources})
    endfunction()
    # Deferred arguments are read when the call runs, so the path is written into the call now.
    cmake_language(EVAL CODE "cmake_language(DEFER DIRECTORY [[${APPLICATION_SOURCE_DIR}]] CALL rht_take_zmk_place [[${RHT_GENERATED}]])")

    if(CONFIG_ZMK_RUNTIME_HOLD_TAP_STUDIO_RPC)
        target_sources(app PRIVATE src/studio_handler.c)
        list(APPEND CMAKE_MODULE_PATH ${ZEPHYR_BASE}/modules/nanopb)
        include(nanopb)
        set(NANOPB_GENERATE_CPP_APPEND_PATH TRUE)
        set(NANOPB_GENERATE_CPP_STANDALONE OFF)
        zephyr_library()
        file(GLOB_RECURSE PROTO_FILES ${CMAKE_CURRENT_SOURCE_DIR}/proto/*.proto)
        nanopb_generate_cpp(proto_srcs proto_hdrs RELPATH ${CMAKE_CURRENT_SOURCE_DIR} ${PROTO_FILES})
        target_include_directories(${ZEPHYR_CURRENT_LIBRARY} PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
        target_sources(${ZEPHYR_CURRENT_LIBRARY} PRIVATE ${proto_srcs} ${proto_hdrs})
        target_include_directories(app PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/proto)
        add_dependencies(app ${ZEPHYR_CURRENT_LIBRARY})
    endif()
endif()
