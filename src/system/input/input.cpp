/* input.cpp: the touch panel and pad input. The touch panel's auto sampling, the per-frame input
 * state machine and the reset of its outputs, with the input globals they own. The bring-up before
 * it is its own file (input_touch_init.cpp). */
#include "system/input/input.hpp"

#include <nitro/os/common/printf.h>
#include <nitro/pad.h>
#include <nitro/spi/ARM9/tp.h>

// --------------------
// CONSTANTS
// --------------------

/* The touch and key repeat: a wait after the press, then the wait between repeats, in frames. */
#define INPUT_REPEAT_DELAY 8
#define INPUT_REPEAT_INTERVAL 3

// --------------------
// DATA
// --------------------

static u8 s_unk_02107c29; /* cleared by input_state_reset, read nowhere: unused, purpose unknown */
u8 g_touch_flags;
u16 g_touch_y;
u16 g_keys_pressed;
u16 g_keys_held;
static u16 s_keys_repeat; /* worked out every frame, read by nothing */
u16 g_keys_released;
u16 g_touch_x;
static InputFrameState s_input_state; /* system/input/input.hpp */

// --------------------
// FUNCTIONS
// --------------------

/* Start automatic touch sampling into the sample ring and stop if TP reports an error. */
void input_touch_start(void)
{
    if (TP_RequestAutoSamplingStart(0, TOUCH_SAMPLES_PER_FRAME, s_input_state.samples,
                                    TOUCH_SAMPLE_RING) != 0)
        OS_Terminate();
}

/* Once a frame: fold the newest touch samples into this frame's touch, derive the touch flags and
 * the touch repeat, then read the pad and derive the pressed / released edges and the key repeat.
 *
 * g_touch_flags: TOUCH_DOWN (the sample's touch state << 4), TOUCH_PRESSED, TOUCH_RELEASED,
 * TOUCH_REPEAT and the sample's validity bits (system/input/input.hpp's TouchFlag). A sample's
 * validity is TP_VALIDITY_VALID when both its coordinates are good; TP_GetCalibratedPoint turns it
 * into screen pixels. A ring index below zero wraps by the ring's length. */
void input_update(void)
{
    u16 state;
    u16 prev;
    u16 held;
    int diff;
    int base, i;

    s_input_state.touch_prev = s_input_state.touch;

    base = TP_GetLatestIndexInAuto() - (TOUCH_SAMPLES_PER_FRAME - 1);
    for (i = 0; i < TOUCH_SAMPLES_PER_FRAME; i++) {
        int j = base + i;
        /* BUG: the touch is tested before an index below 0 is wrapped round, so while the ring's
         * newest sample is one of its first three, the early passes read the touch word of a sample
         * before the ring: a halfword of the statics in front of it (the key-repeat word, the
         * released keys, the archive table's pointer). When that is 0 the pass clears the touch and
         * skips the sample it meant. The last pass (the newest sample, j >= 0) always reads right,
         * so the frame's touch is wrong only when the newest sample is down but not valid: it is
         * then "up" where an older valid sample was down. A skipped sample is not calibrated
         * either, so on a lift frame (the newest sample up) the position kept can be an older
         * frame's, not the frame's last valid sample's. */
        if (s_input_state.samples[j].touch == TP_TOUCH_OFF) {
            s_input_state.touch.touch = TP_TOUCH_OFF;
            continue;
        }
        if (j < 0) {
            j += TOUCH_SAMPLE_RING;
        }
        if (s_input_state.samples[j].validity == TP_VALIDITY_VALID) {
            TP_GetCalibratedPoint(&s_input_state.touch, &s_input_state.samples[j]);
        }
    }

    g_touch_x = s_input_state.touch.x;
    g_touch_y = s_input_state.touch.y;
    state = s_input_state.touch.touch;
    g_touch_flags = state << 4;
    prev = s_input_state.touch_prev.touch;
    if (prev == TP_TOUCH_OFF && state == TP_TOUCH_ON) {
        g_touch_flags |= TOUCH_PRESSED;
    }
    if (prev == TP_TOUCH_ON && state == TP_TOUCH_OFF) {
        g_touch_flags |= TOUCH_RELEASED;
    }

    /* The first TOUCH_REPEAT comes on a touch's 13th frame (the press, the delay, the interval),
     * then every 4th. */
    if (s_input_state.touch_held == 0) {
        if (state == TP_TOUCH_ON) {
            s_input_state.touch_held = 1;
        }
    } else if (state == TP_TOUCH_ON) {
        if (s_input_state.touch_repeat_delay < INPUT_REPEAT_DELAY) {
            s_input_state.touch_repeat_delay++;
        } else if (s_input_state.touch_repeat_timer < INPUT_REPEAT_INTERVAL) {
            s_input_state.touch_repeat_timer++;
        } else {
            s_input_state.touch_repeat_timer = 0;
            g_touch_flags |= TOUCH_REPEAT;
        }
    } else {
        s_input_state.touch_held = 0;
        s_input_state.touch_repeat_delay = 0;
        s_input_state.touch_repeat_timer = 0;
    }

    g_touch_flags |= s_input_state.touch.validity;

    s_input_state.keys_raw = PAD_Read() & PAD_ALL_MASK;
    held = g_keys_held;
    diff = s_input_state.keys_raw ^ held;
    g_keys_pressed = s_input_state.keys_raw & diff;
    g_keys_released = held & diff;
    g_keys_held = s_input_state.keys_raw;

    prev = s_input_state.key_repeat_word;
    if (prev == 0) {
        if (g_keys_pressed != 0) {
            s_input_state.key_repeat_delay = 0;
            s_input_state.key_repeat_timer = 0;
            s_input_state.key_repeat_word = g_keys_pressed;
        }
        return;
    }
    if (s_input_state.keys_raw == prev) {
        if (s_input_state.key_repeat_delay < INPUT_REPEAT_DELAY) {
            s_input_state.key_repeat_delay++;
            s_keys_repeat = 0;
            return;
        }
        if (s_input_state.key_repeat_timer < INPUT_REPEAT_INTERVAL) {
            s_input_state.key_repeat_timer++;
            s_keys_repeat = 0;
            return;
        }
        s_input_state.key_repeat_timer = 0;
        s_keys_repeat = prev;
        return;
    }
    /* Never true: prev is nonzero here. A release falls to the lines below, which clear the word
     * as well. */
    if (prev == 0) {
        s_input_state.key_repeat_word = 0;
        s_keys_repeat = 0;
        return;
    }
    s_input_state.key_repeat_word = s_input_state.keys_raw;
    s_input_state.key_repeat_delay = 0;
    s_input_state.key_repeat_timer = 0;
    s_keys_repeat = 0;
}

/* Clear the touch position, the touch flags and the key words (the main loop calls it while
 * the lid is closed). */
void input_state_reset(void)
{
    g_touch_x = 0;
    g_touch_y = 0;
    g_touch_flags = 0;
    g_keys_pressed = 0;
    g_keys_held = 0;
    s_keys_repeat = 0;
    g_keys_released = 0;
    s_unk_02107c29 = 0;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02107c7c;
