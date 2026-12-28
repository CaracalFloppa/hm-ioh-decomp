/* model_anm_wrapper.cpp: the minigames' model animation wrapper, the animations bound to one model.
 *
 * The classes are in game/minigames/model_anm_wrapper.hpp.
 */
#include "game/minigames/model_anm_wrapper.hpp"

#include <nnsys/g3d/binres/res_struct_accessor_anm.h>

#include "common/heap.h"

#include "system/filesystem/file_cache.hpp"

// --------------------
// FUNCTIONS
// --------------------

ModelAnmWrapper::ModelAnmWrapper()
    : model(0), current(0), frame_step(0x1000), prev_frame(0), paused(false), loop(false)
{
}

ModelAnmWrapper::~ModelAnmWrapper()
{
    detach();
}

void ModelAnmWrapper::bind_model(ModelInstance *model, u32 count)
{
    detach();
    this->model = model;
    channels.resize(count);
}

void ModelAnmWrapper::set_channel(int index, char *path)
{
    channels[index].build(model, path);
}

void ModelAnmWrapper::bind(ModelInstance *model, char *path)
{
    bind_model(model, 1);
    set_channel(0, path);
}

void ModelAnmWrapper::bind(ModelInstance *model, char **paths, u32 count)
{
    bind_model(model, count);
    for (u32 i = 0; i < count; i++)
        set_channel(i, paths[i]);
}

void ModelAnmWrapper::detach()
{
    for (u32 i = 0; i < channels.size(); i++)
        channels[i].release();
    channels.clear();
    model = 0;
}

void ModelAnmWrapper::update()
{
    if (paused)
        return;
    set_frame(frame() + frame_step, loop);
}

void ModelAnmWrapper::play(int index)
{
    remove_anm();
    ModelAnmChannel &channel = channels[index];
    channel.check();
    current = channel.anm;
    NNS_G3dRenderObjAddAnmObj(&model->render, current->obj);
    set_frame(0, false);
    prev_frame_store();
}

void ModelAnmWrapper::set_frame(s32 frame, bool loop)
{
    check();
    prev_frame_store();
    if (!frame_out_of_range(frame)) {
        current->obj->frame = frame;
        return;
    }
    current->obj->frame = loop ? 0 : last_frame();
}

void ModelAnmWrapper::set_frame_step(s32 step)
{
    frame_step = step;
}

void ModelAnmWrapper::resume()
{
    paused = false;
}

void ModelAnmWrapper::pause()
{
    paused = true;
}

void ModelAnmWrapper::hold_frame(s32 frame)
{
    set_frame_step(0);
    set_loop(false);
    set_frame(frame, false);
    prev_frame_store();
}

void ModelAnmWrapper::set_loop(bool loop)
{
    this->loop = loop;
}

/* Whether the last step passed `frame` */
bool ModelAnmWrapper::frame_passed(s32 frame)
{
    if (prev_frame <= this->frame()) {
        if (frame == this->frame() || (prev_frame < frame && frame < this->frame()))
            return true;
        return false;
    }
    return frame == 0;
}

bool ModelAnmWrapper::finished()
{
    if (!loop && frame() >= last_frame())
        return true;
    return false;
}

void ModelAnmWrapper::remove_anm()
{
    if (current != 0)
        NNS_G3dRenderObjRemoveAnmObj(&model->render, current->obj);
}

inline s32 ModelAnmWrapper::frame()
{
    check();
    return current->obj->frame;
}

inline s32 ModelAnmWrapper::last_frame()
{
    check();
    return NNS_G3dAnmObjGetNumFrame(current->obj) - FX32_ONE;
}

bool ModelAnmWrapper::frame_out_of_range(s32 frame)
{
    return frame < 0 || last_frame() < frame;
}

void ModelAnmWrapper::prev_frame_store()
{
    prev_frame = frame();
}

void ModelAnmWrapper::check()
{
}

ModelAnmChannel::ModelAnmChannel() : file(0), anm(0)
{
}

ModelAnmChannel::~ModelAnmChannel()
{
    release();
}

void ModelAnmChannel::build(ModelInstance *model, char *path)
{
    release();
    file = file_cache_acquire(path);
    anm = new ModelAnm;
    anm->file = (NNSG3dResFileHeader *)file->data;
    anm->res = (NNSG3dResAnmCommon *)NNS_G3dGetAnmByIdx(anm->file, 0);
    anm->obj =
        (NNSG3dAnmObj *)operator new[](NNS_G3dAnmObjCalcSizeRequired(anm->res, model->model_info));
    NNS_G3dAnmObjInit(anm->obj, anm->res, model->model_info, model->textures);
}

void ModelAnmChannel::release()
{
    if (anm == 0)
        return;
    operator delete[](anm->obj);
    delete anm;
    anm = 0;
    file_cache_release(&file);
}

void ModelAnmChannel::check()
{
}

template const ModelAnmChannel &HeapArray<ModelAnmChannel>::operator[](u32 i) const;
