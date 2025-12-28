#ifndef HAL_H
#define HAL_H

#include "qb_types.h"

// Console Driver Interface
typedef struct {
    void (*init)(void);
    void (*shutdown)(void);
    void (*clear)(void);
    void (*write)(const char *text);
    int (*get_key)(void);
    void (*get_size)(int *w, int *h);
    void (*get_position)(int *x, int *y);
    void (*set_position)(int x, int y);
    void (*write_at)(int x, int y, const char *text);
} console_driver_t;

// Graphics memory info
typedef struct {
    int width;
    int height;
    int pitch;
    int bitdepth;
    int pixelformat; // RGB888, RGB565, indexed
} graph_meminfo_t;

// Graphics Driver Interface
typedef struct {
    void (*init)(void);
    void (*shutdown)(void);
    int (*get_display_modes)(graph_meminfo_t **modes);
    int (*set_display_mode)(int mode_index);
    graph_meminfo_t (*get_meminfo)(void);
    int (*region_lock)(int x, int y, int w, int h, void **ptr, size_t *size);
    void (*region_unlock)(void);
    void (*draw_pixel)(int x, int y, uint32_t color);
    void (*update)(void);
} graphics_driver_t;

// HAL initialization and driver registration
void hal_init(void);
void hal_shutdown(void);

// Console functions
void console_init(void);
void console_shutdown(void);
void console_clear(void);
void console_write(const char *text);
int console_get_key(void);
void console_get_size(int *w, int *h);
void console_get_position(int *x, int *y);
void console_set_position(int x, int y);
void console_write_at(int x, int y, const char *text);

// Graphics functions
void gfx_init(void);
void gfx_shutdown(void);
int gfx_get_display_modes(graph_meminfo_t **modes);
int gfx_set_display_mode(int mode_index);
graph_meminfo_t gfx_get_meminfo(void);
int gfx_region_lock(int x, int y, int w, int h, void **ptr, size_t *size);
void gfx_region_unlock(void);
void gfx_draw_pixel(int x, int y, uint32_t color);
void gfx_update(void);

// Driver registration
void hal_register_console_driver(console_driver_t *driver);
void hal_register_graphics_driver(graphics_driver_t *driver);

#endif // HAL_H
