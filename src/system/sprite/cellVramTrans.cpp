/* cellVramTrans.cpp: CellVramTrans, the frame's queued VRAM transfers and the VRAM and OAM managers
 * behind them. */
#include "system/sprite/cellVramTrans.hpp"

#include <nnsys/gfd/VramManager/gfd_LinkedListTexVramMan.h>
#include <nnsys/gfd/VramManager/gfd_LinkedListPlttVramMan.h>

#include "common/heap.h"

#include "system/render/widget_renderer.hpp"

// --------------------
// CONSTANTS
// --------------------

/* What the texture and palette VRAM managers hand out: the main engine's banks
 * (gx_display_init_main), and how many blocks each can keep track of. The palette size is 16 KB
 * more than banks E and F hold. */
#define TEX_VRAM_SIZE (384 * 1024)
#define TEX_VRAM_BLOCKS 128
#define PLTT_VRAM_SIZE (96 * 1024)
#define PLTT_VRAM_BLOCKS 512

#define CELL_OBJ_COUNT 64 /* the main engine's objects the OAM manager may use */

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

// --------------------
// FUNCTIONS
// --------------------

/* The task register the constructor gives NNS_G2dInitCellTransferStateManager (NitroSystem's
 * VramTransferTaskRegisterFuncPtr): a new VRAM transfer task in the object's task array. */
BOOL cell_vram_trans_task_register(NNS_GFD_DST_TYPE type, u32 dst, void *src, u32 size)
{
    return NNS_GfdRegisterNewVramTransferTask(type, dst, src, size);
}

/* The constructor: the Singleton base, the VRAM transfer tasks, the cell transfer states, the
 * linked-list texture and palette VRAM managers (their work from the heap), the OAM manager module
 * and the OAM manager the widget renderer draws into. */
CellVramTrans::CellVramTrans()
{
    u32 size;

    NNS_GfdInitVramTransferManager(tasks, ARRAY_COUNT(tasks));
    NNS_G2dInitCellTransferStateManager(cell_states, ARRAY_COUNT(cell_states),
                                        cell_vram_trans_task_register);
    size = NNS_GfdGetLnkTexVramManagerWorkSize(TEX_VRAM_BLOCKS);
    tex_vram_work = new ("cellVramTrans.cpp(43)") u8[size];
    NNS_GfdInitLnkTexVramManager(TEX_VRAM_SIZE, 0, tex_vram_work, size, TRUE);
    size = NNS_GfdGetLnkPlttVramManagerWorkSize(PLTT_VRAM_BLOCKS);
    pltt_vram_work = new ("cellVramTrans.cpp(61)") u8[size];
    NNS_GfdInitLnkPlttVramManager(PLTT_VRAM_SIZE, pltt_vram_work, size, TRUE);
    NNS_G2dInitOamManagerModule();
    NNS_G2dGetNewManagerInstance(&oam, 0, CELL_OBJ_COUNT, NNS_G2D_OAMTYPE_MAIN);
    cell_renderer_set_manager(&oam);
}

/* NNS_G2dInitCellAnimationVramTransfered; the object itself is not used. */
void CellVramTrans::cell_animation_init(NNSG2dCellAnimation *anim,
                                        const NNSG2dAnimSequence *sequence,
                                        const NNSG2dCellDataBank *cells, u32 transfer_state_handle,
                                        u32 dst_3d, u32 dst_main, u32 dst_sub, const u8 *ncgr_data,
                                        const u8 *ncbr_data, u32 data_size)
{
    NNS_G2dInitCellAnimationVramTransfered(anim, sequence, cells, transfer_state_handle, dst_3d,
                                           dst_main, dst_sub, ncgr_data, ncbr_data, data_size);
}

/* A new cell transfer state handle (the object is not used). */
u32 CellVramTrans::state_handle_acquire()
{
    return NNS_G2dGetNewCellTransferStateHandle();
}

/* Frees a cell transfer state handle (the object is not used). */
void CellVramTrans::state_handle_free(u32 handle)
{
    NNS_G2dFreeCellTransferStateHandle(handle);
}

/* The frame's transfers: the VRAM transfer tasks, then the OAM manager's buffer to
 * hardware, then the buffer reset. */
void CellVramTrans::flush()
{
    NNS_GfdDoVramTransfer();
    NNS_G2dApplyOamManagerToHW(&oam);
    NNS_G2dResetOamManagerBuffer(&oam);
}
