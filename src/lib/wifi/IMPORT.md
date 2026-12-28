# Wi-Fi library sources in IoH ov008 (and libVCT in ov005)

The files in `nitro-wifi/`, `nitro-dwc/` and `gamespy/` come from public sources of these libraries, each at the path it
has there (`<lib>/<path>` here is `vendor/<lib>/<path>`; libVCT's are in `src/lib/vchat/`, below). Some are unchanged. Where
the game has another version of a file, the copy here was changed to that version, and this page says how. The game was
linked with NitroWiFi 2.1.30003, NitroDWC 3.0.30001 and a GameSpy SDK of mid-2007.

| dir | source | commit | license |
|---|---|---|---|
| `nitro-wifi/` | https://github.com/ntrtwl/NitroWiFi (NitroWiFi 2.1.30003, the IoH version) | 9b762d812906b941d9e2d35cf16be7a44586a884 | none stated; same author and terms as the vendored NitroSDK (ntrtwl/NitroSDK) |
| `nitro-dwc/` | https://github.com/ntrtwl/NitroDWC (NitroDWC 2.2.30008 with its bundled GameSpy copy; IoH has 3.0.30001) | 9136bfa0bf3a5123ce560e6cd47017456e4c130b | none stated; as above |
| `gamespy/` | https://github.com/nitrocaster/GameSpy (the GameSpy SDK released by IGN, 2007-12-12 snapshot) | d1deb2d1a951cf77933dda040b8d311cc09815a7 | BSD-3-Clause, notice below |
| `nitro-wifi/libraries/ssl/` | https://github.com/ntrtwl/NitroWiFi pull request #4, "decompile ssl" (libssl, which the pinned tree ships only as `libssl.a`; vendor/nitro-wifi-ssl) | 040f28a557428ee72c91296c4067349202892052 | as `nitro-wifi/` |
| `nitro-dwc/libraries/ac/` | https://github.com/ntrtwl/NitroDWC pull request #14, "decompile ac" (vendor/nitro-dwc-ac) | 2ec6806fcd37abf57f60281e15a88be25b4f3e4f | as `nitro-dwc/` |
| `nitro-dwc/libraries/auth/` | https://github.com/ntrtwl/NitroDWC pull request #15, "decompile auth" (vendor/nitro-dwc-auth) | 969466cb84c7bd1d8fd649450e4104b33a4cc474 | as `nitro-dwc/` |
| `../vchat/` | https://github.com/ntrtwl/libvct (a reconstruction of libVCT 1.3.1, NitroDWC's voice-chat library; IoH links 1.1.1, in ov005) | 233a224c5e3ff25760ff5bec7b0e14d8f0068bd9 | no license file; used with attribution, at the top of each file |

Most headers stay in `vendor/`, where `kiloflop setup` puts the pinned commits; the ones that differ in the game's version are in
`common/wifi_include/` or beside the sources. ntrtwl's repositories also hold Nintendo's prebuilt `.a` archives. Nothing
links against them. They were a reference for names, for `dwc_ranksession.c` (`libdwcranking.a`) and for the setup screens in
`setup/` (`libdwcutil.a`). Overlay 5 begins with `dwc_ranksession.c`; its header comment says where its names are published.
[wh/](wh/README.md) is NitroSDK's wireless helper.

## The setup screens (`setup/`)

The files in `setup/` are rebuilt so that they compile to the game's bytes. The reference was Nintendo's prebuilt
`libdwcutil.a` (NitroDWC 2.2) with its debug information. Names that the projects below have for the same things
are kept. The others are ours, from what the code does. `md5.c` is RSA's MD5 and `rijndael-alg-fst.c` the Rijndael
reference code, each with its authors' notice (NOTICE.md).

| project | commit | license |
|---|---|---|
| https://github.com/Project-Holon/aletheia | 0e405aba | MIT for its tools and documents; its `src/` has no license grant |
| https://github.com/fuddlesworth/pokebw2 | 0d9be105 | GPL-3.0; names only, no code |
| https://github.com/CacaBueno64/ie3ogres | faade08d | no license file |
| https://github.com/jwfeniello/Warioware-D.I.Y.-decomp | d234033a | no license file |
| https://github.com/RushRE/SonicRushAdventure-Decomp (`dwc_mov_wh`, `dwc_mov_mbp`) | fb9b7e4d | no license file |

## How they build

`libraries.toml` has each library's flags and compiler: NitroWiFi 2.0/sp1p2, NitroDWC and GameSpy 2.0/sp2p2.
`common/wifi_include/<library>/` has the headers that differ in the game's version, and `common/wifi_stub/` the C library
headers that are missing or incomplete in `vendor/msl-include`.

- Nintendo's build of the GameSpy SDK: `-DGSI_DOMAIN_NAME="gs.nintendowifi.net"` (every host name, as in
  DWC's own `nonport.h`), and `sprintf` is the SDK's `OS_SPrintf` (`-Dsprintf=OS_SPrintf`; MSL's `sprintf`
  is only called by game code).
- `common/wifi_stub/string.h` is MSL's `<string.h>` with the `mem*` declarations vendor/msl-include's copy
  lacks. mwcc treats `memcpy`/`memset` as builtins only when they are declared from `<string.h>` (or
  `<cstring>`/`<memory.h>`), and then expands small constant ones inline: `memset(p, 0, 8)` as two `str` on
  an aligned local, eight `strb` otherwise; `memcpy` as byte copies or a two-bytes-per-pass loop. Undeclared
  (the stub copy) they stay calls.
- The game's linker left out what nothing referenced: such a function is in the source, but has no address in
  `symbols.txt`. It cannot be cut from the source instead, because the compiler numbers and orders a file's strings over
  the whole file. The SDK's `.version` id strings (`SDK_MIDDLEWARE_STRING`) are in the ARM9 module, after `BuildInfo`.
- In ov008's `symbols.txt` a static function or anonymous literal (`@123`, `__func__$45`) inside an
  library file carries its object name and `local`, an `SDK_WEAK_SYMBOL` one `weak`.

## Where the game's version differs from the public one

IoH's GameSpy is a mid-2007 snapshot (GP 1.11/1.12.0x, ghttp 1.10.00); the public release is 12-2007.
These files were changed to IoH's version (`diff` one against `vendor/` to see the change):
- Header comments were longer: most GameSpy files have their asserts' `__LINE__` 4 (gbucket.c: 5) lines
  later in IoH. The text is lost, so blank lines stand in for it at the top of the file.
- `GP/gpiUtility.c`: no `gpiValueForKeyWithIndex` (it came with the 1.12.06 block lists).
- `GP/*.h`, `GP/gpiProfile.c`: no block list (1.12.06): `GPIProfile` without `blocked`, `blockIndex`,
  `buddyOrBlockCache` (32 bytes), `GPIProfileList` without `numBlocked`, no block-list functions; the profile
  table has 4 buckets, not 32. The whole GP header set sits next to the sources.
- GP is 1.12.00/1.12.01 (2007-08): before 1.12.02's uniquenick search across namespaces (no `"\\namespaces\\"`
  in retail), 1.12.03's PS3 NP sync (the asserts in `gpi.c` and `gpiConnect.c` sit where the `_PS3` blocks are
  absent) and 1.12.06's block list and list retrieval on login. So: `gp.h` has `GP_INFO_CACHING_BUDDY_ONLY`
  and no block API or `GP_ADDBLOCK`/`GP_REMOVEBLOCK` codes, `gpi.h` `infoCachingBuddyOnly`, no `_PS3` fields and
  `GPI_SDKREV` without `GPI_NEW_LIST_RETRIEVAL_ON_LOGIN` (retail sends `\sdkrevision\3`), `gpiSearch.h` no
  namespace list, `GPProfileSearchMatch` without `namespaceID` (no `"namespaceid"` in retail; 172 bytes);
  `gpiSearch.c` without `gpiProfileSearchUniquenick` and its `\searchunique\` request; `gp.c` without `gpProfileSearchUniquenick*` and the block API, `gpDisconnect` without
  1.12.06's state note; `gpi.c` without the `\bdy\`/`\blk\` messages; `gpiBuddy.c` without the
  `if (!profile->blocked)` wrappers and `gpiProcessRecvBuddyList` (its asserts sit 4 lines lower; nothing pins
  where, so the blank lines stand where `gpiProcessRecvBuddyList` was); `gpiConnect.c`'s
  `gpiDisconnectCleanupProfile` keeps buddy status when caching buddies only (the leak 1.12.06 fixed).
- `GP/gpiUtility.h`: `GPI_READ_SIZE` is 2 KB (Nintendo's, as in DWC's bundled `gs/gp`), not 16 KB.
- `GP/gpiBuffer.c`: `gpiRecvToBuffer` stores the reallocated buffer and its size back into the
  `GPIBuffer` as soon as it grows (retail's `stm` right after `gsirealloc`; the two lines also put every later
  assert 2 lines lower, as retail has them). With the 4-line header shift and IoH's 2 KB `GPI_READ_SIZE` the
  whole file matches, `gpiSendBufferToPeer` included (1.11's UDP layer); it replaces DWC's bundled copy, which
  only matched the last two functions.
- `GP/gp.c`: IoH's `gpGetBuddyStatus` answers from the new-style status info for a buddy that has it and is
  offline, else from the old status as before (retail code; not in any public GP).
- `GP/gpiConnect.c`: `gpiSendNewuser`'s `useAlternateEncoding` is not `const`: as a `const` local there mwcc
  emits an unreferenced 4-byte `.rodata` copy that retail does not have (same code either way).
- `GP/gpiPeer.c`: only the 4-line header shift.
- `ghttp/ghttpPost.c`: with the pre-RevoEX encryptor, the two engine tests are `mEngine == None` with the
  plain-text path first (retail's order), no `mEncryptOnBuffer`.
- `ghttp/ghttpMain.c`: retail's `ghiHandleStatus` dispatches 401..410 through a jump table; every public copy
  (and DWC's) compiles to compares, so Nintendo's copy had one more case label in 401..410 that shares `default`.
  402 and 405 to 409 all compile to the same bytes, so which of them it was can't be told; `case 402:` stands for it. Retail's assert
  `__LINE__`s equal the vendored file's, so with the label's extra line, one of the three blank lines after
  the `...A` prototypes goes (header padding -1 before the label, 0 after it).
- `nonport.c` (unchanged): IoH links GameSpy's deprecated `nonport.c`, which `#include`s
  `common/gsPlatform.c`, `gsPlatformSocket.c`, `gsPlatformThread.c`, `gsPlatformUtil.c`, `gsDebug.c`, `gsAssert.c`
  and `gsMemory.c` as one translation unit: one `.bss` block serves `getlocalhost`'s
  statics, `GSINitroErrno` and gsMemory's callbacks (`gsimalloc` loads `.bss+8`), and one `.data` block
  `gsDebugAssertHandler` and `randomnum` (`Util_RandSeed` stores to `.data+4`). Built as separate files these
  offsets cannot match. Two included files are IoH revisions, in the tree beside it:
  - `common/gsMemory.c`: `memmanagercallbacks` has no initializer. Retail keeps it in `.bss` (+8..+0x18,
    between `GSINitroErrno` and `getlocalhost`'s statics), and `_gsi_malloc` / `_gsi_free` / `_gsi_realloc` /
    `_gsi_memalign`, which the 12-2007 initializer references, are not in retail: DWC installs its allocators
    with `gsiMemoryCallbacksSet`.
  - `common/gsPlatformUtil.c`: its `_NITRO` branch also includes `nitro/gsTimerNitro.c` (nothing includes it in
    the 12-2007 tree). Retail's `time` (gsTimerNitro.c's, assert at line 12) sits inside the unit, between the
    socket code and `gsiStartResolvingHostname`, and `current_time` / `current_time_hires` assert one line
    later than the 12-2007 file (583 / 698): placed in `gsPlatformThread.c` instead, those two differ.
