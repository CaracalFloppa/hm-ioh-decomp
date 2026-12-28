# sound_files: waves, music and instruments

The files inside a [sound archive](sdat.md):

| File | What | Decoded to |
|---|---|---|
| [.swar](#swar-wave-archives-sndwavearc) | recorded sounds, the raw material of instruments and voices | WAV files |
| [.strm](#strm-streams) | long recordings played from the cartridge | a WAV file |
| [.sbnk](#sbnk-instrument-banks-sndbankdata) | instruments, made from waves | YAML |
| [.sseq](#sseq-sequences) | music and sound effects, as notes | text |
| [.ssar](#ssar-sequence-archives) | many short sequences in one | text |

Each starts with an `SNDBinaryFileHeader` (signature, 0xFEFF, version, file size, header size 0x10, block count),
followed by its blocks.

## .swar: wave archives (SNDWaveArc)

```
DATA block   32 bytes the loader fills (zero in the file), u32 wave count, u32 offset per wave (from the file's
             start), then the waves back to back: an SNDWaveParam {u8 format (0 PCM8, 1 PCM16, 2 ADPCM);
             u8 loop flag; u16 rate; u16 timer; u16 loop start; u32 loop length} and the samples
```

Each wave is a WAV file (`wave_000.wav` ...) holding the format, the rate and the samples; YAML keeps the rest:

```yaml
format: swar
version: 256
waves:
  - {file: wave_000.wav, loop: true, timer: 760, loop_start: 1, loop_length: 1052}
```

An 8-bit wave is an 8-bit PCM WAV (the DS's signed samples, stored unsigned as WAV keeps them); an ADPCM wave is
one IMA ADPCM block, whose 4-byte header (the first sample, the step index) and 4-bit samples (low nibble first) are
the DS's bytes as they are. A wave too long for one block (over 65,535 samples) is a 16-bit WAV with
`adpcm_index`, its first step index, which the build encodes again. To put an edited sound
back as ADPCM, save a 16-bit mono WAV and give it `adpcm_index`. The loop start and the loop length are counted in
4-byte words, the start from the first sample byte (an ADPCM wave's header included). When you edit the samples, change
both to fit.

## .strm: streams

```
HEAD block   u8 format, u8 loop, u8 channels, u8 reserved; u16 rate, u16 timer; u32 loop offset, sample count,
             data offset (0x68), block count, block length, samples per block, last block length, last block
             samples; 32 reserved bytes
DATA block   the sample blocks, then zeros to a 4-byte boundary
```

The shipped streams are mono 8-bit PCM, one block each: the samples are a WAV file (`stream.wav`), the rest YAML
(`loop`, `loop_offset`, `timer`, `block_samples`). The build lays the blocks out again. The tools can't read
other kinds of stream; the game has none.

## .sbnk: instrument banks (SNDBankData)

```
DATA block   32 bytes the loader fills, u32 instrument count, 4 bytes each (u8 type, u16 offset from the file's
             start, u8 0; all 0 for an empty slot; types: 1 pcm, 2 psg, 3 noise, 4 direct_pcm, 5 null, 16 drum set,
             17 key split), then the instruments' data: an SNDInstParam {u16 wave, u16 wave archive; u8 original key, attack, decay,
             sustain, release, pan} for a single one (pcm, psg, noise, direct_pcm, null); for a drum set its
             lowest and highest key, then {u8 type, pad, SNDInstParam} for each key; for a key split the upper keys
             of its 8 regions (0 for one that isn't used), then the same for each region that is
```

Decoded, each instrument is a line of YAML (`null` for an empty slot):

```yaml
format: sbnk
version: 256
instruments:
  - {type: pcm, wave: 3, wave_archive: 0, key: 38, attack: 127, decay: 5, sustain: 110, release: 122, pan: 64}  # 1
  - {same_as: 3}  # 9
data_order: [1, 2, 3, {unused: 507f...}, 0, ...]
```

The bank tool wrote the instruments' data in its own order, which `data_order` keeps where it is not the
instruments' order; two banks also hold bytes no instrument uses (`{unused: <hex>}`, a key split's copy whose
instrument points at an equal one, `{same_as: <number>}`).

## .sseq: sequences

```
DATA block   u32 the commands' offset (0x1C), then the commands, zeros to a 4-byte boundary
```

The commands (NitroSDK `nitro/snd/common/mml.h`, as the ARM7's sequencer reads them) are text, `sequence.txt`,
one a line:

```
    alloc_track 4095
    open_track 1 L_04B1
    tempo 150
    prg 4
L_004D:
    wait 384
    note 71 106 72
    if volume random(-10,10)
    jump L_004D
```

A note is `note <key> <velocity> <length>`; the other commands are named as in mml.h, lower case (`cmd_XX` for
a byte mml.h does not name), with their arguments: a byte, a 16-bit number, a length (MIDI's variable-length
number), or an offset, which is a label (`L_<offset>:` on the command it points at). The prefixes are `if`
before the name (the command runs when the last comparison held) and, in place of the last argument,
`random(<min>,<max>)` or `var(<variable>)`. The build assembles the text and writes the labels' offsets.

In the file a command is a byte and its arguments:

| Byte | Command | Arguments |
|---|---|---|
| 0x00-0x7F | `note`, the byte is the key | u8 velocity, length |
| 0x80, 0x81 | `wait`, `prg` | length |
| 0x93 | `open_track` | u8 track, offset |
| 0x94, 0x95 | `jump`, `call` | offset |
| 0xB0-0xBD | `setvar` to `cmp_ne` | u8 variable, s16 |
| 0xC0-0xD7 | `pan` to `mute` | u8 |
| 0xE0, 0xE1, 0xE3 | `mod_delay`, `tempo`, `sweep_pitch` | s16 |
| 0xFE | `alloc_track` | u16, a bit for each track |
| 0xFC, 0xFD, 0xFF | `loop_end`, `ret`, `fin` | none |

An offset is 3 bytes and counts from the first command. A length has 7 bits in each byte, the highest first, and bit 7
says that another byte follows. The prefixes are bytes before the command: 0xA2 `if`, then 0xA0 `random` (two s16) or
0xA1 `var` (u8), whose numbers stand in place of the last argument.

## .ssar: sequence archives

```
DATA block   u32 the commands' offset, u32 count, then a record for each sequence: u32 its first command's offset (from
             the commands' start), NNSSndSeqParam (u16 bank, u8 volume, u8 channel priority, u8 player priority,
             u8 player, 2 zero bytes); then the commands every sequence of the archive shares, zeros to a 4-byte
             boundary
```

The only one is in the Wi-Fi settings (their sound effects). The records are YAML rows, each naming the label of its
first command; the commands are text as a sequence's are (`sequence.txt`, labeled where a record or a jump
points):

```yaml
format: ssar
version: 256
sequences:
  - {start: L_0006, bank: 0, volume: 60, channel_priority: 96, player_priority: 64, player: 10}  # 0
file: sequence.txt
```
