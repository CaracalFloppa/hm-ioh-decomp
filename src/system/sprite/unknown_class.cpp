/* A class of unknown purpose and its one global object (no tag, string or caller names it). */
#include "system/sprite/unknown_class.hpp"

// --------------------
// DATA
// --------------------

UnkClass_02057578 unk_0216934C;

// --------------------
// FUNCTIONS
// --------------------

UnkClass_02057578::UnkClass_02057578()
{
    clear();
}

UnkClass_02057578::~UnkClass_02057578()
{
}

void UnkClass_02057578::clear()
{
    unk_04 = 0;
    unk_08 = 0;
    unk_0C = 0;
    unk_10 = 0;
}

/* 8 words after the class's global object; no code reads or writes them, purpose unknown. */
static u32 s_unk_02169360[8];
