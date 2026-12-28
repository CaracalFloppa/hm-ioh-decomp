/* LanguageLabel.cpp: the five language labels of the title's language-select page. Each label is a
 * LanguageLabel (ui/title/LanguageLabel.hpp), a MenuWidget.
 */
#include "ui/title/LanguageLabel.hpp"

#include "common/heap.h"
#include "common/language.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/menu_widget.hpp"
#include "ui/title/language_back.hpp"
#include "ui/title/LanguageMain.hpp"

// --------------------
// FUNCTIONS
// --------------------

LanguageLabel::LanguageLabel()
{
    pressed = 0;
}

LanguageLabel::~LanguageLabel()
{
}

/* Pressed, with its sound. */
void LanguageLabel::press()
{
    if (!press_gate()) {
        return;
    }
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    pressed = true;
}

/* Moved outside. */
void LanguageLabel::outside()
{
    pressed = false;
}

/* Released inside: open this language's window. */
void LanguageLabel::not_touching()
{
    if (!pressed) {
        return;
    }
    pressed = false;
    back->owner_get()->select(language);
}

/* Run the touch handling when `input_enabled` is set, then queue the cell (the pressed frame while
 * the stylus holds it). */
bool LanguageLabel::submit(int input_enabled)
{
    if (input_enabled) {
        MenuWidget::update();
    }
    WidgetList *list = WidgetList::instance();

    list->add(!pressed ? cells[0] : cells[1]);
    return true;
}

/* The five labels. */
LanguageLabel *LanguageLabel::array_create(LanguageBack *back)
{
    u8 i;
    LanguageLabel *labels = new ("LanguageLabel.cpp(124)") LanguageLabel[LANGUAGE_COUNT];
    for (i = 0; i < LANGUAGE_COUNT; i++) {
        labels[i].init(back, i);
    }
    return labels;
}

/* The labels' touch rectangles' corners. */
static const struct {
    int x;
    int y;
} s_positions[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ {84, 22},
    /* LANGUAGE_FRENCH */ {86, 66},
    /* LANGUAGE_GERMAN */ {77, 98},
    /* LANGUAGE_ITALIAN */ {87, 129},
    /* LANGUAGE_SPANISH */ {80, 161},
};

/* Bind label `language` to the background: its two cells and its touch rectangle. */
void LanguageLabel::init(LanguageBack *back, int language)
{
    u8 i;

    this->back = back;
    this->language = language;
    for (i = 0; i < ARRAY_COUNT(cells); i++) {
        cells[i] = this->back->label_cell_get(this->language, i);
        cells[i]->alpha = LANGUAGE_LABEL_ALPHA;
    }
    rect_set(s_positions[language].x, s_positions[language].y, 90, 26);
}
