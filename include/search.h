#ifndef SEARCH_H
#define SEARCH_H

#include "load.h"
#include "quest.h"
#include "service.h"

#include <stddef.h>

/* One goal is one race and one class, plus any of these targets. */
#define SEARCH_WANT_LEVEL 1u
#define SEARCH_WANT_REPUTATION 2u
#define SEARCH_WANT_ZONE 4u
#define SEARCH_WANT_MOUNT 8u
#define SEARCH_WANT_PROFESSION 16u

typedef struct SearchGoal {
    const char *race;
    const char *class_name;
    unsigned wants;
    int level;
    const char *reputation;
    const char *zone;
    const char *mount;
    const char *profession;
} SearchGoal;

/* A legal kill. Coordinates are world yards. */
typedef struct SearchMob {
    const char *name;
    int id;
    double x;
    double y;
    const char *zone;
    int health;
    int damage_per_second;
} SearchMob;

/* A legal vendor, trainer, repair, auction, or mailbox. */
typedef struct SearchPlace {
    ServiceKind kind;
    const char *name;
    double x;
    double y;
    const char *zone;
} SearchPlace;

/* Table actions the route may take. Zygor steps are not required. */
typedef struct SearchWorld {
    double x;
    double y;
    double speed;
    int health;
    int mana;
    int durability;
    const LoadSet *rules;
    const SearchMob *mobs;
    size_t mob_count;
    const QuestRow *quests;
    size_t quest_count;
    const SearchPlace *places;
    size_t place_count;
} SearchWorld;

typedef struct SearchResult {
    double seconds;
    const char *chosen;
    const char *verdict;
    const char *xp_note;
} SearchResult;

/* Greedy: each step is the legal action with the smallest immediate time.
 * Writes Zygor-shaped step blocks, a time line, and "not optimal".
 * A level goal with no XP rows sets xp_note to "no xp table" and does not
 * write an xp table. Returns 0, or -1.
 */
int search_greedy(const SearchGoal *goal, const SearchWorld *world,
                  const char *path, SearchResult *result);

#endif
