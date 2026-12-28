/* BuildSchedule.cpp: the building schedule: the class BuildSchedule
 * (game/development/BuildSchedule.hpp), its constructor, destructor, load and free. */
#include "game/development/BuildSchedule.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A condition in the file: its type (a word), its operator (a byte) and the value to compare with
 * (a word). */
#define BUILD_CONDITION_FILE_SIZE 9

// --------------------
// DATA
// --------------------

/* The schedule archive load reads. */
static const char s_build_path[] = "rom/schedule/build/build.xbb";

// --------------------
// FUNCTIONS
// --------------------

BuildSchedule::BuildSchedule()
{
    entries = 0;
}

BuildSchedule::~BuildSchedule()
{
    free();
}

/* Read the 15 entries out of the archive's first table: per entry and list, a count byte
 * and that many 9-byte items (type, comparison, value), each list in its own new[]. */
void BuildSchedule::load()
{
    const XbbFile *raw;
    const u8 *data;
    int pos;
    s32 i;

    entries = new ("BuildSchedule.cpp(78)") BuildScheduleEntry[BUILD_SLOT_COUNT];
    MI_CpuFill8(entries, 0, sizeof(BuildScheduleEntry) * BUILD_SLOT_COUNT);
    File file;
    raw = static_cast<const XbbFile *>(file.load_all(s_build_path));
    XbbTable handle(raw);
    data = static_cast<const u8 *>(handle.data_at(0));
    handle.size_at(0); /* the size is not checked */
    pos = 0;
    for (i = 0; i < BUILD_SLOT_COUNT; i++) {
        /* The counts are signed: a list of more than 127 items reads as negative, loads nothing
         * and leaves pos short, so the rest of the file is misread (and the list tests pass on a
         * negative count). */
        MI_CpuCopy8(&data[pos], &entries[i].count[BUILD_LIST_BUILD], 1);
        pos++;
        if (entries[i].count[BUILD_LIST_BUILD] > 0) {
            entries[i].list[BUILD_LIST_BUILD] =
                new ("BuildSchedule.cpp(104)") BuildCondition[entries[i].count[BUILD_LIST_BUILD]];
            for (int j = 0; j < entries[i].count[BUILD_LIST_BUILD]; j++) {
                /* The file's type is a word: its upper bytes fall on `op`, which is copied next,
                 * and on the padding. */
                MI_CpuCopy8(&data[pos], &entries[i].list[BUILD_LIST_BUILD][j].type, 4);
                MI_CpuCopy8(&data[pos + 4], &entries[i].list[BUILD_LIST_BUILD][j].op, 1);
                MI_CpuCopy8(&data[pos + 5], &entries[i].list[BUILD_LIST_BUILD][j].compare_value, 4);
                pos += BUILD_CONDITION_FILE_SIZE;
            }
        }
        MI_CpuCopy8(&data[pos], &entries[i].count[BUILD_LIST_REMODEL], 1);
        pos++;
        if (entries[i].count[BUILD_LIST_REMODEL] > 0) {
            entries[i].list[BUILD_LIST_REMODEL] =
                new ("BuildSchedule.cpp(115)") BuildCondition[entries[i].count[BUILD_LIST_REMODEL]];
            for (int j = 0; j < entries[i].count[BUILD_LIST_REMODEL]; j++) {
                MI_CpuCopy8(&data[pos], &entries[i].list[BUILD_LIST_REMODEL][j].type, 4);
                MI_CpuCopy8(&data[pos + 4], &entries[i].list[BUILD_LIST_REMODEL][j].op, 1);
                MI_CpuCopy8(&data[pos + 5], &entries[i].list[BUILD_LIST_REMODEL][j].compare_value,
                            4);
                pos += BUILD_CONDITION_FILE_SIZE;
            }
        }
        MI_CpuCopy8(&data[pos], &entries[i].count[BUILD_LIST_REMODEL_2], 1);
        pos++;
        if (entries[i].count[BUILD_LIST_REMODEL_2] > 0) {
            entries[i].list[BUILD_LIST_REMODEL_2] = new ("BuildSchedule.cpp(126)")
                BuildCondition[entries[i].count[BUILD_LIST_REMODEL_2]];
            for (int j = 0; j < entries[i].count[BUILD_LIST_REMODEL_2]; j++) {
                MI_CpuCopy8(&data[pos], &entries[i].list[BUILD_LIST_REMODEL_2][j].type, 4);
                MI_CpuCopy8(&data[pos + 4], &entries[i].list[BUILD_LIST_REMODEL_2][j].op, 1);
                MI_CpuCopy8(&data[pos + 5], &entries[i].list[BUILD_LIST_REMODEL_2][j].compare_value,
                            4);
                pos += BUILD_CONDITION_FILE_SIZE;
            }
        }
    }
    delete[] reinterpret_cast<const u8 *>(raw);
}

void BuildSchedule::free()
{
    int i;

    if (entries == 0)
        return;
    for (i = 0; i < BUILD_SLOT_COUNT; i++) {
        if (entries[i].list[BUILD_LIST_BUILD] != 0) {
            delete[] entries[i].list[BUILD_LIST_BUILD];
            entries[i].list[BUILD_LIST_BUILD] = 0;
        }
        if (entries[i].list[BUILD_LIST_REMODEL] != 0) {
            delete[] entries[i].list[BUILD_LIST_REMODEL];
            entries[i].list[BUILD_LIST_REMODEL] = 0;
        }
        if (entries[i].list[BUILD_LIST_REMODEL_2] != 0) {
            delete[] entries[i].list[BUILD_LIST_REMODEL_2];
            entries[i].list[BUILD_LIST_REMODEL_2] = 0;
        }
    }
    delete[] entries;
    entries = 0;
}
