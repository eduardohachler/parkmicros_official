#include "UI.h"
#include "Misc.h"
#include "Date.h"
#include "Display.h"
#include <avr/pgmspace.h>
#include <stdbool.h>
#include "System.h"
#include "ProcessKey.h"
#include "Serial.h"

const char PROGMEM t9_map[10][6] = {
    "0",       // 0
    "1",       // 1
    "2ABC",    // 2
    "3DEF",    // 3
    "4GHI",    // 4
    "5JKL",    // 5
    "6MNO",    // 6
    "7PQRS",   // 7
    "8TUV",    // 8
    "9WXYZ"    // 9
};

// InputResult ProcessInputPlaca(unsigned int tecla, char* buffer, uint8_t max_len) {
//     static unsigned int last_key = 0;
//     static uint8_t toques = 0;
//     static uint32_t last_key_time = 0;
//     char char_pressed = MapKeyToChar(tecla);
//     if (char_pressed == '\0') return INPUT_WAITING;
//     // Comandos de navegação
//     if (char_pressed == KEY_CONFIRM) {
//         last_key = 0;
//         return INPUT_CONFIRMED;
//     }
//     uint8_t len = strlen(buffer);
//     // Comando de apagar
//     if (char_pressed == KEY_BACKSPACE) {
//         last_key = 0;
//         if (len > 0) {
//             buffer[len - 1] = '\0';
//         } else {
//             return INPUT_CANCELLED;
//         }
//         return INPUT_WAITING;
//     }
//     // mini máquina de estados para teclado
//     if (char_pressed >= '0' && char_pressed <= '9') {
//         uint32_t current_time = get_millis();
//         uint8_t indice = char_pressed - '0';
//         // caso aperte a mesma tecla rapidamente
//         if (tecla == last_key && (current_time - last_key_time) < 900) {
//             toques++;
//             // caso algum imbecil aperte mais de 4 vezes
//             uint8_t limite_char = strlen(t9_map[indice]);
//             toques = toques % limite_char;
//             if (len > 0) {
//                 buffer[len - 1] = t9_map[indice][toques];
//             }
//         // demorou para apertar a mesma tecla, ou apertou uma tecla diferente
//         } else {
//             if (len < max_len) {
//                 buffer[len] = t9_map[indice][0];
//                 buffer[len + 1] = '\0';
//                 toques = 0;
//             }
//         }
//         last_key = tecla;
//         last_key_time = current_time;
//     }
//     return INPUT_WAITING;
// }

InputResult ProcessInputPlaca(unsigned int tecla, char* buffer, uint8_t max_len) {
    static unsigned int last_key = 0;
    static uint8_t toques = 0;
    static uint32_t last_key_time = 0;
    
    char char_pressed = MapKeyToChar(tecla);

    if (char_pressed == '\0') return INPUT_WAITING;

    // Comandos de navegação
    if (char_pressed == KEY_CONFIRM) {
        last_key = 0;
        return INPUT_CONFIRMED;
    }

    uint8_t len = strlen(buffer);
    // Comando de apagar
    if (char_pressed == KEY_BACKSPACE) {
        last_key = 0;
        if (len > 0) {
            buffer[len - 1] = '\0';
        } else {
            return INPUT_CANCELLED;
        }
        return INPUT_WAITING;
    }

    // mini máquina de estados para teclado
    if (char_pressed >= '0' && char_pressed <= '9') {
        uint32_t current_time = get_millis();
        uint8_t indice = char_pressed - '0';

        // caso aperte a mesma tecla rapidamente
        if (tecla == last_key && (current_time - last_key_time) < 900) {
            toques++;
            // caso algum imbecil aperte mais de 4 vezes
            uint8_t limite_char = strlen_P(t9_map[indice]);
            toques = toques % limite_char;
            if (len > 0) {
                buffer[len - 1] = pgm_read_byte(&t9_map[indice][toques]);
            }
        // demorou para apertar a mesma tecla, ou apertou uma tecla diferente
        } else {
            if (len < max_len) {
                buffer[len] = pgm_read_byte(&t9_map[indice][0]);
                buffer[len + 1] = '\0';
                toques = 0;
            }
        }
        last_key = tecla;
        last_key_time = current_time;
    }
    
    return INPUT_WAITING;
}

InputResult ProcessNumericInput(unsigned int tecla, char* buffer, uint8_t max_len) {
    char char_pressed = MapKeyToChar(tecla);
    if (char_pressed == '\0') return INPUT_WAITING;
    if (char_pressed == KEY_CONFIRM) return INPUT_CONFIRMED;

    uint8_t len = strlen(buffer);

    if (char_pressed == KEY_BACK) {
        if (len > 0) buffer[len - 1] = '\0';
        else return INPUT_CANCELLED;
        return INPUT_WAITING;
    }

    // Apenas concatena o número, sem lógica de toques múltiplos
    if (char_pressed >= '0' && char_pressed <= '9') {
        if (len < max_len) {
            buffer[len] = char_pressed;
            buffer[len + 1] = '\0';
        }
    }
    return INPUT_WAITING;
}

void DrawGenericInput(PGM_P titulo, const char* buffer, bool is_password) {
    clear_display();
    
    // Desenha o título na primeira linha
    display_set_cursor_position(1, 0); 
    display_send_text_P(titulo); // O cast evita warnings dependendo do compilador
    
    // Desenha o texto (ou asteriscos) na segunda linha
    display_set_cursor_position(2, 0);
    
    if (is_password) {
        for (uint8_t i = 0; i < strlen(buffer); i++) {
            display_send_text("*");
        }
    } else {
        display_send_text((char*)buffer);
        Serial_Debug((const char*)buffer);
    }
}

// Variáveis de controle para texto em loop.
#define FIRST_LOOP_TIME 1000 // 1 segundo
#define LOOP_TICK_TIME 400

uint8_t loop_text_index = 0;
uint8_t loop_text_size = 0;
uint32_t loop_text_next_update = 0;

// Usar apenas quando houver certeza que o texto é maior que o display.
void DrawLoopText(const char* text, uint8_t row, uint32_t current_time, bool first_screen_draw) {
    if (first_screen_draw) {
        loop_text_size = strlen(text);
        loop_text_next_update = FIRST_LOOP_TIME + current_time;
        loop_text_index = 0;
        display_set_cursor_position(row, 0);
        for (int i = 0; i < 16; i++) {
            display_send_comand_data(text[i], 1);
        }
        return;
    }
    if (loop_text_next_update <= current_time) {
        loop_text_index++;

        if (loop_text_index + 16 > loop_text_size) {
            loop_text_index = 0;
        }
        if (loop_text_index == 0 || loop_text_index + 16 == loop_text_size) {
            loop_text_next_update = current_time + FIRST_LOOP_TIME;
        } else {
            loop_text_next_update = current_time + LOOP_TICK_TIME;
        }

        display_set_cursor_position(row, 0);
        for (int i = 0; i < 16; i++) {
            display_send_comand_data(text[loop_text_index + i], 1);
        }
    }
}

