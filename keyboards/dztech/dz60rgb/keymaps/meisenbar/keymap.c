#include QMK_KEYBOARD_H
#include "lib/lib8tion/lib8tion.h"

enum unicode_names {
    AUML,
    UUML,
    OUML,
    SUML
};

const uint32_t PROGMEM unicode_map[] = {
    [AUML]  = 0xC3A4,  // ‽
    [UUML] = 0xC3BC,  // ⸮
    [OUML]  = 0xC3B6, // 🐍
    [SUML]  = 0xC39F, // 🐍
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(
        QK_GESC,        KC_1,    KC_2,            KC_3,    KC_4,    KC_5,    KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS,         KC_EQL,  KC_BSPC,
        KC_TAB,         KC_Q,    KC_W,            KC_E,    KC_R,    KC_T,    KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC,         KC_RBRC, KC_BSLS,
        LT(1, KC_NO),   KC_A,    KC_S,            KC_D,    KC_F,    KC_G,    KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,                  KC_ENT,
        KC_LSFT,                 KC_Z,            KC_X,    KC_C,    KC_V,    KC_B,    KC_N,    KC_M,    KC_COMM, KC_DOT,  RSFT_T(KC_SLSH), KC_UP,   LT(2, KC_DEL),
        KC_LCTL,        KC_LALT, KC_LGUI,                       KC_SPC,                  KC_RALT, MO(1),   KC_LEFT,         KC_DOWN, KC_RGHT
    ),
    [1] = LAYOUT(
        TO(3),   KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  KC_DEL,
        _______, _______, _______,   RALT(KC_5), RM_TOGG, _______, KC_CALC, RALT(KC_Y), KC_INS,  RALT(KC_P), KC_PSCR, KC_SCRL, KC_PAUS, QK_BOOT,
        _______, RALT(KC_Q), RALT(KC_S), _______, _______, _______, KC_LEFT, KC_DOWN, KC_UP, KC_RGHT, KC_HOME, KC_GRV,   EE_CLR,
        _______,          _______, _______, _______, _______, _______, NK_TOGG, _______, _______, KC_END,  KC_RSFT, KC_VOLU, KC_MUTE,
        _______, _______, _______,                            TO(4),                     KC_MPLY, _______, KC_MPRV, KC_VOLD, KC_MNXT
    ),
    [2] = LAYOUT(
        _______, KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  KC_DEL,
        _______, RM_TOGG, _______, _______, _______, _______, _______, RM_VALU, RM_VALD, _______, _______, _______, _______, QK_BOOT,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          EE_CLR,
        _______,          _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______,                            _______,                   _______, _______, _______, _______, _______
    ),
    [3] = LAYOUT(
        KC_NUM,  KC_PSLS, KC_PAST, KC_PMNS, KC_PPLS, _______, _______, _______, _______, KC_PSLS, KC_PAST, KC_PMNS, KC_PPLS, _______,
        _______, KC_P7,   KC_P8,   KC_P9,   _______, _______, _______, _______, KC_P7,   KC_P8,   KC_P9,   _______, _______, TO(0),
        _______, KC_P4,   KC_P5,   KC_P6,   _______, _______, _______, _______, KC_P4,   KC_P5,   KC_P6,   _______,          KC_PENT,
        _______,          KC_P1,   KC_P2,   KC_P3,   _______, _______, _______, _______, KC_P1,   KC_P2,   KC_P3,   _______, _______,
        _______, KC_P0,   KC_PDOT,                            KC_PENT,                   KC_P0,   KC_PDOT, _______, _______, _______
    )
};

// RSFT_T(KC_SLSH), decided when the next key goes down: a letter typed mid-word (the press before /
// was a letter within MID_WORD_MS) is a roll like "and/or", so /. Anything else is Shift: ! ? : after a
// word, capitals after Space, slow camelCase.
#define MID_WORD_MS 150
static uint16_t prev_press_keycode, prev_press_time;

