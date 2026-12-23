#include QMK_KEYBOARD_H
#include "keymap_french_mac_iso.h"
#include "screen.h"
#include "pet/pet.h"

/* AZERTY for macOS, same as the keycaps of this keyboard.
 * The Mac must use the "Français" layout (not "Français - PC") and see the keyboard as ANSI, which is
 * what it does when nothing was chosen. */

/* macOS swaps these two codes between ANSI and ISO keyboards, and the names of keymap_french_mac_iso.h are for ISO. */
#define KEY_AT FR_LABK // @ #
#define KEY_LT FR_AT   // < >

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(
        KC_ESC,  KC_BRID, KC_BRIU, KC_MCTL, KC_WSCH, KC_NO,                       KC_NO,   KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU,
        KEY_AT,  FR_AMPR, FR_LEAC, FR_DQUO, FR_QUOT, FR_LPRN,                     FR_SECT, FR_LEGR, FR_EXLM, FR_LCCE, FR_LAGR, FR_RPRN, FR_MINS,
        KC_TAB,  FR_A,    FR_Z,    FR_E,    FR_R,    FR_T,                        FR_Y,    FR_U,    FR_I,    FR_O,    FR_P,    FR_CIRC, FR_DLR,
                 FR_Q,    FR_S,    FR_D,    FR_F,    FR_G,                        FR_H,    FR_J,    FR_K,    FR_L,    FR_M,    FR_LUGR,
        KC_LSFT, FR_W,    FR_X,    FR_C,    FR_V,    FR_B,    KC_ENT,  KC_DEL,    FR_N,    FR_COMM, FR_SCLN, FR_COLN, FR_EQL,  KC_UP,   KC_RSFT,
        KC_LCTL, KC_LOPT, KC_LCMD,          KC_SPC,           KC_BSPC,                              MO(1),   KEY_LT,  KC_LEFT, KC_DOWN, KC_RGHT,
        KC_MUTE /* knob push, see README.md */
    ),
    [1] = LAYOUT(
        _______, KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,                       KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,
        FR_GRV,  _______, _______, _______, _______, _______,                     _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______,                     _______, _______, _______, _______, _______, _______, _______,
                 _______, _______, _______, _______, _______,                     _______, _______, _______, _______, _______, _______,
        KC_CAPS, _______, _______, _______, _______, _______, _______, _______,   _______, _______, _______, _______, _______, KC_PGUP, _______,
        _______, _______, _______,          _______,          KC_DEL,                               _______, _______, KC_HOME, KC_PGDN, KC_END,
        _______
    ),
};

const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [1] = { ENCODER_CCW_CW(VIEW_PREV, VIEW_NEXT) },
};

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed && !IS_ENCODEREVENT(record->event)) {
        pet_key(timer_read32());
    }
    return true;
}

/* The menu of the dog: hold Fn, choose with the knob (VIEW_PREV and VIEW_NEXT), release Fn to do it. */
layer_state_t layer_state_set_user(layer_state_t state) {
    pet_menu(layer_state_cmp(state, 1), timer_read32());
    return state;
}

/* The Discord state and the special days take the LEDs over; the pulse goes on underneath. */
bool rgb_matrix_indicators_user(void) {
    uint8_t rgb[3];

    for (uint8_t i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        if (pet_led(i, timer_read32(), rgb)) {
            uint8_t max = rgb_matrix_get_val();
            rgb_matrix_set_color(i, rgb[0] * max / 255, rgb[1] * max / 255, rgb[2] * max / 255);
        }
    }
    return false;
}

/* No saved dog yet: this keyboard is new, or had another keymap whose LED settings are still there. */
void eeconfig_init_user_datablock(void) {
    pet_init();
    eeconfig_update_user_datablock(&pet_save, 0, sizeof(pet_save));
}

void keyboard_post_init_user(void) {
    if (!eeconfig_is_user_datablock_valid()) {
        eeconfig_init_user_datablock();
        eeconfig_update_rgb_matrix_default();
    }
}
