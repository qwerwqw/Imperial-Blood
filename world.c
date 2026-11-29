#include "game.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define VIEW_W 40
#define VIEW_H 20


static const char *village_rows[] = {
    "#############################################################",
    "#                                                           #",
    "#   ########          ###############      #####            #",
    "#   # L    #          #-------------#     #  R  #           #",
    "#   ###### #          #=============#     #     #           #",
    "#         :           #-------------#      ## ##      ..::::>",
    "#          :....      #######^#######             ..:::     #",
    "#               :.         ! :                 .:::         #",
    "#  ###########    :..        :.             .::::           #",
    "#  # JS    O #       :.       :      .::..:::     ########  #",
    "#  # MA    L #         :::    :.  ..:        :....       #  #",
    "#  #         #            ::::::::                #   D  #  #",
    "#  #         #            .::   : !             ! #      #  #",
    "#  #S        #!        ..::   ## #######          ## #####  #",
    "#  #          :::::::::::    #          #             H  #  #",
    "#  #######_###        .:     #       B  #         -------#  #",
    "#  #         #        :      #          #            H   #  #",
    "#  #         #        :       ##########          -------#  #",
    "#  ###########     ...:. ...                       H     #  #",
    "#            .....:     :   :.....                -------#  #",
    "#    F   ...:           :         :..                 H  #  #",
    "#       :  !     ###    :           :             -------#  #",
    "#     ## #####  M  #   # ##      ### ###                 #  #",
    "#     #   L  #  #  #   #  #####  #   B #          -------#  #",
    "#     ##############   #   B  #  #######           H     #  #",
    "#                      ########                  #########  #",
    "#                                                          *#",
    "########v####################################################"
};

static const char *tower_rows[] = {
    "#########################",
    "#____|   |_____|   |____#",
    "#                       #",
    "#____      ...      ____#",
    "#____|    .   .    |____#",
    "#         . M .         #",
    "#____     .   .         #",
    "#____|     ...          #",
    "#                       #",
    "#                       #",
    "############^############"
};

static const char *forest_rows[] = {
    "#############################################",
    "#   ^  ^^^^  W     ^  ^^^         ^^  ||    #",
    "#  ^^^  ||    ^^  ^^^    ^     ^    W    ^  #",
    "#   |        ^^^^  |   ^      ^^^    ^      #",
    "#       ^^    ||       ^^      |    ^^      >",
    "<    ^    ^           ^^^          ^^^^  ^  #",
    "#   ^^^  ^^^      ^^   |    ^      ^^^^  ^^ #",
    "#   ^^^   |   ^^^  ^^     W^^^ H^   ||  ^^  #",
    "#    |       ^^  ^          |   ^^          #",
    "########################################v####"
};

static const char *meadow_rows[] = {
    "^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^",
    "^^^^^^                      ^^^^^^^^",
    "^^^^                           ^^^^^",
    "^^                              ^^^^",
    "^^          ~~~~~~~            ^^^^^",
    "^^         ~~~~~~~~~           ^^^^^",
    "<           ~~~~~~~            ^^^^^",
    "^^             L   L            ^^^^",
    "^^            L L               ^^^^",
    "^^             LL               ^^^^",
    "^^^^                         ^^^^^^^",
    "^^^^^^^                   ^^^^^^^^^^",
    "^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^"
};

static const char *cave_rows[] = {
    "#############^######################",
    "##########       ###################",
    "########         ###################",
    "######             #################",
    "#####     ###        ###############",
    "####     #####         #############",
    "###      #####            ##########",
    "###                 T     ##########",
    "###     #######           ##########",
    "####    #######          ###########",
    "#####                    ###########",
    "######                  ############",
    "####################################"
};

enum { MAP_VILLAGE, MAP_TOWER, MAP_FOREST, MAP_MEADOW, MAP_CAVE };

typedef struct {
    const char *name;
    const char **rows;
    int w, h;
} Map;

