/* MsgCharacter: one speaker of the talk box, at its left (side 0) or its right (1): the face (a
 * ring of two, so the old face stays up until the new one exists), the name plate with the name,
 * and the hearts of a marriage candidate. MsgTalk (MsgTalk.hpp) owns one for each side. */
#ifndef IOH_MSGCHARACTER_HPP
#define IOH_MSGCHARACTER_HPP

#include "common/npc_ids.hpp"
#include "common/types.h"

struct Cell;
struct CellSprite;
struct Font;

/* One cell of a speaker: its tiles, palette, cells and animation file names (the face's are
 * sprintf patterns), its position on each side and its depth. */
struct MsgCharacterPart {
    const char *chr;
    const char *pltt;
    const char *cells;
    const char *anims;
    s16 pos[2][2]; /* [side][x, y] */
    u8 z;
};

IOH_CHECK_SIZE(MsgCharacterPart, 0x1C);

/* A face's expressions (SCRIPT_CMD_TEXT_CHARACTER_PLACE_LEFT's `expression`), by the pictures:
 * rom/face's face_<face>_<picture> files hold the left side's face in pictures 0..5, the right
 * side's in 6..11. Everyone has the first four; WORRIED and BASHFUL are drawn for the marriage
 * candidates and the players only (Karen has a left-side WORRIED, but no right-side one). */
enum FaceExpression {
    EXPRESSION_NONE = -1,
    EXPRESSION_NEUTRAL = 0,
    EXPRESSION_HAPPY = 1,
    EXPRESSION_ANGRY = 2,
    EXPRESSION_SAD = 3,
    EXPRESSION_WORRIED = 4,
    EXPRESSION_BASHFUL = 5,
    EXPRESSION_COUNT = 6,
};

/* MsgCharacter::draw_flags */
#define MSG_CHARACTER_SHOWN 0x01  /* placed: draw the faces */
#define MSG_CHARACTER_NAME 0x02   /* draw the name plate */
#define MSG_CHARACTER_HEARTS 0x04 /* draw the hearts (a marriage candidate's face) */

class MsgCharacter
{
  public:
    MsgCharacter(int side, u8 z);
    ~MsgCharacter();
    void stop(); /* the faces and the name go, the parts stay */
    void draw();
    int place(NpcId face_id, NpcId name_id, int expr); /* NPC_NONE twice hides the speaker */
    void face_show(NpcId face_id, int expr);
    void expression_set(int expr);
    void name_set(NpcId name_id); /* the speaker's name plate */
    void set_depth(int z);        /* the depth of every part */

  private:
    void face_add(const MsgCharacterPart *part, int side, NpcId face_id, int expr);
    void plate_create(const MsgCharacterPart *part, int side);
    void hearts_create(const MsgCharacterPart *part, int side);
    void glyphs_build(NpcId name_id, int side, int x, int y);
    void face_release(u8 slot);
    void plate_release();
    void hearts_release();
    void glyphs_free();
    void hearts_show(NpcId face_id);
    s16 name_x() const; /* inline, MsgCharacter.cpp */
    s16 name_y() const;

    Font *font;     /* draws the name */
    Cell *faces[2]; /* the face ring; `slot` is the current one */
    Cell *hearts;
    Cell *plate;
    CellSprite *glyphs; /* the name's `count` glyphs */
    s32 side;
    NpcId face;     /* or NPC_NONE */
    s32 expression; /* a FaceExpression */
    u8 draw_flags;  /* MSG_CHARACTER_* bits */
    u8 depth;       /* the depth every cell and glyph is offset by */
    u8 slot;
    u8 count;
    u8 unused_28[4]; /* no code touches these bytes */
};

IOH_CHECK_SIZE(MsgCharacter, 0x2C);

#endif /* IOH_MSGCHARACTER_HPP */
