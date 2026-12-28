/* sceneInit.c: the Wi-Fi setup utility's first scene: the shared state, the common message file and the
 * graphics every scene uses, then the fade-in and the first real scene (overlay 6). Library code.
 *
 * MSG_FILE is the message file per DWCi_Language; language 1 (English) on a USA unit (flag 2) reads msg/usa.bmg.l
 * instead. DWCi_Entry picks the top screen's background (0 the menu, 1 the connection settings) and, after the fade,
 * the scene that follows. */
#include <stdbool.h>
#include "sceneInit.h"
#include "cellInfo.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "focus.h"
#include "graphics.h"
#include "headline.h"
#include "main.h"
#include "message.h"
#include "setting.h"
#include "sceneMenu.h"
#include "sceneSetSelectAp.h"
#include <nitro.h>

static void procFade(void);
static void procWait(void);

void *DWCiMsgCmn;
static char *MSG_FILE[7] = {
    "msg/jap.bmg.l", "msg/eng.bmg.l", "msg/fre.bmg.l", "msg/ger.bmg.l",
    "msg/ita.bmg.l", "msg/spa.bmg.l", "msg/kor.bmg.l",
};

void DWCi_SceneInit(void)
{
    char *n;

    DWCi_SETTIGNlInit();

    DWCi_MSGlInit();

    DWCi_FOCUSlInit();

    DWCi_HLlInit();

    DWCi_COMMENTlInit();

    if (DWCi_Language() == 1 && DWCi_Flag(2))
    {
        DWCiMsgCmn = DWCi_MSGlRead("msg/usa.bmg.l");
    }
    else
    {
        DWCiMsgCmn = DWCi_MSGlRead(MSG_FILE[DWCi_Language()]);
    }

    n = DWCi_Char("char/jtMain.nce.l");
    DWCi_CEINlRead(1, n);
    n = DWCi_Char("char/jbMain.nce.l");
    DWCi_CEINlRead(0, n);

    DWCi_CMNlLoadResource("char/jtBgMain.ncg.l", GXS_LoadBG1Char);
    DWCi_CMNlLoadResource("char/jtBgMain.ncl.l", GXS_LoadBGPltt);
    DWCi_CMNlLoadResource("char/jtObjMain.ncg.l", GXS_LoadOBJ);
    DWCi_CMNlLoadResource("char/xtObjMain.ncl.l", GXS_LoadOBJPltt);
    DWCi_CMNlLoadResource("char/jbBgStep1.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/jbBgStep1.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/jbObjMain.ncg.l", GX_LoadOBJ);
    DWCi_CMNlLoadResource("char/ybObjMain.ncl.l", GX_LoadOBJPltt);
    switch (DWCi_Entry())
    {
    case 0:
        DWCi_CMNlLoadResource("char/jtTop.nsc.l", GXS_LoadBG1Scr);
        break;
    case 1:
        DWCi_CMNlLoadResource("char/jtStep1.nsc.l", GXS_LoadBG1Scr);
        break;
    }

    G2S_SetBG1Priority(3);
    G2_SetBG1Priority(3);
    G2_SetBG1Priority(3);
    DWCi_GXlVisible(1, 2);
    DWCi_GXlVisible(0, 2);

    DWCi_ChangeScene(procFade);
}

static void procFade(void)
{
    DWCi_EFFlFade(2, 1, 2, 20);
    DWCi_EFFlFade(2, 0, 2, 20);

    DWCi_ChangeScene(procWait);
}

static void procWait(void)
{
    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0))
    {
        return;
    }

    switch (DWCi_Entry())
    {
    case 0:
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneMenu);
        break;
    case 1:
        DWCi_SetParam_((void *)1, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSelectAp);
        break;
    }
}
