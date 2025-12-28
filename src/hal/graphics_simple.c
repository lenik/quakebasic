#include "hal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Simple text-based graphics driver for demonstration
static graph_meminfo_t current_mode;
static char *framebuffer = NULL;
static bool graphics_initialized = false;

// Available graphics modes
static graph_meminfo_t graphics_modes[] = {
    {80, 25, 80, 8, 0},   // Mode 0: Text mode 80x25
    {320, 200, 320, 8, 0}, // Mode 1: Graphics 320x200x8
    {640, 480, 640, 8, 0}, // Mode 2: Graphics 640x480x8
};

static void simple_gfx_init(void) {
    graphics_initialized = true;
    current_mode = graphics_modes[0]; // Start in text mode
}

static void simple_gfx_shutdown(void) {
    if (framebuffer) {
        free(framebuffer);
        framebuffer = NULL;
    }
    graphics_initialized = false;
}

static int simple_gfx_get_display_modes(graph_meminfo_t **modes) {
    *modes = malloc(sizeof(graphics_modes));
    if (!*modes) return 0;
    
    memcpy(*modes, graphics_modes, sizeof(graphics_modes));
    return sizeof(graphics_modes) / sizeof(graph_meminfo_t);
}

static int simple_gfx_set_display_mode(int mode_index) {
    if (mode_index < 0 || mode_index >= (int)(sizeof(graphics_modes) / sizeof(graph_meminfo_t))) {
        return -1;
    }
    
    // Free old framebuffer
    if (framebuffer) {
        free(framebuffer);
        framebuffer = NULL;
    }
    
    current_mode = graphics_modes[mode_index];
    
    // Allocate new framebuffer for graphics modes
    if (mode_index > 0) {
        size_t buffer_size = current_mode.width * current_mode.height;
        framebuffer = calloc(buffer_size, 1);
        if (!framebuffer) {
            return -1;
        }
    }
    
    printf("Graphics mode set to %dx%d\n", current_mode.width, current_mode.height);
    return 0;
}

static graph_meminfo_t simple_gfx_get_meminfo(void) {
    return current_mode;
}

static int simple_gfx_region_lock(int x, int y, int w, int h, void **ptr, size_t *size) {
    (void)x; (void)y; (void)w; (void)h; // Unused parameters
    
    if (!framebuffer) {
        return -1;
    }
    
    *ptr = framebuffer;
    *size = current_mode.width * current_mode.height;
    return 0;
}

static void simple_gfx_region_unlock(void) {
    // Nothing to do for simple implementation
}

static void simple_gfx_draw_pixel(int x, int y, uint32_t color) {
    if (!framebuffer || x < 0 || y < 0 || x >= current_mode.width || y >= current_mode.height) {
        return;
    }
    
    int offset = y * current_mode.width + x;
    framebuffer[offset] = (char)(color & 0xFF);
}

static void simple_gfx_update(void) {
    if (!framebuffer) {
        return;
    }
    
    // Simple ASCII art representation of the framebuffer
    printf("Graphics Update (%dx%d):\n", current_mode.width, current_mode.height);
    
    // Show a small portion of the framebuffer as ASCII art
    int display_width = (current_mode.width > 40) ? 40 : current_mode.width;
    int display_height = (current_mode.height > 20) ? 20 : current_mode.height;
    
    for (int y = 0; y < display_height; y++) {
        for (int x = 0; x < display_width; x++) {
            int offset = y * current_mode.width + x;
            char pixel = framebuffer[offset];
            if (pixel == 0) {
                printf(" ");
            } else {
                printf("*");
            }
        }
        printf("\n");
    }
    printf("--- End Graphics ---\n");
}

static graphics_driver_t simple_graphics_driver = {
    .init = simple_gfx_init,
    .shutdown = simple_gfx_shutdown,
    .get_display_modes = simple_gfx_get_display_modes,
    .set_display_mode = simple_gfx_set_display_mode,
    .get_meminfo = simple_gfx_get_meminfo,
    .region_lock = simple_gfx_region_lock,
    .region_unlock = simple_gfx_region_unlock,
    .draw_pixel = simple_gfx_draw_pixel,
    .update = simple_gfx_update
};

graphics_driver_t* get_simple_graphics_driver(void) {
    return &simple_graphics_driver;
}
