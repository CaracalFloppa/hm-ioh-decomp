/* sound.c: the Wi-Fi setup utility's sound: its own sound archive, played through NitroSystem's sound player
 * (overlay 6). Library code.
 *
 * The sounds are the sequences of sequence archive 0 (DWCi_SNDlPlay's soundNo); one handle plays them. */
#include <stdbool.h>
#include "sound.h"
#include "archive.h"
#include "heap.h"
#include "task.h"
#include <nitro.h>
#include <nnsys.h>

typedef struct SoundWork
{
    NNSSndArc arc;              /* the sound archive, on memory */
    NNSSndHandle handle;        /* the one sound handle */
    void *file;                 /* sound/sound_data.sdat.l as loaded */
    void *task;                 /* taskSound's task */
} SoundWork;

static void taskSound(void);

static SoundWork *MemSnd;

void DWCi_SNDlInit(void)
{
    u32 size;

    MemSnd = DWCi_HEAPlAllocEx(sizeof(SoundWork), 4);
    MemSnd->file = DWCi_ARClReadEx("sound/sound_data.sdat.l", &size, 32);
    NNS_SndInit();
    NNS_SndArcInitOnMemory(&MemSnd->arc, MemSnd->file);
    NNS_SndArcPlayerSetup(NULL);
    NNS_SndHandleInit(&MemSnd->handle);
    MemSnd->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskSound, NULL, 200);
}

void DWCi_SNDlEnd(void)
{
    DWCi_TSKlDelete(0, MemSnd->task);
    DWCi_HEAPlFree_((void **)&MemSnd);
}

void DWCi_SNDlPlay(int soundNo)
{
    NNS_SndArcPlayerStartSeqArc(&MemSnd->handle, 0, soundNo);
}

void DWCi_SNDlSetVolume(int volume)
{
    NNS_SndPlayerSetVolume(&MemSnd->handle, volume);
}

void DWCi_SNDlSetPitch(u16 mask, int pitch)
{
    NNS_SndPlayerSetTrackPitch(&MemSnd->handle, mask, pitch);
}

void DWCi_SNDlStop(void)
{
    NNS_SndPlayerStopSeq(&MemSnd->handle, 0);
}

static void taskSound(void)
{
    NNS_SndMain();
}
