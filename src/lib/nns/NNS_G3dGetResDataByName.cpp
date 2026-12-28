/* NitroSystem G3D binres/res_struct_accessor.c, NNS_G3dGetResDataByName, as the older G3D IoH links: no NULL `name`
 * check, and its NNS_G3dGetResNameByIdx and NNS_G3dGetResDataByIdx inlines have no NULL or range check. The rest of
 * the file (NNS_G3dGetMdlSet, NNS_G3dGetTex) is the current version: src/lib/nns/g3d/binres/res_struct_accessor.c. */
#include <nnsys/g3d/binres/res_struct_accessor.h>
#include "common/g3d_res_inline_old.hpp"

extern "C" void *NNS_G3dGetResDataByName(const NNSG3dResDict *dict, const NNSG3dResName *name)
{
    if (dict->numEntry < 16) {
        u32 idx;
        const NNSG3dResName *n;
        u32 word0 = name->val[0];
        u32 word1 = name->val[1];
        u32 word2 = name->val[2];
        u32 word3 = name->val[3];

        for (idx = 0; idx < dict->numEntry; ++idx) {
            n = res_name_by_idx(dict, idx);
            if (n->val[0] == word0 && n->val[1] == word1 && n->val[2] == word2 &&
                n->val[3] == word3) {
                return res_data_by_idx(dict, idx);
            }
        }
    } else {
        const NNSG3dResName *n;
        const NNSG3dResDictTreeNode *treeBase;
        const NNSG3dResDictTreeNode *p, *x;

        treeBase = &dict->node[0];
        p = treeBase;

        if (p->idxLeft != 0) {
            x = treeBase + p->idxLeft;
            while (p->refBit > x->refBit) {
                p = x;
                x = treeBase +
                    *(&x->idxLeft + ((name->val[x->refBit >> 5] >> (x->refBit & 31)) & 1));
            }

            n = res_name_by_idx(dict, x->idxEntry);

            if (n->val[0] == name->val[0] && n->val[1] == name->val[1] &&
                n->val[2] == name->val[2] && n->val[3] == name->val[3]) {
                return res_data_by_idx(dict, x->idxEntry);
            }
        }
    }
    return NULL;
}