static Map maps[MAP_COUNT] = {
    { "Village", village_rows, 0, sizeof(village_rows) / sizeof(village_rows[0]) },
    { "Tower",   tower_rows,   0, sizeof(tower_rows)   / sizeof(tower_rows[0])   },
    { "Forest",  forest_rows,  0, sizeof(forest_rows)  / sizeof(forest_rows[0])  },
    { "Meadow",  meadow_rows,  0, sizeof(meadow_rows)  / sizeof(meadow_rows[0])  },
    { "Cave",    cave_rows,    0, sizeof(cave_rows)    / sizeof(cave_rows[0])    }
};


typedef struct {
    int map, x, y;
    int to_map, to_x, to_y;
} Exit;

static const Exit exits[] = {
    { MAP_VILLAGE, 60,  5,   MAP_FOREST,   1, 5 },
    { MAP_FOREST,   0,  5,   MAP_VILLAGE, 59, 5 },
    { MAP_FOREST,  44,  4,   MAP_MEADOW,   1, 6 },
    { MAP_MEADOW,   0,  6,   MAP_FOREST,  43, 4 },
    { MAP_VILLAGE, 29,  6,   MAP_TOWER,   12, 9 },
    { MAP_TOWER,   12, 10,   MAP_VILLAGE, 29, 7 },
    { MAP_FOREST,  40,  9,   MAP_CAVE,    13, 1 },
    { MAP_CAVE,    13,  0,   MAP_FOREST,  40, 8 }
};

#define EXIT_COUNT (int)(sizeof(exits) / sizeof(exits[0]))


typedef struct {
    int map, x, y;
    int type, id;
    const char *name;
    const char *text;
} Object;

