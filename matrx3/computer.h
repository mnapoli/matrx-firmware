#pragma once

#include <stdbool.h>
#include <stdint.h>

#define COMPUTER_UNKNOWN 255

typedef struct {
    uint8_t volume; // percent, COMPUTER_UNKNOWN if the sound output has no volume
    bool    muted;
    uint8_t cpu;     // percent
    uint8_t memory;  // percent
    uint8_t battery; // percent, COMPUTER_UNKNOWN without a battery
    uint8_t hour;
    uint8_t minute;
    uint8_t day, month; // 0 with an old version of the program
    uint8_t year;       // since 2000
    // Claude limits: percent, COMPUTER_UNKNOWN if not known, and minutes until each reset
    uint8_t  claude_session, claude_week;
    uint16_t claude_session_reset, claude_week_reset;
    uint8_t  voice; // Discord: 0 = unknown, 1 = not in a voice channel, 2 = microphone on, 3 = muted, 4 = deafened
    bool     speaking;
    uint8_t ticks; // incremented by each stats message
} computer_t;

extern computer_t computer;

/* Whether the program is running on the computer. */
bool computer_connected(void);
