#include "hal.h"
#include <stdio.h>
#include <stdlib.h>

static console_driver_t *console_driver = NULL;
static graphics_driver_t *graphics_driver = NULL;

void hal_init(void) {
    // Initialize HAL subsystem
}

void hal_shutdown(void) {
    if (console_driver && console_driver->shutdown) {
        console_driver->shutdown();
    }
    if (graphics_driver && graphics_driver->shutdown) {
        graphics_driver->shutdown();
    }
}

void hal_register_console_driver(console_driver_t *driver) {
    console_driver = driver;
}

void hal_register_graphics_driver(graphics_driver_t *driver) {
    graphics_driver = driver;
}

// Console wrapper functions
void console_init(void) {
    if (console_driver && console_driver->init) {
        console_driver->init();
    }
}

void console_shutdown(void) {
    if (console_driver && console_driver->shutdown) {
        console_driver->shutdown();
    }
}

void console_clear(void) {
    if (console_driver && console_driver->clear) {
        console_driver->clear();
    }
}

void console_write(const char *text) {
    if (console_driver && console_driver->write) {
        console_driver->write(text);
    } else {
        printf("%s", text);
    }
}

int console_get_key(void) {
    if (console_driver && console_driver->get_key) {
        return console_driver->get_key();
    }
    return getchar();
}

void console_get_size(int *w, int *h) {
    if (console_driver && console_driver->get_size) {
        console_driver->get_size(w, h);
    } else {
        *w = 80;
        *h = 25;
    }
}

void console_get_position(int *x, int *y) {
    if (console_driver && console_driver->get_position) {
        console_driver->get_position(x, y);
    } else {
        *x = 0;
        *y = 0;
    }
}

void console_set_position(int x, int y) {
    if (console_driver && console_driver->set_position) {
        console_driver->set_position(x, y);
    }
}

void console_write_at(int x, int y, const char *text) {
    if (console_driver && console_driver->write_at) {
        console_driver->write_at(x, y, text);
    } else {
        console_set_position(x, y);
        console_write(text);
    }
}

// Graphics wrapper functions
void gfx_init(void) {
    if (graphics_driver && graphics_driver->init) {
        graphics_driver->init();
    }
}

void gfx_shutdown(void) {
    if (graphics_driver && graphics_driver->shutdown) {
        graphics_driver->shutdown();
    }
}

int gfx_get_display_modes(graph_meminfo_t **modes) {
    if (graphics_driver && graphics_driver->get_display_modes) {
        return graphics_driver->get_display_modes(modes);
    }
    return 0;
}

int gfx_set_display_mode(int mode_index) {
    if (graphics_driver && graphics_driver->set_display_mode) {
        return graphics_driver->set_display_mode(mode_index);
    }
    return -1;
}

graph_meminfo_t gfx_get_meminfo(void) {
    if (graphics_driver && graphics_driver->get_meminfo) {
        return graphics_driver->get_meminfo();
    }
    graph_meminfo_t empty = {0};
    return empty;
}

int gfx_region_lock(int x, int y, int w, int h, void **ptr, size_t *size) {
    if (graphics_driver && graphics_driver->region_lock) {
        return graphics_driver->region_lock(x, y, w, h, ptr, size);
    }
    return -1;
}

void gfx_region_unlock(void) {
    if (graphics_driver && graphics_driver->region_unlock) {
        graphics_driver->region_unlock();
    }
}

void gfx_draw_pixel(int x, int y, uint32_t color) {
    if (graphics_driver && graphics_driver->draw_pixel) {
        graphics_driver->draw_pixel(x, y, color);
    }
}

void gfx_update(void) {
    if (graphics_driver && graphics_driver->update) {
        graphics_driver->update();
    }
}
