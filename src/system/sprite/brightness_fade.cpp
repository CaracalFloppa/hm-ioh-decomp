/* brightness_fade.cpp: the master-brightness fades of the two screens (FADE_SCREEN_MAIN, _SUB): a
 * fade to or from black or white, stepped once a frame by brightness_fade_update, or a plain wait
 * (the other modes). */
#include "system/sprite/brightness_fade.hpp"

#include <nitro/gx/gx.h>

// --------------------
// CONSTANTS
// --------------------

#define BRIGHTNESS_FADE_COUNT 2

// --------------------
// DATA
// --------------------

static short fade_unk_0216a3ce[3]; /* read by no function */
/* the screen brightness_fade_update is stepping (brightness_fade_step's) */
static short fade_current_screen;
static short fade_frame_count[BRIGHTNESS_FADE_COUNT];
static short fade_step_amount[BRIGHTNESS_FADE_COUNT]; /* brightness change per step */
static short fade_mode[BRIGHTNESS_FADE_COUNT];        /* brightness_fade_start's mode */
static short fade_active
    [BRIGHTNESS_FADE_COUNT]; /* nonzero while a fade or wait runs (a wait counts it up) */
static short fade_step_frames[BRIGHTNESS_FADE_COUNT];      /* frames skipped between steps */
static signed char fade_brightness[BRIGHTNESS_FADE_COUNT]; /* -16 black .. 0 .. 16 white */
static signed char fade_running[BRIGHTNESS_FADE_COUNT];    /* set while a brightness fade runs */

// --------------------
// FUNCTIONS
// --------------------

void brightness_fade_state_reset(void)
{
    fade_active[0] = 0;
    fade_active[1] = 0;
    fade_frame_count[0] = 0;
    fade_frame_count[1] = 0;
    fade_mode[0] = 0;
    fade_mode[1] = 0;
    fade_current_screen = 0;
    fade_brightness[0] = 0;
    fade_brightness[1] = 0;
    fade_running[0] = 0;
    fade_running[1] = 0;
}

/* Start fade `mode` on `screen` unless one runs. With a speed below 0 the brightness changes by one
 * step every -speed + 1 frames, otherwise by speed + 1 steps in each frame. The modes that change
 * no brightness wait. */
void brightness_fade_start(BrightnessFadeMode mode, int speed, int screen)
{
    if (fade_active[screen] != 0)
        return;

    fade_mode[screen] = mode;
    fade_active[screen] = 1;
    fade_frame_count[screen] = 0;

    switch (fade_mode[screen]) {
    case BRIGHTNESS_FADE_WAIT:
        break;
    case BRIGHTNESS_FADE_FROM_BLACK:
        fade_brightness[screen] = MASTER_BRIGHTNESS_BLACK;
        fade_running[screen] = 1;
        break;
    case BRIGHTNESS_FADE_TO_BLACK:
        fade_brightness[screen] = 0;
        fade_running[screen] = 1;
        break;
    case BRIGHTNESS_FADE_FROM_WHITE:
        fade_brightness[screen] = MASTER_BRIGHTNESS_WHITE;
        fade_running[screen] = 1;
        break;
    case BRIGHTNESS_FADE_TO_WHITE:
        fade_brightness[screen] = 0;
        fade_running[screen] = 1;
        break;
    case BRIGHTNESS_FADE_FROM_UNUSED_3:
    case BRIGHTNESS_FADE_FROM_UNUSED_4:
    case BRIGHTNESS_FADE_FROM_UNUSED_5:
    case BRIGHTNESS_FADE_TO_UNUSED_8:
    case BRIGHTNESS_FADE_TO_UNUSED_9:
    case BRIGHTNESS_FADE_TO_UNUSED_10:
        break;
    }

    if (screen != 0)
        GX_SetMasterBrightness(fade_brightness[screen]);
    else
        GXS_SetMasterBrightness(fade_brightness[screen]);

    if (speed < 0) {
        fade_step_frames[screen] = -speed;
        fade_step_amount[screen] = 1;
    } else if (speed == 0) {
        fade_step_frames[screen] = 0;
        fade_step_amount[screen] = 1;
    } else if (speed > 0) {
        fade_step_frames[screen] = 0;
        fade_step_amount[screen] = speed + 1;
    }
}

