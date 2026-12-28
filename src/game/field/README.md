# game/field

The field: FieldScene (Game.cpp), the screens it opens (scene_request.cpp), the 3D map and its object rules, doors, field objects and items, the ground and its crops, forage, the tools' range grid, the summit sky, the field camera

Notes: docs/systems/field.md, docs/systems/maps.md, docs/systems/crops-and-fields.md, docs/systems/forage-and-field-objects.md and docs/systems/cameras.md.

Files ([how to read the list](../../README.md#original-files)):

- [`crop_data.cpp`](crop_data.cpp) \* — The crops: when each grows, withers and can be picked (cropData.bin), what a crop type is, and the sprites of everything that stands on a cell
- [`door_open.cpp`](door_open.cpp) \* — Whether a building's door is open now
- [`field_object.cpp`](field_object.cpp) \* — What every object of the field has
- [`forage_manager.cpp`](forage_manager.cpp) \* — The forage lying on the map the player is on: showing it, picking it up and breaking it
- [`Game.cpp`](Game.cpp) — The field scene: object pools, per-frame update and rendering
- [`ground.cpp`](ground.cpp) — The field's cells and what stands on them
- [`ground_object.cpp`](ground_object.cpp) \* — What stands on a ground cell, on screen
- [`map3d.cpp`](map3d.cpp) — The field map's 3D scene: models, locators, named targets
- [`map3d_object_rules.cpp`](map3d_object_rules.cpp) \* — Which of a map's objects, signs and doors stand and how they look, by the game's state
- [`map_forage_tables.cpp`](map_forage_tables.cpp) \* — The forage on each of the outdoor maps: placed at a new game, then aged and refilled every day, and all new in each season
- [`scene_camera.cpp`](scene_camera.cpp) \* — The camera of the field scene's events
- [`scene_request.cpp`](scene_request.cpp) \* — The field's scene requests
- [`summit_sky.cpp`](summit_sky.cpp) \* — The sky behind the mountaintop
- [`tool_range_grid.cpp`](tool_range_grid.cpp) \* — The tiles that show how far a charged tool reaches, drawn while the player holds the button
- [`triangle_collision.cpp`](triangle_collision.cpp) \* — Crossing points in the horizontal plane: a person's circle against a map's triangle, and a line against another line or a quad's edges

\* our name for it: the original file's is unknown.
