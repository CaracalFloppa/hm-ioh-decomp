"""The 3D models: an NSBMD file's model block (MDL0, NitroSystem nnsys/g3d/binres/res_struct.h NNSG3dResMdlSet; the
game hands it to src/lib/nns/g3d). Offsets count from the block's start (its 8-byte header included), a model's
parts from the model's start.

    0x08  the model dictionary (codecs.g3d; an entry: u32 the model's offset); the models back to back
    a model (NNSG3dResMdl):
    0x00  u32 size, u32 ofsSbc, u32 ofsMat, u32 ofsShp, u32 ofsEvpMtx
    0x14  NNSG3dResMdlInfo: u8 sbcType, scalingRule, texMtxMode, numNode, numMat, numShp, firstUnusedMtxStackID,
          dummy_; fx32 posScale, invPosScale; u16 numVertex, numPolygon, numTriangle, numQuad; fx16 boxX, boxY,
          boxZ, boxW, boxH, boxD; fx32 boxPosScale, boxInvPosScale
    0x40  the node dictionary (an entry: u32 the node's offset from the dictionary), the nodes (NNSG3dResNodeData:
          u16 flag, fx16 _00, then by the flag: fx32 translation x, y, z; the rotation, fx16 A, B (pivot form) or
          fx16 _01 .. _22 (with _00 the 3x3 matrix); fx32 scale x, y, z and their inverses)
          the render commands (SBC, NNS_G3D_SBC_*), zeros to a 4-byte boundary
          the materials (NNSG3dResMat): u16 the texture and palette dictionaries' offsets, the material dictionary
          (u32 a material's offset), the texture dictionary and the palette dictionary (u16 offset, u8 count, u8
          flag: the list of materials that use the texture / palette), those lists (u8 a material), zeros to a
          4-byte boundary, the materials (NNSG3dResMatData: itemTag, size, diffAmb, specEmi, polyAttr,
          polyAttrMask, texImageParam, texImageParamMask, texPlttBase, flag, origWidth, origHeight, magW, magH,
          then by the flag the texture matrix's scale, rotation and translation and the effect matrix)
          the shapes (NNSG3dResShp): the dictionary (u32 a shape's offset), the shapes (itemTag, size, u32 flag, u32
          the display list's offset from the shape, u32 its size), the display lists
          the envelope matrices (NNSG3dResEvpMtx: MtxFx43 invM, MtxFx33 invN) to the model's end

The converter lays every part out in that order with no gaps but those zeros, so the decoded file keeps no offset
or count: the build lays the model out again (and `ninja check` proves it gives each shipped block's bytes).

A model decodes to YAML (its info, nodes, materials, which materials each texture and palette goes to, its shapes
and envelope matrices) and two kinds of text file beside it: `<model>.sbc`, its render commands one a line, and
`<model>.<shape>.dl`, a shape's display list, one GX command packet a line (GBATEK's geometry commands: up to four
commands, each with its parameters; NOP slots after the last command are left out). Numbers keep their fixed-point
form (fx32 and fx16: 4096 is 1.0; a vertex's VTX_16 coordinates are 4.12, VTX_10's 4.6; TEXCOORD 12.4)."""

from __future__ import annotations

import struct

from kiloflop.codecs.base import SAFE_NAME, Codec, DataError, color_text, color_value, items_of
from kiloflop.codecs.g3d import build_dict, read_dict
from kiloflop.codecs.yamlout import Note
from .containers import payload

MODEL_HEAD = 0x14
INFO_SIZE = 0x2C
NODE_DICT = MODEL_HEAD + INFO_SIZE
INFO = struct.Struct("<8B2i4H6h2i")
INFO_KEYS = ("sbc_type", "scaling_rule", "tex_mtx_mode", None, None, None, "first_unused_mtx", "info_dummy",
             "pos_scale", "inv_pos_scale", "vertices", "polygons", "triangles", "quads", "box_x", "box_y", "box_z",
             "box_w", "box_h", "box_d", "box_pos_scale", "box_inv_pos_scale")
ENVELOPE = struct.Struct("<21i")


def hexword(v: int) -> str:
    return f"0x{v:08x}"


def word(v, where: str) -> int:
    if isinstance(v, int) and not isinstance(v, bool):
        return v & 0xFFFFFFFF
    if isinstance(v, str):
        try:
            return int(v, 0) & 0xFFFFFFFF
        except ValueError:
            pass
    raise DataError(f"{where}: a number (0x... or decimal), not {v!r}")


