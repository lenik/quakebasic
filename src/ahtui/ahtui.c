#define _GNU_SOURCE
#include "ahtui.h"
#include "hal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ANSI color codes for terminal output
static const char* ansi_colors[] = {
    "\033[30m", // Black
    "\033[34m", // Blue
    "\033[32m", // Green
    "\033[36m", // Cyan
    "\033[31m", // Red
    "\033[35m", // Magenta
    "\033[33m", // Brown/Yellow
    "\033[37m", // Light Gray
    "\033[90m", // Dark Gray
    "\033[94m", // Light Blue
    "\033[92m", // Light Green
    "\033[96m", // Light Cyan
    "\033[91m", // Light Red
    "\033[95m", // Light Magenta
    "\033[93m", // Yellow
    "\033[97m"  // White
};

static const char* ansi_bg_colors[] = {
    "\033[40m", // Black
    "\033[44m", // Blue
    "\033[42m", // Green
    "\033[46m", // Cyan
    "\033[41m", // Red
    "\033[45m", // Magenta
    "\033[43m", // Brown/Yellow
    "\033[47m", // Light Gray
    "\033[100m", // Dark Gray
    "\033[104m", // Light Blue
    "\033[102m", // Light Green
    "\033[106m", // Light Cyan
    "\033[101m", // Light Red
    "\033[105m", // Light Magenta
    "\033[103m", // Yellow
    "\033[107m"  // White
};

ahtui_context_t* ahtui_init(void) {
    ahtui_context_t *ctx = malloc(sizeof(ahtui_context_t));
    if (!ctx) return NULL;
    
    // Get screen dimensions
    console_get_size(&ctx->screen_width, &ctx->screen_height);
    
    // Initialize screen buffers
    int buffer_size = ctx->screen_width * ctx->screen_height;
    ctx->screen_buffer = malloc(buffer_size);
    ctx->color_buffer = malloc(buffer_size * sizeof(ahtui_colorpair_t));
    
    if (!ctx->screen_buffer || !ctx->color_buffer) {
        free(ctx->screen_buffer);
        free(ctx->color_buffer);
        free(ctx);
        return NULL;
    }
    
    // Clear buffers
    memset(ctx->screen_buffer, ' ', buffer_size);
    for (int i = 0; i < buffer_size; i++) {
        ctx->color_buffer[i] = ahtui_make_colorpair(AHTUI_COLOR_WHITE, AHTUI_COLOR_BLACK);
    }
    
    ctx->windows = NULL;
    ctx->active_window = NULL;
    ctx->running = true;
    
    // Initialize console
    console_init();
    console_clear();
    
    return ctx;
}

void ahtui_shutdown(ahtui_context_t *ctx) {
    if (!ctx) return;
    
    // Destroy all windows
    while (ctx->windows) {
        ahtui_destroy_window(ctx->windows);
    }
    
    free(ctx->screen_buffer);
    free(ctx->color_buffer);
    
    console_shutdown();
    free(ctx);
}

void ahtui_run(ahtui_context_t *ctx) {
    if (!ctx) return;
    
    while (ctx->running) {
        ahtui_event_t event;
        while (ahtui_poll_event(ctx, &event)) {
            if (event.type == AHTUI_EVENT_QUIT) {
                ctx->running = false;
                break;
            }
            
            // Handle events for active window
            if (ctx->active_window && ctx->active_window->focused_widget) {
                ahtui_widget_t *widget = ctx->active_window->focused_widget;
                if (widget->callback) {
                    widget->callback(widget, &event, widget->userdata);
                }
            }
        }
        
        ahtui_render(ctx);
    }
}

bool ahtui_poll_event(ahtui_context_t *ctx, ahtui_event_t *event) {
    if (!ctx || !event) return false;
    
    int key = console_get_key();
    if (key > 0) {
        event->type = AHTUI_EVENT_KEY;
        event->key.key = key;
        event->key.shift = false;
        event->key.ctrl = false;
        event->key.alt = false;
        
        // Handle special keys
        if (key == AHTUI_KEY_ESC) {
            event->type = AHTUI_EVENT_QUIT;
        }
        
        return true;
    }
    
    return false;
}

