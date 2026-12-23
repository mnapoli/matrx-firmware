#include <stdio.h>
#include <string.h>
#include "pet.h"
#include "sprites.h"
#include "fonts.h"

#define SAVE_VERSION 1
#define MAX_TREATS 9
#define KEYS_PER_TREAT 300
#define SCENE_W 138
#define PANEL_X 146
#define PANEL_R 233
#define DOG_X 72
#define GROUND 127

#define SPLASH_MS 2000
#define VOLUME_MS 1500
#define MENU_DELAY_MS 300 // so that Fn shortcuts do not flash the menu
#define SHOW_MS 20000
#define AWAKE_MS 300000
#define AWAKE_NIGHT_MS 60000

#define C_BACK 0x141110
#define C_YELLOW 0xf5c253
#define C_GREEN 0x4f8f78
#define C_LIVE 0x2f9e5f
#define C_RED 0xd94a3d
#define C_BLUE 0x4668c8
#define C_CREAM 0xf4eadb
#define C_MUTED 0xa79d90
#define C_DIM 0x35302c

pet_input_t pet_in = {.session = PET_NO_VALUE, .week = PET_NO_VALUE, .volume = PET_NO_VALUE};
pet_save_t  pet_save;
uint16_t    pet_pixels[PET_W * PET_H];

typedef enum { SHOW_NONE, SHOW_BIRTHDAY, SHOW_NEW_YEAR, SHOW_RESET, SHOW_GROWN } show_t;

static uint32_t last_key, last_minute, action_start, splash_start, volume_start, menu_start, show_start;
static bool     acting, splashing, volume_on, menu_open, menu_moved, typed, typed_this_minute, refused;
static uint8_t  action, menu;
static voice_t  last_voice;
static int8_t   volume_steps;
static bool     volume_mute;
static show_t   show;
static uint8_t  shown_day, shown_slot = 255, last_session = PET_NO_VALUE;

// --- Drawing

static uint16_t color(uint32_t rgb) {
    uint16_t c = (rgb >> 8 & 0xF800) | (rgb >> 5 & 0x07E0) | (rgb >> 3 & 0x001F);
    return c << 8 | c >> 8;
}

static uint32_t mix(uint32_t a, uint32_t b, uint8_t part, uint8_t whole) {
    uint32_t out = 0;
    for (uint8_t s = 0; s < 24; s += 8) {
        uint32_t x = a >> s & 255, y = b >> s & 255;
        out |= ((x * (whole - part) + y * part) / whole) << s;
    }
    return out;
}

static void rect(int16_t x, int16_t y, int16_t w, int16_t h, uint32_t rgb) {
    int16_t  x2 = x + w > PET_W ? PET_W : x + w, y2 = y + h > PET_H ? PET_H : y + h;
    uint16_t c = color(rgb);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    for (; y < y2; y++) {
        for (int16_t i = x; i < x2; i++) {
            pet_pixels[y * PET_W + i] = c;
        }
    }
}

// Rectangle with rounded corners
static void pill(int16_t x, int16_t y, int16_t w, int16_t h, uint32_t rgb) {
    static const uint8_t inset[] = {3, 1, 1};
    for (uint8_t i = 0; i < 3; i++) {
        rect(x + inset[i], y + i, w - 2 * inset[i], 1, rgb);
        rect(x + inset[i], y + h - 1 - i, w - 2 * inset[i], 1, rgb);
    }
    rect(x, y + 3, w, h - 6, rgb);
}

static void sprite(const sprite_t *s, int16_t x, int16_t y, uint8_t scale, bool flip) {
    uint8_t stride = (s->w + 1) / 2;
    for (uint8_t j = 0; j < s->h; j++) {
        for (uint8_t i = 0; i < s->w; i++) {
            uint8_t byte = s->data[j * stride + i / 2];
            uint8_t c    = i % 2 ? byte & 15 : byte >> 4;
            if (c) {
                rect(x + (flip ? s->w - 1 - i : i) * scale, y + j * scale, scale, scale, palette[c]);
            }
        }
    }
}

// Reads a character of a UTF-8 string (up to 2 bytes)
static uint16_t next_char(const char **str) {
    uint8_t c = *(*str)++;
    if (c >= 0xC0 && **str) {
        return (c & 0x1F) << 6 | (*(*str)++ & 0x3F);
    }
    return c;
}

