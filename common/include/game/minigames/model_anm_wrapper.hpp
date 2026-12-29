/* model_anm_wrapper.hpp: the classes of src/game/minigames/model_anm_wrapper.cpp. */
#ifndef IOH_MODEL_ANM_WRAPPER_HPP
#define IOH_MODEL_ANM_WRAPPER_HPP

#include <nnsys/g3d/kernel.h>

#include "common/heap_array.hpp"
#include "common/types.h"

#include "system/filesystem/file_cache.hpp"
#include "system/render/model.hpp"

/* A channel's G3 animation: the animation file, its first block's first
 * animation and the animation object made for the model (NNS_G3dAnmObjInit). */
struct ModelAnm {
    NNSG3dResFileHeader *file;
    NNSG3dResAnmCommon *res; /* NNS_G3dGetAnmByIdx(file, 0) */
    NNSG3dAnmObj *obj;       /* operator new[] of NNS_G3dAnmObjCalcSizeRequired */
    u32 unk_0C;
};

/* One animation of a ModelAnmWrapper: the file from the file cache and the animation
 * built from it. */
class ModelAnmChannel
{
  public:
    ModelAnmChannel();
    ~ModelAnmChannel();
    void build(ModelInstance *model, char *path);
    void release();
    void check(); /* empty */

    CachedFile *file; /* file_cache_acquire; file_cache_release */
    ModelAnm *anm;
};
IOH_CHECK_SIZE(ModelAnmChannel, 0x08);

/* ModelAnmWrapper: a set of animations bound to one model (its channels), one of them playing
 * (current); update steps its frame by frame_step, wrapping to 0 when looping. A ModelNode drives
 * it through its slots. The channels are a HeapArray<ModelAnmChannel>. */
class ModelAnmWrapper
{
  public:
    ModelAnmWrapper();
    ~ModelAnmWrapper();
    void bind_model(ModelInstance *model, u32 count);
    void set_channel(int index, char *path);
    void bind(ModelInstance *model, char *path); /* one channel */
    void bind(ModelInstance *model, char **paths, u32 count);
    void detach();
    void update();
    void play(int index);
    void set_frame(s32 frame, bool loop);
    void set_frame_step(s32 step);
    void resume();
    void pause();
    void hold_frame(s32 frame); /* stopped at frame */
    void set_loop(bool loop);
    bool frame_passed(s32 frame); /* the last step passed it */
    bool finished();
    void remove_anm();
    s32 frame();      /* inline in the file */
    s32 last_frame(); /* inline in the file */
    bool frame_out_of_range(s32 frame);
    void prev_frame_store();
    void check(); /* empty */

    const ModelAnmChannel &channel_get(int index) const
    {
        return channels[index];
    }

    HeapArray<ModelAnmChannel> channels;
    ModelInstance *model;
    ModelAnm *current;
    s32 frame_step; /* fx32, 0x1000 */
    s32 prev_frame; /* the frame before the last step (prev_frame_store) */
    bool paused;
    bool loop;
};
IOH_CHECK_OFFSET(ModelAnmWrapper, model, 0x0C);
IOH_CHECK_OFFSET(ModelAnmWrapper, frame_step, 0x14);
IOH_CHECK_OFFSET(ModelAnmWrapper, paused, 0x1C);
IOH_CHECK_SIZE(ModelAnmWrapper, 0x20);

#endif
