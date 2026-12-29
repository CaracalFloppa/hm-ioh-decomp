/* The game's sound layer over the NitroSystem sound library (NNS_Snd*): the sound archive
 * rom/sound/sound_data.sdat, a 0x50000-byte sound heap, sixteen sequence handles (the voices) and
 * one stream handle. Voices 0..15 are the game's sequence slots (voice 0 is the music, whose number
 * the script reads back; the script's sound effects play on voice 2). */
#include "system/sound/sound.hpp"

#include <nnsys/snd/heap.h>
#include <nnsys/snd/main.h>
#include <nnsys/snd/player.h>
#include <nnsys/snd/sndarc.h>
#include <nnsys/snd/sndarc_loader.h>
#include <nnsys/snd/sndarc_player.h>
#include <nnsys/snd/sndarc_stream.h>

#include "common/sound_labels.hpp"

// --------------------
// CONSTANTS
// --------------------

#define SOUND_VOICE_COUNT 16
#define SOUND_HEAP_SIZE 0x50000

// --------------------
// TYPES
// --------------------

/* The stream player's state, the music's number and the sound heap. */
struct SoundContext {
    const NNSSndArcStrmInfo
        *stream_info; /* a stream's INFO entry (sound_stream_start); nothing reads it */
    const NNSSndArcStrmPlayerInfo *stream_player_info; /* its stream player's INFO entry */
    u32 unk_008;                                       /* no code touches it */
    int current_music;                                 /* what voice 0 (or stream player 0) plays */
    NNSSndStrmHandle stream_handle;
    int heap_level; /* NNS_SndHeapSaveState's level, 0 / -1: none */
    NNSSndHeapHandle heap;
};

// --------------------
// DATA
// --------------------

static SoundContext sound_context;
static NNSSndHandle sound_voice_handles[SOUND_VOICE_COUNT];
static NNSSndArc sound_archive;
static u8 sound_heap_arena[SOUND_HEAP_SIZE];

// --------------------
// FUNCTIONS
// --------------------

/* Start the sound library and make the sound heap out of the arena. */
void sound_system_init(void)
{
    NNS_SndInit();
    sound_context.heap = NNS_SndHeapCreate(sound_heap_arena, SOUND_HEAP_SIZE);
    sound_context.heap_level = 0;
    sound_context.current_music = 0;
}

/* The library's once-a-frame update; the scenes' frame resets call it. */
void sound_update(void)
{
    NNS_SndMain();
}

/* Open the sound archive at `path` on the sound heap and set its players up: TRUE when they are. */
bool sound_archive_open(const char *path)
{
    NNS_SndArcInit(&sound_archive, path, sound_context.heap, FALSE);
    if (NNS_SndArcPlayerSetup(sound_context.heap) == FALSE)
        return false;
    NNS_SndArcGetPlayerInfo(0);
    NNS_SndArcGetPlayerInfo(1);
    return true;
}

void sound_voices_clear(void)
{
    int i;
    for (i = 0; i < SOUND_VOICE_COUNT; i++)
        NNS_SndHandleInit(&sound_voice_handles[i]);
}

/* Whether voice `voice` holds a playing sequence. */
bool sound_voice_is_used(SoundVoice voice)
{
    return NNS_SndHandleIsValid(&sound_voice_handles[voice]) != FALSE;
}

void sound_set_master_volume(int volume)
{
    NNS_SndSetMasterVolume(volume);
}

/* Load sequence `seqNo` (with its banks and wave archives) into the sound heap. */
bool sound_load_sequence(int seqNo)
{
    return NNS_SndArcLoadSeq(seqNo, sound_context.heap) != FALSE;
}

/* Load the archive's group `groupNo` into the sound heap. */
bool sound_load_group(int groupNo)
{
    return NNS_SndArcLoadGroup(groupNo, sound_context.heap) != FALSE;
}

/* Play sequence `seqNo` on voice `voice` (voice 0 records it as the music). */
bool sound_play(int seqNo, SoundVoice voice)
{
    if (voice >= SOUND_VOICE_COUNT)
        return false;
    if (voice == SOUND_VOICE_BGM)
        sound_context.current_music = seqNo;
    if (NNS_SndArcPlayerStartSeq(&sound_voice_handles[voice], seqNo) == FALSE)
        return false;
    return true;
}

/* Stop voice `voice` over `fade_frames` frames. */
void sound_stop_sequence(int fade_frames, SoundVoice voice)
{
    if (voice >= SOUND_VOICE_COUNT)
        return;
    if (voice == SOUND_VOICE_BGM)
        sound_context.current_music = 0;
    NNS_SndPlayerStopSeq(&sound_voice_handles[voice], fade_frames);
}

/* Remember the sound heap's level (what is loaded now). */
void sound_heap_save_state(void)
{
    sound_context.heap_level = NNS_SndHeapSaveState(sound_context.heap);
}

/* Free what was loaded after the remembered level. */
void sound_heap_restore_state(void)
{
    if (sound_context.heap_level == 0 || sound_context.heap_level == -1)
        return;
    NNS_SndHeapLoadState(sound_context.heap, sound_context.heap_level);
}

/* Go back to heap level `level` and remember it. */
void sound_heap_set_state(int level)
{
    if (sound_context.heap_level == 0 || sound_context.heap_level == -1)
        return;
    NNS_SndHeapLoadState(sound_context.heap, level);
    sound_context.heap_level = level;
}

/* Start the archive's stream players on the sound heap. */
void sound_stream_setup_player(void)
{
    NNS_SndArcStrmInit(0, sound_context.heap);
}

