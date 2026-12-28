# lib/vchat

The voice-chat library linked into overlay 005: codecs (8 kHz ADPCM 2/3/4-bit, 8-bit), jitter buffer and playout, the peer/call protocol

Notes: docs/systems/wifi.md.

- A prebuilt library, not game code: every function builds with mwcc 1.2/sp3 (the game is 2.0/sp1p5) and the game's own ov005 code does not. It is NitroDWC's VCT voice-chat library (libVCT 1.1.1; IoH's arm9 carries the `[SDK+Abiosso:libVCT 1.1.1]` tag): its function, type and static names come from vct.h's public API and ntrtwl/libvct 233a224c (a reconstruction of libVCT 1.3.1), matched function by function on call shape and on the link order (each object's functions in reverse source order: adpcm, audio, decoder, g711, queue, stream, ssp, udp_buffer, vad, fir, mixer, vct_main); the comments in `symbols/ioh_abje.yaml` say how each name was matched

Sources:

- `adpcm.c` *(made by `kiloflop setup`)*
- `audio.c` *(made by `kiloflop setup`)*
- `decoder.c` *(made by `kiloflop setup`)*
- `fir.c` *(made by `kiloflop setup`)*
- `g711.c` *(made by `kiloflop setup`)*
- `mixer.c` *(made by `kiloflop setup`)*
- `queue.c` *(made by `kiloflop setup`)*
- `ssp.c` *(made by `kiloflop setup`)*
- `stream.c` *(made by `kiloflop setup`)*
- `udp_buffer.c` *(made by `kiloflop setup`)*
- `vad.c` *(made by `kiloflop setup`)*
- `vct_main.c` *(made by `kiloflop setup`)*
