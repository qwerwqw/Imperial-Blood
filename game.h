#ifndef GAME_H
#define GAME_H

#include <stdio.h>

#define C_RESET  "\033[0m"
#define C_RED    "\033[31m"
#define C_GREEN  "\033[32m"
#define C_YELLOW "\033[33m"
#define C_CYAN   "\033[36m"
#define C_GRAY   "\033[90m"
#define C_BOLD   "\033[1m"

#define MAX_OBJ   64
#define MAP_COUNT 5
#define MSG_LEN   128


typedef struct {
    char name[32];
    int hp, max_hp, atk, def, luck;
    int level, xp;
    int mana, max_mana;
    int gold;
} Character;

typedef struct {
    const char *name;
    int hp, max_hp, atk, def;
    int gold, xp;
} Enemy;


enum { ITYPE_CONSUMABLE, ITYPE_WEAPON, ITYPE_ARMOR, ITYPE_QUEST };

enum {
    ITEM_BREAD, ITEM_MEAT, ITEM_FISH, ITEM_HEAL_POTION, ITEM_ALE,
    ITEM_MANA_POTION, ITEM_BANDAGE, ITEM_LUCKY_CHARM,
    ITEM_CLUB, ITEM_RUSTY_SWORD, ITEM_IRON_SWORD, ITEM_STEEL_SWORD, ITEM_WAR_AXE,
    ITEM_LEATHER_VEST, ITEM_PADDED_JACKET, ITEM_CHAIN_SHIRT, ITEM_IRON_PLATE, ITEM_KNIGHT_ARMOR,
    ITEM_HAMMER,
    ITEM_COUNT
};

typedef struct {
    const char *name;
    int type;
    int price;
    int heal;
    int mana;
    int bonus;
} Item;


enum { ABIL_SPARK, ABIL_MEND, ABIL_FIRE_BOLT, ABIL_HEALING_LIGHT, ABIL_LIGHTNING, ABILITY_COUNT };


enum {
    Q_ELDER,
    Q_MEET,
    Q_MAGE,
    Q_TROLL,
    Q_HORSE,
    Q_HAMMER,
    Q_WOLVES,
    QUEST_COUNT
};

enum { QS_NONE, QS_ACTIVE, QS_READY, QS_DONE };


enum {
    FLAG_PROLOGUE_DONE,
    FLAG_ASKED_PLACE,
    FLAG_ASKED_WHO,
    FLAG_MAGIC_REVEALED,
    FLAG_LIRA_ENDING,
    FLAG_ELDER_ENDING,
    FLAG_KING_JOKE,
    FLAG_HORSE_FOUND,
    FLAG_TROLL_DEAD,
    FLAG_LEGION_DONE,
    FLAG_LEGION_SIDE,
    FLAG_COUNT
};


typedef struct {
    Character hero;
    int flags[FLAG_COUNT];
    int map_id;
    int px, py;
    int inv[ITEM_COUNT];
    int weapon, armor; /*надето номер -1 ничего)*/
    int abilities[ABILITY_COUNT]; /* 0-1-2*/
    int quest[QUEST_COUNT];
    int wolves_killed;
    char talked[MAX_OBJ];
    char gone[MAX_OBJ];
} GameState;


enum { OBJ_NPC, OBJ_SIGN, OBJ_ITEM, OBJ_ENEMY };

enum {
    NPC_LIRA, NPC_ELDER, NPC_ROUNDY, NPC_JENNY, NPC_SAM, NPC_JACK, NPC_MIKE, NPC_ABRA,
    NPC_LUKE, NPC_INNKEEPER, NPC_STABLEHAND, NPC_HORSE, NPC_LOST_HORSE, NPC_BARGAIN_BOB,
    NPC_BROKEN_BOB, NPC_SISTER, NPC_SMITH, NPC_BROTHER, NPC_MAGE
};

enum { ENEMY_WOLF, ENEMY_TROLL, ENEMY_LEGION };


enum { BATTLE_LOST, BATTLE_WON, BATTLE_FLED };



void ui_clear(void);
void ui_init(void);
void ui_shutdown(void);
void ui_pressAnykey(void);
int  ui_menu(const char *opts[], int n);
void ui_read_line(char *buf, int max);
void screen_ask_name(char *out, int max);
int  ui_getkey(void);
void ui_bar(const char *label, int cur, int max, int width, const char *color);
void ui_typewriter(const char *text, int delay_ms);

void say(const char *who, const char *text);
int  ask(const char *who, const char *text, const char *opts[], int n);
void narrate(const char *text);

int  calc_damage_normal(int atk, int def, int defending);
int  calc_damage_critical(int atk, int def, int defending);
int  calc_damage(int atk, int luck, int def, int defending);
int  calc_damage_risky(int atk, int luck, int def, int defending);
void learn_ability(GameState *gs, int id);
int  battle(GameState *gs, int enemy_id, const char *place);

const char *item_name(int id);
int  item_type(int id);
int  hero_atk(const GameState *gs);
int  hero_def(const GameState *gs);
int  use_item(GameState *gs, int id, char *msg);
void screen_inventory(GameState *gs);
void shop(GameState *gs, const char *title, const int *stock, int n);

void quest_give(GameState *gs, int q);
void quest_complete(GameState *gs, int q, int gold);
void quest_update(GameState *gs);
int  quests_helped(const GameState *gs);
void screen_quests(const GameState *gs);

void npc_talk(GameState *gs, int obj, int id, const char *name);
void scene_legion(GameState *gs);

void game_init(GameState *gs);
void story_prologue(GameState *gs);
void first_act(GameState *gs);

void world_run(GameState *gs);
int  world_state_valid(const GameState *gs);
int  world_count_met(const GameState *gs, int *total);

int save_game(const GameState *gs);
int load_game(GameState *gs);

#endif
