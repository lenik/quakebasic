#include "ahcon.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

ahcon_context_t* ahcon_init(int width, int height) {
    ahcon_context_t *ctx = malloc(sizeof(ahcon_context_t));
    if (!ctx) return NULL;
    
    ctx->buffer = malloc(sizeof(ahcon_buffer_t));
    if (!ctx->buffer) {
        free(ctx);
        return NULL;
    }
    
    // Initialize buffer
    ctx->buffer->width = width;
    ctx->buffer->height = height;
    ctx->buffer->cursor_x = 0;
    ctx->buffer->cursor_y = 0;
    ctx->buffer->cursor_visible = true;
    ctx->buffer->current_colors = ahtui_make_colorpair(AHTUI_COLOR_WHITE, AHTUI_COLOR_BLACK);
    
    // Allocate text and attribute buffers
    int buffer_size = width * height;
    ctx->buffer->text_buffer = malloc(buffer_size);
    ctx->buffer->attr_buffer = malloc(buffer_size * sizeof(ahtui_colorpair_t));
    
    if (!ctx->buffer->text_buffer || !ctx->buffer->attr_buffer) {
        free(ctx->buffer->text_buffer);
        free(ctx->buffer->attr_buffer);
        free(ctx->buffer);
        free(ctx);
        return NULL;
    }
    
    // Clear buffers
    memset(ctx->buffer->text_buffer, ' ', buffer_size);
    for (int i = 0; i < buffer_size; i++) {
        ctx->buffer->attr_buffer[i] = ctx->buffer->current_colors;
    }
    
    // Initialize TUI context
    ctx->tui_context = ahtui_init();
    ctx->initialized = true;
    ctx->saved_cursor_x = 0;
    ctx->saved_cursor_y = 0;
    
    return ctx;
}

void ahcon_shutdown(ahcon_context_t *ctx) {
    if (!ctx) return;
    
    if (ctx->tui_context) {
        ahtui_shutdown(ctx->tui_context);
    }
    
    if (ctx->buffer) {
        free(ctx->buffer->text_buffer);
        free(ctx->buffer->attr_buffer);
        free(ctx->buffer);
    }
    
    free(ctx);
}

void ahcon_clear(ahcon_context_t *ctx) {
    if (!ctx || !ctx->buffer) return;
    
    int buffer_size = ctx->buffer->width * ctx->buffer->height;
    memset(ctx->buffer->text_buffer, ' ', buffer_size);
    for (int i = 0; i < buffer_size; i++) {
        ctx->buffer->attr_buffer[i] = ctx->buffer->current_colors;
    }
    
    ctx->buffer->cursor_x = 0;
    ctx->buffer->cursor_y = 0;
}

void ahcon_clear_area(ahcon_context_t *ctx, int x, int y, int w, int h) {
    if (!ctx || !ctx->buffer) return;
    
    for (int row = y; row < y + h && row < ctx->buffer->height; row++) {
        for (int col = x; col < x + w && col < ctx->buffer->width; col++) {
            if (row >= 0 && col >= 0) {
                int pos = row * ctx->buffer->width + col;
                ctx->buffer->text_buffer[pos] = ' ';
                ctx->buffer->attr_buffer[pos] = ctx->buffer->current_colors;
            }
        }
    }
}

void ahcon_set_cursor_pos(ahcon_context_t *ctx, int x, int y) {
    if (!ctx || !ctx->buffer) return;
    
    if (x >= 0 && x < ctx->buffer->width && y >= 0 && y < ctx->buffer->height) {
        ctx->buffer->cursor_x = x;
        ctx->buffer->cursor_y = y;
    }
}

void ahcon_get_cursor_pos(ahcon_context_t *ctx, int *x, int *y) {
    if (!ctx || !ctx->buffer || !x || !y) return;
    
    *x = ctx->buffer->cursor_x;
    *y = ctx->buffer->cursor_y;
}

void ahcon_show_cursor(ahcon_context_t *ctx, bool visible) {
    if (!ctx || !ctx->buffer) return;
    
    ctx->buffer->cursor_visible = visible;
}

void ahcon_save_cursor(ahcon_context_t *ctx) {
    if (!ctx || !ctx->buffer) return;
    
    ctx->saved_cursor_x = ctx->buffer->cursor_x;
    ctx->saved_cursor_y = ctx->buffer->cursor_y;
}

void ahcon_restore_cursor(ahcon_context_t *ctx) {
    if (!ctx || !ctx->buffer) return;
    
    ctx->buffer->cursor_x = ctx->saved_cursor_x;
    ctx->buffer->cursor_y = ctx->saved_cursor_y;
}

