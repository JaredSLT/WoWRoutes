#include "combat.h"
#include "travel.h"

#include <string.h>

static int slot_count(const Combatant *c)
{
    if (c->bag_slots < 0) {
        return 0;
    }
    if (c->bag_slots > COMBAT_BAG_SLOTS) {
        return COMBAT_BAG_SLOTS;
    }
    return c->bag_slots;
}

/* CMaNGOS DurabilityLoss: uint32(max * percent), at least 1 if max is positive. */
static void lose_percent(int *current, int maximum, int percent)
{
    int loss;

    if (current == NULL || maximum <= 0 || percent <= 0) {
        return;
    }
    loss = (maximum * percent) / 100;
    if (loss < 1) {
        loss = 1;
    }
    *current -= loss;
    if (*current < 0) {
        *current = 0;
    }
}

void combatant_init(Combatant *c, int max_health, int max_mana, int max_durability)
{
    if (c == NULL) {
        return;
    }
    memset(c, 0, sizeof *c);
    if (max_health < 0) {
        max_health = 0;
    }
    if (max_mana < 0) {
        max_mana = 0;
    }
    if (max_durability < 0) {
        max_durability = 0;
    }
    c->max_health = max_health;
    c->health = max_health;
    c->max_mana = max_mana;
    c->mana = max_mana;
    c->max_durability = max_durability;
    c->durability = max_durability;
    c->alive = max_health > 0;
    c->bag_slots = 1;
}

int combat_durability_point(CombatHit hit, double roll)
{
    double chance;

    switch (hit) {
    case COMBAT_HIT_DAMAGE:
        chance = COMBAT_CHANCE_DAMAGE;
        break;
    case COMBAT_HIT_ABSORB:
        chance = COMBAT_CHANCE_ABSORB;
        break;
    case COMBAT_HIT_PARRY:
        chance = COMBAT_CHANCE_PARRY;
        break;
    case COMBAT_HIT_BLOCK:
        chance = COMBAT_CHANCE_BLOCK;
        break;
    default:
        return 0;
    }
    return chance > roll;
}

void combat_take_hit(Combatant *c, CombatHit hit, int amount, double roll,
                     int killed_by_player)
{
    if (c == NULL || !c->alive) {
        return;
    }
    c->in_combat = 1;
    if (hit == COMBAT_HIT_DAMAGE && amount > 0) {
        if (amount >= c->health) {
            c->health = 0;
        } else {
            c->health -= amount;
        }
    }
    if (combat_durability_point(hit, roll) && c->durability > 0) {
        c->durability -= 1;
    }
    if (c->health > 0) {
        return;
    }
    c->health = 0;
    c->alive = 0;
    c->in_combat = 0;
    if (!killed_by_player && !c->in_battleground) {
        lose_percent(&c->durability, c->max_durability, 10);
    }
}

int combat_fight(Combatant *c, const Kill *kill, int incoming_damage, double roll)
{
    int swings;
    int i;
    int elapsed = 0;

    if (c == NULL || !c->alive) {
        return -1;
    }
    swings = kill_seconds(kill);
    if (swings < 0) {
        return -1;
    }
    if (incoming_damage < 0) {
        incoming_damage = 0;
    }
    c->in_combat = 1;
    for (i = 0; i < swings; i++) {
        combat_take_hit(c, COMBAT_HIT_DAMAGE, incoming_damage, roll, 0);
        elapsed++;
        c->seconds += 1.0;
        if (!c->alive) {
            break;
        }
    }
    if (c->alive) {
        c->in_combat = 0;
    }
    return elapsed;
}

int combat_use_consumable(Combatant *c, const SpellRow *spell)
{
    if (c == NULL || spell == NULL || !c->alive || c->in_combat) {
        return -1;
    }
    if (spell->health <= 0 && spell->mana <= 0) {
        return -1;
    }
    if (spell->health > 0) {
        c->health += spell->health;
        if (c->health > c->max_health) {
            c->health = c->max_health;
        }
    }
    if (spell->mana > 0) {
        c->mana += spell->mana;
        if (c->mana > c->max_mana) {
            c->mana = c->max_mana;
        }
    }
    if (spell->cast_seconds > 0.0) {
        c->seconds += spell->cast_seconds;
    }
    return 0;
}

int combat_spirit_resurrect(Combatant *c, double x0, double y0,
                            double x1, double y1, double speed)
{
    int i;
    int n;

    if (c == NULL || c->alive || speed <= 0.0) {
        return -1;
    }
    lose_percent(&c->durability, c->max_durability, 25);
    n = slot_count(c);
    for (i = 0; i < n; i++) {
        if (!c->bag[i].filled) {
            continue;
        }
        lose_percent(&c->bag[i].durability, c->bag[i].max_durability, 25);
    }
    c->health = c->max_health / 2;
    c->mana = c->max_mana / 2;
    c->alive = 1;
    c->in_combat = 0;
    c->seconds += travel_seconds(x0, y0, x1, y1, speed);
    return 0;
}

static int sell_lowest_junk(Combatant *c)
{
    int i;
    int n;
    int best = -1;

    n = slot_count(c);
    for (i = 0; i < n; i++) {
        if (!c->bag[i].filled || !c->bag[i].junk || c->bag[i].quest) {
            continue;
        }
        if (best < 0 || c->bag[i].vendor_copper < c->bag[best].vendor_copper) {
            best = i;
        }
    }
    if (best < 0) {
        return -1;
    }
    memset(&c->bag[best], 0, sizeof c->bag[best]);
    return 0;
}

int combat_bag_add(Combatant *c, const BagItem *item)
{
    int i;
    int n;
    int slot = -1;

    if (c == NULL || item == NULL) {
        return -1;
    }
    n = slot_count(c);
    for (i = 0; i < n; i++) {
        if (!c->bag[i].filled) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (sell_lowest_junk(c) != 0) {
            return -1;
        }
        for (i = 0; i < n; i++) {
            if (!c->bag[i].filled) {
                slot = i;
                break;
            }
        }
    }
    if (slot < 0) {
        return -1;
    }
    c->bag[slot] = *item;
    c->bag[slot].filled = 1;
    return 0;
}

static int count_kind(const Combatant *c, int junk)
{
    int i;
    int n;
    int count = 0;

    if (c == NULL) {
        return 0;
    }
    n = slot_count(c);
    for (i = 0; i < n; i++) {
        if (!c->bag[i].filled) {
            continue;
        }
        if (junk) {
            if (c->bag[i].junk && !c->bag[i].quest) {
                count++;
            }
        } else if (c->bag[i].quest) {
            count++;
        }
    }
    return count;
}

int combat_bag_junk_count(const Combatant *c)
{
    return count_kind(c, 1);
}

int combat_bag_quest_count(const Combatant *c)
{
    return count_kind(c, 0);
}
