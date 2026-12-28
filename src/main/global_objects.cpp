/* global_objects.cpp: NitroMain and the game's global objects. NitroMain is the program's entry
 * (crt0.c's _start jumps to it). */
#include "main/global_objects.hpp"

// --------------------
// DATA
// --------------------

/* In the order the static initializer constructs them. */
GameApp g_game_app;
BillboardDrawList g_billboard_draw_list;
WidgetList g_widget_list;
ModelList g_model_list;
CellVramTrans g_cell_vram_trans;
InhabitantManager g_inhabitant_manager;
AnimalManager g_animal_manager;
GameState g_game_state;
EffectManager g_effect_manager;
MessageManager g_message_manager;
ItemDataBase g_item_database;
FishDataBase g_fish_database;
ForageManager g_forage_manager;
FriendRoster g_friend_roster;
FadeOverlay g_fade_overlay;
RecordsObject g_records_object;

/* The program's entry: run the application's frame loop forever. */
extern "C" void NitroMain(void)
{
    while (1)
        g_game_app.run();
}
