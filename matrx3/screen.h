#pragma once

#include <stdbool.h>
#include <stdint.h>

void screen_init(void);
void screen_task(void);
void screen_backlight(bool on);

/* A volume key was pressed: +1 / -1 for a step, 0 for mute. Shows the volume for a moment. */
void screen_volume_key(int8_t step);

/* Keys that change the view, see screen.c */
#define VIEW_PREV QK_KB_0
#define VIEW_NEXT QK_KB_1
void screen_change_view(int8_t step);

/* Shows the volume for a moment. */
void screen_show_volume(void);
