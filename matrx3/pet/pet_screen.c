#include <string.h>
#include "quantum.h"
#include "qp.h"
#include "../computer.h"
#include "../screen.h"
#include "pet.h"

/* Puts the dog on the screen, in place of ../screen.c. A frame is drawn in memory, then compared with the screen and
 * sent 8 lines at a time, one group per turn of the main loop: the keys never wait for a whole image. */

#define FRAME_MS 100
#define STRIP_H 8
#define SAVE_MS 600000

static painter_device_t lcd;
static bool             ready;
static uint16_t         shown[PET_W * PET_H];
static uint8_t          next_line = PET_H;
static uint32_t         last_frame, last_save;

static void save(void) {
    eeconfig_update_user_datablock(&pet_save, 0, sizeof(pet_save)); // only writes what changed
    last_save = timer_read32();
}

void screen_backlight(bool on) {
    gpio_set_pin_output(LCD_BL_PIN);
    gpio_write_pin(LCD_BL_PIN, on);
    if (!on && ready) {
        save();
    }
}

static void read_inputs(void) {
    bool connected = computer_connected();

    pet_in.computer      = connected && computer.day;
    pet_in.hour          = computer.hour;
    pet_in.minute        = computer.minute;
    pet_in.day           = computer.day;
    pet_in.month         = computer.month;
    pet_in.year          = 2000 + computer.year;
    pet_in.voice         = computer.voice;
    pet_in.speaking      = computer.speaking;
    pet_in.session       = computer.claude_session;
    pet_in.week          = computer.claude_week;
    pet_in.session_reset = computer.claude_session_reset;
    pet_in.week_reset    = computer.claude_week_reset;
    pet_in.volume        = connected ? computer.volume : PET_NO_VALUE;
    pet_in.volume_muted  = computer.muted;
    pet_in.fn            = layer_state_is(1);
    pet_in.caps          = host_keyboard_led_state().caps_lock;
}

// Sends what changed in the next lines. True when the frame is complete.
static bool send_strip(void) {
    static uint16_t strip[PET_W * STRIP_H];

    if (next_line >= PET_H) {
        return true;
    }
    uint8_t y1 = next_line, y2 = MIN(y1 + STRIP_H, PET_H) - 1;
    int16_t left = PET_W, right = -1;
    for (uint8_t y = y1; y <= y2; y++) {
        const uint16_t *a = &pet_pixels[y * PET_W], *b = &shown[y * PET_W];
        for (int16_t x = 0; x < left; x++) {
            if (a[x] != b[x]) {
                left = x;
            }
        }
        for (int16_t x = PET_W - 1; x > right; x--) {
            if (a[x] != b[x]) {
                right = x;
            }
        }
    }
    if (right >= 0) {
        uint16_t w = right - left + 1;
        for (uint8_t y = y1; y <= y2; y++) {
            memcpy(&strip[(y - y1) * w], &pet_pixels[y * PET_W + left], w * 2);
            memcpy(&shown[y * PET_W + left], &pet_pixels[y * PET_W + left], w * 2);
        }
        qp_viewport(lcd, left, y1, right, y2);
        qp_pixdata(lcd, strip, w * (y2 - y1 + 1));
    }
    next_line = y2 + 1;
    return next_line >= PET_H;
}

void screen_init(void) {
    lcd   = qp_st7789_make_spi_device(135, 240, LCD_CS_PIN, LCD_DC_PIN, LCD_RST_PIN, 4, 3);
    ready = qp_init(lcd, QP_ROTATION_90);
    if (!ready) {
        return;
    }
    // The 135x240 glass sits in the middle of the controller's 240x320 memory
    qp_set_viewport_offsets(lcd, 40, 53);

    eeconfig_read_user_datablock(&pet_save, 0, sizeof(pet_save));
    pet_init();
#ifdef PET_OWNER
    strncpy(pet_save.owner, PET_OWNER, sizeof(pet_save.owner) - 1);
    eeconfig_update_user_datablock(&pet_save, 0, sizeof(pet_save)); // stays there with the next versions
#endif
    pet_draw(timer_read32());
    for (uint32_t i = 0; i < PET_W * PET_H; i++) {
        shown[i] = ~pet_pixels[i]; // everything has to be sent the first time
    }
    next_line = 0;
    while (!send_strip()) {
    }
    screen_backlight(true); // last, so that the random content of the memory never shows
}

void screen_show_volume(void) {
    pet_show_volume(timer_read32());
}

void screen_volume_key(int8_t step) {
    pet_volume(step, timer_read32());
}

void screen_change_view(int8_t step) {
    pet_menu(step);
}

void screen_task(void) {
    if (!ready || !send_strip()) {
        return;
    }
    uint32_t now = timer_read32();
    if (now - last_frame >= FRAME_MS) {
        last_frame = now;
        read_inputs();
        pet_draw(now);
        next_line = 0;
    }
    if (now - last_save >= SAVE_MS) {
        save();
    }
}
