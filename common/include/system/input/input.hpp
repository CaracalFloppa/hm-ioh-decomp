/* input.hpp: the input globals other files read and the input entry points. input_update fills
 * the globals once a frame. */
#ifndef IOH_INPUT_H
#define IOH_INPUT_H

#include <nitro/pad/common/pad.h> /* PAD_BUTTON_*, PAD_KEY_*: the key words' bits */
#include <nitro/spi/ARM9/tp.h>

#include "common/types.h"

/* g_touch_flags' bits, which input_update sets each frame. Bits 0-1 are the touch sample's
 * validity bits (TP_VALIDITY_INVALID_X / _Y). */
enum TouchFlag {
    TOUCH_REPEAT = 0x04,   /* the touch repeat fired: on a touch's 13th frame, then every 4th */
    TOUCH_PRESSED = 0x08,  /* the stylus came down this frame */
    TOUCH_DOWN = 0x10,     /* the stylus is down (the sample's touch state << 4) */
    TOUCH_RELEASED = 0x20, /* the stylus lifted this frame */
};

extern u8 g_touch_flags; /* TouchFlag bits */
/* The key words, the pad's PAD_BUTTON_* / PAD_KEY_* bits (PAD_Read()). */
extern u16 g_keys_released; /* released this frame */
extern u16 g_keys_held;     /* held this frame */
extern u16 g_keys_pressed;  /* pressed this frame */
/* The touch position (calibrated screen pixels), kept after the stylus lifts. */
extern u16 g_touch_y;
extern u16 g_touch_x;

/* The touch panel's auto sampling (input_touch_start): TOUCH_SAMPLES_PER_FRAME samples a frame into
 * a ring of TOUCH_SAMPLE_RING (TP_RequestAutoSamplingStart's frequency and buffer size). */
#define TOUCH_SAMPLES_PER_FRAME 4
#define TOUCH_SAMPLE_RING 5

/* The state input_update keeps from frame to frame. */
struct InputFrameState {
    TPData samples[TOUCH_SAMPLE_RING]; /* the touch panel's auto-sampling ring */
    TPData touch;                      /* this frame's sample */
    TPData touch_prev;                 /* last frame's sample */
    /* latched on the press frame and cleared on release; repeat delay starts next held frame */
    u16 touch_held;
    u16 touch_repeat_delay; /* frames held before the touch repeats, up to INPUT_REPEAT_DELAY */
    u16 touch_repeat_timer; /* frames since the last repeat, up to INPUT_REPEAT_INTERVAL */
    u16 keys_raw;           /* this frame's pad word */
    u16 key_repeat_delay;   /* the same two for the keys */
    u16 key_repeat_timer;
    u16 key_repeat_word; /* the keys being repeated */
};

IOH_CHECK_OFFSET(InputFrameState, touch, 0x28);
IOH_CHECK_OFFSET(InputFrameState, touch_held, 0x38);
IOH_CHECK_OFFSET(InputFrameState, key_repeat_word, 0x44);
IOH_CHECK_SIZE(InputFrameState, 0x46);

void input_touch_start(void);
void input_update(void);
void input_state_reset(void);

#endif
