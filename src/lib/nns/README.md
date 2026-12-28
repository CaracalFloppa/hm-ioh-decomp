# lib/nns

NitroSystem (NNS), one folder per library (fnd, g2d, g3d, gfd, snd), at the version the game was linked with (IMPORT.md); IoH's older copies of some files are in `nns_ioh/`

- The game's NitroSystem is older than the public one. [IMPORT.md](IMPORT.md) says which files come from which version; the ones from an older version are in `../nns_ioh/`. Three functions have a file of their own here: each is either the game's version of a function whose file is otherwise another version, or the only function of its file that the game has

Sources:

- [`NNS_G2dSetupSoftwareSpriteCamera.c`](NNS_G2dSetupSoftwareSpriteCamera.c)
- [`NNS_G3dGetResDataByName.cpp`](NNS_G3dGetResDataByName.cpp)
- `NNS_G3dGetResDictIdxByName.cpp` *(made by `kiloflop setup`)*
- [`NNSi_G2dSplitCharUTF16.cpp`](NNSi_G2dSplitCharUTF16.cpp)
- `fnd/expheap.c` *(made by `kiloflop setup`)*
- `fnd/frameheap.c` *(made by `kiloflop setup`)*
- `fnd/heapcommon.c` *(made by `kiloflop setup`)*
- `fnd/list.c` *(made by `kiloflop setup`)*
- `g2d/g2d_Animation.c` *(made by `kiloflop setup`)*
- `g2d/g2d_CellAnimation.c` *(made by `kiloflop setup`)*
- `g2d/g2d_CellTransferManager.c` *(made by `kiloflop setup`)*
- `g2d/g2d_CharCanvas.c` *(made by `kiloflop setup`)*
- `g2d/g2d_Font.c` *(made by `kiloflop setup`)*
- `g2d/g2d_Image.c` *(made by `kiloflop setup`)*
- `g2d/g2d_OamSoftwareSpriteDraw.c` *(made by `kiloflop setup`)*
- `g2d/g2d_PaletteTable.c` *(made by `kiloflop setup`)*
- `g2d/g2d_Renderer.c` *(made by `kiloflop setup`)*
- `g2d/g2d_RendererCore.c` *(made by `kiloflop setup`)*
- `g2d/g2d_SRTControl.c` *(made by `kiloflop setup`)*
- `g2d/g2d_TextCanvas.c` *(made by `kiloflop setup`)*
- `g2d/internal/g2di_BitReader.c` *(made by `kiloflop setup`)*
- `g2d/internal/g2di_Mtx32.c` *(made by `kiloflop setup`)*
- `g2d/load/g2d_Load.c` *(made by `kiloflop setup`)*
- `g2d/load/g2d_NAN_load.c` *(made by `kiloflop setup`)*
- `g2d/load/g2d_NCG_load.c` *(made by `kiloflop setup`)*
- `g2d/load/g2d_NCL_load.c` *(made by `kiloflop setup`)*
- `g2d/load/g2d_NFT_load.c` *(made by `kiloflop setup`)*
- `g2d/load/g2d_NOB_load.c` *(made by `kiloflop setup`)*
- `g3d/anm/nsbca.c` *(made by `kiloflop setup`)*
- `g3d/anm/nsbva.c` *(made by `kiloflop setup`)*
- `g3d/binres/res_struct_accessor.c` *(made by `kiloflop setup`)*
- `g3d/cgtool/3dsmax.c` *(made by `kiloflop setup`)*
- `g3d/cgtool/basic.c` *(made by `kiloflop setup`)*
- `g3d/cgtool/maya.c` *(made by `kiloflop setup`)*
- `g3d/cgtool/si3d.c` *(made by `kiloflop setup`)*
- `g3d/cgtool/xsi.c` *(made by `kiloflop setup`)*
- `g3d/gecom.c` *(made by `kiloflop setup`)*
- `g3d/sbc.c` *(made by `kiloflop setup`)*
- `gfd/VramTransferMan/gfd_VramTransferManager.c` *(made by `kiloflop setup`)*
- `snd/capture.c` *(made by `kiloflop setup`)*
- `snd/fader.c` *(made by `kiloflop setup`)*
- `snd/heap.c` *(made by `kiloflop setup`)*
- `snd/main.c` *(made by `kiloflop setup`)*
- `snd/resource_mgr.c` *(made by `kiloflop setup`)*
- `snd/seqdata.c` *(made by `kiloflop setup`)*
- `snd/sndarc_loader.c` *(made by `kiloflop setup`)*
- `snd/sndarc_player.c` *(made by `kiloflop setup`)*
- `snd/stream.c` *(made by `kiloflop setup`)*
