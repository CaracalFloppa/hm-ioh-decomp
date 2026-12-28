/* console_kind.hpp: which box console a ConsoleBase is (its constructor's kind,
 * ConsoleBase::kind_get): the storage pieces' BoxTool (scene_request.cpp's SCENE_TOOL_BOX ..
 * SCENE_QUALITY_IMPROVER), BoxSuteki, the rucksack and the cook box. */
#ifndef IOH_CONSOLE_KIND_HPP
#define IOH_CONSOLE_KIND_HPP

enum ConsoleKind {
    CONSOLE_KIND_TOOL_BOX,
    CONSOLE_KIND_REFRIGERATOR,
    CONSOLE_KIND_CABINET,
    CONSOLE_KIND_BEAUTY_BOX,
    /* The "Quality Improver" of the game's text, three times; the shop's line for the same piece
     * says "Quality Upgrade" once. */
    CONSOLE_KIND_QUALITY_IMPROVER,
    CONSOLE_KIND_SUTEKI,   /* BoxSuteki: fitting Wonderfuls to a tool (Charlie's counter) */
    CONSOLE_KIND_RUCKSACK, /* Ruck */
    CONSOLE_KIND_COOK,     /* BoxCook */
};

#endif
