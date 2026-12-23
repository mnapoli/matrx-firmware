/* Runs the dog on the computer: sim <scene> <frames> <ms between frames> writes raw RGB565 frames, see sim.py */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../matrx3/pet/pet.h"

static uint32_t now = 1000;

// What the hand does: Fn, a few steps of the knob, and Fn released or not
static void choose(int steps, bool release) {
    pet_menu(true, now);
    while (steps--) pet_choose(1);
    if (release) pet_menu(false, now);
}

#define is(name) (strstr(scene, name) != NULL)

int main(int argc, char **argv) {
    const char *scene = argv[1];
    int         frames = atoi(argv[2]), step = atoi(argv[3]), key_every = 0;

    pet_save.days = is("adult") ? 40 : is("young") ? 8 : 1;
    pet_save.version = 1; pet_save.food = is("hungry") ? 10 : 70; pet_save.joy = 60; pet_save.treats = is("notreat") ? 0 : 5;
    pet_save.last_day = 23; pet_save.last_month = 1;
    pet_init();
    pet_in.computer = !is("alone");
    pet_in.year = 2027; pet_in.month = 1; pet_in.day = 23; pet_in.hour = is("night") ? 23 : 14; pet_in.minute = 32;
    if (is("claude")) { pet_in.session = is("full") ? 94 : 37; pet_in.session_reset = 134; pet_in.week = 60; pet_in.week_reset = 5200; }
    if (is("named")) strcpy(pet_save.owner, "Zoé");
    if (is("birthday")) { pet_in.month = 5; pet_in.day = 16; }
    if (is("newyear")) { pet_in.month = 1; pet_in.day = 1; }
    if (is("christmas")) { pet_in.month = 12; pet_in.day = 25; }
    pet_in.voice = VOICE_OFF;
    pet_draw(now);
    voice_t voice = is("open") ? VOICE_OPEN : is("mute") ? VOICE_MUTED : is("deaf") ? VOICE_DEAF : VOICE_OFF;
    pet_in.voice = voice;
    pet_in.speaking = is("open");
    pet_draw(now);
    if (is("sleep")) now += 400000;
    else if (!is("splash")) now += 2500;
    if (!is("sleep")) pet_key(now);
    if (is("typing")) key_every = 1;
    if (is("menu")) { choose(is("menu1") ? 1 : is("menu2") ? 2 : is("menu3") ? 3 : 0, false); pet_draw(now); now += 400; }
    if (is("cancel")) choose(PET_ACTIONS, true);
    if (is("volume")) { pet_in.volume = is("full") ? 100 : is("low") ? 6 : 45; pet_in.volume_muted = is("quiet"); if (is("alone")) for (int i = 0; i < 6; i++) pet_volume(is("down") ? -1 : 1, now); pet_show_volume(now); }
    if (is("play")) choose(PET_PLAY, true);
    if (is("stroke")) choose(PET_STROKE, true);
    if (is("eat") || is("notreat")) choose(PET_FEED, true);
    if (is("reset")) { pet_in.session = 80; pet_draw(now); pet_in.session = 0; }
    if (is("idle")) { pet_draw(now); now += 3000; }
    if (is("late")) { pet_draw(now); now += 8000; }
    for (int i = 0; i < frames; i++) {
        if (key_every) pet_key(now);
        pet_draw(now);
        fwrite(pet_pixels, 2, PET_W * PET_H, stdout);
        now += step;
    }
}
