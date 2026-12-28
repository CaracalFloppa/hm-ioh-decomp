# Boundary audit: lib/nns

The divide sites of the library sources under `src/lib/nns/`. Library code is attributed vendor source: it gets verdicts and notes, never a code change. A library's page lists the divide class only (a divide by zero is what the game's data or a mod can reach through a library call). Each row's verdict is the reviewer's: `safe:` and why the divisor is never 0, or `bug:` and what goes wrong (the bug is then an entry of evidence/library_bugs.toml, in docs/bugs.md). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (what reaches it is never 0) or `callers` (no caller passes 0, or nothing in IoH's link calls it); each `data` / `callers` one is an invariant in [libraries.md](../../systems/libraries.md)'s "For modders" section.

## `src/lib/nns/fnd/expheap.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NNSi_FndDumpExpHeap` | divide | `OS_Printf(" %d / %d bytes (%6.2f%%) used (U:%d F:%d)\n", usedSize, heapSize, 100.0 * usedSize / heapSize, usedCnt, freeCnt)` | by heapSize | safe: callers: NNSi_FndDumpExpHeap is compiled only without NNS_FINALROM: not in IoH's ROM (and a float divide does not trap) |

## `src/lib/nns/fnd/frameheap.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `PrintSize` | divide | `OS_Printf("%9d (%6.2f%%)", size, 100.0 * size / wholeSize)` | by wholeSize | safe: callers: PrintSize is compiled only without NNS_FINALROM: not in IoH's ROM (and a float divide does not trap) |

## `src/lib/nns/g2d/g2d_Animation.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NNS_G2dGetAnimCtrlNormalizedTime` | divide | `return FX_Div(pAnimCtrl->currentTime, FX32_ONE * pAnimCtrl->pCurrent->frames)` | FX_Div by FX32_ONE * pAnimCtrl -> pCurrent -> frames | safe: callers: NNS_G2dGetAnimCtrlNormalizedTime is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/nns/g3d/cgtool/3dsmax.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `texmtxCalc_flag_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flag_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagS_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagS_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagT_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagT_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagTS_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagTS_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |

## `src/lib/nns/g3d/cgtool/maya.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `texmtxCalc_flag_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flag_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagS_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagS_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagT_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagT_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagTS_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagTS_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |

## `src/lib/nns/g3d/cgtool/xsi.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `texmtxCalc_flag_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flag_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagS_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagS_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagT_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagT_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagTS_` | divide | `FX_DivAsync(tmpH, tmpW)` | FX_DivAsync by tmpW | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |
| `texmtxCalc_flagTS_` | divide | `FX_DivAsync(tmpW, tmpH)` | FX_DivAsync by tmpH | safe: data: tmpW / tmpH are the material's texture width and height from the model file (a texture is at least 8 texels each way), shifted to fx32 |

## `src/lib/nns/gfd/VramTransferMan/gfd_VramTransferManager.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `GetNextIndex_` | divide | `return (u16)((idx + 1) % pQueue->lengthOfArray)` | by pQueue lengthOfArray | safe: callers: lengthOfArray is the task array's length given to NNS_GfdInitVramTransferManager; IoH's one call (cellVramTrans.cpp) passes 0x190 |

## `src/lib/nns/snd/capture.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NNSi_SndCaptureStart` | divide | `timer = SND_TIMER_CLOCK / sampleRate` | by sampleRate | safe: callers: NNSi_SndCaptureStart is dead-stripped from IoH's link: no code in the ROM |
| `NNSi_SndCaptureStart` | divide | `alarmTimer = (timer >> 5) * (samples / interval)` | by interval | safe: callers: NNSi_SndCaptureStart is dead-stripped from IoH's link: no code in the ROM |
| `NNSi_SndCaptureStart` | divide | `cap->blockSize = bufLen / interval` | by interval | safe: callers: NNSi_SndCaptureStart is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/nns/snd/fader.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NNSi_SndFaderGet` | divide | `value = (fader->target - fader->origin) * fader->counter / fader->frame + fader->origin` | by fader frame | safe: guarded: returns the target first when counter >= frame; counter starts at 0 and only grows, so frame > counter >= 0 here |

## `src/lib/nns/snd/stream.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NNS_SndStrmSetup` | divide | `alarmTimer = timer * samples / interval` | by interval | safe: callers: interval is NNS_SndStrmSetup's; its callers in IoH pass constants: wifi_voice_chat.cpp 2, sndarc_stream.c BLOCK_NUM |
| `StrmCallback` | divide | `const unsigned long blockSize = stream->chBufLen / stream->interval` | by stream interval | safe: callers: stream->interval is the one NNS_SndStrmSetup was given; its callers in IoH pass constants: wifi_voice_chat.cpp 2, sndarc_stream.c BLOCK_NUM |

