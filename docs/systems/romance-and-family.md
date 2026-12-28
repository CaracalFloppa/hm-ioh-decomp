# Romance, marriage and the family

You can win the heart of one of six people, marry, and have a child who learns to walk. If you leave them alone, four
couples find each other without you. The scenes are [scripts](script-vm.md); the code counts the friendship and the nights.

## Who can marry

| You are | You can marry |
|---|---|
| a boy | Chelsea, Julia, Natalie, Lanna, Sabrina, the Witch Princess |
| a girl | Mark, Vaughn, Elliot, Denny, Shea, Pierre |

`STAT_PLAYER_IS_GIRL` says which you are. The boy is Mark and the girl is Chelsea, and the one you didn't choose can
come to the island.

## Points and hearts

Every resident has 0 to 65,535 friendship points with you ([inhabitants](npcs.md)). The heart beside a face in the text
box takes its color from them:

| Points | below 10,000 | 10,000 | 20,000 | 30,000 | 40,000 | 50,000 | 60,000 |
|---|---|---|---|---|---|---|---|
| Heart | black | purple | blue | green | yellow | orange | red |

Lists show a row of up to ten hearts instead, one for each tenth (`heart_count`). The first comes with the first point.

Shea and the Witch Princess have no heart in the text box before you marry them, and when you are married only your
spouse has one (`InhabitantManager::is_marriage_candidate`).

## From the first heart to the wedding

| Step | Happens |
|---|---|
| heart events | three or four scenes: one at 10,000 friendship points, one at 20,000, one at 40,000, and for some one more at 50,000. They start when you enter or leave a place at the right time, but not on horseback, and no longer once that person is engaged to the other half of their [couple](#the-other-couples). Your answers give or take friendship |
| the Blue Feather | Chen has it when one of the six has 50,000 friendship points, you are single and don't have one yet |
| the proposal | hold the Blue Feather out to them. They say yes with 60,000 friendship points, if everything below holds, and their friendship goes to 65,535 |
| the wedding | 7 nights later; it waits while there is a festival or a birthday of yours or theirs |

They refuse until all of this holds, too:

- You have seen their yellow event #1, #2 or #3, or the orange one. That is three events, or four by way of yellow #4,
  because the orange one comes after it.
- They aren't married to one of the others.
- You have the big bed from Chen and have met all six Harvest Sprites.
- Every resident has come at some time. Mark, Chelsea and the four from Mineral Town don't count.
- Nathan and Alisa live on the island now, too. Shea and the Witch Princess don't ask for that.

There are eight scenes for each person, but your answers choose among them, so in one game you see only a part:

| Heart | Comes after |
|---|---|
| purple | - |
| blue #1, blue #2 | purple, answered kindly; purple, answered unkindly |
| yellow #1, yellow #2 | blue #1, answered kindly; blue #1, answered unkindly |
| yellow #3, yellow #4 | blue #2, answered kindly; blue #2, answered unkindly |
| orange | yellow #4 |

Which scenes you have seen, and whether you answered kindly, is kept in 16 stats for each of the twelve
(`HeartEventFlag`). `STAT_FIANCE` and `STAT_SPOUSE` hold who it is. The wedding also decides whether your child will be
a boy or a girl.

## Married life

- On the evening of your birthday, your spouse's, your child's and your anniversary there is a dinner at home. You have
  to be back between 18:00 and 21:59.
- If you neither talk to your spouse nor give a present for 5 days, each night from then on has a 30% chance to take
  1,000 friendship points.
- Throwing something on the floor at home costs the spouse and the child 500 friendship points each.
- Gannon offers to enlarge your house a last time.

## The child

| When | What |
|---|---|
| 30 nights after the wedding, with the Kid's Bed in the house and 65,000 friendship points with your spouse | the news |
| 60 nights later | the birth; you choose the name |
| 240 nights after the birth | the child crawls |
| 480 nights after the birth | the child walks |

The news and the birth wait for a day without a festival, birthday, anniversary, typhoon or blizzard, and not after a
collapse past midnight. In the code the child is `NPC_CHILD_A`, a boy, or `NPC_CHILD_B`, a girl; `NPC_CHILD` means the
one you have.

## The other couples

| Couple | |
|---|---|
| Vaughn and Sabrina | Elliot and Julia |
| Denny and Lanna | Pierre and Natalie |

Each has four scenes of its own: the first when both have been on the island more than 14 days, the second to fourth
after 120, 240 and 360 nights. A scene comes only while the one you could marry has little friendship with you (below 10,000,
30,000, 40,000 and 60,000; for Sabrina and Vaughn's last one 50,000), or when you are engaged or married to somebody
else. Seven nights after the fourth they marry, or on the first morning after that without rain, a storm,
a festival, a birthday or your wedding anniversary. Later they have a child, leave the island and come back.
On a morning with a scene of theirs and one of yours, theirs comes and yours waits ([bug](../bugs.md#bugs-in-the-scripts)).

## Edges

- The nights before the other couples' scenes count from the day the one you could marry comes to the island. For Pierre
  and Natalie they count from the day the one you couldn't marry comes ([bug](../bugs.md#game-state)).
- While somebody is engaged, to you or to another, their friendship doesn't change.
- Chelsea has a scene of her own when you collapse: with 40,000 friendship points, after a certain answer in an earlier scene
  (`EVENT_DISILLUSIONMENT`).
- The Witch Princess and Shea aren't married in the church.
- A wife or husband you neglect can be engaged to the rival in the couple's fourth scene, and marry again with you as a guest
  ([bug](../bugs.md#bugs-in-the-scripts)). This can happen with Lanna, Natalie, Sabrina, Elliot and Pierre.
- Married, you can still give a second Blue Feather to somebody else and marry again
  ([bug](../bugs.md#bugs-in-the-scripts)).

## For modders

The [boundary audit](../audits/romance-and-family.md) lists each unchecked access.

- `heart_count` takes a highest value of at least 10.

## The code

Start with `HeartEventFlag` and `RivalCoupleFlag` in `common/include/common/game_stat_ids.hpp`, then
`GameState::marriage_state`.

| File | What |
|---|---|
| `src/game/game_state/game_state.cpp` | points, who is engaged and married, the child |
| `src/game/game_state/game_stats_daily_refresh.cpp` | the nights that are counted |
| `src/game/game_state/game_stat_limits.cpp` | where each count stops |
| `src/game/script/field_scene_commands.cpp` | the commands for the wedding, the birth and the friendship |
| `src/game/npcs/InhabitantManager.cpp` | the spouse's friendship at night |
| `src/game/items/item_helpers.cpp` | the row of hearts |
