QUANTUM_PAINTER_ENABLE = yes
QUANTUM_PAINTER_DRIVERS += st7789_spi
RAW_ENABLE = yes
RGB_MATRIX_CUSTOM_KB = yes # rgb_matrix_kb.inc
SRC += computer.c # and the screen, see post_rules.mk

# computer.c takes the messages of the Mac program before Vial, see there
EXTRALDFLAGS += -Wl,--wrap=raw_hid_receive
