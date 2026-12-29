/* MsgCharacter.cpp: one speaker of the talk box, class MsgCharacter: the face, the name plate
 * with the name, and the hearts. */
#include "system/text/MsgCharacter.hpp"

#include <nitro/mi/memory.h>
#include <stdio.h>
#include <string.h>

#include "common/heap.h"
#include "common/types.h"

#include "game/game_state/game_state.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/npcs/npc_model.hpp"

#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"

// --------------------
// TYPES
// --------------------

/* Where a name's glyphs start on a side. */
struct NamePlatePos {
    s16 x;
    s16 y;
};

// --------------------
// CONSTANTS
// --------------------

/* A speaker's cells. */
enum { PART_FACE, PART_PLATE, PART_HEARTS, PART_COUNT };

// --------------------
// DATA
// --------------------

static MsgCharacterPart s_parts[PART_COUNT] = {
    /* PART_FACE */
    {"rom/face/face_%03d_%02d.NCBR",
     "rom/face/face_%03d.NCLR",
     "rom/face/face_%03d_%02d.NCER",
     "rom/face/face_%03d_%02d.NANR",
     {{0x31, 0xA8}, {0xCF, 0xA8}},
     1},
    /* PART_PLATE */
    {"rom/mes/name_window.NCBR",
     "rom/mes/window.NCLR",
     "rom/mes/name_window.NCER",
     "rom/mes/name_window.NANR",
     {{0x80, 0x60}, {0x80, 0x60}},
     0},
    /* PART_HEARTS */
    {"rom/mes/heart.NCBR",
     "rom/mes/heart.NCLR",
     "rom/mes/heart.NCER",
     "rom/mes/heart.NANR",
     {{0x0E, 0x9C}, {0xF2, 0x9C}},
     2},
};
/* The name shown when the speaker has none: "？？？" in Shift-JIS. */
static const char *s_default_name = "\x81\x48\x81\x48\x81\x48";
static const NamePlatePos s_name_pos[] = {{6, 0xAC}, {0xFA, 0xAC}};

// --------------------
// FUNCTIONS
// --------------------

/* Where this side's name starts. */
inline s16 MsgCharacter::name_x() const
{
    return s_name_pos[side].x;
}

inline s16 MsgCharacter::name_y() const
{
    return s_name_pos[side].y;
}

MsgCharacter::MsgCharacter(int side, u8 z)
    : hearts(0), plate(0), glyphs(0), depth(z), slot(0), count(0)
{
    this->font = new ("MsgCharacter.cpp(82)") Font;
    plate_create(&s_parts[PART_PLATE], side);
    hearts_create(&s_parts[PART_HEARTS], side);
    MI_CpuFill8(faces, 0, sizeof(faces));
    this->side = side;
    face = NPC_NONE;
    expression = EXPRESSION_NONE;
    draw_flags = 0;
}

MsgCharacter::~MsgCharacter()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(faces); i++)
        face_release(i);
    plate_release();
    hearts_release();
    glyphs_free();
    delete font;
    face = NPC_NONE;
    expression = EXPRESSION_NONE;
    draw_flags = 0;
}

void MsgCharacter::stop()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(faces); i++)
        face_release(i);
    glyphs_free();
    face = NPC_NONE;
    expression = EXPRESSION_NONE;
    draw_flags = 0;
}

void MsgCharacter::draw()
{
    int i;

    if (draw_flags == 0)
        return;
    for (i = 0; i < ARRAY_COUNT(faces); i++) {
        if (faces[i] != 0)
            WidgetList::instance()->add(faces[i]);
    }
    if (plate != 0 && (draw_flags & MSG_CHARACTER_NAME))
        WidgetList::instance()->add(plate);
    if (hearts != 0 && (draw_flags & MSG_CHARACTER_HEARTS))
        WidgetList::instance()->add(hearts);
    if (glyphs == 0)
        return;
    for (i = 0; i < count; i++)
        BillboardDrawList::instance()->submit(&glyphs[i]);
}

int MsgCharacter::place(NpcId face_id, NpcId name_id, int expr)
{
    int new_flags;

    face_show(face_id, expr);
    if (face_id != NPC_NONE || name_id != NPC_NONE) {
        name_set(name_id);
        new_flags = draw_flags | MSG_CHARACTER_SHOWN;
        draw_flags = new_flags;
    } else {
        new_flags = draw_flags & ~(MSG_CHARACTER_SHOWN | MSG_CHARACTER_NAME);
        draw_flags = new_flags;
    }
    return new_flags;
}

/* Show face `face_id` with expression `expr` in the next ring slot (with the hearts for a marriage
 * candidate), then release the face it replaces. */
void MsgCharacter::face_show(NpcId face_id, int expr)
{
    u8 old = slot;

    if (face_id == face && expr == expression)
        return;
    if (faces[old] != 0) {
        slot++;
        if (slot >= ARRAY_COUNT(faces))
            slot = 0;
    }
    if (face_id != NPC_NONE) {
        face_add(&s_parts[PART_FACE], side, face_id, expr);
        if (InhabitantManager::instance()->is_marriage_candidate(face_id)) {
            hearts_show(face_id);
            draw_flags |= MSG_CHARACTER_HEARTS;
        } else
            draw_flags &= ~MSG_CHARACTER_HEARTS;
    } else {
        if (glyphs)
            glyphs_free();
        draw_flags &= ~MSG_CHARACTER_NAME;
        draw_flags &= ~MSG_CHARACTER_HEARTS;
    }
    if (faces[old] != 0 && old != slot)
        face_release(old);
    face = face_id;
    expression = expr;
}

