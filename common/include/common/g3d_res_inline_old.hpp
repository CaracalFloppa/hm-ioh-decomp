/* g3d_res_inline_old.hpp: the res_struct_accessor_inline.h accessors as the older NitroSystem G3D
 * the game uses has them: the same bodies without the NULL and range checks of those in vendor/.
 * Used by NNS_G3dGetResDataByName.cpp and NNS_G3dGetResDictIdxByName.cpp in src/lib/nns/ and by
 * src/system/render/model.cpp. From ntrtwl/NitroSystem, less the checks (NOTICE.md). */
#ifndef IOH_G3D_RES_INLINE_OLD_HPP
#define IOH_G3D_RES_INLINE_OLD_HPP

#include <nnsys/g3d/binres/res_struct_accessor.h>

/* The older NNS_G3dGetResNameByIdx. */
static inline const NNSG3dResName *res_name_by_idx(const NNSG3dResDict *dict, u32 idx)
{
    const NNSG3dResDictEntryHeader *hdr =
        (const NNSG3dResDictEntryHeader *)((const u8 *)dict + dict->ofsEntry);
    return (const NNSG3dResName *)((const u8 *)hdr + hdr->ofsName + sizeof(NNSG3dResName) * idx);
}

/* The older NNS_G3dGetResDataByIdx. */
static inline u8 *res_data_by_idx(const NNSG3dResDict *dict, u32 idx)
{
    NNSG3dResDictEntryHeader *hdr = (NNSG3dResDictEntryHeader *)((u8 *)dict + dict->ofsEntry);
    return &hdr->data[0] + hdr->sizeUnit * idx;
}

/* The older NNS_G3dGetMdlByIdx. */
static inline NNSG3dResMdl *res_mdl_by_idx(const NNSG3dResMdlSet *mdlSet, u32 idx)
{
    NNSG3dResDictMdlSetData *data = (NNSG3dResDictMdlSetData *)res_data_by_idx(&mdlSet->dict, idx);
    return (NNSG3dResMdl *)((u8 *)mdlSet + data->offset);
}

/* The older NNS_G3dGetMat. */
static inline NNSG3dResMat *res_mat(const NNSG3dResMdl *mdl)
{
    return (NNSG3dResMat *)((u8 *)mdl + mdl->ofsMat);
}

/* The older NNS_G3dGetMatDataByIdx. */
static inline NNSG3dResMatData *res_mat_data_by_idx(const NNSG3dResMat *mat, u32 idx)
{
    NNSG3dResDictMatData *data = (NNSG3dResDictMatData *)res_data_by_idx(&mat->dict, idx);
    return (NNSG3dResMatData *)((u8 *)mat + data->offset);
}

/* The older NNS_G3dGetMatIdxByName. */
static inline int res_mat_idx_by_name(const NNSG3dResMat *mat, const NNSG3dResName *name)
{
    return NNS_G3dGetResDictIdxByName(&mat->dict, name);
}

#endif
