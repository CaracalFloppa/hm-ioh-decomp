/* move.c: the setup utility's side of the transfer of the Wi-Fi settings to another DS (overlay 6). Library
 * code.
 *
 * DWCi_MOVlInit sends dwc:/move/child.srl over DS Download Play (dwc_moveid.c) under the utility's own name, and
 * taskFramework turns the transfer's states into the scene's callback: 0 a DS asked for it (DWCi_MOVlGetChild gives
 * its user), 1 .. 4 the later states (the sceneOptMov scenes). A state that comes while no callback is set is lost
 * (error): from then on the callback gets 0 every frame, as soon as one is set. */
#include <stdbool.h>
#include "move.h"
#include "dwc_moveid.h"
#include "message.h"
#include "main.h"
#include "sceneInit.h"
#include "task.h"
#include "heap.h"
#include <nitro.h>

typedef struct MoveWork
{
    MoverMemory work;
    MBUserInfo user;            /* the DS that asked for the transfer */
    void (*callback)(int);      /* the scene's */
    void *task;
    bool error;                 /* a state came with no callback set */
    bool end;
} MoveWork;

static void taskEnd(void *task);
static void taskFramework(void *task);

static MoveWork *MemMov;
static MoverProgram MOVDATA = {
    "dwc:/move/child.srl", NULL, NULL, "dwc:/move/banner.char", "dwc:/move/banner.plt", 0x159, 0
};

void DWCi_MOVlInit(void (*callback)(int))
{
    MoverProgram dat;

    MemMov = DWCi_HEAPlAllocEx(sizeof(MoveWork), 32);
    MemMov->callback = callback;
    MemMov->error = false;
    MemMov->end = false;
    dat = MOVDATA;
    dat.title = DWCi_MSGlGet(DWCiMsgCmn, 0);
    dat.description = DWCi_MSGlGet(DWCiMsgCmn, 1);
    dat.language = kDWCi_Language();
    DWCi_MOVInit(&MemMov->work, &dat);
    if (!DWCi_MOVStartAdmitChild())
    {
        OS_Terminate();
    }
    MemMov->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskFramework, NULL, 120);
}

void DWCi_MOVlEnd(void)
{
    DWCi_TSKlForm(0, (void (*)(void *, void *))taskEnd, NULL, 120);
}

static void taskEnd(void *task)
{
    if (!DWCi_MOVFinalize())
    {
        return;
    }
    MemMov->end = true;
    DWCi_TSKlDelete(0, task);
}

bool DWCi_MOVlIsEnd(void)
{
    return MemMov == NULL;
}

void DWCi_MOVlChangeCallback(void (*callback)(int))
{
    MemMov->callback = callback;
}

void DWCi_MOVlAdmitChild(void)
{
    DWCi_MOVStartDownloadandBootChild();
}

MBUserInfo *DWCi_MOVlGetChild(void)
{
    return &MemMov->user;
}

static void taskFramework(void *task)
{
    u8 state;
    u8 change;

    DWCi_MOVFramework();
    if (MemMov->error && !MemMov->end)
    {
        if (MemMov->callback != NULL)
        {
            MemMov->callback(0);
        }
        return;
    }
    DWCi_MOVGetStatus(&state, &change);
    switch (state)
    {
    case MOV_STATE_IDLE:
    case MOV_STATE_MEASURE_CHANNEL:
    case MOV_STATE_START_PARENT:
    case MOV_STATE_WAIT_CHILD:
        break;
    case MOV_STATE_CHILD_ASKS:
        if (!change)
        {
            return;
        }
        MI_CpuCopy16(DWCi_GetChildInfo(), &MemMov->user, sizeof(MBUserInfo));
        if (MemMov->callback == NULL)
        {
            MemMov->error = true;
            return;
        }
        MemMov->callback(0);
        break;
    case MOV_STATE_CHILD_LEFT:
        if (!change)
        {
            return;
        }
        if (MemMov->callback == NULL)
        {
            MemMov->error = true;
            return;
        }
        MemMov->callback(1);
        break;
    case MOV_STATE_UNUSED_20:
    case MOV_STATE_CHILD_ENDED:
        if (!change)
        {
            return;
        }
        if (MemMov->callback == NULL)
        {
            MemMov->error = true;
            return;
        }
        MemMov->callback(3);
        break;
    case MOV_STATE_CHILD_FAILED:
    case MOV_STATE_ERROR_ENDED:
        if (!change)
        {
            return;
        }
        if (MemMov->callback == NULL)
        {
            MemMov->error = true;
            return;
        }
        MemMov->callback(4);
        break;
    case MOV_STATE_DONE:
        if (!change)
        {
            return;
        }
        if (MemMov->callback == NULL)
        {
            MemMov->error = true;
            return;
        }
        MemMov->callback(2);
        break;
    case MOV_STATE_END:
        DWCi_TSKlDelete(0, task);
        DWCi_HEAPlFree_((void **)&MemMov);
        break;
    }
}