void ahtui_render(ahtui_context_t *ctx) {
    if (!ctx) return;
    
    // Clear screen buffer
    int buffer_size = ctx->screen_width * ctx->screen_height;
    memset(ctx->screen_buffer, ' ', buffer_size);
    for (int i = 0; i < buffer_size; i++) {
        ctx->color_buffer[i] = ahtui_make_colorpair(AHTUI_COLOR_WHITE, AHTUI_COLOR_BLACK);
    }
    
    // Render all visible windows
    ahtui_window_t *window = ctx->windows;
    while (window) {
        if (window->visible) {
            // Render window border
            if (window->has_border) {
                ahtui_draw_box(ctx, window->rect, window->colors, false);
                
                // Draw title
                if (window->title) {
                    int title_x = window->rect.x + 2;
                    int title_y = window->rect.y;
                    ahtui_draw_text(ctx, window->title, title_x, title_y, window->colors);
                }
            }
            
            // Render widgets
            ahtui_widget_t *widget = window->widgets;
            while (widget) {
                if (widget->visible) {
                    ahtui_rect_t widget_rect = widget->rect;
                    widget_rect.x += window->rect.x + (window->has_border ? 1 : 0);
                    widget_rect.y += window->rect.y + (window->has_border ? 1 : 0);
                    
                    switch (widget->type) {
                        case AHTUI_WIDGET_LABEL:
                        case AHTUI_WIDGET_BUTTON:
                            if (widget->text) {
                                ahtui_draw_text(ctx, widget->text, widget_rect.x, widget_rect.y, widget->colors);
                            }
                            break;
                        case AHTUI_WIDGET_TEXTBOX:
                            ahtui_draw_box(ctx, widget_rect, widget->colors, false);
                            if (widget->text) {
                                ahtui_draw_text(ctx, widget->text, widget_rect.x + 1, widget_rect.y, widget->colors);
                            }
                            break;
                        default:
                            break;
                    }
                }
                widget = widget->next;
            }
        }
        window = window->next;
    }
    
    // Output to console
    console_set_position(0, 0);
    ahtui_colorpair_t last_colors = {AHTUI_COLOR_WHITE, AHTUI_COLOR_BLACK};
    
    for (int y = 0; y < ctx->screen_height; y++) {
        for (int x = 0; x < ctx->screen_width; x++) {
            int pos = y * ctx->screen_width + x;
            char c = ctx->screen_buffer[pos];
            ahtui_colorpair_t colors = ctx->color_buffer[pos];
            
            // Change colors if needed
            if (colors.fg != last_colors.fg || colors.bg != last_colors.bg) {
                printf("%s%s", ansi_colors[colors.fg], ansi_bg_colors[colors.bg]);
                last_colors = colors;
            }
            
            putchar(c);
        }
    }
    
    printf("\033[0m"); // Reset colors
    fflush(stdout);
}

ahtui_window_t* ahtui_create_window(ahtui_context_t *ctx, const char *title, int x, int y, int w, int h) {
    if (!ctx) return NULL;
    
    ahtui_window_t *window = malloc(sizeof(ahtui_window_t));
    if (!window) return NULL;
    
    window->title = title ? strdup(title) : NULL;
    window->rect = (ahtui_rect_t){x, y, w, h};
    window->colors = ahtui_make_colorpair(AHTUI_COLOR_WHITE, AHTUI_COLOR_BLUE);
    window->visible = true;
    window->has_border = true;
    window->has_shadow = false;
    window->widgets = NULL;
    window->focused_widget = NULL;
    window->context = ctx;
    
    // Add to window list
    window->next = ctx->windows;
    ctx->windows = window;
    
    // Set as active window
    ctx->active_window = window;
    
    return window;
}

void ahtui_destroy_window(ahtui_window_t *window) {
    if (!window) return;
    
    // Remove from context's window list
    if (window->context) {
        ahtui_window_t **current = &window->context->windows;
        while (*current) {
            if (*current == window) {
                *current = window->next;
                break;
            }
            current = &(*current)->next;
        }
        
        // Update active window if needed
        if (window->context->active_window == window) {
            window->context->active_window = window->context->windows;
        }
    }
    
    // Destroy all widgets
    while (window->widgets) {
        ahtui_destroy_widget(window->widgets);
    }
    
    free(window->title);
    free(window);
}