static const Object objects[] = {
    { MAP_VILLAGE,  6,  3, OBJ_NPC, NPC_LIRA,       "Lira, Herbalist", NULL },
    { MAP_VILLAGE, 45,  3, OBJ_NPC, NPC_ROUNDY,     "Roundy McRoundface",
      "In front of you stands the roundest house you have ever seen: a perfect drum of timber with no corners at all. Beside it a red-cheeked, very round man puffs out his chest as if he built it himself." },
    { MAP_VILLAGE,  5,  9, OBJ_NPC, NPC_JENNY,      "Jolly Jenny",
      "A cheerful, round-faced woman balances a tray of steaming pies on one hand. Somehow, the tray does not fall." },
    { MAP_VILLAGE,  6,  9, OBJ_NPC, NPC_SAM,        "Silent Sam",
      "In the corner of the inn sits a man so still that you take him for part of the furniture. Only a faint twitch of his eyebrow proves he is alive." },
    { MAP_VILLAGE, 11,  9, OBJ_NPC, NPC_JACK,       "Old Jack",
      "An old man with a beard so long that he is sitting on it nods at you over a mug of something suspicious." },
    { MAP_VILLAGE,  5, 10, OBJ_NPC, NPC_MIKE,       "Main Character Mike",
      "A young man poses dramatically in the corner of the inn, one boot on a chair, staring at nothing in particular as if a painter were watching." },
    { MAP_VILLAGE,  6, 10, OBJ_NPC, NPC_ABRA,       "Abra Kadabruh",
      "A man in a purple robe covered in faded stars, three sizes too big for him, sways gently beside a table. A coin is stuck in the brim of his pointed hat." },
    { MAP_VILLAGE, 11, 10, OBJ_NPC, NPC_LUKE,       "Lucky Luke",
      "A lanky man in a wide-brimmed hat flips a coin again and again. Every time, it lands on its edge. He seems unimpressed." },
    { MAP_VILLAGE,  4, 13, OBJ_NPC, NPC_INNKEEPER,  "Sir Drinks-a-Lot, Innkeeper",
      "Behind a wide wooden counter stands a barrel-chested man polishing the same mug for what looks like hours. The mug is already spotless. A tag on his apron reads: SIR DRINKS-A-LOT." },
    { MAP_VILLAGE, 54, 11, OBJ_NPC, NPC_STABLEHAND, "Duncan, Stablehand",
      "A stooped old man with straw in his hair leans on a pitchfork the way other men lean on a cane. He watches the horses with the tired eyes of someone who loves them." },
    { MAP_VILLAGE, 54, 14, OBJ_NPC, NPC_HORSE,      "Horse", NULL },
    { MAP_VILLAGE, 53, 16, OBJ_NPC, NPC_HORSE,      "Horse", NULL },
    { MAP_VILLAGE, 51, 18, OBJ_NPC, NPC_HORSE,      "Horse", NULL },
    { MAP_VILLAGE, 54, 20, OBJ_NPC, NPC_HORSE,      "Horse", NULL },
    { MAP_VILLAGE, 51, 24, OBJ_NPC, NPC_HORSE,      "Horse", NULL },
    { MAP_VILLAGE, 37, 15, OBJ_NPC, NPC_ELDER,      "Boromir Stonehelm, Elder",
      "The largest room in the village. A heavy oak table, maps pinned to the walls, a fire crackling in the hearth. At the table sits a broad man with a grey beard, a stubborn jaw and a bald head as round and shiny as a helmet. His stern look is softened by tired, kind eyes." },
    { MAP_VILLAGE, 37, 23, OBJ_NPC, NPC_BARGAIN_BOB, "Bargain Bob",
      "A cheerful man in a coat with far too many pockets stands behind a counter heaped with bits and pieces: boots, bandages, a single wooden spoon, a jar of something." },
    { MAP_VILLAGE, 27, 24, OBJ_NPC, NPC_BROKEN_BOB, "Broken Bob",
      "A man with a bent sign under his arm and the weary face of someone who has explained the same thing a thousand times stands in the doorway of a very much not-a-shop." },
    { MAP_VILLAGE,  5, 20, OBJ_NPC, NPC_SISTER,     "Forgi B",
      "A girl with soot on her nose is sorting nails by size, with the deep concentration of a person who has nothing better to do." },
    { MAP_VILLAGE, 16, 22, OBJ_NPC, NPC_SMITH,      "MC Anvil, Blacksmith",
      "The forge roars. In front of it stands a huge man in a leather apron with a necklace of horseshoes around his neck. He nods his head to a rhythm only he can hear while his hammer comes down exactly in time." },
    { MAP_VILLAGE, 10, 23, OBJ_NPC, NPC_BROTHER,    "Lil Hummer",
      "A small boy swings a toy hammer at a toy anvil. He has the very serious face of someone who plans to be famous." },


    { MAP_VILLAGE, 27,  7, OBJ_SIGN, 0, "Sign",
      "A tall tower of weathered grey stone rises in front of you, its crooked roof tiled in strange patterns. Faint coloured lights flicker behind the narrow windows. A small plaque by the door reads: WIZARD'S TOWER. Knock first. Then duck." },
    { MAP_VILLAGE, 34, 12, OBJ_SIGN, 0, "Sign",
      "A broad timber house with a heavy oak door, the biggest in the village. Smoke curls from the chimney. A carved plate reads: ELDER'S HOUSE. Boromir Stonehelm. Please wipe your boots." },
    { MAP_VILLAGE, 48, 12, OBJ_SIGN, 0, "Sign",
      "A long fenced paddock stretches ahead, smelling of hay and horses. A hand-painted sign says: STABLES. Do not feed the horses. Do not tell Duncan you fed the horses." },
    { MAP_VILLAGE, 14, 13, OBJ_SIGN, 0, "Sign",
      "A wooden sign swings above the door of a warm, noisy house. It reads: THE RUSTY TANKARD INN. Food, drink and bad singing." },
    { MAP_VILLAGE, 11, 21, OBJ_SIGN, 0, "Sign",
      "Black soot covers the walls and the air rings with hammer blows. A sign nailed to a post says: SMITHY. Weapons, armor and sharp opinions." },
    { MAP_VILLAGE, 59, 26, OBJ_ITEM, ITEM_HAMMER, "Smith's Hammer",
      "Something glints in the grass by the wall. You push the weeds aside and find a heavy blacksmith's hammer, with a tiny anvil burned into the handle." },


    { MAP_TOWER, 12, 5, OBJ_NPC, NPC_MAGE, "The Mage",
      "As you enter the room, you notice a short man in a black cloak and an enormous pointed hat. Objects float in the air all around him: books, candle stubs, a teapot, a single sock. He is searching for something very stubbornly, muttering and pushing the floating things aside. Suddenly he stops, and slowly turns his eyes to you." },


    { MAP_FOREST, 13, 1, OBJ_ENEMY, ENEMY_WOLF, "Wolf",
      "A grey wolf steps out from behind a tree, lips pulled back from its teeth. Its yellow eyes never leave you." },
    { MAP_FOREST, 26, 7, OBJ_ENEMY, ENEMY_WOLF, "Wolf",
      "A grey wolf steps out from behind a tree, lips pulled back from its teeth. Its yellow eyes never leave you." },
    { MAP_FOREST, 36, 2, OBJ_ENEMY, ENEMY_WOLF, "Wolf",
      "A grey wolf steps out from behind a tree, lips pulled back from its teeth. Its yellow eyes never leave you." },
    { MAP_FOREST, 31, 7, OBJ_NPC, NPC_LOST_HORSE, "Daisy, the mare",
      "Among the trees stands a chestnut mare with a torn rope trailing from her halter. She lifts her head and looks at you." },


    { MAP_MEADOW, 15, 7, OBJ_ENEMY, ENEMY_LEGION, "Legionnaire", NULL },
    { MAP_MEADOW, 19, 7, OBJ_ENEMY, ENEMY_LEGION, "Legionnaire", NULL },
    { MAP_MEADOW, 14, 8, OBJ_ENEMY, ENEMY_LEGION, "Legionnaire", NULL },
    { MAP_MEADOW, 16, 8, OBJ_ENEMY, ENEMY_LEGION, "Legionnaire", NULL },
    { MAP_MEADOW, 15, 9, OBJ_ENEMY, ENEMY_LEGION, "Legionnaire", NULL },
    { MAP_MEADOW, 16, 9, OBJ_ENEMY, ENEMY_LEGION, "Legionnaire", NULL },


    { MAP_CAVE, 20, 7, OBJ_ENEMY, ENEMY_TROLL, "Cave Troll",
      "The cave opens into a huge, damp chamber. In the middle, sprawled on a heap of gnawed bones, lies a hill of grey-green flesh. The hill opens one eye. Then the other. It rises, and it keeps rising." }
};

