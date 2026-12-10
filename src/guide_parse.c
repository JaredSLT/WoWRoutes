#include "guide.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int word_char(unsigned char c)
{
    return isalnum(c) || c == '_';
}

static int eq_ci(char a, char b)
{
    return tolower((unsigned char)a) == tolower((unsigned char)b);
}

static int has_word(const char *s, const char *word)
{
    size_t n = strlen(word);
    const char *p;

    for (p = s; *p; p++) {
        size_t i;

        for (i = 0; i < n; i++) {
            if (!eq_ci(p[i], word[i])) {
                break;
            }
        }
        if (i == n) {
            int left_ok = (p == s) || !word_char((unsigned char)p[-1]);
            int right_ok = !word_char((unsigned char)p[n]);
            if (left_ok && right_ok) {
                return 1;
            }
        }
    }
    return 0;
}

static int has_substr_ci(const char *s, const char *word)
{
    size_t n = strlen(word);
    const char *p;

    for (p = s; *p; p++) {
        size_t i;

        for (i = 0; i < n; i++) {
            if (!eq_ci(p[i], word[i])) {
                break;
            }
        }
        if (i == n) {
            return 1;
        }
    }
    return 0;
}

/* Quest before mail, train before vendor, then ah and mail, else goto. */
static int classify(const char *s, GuideKind *kind)
{
    if (has_word(s, "accept") || has_word(s, "turnin")) {
        *kind = GUIDE_KIND_QUEST;
        return 1;
    }
    if (has_word(s, "kill")) {
        *kind = GUIDE_KIND_KILL;
        return 1;
    }
    if (has_word(s, "train") || has_word(s, "learnspell") ||
        has_word(s, "openskill")) {
        *kind = GUIDE_KIND_TRAIN;
        return 1;
    }
    if (has_word(s, "buy") || has_word(s, "vendor") || has_word(s, "sell")) {
        *kind = GUIDE_KIND_VENDOR;
        return 1;
    }
    if (has_word(s, "repair")) {
        *kind = GUIDE_KIND_REPAIR;
        return 1;
    }
    if (has_substr_ci(s, "auction")) {
        *kind = GUIDE_KIND_AH;
        return 1;
    }
    if (has_substr_ci(s, "mail")) {
        *kind = GUIDE_KIND_MAIL;
        return 1;
    }
    if (strstr(s, "|goto") != NULL) {
        *kind = GUIDE_KIND_TRAVEL;
        return 1;
    }
    return 0;
}

static int parse_id(const char *s)
{
    const char *p = strstr(s, "##");

    if (p == NULL) {
        return 0;
    }
    p += 2;
    if (!isdigit((unsigned char)*p)) {
        return 0;
    }
    return (int)strtol(p, NULL, 10);
}

static char *dup_n(const char *s, size_t n)
{
    char *out = malloc(n + 1);

    if (out == NULL) {
        return NULL;
    }
    memcpy(out, s, n);
    out[n] = '\0';
    return out;
}

static char *make_text(const char *s)
{
    const char *pipe = strchr(s, '|');
    size_t n = pipe != NULL ? (size_t)(pipe - s) : strlen(s);
    size_t i;
    size_t w = 0;
    char *out;

    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        n--;
    }
    i = 0;
    while (i < n && isspace((unsigned char)s[i])) {
        i++;
    }
    out = malloc(n - i + 1);
    if (out == NULL) {
        return NULL;
    }
    while (i < n) {
        if (s[i] == '#' && i + 1 < n && s[i + 1] == '#') {
            i += 2;
            while (i < n && isdigit((unsigned char)s[i])) {
                i++;
            }
            continue;
        }
        out[w++] = s[i] == '\t' ? ' ' : s[i];
        i++;
    }
    out[w] = '\0';
    return out;
}

static int parse_place(const char *s, char **zone_out, double *x, double *y)
{
    const char *g = strstr(s, "|goto");
    const char *p;
    const char *q;
    const char *coord = NULL;
    const char *z2;
    size_t n;

    *x = 0;
    *y = 0;
    *zone_out = NULL;
    if (g == NULL) {
        *zone_out = dup_n("", 0);
        return *zone_out != NULL ? 0 : -1;
    }
    p = g + 5;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    q = p;
    while (*q && *q != '|') {
        if (isdigit((unsigned char)*q)) {
            char *end = NULL;
            double a = strtod(q, &end);

            if (end != q && *end == ',') {
                const char *r = end + 1;
                char *end2 = NULL;
                double b;

                while (*r == ' ' || *r == '\t') {
                    r++;
                }
                b = strtod(r, &end2);
                if (end2 != r) {
                    coord = q;
                    *x = a;
                    *y = b;
                    break;
                }
            }
        }
        q++;
    }
    if (coord == NULL) {
        *zone_out = dup_n("", 0);
        return *zone_out != NULL ? 0 : -1;
    }
    z2 = coord;
    while (z2 > p && isspace((unsigned char)z2[-1])) {
        z2--;
    }
    n = (size_t)(z2 - p);
    *zone_out = dup_n(p, n);
    return *zone_out != NULL ? 0 : -1;
}

const char *guide_kind_name(GuideKind kind)
{
    switch (kind) {
    case GUIDE_KIND_QUEST:
        return "quest";
    case GUIDE_KIND_KILL:
        return "kill";
    case GUIDE_KIND_TRAIN:
        return "train";
    case GUIDE_KIND_VENDOR:
        return "vendor";
    case GUIDE_KIND_REPAIR:
        return "repair";
    case GUIDE_KIND_AH:
        return "ah";
    case GUIDE_KIND_MAIL:
        return "mail";
    case GUIDE_KIND_TRAVEL:
        return "travel";
    }
    return "travel";
}

void guide_free(Guide *guide)
{
    size_t i;

    if (guide == NULL) {
        return;
    }
    for (i = 0; i < guide->count; i++) {
        free(guide->steps[i].text);
        free(guide->steps[i].zone);
    }
    free(guide->steps);
    guide->steps = NULL;
    guide->count = 0;
}

int guide_parse_file(const char *path, Guide *guide)
{
    FILE *fp;
    char buf[4096];
    size_t cap = 0;

    if (path == NULL || guide == NULL) {
        return -1;
    }
    guide->steps = NULL;
    guide->count = 0;
    fp = fopen(path, "r");
    if (fp == NULL) {
        return -1;
    }
    while (fgets(buf, sizeof buf, fp) != NULL) {
        GuideKind kind;
        GuideStep step;
        size_t len = strlen(buf);

        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
            buf[--len] = '\0';
        }
        if (!classify(buf, &kind)) {
            continue;
        }
        step.id = parse_id(buf);
        step.kind = kind;
        step.text = make_text(buf);
        if (step.text == NULL || parse_place(buf, &step.zone, &step.x, &step.y) != 0) {
            free(step.text);
            guide_free(guide);
            fclose(fp);
            return -1;
        }
        if (guide->count == cap) {
            size_t next = cap == 0 ? 128 : cap * 2;
            GuideStep *grown = realloc(guide->steps, next * sizeof(*grown));

            if (grown == NULL) {
                free(step.text);
                free(step.zone);
                guide_free(guide);
                fclose(fp);
                return -1;
            }
            guide->steps = grown;
            cap = next;
        }
        guide->steps[guide->count++] = step;
    }
    if (ferror(fp)) {
        guide_free(guide);
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return 0;
}
