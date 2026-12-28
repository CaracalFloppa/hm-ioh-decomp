# Untested: The field tools

What the tests of [The field tools](../systems/field-tools.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/field/forage_manager.cpp`

150 of 150 sampled mutants are noticed or explained (of 384 reached; 40 of its 424 mutants are in code no session runs).

- Not entered: `ForageManager`'s and `Singleton<ForageManager>`'s destructors.

## `src/game/player/player_base.cpp`

150 of 150 sampled mutants are noticed or explained (of 7,906 reached; 228 of its 8,134 mutants are in code no session
runs). Another 40, not in the sample, were tried as well: 36 were noticed and one is explained. The other three can't be
noticed by playing:

- `Player::move_update()`, a shift in the test for the riding animations; both
  amounts give the same answer for every animation.
- `Player::ground_step_resolve(VecFx32*, VecFx32*, VecFx32*, signed char*)`
  with the condition inverted; the register it sets already holds that value or is loaded again.
- `Player::ground_step_resolve`: the same function with the first mushroom log's
  number one higher (10000 -> 10001); the log is then taken for an empty square, and the hop treats both alike.
- Not entered: `Player`'s destructors.

One more, from the 600 changes that the [README](README.md#what-isnt-listed) tells about, can be noticed. **In the
game:** with a condition reversed in `Player::ground_push_out`, against an obstacle whose left neighbor is blocked too,
the player is pushed out wrongly.

| Function | What can change unnoticed |
|---|---|
| `Player::ground_push_out` | a condition reversed |

## `src/game/player/PlayerUser.cpp`

| Function | What can change unnoticed |
|---|---|
| `PlayerUser::animal_touch_poll` | a condition reversed |

No session enters the destructor of `PlayerUser`.
