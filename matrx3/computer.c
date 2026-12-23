#include <string.h>
#include "quantum.h"
#include "computer.h"
#include "screen.h"

/* Messages from the program running on the computer (https://github.com/mnapoli/matrx-screen,
 * its CLAUDE.md describes them too), 32-byte Raw HID reports:
 *
 *   byte 0: 0x4D
 *   byte 1: protocol version, 1
 *   byte 2: type
 *     1, volume: percent (255 = unknown), muted (0 or 1)
 *     2, stats, every second: CPU percent, memory percent, battery percent (255 = none), hour, minute, day, month,
 *        year since 2000
 *     3, Claude limits: 5-hour percent, week percent (255 = unknown), then the minutes until the reset of each one,
 *        2 bytes each, high byte first
 *     4, Discord: voice state (see computer.h), speaking (0 or 1)
 *
 * No answer is sent: Vial uses the same channel and would take it for its own. That is why the
 * messages are caught before Vial's raw_hid_receive(), which always answers (--wrap in rules.mk). */

#define COMPUTER_MAGIC 0x4D
#define COMPUTER_VERSION 1
#define COMPUTER_TIMEOUT_MS 5000

computer_t computer = {.volume = COMPUTER_UNKNOWN, .battery = COMPUTER_UNKNOWN, .claude_session = COMPUTER_UNKNOWN, .claude_week = COMPUTER_UNKNOWN};

static bool     connected;
static uint32_t last_stats;

bool computer_connected(void) {
    if (connected && timer_elapsed32(last_stats) > COMPUTER_TIMEOUT_MS) {
        connected               = false;
        computer.volume         = COMPUTER_UNKNOWN;
        computer.claude_session = COMPUTER_UNKNOWN;
        computer.claude_week    = COMPUTER_UNKNOWN;
        computer.voice          = 0;
    }
    return connected;
}

void __real_raw_hid_receive(uint8_t *data, uint8_t length);

void __wrap_raw_hid_receive(uint8_t *data, uint8_t length) {
    if (length < 11 || data[0] != COMPUTER_MAGIC) {
        __real_raw_hid_receive(data, length);
        return;
    }
    if (data[1] != COMPUTER_VERSION) {
        return;
    }
    switch (data[2]) {
        case 1: {
            bool changed = computer.volume != COMPUTER_UNKNOWN && (computer.volume != data[3] || computer.muted != data[4]);
            computer.volume  = data[3];
            computer.muted   = data[4];
            if (changed) {
                screen_show_volume();
            }
            break;
        }
        case 2:
            computer.cpu     = MIN(data[3], 100);
            computer.memory  = MIN(data[4], 100);
            computer.battery = data[5];
            computer.hour    = MIN(data[6], 23);
            computer.minute  = MIN(data[7], 59);
            computer.day     = data[8];
            computer.month   = data[9];
            computer.year    = data[10];
            computer.ticks++;
            connected  = true;
            last_stats = timer_read32();
            break;
        case 3:
            computer.claude_session       = data[3];
            computer.claude_week          = data[4];
            computer.claude_session_reset = data[5] << 8 | data[6];
            computer.claude_week_reset    = data[7] << 8 | data[8];
            break;
        case 4:
            computer.voice    = MIN(data[3], 4);
            computer.speaking = data[4];
            break;
    }
}