/* Once a frame: step both screens' fades. */
void brightness_fade_update(void)
{
    for (fade_current_screen = FADE_SCREEN_MAIN; fade_current_screen >= FADE_SCREEN_SUB;
         fade_current_screen--) {
        int i = fade_current_screen;
        int mode;

        if (fade_active[i] != 0) {
            mode = fade_mode[i];
            if (mode == BRIGHTNESS_FADE_FROM_BLACK) {
                brightness_fade_step(FADE_STEP_FROM_BLACK);
            } else if (mode == BRIGHTNESS_FADE_TO_BLACK) {
                brightness_fade_step(FADE_STEP_TO_BLACK);
            } else if (mode == BRIGHTNESS_FADE_FROM_WHITE) {
                brightness_fade_step(FADE_STEP_FROM_WHITE);
            } else if (mode == BRIGHTNESS_FADE_TO_WHITE) {
                brightness_fade_step(FADE_STEP_TO_WHITE);
            } else {
                /* A wait only counts fade_active up; it reaches 0 again only by wrapping after
                 * 65535 steps, so brightness_fade_active stays true until brightness_fade_stop. */
                if (++fade_frame_count[i] > fade_step_frames[i]) {
                    fade_frame_count[i] = 0;
                    fade_active[i]++;
                }
            }
        }
    }
}

/* Whether `screen` runs a fade (or a wait). */
bool brightness_fade_active(int screen)
{
    return fade_active[screen] != 0;
}

void brightness_fade_stop(FadeScreen screen)
{
    if (screen != FADE_SCREEN_SUB)
        GX_SetMasterBrightness(0);
    else
        GXS_SetMasterBrightness(0);
    fade_active[screen] = 0;
}

/* One step of the current screen's fade toward its end (a FadeStepDirection). It then waits here
 * for the V-blank and writes the brightness, so the frame's update stops until then. */
void brightness_fade_step(FadeStepDirection direction)
{
    int screen = fade_current_screen;

    if (++fade_frame_count[screen] > fade_step_frames[screen]) {
        fade_frame_count[screen] = 0;

        switch (direction) {
        case FADE_STEP_FROM_BLACK:
            fade_brightness[screen] += fade_step_amount[screen];
            if (fade_brightness[screen] < 0)
                break;
            fade_brightness[screen] = 0;
            fade_active[screen] = 0;
            fade_running[screen] = 0;
            break;
        case FADE_STEP_TO_BLACK:
            fade_brightness[screen] -= fade_step_amount[screen];
            if (fade_brightness[screen] > MASTER_BRIGHTNESS_BLACK)
                break;
            fade_brightness[screen] = MASTER_BRIGHTNESS_BLACK;
            fade_active[screen] = 0;
            fade_running[screen] = 0;
            break;
        case FADE_STEP_FROM_WHITE:
            fade_brightness[screen] -= fade_step_amount[screen];
            if (fade_brightness[screen] > 0)
                break;
            fade_brightness[screen] = 0;
            fade_active[screen] = 0;
            fade_running[screen] = 0;
            break;
        case FADE_STEP_TO_WHITE:
            fade_brightness[screen] += fade_step_amount[screen];
            if (fade_brightness[screen] < MASTER_BRIGHTNESS_WHITE)
                break;
            fade_brightness[screen] = MASTER_BRIGHTNESS_WHITE;
            fade_active[screen] = 0;
            fade_running[screen] = 0;
            break;
        }
    }

    if (screen != FADE_SCREEN_SUB) {
        while (!GX_IsVBlank())
            ;
        GX_SetMasterBrightness(fade_brightness[screen]);
    } else {
        while (!GX_IsVBlank())
            ;
        GXS_SetMasterBrightness(fade_brightness[screen]);
    }
}
