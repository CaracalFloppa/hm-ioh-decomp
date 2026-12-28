# Animal minigames

Now and then an animal wants more than a pat, and shows it with a bubble. If you then touch it, milk it or shear it, the
island gives way to a little game: stroke its head, stop the arrow over a milk bottle, or catch a running sheep. The
score makes the animal happier, or its milk and wool better. When an animal asks for a game is on the page about
[animals](animals.md).

`MinigameScene` is the scene for all three, and each game is a `Minigame`.

## The three games

| | Petting | Milking | Shearing |
|---|---|---|---|
| Animal | all | grown cow | grown sheep |
| You need | an empty hand | the Milker and a free slot | the Clipper and a free slot |
| Score | 0 to 10,000 | 0 to 100 | 0 to 100 |
| Time | as long as you like | 34 seconds | 30 seconds |
| You get | up to 10 friendship points, and as much stress goes away | milk with quality and size raised by the score | wool with quality and size raised by the score |

The game also ends when the score is full.

**Petting.** Each stroke within 48 pixels of the head counts as many points as it is pixels long. After 3 seconds
without a stroke the animal's face goes back to the plain one, after 6 it looks bored, and from the seventh second on
you lose 400 points a second. With the End button you can stop at any score.

**Milking.** Three bottles stand in a row, in one of three orders. An arrow runs back and forth above them, and it gets
faster as the score rises. Press the paw button while it is over a bottle:

| Bottle | Points |
|---|---|
| L, the narrowest | 12 |
| M | 8 |
| S, the widest | 4 |
| none | -12 |

A bottle counts once; the arrow has to leave it before it counts again.

**Shearing.** The sheep runs from edge to edge. A touch within 24 pixels of it cuts a piece of wool for 4 points, so 25
pieces are all. After a cut you have to wait half a second. After 10 and after 20 pieces the sheep runs faster.

In milking and shearing the upper screen shows your farmer, who is more and more pleased, and the time as ten musical
notes. The word TIME blinks in the last 10 seconds.

## From the island and back

1. The touch or the tool finds that the animal wants a game (`AnimalActorBase::minigame_event`). The game remembers
   which animal and which game (`AnimalRecord::minigame_prepare`), and a script leaves the field.
2. The game goes through its steps: words come in ("Pet the animal!"), you play, words come in ("Finish"). After petting
   the animal poses once more. A step is a row of a table that says which things move and which are drawn
   (`Minigame::next_step`).
3. The field is built again. The animal sees that there is a result, and a script gives you the milk, the wool or the
   points.

## Edges

- Tapping left and right of the head scores as much as stroking ([bug](../bugs.md#minigames)).
- The notes above the shearing game never show all ten ([bug](../bugs.md#minigames)).
- In milking, a big heart stays when the score falls ([bug](../bugs.md#minigames)).
- Milking's clock already runs while the first words are on the screen; shearing's waits.
- A game stopped at 0 still gives the plain milk or wool.

## For modders

The [boundary audit](../audits/minigames.md) lists each unchecked access.

- `SCRIPT_CMD_EXIT_TO_MINIGAME` needs a game, which only `AnimalRecord::minigame_prepare` sets. Without one it crashes.
- A new animal to pet needs a case in `NadenadeAnimalNode::model_of` and rows in the tables that go by model.
- The time must last longer than the first words, or the game never ends (`Minigame::set_countdown`). It is at least 10.
- The numbers in the tables name things in other tables: bottles 0 to 2, poses 0 to 3, faces 0 to 4, effects 0 to 2.

## The code

Start with `Minigame::next_step`, then the scoring: `HandNode::measure_stroke`, `MilkBottleRow::score_press`,
`SheepNode::touch_update`. All files are in `src/game/minigames/`. "Nadenade" is Japanese for petting.

| File | What |
|---|---|
| `minigame_scene.cpp`, `minigame.cpp` | the scene, the base of the games |
| `nadenade_*.cpp`, `hand_node.cpp`, `end_button_node.cpp` | petting |
| `cow_minigame.cpp`, `milk_bottle_row.cpp`, `paw_button_node.cpp` | milking |
| `sheep_minigame.cpp`, `sheep_node.cpp`, `sheep_wool_node.cpp` | shearing |
| `SubCow.cpp`, `SubSheep.cpp` | the upper screens |
| `words_node.cpp` | the words that cross the screen |
| `Test3DSheepWool.cpp`, `test3d_scene.cpp`, `sheep_wool_model_node.cpp`, `sheep_head_hide.cpp` | a test scene with a sheep that throws wool. Nothing in the game opens it, and three of its files aren't on the cartridge |
