#ifndef KILL_H
#define KILL_H

/* A kill is the mob name plus its place in the guide.
   Seconds are health divided by damage per second. No spell id. */
typedef struct Kill {
    const char *mob_name;
    int guide_order;
    int health;
    int damage_per_second;
} Kill;

/* Returns health / damage per second, or -1 if damage per second is not positive. */
int kill_seconds(const Kill *kill);

#endif
