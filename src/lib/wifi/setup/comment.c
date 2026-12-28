/* comment.c: the Wi-Fi setup utility's comment, the message box of the top screen (overlay 6). Library code.
 *
 * COMMENT_AREA is only ever read as constants; IoH's link dead-strips it.
 *
 * DWCi_COMMENTlDispEx draws message `messageId` of the common message file (DWCiMsgCmn) in COMMENT_AREA on a text
 * canvas over the top screen's BG0, once until DWCi_COMMENTlDelete takes it away. */
#include <stdbool.h>
#include "comment.h"
#include "common.h"
#include "font.h"
#include "foundation.h"
#include "message.h"
#include "sceneInit.h"
#include <nitro.h>

static bool Flag;                                       /* a comment is up */
static const AREA COMMENT_AREA = { 20, 0, 216, 64 };   /* the comment's rectangle */

void DWCi_COMMENTlInit(void)
{
    Flag = false;
}

bool DWCi_COMMENTlDispEx(int messageId, int n, int num)
{
    u16 *msg;
    void *canvas;

    if (Flag)
    {
        return false;
    }

    DWCi_CMNlLoadResource("char/jtNull.nsc.l", GXS_LoadBG0Scr);
    G2S_SetBG0Offset(0, 402);

    canvas = DWCi_FNTlFormBgEx(1, 0);
    msg = DWCi_MSGlGetEx(DWCiMsgCmn, messageId, n, num);
    DWCi_FNTlDrawRect(canvas, COMMENT_AREA.l, COMMENT_AREA.t, COMMENT_AREA.w, COMMENT_AREA.h, 2,
                      DWCi_CMNlFontFlag(), msg);
    DWCi_FNTlRenewBg(canvas);

    Flag = true;

    return true;
}

bool DWCi_COMMENTlDelete(void)
{
    if (!Flag)
    {
        return false;
    }

    DWCi_FNTlDeleteBgLcd(1);
    Flag = false;

    return true;
}