bool get_chordal_hold(uint16_t tap_hold_keycode, keyrecord_t *tap_hold_record, uint16_t other_keycode, keyrecord_t *other_record) {
    if (tap_hold_keycode != RSFT_T(KC_SLSH)) return true;
    bool mid_word = prev_press_keycode >= KC_A && prev_press_keycode <= KC_Z &&
                    TIMER_DIFF_16(tap_hold_record->event.time, prev_press_time) < MID_WORD_MS;
    return !(mid_word && other_keycode >= KC_A && other_keycode <= KC_Z);
}

// Per-key colour overrides set by a host script over VIA's custom channel (RAM only).
// SET:    [0x07, 0x00, 0x01, n, (led, r, g, b) * n]
// CLEAR:  [0x07, 0x00, 0x02]   (also resets the effect to steady)
// EFFECT: [0x07, 0x00, 0x03, effect, dur_hi, dur_lo, period_hi, period_lo]   effect 0 = steady, 1 = attention, 2 = breathe; dur and breathe period in ms (big-endian), dur 0 = no auto-clear, period 0 = default
static uint8_t override_rgb[RGB_MATRIX_LED_COUNT][3];
static uint8_t override_set[(RGB_MATRIX_LED_COUNT + 7) / 8];

#define EFFECT_STEADY    0
#define EFFECT_ATTENTION 1
#define EFFECT_BREATHE   2
// Breathe: one dark-bright-dark pulse per period (host sends duration = pulses * period).
#define BREATHE_DEFAULT_PERIOD_MS 1000
// Attention timings: capture burst (white flashes), then lock pulse (on, then off).
#define CAPTURE_MS     360
#define FLASH_MS       60
#define LOCK_PERIOD_MS 320
#define LOCK_ON_MS     240
#define FLASH_R        160
#define FLASH_G        255
#define FLASH_B        255

static uint8_t  override_effect;
static uint16_t override_duration_ms;
static uint16_t override_period_ms;
static uint32_t effect_start;

static void clear_overrides(void) {
    memset(override_set, 0, sizeof(override_set));
    override_effect      = EFFECT_STEADY;
    override_duration_ms = 0;
    override_period_ms   = 0;
}

void via_custom_value_command_kb(uint8_t *data, uint8_t length) {
    if (length < 3 || data[1] != id_custom_channel) {
        data[0] = id_unhandled;
        return;
    }
    switch (data[2]) {
        case 0x01: {
            if (length < 4) return;
            uint8_t n = data[3];
            for (uint8_t k = 0; k < n && 4 + 4 * k + 3 < length; k++) {
                uint8_t *e = &data[4 + 4 * k];
                if (e[0] >= RGB_MATRIX_LED_COUNT) continue;
                override_rgb[e[0]][0] = e[1];
                override_rgb[e[0]][1] = e[2];
                override_rgb[e[0]][2] = e[3];
                override_set[e[0] / 8] |= 1 << (e[0] % 8);
            }
            break;
        }
        case 0x02:
            clear_overrides();
            break;
        case 0x03:
            if (length < 6 || data[3] > EFFECT_BREATHE) {
                data[0] = id_unhandled;
                return;
            }
            override_effect      = data[3];
            override_duration_ms = (data[4] << 8) | data[5];
            override_period_ms   = length >= 8 ? (data[6] << 8) | data[7] : 0;
            effect_start         = timer_read32();
            break;
        default:
            data[0] = id_unhandled;
    }
}

#define BLINK_MS 150
static bool     blink_active;
static bool     blink_then_disable;
static uint8_t  blink_count;
static uint16_t blink_timer;

