#ifndef LOAD_H
#define LOAD_H

#include <stddef.h>

typedef struct LoadTable {
    char *name;
    char **columns;
    size_t column_count;
    char ***rows;
    size_t row_count;
} LoadTable;

typedef struct LoadSet {
    LoadTable *tables;
    size_t table_count;
} LoadSet;

/* Read every .txt and .tsv file in dir. The first row is the column names.
   Returns 0 on success, -1 on error. Does not open a database server. */
int load_directory(const char *dir, LoadSet *out);

void load_set_free(LoadSet *set);

const LoadTable *load_find_table(const LoadSet *set, const char *name);

/* Column index, or -1. Match is case-insensitive. */
int load_find_column(const LoadTable *table, const char *column);

const char *load_cell(const LoadTable *table, size_t row, const char *column);

/* "no xp table" when player_xp_for_level is missing or has no data rows. */
const char *load_xp_report(const LoadSet *set);

#endif
