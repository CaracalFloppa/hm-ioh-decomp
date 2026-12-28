/* NPC action patterns: the loader of one pattern's step table from the pattern archive. The pattern
 * walker's constructor makes a local ActionPattern, loads its table into the walker and destroys
 * it; the class has no data. */
#ifndef IOH_ACTIONPATTERN_HPP
#define IOH_ACTIONPATTERN_HPP

#include "common/types.h"

/* What a step does (ActionPatternStep::kind). */
enum ActionStepKind {
    ACTION_STEP_WALK, /* walk to (x, z) */
    ACTION_STEP_WAIT, /* wait param frames */
    ACTION_STEP_PACE, /* set the walk's pace to param */
};

/* One step, read field by field from the archive's packed 0xE-byte records. The walker
 * (NpcActionPatternWalker::apply_step/advance) reads them signed and switches on kind. */
struct ActionPatternStep {
    s32 x; /* ACTION_STEP_WALK: the target, tenths of a world unit */
    s32 z;
    s8 facing; /* the owner's facing; ACTION_STEP_WALK: also the step direction */
    s8 kind;   /* an ActionStepKind */
    s32 param;
};
IOH_CHECK_SIZE(ActionPatternStep, 0x10);
IOH_CHECK_OFFSET(ActionPatternStep, x, 0x00);
IOH_CHECK_OFFSET(ActionPatternStep, z, 0x04);
IOH_CHECK_OFFSET(ActionPatternStep, facing, 0x08);
IOH_CHECK_OFFSET(ActionPatternStep, kind, 0x09);
IOH_CHECK_OFFSET(ActionPatternStep, param, 0x0C);

/* A loaded pattern: the step count (the archive record's first byte) and the steps. */
struct ActionPatternTable {
    s8 count;
    ActionPatternStep *steps; /* heap, "ActionPattern.cpp(55)" */
};
IOH_CHECK_SIZE(ActionPatternTable, 0x08);
IOH_CHECK_OFFSET(ActionPatternTable, steps, 0x04);

class ActionPattern
{
  public:
    ActionPattern();  /* empty */
    ~ActionPattern(); /* empty */
    void load(int index, ActionPatternTable *pattern);
};

#endif
