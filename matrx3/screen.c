#include <string.h>
#include "quantum.h"
#include "qp.h"
#include "computer.h"
#include "screen.h"
#include "fonts/manrope13.qff.h"
#include "fonts/manrope16.qff.h"
#include "fonts/manrope36.qff.h"

/* Same look as the screen of the 3D model of the website.
 *
 * - CPU, memory, clock and battery views, with the data sent by the program of the computer (https://github.com/mnapoli/matrx-screen):
 *   VIEW_PREV and VIEW_NEXT go from one to the other (Fn + knob), and the choice is remembered;
 * - idle view, the name of the keyboard, when that program is not running;
 * - volume view, for a moment when the volume changes. Without that program the keyboard does not
 *   know the volume, so it only counts the steps since the view appeared. */

#define LEFT 13
#define RIGHT 227
#define BODY_TOP 31
#define LABEL_Y 36
#define BIG_Y 53
#define BARS_Y 110
#define BARS_H 10
#define GAUGE_BARS 28
#define VOLUME_VIEW_MS 1500
#define CPU_BARS 18
#define CPU_LEFT 122
#define CPU_BOTTOM 99
#define CPU_H 56

// Hue, saturation, value
#define BACKGROUND 0, 0, 16
#define ACCENT 5, 168, 232 // #e8604f
#define LABEL 24, 32, 213  // #d5c9ba
#define MUTED 27, 25, 192  // #c0b9ad
#define DIM 19, 48, 48     // #302b27

// The first ones are the views to choose from
typedef enum { VIEW_CPU, VIEW_MEMORY, VIEW_CLOCK, VIEW_BATTERY, VIEW_CHOICES, VIEW_IDLE, VIEW_VOLUME, VIEW_NONE } view_t;

static const char *const view_labels[] = {
    [VIEW_CPU]     = "CPU",
    [VIEW_MEMORY]  = "RAM",
    [VIEW_CLOCK]   = "HEURE",
    [VIEW_BATTERY] = "BATTERIE",
    [VIEW_IDLE]    = "",
    [VIEW_VOLUME]  = "VOLUME",
};

static painter_device_t      lcd;
static painter_font_handle_t font_small, font_title, font_big;
static bool                  ready;

static view_t   choice; // of the user, among the first views
static bool     volume_active;
static uint32_t volume_time;
static int8_t   volume_steps;
static bool     volume_mute;

static uint8_t cpu_history[CPU_BARS];
static uint8_t cpu_ticks;

// Fills a rectangle in the accent colour or in the dim one
static void bar(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, bool lit) {
    if (lit) {
        qp_rect(lcd, x1, y1, x2, y2, ACCENT, true);
    } else {
        qp_rect(lcd, x1, y1, x2, y2, DIM, true);
    }
}

static void erase(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2) {
    if (x1 <= x2) {
        qp_rect(lcd, x1, y1, x2, y2, BACKGROUND, true);
    }
}

// The letters blend towards the background: same hue, so that their edges are not tinted.
static uint16_t text(uint16_t x, uint16_t y, painter_font_handle_t font, const char *str, uint8_t h, uint8_t s, uint8_t v) {
    return qp_drawtext_recolor(lcd, x, y, font, str, h, s, v, h, 0, 16);
}

// The text is drawn over the previous one, then only what remains of it is erased: no flicker.
static void draw_big(const char *str, uint16_t right) {
    uint16_t end = LEFT - 1 + text(LEFT - 1, BIG_Y, font_big, str, ACCENT);
    erase(end, BIG_Y, right, BIG_Y + font_big->line_height - 1);
}

static void draw_header(const char *right) {
    uint16_t start = RIGHT - qp_textwidth(font_small, right);
    erase(100, 5, start - 1, 28);
    text(start, 7, font_small, right, MUTED);
}

static void draw_gauge(uint8_t percent) {
    uint8_t lit = (MIN(percent, 100) * GAUGE_BARS + 50) / 100;

    for (uint8_t i = 0; i < GAUGE_BARS; i++) {
        uint16_t x = LEFT + i * 77 / 10;
        bar(x, BARS_Y, x + 4, BARS_Y + BARS_H, i < lit);
    }
}