ahtui_widget_t* ahtui_create_label(ahtui_window_t *window, const char *text, int x, int y, int w, int h) {
    if (!window) return NULL;
    
    ahtui_widget_t *widget = malloc(sizeof(ahtui_widget_t));
    if (!widget) return NULL;
    
    widget->type = AHTUI_WIDGET_LABEL;
    widget->rect = (ahtui_rect_t){x, y, w, h};
    widget->colors = ahtui_make_colorpair(AHTUI_COLOR_WHITE, AHTUI_COLOR_BLACK);
    widget->text = text ? strdup(text) : NULL;
    widget->visible = true;
    widget->focused = false;
    widget->enabled = true;
    widget->callback = NULL;
    widget->userdata = NULL;
    widget->parent = window;
    
    // Add to window's widget list
    widget->next = window->widgets;
    window->widgets = widget;
    
    return widget;
}

ahtui_widget_t* ahtui_create_button(ahtui_window_t *window, const char *text, int x, int y, int w, int h, ahtui_callback_t callback) {
    ahtui_widget_t *widget = ahtui_create_label(window, text, x, y, w, h);
    if (widget) {
        widget->type = AHTUI_WIDGET_BUTTON;
        widget->colors = ahtui_make_colorpair(AHTUI_COLOR_BLACK, AHTUI_COLOR_LIGHT_GRAY);
        widget->callback = callback;
    }
    return widget;
}

void ahtui_destroy_widget(ahtui_widget_t *widget) {
    if (!widget) return;
    
    // Remove from parent's widget list
    if (widget->parent) {
        ahtui_widget_t **current = &widget->parent->widgets;
        while (*current) {
            if (*current == widget) {
                *current = widget->next;
                break;
            }
            current = &(*current)->next;
        }
    }
    
    free(widget->text);
    free(widget);
}

ahtui_colorpair_t ahtui_make_colorpair(ahtui_color_t fg, ahtui_color_t bg) {
    return (ahtui_colorpair_t){fg, bg};
}

void ahtui_draw_box(ahtui_context_t *ctx, ahtui_rect_t rect, ahtui_colorpair_t colors, bool double_border) {
    if (!ctx) return;
    
    char h_char = double_border ? '=' : '-';
    char v_char = '|';
    char corner_char = '+';
    
    // Draw horizontal lines
    for (int x = rect.x; x < rect.x + rect.w; x++) {
        if (x >= 0 && x < ctx->screen_width) {
            if (rect.y >= 0 && rect.y < ctx->screen_height) {
                int pos = rect.y * ctx->screen_width + x;
                ctx->screen_buffer[pos] = (x == rect.x || x == rect.x + rect.w - 1) ? corner_char : h_char;
                ctx->color_buffer[pos] = colors;
            }
            if (rect.y + rect.h - 1 >= 0 && rect.y + rect.h - 1 < ctx->screen_height) {
                int pos = (rect.y + rect.h - 1) * ctx->screen_width + x;
                ctx->screen_buffer[pos] = (x == rect.x || x == rect.x + rect.w - 1) ? corner_char : h_char;
                ctx->color_buffer[pos] = colors;
            }
        }
    }
    
    // Draw vertical lines
    for (int y = rect.y + 1; y < rect.y + rect.h - 1; y++) {
        if (y >= 0 && y < ctx->screen_height) {
            if (rect.x >= 0 && rect.x < ctx->screen_width) {
                int pos = y * ctx->screen_width + rect.x;
                ctx->screen_buffer[pos] = v_char;
                ctx->color_buffer[pos] = colors;
            }
            if (rect.x + rect.w - 1 >= 0 && rect.x + rect.w - 1 < ctx->screen_width) {
                int pos = y * ctx->screen_width + (rect.x + rect.w - 1);
                ctx->screen_buffer[pos] = v_char;
                ctx->color_buffer[pos] = colors;
            }
        }
    }
}

