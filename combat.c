#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int calc_damage_normal(int atk, int def, int defending)
{
    int d = atk - def;
    if (d < 1) d = 1;
    if (defending) d = (d + 1) / 2;
    return d;
}

int calc_damage_critical(int atk, int def, int defending)
{
    int d = (atk - def) * 2;
    if (d < 1) d = 1;
    if (defending) d = (d + 1) / 2;
    return d;
}

int calc_damage(int atk, int luck, int def, int defending)
{
    if (rand() % 100 < luck*4) {
        return calc_damage_critical(atk, def, defending);
    } else {
        return calc_damage_normal(atk, def, defending);
    }
}

int calc_damage_risky(int atk, int luck, int def, int defending)
{
    if (rand() % 100 < 50) {
        int d = atk - def;
        d = (d * 3) / 2;
        if (rand() % 100 < luck*3) d *= 2;
        if (defending) d = (d + 1) / 2;
        if (d < 1) d = 0;
        return d;
    } else {
        return 0;
    }

}


typedef struct {
    const char *name;
    int cost;
    int damage;
    int heal;
    const char *first_use;
} Ability;

static const Ability abilities[ABILITY_COUNT] = {
    [ABIL_SPARK] = { "Spark", 3, 7, 0,
        "You thrust out your hand without thinking, and a small spark jumps from your fingers. "
        "Nobody taught you this. You don't know how you knew you could... but somehow "
        "your body remembers something your mind has forgotten." },
    [ABIL_MEND] = { "Mend", 4, 0, 10,
        "A soft warmth spreads from your palms over your wounds. "
        "You never learned this, yet it feels as natural as breathing. "
        "Somehow, you just knew you could do it." },
    [ABIL_FIRE_BOLT] = { "Fire Bolt", 7, 18, 0,
        "The mage's lesson wakes something inside you. Fire answers your call at once, "
        "like a word that was always on the tip of your tongue." },
    [ABIL_HEALING_LIGHT] = { "Healing Light", 8, 0, 28,
        "Golden light gathers in your hands. It does not burn, it mends. "
        "The mage was right: this was always inside you." },
    [ABIL_LIGHTNING] = { "Lightning", 12, 32, 0,
        "The air crackles. For a moment you feel the whole sky in your fingertips... "
        "and then you let it go." }
};

void learn_ability(GameState *gs, int id)
{
    if (gs->abilities[id] == 0) {
        gs->abilities[id] = 1;
    }
}


static const Enemy enemy_templates[] = {
    [ENEMY_WOLF]   = { "Wolf",         22, 22,  8, 1,  8, 20 },
    [ENEMY_TROLL]  = { "Cave Troll",   80, 80, 14, 4, 60, 60 },
    [ENEMY_LEGION] = { "Legionnaires", 55, 55, 11, 4, 30, 40 }
};

static int award_experience(GameState *gs, int xp)
{
    int levels_gained = 0;
    gs->hero.xp += xp;

    while (gs->hero.xp >= 100) {
        gs->hero.xp -= 100;
        gs->hero.level++;
        gs->hero.max_hp += 5;
        gs->hero.hp += 5;
        gs->hero.atk++;
        gs->hero.def++;
        gs->hero.max_mana += 2;
        gs->hero.mana += 2;
        levels_gained++;
    }

    return levels_gained;
}


static void draw_fight(const GameState *gs, const Enemy *e, const char *place, const char *msg)
{
    ui_clear();
    printf("\n  " C_BOLD "%s" C_RESET "\n\n", place);
    ui_bar(e->name, e->hp, e->max_hp, 30, C_RED);
    printf("\n\n");
    ui_bar(gs->hero.name, gs->hero.hp, gs->hero.max_hp, 30, C_GREEN);
    printf("\n");
    ui_bar("Mana", gs->hero.mana, gs->hero.max_mana, 30, C_CYAN);
    printf("\n\n  %s\n\n", msg);
}


static int fight_ability(GameState *gs, Enemy *e, char *msg, int size)
{
    const char *opts[ABILITY_COUNT + 1];
    char lines[ABILITY_COUNT + 1][64];
    int ids[ABILITY_COUNT];
    int n = 0;

    for (int id = 0; id < ABILITY_COUNT; id++) {
        if (gs->abilities[id] > 0) {
            snprintf(lines[n], sizeof(lines[n]), "%s (%d mana)", abilities[id].name, abilities[id].cost);
            opts[n] = lines[n];
            ids[n] = id;
            n++;
        }
    }
    opts[n] = "Back";

    printf("  Abilities:\n");
    int pick = ui_menu(opts, n + 1);
    if (pick == n) return 0;

    const Ability *a = &abilities[ids[pick]];
    if (gs->hero.mana < a->cost) {
        snprintf(msg, size, "Not enough mana!");
        return 0;
    }


    if (gs->abilities[ids[pick]] == 1) {
        narrate(a->first_use);
        gs->abilities[ids[pick]] = 2;
    }

    gs->hero.mana -= a->cost;
    if (a->damage > 0) {
        e->hp -= a->damage;
        snprintf(msg, size, "You cast %s: %d damage to %s.", a->name, a->damage, e->name);
    }
    if (a->heal > 0) {
        gs->hero.hp += a->heal;
        if (gs->hero.hp > gs->hero.max_hp) gs->hero.hp = gs->hero.max_hp;
        snprintf(msg, size, "You cast %s: you recover %d HP.", a->name, a->heal);
    }
    return 1;
}


