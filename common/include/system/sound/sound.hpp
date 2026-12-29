/* sound.hpp: the game's sound layer: the sound archive, the sound heap, the sixteen voices and
 * the stream player. */
#ifndef IOH_SOUND_HPP
#define IOH_SOUND_HPP

/* The voices sound_play, sound_stop_sequence and sound_voice_is_used take: each plays one
 * sequence at a time. */
enum SoundVoice {
    SOUND_VOICE_BGM = 0,     /* the music: sound_current_sequence_get follows it */
    SOUND_VOICE_SE = 2,      /* the sound effects: menus, buttons, the player's actions */
    SOUND_VOICE_SELECT = 4,  /* the SELECT button's preview toggle (PlayerUser) */
    SOUND_VOICE_MESSAGE = 5, /* a message window opening (Msg) */
};

bool sound_archive_open(const char *path);
int sound_current_sequence_get(void);
void sound_heap_restore_state(void);
void sound_heap_save_state(void);
void sound_heap_set_state(int level);
bool sound_id_is_stream(int id);
bool sound_load_group(int groupNo);
bool sound_load_sequence(int seqNo);
bool sound_play(int seqNo, SoundVoice voice);
void sound_set_master_volume(int volume);
void sound_stop_sequence(int fade_frames, SoundVoice voice);
void sound_stream_handle_reset(void);
void sound_stream_setup_player(void);
int sound_stream_start(int strmNo, int playerNo);
void sound_system_init(void);
void sound_update(void);
bool sound_voice_is_used(SoundVoice voice);
void sound_voices_clear(void);

#endif
