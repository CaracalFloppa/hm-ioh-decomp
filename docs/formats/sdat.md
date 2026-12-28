# sdat: the sound archive

All the music, sounds and voices are in one file, `rom/sound/sound_data.sdat`; the
[Wi-Fi settings](fs_archive.md) have a small one of their own. The library reads it
(`src/lib/nns/snd/sndarc_loader.c`, made by `kiloflop setup`), and [sound](../systems/sound.md) tells how the game asks
for a sound. The labels in the
file are the names in `common/include/common/sound_labels.hpp`.

```
0x00  SNDBinaryFileHeader   "SDAT", 0xFEFF, version, file size, header size 0x40, block count (4, or 3 with no SYMB)
0x10  {u32 offset, u32 size} of the SYMB, INFO, FAT and FILE blocks (SYMB's both 0 when it is absent), 16 zero bytes
SYMB  the block header, the offsets of 8 lists, 24 zero bytes; each list a u32 count and a name offset per entry
      (0: no name); the names, NUL-terminated, in list order. The header's size ends after the last name, the
      block's own size at the next 4-byte boundary.
INFO  the block header, the offsets of the same 8 lists, 24 zero bytes; each list a u32 count and an entry offset
      per slot (0: empty), then its entries:
        sequences        NNSSndArcSeqInfo      u32 fileId; u16 bank; u8 volume, channel priority, player
                                               priority, player; 2 reserved bytes
        sequence_archives NNSSndArcSeqArcInfo  u32 fileId
        banks            NNSSndArcBankInfo     u32 fileId; u16 wave archive[4] (0xFFFF: none)
        wave_archives    NNSSndArcWaveArcInfo  fileId : 24, flags : 8 (bit 0: load the waves one by one)
        players          NNSSndArcPlayerInfo   u8 sequences at once; u8 pad; u16 channel bits; u32 heap size
        groups           NNSSndArcGroupInfo    u32 count; {u8 type; u8 load flags; u16 pad; u32 index} each
        stream_players   NNSSndArcStrmPlayerInfo  u8 channel count; u8 channels[16] (0xFF unused); 7 reserved
        streams          NNSSndArcStrmInfo     u32 fileId; u8 volume, player priority, player, flags; 4 reserved
FAT   the block header, a u32 count, then {u32 offset, u32 size, 8 zero bytes} for each file
FILE  the block header, a u32 count, 4 zero bytes; the files each at a 32-byte boundary, zero bytes between and
      to the end's 32-byte boundary
```

Each block starts at a 4-byte boundary. Decoded, the lists are YAML, an entry by its label, and the files are
files named after the first entry that uses each (`SPRING.sseq`, `BANK_BGM_SPRING.sbnk`, `WAVE_BGM_SPRING.swar`,
and so on; an archive with no symbols names them by list and number):

```yaml
format: sdat
version: 256
symbols: true
sequences:
  - null  # 0
  - {name: SPRING, file: SPRING.sseq, bank: BANK_BGM_SPRING, volume: 100, channel_priority: 100, player_priority: 100, player: PLAYER_BGM}  # 1
banks:
  - {name: BANK_BGM_SPRING, file: BANK_BGM_SPRING.sbnk, wave_archives: [WAVE_BGM_SPRING, null, null, null]}  # 0
groups:
  - name: GROUP_SE_MEMORY
    items:
      - {type: sequence, load: [sequence, bank, wave], index: SE_DUMMY}
files: [SPRING.sseq, ...]
```

In the file, a group item's `type` is 0 `sequence`, 1 `bank`, 2 `wave_archive`, 3 `sequence_archive`, and its `load` has
bit 0 `sequence`, 1 `bank`, 2 `wave`, 3 `sequence_archive`. Bit 0 of a stream's flags is `force_stereo`.

A reference to another entry (a sequence's bank and player, a bank's wave archives, a group item, a stream's
player) is that entry's label, or its number when it has none; the build takes either. `files:` is the FAT's
order (the file ids). The build lays the archive out again from the lists and the files; `null` keeps a slot
empty, since the labels count slots. The build can't make an archive that has both symbols and sequence archives; none
ships.

The files inside are decoded in turn: [sound_files](sound_files.md).
