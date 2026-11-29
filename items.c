#include "game.h"
#include <stdio.h>
#include <string.h>


static const Item items[ITEM_COUNT] = {
    [ITEM_BREAD]         = { "Bread",          ITYPE_CONSUMABLE,   5,  8,  0, 0 },
    [ITEM_MEAT]          = { "Roast Meat",     ITYPE_CONSUMABLE,  12, 20,  0, 0 },
    [ITEM_FISH]          = { "Smoked Fish",    ITYPE_CONSUMABLE,   9, 14,  0, 0 },
    [ITEM_HEAL_POTION]   = { "Healing Potion", ITYPE_CONSUMABLE,  25, 40,  0, 0 },
    [ITEM_ALE]           = { "Ale",            ITYPE_CONSUMABLE,   6,  0,  8, 0 },
    [ITEM_MANA_POTION]   = { "Mana Potion",    ITYPE_CONSUMABLE,  20,  0, 25, 0 },
    [ITEM_BANDAGE]       = { "Bandage",        ITYPE_CONSUMABLE,  10, 15,  0, 0 },
    [ITEM_LUCKY_CHARM]   = { "Lucky Charm",    ITYPE_CONSUMABLE,  60,  0,  0, 1 },

    [ITEM_CLUB]          = { "Wooden Club",    ITYPE_WEAPON,      10,  0,  0, 1 },
    [ITEM_RUSTY_SWORD]   = { "Rusty Sword",    ITYPE_WEAPON,      25,  0,  0, 2 },
    [ITEM_IRON_SWORD]    = { "Iron Sword",     ITYPE_WEAPON,      60,  0,  0, 4 },
    [ITEM_STEEL_SWORD]   = { "Steel Sword",    ITYPE_WEAPON,     130,  0,  0, 7 },
    [ITEM_WAR_AXE]       = { "War Axe",        ITYPE_WEAPON,     200,  0,  0, 9 },

    [ITEM_LEATHER_VEST]  = { "Leather Vest",   ITYPE_ARMOR,       15,  0,  0, 1 },
    [ITEM_PADDED_JACKET] = { "Padded Jacket",  ITYPE_ARMOR,       30,  0,  0, 2 },
    [ITEM_CHAIN_SHIRT]   = { "Chain Shirt",    ITYPE_ARMOR,       70,  0,  0, 4 },
    [ITEM_IRON_PLATE]    = { "Iron Plate",     ITYPE_ARMOR,      140,  0,  0, 6 },
    [ITEM_KNIGHT_ARMOR]  = { "Knight Armor",   ITYPE_ARMOR,      220,  0,  0, 8 },

    [ITEM_HAMMER]        = { "Smith's Hammer", ITYPE_QUEST,        0,  0,  0, 0 }
};

const char *item_name(int id)
{
    return items[id].name;
}

int item_type(int id)
{
    return items[id].type;
}

int hero_atk(const GameState *gs)
{
    int a = gs->hero.atk;
    if (gs->weapon >= 0) a += items[gs->weapon].bonus;
    return a;
}

int hero_def(const GameState *gs)
{
    int d = gs->hero.def;
    if (gs->armor >= 0) d += items[gs->armor].bonus;
    return d;
}


int use_item(GameState *gs, int id, char *msg)
{
    const Item *it = &items[id];

    if (gs->inv[id] <= 0) {
        snprintf(msg, MSG_LEN, "You don't have that.");
        return 0;
    }

    if (it->type == ITYPE_CONSUMABLE) {
        gs->hero.hp += it->heal;
        if (gs->hero.hp > gs->hero.max_hp) gs->hero.hp = gs->hero.max_hp;
        gs->hero.mana += it->mana;
        if (gs->hero.mana > gs->hero.max_mana) gs->hero.mana = gs->hero.max_mana;
        if (id == ITEM_LUCKY_CHARM) gs->hero.luck += it->bonus;
        gs->inv[id]--;

        if (it->heal > 0)
            snprintf(msg, MSG_LEN, "You use %s: +%d HP.", it->name, it->heal);
        else if (it->mana > 0)
            snprintf(msg, MSG_LEN, "You use %s: +%d mana.", it->name, it->mana);
        else
            snprintf(msg, MSG_LEN, "You use %s: your luck grows!", it->name);
        return 1;
    }

    if (it->type == ITYPE_WEAPON) {
        gs->weapon = id;
        snprintf(msg, MSG_LEN, "You wield %s (+%d attack).", it->name, it->bonus);
        return 1;
    }

    if (it->type == ITYPE_ARMOR) {
        gs->armor = id;
        snprintf(msg, MSG_LEN, "You put on %s (+%d defense).", it->name, it->bonus);
        return 1;
    }

    snprintf(msg, MSG_LEN, "You can't use that.");
    return 0;
}

static void remove_one(GameState *gs, int id)
{
    gs->inv[id]--;
    if (gs->inv[id] <= 0) {
        if (gs->weapon == id) gs->weapon = -1;
        if (gs->armor == id) gs->armor = -1;
    }
}

static void effect_text(int id, char *buf)
{
    const Item *it = &items[id];

    if (it->type == ITYPE_WEAPON)
        snprintf(buf, 48, "weapon, +%d attack", it->bonus);
    else if (it->type == ITYPE_ARMOR)
        snprintf(buf, 48, "armor, +%d defense", it->bonus);
    else if (it->type == ITYPE_QUEST)
        snprintf(buf, 48, "quest item");
    else if (id == ITEM_LUCKY_CHARM)
        snprintf(buf, 48, "+%d luck", it->bonus);
    else if (it->heal > 0)
        snprintf(buf, 48, "+%d HP", it->heal);
    else
        snprintf(buf, 48, "+%d mana", it->mana);
}


