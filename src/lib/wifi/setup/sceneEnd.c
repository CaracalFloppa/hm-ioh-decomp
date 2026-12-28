/* sceneEnd.c: the Wi-Fi setup utility's last scene (overlay 6): fades both screens out, frees what
 * sceneInit.c set up and leaves the utility. Library code. */
#include <stdbool.h>
#include "sceneEnd.h"
#include "cellInfo.h"
#include "effect.h"
#include "focus.h"
#include "headline.h"
#include "main.h"
#include "message.h"
#include "sceneInit.h"
#include "setting.h"
#include "task.h"
#include <nitro.h>

static void endScene(void);

void DWCi_SceneEnd(void)
{
    DWCi_EFFlFade(3, 1, 0x3f, 20);
    DWCi_EFFlFade(3, 0, 0x3f, 20);
    DWCi_ChangeScene(endScene);
}

static void endScene(void)
{
    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    DWCi_TSKlOperate(0, false);
    DWCi_TSKlOperate(1, false);
    DWCi_CEINlRelease(1);
    DWCi_CEINlRelease(0);
    DWCi_HLlEnd();
    DWCi_FOCUSlEnd();
    DWCi_MSGlRelease(DWCiMsgCmn);
    DWCi_MSGlEnd();
    DWCi_SETTIGNlEnd();
    DWCi_EndUtility();
}
