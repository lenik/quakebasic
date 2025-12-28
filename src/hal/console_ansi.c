#include "hal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>

static struct termios orig_termios;
static bool terminal_raw_mode = false;

static void ansi_init(void) {
    // Save original terminal settings
    tcgetattr(STDIN_FILENO, &orig_termios);
    
    // Set raw mode for immediate key input
    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    terminal_raw_mode = true;
    
    // Clear screen and home cursor
    printf("\033[2J\033[H");
    fflush(stdout);
}

static void ansi_shutdown(void) {
    if (terminal_raw_mode) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
        terminal_raw_mode = false;
    }
    printf("\033[2J\033[H");
    fflush(stdout);
}

static void ansi_clear(void) {
    printf("\033[2J\033[H");
    fflush(stdout);
}

static void ansi_write(const char *text) {
    printf("%s", text);
    fflush(stdout);
}

static int ansi_get_key(void) {
    int ch = getchar();
    if (ch == 27) { // ESC sequence
        int ch2 = getchar();
        if (ch2 == '[') {
            int ch3 = getchar();
            switch (ch3) {
                case 'A': return 0x4800; // Up arrow
                case 'B': return 0x5000; // Down arrow  
                case 'C': return 0x4D00; // Right arrow
                case 'D': return 0x4B00; // Left arrow
                default: return ch3;
            }
        }
        return ch2;
    }
    return ch;
}

static void ansi_get_size(int *w, int *h) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        *w = ws.ws_col;
        *h = ws.ws_row;
    } else {
        *w = 80;
        *h = 25;
    }
}

static void ansi_get_position(int *x, int *y) {
    printf("\033[6n");
    fflush(stdout);
    
    char buf[32];
    int i = 0;
    char ch;
    
    // Read response: ESC[row;colR
    while (i < (int)sizeof(buf) - 1 && (ch = getchar()) != 'R') {
        buf[i++] = ch;
    }
    buf[i] = '\0';
    
    if (i >= 2 && buf[0] == 27 && buf[1] == '[') {
        sscanf(buf + 2, "%d;%d", y, x);
        (*x)--; (*y)--; // Convert to 0-based
    } else {
        *x = 0;
        *y = 0;
    }
}

static void ansi_set_position(int x, int y) {
    printf("\033[%d;%dH", y + 1, x + 1); // Convert to 1-based
    fflush(stdout);
}

static void ansi_write_at(int x, int y, const char *text) {
    ansi_set_position(x, y);
    ansi_write(text);
}

static console_driver_t ansi_console_driver = {
    .init = ansi_init,
    .shutdown = ansi_shutdown,
    .clear = ansi_clear,
    .write = ansi_write,
    .get_key = ansi_get_key,
    .get_size = ansi_get_size,
    .get_position = ansi_get_position,
    .set_position = ansi_set_position,
    .write_at = ansi_write_at
};

console_driver_t* get_ansi_console_driver(void) {
    return &ansi_console_driver;
}
