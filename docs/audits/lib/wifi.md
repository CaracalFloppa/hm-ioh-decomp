# Boundary audit: lib/wifi

The divide sites of the library sources under `src/lib/wifi/`. Library code is attributed vendor source: it gets verdicts and notes, never a code change. A library's page lists the divide class only (a divide by zero is what the game's data or a mod can reach through a library call). Each row's verdict is the reviewer's: `safe:` and why the divisor is never 0, or `bug:` and what goes wrong (the bug is then an entry of evidence/library_bugs.toml, in docs/bugs.md). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (what reaches it is never 0) or `callers` (no caller passes 0, or nothing in IoH's link calls it); each `data` / `callers` one is an invariant in [libraries.md](../../systems/libraries.md)'s "For modders" section.

## `src/lib/wifi/dwc_ranksession.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `my_rand` | divide | `s_local_seed = (g_session.key1 * s_local_seed + g_session.key2) % g_session.key3` | by g_session key3 | safe: guarded: g_session.key3 is set only by DWCi_RankingValidateKey, which keeps it only with exactly one bit set (never 0), and DWCi_RankingSessionPutAsync / GetAsync encrypt (my_rand) only once validated == TRUE |

## `src/lib/wifi/gamespy/src/GameSpy/GP/gpiProfile.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `gpiProfilesTableHash` | divide | `return (profile->profileId % numBuckets)` | by numBuckets | safe: callers: hashtable.c calls a hash with its table's bucket count; this table is made with 4 (gpiInitProfiles' TableNew) |

## `src/lib/wifi/gamespy/src/GameSpy/common/gsLargeInt.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `gsiLargeIntSubDivide` | divide | `aboveBits /= divisor[dlen-1]` | by divisor dlen 1 | safe: guarded: gsiLargeIntDiv strips the divisor's leading zero digits and returns first when none is left, so its top digit divisor[dlen-1] is not 0 |
| `gsLargeIntPowerMod` | divide | `while ( (k > 1) && (gsi_u32)((k - 1) * (k << ((k - 1) << 1)) / ((1 << k) - k - 1)) >= expHighBit - 1 )` | by 1 k k 1 | safe: guarded: the loop runs while k > 1 (checked first by &&), and for k >= 2, (1 << k) - k - 1 is at least 1 |
| `gsLargeIntPowerMod` | divide | `kdigits = (expHighBit+(k-1)) / k` | by k | safe: guarded: k starts at 8 and the loop above stops at 1, so k >= 1 |
| `gsLargeIntPowerMod` | divide | `if ((bitReadIndex % k) != 0) bitReadIndex += k - (bitReadIndex % k)` | by k | safe: guarded: k is 1..8 (the loop above stops at 1) |

## `src/lib/wifi/gamespy/src/GameSpy/common/gsMemory.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `_gsi_memalign` | divide | `void *ptr = calloc((size)/(boundary), (boundary))` | by boundary | safe: callers: _gsi_memalign is not in IoH's ROM (src/lib/wifi/IMPORT.md: DWC installs its own allocators with gsiMemoryCallbacksSet) |
| `MEM_CHUNK_POOLFillMemoryTable` | divide | `s= ((start_address - _HeapStart) * (TableSize>>4)) / (_HeapSize>>4)` | by _HeapSize 4 | safe: callers: compiled only with GSI_MEM_MANAGED, which IoH's build does not define: not in the ROM |
| `MEM_CHUNK_POOLFillMemoryTable` | divide | `e= (( end_address - _HeapStart) * (TableSize>>4)) / (_HeapSize>>4)` | by _HeapSize 4 | safe: callers: compiled only with GSI_MEM_MANAGED, which IoH's build does not define: not in the ROM |

## `src/lib/wifi/gamespy/src/GameSpy/common/gsPlatformUtil.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `current_time_hires` | divide | `return (gsi_time)(count.QuadPart * 1000000 / counterFrequency.QuadPart)` | by counterFrequency QuadPart | safe: guarded: compiled only under `#ifdef _WIN32`, so not in IoH's build; there it divides only after QueryPerformanceFrequency succeeded (haveCounter) |

## `src/lib/wifi/gamespy/src/GameSpy/darray.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ArrayInsertSorted` | divide | `n = (((char *)res - (char *)array->list) / array->elemsize)` | by array elemsize | safe: callers: elemsize is ArrayNew's elemSize, and every ArrayNew in the libraries passes a sizeof (hashtable.c passes TableNew's, a sizeof too) |
| `ArraySearch` | divide | `if (res != NULL && found) return (((char *)res - (char *)array->list) / array->elemsize)` | by array elemsize | safe: callers: elemsize is ArrayNew's elemSize, and every ArrayNew in the libraries passes a sizeof (hashtable.c passes TableNew's, a sizeof too) |

