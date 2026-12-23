# The screen: the dog when the keymap asks for it, else the views of the computer
ifeq ($(strip $(PET_ENABLE)), yes)
    SRC += pet/pet.c pet/pet_screen.c
else
    SRC += screen.c fonts/manrope13.qff.c fonts/manrope16.qff.c fonts/manrope36.qff.c
endif
