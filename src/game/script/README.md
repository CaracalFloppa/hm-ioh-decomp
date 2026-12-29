# game/script

The script VM, FieldScene's script commands and the script property manager

Notes: docs/systems/script-vm.md.

Files ([how to read the list](../../README.md#original-files)):

- [`DSFarmScriptPlayer.cpp`](DSFarmScriptPlayer.cpp) — The event script player: runs event scripts frame by frame
- [`field_scene_commands.cpp`](field_scene_commands.cpp) \* — FieldScene's script dispatch and its script commands: FieldScene::dispatch, the screen fades, the NPC actor commands and the other command groups
- [`min_u32.cpp`](min_u32.cpp) \* — The smaller of two unsigned values
- [`Properties.cpp`](Properties.cpp) — The script's props: up to four 2D cells it places and moves
- [`script_item_list.cpp`](script_item_list.cpp) \* — The script's object list (game/script/script_item_list.hpp)
- [`script_vm.cpp`](script_vm.cpp) \* — The script VM ScriptVm, DSFarmScriptPlayer's base (game/script/script_vm.hpp): its constructor and destructors, the script loader parse, step, the operand readers and the interpreter execute, with the operand stack's inline members (FixedStack) and the JUMP-table search (a lower_bound)

\* our name for it: the original file's is unknown.