#define OBJ_COUNT (int)(sizeof(objects) / sizeof(objects[0]))


static int find_obj(int map, int x, int y)
{
    for (int i = 0; i < OBJ_COUNT; i++) {
        if (objects[i].map == map && objects[i].x == x && objects[i].y == y)
            return i;
    }
    return -1;
}

static int find_exit(int map, int x, int y)
{
    for (int i = 0; i < EXIT_COUNT; i++) {
        if (exits[i].map == map && exits[i].x == x && exits[i].y == y)
            return i;
    }
    return -1;
}

static int is_blocked(char t)
{
    if (t == '#') return 1;
    if (t == '^') return 1;
    if (t == '-') return 1;
    if (t == '|') return 1;
    if (t == '~') return 1;
    return 0;
}


static int is_object_char(char t)
{
    return isupper((unsigned char)t) || t == '!' || t == '*';
}


static void maps_init(void)
{
    for (int m = 0; m < MAP_COUNT; m++) {
        maps[m].w = (int)strlen(maps[m].rows[0]);
        for (int y = 0; y < maps[m].h; y++) {
            if ((int)strlen(maps[m].rows[y]) != maps[m].w) {
                printf("ERROR: map '%s', row %d has a different length!\n", maps[m].name, y);
                ui_pressAnykey();
            }
        }
    }
}