/* The current face with expression `expr`. */
void MsgCharacter::expression_set(int expr)
{
    face_show(face, expr);
}

/* The name plate of inhabitant `name_id`. */
void MsgCharacter::name_set(NpcId name_id)
{
    if (glyphs)
        glyphs_free();
    glyphs_build(name_id, side, name_x(), name_y());
    draw_flags |= MSG_CHARACTER_NAME;
}

void MsgCharacter::set_depth(int z)
{
    int i;
    int j;

    for (i = 0; i < ARRAY_COUNT(faces); i++) {
        if (faces[i] != 0)
            faces[i]->set_depth(z + s_parts[PART_FACE].z);
    }
    if (plate != 0)
        plate->set_depth(z + s_parts[PART_PLATE].z);
    if (hearts != 0)
        hearts->set_depth(z + s_parts[PART_HEARTS].z);
    if (glyphs != 0) {
        for (j = 0; j < count; j++)
            glyphs[j].set_depth(z);
    }
    this->depth = z;
}

void MsgCharacter::face_add(const MsgCharacterPart *part, int side, NpcId face_id, int expr)
{
    char names[CELL_FILE_KIND_COUNT][0x20];
    int picture;

    picture = expr + side * EXPRESSION_COUNT;
    sprintf(names[CELL_FILE_TILES], part->chr, face_id, picture);
    sprintf(names[CELL_FILE_PALETTE], part->pltt, face_id);
    sprintf(names[CELL_FILE_CELLS], part->cells, face_id, picture);
    sprintf(names[CELL_FILE_ANIMS], part->anims, face_id, picture);
    faces[slot] =
        cell_create_files(names[CELL_FILE_TILES], names[CELL_FILE_PALETTE], names[CELL_FILE_CELLS],
                          names[CELL_FILE_ANIMS], part->pos[side][0], part->pos[side][1]);
    faces[slot]->set_depth(depth + part->z);
    faces[slot]->draw_flags_set(CELL_SCREEN_SPACE);
}

void MsgCharacter::plate_create(const MsgCharacterPart *part, int side)
{
    plate = cell_create_files(part->chr, part->pltt, part->cells, part->anims, part->pos[side][0],
                              part->pos[side][1]);
    plate->sequence_set((u16)side);
    plate->set_depth(depth + part->z);
}

void MsgCharacter::hearts_create(const MsgCharacterPart *part, int side)
{
    hearts = cell_create_files(part->chr, part->pltt, part->cells, part->anims, part->pos[side][0],
                               part->pos[side][1]);
    hearts->set_depth(depth + part->z);
}

/* Build the glyphs of name `name_id` (the default name for 0xFF) from (x, y); the right side's
 * name ends at x. */
void MsgCharacter::glyphs_build(NpcId name_id, int side, int x, int y)
{
    CellSprite glyph;
    s16 token = 0;
    u8 token_len = 0;
    const char *text;
    int len;
    u8 pen_x;
    u8 name_y;

    text = name_id != NPC_NONE ? npc_name_format(name_id) : s_default_name;
    len = strlen(text);
    glyphs = new ("MsgCharacter.cpp(399)") CellSprite[len];
    count = 0;
    if (side == 0) {
        pen_x = x;
        name_y = y;
    } else {
        pen_x = x - len * 8;
        name_y = y;
    }
    while (count < len) {
        if (font->text_token_decode((unsigned char *)text, &token, &token_len) == -1)
            return;
        font->glyph_sprite_create(&glyph, token, token_len, pen_x, name_y, FONT_WINDOW, depth);
        glyphs[count] = glyph;
        /* BUG: text steps one byte per glyph, so a two-byte character also draws its second byte
         * as a glyph of its own: s_default_name (name 0xFF, under Taro's and Felicia's faces in
         * one scene) shows six overlapping glyphs, a stray letter after each question mark. */
        text++;
        count = count + 1;
        pen_x += 8;
    }
}

void MsgCharacter::face_release(u8 slot)
{
    if (faces[slot] != 0) {
        Cell::release(faces[slot], 0);
        faces[slot] = 0;
    }
}

void MsgCharacter::plate_release()
{
    if (plate != 0) {
        Cell::release(plate, 0);
        plate = 0;
    }
}

void MsgCharacter::hearts_release()
{
    if (hearts != 0) {
        Cell::release(hearts, 0);
        hearts = 0;
    }
}

void MsgCharacter::glyphs_free()
{
    unsigned int i;

    if (glyphs == 0)
        return;
    for (i = 0; i < count; i++)
        font->glyph_release(&glyphs[i]);
    delete[] glyphs;
    glyphs = 0;
}

/* The heart color of `face_id`'s friendship points. */
void MsgCharacter::hearts_show(NpcId face_id)
{
    HeartColor level;
    unsigned int friendship = GameState::instance()->inhabitant_friendship_get(face_id);

    if (friendship < HEART_PURPLE_FRIENDSHIP)
        level = HEART_BLACK;
    else if (friendship < HEART_BLUE_FRIENDSHIP)
        level = HEART_PURPLE;
    else if (friendship < HEART_GREEN_FRIENDSHIP)
        level = HEART_BLUE;
    else if (friendship < HEART_YELLOW_FRIENDSHIP)
        level = HEART_GREEN;
    else if (friendship < HEART_ORANGE_FRIENDSHIP)
        level = HEART_YELLOW;
    else if (friendship < HEART_RED_FRIENDSHIP)
        level = HEART_ORANGE;
    else
        level = HEART_RED;

    hearts->sequence_set((u16)(level + 1));
}
