#include "game.h"
#include <stdio.h>
#include <string.h>

#define SAVE_FILE "save.dat"
#define SAVE_VERSION 2

typedef struct {
    char magic[4];
    int  version;
    GameState gs;
} SaveFile;

int save_game(const GameState *gs)
{
    SaveFile s;
    memset(&s, 0, sizeof(s));
    memcpy(s.magic, "RPG1", 4);
    s.version = SAVE_VERSION;
    s.gs = *gs;

    FILE *f = fopen(SAVE_FILE, "wb");
    if (!f) return -1;
    size_t ok = fwrite(&s, sizeof(s), 1, f);
    fclose(f);
    return ok == 1 ? 0 : -1;
}

int load_game(GameState *gs)
{
    SaveFile s;
    FILE *f = fopen(SAVE_FILE, "rb");
    if (!f) return -1;
    size_t ok = fread(&s, sizeof(s), 1, f);
    fclose(f);

    if (ok != 1) return -1;
    if (memcmp(s.magic, "RPG1", 4) != 0) return -1;
    if (s.version != SAVE_VERSION) return -1;
    if (!world_state_valid(&s.gs)) return -1;

    *gs = s.gs;
    return 0;
}
