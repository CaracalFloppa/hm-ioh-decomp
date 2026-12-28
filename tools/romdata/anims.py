"""The 3D animations: the animation blocks of the NSBTP, NSBCA, NSBTA and NSBMA files (NitroSystem
nnsys/g3d/binres/res_struct.h; the game hands them to src/lib/nns/g3d, the readers are anm/nsbtp.c, nsbca.c,
nsbta.c, nsbma.c). Every block is an animation set (NNSG3dResAnmSet): a dictionary of animations (codecs.g3d; an
entry: u32 the animation's offset from the block's start, its 8-byte header included), then the animations back to
back. Offsets inside an animation count from the animation's start.

Texture patterns (PAT0, NNSG3dResTexPatAnm):
    0x00  'M', revision, 'PT'; u16 numFrame; u8 numTex, numPltt; u16 ofsTexName, ofsPlttName
    0x0C  the material dictionary (an entry: u16 numFV, u16 flag, fx16 ratioDataFrame, u16 the keys' offset)
          each material's keys (NNSG3dResTexPatAnmFV: u16 idxFrame, u8 idTex, u8 idPltt), material by material
          the texture names (16 bytes each), the palette names
    A key shows texture idTex with palette idPltt from frame idxFrame on.

Joints (JNT0, NNSG3dResJntAnm):
    0x00  'J', revision, 'CA'; u16 numFrame, numNode; u32 flag; u32 ofsRot3, ofsRot5
    0x14  u16 a node's data offset, each node; zeros to a 4-byte boundary
          each node's data: u32 tag (NNSG3dJntAnmSRTTag: identity, identity / base / constant translation, rotation,
          scale; the node in bits 24-31), then by the tag a channel each for translation x, y, z (a constant fx32,
          or u32 info + u32 the values' offset), the rotation (a constant u32 rotation index, or info + offset), the
          scale x, y, z (a constant fx32 scale and its inverse, or info + offset)
          the pivot rotations (3 fx16: pivot info, A, B), zeros to a 4-byte boundary; the compressed matrices
          (5 fx16), zeros to a 4-byte boundary
          the value arrays: fx32 or fx16 translations, u16 rotation indexes (bit 15: a pivot rotation, else a
          matrix), fx32 or fx16 scale and inverse pairs
    info: bits 30-31 the step (a value every 1, 2 or 4 frames), bit 29 fx16 values, bits 16-28 the last frame
    interpolated (anm/nsbca.c).

Texture SRT (SRT0, NNSG3dResTexSRTAnm):
    0x00  'M', revision, 'AT'; u16 numFrame; u8 flag; u8 texMtxMode
    0x08  the material dictionary (an entry: scaleS, scaleT, rot, transS, transT, each u32 info + u32 a constant
          or the values' offset; info: bits 30-31 the step, bit 29 a constant, bit 28 fx16 values, bits 0-15 the
          last frame interpolated); some u32 words (the first material's constants, repeated by the converter);
          the value arrays (fx32 or fx16; the rotation as fx16 sine and cosine pairs)

Material colors (MAT0, NNSG3dResMatCAnm):
    0x00  'M', revision, 'AM'; u16 numFrame; u16 flag
    0x08  the material dictionary (an entry: diffuse, ambient, specular, emission, polygon alpha, each a u32: bits
          30-31 the step, bit 29 a constant, bits 16-28 the last frame interpolated, bits 0-15 the constant or the
          values' offset); the value arrays (u16 colors, u8 alphas)

The value arrays decode to lists, in the order the file holds them, and a channel names its list by number
(`data: 3`); channels that read the same values share a list. The build lays the lists out again in that order,
each at its alignment (fx32 values and sine / cosine pairs at 4 bytes), and writes the offsets. Zero bytes between
two lists that the next list's alignment adds again are padding, unless a channel's frames read them."""

from __future__ import annotations

import struct

from kiloflop.codecs.base import Codec, DataError, color_text, color_value, items_of
from kiloflop.codecs.g3d import NAME_SIZE, build_dict, name_bytes, name_text, read_dict
from kiloflop.codecs.yamlout import Note
from .xbb import align_up


