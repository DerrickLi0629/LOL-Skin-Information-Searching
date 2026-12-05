#ifndef LOL_CLASSIC_SKINS_H
#define LOL_CLASSIC_SKINS_H
#include <stddef.h>

/* Riot Data Dragon 16.23.1 lists these champion keys under mode/classic.
   Classic appearances use separate champion keys even when they mirror a standard skin.
   https://ddragon.leagueoflegends.com/cdn/16.23.1/data/zh_CN/mode/classic/championFull.json */
static const unsigned CLASSIC_CHAMPION_KEYS[] = {
    60001, 60002, 60003, 60004, 60005, 60006, 60009, 60010,
    60011, 60012, 60013, 60014, 60015, 60016, 60017, 60018,
    60019, 60020, 60021, 60022, 60023, 60024, 60025, 60026,
    60027, 60028, 60029, 60030, 60031, 60032, 60033, 60034,
    60035, 60036, 60037, 60038, 60039, 60040, 60041, 60042,
    60043, 60044, 60045, 60050, 60051, 60053, 60054, 60055,
    60059, 60060, 60062, 60063, 60064, 60067, 60072, 60074,
    60075, 60076, 60077, 60078, 60079, 60080, 60081, 60082,
    60083, 60084, 60085, 60086, 60089, 60090, 60091, 60096,
    60098, 60099, 60101, 60102, 60103, 60104, 60105, 60106,
    60111, 60114, 60117, 60120, 60133, 60236, 60266, 60267,
};

static int isClassicModeSkin(unsigned skinId) {
    unsigned champion = skinId / 1000;
    size_t low = 0, high = sizeof(CLASSIC_CHAMPION_KEYS) / sizeof(*CLASSIC_CHAMPION_KEYS);
    while (low < high) {
        size_t middle = low + (high - low) / 2;
        if (CLASSIC_CHAMPION_KEYS[middle] == champion) return 1;
        if (CLASSIC_CHAMPION_KEYS[middle] < champion) low = middle + 1;
        else high = middle;
    }
    return 0;
}

/* Older snapshots stored only IDs. Apply the same filter without rewriting the file. */
static inline unsigned keepStandardSkinIds(unsigned *ids, unsigned count) {
    unsigned kept = 0;
    for (unsigned i = 0; i < count; i++) {
        if (!isClassicModeSkin(ids[i])) ids[kept++] = ids[i];
    }
    return kept;
}
#endif
