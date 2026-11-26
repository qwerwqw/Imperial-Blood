#include "game.h"
#include <stdio.h>

typedef struct {
    const char *name;
    const char *hint;
    const char *report;
} Quest;

static const Quest quests[QUEST_COUNT] = {
    [Q_ELDER]  = { "Talk to the elder",
                   "Go to the big house in the middle of the village and talk to the elder, Boromir Stonehelm.",
                   "" },
    [Q_MEET]   = { "Meet the villagers",
                   "Get to know the villagers and help them. Then come back to the elder.",
                   "Go back to the elder." },
    [Q_MAGE]   = { "Visit the mage",
                   "The elder sent you to the mage in the tower (north of the village) to learn magic.",
                   "" },
    [Q_TROLL]  = { "The cave troll",
                   "Kill the troll in the cave, in the south-east of the forest.",
                   "Tell the mage in the tower that the troll is dead." },
    [Q_HORSE]  = { "The lost horse",
                   "Find Duncan's missing mare somewhere in the forest.",
                   "Tell Duncan at the stables that his horse is safe." },
    [Q_HAMMER] = { "The smith's hammer",
                   "Find MC Anvil's hammer. It is somewhere in the south-east corner of the village.",
                   "Bring the hammer back to MC Anvil." },
    [Q_WOLVES] = { "Wolves in the forest",
                   "Kill 3 wolves in the forest for the innkeeper.",
                   "Tell the innkeeper, Sir Drinks-a-Lot, that the wolves are gone." }
};

void quest_update(GameState *gs)
{
    if (gs->quest[Q_HORSE] == QS_ACTIVE && gs->flags[FLAG_HORSE_FOUND])
        gs->quest[Q_HORSE] = QS_READY;
    if (gs->quest[Q_HAMMER] == QS_ACTIVE && gs->inv[ITEM_HAMMER] > 0)
        gs->quest[Q_HAMMER] = QS_READY;
    if (gs->quest[Q_WOLVES] == QS_ACTIVE && gs->wolves_killed >= 3)
        gs->quest[Q_WOLVES] = QS_READY;
    if (gs->quest[Q_TROLL] == QS_ACTIVE && gs->flags[FLAG_TROLL_DEAD])
        gs->quest[Q_TROLL] = QS_READY;
}

void quest_give(GameState *gs, int q)
{
    gs->quest[q] = QS_ACTIVE;

    ui_clear();
    printf("\n  " C_YELLOW C_BOLD "NEW QUEST: %s" C_RESET "\n\n  %s\n", quests[q].name, quests[q].hint);
    ui_pressAnykey();

    quest_update(gs);
}

void quest_complete(GameState *gs, int q, int gold)
{
    gs->quest[q] = QS_DONE;
    gs->hero.gold += gold;

    ui_clear();
    printf("\n  " C_GREEN C_BOLD "QUEST COMPLETE: %s" C_RESET "\n", quests[q].name);
    if (gold > 0)
        printf("\n  Reward: " C_YELLOW "%d gold" C_RESET "\n", gold);
    ui_pressAnykey();
}

int quests_helped(const GameState *gs)
{
    int n = 0;
    if (gs->quest[Q_HORSE]  >= QS_READY) n++;
    if (gs->quest[Q_HAMMER] >= QS_READY) n++;
    if (gs->quest[Q_WOLVES] >= QS_READY) n++;
    return n;
}

void screen_quests(const GameState *gs)
{
    int any = 0;

    ui_clear();
    printf("\n  " C_BOLD "QUEST LOG" C_RESET "\n\n");

    for (int q = 0; q < QUEST_COUNT; q++) {
        if (gs->quest[q] == QS_ACTIVE) {
            any = 1;
            printf("  " C_YELLOW "* %s" C_RESET "\n    %s\n", quests[q].name, quests[q].hint);
            if (q == Q_WOLVES)
                printf("    Wolves killed: %d/3\n", gs->wolves_killed > 3 ? 3 : gs->wolves_killed);
            if (q == Q_MEET) {
                int total;
                int met = world_count_met(gs, &total);
                printf("    Villagers met: %d/%d\n", met, total);
            }
            printf("\n");
        } else if (gs->quest[q] == QS_READY) {
            any = 1;
            printf("  " C_GREEN "* %s (done!)" C_RESET "\n    %s\n\n", quests[q].name, quests[q].report);
        }
    }
    if (!any) printf("  No active quests.\n\n");

    printf(C_GRAY "  Completed:" C_RESET);
    int done = 0;
    for (int q = 0; q < QUEST_COUNT; q++) {
        if (gs->quest[q] == QS_DONE) {
            printf("\n    - %s", quests[q].name);
            done = 1;
        }
    }
    if (!done) printf(" none");
    printf("\n");

    ui_pressAnykey();
}
