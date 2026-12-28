/* ranking_labels.hpp: the Wi-Fi rankings' labels (RecordsObject::stat_label_index; message bank
 * 0x7D, MSG_BANK_WIFI_MENU: entry n the label's title, MSG_WIFI_RANKING_DESCRIPTIONS + n its
 * description), named from the titles. */
#ifndef IOH_RANKING_LABELS_HPP
#define IOH_RANKING_LABELS_HPP

enum RankingLabel {
    RANKING_RANCHER_TITLE = 0x0,           /* "Rancher Title Rank" */
    RANKING_SHIPMENT_VALUE = 0x1,          /* "Shipment Value Rank" */
    RANKING_PEDOMETER_COUNT = 0x2,         /* "Pedometer Count Rank" */
    RANKING_FESTIVAL_POINTS = 0x3,         /* "Festival Points Rank" */
    RANKING_CUMULATIVE_RANK = 0x4,         /* "Rank Rank" */
    RANKING_WORKER_OF_THE_WEEK = 0x5,      /* "Worker of the Week Rank" */
    RANKING_BANKROLL = 0x6,                /* "Bankroll Rank" */
    RANKING_STAR_SHOPPER = 0x7,            /* "Star Shopper Rank" */
    RANKING_SPRING_INCOME = 0x8,           /* "Spring Income Rank" */
    RANKING_SUMMER_INCOME = 0x9,           /* "Summer Income Rank" */
    RANKING_FALL_INCOME = 0xa,             /* "Fall Income Rank" */
    RANKING_WINTER_INCOME = 0xb,           /* "Winter Income Rank" */
    RANKING_KING_OF_TRAGEDY = 0xc,         /* "King of Tragedy Rank" */
    RANKING_TOP_SHIPPER = 0xd,             /* "Top Shipper Rank" */
    RANKING_QUALITY = 0xe,                 /* "Quality Rank" */
    RANKING_WEEKLY_MILK_SHIPMENT = 0xf,    /* "Weekly Milk Shipment Rank" */
    RANKING_WEEKLY_WOOL_SHIPMENT = 0x10,   /* "Weekly Wool Shipment Rank" */
    RANKING_WEEKLY_EGG_SHIPMENT = 0x11,    /* "Weekly Egg Shipment Rank" */
    RANKING_ANIMAL_AWARDS = 0x12,          /* "Animal Awards Rank" */
    RANKING_ANIMAL_AFFECTION = 0x13,       /* "Animal Affection Rank" */
    RANKING_ANIMAL_PETTING = 0x14,         /* "Animal Petting Rank"; not the petting minigame */
    RANKING_WEEKLY_FISH_SHIPMENT = 0x15,   /* "Weekly Fish Shipment Rank" */
    RANKING_DAILY_FISH_CATCH = 0x16,       /* "Daily Fish Catch Rank" */
    RANKING_TRASH_FISHING = 0x17,          /* "Trash Fishing Rank" */
    RANKING_CAREER_FISHER = 0x18,          /* "Career Fisher Rank" */
    RANKING_WEEKLY_MINING_SHIPMENT = 0x19, /* "Weekly Mining Shipment Rank" */
    RANKING_MARATHON_MINER = 0x1a,         /* "Marathon Miner Rank" */
    RANKING_MINE_PITFALL_FINDER = 0x1b,    /* "Mine Pitfall Finder Rank" */
    RANKING_MASTER_CHEF = 0x1c,            /* "Master Chef Rank" */
    RANKING_LOUSY_CHEF = 0x1d,             /* "Lousy Chef Rank" */
    RANKING_WELL_FED_RANCHER = 0x1e,       /* "Well-Fed Rancher Rank" */
    RANKING_WONDERFULS_COLLECTION = 0x1f,  /* "Wonderfuls Collection Rank" */
    RANKING_NATTO_COLLECTOR = 0x20,        /* "Natto Collector Rank" */
    RANKING_WEEKLY_DISH_SHIPMENT = 0x21,   /* "Weekly Dish Shipment Rank" */
    RANKING_POPULARITY = 0x22,             /* "Popularity Rank" */
    RANKING_FLIRT = 0x23,                  /* "Flirt Rank" */
    RANKING_BIRTHDAY_GIFTER = 0x24,        /* "Birthday Gifter Rank" */
    RANKING_LABEL_COUNT = 0x25
};

#endif
