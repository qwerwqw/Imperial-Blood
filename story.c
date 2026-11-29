#include "game.h"
#include <stdio.h>
#include <string.h>

void game_init(GameState *gs)
{
    memset(gs, 0, sizeof(*gs));
    gs->hero.max_hp = gs->hero.hp = 40;
    gs->hero.atk = 9;
    gs->hero.def = 3;
    gs->hero.luck = 4;
    gs->hero.level = 1;
    gs->hero.gold = 25;
    gs->weapon = -1;
    gs->armor = -1;
    gs->map_id = 0;
    gs->px = 7;
    gs->py = 3;
}

static void draw_battle(const GameState *gs, const Enemy *e, const char *log, const char *location)
{
    ui_clear();
    printf(C_BOLD "%s" C_RESET, location);
    ui_bar(e->name, e->hp, e->max_hp, 30, C_RED);
    printf("\n\n");
    ui_bar(gs->hero.name, gs->hero.hp, gs->hero.max_hp, 30, C_GREEN);
    char buf[256];
    snprintf(buf, sizeof(buf), "\n\n  %s\n\n", log);
    ui_typewriter(buf, 30);
}

void story_prologue(GameState *gs)
{
    Enemy beast = {"Shadow Beast", 200, 200, 18, 8, 0, 0};
    char log[256] = "\n  " C_GRAY "This is a training battle, choose actions using the numbers" C_RESET "\n";

    ui_clear();
    printf(C_CYAN "Prologue:\n" C_RESET);
    ui_typewriter("\n  The imperial squad has been crossing the mountain pass for two days.\n", 40);
    ui_typewriter("  The report said: there is a village of mages somewhere near.\n", 40);
    ui_typewriter("  But the first thing on the road was something else...\n", 40);
    ui_pressAnykey();
    ui_clear();

    printf(C_CYAN "Prologue:\n" C_RESET);
    ui_typewriter("\n  A huge shadow comes out of the fog.\n", 30);

    char buf[256];
    snprintf(buf, sizeof(buf), "  " C_YELLOW "%s" C_RESET " draws a sword.\n", gs->hero.name);
    ui_typewriter(buf, 50);

    ui_pressAnykey();
    ui_clear();

    printf(C_CYAN "Prologue:\n\n" C_RESET);
    ui_typewriter("  Your squad is falling one by one. You're the only one left\n", 40);
    ui_typewriter("  You have no choice but to fight.\n", 40);
    ui_pressAnykey();

    for (int i = 1; i <= 3; i++)
    {
        draw_battle(gs, &beast, log, "THE IMPERIAL POST PASS\n\n");
        const char *opts[] = {"Attack", "Defend", "Risky Strike"};
        int pick = ui_menu(opts, 3);

        int defending = 0, dmg_out = 0;
        if (pick == 0)
            dmg_out = calc_damage(gs->hero.atk, gs->hero.luck, beast.def, 0);
        else if (pick == 1)
            defending = 1;
        else
            dmg_out = calc_damage_risky(gs->hero.atk, gs->hero.luck, beast.def, 0);
        beast.hp -= dmg_out;

        if (i < 3)
        {
            int dmg_in = calc_damage_normal(beast.atk, gs->hero.def, defending);
            gs->hero.hp -= dmg_in;
            snprintf(log, sizeof(log), "You dealt %d damage and received %d damage.", dmg_out, dmg_in);
        }
        else
        {
            gs->hero.hp = 0;
            snprintf(log, sizeof(log), "You dealt %d damage.", dmg_out);
            draw_battle(gs, &beast, C_RED "The enormous beast roared and charged forward.\n  The last thing you saw was a bloodied blade slipping from your hands. A heavy blow struck you squarely in the head.\n  Your consciousness began to fade, and with it, the last fragments of your thoughts vanished.\n\n" C_RESET,
                 "THE IMPERIAL POST PASS\n\n");
            ui_pressAnykey();

            ui_clear();
            ui_typewriter("  ...\n\n  ...\n\n  ...", 50);
            printf("\n");
            ui_pressAnykey();
        }
    }
}


void first_act(GameState *gs)
{
    narrate("You wake up slowly. A low ceiling of dark wooden beams, the smell of dried herbs and honey. Bundles of plants hang from every hook. Beside the bed a woman with a long grey-green braid is crushing leaves in a stone bowl. She notices your open eyes, and her tired face breaks into a smile.");

    for (;;) {
        const char *opts[] = {
            "Where am I?",
            "Who are you? And... who am I?",
            "What happened to me?"
        };
        int pick = ask("Lira, Herbalist", "You are awake at last. Three days you lay in a fever. How do you feel?", opts, 3);

        if (pick == 0) {
            gs->flags[FLAG_ASKED_PLACE] = 1;
            say("Lira, Herbalist", "This is the village of Quiet Brook. Goran found you at the edge of the forest, barely breathing. He carried you here on his back.");
        } else if (pick == 1) {
            gs->flags[FLAG_ASKED_WHO] = 1;
            say("Lira, Herbalist", "I am Lira, the village herbalist. Who you are... I don't know. In your things there was only a cloak with an imperial crest. We hid it. Around here, people are careful with the Empire.");
        } else {
            break;
        }
    }

    say("Lira, Herbalist", "Your wounds were too deep for any herbs. So I used magic. And it accepted you: it flows in you, though not all of it. You are a half-blood.");
    gs->flags[FLAG_MAGIC_REVEALED] = 1;

    const char *react[] = {
        "Magic?! In me?",
        "The Empire will destroy you all. I must leave.",
        "Thank you for saving me."
    };
    int r = ask("Lira, Herbalist", "Half-bloods are rare, but not unheard of. Do you understand what I am telling you?", react, 3);
    gs->flags[FLAG_LIRA_ENDING] = r;

    if (r == 0)
        say("Lira, Herbalist", "You'll understand the rest in time. For now, rest.");
    else if (r == 1)
        say("Lira, Herbalist", "You can barely stand. Go, if you want to. The door is open. But think about who dragged you out of that fever.");
    else
        say("Lira, Herbalist", "Don't thank me. Nobody gets left to die here.");

    say("Lira, Herbalist", "When you can walk, go and see the elder, Boromir Stonehelm. He lives in the big house in the middle of the village. He will want to hear your story.");
    quest_give(gs, Q_ELDER);

    
    narrate("As you lie there, you notice something strange. Deep in your chest there is a thin, warm current, like a second heartbeat. Mana. You did not have it a moment ago... or you did, and you have simply forgotten how it feels.");
    gs->hero.max_mana = 10;
    gs->hero.mana = 10;
    learn_ability(gs, ABIL_SPARK);
    learn_ability(gs, ABIL_MEND);

    gs->hero.hp = gs->hero.max_hp;
    gs->flags[FLAG_PROLOGUE_DONE] = 1;

    narrate("You get up. Outside, the village looks quiet and strangely peaceful.\n\nTips:  W A S D - walk,  I - inventory,  J - quest log.  To talk to someone, walk into them.");
}