def ints(v, n: int, where: str) -> list[int]:
    if not (isinstance(v, list) and len(v) == n and all(isinstance(x, int) and not isinstance(x, bool) for x in v)):
        raise DataError(f"{where}: {n} numbers")
    return v


def file_name(name: str, fallback: str, taken: set[str]) -> str:
    out = name if SAFE_NAME.fullmatch(name or "") else fallback
    while out in taken:
        out = fallback = fallback + "_"
    taken.add(out)
    return out


# --- nodes --------------------------------------------------------------------------------------------------------

TRANS_ZERO, ROT_ZERO, SCALE_ONE, PIVOT_EXIST = 1, 2, 4, 8
PIVOT_MINUS, SIGN_REVC, SIGN_REVD = 0x100, 0x200, 0x400


def node_decode(data: bytes, at: int) -> tuple[dict, int]:
    flag, m00 = struct.unpack_from("<Hh", data, at)
    at += 4
    node = {}
    if not flag & TRANS_ZERO:
        node["translate"] = list(struct.unpack_from("<3i", data, at))
        at += 12
    if not flag & ROT_ZERO:
        if flag & PIVOT_EXIST:
            a, b = struct.unpack_from("<2h", data, at)
            node["pivot"] = {"index": flag >> 4 & 15, "a": a, "b": b}
            node["pivot"] |= {k: True for k, bit in (("minus", PIVOT_MINUS), ("rev_c", SIGN_REVC),
                                                       ("rev_d", SIGN_REVD)) if flag & bit}
            at += 4
        else:
            node["rotate"] = [m00, *struct.unpack_from("<8h", data, at)]
            at += 16
    if not flag & SCALE_ONE:
        node["scale"] = list(struct.unpack_from("<3i", data, at))
        node["inv_scale"] = list(struct.unpack_from("<3i", data, at + 12))
        at += 24
    if "rotate" not in node and m00:
        node["m00"] = m00
    if flag >> 11:
        node["mtx_stack"] = flag >> 11
    if (flag & PIVOT_EXIST and flag & ROT_ZERO) or (flag & 0x7F0 and not flag & PIVOT_EXIST):
        node["flag"] = flag  # bits the rest does not say: kept as they are
    return node, at


def node_encode(node, where: str) -> bytes:
    if not isinstance(node, dict):
        raise DataError(f"{where}: a node's fields expected")
    out = b""
    flag = 0
    m00 = int(node.get("m00", 0))
    if "translate" in node:
        out += struct.pack("<3i", *ints(node["translate"], 3, f"{where}.translate"))
    else:
        flag |= TRANS_ZERO
    if "pivot" in node:
        pv = node["pivot"]
        if not isinstance(pv, dict):
            raise DataError(f"{where}.pivot: index, a, b (minus, rev_c, rev_d)")
        flag |= PIVOT_EXIST | (int(pv.get("index", 0)) & 15) << 4
        flag |= bool(pv.get("minus")) * PIVOT_MINUS | bool(pv.get("rev_c")) * SIGN_REVC | \
            bool(pv.get("rev_d")) * SIGN_REVD
        out += struct.pack("<2h", int(pv.get("a", 0)), int(pv.get("b", 0)))
    elif "rotate" in node:
        m = ints(node["rotate"], 9, f"{where}.rotate")
        m00 = m[0]
        out += struct.pack("<8h", *m[1:])
    else:
        flag |= ROT_ZERO
    if "scale" in node:
        out += struct.pack("<3i", *ints(node["scale"], 3, f"{where}.scale"))
        out += struct.pack("<3i", *ints(node.get("inv_scale"), 3, f"{where}.inv_scale"))
    else:
        flag |= SCALE_ONE
    flag |= (int(node.get("mtx_stack", 0)) & 31) << 11
    if "flag" in node:
        flag = int(node["flag"]) & 0xFFFF
    return struct.pack("<Hh", flag, m00) + out


# --- render commands (SBC) ----------------------------------------------------------------------------------------

SBC = {0x00: "NOP", 0x01: "RET", 0x02: "NODE", 0x03: "MTX", 0x04: "MAT", 0x05: "SHP", 0x06: "NODEDESC", 0x07: "BB",
       0x08: "BBY", 0x09: "NODEMIX", 0x0A: "CALLDL", 0x0B: "POSSCALE", 0x0C: "ENVMAP", 0x0D: "PRJMAP"}
