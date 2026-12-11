#ifndef ACCOUNT_H
#define ACCOUNT_H

#include "search.h"

#include <stddef.h>

/* One character is kept until race or class blocks a remaining target. */
#define ACCOUNT_CHARACTER_MAX 32

typedef enum AccountNeedKind {
    ACCOUNT_NEED_QUEST = 1,
    ACCOUNT_NEED_REPUTATION,
    ACCOUNT_NEED_PROFESSION,
    ACCOUNT_NEED_MOUNT
} AccountNeedKind;

/* Empty race and class_name mean any character may take the need. */
typedef struct AccountNeed {
    AccountNeedKind kind;
    int quest_id;
    const char *label;
    const char *race;
    const char *class_name;
} AccountNeed;

typedef struct AccountCharacter {
    const char *race;
    const char *class_name;
} AccountCharacter;

typedef struct AccountPlan {
    AccountCharacter characters[ACCOUNT_CHARACTER_MAX];
    size_t count;
} AccountPlan;

/* Uses start until a remaining need is blocked by race or class, then adds
 * one character who meets that gate. Runs search_greedy for each character
 * on world. Pointers in the plan alias start and needs. Returns 0, or -1. */
int account_plan(const AccountCharacter *start, const AccountNeed *needs,
                 size_t need_count, const SearchWorld *world,
                 const char *route_path, AccountPlan *plan);

#endif
