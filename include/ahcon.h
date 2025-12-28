#ifndef AHCON_H
#define AHCON_H

#include "qb_types.h"
#include "ahtui.h"

// Console buffer structure for text mode operations
typedef struct {
    char *text_buffer;
    ahtui_colorpair_t *attr_buffer;
    int width;
    int height;
    int cursor_x;
    int cursor_y;
    bool cursor_visible;
    ahtui_colorpair_t current_colors;
} ahcon_buffer_t;

// Console state
typedef struct {
    ahcon_buffer_t *buffer;
    ahtui_context_t *tui_context;
    bool initialized;
    int saved_cursor_x;
    int saved_cursor_y;
} ahcon_context_t;

// Console initialization and cleanup
ahcon_context_t* ahcon_init(int width, int height);
void ahcon_shutdown(ahcon_context_t *ctx);

// Screen operations
void ahcon_clear(ahcon_context_t *ctx);
void ahcon_clear_area(ahcon_context_t *ctx, int x, int y, int w, int h);
void ahcon_scroll_up(ahcon_context_t *ctx, int lines);
void ahcon_scroll_down(ahcon_context_t *ctx, int lines);

// Cursor operations
void ahcon_set_cursor_pos(ahcon_context_t *ctx, int x, int y);
void ahcon_get_cursor_pos(ahcon_context_t *ctx, int *x, int *y);
void ahcon_show_cursor(ahcon_context_t *ctx, bool visible);
void ahcon_save_cursor(ahcon_context_t *ctx);
void ahcon_restore_cursor(ahcon_context_t *ctx);

// Text output
void ahcon_write_char(ahcon_context_t *ctx, char c);
void ahcon_write_string(ahcon_context_t *ctx, const char *str);
void ahcon_write_at(ahcon_context_t *ctx, int x, int y, const char *str);
void ahcon_printf(ahcon_context_t *ctx, const char *format, ...);
void ahcon_printf_at(ahcon_context_t *ctx, int x, int y, const char *format, ...);

// Color operations
void ahcon_set_colors(ahcon_context_t *ctx, ahtui_color_t fg, ahtui_color_t bg);
void ahcon_set_fg_color(ahcon_context_t *ctx, ahtui_color_t color);
void ahcon_set_bg_color(ahcon_context_t *ctx, ahtui_color_t color);
ahtui_colorpair_t ahcon_get_colors(ahcon_context_t *ctx);

// Input operations
int ahcon_get_key(ahcon_context_t *ctx);
bool ahcon_key_available(ahcon_context_t *ctx);
void ahcon_get_string(ahcon_context_t *ctx, char *buffer, int max_length);

// Screen buffer access
char ahcon_get_char_at(ahcon_context_t *ctx, int x, int y);
ahtui_colorpair_t ahcon_get_attr_at(ahcon_context_t *ctx, int x, int y);
void ahcon_set_char_at(ahcon_context_t *ctx, int x, int y, char c);
void ahcon_set_attr_at(ahcon_context_t *ctx, int x, int y, ahtui_colorpair_t colors);

// Drawing primitives
void ahcon_draw_hline(ahcon_context_t *ctx, int x, int y, int length, char c);
void ahcon_draw_vline(ahcon_context_t *ctx, int x, int y, int length, char c);
void ahcon_draw_box(ahcon_context_t *ctx, int x, int y, int w, int h, bool double_border);
void ahcon_fill_area(ahcon_context_t *ctx, int x, int y, int w, int h, char c);

// Screen refresh
void ahcon_refresh(ahcon_context_t *ctx);
void ahcon_refresh_area(ahcon_context_t *ctx, int x, int y, int w, int h);

// Utility functions
void ahcon_get_size(ahcon_context_t *ctx, int *width, int *height);
bool ahcon_is_valid_pos(ahcon_context_t *ctx, int x, int y);

// Box drawing characters
#define AHCON_BOX_SINGLE_HORIZONTAL     '\xC4'
#define AHCON_BOX_SINGLE_VERTICAL       '\xB3'
#define AHCON_BOX_SINGLE_TOP_LEFT       '\xDA'
#define AHCON_BOX_SINGLE_TOP_RIGHT      '\xBF'
#define AHCON_BOX_SINGLE_BOTTOM_LEFT    '\xC0'
#define AHCON_BOX_SINGLE_BOTTOM_RIGHT   '\xD9'

#define AHCON_BOX_DOUBLE_HORIZONTAL     '\xCD'
#define AHCON_BOX_DOUBLE_VERTICAL       '\xBA'
#define AHCON_BOX_DOUBLE_TOP_LEFT       '\xC9'
#define AHCON_BOX_DOUBLE_TOP_RIGHT      '\xBB'
#define AHCON_BOX_DOUBLE_BOTTOM_LEFT    '\xC8'
#define AHCON_BOX_DOUBLE_BOTTOM_RIGHT   '\xBC'

#endif // AHCON_H
