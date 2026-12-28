# Untested: Sound

What the tests of [Sound](../systems/sound.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/sound/sound.cpp`

| Function | What can change unnoticed |
|---|---|
| `sound_system_init` | a number one higher (2 places) |
| `sound_archive_open` | a number one higher; a condition reversed; the call to `NNS_SndArcGetPlayerInfo` left out (2 places); a number that becomes 0 |
| `sound_voices_clear` | a number one higher (2 places); a condition reversed |
| `sound_stop_sequence` | a number one lower |
| `sound_stream_setup_player` | a number one higher |

No session enters `sound_stream_start`.
