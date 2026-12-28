/* ActionPattern.cpp: NPC action patterns: load one pattern's step table from the pattern archive.
 *
 * The class (game/npcs/ActionPattern.hpp) has no data. */
#include "game/npcs/ActionPattern.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"

// --------------------
// CONSTANTS
// --------------------

/* One packed step in the action pattern file: x, z, facing, kind, param. */
#define ACTION_PATTERN_STEP_BYTES 14

// --------------------
// DATA
// --------------------

/* The pattern archive. */
static const char s_archive[] = "rom/schedule/action_pattern.xbb";

// --------------------
// FUNCTIONS
// --------------------

/* Nothing to set up or release. */
ActionPattern::ActionPattern()
{
}

ActionPattern::~ActionPattern()
{
}

/* Copy pattern `index` out of the archive and unpack its 0xE-byte records into a
 * heap table of 0x10-byte steps. */
void ActionPattern::load(int index, ActionPatternTable *pattern)
{
    File file;
    const XbbFile *table;
    char *bytes;
    int off;
    int size, i;
    const u8 *src;

    table = static_cast<const XbbFile *>(file.load_all(s_archive));
    XbbTable h(table);
    src = static_cast<const u8 *>(h.data_at(index));
    size = h.size_at(index);
    bytes = new ("ActionPattern.cpp(46)") char[size];
    MI_CpuCopy8(src, bytes, size);
    off = 0;
    MI_CpuCopy8(bytes, pattern, 1);
    off++;
    pattern->steps = new ("ActionPattern.cpp(55)") ActionPatternStep[pattern->count];
    for (i = 0; i < pattern->count; i++) {
        ActionPatternStep *step = &pattern->steps[i];
        MI_CpuCopy8(&bytes[off], &step->x, 4);
        MI_CpuCopy8(&bytes[off + 4], &step->z, 4);
        MI_CpuCopy8(&bytes[off + 8], &step->facing, 1);
        MI_CpuCopy8(&bytes[off + 9], &step->kind, 1);
        MI_CpuCopy8(&bytes[off + 0xa], &step->param, 4);
        off += ACTION_PATTERN_STEP_BYTES;
    }
    delete[] bytes;
    delete[] reinterpret_cast<const u8 *>(table);
}