def anim_set_decode(codec: Codec, data: bytes, sig: str, one) -> dict:
    """The animation set of block `sig`: each animation decoded by `one(block, start, end, where)` (the next one
    starts at its end, the last ends with the block)."""
    block = sig.encode("ascii") + struct.pack("<I", len(data) + 8) + data
    entries, names, reserved, at = read_dict(block, 8, f"{codec.name}: animations")
    starts = [struct.unpack("<I", e)[0] for e in entries]
    doc = {"format": codec.name}
    if reserved:
        doc["reserved"] = reserved
    anims = []
    for i, (start, n) in enumerate(zip(starts, names)):
        if start != at:
            raise DataError(f"{codec.name}: animation {n!r} is not where the one before ends")
        at = starts[i + 1] if i + 1 < len(starts) else len(block)
        anims.append(Note({"name": n} | one(block, start, at, f"{codec.name}: {n!r}"), str(i)))
    doc["animations"] = anims
    return doc


def anim_set_encode(doc: dict, build) -> bytes:
    """The animation set of `doc`, each animation's bytes from `build(anim, where)`."""
    anims = items_of(doc, "animations")
    names = [a.get("name") if isinstance(a, dict) else None for a in anims]
    bodies = []
    for i, a in enumerate(anims):
        if not isinstance(a, dict):
            raise DataError(f"animations[{i}]: an animation's fields expected")
        bodies.append(build(a, f"animations[{i}]"))
    reserved = int(doc.get("reserved", 0))
    at = 8 + len(build_dict(names, [bytes(4)] * len(names), 4, "animations", reserved))
    offsets = []
    for b in bodies:
        offsets.append(struct.pack("<I", at))
        at += len(b)
    return build_dict(names, offsets, 4, "animations", reserved) + b"".join(bodies)


def name_list(block: bytes, at: int, count: int, where: str) -> list[str]:
    return [name_text(block[at + NAME_SIZE * i:at + NAME_SIZE * (i + 1)], where) for i in range(count)]


class PatternAnims(Codec):
    name = "nitro_pattern_anims"
    page = "nitro_3d"
    title = "Texture pattern animations: each material's keys"

    def decode(self, data):
        return anim_set_decode(self, data, "PAT0", self.one), {}

    def one(self, block: bytes, a: int, end: int, where: str) -> dict:
        head, frames, ntex, npltt, ofs_tex, ofs_pltt = struct.unpack_from("<4sHBBHH", block, a)
        if head != b"M\0PT":
            raise DataError(f"{where}: not a texture pattern animation")
        entries, names, reserved, at = read_dict(block, a + 12, f"{where}: materials")
        textures = name_list(block, a + ofs_tex, ntex, where)
        palettes = name_list(block, a + ofs_pltt, npltt, where)
        tex_names = len(set(textures)) == len(textures)
        pltt_names = len(set(palettes)) == len(palettes)
        mats = []
        for e, n in zip(entries, names):
            nfv, flag, ratio, ofs = struct.unpack("<HHhH", e)
            if a + ofs != at:
                raise DataError(f"{where}: material {n!r}'s keys are not after the ones before")
            keys = []
            for k in range(nfv):
                frame, tex, pltt = struct.unpack_from("<HBB", block, at + 4 * k)
                keys.append({"frame": frame,
                             "texture": textures[tex] if tex_names and tex < ntex else tex,
                             "palette": palettes[pltt] if pltt_names and pltt < npltt else pltt})
            at += 4 * nfv
            mat = {"name": n, "ratio": ratio}
            if flag:
                mat["flag"] = flag
            mat["keys"] = keys
            mats.append(mat)
        if a + ofs_tex != at or ofs_pltt != ofs_tex + NAME_SIZE * ntex or a + ofs_pltt + NAME_SIZE * npltt != end:
            raise DataError(f"{where}: the names are not after the keys, to the end")
        anim = {"frames": frames, "textures": textures, "palettes": palettes}
        if reserved:
            anim["reserved"] = reserved
        anim["materials"] = mats
        return anim

    def encode(self, doc, files):
        return anim_set_encode(doc, self.build)

    def build(self, anim: dict, where: str) -> bytes:
        textures = [str(t) for t in items_of(anim, "textures")]
        palettes = [str(p) for p in items_of(anim, "palettes")]
        mats = items_of(anim, "materials")
        reserved = int(anim.get("reserved", 0))
        names = [m.get("name") if isinstance(m, dict) else None for m in mats]
        at = 12 + len(build_dict(names, [bytes(8)] * len(mats), 8, "materials", reserved))
        entries, keys = [], bytearray()
        for i, m in enumerate(mats):
            rows = m.get("keys") if isinstance(m, dict) else None
            if not isinstance(rows, list):
                raise DataError(f"{where}.materials[{i}]: name, ratio and keys")
            entries.append(struct.pack("<HHhH", len(rows), int(m.get("flag", 0)), int(m.get("ratio", 0)),
                                       at + len(keys)))
            for k, row in enumerate(rows):
                here = f"{where}.materials[{i}].keys[{k}]"
                if not isinstance(row, dict):
                    raise DataError(f"{here}: frame, texture, palette")
                keys += struct.pack("<HBB", int(row.get("frame", 0)), self.index(row.get("texture"), textures, here),
                                    self.index(row.get("palette"), palettes, here))
        ofs_tex = at + len(keys)
        ofs_pltt = ofs_tex + NAME_SIZE * len(textures)
        head = struct.pack("<4sHBBHH", b"M\0PT", int(anim.get("frames", 0)), len(textures), len(palettes),
                           ofs_tex, ofs_pltt)
        return head + build_dict(names, entries, 8, f"{where}.materials", reserved) + bytes(keys) + \
            b"".join(name_bytes(n, f"{where}.textures") for n in textures) + \
            b"".join(name_bytes(n, f"{where}.palettes") for n in palettes)

    @staticmethod
    def index(value, names: list[str], where: str) -> int:
        if isinstance(value, int) and not isinstance(value, bool) and 0 <= value < 256:
            return value
        if value in names:
            return names.index(value)
        raise DataError(f"{where}: {value!r} is not in the animation's names (or a number)")


