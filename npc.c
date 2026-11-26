#include "game.h"
#include <stdio.h>
#include <stdlib.h>

static const int inn_stock[]   = { ITEM_BREAD, ITEM_MEAT, ITEM_HEAL_POTION, ITEM_ALE, ITEM_MANA_POTION };
static const int smith_stock[] = { ITEM_CLUB, ITEM_RUSTY_SWORD, ITEM_IRON_SWORD, ITEM_STEEL_SWORD, ITEM_WAR_AXE,
                                   ITEM_LEATHER_VEST, ITEM_PADDED_JACKET, ITEM_CHAIN_SHIRT, ITEM_IRON_PLATE,
                                   ITEM_KNIGHT_ARMOR };
static const int bob_stock[]   = { ITEM_BANDAGE, ITEM_FISH, ITEM_LUCKY_CHARM };

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))


static void talk_lira(GameState *gs, const char *name)
{
    for (;;) {
        const char *greeting = "On your feet already? Don't overdo it.";
        if (gs->flags[FLAG_LIRA_ENDING] == 1)
            greeting = "Still thinking about running off? The door is open, but the road is not kind.";

        const char *opts[] = { "Could you heal me?", "Remind me what I should do.", "Goodbye." };
        int pick = ask(name, greeting, opts, 3);

        if (pick == 0) {
            if (gs->hero.hp == gs->hero.max_hp && gs->hero.mana == gs->hero.max_mana) {
                say(name, "You look perfectly fine to me. Save my herbs for when you need them.");
            } else {
                gs->hero.hp = gs->hero.max_hp;
                gs->hero.mana = gs->hero.max_mana;
                say(name, "Hold still... There. A little magic and a lot of tea. Good as new.");
            }
        } else if (pick == 1) {
            if (gs->quest[Q_ELDER] == QS_ACTIVE)
                say(name, "Go and see the elder, Boromir Stonehelm. The big house in the middle of the village.");
            else if (gs->quest[Q_MEET] == QS_ACTIVE)
                say(name, "The elder wants you to meet the villagers and help them. Duncan at the stables and the innkeeper often need a hand. So does the smith.");
            else if (gs->quest[Q_MAGE] == QS_ACTIVE)
                say(name, "The mage is waiting for you in the tall tower, in the north of the village.");
            else if (gs->quest[Q_TROLL] == QS_ACTIVE)
                say(name, "The cave is in the south-east of the forest. Take potions, and take them seriously.");
            else
                say(name, "Whatever comes next, you have friends here. Remember that.");
        } else {
            return;
        }
    }
}


static void elder_first_talk(GameState *gs, const char *name)
{
    say(name, "So you are the stranger Lira pulled out of the fever. Come in, come in. She told me everything: your wounds were too deep for herbs, so she used magic to save you. In this village we do not hide such things from each other.");

    int pick;
    for (;;) {
        const char *opts[] = {
            "I'm an imperial envoy. You are hiding mages!",
            "I don't remember anything. I mean no harm.",
            "She saved my life. I'm grateful.",
            "(Say nothing.)",
            "Boromir Stonehelm? I hope that somewhere you did become king."
        };
        pick = ask(name, "Well? What do you have to say for yourself?", opts, 5);

        if (pick == 4) {
            gs->flags[FLAG_KING_JOKE] = 1;
            say(name, "King? Ha! Funny thing: I have a feeling that in some other story I got the crown, and in this one I got a village and a bad knee. Let's not speak of crowns. Now, answer my question.");
        } else {
            break;
        }
    }

    gs->flags[FLAG_ELDER_ENDING] = pick + 1;

    if (pick == 0)
        say(name, "An imperial envoy... Then you know what your Empire does to people like us. And yet it was a mage's hands that saved you, not a soldier's sword. Think about that. You may stay, envoy, as long as you bring no harm to this village.");
    else if (pick == 1)
        say(name, "Memory is a shy bird. It will return, or it will not. Either way, a man without a past is a man who can choose who to be. You may stay.");
    else if (pick == 2)
        say(name, "Gratitude is a good start. It is more than many of us ever got from the Empire. You may stay, and you will be welcome.");
    else
        say(name, "Silence is also an answer. A wise one, perhaps. Very well. You may stay.");

    say(name, "One more thing. You carry magic in your blood, Lira says half of it. Learn to live with that. Now, a task: get to know the villagers and help them where you can. Show me what kind of person you are. When you are ready, come back to me.");

    quest_complete(gs, Q_ELDER, 0);
    quest_give(gs, Q_MEET);
}