static void draw_percent(uint8_t percent) {
    char buffer[8];

    snprintf(buffer, sizeof(buffer), "%u%%", percent);
    draw_big(buffer, 239);
    draw_gauge(percent);
}

// One line at the bottom: a text on the left, another one on the right
static void draw_bottom(const char *left, const char *right) {
    uint16_t end   = LEFT + text(LEFT, BARS_Y, font_small, left, LABEL);
    uint16_t start = RIGHT - qp_textwidth(font_small, right);
    text(start, BARS_Y, font_small, right, LABEL);
    erase(end, BARS_Y, start - 1, BARS_Y + font_small->line_height - 1);
}

static void draw_cpu(void) {
    char buffer[16], battery[16] = "";

    snprintf(buffer, sizeof(buffer), "%u%%", computer.cpu);
    draw_big(buffer, CPU_LEFT - 1);

    for (uint8_t i = 0; i < CPU_BARS; i++) {
        uint16_t x      = CPU_LEFT + i * 6;
        uint8_t  height = 2 + cpu_history[i] * (CPU_H - 2) / 100;
        erase(x, CPU_BOTTOM - CPU_H, x + 3, CPU_BOTTOM - height);
        bar(x, CPU_BOTTOM - height + 1, x + 3, CPU_BOTTOM, true);
    }

    snprintf(buffer, sizeof(buffer), "RAM %u%%", computer.memory);
    if (computer.battery != COMPUTER_UNKNOWN) {
        snprintf(battery, sizeof(battery), "Batterie %u%%", computer.battery);
    }
    draw_bottom(buffer, battery);
}

static void draw_clock(void) {
    char buffer[16], battery[16] = "";

    snprintf(buffer, sizeof(buffer), "%02u:%02u", computer.hour, computer.minute);
    draw_big(buffer, 239);

    snprintf(buffer, sizeof(buffer), "CPU %u%%", computer.cpu);
    if (computer.battery != COMPUTER_UNKNOWN) {
        snprintf(battery, sizeof(battery), "Batterie %u%%", computer.battery);
    }
    draw_bottom(buffer, battery);
}

static void draw_battery(void) {
    if (computer.battery == COMPUTER_UNKNOWN) {
        draw_big("Aucune", 239);
        draw_gauge(0);
    } else {
        draw_percent(computer.battery);
    }
}

static void draw_volume(void) {
    char buffer[8];

    if (computer_connected() && computer.volume != COMPUTER_UNKNOWN) {
        if (computer.muted) {
            draw_big("Muet", 239);
            draw_gauge(0);
        } else {
            draw_percent(computer.volume);
        }
        return;
    }

    if (volume_mute) {
        strcpy(buffer, "Mute");
    } else {
        snprintf(buffer, sizeof(buffer), volume_steps > 0 ? "+%d" : "%d", volume_steps);
    }
    draw_big(buffer, 239);

    // One bar per step, from the middle to the right (up) or to the left (down)
    int8_t steps = volume_mute ? 0 : volume_steps;
    for (int8_t i = 0; i < GAUGE_BARS; i++) {
        int8_t   from_middle = i - GAUGE_BARS / 2;
        uint16_t x           = LEFT + i * 77 / 10;
        bar(x, BARS_Y, x + 4, BARS_Y + BARS_H, from_middle >= 0 ? from_middle < steps : from_middle >= steps);
    }
}

void screen_backlight(bool on) {
    gpio_set_pin_output(LCD_BL_PIN);
    gpio_write_pin(LCD_BL_PIN, on);
}