## `src/lib/wifi/gamespy/src/GameSpy/gstats/gbucket.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BucketDiv` | divide | `if (pbucket->type == bt_int) return DoSet(pbucket, bint( (*(int *)DoGet(pbucket)) / (*(int *)value)))` | by int value | safe: callers: reached only as bucketfuncs[bo_div] through gstats.h's BucketIntOp / BucketFloatOp, and every use in IoH's link (gstats.c's NewPlayer / RemovePlayer / NewTeam / RemoveTeam) passes bo_set: nothing in IoH divides a bucket |
| `BucketDiv` | divide | `if (pbucket->type == bt_float) return DoSet(pbucket, bfloat( (*(double *)DoGet(pbucket)) / (*(double *)value)))` | by double value | safe: callers: reached only as bucketfuncs[bo_div] through gstats.h's BucketIntOp / BucketFloatOp, and every use in IoH's link (gstats.c's NewPlayer / RemovePlayer / NewTeam / RemoveTeam) passes bo_set: nothing in IoH divides a bucket |
| `BucketAvg` | divide | `if (pbucket->type == bt_int) return DoSet(pbucket, bint( ((((*(int *)DoGet(pbucket)) * pbucket->nvals) + (*(int *)value)) / (++pbucket->nvals))))` | by pbucket nvals | safe: guarded: the AVG macro divides by the bucket's count after its pre-increment; nvals starts at 1 (BucketNew) or 0 (BucketSet) and only AVG moves it, by one, so the divisor is at least 1 until 2^31 averages wrap it; no use in IoH's link averages (they pass bo_set) |
| `BucketAvg` | divide | `if (pbucket->type == bt_float) return DoSet(pbucket, bfloat( ((((*(double *)DoGet(pbucket)) * pbucket->nvals) + (*(double *)value)) / (++pbucket->nvals))))` | by pbucket nvals | safe: guarded: the AVG macro divides by the bucket's count after its pre-increment; nvals starts at 1 (BucketNew) or 0 (BucketSet) and only AVG moves it, by one, so the divisor is at least 1 until 2^31 averages wrap it; no use in IoH's link averages (they pass bo_set) |
| `BucketHash` | divide | `return (int)(hashcode % numbuckets)` | by numbuckets | safe: callers: hashtable.c calls a hash with its table's bucket count; this table is made with 32 (NewBucketSet's TableNew) |

## `src/lib/wifi/gamespy/src/GameSpy/gt2/gt2Socket.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `gti2ConnectionHash` | divide | `return (int)(((connection->ip * connection->port)) % numBuckets)` | by numBuckets | safe: callers: hashtable.c calls a hash with its table's bucket count; this table is made with 32 (gti2CreateSocket's TableNew2) |

## `src/lib/wifi/gamespy/src/GameSpy/qr2/qr2.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `gs_encrypt` | divide | `x = (uchar)((x + 1) % key_len)` | by key_len | safe: callers: key_len is strlen of the matching's secret key (qr2_init_socket from DWCi_GetMatchCnt()->secretKey), which DWC_InitFriendsMatch copies from the game's call: IoH passes "iCyIlW" (Wifisystem.cpp), 6 characters; an empty key would divide by 0 |

