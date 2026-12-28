# lib/wifi/wh

NitroSDK's wireless-helper demo wh.c linked into overlay 005: the local-wireless (WM) parent/child session states, scanning, channel measuring, data sharing

Notes: docs/systems/wifi.md.

- Library code, not game code: NitroSDK's build/demos/wireless_shared/wh/wh.c, with its functions in the SDK's order (made from [RushRE/SonicRushAdventure-Decomp's wh.c](https://github.com/RushRE/SonicRushAdventure-Decomp/blob/main/src/network/wh.c), whose WH_* names it has, with the order and the declarations of a later revision, 1.70, as Gericom/TrainDS shows it; WH_ReadSignalLevel and WH_LogParent are names of our own). The linker left out the functions IoH does not use; ov006 links DWC's own copy (DWCi_MOV_WH_*, lib/wifi/setup). One source, wh.c, the SDK's file name.

Sources:

- `wh.c` *(made by `kiloflop setup`)*