static const glyph_t *find_glyph(const font_t *font, uint16_t code) {
    for (uint16_t i = 0; i < font->count; i++) {
        if (font->glyphs[i].code == code) {
            return &font->glyphs[i];
        }
    }
    return &font->glyphs[0];
}

static int16_t text_width(const font_t *font, const char *str) {
    int16_t w = 0;
    while (*str) {
        w += find_glyph(font, next_char(&str))->advance;
    }
    return w;
}

static void text(const font_t *font, int16_t x, int16_t y, const char *str, uint32_t rgb, uint32_t back) {
    uint16_t shades[16];
    for (uint8_t i = 0; i < 16; i++) {
        shades[i] = color(mix(back, rgb, i, 15));
    }
    while (*str) {
        const glyph_t *g      = find_glyph(font, next_char(&str));
        const uint8_t *pixels = font->data + g->offset;
        uint8_t        stride = (g->w + 1) / 2;
        for (uint8_t j = 0; j < font->height; j++) {
            for (uint8_t i = 0; i < g->w; i++) {
                uint8_t byte = pixels[j * stride + i / 2], a = i % 2 ? byte & 15 : byte >> 4;
                int16_t px = x + i, py = y + j;
                if (a && px >= 0 && px < PET_W && py >= 0 && py < PET_H) {
                    pet_pixels[py * PET_W + px] = shades[a];
                }
            }
        }
        x += g->advance;
    }
}

static void text_right(const font_t *font, int16_t right, int16_t y, const char *str, uint32_t rgb, uint32_t back) {
    text(font, right - text_width(font, str), y, str, rgb, back);
}

static void text_center(const font_t *font, int16_t center, int16_t y, const char *str, uint32_t rgb, uint32_t back) {
    text(font, center - text_width(font, str) / 2, y, str, rgb, back);
}

// Repeatable random numbers: the same seed gives the same value on each frame
static uint32_t noise(uint32_t seed) {
    seed = (seed ^ 61) ^ (seed >> 16);
    seed *= 9;
    seed ^= seed >> 4;
    seed *= 0x27d4eb2d;
    return seed ^ seed >> 15;
}

// Goes from -size to size and back, in period ms
static int8_t swing(uint32_t now, uint16_t period, int8_t size) {
    int32_t t = now % period * 4 * size / period;
    return t < 2 * size ? t - size : 3 * size - t;
}

// --- Life of the dog

static bool birthday(void) {
    return pet_in.computer && pet_in.month == 5 && pet_in.day == 16;
}

static bool new_year(void) {
    return pet_in.computer && pet_in.month == 1 && pet_in.day == 1;
}

static bool christmas(void) {
    return pet_in.computer && pet_in.month == 12 && (pet_in.day == 24 || pet_in.day == 25);
}

static bool night(void) {
    return pet_in.computer && (pet_in.hour >= 21 || pet_in.hour < 7);
}

static uint8_t stage(void) {
    return pet_save.days < 4 ? 1 : pet_save.days < 15 ? 2 : 3;
}

static bool asleep(uint32_t now) {
    if (acting || show != SHOW_NONE || pet_in.voice >= VOICE_OPEN) {
        return false;
    }
    return now - last_key > (night() ? AWAKE_NIGHT_MS : AWAKE_MS);
}

static void add(uint8_t *value, int8_t amount) {
    int16_t v = *value + amount;
    *value    = v < 0 ? 0 : v > 100 ? 100 : v;
}

static void start_show(show_t which, uint32_t now) {
    show       = which;
    show_start = now;
}

void pet_init(void) {
    if (pet_save.version != SAVE_VERSION || pet_save.food > 100 || pet_save.joy > 100 || pet_save.treats > MAX_TREATS) {
        pet_save = (pet_save_t){.version = SAVE_VERSION, .food = 70, .joy = 70, .treats = 3};
    }
    // Saved before this field existed: it can hold anything
    bool valid = memchr(pet_save.owner, 0, sizeof(pet_save.owner)) != NULL;
    for (const char *c = pet_save.owner; valid && *c; c++) {
        valid = (uint8_t)*c >= ' ' && (uint8_t)*c != 0x7F && (uint8_t)*c != 0xFF;
    }
    if (!valid) {
        memset(pet_save.owner, 0, sizeof(pet_save.owner));
    }
}

void pet_key(uint32_t now) {
    last_key          = now;
    typed             = true;
    typed_this_minute = true;
    if (++pet_save.keys >= KEYS_PER_TREAT) {
        pet_save.keys = 0;
        if (pet_save.treats < MAX_TREATS) {
            pet_save.treats++;
        }
    }
}