static void elder_report(GameState *gs, const char *name)
{
    if (quests_helped(gs) > 0)
        say(name, "I have been hearing things. You have already helped some of my people. Good. Very good. News travels fast in a village this small.");
    else
        say(name, "I hear you have been walking around and greeting people. Even without a heroic deed, that is something. People who listen are rarer than people who fight.");

    say(name, "In any case, you did very well, better than I hoped. But what sleeps in your blood will not stay asleep. It needs training. There is a mage who lives in the tall tower in the north of the village. Go to him. He will teach you.");

    quest_complete(gs, Q_MEET, 20);
    quest_give(gs, Q_MAGE);
}

static void elder_chat(GameState *gs, const char *name)
{
    for (;;) {
        const char *opts[] = { "Any news?", "About your name, Boromir...", "Goodbye." };
        int pick = ask(name, "Ah, our newest villager. What can I do for you?", opts, 3);

        if (pick == 0) {
            if (gs->quest[Q_TROLL] == QS_DONE)
                say(name, "The cave is quiet at last, and the village owes you for that. Whatever comes for us next, I am glad you are on our side.");
            else if (gs->quest[Q_TROLL] >= QS_ACTIVE)
                say(name, "The mage told me about the troll. Be careful. Trolls are slow, but they hit like a falling house.");
            else
                say(name, "The mage is waiting for you in the tower. Do not keep him waiting. He gets... creative when he's bored.");
        } else if (pick == 1) {
            if (gs->flags[FLAG_KING_JOKE])
                say(name, "You again with the crown. I'm starting to like it. Long live King Boromir of nowhere in particular.");
            else
                say(name, "Boromir Stonehelm. A good name for a stubborn man. Why do you ask?");
        } else {
            return;
        }
    }
}

static void talk_elder(GameState *gs, const char *name)
{
    if (gs->quest[Q_ELDER] == QS_ACTIVE)
        elder_first_talk(gs, name);
    else if (gs->quest[Q_MEET] == QS_ACTIVE)
        elder_report(gs, name);
    else
        elder_chat(gs, name);
}


static void talk_mage(GameState *gs, const char *name)
{
    if (gs->quest[Q_MAGE] == QS_ACTIVE) {
        say(name, "The elder sent you, I know. Don't speak. Stand still. Hmmm... Yes. Yes! Oh, this is remarkable. Half-blood, they say? Nonsense. Half-blood with a river of power under the skin. You have enormous potential, young one, and you don't even know it.");

        narrate("The mage waves his hand. The floating objects freeze in the air. A warm wave of light runs through your whole body, and something inside you wakes up and stretches.");

        learn_ability(gs, ABIL_FIRE_BOLT);
        learn_ability(gs, ABIL_HEALING_LIGHT);
        learn_ability(gs, ABIL_LIGHTNING);
        gs->hero.max_mana = 25;
        gs->hero.mana = 25;

        say(name, "There. Fire Bolt, Healing Light, Lightning. They were always yours; I only opened the door. Now, a favour. A troll has moved into the cave in the south-east of the forest, and its roaring ruins my concentration. Deal with it. Take potions. Trolls hit hard.");

        quest_complete(gs, Q_MAGE, 0);
        quest_give(gs, Q_TROLL);
    } else if (gs->quest[Q_TROLL] == QS_ACTIVE) {
        say(name, "Still alive, that troll. I can hear it from here. The cave is in the south-east of the forest. Go on, go on.");
    } else if (gs->quest[Q_TROLL] == QS_READY) {
        say(name, "The roaring has stopped! Wonderful. You did it. I knew I wasn't wrong about you.");
        quest_complete(gs, Q_TROLL, 100);
        gs->inv[ITEM_MANA_POTION] += 2;
        say(name, "Take these two mana potions as well. There is more to learn, much more, and a long road ahead of us. But that is a story for later.\n\n(To be continued...)");
    } else if (gs->quest[Q_TROLL] == QS_DONE) {
        say(name, "Come back when you are ready for the next lesson. I am still looking for... where did I put it?");
    } else {
        say(name, "Hm? A stranger in my tower, uninvited. Come back when the elder has spoken for you. I do not teach just anyone.");
    }
}