void sound_stream_handle_reset(void)
{
    NNS_SndStrmHandleInit(&sound_context.stream_handle);
}

/* Start stream `strmNo` on stream player `playerNo` at full volume (player 0 also records the
 * stream number); TRUE when the stream started and the handle holds a player. */
int sound_stream_start(int strmNo, int playerNo)
{
    NNS_SndArcStrmMoveVolume(&sound_context.stream_handle, 127, 0);
    /* The entry of the stream numbered `playerNo`, not strmNo's; nothing reads it. */
    sound_context.stream_info = NNS_SndArcGetStrmInfo(playerNo);
    sound_context.stream_player_info = NNS_SndArcGetStrmPlayerInfo(playerNo);
    if (playerNo == 0)
        sound_context.current_music = strmNo;
    BOOL started = NNS_SndArcStrmStartEx(&sound_context.stream_handle, playerNo, 0, strmNo, 0);
    if (started) {
        started = NNS_SndStrmHandleIsValid(&sound_context.stream_handle);
        if (!started)
            return started;
    }
    return started;
}

/* The music's number (voice 0's sequence, or stream player 0's stream). */
int sound_current_sequence_get(void)
{
    return sound_context.current_music;
}

/* Whether sound `id` is played as a stream (FieldScene::cmd_sound's opcode 0x75 then starts it with
 * sound_stream_start, otherwise with sound_play). */
bool sound_id_is_stream(int id)
{
    switch (id) {
    case SEQ_SE_DUMMY:
    case SEQ_DECIDE:
    case SEQ_CANCEL:
    case SEQ_WARNING:
    case SEQ_WINDOW_OPEN:
    case SEQ_MESSEGE_OPEN:
    case SEQ_PAGE_CHANGE:
    case SEQ_CURSOR_MOVE:
    case SEQ_PAUSE:
    case SEQ_TOUCH:
    case SEQ_JUMP:
    case SEQ_RAISE:
    case SEQ_PUTIN:
    case SEQ_THROW:
    case SEQ_THROW_WATER:
    case SEQ_THROW_SHIPMENT_BOX:
    case SEQ_WALK:
    case SEQ_WALK_SNOW:
    case SEQ_WALK_HOUSE:
    case SEQ_SHEEP_ME:
    case SEQ_SHEEP_MEE:
    case SEQ_SHEEP_NMEEE:
    case SEQ_SHEEP_RUN:
    case SEQ_SHEEP_NKNKMEEE:
    case SEQ_SHEEP_WALK:
    case SEQ_SHEEP_ANGRY:
    case SEQ_SHEEP_NORMAL:
    case SEQ_SHEEP_JOY:
    case SEQ_SHEEP_KANGEKI:
    case SEQ_SHEEP_FASA:
    case SEQ_COW_MOU:
    case SEQ_COW_MOOU:
    case SEQ_COW_MOOUOU:
    case SEQ_COW_BAD:
    case SEQ_COW_MOOOOO:
    case SEQ_COW_WALK:
    case SEQ_COW_ANGRY:
    case SEQ_COW_NORMAL:
    case SEQ_COW_JOY:
    case SEQ_COW_KANGEKI:
    case SEQ_COW_MILKTAMARU:
    case SEQ_MINIGAME_FINISH:
        return false;
    case STRM_USE_SICKLE:
    case STRM_USE_SICKLE_LV2:
    case STRM_USE_HOE:
    case STRM_USE_HOE_LV2:
    case STRM_USE_HAMMER:
    case STRM_USE_HAMMER_LV2:
    case STRM_USE_AXE:
    case STRM_USE_AXE_LV2:
    case STRM_USE_WATERING_CAN:
    case STRM_USE_WATERING_CAN_LV2:
    case STRM_WATERING_CAN_SUPPLY:
    case STRM_USE_SEED:
    case STRM_USE_FISHING_ROD:
    case STRM_USE_ANIMAL_DRUG:
    case STRM_USE_BELL:
    case STRM_USE_MILK_MACHINE:
    case STRM_USE_MILK_MACHINE_LV2:
    case STRM_USE_HAIR_CLIP:
    case STRM_USE_HAIR_CLIP_LV2:
    case STRM_USE_BRUSH:
    case STRM_USE_BRUSH_LV2:
    case STRM_EAT:
    case STRM_DRINK:
    case STRM_WHISTLE:
    case STRM_COW_MOO:
    case STRM_COW_CRY:
    case STRM_SHEEP_BLEAT:
    case STRM_SHEEP_CRY:
    case STRM_HEN_S:
    case STRM_HEN_CACKLE:
    case STRM_HEN_CRY:
    case STRM_HORSE_NEIGH:
    case STRM_HORSE_CRY:
    case STRM_DOG_BARK:
    case STRM_DOG_CRY:
    case STRM_CAT_BLEAT:
    case STRM_CAT_CRY:
    case STRM_STRAY_DOG:
    case STRM_CICADA:
    case STRM_CRICKET:
    case STRM_DOOR:
    case STRM_DOOR_CLOSE:
    case STRM_MORNING:
    case STRM_BORN_BABY:
    case STRM_FANFARE:
    case STRM_HYUUU:
    case STRM_DOOON_PARAPARA:
    case STRM_WEDDING_BELL:
    case STRM_CASHIER:
    case STRM_COOKING:
    case STRM_CHI_N:
    case STRM_PARI_N:
    case STRM_ZAWAZAWA:
    case STRM_WAAAH:
    case STRM_GOOD:
    case STRM_BAD:
    case STRM_APPLAUSE:
    case STRM_THUNDER:
    case STRM_SHIP_WHISTLE:
        return true;
    default:
        return false;
    }
}