## `src/lib/wifi/gamespy/src/GameSpy/serverbrowsing/sb_server.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `StringHash` | divide | `return (int)(hashcode % numbuckets)` | by numbuckets | safe: callers: StringHash's callers pass a table's bucket count, the constants LIST_NUMKEYBUCKETS and NUM_BUCKETS (TableNew2 in sb_server.c) |

## `src/lib/wifi/gamespy/src/GameSpy/serverbrowsing/sb_serverlist.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `StringHash` | divide | `return (int)(hashcode % numbuckets)` | by numbuckets | safe: callers: its one caller passes NUM_MASTER_SERVERS, a constant |
| `InitCryptKey` | divide | `slist->mychallenge[(i * seckey[i % seckeylen]) % LIST_CHALLENGE_LEN] ^= (char)((slist->mychallenge[i % LIST_CHALLENGE_LEN] ^ key[i]) & 0xFF)` | by seckeylen | safe: data: seckeylen is the length of the GameSpy secret key DWC gives ServerBrowserNew (the game's key string, not empty) |

## `src/lib/wifi/nitro-dwc/libraries/auth/src/dwc_http.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `DWC_Http_GetRecvProgress` | divide | `int recvsize = http->receivedbody_len / http->content_len` | by http content_len | bug: Content-Length: 0 makes content_len 0, past the `< 0` test, and the body length is divided by it; DWC_Http_GetRecvProgress is dead-stripped from IoH's link, so only a mod that calls it meets it (the runtime's _s32_div_f then returns the dividend) |

## `src/lib/wifi/nitro-dwc/libraries/base/src/dwc_match.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `DWCi_RandomizeServers` | divide | `eval[i] = (100 * stEvalRate[i]) / sum + (i > 0 ? eval[i - 1] : 0)` | by sum | safe: guarded: the function returns first with at most one server, so sum adds at least two of stEvalRate's entries (3, 3, 2, 2, 1, 1), at least 4 |

## `src/lib/wifi/nitro-dwc/libraries/gs/gt2/gt2Auth.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `gti2GetResponse` | divide | `chalrand = abs((challenge[((i * challenge[i]) + GT2ChallengeKey[(i + challenge[i]) % keylen]) % GTI2_CHALLENGE_LEN] ^ GT2ChallengeKey[(i * 17991 * cchar) % keyl` | by keylen | safe: data: keylen is strlen of GT2ChallengeKey, the library's constant key string, not empty |

## `src/lib/wifi/nitro-wifi/libraries/cps/src/network.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `byte2a` | divide | `*d++ = val / div + '0'` | by div | safe: callers: byte2a is dead-stripped from IoH's link: no code in the ROM |
| `byte2a` | divide | `val %= div` | by div | safe: callers: byte2a is dead-stripped from IoH's link: no code in the ROM |
| `tostring` | divide | `digit = v % radix` | by radix | safe: callers: tostring is dead-stripped from IoH's link: no code in the ROM |
| `tostring` | divide | `v /= radix` | by radix | safe: callers: tostring is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/wifi/nitro-wifi/libraries/ssl/src/biginteger.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `CPSi_big_div` | divide | `guess = get64bits(cca + digits_b) / msd` | by msd | safe: guarded: reached only with digits_b > 0, so b's top digit is not 0 and msd, built from it, is not 0 |

## `src/lib/wifi/setup/aoss_cipher.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `RC4init` | divide | `stateindex = (stateindex + key[keyindex] + t) % ctx->SizeOfState` | by ctx SizeOfState | safe: guarded: runs inside `for (counter = 0; counter < size; ...)` with SizeOfState = size, so it is at least 1 |
| `arcfour_byte` | divide | `x = (ctx->x + 1) % ctx->SizeOfState` | by ctx SizeOfState | safe: guarded: arcfour_byte runs only from RC4encrypt's loop over the same SizeOfData bytes RC4init was given, so SizeOfState is at least 1 |
| `arcfour_byte` | divide | `y = (sx + ctx->y) % ctx->SizeOfState` | by ctx SizeOfState | safe: guarded: arcfour_byte runs only from RC4encrypt's loop over the same SizeOfData bytes RC4init was given, so SizeOfState is at least 1 |
| `arcfour_byte` | divide | `return state[(sx + sy) % ctx->SizeOfState]` | by ctx SizeOfState | safe: guarded: arcfour_byte runs only from RC4encrypt's loop over the same SizeOfData bytes RC4init was given, so SizeOfState is at least 1 |
| `MakeKey` | divide | `pos = ID % weplen` | by weplen | safe: callers: weplen is CryptSeqNo's Keylen; every caller passes the length of "MELCO" (5, or 6 with sizeof, which counts the zero at its end) |

## `src/lib/wifi/setup/deque.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `DWCi_QUElPushBack` | divide | `s32 next = FX_ModS32(q->back + 1, q->length)` | FX_ModS32 by q -> length | safe: callers: the modulus is the queue's slot count + 1, which only DWCi_QUElForm writes (deque.c:20); every queue in the ROM is formed with a count of 8, 32, 64 or 128 (message.c:51, archive.c:71, font.c:69, cell.c:47, objVram.c:46, obj.c:32, task.c:57-58 with POOL_SIZE 128 / 32), so it is 9..129 |
| `DWCi_QUElPopBack` | divide | `q->back = FX_ModS32(q->back + q->length - 1, q->length)` | FX_ModS32 by q -> length | safe: callers: the modulus is the queue's slot count + 1, which only DWCi_QUElForm writes (deque.c:20); every queue in the ROM is formed with a count of 8, 32, 64 or 128 (message.c:51, archive.c:71, font.c:69, cell.c:47, objVram.c:46, obj.c:32, task.c:57-58 with POOL_SIZE 128 / 32), so it is 9..129 |

## `src/lib/wifi/setup/effect.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `taskFade` | divide | `value = FX_DivS32(prm->elapsed << 4, prm->frame)` | FX_DivS32 by prm -> frame | safe: callers: frame is DWCi_EFFlFade's / DWCi_EFFlWait's; every caller in the Wi-Fi setup passes a constant of 8 or more |

## `src/lib/wifi/setup/sceneSetApList.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `initScrollBar` | divide | `pos = FX_DivS32(Pos * MemSsal->distBar, MemSsal->distScroll)` | FX_DivS32 by MemSsal -> distScroll | safe: guarded: kind != 0 only with more than 4 access points, and then distScroll = (apNum - 4) * 28 is not 0 |
| `draw` | divide | `Pos = FX_DivS32(DWCi_SBlGet() * MemSsal->distScroll, MemSsal->distBar)` | FX_DivS32 by MemSsal -> distBar | safe: guarded: the scroll bar's events come only when it exists (kind != 0 in initScrollBar: more than 4 access points), when distBar is 31 or 55 |
| `taskUp` | divide | `pos = FX_DivS32(Pos * MemSsal->distBar, MemSsal->distScroll)` | FX_DivS32 by MemSsal -> distScroll | safe: guarded: the up / down scroll runs only with more than 4 access points (the list scrolls), when distScroll = (apNum - 4) * 28 is not 0 |
| `taskDown` | divide | `pos = FX_DivS32(Pos * MemSsal->distBar, MemSsal->distScroll)` | FX_DivS32 by MemSsal -> distScroll | safe: guarded: the up / down scroll runs only with more than 4 access points (the list scrolls), when distScroll = (apNum - 4) * 28 is not 0 |

## `src/lib/wifi/setup/scrollBar.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `playSound` | divide | `else if (pos < 6) vol = FX_DivS32(127, 6 - pos)` | FX_DivS32 by 6 - pos | safe: guarded: under `pos < 6`, so 6 - pos is at least 1 |
| `playSound` | divide | `else if (pos < 6) pit = FX_DivS32(512, 6 - pos) - 256` | FX_DivS32 by 6 - pos | safe: guarded: under `pos < 6`, so 6 - pos is at least 1 |

