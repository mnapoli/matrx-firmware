#include "quantum.h"
#include "screen.h"

void keyboard_post_init_kb(void) {
    screen_init();
    keyboard_post_init_user();
}

bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    if (!process_record_user(keycode, record)) {
        return false;
    }
    if (record->event.pressed) {
        switch (keycode) {
            case VIEW_PREV:
                screen_change_view(-1);
                return false;
            case VIEW_NEXT:
                screen_change_view(+1);
                return false;
            case KC_AUDIO_VOL_UP:
                screen_volume_key(+1);
                break;
            case KC_AUDIO_VOL_DOWN:
                screen_volume_key(-1);
                break;
            case KC_AUDIO_MUTE:
                screen_volume_key(0);
                break;
        }
    }
    return true;
}

void housekeeping_task_kb(void) {
    screen_task();
    housekeeping_task_user();
}

void suspend_power_down_kb(void) {
    screen_backlight(false);
    suspend_power_down_user();
}

void suspend_wakeup_init_kb(void) {
    screen_backlight(true);
    suspend_wakeup_init_user();
}
