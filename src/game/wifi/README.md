# game/wifi

The game's Wi-Fi modes (ov005 / ov006) and the ranking list RankingDisp

Notes: docs/systems/wifi.md.

Files ([how to read the list](../../README.md#original-files)):

- [`ChatLobby.cpp`](ChatLobby.cpp) — Wi-Fi (ov005): the chat lobby
- [`friend_roster.cpp`](friend_roster.cpp) \* — The Wi-Fi friend roster
- [`Friendcode.cpp`](Friendcode.cpp) — Wi-Fi (ov005): the friend-code screen
- [`FriendList.cpp`](FriendList.cpp) — Wi-Fi (ov005): the friend list
- [`RankingDisp.cpp`](RankingDisp.cpp) — The Wi-Fi mode's rankings screen
- [`SubFriendList.cpp`](SubFriendList.cpp) — Upper screen: the Wi-Fi friend list
- [`SubVChatRoom.cpp`](SubVChatRoom.cpp) — Upper screen: the Wi-Fi voice chat room
- [`wifi_setup_scene.cpp`](wifi_setup_scene.cpp) \* — WifiSetupScene, scene 3: the Nintendo Wi-Fi Connection setup utility
- [`wifi_voice_chat.cpp`](wifi_voice_chat.cpp) \* — The Wi-Fi voice chat's game side: the vchat library's event callback, the session's start, peer sync and stop, and the microphone / sound-stream pair that carries the audio
- [`WifiGame.cpp`](WifiGame.cpp) — The Wi-Fi mode's scene and pages
- [`Wifisystem.cpp`](Wifisystem.cpp) — The connection to Nintendo WFC and its state machine
- [`wm_exchange_node.cpp`](wm_exchange_node.cpp) \* — The wireless node of the Wi-Fi menu's friend exchange, and the wireless functions WifiGame calls

\* our name for it: the original file's is unknown.
