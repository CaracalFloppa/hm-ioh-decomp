# Wi-Fi

Through the telephone in the game you could reach other ranchers over Nintendo Wi-Fi Connection: trade friend codes,
talk by voice, and compare your ranch in weekly rankings. Nintendo has closed the service. What still works without it
is to trade friend codes with a DS beside you, and to look at the rankings stored in your save.

## What the phone offers

`WifiGame` is a [world scene](main-loop-and-scenes.md) of its own, with one page at a time. When you come in it asks
whether it may save, and a no takes you out again. After that it saves without asking.

| Choice | Class | Needs |
|---|---|---|
| friends: up to 30, each with a name, a ranch and a face | `FriendList`, `Friendcode` | nothing |
| trade codes with a DS nearby | `wm_exchange_node.cpp` | the other DS |
| voice chat, up to 4 players in a room | `ChatLobby`, `SubVChatRoom` | Wi-Fi |
| send and fetch rankings | `WifiGame::records_page_update` | Wi-Fi |
| look at the rankings | `RankingDisp` | nothing |

The friends (`FriendRoster`) and the rankings (`RecordsObject`) have [a page of their own in the save](save-device.md).

## The rankings

There are 55 (`RecordsStat`): the season's income, eggs shipped in a week, the best trip to the mine, birthday gifts and
so on. Each week five of them count for prizes, by a plan of ten weeks (`records_rank_stat_id_table`). In every second
ten weeks the shipped crops and the crops' qualities are five others, so the plan repeats after twenty.

| Rule | |
|---|---|
| a week begins | on Sunday, counted from September 10, 2006 |
| sending again | after more than 12 hours; the game's text says once a day |
| closed for counting | Saturday 23:00 to Sunday 6:59, Japanese time |
| prize for place 1 | 2 Wonderfuls |
| prize for places 2 to 10 | 1 Wonderful |
| places 11 to 1,000 | the game says that you won a prize, but gives none |

The Wonderfuls of a week are all of one color. If the tool slots and the Rucksack are full, they are lost
([bug](../bugs.md#wi-fi)).

Some rankings don't measure what their text says. The daily fish catch adds up centimeters, not fish. The quality ranks
are your best ever, not the week's. The Master Chef gets a point for a failed dish too.

## The connection

`Wifisystem` makes the connection step by step, one step in each frame (`WifiState`). The pages never call Nintendo's
library themselves: they ask for something and watch the state.

| States | Do | Asked for by |
|---|---|---|
| `WIFI_STATE_INET_...` | connect to the access point | the start of `Wifisystem` |
| `WIFI_STATE_RANK_...` | send a score, fetch a list | `wifi_rank_begin`, `wifi_rank_score_queue`, `wifi_rank_query` |
| `WIFI_STATE_LOGIN...` | log in, with the player's name | `wifi_login_begin` |
| `WIFI_STATE_MATCH_...`, `WIFI_STATE_GAME_SERVER...` | open a room, or join a friend's | `wifi_room_host_begin`, `wifi_room_join_begin` |
| `WIFI_STATE_MATCHED` | in a room: the voices, and everybody's name every 180 frames | |
| `WIFI_STATE_CLOSE_CONNECTIONS` to `_SHUTDOWN` | leave the room, log out, end | `wifi_logout_begin`, `wifi_shutdown_begin` |
| `WIFI_STATE_ERROR...` | show an error, then go back to a safe state | any error |

Trading codes with a DS nearby uses none of this. One console waits, the other looks for it, and both send their names
and codes over the DS's own wireless.

## The libraries

Overlay 8 holds NitroWiFi, NitroDWC (Nintendo Wi-Fi Connection) and GameSpy, and overlay 5 the voice chat library libVCT
beside `WifiGame` ([libraries](libraries.md)). Overlay 8 is loaded beside the title, the Wi-Fi settings and the Wi-Fi
game.

Overlay 6 is Nintendo's settings utility for Nintendo Wi-Fi Connection, behind one scene of the game's own that starts
it. No source of it is public. `src/lib/wifi/setup/` was rebuilt here to match the game, with Nintendo's prebuilt library as
the reference. `ninja progress` counts it as library code.

## Edges

- The rankings have a filter for bad words in names, but nothing ever fills its list, so it stops no name.
- With Wi-Fi on, closing the DS turns only the lights off ([main loop](main-loop-and-scenes.md)).

## For modders

The [boundary audit](../audits/wifi.md) lists each unchecked access.

- A ranking's number stays below 55 (`RECORDS_STAT_COUNT`), in the ten weeks' plan too.
- A friend's face is 0, 1 or 2: unknown, male, female. A 3 reads outside the table of names.
- The number beside a friend in the list stays below 99: the list renumbers the friends 1, 2, ... when it opens, but
  leaves a higher number as it is.
- A page's message has at most four blocks of three lines, and a block at most 96 bytes with its `@n`s: `WifiGame` does
  not check the length. The game's longest block has 93.
- A ranking's label, with the item's name, stays below 90 bytes: a row of the ranking screen holds 129 bytes.
- An error message fits in 385 bytes with "Error Code" and its five digits after it: keep the texts themselves to 366
  bytes. The game's longest has 152.

## The code

Start with `WifiGame::update`, then `wifi_state_update`.

| File | What |
|---|---|
| `src/game/wifi/WifiGame.cpp` | the pages |
| `src/game/wifi/Wifisystem.cpp` | the connection |
| `src/game/wifi/FriendList.cpp`, `SubFriendList.cpp`, `Friendcode.cpp`, `friend_roster.cpp` | the friends |
| `src/game/wifi/wm_exchange_node.cpp` | trading codes with a DS nearby |
| `src/game/wifi/ChatLobby.cpp`, `SubVChatRoom.cpp`, `wifi_voice_chat.cpp` | the voice chat |
| `src/game/wifi/RankingDisp.cpp` | the ranking screen |
| `src/game/game_state/records_object.cpp` | the rankings' numbers and weeks |
| `src/game/wifi/wifi_setup_scene.cpp` | the start of the Wi-Fi settings |
| `src/ui/title/WifiInit.cpp` | the check of the Wi-Fi data before the [title](title-and-opening.md) |