SBC_IDS = {v: k for k, v in SBC.items()}
SBC_FIXED = {"NOP": 0, "RET": 0, "NODE": 2, "MTX": 1, "MAT": 1, "SHP": 1, "NODEDESC": 3, "BB": 1, "BBY": 1,
             "POSSCALE": 0, "ENVMAP": 2, "PRJMAP": 2}
STORE_RESTORE = {"NODEDESC", "BB", "BBY"}  # option bit 001: a matrix stack slot to store to; 010: one to restore
OPT_WORDS = {"MAT": {1: "reuse_cache", 2: "fill_cache"}, "POSSCALE": {1: "inverse"}}


def sbc_decode(data: bytes, at: int, end: int) -> tuple[list[str], int]:
    """The render commands from `at` to the first RET, one a line, and where they end."""
    lines = []
    while True:
        if at >= end:
            raise DataError("render commands with no RET")
        op = data[at]
        cmd, opt = op & 0x1F, op >> 5
        name = SBC.get(cmd)
        if name is None:
            raise DataError(f"render command {op:#x}: not one this tool knows")
        words = [name]
        if name == "NODEMIX":
            n = data[at + 2]
            words.append(str(data[at + 1]))
            words += [f"{data[at + 3 + 3 * i]}:{data[at + 4 + 3 * i]}:{data[at + 5 + 3 * i]}" for i in range(n)]
            size = 3 + 3 * n
        elif name == "CALLDL":
            words += [str(v) for v in struct.unpack_from("<2I", data, at + 1)]
            size = 9
        else:
            fixed = SBC_FIXED[name]
            words += [str(b) for b in data[at + 1:at + 1 + fixed]]
            size = 1 + fixed
            if name in STORE_RESTORE:
                if opt & 1:
                    words.append(f"store={data[at + size]}")
                    size += 1
                if opt & 2:
                    words.append(f"restore={data[at + size]}")
                    size += 1
                opt &= ~3
            elif name in OPT_WORDS and opt in OPT_WORDS[name]:
                words.append(OPT_WORDS[name][opt])
                opt = 0
        if opt:
            words.append(f"opt={opt}")
        lines.append(" ".join(words))
        at += size
        if name == "RET":
            return lines, at


def sbc_encode(text: str, where: str) -> bytes:
    out = bytearray()
    for n, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("#"):  # a comment line
            continue
        here = f"{where} line {n}"
        name, *args = line.split()
        if name not in SBC_IDS:
            raise DataError(f"{here}: no render command {name}")
        opt, extra, plain = 0, [], []
        for a in args:
            if a.startswith("opt="):
                opt |= int(a[4:], 0)
            elif a.startswith("store=") and name in STORE_RESTORE:
                opt |= 1
                extra.insert(0, int(a[6:], 0))
            elif a.startswith("restore=") and name in STORE_RESTORE:
                opt |= 2
                extra.append(int(a[8:], 0))
            elif name in OPT_WORDS and a in OPT_WORDS[name].values():
                opt |= next(k for k, v in OPT_WORDS[name].items() if v == a)
            else:
                plain.append(a)
        try:
            if name == "NODEMIX":
                mix = [tuple(int(x, 0) for x in a.split(":")) for a in plain[1:]]
                body = [int(plain[0], 0), len(mix)] + [v for m in mix for v in m]
                if any(len(m) != 3 for m in mix):
                    raise ValueError("a weight is matrix:node:weight")
                raw = bytes(body)
            elif name == "CALLDL":
                raw = struct.pack("<2I", int(plain[0], 0), int(plain[1], 0))
            else:
                if len(plain) != SBC_FIXED[name]:
                    raise ValueError(f"{SBC_FIXED[name]} numbers")
                raw = bytes(int(a, 0) for a in plain) + bytes(extra)
        except (ValueError, IndexError) as e:
            raise DataError(f"{here}: {line!r}: {e}") from e
        out.append(SBC_IDS[name] | (opt & 7) << 5)
        out += raw
    return bytes(out)


# --- display lists (GX commands) ----------------------------------------------------------------------------------

