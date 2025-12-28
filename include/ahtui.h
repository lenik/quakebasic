#ifndef AHTUI_H
#define AHTUI_H

#include "qb_types.h"
#include <stdint.h>

// Forward declarations
typedef struct ahtui_context ahtui_context_t;
typedef struct ahtui_window ahtui_window_t;
typedef struct ahtui_widget ahtui_widget_t;

// Color definitions for text UI
typedef enum {
    AHTUI_COLOR_BLACK = 0,
    AHTUI_COLOR_BLUE = 1,
    AHTUI_COLOR_GREEN = 2,
    AHTUI_COLOR_CYAN = 3,
    AHTUI_COLOR_RED = 4,
    AHTUI_COLOR_MAGENTA = 5,
    AHTUI_COLOR_BROWN = 6,
    AHTUI_COLOR_LIGHT_GRAY = 7,
    AHTUI_COLOR_DARK_GRAY = 8,
    AHTUI_COLOR_LIGHT_BLUE = 9,
    AHTUI_COLOR_LIGHT_GREEN = 10,
    AHTUI_COLOR_LIGHT_CYAN = 11,
    AHTUI_COLOR_LIGHT_RED = 12,
    AHTUI_COLOR_LIGHT_MAGENTA = 13,
    AHTUI_COLOR_YELLOW = 14,
    AHTUI_COLOR_WHITE = 15
} ahtui_color_t;

// Widget types
typedef enum {
    AHTUI_WIDGET_LABEL,
    AHTUI_WIDGET_BUTTON,
    AHTUI_WIDGET_TEXTBOX,
    AHTUI_WIDGET_LISTBOX,
    AHTUI_WIDGET_MENU,
    AHTUI_WIDGET_STATUSBAR
} ahtui_widget_type_t;

// Key codes
typedef enum {
    AHTUI_KEY_ESC = 27,
    AHTUI_KEY_ENTER = 13,
    AHTUI_KEY_TAB = 9,
    AHTUI_KEY_BACKSPACE = 8,
    AHTUI_KEY_F1 = 0x3B00,
    AHTUI_KEY_F2 = 0x3C00,
    AHTUI_KEY_F3 = 0x3D00,
    AHTUI_KEY_F4 = 0x3E00,
    AHTUI_KEY_F5 = 0x3F00,
    AHTUI_KEY_F10 = 0x4400,
    AHTUI_KEY_UP = 0x4800,
    AHTUI_KEY_DOWN = 0x5000,
    AHTUI_KEY_LEFT = 0x4B00,
    AHTUI_KEY_RIGHT = 0x4D00
} ahtui_key_t;

// Rectangle structure
typedef struct {
    int x, y, w, h;
} ahtui_rect_t;

// Color pair (foreground/background)
typedef struct {
    ahtui_color_t fg;
    ahtui_color_t bg;
} ahtui_colorpair_t;

// Event types
typedef enum {
    AHTUI_EVENT_NONE,
    AHTUI_EVENT_KEY,
    AHTUI_EVENT_MOUSE,
    AHTUI_EVENT_RESIZE,
    AHTUI_EVENT_QUIT
} ahtui_event_type_t;

// Event structure
typedef struct {
    ahtui_event_type_t type;
    union {
        struct {
            int key;
            bool shift, ctrl, alt;
        } key;
        struct {
            int x, y;
            int button;
        } mouse;
        struct {
            int width, height;
        } resize;
    };
} ahtui_event_t;

// Widget callback function type
typedef void (*ahtui_callback_t)(ahtui_widget_t *widget, ahtui_event_t *event, void *userdata);

// Widget structure
struct ahtui_widget {
    ahtui_widget_type_t type;
    ahtui_rect_t rect;
    ahtui_colorpair_t colors;
    char *text;
    bool visible;
    bool focused;
    bool enabled;
    ahtui_callback_t callback;
    void *userdata;
    ahtui_window_t *parent;
    struct ahtui_widget *next;
};

// Window structure
struct ahtui_window {
    char *title;
    ahtui_rect_t rect;
    ahtui_colorpair_t colors;
    bool visible;
    bool has_border;
    bool has_shadow;
    ahtui_widget_t *widgets;
    ahtui_widget_t *focused_widget;
    ahtui_context_t *context;
    struct ahtui_window *next;
};

// Main context structure
struct ahtui_context {
    int screen_width;
    int screen_height;
    ahtui_window_t *windows;
    ahtui_window_t *active_window;
    bool running;
    char *screen_buffer;
    ahtui_colorpair_t *color_buffer;
};

// Core functions
ahtui_context_t* ahtui_init(void);
void ahtui_shutdown(ahtui_context_t *ctx);
void ahtui_run(ahtui_context_t *ctx);
bool ahtui_poll_event(ahtui_context_t *ctx, ahtui_event_t *event);
void ahtui_render(ahtui_context_t *ctx);

// Window management
ahtui_window_t* ahtui_create_window(ahtui_context_t *ctx, const char *title, int x, int y, int w, int h);
void ahtui_destroy_window(ahtui_window_t *window);
void ahtui_show_window(ahtui_window_t *window);
void ahtui_hide_window(ahtui_window_t *window);
void ahtui_set_active_window(ahtui_context_t *ctx, ahtui_window_t *window);

// Widget creation
ahtui_widget_t* ahtui_create_label(ahtui_window_t *window, const char *text, int x, int y, int w, int h);
ahtui_widget_t* ahtui_create_button(ahtui_window_t *window, const char *text, int x, int y, int w, int h, ahtui_callback_t callback);
ahtui_widget_t* ahtui_create_textbox(ahtui_window_t *window, const char *text, int x, int y, int w, int h);
ahtui_widget_t* ahtui_create_listbox(ahtui_window_t *window, int x, int y, int w, int h);
ahtui_widget_t* ahtui_create_menu(ahtui_window_t *window, const char *items[], int count, int x, int y);
ahtui_widget_t* ahtui_create_statusbar(ahtui_window_t *window, const char *text);

// Widget management
void ahtui_destroy_widget(ahtui_widget_t *widget);
void ahtui_set_widget_text(ahtui_widget_t *widget, const char *text);
void ahtui_set_widget_colors(ahtui_widget_t *widget, ahtui_color_t fg, ahtui_color_t bg);
void ahtui_set_widget_focus(ahtui_widget_t *widget);

// Utility functions
ahtui_colorpair_t ahtui_make_colorpair(ahtui_color_t fg, ahtui_color_t bg);
void ahtui_draw_box(ahtui_context_t *ctx, ahtui_rect_t rect, ahtui_colorpair_t colors, bool double_border);
void ahtui_draw_text(ahtui_context_t *ctx, const char *text, int x, int y, ahtui_colorpair_t colors);

#endif // AHTUI_H