bool rgb_matrix_indicators_user(void) {
    uint8_t  v       = rgb_matrix_get_val();
    uint32_t elapsed = timer_elapsed32(effect_start);
    bool     flash   = false;
    bool     off     = false;
    uint16_t level   = 255;
    if (override_effect == EFFECT_ATTENTION) {
        if (elapsed < CAPTURE_MS) {
            flash = (elapsed % (2 * FLASH_MS)) < FLASH_MS;
        } else {
            off = ((elapsed - CAPTURE_MS) % LOCK_PERIOD_MS) >= LOCK_ON_MS;
        }
    }
    uint16_t period  = override_period_ms ? override_period_ms : BREATHE_DEFAULT_PERIOD_MS;
    if (override_effect == EFFECT_BREATHE) level = sin8((uint8_t)((elapsed % period) * 256 / period) + 192);
    for (uint8_t i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        if (!(override_set[i / 8] & (1 << (i % 8)))) continue;
        uint8_t r = override_rgb[i][0], g = override_rgb[i][1], b = override_rgb[i][2];
        if (flash) {
            r = FLASH_R;
            g = FLASH_G;
            b = FLASH_B;
        } else if (off) {
            r = g = b = 0;
        }
        uint32_t scale = (uint32_t)v * level;
        rgb_matrix_set_color(i, r * scale / 65025, g * scale / 65025, b * scale / 65025);
    }
    if (blink_active) {
        uint8_t led = g_led_config.matrix_co[4][5]; // spacebar
        bool    on  = (timer_elapsed(blink_timer) / BLINK_MS) % 2 == 0;
        if (led != NO_LED) rgb_matrix_set_color(led, on ? RGB_MATRIX_MAXIMUM_BRIGHTNESS : 0, on ? RGB_MATRIX_MAXIMUM_BRIGHTNESS : 0, on ? RGB_MATRIX_MAXIMUM_BRIGHTNESS : 0);
    }
    return true;
}

bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) {
    return keycode == LT(1, KC_NO);
}

// RM_TOGG feedback: blink the spacebar LED white. On->off blinks once and disables afterwards; off->on enables, then blinks 3 times.
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        prev_press_keycode = keycode;
        prev_press_time    = record->event.time;
    }
    // Caps: hold = layer 1, tap = Ctrl+Space (terminal leader). LT() only takes basic keycodes.
    static bool caps_held;
    if (keycode == LT(1, KC_NO)) {
        if (!record->tap.count) {
            caps_held = record->event.pressed;
            return true;
        }
        if (record->event.pressed) tap_code16(C(KC_SPC));
        return false;
    }
    // Caps + hjkl = leader + h/j/k/l. The right Fn (MO(1)) keeps the arrows.
    if (caps_held && record->event.pressed) {
        uint8_t letter = keycode == KC_LEFT ? KC_H : keycode == KC_DOWN ? KC_J : keycode == KC_UP ? KC_K : keycode == KC_RGHT ? KC_L : KC_NO;
        if (letter != KC_NO) {
            tap_code16(C(KC_SPC));
            tap_code(letter);
            return false;
        }
    }
    if (keycode != RM_TOGG) return true;
    if (record->event.pressed && !blink_active) {
        blink_then_disable = rgb_matrix_is_enabled();
        blink_count        = blink_then_disable ? 1 : 3;
        if (!blink_then_disable) rgb_matrix_enable_noeeprom();
        blink_active = true;
        blink_timer  = timer_read();
    }
    return false;
}

void housekeeping_task_user(void) {
    if (override_duration_ms && timer_elapsed32(effect_start) >= override_duration_ms) clear_overrides();
    if (blink_active && timer_elapsed(blink_timer) >= 2 * BLINK_MS * blink_count) {
        blink_active = false;
        if (blink_then_disable) rgb_matrix_disable_noeeprom();
    }
}

// Every boot: RGB on (toggle is RAM-only) and only the dark BLANK effect, undoing any effect picked via VIA/qmk_hid.
void keyboard_post_init_user(void) {
    rgb_matrix_enable_noeeprom();
    rgb_matrix_mode_noeeprom(RGB_MATRIX_CUSTOM_BLANK);
}
