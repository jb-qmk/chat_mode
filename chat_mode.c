#include "quantum.h"
#include "chat_mode.h"

ASSERT_COMMUNITY_MODULES_MIN_API_VERSION(1, 0, 0);

#if defined(CONSOLE_ENABLE) && defined(CHAT_MODE_DEBUG)
#    define debug_log(format, ...) dprintf("chat_mode: " format "\n", ##__VA_ARGS__)
#else
#    define debug_log(format, ...) \
        do {                         \
        } while (0)
#endif

#if defined(CONSOLE_ENABLE)
#    define debug_warning(format, ...) dprintf("chat_mode: warning: " format "\n", ##__VA_ARGS__)
#else
#    define debug_warning(format, ...) \
        do {                             \
        } while (0)
#endif

// What happened to the Enter key that is physically held down right now.
typedef enum {
    ENTER_IDLE,     // not captured, QMK handles it as usual
    ENTER_PENDING,  // captured, tap vs. hold is decided on key release
    ENTER_CONSUMED, // captured and already acted upon, the key release is only swallowed
} enter_state_t;

static bool module_enabled = true; // persisted in EEPROM
static bool active = false;        // a multi-line message is being typed
static enter_state_t enter_state = ENTER_IDLE;
static keypos_t enter_position;
static uint32_t enter_pressed_at;

// ---- Public API ----------------------------------------------------------------------------------

void chat_mode_reset(void) {
    if (active)
        debug_log("message ended");
    active = false;

    if (enter_state == ENTER_PENDING)
        enter_state = ENTER_CONSUMED;
}

static void set_enabled(bool enable) {
    module_enabled = enable;
    debug_log("%s", module_enabled ? "enabled" : "disabled");

    if (!module_enabled)
        chat_mode_reset();

    const uint8_t stored = module_enabled;
    eeconfig_update_chat_mode_datablock(&stored, 0, sizeof(stored));
}

void chat_mode_on(void) {
    set_enabled(true);
}

void chat_mode_off(void) {
    set_enabled(false);
}

void chat_mode_toggle(void) {
    set_enabled(!module_enabled);
}

bool chat_mode_is_enabled(void) {
    return module_enabled;
}

bool chat_mode_is_active(void) {
    return active;
}

// ---- Helpers -------------------------------------------------------------------------------------

static uint8_t effective_mods(void) {
    uint8_t mods = get_mods() | get_weak_mods();

#ifndef NO_ACTION_ONESHOT
    mods |= get_oneshot_mods();
#endif

    return mods;
}

// At least one modifier from `mask` is held and none from outside of it.
static bool only_mods(uint8_t mods, uint8_t mask) {
    return (mods & mask) && !(mods & ~mask);
}

static void submit(void) {
    debug_log("submit");
    chat_mode_reset();
    tap_code(KC_ENT);
}

// A Ctrl that is physically held stays held for the keys that follow, a one-shot Ctrl is used up.
static void submit_without_ctrl(void) {
    const uint8_t held_mods = get_mods();

#ifndef NO_ACTION_ONESHOT
    del_oneshot_mods(MOD_MASK_CTRL);
#endif
    del_weak_mods(MOD_MASK_CTRL);
    unregister_mods(MOD_MASK_CTRL);

    submit();

    register_mods(held_mods);
}

static void newline(void) {
    debug_log("new line");
    tap_code16(S(KC_ENT));
}

static void capture_enter(keypos_t position, enter_state_t state) {
    enter_position = position;
    enter_state = state;
}

// ---- Key processing ------------------------------------------------------------------------------
// The handlers follow the QMK convention: `false` means the event was consumed.

static bool process_switch_keycode(uint16_t keycode, bool pressed) {
    switch (keycode) {
        case CHAT_MODE_ON:
            if (pressed)
                chat_mode_on();
            return false;

        case CHAT_MODE_OFF:
            if (pressed)
                chat_mode_off();
            return false;

        case CHAT_MODE_TOGGLE:
            if (pressed)
                chat_mode_toggle();
            return false;

        default:
            return true;
    }
}

// The captured Enter comes back: on release a pending one resolves into newline (tap) or submit (hold).
static bool process_captured_enter(keyevent_t event) {
    if (enter_state == ENTER_IDLE || !KEYEQ(enter_position, event.key))
        return true;

    const bool was_pending = enter_state == ENTER_PENDING;
    enter_state = ENTER_IDLE;

    if (event.pressed)
        return true; // its release got lost; treat this as a fresh press

    if (was_pending) {
        if (timer_elapsed32(enter_pressed_at) >= CHAT_MODE_TAPPING_TERM)
            submit();
        else
            newline();
    }

    return false;
}

//   Shift+Enter  passes through and starts a multi-line message
// While the message is being typed:
//   Enter        tap = newline, hold = submit
//   Ctrl+Enter   submit
static bool process_enter_press(keypos_t position) {
    const uint8_t mods = effective_mods();

    if (only_mods(mods, MOD_MASK_SHIFT)) {
        if (!active)
            debug_log("message started");
        active = true;
        return true;
    }

    if (!active)
        return true;

    if (mods == 0) {
        capture_enter(position, ENTER_PENDING);
        enter_pressed_at = timer_read32();
        return false;
    }

    if (only_mods(mods, MOD_MASK_CTRL)) {
        capture_enter(position, ENTER_CONSUMED);
        submit_without_ctrl();
        return false;
    }

    return true;
}

bool process_record_chat_mode(uint16_t keycode, keyrecord_t* record) {
    if (!process_record_chat_mode_kb(keycode, record))
        return false;

    if (!process_switch_keycode(keycode, record->event.pressed))
        return false;

    if (!module_enabled)
        return true;

    if (!process_captured_enter(record->event))
        return false;

    if (!record->event.pressed)
        return true;

    if (keycode == KC_ESC) {
        chat_mode_reset();
        return true;
    }

    // Another key pressed while Enter is still undecided: Enter was a tap.
    if (enter_state == ENTER_PENDING) {
        newline();
        enter_state = ENTER_CONSUMED;
    }

    if (keycode != KC_ENT)
        return true;

#ifdef CAPS_WORD_ENABLE
    // Enter ends Caps Word. Let it end now: with CAPS_WORD_INVERT_ON_SHIFT a held Shift is invisible until then.
    if (is_caps_word_on() && !process_caps_word(keycode, record))
        return false;
#endif

    return process_enter_press(record->event.key);
}

// ---- QMK hooks -----------------------------------------------------------------------------------

void eeconfig_init_chat_mode_datablock(void) {
    const uint8_t stored = true;
    eeconfig_update_chat_mode_datablock(&stored, 0, sizeof(stored));
}

void keyboard_post_init_chat_mode(void) {
    uint8_t stored;
    eeconfig_read_chat_mode_datablock(&stored, 0, sizeof(stored));
    module_enabled = stored != 0;

    keyboard_post_init_chat_mode_kb();
}

#if CHAT_MODE_IDLE_TIMEOUT_MS > 0
void housekeeping_task_chat_mode(void) {
    housekeeping_task_chat_mode_kb();

    if (active && last_input_activity_elapsed() >= CHAT_MODE_IDLE_TIMEOUT_MS)
        chat_mode_reset();
}
#endif

void suspend_wakeup_init_chat_mode(void) {
    chat_mode_reset();
    suspend_wakeup_init_chat_mode_kb();
}