static int fight_item(GameState *gs, char *msg, int size)
{
    const char *opts[ITEM_COUNT + 1];
    char lines[ITEM_COUNT + 1][64];
    int ids[ITEM_COUNT];
    int n = 0;

    for (int id = 0; id < ITEM_COUNT; id++) {
        if (gs->inv[id] > 0 && item_type(id) == ITYPE_CONSUMABLE) {
            snprintf(lines[n], sizeof(lines[n]), "%s x%d", item_name(id), gs->inv[id]);
            opts[n] = lines[n];
            ids[n] = id;
            n++;
        }
    }
    opts[n] = "Back";

    if (n == 0) {
        snprintf(msg, size, "You have nothing to use.");
        return 0;
    }

    printf("  Items:\n");
    int pick = ui_menu(opts, n + 1);
    if (pick == n) return 0;

    char result[MSG_LEN];
    use_item(gs, ids[pick], result);
    snprintf(msg, size, "%s", result);
    return 1;
}


int battle(GameState *gs, int enemy_id, const char *place)
{
    Enemy e = enemy_templates[enemy_id];
    char msg[256];
    snprintf(msg, sizeof(msg), "%s attacks!", e.name);

    for (;;) {
        draw_fight(gs, &e, place, msg);
        const char *opts[] = { "Attack", "Defend", "Risky Strike", "Abilities", "Items", "Flee" };
        int pick = ui_menu(opts, 6);

        int defending = 0;
        int acted = 1;
        msg[0] = '\0';

        if (pick == 0) {
            int d = calc_damage(hero_atk(gs), gs->hero.luck, e.def, 0);
            e.hp -= d;
            snprintf(msg, sizeof(msg), "You hit %s for %d damage.", e.name, d);
        } else if (pick == 1) {
            defending = 1;
            snprintf(msg, sizeof(msg), "You raise your guard.");
        } else if (pick == 2) {
            int d = calc_damage_risky(hero_atk(gs), gs->hero.luck, e.def, 0);
            if (d == 0) {
                snprintf(msg, sizeof(msg), "Your risky strike missed!");
            } else {
                e.hp -= d;
                snprintf(msg, sizeof(msg), "Risky strike! %d damage.", d);
            }
        } else if (pick == 3) {
            acted = fight_ability(gs, &e, msg, sizeof(msg));
        } else if (pick == 4) {
            acted = fight_item(gs, msg, sizeof(msg));
        } else {
            if (rand() % 100 < 50) {
                return BATTLE_FLED;
            }
            snprintf(msg, sizeof(msg), "You couldn't get away!");
        }

        if (!acted) continue;

        if (e.hp <= 0) {
            e.hp = 0;
            gs->hero.gold += e.gold;
            int levels_gained = award_experience(gs, e.xp);
            draw_fight(gs, &e, place, "");
            printf("  " C_GREEN "Victory!" C_RESET " You defeated %s and found %d gold.\n", e.name, e.gold);
            printf("  You gained %d XP. Progress: %d/100 XP.\n", e.xp, gs->hero.xp);
            if (levels_gained > 0) {
                printf("  " C_YELLOW "Level up!" C_RESET " You are now level %d. "
                       "Max HP +%d, Attack +%d, Defense +%d, Max Mana +%d.\n",
                       gs->hero.level, levels_gained * 5, levels_gained,
                       levels_gained, levels_gained * 2);
            }
            ui_pressAnykey();
            return BATTLE_WON;
        }

        int d = calc_damage_normal(e.atk, hero_def(gs), defending);
        gs->hero.hp -= d;
        size_t len = strlen(msg);
        snprintf(msg + len, sizeof(msg) - len, "  %s hits you for %d.", e.name, d);

        if (gs->hero.hp <= 0) {
            gs->hero.hp = 0;
            draw_fight(gs, &e, place, msg);
            printf("  " C_RED "You collapse..." C_RESET "\n");
            ui_pressAnykey();
            return BATTLE_LOST;
        }
    }
}
