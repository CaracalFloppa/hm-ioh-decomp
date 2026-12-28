# The systems

One page for each part of the game. Each begins with what the player sees, then gives the rules and numbers, then what
surprises (Edges), what a mod must keep (For modders), and where the code is.

How the parts fit together is in [architecture.md](../architecture.md). A word in Japanese in a file name is explained
in [the glossary](../../src/GLOSSARY.md).

## Where to start

| Page | About |
|---|---|
| [What opens what](what-opens-what.md) | what each person, place, animal, heart event and ware waits for |

## The ranch

| Page | About |
|---|---|
| [Crops and fields](crops-and-fields.md) | what a crop needs, quality, fruit trees, mushrooms, grass, grain |
| [The field tools](field-tools.md) | reach, power and cost of the five tools, and what they yield |
| [Forage, debris and materials](forage-and-field-objects.md) | what grows or falls overnight, where and how often |
| [Animals](animals.md) | friendship, stress, products, illness, breeding |
| [Animal minigames](minigames.md) | petting, milking, shearing |
| [Items, the rucksack and the boxes](items-and-rucksack.md) | stacks, quality, freshness, what things are worth |
| [Cooking](cooking.md) | recipes, ingredients, what a dish gives |
| [Shops, shipping and money](shops.md) | the shipping bin, the shops' lists, prices |

## The island

| Page | About |
|---|---|
| [Calendar, clock and weather](calendar-weather.md) | the year, the hours, how the weather is decided |
| [Festivals and open doors](festivals.md) | which day is a festival, and which door is open when |
| [Island development](development.md) | Gannon's orders, how the town grows, who comes |
| [Inhabitants and schedules](npcs.md) | residents and visitors, their day, gifts, friendship |
| [Romance, marriage and the family](romance-and-family.md) | hearts, rivals, the wedding, the child |
| [The mine](mines.md) | the floors, the way down, ore and gems |
| [Fishing](fishing.md) | the bite, the catch, the fish of each place |

## The player

| Page | About |
|---|---|
| [Player condition](player-condition.md) | stamina, fullness, sleep, collapsing |
| [Milestones](milestones.md) | what the game counts, and the scenes that come of it |
| [Tutorials](tutorials.md) | Taro's lessons, Noe's help pictures |
| [The assets book](assets-book.md) | its pages, and where their numbers come from |
| [Menus, screens and widgets](menus.md) | the parts that all menus share, the upper screen's map and clock, the tool slots |
| [Name and birthday entry](name-entry.md) | the keyboard and the birthday picker |
| [Title, opening and credits](title-and-opening.md) | the title's pages, the opening, the staff roll |
| [Wi-Fi](wifi.md) | friend codes, voice chat, rankings |

## Behind the scenes

| Page | About |
|---|---|
| [The main loop and the scenes](main-loop-and-scenes.md) | what happens in a frame, how the game changes scenes |
| [The field](field.md) | the scene the player walks around in |
| [The map](maps.md) | map files, doors, walls, what can be touched |
| [Scripts and events](script-vm.md) | what starts a scene, and the machine that runs it |
| [Script commands](script-commands.md) | every command and its arguments |
| [Game state and saves](game-state-and-saves.md) | what is saved, and how |
| [Cameras](cameras.md) | the field's camera and what scripts do with it |
| [Effects](effects.md) | short animations in the world |
| [Sound](sound.md) | music, effects, and what chooses the music |

## The engine

| Page | About |
|---|---|
| [Displays and rendering](rendering.md) | the two screens, a frame's drawing, fades |
| [3D models](models-3d.md) | the island, the buildings, the minigames' animals |
| [Sprites and cells](sprites-and-cells.md) | everything flat |
| [Text and fonts](text-and-fonts.md) | messages, control codes, the font |
| [Input](input.md) | buttons and the touch screen |
| [Files and archives](files-and-archives.md) | how files are opened and kept |
| [The save chip](save-device.md) | reading and writing the cartridge's memory |
| [Objects, pools and lists](object-pools.md) | where objects live, and in which order they run |
| [The heap](heap.md) | the memory everything else is in |
| [Random numbers and the triangle test](math.md) | luck, and touching something in 3D |
| [Debug support](debug.md) | the developers' aids, switched off |
| [Linked libraries](libraries.md) | what a mod must keep when it calls them |