- `qr2/qr2.c`, `qr2/qr2.h`: QR2 before 3.03.03 (2007-11-05, "Added clientconnected callback (ACE
  functionality)") and 3.03.04 (`qr2_shutdown` frees the ACE negotiate list): no `cc_callback` /
  `qr2_register_clientconnected_callback`, no `NatNegProgressCallback` / `NatNegCompletedCallback`, no
  `NNThink()` in `qr2_think`, no natneg-query forwarding (`NNProcessData`) in `qr2_parse_queryA`, no
  `NNFreeNegotiateList()` in `qr2_shutdown`; and without the `QR2_IP_FILTER` deny callback
  (`denyresp2_ip_callback`, its register function and the filter in `qr2_parse_queryA`). The client
  message's natneg cookie is byte-swapped in the callback's argument after the `nn_callback` test, as in DWC
  2.2's bundled qr2.c. With these, the whole file compiles to retail's bytes (33 functions, 7,248 B).
- `wifi_stub/stdio.h`: MSL's `<stdio.h>` plus `EOF` (vendor/msl-include's parts lack it).
- `wifi_stub/time.h`: `time_t` is `long`: `gpiProcessPeers`' `time(NULL) > peer->timeout` is a signed compare.
- `ghttp/ghttpConnection.c`: no 1.10.04 (2007-11-27) hostname-thread cancel in `ghiFreeConnection`; in
  `ghiRedirectConnection` the older form (cancel, free, clear the handle).
