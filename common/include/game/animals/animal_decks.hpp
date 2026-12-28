/* animal_decks.hpp: the decks the animals on a map are dealt from (animal_record.cpp). A deck holds
 * up to N values, is rebuilt for the map (cleared, filled, shuffled) and dealt out one value at a
 * time through its cursor: the spawn positions and the birthing pens' positions, and four decks of
 * food ids (AnimalRecord::food_assign). The six decks are animal_record.cpp's globals; the members
 * are defined there. */
#ifndef IOH_ANIMAL_DECKS_HPP
#define IOH_ANIMAL_DECKS_HPP

#include "common/fixed_list.hpp"
#include "common/game_stat_ids.hpp"
#include "common/types.h"

#include "game/game_state/game_state.hpp"

class RegionBox;

/* One position (fx32 x and z), the element of the position decks. */
class AnimalPosition
{
  public:
    AnimalPosition()
    {
        x = 0;
        z = 0;
    }
    AnimalPosition(s32 x, s32 z) : x(x), z(z)
    {
    }
    ~AnimalPosition()
    {
    }

    s32 x;
    s32 z;
};

/* The ranch buildings' animal places: a spawn position and a feeder each in the barn
 * (STAT_BARN_FEEDER_0..) and the coop (STAT_COOP_FEEDER_0..), a spawn position and a pet bin each
 * in the Stable for the dog and the horse (STAT_PET_FEEDER_0 / _1), and the barn's birthing pens
 * (STAT_BIRTHING_PEN_0..). */
#define BARN_PLACES STAT_BARN_FEEDERS
#define COOP_PLACES STAT_COOP_FEEDERS
#define STABLE_PLACES STAT_PET_FEEDERS
#define BIRTHING_PENS STAT_BIRTHING_PENS

/* a shuffle's random swaps (Deck::shuffle, animals_food_assign's order) */
#define SHUFFLE_SWAPS 64

/* A deck of up to N values: `count` of them are in, `cursor` is the next one dealt. rebuild()
 * empties it, lets the class fill it and shuffles it. */
template <class T, int N> class Deck
{
  public:
    Deck();
    virtual ~Deck();
    virtual void clear_entries() = 0;
    virtual void fill_entries() = 0;
    virtual void shuffle_entries() = 0;

    void push(const T &value);
    void clear();
    void rebuild();
    void rewind();
    void next();
    T *current();
    void pad(const T &value);
    void shuffle();
    const T &at(u32 i) const;
    void set(u32 i, const T &value);
    bool has_room() const;
    u32 rand_index() const;
    u32 size() const;

    FixedList<T, N> entries;
    T *cursor;
    u32 count;
};

/* A deck of positions on one map: select_map() keeps the map and the one before it, which the
 * filling classes read. */
template <class T, int N> class PositionDeck : public Deck<T, N>
{
  public:
    PositionDeck();
    virtual ~PositionDeck();
    virtual void fill_entries();
    void select_map(int map);
    virtual void clear_entries();
    virtual void shuffle_entries();
    void fill_from(const T *table, u32 count);
    void fill_random(const RegionBox &box);
    int current_map_get() const;
    int previous_map_get() const;

    int current_map;
    int previous_map;
};

/* A deck of ids: add() puts an id in, or once the deck is full replaces a random one a quarter of
 * the time. */
template <class T, int N> class IdDeck : public Deck<T, N>
{
  public:
    IdDeck();
    virtual ~IdDeck();
    virtual void fill_entries();
    virtual void clear_entries();
    virtual void shuffle_entries();
    void add(const T &id);
};

/* The spawn positions (spawn_position_deck): fixed tables for the barn, the coop and the Stable,
 * random points in a rectangle for the Ranch, the rest (0, 0). */
class SpawnPositionDeck : public PositionDeck<AnimalPosition, ANIMAL_RECORD_COUNT>
{
  public:
    SpawnPositionDeck();
    virtual ~SpawnPositionDeck();
    virtual void fill_entries();
    virtual void shuffle_entries();
};

/* The barn's four birthing pen positions (birthing_pen_deck; their stats are STAT_BIRTHING_PEN_0..)
 * and which pens are taken: `pen` is the pen the next pregnant animal without one gets. */
class BirthingPenDeck : public PositionDeck<AnimalPosition, BIRTHING_PENS>
{
  public:
    BirthingPenDeck();
    virtual ~BirthingPenDeck();
    void rewind_pens();
    void find_free();
    int pen_index() const;
    bool &take_pen();
    bool pen_taken(int pen) const;
    virtual void fill_entries();
    void taken_pens_mark();
    void clear_pens();

    FixedList<bool, BIRTHING_PENS> pens_taken;
    int pen;
};

/* The four food decks: the food slots (AnimalRecord::food_id) food_assign deals to the animals and
 * AnimalRecord::eat empties. The Ranch's grown grass patches (ground cell indices), the barn's
 * feeders (STAT_BARN_FEEDER_0..), the coop's feeders (STAT_COOP_FEEDER_0..) and the two pet bins
 * (STAT_PET_FEEDER_0 / _1: the dog and the horse). */
class RanchGrassDeck : public IdDeck<u32, ANIMAL_RECORD_COUNT>
{
  public:
    RanchGrassDeck();
    virtual ~RanchGrassDeck();
    virtual void fill_entries();
};

class BarnFeederDeck : public IdDeck<int, BARN_PLACES>
{
  public:
    BarnFeederDeck();
    virtual ~BarnFeederDeck();
    virtual void fill_entries();
};

class CoopFeederDeck : public IdDeck<int, COOP_PLACES>
{
  public:
    CoopFeederDeck();
    virtual ~CoopFeederDeck();
    virtual void fill_entries();
};

class PetBinDeck : public IdDeck<int, STABLE_PLACES>
{
  public:
    PetBinDeck();
    virtual ~PetBinDeck();
    virtual void fill_entries();
};

IOH_CHECK_SIZE(AnimalPosition, 0x08);
IOH_CHECK_SIZE(SpawnPositionDeck, 0xE8);
IOH_CHECK_SIZE(BirthingPenDeck, 0x44);
IOH_CHECK_SIZE(RanchGrassDeck, 0x78);
IOH_CHECK_SIZE(BarnFeederDeck, 0x40);
IOH_CHECK_SIZE(PetBinDeck, 0x18);

extern SpawnPositionDeck spawn_position_deck;
extern BirthingPenDeck birthing_pen_deck;
extern RanchGrassDeck ranch_grass_deck;
extern BarnFeederDeck barn_feeder_deck;
extern CoopFeederDeck coop_feeder_deck;
extern PetBinDeck pet_bin_deck;

#endif /* IOH_ANIMAL_DECKS_HPP */