GX = {0x00: ("NOP", 0), 0x10: ("MTX_MODE", 1), 0x11: ("MTX_PUSH", 0), 0x12: ("MTX_POP", 1), 0x13: ("MTX_STORE", 1),
      0x14: ("MTX_RESTORE", 1), 0x15: ("MTX_IDENTITY", 0), 0x16: ("MTX_LOAD_4x4", 16), 0x17: ("MTX_LOAD_4x3", 12),
      0x18: ("MTX_MULT_4x4", 16), 0x19: ("MTX_MULT_4x3", 12), 0x1A: ("MTX_MULT_3x3", 9), 0x1B: ("MTX_SCALE", 3),
      0x1C: ("MTX_TRANS", 3), 0x20: ("COLOR", 1), 0x21: ("NORMAL", 1), 0x22: ("TEXCOORD", 1), 0x23: ("VTX_16", 2),
      0x24: ("VTX_10", 1), 0x25: ("VTX_XY", 1), 0x26: ("VTX_XZ", 1), 0x27: ("VTX_YZ", 1), 0x28: ("VTX_DIFF", 1),
      0x29: ("POLYGON_ATTR", 1), 0x2A: ("TEXIMAGE_PARAM", 1), 0x2B: ("PLTT_BASE", 1), 0x30: ("DIF_AMB", 1),
      0x31: ("SPE_EMI", 1), 0x32: ("LIGHT_VECTOR", 1), 0x33: ("LIGHT_COLOR", 1), 0x34: ("SHININESS", 32),
      0x40: ("BEGIN_VTXS", 1), 0x41: ("END_VTXS", 0), 0x50: ("SWAP_BUFFERS", 1), 0x60: ("VIEWPORT", 1),
      0x70: ("BOX_TEST", 3), 0x71: ("POS_TEST", 2), 0x72: ("VEC_TEST", 1)}
GX_IDS = {name: (op, n) for op, (name, n) in GX.items()}
PRIMITIVES = ["triangles", "quads", "triangle_strip", "quad_strip"]
# The commands whose parameters have a named form (else hex words): any other form of them is a mistake.
NAMED_FORMS = {"NORMAL", "VTX_10", "VTX_DIFF", "TEXCOORD", "VTX_XY", "VTX_XZ", "VTX_YZ", "VTX_16", "COLOR",
               "BEGIN_VTXS"}


def s(v: int, bits: int) -> int:
    v &= (1 << bits) - 1
    return v - (1 << bits) if v >> (bits - 1) else v


def tens(w: int) -> list[int]:
    return [s(w, 10), s(w >> 10, 10), s(w >> 20, 10)]


def untens(v: list[int]) -> int:
    return (v[0] & 0x3FF) | (v[1] & 0x3FF) << 10 | (v[2] & 0x3FF) << 20


def halves(w: int) -> list[int]:
    return [s(w, 16), s(w >> 16, 16)]


def unhalves(v: list[int]) -> int:
    return (v[0] & 0xFFFF) | (v[1] & 0xFFFF) << 16


def gx_args(name: str, params: list[int]) -> list[str]:
    """A GX command's parameters as text: named forms for the commands the models use, else hex words."""
    p = params
    if name in ("NORMAL", "VTX_10", "VTX_DIFF") and not p[0] >> 30:
        return [str(v) for v in tens(p[0])]
    if name in ("TEXCOORD", "VTX_XY", "VTX_XZ", "VTX_YZ"):
        return [str(v) for v in halves(p[0])]
    if name == "VTX_16" and not p[1] >> 16:
        return [str(v) for v in halves(p[0]) + [s(p[1], 16)]]
    if name == "COLOR" and not p[0] >> 15:
        return [str(color_text(p[0]))]
    if name == "BEGIN_VTXS" and p[0] < 4:
        return [PRIMITIVES[p[0]]]
    if name in ("MTX_RESTORE", "MTX_STORE", "MTX_POP", "MTX_MODE") and p[0] < 64:
        return [str(p[0])]
    return [hexword(v) for v in p]


def gx_params(name: str, n: int, args: list[str], where: str) -> list[int]:
    if len(args) == n and all(a.startswith("0x") for a in args):
        return [int(a, 16) for a in args]
    try:
        if name in ("NORMAL", "VTX_10", "VTX_DIFF") and len(args) == 3:
            return [untens([int(a) for a in args])]
        if name in ("TEXCOORD", "VTX_XY", "VTX_XZ", "VTX_YZ") and len(args) == 2:
            return [unhalves([int(a) for a in args])]
        if name == "VTX_16" and len(args) == 3:
            x, y, z = (int(a) for a in args)
            return [unhalves([x, y]), z & 0xFFFF]
        if name == "COLOR" and len(args) == 1:
            return [color_value(int(args[0], 0) if args[0][:1].isdigit() else args[0], where)]
        if name == "BEGIN_VTXS" and len(args) == 1 and args[0] in PRIMITIVES:
            return [PRIMITIVES.index(args[0])]
        if len(args) == n and name not in NAMED_FORMS:
            return [int(a, 0) & 0xFFFFFFFF for a in args]
    except ValueError as e:
        raise DataError(f"{where}: {e}") from e
    raise DataError(f"{where}: {name} takes {n} parameter word(s) ({' '.join(args)!r})")