void ahcon_write_char(ahcon_context_t *ctx, char c) {
    if (!ctx || !ctx->buffer) return;
    
    if (c == '\n') {
        ctx->buffer->cursor_x = 0;
        ctx->buffer->cursor_y++;
        if (ctx->buffer->cursor_y >= ctx->buffer->height) {
            ahcon_scroll_up(ctx, 1);
            ctx->buffer->cursor_y = ctx->buffer->height - 1;
        }
        return;
    }
    
    if (c == '\r') {
        ctx->buffer->cursor_x = 0;
        return;
    }
    
    if (c == '\t') {
        int spaces = 8 - (ctx->buffer->cursor_x % 8);
        for (int i = 0; i < spaces; i++) {
            ahcon_write_char(ctx, ' ');
        }
        return;
    }
    
    if (c == '\b') {
        if (ctx->buffer->cursor_x > 0) {
            ctx->buffer->cursor_x--;
            int pos = ctx->buffer->cursor_y * ctx->buffer->width + ctx->buffer->cursor_x;
            ctx->buffer->text_buffer[pos] = ' ';
            ctx->buffer->attr_buffer[pos] = ctx->buffer->current_colors;
        }
        return;
    }
    
    // Regular character
    if (ctx->buffer->cursor_x < ctx->buffer->width && ctx->buffer->cursor_y < ctx->buffer->height) {
        int pos = ctx->buffer->cursor_y * ctx->buffer->width + ctx->buffer->cursor_x;
        ctx->buffer->text_buffer[pos] = c;
        ctx->buffer->attr_buffer[pos] = ctx->buffer->current_colors;
        
        ctx->buffer->cursor_x++;
        if (ctx->buffer->cursor_x >= ctx->buffer->width) {
            ctx->buffer->cursor_x = 0;
            ctx->buffer->cursor_y++;
            if (ctx->buffer->cursor_y >= ctx->buffer->height) {
                ahcon_scroll_up(ctx, 1);
                ctx->buffer->cursor_y = ctx->buffer->height - 1;
            }
        }
    }
}

void ahcon_write_string(ahcon_context_t *ctx, const char *str) {
    if (!ctx || !str) return;
    
    while (*str) {
        ahcon_write_char(ctx, *str++);
    }
}

void ahcon_write_at(ahcon_context_t *ctx, int x, int y, const char *str) {
    if (!ctx || !str) return;
    
    ahcon_save_cursor(ctx);
    ahcon_set_cursor_pos(ctx, x, y);
    ahcon_write_string(ctx, str);
    ahcon_restore_cursor(ctx);
}

void ahcon_printf(ahcon_context_t *ctx, const char *format, ...) {
    if (!ctx || !format) return;
    
    va_list args;
    va_start(args, format);
    
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    ahcon_write_string(ctx, buffer);
    
    va_end(args);
}

void ahcon_printf_at(ahcon_context_t *ctx, int x, int y, const char *format, ...) {
    if (!ctx || !format) return;
    
    va_list args;
    va_start(args, format);
    
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    ahcon_write_at(ctx, x, y, buffer);
    
    va_end(args);
}

void ahcon_set_colors(ahcon_context_t *ctx, ahtui_color_t fg, ahtui_color_t bg) {
    if (!ctx || !ctx->buffer) return;
    
    ctx->buffer->current_colors = ahtui_make_colorpair(fg, bg);
}

void ahcon_set_fg_color(ahcon_context_t *ctx, ahtui_color_t color) {
    if (!ctx || !ctx->buffer) return;
    
    ctx->buffer->current_colors.fg = color;
}

void ahcon_set_bg_color(ahcon_context_t *ctx, ahtui_color_t color) {
    if (!ctx || !ctx->buffer) return;
    
    ctx->buffer->current_colors.bg = color;
}

ahtui_colorpair_t ahcon_get_colors(ahcon_context_t *ctx) {
    if (!ctx || !ctx->buffer) {
        return ahtui_make_colorpair(AHTUI_COLOR_WHITE, AHTUI_COLOR_BLACK);
    }
    
    return ctx->buffer->current_colors;
}

void ahcon_scroll_up(ahcon_context_t *ctx, int lines) {
    if (!ctx || !ctx->buffer || lines <= 0) return;
    
    int width = ctx->buffer->width;
    int height = ctx->buffer->height;
    
    if (lines >= height) {
        ahcon_clear(ctx);
        return;
    }
    
    // Move text up
    int move_size = (height - lines) * width;
    memmove(ctx->buffer->text_buffer, 
            ctx->buffer->text_buffer + lines * width, 
            move_size);
    memmove(ctx->buffer->attr_buffer, 
            ctx->buffer->attr_buffer + lines * width, 
            move_size * sizeof(ahtui_colorpair_t));
    
    // Clear bottom lines
    memset(ctx->buffer->text_buffer + move_size, ' ', lines * width);
    for (int i = move_size; i < height * width; i++) {
        ctx->buffer->attr_buffer[i] = ctx->buffer->current_colors;
    }
}

void ahcon_scroll_down(ahcon_context_t *ctx, int lines) {
    if (!ctx || !ctx->buffer || lines <= 0) return;
    
    int width = ctx->buffer->width;
    int height = ctx->buffer->height;
    
    if (lines >= height) {
        ahcon_clear(ctx);
        return;
    }
    
    // Move text down
    int move_size = (height - lines) * width;
    memmove(ctx->buffer->text_buffer + lines * width,
            ctx->buffer->text_buffer,
            move_size);
    memmove(ctx->buffer->attr_buffer + lines * width,
            ctx->buffer->attr_buffer,
            move_size * sizeof(ahtui_colorpair_t));
    
    // Clear top lines
    memset(ctx->buffer->text_buffer, ' ', lines * width);
    for (int i = 0; i < lines * width; i++) {
        ctx->buffer->attr_buffer[i] = ctx->buffer->current_colors;
    }
}

