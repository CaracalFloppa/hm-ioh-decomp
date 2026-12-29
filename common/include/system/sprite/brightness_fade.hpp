/* brightness_fade.hpp: the master-brightness fades of the two screens. */
#ifndef IOH_BRIGHTNESS_FADE_HPP
#define IOH_BRIGHTNESS_FADE_HPP

/* NitroSDK's master brightness (GX_SetMasterBrightness): 0 the picture, 16 all white, -16 all
 * black. */
#define MASTER_BRIGHTNESS_WHITE 16
#define MASTER_BRIGHTNESS_BLACK -16

/* The screens a fade runs on (brightness_fade_start's and brightness_fade_active's `screen`). */
enum FadeScreen {
    FADE_SCREEN_SUB = 0,
    FADE_SCREEN_MAIN = 1,
};

/* brightness_fade_step's directions: the four fades of BrightnessFadeMode, each stepped toward its
 * end. */
enum FadeStepDirection {
    FADE_STEP_FROM_BLACK,
    FADE_STEP_TO_BLACK,
    FADE_STEP_FROM_WHITE,
    FADE_STEP_TO_WHITE,
};

/* brightness_fade_start's modes: a master-brightness fade to or from black or white; any other mode
 * changes no brightness, the fade only counts its frames (brightness_fade_active stays true until
 * brightness_fade_stop). Modes 1 and 2 fade from black and white, 6 and 7 to them;
 * brightness_fade_start lists 3..5 and 8..10 as modes of their own (more "from" and "to" fades, by
 * their places), but no script and no code passes one (Script.bin's FADE_BRIGHTNESS calls pass 1,
 * 2, 6 and 7 only), so what they were is unknown. */
enum BrightnessFadeMode {
    BRIGHTNESS_FADE_WAIT = 0,
    BRIGHTNESS_FADE_FROM_BLACK = 1,
    BRIGHTNESS_FADE_FROM_WHITE = 2,
    BRIGHTNESS_FADE_FROM_UNUSED_3 = 3,
    BRIGHTNESS_FADE_FROM_UNUSED_4 = 4,
    BRIGHTNESS_FADE_FROM_UNUSED_5 = 5,
    BRIGHTNESS_FADE_TO_BLACK = 6,
    BRIGHTNESS_FADE_TO_WHITE = 7,
    BRIGHTNESS_FADE_TO_UNUSED_8 = 8,
    BRIGHTNESS_FADE_TO_UNUSED_9 = 9,
    BRIGHTNESS_FADE_TO_UNUSED_10 = 10,
};

bool brightness_fade_active(int screen);
void brightness_fade_start(BrightnessFadeMode mode, int speed, int screen);
void brightness_fade_state_reset(void);
void brightness_fade_step(FadeStepDirection direction);
void brightness_fade_stop(FadeScreen screen);
void brightness_fade_update(void);

#endif