- `gt2/gt2Main.c`: Nintendo's re-entry guard in `gt2CloseAllConnectionsHard` (`calling_closeall`, as in
  DWC's bundled `gs/gt2/gt2Main.c`); its header is 2 lines longer, not 4, which the guard's static makes up.
- `ghttp/*.h`: `GHIEncryptor` as before the RevoEX SSL support (1.10.01, 2007-10): no `mSessionStarted`,
  `mEncryptOnBuffer`, `mEncryptOnSend`, `mLibSendsHandshakeMessages`, `mStartFunc` (the layout DWC's bundled
  copy still has). The whole header set sits next to the sources so their own includes find it first.
- `ghttp/ghttpCommon.c`: with that encryptor, `ghiDoReceive`/`ghiDoSend` always use the socket (no
  `ghiEncryptorSslDecryptRecv`/`EncryptSend` branch), and `ghiTrySendThenBuffer` encrypts into the buffer
  whenever the session is established.
- `ghttp/ghttpEncryption.c`: DWC's bundled copy shows the older file: no RevoEX engine, the engine switch
  closed as DWC's is (7 lines shorter before the GameSpy engine, by the asserts), and
  `ghttpSetRequestEncryptionEngine` as there (no `Default` engine) but setting the GameSpy engine's functions.
  Those are `ghttpEncryptorSsl{Init,Cleanup,Encrypt,Decrypt}Func` (retail `__func__` strings); there is no
  start function: `ghttpEncryptorSslInitFunc` also queues the client hello.
- `ghttp/ghttpProcess.c`: `ghiDoSocketInit` picks the GameSpy engine for https and leaves its init to
  `ghiDoSecuringSession` (init, then the handshake exchange); every SSL path encrypts into the buffer.
  Nintendo's change in DWC's copy: `ghiDoReceivingHeaders`/`ghiDoReceivingFile` take their receive buffer
  from `gsimalloc` instead of the stack (`goto end` frees it). The asserts put IoH's file 3 lines longer
  before `ghiDoPosting`; the padding sits in `ghiDoSecuringSession`.