static void act(uint32_t now) {
    acting       = true;
    action       = menu;
    action_start = now;
    last_key     = now;
    refused      = action == PET_FEED && pet_save.treats == 0;
    if (refused) {
        return;
    }
    if (action == PET_FEED) {
        pet_save.treats--;
        add(&pet_save.food, 30);
        add(&pet_save.joy, 5);
    } else {
        add(&pet_save.joy, action == PET_PLAY ? 30 : 15);
    }
}

void pet_menu(bool open, uint32_t now) {
    if (open == menu_open) {
        return;
    }
    menu_open = open;
    if (open) {
        menu       = PET_CANCEL; // the Fn shortcuts do nothing to the dog
        menu_moved = false;
        menu_start = now;
    } else if (menu != PET_CANCEL) {
        act(now);
    }
}

void pet_choose(int8_t step) {
    if (menu_open) {
        menu       = (menu + PET_ACTIONS + step) % PET_ACTIONS;
        menu_moved = true;
    }
}

void pet_show_volume(uint32_t now) {
    if (!volume_on) {
        volume_steps = 0;
        volume_mute  = false;
    }
    volume_on    = true;
    volume_start = now;
}

void pet_volume(int8_t step, uint32_t now) {
    pet_show_volume(now);
    volume_mute = step == 0;
    if (volume_steps + step >= -99 && volume_steps + step <= 99) {
        volume_steps += step;
    }
}

static void live(uint32_t now) {
    // The dog only gets hungry while someone types: it never pays for a weekend away
    if (now - last_minute >= 60000) {
        static uint8_t minutes;
        last_minute = now;
        if (typed_this_minute) {
            typed_this_minute = false;
            minutes++;
            if (minutes % 5 == 0) add(&pet_save.food, -1);
            if (minutes % 4 == 0) add(&pet_save.joy, -1);
            if (minutes == 20) minutes = 0;
        }
    }
    if (acting && now - action_start > (action == PET_PLAY ? 4200 : 3000)) {
        acting = false;
    }
    if (volume_on && now - volume_start > VOLUME_MS) {
        volume_on = false;
    }
    if (pet_in.voice != last_voice) {
        // Nothing to say when Discord starts or stops, or when a call begins or ends with the program itself
        splashing    = last_voice != VOICE_UNKNOWN && pet_in.voice != VOICE_UNKNOWN;
        splash_start = now;
        last_voice   = pet_in.voice;
    }
    if (splashing && now - splash_start > SPLASH_MS) {
        splashing = false;
    }
    if (show != SHOW_NONE && now - show_start > (show >= SHOW_RESET ? 6000 : SHOW_MS)) {
        show = SHOW_NONE;
    }
    if (pet_in.session != last_session) {
        if (last_session != PET_NO_VALUE && last_session >= 30 && pet_in.session < 10 && show == SHOW_NONE) {
            start_show(SHOW_RESET, now);
        }
        last_session = pet_in.session;
    }
    if (!pet_in.computer || !typed) {
        return;
    }
    if (pet_save.last_day != pet_in.day || pet_save.last_month != pet_in.month) {
        uint8_t before      = stage();
        pet_save.last_day   = pet_in.day;
        pet_save.last_month = pet_in.month;
        pet_save.days++;
        if (stage() != before) {
            start_show(SHOW_GROWN, now);
        }
    }
    // Special days: at the first key, then every 10 minutes for the birthday, every 30 minutes for the new year
    if (birthday() || new_year()) {
        uint8_t slot = pet_in.hour * 6 + pet_in.minute / 10;
        if (new_year()) slot = pet_in.hour * 2 + pet_in.minute / 30;
        if (slot != shown_slot || shown_day != pet_in.day) {
            shown_slot = slot;
            shown_day  = pet_in.day;
            start_show(birthday() ? SHOW_BIRTHDAY : SHOW_NEW_YEAR, now);
        }
    }
}

// --- The room, on the left

static void draw_hearts(uint32_t t, int16_t x, int16_t y, uint8_t count) {
    for (uint8_t i = 0; i < count; i++) {
        uint32_t age = t + i * 700;
        uint16_t p   = age % 2100;
        int16_t  hx  = x + (int16_t)(noise(i * 31 + age / 2100) % 70) - 35 + swing(age, 900, 3);
        sprite(&HEART, hx, y - p / 32, 1 + i % 2, false);
    }
}

