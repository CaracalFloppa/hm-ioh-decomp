/* npc_ids.hpp: the characters' ids (one space: speakers, inhabitants, inhabitant records, npc
 * models), named from the game's US English display names (message bank 0x7F, entry 0x106 + id; "W.
 * Princess" and "H. Goddess" spelled out); the other models by their model names with the
 * character's word in English. Each comment keeps the developers' model name (npc_model_name_table)
 * as the alias, then the display name. */
#ifndef IOH_NPC_IDS_HPP
#define IOH_NPC_IDS_HPP

enum NpcId {
    NPC_PLAYER = 0,           /* PLAYER */
    NPC_MARK = 1,             /* player_m, "Mark" */
    NPC_CHELSEA = 2,          /* player_w, "Chelsea" */
    NPC_VAUGHN = 3,           /* VALUTS, "Vaughn" */
    NPC_ELLIOT = 4,           /* ERIK, "Elliot" */
    NPC_DENNY = 5,            /* DANNY, "Denny" */
    NPC_SHEA = 6,             /* SIBA, "Shea" */
    NPC_PIERRE = 7,           /* PIERRE, "Pierre" */
    NPC_JULIA = 8,            /* JULIA, "Julia" */
    NPC_NATALIE = 9,          /* NATALIE, "Natalie" */
    NPC_LANNA = 10,           /* LILY, "Lanna" */
    NPC_SABRINA = 11,         /* CEFFIENA, "Sabrina" */
    NPC_WITCH_PRINCESS = 12,  /* WITCH, "W. Princess" */
    NPC_CHILD_A = 13,         /* CHILD_A */
    NPC_CHILD_B = 14,         /* CHILD_B */
    NPC_KAREN = 15,           /* KALLEN, "Karen" */
    NPC_POPURI = 16,          /* POPULI, "Popuri" */
    NPC_DR_TRENT = 17,        /* DOCTOR, "Dr. Trent" */
    NPC_CLIFF = 18,           /* CLIFF, "Cliff" */
    NPC_CHEN = 19,            /* CHEN, "Chen" */
    NPC_CHARLIE = 20,         /* CHARLIE, "Charlie" */
    NPC_FELICIA = 21,         /* FEALENA, "Felicia" */
    NPC_TARO = 22,            /* TARO, "Taro" */
    NPC_GANNON = 23,          /* GOLAN, "Gannon" */
    NPC_ELIZA = 24,           /* ELISA, "Eliza" */
    NPC_NATHAN = 25,          /* ROVEN, "Nathan" */
    NPC_ALISA = 26,           /* ARIELA, "Alisa" */
    NPC_MIRABELLE = 27,       /* MASELL, "Mirabelle" */
    NPC_REGIS = 28,           /* DARSHAN, "Regis" */
    NPC_WADA = 29,            /* WADA, "Wada" */
    NPC_HARVEST_GODDESS = 30, /* GODDESS, "H. Goddess" */
    NPC_NOE = 31,             /* KORO, "Noe" */
    NPC_NEIL = 32,            /* KORO, "Neil" */
    NPC_EARL = 33,            /* KORO, "Earl" */
    NPC_ROCK = 34,            /* KORO, "Rock" */
    NPC_BEN = 35,             /* KORO, "Ben" */
    NPC_KALEN = 36,           /* KORO, "Kalen" */
    NPC_MANFRED = 37,         /* KORO, "Manfred" */
    NPC_KIPP = 38,            /* RANCHER, "Kipp" */
    NPC_BUCK = 39,            /* RANCHER, "Buck" */
    NPC_WAYNE = 40,           /* RANCHER, "Wayne" */
    NPC_ELISON = 41,          /* RANCHER, "Elison" */
    NPC_FRED = 42,            /* RANCHER, "Fred" */
    NPC_KEVIN = 43,           /* RANCHER, "Kevin" */
    NPC_GRAHAM = 44,          /* RANCHER, "Graham" */
    NPC_MEGAN = 45,           /* AGRICULTURE, "Megan" */
    NPC_TINA = 46,            /* AGRICULTURE, "Tina" */
    NPC_RAQUEL = 47,          /* AGRICULTURE, "Raquel" */
    NPC_SACHI = 48,           /* AGRICULTURE, "Sachi" */
    NPC_AMY = 49,             /* AGRICULTURE, "Amy" */
    NPC_TESS = 50,            /* AGRICULTURE, "Tess" */
    NPC_REBECCA = 51,         /* AGRICULTURE, "Rebecca" */
    NPC_KALEB = 52,           /* FISHERY, "Kaleb" */
    NPC_SHANE = 53,           /* FISHERY, "Shane" */
    NPC_TYLER = 54,           /* FISHERY, "Tyler" */
    NPC_YOSHI = 55,           /* FISHERY, "Yoshi" */
    NPC_IKU = 56,             /* FISHERY, "Iku" */
    NPC_KENT = 57,            /* FISHERY, "Kent" */
    NPC_HARVEY = 58,          /* FISHERY, "Harvey" */
    NPC_BRENT = 59,           /* MINE, "Brent" */
    NPC_GAIL = 60,            /* MINE, "Gail" */
    NPC_NIMA = 61,            /* MINE, "Nima" */
    NPC_JOSHUA = 62,          /* MINE, "Joshua" */
    NPC_DOMINIC = 63,         /* MINE, "Dominic" */
    NPC_ROB = 64,             /* MINE, "Rob" */
    NPC_JAMES = 65,           /* MINE, "James" */
    NPC_MARISA = 66,          /* YOUNGWOMAN, "Marisa" */
    NPC_VANESSA = 67,         /* YOUNGWOMAN, "Vanessa" */
    NPC_ROBIN = 68,           /* YOUNGWOMAN, "Robin" */
    NPC_HAZEL = 69,           /* YOUNGWOMAN, "Hazel" */
    NPC_TONYA = 70,           /* YOUNGWOMAN, "Tonya" */
    NPC_TERESA = 71,          /* YOUNGWOMAN, "Teresa" */
    NPC_AIYLEE = 72,          /* YOUNGWOMAN, "Aiylee" */
    NPC_LUKE = 73,            /* MIDDLEAGE, "Luke" */
    NPC_TAKA = 74,            /* MIDDLEAGE, "Taka" */
    NPC_LLOYD = 75,           /* MIDDLEAGE, "Lloyd" */
    NPC_DANIEL = 76,          /* MIDDLEAGE, "Daniel" */
    NPC_LOGAN = 77,           /* MIDDLEAGE, "Logan" */
    NPC_JAKE = 78,            /* MIDDLEAGE, "Jake" */
    NPC_HIRO = 79,            /* MIDDLEAGE, "Hiro" */
    NPC_SEAN = 80,            /* OLDMAN, "Sean" */
    NPC_LANCE = 81,           /* OLDMAN, "Lance" */
    NPC_GERALD = 82,          /* OLDMAN, "Gerald" */
    NPC_JON = 83,             /* OLDMAN, "Jon" */
    NPC_KNOX = 84,            /* OLDMAN, "Knox" */
    NPC_PHILIP = 85,          /* OLDMAN, "Philip" */
    NPC_BLAIR = 86,           /* OLDMAN, "Blair" */
    NPC_MADELYNN = 87,        /* OLDWOMAN, "Madelynn" */
    NPC_NICOLE = 88,          /* OLDWOMAN, "Nicole" */
    NPC_MOIRA = 89,           /* OLDWOMAN, "Moira" */
    NPC_ANABELLE = 90,        /* OLDWOMAN, "Anabelle" */
    NPC_WINONA = 91,          /* OLDWOMAN, "Winona" */
    NPC_THELMA = 92,          /* OLDWOMAN, "Thelma" */
    NPC_BEA = 93,             /* OLDWOMAN, "Bea" */
    NPC_EMMA = 94,            /* BABY, "Emma" */
    NPC_KELLY = 95,           /* BABY, "Kelly" */
    NPC_ROSS = 96,            /* BABY, "Ross" */
    NPC_JEAN = 97,            /* BABY, "Jean" */
    NPC_RITA = 98,            /* BABY, "Rita" */
    NPC_DARIA = 99,           /* BABY, "Daria" */
    NPC_BROOK = 100,          /* BABY, "Brook" */
    NPC_HORSE = 101,          /* HORSE */
    /* other models of the characters above */
    NPC_PLAYER_M = 102,              /* PLAYER_M, "Mark" */
    NPC_PLAYER_M_RUN = 103,          /* PLAYER_M_RUN, "Mark" */
    NPC_PLAYER_M_TOOL = 104,         /* PLAYER_M_TOOL, "Mark" */
    NPC_PLAYER_M_RAISE = 105,        /* PLAYER_M_RAISE, "Mark" */
    NPC_PLAYER_W = 106,              /* PLAYER_W, "Chelsea" */
    NPC_PLAYER_W_RUN = 107,          /* PLAYER_W_RUN, "Chelsea" */
    NPC_PLAYER_W_TOOL = 108,         /* PLAYER_W_TOOL, "Chelsea" */
    NPC_PLAYER_W_RAISE = 109,        /* PLAYER_W_RAISE, "Chelsea" */
    NPC_PLAYER_W_DANCE = 110,        /* PLAYER_W_DANCE, "Chelsea" */
    NPC_FALSE_VAUGHN = 111,          /* FALSE_VALUTS, "Vaughn" */
    NPC_FALSE_ELLIOT = 112,          /* FALSE_ERIK, "Elliot" */
    NPC_FALSE_DENNY = 113,           /* FALSE_DANNY, "Denny" */
    NPC_FALSE_SHEA = 114,            /* FALSE_SIBA, "Shea" */
    NPC_FALSE_PIERRE = 115,          /* FALSE_PIERRE, "Pierre" */
    NPC_FALSE_PIERRE2 = 116,         /* FALSE_PIERRE2, "Pierre" */
    NPC_FALSE_JULIA = 117,           /* FALSE_JULIA, "Julia" */
    NPC_FALSE_JULIA2 = 118,          /* FALSE_JULIA2, "Julia" */
    NPC_FALSE_NATALIE = 119,         /* FALSE_NATALIE, "Natalie" */
    NPC_FALSE_NATALIE2 = 120,        /* FALSE_NATALIE2, "Natalie" */
    NPC_FALSE_LANNA = 121,           /* FALSE_LILY, "Lanna" */
    NPC_FALSE_LANNA2 = 122,          /* FALSE_LILY2, "Lanna" */
    NPC_FALSE_SABRINA = 123,         /* FALSE_CEFFIENA, "Sabrina" */
    NPC_FALSE_SABRINA2 = 124,        /* FALSE_CEFFIENA2, "Sabrina" */
    NPC_FALSE_WITCH_PRINCESS = 125,  /* FALSE_WITCH, "W. Princess" */
    NPC_MARK_STAND = 126,            /* MARK_STAND, "Mark" */
    NPC_CHELSEA_STAND = 127,         /* CHELSEA_STAND, "Chelsea" */
    NPC_VAUGHN_STAND = 128,          /* VALUTS_STAND, "Vaughn" */
    NPC_ELLIOT_STAND = 129,          /* ERIK_STAND, "Elliot" */
    NPC_DENNY_STAND = 130,           /* DANNY_STAND, "Denny" */
    NPC_SHEA_STAND = 131,            /* SIBA_STAND, "Shea" */
    NPC_PIERRE_STAND = 132,          /* PIERRE_STAND, "Pierre" */
    NPC_JULIA_STAND = 133,           /* JULIA_STAND, "Julia" */
    NPC_NATALIE_STAND = 134,         /* NATALIE_STAND, "Natalie" */
    NPC_LANNA_STAND = 135,           /* LILY_STAND, "Lanna" */
    NPC_SABRINA_STAND = 136,         /* CEFFIENA_STAND, "Sabrina" */
    NPC_WITCH_PRINCESS_STAND = 137,  /* WITCH_STAND, "W. Princess" */
    NPC_CHILD_A_LV3_STAND = 138,     /* CHILD_A_LV3_STAND */
    NPC_CHILD_B_LV3_STAND = 139,     /* CHILD_B_LV3_STAND */
    NPC_KAREN_STAND = 140,           /* KALLEN_STAND, "Karen" */
    NPC_POPURI_STAND = 141,          /* POPULI_STAND, "Popuri" */
    NPC_DR_TRENT_STAND = 142,        /* DOCTOR_STAND, "Dr. Trent" */
    NPC_CLIFF_STAND = 143,           /* CLIFF_STAND, "Cliff" */
    NPC_CHEN_STAND = 144,            /* CHEN_STAND, "Chen" */
    NPC_CHARLIE_STAND = 145,         /* CHARLIE_STAND, "Charlie" */
    NPC_FELICIA_STAND = 146,         /* FEALENA_STAND, "Felicia" */
    NPC_TARO_STAND = 147,            /* TARO_STAND, "Taro" */
    NPC_GANNON_STAND = 148,          /* GOLAN_STAND, "Gannon" */
    NPC_ELIZA_STAND = 149,           /* ELISA_STAND, "Eliza" */
    NPC_NATHAN_STAND = 150,          /* ROVEN_STAND, "Nathan" */
    NPC_ALISA_STAND = 151,           /* ARIELA_STAND, "Alisa" */
    NPC_MIRABELLE_STAND = 152,       /* MASELL_STAND, "Mirabelle" */
    NPC_REGIS_STAND = 153,           /* DARSHAN_STAND, "Regis" */
    NPC_WADA_STAND = 154,            /* WADA_STAND, "Wada" */
    NPC_HARVEST_GODDESS_STAND = 155, /* GODDESS_STAND, "H. Goddess" */

    NPC_RECORD_COUNT = 102, /* GameState's inhabitant records */
    NPC_ID_COUNT = 156,

    /* no character: STAT_FIANCE with no fiance (the wedding sets it back); STAT_SPOUSE as the
     * diary's save summary copies it, with no spouse (SubDiary accepts it) */
    NPC_NONE = 0xff,
};

#endif