int world_state_valid(const GameState *gs)
{
    maps_init();
    if (gs->map_id < 0 || gs->map_id >= MAP_COUNT) return 0;
    const Map *m = &maps[gs->map_id];
    return gs->px >= 0 && gs->px < m->w && gs->py >= 0 && gs->py < m->h;
}


int world_count_met(const GameState *gs, int *total)
{
    int met = 0;
    int all = 0;
    for (int i = 0; i < OBJ_COUNT; i++) {
        if (objects[i].type == OBJ_NPC && objects[i].map == MAP_VILLAGE &&
            objects[i].id != NPC_HORSE && objects[i].id != NPC_LIRA) {
            all++;
            if (gs->talked[i]) met++;
        }
    }
    if (total) *total = all;
    return met;
}


static void draw_world(const GameState *gs, const char *msg)
{
    const Map *m = &maps[gs->map_id];

    int left = gs->px - VIEW_W / 2;
    int top  = gs->py - VIEW_H / 2;
    if (left > m->w - VIEW_W) left = m->w - VIEW_W;
    if (top  > m->h - VIEW_H) top  = m->h - VIEW_H;
    if (left < 0) left = 0;
    if (top  < 0) top  = 0;

    printf("\033[H");
    printf("\n  " C_BOLD "%s" C_RESET "\033[K\n\033[K\n", m->name);

    for (int y = top; y < top + VIEW_H && y < m->h; y++) {
        printf("  ");
        for (int x = left; x < left + VIEW_W && x < m->w; x++) {
            char t = m->rows[y][x];
            int o = -1;
            if (is_object_char(t)) o = find_obj(gs->map_id, x, y);

            if (x == gs->px && y == gs->py)
                printf(C_YELLOW C_BOLD "@ " C_RESET);
            else if (o >= 0 && gs->gone[o])
                printf("  ");
            else if (find_exit(gs->map_id, x, y) >= 0 || t == 'v')
                printf(C_RED "%c " C_RESET, t);
            else if (t == ' ')
                printf("  ");
            else if (t == '#')
                printf("# ");
            else if (t == '^' || t == '|')
                printf(C_GREEN "%c " C_RESET, t);
            else if (t == '.' || t == ':' || t == '-' || t == '=' || t == '_' || t == '~')
                printf(C_GRAY "%c " C_RESET, t);
            else if (o >= 0 && objects[o].type == OBJ_ENEMY)
                printf(C_RED C_BOLD "%c " C_RESET, t);
            else if (o >= 0 && (objects[o].type == OBJ_SIGN || objects[o].type == OBJ_ITEM))
                printf(C_YELLOW C_BOLD "%c " C_RESET, t);
            else
                printf(C_CYAN C_BOLD "%c " C_RESET, t);
        }
        printf("\033[K\n");
    }

    printf("\033[K\n");
    printf("  %s   Level %d (%d/100 XP)   HP %d/%d   Mana %d/%d   Gold %d   (x=%d y=%d)\033[K\n",
           gs->hero.name, gs->hero.level, gs->hero.xp,
           gs->hero.hp, gs->hero.max_hp,
           gs->hero.mana, gs->hero.max_mana, gs->hero.gold, gs->px, gs->py);
    printf("\033[K\n");
    printf(C_GRAY "  WASD - move   I - inventory   J - quests   P - save   Q - quit" C_RESET "\033[K\n");
    printf("  " C_YELLOW "%s" C_RESET "\033[K\n", msg);
    printf("\033[J");
    fflush(stdout);
}


static void respawn(GameState *gs)
{
    narrate("Everything goes dark. When you open your eyes again, you are lying in Lira's house, and the smell of herbs is back. Someone dragged you home. You will need to be more careful.");
    gs->map_id = MAP_VILLAGE;
    gs->px = 7;
    gs->py = 3;
    gs->hero.hp = gs->hero.max_hp / 2;
    if (gs->hero.hp < 1) gs->hero.hp = 1;
}