- `serverbrowsing/sb_serverlist.c`: unchanged; it builds to retail's bytes with `wifi_stub/ctype.h` (MSL's
  `<ctype.h>` with its inline `tolower`, which vendor/msl-include's copy lacks: retail has no `tolower` function).
  Its `strcasecmp` and `sb_server.c`'s `strncasecmp` are MSL's (nothing
  maps them to `stricmp` / `strnicmp`, in DWC's `nonport.h` either).
- `serverbrowsing/sb_serverbrowsing.c` + `sb_internal.h`: Server Browsing 2.06.00 (08-06-2007), the
  pre-ACE revision (as `qr2.c`): the 12-2007 file without 2.06.01's `ServerBrowserConnectToServer` (its natneg
  include, `NatNegProgressCallback` / `NatNegCompletedCallback`, `NNThink` in `ServerBrowserThink`, the
  `ConnectCallback` store) and 2.06.02's `NNFreeNegotiateList` in `ServerBrowserFree`; `struct _ServerBrowser` has
  no `ConnectCallback` (retail: `instance` at +0x83C of 0x840). The other serverbrowsing files see this header too.
- `natneg/nninternal.h`: Nintendo's retry and wait values, as DWC's bundled copy has them (`PING_RETRY_COUNT` 12,
  `PARTNER_WAIT_TIME` 10000); `natneg.c` itself unchanged. GameSpy's `snprintf` is the SDK's `OS_SNPrintf`
  (`-Dsnprintf=OS_SNPrintf`, as for `sprintf`).

- `gt2/gt2Message.c`: IoH's revision (noted at the file's end, keeping the asserts' lines): gti2HandleMessage
  steps past an app message's second magic string by `GTI2_MAGIC_STRING_LEN`, not `socket->protocolOffset`.

- `gt2/gt2Utility.c`: the 12-2007 file (`srcIP` starts at 0 in `gt2StringToAddress`, which DWC's
  bundled copy lacks) three lines lower: retail's assert is at line 129, the vendored file's at 126. The lines stand
  at the top (nothing pins where); it replaces DWC's bundled copy.

- `gt2/gt2Socket.c`: IoH's revision (noted at the file's end): gti2SocketSend tests `WSAENOBUFS` /
  `WSAEWOULDBLOCK` twice in a row, as retail does; written as the same else-if repeated (its real form is unknown).

IoH's NitroDWC is 3.0.30001; the vendored one is 2.2. No 3.x source is public, so the 3.0 changes are written
from retail's code. Their names come from a decomp of a later Wii DWC (Mario Strikers Charged,
github.com/yannicksuter/mscharged-decomp, whose Korean build has the same changes) where it has the same code, and are
marked as such below; the rest are ours. Patched headers sit in `common/wifi_include/nitro-dwc/`:
- `base/dwc_error.h`: one more `DWCError` after `DWC_ERROR_PROF_HTTP` (retail's `DWC_GetLastErrorEx` table has 21
  entries; the new one is a "show error" type). It is named `DWC_ERROR_DB_ANY` as in the Wii decomp.
  `DWC_ECODE_TYPE_TRANS_QUEUE` (-630, ours) is the code `DWCs_Send` sets when the reliable queue is full.
- `base/dwc_ranking.h`: `DWC_RNK_PROCESS_TIMEOUT` after `DWC_RNK_PROCESS_NOTASK`, `DWC_RNK_STATE_TIMEOUT` before
  `DWC_RNK_STATE_ERROR` (Wii names; retail's values). `dwc_ranking.c`: a request times out after 30 s
  (`DWC_RnkProcess` cancels it, sets the `GHTTP_ANY` error -98070 and returns `DWC_RNK_PROCESS_TIMEOUT`), timed by
  `DWCi_RankingCheckTimeout` (ours) on a file-static start tick; a separate static, as a third
  `g_rankinginfo` field reschedules `DWC_RnkInitialize`.
- `base/dwc_reliable.h`: the reliable-send queue (`DWCi_InitReliableQueue`, `DWCi_CleanupReliableQueue`,
  `DWCi_ProcessReliableQueue`, `DWCi_InsertReliableQueue`: Wii names), a file of its own just before
  `dwc_transport.c` (imported, see `dwc_reliable.c` below). `dwc_transport.c` initializes, runs and cleans it up, and `DWCs_Send`
  queues a reliable message when the queue is busy or `gt2Send` fails. `DWCi_ClearTransConnection` resets
  the receive buffer too.
- `gt2/gt2.h`: `gt2Send` returns `GT2Result` (as in the GameSpy copy), which `DWCs_Send` tests.
- `dwc_memfunc.c`: `DWC_Free` passes its `size` argument on to the free function.
- `base/dwc_account.h`, `dwc_account.c`: friend data has three more flags (`AUTHORIZED`, `MUTUAL_BUDDY`,
  `REQUEST_SENT`, bits 3..5) with their tests and setters (`DWCi_IsBuddyFlagSet`, `DWCi_IsFriendAuthorized`,
  `DWCi_IsFriendRequestSent`, `DWCi_SetFriendAuthorized`, `DWCi_SetMutualBuddyFlag`, `DWCi_SetFriendRequestSent`:
  Wii names); `DWC_IsBuddyFriendData` also wants the authorized flag and `DWC_ClearBuddyFlagFriendData` clears
  all four, whatever the data type. Friend keys have two generators (`DWCiFriendKeyGenerator`: the CRC-8 one and
  an MD5 one, Wii names): new keys use MD5, a key is valid under either, and `DWC_GetGsProfileId` no longer checks
  it before converting. Retail's `DWC_Acc_CreateFriendKey` treats any method but CRC as MD5 (`default:` shares the
  MD5 case).