static void draw_room(uint32_t now) {
    bool     dark  = night();
    uint32_t wall  = dark ? 0x2b3f4f : 0x7fb5a4;
    uint32_t floor = dark ? 0x4a3a33 : 0xd9b48a;
    uint32_t sky   = dark ? 0x141d3a : 0xa9dcf5;

    rect(0, 0, SCENE_W, GROUND - 13, wall);
    rect(0, GROUND - 13, SCENE_W, 2, mix(floor, 0, 1, 4));
    rect(0, GROUND - 11, SCENE_W, PET_H - GROUND + 11, floor);
    // Window
    rect(7, 20, 34, 38, dark ? 0x6d5a4c : 0xfbeedb);
    rect(10, 23, 28, 32, sky);
    if (dark) {
        rect(27, 27, 6, 6, 0xf6efcf);
        rect(26, 28, 8, 4, 0xf6efcf);
        rect(26, 27, 4, 4, sky);
        for (uint8_t i = 0; i < 5; i++) {
            if ((now / 600 + i) % 5) {
                rect(12 + noise(i) % 24, 26 + noise(i + 9) % 26, 1, 1, 0xffffff);
            }
        }
    } else {
        rect(29, 26, 6, 8, 0xffd75e);
        rect(28, 27, 8, 6, 0xffd75e);
        int16_t cloud = 11 + now / 1500 % 14;
        rect(cloud, 42, 12, 4, 0xffffff);
        rect(cloud + 3, 40, 6, 2, 0xffffff);
    }
    if (christmas()) {
        for (uint8_t i = 0; i < 9; i++) {
            rect(11 + (noise(i) + swing(now + i * 400, 2400, 2) + 26) % 26, 23 + (now / 90 + noise(i + 40)) % 31, 1, 1, 0xffffff);
        }
    }
    rect(23, 23, 2, 32, dark ? 0x6d5a4c : 0xfbeedb);
    rect(10, 38, 28, 2, dark ? 0x6d5a4c : 0xfbeedb);
}

static void bubble(const sprite_t *what) {
    pill(104, 22, 32, 24, 0xfbeedb);
    rect(108, 48, 5, 4, 0xfbeedb);
    rect(103, 53, 3, 3, 0xfbeedb);
    sprite(what, 120 - what->w / 2, 34 - what->h / 2, 1, false);
}

