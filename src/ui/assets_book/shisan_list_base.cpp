/* shisan_list_base.cpp: ShisanListBase, the base of the assets book lists: the pair of scroll
 * arrows above and below a list.
 *
 * The class is in ui/assets_book/shisan_list_base.hpp.
 */
#include "ui/assets_book/shisan_list_base.hpp"

#include "ui/assets_book/ShisanArrow.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* No arrows yet. */
ShisanListBase::ShisanListBase()
{
    arrows = 0;
}

ShisanListBase::~ShisanListBase()
{
    if (arrows != 0)
        delete[] arrows;
}

/* The two arrows. */
bool ShisanListBase::update()
{
    int i;

    if (arrows != 0) {
        for (i = 0; i < SHISAN_ARROW_COUNT; i++)
            arrows[i].update();
    }
    return true;
}

/* The two arrows (ShisanArrow::array_create). */
void ShisanListBase::create_arrows(int z, u16 touch_key, u8 x, u8 y, u8 step)
{
    arrows = ShisanArrow::array_create(this, z, touch_key, x, y, step);
}

ShisanArrow *ShisanListBase::arrow_get(ShisanArrowDirection index)
{
    return &arrows[index];
}