void screen_init(void) {
    lcd        = qp_st7789_make_spi_device(135, 240, LCD_CS_PIN, LCD_DC_PIN, LCD_RST_PIN, 4, 3);
    font_small = qp_load_font_mem(font_manrope13);
    font_title = qp_load_font_mem(font_manrope16);
    font_big   = qp_load_font_mem(font_manrope36);

    ready = qp_init(lcd, QP_ROTATION_90);
    if (!ready) {
        return;
    }
    // The 135x240 glass sits in the middle of the controller's 240x320 memory
    qp_set_viewport_offsets(lcd, 40, 53);

    choice = eeconfig_read_kb() % VIEW_CHOICES;

    erase(0, 0, 239, 134);
    text(LEFT, 4, font_title, "matrx", ACCENT);
    qp_rect(lcd, 12, 30, RIGHT, 30, DIM, true);
    screen_task();
    screen_backlight(true); // last, so that the random content of the memory never shows
}

void screen_show_volume(void) {
    if (!volume_active) {
        volume_steps = 0;
        volume_mute  = false;
    }
    volume_active = true;
    volume_time   = timer_read32();
}

void screen_volume_key(int8_t step) {
    screen_show_volume();
    volume_mute = step == 0;
    if (volume_steps + step >= -99 && volume_steps + step <= 99) {
        volume_steps += step;
    }
}

void screen_change_view(int8_t step) {
    if (!computer_connected()) {
        return;
    }
    choice        = (choice + VIEW_CHOICES + step) % VIEW_CHOICES;
    volume_active = false;
    eeconfig_update_kb(choice);
}

void screen_task(void) {
    static view_t view = VIEW_NONE;
    static char   header[20];
    static struct {
        uint8_t ticks, volume;
        int8_t  steps;
        bool    muted, mute;
    } drawn;

    if (!ready) {
        return;
    }
    if (volume_active && timer_elapsed32(volume_time) > VOLUME_VIEW_MS) {
        volume_active = false;
    }

    uint8_t layer     = get_highest_layer(layer_state | default_layer_state);
    bool    connected = computer_connected();

    if (connected && cpu_ticks != computer.ticks) {
        cpu_ticks = computer.ticks;
        memmove(cpu_history, cpu_history + 1, CPU_BARS - 1);
        cpu_history[CPU_BARS - 1] = computer.cpu;
    }

    view_t new_view = volume_active ? VIEW_VOLUME : connected ? choice : VIEW_IDLE;

    // The layer (unless it is the first one), Caps Lock or Caps Word, the time
    char new_header[20] = "";
    if (layer == 1) {
        strcat(new_header, "Fn  ");
    } else if (layer > 1) {
        snprintf(new_header, sizeof(new_header), "L%u  ", layer + 1);
    }
    if (host_keyboard_led_state().caps_lock || is_caps_word_on()) {
        strcat(new_header, "MAJ  ");
    }
    if (connected && new_view != VIEW_CLOCK) {
        snprintf(new_header + strlen(new_header), 8, "%02u:%02u", computer.hour, computer.minute);
    }
    if (strcmp(header, new_header) != 0) {
        strcpy(header, new_header);
        draw_header(header);
    }

    bool changed = view != new_view;
    if (changed) {
        view = new_view;
        erase(0, BODY_TOP, 239, 134);
        text(LEFT, LABEL_Y, font_small, view_labels[view], LABEL);
    }

    switch (view) {
        case VIEW_CPU:
        case VIEW_MEMORY:
        case VIEW_CLOCK:
        case VIEW_BATTERY:
            if (changed || drawn.ticks != computer.ticks) {
                drawn.ticks = computer.ticks;
                if (view == VIEW_CPU) {
                    draw_cpu();
                } else if (view == VIEW_MEMORY) {
                    draw_percent(computer.memory);
                } else if (view == VIEW_CLOCK) {
                    draw_clock();
                } else {
                    draw_battery();
                }
            }
            break;
        case VIEW_IDLE:
            if (changed) {
                draw_big("matrx v3", 239);
            }
            break;
        case VIEW_VOLUME:
            if (changed || drawn.volume != computer.volume || drawn.muted != computer.muted || drawn.steps != volume_steps || drawn.mute != volume_mute) {
                drawn.volume = computer.volume;
                drawn.muted  = computer.muted;
                drawn.steps  = volume_steps;
                drawn.mute   = volume_mute;
                draw_volume();
            }
            break;
        default:
            break;
    }
}
