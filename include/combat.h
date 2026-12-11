#ifndef COMBAT_H
#define COMBAT_H

#include "kill.h"

/* CMaNGOS roll_chance_f percents (mangosd.conf DurabilityLossChance.*).
 * Damage and absorb are 0.5. Parry and block are 0.05.
 * A roll in [0, 100) loses one equipped point when the chance is greater. */
#define COMBAT_CHANCE_DAMAGE 0.5
#define COMBAT_CHANCE_ABSORB 0.5
#define COMBAT_CHANCE_PARRY 0.05
#define COMBAT_CHANCE_BLOCK 0.05

typedef enum CombatHit {
    COMBAT_HIT_DAMAGE = 0,
    COMBAT_HIT_ABSORB,
    COMBAT_HIT_PARRY,
    COMBAT_HIT_BLOCK
} CombatHit;

/* Food or drink. Amounts and cast time come from the caller. No spell id. */
typedef struct SpellRow {
    int health;
    int mana;
    double cast_seconds;
} SpellRow;

/* Junk is gray gear a full bag may sell. Quest items are never sold.
 * Hit rolls do not touch bag durability; the spirit healer does. */
typedef struct BagItem {
    int filled;
    int quest;
    int junk;
    int vendor_copper;
    int max_durability;
    int durability;
} BagItem;

#define COMBAT_BAG_SLOTS 16

typedef struct Combatant {
    int max_health;
    int health;
    int max_mana;
    int mana;
    int max_durability;
    int durability;
    int alive;
    int in_combat;
    int in_battleground;
    int bag_slots;
    BagItem bag[COMBAT_BAG_SLOTS];
    double seconds;
} Combatant;

void combatant_init(Combatant *c, int max_health, int max_mana, int max_durability);

/* 1 if this hit loses one durability point. */
int combat_durability_point(CombatHit hit, double roll);

/* Damage reduces health. Absorb, parry, and block do not.
 * A non-player kill outside a battleground removes 10 percent of maximum
 * equipped durability. The loss is of the maximum, not the remainder. */
void combat_take_hit(Combatant *c, CombatHit hit, int amount, double roll,
                     int killed_by_player);

/* One incoming swing per kill_seconds tick. Stops if the character dies.
 * Returns elapsed seconds, or -1. */
int combat_fight(Combatant *c, const Kill *kill, int incoming_damage, double roll);

/* Uses a food or drink spell only while alive and not in combat.
 * Returns 0 if used, -1 if skipped. */
int combat_use_consumable(Combatant *c, const SpellRow *spell);

/* Spirit resurrection: half of maximum health and mana, then 25 percent of
 * maximum durability from the equipped item and from items in bags.
 * Adds travel_seconds from the corpse to the graveyard. Returns 0, or -1. */
int combat_spirit_resurrect(Combatant *c, double x0, double y0,
                            double x1, double y1, double speed);

/* Stores an item. A full bag first sells the junk item with the lowest
 * vendor price. Quest items stay. Returns 0 if stored, -1 if no slot opened. */
int combat_bag_add(Combatant *c, const BagItem *item);

int combat_bag_junk_count(const Combatant *c);
int combat_bag_quest_count(const Combatant *c);

#endif
