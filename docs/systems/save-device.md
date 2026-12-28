# The save chip

The cartridge has a chip of 256 KB that keeps its contents without power. The game keeps two saves on it, each in one
copy: if the power goes while a save is being written, that save is lost. This page is about the chip and how it is read
and written. What a save holds, and the diary, the screen where you save, are in [game state and
saves](game-state-and-saves.md).

## What is on the chip

| Page | At | Size | Begins with | Holds |
|---|---|---|---|---|
| save 1 | 0x00000 | 0xCA00 | `DSFARM2_GAMEDATA_000_READYGO` | the diary's record, then the game state |
| save 1, Wi-Fi | 0x10000 | 0x1400 | `DSFARM2_WI-FIDATA_00_ALREADY` | the friends, the rankings |
| save 2 | 0x20000 | 0xCA00 | `DSFARM2_GAMEDATA_001_READYGO` | as save 1 |
| save 2, Wi-Fi | 0x30000 | 0x1400 | `DSFARM2_WI-FIDATA_01_ALREADY` | as save 1 |

Each page starts with its name, and at 0x26 stands a checksum: the sum of all bytes of the page, cut to 16 bits, with
the checksum itself counted as 0. The checksum doesn't notice bytes that have changed places.

The **diary's record** (`SaveSlotRecord`) is what the diary shows of a save before you load it: names, date, money,
family, animals and development.

## Saving

Writing takes many frames, so it goes on step by step while the screen moves. `save_job_start` begins a save and
`save_job_start_wifi_page` one of the Wi-Fi page alone; `save_job_update`, called once a frame, does the next step until
it answers that it is done or has failed. A whole save writes the big page first, then the Wi-Fi page.

While a save is written, closing the DS doesn't put it to sleep, and the four buttons that restart it do nothing
(`save_job_is_busy`).

## Loading

A load reads a whole page at once, and the game stands still. `save_slot_load` checks the name and the checksum, puts
the game state in place, and then loads the Wi-Fi page the same way.

| Answer | Means | The diary says |
|---|---|---|
| `SAVE_LOAD_OK` | good | |
| `SAVE_LOAD_BAD_TAG` | the name is wrong: nothing was ever saved here | there is no data |
| `SAVE_LOAD_BAD_CHECKSUM` | the page is damaged | the data is corrupted |
| `SAVE_LOAD_CARD_ERROR` | the chip didn't answer | reading failed |

If only the Wi-Fi page is damaged, the game empties that page and goes on.

## Edges

- The diary gives up on a save after ten seconds. If the chip is still writing then, the game freezes on "Saving.."
  and the save may be half written ([bug](../bugs.md#diary)). A save normally takes six seconds.
- `save_slot_load` puts the game state in place before it looks at the Wi-Fi page. If that page then can't be read, the
  load counts as failed, but the state has already changed.
- After a save that failed at its very start, the game goes on believing that it is saving, until something is loaded or
  saved. Until then the DS neither sleeps nor restarts.
- Starting a new game over an old save doesn't erase it. It stays until you save.

## For modders

- A save's number is 0 or 1. Before one is chosen, `GameState::save_slot_get` gives -1. Nothing checks it: a number of 2
  would write over the Wi-Fi page of the first save.
- `GameState` can grow by 80 bytes, the unused end of its page (`SaveMainPage`). Past that, saving writes beyond the
  page's memory. After a field added in the middle, an older save loads shifted.
- Call `save_job_start` before `save_job_update`. Without it the update saves the game as save 0.
- Go on calling `save_job_update` until it is done. Until then the chip is locked, and other readers of the cartridge
  wait forever.

## The code

Start with `save_job_update` and `save_slot_load`.

| File | What |
|---|---|
| `src/system/save/save_data.cpp` | the pages, saving, loading, the diary's record |
| `src/system/save/save_backup.cpp` | reading and writing the chip (`save_backup_read`, `save_backup_program`) |
| `src/ui/diary/Diary.cpp` | the diary, which calls them |