static void draw_dog(uint32_t now) {
    if (asleep(now)) {
        sprite(&SLEEP, 14, GROUND - 58 + (now / 1400 % 2 ? 1 : 0), 2, false);
        for (uint8_t i = 0; i < 3; i++) {
            uint16_t p = (now + i * 1000) % 3000;
            text(i == 1 ? &TITLE : &SMALL, 30 + p / 160 + i * 3, 66 - p / 70, "z", 0xffffff, night() ? 0x2b3f4f : 0x7fb5a4);
        }
        return;
    }

    static const sprite_t *const bodies[] = {&BODY_1, &BODY_2, &BODY_3};
    static const sprite_t *const tails[]  = {&TAIL_0, &TAIL_1, &TAIL_2, &TAIL_1};

    uint32_t t       = now - action_start;
    bool     typing  = typed && now - last_key < 1200;
    bool     playing = acting && !refused && action == PET_PLAY;
    bool     eating  = acting && !refused && action == PET_FEED;
    bool     stroked = acting && !refused && action == PET_STROKE;
    bool     hungry  = pet_save.food < 20, sad = hungry || pet_save.joy < 20 || (acting && refused);
    bool     call    = pet_in.voice >= VOICE_OPEN;
    bool     happy   = playing || stroked || show != SHOW_NONE;

    const sprite_t *body  = bodies[stage() - 1];
    int16_t         jump  = (playing || show != SHOW_NONE) && now % 700 < 350 ? 6 : 0;
    int16_t         top   = GROUND - body->h * 2 - jump;
    // Microphone open: two barks every 5 seconds
    uint32_t        talk  = now % 5000;
    bool            bark  = pet_in.voice == VOICE_OPEN && !acting && (talk < 300 || (talk >= 500 && talk < 800));
    int16_t         nod   = bark ? -4 : typing ? (now / 180 % 2) * 2 : now / 900 % 2;
    int16_t         hx    = DOG_X - HEAD.w + (playing ? swing(t, 1400, 5) : 0);
    int16_t         hy    = top - 46 + nod + (eating ? 10 : 0);
    int16_t         wag   = happy || typing ? 110 : sad ? 0 : 420;

    sprite(tails[wag ? now / wag % 4 : 2], DOG_X + body->w - 10, GROUND - 40 - jump, 2, false);
    bool ears_up = !sad;
    if (ears_up) {
        sprite(&EAR_UP, hx + 1, hy - 24, 2, false);
        sprite(&EAR_UP, hx + HEAD.w * 2 - 1 - EAR_UP.w * 2, hy - 24, 2, true);
    }
    sprite(body, DOG_X - body->w, top, 2, false);
    sprite(&COLLAR, DOG_X - COLLAR.w, top + 6, 2, false);
    sprite(&HEAD, hx, hy, 2, false);
    if (!ears_up) {
        sprite(&EAR_DOWN, hx - 19, hy - 14, 2, false);
        sprite(&EAR_DOWN, hx + HEAD.w * 2 + 19 - EAR_DOWN.w * 2, hy - 14, 2, true);
    }

    const sprite_t *eyes = &EYES_OPEN;
    if (happy || eating) {
        eyes = &EYES_HAPPY;
    } else if (now % 4300 < 160) {
        eyes = &EYES_CLOSED;
    } else if (sad) {
        eyes = &EYES_SAD;
    }
    sprite(eyes, hx + HEAD.w - eyes->w, hy + 18, 2, false);

    if (pet_in.voice == VOICE_MUTED || pet_in.voice == VOICE_DEAF) {
        sprite(&BONE, hx + HEAD.w - BONE.w, hy + 38, 2, false); // a dog with a bone in its mouth cannot talk
    } else {
        sprite(bark ? &MOUTH_BARK : happy || (eating && now / 200 % 2) ? &MOUTH_HAPPY : &MOUTH_CLOSED, hx + HEAD.w - 14, hy + 38, 2, false);
    }

    if (call && pet_in.voice != VOICE_DEAF) {
        sprite(&HEADSET, hx + HEAD.w - HEADSET.w, hy - 5, 2, false);
        if (pet_in.voice == VOICE_OPEN) {
            sprite(&MIC, hx - 4, hy + 40, 2, false);
        }
    }
    if (bark) {
        sprite(&BARK, hx + HEAD.w * 2 + 4, hy + 34, 2, false);
    }
    if (birthday()) {
        sprite(&PARTY_HAT, hx + HEAD.w - PARTY_HAT.w, hy - 29, 2, false);
    } else if (christmas()) {
        sprite(&SANTA_HAT, hx + HEAD.w - SANTA_HAT.w - 3, hy - 21, 2, false);
    }

    if (eating) {
        sprite(&BOWL, DOG_X - BOWL.w, GROUND - 16, 2, false);
    }
    if (playing) {
        int16_t phase = t % 700, height = phase * (700 - phase) / 2300;
        sprite(&BALL, DOG_X - 12 + swing(t, 1400, 50), GROUND - 20 - height, 2, false);
    }
    if ((stroked && t > 500) || (eating && t > 1500) || (playing && t > 2500) || birthday()) {
        draw_hearts(t, DOG_X, hy + 6, birthday() && !acting ? 2 : 3);
    }
    if (hungry && !acting && !call) {
        bubble(&BOWL);
    }
}

// --- The information, on the right

static void draw_bar(int16_t x, int16_t y, uint8_t percent, uint32_t rgb) {
    int16_t w = PANEL_R - x, lit = (percent > 100 ? 100 : percent) * w / 100;
    if (percent && lit < 6) lit = 6;
    pill(x, y, w, 7, C_DIM);
    if (lit) pill(x, y, lit, 7, rgb);
}

static void draw_limit(int16_t y, const char *name, uint8_t percent, uint16_t minutes) {
    char buffer[24];

    text(&SMALL, PANEL_X, y, name, C_MUTED, C_BACK);
    snprintf(buffer, sizeof(buffer), "%u %%", percent);
    text_right(&SMALL, PANEL_R, y, buffer, C_CREAM, C_BACK);
    draw_bar(PANEL_X, y + 16, percent, percent >= 90 ? C_RED : C_YELLOW);
    if (minutes == 0) {
        return;
    }
    if (minutes >= 2880) {
        snprintf(buffer, sizeof(buffer), "encore %u jours", minutes / 1440);
    } else if (minutes >= 60) {
        snprintf(buffer, sizeof(buffer), "encore %u h %02u", minutes / 60, minutes % 60);
    } else {
        snprintf(buffer, sizeof(buffer), "encore %u min", minutes);
    }
    text(&SMALL, PANEL_X, y + 25, buffer, 0x7d746a, C_BACK);
}

