# Boundary audit: lib/nitro

The divide sites of the library sources under `src/lib/nitro/`. Library code is attributed vendor source: it gets verdicts and notes, never a code change. A library's page lists the divide class only (a divide by zero is what the game's data or a mod can reach through a library call). Each row's verdict is the reviewer's: `safe:` and why the divisor is never 0, or `bug:` and what goes wrong (the bug is then an entry of evidence/library_bugs.toml, in docs/bugs.md). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (what reaches it is never 0) or `callers` (no caller passes 0, or nothing in IoH's link calls it); each `data` / `callers` one is an invariant in [libraries.md](../../systems/libraries.md)'s "For modders" section.

## `src/lib/nitro/VEC_Normalize.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `VEC_Normalize` | divide | `CP_SetDiv64_64(1LL << (FX32_SHIFT + FX32_SHIFT + FX64C_SHIFT), (u64)t)` | CP_SetDiv64_64 by ( u64 ) t | safe: guarded: only a (0, 0, 0) vector gives t = 0 (the assert is compiled out); the divider then answers -1 (GBATEK DS Maths: by 0, the quotient is +/-1 against the numerator's sign), but the square root of 0 is 0, so t * sqrt is 0 and the result is (0, 0, 0) |

## `src/lib/nitro/fx/fx_atanidx.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `FX_AtanIdx` | divide | `return (u16)(16384 - FX_AtanIdxTable_[FX_Inv(x) >> 5])` | FX_Inv by x | safe: callers: FX_AtanIdx is dead-stripped from IoH's link: no code in the ROM |
| `FX_AtanIdx` | divide | `return (u16)(-16384 + FX_AtanIdxTable_[FX_Inv(-x) >> 5])` | FX_Inv by - x | safe: callers: FX_AtanIdx is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/nitro/fx/fx_cp.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `FX_Div` | divide | `FX_DivAsync(numer, denom)` | FX_DivAsync by denom | safe: callers: a divide primitive: the divisor is the caller's, and each call in the game is a divide site of its own with a row on its system's page; by 0 the divider gives +/-1, a wrong value, never a trap |
| `FX_DivFx64c` | divide | `FX_DivAsync(numer, denom)` | FX_DivAsync by denom | safe: callers: FX_DivFx64c is dead-stripped from IoH's link: no code in the ROM |
| `FX_Inv` | divide | `FX_InvAsync(denom)` | FX_InvAsync by denom | safe: callers: a divide primitive: the divisor is the caller's, and each call in the game is a divide site of its own with a row on its system's page; by 0 the divider gives +/-1, a wrong value, never a trap |
| `FX_InvFx64c` | divide | `FX_InvAsync(denom)` | FX_InvAsync by denom | safe: callers: FX_InvFx64c is dead-stripped from IoH's link: no code in the ROM |
| `FX_InvAsync` | divide | `CP_SetDiv64_32((u64)FX32_ONE << 32, (u32)denom)` | CP_SetDiv64_32 by ( u32 ) denom | safe: callers: a divide primitive: the divisor is the caller's, and each call in the game is a divide site of its own with a row on its system's page; by 0 the divider gives +/-1, a wrong value, never a trap |
| `FX_DivAsync` | divide | `CP_SetDiv64_32((u64)numer << 32, (u32)denom)` | CP_SetDiv64_32 by ( u32 ) denom | safe: callers: a divide primitive: the divisor is the caller's, and each call in the game is a divide site of its own with a row on its system's page; by 0 the divider gives +/-1, a wrong value, never a trap |
| `FX_DivS32` | divide | `CP_SetDiv32_32((u32)a, (u32)b)` | CP_SetDiv32_32 by ( u32 ) b | safe: callers: a divide primitive: the divisor is the caller's, and each call in the game is a divide site of its own with a row on its system's page; by 0 the divider gives +/-1, a wrong value, never a trap |
| `FX_ModS32` | divide | `CP_SetDiv32_32((u32)a, (u32)b)` | CP_SetDiv32_32 by ( u32 ) b | safe: callers: a divide primitive: the divisor is the caller's, and each call in the game is a divide site of its own with a row on its system's page; by 0 the divider's remainder is the numerator, a wrong value, never a trap |

## `src/lib/nitro/fx/fx_mtx44.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `MTX_FrustumW` | divide | `FX_InvAsync(r - l)` | FX_InvAsync by r - l | safe: callers: MTX_FrustumW is dead-stripped from IoH's link: no code in the ROM |
| `MTX_FrustumW` | divide | `FX_InvAsyncImm(t - b)` | FX_InvAsyncImm by t - b | safe: callers: MTX_FrustumW is dead-stripped from IoH's link: no code in the ROM |
| `MTX_FrustumW` | divide | `FX_InvAsyncImm(n - f)` | FX_InvAsyncImm by n - f | safe: callers: MTX_FrustumW is dead-stripped from IoH's link: no code in the ROM |
| `MTX_PerspectiveW` | divide | `one_tan = FX_Div((fx32)fovyCos, (fx32)fovySin)` | FX_Div by ( fx32 ) fovySin | safe: callers: MTX_PerspectiveW's fovy sine; its callers in the ROM are NitroSystem's inline NNS_G3dGlbPerspectiveW, from minigame_camera.cpp and test3d_scene.cpp, whose cameras set near 1, far 400, aspect 1.3333 and a fovy sine of 0.342 once and write them nowhere else; G3_PerspectiveW's G3i_PerspectiveW_ is dead-stripped |
| `MTX_PerspectiveW` | divide | `FX_InvAsyncImm(n - f)` | FX_InvAsyncImm by n - f | safe: callers: MTX_PerspectiveW's n - f; its callers in the ROM are NitroSystem's inline NNS_G3dGlbPerspectiveW, from minigame_camera.cpp and test3d_scene.cpp, whose cameras set near 1, far 400, aspect 1.3333 and a fovy sine of 0.342 once and write them nowhere else; G3_PerspectiveW's G3i_PerspectiveW_ is dead-stripped |
| `MTX_PerspectiveW` | divide | `FX_DivAsyncImm(one_tan, aspect)` | FX_DivAsyncImm by aspect | safe: callers: MTX_PerspectiveW's aspect; its callers in the ROM are NitroSystem's inline NNS_G3dGlbPerspectiveW, from minigame_camera.cpp and test3d_scene.cpp, whose cameras set near 1, far 400, aspect 1.3333 and a fovy sine of 0.342 once and write them nowhere else; G3_PerspectiveW's G3i_PerspectiveW_ is dead-stripped |
| `MTX_OrthoW` | divide | `FX_InvAsync(r - l)` | FX_InvAsync by r - l | safe: callers: MTX_OrthoW's r - l; its callers in the ROM pass constants: G3_OrthoW's G3i_OrthoW_ from scene_camera.cpp and NNS_G2dSetupSoftwareSpriteCamera (t 0, b 192, l 0, r 256, n -1024, f 1024), and NitroSystem's inline NNS_G3dGlbOrthoW from scene_camera.cpp and Game.cpp (t 18, b -18, l -24, r 24, n -1024, f 1024) |
| `MTX_OrthoW` | divide | `FX_InvAsyncImm(t - b)` | FX_InvAsyncImm by t - b | safe: callers: MTX_OrthoW's t - b; its callers in the ROM pass constants: G3_OrthoW's G3i_OrthoW_ from scene_camera.cpp and NNS_G2dSetupSoftwareSpriteCamera (t 0, b 192, l 0, r 256, n -1024, f 1024), and NitroSystem's inline NNS_G3dGlbOrthoW from scene_camera.cpp and Game.cpp (t 18, b -18, l -24, r 24, n -1024, f 1024) |
| `MTX_OrthoW` | divide | `FX_InvAsyncImm(n - f)` | FX_InvAsyncImm by n - f | safe: callers: MTX_OrthoW's n - f; its callers in the ROM pass constants: G3_OrthoW's G3i_OrthoW_ from scene_camera.cpp and NNS_G2dSetupSoftwareSpriteCamera (t 0, b 192, l 0, r 256, n -1024, f 1024), and NitroSystem's inline NNS_G3dGlbOrthoW from scene_camera.cpp and Game.cpp (t 18, b -18, l -24, r 24, n -1024, f 1024) |

## `src/lib/nitro/mb/mb_block.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `MBi_SendRequestDataPiece` | divide | `req_data_piece_idx = (u8)((req_data_piece_idx + 1) % req_data_piece.num)` | by req_data_piece num | safe: callers: MBi_SendRequestDataPiece is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/nitro/mb/mb_fileinfo.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `MBi_MakeBlockInfoTable` | divide | `u16 next_block_head = (u16)(seg_headB[i] + (u16)((si->size + mbc->block_size_max - 1) / mbc->block_size_max))` | by mbc block_size_max | safe: guarded: block_size_max is MB_COMM_CALC_BLOCK_SIZE(p_sendlen), the parent's send size less its header; the send size is the default or one MBi_IsCommSizeValid accepted (at least MB_COMM_P_SENDLEN_MIN, sizeof(MBDownloadFileInfo)), well above the header |

## `src/lib/nitro/os/os_message.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `OS_SendMessage` | divide | `lastIndex = (mq->firstIndex + mq->usedCount) % mq->msgCount` | by mq msgCount | safe: guarded: reached only past `while (msgCount <= usedCount)`, so msgCount > usedCount >= 0 |
| `OS_ReceiveMessage` | divide | `mq->firstIndex = (mq->firstIndex + 1) % mq->msgCount` | by mq msgCount | safe: guarded: reached only past `while (usedCount == 0)`, and a queue holds at most msgCount messages (send and jam wait while msgCount <= usedCount), so msgCount >= usedCount > 0 |
| `OS_JamMessage` | divide | `mq->firstIndex = (mq->firstIndex + mq->msgCount - 1) % mq->msgCount` | by mq msgCount | safe: guarded: reached only past `while (msgCount <= usedCount)`, so msgCount > usedCount >= 0 |

## `src/lib/nitro/spi/tp.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `TP_CalcCalibrateParam` | divide | `CP_SetDiv32_32(((u32)rx_width) << TP_CALIBRATE_DOT_SCALE_SHIFT, (u32)dx_width)` | CP_SetDiv32_32 by ( u32 ) dx_width | safe: guarded: TP_CalcCalibrateParam returns 1 first when dx1 == dx2, so dx_width is not 0 |
| `TP_CalcCalibrateParam` | divide | `CP_SetDiv32_32(((u32)ry_width) << TP_CALIBRATE_DOT_SCALE_SHIFT, (u32)dy_width)` | CP_SetDiv32_32 by ( u32 ) dy_width | safe: guarded: TP_CalcCalibrateParam returns 1 first when dy1 == dy2, so dy_width is not 0 |

