#ifndef QUEST_H
#define QUEST_H

#include <stddef.h>

typedef enum QuestAction {
    QUEST_ACCEPT,
    QUEST_TURNIN
} QuestAction;

typedef struct QuestRow {
    int id;
    int prev_quest_id;
} QuestRow;

typedef struct QuestEvent {
    int id;
    QuestAction action;
} QuestEvent;

/* Expand each row into accept then turnin.
 * PrevQuestId 0 has no prerequisite; otherwise that quest's turnin
 * precedes this quest's accept. Returns 0 on success, -1 on error. */
int quest_order(const QuestRow *rows, size_t count,
                QuestEvent *out, size_t out_cap, size_t *out_count);

#endif