static void draw_menu(void) {
    static const char *const names[] = {"Annuler", "Croquette", "Jouer", "Câlin"};
    char                     treats[8];

    for (uint8_t i = 0; i < PET_ACTIONS; i++) {
        int16_t  y    = 4 + i * 22;
        uint32_t back = i == menu ? C_YELLOW : C_DIM, ink = i == menu ? C_BACK : C_CREAM;
        pill(PANEL_X - 3, y, PANEL_R - PANEL_X + 6, 20, back);
        text(&SMALL, PANEL_X + 4, y + 3, names[i], ink, back);
        if (i == PET_FEED) {
            snprintf(treats, sizeof(treats), "x%u", pet_save.treats);
            text_right(&SMALL, PANEL_R - 3, y + 3, treats, ink, back);
        }
    }
    text(&SMALL, PANEL_X, 96, "Ventre", C_MUTED, C_BACK);
    draw_bar(PANEL_X + 48, 101, pet_save.food, pet_save.food < 20 ? C_RED : C_GREEN);
    text(&SMALL, PANEL_X, 114, "Moral", C_MUTED, C_BACK);
    draw_bar(PANEL_X + 48, 119, pet_save.joy, pet_save.joy < 20 ? C_RED : C_GREEN);
}

static const char *voice_name(void) {
    return pet_in.voice == VOICE_OPEN ? "Micro ouvert" : pet_in.voice == VOICE_MUTED ? "Micro coupé" : pet_in.voice == VOICE_DEAF ? "Casque coupé" : "Hors du salon";
}

static uint32_t voice_color(void) {
    return pet_in.voice == VOICE_OPEN ? C_LIVE : pet_in.voice == VOICE_MUTED ? C_RED : pet_in.voice == VOICE_DEAF ? C_BLUE : 0x5a524b;
}

static void draw_panel(uint32_t now) {
    char buffer[24];

    rect(SCENE_W, 0, PET_W - SCENE_W, PET_H, C_BACK);
    if (menu_open && (menu_moved || now - menu_start > MENU_DELAY_MS)) {
        draw_menu();
        return;
    }
    if (pet_in.computer) {
        snprintf(buffer, sizeof(buffer), "%02u:%02u", pet_in.hour, pet_in.minute);
        text_right(&SMALL, PANEL_R, 6, buffer, C_CREAM, C_BACK);
    }
    bool claude = pet_in.session != PET_NO_VALUE || pet_in.week != PET_NO_VALUE;
    text(&SMALL, PANEL_X, 6, pet_in.caps ? "MAJ" : claude ? "Claude" : "Ouaf", C_YELLOW, C_BACK);

    if (claude) {
        draw_limit(26, "5 heures", pet_in.session == PET_NO_VALUE ? 0 : pet_in.session, pet_in.session_reset);
        draw_limit(68, "Semaine", pet_in.week == PET_NO_VALUE ? 0 : pet_in.week, pet_in.week_reset);
    } else {
        text(&SMALL, PANEL_X, 30, "Ventre", C_MUTED, C_BACK);
        draw_bar(PANEL_X, 46, pet_save.food, pet_save.food < 20 ? C_RED : C_YELLOW);
        text(&SMALL, PANEL_X, 60, "Moral", C_MUTED, C_BACK);
        draw_bar(PANEL_X, 76, pet_save.joy, pet_save.joy < 20 ? C_RED : C_YELLOW);
        snprintf(buffer, sizeof(buffer), "Croquettes  %u", pet_save.treats);
        text(&SMALL, PANEL_X, 90, buffer, C_CREAM, C_BACK);
    }

    if (pet_in.voice >= VOICE_OPEN) {
        pill(PANEL_X - 3, 111, PANEL_R - PANEL_X + 6, 20, voice_color());
        text_center(&SMALL, (PANEL_X + PANEL_R) / 2, 114, voice_name(), 0xffffff, voice_color());
    }
}

// --- Whole screen

