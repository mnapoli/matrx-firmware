#pragma once

#include <stdbool.h>
#include <stdint.h>

/* The dog that lives on the screen of the AZERTY keyboard, with the Claude limits, the Discord voice state and the
 * special days. This part knows nothing about QMK, so that tools/sim.c can run it on a computer:
 * pet_screen.c connects it to the keyboard. */

#define PET_W 240
#define PET_H 135

typedef enum { VOICE_UNKNOWN, VOICE_OFF, VOICE_OPEN, VOICE_MUTED, VOICE_DEAF } voice_t;

typedef enum { PET_CANCEL, PET_FEED, PET_PLAY, PET_STROKE, PET_ACTIONS } pet_action_t;

#define PET_NO_VALUE 255

/* What the keyboard and the program of the Mac know */
typedef struct {
    bool     computer; // the program is running: the time and the date are right
    uint8_t  hour, minute, day, month;
    uint16_t year;
    voice_t  voice;
    bool     speaking;
    uint8_t  session, week;               // Claude limits in percent, PET_NO_VALUE when unknown
    uint16_t session_reset, week_reset;   // minutes left, 0 when unknown
    uint8_t  volume;                      // percent, PET_NO_VALUE when unknown
    bool     volume_muted;
    bool     caps;
} pet_input_t;

/* Kept when the keyboard is unplugged */
typedef struct {
    uint8_t  version;
    uint8_t  food, joy; // percent
    uint8_t  treats;
    uint16_t days;      // days spent together
    uint8_t  last_day, last_month;
    uint16_t keys;      // since the last treat
    char     owner[16]; // first name for the wishes, empty if not known; see owner.h in README.md
} pet_save_t;

extern pet_input_t pet_in;
extern pet_save_t  pet_save;

/* Pixels in the format of the screen: RGB565, high byte first */
extern uint16_t pet_pixels[PET_W * PET_H];

void pet_init(void);              // checks pet_save, starts a new dog if there is none
void pet_key(uint32_t now);       // a key was pressed
void pet_menu(bool open, uint32_t now); // Fn: held, opens the menu; released, does the chosen action
void pet_choose(int8_t step);     // moves in the menu
void pet_volume(int8_t step, uint32_t now); // volume key: +1, -1, 0 for mute
void pet_show_volume(uint32_t now);
void pet_draw(uint32_t now);      // draws a frame in pet_pixels
bool pet_led(uint8_t led, uint32_t now, uint8_t rgb[3]); // false: leave the LED to the normal effect
