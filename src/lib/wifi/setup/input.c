/* input.c: the Wi-Fi setup utility's key and touch input, read once a frame (overlay 6). Library code.
 *
 * The game's link dropped DWCi_IPTlIsHeld, DWCi_TPlIsAreaHeld, DWCi_TPlIsAreaRepeating and DWCi_TPlIsAreaReleased.
 *
 * The touch screen is sampled automatically (4 samples a frame, into a ring of 5); readTouch takes the newest valid
 * one of the last 4. A key or the screen held for 40 frames repeats, then every 7 frames. While the DS is closed
 * every check is false. The families of checks (key, touch rectangle, touch area) are one macro each. */
#include <stdbool.h>
#include "input.h"
#include "heap.h"
#include "foundation.h"
#include <nitro.h>

typedef struct TouchState
{
    u8 input : 1;
    u8 trigger : 1;
    u8 repeat : 1;
    u8 release : 1;
} TouchState;

typedef struct InputWork
{
    TPData touchSamples[5];     /* the automatic sampling's buffer */
    COORD touchPos;             /* where the screen is touched */
    COORD previousTouchPos;     /* ... and was last frame */
    u16 input;                  /* the keys held */
    u16 trigger;                /* pressed this frame */
    u16 repeat;                 /* pressed or repeating */
    u16 release;                /* released this frame */
    TouchState touch;           /* the same for the screen */
} InputWork;

static void readKey(void);
static void readTouch(void);

static bool fold;
static InputWork *MemInput;

void DWCi_IPTlInit(void)
{
    TPCalibrateParam cp;

    MemInput = DWCi_HEAPlAllocEx(sizeof(InputWork), 4);
    if (!TP_GetUserInfo(&cp))
    {
        OS_Terminate();
    }
    TP_SetCalibrateParam(&cp);
    TP_RequestAutoSamplingStartAsync(0, 4, MemInput->touchSamples, 5);
    TP_WaitBusy(TP_REQUEST_COMMAND_FLAG_AUTO_ON);
    if (TP_CheckError(TP_REQUEST_COMMAND_FLAG_AUTO_ON))
    {
        OS_Terminate();
    }
    DWCi_IPTlRead();
}

void DWCi_IPTlEnd(void)
{
    do
    {
        TP_RequestAutoSamplingStopAsync();
        TP_WaitBusy(TP_REQUEST_COMMAND_FLAG_AUTO_OFF);
    } while (TP_CheckError(TP_REQUEST_COMMAND_FLAG_AUTO_OFF));
    DWCi_HEAPlFree_((void **)&MemInput);
}

void DWCi_IPTlRead(void)
{
    readKey();
    readTouch();
}

static void readKey(void)
{
    static u8 count[14];
    u16 *input;
    int i;
    u16 data;
    u16 bit;

    input = &MemInput->input;
    data = PAD_Read();
    MemInput->trigger = (u16)(data & (data ^ *input));
    MemInput->release = (u16)(*input & (*input ^ data));
    MemInput->input = data;
    MemInput->repeat = MemInput->trigger;
    for (i = 0; i < 14; i++)
    {
        bit = (u16)(1 << i);
        if (!(data & bit))
        {
            count[i] = 0;
            continue;
        }
        count[i]++;
        if (count[i] == 40)
        {
            MemInput->repeat |= bit;
        }
        else if (count[i] == 47)
        {
            MemInput->repeat |= bit;
            count[i] = 40;
        }
    }
}