static void innkeeper_job(GameState *gs, const char *name)
{
    int q = gs->quest[Q_WOLVES];

    if (q == QS_NONE) {
        say(name, "Work? Yes! Wolves, my friend. Wolves in the forest. Nobody wants to walk past them, so nobody comes to drink. Kill three of them and I will pay you 40 gold.");
        const char *opts[] = { "I'll take care of them.", "Maybe later." };
        if (ask(name, "Well, will you do it?", opts, 2) == 0)
            quest_give(gs, Q_WOLVES);
    } else if (q == QS_ACTIVE) {
        char buf[100];
        snprintf(buf, sizeof(buf), "The wolves are still out there. You have killed %d of 3.", gs->wolves_killed);
        say(name, buf);
    } else if (q == QS_READY) {
        say(name, "Three wolves down! I could kiss you. I will not, but I could. Here is your gold, and a couple of drinks on the house.");
        quest_complete(gs, Q_WOLVES, 40);
        gs->inv[ITEM_ALE] += 2;
    } else {
        say(name, "Business is booming, thanks to you! The forest road is safe again, and my customers are back.");
    }
}

static void talk_innkeeper(GameState *gs, const char *name)
{
    for (;;) {
        const char *opts[] = { "Show me what you have.", "Any work for me?", "Goodbye." };
        int pick = ask(name, "Welcome to The Rusty Tankard! Food, drink and bad singing. Mostly food.", opts, 3);

        if (pick == 0)
            shop(gs, "The Rusty Tankard", inn_stock, COUNT(inn_stock));
        else if (pick == 1)
            innkeeper_job(gs, name);
        else
            return;
    }
}


static void smith_job(GameState *gs, const char *name)
{
    int q = gs->quest[Q_HAMMER];

    if (q == QS_NONE) {
        say(name, "Yo, yo! Work? Well... I lost my best hammer. Dropped it somewhere in the south-east corner of the village while hauling iron. Without it I'm just a man with an apron and a dream. Find it and I'll pay you 50 gold.");
        const char *opts[] = { "I'll find it.", "Not now." };
        if (ask(name, "So? Will you help a poor smith?", opts, 2) == 0)
            quest_give(gs, Q_HAMMER);
    } else if (q == QS_ACTIVE) {
        say(name, "Still no hammer? South-east corner of the village. Look for something shiny in the grass.");
    } else if (q == QS_READY) {
        gs->inv[ITEM_HAMMER]--;
        say(name, "MY HAMMER! Yo! It's beautiful. I'm going to write a song about this. Here is your gold, my friend.");
        quest_complete(gs, Q_HAMMER, 50);
    } else {
        say(name, "Best hammer in the village, thanks to you. Anything you need, you know where the forge is.");
    }
}

static void talk_smith(GameState *gs, const char *name)
{
    for (;;) {
        const char *opts[] = { "Show me your weapons and armor.", "Any work for me?", "Goodbye." };
        int pick = ask(name, "Yo, yo, welcome to the forge! Iron, steel, sharp opinions. What do you need?", opts, 3);

        if (pick == 0)
            shop(gs, "The Forge", smith_stock, COUNT(smith_stock));
        else if (pick == 1)
            smith_job(gs, name);
        else
            return;
    }
}


static void talk_stablehand(GameState *gs, const char *name)
{
    int q = gs->quest[Q_HORSE];

    if (q == QS_NONE) {
        say(name, "Hm? Oh. My best mare, Daisy, ran off into the forest two days ago. I can't leave the stables, and the wolves... Would you look for her? I can pay 30 gold.");
        const char *opts[] = { "I'll find her.", "Not now." };
        if (ask(name, "Will you help an old stablehand?", opts, 2) == 0)
            quest_give(gs, Q_HORSE);
    } else if (q == QS_ACTIVE) {
        say(name, "Any sign of Daisy? She likes quiet places. Try the forest, east of the village.");
    } else if (q == QS_READY) {
        say(name, "Daisy came trotting back on her own an hour ago! She had a look on her face like she was bringing you here. Thank you, friend. Here is your gold.");
        quest_complete(gs, Q_HORSE, 30);
    } else {
        say(name, "Daisy is sulking in her stall, but she's home. Thanks to you.");
    }
}

