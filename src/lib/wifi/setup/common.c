/* common.c: the Wi-Fi setup utility's shared helpers: file names by language, resource loading, the step bar
 * and button openings, the bottom screen's message (overlay 6). Library code.
 *
 * A resource's name carries its language in its sixth letter: DWCi_Char puts LANG_TBL's letter of the language in
 * use there, except for `x` (every language) and `y` (Japanese apart: every other language uses the `y` file). */
#include <stdbool.h>
#include <string.h>
#include "common.h"
#include "archive.h"
#include "button.h"
#include "font.h"
#include "foundation.h"
#include "main.h"
#include "message.h"
#include "sceneInit.h"
#include "step.h"
#include <nitro.h>

static const AREA A_MESSAGE_U = { 13, 60, 230, 94 };   /* the message below a name */
static const AREA A_MESSAGE = { 13, 40, 230, 112 };    /* the message alone */
static const char LANG_TBL[8] = "jefgisk";             /* per DWCi_Language(): jap eng fre ger ita spa kor */
static const u32 FONT_FLAG[7] = { 0x480, 0x280, 0x280, 0x280, 0x280, 0x280, 0x280 };
static const COORD C_MESSAGE_U[7] = {                    /* the name above A_MESSAGE_U, per language */
    { 107, 34 }, { 108, 34 }, { 124, 34 }, { 93, 34 }, { 95, 34 }, { 125, 34 }, { 80, 34 },
};

char *DWCi_Char(char *name)
{
    static char file[64];
    int lang;

    strncpy(file, name, sizeof(file) - 1);
    if (name[5] == 'x')
    {
        return file;
    }

    lang = DWCi_Language();
    if (name[5] == 'y' && lang != 0)
    {
        return file;
    }

    file[5] = LANG_TBL[lang];
    return file;
}

void DWCi_CMNlLoadResource(char *file, void (*func)(const void *, u32, u32))
{
    u32 size;
    char *n;

    n = DWCi_Char(file);
    n = DWCi_ARClReadEx(n, &size, 4);
    DC_FlushRange(n, size);
    func(n, 0, size);
    DWCi_ARClRelease(n);
}

void DWCi_CMNlStep(int step)
{
    int prm;

    DWCi_GetParam_((void **)&prm, NULL);
    if (prm == 1)
    {
        DWCi_STEPlBegin(step);
    }
    else if (prm == 2)
    {
        DWCi_STEPlChange(step);
    }
}

void DWCi_CMNlButton(int kind)
{
    int prm;

    DWCi_GetParam_(NULL, (void **)&prm);
    if (prm == 1)
    {
        DWCi_BTNlInit(kind);
    }
}

void DWCi_CMNlMsgDraw(int msgId)
{
    u16 *msg;
    void *canvas;

    canvas = DWCi_FNTlFormBgEx(0, 0);
    msg = DWCi_MSGlGet(DWCiMsgCmn, msgId);
    DWCi_FNTlDrawRect(canvas, A_MESSAGE.l, A_MESSAGE.t, A_MESSAGE.w, A_MESSAGE.h, 2, DWCi_CMNlFontFlag(), msg);
    DWCi_FNTlRenewBg(canvas);
}

void DWCi_CMNlMsgNameDraw(u16 *name, int msgId)
{
    u16 *msg;
    void *canvas;

    canvas = DWCi_FNTlFormBgEx(0, 0);
    msg = DWCi_MSGlGet(DWCiMsgCmn, msgId);
    DWCi_FNTlDrawRect(canvas, A_MESSAGE_U.l, A_MESSAGE_U.t, A_MESSAGE_U.w, A_MESSAGE_U.h, 2, DWCi_CMNlFontFlag(),
                      msg);
    DWCi_FNTlDraw(canvas, C_MESSAGE_U[DWCi_Language()].x, C_MESSAGE_U[DWCi_Language()].y, 2, 0x209, name);
    DWCi_FNTlRenewBg(canvas);
}

u32 DWCi_CMNlFontFlag(void)
{
    return FONT_FLAG[DWCi_Language()];
}
