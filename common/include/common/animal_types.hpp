/* The animal types: AnimalRecord::type (0..10, the farm animals' records) and the animal actors'
 * type (0..17: the farm animals, then the critters and the wild dog, which have no record).
 *
 * Named by the game's US English names: the naming screens' captions (message bank 0x7F, entries
 * 0xD3..0xDA: "Dog Name:" .. "Sheep Name:"). Each comment keeps the developers' name, the type's
 * sprite file in rom/pics/char/animal/ (HEN_S.xbb .. STRAYDOG.xbb, in animal_actor.cpp's table
 * of the types); the game names no sheared sheep and no wild dog. Two pairs share a sprite
 * (COW_N_L 3 / 4, SHEEP_L 6 / 8); the code tells them apart: AnimalRecord::become_pregnant turns
 * an adult cow or sheep (3 / 6) into the pregnant type (4 / 8), which is_pregnant tests and
 * whose birth count queues the calf or lamb; a sheared sheep (7, SHEEP_NAKED) grows its wool
 * back into a sheep (6). The young types (0, 2, 5: chick, calf, lamb) grow up by
 * animal_growth_days. */
#ifndef IOH_ANIMAL_TYPES_HPP
#define IOH_ANIMAL_TYPES_HPP

enum AnimalType {
    ANIMAL_CHICK = 0,          /* HEN_S */
    ANIMAL_CHICKEN = 1,        /* HEN_L */
    ANIMAL_CALF = 2,           /* COW_N_S */
    ANIMAL_COW = 3,            /* COW_N_L */
    ANIMAL_COW_PREGNANT = 4,   /* COW_N_L's sprite */
    ANIMAL_LAMB = 5,           /* SHEEP_S */
    ANIMAL_SHEEP = 6,          /* SHEEP_L */
    ANIMAL_SHEEP_NAKED = 7,    /* a sheared sheep */
    ANIMAL_SHEEP_PREGNANT = 8, /* SHEEP_L's sprite */
    ANIMAL_DOG = 9,            /* the player's dog */
    ANIMAL_HORSE = 10,
    ANIMAL_BUTTERFLY = 11, /* the critters: actors only, no AnimalRecord */
    ANIMAL_CICADA = 12,
    ANIMAL_FIREFLY = 13,
    ANIMAL_DRAGONFLY = 14,
    ANIMAL_DRAGONFLY_RED = 15,
    ANIMAL_FROG = 16,
    ANIMAL_WILD_DOG = 17,
    ANIMAL_TYPE_COUNT = 18 /* ActorMove::set_type ignores a type past the last */
};

#endif