# --- value arrays ---------------------------------------------------------------------------------------------------

# A value array's element: struct format, size, the alignment it is laid out at.
KINDS = {"fx32": ("i", 4, 4), "fx16": ("h", 2, 2), "u16": ("H", 2, 2), "u8": ("B", 1, 1), "sincos": ("h", 2, 4)}
STEPS = {0: 1, 1: 2, 2: 4}
STEP_CODES = {v: k for k, v in STEPS.items()}


def frame_count(frames: int, info_step: int, last: int) -> int:
    """How many values a channel's frames read at least (anm/nsbca.c's getTransData_: up to the last interpolated
    frame a value every `step` frames, one value a frame after it)."""
    step = STEPS.get(info_step, 1)
    if step == 1:
        return frames
    top = 0
    for f in range(frames):
        if f % step == 0:
            top = max(top, f // step)
        elif f > last:
            top = max(top, last // step + (f % step if step == 4 else 1))
        else:
            top = max(top, f // step + 1)
    return top + 1


def read_arrays(block: bytes, a: int, start: int, end: int, refs: list[tuple[int, str, int]], where: str):
    """The value arrays of the animation at `a` (offsets from it): `refs` are (offset, kind, at least this many
    values) of each channel that reads values, laid out in offset order from `start` to `end`. Returns the arrays
    (type and values) and each offset's index."""
    if not refs:
        if start != end:
            raise DataError(f"{where}: bytes after the animation's data")
        return [], {}
    starts = sorted({off for off, _k, _n in refs})
    if starts[0] < start or starts[-1] >= end:
        raise DataError(f"{where}: a value array outside the animation's data")
    kind_at, least = {}, {}
    for off, kind, n in refs:
        if off not in kind_at or KINDS[kind][2] > KINDS[kind_at[off]][2]:
            kind_at[off] = kind
        least[off] = max(least.get(off, 0), n * KINDS[kind][1])
    if align_up(start, KINDS[kind_at[starts[0]]][2]) != starts[0]:
        raise DataError(f"{where}: the value arrays do not start where this tool lays them out")
    arrays, index = [], {}
    for i, off in enumerate(starts):
        nxt = starts[i + 1] if i + 1 < len(starts) else end
        nxt_align = KINDS[kind_at[starts[i + 1]]][2] if i + 1 < len(starts) else 4
        fmt, size, _align = KINDS[kind_at[off]]
        length = nxt - off
        for n in range(align_up(min(least[off], length), size), length, size):
            if not block[a + off + n:a + nxt].strip(b"\0") and align_up(off + n, nxt_align) == nxt:
                length = n
                break
        if length % size:
            raise DataError(f"{where}: a value array that is not whole values")
        index[off] = i
        arrays.append(Note({"type": kind_at[off],
                            "values": list(struct.unpack_from(f"<{length // size}{fmt}", block, a + off))}, str(i)))
    return arrays, index


def lay_arrays(arrays: list, start: int, where: str) -> tuple[bytes, list[int]]:
    """The arrays' bytes from offset `start` (each at its alignment, zeros to a 4-byte boundary after the last) and
    each one's offset."""
    out, offsets = bytearray(), []
    for i, arr in enumerate(arrays):
        if not isinstance(arr, dict) or arr.get("type") not in KINDS or not isinstance(arr.get("values"), list):
            raise DataError(f"{where}.data[{i}]: type ({', '.join(KINDS)}) and values")
        fmt, _size, align = KINDS[arr["type"]]
        out += bytes(align_up(start + len(out), align) - start - len(out))
        offsets.append(start + len(out))
        try:
            out += struct.pack(f"<{len(arr['values'])}{fmt}", *arr["values"])
        except struct.error as e:
            raise DataError(f"{where}.data[{i}]: {e}") from e
    out += bytes(align_up(start + len(out), 4) - start - len(out))
    return bytes(out), offsets


def data_ref(ch, count: int, where: str) -> int:
    i = ch.get("data") if isinstance(ch, dict) else None
    if not isinstance(i, int) or not 0 <= i < count:
        raise DataError(f"{where}.data: the number of one of the animation's value lists")
    return i


# --- joints (JNT0) ------------------------------------------------------------------------------------------------

J_IDENTITY, J_IDENTITY_T, J_BASE_T = 0x1, 0x2, 0x4
J_CONST_T = (0x8, 0x10, 0x20)
J_IDENTITY_R, J_BASE_R, J_CONST_R = 0x40, 0x80, 0x100
J_IDENTITY_S, J_BASE_S = 0x200, 0x400
J_CONST_S = (0x800, 0x1000, 0x2000)
J_FX16 = 0x20000000
# The converter's tags: an identity node has every identity and constant bit; an identity part has its constant bits.
J_IDENTITY_NODE = 0x3B7B
J_PARTS = ((J_IDENTITY_T, J_BASE_T, sum(J_CONST_T)), (J_IDENTITY_R, J_BASE_R, J_CONST_R),
           (J_IDENTITY_S, J_BASE_S, sum(J_CONST_S)))


def jnt_canonical(tag: int) -> int:
    """The tag the build writes for what `tag` says."""
    if tag & J_IDENTITY:
        return tag & 0xFF000000 | J_IDENTITY_NODE
    out = tag & 0xFF000000
    for identity, base, const in J_PARTS:
        if tag & identity:
            out |= identity | const | tag & base
        elif tag & base:
            out |= base
        else:
            out |= tag & const
    return out
LAST_SHIFT, LAST_MASK = 16, 0x1FFF
AXES = "xyz"


def jnt_channel(info: int, index: int) -> dict:
    ch = {"data": index, "step": STEPS.get(info >> 30, 1), "last": info >> LAST_SHIFT & LAST_MASK}
    if info >> 30 == 3 or info & 0xFFFF:
        ch["info"] = info  # bits the fields do not say: kept as they are
    return ch


def jnt_info(ch: dict, fx16: bool, where: str) -> int:
    if "info" in ch:
        return int(ch["info"]) & 0xFFFFFFFF
    if ch.get("step", 1) not in STEP_CODES:
        raise DataError(f"{where}.step: 1, 2 or 4")
    return STEP_CODES[ch.get("step", 1)] << 30 | fx16 << 29 | (int(ch.get("last", 0)) & LAST_MASK) << LAST_SHIFT


class JointAnims(Codec):
    name = "nitro_joint_anims"
    page = "nitro_3d"
    title = "Joint animations: each node's translation, rotation and scale by frame"

    def decode(self, data):
        return anim_set_decode(self, data, "JNT0", self.one), {}

    def one(self, block: bytes, a: int, end: int, where: str) -> dict:
        head, frames, count, flag, ofs_rot3, ofs_rot5 = struct.unpack_from("<4sHHIII", block, a)
        if head != b"J\0AC":
            raise DataError(f"{where}: not a joint animation")
        end -= a
        tag_offsets = struct.unpack_from(f"<{count}H", block, a + 20)
        at = align_up(20 + 2 * count, 4)
        nodes, refs = [], []
        for k, t in enumerate(tag_offsets):
            if t != at:
                raise DataError(f"{where}: node {k}'s data is not after the one before")
            tag = struct.unpack_from("<I", block, a + t)[0]
            p, chans = t + 4, {}
            if not tag & J_IDENTITY:
                if not tag & (J_IDENTITY_T | J_BASE_T):
                    for axis, bit in zip(AXES, J_CONST_T):
                        if tag & bit:
                            chans["t" + axis] = ("const", struct.unpack_from("<i", block, a + p)[0])
                            p += 4
                        else:
                            info, off = struct.unpack_from("<II", block, a + p)
                            kind = "fx16" if info & J_FX16 else "fx32"
                            chans["t" + axis] = ("data", info, off)
                            refs.append((off, kind, frame_count(frames, info >> 30, info >> LAST_SHIFT & LAST_MASK)))
                            p += 8
                if not tag & (J_IDENTITY_R | J_BASE_R):
                    if tag & J_CONST_R:
                        chans["r"] = ("const", struct.unpack_from("<I", block, a + p)[0])
                        p += 4
                    else:
                        info, off = struct.unpack_from("<II", block, a + p)
                        chans["r"] = ("data", info, off)
                        refs.append((off, "u16", frame_count(frames, info >> 30, info >> LAST_SHIFT & LAST_MASK)))
                        p += 8
                if not tag & (J_IDENTITY_S | J_BASE_S):
                    for axis, bit in zip(AXES, J_CONST_S):
                        if tag & bit:
                            chans["s" + axis] = ("const", list(struct.unpack_from("<2i", block, a + p)))
                        else:
                            info, off = struct.unpack_from("<II", block, a + p)
                            kind = "fx16" if info & J_FX16 else "fx32"
                            chans["s" + axis] = ("data", info, off)
                            refs.append((off, kind,
                                         2 * frame_count(frames, info >> 30, info >> LAST_SHIFT & LAST_MASK)))
                        p += 8
            nodes.append((tag, chans))
            at = p
        if ofs_rot3 != at or ofs_rot5 < ofs_rot3:
            raise DataError(f"{where}: the rotations are not after the nodes")
        data_at = min((off for off, _k, _n in refs), default=end)
        rot3_end = ofs_rot3 + (ofs_rot5 - ofs_rot3) // 6 * 6
        rot5_end = ofs_rot5 + (data_at - ofs_rot5) // 10 * 10
        if align_up(rot3_end, 4) != ofs_rot5:
            raise DataError(f"{where}: the rotations are not laid out as this tool does")
        rot3 = [list(v) for v in struct.iter_unpack("<3h", block[a + ofs_rot3:a + rot3_end])]
        rot5 = [list(v) for v in struct.iter_unpack("<5h", block[a + ofs_rot5:a + rot5_end])]
        arrays, index = read_arrays(block, a, align_up(rot5_end, 4), end, refs, where)
        out = []
        for k, (tag, chans) in enumerate(nodes):
            node = {}
            if tag >> 24:
                node["node"] = tag >> 24
            if tag & J_IDENTITY:
                node["identity"] = True
            else:
                node["translate"] = self.part(tag, J_IDENTITY_T, J_BASE_T, chans, "t", index)
                node["rotate"] = self.part(tag, J_IDENTITY_R, J_BASE_R, chans, "r", index)
                node["scale"] = self.part(tag, J_IDENTITY_S, J_BASE_S, chans, "s", index)
            if tag != jnt_canonical(tag):
                node["tag"] = tag  # bits the fields do not say: kept as they are
            out.append(Note(node, str(k)))
        anim = {"frames": frames}
        if flag:
            anim["flag"] = flag
        return anim | {"nodes": out, "rot3": rot3, "rot5": rot5, "data": arrays}

    @staticmethod
    def part(tag: int, identity: int, base: int, chans: dict, key: str, index: dict):
        if tag & identity:
            return "identity_base" if tag & base else "identity"
        if tag & base:
            return "base"
        out = []
        for name in ([key] if key == "r" else [key + axis for axis in AXES]):
            kind, *rest = chans[name]
            out.append({"const": rest[0]} if kind == "const" else jnt_channel(rest[0], index[rest[1]]))
        return out[0] if key == "r" else out

    def encode(self, doc, files):
        return anim_set_encode(doc, self.build)

    def build(self, anim: dict, where: str) -> bytes:
        nodes = items_of(anim, "nodes")
        arrays = items_of(anim, "data")
        rot3, rot5 = items_of(anim, "rot3"), items_of(anim, "rot5")
        types = [a.get("type") if isinstance(a, dict) else None for a in arrays]
        # the nodes' data, its offsets to be filled in once the arrays are placed: (position, array) pairs
        blocks, fixups = [], []
        for k, node in enumerate(nodes):
            here = f"{where}.nodes[{k}]"
            if not isinstance(node, dict):
                raise DataError(f"{here}: a node's fields expected")
            tag = (int(node.get("node", 0)) & 0xFF) << 24
            body = bytearray()
            if node.get("identity"):
                tag |= J_IDENTITY_NODE
            else:
                tag |= self.part_tag(node.get("translate"), J_IDENTITY_T, J_BASE_T, sum(J_CONST_T), f"{here}.translate")
                tag |= self.part_tag(node.get("rotate"), J_IDENTITY_R, J_BASE_R, J_CONST_R, f"{here}.rotate")
                tag |= self.part_tag(node.get("scale"), J_IDENTITY_S, J_BASE_S, sum(J_CONST_S), f"{here}.scale")
                t, r, sc = node.get("translate"), node.get("rotate"), node.get("scale")
                if isinstance(t, list):
                    for axis, bit, ch in zip(AXES, J_CONST_T, self.three(t, f"{here}.translate")):
                        if "const" in ch:
                            tag |= bit
                            body += struct.pack("<i", int(ch["const"]))
                        else:
                            i = data_ref(ch, len(arrays), f"{here}.translate.{axis}")
                            body += struct.pack("<I", jnt_info(ch, types[i] == "fx16", f"{here}.translate.{axis}"))
                            fixups.append((k, len(body), i))
                            body += bytes(4)
                if isinstance(r, dict):
                    if "const" in r:
                        tag |= J_CONST_R
                        body += struct.pack("<I", int(r["const"]) & 0xFFFFFFFF)
                    else:
                        i = data_ref(r, len(arrays), f"{here}.rotate")
                        body += struct.pack("<I", jnt_info(r, False, f"{here}.rotate"))
                        fixups.append((k, len(body), i))
                        body += bytes(4)
                if isinstance(sc, list):
                    for axis, bit, ch in zip(AXES, J_CONST_S, self.three(sc, f"{here}.scale")):
                        if "const" in ch:
                            tag |= bit
                            v = ch["const"]
                            if not (isinstance(v, list) and len(v) == 2):
                                raise DataError(f"{here}.scale.{axis}.const: [scale, its inverse]")
                            body += struct.pack("<2i", *v)
                        else:
                            i = data_ref(ch, len(arrays), f"{here}.scale.{axis}")
                            body += struct.pack("<I", jnt_info(ch, types[i] == "fx16", f"{here}.scale.{axis}"))
                            fixups.append((k, len(body), i))
                            body += bytes(4)
            if "tag" in node:
                tag = int(node["tag"]) & 0xFFFFFFFF
            blocks.append(bytearray(struct.pack("<I", tag)) + body)
        at = align_up(20 + 2 * len(nodes), 4)
        offsets = []
        for b in blocks:
            offsets.append(at)
            at += len(b)
        ofs_rot3 = at
        try:
            pool3 = b"".join(struct.pack("<3h", *v) for v in rot3)
            pool5 = b"".join(struct.pack("<5h", *v) for v in rot5)
        except (struct.error, TypeError) as e:
            raise DataError(f"{where}.rot3 / rot5: three and five fx16 values an entry ({e})") from e
        ofs_rot5 = align_up(ofs_rot3 + len(pool3), 4)
        data_at = align_up(ofs_rot5 + len(pool5), 4)
        values, places = lay_arrays(arrays, data_at, where)
        for k, pos, i in fixups:
            blocks[k][4 + pos:8 + pos] = struct.pack("<I", places[i])
        head = struct.pack("<4sHHIII", b"J\0AC", int(anim.get("frames", 0)), len(nodes), int(anim.get("flag", 0)),
                           ofs_rot3, ofs_rot5) + struct.pack(f"<{len(nodes)}H", *offsets)
        head += bytes(align_up(len(head), 4) - len(head))
        return head + b"".join(blocks) + pool3 + bytes(ofs_rot5 - ofs_rot3 - len(pool3)) + pool5 + \
            bytes(data_at - ofs_rot5 - len(pool5)) + values

    @staticmethod
    def part_tag(value, identity: int, base: int, const: int, where: str) -> int:
        if value == "identity":
            return identity | const
        if value == "base":
            return base
        if value == "identity_base":
            return identity | const | base
        if isinstance(value, (list, dict)):
            return 0
        raise DataError(f"{where}: identity, base, or the channels")

    @staticmethod
    def three(chans, where: str) -> list:
        if not (isinstance(chans, list) and len(chans) == 3 and all(isinstance(c, dict) for c in chans)):
            raise DataError(f"{where}: three channels (x, y, z), each a const or data")
        return chans


# --- texture SRT (SRT0) -------------------------------------------------------------------------------------------

S_CONST, S_FX16 = 0x20000000, 0x10000000
SRT_PARTS = ("scale_s", "scale_t", "rotate", "translate_s", "translate_t")


def srt_kind(part: str, info: int) -> str:
    return "sincos" if part == "rotate" else "fx16" if info & S_FX16 else "fx32"


class TexSrtAnims(Codec):
    name = "nitro_tex_srt_anims"
    page = "nitro_3d"
    title = "Texture SRT animations: each material's texture scale, rotation and translation by frame"

    def decode(self, data):
        return anim_set_decode(self, data, "SRT0", self.one), {}

    def one(self, block: bytes, a: int, end: int, where: str) -> dict:
        head, frames, flag, mode = struct.unpack_from("<4sHBB", block, a)
        if head != b"M\0AT":
            raise DataError(f"{where}: not a texture SRT animation")
        end -= a
        entries, names, reserved, dict_end = read_dict(block, a + 8, f"{where}: materials")
        refs, rows = [], []
        for e in entries:
            words = struct.unpack("<10I", e)
            row = []
            for k, part in enumerate(SRT_PARTS):
                info, ex = words[2 * k], words[2 * k + 1]
                row.append((part, info, ex))
                if not info & S_CONST:
                    n = frame_count(frames, info >> 30, info & 0xFFFF)
                    refs.append((ex, srt_kind(part, info), 2 * n if part == "rotate" else n))
            rows.append(row)
        data_at = min((off for off, _k, _n in refs), default=end)
        lead_end = dict_end - a + (data_at - (dict_end - a)) // 4 * 4
        lead = list(struct.unpack_from(f"<{(lead_end - (dict_end - a)) // 4}I", block, dict_end))
        arrays, index = read_arrays(block, a, lead_end, end, refs, where)
        mats = []
        for n, row in zip(names, rows):
            mat = {"name": n}
            for part, info, ex in row:
                if info & S_CONST:
                    ch = {"const": ex}
                    if info >> 30:
                        ch["step"] = STEPS.get(info >> 30, 1)
                    if info & 0xFFFF:
                        ch["last"] = info & 0xFFFF
                else:
                    ch = {"data": index[ex], "step": STEPS.get(info >> 30, 1), "last": info & 0xFFFF}
                if info & S_FX16:
                    ch["fx16"] = True
                if info >> 30 == 3 or info & 0x0FFF0000:
                    ch["info"] = info  # bits the fields do not say: kept as they are
                mat[part] = ch
            mats.append(mat)
        anim = {"frames": frames}
        if flag:
            anim["flag"] = flag
        anim["tex_mtx_mode"] = mode
        if reserved:
            anim["reserved"] = reserved
        firsts = [ex for _part, info, ex in rows[0] if info & S_CONST] if rows else []
        if lead:
            anim["lead"] = len(lead) if lead == firsts[:len(lead)] else lead
        return anim | {"materials": mats, "data": arrays}

    def encode(self, doc, files):
        return anim_set_encode(doc, self.build)

    def build(self, anim: dict, where: str) -> bytes:
        mats = items_of(anim, "materials")
        arrays = items_of(anim, "data")
        reserved = int(anim.get("reserved", 0))
        lead = anim.get("lead", [])
        if isinstance(lead, int):
            first = mats[0] if mats and isinstance(mats[0], dict) else {}
            consts = [first[p]["const"] for p in SRT_PARTS if isinstance(first.get(p), dict) and "const" in first[p]]
            if lead > len(consts):
                raise DataError(f"{where}.lead: more words than the first material has constants")
            lead = consts[:lead]
        if not isinstance(lead, list):
            raise DataError(f"{where}.lead: a count of the first material's constants, or the words")
        names = [m.get("name") if isinstance(m, dict) else None for m in mats]
        dict_size = len(build_dict(names, [bytes(40)] * len(mats), 40, "materials", reserved))
        data_at = 8 + dict_size + 4 * len(lead)
        values, places = lay_arrays(arrays, data_at, where)
        entries = []
        for i, m in enumerate(mats):
            words = []
            for part in SRT_PARTS:
                here = f"{where}.materials[{i}].{part}"
                ch = m.get(part) if isinstance(m, dict) else None
                if not isinstance(ch, dict):
                    raise DataError(f"{here}: a const or data")
                if ch.get("step", 1) not in STEP_CODES:
                    raise DataError(f"{here}.step: 1, 2 or 4")
                info = STEP_CODES[ch.get("step", 1)] << 30 | bool(ch.get("fx16")) * S_FX16 | \
                    int(ch.get("last", 0)) & 0xFFFF
                if "const" in ch:
                    info |= S_CONST
                    ex = int(ch["const"]) & 0xFFFFFFFF
                else:
                    ex = places[data_ref(ch, len(arrays), here)]
                if "info" in ch:
                    info = int(ch["info"]) & 0xFFFFFFFF
                words += [info, ex]
            entries.append(struct.pack("<10I", *words))
        head = struct.pack("<4sHBB", b"M\0AT", int(anim.get("frames", 0)), int(anim.get("flag", 0)),
                           int(anim.get("tex_mtx_mode", 0)))
        return head + build_dict(names, entries, 40, f"{where}.materials", reserved) + \
            struct.pack(f"<{len(lead)}I", *(int(v) & 0xFFFFFFFF for v in lead)) + values


# --- material colors (MAT0) --------------------------------------------------------------------------------------

M_CONST = 0x20000000
MAT_PARTS = ("diffuse", "ambient", "specular", "emission", "polygon_alpha")


class MatColorAnims(Codec):
    name = "nitro_mat_color_anims"
    page = "nitro_3d"
    title = "Material color animations: each material's colors and alpha by frame"

    def decode(self, data):
        return anim_set_decode(self, data, "MAT0", self.one), {}

    def one(self, block: bytes, a: int, end: int, where: str) -> dict:
        head, frames, flag = struct.unpack_from("<4sHH", block, a)
        if head != b"M\0AM":
            raise DataError(f"{where}: not a material color animation")
        end -= a
        entries, names, reserved, dict_end = read_dict(block, a + 8, f"{where}: materials")
        refs, rows = [], []
        for e in entries:
            infos = struct.unpack("<5I", e)
            rows.append(infos)
            for part, info in zip(MAT_PARTS, infos):
                if not info & M_CONST:
                    refs.append((info & 0xFFFF, "u8" if part == "polygon_alpha" else "u16",
                                 frame_count(frames, info >> 30, info >> LAST_SHIFT & LAST_MASK)))
        arrays, index = read_arrays(block, a, dict_end - a, end, refs, where)
        for arr in arrays:
            if arr.value["type"] == "u16":
                arr.value["type"] = "colors"
                arr.value["values"] = [color_text(v) for v in arr.value["values"]]
        mats = []
        for n, infos in zip(names, rows):
            mat = {"name": n}
            for part, info in zip(MAT_PARTS, infos):
                if info & M_CONST:
                    v = info & 0xFFFF
                    ch = {"const": v if part == "polygon_alpha" else color_text(v)}
                    if info & 0xC0000000:
                        ch["step"] = STEPS.get(info >> 30, 1)
                else:
                    ch = {"data": index[info & 0xFFFF], "step": STEPS.get(info >> 30, 1)}
                ch["last"] = info >> LAST_SHIFT & LAST_MASK
                if info >> 30 == 3:
                    ch["info"] = info
                mat[part] = ch
            mats.append(mat)
        anim = {"frames": frames}
        if flag:
            anim["flag"] = flag
        if reserved:
            anim["reserved"] = reserved
        return anim | {"materials": mats, "data": arrays}

    def encode(self, doc, files):
        return anim_set_encode(doc, self.build)

    def build(self, anim: dict, where: str) -> bytes:
        mats = items_of(anim, "materials")
        arrays = []
        for i, arr in enumerate(items_of(anim, "data")):
            if isinstance(arr, dict) and arr.get("type") == "colors" and isinstance(arr.get("values"), list):
                arr = {"type": "u16", "values": [color_value(v, f"{where}.data[{i}]") for v in arr["values"]]}
            arrays.append(arr)
        reserved = int(anim.get("reserved", 0))
        names = [m.get("name") if isinstance(m, dict) else None for m in mats]
        data_at = 8 + len(build_dict(names, [bytes(20)] * len(mats), 20, "materials", reserved))
        values, places = lay_arrays(arrays, data_at, where)
        entries = []
        for i, m in enumerate(mats):
            infos = []
            for part in MAT_PARTS:
                here = f"{where}.materials[{i}].{part}"
                ch = m.get(part) if isinstance(m, dict) else None
                if not isinstance(ch, dict):
                    raise DataError(f"{here}: a const or data")
                if ch.get("step", 1) not in STEP_CODES:
                    raise DataError(f"{here}.step: 1, 2 or 4")
                info = STEP_CODES[ch.get("step", 1)] << 30 | (int(ch.get("last", 0)) & LAST_MASK) << LAST_SHIFT
                if "const" in ch:
                    v = ch["const"]
                    info |= M_CONST | (int(v) if part == "polygon_alpha" else color_value(v, here)) & 0xFFFF
                else:
                    info |= places[data_ref(ch, len(arrays), here)] & 0xFFFF
                if "info" in ch:
                    info = int(ch["info"]) & 0xFFFFFFFF
                infos.append(info)
            entries.append(struct.pack("<5I", *infos))
        head = struct.pack("<4sHH", b"M\0AM", int(anim.get("frames", 0)), int(anim.get("flag", 0)))
        return head + build_dict(names, entries, 20, f"{where}.materials", reserved) + values