void screen_inventory(GameState *gs)
{
    char msg[MSG_LEN] = "";

    for (;;) {
        int ids[ITEM_COUNT];
        char lines[ITEM_COUNT + 1][96];
        const char *opts[ITEM_COUNT + 1];
        int n = 0;

        for (int id = 0; id < ITEM_COUNT; id++) {
            if (gs->inv[id] > 0) {
                char fx[48];
                effect_text(id, fx);
                const char *mark = "";
                if (gs->weapon == id || gs->armor == id) mark = "  (equipped)";
                snprintf(lines[n], sizeof(lines[n]), "%s x%d  [%s]%s", items[id].name, gs->inv[id], fx, mark);
                opts[n] = lines[n];
                ids[n] = id;
                n++;
            }
        }
        opts[n] = "Back";

        ui_clear();
        printf("\n  " C_BOLD "INVENTORY" C_RESET "\n\n");
        printf("  Level %d   XP %d/100   Gold: " C_YELLOW "%d" C_RESET "   HP %d/%d   Mana %d/%d\n",
               gs->hero.level, gs->hero.xp, gs->hero.gold,
               gs->hero.hp, gs->hero.max_hp, gs->hero.mana, gs->hero.max_mana);
        printf("  Attack %d   Defense %d   Luck %d\n\n",
               hero_atk(gs), hero_def(gs), gs->hero.luck);
        if (n == 0) printf("  Your bag is empty.\n\n");
        printf("  " C_YELLOW "%s" C_RESET "\n\n", msg);

        int pick = ui_menu(opts, n + 1);
        if (pick == n) return;

        int id = ids[pick];
        printf("\n  %s:\n", items[id].name);
        const char *act[] = { "Use / equip", "Drop (it will be gone)", "Cancel" };
        int a = ui_menu(act, 3);

        if (a == 0) {
            use_item(gs, id, msg);
        } else if (a == 1) {
            if (items[id].type == ITYPE_QUEST) {
                snprintf(msg, sizeof(msg), "You'd better keep this.");
            } else {
                remove_one(gs, id);
                snprintf(msg, sizeof(msg), "You dropped %s.", items[id].name);
            }
        } else {
            msg[0] = '\0';
        }
    }
}


static int sell_price(int id)
{
    int p = items[id].price / 2;
    if (p < 1) p = 1;
    return p;
}

static void shop_buy(GameState *gs, const char *title, const int *stock, int n)
{
    char msg[MSG_LEN] = "";

    for (;;) {
        char lines[ITEM_COUNT + 1][96];
        const char *opts[ITEM_COUNT + 1];

        for (int i = 0; i < n; i++) {
            char fx[48];
            effect_text(stock[i], fx);
            snprintf(lines[i], sizeof(lines[i]), "%-15s %4d gold  [%s]",
                     items[stock[i]].name, items[stock[i]].price, fx);
            opts[i] = lines[i];
        }
        opts[n] = "Back";

        ui_clear();
        printf("\n  " C_BOLD "%s - BUY" C_RESET "   Gold: " C_YELLOW "%d" C_RESET "\n\n", title, gs->hero.gold);
        printf("  " C_YELLOW "%s" C_RESET "\n\n", msg);

        int pick = ui_menu(opts, n + 1);
        if (pick == n) return;

        int id = stock[pick];
        if (gs->hero.gold < items[id].price) {
            snprintf(msg, sizeof(msg), "Not enough gold!");
        } else {
            gs->hero.gold -= items[id].price;
            gs->inv[id]++;
            snprintf(msg, sizeof(msg), "You bought %s.", items[id].name);
        }
    }
}

static void shop_sell(GameState *gs, const char *title)
{
    char msg[MSG_LEN] = "";

    for (;;) {
        int ids[ITEM_COUNT];
        char lines[ITEM_COUNT + 1][96];
        const char *opts[ITEM_COUNT + 1];
        int n = 0;

        for (int id = 0; id < ITEM_COUNT; id++) {
            if (gs->inv[id] > 0 && items[id].type != ITYPE_QUEST) {
                snprintf(lines[n], sizeof(lines[n]), "%-15s x%d   sells for %d gold",
                         items[id].name, gs->inv[id], sell_price(id));
                opts[n] = lines[n];
                ids[n] = id;
                n++;
            }
        }
        opts[n] = "Back";

        ui_clear();
        printf("\n  " C_BOLD "%s - SELL" C_RESET "   Gold: " C_YELLOW "%d" C_RESET "\n\n", title, gs->hero.gold);
        if (n == 0) printf("  You have nothing to sell.\n\n");
        printf("  " C_YELLOW "%s" C_RESET "\n\n", msg);

        int pick = ui_menu(opts, n + 1);
        if (pick == n) return;

        int id = ids[pick];
        gs->hero.gold += sell_price(id);
        remove_one(gs, id);
        snprintf(msg, sizeof(msg), "You sold %s.", items[id].name);
    }
}

void shop(GameState *gs, const char *title, const int *stock, int n)
{
    for (;;) {
        ui_clear();
        printf("\n  " C_BOLD "%s" C_RESET "   Gold: " C_YELLOW "%d" C_RESET "\n\n", title, gs->hero.gold);
        const char *opts[] = { "Buy", "Sell", "Leave" };
        int pick = ui_menu(opts, 3);

        if (pick == 0) shop_buy(gs, title, stock, n);
        else if (pick == 1) shop_sell(gs, title);
        else return;
    }
}