static void talk_horse(void)
{
    const char *sounds[] = { "Prrr...", "Hrrrr.", "HRNN!", "Pfffrrt." };
    say("Horse", sounds[rand() % 4]);
}

static void talk_lost_horse(GameState *gs, int obj)
{
    say("Daisy, the mare", "Hrrrr? (The mare looks at you for a long moment, sniffs your hand and trots off towards the village all by herself.)");
    gs->flags[FLAG_HORSE_FOUND] = 1;
    gs->gone[obj] = 1;
}


static void talk_bargain_bob(GameState *gs, const char *name)
{
    for (;;) {
        const char *opts[] = { "Let me see your goods.", "Aren't you Broken Bob?", "Goodbye." };
        int pick = ask(name, "Bargain Bob! Not Broken Bob. NEVER Broken Bob. Everything half-price! (The price is already halved, trust me.)", opts, 3);

        if (pick == 0)
            shop(gs, "Bargain Bob's", bob_stock, COUNT(bob_stock));
        else if (pick == 1)
            say(name, "NO. I'm BARGAIN Bob. He's next door. We get mixed up every single day. He's... a little tired of it. Don't tell him I said that.");
        else
            return;
    }
}

static void talk_broken_bob(void)
{
    const char *opts[] = { "Sorry, wrong Bob.", "Aren't you Bargain Bob?", "What do you do, then?" };
    int pick = ask("Broken Bob", "NO. This is NOT a shop! I'm BROKEN Bob! The shop is next door, with BARGAIN Bob! Why does everybody confuse us?!", opts, 3);

    if (pick == 0)
        say("Broken Bob", "Thank you. Thank you. Finally someone who listens.");
    else if (pick == 1)
        say("Broken Bob", "THAT'S IT. I'm putting up a sign. A BIG sign. Nobody reads signs in this village!");
    else
        say("Broken Bob", "I... fix broken things. Nobody asks. If you ever find a lost hammer, the smith is looking for one.");
}


static void talk_roundy(void)
{
    const char *name = "Roundy McRoundface";
    const char *o1[] = { "It really is round.", "The elder's house is round too.", "Goodbye." };
    int p = ask(name, "Roundy McRoundface! Proud owner of the ONLY round house in this village! Look at it. Not a single corner. Not one!", o1, 3);

    if (p == 0) {
        say(name, "Thank you! Finally someone with taste. Come back any time. I'm always around. Round. I mean around.");
    } else if (p == 1) {
        const char *o2[] = { "Hm, it does look oval.", "Yours looks oval to me as well.", "I'll let you two argue it out." };
        int q = ask(name, "WHAT?! The elder's house is OVAL! Perfectly, obviously oval! Look at it!", o2, 3);

        if (q == 0)
            say(name, "Thank you! Finally someone with eyes. Mine, however, is round. Unlike HIS.");
        else if (q == 1)
            say(name, "Oval?! MINE?! ...Listen. When this house was created in the file, it was a circle. A perfect circle. It's not my fault that the author ran out of patience, and what the terminal does to the proportions is not my problem. In my heart, it is round.");
        else
            say(name, "Hmph. Typical.");
    }
}

static void talk_mike(void)
{
    const char *name = "Main Character Mike";
    const char *opts[] = { "Actually, I think I'm the main character.", "Sure, Mike.", "Goodbye." };
    int p = ask(name, "Ah, a newcomer. Let me guess: you think YOU are the main character of this story? Wrong. Main Character Mike. That's me. It's right there in my name.", opts, 3);

    if (p == 0)
        say(name, "...We'll see about that. Let's settle it after the next plot twist. Loser carries the other one's bags.");
    else if (p == 1)
        say(name, "Finally someone who gets it. I knew you were smart. Not main-character smart, but smart.");
}