static void draw_splash(void) {
    uint32_t back = voice_color();
    rect(0, 0, PET_W, PET_H, back);
    const sprite_t *icon = pet_in.voice == VOICE_DEAF || pet_in.voice == VOICE_OFF ? &HEADSET_ICON : &MIC_ICON;
    sprite(icon, PET_W / 2 - icon->w * 2, 12, 4, false);
    if (pet_in.voice == VOICE_MUTED || pet_in.voice == VOICE_DEAF) {
        for (int16_t i = 0; i < 74; i++) { // crossed out
            rect(PET_W / 2 - 39 + i, 11 + i, 5, 4, back);
            rect(PET_W / 2 - 35 + i, 10 + i, 5, 4, 0xffffff);
        }
    }
    text_center(&BIG, PET_W / 2, 94, voice_name(), 0xffffff, back);
}

static void draw_volume(void) {
    char     buffer[16];
    bool     known = pet_in.computer && pet_in.volume != PET_NO_VALUE, muted = known ? pet_in.volume_muted : volume_mute;
    uint32_t back = muted ? 0x3a3431 : C_BACK, ink = muted ? 0x8a8078 : C_YELLOW;

    rect(0, 0, PET_W, PET_H, back);
    sprite(&SPEAKER_ICON, 22, 16, 4, false);
    if (muted) {
        strcpy(buffer, "Coupé");
        for (uint8_t i = 0; i < 24; i++) { // a cross instead of the waves
            rect(74 + i, 34 + i, 5, 4, C_RED);
            rect(97 - i, 34 + i, 5, 4, C_RED);
        }
    } else {
        if (known) {
            snprintf(buffer, sizeof(buffer), "%u %%", pet_in.volume);
        } else {
            snprintf(buffer, sizeof(buffer), volume_steps > 0 ? "+%d" : "%d", volume_steps);
        }
        // The waves of the sound, one to three
        uint8_t waves = !known ? 2 : pet_in.volume == 0 ? 0 : 1 + pet_in.volume / 34;
        for (uint8_t i = 0; i < 3; i++) {
            uint8_t h = 16 + i * 16;
            pill(76 + i * 12, 46 - h / 2, 6, h, i < waves ? 0xffffff : C_DIM);
        }
    }
    text_right(&BIG, 222, 27, buffer, 0xffffff, back);

    pill(18, 94, 204, 20, C_DIM);
    if (known) {
        uint8_t lit = (pet_in.volume > 100 ? 100 : pet_in.volume) * 204 / 100;
        if (lit) pill(18, 94, lit < 8 ? 8 : lit, 20, ink);
    } else if (!muted && volume_steps) {
        // The level is unknown: the steps, from the middle
        int16_t w = (volume_steps < 0 ? -volume_steps : volume_steps) * 5;
        if (w > 102) w = 102;
        if (w < 8) w = 8;
        pill(volume_steps > 0 ? 120 : 120 - w, 94, w, 20, ink);
    }
}

static const uint32_t party[] = {0xf5c253, 0xe0564a, 0x5fc49c, 0x8ec7ff, 0xff8fb0, 0xffffff};

static void draw_confetti(uint32_t t) {
    for (uint8_t i = 0; i < 40; i++) {
        uint16_t speed = 30 + noise(i) % 40;
        rect(noise(i + 100) % PET_W + swing(t + i * 90, 1200, 5), (t * speed / 1000 + noise(i + 200)) % (PET_H + 10) - 5, 3, 1 + (t / 150 + i) % 4, party[i % 6]);
    }
}

// Each firework goes up for 700 ms then opens for 1100 ms
static void draw_fireworks(uint32_t t) {
    static const int8_t dirs[16][2] = {{64, 0}, {59, 24}, {45, 45}, {24, 59}, {0, 64}, {-24, 59}, {-45, 45}, {-59, 24}, {-64, 0}, {-59, -24}, {-45, -45}, {-24, -59}, {0, -64}, {24, -59}, {45, -45}, {59, -24}};

    for (uint8_t i = 0; i < 4; i++) {
        uint32_t age = t + i * 450, turn = age / 1800, p = age % 1800, seed = turn * 7 + i * 131;
        int16_t  x = 25 + noise(seed) % 190, y = 18 + noise(seed + 1) % 45;
        uint32_t c = party[noise(seed + 2) % 6];
        if (p < 700) {
            int16_t up = PET_H - (int32_t)(PET_H - y) * p / 700;
            rect(x, up, 2, 5, 0xffe9b0);
            continue;
        }
        p -= 700;
        int16_t  size = 8 + 34 * p / (p + 350);
        uint32_t fade = mix(c, 0x0b1026, p > 500 ? (p - 500) / 40 : 0, 15);
        for (uint8_t d = 0; d < 16; d++) {
            int16_t fall = p * p / 110000;
            rect(x + dirs[d][0] * size / 64, y + dirs[d][1] * size / 64 + fall, 4, 4, fade);
            rect(x + dirs[d][0] * size / 80, y + dirs[d][1] * size / 80 + fall, 3, 3, fade);
            rect(x + dirs[d][0] * size / 110, y + dirs[d][1] * size / 110 + fall, 2, 2, mix(fade, 0xffffff, 1, 3));
        }
    }
}

