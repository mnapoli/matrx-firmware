#include QMK_KEYBOARD_H
#include "keymap_bepo.h"
#include "qmk_settings.h"
#include "vial.h"
#include "screen.h"

/* Matthieu's layout, carried over from the matrx v2.
 * The computer must use a BÉPO layout: BP_* are BÉPO positions.
 * On the macOS "bépo-matthieu" layout, W and ^ are swapped: BP_DCIR types w, BP_W types ^. */

#define EXPO LOPT(KC_TAB)
#define SPOT LCTL(KC_SPC)

enum { TD_FN };

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(
        KC_ESC,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,                       KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,
        BP_DLR,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                        KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    BP_EQL,  BP_PERC,
        KC_TAB,  BP_B,    BP_EACU, BP_P,    BP_O,    BP_EGRV,                     BP_DCIR, BP_V,    BP_D,    BP_L,    BP_J,    BP_Z,    BP_W,
                 BP_A,    BP_U,    BP_I,    BP_E,    BP_COMM,                     BP_C,    BP_T,    BP_S,    BP_R,    BP_N,    BP_M,
        KC_LSFT, BP_AGRV, BP_Y,    BP_X,    BP_DOT,  BP_K,    KC_ENT,  KC_DEL,    BP_QUOT, BP_Q,    BP_G,    BP_H,    BP_F,    KC_UP,   KC_RSFT,
        KC_LCMD, KC_LCTL, TD(TD_FN),        LALT_T(KC_SPC),   RALT_T(KC_BSPC),                      SPOT,    KC_NO,   KC_LEFT, KC_DOWN, KC_RGHT,
        KC_MUTE /* knob push, see firmware/README.md */
    ),
    [1] = LAYOUT(
        QK_BOOT, _______, _______, _______, _______, _______,                     _______, _______, _______, _______, _______, KC_BRID, KC_BRIU,
        _______, _______, _______, _______, _______, _______,                     _______, _______, _______, _______, _______, _______, _______,
        EXPO,    _______, _______, _______, _______, _______,                     _______, _______, _______, _______, _______, _______, _______,
                 _______, _______, _______, _______, _______,                     _______, _______, _______, _______, _______, _______,
        AS_TOGG, _______, _______, _______, _______, _______, _______, _______,   _______, _______, _______, _______, _______, KC_VOLU, _______,
        _______, _______, _______,          KC_MPLY,          KC_MUTE,                              _______, _______, KC_MPRV, KC_VOLD, KC_MNXT,
        _______
    ),
};

const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [1] = { ENCODER_CCW_CW(VIEW_PREV, VIEW_NEXT) },
};

/* Vial keeps tap dances, key overrides and Auto Shift in its settings memory, which is erased by every new build.
 * These are the values to start from; they can then be changed in Vial. */
static const vial_tap_dance_entry_t default_fn = {
    .on_tap              = EXPO,
    .on_hold             = MO(1),
    .custom_tapping_term = TAPPING_TERM,
};

/* Alt + c types ç (with Shift: Ç). */
static const vial_key_override_entry_t default_cedilla = {
    .trigger           = BP_C,
    .replacement       = BP_CCED,
    .layers            = 0xFFFF,
    .trigger_mods      = MOD_MASK_ALT, // either one
    .negative_mod_mask = MOD_MASK_CTRL | MOD_MASK_GUI,
    .suppressed_mods   = MOD_MASK_ALT,
    .options           = vial_ko_enabled | vial_ko_option_activation_trigger_down | vial_ko_option_no_reregister_trigger,
};

void keyboard_post_init_user(void) {
    vial_tap_dance_entry_t fn;

    if (dynamic_keymap_get_tap_dance(TD_FN, &fn) != 0 || fn.on_tap != KC_NO || fn.on_hold != KC_NO) {
        return;
    }
    dynamic_keymap_set_tap_dance(TD_FN, &default_fn);
    dynamic_keymap_set_key_override(0, &default_cedilla);
    vial_init(); // reloads both

    uint8_t auto_shift = 1; // enabled, for letters, digits and symbols
    qmk_settings_set(3, &auto_shift, sizeof(auto_shift));

    // A new build does not reset the LED settings by itself.
    eeconfig_update_rgb_matrix_default();
}
