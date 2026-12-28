// host-test: src/system/filesystem/File.cpp src/system/filesystem/resource_bank.cpp
// host-test: src/system/filesystem/file_cache.cpp src/system/filesystem/XbbArcManager.cpp
// host-test: src/system/filesystem/xbb_arc_entry.cpp src/system/filesystem/xbb_table.cpp
// host-test: src/system/filesystem/xbb_name_hash.cpp src/system/objects/ManageList.cpp
/* files.cpp: File, the resource banks, the segment cache, the named containers and the XBB archive reader
 * (docs/systems/files-and-archives.md), over files held in memory. */
#include "game_heap.hpp"
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstring>

#include <nitro/fs/file.h>
#include <nitro/os/ARM9/cache.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/File.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/filesystem/file_cache.hpp"
#include "system/filesystem/resource_bank.hpp"
#include "system/filesystem/xbb_arc_entry.hpp"
#include "system/filesystem/xbb_table.hpp"
#include "system/filesystem/xbb_name_hash.hpp"

extern FileCache g_file_cache;

namespace {

/* The cartridge's files, as the test lays them out. */
struct HostFile {
    const char *path;
    const unsigned char *bytes;
    long size;
};

/* A bank of three segments: the count, the offsets, then "AAAA", "BBBBBBB", "CC" (the last runs to the end). */
const unsigned char bank3[] = {3, 0, 0, 0, 16, 0, 0, 0, 20, 0, 0, 0, 27, 0, 0, 0,
                               'A', 'A', 'A', 'A', 'B', 'B', 'B', 'B', 'B', 'B', 'B', 'C', 'C'};
const unsigned char bank1[] = {1, 0, 0, 0, 8, 0, 0, 0, 'O', 'N', 'L', 'Y', '!'};
const unsigned char text_a[] = "first file";
const unsigned char text_b[] = "second";

HostFile g_files[] = {
    {"rom/bank3.bin", bank3, sizeof(bank3)},
    {"rom/bank1.bin", bank1, sizeof(bank1)},
    {"rom/a.bin", text_a, sizeof(text_a)},
    {"rom/b.bin", text_b, sizeof(text_b)},
};
const int FILE_COUNT = sizeof(g_files) / sizeof(g_files[0]);
int g_opens;

int find_file(const char *path)
{
    for (int i = 0; i < FILE_COUNT; i++)
        if (std::strcmp(g_files[i].path, path) == 0)
            return i;
    return -1;
}

} // namespace

/* The cartridge's file system as the test lays it out: file i of g_files is the ROM image from FILE_SPAN * i, its
 * own_id i, held in the FSFile fields that the SDK's inline functions read (the status bits, top, bottom, pos). */
namespace {
const u32 FILE_SPAN = 0x1000;

const HostFile &file_of(const FSFile *f)
{
    return g_files[f->prop.file.own_id];
}
} // namespace

extern "C" {
void FS_Init(u32) {}
u32 FS_TryLoadTable(void *, u32) { return 0; }
void DC_FlushRange(const void *, u32) {}

BOOL FS_ConvertPathToFileID(FSFileID *id, const char *path)
{
    id->arc = 0;
    id->file_id = (u32)find_file(path);
    return find_file(path) >= 0;
}

void FS_InitFile(FSFile *f) { std::memset(f, 0, sizeof(*f)); }

BOOL FS_OpenFileFast(FSFile *f, FSFileID id)
{
    if ((s32)id.file_id < 0 || (s32)id.file_id >= FILE_COUNT)
        return 0;
    g_opens++;
    f->stat |= FS_FILE_STATUS_IS_FILE;
    f->prop.file.own_id = id.file_id;
    f->prop.file.top = FILE_SPAN * id.file_id;
    f->prop.file.bottom = f->prop.file.top + (u32)g_files[id.file_id].size;
    f->prop.file.pos = f->prop.file.top;
    return 1;
}

BOOL FS_OpenFile(FSFile *f, const char *path)
{
    FSFileID id;
    FS_ConvertPathToFileID(&id, path);
    return FS_OpenFileFast(f, id);
}

BOOL FS_CloseFile(FSFile *f)
{
    f->stat &= ~(u32)FS_FILE_STATUS_IS_FILE;
    return 1;
}

BOOL FS_SeekFile(FSFile *f, s32 offset, FSSeekFileMode origin)
{
    s32 base = origin == FS_SEEK_SET ? 0 : origin == FS_SEEK_CUR ? (s32)FS_GetPosition(f) : (s32)FS_GetLength(f);
    if (base + offset < 0 || base + offset > (s32)FS_GetLength(f))
        return 0;
    f->prop.file.pos = f->prop.file.top + (u32)(base + offset);
    return 1;
}

s32 FS_ReadFile(FSFile *f, void *dst, s32 len)
{
    s32 left = (s32)(f->prop.file.bottom - f->prop.file.pos);
    s32 n = len < left ? len : left;
    std::memcpy(dst, file_of(f).bytes + FS_GetPosition(f), n);
    f->prop.file.pos += (u32)n;
    return n;
}

s32 FS_ReadFileAsync(FSFile *f, void *dst, s32 len)
{
    f->stat |= FS_FILE_STATUS_BUSY;
    return FS_ReadFile(f, dst, len);
}
}

