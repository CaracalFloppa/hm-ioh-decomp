/* Model instance / animation-slot / model-list runtime.
 *
 * A model instance is a G3 render object, the NNS model handle and four animation slots.
 * `ModelList::instance()` owns a vector of instances; the main loop draws them through
 * ModelList::draw. */
#ifndef IOH_MODEL_H
#define IOH_MODEL_H

#include <nitro/fx/fx.h>
#include <nnsys/g3d/binres/res_struct.h>
#include <nnsys/g3d/kernel.h>
#include <vector>

#include "common/singleton.h"
#include "common/types.h"

#define MODEL_ALPHA_OPAQUE 31 /* a model's polygon alpha (NNS_G3dMdlSetMdlAlpha): 0 (clear) .. 31 */

/* An animation's kind (ModelInstance::add_anm / set_anm_slot's `kind`), by the map files that hold
 * each: .NSBCA and the objects' .cha, .NSBTA and .txa, .NSBMA and .mta, the objects' .wna
 * (Map3d::models_load / objects_load). */
enum ModelAnmKind {
    MODEL_ANM_CHA,
    MODEL_ANM_TXA,
    MODEL_ANM_MTA,
    MODEL_ANM_WNA,
};

/* G3AnmSlot::state: how Map3d's object update plays the slot. */
enum AnmSlotState {
    ANM_SLOT_STOPPED,  /* not advanced: the day-phase windows and lights set its frame */
    ANM_SLOT_LOOP,     /* advanced a frame each update, from the start again at the end */
    ANM_SLOT_HOLD_END, /* advanced a frame each update, held on its last frame */
};

/* One animation slot. `res` is the loaded animation resource, `anm` the NNS animation object
 * created from it. */
struct G3AnmSlot {
    u8 *file;                /* the animation file (model_attach_anm_file) */
    NNSG3dResAnmCommon *res; /* NNS_G3dGetAnmByIdx(file, 0) */
    NNSG3dAnmObj *anm;       /* NNS_G3dAnmObjInit's object over `res` */
    u16 kind;                /* a ModelAnmKind; no reader */
    u16 state;               /* an AnmSlotState */
};

#define MODEL_ANM_SLOTS 4 /* a model's animation slots (add_anm, set_anm_slot) */

/* One placed model: its render object, file, textures and animations. */
struct ModelInstance {
    void reset();
    bool add_anm(void *anm_res, ModelAnmKind kind);
    /* `index` is below MODEL_ANM_SLOTS; a map object's slots are Map3dObjectSlots. */
    bool set_anm_slot(void *anm_res, int index, ModelAnmKind kind);
    void reinit(NNSG3dResFileHeader *unused);
    void free();
    char *first_node_name(); /* inline, map3d.cpp: the map object the model stands for */

    NNSG3dRenderObj render;
    NNSG3dResFileHeader *buffer; /* the loaded model file */
    NNSG3dResMdl *model_info;    /* the model in the file's NNSG3dResMdlSet */
    NNSG3dResTex *textures;      /* NNS_G3dGetTex result */
    G3AnmSlot *anm_slots[MODEL_ANM_SLOTS];
    VecFx32 position;
    VecFx32 scale; /* 0x1000 = 1.0 */
    MtxFx33 local_matrix;
    u8 unk_AC;
    /* a copy using another instance's buffer: Map3d frees the buffer only when false */
    bool shares_buffer;
    u8 anm_count;
    u8 unk_AF; /* no code names it; a copy of the instance copies it */
};

/* The instances ModelList::reserve makes room for. */
#define MODEL_LIST_CAPACITY 128

/* The model list, a Singleton (ModelList::instance()) holding the instances the frame draws.
 * It is built at startup; the scene renders push their instances, draw the list and clear it. */
struct ModelList : Singleton<ModelList> {
    ModelList();
    virtual ~ModelList();
    void reserve();
    void clear();
    void push(ModelInstance *instance);
    /* Box-test the instance against the view volume (its position, the model's box scaled by
     * boxPosScale) and append it when it is visible; returns whether it is. */
    bool push_if_visible(ModelInstance *instance);
    /* Draw every instance: the global base rotation, translation and scale from each, then its
     * render object; then flush the geometry buffer. */
    void draw();

    std::vector<ModelInstance *> list; /* reserved to MODEL_LIST_CAPACITY */
};

ModelInstance *model_attach_anm_file(char *model_path, char *anm_path);
ModelInstance *model_load_file(char *path);

NNSG3dResFileHeader *model_load_anm_file(char *path);
ModelInstance *model_create_from_buffer(NNSG3dResFileHeader *buffer, int block_index);
ModelInstance *model_create_from_buffer_setup(NNSG3dResFileHeader *buffer, int block_index);

IOH_CHECK_OFFSET(G3AnmSlot, res, 0x04);
IOH_CHECK_OFFSET(G3AnmSlot, anm, 0x08);
IOH_CHECK_OFFSET(G3AnmSlot, kind, 0x0C);
IOH_CHECK_OFFSET(G3AnmSlot, state, 0x0E);
IOH_CHECK_SIZE(G3AnmSlot, 0x10);

IOH_CHECK_OFFSET(ModelInstance, buffer, 0x54);
IOH_CHECK_OFFSET(ModelInstance, model_info, 0x58);
IOH_CHECK_OFFSET(ModelInstance, textures, 0x5C);
IOH_CHECK_OFFSET(ModelInstance, anm_slots, 0x60);
IOH_CHECK_OFFSET(ModelInstance, position, 0x70);
IOH_CHECK_OFFSET(ModelInstance, scale, 0x7C);
IOH_CHECK_OFFSET(ModelInstance, local_matrix, 0x88);
IOH_CHECK_OFFSET(ModelInstance, anm_count, 0xAE);
IOH_CHECK_SIZE(ModelInstance, 0xB0);

IOH_CHECK_OFFSET(ModelList, list, 0x04);
IOH_CHECK_SIZE(ModelList, 0x10);

#endif /* IOH_MODEL_H */