char ahcon_get_char_at(ahcon_context_t *ctx, int x, int y) {
    if (!ctx || !ctx->buffer || x < 0 || y < 0 || 
        x >= ctx->buffer->width || y >= ctx->buffer->height) {
        return ' ';
    }
    
    int pos = y * ctx->buffer->width + x;
    return ctx->buffer->text_buffer[pos];
}

ahtui_colorpair_t ahcon_get_attr_at(ahcon_context_t *ctx, int x, int y) {
    if (!ctx || !ctx->buffer || x < 0 || y < 0 || 
        x >= ctx->buffer->width || y >= ctx->buffer->height) {
        return ahtui_make_colorpair(AHTUI_COLOR_WHITE, AHTUI_COLOR_BLACK);
    }
    
    int pos = y * ctx->buffer->width + x;
    return ctx->buffer->attr_buffer[pos];
}

void ahcon_set_char_at(ahcon_context_t *ctx, int x, int y, char c) {
    if (!ctx || !ctx->buffer || x < 0 || y < 0 || 
        x >= ctx->buffer->width || y >= ctx->buffer->height) {
        return;
    }
    
    int pos = y * ctx->buffer->width + x;
    ctx->buffer->text_buffer[pos] = c;
}

void ahcon_set_attr_at(ahcon_context_t *ctx, int x, int y, ahtui_colorpair_t colors) {
    if (!ctx || !ctx->buffer || x < 0 || y < 0 || 
        x >= ctx->buffer->width || y >= ctx->buffer->height) {
        return;
    }
    
    int pos = y * ctx->buffer->width + x;
    ctx->buffer->attr_buffer[pos] = colors;
}

void ahcon_draw_box(ahcon_context_t *ctx, int x, int y, int w, int h, bool double_border) {
    if (!ctx || !ctx->buffer) return;
    
    char h_char = double_border ? AHCON_BOX_DOUBLE_HORIZONTAL : AHCON_BOX_SINGLE_HORIZONTAL;
    char v_char = double_border ? AHCON_BOX_DOUBLE_VERTICAL : AHCON_BOX_SINGLE_VERTICAL;
    char tl_char = double_border ? AHCON_BOX_DOUBLE_TOP_LEFT : AHCON_BOX_SINGLE_TOP_LEFT;
    char tr_char = double_border ? AHCON_BOX_DOUBLE_TOP_RIGHT : AHCON_BOX_SINGLE_TOP_RIGHT;
    char bl_char = double_border ? AHCON_BOX_DOUBLE_BOTTOM_LEFT : AHCON_BOX_SINGLE_BOTTOM_LEFT;
    char br_char = double_border ? AHCON_BOX_DOUBLE_BOTTOM_RIGHT : AHCON_BOX_SINGLE_BOTTOM_RIGHT;
    
    // Draw corners
    ahcon_set_char_at(ctx, x, y, tl_char);
    ahcon_set_char_at(ctx, x + w - 1, y, tr_char);
    ahcon_set_char_at(ctx, x, y + h - 1, bl_char);
    ahcon_set_char_at(ctx, x + w - 1, y + h - 1, br_char);
    
    // Draw horizontal lines
    for (int i = x + 1; i < x + w - 1; i++) {
        ahcon_set_char_at(ctx, i, y, h_char);
        ahcon_set_char_at(ctx, i, y + h - 1, h_char);
    }
    
    // Draw vertical lines
    for (int i = y + 1; i < y + h - 1; i++) {
        ahcon_set_char_at(ctx, x, i, v_char);
        ahcon_set_char_at(ctx, x + w - 1, i, v_char);
    }
}

void ahcon_refresh(ahcon_context_t *ctx) {
    if (!ctx || !ctx->tui_context) return;
    
    // Copy console buffer to TUI context
    memcpy(ctx->tui_context->screen_buffer, ctx->buffer->text_buffer, 
           ctx->buffer->width * ctx->buffer->height);
    memcpy(ctx->tui_context->color_buffer, ctx->buffer->attr_buffer, 
           ctx->buffer->width * ctx->buffer->height * sizeof(ahtui_colorpair_t));
    
    ahtui_render(ctx->tui_context);
}

void ahcon_get_size(ahcon_context_t *ctx, int *width, int *height) {
    if (!ctx || !ctx->buffer || !width || !height) return;
    
    *width = ctx->buffer->width;
    *height = ctx->buffer->height;
}

bool ahcon_is_valid_pos(ahcon_context_t *ctx, int x, int y) {
    if (!ctx || !ctx->buffer) return false;
    
    return (x >= 0 && x < ctx->buffer->width && y >= 0 && y < ctx->buffer->height);
}