def dl_decode(data: bytes) -> str:
    words = struct.unpack(f"<{len(data) // 4}I", data)
    lines, i = [], 0
    while i < len(words):
        w = words[i]
        i += 1
        ops = [w >> (8 * k) & 0xFF for k in range(4)]
        while len(ops) > 1 and ops[-1] == 0:
            ops.pop()
        parts = []
        for op in ops:
            if op not in GX:
                raise DataError(f"display list: GX command {op:#x} is not one this tool knows")
            name, n = GX[op]
            params = list(words[i:i + n])
            if len(params) != n:
                raise DataError("display list: a command's parameters run past the end")
            i += n
            parts.append(" ".join([name, *gx_args(name, params)]))
        lines.append("; ".join(parts))
    return "\n".join(lines) + "\n"


def dl_encode(text: str, where: str) -> bytes:
    out = []
    for n, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("#"):  # a comment line
            continue
        cmds = [c.split() for c in line.split(";")]
        if len(cmds) > 4 or any(not c for c in cmds):
            raise DataError(f"{where} line {n}: one to four commands a line, separated by ';'")
        packed, params = 0, []
        for k, (name, *args) in enumerate(cmds):
            if name not in GX_IDS:
                raise DataError(f"{where} line {n}: no GX command {name}")
            op, count = GX_IDS[name]
            packed |= op << (8 * k)
            params += gx_params(name, count, args, f"{where} line {n}")
        out += [packed, *params]
    return struct.pack(f"<{len(out)}I", *out)


# --- materials ----------------------------------------------------------------------------------------------------

MAT = struct.Struct("<HHIIIIIIHHHHii")
MAT_FLAGS = {"texmtx_use": 0x1, "texmtx_scale_one": 0x2, "texmtx_rot_zero": 0x4, "texmtx_trans_zero": 0x8,
             "orig_wh_same": 0x10, "wireframe": 0x20, "diffuse": 0x40, "ambient": 0x80, "vertex_color": 0x100,
             "specular": 0x200, "emission": 0x400, "shininess": 0x800, "tex_pltt_base": 0x1000,
             "effect_mtx": 0x2000}


def material_decode(data: bytes, at: int) -> dict:
    tag, size, dif_amb, spe_emi, poly, poly_mask, tex, tex_mask, pltt_base, flag, ow, oh, mag_w, mag_h = \
        MAT.unpack_from(data, at)
    m = {"diffuse": color_text(dif_amb & 0x7FFF), "ambient": color_text(dif_amb >> 16 & 0x7FFF)}
    if dif_amb & 0x8000:
        m["set_vertex_color"] = True
    m |= {"specular": color_text(spe_emi & 0x7FFF), "emission": color_text(spe_emi >> 16 & 0x7FFF)}
    if spe_emi & 0x8000:
        m["shininess_table"] = True
    if dif_amb >> 31 or spe_emi >> 31:
        m["high_bits"] = [dif_amb >> 31, spe_emi >> 31]
    m |= {"polygon_attr": hexword(poly), "polygon_attr_mask": hexword(poly_mask), "tex_image": hexword(tex),
          "tex_image_mask": hexword(tex_mask), "pltt_base": pltt_base,
          "flags": [k for k, b in MAT_FLAGS.items() if flag & b], "orig_size": [ow, oh], "mag": [mag_w, mag_h]}
    if flag & ~0x3FFF:
        m["flag"] = flag
    if tag:
        m["item_tag"] = tag
    p = at + MAT.size
    if flag & 1:
        if not flag & 2:
            m["tex_scale"] = list(struct.unpack_from("<2i", data, p))
            p += 8
        if not flag & 4:
            m["tex_rotate"] = list(struct.unpack_from("<2h", data, p))
            p += 4
        if not flag & 8:
            m["tex_translate"] = list(struct.unpack_from("<2i", data, p))
            p += 8
    if flag & 0x2000:
        m["effect_mtx"] = list(struct.unpack_from("<16i", data, p))
        p += 64
    if p - at != size:
        raise DataError(f"a material of {size} bytes whose flags say {p - at}")
    return m


