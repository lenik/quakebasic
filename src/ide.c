#include "ahtui.h"
#include "ahcon.h"
#include "lexer.h"
#include "parser.h"
#include "interpreter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    ahtui_context_t *tui;
    ahcon_context_t *console;
    ahtui_window_t *main_window;
    ahtui_window_t *editor_window;
    ahtui_window_t *output_window;
    ahtui_widget_t *menu_bar;
    ahtui_widget_t *status_bar;
    ahtui_widget_t *editor_text;
    ahtui_widget_t *output_text;
    interpreter_t interpreter;
    char *program_text;
    bool running;
} quakebasic_ide_t;

// Forward declarations
void ide_menu_callback(ahtui_widget_t *widget, ahtui_event_t *event, void *userdata);
void ide_handle_key(quakebasic_ide_t *ide, ahtui_event_t *event);
void ide_run_program(quakebasic_ide_t *ide);
void ide_clear_output(quakebasic_ide_t *ide);

quakebasic_ide_t* ide_create(void) {
    quakebasic_ide_t *ide = malloc(sizeof(quakebasic_ide_t));
    if (!ide) return NULL;
    
    // Initialize TUI context
    ide->tui = ahtui_init();
    if (!ide->tui) {
        free(ide);
        return NULL;
    }
    
    // Initialize console context
    ide->console = ahcon_init(ide->tui->screen_width, ide->tui->screen_height);
    if (!ide->console) {
        ahtui_shutdown(ide->tui);
        free(ide);
        return NULL;
    }
    
    // Initialize interpreter
    qb_error_t error = interpreter_init(&ide->interpreter);
    if (error != QB_OK) {
        ahcon_shutdown(ide->console);
        ahtui_shutdown(ide->tui);
        free(ide);
        return NULL;
    }
    
    ide->program_text = malloc(8192);
    if (!ide->program_text) {
        interpreter_shutdown(&ide->interpreter);
        ahcon_shutdown(ide->console);
        ahtui_shutdown(ide->tui);
        free(ide);
        return NULL;
    }
    strcpy(ide->program_text, "PRINT \"Hello, QuakeBasic!\"\n");
    
    ide->running = true;
    
    // Create main window (full screen)
    ide->main_window = ahtui_create_window(ide->tui, "QuakeBasic IDE", 
                                          0, 0, 
                                          ide->tui->screen_width, 
                                          ide->tui->screen_height);
    ide->main_window->has_border = false;
    
    // Create menu bar
    const char *menu_items[] = {"File", "Edit", "Run", "Help"};
    ide->menu_bar = ahtui_create_menu(ide->main_window, menu_items, 4, 0, 0);
    ahtui_set_widget_colors(ide->menu_bar, AHTUI_COLOR_BLACK, AHTUI_COLOR_LIGHT_GRAY);
    
    // Create editor window (top half)
    int editor_height = (ide->tui->screen_height - 3) / 2;
    ide->editor_window = ahtui_create_window(ide->tui, "Editor", 
                                           1, 2, 
                                           ide->tui->screen_width - 2, 
                                           editor_height);
    
    // Create output window (bottom half)
    int output_y = 2 + editor_height + 1;
    int output_height = ide->tui->screen_height - output_y - 2;
    ide->output_window = ahtui_create_window(ide->tui, "Output", 
                                           1, output_y, 
                                           ide->tui->screen_width - 2, 
                                           output_height);
    
    // Create editor text area
    ide->editor_text = ahtui_create_textbox(ide->editor_window, ide->program_text, 
                                          1, 1, 
                                          ide->editor_window->rect.w - 4, 
                                          ide->editor_window->rect.h - 3);
    ahtui_set_widget_colors(ide->editor_text, AHTUI_COLOR_WHITE, AHTUI_COLOR_BLUE);
    
    // Create output text area
    ide->output_text = ahtui_create_textbox(ide->output_window, "Ready.\n", 
                                          1, 1, 
                                          ide->output_window->rect.w - 4, 
                                          ide->output_window->rect.h - 3);
    ahtui_set_widget_colors(ide->output_text, AHTUI_COLOR_LIGHT_GREEN, AHTUI_COLOR_BLACK);
    
    // Create status bar
    ide->status_bar = ahtui_create_statusbar(ide->main_window, 
                                           "F1=Help F2=Save F5=Run F10=Menu ESC=Exit");
    ahtui_set_widget_colors(ide->status_bar, AHTUI_COLOR_BLACK, AHTUI_COLOR_LIGHT_GRAY);
    
    return ide;
}

