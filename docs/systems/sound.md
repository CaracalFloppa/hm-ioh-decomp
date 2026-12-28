# Sound

One piece of music plays at a time, chosen by the weather, the place, the hour and the season. Festivals, weddings and
heart events bring their own. Tools and animals have
short recordings, and the menus have small sounds of their own. All of it is in one file, `rom/sound/sound_data.sdat`
([its format](../formats/sdat.md)).

The game reaches Nintendo's sound library through a thin layer of functions, `src/system/sound/sound.cpp`.

## The music on the field

`FieldScene::music_id_get` goes down this list and takes the first line that holds:

| When | Music |
|---|---|
| rain | `SEQ_RAIN` |
| snow | none: silence |
| typhoon or blizzard | `SEQ_TYPHOON` |
| at the beach | `SEQ_BEACH` |
| at night | `SEQ_NIGHT` |
| in the mine | `SEQ_CAVE` |
| in the tent | `SEQ_INDOOR3` |
| in the church | `SEQ_INDOOR2` |
| in any other building | `SEQ_INDOOR1` |
| in West Town or East Town | `SEQ_TOWN` |
| otherwise | the season's: `SEQ_SPRING`, `SEQ_SUMMER`, `SEQ_AUTUMN`, `SEQ_WINTER` |

So a snowy day is silent everywhere, the mine and the houses too, and the beach keeps its music at night. A drizzle
changes nothing. When night begins depends on the season ([calendar and weather](calendar-weather.md)).

Outdoors the music changes by itself, with a fade of 30 frames, while the field's clock runs
(`FieldScene::music_apply`). Where the clock stands still, as in a building, it changes only at the next door, whose
script plays it.

## Sounds

There are two kinds, and `sound_id_is_stream` tells them apart:

| | Sequences (`SEQ_*`) | Streams (`STRM_*`) |
|---|---|---|
| What | notes played with loaded instruments: music, menu sounds, steps, most sounds of the minigames | recordings read from the cartridge: tools, animals, doors, fanfares |
| Played with | `sound_play(id, voice)`, on one of 16 voices | `sound_stream_start(id, player)` |

Music has voice 0 (`SOUND_VOICE_BGM`). A script's sounds go to voice 2 (`SOUND_VOICE_SE`) or, if they are streams, to
the second stream player (`FieldScene::cmd_sound`). The menus play theirs directly.

The labels in `common/include/common/sound_labels.hpp` are the file's own.

## Memory

The sound layer has 0x50000 bytes of its own, outside the [heap](heap.md). At start-up the short effects that must
always be ready (`GROUP_SE_MEMORY`) are loaded there, and the fill level is remembered. Each new piece of music throws
away everything above that level and loads its notes and instruments there.

## Edges

- `sound_play` on a voice that doesn't exist does nothing. `sound_voice_is_used` doesn't check.

## For modders

The [boundary audit](../audits/sound.md) lists each unchecked access.

- `sound_voice_is_used` takes a voice below `SOUND_VOICE_COUNT` (16).
- A new stream has to be added to `sound_id_is_stream`, or a script plays it as a sequence.

## The code

Start with `FieldScene::music_id_get`, then `sound_play`.

| File | What |
|---|---|
| `src/system/sound/sound.cpp` | the layer: start-up, loading, voices, streams |
| `src/game/field/Game.cpp` | the choice of the music |
| `src/game/script/field_scene_commands.cpp` | `FieldScene::cmd_sound`, the scripts' sound commands |
| `src/lib/nns/snd/` (made by `kiloflop setup`) | Nintendo's sound library |
