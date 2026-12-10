#include "quest.h"

#include <stdlib.h>

static void add_edge(int *next_edge, int *edge_to, int *edge_next,
                     size_t *edge_count, int *indeg, size_t from, size_t to)
{
    size_t e = *edge_count;

    edge_to[e] = (int)to;
    edge_next[e] = next_edge[from];
    next_edge[from] = (int)e;
    indeg[to]++;
    *edge_count = e + 1;
}

int quest_order(const QuestRow *rows, size_t count,
                QuestEvent *out, size_t out_cap, size_t *out_count)
{
    size_t n;
    size_t i;
    size_t edge_count = 0;
    size_t produced = 0;
    size_t qh = 0;
    size_t qt = 0;
    int *indeg = NULL;
    int *next_edge = NULL;
    int *edge_to = NULL;
    int *edge_next = NULL;
    int *queue = NULL;

    if (out_count == NULL) {
        return -1;
    }
    *out_count = 0;
    if (count == 0) {
        return 0;
    }
    if (rows == NULL || out == NULL || count > (size_t)-1 / 2) {
        return -1;
    }
    n = count * 2;
    if (out_cap < n) {
        return -1;
    }

    indeg = calloc(n, sizeof *indeg);
    next_edge = malloc(n * sizeof *next_edge);
    edge_to = malloc(n * sizeof *edge_to);
    edge_next = malloc(n * sizeof *edge_next);
    queue = malloc(n * sizeof *queue);
    if (indeg == NULL || next_edge == NULL || edge_to == NULL ||
        edge_next == NULL || queue == NULL) {
        free(indeg);
        free(next_edge);
        free(edge_to);
        free(edge_next);
        free(queue);
        return -1;
    }
    for (i = 0; i < n; i++) {
        next_edge[i] = -1;
    }

    for (i = 0; i < count; i++) {
        size_t accept = i * 2;
        size_t turnin = accept + 1;
        int prev = rows[i].prev_quest_id;

        add_edge(next_edge, edge_to, edge_next, &edge_count, indeg, accept, turnin);
        if (prev == 0) {
            continue;
        }
        {
            size_t j;

            for (j = 0; j < count; j++) {
                if (rows[j].id == prev) {
                    add_edge(next_edge, edge_to, edge_next, &edge_count, indeg,
                             j * 2 + 1, accept);
                    break;
                }
            }
        }
    }

    for (i = 0; i < n; i++) {
        if (indeg[i] == 0) {
            queue[qt++] = (int)i;
        }
    }
    while (qh < qt) {
        int node = queue[qh++];
        size_t row = (size_t)node / 2;
        int e;

        out[produced].id = rows[row].id;
        out[produced].action = (node % 2 == 0) ? QUEST_ACCEPT : QUEST_TURNIN;
        produced++;
        for (e = next_edge[node]; e >= 0; e = edge_next[e]) {
            int to = edge_to[e];

            indeg[to]--;
            if (indeg[to] == 0) {
                queue[qt++] = to;
            }
        }
    }

    free(indeg);
    free(next_edge);
    free(edge_to);
    free(edge_next);
    free(queue);

    if (produced != n) {
        return -1;
    }
    *out_count = produced;
    return 0;
}
