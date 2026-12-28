/* input_touch_init.cpp: the touch panel's bring-up. Called once from main (FarmMain.cpp). */
#include "system/input/input_touch_init.hpp"

#include <nitro/os/common/printf.h>
#include <nitro/spi/ARM9/tp.h>

// --------------------
// FUNCTIONS
// --------------------

/* Bring up the touch panel, fetch the user calibration data and install it. Without any the program
 * ends (OS_Terminate). */
void input_touch_init(void)
{
    TPCalibrateParam calibrate;

    TP_Init();
    if (!TP_GetUserInfo(&calibrate))
        OS_Terminate();
    TP_SetCalibrateParam(&calibrate);
}
