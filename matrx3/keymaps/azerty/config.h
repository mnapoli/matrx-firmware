#pragma once

/* Its own product ID: macOS stores the keyboard type (ANSI, ISO) per product, see keymap.c. */
#undef PRODUCT_ID
#define PRODUCT_ID 0x0B05

#define VIAL_KEYBOARD_UID {0x64, 0x9D, 0xB4, 0x54, 0x35, 0xF5, 0xD6, 0xC7}

/* Unlock Vial (matrix tester, protected settings): hold Esc + Enter. */
#define VIAL_UNLOCK_COMBO_ROWS { 0, 4 }
#define VIAL_UNLOCK_COMBO_COLS { 0, 6 }

#define DYNAMIC_KEYMAP_LAYER_COUNT 4

/* The yellow of the keycaps, a bit more orange on the LEDs because their green is strong */
#undef RGB_MATRIX_DEFAULT_HUE
#define RGB_MATRIX_DEFAULT_HUE 25

/* The dog, see pet_save_t in pet/pet.h */
#define EECONFIG_USER_DATA_SIZE 32

/* Not in the repository: #define PET_OWNER "First name". The keyboard keeps it, see pet_save_t. */
#if __has_include("owner.h")
#    include "owner.h"
#endif
