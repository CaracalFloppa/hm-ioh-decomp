/* model.cpp: the 3D model instances: loading a model and its animations from files or buffers,
 * attaching animation slots, reset and free, and the model list with its Singleton<ModelList>
 * instances. */
#include "system/filesystem/File.hpp"
#include "system/render/model.hpp"

#include <nitro/fx/fx_mtx33.h>
#include <nitro/os/ARM9/cache.h>
#include <nitro/gx/g3imm.h>
#include <nitro/gx/g3x.h>
#include <nnsys/g3d/gecom.h>
#include <nnsys/g3d/glbstate.h>
#include <nnsys/g3d/sbc.h>
#include <nnsys/g3d/util.h>
#include <nnsys/g3d/binres/res_struct_accessor_anm.h>

#include "common/g3d_res_inline_old.hpp"
#include "common/heap.h"

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

// --------------------
// FUNCTIONS
// --------------------

ModelList::ModelList()
{
}

ModelList::~ModelList()
{
}

/* Reserve room for MODEL_LIST_CAPACITY instances. */
void ModelList::reserve()
{
    list.reserve(MODEL_LIST_CAPACITY);
}

void ModelList::clear()
{
    list.clear();
}

/* Append an instance. */
void ModelList::push(ModelInstance *instance)
{
    list.push_back(instance);
}

#include <nitro/itcm_begin.h>

/* The instance's bounding box, at its position and scaled by the model's boxPosScale, through the
 * geometry engine's box test (an empty triangle list first, with far-plane clipping and 1-dot
 * display on); a visible instance joins the list. */
bool ModelList::push_if_visible(ModelInstance *instance)
{
    GXBoxTestParam box;
    s32 in_view;

    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_PushMtx();
    G3_Translate(instance->position.x, instance->position.y, instance->position.z);
    G3_Scale(instance->model_info->info.boxPosScale, instance->model_info->info.boxPosScale,
             instance->model_info->info.boxPosScale);
    G3_PolygonAttr(GX_LIGHTMASK_0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 0,
                   GX_POLYGON_ATTR_MISC_FAR_CLIPPING | GX_POLYGON_ATTR_MISC_DISP_1DOT);
    G3_Begin(GX_BEGIN_TRIANGLES);
    G3_End();
    box.x = instance->model_info->info.boxX;
    box.y = instance->model_info->info.boxY;
    box.z = instance->model_info->info.boxZ;
    box.width = instance->model_info->info.boxW;
    box.height = instance->model_info->info.boxH;
    box.depth = instance->model_info->info.boxD;
    G3_BoxTest(&box);
    while (G3X_GetBoxTestResult(&in_view) != 0) {}
    if (in_view) {
        list.push_back(instance);
    }
    G3_PopMtx(1);
    return in_view != 0;
}

void ModelList::draw()
{
    u32 i;

    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    for (i = 0; i < list.size(); i++) {
        NNS_G3dGlbSetBaseRot(&list[i]->local_matrix);
        NNS_G3dGlbSetBaseTrans(&list[i]->position);
        NNS_G3dGlbSetBaseScale(&list[i]->scale);
        NNS_G3dGlbFlushVP();
        NNS_G3dDraw(&list[i]->render);
    }
    NNS_G3dGeFlushBuffer();
}

#include <nitro/itcm_end.h>

/* Clear the position, unit scale, identity matrix, no animation slots. */
void ModelInstance::reset()
{
    int i;

    position.x = 0;
    position.y = 0;
    position.z = 0;
    scale.x = FX32_ONE;
    scale.y = FX32_ONE;
    scale.z = FX32_ONE;
    MTX_Identity33_(&local_matrix);
    for (i = 0; i < MODEL_ANM_SLOTS; i++) {
        anm_slots[i] = 0;
    }
    unk_AC = 0;
    shares_buffer = false;
    anm_count = 0;
}

/* Load a model file into a new instance (NULL when the file does not open). */
ModelInstance *model_load_file(char *path)
{
    ModelInstance *model;

    model = new ("model.cpp(200)") ModelInstance;
    File file;
    file.open(path);
    if (file.is_closed()) {
        return 0;
    }
    model->buffer = (NNSG3dResFileHeader *)new ("model.cpp(210)") u8[file.length()];
    file.read(file.length(), model->buffer);
    DC_FlushRange(model->buffer, file.length());
    model->textures = NNS_G3dGetTex(model->buffer);
    NNS_G3dResDefaultSetup(model->buffer);
    model->model_info = res_mdl_by_idx(NNS_G3dGetMdlSet(model->buffer), 0);
    NNS_G3dRenderObjInit(&model->render, model->model_info);
    model->reset();
    return model;
}