// A line that crosses the screen from right to left
static void scroll(const char *str, uint32_t t, uint32_t back) {
    int16_t w = text_width(&BIG, str), x = PET_W - (int32_t)(t * 75 / 1000) % (w + PET_W);
    text(&BIG, x, 92, str, 0xffffff, back);
}

static void draw_show(uint32_t now) {
    char                     wish[48];
    const char *const        wishes[] = {wish, "Ouaf ouaf ! Ça veut dire : je t'aime"};
    uint32_t                 t = now - show_start;
    char                     buffer[32];

    if (show == SHOW_BIRTHDAY) {
        snprintf(wish, sizeof(wish), "Joyeux anniversaire%s%s !", *pet_save.owner ? " " : "", pet_save.owner);
        uint32_t back = 0x8a2f55;
        rect(0, 0, PET_W, PET_H, back);
        draw_confetti(t);
        for (uint8_t i = 0; i < 7; i++) {
            uint16_t p = (t / 14 + noise(i + 50)) % 120;
            sprite(&HEART, 8 + i * 33 + swing(t + i * 300, 1600, 4), 88 - p, 2 + i % 2, false);
        }
        // Each wish crosses the screen once
        int16_t first = (text_width(&BIG, wishes[0]) + PET_W) * 1000 / 75;
        rect(0, 90, PET_W, 38, back);
        scroll(wishes[t < first ? 0 : 1], t < first ? t : t - first, back);
    } else if (show == SHOW_NEW_YEAR) {
        rect(0, 0, PET_W, PET_H, 0x0b1026);
        draw_fireworks(t);
        if (t / 1800 % 2) {
            snprintf(buffer, sizeof(buffer), "%u !", pet_in.year);
        } else {
            strcpy(buffer, "Bonne année");
        }
        rect(0, 100, PET_W, 35, 0x0b1026);
        text_center(&BIG, PET_W / 2, 98, buffer, (t / 500) % 2 ? 0xffffff : C_YELLOW, 0x0b1026);
    } else {
        // Over the room: only confetti and a line of text
        draw_confetti(t);
        rect(0, 0, PET_W, 24, C_YELLOW);
        text_center(&TITLE, PET_W / 2, 1, show == SHOW_RESET ? "Claude est rechargé !" : "Ton chien a grandi !", C_BACK, C_YELLOW);
    }
}

void pet_draw(uint32_t now) {
    live(now);
    if (splashing) {
        draw_splash();
        return;
    }
    if (volume_on) {
        draw_volume();
        return;
    }
    if (show == SHOW_BIRTHDAY || show == SHOW_NEW_YEAR) {
        draw_show(now);
        return;
    }
    draw_room(now);
    draw_dog(now);
    draw_panel(now);
    if (acting && refused) {
        rect(0, 0, PET_W, 24, C_YELLOW);
        text_center(&SMALL, PET_W / 2, 4, "Plus de croquettes : tape un peu !", C_BACK, C_YELLOW);
    }
    if (show != SHOW_NONE) {
        draw_show(now);
    }
}

bool pet_led(uint8_t led, uint32_t now, uint8_t rgb[3]) {
    uint32_t c;
    uint8_t  level = 255;

    if (show != SHOW_NONE) {
        uint32_t seed = now / 260 + led * 5;
        c             = party[noise(seed) % 5];
        level         = 90 + noise(seed + 77) % 165;
    } else if (pet_in.voice == VOICE_OPEN) {
        c     = 0x00ff30;
        level = pet_in.speaking ? 255 : 130;
    } else if (pet_in.voice == VOICE_MUTED) {
        c     = 0xff0000;
        level = 200;
    } else if (pet_in.voice == VOICE_DEAF) {
        c     = 0x0030ff;
        level = 200;
    } else {
        return false;
    }
    for (uint8_t i = 0; i < 3; i++) {
        rgb[i] = (c >> (16 - 8 * i) & 255) * level / 255;
    }
    return true;
}