- `base/dwc_friend.h`: `DWCFriendControl` ends with `reverseBuddyTargets` (Wii name; 96 bytes, so `matchcnt`
  is at 888 in `DWCFriendsMatchControl`), and the stats connection is closed between
  `DWCi_BeginCloseStatsConnection` and `DWCi_EndCloseStatsConnection` (Wii names; in `dwc_friend.c`).
- `gp/gp.h`: DWC 3.0 builds against a GP 1.12-era header: `GP_RECV_BUDDY_UTM`, `GP_RECV_BUDDY_AUTH`,
  `GP_RECV_BUDDY_REVOKE`, `gpInitialize`'s partner ID, `GPBuddyStatus.quietModeFlags`.
  It also declares `gpGetReversBuddiesList` and its `GPUniqueMatch`/`GPGetReverseBuddiesListResponseArg`
  (from GameSpy GP's `gp.h`; `dwc_friend.c` uses them).
- `gp/gpi.h`, `gp/gpiCallback.h`: `GPIConnection` as in the GP that DWC 3.0 links (our imported
  `GameSpy/GP/gpi.h`: `partnerID`, the UDP header in place of `peerSocket`, the new-style status block, so
  `lastStatusState`/`lastStatusString`/`lastLocationString` sit at 0x23c/0x3b8/0x4b8), and nine callbacks.
- `dwc_friend.c`: IoH's version sits between DWC 2.2 and the Wii R4QK01 one. It has R4QK01's reverse-buddies
  check after the server update, the request-sent and authorized flags and the stats-close guards, but none
  of R4QK01's `DWCi_SetMutualBuddyFlag` calls except the one after a reverse-buddies match, no
  `DWCi_IsUpdatingServers` (`DWCi_StopFriendProcess` keeps the 2.2 state test), and it authorizes a friend
  in the callers before `DWCi_CallBuddyFriendCallback` rather than inside it. The buddy-auth callback is void
  and unconditional. IoH doesn't have the storage-server (persistent data) API.
- `dwc_match.c`: DWC 2.2's file with four changes. The three "Match command is too long"
  clamps (`DWCi_SendMatchCommand`, `DWCi_SendSBMsgCommand`, `DWCi_SendGPBuddyMsgCommand`) are gone; NAT
  negotiation knows `nr_pingtimeout` (`DWCi_HandleNNResult` returns it, `DWCi_NNCompletedCallback` treats it like
  `nr_deadbeatpartner`); and `DWCi_ResetMatchParam` calls `DWCi_ClearMyAID` after clearing `validAidBitmap`.
  `natneg/natneg.h` shadows DWC's with the `NegotiateResult` of the GameSpy natneg it links (`nr_pingtimeout`,
  `nr_noresult`). The R4QK01 match.c (mesh matching, GT2 match commands) is far later than IoH's.
- `dwc_reliable.c`: DWC 3.0's reliable-send queue, which DWC 2.2 lacks; the whole file follows
  the Wii DWC's.
- `dwc_main.c`: GP is set up with namespace 16 and partner 11 and a buddy-authorisation callback (which the
  buddy-message callback no longer calls); `DWC_CloseConnectionsAsync` hard-closes under `ownCloseFlag`;
  `DWCi_GT2ClosedCallback` decrements the connection counts unconditionally; `DWCi_ClearMyAID` (ours; zeroes
  `aid`, called from `dwc_match.c`) follows `DWCi_IsValidAID`. `base/dwc_main.h` declares it.

### Code and names from mscharged-decomp

github.com/yannicksuter/mscharged-decomp (CC0 1.0) at b843f01b0ba78077329eaa228c9201b8c8055d9b (`b843f01b` below). Each
item also has a `/* From mscharged-decomp <path>@<commit>: ... */` comment above it in our copy. Our file paths are
under `nitro-dwc/libraries/` unless marked `wifi_include` (`common/wifi_include/nitro-dwc/`).

