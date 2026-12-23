/* Slow pulse that never goes dark. QMK's breathing goes down to 0 and moves 2 or 3 brightness levels at a time. */
RGB_MATRIX_EFFECT(PULSE)

#ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

#    include <math.h>

#    define PULSE_PERIOD_MS 8000
#    define PULSE_LOW 0.35f // lowest point, as perceived brightness: 12 % of the light

static bool PULSE(effect_params_t *params) {
    RGB_MATRIX_USE_LIMITS(led_min, led_max);

    // Quarters of a brightness level: each LED alternates between two levels over 4 frames, out of step with its neighbours
    static const uint8_t dither[4] = {0, 2, 1, 3};
    static uint8_t       frame     = 0;
    static uint16_t      red, green, blue;

    if (params->iter == 0) {
        float wave  = (1 - cosf(2 * (float)M_PI * (g_rgb_timer % PULSE_PERIOD_MS) / PULSE_PERIOD_MS)) / 2;
        float level = PULSE_LOW + (1 - PULSE_LOW) * wave;
        float scale = level * level * rgb_matrix_config.hsv.v * 4 / 255;
        rgb_t color = hsv_to_rgb((hsv_t){rgb_matrix_config.hsv.h, rgb_matrix_config.hsv.s, 255});

        red   = color.r * scale;
        green = color.g * scale;
        blue  = color.b * scale;
        frame++;
    }
    for (uint8_t i = led_min; i < led_max; i++) {
        RGB_MATRIX_TEST_LED_FLAGS();
        uint8_t d = dither[(frame + i) % 4];
        rgb_matrix_set_color(i, (red + d) / 4, (green + d) / 4, (blue + d) / 4);
    }
    return rgb_matrix_check_finished_leds(led_max);
}

#endif
