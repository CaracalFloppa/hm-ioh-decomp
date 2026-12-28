# Linked libraries

Almost half of the program wasn't written for this game. It is Nintendo's, Metrowerks' and GameSpy's libraries, which
many DS games share. They lie in `src/lib/`, are counted apart from the game, and are never changed here. Where each
comes from is in [src/lib/README.md](../../src/lib/README.md).

| Folder | Library | The game's side of it |
|---|---|---|
| `nitro/` | NitroSDK, Nintendo's basic library | everywhere |
| `nns/`, `nns_ioh/` | NitroSystem: 2D, 3D, sound, video memory | [sprites](sprites-and-cells.md), [3D models](models-3d.md), [sound](sound.md) |
| `msl/`, `runtime/` | Metrowerks' C library and compiler support | everywhere |
| `wifi/` | NitroWiFi, NitroDWC, GameSpy | [Wi-Fi](wifi.md) |
| `vchat/` | libVCT, voice chat | [Wi-Fi](wifi.md) |

## Edges

- A division by zero never crashes. The DS's processor can't divide, so the compiler's division is a function, and by 0
  it gives back the number that was to be divided. The hardware divider gives 1 or -1, and that number as the remainder:
  `FX_DivS32` returns the 1 or -1, and `FX_Div`, which rounds it, returns 0.
- A library function that nothing calls is not in the game. One of those has a
  bug, which the game can't meet ([bugs](../bugs.md)).

## For modders

For the libraries the boundary audits list only the divisions: [nitro](../audits/lib/nitro.md),
[nns](../audits/lib/nns.md), [nns_ioh](../audits/lib/nns_ioh.md), [msl](../audits/lib/msl.md),
[runtime](../audits/lib/runtime.md), [wifi](../audits/lib/wifi.md), [vchat](../audits/lib/vchat.md). None of these is
guarded, so a zero gives a wrong number, and with a base of 0 `itoa` never ends:

| Function | Must not be 0 |
|---|---|
| `FX_Div`, `FX_Inv`, `FX_DivS32`, `FX_ModS32`, `FX_Mod`, their `Async` forms, `CP_SetDiv...` | the divisor |
| `div`, `ldiv`, `lldiv`, `remquo` | the divisor |
| `itoa`, `ultoa`, `itow` | the base (2 to 36) |
| `MTX_PerspectiveW`, `NNS_G3dGlbPerspectiveW` | the sine of the angle, the aspect, far less near |
| `MTX_OrthoW`, `NNS_G3dGlbOrthoW`, `MTX_FrustumW` | right less left, top less bottom, far less near |
| `NNS_G3dWorldPosToScrPos`, `NNS_G3dLocalOriginToScrPos`, `NNS_G3dScrPosToWorldLine` | the point's distance from the camera, the viewport's size |
| `NNS_G3dGlbGetInvP` | the matrix's determinant |
| `NNS_G2dGetAnimCtrlNormalizedTime` | the animation's number of frames |
| `NNS_GfdInitVramTransferManager` | the number of tasks |
| `NNS_SndStrmSetup`, `NNSi_SndCaptureStart` | the interval, the sample rate |
| GameSpy's `ArrayNew`, hash tables, `bo_div`, secret keys | the size, the number of buckets, the value, the key's length |
| `DWC_Http_GetRecvProgress` | the length that the server gives |

The library divides by numbers in the data, too:

- A 3D model's materials have a texture width and height.
- A sound stream has at least one channel, one sample per block and a sample rate.

`VEC_Normalize` of a zero vector gives a zero vector.

## The code

Start with [src/lib/README.md](../../src/lib/README.md).
