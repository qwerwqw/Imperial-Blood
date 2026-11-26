#include "game.h"
#include <stdio.h>


static void wrap(const char *src, char *dst, int width)
{
    int col = 0;
    int j = 0;

    for (int i = 0; src[i] != '\0'; i++) {
        char c = src[i];

        if (c == '\n') {
            dst[j++] = '\n';
            dst[j++] = ' ';
            dst[j++] = ' ';
            col = 0;
        } else if (c == ' ' && col >= width) {
            dst[j++] = '\n';
            dst[j++] = ' ';
            dst[j++] = ' ';
            col = 0;
        } else {
            dst[j++] = c;
            col++;
        }
    }
    dst[j] = '\0';
}


void say(const char *who, const char *text)
{
    char buf[3000];
    wrap(text, buf, 70);

    ui_clear();
    printf("\n  " C_CYAN C_BOLD "%s" C_RESET "\n\n  ", who);
    ui_typewriter(buf, 10);
    printf("\n");
    ui_pressAnykey();
}


int ask(const char *who, const char *text, const char *opts[], int n)
{
    char buf[3000];
    wrap(text, buf, 70);

    ui_clear();
    printf("\n  " C_CYAN C_BOLD "%s" C_RESET "\n\n  ", who);
    ui_typewriter(buf, 10);
    printf("\n\n");
    return ui_menu(opts, n);
}


void narrate(const char *text)
{
    char buf[3000];
    wrap(text, buf, 70);

    ui_clear();
    printf("\n  " C_GRAY);
    ui_typewriter(buf, 10);
    printf(C_RESET "\n");
    ui_pressAnykey();
}
