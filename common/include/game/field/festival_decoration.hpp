/* The festival decorations. Map3d::lot_load takes the festival's prefix off its locators' names
 * ("hen_..." -> "..."), so that the festival's models stand there.
 * GameState::festival_decoration_get picks the decoration for a festival's events
 * (SCRIPT_CMD_MAP_SET_FESTIVAL_DECORATION). Named by the developers' prefixes (map3d.cpp's
 * decoration_prefixes). */
#ifndef IOH_FESTIVAL_DECORATION_HPP
#define IOH_FESTIVAL_DECORATION_HPP

enum FestivalDecoration {
    FESTIVAL_DECORATION_NONE = -1,
    FESTIVAL_DECORATION_HEN, /* "hen_": the Chicken Festival */
    FESTIVAL_DECORATION_RAM, /* "ram_": the Sheep Festival */
    FESTIVAL_DECORATION_HOR, /* "hor_": the Horse Festival */
    FESTIVAL_DECORATION_COW, /* "cow_": the Cow Festival */
    FESTIVAL_DECORATION_DOG, /* "dog_": the Dog Festival */
    FESTIVAL_DECORATION_MOC, /* "moc_": the Rice Cake Festival */
    FESTIVAL_DECORATION_GOD, /* "god_": the Harvest Goddess Festival */
    FESTIVAL_DECORATION_FIR, /* "fir_": the Fireworks Festival */
    FESTIVAL_DECORATION_SNO, /* "sno_": the Snow Festival */
    FESTIVAL_DECORATION_COK, /* "cok_": the Cooking Festival */
    FESTIVAL_DECORATION_ORE, /* "ore_": the Mining Festival */
    FESTIVAL_DECORATION_HAR, /* "har_": the Harvest Festival */
    FESTIVAL_DECORATION_RIC, /* "ric_": the Rice Festival */
    FESTIVAL_DECORATION_FIS, /* "fis_": the Fishing Contest */
    FESTIVAL_DECORATION_SOB, /* "sob_": the New Year's Eve Festival */
    FESTIVAL_DECORATION_SPR, /* "spr_": the Spring Crop Festival, the Spring Thanksgiving gifts */
    FESTIVAL_DECORATION_SUM, /* "sum_": the Summer Crop Festival */
    FESTIVAL_DECORATION_AUT, /* "aut_": the Fall Crop Festival */
    FESTIVAL_DECORATION_WIN, /* "win_": the Winter Thanksgiving gifts */
    FESTIVAL_DECORATION_COUNT
};

#endif
