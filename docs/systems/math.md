# Random numbers and the triangle test

Every bit of luck in the game, from the weather to the catch of the day, comes from one random number generator. The
other thing here is a small test that finds out whether the stylus touches something in the 3D world.

## Random numbers

The generator is one 32-bit number, stepped with the C library's old formula: `state * 0x41C64E6D + 0x3039`
(`RAND_MULTIPLIER`, `RAND_INCREMENT`). It is set once, when the game starts, to **hour * minute * second** of the DS's
clock. After that everything draws from the same row of numbers, in the order in which it happens to ask.

| Function | Gives |
|---|---|
| `rand_u16()` | the top 16 bits after one step |
| `rand_u32()` | two steps, the first in the top half |
| `rand_up_to(max)` | 0 to `max`, **`max` included** |
| `rand_range(min, max)` | `min` to `max`, both included, in either order |
| `rand_percent(percent)` | true `percent` times in 100 |

To pick one of `n` things, the code asks for `rand_up_to(n - 1)`. The scripts use the same functions
(`SCRIPT_CMD_RANDOM`, `SCRIPT_CMD_RANDOM_RANGE`, `SCRIPT_CMD_SHUFFLE_VARS_3` and `SCRIPT_CMD_SHUFFLE_VARS_4`).

## The triangle test

`point_in_triangle_test` says whether a point of the screen lies in a triangle: 1 inside, -1 on an edge or a corner, 0
outside. It asks on which side of each edge the point is; when all three answers agree, it is inside, whichever way the
corners run.

`Map3d::target_under_screen_point` uses it when the player touches the field ([field](field.md)): the triangles of each
thing that can be touched are projected to the screen, and the first that holds the touch decides. If its target is too
far from the player, nothing is taken, whatever lies behind it.

## Edges

- The seed is 0 whenever the hour, the minute or the second is 0, about 7% of all starts.
- `rand_up_to` and `rand_range` always take two steps, even when there is only one possible answer.
- A triangle seen edge-on is a line, and a touch counts anywhere on that line, past the triangle's ends too. One so
  small that its corners fall on one pixel counts for a touch anywhere on the screen, as long as it is near the player.

## For modders

The [boundary audit](../audits/math.md) lists each unchecked access.

- Test a count before you draw from it. `rand_up_to(count - 1)` with a count of 0 divides by zero, and so does
  `rand_range(0, count - 1)`. The DS answers 0, so you get the first thing of an empty list.

## The code

Start with `random.cpp`, which is short.

| File | What |
|---|---|
| `src/system/math/random.cpp` | the generator |
| `src/system/math/triangle_test.cpp` | `triangle_orientation_test`, `point_in_triangle_test` |
| `src/main/FarmMain.cpp` | the seed |

Fixed-point numbers, vectors and matrices are the SDK's (`FX_*`, `VEC_*`, `MTX_*`).