void ide_destroy(quakebasic_ide_t *ide) {
    if (!ide) return;
    
    interpreter_shutdown(&ide->interpreter);
    free(ide->program_text);
    ahcon_shutdown(ide->console);
    ahtui_shutdown(ide->tui);
    free(ide);
}

void ide_run(quakebasic_ide_t *ide) {
    if (!ide) return;
    
    while (ide->running) {
        ahtui_event_t event;
        while (ahtui_poll_event(ide->tui, &event)) {
            switch (event.type) {
                case AHTUI_EVENT_QUIT:
                    ide->running = false;
                    break;
                    
                case AHTUI_EVENT_KEY:
                    ide_handle_key(ide, &event);
                    break;
                    
                default:
                    break;
            }
        }
        
        ahtui_render(ide->tui);
    }
}

void ide_handle_key(quakebasic_ide_t *ide, ahtui_event_t *event) {
    int key = event->key.key;
    
    switch (key) {
        case AHTUI_KEY_ESC:
            ide->running = false;
            break;
            
        case AHTUI_KEY_F1:
            ahtui_set_widget_text(ide->output_text, 
                "QuakeBasic IDE Help\n"
                "F1 = Help\n"
                "F2 = Save program\n"
                "F5 = Run program\n"
                "F10 = Menu\n"
                "ESC = Exit\n");
            break;
            
        case AHTUI_KEY_F2:
            ahtui_set_widget_text(ide->output_text, "Save functionality not implemented yet.\n");
            break;
            
        case AHTUI_KEY_F5:
            ide_run_program(ide);
            break;
            
        case AHTUI_KEY_F10:
            ahtui_set_widget_text(ide->output_text, "Menu functionality not implemented yet.\n");
            break;
            
        default:
            // Handle text input for editor
            if (key >= 32 && key <= 126) { // Printable characters
                // Simple text input - append character
                int len = strlen(ide->program_text);
                if (len < 8190) {
                    ide->program_text[len] = (char)key;
                    ide->program_text[len + 1] = '\0';
                    ahtui_set_widget_text(ide->editor_text, ide->program_text);
                }
            } else if (key == AHTUI_KEY_BACKSPACE) {
                // Remove last character
                int len = strlen(ide->program_text);
                if (len > 0) {
                    ide->program_text[len - 1] = '\0';
                    ahtui_set_widget_text(ide->editor_text, ide->program_text);
                }
            } else if (key == AHTUI_KEY_ENTER) {
                // Add newline
                int len = strlen(ide->program_text);
                if (len < 8190) {
                    ide->program_text[len] = '\n';
                    ide->program_text[len + 1] = '\0';
                    ahtui_set_widget_text(ide->editor_text, ide->program_text);
                }
            }
            break;
    }
}

void ide_run_program(quakebasic_ide_t *ide) {
    if (!ide || !ide->program_text) return;
    
    ahtui_set_widget_text(ide->output_text, "Running program...\n");
    ahtui_render(ide->tui);
    
    // Initialize lexer
    lexer_t lexer;
    lexer_init(&lexer, ide->program_text);
    
    // Initialize parser
    parser_t parser;
    parser_init(&parser, &lexer);
    
    // Parse program
    ast_node_t *program = parser_parse_program(&parser);
    
    if (parser.had_error) {
        ahtui_set_widget_text(ide->output_text, "Parse errors encountered.\n");
        if (program) ast_free_node(program);
        return;
    }
    
    // Execute program
    qb_error_t error = interpreter_execute(&ide->interpreter, program);
    
    char output_buffer[1024];
    if (error == QB_OK) {
        snprintf(output_buffer, sizeof(output_buffer), 
                "Program executed successfully.\n");
    } else {
        snprintf(output_buffer, sizeof(output_buffer), 
                "Runtime error: %d\n", error);
    }
    
    ahtui_set_widget_text(ide->output_text, output_buffer);
    
    // Cleanup
    if (program) ast_free_node(program);
}

void ide_clear_output(quakebasic_ide_t *ide) {
    if (!ide) return;
    ahtui_set_widget_text(ide->output_text, "");
}

// Public interface function
int quakebasic_ide_main(void) {
    quakebasic_ide_t *ide = ide_create();
    if (!ide) {
        fprintf(stderr, "Failed to create QuakeBasic IDE\n");
        return 1;
    }
    
    ide_run(ide);
    ide_destroy(ide);
    
    return 0;
}
