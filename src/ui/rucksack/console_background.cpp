/* console_background.cpp: the background a console owns: a MenuWidget over the screen showing the
 * console's background, where a press drops the held item cell.
 *
 * The class is in ui/rucksack/console_background.hpp.
 */
#include "ui/rucksack/console_background.hpp"

#include "common/sound_labels.hpp"

#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleBase.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the background of the console's kind; the cook console has its
 * own picture and registers no touch row here. */
ConsoleBackground::ConsoleBackground(ConsoleBase *console)
{
    this->console = console;
    switch (console->kind_get()) {
    case CONSOLE_KIND_TOOL_BOX:
    case CONSOLE_KIND_REFRIGERATOR:
    case CONSOLE_KIND_CABINET:
    case CONSOLE_KIND_BEAUTY_BOX:
    case CONSOLE_KIND_QUALITY_IMPROVER:
    case CONSOLE_KIND_SUTEKI:
    case CONSOLE_KIND_RUCKSACK:
        sprite = console_bg_sprite_create(0, 128, 96, 256, 192);
        touch_register();
        break;
    case CONSOLE_KIND_COOK:
        sprite = sprite_create_screen_sized("rom/pics/console/bin/bg10.NCBR",
                                            "rom/pics/console/bin/bg10.NCLR", 128, 96, 256, 192,
                                            CELL_SPRITE_SCROLL);
        sprite->set_depth(0);
        sprite->scroll_s_step = -1;
        sprite->scroll_t_step = -1;
        break;
    }
}

ConsoleBackground::~ConsoleBackground()
{
    CellSprite::destroy(sprite);
}

/* Draw the background. */
void ConsoleBackground::render()
{
    BillboardDrawList::instance()->submit(sprite);
}

/* On a press, drop the held cell (in BOX_SUTEKI_FITTING without detail_clear(), so the detail panel
 * keeps the tool); SEQ_CANCEL when dropped. */
void ConsoleBackground::press()
{
    bool notify;

    if (!press_gate()) {
        return;
    }
    notify = true;
    if (console->kind_get() == CONSOLE_KIND_SUTEKI) {
        if (static_cast<BoxSuteki *>(console)->state_get() == BOX_SUTEKI_FITTING) {
            notify = false;
        }
    }
    if (!console->drop_held(1, notify)) {
        return;
    }
    sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
}

/* Add the background's touch row, the whole screen but its last column and line, to
 * its console's touch manager. */
void ConsoleBackground::touch_register()
{
    console->touch_get()->row_add(this, 0, 0, 255, 191, CONSOLE_TOUCH_KEY_BACKGROUND);
}
