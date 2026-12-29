/* words_node.cpp: the words that cross the screen at a minigame's start and end, WordsNode
 * (game/minigames/words_node.hpp). */
#include "game/minigames/words_node.hpp"

#include "common/sound_labels.hpp"

#include "game/animals/animal_record.hpp"
#include "game/minigames/minigame.hpp"
#include "game/minigames/minigame_scene.hpp"

#include "system/input/input.hpp"
#include "system/sound/sound.hpp"

// --------------------
// CONSTANTS
// --------------------

#define WORDS_HOLD_FRAMES 60
#define WORDS_SCROLL_STEP 8 /* pixels a frame */
#define WORDS_SCREEN_WIDTH 256
#define WORDS_CENTER_X 128
#define WORDS_CENTER_Y 96

// --------------------
// DATA
// --------------------

int words_pool = -1;

// --------------------
// FUNCTIONS
// --------------------

WordsNode::WordsNode(const char *tiles, const char *cells, const char *anims, const char *palette,
                     int width)
    : state(WORDS_NOT_STARTED), x(0), width(width), timer(0), skippable(0)
{
    create_cell(tiles, cells, anims, palette);
}

WordsNode::~WordsNode()
{
    release_cell();
}

/* The first update starts the scroll-in; a touch press ends the words once allowed. */
bool WordsNode::update()
{
    if (state == WORDS_NOT_STARTED) {
        set_state(WORDS_SCROLL_IN);
    }
    if (skippable) {
        if (g_touch_flags & TOUCH_PRESSED) {
            state = WORDS_SCROLL_OUT;
            x = -512; /* past the end: this update ends the words */
        }
    }
    update_state();
    place_cell();
    return true;
}

void WordsNode::render()
{
    submit_cell();
}

void WordsNode::get_pos(int *x, int *y)
{
    cell.get_pos(x, y);
}

WordsNode *WordsNode::create(int pool, const char *tiles, const char *cells, const char *anims,
                             const char *palette, int width)
{
    WordsNode *words;
    words_pool = pool;
    words = new WordsNode(tiles, cells, anims, palette, width);
    words_pool = -1;
    return words;
}

void *WordsNode::operator new(size_t size)
{
    int pool = current_pool();
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[pool];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void WordsNode::create_cell(const char *tiles, const char *cells, const char *anims,
                            const char *palette)
{
    release_cell();
    cell.create(tiles, cells, anims, palette, 512, 384, SCENE_UI_LAYER_TOP);
}

void WordsNode::release_cell()
{
    cell.release();
}

void WordsNode::place_cell()
{
    cell.set_pos(x, WORDS_CENTER_Y);
}

void WordsNode::submit_cell()
{
    cell.submit();
}

void WordsNode::enter_state()
{
    switch (state) {
    case WORDS_SCROLL_IN:
        enter_scroll_in();
        return;
    case WORDS_HOLD:
        enter_hold();
        return;
    case WORDS_SCROLL_OUT:
        enter_scroll_out();
        return;
    }
}

void WordsNode::update_state()
{
    switch (state) {
    case WORDS_SCROLL_IN:
        update_scroll_in();
        return;
    case WORDS_HOLD:
        update_hold();
        return;
    case WORDS_SCROLL_OUT:
        update_scroll_out();
        return;
    }
}

void WordsNode::leave_state()
{
    switch (state) {
    case WORDS_SCROLL_IN:
        leave_scroll_in();
        return;
    case WORDS_HOLD:
        leave_hold();
        return;
    case WORDS_SCROLL_OUT:
        leave_scroll_out();
        return;
    }
}

void WordsNode::set_state(WordsState next)
{
    leave_state();
    state = next;
    enter_state();
}

void WordsNode::enter_scroll_in()
{
    int seq;
    int mode;
    x = width / 2 + WORDS_SCREEN_WIDTH;
    if (Minigame::instance()->finished == 0)
        return;
    mode = active_minigame_get();
    seq = 0;
    switch (mode) {
    case ANIMAL_MINIGAME_PETTING:
        seq = SEQ_MINIGAME_FINISH2;
        break;
    case ANIMAL_MINIGAME_MILKING:
        seq = SEQ_MINIGAME_FINISH;
        break;
    case ANIMAL_MINIGAME_SHEARING:
        seq = SEQ_MINIGAME_FINISH2;
        break;
    }
    if (seq == 0)
        return;
    sound_play(seq, SOUND_VOICE_SE);
}

void WordsNode::update_scroll_in()
{
    if (!scroll_to(WORDS_CENTER_X))
        return;
    set_state(WORDS_HOLD);
}

void WordsNode::leave_scroll_in()
{
}

void WordsNode::enter_hold()
{
    timer = WORDS_HOLD_FRAMES;
    if (Minigame::instance()->finished != 0) {
        skippable = true;
    }
}

void WordsNode::update_hold()
{
    if (--timer == 0)
        set_state(WORDS_SCROLL_OUT);
}

void WordsNode::leave_hold()
{
}

void WordsNode::enter_scroll_out()
{
}

void WordsNode::update_scroll_out()
{
    /* The state stays SCROLL_OUT: if the next step leaves these words' pool updating, it calls
     * next_step again every frame. Every step table switches the words' pool off or ends the
     * minigame. */
    if (!scroll_to(-width / 2))
        return;
    leave_state();
}

void WordsNode::leave_scroll_out()
{
    Minigame::instance()->next_step();
}

/* The base's empty next_step, defined here. */
void Minigame::next_step()
{
}

bool WordsNode::scroll_to(int limit)
{
    bool result = false;
    int next_x = x - WORDS_SCROLL_STEP;
    x = next_x;
    if (next_x <= limit) {
        result = true;
        x = limit;
    }
    return result;
}

int WordsNode::current_pool()
{
    return words_pool;
}
