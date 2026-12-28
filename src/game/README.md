# game

Gameplay, one folder per system

Folders:

- [`animals/`](animals/) The animal records and actors (AnimalActorBase, AnimalActor, dogs, critters, eggs), their behaviors, pools and the field actors' base
- [`calendar/`](calendar/) Clock, date, weather, festivals and birthdays, and the calendar screen with its panel
- [`cooking/`](cooking/) Cooking: the recipe logic (CookUtil) and the cooking screen (Cook*, BoxCook*, BoxItemCook*, SubRecipe)
- [`development/`](development/) Island development: buildings, the build schedule, forage, the panel of the upgrades
- [`field/`](field/) The field: FieldScene (Game.cpp), the screens it opens (scene_request.cpp), the 3D map and its object rules, doors, field objects and items, the ground and its crops, forage, the tools' range grid, the summit sky, the field camera
- [`fishing/`](fishing/) Fishing: the fish data and the bite / catch rolls
- [`game_state/`](game_state/) GameState: its records, item storage, stat banks and limits, the records object
- [`items/`](items/) The item database, item records and their containers, the Item object on the field
- [`milestones/`](milestones/) The milestone checks (pedometer, shipping, offerings, thrown items, collapses, Witch Princess gifts, collections, fish book)
- [`mines/`](mines/) The mines: floor tables, drops, ladders
- [`minigames/`](minigames/) World scene 2, overlay 3: the milking, shearing and petting minigames (nodes, minigames, their upper screens SubCow / SubSheep) and overlay 7's sheep-wool test scene
- [`npcs/`](npcs/) Inhabitants: schedules, appear data, the inhabitant actors and walks, gift reactions
- [`player/`](player/) The player: Player / PlayerUser, motion, collapse, the field-tool action
- [`script/`](script/) The script VM, FieldScene's script commands and the script property manager
- [`shops/`](shops/) The shops: ShopMain, ShopMainMenu, the upper screen, buttons and rows
- [`wifi/`](wifi/) The game's Wi-Fi modes (ov005 / ov006) and the ranking list RankingDisp
