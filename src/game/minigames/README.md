# game/minigames

World scene 2, overlay 3: the milking, shearing and petting minigames (nodes, minigames, their upper screens SubCow / SubSheep) and overlay 7's sheep-wool test scene

Notes: docs/systems/minigames.md and docs/systems/animals.md.

Files ([how to read the list](../../README.md#original-files)):

- [`cell_sprite_handles.cpp`](cell_sprite_handles.cpp) \* — The minigames' cell and sprite handles, the owners of one animated cell and of one screen sprite
- [`cow_minigame.cpp`](cow_minigame.cpp) \* — The milking scene of world scene 2, CowMinigame (game/minigames/cow_minigame.hpp), and the GOOD / BAD icon placers
- [`cow_music_node.cpp`](cow_music_node.cpp) \* — The dancing cow of the milking minigame, its model and animations
- [`effect_node.cpp`](effect_node.cpp) \* — The base of the minigames' effects
- [`end_button_node.cpp`](end_button_node.cpp) \* — The petting minigame's end button
- [`full_screen_sprite.cpp`](full_screen_sprite.cpp) \* — A sprite covering the screen
- [`hand_node.cpp`](hand_node.cpp) \* — The hand of the petting minigame
- [`icon_node.cpp`](icon_node.cpp) \* — The milking minigame's GOOD and BAD icons
- [`kemuri_node.cpp`](kemuri_node.cpp) \* — The sheep's puff of smoke (KEMURI), a model effect that plays once
- [`looping_effect_node.cpp`](looping_effect_node.cpp) \* — The petting minigame's effects, the musical notes, the heart and the sparkle
- [`milk_bottle_row.cpp`](milk_bottle_row.cpp) \* — The milking minigame's row of milk bottles
- [`milking_machine_node.cpp`](milking_machine_node.cpp) \* — The milking machine of the milking minigame
- [`minigame.cpp`](minigame.cpp) \* — Minigame, the base of the three animal minigames
- [`minigame_camera.cpp`](minigame_camera.cpp) \* — The minigames' camera
- [`minigame_scene.cpp`](minigame_scene.cpp) \* — The world scene of the animals' minigames, MinigameScene (game/minigames/minigame_scene.hpp), and its helpers
- [`model_anm_wrapper.cpp`](model_anm_wrapper.cpp) \* — The minigames' model animation wrapper, the animations bound to one model
- [`model_effect_node.cpp`](model_effect_node.cpp) \* — The model effect, an EffectNode drawing one animated model
- [`model_node.cpp`](model_node.cpp) \* — The minigames' model node, one G3 model with four animation slots
- [`model_node_index.cpp`](model_node_index.cpp) \* — A render callback's node lookup, the index of the node `name` in the node dictionary of the model being drawn (NNS_G3dGetNodeIdxByName on the render state's model)
- [`nadenade_animal_node.cpp`](nadenade_animal_node.cpp) \* — The petted animal of the petting minigame, its model and animations
- [`nadenade_closing_node.cpp`](nadenade_closing_node.cpp) \* — The closing pose's timer, which ends the petting minigame
- [`nadenade_minigame.cpp`](nadenade_minigame.cpp) \* — The petting scene of world scene 2, NadenadeMinigame (game/minigames/nadenade_minigame.hpp), and the effect placer the petted animal calls
- [`paw_button_node.cpp`](paw_button_node.cpp) \* — The milking minigame's button, a cow's paw
- [`sheep_head_hide.cpp`](sheep_head_hide.cpp) \* — A render callback of the 3D test scene that hides the end of the sheep's head
- [`sheep_minigame.cpp`](sheep_minigame.cpp) \* — SheepMinigame, the shearing minigame, and the two functions the sheep shows its effects with
- [`sheep_node.cpp`](sheep_node.cpp) \* — The sheep of the shearing minigame
- [`sheep_wool_model_node.cpp`](sheep_wool_model_node.cpp) \* — The sheep model of the 3D test scene
- [`sheep_wool_node.cpp`](sheep_wool_node.cpp) \* — The tufts of wool flying off the sheep
- [`sprite_effect_node.cpp`](sprite_effect_node.cpp) \* — The minigames' sprite effect
- [`SubCow.cpp`](SubCow.cpp) — Upper screen: the milking minigame (ov003)
- [`SubSheep.cpp`](SubSheep.cpp) — Upper screen: the shearing minigame (ov003)
- [`test3d_scene.cpp`](test3d_scene.cpp) \* — Test3DScene, the 3D test scene: the display and a perspective camera, a sheep model (SheepWoolModelNode) and the Test3DSheepWool nodes dropped on each tap (TOUCH_PRESSED)
- [`Test3DSheepWool.cpp`](Test3DSheepWool.cpp) — A developer test scene for sheep wool (ov007), left in the game
- [`touch_button_node.cpp`](touch_button_node.cpp) \* — The touch-screen button of the animal minigames
- [`words_node.cpp`](words_node.cpp) \* — The words that cross the screen at a minigame's start and end, WordsNode (game/minigames/words_node.hpp)
- [`words_paw_node.cpp`](words_paw_node.cpp) \* — The cow's paw beside the milking minigame's words, which presses in time

\* our name for it: the original file's is unknown.
