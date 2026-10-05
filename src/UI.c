#include "UI.h"
#include <avr/pgmspace.h>
#include <stdbool.h>

InputResult ProcessGenericInput(unsigned int tecla, char* buffer, uint8_t max_len) {
    char char_pressed = MapKeyToChar(tecla);
    
    if (char_pressed == '\0') return INPUT_WAITING;

    uint8_t len = strlen(buffer);

    // Comandos de navegação
    if (char_pressed == 'A') return INPUT_CONFIRMED;
    if (char_pressed == 'B') return INPUT_CANCELLED;
    
    // Comando de apagar
    if (char_pressed == 'C') {
        if (len > 0) {
            buffer[len - 1] = '\0';
        }
        return INPUT_WAITING;
    }

    // Digitação normal
    if (char_pressed != 'D' && char_pressed != '*' && char_pressed != '#') {
        if (len < max_len) {
            buffer[len] = char_pressed;
            buffer[len + 1] = '\0';
        }
    }
    
    return INPUT_WAITING;
}

void DrawGenericInput(const char* titulo, const char* buffer, bool is_password) {
    clear_display();
    
    // Desenha o título na primeira linha
    position_cursor(1, 0); 
    send_text((char*)titulo); // O cast evita warnings dependendo do compilador
    
    // Desenha o texto (ou asteriscos) na segunda linha
    position_cursor(2, 0);
    
    if (is_password) {
        for (uint8_t i = 0; i < strlen(buffer); i++) {
            send_text("*");
        }
    } else {
        send_text((char*)buffer);
    }
}