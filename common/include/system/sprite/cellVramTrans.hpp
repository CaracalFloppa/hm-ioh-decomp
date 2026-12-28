/* cellVramTrans.hpp: the cell VRAM-transfer object. One object, a Singleton
 * (CellVramTrans::instance()) built at startup in global_objects.cpp. It holds NitroSystem's
 * VRAM transfer task array, the cell transfer states, the OAM manager the widget renderer draws
 * into, and the work areas of the linked-list texture and palette VRAM managers. */
#ifndef IOH_CELLVRAMTRANS_HPP
#define IOH_CELLVRAMTRANS_HPP

#include <nnsys/gfd/VramTransferMan/gfd_VramTransferManager.h>
#include <nnsys/g2d/g2d_CellTransferManager.h>
#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/g2d_OAM.h>

#include "common/singleton.h"
#include "common/types.h"

/* The cell VRAM-transfer object. */
struct CellVramTrans : Singleton<CellVramTrans> {
    CellVramTrans();
    virtual ~CellVramTrans()
    {
    }

    /* NNS_G2dInitCellAnimationVramTransfered with the object's cell transfer states. */
    void cell_animation_init(NNSG2dCellAnimation *anim, const NNSG2dAnimSequence *sequence,
                             const NNSG2dCellDataBank *cells, u32 transfer_state_handle, u32 dst_3d,
                             u32 dst_main, u32 dst_sub, const u8 *ncgr_data, const u8 *ncbr_data,
                             u32 data_size);
    /* A new cell transfer state handle (NNS_G2dGetNewCellTransferStateHandle). */
    u32 state_handle_acquire();
    /* Frees a cell transfer state handle (NNS_G2dFreeCellTransferStateHandle). */
    void state_handle_free(u32 handle);
    /* The frame's transfers: the VRAM tasks, then the OAM manager to hardware, then its buffer
     * reset. */
    void flush();

    NNSGfdVramTransferTask tasks[400];        /* NNS_GfdInitVramTransferManager */
    NNSG2dCellTransferState cell_states[400]; /* NNS_G2dInitCellTransferStateManager */
    NNSG2dOamManagerInstance oam;             /* the main engine's objects the widgets may use */
    u8 *tex_vram_work;                        /* NNS_GfdInitLnkTexVramManager's management work */
    u8 *pltt_vram_work;                       /* NNS_GfdInitLnkPlttVramManager's management work */
};

IOH_CHECK_OFFSET(CellVramTrans, tasks, 0x4);
IOH_CHECK_OFFSET(CellVramTrans, cell_states, 0x1904);
IOH_CHECK_OFFSET(CellVramTrans, oam, 0x6404);
IOH_CHECK_OFFSET(CellVramTrans, tex_vram_work, 0x6420);
IOH_CHECK_OFFSET(CellVramTrans, pltt_vram_work, 0x6424);
IOH_CHECK_SIZE(CellVramTrans, 0x6428);

/* The cell transfer states' task register (VramTransferTaskRegisterFuncPtr):
 * NNS_GfdRegisterNewVramTransferTask. */
BOOL cell_vram_trans_task_register(NNS_GFD_DST_TYPE type, u32 dst, void *src, u32 size);

#endif