static void readTouch(void)
{
    static u8 count;
    TPData p;
    int idx;
    int lastIdx;
    int i;
    bool last;
    bool touch;

    last = MemInput->touch.input ? true : false;
    touch = false;
    lastIdx = TP_GetLatestIndexInAuto();
    MemInput->previousTouchPos = MemInput->touchPos;
    idx = lastIdx;
    for (i = 0; i < 4; i++, idx = FX_ModS32(idx + 4, 5))
    {
        if (MemInput->touchSamples[idx].touch == TP_TOUCH_ON &&
            MemInput->touchSamples[idx].validity == TP_VALIDITY_VALID)
        {
            touch = true;
            TP_GetCalibratedPoint(&p, &MemInput->touchSamples[idx]);
            DWCi_InputCoord(p.x, p.y, &MemInput->touchPos);
            break;
        }
    }
    MemInput->touch.trigger = touch & (touch ^ last);
    MemInput->touch.release = last & (touch ^ last);
    MemInput->touch.input = touch;
    MemInput->touch.repeat = MemInput->touch.trigger;
    if (!touch)
    {
        count = 0;
        return;
    }
    count++;
    if (count == 40)
    {
        MemInput->touch.repeat = 1;
    }
    else if (count == 47)
    {
        MemInput->touch.repeat = 1;
        count = 40;
    }
}

/* a key check: every key of input held (pressed, repeating, released) */
#define CHECK_KEY(name, member)                                                                                        \
    bool name(u16 input)                                                                                               \
    {                                                                                                                  \
        if (PAD_DetectFold())                                                                                          \
        {                                                                                                              \
            return false;                                                                                              \
        }                                                                                                              \
        return (input & MemInput->member) == input;                                                                    \
    }
CHECK_KEY(DWCi_IPTlIsHeld, input)
CHECK_KEY(DWCi_IPTlCheckTrigger, trigger)
CHECK_KEY(DWCi_IPTlCheckRepeat, repeat)
CHECK_KEY(DWCi_IPTlCheckRelease, release)

/* a touch check inside a rectangle (edges included) */
#define CHECK_RECT(name, member)                                                                                      \
    bool name(const RECT *r)                                                                                          \
    {                                                                                                                 \
        if (PAD_DetectFold())                                                                                         \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
        if (!MemInput->touch.member)                                                                                  \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
        if (r->l > MemInput->touchPos.x)                                                                              \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
        if (r->r < MemInput->touchPos.x)                                                                              \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
        if (r->t > MemInput->touchPos.y)                                                                              \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
        return r->b >= MemInput->touchPos.y;                                                                          \
    }
CHECK_RECT(DWCi_TPlCheck, input)
CHECK_RECT(DWCi_TPlCheckTrigger, trigger)
CHECK_RECT(DWCi_TPlCheckRepeat, repeat)
CHECK_RECT(DWCi_TPlCheckRelease, release)

/* the same inside an area (a corner and a size) */
#define CHECK_AREA(name, check)                                                                                        \
    bool name(const AREA *a)                                                                                           \
    {                                                                                                                  \
        RECT r;                                                                                                        \
        if (PAD_DetectFold())                                                                                          \
        {                                                                                                              \
            return false;                                                                                              \
        }                                                                                                              \
        r.l = a->l;                                                                                                    \
        r.t = a->t;                                                                                                    \
        r.r = (u16)(a->l + a->w);                                                                                      \
        r.b = (u16)(a->t + a->h);                                                                                      \
        return check(&r);                                                                                              \
    }
CHECK_AREA(DWCi_TPlIsAreaHeld, DWCi_TPlCheck)
CHECK_AREA(DWCi_TPlCheckATrigger, DWCi_TPlCheckTrigger)
CHECK_AREA(DWCi_TPlIsAreaRepeating, DWCi_TPlCheckRepeat)
CHECK_AREA(DWCi_TPlIsAreaReleased, DWCi_TPlCheckRelease)

bool DWCi_TPlGet(COORD *c)
{
    if (PAD_DetectFold())
    {
        return false;
    }
    if (!MemInput->touch.input)
    {
        *c = MemInput->previousTouchPos;
        return false;
    }
    *c = MemInput->touchPos;
    return true;
}

void DWCi_IPTlCheckFold(void)
{
    if (fold)
    {
        if (!PAD_DetectFold() && PM_SetLCDPower(PM_LCD_POWER_ON))
        {
            fold = false;
        }
    }
    else
    {
        if (PAD_DetectFold() && PM_SetLCDPower(PM_LCD_POWER_OFF))
        {
            fold = true;
        }
    }
}