/* Load a model, then (given a path) an animation file into its next slot. */
ModelInstance *model_attach_anm_file(char *model_path, char *anm_path)
{
    ModelInstance *model;

    model = model_load_file(model_path);
    if (anm_path == 0) {
        return model;
    }
    model->anm_slots[model->anm_count] = new ("model.cpp(266)") G3AnmSlot;
    File file;
    file.open(anm_path);
    model->anm_slots[model->anm_count]->file = new ("model.cpp(275)") u8[file.length()];
    file.read(file.length(), model->anm_slots[model->anm_count]->file);
    DC_FlushRange(model->anm_slots[model->anm_count]->file, file.length());
    model->anm_slots[model->anm_count]->res =
        (NNSG3dResAnmCommon *)NNS_G3dGetAnmByIdx(model->anm_slots[model->anm_count]->file, 0);
    model->anm_slots[model->anm_count]->anm = (NNSG3dAnmObj *)new ("model.cpp(281)")
        u8[NNS_G3dAnmObjCalcSizeRequired(model->anm_slots[model->anm_count]->res,
                                         model->model_info)];
    NNS_G3dAnmObjInit(model->anm_slots[model->anm_count]->anm,
                      model->anm_slots[model->anm_count]->res, model->model_info, model->textures);
    NNS_G3dRenderObjAddAnmObj(&model->render, model->anm_slots[model->anm_count]->anm);
    model->anm_count++;
    return model;
}

/* Load an animation file into a new buffer (NULL when it does not open). */
NNSG3dResFileHeader *model_load_anm_file(char *path)
{
    NNSG3dResFileHeader *buffer;
    File file;

    file.open(path);
    if (file.is_closed()) {
        return 0;
    }
    buffer = (NNSG3dResFileHeader *)new ("model.cpp(325)") u8[file.length()];
    file.read(file.length(), buffer);
    DC_FlushRange(buffer, file.length());
    NNS_G3dResDefaultSetup(buffer);
    return buffer;
}

/* A model instance over the model `block_index` of a loaded buffer. */
ModelInstance *model_create_from_buffer(NNSG3dResFileHeader *buffer, int block_index)
{
    ModelInstance *model;

    model = new ("model.cpp(352)") ModelInstance;
    model->buffer = buffer;
    model->textures = NNS_G3dGetTex(model->buffer);
    model->model_info = res_mdl_by_idx(NNS_G3dGetMdlSet(model->buffer), block_index);
    NNS_G3dRenderObjInit(&model->render, model->model_info);
    model->reset();
    return model;
}

/* The same after NNS_G3dResDefaultSetup on the buffer. */
ModelInstance *model_create_from_buffer_setup(NNSG3dResFileHeader *buffer, int block_index)
{
    ModelInstance *model;

    model = new ("model.cpp(392)") ModelInstance;
    model->buffer = buffer;
    model->textures = NNS_G3dGetTex(model->buffer);
    NNS_G3dResDefaultSetup(model->buffer);
    model->model_info = res_mdl_by_idx(NNS_G3dGetMdlSet(model->buffer), block_index);
    NNS_G3dRenderObjInit(&model->render, model->model_info);
    model->reset();
    return model;
}

/* Attach a loaded animation in the next slot (0 for a NULL animation). */
bool ModelInstance::add_anm(void *anm_res, ModelAnmKind kind)
{
    if (anm_res == 0) {
        return false;
    }
    anm_slots[anm_count] = new ("model.cpp(444)") G3AnmSlot;
    anm_slots[anm_count]->res = (NNSG3dResAnmCommon *)anm_res;
    anm_slots[anm_count]->anm = (NNSG3dAnmObj *)new ("model.cpp(447)")
        u8[NNS_G3dAnmObjCalcSizeRequired(anm_slots[anm_count]->res, model_info)];
    NNS_G3dAnmObjInit(anm_slots[anm_count]->anm, anm_slots[anm_count]->res, model_info, textures);
    NNS_G3dRenderObjAddAnmObj(&render, anm_slots[anm_count]->anm);
    anm_slots[anm_count]->kind = (unsigned short)kind;
    anm_slots[anm_count]->state = ANM_SLOT_STOPPED;
    anm_count++;
    return true;
}

/* The same in the slot `index`, which must be empty (what it held would be lost, not freed);
 * anm_count goes up here too. */
bool ModelInstance::set_anm_slot(void *anm_res, int index, ModelAnmKind kind)
{
    if (anm_res == 0) {
        return false;
    }
    anm_slots[index] = new ("model.cpp(493)") G3AnmSlot;
    anm_slots[index]->res = (NNSG3dResAnmCommon *)anm_res;
    anm_slots[index]->anm = (NNSG3dAnmObj *)new ("model.cpp(496)")
        u8[NNS_G3dAnmObjCalcSizeRequired(anm_slots[index]->res, model_info)];
    NNS_G3dAnmObjInit(anm_slots[index]->anm, anm_slots[index]->res, model_info, textures);
    NNS_G3dRenderObjAddAnmObj(&render, anm_slots[index]->anm);
    anm_slots[index]->kind = (unsigned short)kind;
    anm_slots[index]->state = ANM_SLOT_STOPPED;
    anm_count++;
    return true;
}

/* Re-create the render object and reset a copy of another instance (Map3d copies a placed model's
 * instance; the copy keeps its source's buffer), marking it as sharing that buffer. The caller
 * passes that buffer too; the copy's own field already holds it, so the body leaves it unread. */
void ModelInstance::reinit(NNSG3dResFileHeader *unused)
{
    NNS_G3dRenderObjInit(&render, model_info);
    reset();
    shares_buffer = true;
}

/* Release the model's texture VRAM and free its animation slots. The buffer and a slot's file stay:
 * the owner frees them. */
void ModelInstance::free()
{
    int i;

    NNS_G3dResDefaultRelease(buffer);
    for (i = 0; i < MODEL_ANM_SLOTS; i++) {
        if (anm_slots[i] != 0) {
            delete anm_slots[i]->anm;
            delete anm_slots[i];
        }
    }
}
