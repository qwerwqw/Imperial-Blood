#include "game.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <windows.h>
#include <conio.h>

void ui_init(void)
{
    SetConsoleOutputCP(CP_UTF8);

    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode | 0x0004);

    printf("\033[?25l");/*безкурсора*/
}

void ui_shutdown(void)
{
    printf("\033[?25h" C_RESET "\n");
}

void ui_clear(void)
{
    printf("\033[2J\033[H");
}

int ui_getkey(void)
{
    fflush(stdout);
    int c = _getch();


    if (c == 0 || c == 224) {
        _getch();
        return 0;
    }
    return c;
}

void ui_pressAnykey(void)
{
    printf(C_GRAY "\n  [ press any key ]" C_RESET);
    ui_getkey();
    printf("\n");
}


static char menu_key(int i)
{
    if (i < 9) return '1' + i;
    return 'a' + (i - 9);
}

int ui_menu(const char *opts[], int n)
{
    for (int i = 0; i < n; i++) {
        printf("  [%c] %s\n", menu_key(i), opts[i]);
    }

    for (;;) {
        int key = ui_getkey();
        for (int i = 0; i < n; i++) {
            if (key == menu_key(i)) {
                return i;
            }
        }
    }
}

void ui_read_line(char *buf, int max)
{
    int len = 0;
    buf[0] = '\0';
    printf(C_YELLOW);

    for (;;) {
        int ch = ui_getkey();

        if (ch == '\r' || ch == '\n') {
            break;
        } else if (ch == 8 || ch == 127) {
            if (len > 0) {
                len--;
                buf[len] = '\0';
                printf("\b \b");
            }
        } else if (len < max - 1 &&
                   ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                    (ch >= '0' && ch <= '9') || ch == ' ' || ch == '-')) {
            buf[len] = (char)ch;
            len++;
            buf[len] = '\0';
            putchar(ch);
        }
        fflush(stdout);
    }
    printf(C_RESET "\n");
}

void screen_ask_name(char *out, int max)
{
    for (;;) {
        ui_clear();
        printf("\n  " C_BOLD "WHAT IS THE HERO'S NAME?" C_RESET "\n\n");
        printf(C_GRAY "  Letters and digits, up to %d characters. Enter - confirm,\n"
                      "  If you leave the name field blank, your \n"
                      "  character will have the original name Adam." C_RESET "\n\n  > ", max - 1);
        fflush(stdout);

        ui_read_line(out, max);
        if (out[0] == '\0')
            strcpy(out, "Adam");

        printf("\n  The hero will be called " C_YELLOW "%s" C_RESET ". Is this correct?\n\n", out);
        const char *opts[] = { "Yes", "Change name" };
        if (ui_menu(opts, 2) == 0)
            return;
    }
}

void ui_bar(const char *label, int cur, int max, int width, const char *color)
{
    if (cur < 0) cur = 0;
    int filled = max > 0 ? cur * width / max : 0;
    printf("  %s", label);
    for (int i = (int)strlen(label); i < 14; i++) putchar(' ');
    printf(" %s[", color);
    for (int i = 0; i < width; i++)
        printf(i < filled ? "█" : "░");
    printf("]" C_RESET " %d/%d", cur, max);
}

void ui_typewriter(const char *text, int delay_ms)
{
    int skip = 0;

    while (*text) {

        if (!skip && _kbhit()) {
            _getch();
            skip = 1;
        }

        putchar(*text++);
        fflush(stdout);

        if (!skip)
            Sleep(delay_ms);
    }
}

void ui_typewriterr(const char *fmt, ...)
{
    char buf[1024];

    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    for (char *p = buf; *p; p++) {
        putchar(*p);
        fflush(stdout);
        Sleep(30);
    }
}