static void fight_object(GameState *gs, int o)
{
    const Object *ob = &objects[o];

    if (ob->text != NULL && !gs->talked[o]) {
        narrate(ob->text);
        gs->talked[o] = 1;
    }
    if (ob->id == ENEMY_LEGION && !gs->flags[FLAG_LEGION_DONE]) {
        scene_legion(gs);
    }

    int result = battle(gs, ob->id, maps[gs->map_id].name);

    if (result == BATTLE_WON) {
        gs->gone[o] = 1;
        if (ob->id == ENEMY_WOLF)  gs->wolves_killed++;
        if (ob->id == ENEMY_TROLL) gs->flags[FLAG_TROLL_DEAD] = 1;
        if (ob->id == ENEMY_LEGION) {
            for (int i = 0; i < OBJ_COUNT; i++) {
                if (objects[i].type == OBJ_ENEMY && objects[i].id == ENEMY_LEGION)
                    gs->gone[i] = 1;
            }
        }
        quest_update(gs);
    } else if (result == BATTLE_LOST) {
        respawn(gs);
    }
}

static void interact(GameState *gs, int o, int nx, int ny, char *msg)
{
    const Object *ob = &objects[o];

    if (ob->type == OBJ_SIGN) {
        narrate(ob->text);
    } else if (ob->type == OBJ_ITEM) {
        narrate(ob->text);
        gs->inv[ob->id]++;
        gs->gone[o] = 1;
        gs->px = nx;
        gs->py = ny;
        snprintf(msg, 96, "You picked up: %s", item_name(ob->id));
        quest_update(gs);
    } else if (ob->type == OBJ_NPC) {
        if (ob->text != NULL && !gs->talked[o]) {
            narrate(ob->text);
        }
        gs->talked[o] = 1;
        npc_talk(gs, o, ob->id, ob->name);
        quest_update(gs);
    } else if (ob->type == OBJ_ENEMY) {
        fight_object(gs, o);
    }
}


void world_run(GameState *gs)
{
    char msg[96] = "";
    //int steps = 0;

    maps_init();
    ui_clear();

    for (;;) {
        draw_world(gs, msg);
        msg[0] = '\0';

        int k = tolower(ui_getkey());
        int dx = 0, dy = 0;

        if (k == 'w') dy = -1;
        else if (k == 's') dy = 1;
        else if (k == 'a') dx = -1;
        else if (k == 'd') dx = 1;
        else if (k == 'q') return;
        else if (k == 'i') {
            screen_inventory(gs);
            ui_clear();
            continue;
        }
        else if (k == 'j') {
            screen_quests(gs);
            ui_clear();
            continue;
        }
        else if (k == 'p') {
            if (save_game(gs) == 0) strcpy(msg, "Game saved.");
            else strcpy(msg, "Error saving game!");
            continue;
        }
        else continue;

        const Map *m = &maps[gs->map_id];
        int nx = gs->px + dx;
        int ny = gs->py + dy;

        if (nx < 0 || nx >= m->w || ny < 0 || ny >= m->h) continue;

        char t = m->rows[ny][nx];

        int e = find_exit(gs->map_id, nx, ny);
        if (e >= 0) {
            gs->map_id = exits[e].to_map;
            gs->px = exits[e].to_x;
            gs->py = exits[e].to_y;
            ui_clear();
            continue;
        }

        if (is_object_char(t)) {
            int o = find_obj(gs->map_id, nx, ny);
            if (o < 0) continue;
            if (!gs->gone[o]) {
                interact(gs, o, nx, ny, msg);
                ui_clear();
                continue;
            }
        } else {
            if (is_blocked(t)) continue;
        }

        if (t == 'v' && gs->map_id == MAP_VILLAGE) {
            strcpy(msg, "The road south is closed for now.");
            continue;
        }

        gs->px = nx;
        gs->py = ny;

        //steps++;
        /*if (steps % 10 == 0 && gs->hero.mana < gs->hero.max_mana)
            gs->hero.mana++;*/
    }
}