namespace {

void test_file()
{
    File file;
    char buf[16] = {};
    CHECK(file.is_closed() && !file.close()); // nothing open: close reports false
    CHECK(!file.read(4, buf));                // a closed file reads nothing
    CHECK(!file.open("rom/missing.bin") && file.is_closed());
    CHECK(file.open("rom/a.bin") && file.length() == sizeof(text_a));
    CHECK(file.seek(6, FS_SEEK_SET) && file.read(4, buf) && std::memcmp(buf, "file", 4) == 0);
    CHECK(file.seek_top() && file.read(16, buf)); // a short read (11 of 16) still succeeds
    CHECK(file.read_async(1, buf) && file.is_busy());
    CHECK(file.open("rom/b.bin") && file.length() == sizeof(text_b)); // reopening closes the first file
    CHECK(file.close() && file.is_closed());

    u32 len = 0;
    char *all = static_cast<char *>(file.load_all("rom/a.bin", &len));
    CHECK(len == sizeof(text_a) && std::strcmp(all, "first file") == 0);
    delete[] all;

    // A missing file: load_all does not check the open, so it hands back an empty block and a length of 0.
    len = 99;
    void *none = file.load_all("rom/missing.bin", &len);
    CHECK(none != 0 && len == 0);
    delete[] static_cast<u8 *>(none);
}

void test_resource_bank()
{
    ResourceBank bank("rom/bank3.bin");
    char buf[8] = {};
    CHECK(bank.segment_count() == 3 && bank.valid(2) && !bank.valid(3));
    CHECK(bank.offset(0) == 16 && bank.offset(2) == 27);
    CHECK(bank.size(0) == 4 && bank.size(1) == 7 && bank.size(2) == 2); // the last runs to the end of the file

    // read copies at most maxlen bytes of the segment.
    bank.read(1, 3, buf);
    CHECK(std::memcmp(buf, "BBB\0", 4) == 0);
    bank.read(2, 8, buf);
    CHECK(std::memcmp(buf, "CCB", 3) == 0);

    // Every query opens the file again: nothing but the id and the count stays in memory.
    int opens = g_opens;
    bank.size(1);
    bank.offset(1);
    CHECK(g_opens == opens + 2);

    ResourceBank one("rom/bank1.bin");
    CHECK(one.segment_count() == 1 && one.size(0) == 5);
}

void test_segment_cache()
{
    XbbArcManager cache("rom/bank3.bin");
    CHECK(std::strcmp(cache.path, "rom/bank3.bin") == 0);

    // A segment loads once; later requests return the same buffer without a read.
    void *b = cache.segment(1);
    int opens = g_opens;
    CHECK(cache.segment(1) == b && g_opens == opens && std::memcmp(b, "BBBBBBB", 7) == 0);
    CHECK(cache.count == 1);

    // entry() counts a holder on a loaded segment; a new one starts with one holder.
    XbbArcEntry *e1 = cache.entry(1);
    CHECK(e1->segment_get() == b && e1->refcount == 2);
    XbbArcEntry *e0 = cache.entry(0);
    CHECK(e0->refcount == 1 && e0->key_get() == 1 && cache.count == 2);

    // The last release marks the entry for removal; a retain before the sweep keeps it.
    e0->release();
    CHECK(e0->active_get() == 0);
    e0->retain();
    CHECK(e0->active_get() == 1 && e0->refcount == 1);
    e0->release();
    e0->release(); // no holders left: a further release does nothing
    CHECK(e0->refcount == 0);
    cache.remove_inactive();
    CHECK(cache.count == 1);
    CHECK(cache.segment(0) != 0 && cache.count == 2); // loaded again on the next request
}

void test_containers()
{
    file_cache_reset();
    CachedFile *a = file_cache_acquire("rom/a.bin");
    CachedFile *b = file_cache_acquire("rom/b.bin");
    CHECK(a == g_file_cache.begin() && b == a + 1);
    CHECK(file_cache_acquire("rom/a.bin") == a && a->users == 2);

    // The last holder unloads the file.
    CachedFile *slot = a;
    file_cache_release(&slot);
    CHECK(slot == 0 && a->is_loaded());
    slot = a;
    file_cache_release(&slot);
    CHECK(!a->is_loaded());

    // The first free entry takes the file before the later entries are checked: b loads a second time.
    CachedFile *b2 = file_cache_acquire("rom/b.bin");
    CHECK(b2 == a && b2 != b && b->users == 1 && b2->users == 1);

    file_cache_unload_all();
    CHECK(!a->is_loaded() && !b->is_loaded());
    file_cache_reset();
    CHECK(a->users == 0 && a->name[0] == 0);
}

/* An archive of three members, in either lookup layout: the header, the entries, the pairs (read in types 0
 * and 1 only), then the names and the data. */
const u32 PAIRS_AT = sizeof(XbbFile) + 3 * sizeof(XbbFileEntry);
const u32 NAMES_AT = PAIRS_AT + 3 * sizeof(XbbFilePair);
const u32 DATA_AT = NAMES_AT + 3 * 8;

XbbFile *build_archive(unsigned char *buf, u32 type)
{
    static const char *names[3] = {"rod", "shop", "fish"};
    XbbFile *t = reinterpret_cast<XbbFile *>(buf);
    std::memcpy(t->magic, "XBB\1", 4);
    t->count = 3;
    t->type = type;
    t->hash_seed = 0x12345678;
    for (int i = 0; i < 3; i++) {
        std::strcpy(reinterpret_cast<char *>(buf + NAMES_AT + 8 * i), names[i]);
        std::memcpy(buf + DATA_AT + 4 * i, names[i], 3);
        t->entries[i].data_offset = DATA_AT + 4 * i;
        t->entries[i].data_size = 3;
        t->entries[i].name_offset = i == 2 ? 0 : NAMES_AT + 8 * i;
        t->entries[i].key = xbb_name_hash(names[i], t->hash_seed);
    }
    // The pairs sorted by key: shop 0x6d64e106, rod 0xaa29c6ca, fish 0xde0fd328.
    XbbFilePair *pairs = reinterpret_cast<XbbFilePair *>(buf + PAIRS_AT);
    pairs[0] = {t->entries[1].key, 1};
    pairs[1] = {t->entries[0].key, 0};
    pairs[2] = {t->entries[2].key, 2};
    return t;
}

void test_archives()
{
    // The name hash, worked by hand.
    CHECK(xbb_name_hash("A", 0) == 0x82);
    CHECK(xbb_name_hash("rod", 0x12345678) == 0xaa29c6ca);
    CHECK(xbb_name_hash("cook01_00.NCBR", 0) == 0xb9dc6a25);
    CHECK(xbb_name_hash("", 7) == 0);

    for (u32 type = 0; type < 4; type++) {
        alignas(4) static unsigned char buf[DATA_AT + 12];
        std::memset(buf, 0, sizeof(buf));
        XbbTable h(build_archive(buf, type));
        CHECK(h.index_by_name("rod") == 0 && h.index_by_name("shop") == 1 && h.index_by_name("fish") == 2);
        CHECK(std::memcmp(h.data_by_name("shop"), "sho", 3) == 0 && h.size_by_name("fish") == 3);
        CHECK(std::strcmp(h.name_at(1), "shop") == 0 && h.name_at(2) == 0); // name offset 0: no name
        // A name that is not there: index -1, which every accessor treats as out of range.
        CHECK(h.index_by_name("nope") == -1 && h.data_by_name("nope") == 0 && h.size_by_name("nope") == 0);
        CHECK(h.data_at(3) == 0 && h.name_at(-1) == 0);
        CHECK((h.pair_array() != 0) == (type < 2));
    }
}

} // namespace

int main()
{
    test_file();
    test_resource_bank();
    test_segment_cache();
    test_containers();
    test_archives();
    return host_check_report("files");
}
