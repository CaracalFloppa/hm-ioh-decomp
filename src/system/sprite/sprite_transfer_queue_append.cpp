/* The queue of the character copies to VRAM that the sprite engine asks for. Nothing reads the
 * queue, so a queued copy never runs; a full queue drops the copy. */
#include "common/types.h"

// --------------------
// TYPES
// --------------------

/* One copy, as sprite_char_transfer_queue asks for it. */
struct SpriteTransfer {
    void *source;
    void *destination;
    int size;
    int mode;
};

// --------------------
// CONSTANTS
// --------------------

enum { SPRITE_TRANSFER_CAPACITY = 40 };

struct SpriteTransferQueue {
    SpriteTransfer commands[SPRITE_TRANSFER_CAPACITY];
    int count;
};

IOH_CHECK_SIZE(SpriteTransfer, 0x10);
IOH_CHECK_OFFSET(SpriteTransferQueue, count, 0x280);
IOH_CHECK_SIZE(SpriteTransferQueue, 0x284);

// --------------------
// DATA
// --------------------

static SpriteTransferQueue sprite_transfer_queue;

// --------------------
// FUNCTIONS
// --------------------

void sprite_transfer_queue_append(void *source, void *destination, int size, int mode)
{
    int index = sprite_transfer_queue.count;
    SpriteTransfer *command;

    if (index >= SPRITE_TRANSFER_CAPACITY)
        return;

    command = &sprite_transfer_queue.commands[index];
    command->source = source;
    command->destination = destination;
    command->size = size;
    command->mode = mode;
    sprite_transfer_queue.count++;
}

/* 2 words after sprite_transfer_queue; no code reads or writes them, purpose unknown. */
static u32 s_unk_0216a3b0[2];