void ahtui_draw_text(ahtui_context_t *ctx, const char *text, int x, int y, ahtui_colorpair_t colors) {
    if (!ctx || !text) return;
    
    int len = strlen(text);
    for (int i = 0; i < len; i++) {
        int pos_x = x + i;
        if (pos_x >= 0 && pos_x < ctx->screen_width && y >= 0 && y < ctx->screen_height) {
            int pos = y * ctx->screen_width + pos_x;
            ctx->screen_buffer[pos] = text[i];
            ctx->color_buffer[pos] = colors;
        }
    }
}

ahtui_widget_t* ahtui_create_textbox(ahtui_window_t *window, const char *text, int x, int y, int w, int h) {
    ahtui_widget_t *widget = ahtui_create_label(window, text, x, y, w, h);
    if (widget) {
        widget->type = AHTUI_WIDGET_TEXTBOX;
        widget->colors = ahtui_make_colorpair(AHTUI_COLOR_BLACK, AHTUI_COLOR_WHITE);
    }
    return widget;
}

ahtui_widget_t* ahtui_create_listbox(ahtui_window_t *window, int x, int y, int w, int h) {
    ahtui_widget_t *widget = ahtui_create_label(window, "", x, y, w, h);
    if (widget) {
        widget->type = AHTUI_WIDGET_LISTBOX;
        widget->colors = ahtui_make_colorpair(AHTUI_COLOR_BLACK, AHTUI_COLOR_WHITE);
    }
    return widget;
}

ahtui_widget_t* ahtui_create_menu(ahtui_window_t *window, const char *items[], int count, int x, int y) {
    if (!window || !items || count <= 0) return NULL;
    
    // Create menu text by concatenating items
    int total_len = 0;
    for (int i = 0; i < count; i++) {
        total_len += strlen(items[i]) + 3; // item + " | "
    }
    
    char *menu_text = malloc(total_len + 1);
    if (!menu_text) return NULL;
    
    strcpy(menu_text, "");
    for (int i = 0; i < count; i++) {
        strcat(menu_text, items[i]);
        if (i < count - 1) {
            strcat(menu_text, " | ");
        }
    }
    
    ahtui_widget_t *widget = ahtui_create_label(window, menu_text, x, y, total_len, 1);
    free(menu_text);
    
    if (widget) {
        widget->type = AHTUI_WIDGET_MENU;
        widget->colors = ahtui_make_colorpair(AHTUI_COLOR_BLACK, AHTUI_COLOR_LIGHT_GRAY);
    }
    return widget;
}

ahtui_widget_t* ahtui_create_statusbar(ahtui_window_t *window, const char *text) {
    if (!window) return NULL;
    
    ahtui_widget_t *widget = ahtui_create_label(window, text, 
                                              0, window->rect.h - 1, 
                                              window->rect.w, 1);
    if (widget) {
        widget->type = AHTUI_WIDGET_STATUSBAR;
        widget->colors = ahtui_make_colorpair(AHTUI_COLOR_BLACK, AHTUI_COLOR_LIGHT_GRAY);
    }
    return widget;
}

void ahtui_set_widget_text(ahtui_widget_t *widget, const char *text) {
    if (!widget) return;
    
    free(widget->text);
    widget->text = text ? strdup(text) : NULL;
}

void ahtui_set_widget_colors(ahtui_widget_t *widget, ahtui_color_t fg, ahtui_color_t bg) {
    if (!widget) return;
    
    widget->colors = ahtui_make_colorpair(fg, bg);
}

void ahtui_set_widget_focus(ahtui_widget_t *widget) {
    if (!widget || !widget->parent) return;
    
    // Clear focus from all widgets in the window
    ahtui_widget_t *w = widget->parent->widgets;
    while (w) {
        w->focused = false;
        w = w->next;
    }
    
    // Set focus to this widget
    widget->focused = true;
    widget->parent->focused_widget = widget;
}

void ahtui_show_window(ahtui_window_t *window) {
    if (window) {
        window->visible = true;
    }
}

void ahtui_hide_window(ahtui_window_t *window) {
    if (window) {
        window->visible = false;
    }
}

void ahtui_set_active_window(ahtui_context_t *ctx, ahtui_window_t *window) {
    if (ctx) {
        ctx->active_window = window;
    }
}
