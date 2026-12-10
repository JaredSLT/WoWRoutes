#define _POSIX_C_SOURCE 200809L

#include "load.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int eq_ci(const char *a, const char *b)
{
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a;
        unsigned char cb = (unsigned char)*b;

        if (tolower(ca) != tolower(cb)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

static int add_field(char ***fields, size_t *count, size_t *cap, char *owned)
{
    if (*count == *cap) {
        size_t next_cap = *cap ? *cap * 2 : 8;
        char **next = realloc(*fields, next_cap * sizeof(*next));

        if (!next) {
            free(owned);
            return -1;
        }
        *fields = next;
        *cap = next_cap;
    }
    (*fields)[(*count)++] = owned;
    return 0;
}

/* mysqldump writes NULL as \N. Other backslash escapes are unpacked. */
static int split_fields(char *line, char ***fields, size_t *count)
{
    char *p = line;
    size_t cap = 0;

    *fields = NULL;
    *count = 0;
    for (;;) {
        char *start = p;
        char *w = p;
        int is_null = 0;
        int more;
        char *owned;

        while (*p && *p != '\t') {
            if (*p == '\\' && p[1]) {
                char esc = p[1];

                if (esc == 'N' && w == start && (p[2] == '\0' || p[2] == '\t')) {
                    is_null = 1;
                    p += 2;
                    break;
                }
                if (esc == 't') {
                    *w++ = '\t';
                } else if (esc == 'n') {
                    *w++ = '\n';
                } else if (esc == 'r') {
                    *w++ = '\r';
                } else if (esc == '\\') {
                    *w++ = '\\';
                } else {
                    *w++ = esc;
                }
                p += 2;
            } else {
                *w++ = *p++;
            }
        }
        more = (*p == '\t');
        if (is_null) {
            owned = strdup("");
        } else {
            *w = '\0';
            owned = strdup(start);
        }
        if (!owned || add_field(fields, count, &cap, owned) != 0) {
            return -1;
        }
        if (!more) {
            break;
        }
        p++;
    }
    return 0;
}

static void free_fields(char **fields, size_t count)
{
    size_t i;

    for (i = 0; i < count; i++) {
        free(fields[i]);
    }
    free(fields);
}

static void free_table(LoadTable *table)
{
    size_t r;

    if (!table) {
        return;
    }
    free(table->name);
    free_fields(table->columns, table->column_count);
    for (r = 0; r < table->row_count; r++) {
        free_fields(table->rows[r], table->column_count);
    }
    free(table->rows);
    memset(table, 0, sizeof(*table));
}

static int pad_row(char ***fields, size_t *count, size_t width)
{
    while (*count < width) {
        char **next;
        char *empty = strdup("");

        if (!empty) {
            return -1;
        }
        next = realloc(*fields, (*count + 1) * sizeof(*next));
        if (!next) {
            free(empty);
            return -1;
        }
        *fields = next;
        (*fields)[(*count)++] = empty;
    }
    if (*count > width) {
        size_t i;

        for (i = width; i < *count; i++) {
            free((*fields)[i]);
        }
        *count = width;
    }
    return 0;
}

static int read_table(FILE *fp, LoadTable *table)
{
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;
    int saw_header = 0;

    while ((len = getline(&line, &cap, fp)) != -1) {
        char **fields = NULL;
        size_t nfields = 0;

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (line[0] == '\0') {
            continue;
        }
        if (split_fields(line, &fields, &nfields) != 0) {
            free_fields(fields, nfields);
            free(line);
            return -1;
        }
        if (!saw_header) {
            table->columns = fields;
            table->column_count = nfields;
            saw_header = 1;
            if (nfields == 0) {
                free(line);
                return -1;
            }
            continue;
        }
        if (pad_row(&fields, &nfields, table->column_count) != 0) {
            free_fields(fields, nfields);
            free(line);
            return -1;
        }
        {
            char ***rows;
            size_t next = table->row_count + 1;

            rows = realloc(table->rows, next * sizeof(*rows));
            if (!rows) {
                free_fields(fields, nfields);
                free(line);
                return -1;
            }
            table->rows = rows;
            table->rows[table->row_count++] = fields;
        }
    }
    free(line);
    if (!saw_header) {
        return 1;
    }
    return 0;
}

static char *stem_of(const char *filename)
{
    const char *dot;
    size_t n;
    char *stem;

    dot = strrchr(filename, '.');
    if (!dot || (strcmp(dot, ".txt") != 0 && strcmp(dot, ".tsv") != 0)) {
        return NULL;
    }
    if (dot == filename) {
        return NULL;
    }
    n = (size_t)(dot - filename);
    stem = malloc(n + 1);
    if (!stem) {
        return NULL;
    }
    memcpy(stem, filename, n);
    stem[n] = '\0';
    return stem;
}

static int add_table(LoadSet *set, LoadTable *table)
{
    LoadTable *next;
    size_t i;

    for (i = 0; i < set->table_count; i++) {
        if (strcmp(set->tables[i].name, table->name) == 0) {
            return -1;
        }
    }
    next = realloc(set->tables, (set->table_count + 1) * sizeof(*next));
    if (!next) {
        return -1;
    }
    set->tables = next;
    set->tables[set->table_count++] = *table;
    memset(table, 0, sizeof(*table));
    return 0;
}

int load_directory(const char *dir, LoadSet *out)
{
    DIR *dp;
    struct dirent *de;

    if (!dir || !out) {
        return -1;
    }
    memset(out, 0, sizeof(*out));
    dp = opendir(dir);
    if (!dp) {
        return -1;
    }
    while ((de = readdir(dp)) != NULL) {
        char path[4096];
        char *stem;
        FILE *fp;
        LoadTable table;
        int rc;
        int wrote;

        if (de->d_name[0] == '.') {
            continue;
        }
        stem = stem_of(de->d_name);
        if (!stem) {
            continue;
        }
        wrote = snprintf(path, sizeof(path), "%s/%s", dir, de->d_name);
        if (wrote < 0 || (size_t)wrote >= sizeof(path)) {
            free(stem);
            closedir(dp);
            load_set_free(out);
            return -1;
        }
        fp = fopen(path, "r");
        if (!fp) {
            free(stem);
            closedir(dp);
            load_set_free(out);
            return -1;
        }
        memset(&table, 0, sizeof(table));
        table.name = stem;
        rc = read_table(fp, &table);
        fclose(fp);
        if (rc < 0) {
            free_table(&table);
            closedir(dp);
            load_set_free(out);
            return -1;
        }
        if (rc == 1) {
            free_table(&table);
            continue;
        }
        if (add_table(out, &table) != 0) {
            free_table(&table);
            closedir(dp);
            load_set_free(out);
            return -1;
        }
    }
    closedir(dp);
    return 0;
}

void load_set_free(LoadSet *set)
{
    size_t i;

    if (!set) {
        return;
    }
    for (i = 0; i < set->table_count; i++) {
        free_table(&set->tables[i]);
    }
    free(set->tables);
    set->tables = NULL;
    set->table_count = 0;
}

const LoadTable *load_find_table(const LoadSet *set, const char *name)
{
    size_t i;

    if (!set || !name) {
        return NULL;
    }
    for (i = 0; i < set->table_count; i++) {
        if (strcmp(set->tables[i].name, name) == 0) {
            return &set->tables[i];
        }
    }
    return NULL;
}

int load_find_column(const LoadTable *table, const char *column)
{
    size_t i;

    if (!table || !column) {
        return -1;
    }
    for (i = 0; i < table->column_count; i++) {
        if (eq_ci(table->columns[i], column)) {
            return (int)i;
        }
    }
    return -1;
}

const char *load_cell(const LoadTable *table, size_t row, const char *column)
{
    int col;

    if (!table) {
        return NULL;
    }
    col = load_find_column(table, column);
    if (col < 0 || row >= table->row_count) {
        return NULL;
    }
    return table->rows[row][col];
}

const char *load_xp_report(const LoadSet *set)
{
    const LoadTable *xp;

    if (!set) {
        return "no xp table";
    }
    xp = load_find_table(set, "player_xp_for_level");
    if (!xp || xp->row_count == 0) {
        return "no xp table";
    }
    return NULL;
}
