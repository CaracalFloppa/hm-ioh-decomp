# Boundary audit: lib/nns_ioh

The divide sites of the library sources under `src/lib/nns_ioh/`. Library code is attributed vendor source: it gets verdicts and notes, never a code change. A library's page lists the divide class only (a divide by zero is what the game's data or a mod can reach through a library call). Each row's verdict is the reviewer's: `safe:` and why the divisor is never 0, or `bug:` and what goes wrong (the bug is then an entry of evidence/library_bugs.toml, in docs/bugs.md). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (what reaches it is never 0) or `callers` (no caller passes 0, or nothing in IoH's link calls it); each `data` / `callers` one is an invariant in [libraries.md](../../systems/libraries.md)'s "For modders" section.

## `src/lib/nns_ioh/g3d/anm/nsbtp.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SetTexParamaters_` | divide | `pResult->magW = (w != pResult->origWidth) ? FX_Div(w << FX32_SHIFT, pResult->origWidth << FX32_SHIFT) : FX32_ONE` | FX_Div by pResult -> origWidth << FX32_SHIFT | safe: data: origWidth is the material's texture width from the model file (a texture is at least 8 texels wide); a pattern animation's texture of another width divides by it |
| `SetTexParamaters_` | divide | `pResult->magH = (h != pResult->origHeight) ? FX_Div(h << FX32_SHIFT, pResult->origHeight << FX32_SHIFT) : FX32_ONE` | FX_Div by pResult -> origHeight << FX32_SHIFT | safe: data: origHeight is the material's texture height from the model file (a texture is at least 8 texels high); a pattern animation's texture of another height divides by it |

## `src/lib/nns_ioh/g3d/glbstate.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `mtx_inverse44` | divide | `ww = FX_InvFx64c(gjm.m[i][i])` | FX_InvFx64c by gjm . m [ i ] [ i ] | safe: callers: mtx_inverse44 is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/nns_ioh/g3d/kernel.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `bindMdlTex_Internal_` | divide | `matData->magW = (w != matData->origWidth) ? FX_Div(w << FX32_SHIFT, matData->origWidth << FX32_SHIFT) : FX32_ONE` | FX_Div by matData -> origWidth << FX32_SHIFT | safe: data: origWidth is the material's texture width from the model file (a texture is at least 8 texels wide); a bound texture of another width divides by it |
| `bindMdlTex_Internal_` | divide | `matData->magH = (h != matData->origHeight) ? FX_Div(h << FX32_SHIFT, matData->origHeight << FX32_SHIFT) : FX32_ONE` | FX_Div by matData -> origHeight << FX32_SHIFT | safe: data: origHeight is the material's texture height from the model file (a texture is at least 8 texels high); a bound texture of another height divides by it |

## `src/lib/nns_ioh/g3d/util.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NNS_G3dLocalOriginToScrPos` | divide | `invW = FX_InvFx64c(w)` | FX_InvFx64c by w | safe: callers: NNS_G3dLocalOriginToScrPos is dead-stripped from IoH's link: no code in the ROM |
| `NNS_G3dWorldPosToScrPos` | divide | `FX_InvAsync(w)` | FX_InvAsync by w | safe: callers: w is the point's clip w; under the field's orthographic projections (Game.cpp, scene_camera.cpp: NNS_G3dGlbOrthoW) it is the projection's _33, the scaleW the game passes, never 0; under a perspective projection a point in the camera's plane gives 0 and the divider's +/-1 a wrong screen position, not a trap |
| `NNS_G3dScrPosToWorldLine` | divide | `x = FX_Div((px - x1) << FX32_SHIFT, dx << FX32_SHIFT)` | FX_Div by dx << FX32_SHIFT | safe: callers: NNS_G3dScrPosToWorldLine is dead-stripped from IoH's link: no code in the ROM |
| `NNS_G3dScrPosToWorldLine` | divide | `y = FX_Div((py + y1 - 191) << FX32_SHIFT, -dy << FX32_SHIFT)` | FX_Div by - dy << FX32_SHIFT | safe: callers: NNS_G3dScrPosToWorldLine is dead-stripped from IoH's link: no code in the ROM |
| `NNS_G3dScrPosToWorldLine` | divide | `FX_InvAsync(wNear - m->_23)` | FX_InvAsync by wNear - m -> _23 | safe: callers: NNS_G3dScrPosToWorldLine is dead-stripped from IoH's link: no code in the ROM |
| `NNS_G3dScrPosToWorldLine` | divide | `if (pFar) FX_InvAsync(wFar)` | FX_InvAsync by wFar | safe: callers: NNS_G3dScrPosToWorldLine is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/nns_ioh/gfd/VramManager/gfdi_LinkedListVramMan_Common.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NNSi_GfdDumpLnkVramManFreeListInfo` | divide | `OS_Printf(" %08d / %08d bytes (%6.2f%%) used \n", szUsedTotal, szReserved, 100.f * szUsedTotal / szReserved)` | by szReserved | safe: callers: szReserved is the manager's size: the texture manager's normal bytes and its 4x4 bytes only when not 0 (NNS_GfdDumpLnkTexVramManager tests), the palette manager's bytes; all set at init and not 0; a float divide besides, which does not trap |

## `src/lib/nns_ioh/snd/sndarc_stream.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NNS_SndArcStrmGetCurrentPlayingPos` | divide | `pos /= player->info.sampleRate` | by player info sampleRate | safe: callers: NNS_SndArcStrmGetCurrentPlayingPos is dead-stripped from IoH's link: no code in the ROM |
| `NNS_SndArcStrmGetTimeLength` | divide | `len /= player->info.sampleRate` | by player info sampleRate | safe: callers: NNS_SndArcStrmGetTimeLength is dead-stripped from IoH's link: no code in the ROM |
| `PrepareStrm` | divide | `ret = NNS_SndStrmSetup(&player->stream, format, player->buffer, player->bufSize * numChannels / player->numChannels, player->info.timer, BLOCK_NUM, StrmCallback` | by player numChannels | safe: data: player->numChannels is the stream player's channel count from the sound archive (SDAT) player info, at least 1 for every stream player IoH's archive has |
| `MakeWaveData` | divide | `blockNo = player->curSample / player->info.blockSamples` | by player info blockSamples | safe: data: blockSamples is the samples per block from the stream file's header (STRM), not 0 in IoH's streams |