static void talk_sister(void)
{
    say("Forgi B", "Hi, I'm Forgi B, MC Anvil's sister. My brother thinks he's a rapper. All day long: 'Yo, yo, I forge the iron'. Please don't encourage him.");
}

static void talk_brother(GameState *gs)
{
    if (gs->quest[Q_HAMMER] == QS_ACTIVE)
        say("Lil Hummer", "Are you looking for my brother's hammer? I saw something shiny in the grass in the south-east corner of the village, near the stable fence. Dunno if it's the one.");
    else
        say("Lil Hummer", "Hi! I'm Lil Hummer! One day I'll be as big as my brother. Bigger! Do you want to hear me hit a nail? ...No? Okay.");
}

static void talk_jenny(void)
{
    say("Jolly Jenny", "Pies! Fresh pies! Oh, you're the one Lira healed, aren't you? Everybody's talking about you. Don't worry, it's all good gossip. Mostly.");
}

static void talk_sam(void)
{
    say("Silent Sam", "...");
    say("Silent Sam", "...nice weather.");
}

static void talk_jack(void)
{
    say("Old Jack", "They say the forest road is full of wolves. Beyond the forest there's a meadow, but I wouldn't go there. Soldiers in imperial armor camped there last week. Not the friendly kind.");
}

static void talk_abra(void)
{
    say("Abra Kadabruh", "Abra... Kadabruh! Watch closely: I pull a coin from behind your ear! ...Hm. Wrong ear. Or no coin. Anyway! If you want REAL magic, go to the tower. Don't tell them I'm a fraud.");
}

static void talk_luke(void)
{
    say("Lucky Luke", "Lucky Luke, that's me. I never lose at dice. ...I never win either, but that's a different matter.");
}


void npc_talk(GameState *gs, int obj, int id, const char *name)
{
    switch (id) {
        case NPC_LIRA:         talk_lira(gs, name);        break;
        case NPC_ELDER:        talk_elder(gs, name);       break;
        case NPC_ROUNDY:       talk_roundy();              break;
        case NPC_JENNY:        talk_jenny();               break;
        case NPC_SAM:          talk_sam();                 break;
        case NPC_JACK:         talk_jack();                break;
        case NPC_MIKE:         talk_mike();                break;
        case NPC_ABRA:         talk_abra();                break;
        case NPC_LUKE:         talk_luke();                break;
        case NPC_INNKEEPER:    talk_innkeeper(gs, name);   break;
        case NPC_STABLEHAND:   talk_stablehand(gs, name);  break;
        case NPC_HORSE:        talk_horse();               break;
        case NPC_LOST_HORSE:   talk_lost_horse(gs, obj);   break;
        case NPC_BARGAIN_BOB:  talk_bargain_bob(gs, name); break;
        case NPC_BROKEN_BOB:   talk_broken_bob();          break;
        case NPC_SISTER:       talk_sister();              break;
        case NPC_SMITH:        talk_smith(gs, name);       break;
        case NPC_BROTHER:      talk_brother(gs);           break;
        case NPC_MAGE:         talk_mage(gs, name);        break;
    }
}


void scene_legion(GameState *gs)
{
    say("Legionnaire", "Impossible... You? The report said the whole squad was torn apart at the pass. Nobody survived! How are you alive?");

    const char *opts[] = {
        "I survived. And I carry magic now. Mages are not what the Empire says they are.",
        "I don't know what you're talking about. Let me pass.",
        "I stand with the mages."
    };
    int pick = ask("Legionnaire", "Answer me, soldier!", opts, 3);

    gs->flags[FLAG_LEGION_SIDE] = pick + 1;

    if (pick == 0)
        say("Legionnaire", "Magic?! Then the stories are true. Traitor! Take him!");
    else if (pick == 1)
        say("Legionnaire", "You are a dead man walking and you know it. Whatever you have become, the Empire does not forgive. Take him!");
    else
        say("Legionnaire", "A traitor, then! The Emperor will hear about this. Take him!");

    gs->flags[FLAG_LEGION_DONE] = 1;
}