def material_encode(m, where: str) -> bytes:
    if not isinstance(m, dict):
        raise DataError(f"{where}: a material's fields expected")
    flags = m.get("flags", [])
    if not isinstance(flags, list) or any(f not in MAT_FLAGS for f in flags):
        raise DataError(f"{where}.flags: of {', '.join(MAT_FLAGS)}")
    flag = sum(MAT_FLAGS[f] for f in set(flags))
    if "flag" in m:
        flag = int(m["flag"]) & 0xFFFF
    high = m.get("high_bits", [0, 0])
    dif_amb = color_value(m.get("diffuse", 0), f"{where}.diffuse") | \
        color_value(m.get("ambient", 0), f"{where}.ambient") << 16 | \
        bool(m.get("set_vertex_color")) << 15 | (high[0] & 1) << 31
    spe_emi = color_value(m.get("specular", 0), f"{where}.specular") | \
        color_value(m.get("emission", 0), f"{where}.emission") << 16 | \
        bool(m.get("shininess_table")) << 15 | (high[1] & 1) << 31
    extra = b""
    if flag & 1:
        if not flag & 2:
            extra += struct.pack("<2i", *ints(m.get("tex_scale"), 2, f"{where}.tex_scale"))
        if not flag & 4:
            extra += struct.pack("<2h", *ints(m.get("tex_rotate"), 2, f"{where}.tex_rotate"))
        if not flag & 8:
            extra += struct.pack("<2i", *ints(m.get("tex_translate"), 2, f"{where}.tex_translate"))
    if flag & 0x2000:
        extra += struct.pack("<16i", *ints(m.get("effect_mtx"), 16, f"{where}.effect_mtx"))
    ow, oh = ints(m.get("orig_size"), 2, f"{where}.orig_size")
    mag_w, mag_h = ints(m.get("mag"), 2, f"{where}.mag")
    return MAT.pack(int(m.get("item_tag", 0)), MAT.size + len(extra), dif_amb & 0xFFFFFFFF, spe_emi & 0xFFFFFFFF,
                    word(m.get("polygon_attr", 0), f"{where}.polygon_attr"),
                    word(m.get("polygon_attr_mask", 0), f"{where}.polygon_attr_mask"),
                    word(m.get("tex_image", 0), f"{where}.tex_image"),
                    word(m.get("tex_image_mask", 0), f"{where}.tex_image_mask"),
                    int(m.get("pltt_base", 0)), flag, ow, oh, mag_w, mag_h) + extra


# --- shapes -------------------------------------------------------------------------------------------------------

SHP_FLAGS = {"normal": 1, "color": 2, "texcoord": 4, "restore_mtx": 8}


def align4(n: int) -> int:
    return -n % 4