| Function / item | Our file | Their file@commit | Taken |
|---|---|---|---|
| `DWC_RnkPutScoreAsync`, `DWC_RnkGetScoreAsync` | `base/src/dwc_ranking.c` | `src/RVL_SDK/dwc/dwc_ranking.c@b843f01b` | timeout reset after the state change (adapted) |
| `DWC_RnkProcess` | `base/src/dwc_ranking.c` | `src/RVL_SDK/dwc/dwc_ranking.c@b843f01b` | TIMEOUT state test and the 30 s timeout branch |
| `DWC_RNK_PROCESS_TIMEOUT`, `DWC_RNK_STATE_TIMEOUT` | `wifi_include base/dwc_ranking.h` | `libs/RVL_SDK/include/dwc/dwc_ranking.h@b843f01b` | enum names |
| `DWCi_InitTransport`, `DWCi_TransportProcess`, `DWCi_ShutdownTransport` | `base/src/dwc_transport.c` | `src/RVL_SDK/dwc/R4QK01/dwc_transport.c@b843f01b` | reliable-queue init/process/cleanup calls |
| `DWCi_ClearTransConnection` | `base/src/dwc_transport.c` | `src/RVL_SDK/dwc/R4QK01/dwc_transport.c@b843f01b` | body (receive-buffer resets) |
| `DWCs_Send` | `base/src/dwc_transport.c` | `src/RVL_SDK/dwc/R4QK01/dwc_transport.c@b843f01b` | body (reliable branch) |
| `DWCi_InitReliableQueue`, `DWCi_CleanupReliableQueue`, `DWCi_ProcessReliableQueue`, `DWCi_InsertReliableQueue` | `wifi_include base/dwc_reliable.h` | `libs/RVL_SDK/include/dwc/dwc_reliable.h@b843f01b` | names and signatures |
| `DWC_IsBuddyFriendData` | `account/src/dwc_account.c` | `src/RVL_SDK/dwc/dwc_account.c@b843f01b` | body |
| `DWCi_IsBuddyFlagSet` | `account/src/dwc_account.c` | `src/RVL_SDK/dwc/dwc_account.c@b843f01b` | name |
| `DWCi_IsFriendAuthorized`, `DWCi_IsFriendRequestSent`, `DWCi_SetFriendAuthorized`, `DWCi_SetMutualBuddyFlag`, `DWCi_SetFriendRequestSent` | `account/src/dwc_account.c` | `src/RVL_SDK/dwc/dwc_account.c@b843f01b` | names and bodies |
| `DWC_Acc_CreateFriendKey`, `DWC_Acc_CheckFriendKey`, `DWC_Acc_FriendKeyToGsProfileId` | `account/src/dwc_account.c` | `src/RVL_SDK/dwc/dwc_account.c@b843f01b` | bodies (adapted: no `DWCi_Np_ToLE`, MD5 is also the default) |
| `DWC_CheckFriendKey` | `account/src/dwc_account.c` | `src/RVL_SDK/dwc/dwc_account.c@b843f01b` | MD5 generator argument |
| `DWC_ACC_FRIENDDATA_AUTHORIZED`/`_MUTUAL_BUDDY`/`_REQUEST_SENT`, `DWCiFriendKeyGenerator` | `wifi_include base/dwc_account.h` | `libs/RVL_SDK/include/dwc/dwc_account.h@b843f01b` | names, bits, enum |
| `DWCFriendControl.reverseBuddyTargets` | `wifi_include base/dwc_friend.h` | `libs/RVL_SDK/include/dwc/dwc_friend_internal.h@b843f01b` | struct field |
| `DWCi_BeginCloseStatsConnection`, `DWCi_EndCloseStatsConnection` | `wifi_include base/dwc_friend.h` | `libs/RVL_SDK/include/dwc/dwc_friend_internal.h@b843f01b` | names |
| `DWC_ShutdownFriendsMatch` | `base/src/dwc_main.c` | `src/RVL_SDK/dwc/R4QK01/dwc_main.c@b843f01b` | the stats-close guard calls |
| `DWC_ProcessFriendsMatch` | `base/src/dwc_main.c` | `src/RVL_SDK/dwc/R4QK01/dwc_main.c@b843f01b` | `gpInitialize` 16/11 and the buddy-auth callback registration |
| `DWCi_GPRecvBuddyMessageCallback` | `base/src/dwc_main.c` | `src/RVL_SDK/dwc/R4QK01/dwc_main.c@b843f01b` | body (no auth-callback call) |
| `DWCi_FriendInit` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | reverseBuddyTargets reset, `DWCi_SetFriendRequestSent(FALSE)` loop |
| `DWCi_FriendProcess` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | body (R4QK01 blocks: GP-only path, persist-think guard, INIT return, reverse-buddies request; `targetIndex = 0` declared first is ours) |
| `DWCi_StopFriendProcess` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | reverseBuddyTargets free (the 2.2 state test stays) |
| `DWCi_GPRecvBuddyAuthCallback` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | body (returns void in ours, as retail) |
| `DWCi_UpdateFriendReq` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | body (request-sent skip/set; without their mutual-buddy block) |
| `DWCi_GPProfileSearchCallback` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | body (request-sent set; the `DWCi_SetFriendAuthorized` call is ours) |
| `DWCi_GPGetInfoCallback_RecvBuddyRequest` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | body (authorize, gamecode check; `OS_SNPrintf` for their `snprintf`; without their mutual-buddy blocks) |
| `DWCi_GPGetInfoCallback_RecvAuthMessage` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | body (alreadyBuddy logic, profile test; without their mutual-buddy blocks; the `DWCi_SetFriendAuthorized` call is ours) |
| `DWCi_RefreshFriendListForth`, `DWCi_RefreshFriendListAll` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | the `DWCi_IsBuddyFlagSet` call name |
| `DWCi_BeginCloseStatsConnection`, `DWCi_EndCloseStatsConnection`, `s_bInCloseStatsConnection` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | bodies, names |
| `DWCi_GPGetReverseBuddiesCallback` | `base/src/dwc_friend.c` | `src/RVL_SDK/dwc/dwc_friend.c@b843f01b` | body and name (no `DWCi_IsUpdatingServers` test, no mutual-buddy set on a match) |
| `DWCReliableQueueNode`, the queue state, `DWCReliableSendCallback` | `base/src/dwc_reliable.c` | `src/RVL_SDK/dwc/dwc_reliable.c@b843f01b` | types, names, fields |
| `DWCi_InitReliableQueue`, `DWCi_ProcessReliableQueue`, `DWCi_ProcessReliableQueueWithCallback`, `DWCi_IsReliableQueueFree` (not in the game) | `base/src/dwc_reliable.c` | `src/RVL_SDK/dwc/dwc_reliable.c@b843f01b` | bodies, names |
| `DWCi_CleanupReliableQueue` | `base/src/dwc_reliable.c` | `src/RVL_SDK/dwc/dwc_reliable.c@b843f01b` | body and name (ours resets the queue in place instead of calling `DWCi_InitReliableQueue`) |
| `DWCi_InsertReliableQueue` | `base/src/dwc_reliable.c` | `src/RVL_SDK/dwc/dwc_reliable.c@b843f01b` | body and name (`MI_CpuCopy8` for their `DWCi_Np_CPUCopyFast`) |
| `DWCi_HandleNNResult` | `base/src/dwc_match.c` | `src/RVL_SDK/dwc/R4QK01/dwc_match.c@b843f01b` | the `nr_pingtimeout` case |
| `DWCi_NNCompletedCallback` | `base/src/dwc_match.c` | `src/RVL_SDK/dwc/R4QK01/dwc_match.c@b843f01b` | the `nr_pingtimeout` tests (in DWC 2.2's form) |
| `DWCi_SendGPBuddyMsgCommand` | `base/src/dwc_match.c` | `src/RVL_SDK/dwc/R4QK01/dwc_match.c@b843f01b` | no length check before the copy (theirs has none either) |
| `g_session` and its members, `s_local_seed`, `b64size`, `my_randinit`, `my_rand`, the statics' parameters, the locals | `src/lib/wifi/dwc_ranksession.c` | `src/RVL_SDK/dwc/dwc_encsession.c@b843f01b`, for the request headers `src/RVL_SDK/dwc/dwc_ranksession.c@b843f01b` | names |

### Libraries from pull requests (libssl, DWC ac and auth)

The pinned NitroWiFi and NitroDWC trees have these libraries only as Nintendo's prebuilt archives. Their decompilations
are pull requests of the same repositories, open in November 2026, each pinned at a commit of its own (only that library
and `include/`). They build with their parent library's flags:
- libssl: `ssl.c`, `md5.c`, `sha1.c`, `rc4.c`, `biginteger.c` whole (with
  `stubs/md5/src/dummy_md5.c` from the pinned tree after them).
- ac: `callback.c`, `close.c`, `makelist.c`, `retry.c`, `search.c`, `start.c`, `test.c`, `shop_usb.c` whole as
  they are; `dwc_ac.c`, `beacon.c`, `connect.c`, `error.c` as IoH's revisions (below). Not linked by IoH:
  `nintendospot.c`, `WDS.c` (DWC 3.0 has no Nintendo Wi-Fi Station / WDS code).
- auth: `dwc_auth.c`, `dwc_http.c`, `dwc_nastime.c`, `util_base64.c` whole as they are; `dwc_cal.c`,
  `dwc_netcheck.c` as IoH's revisions; the certificates in `dwc_ca_*.c` (data only) as they are. `dwc_svl.c`,
  `dwc_prof.c`: not linked by IoH.

IoH's NitroDWC is **older** than the pinned 2.2.30008 (built 2008-06-30): its id string is
`DWC3.0.30001.080305.0101_DWC_3_0_PLUS` (2008-03-05; `common/wifi_include/nitro-dwc/dwc_version.h`, which the
auth file's "sdkver" `%03d%03d` and `dwc_init.c`'s id string read). What IoH's bytes show of the gap, each change
in IoH's copy (`diff` it against vendor/):
- No AP spot info or AP-type override (2.2's `ACHOLD.apSpotInfo` / `overrideType`, `DWC_AC_GetApSpotInfo`,
  `DWC_AC_SetSpecifyApEx`): `ACHOLD` ends at `type` (`common/wifi_include/nitro-dwc-ac/ac.h`; `DWC_AC_Create`
  allocates 24 bytes), `DWCi_AC_SetApType` only converts the type, `error.c`'s `GetNotFoundInet` subtracts
  `hd->endType`, and `dwc_cal.c` reads the postal code from the SSID itself (`DWCi_AC_GetPostalCode`) and prints
  the AP type unclamped.
- No NULL-safety yet in `dwc_ac.c`: `acHold` has no initializer (which gives retail's `.bss` order),
  `DWCi_AC_GetPhase`, `DWCi_AC_Free` and `DWCi_AC_FreeAll` do not test it and never clear it; `DWC_AC_GetApType`
  does test it. `WCM_Init`'s `WCM_RESULT_REJECT` counts as a failure.
- `beacon.c`: a one-character SSID **or** one starting with a space is a stealth AP (`||`, 2.2 `&&`).
- `connect.c` `GetWepKey`: a user AP copies `WM_SIZE_WEPKEY` bytes of the four keys, an AOSS AP all four 5-byte
  keys (20) and clears the byte after them.
- `dwc_netcheck.c`: the 302 and Wayport bodies are copied with `strlen` bytes (2.2 `+ 1`).
- `dwc_connectinet.c`: no Nintendo Wi-Fi Station (WDS) fallback: `DWCInetControl` is 12 bytes
  (`common/wifi_include/nitro-dwc/base/dwc_connectinet.h`), no `stateOld`; `DWC_InitInetEx` selects the test
  NAS (`DWC_SetAuthServer(DWC_CONNECTINET_AUTH_TEST)`); the fatal error codes are -6 / -4 and `state - 700`
  (2.2: -50199); `DWC_UpdateConnection` clamps the AP type only from above and cleans the connection up.
- `account/dwc_init.c`: `DWC_Init` points GameSpy's memory callbacks at DWC's allocator
  (`gsiMemoryCallbacksSet(DWCi_GsMalloc, DWCi_GsFree, DWCi_GsRealloc, DWCi_GsMemalign)`, declared in IoH's
  `nonport.h`), as IoH's GameSpy (gsimalloc through the callback table) needs; the middleware id string is in the ARM9 module.
- Names: every name these files define or call was checked against the symbol tables of Nintendo's prebuilt
  archives in the pinned repositories' history (`libssl.a`, `libdwcac.a`, `libdwcauth.a`, ...). Seven differ in
  the pull requests and IoH's copies use Nintendo's: `DWCi_AUTH_UpDateWiFiID` and
  `CPS_SocUnRegister` (what the pinned `bm/util_wifiidtool.c` and NitroWiFi's `network.c` define; the pull
  request spells them `...UpdateWiFiID`, `CPS_SocUnregister`), `DWCca_verisign_c3pcag2v2` (`DWCac_...`),
  `DWCi_AC_CallBackWCM` (`DWCi_AC_WCMCallback`), `DWCi_AC_SearchReStart` (`DWCi_AC_SearchRestart`), and two
  statics, `beacon.c`'s `UpDateList` (`UpdateList`) and `error.c`'s `GetProgramaError` (sic; `GetProgramError`). The
  headers that declare them are shadowed in `common/wifi_include/nitro-dwc-ac/` and `nitro-dwc-auth/`.

## GameSpy license

```
Copyright (c) 2011, IGN Entertainment, Inc. ("IGN")
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

- Redistributions of source code must retain the above copyright notice, this
  list of conditions and the following disclaimer.
- Redistributions in binary form must reproduce the above copyright notice,
  this list of conditions and the following disclaimer in the documentation
  and/or other materials provided with the distribution.
- Neither the name of IGN nor the names of its contributors may be used to
  endorse or promote products derived from this software without specific
  prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```

## libVCT (ov005)

IoH's ov005 voice-chat band is libVCT 1.1.1 (`[SDK+Abiosso:libVCT 1.1.1]` in arm9).
Its files are in `src/lib/vchat/<file>` for `vendor/libvct/src/<file>`. They are built with mwcc 1.2/sp3 and libvct's own
flags, without `-ipa`, which 1.2 lacks. Under 1.2 the SDK's `gx.h` would add a `vblank_count` static to every object, so
`libraries.toml` builds these files with `@no_vblank_count` (`kiloflop.toml`), which makes it a declaration. The public file is a 1.3.1 reconstruction, so every tree copy starts with a comment naming the
repository and commit and, for IoH's revision, what differs:
- `adpcm.c`: the 3- and 4-bit decoders declare `step`, `sample`, `index` before assigning them.
- `udp_buffer.c`: the packet allocator's interrupt state is a file static `sIntr`; freeing does not clear the links.
- `ssp.c`: `sNumOfNotifyAID` and `sTransRecvState` declared first; `VCT_CreateSession` tests the refused modes first.
- `vct_main.c`: `VCTi_HandleData` reads the packet type through the SSP header's `method`.
- `audio.c`: the codec calls cast the packet's byte buffer to `s16 *` (1.2's C converts no pointer types
  implicitly); `vct_decode_audio_buffer` does not disable interrupts.
- `g711.c`: the 8-bit raw codecs cast their buffer to `s8 *`.
- `vad.c`: unchanged.
- `fir.c`: `HPFFilter` shifts `prevOut` in a statement of its own and declares `prevIn` first; `DoFIRFilter` compares
  `micGain * 2 > spkGain * 3`; `sCounterIn` / `sCounterOut` have no initializer and `sSpkBuffer` is declared before
  `sTap` (the data order below).
- `mixer.c`: `vct_mix_audio` saturates each sample through an inline helper (`clamp_sample`, our name) instead of
  four open-coded tests: same instructions, retail's registers.
- `stream.c`: `vct_update_sequence` truncates `sequence - 1` / `+ 1` with a `u16` cast, not `& 0xFFFF`.
- `decoder.c`: no interrupt locks (as `audio.c`); `vct_flush_all_decoder` leaves `sHead` / `sTail`.
- `queue.c`: the interrupt state is a file static `sIntr` (as `udp_buffer.c`), declared between
  `sHead` and `sCount` (the model below gives retail's `.bss` order); `vct_flush_audio_queue`
  empties through `vct_top_audio_queue` / `vct_pop_audio_queue`; pop and flush-all leave `sTail`.

mwcc 1.2 gives each object its own section, in one order for the whole file (probe files with only
equal-size objects, where the sort is a fixed permutation and so shows the list exactly): an object is emitted where
it is defined when it has an initializer or is a function's static, and the file-scope tentative definitions (no
initializer) are emitted at the end of the file in reverse declaration order. Each emission prepends to a list, and
the list is sorted by size with MSL's heapsort, which is not stable. So `static int x = 0;` and
`static int x;` differ in where they sort, and the order of same-size objects depends on the whole file. This
gives the compiled order of the public fir.c exactly, and every arrangement that it maps to retail's order has `prevIn`
before `prevOut`.
