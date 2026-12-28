/* global_objects.hpp: the header of global_objects.cpp, the game's global objects: the application
 * object and the singletons (each class's instance() reaches its object). */
#ifndef IOH_GLOBAL_OBJECTS_HPP
#define IOH_GLOBAL_OBJECTS_HPP

#include "game/animals/animal_manager.hpp"
#include "game/field/forage_manager.hpp"
#include "game/fishing/FishDataBase.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/ItemDataBase.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/wifi/friend_roster.hpp"

#include "main/FarmMain.hpp"

#include "system/render/effect_manager.hpp"
#include "system/render/model.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cellVramTrans.hpp"
#include "system/sprite/fade_overlay.hpp"
#include "system/text/MessageManager.hpp"

extern GameApp g_game_app; /* NitroMain runs its frame loop */
extern BillboardDrawList g_billboard_draw_list;
extern WidgetList g_widget_list;
extern ModelList g_model_list;
extern CellVramTrans g_cell_vram_trans;
extern InhabitantManager g_inhabitant_manager;
extern AnimalManager g_animal_manager;
extern GameState g_game_state;
extern EffectManager g_effect_manager;
extern MessageManager g_message_manager;
extern ItemDataBase g_item_database;
extern FishDataBase g_fish_database;
extern ForageManager g_forage_manager;
extern FriendRoster g_friend_roster;
extern FadeOverlay g_fade_overlay;
extern RecordsObject g_records_object;

extern "C" {
void NitroMain(void);
}

#endif