class ModelSet(Codec):
    name = "nitro_models"
    page = "nitro_3d"
    media = True
    title = "Models: nodes, materials and shapes as YAML, render commands and display lists as text"

    def decode(self, data):
        block = b"MDL0" + struct.pack("<I", len(data) + 8) + data
        entries, names, reserved, _end = read_dict(block, 8, "models")
        doc = {"format": self.name}
        if reserved:
            doc["reserved"] = reserved
        models, files, taken = [], {}, set()
        for i, (entry, name) in enumerate(zip(entries, names)):
            at = struct.unpack("<I", entry)[0]
            stem = file_name(name, f"model{i}", taken)
            model = self.model_decode(block, at, f"models[{i}] {name!r}", stem, files)
            models.append(Note({"name": name} | model, str(i)))
        doc["models"] = models
        return doc, files  # romdata.tree builds it again and compares

    def model_decode(self, d: bytes, mo: int, where: str, stem: str, files: dict) -> dict:
        size, ofs_sbc, ofs_mat, ofs_shp, ofs_evp = struct.unpack_from("<5I", d, mo)
        info = INFO.unpack_from(d, mo + MODEL_HEAD)
        model = {k: v for k, v in zip(INFO_KEYS, info) if k and (k != "info_dummy" or v)}
        dicts = {}
        nd = mo + NODE_DICT
        node_entries, node_names, r, _ = read_dict(d, nd, f"{where}: nodes")
        if r:
            dicts["nodes"] = r
        nodes = []
        for k, (e, n) in enumerate(zip(node_entries, node_names)):
            node, _end = node_decode(d, nd + struct.unpack("<I", e)[0])
            nodes.append(Note({"name": n} | node, str(k)))
        lines, _end = sbc_decode(d, mo + ofs_sbc, mo + ofs_mat)
        files[f"{stem}.sbc"] = ("\n".join(lines) + "\n").encode("ascii")
        model["commands"] = f"{stem}.sbc"
        model["nodes"] = nodes
        m = mo + ofs_mat
        t2m, p2m = struct.unpack_from("<HH", d, m)
        mat_entries, mat_names, r, _ = read_dict(d, m + 4, f"{where}: materials")
        if r:
            dicts["materials"] = r
        materials = []
        for k, (e, n) in enumerate(zip(mat_entries, mat_names)):
            materials.append(Note({"name": n} | material_decode(d, m + struct.unpack("<I", e)[0]), str(k)))
        for key, ofs in (("textures", t2m), ("palettes", p2m)):
            ents, nms, r, _ = read_dict(d, m + ofs, f"{where}: {key}")
            if r:
                dicts[key] = r
            rows = []
            for e, n in zip(ents, nms):
                off, count, flag = struct.unpack("<HBB", e)
                row = {"name": n, "materials": list(d[m + off:m + off + count])}
                if flag:
                    row["flag"] = flag
                rows.append(row)
            model[key] = rows
        model["materials"] = materials
        sh = mo + ofs_shp
        shp_entries, shp_names, r, _ = read_dict(d, sh, f"{where}: shapes")
        if r:
            dicts["shapes"] = r
        shapes, taken = [], set()
        for k, (e, n) in enumerate(zip(shp_entries, shp_names)):
            at = sh + struct.unpack("<I", e)[0]
            tag, ssize, flag, ofs_dl, size_dl = struct.unpack_from("<HHIII", d, at)
            if ssize != 16 or flag & ~15:
                raise DataError(f"{where}: shape {n!r} is not one this tool lays out")
            file = f"{stem}.{file_name(n, f'shape{k}', taken)}.dl"
            files[file] = dl_decode(d[at + ofs_dl:at + ofs_dl + size_dl]).encode("ascii")
            shape = {"name": n, "flags": [f for f, b in SHP_FLAGS.items() if flag & b], "list": file}
            if tag:
                shape["item_tag"] = tag
            shapes.append(Note(shape, str(k)))
        model["shapes"] = shapes
        evp = d[mo + ofs_evp:mo + size]
        if len(evp) % ENVELOPE.size:
            raise DataError(f"{where}: envelope matrices that are not whole")
        model["envelopes"] = [Note({"inv_m": list(v[:12]), "inv_n": list(v[12:])}, str(k))
                              for k, v in enumerate(ENVELOPE.iter_unpack(evp))]
        if dicts:
            model["reserved"] = dicts
        return model

    def encode(self, doc, files):
        models = items_of(doc, "models")
        bodies, names = [], []
        for i, model in enumerate(models):
            if not isinstance(model, dict):
                raise DataError(f"models[{i}]: a model's fields expected")
            names.append(model.get("name"))
            bodies.append(self.model_encode(model, files, f"models[{i}]"))
        head = 8 + len(build_dict(names, [bytes(4)] * len(names), 4, "models", int(doc.get("reserved", 0))))
        offsets, at = [], head
        for b in bodies:
            offsets.append(struct.pack("<I", at))
            at += len(b)
        dictionary = build_dict(names, offsets, 4, "models", int(doc.get("reserved", 0)))
        return dictionary + b"".join(bodies)

    def model_encode(self, model: dict, files, where: str) -> bytes:
        reserved = model.get("reserved", {})
        if not isinstance(reserved, dict):
            raise DataError(f"{where}.reserved: a dictionary's dummy_ by part")
        nodes = items_of(model, "nodes")
        node_data = [node_encode(n, f"{where}.nodes[{k}]") for k, n in enumerate(nodes)]
        node_names = [n.get("name") for n in nodes]
        nd_size = len(build_dict(node_names, [bytes(4)] * len(nodes), 4, "nodes", reserved.get("nodes", 0)))
        offs, at = [], nd_size
        for b in node_data:
            offs.append(struct.pack("<I", at))
            at += len(b)
        node_part = build_dict(node_names, offs, 4, f"{where}.nodes", reserved.get("nodes", 0)) + b"".join(node_data)
        sbc = sbc_encode(payload(files, model.get("commands"), f"{where}.commands").decode("ascii", "replace"),
                         str(model.get("commands")))
        materials = items_of(model, "materials")
        mat_data = [material_encode(m, f"{where}.materials[{k}]") for k, m in enumerate(materials)]
        mat_names = [m.get("name") for m in materials]
        lists = {}
        for key in ("textures", "palettes"):
            rows = items_of(model, key)
            if not all(isinstance(r, dict) and isinstance(r.get("materials"), list) for r in rows):
                raise DataError(f"{where}.{key}: name and materials, a row")
            lists[key] = rows
        # the material part: two u16 offsets, the three dictionaries, the material lists, zeros, the materials
        mat_dict_size = len(build_dict(mat_names, [bytes(4)] * len(mat_data), 4, "m", reserved.get("materials", 0)))
        sizes = {key: len(build_dict([r.get("name") for r in rows], [bytes(4)] * len(rows), 4, key,
                                     reserved.get(key, 0))) for key, rows in lists.items()}
        t2m_at = 4 + mat_dict_size
        p2m_at = t2m_at + sizes["textures"]
        at = p2m_at + sizes["palettes"]
        dict_entries, idx_lists = {}, b""
        for key, rows in lists.items():
            ents = []
            for r in rows:
                mats = bytes(int(v) for v in r["materials"])
                ents.append(struct.pack("<HBB", at + len(idx_lists), len(mats), int(r.get("flag", 0))))
                idx_lists += mats
            dict_entries[key] = ents
        idx_lists += bytes(align4(at + len(idx_lists)))
        mat_at = at + len(idx_lists)
        offs = []
        for b in mat_data:
            offs.append(struct.pack("<I", mat_at))
            mat_at += len(b)
        mat_part = struct.pack("<HH", t2m_at, p2m_at) + \
            build_dict(mat_names, offs, 4, f"{where}.materials", reserved.get("materials", 0)) + \
            b"".join(build_dict([r.get("name") for r in lists[key]], dict_entries[key], 4, f"{where}.{key}",
                                reserved.get(key, 0)) for key in ("textures", "palettes")) + \
            idx_lists + b"".join(mat_data)
        # the shape part: the dictionary, the shapes, the display lists
        shapes = items_of(model, "shapes")
        shp_names = [sh.get("name") for sh in shapes]
        dls = [dl_encode(payload(files, sh.get("list"), f"{where}.shapes[{k}].list").decode("ascii", "replace"),
                         str(sh.get("list"))) for k, sh in enumerate(shapes)]
        shp_dict_size = len(build_dict(shp_names, [bytes(4)] * len(shapes), 4, "s", reserved.get("shapes", 0)))
        offs, heads = [], b""
        dl_at = shp_dict_size + 16 * len(shapes)
        for k, (sh, dl) in enumerate(zip(shapes, dls)):
            flags = sh.get("flags", [])
            if not isinstance(flags, list) or any(f not in SHP_FLAGS for f in flags):
                raise DataError(f"{where}.shapes[{k}].flags: of {', '.join(SHP_FLAGS)}")
            at = shp_dict_size + 16 * k
            offs.append(struct.pack("<I", at))
            heads += struct.pack("<HHIII", int(sh.get("item_tag", 0)), 16, sum(SHP_FLAGS[f] for f in set(flags)),
                                 dl_at - at, len(dl))
            dl_at += len(dl)
        shp_part = build_dict(shp_names, offs, 4, f"{where}.shapes", reserved.get("shapes", 0)) + heads + b"".join(dls)
        evp = b""
        for k, e in enumerate(items_of(model, "envelopes")):
            if not isinstance(e, dict):
                raise DataError(f"{where}.envelopes[{k}]: inv_m and inv_n")
            evp += ENVELOPE.pack(*ints(e.get("inv_m"), 12, f"{where}.envelopes[{k}].inv_m"),
                                 *ints(e.get("inv_n"), 9, f"{where}.envelopes[{k}].inv_n"))
        ofs_sbc = NODE_DICT + len(node_part)
        ofs_mat = ofs_sbc + len(sbc) + align4(ofs_sbc + len(sbc))
        ofs_shp = ofs_mat + len(mat_part)
        ofs_evp = ofs_shp + len(shp_part)
        size = ofs_evp + len(evp)
        values = []
        for k in INFO_KEYS:
            if k is None:
                continue
            values.append(int(model.get(k, 0)))
        counts = (len(nodes), len(materials), len(shapes))
        info = INFO.pack(*values[:3], *counts, *values[3:])
        return struct.pack("<5I", size, ofs_sbc, ofs_mat, ofs_shp, ofs_evp) + info + node_part + sbc + \
            bytes(align4(ofs_sbc + len(sbc))) + mat_part + shp_part + evp
