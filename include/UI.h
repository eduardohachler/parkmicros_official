#pragma once
#include <avr/pgmspace.h>
#include <stdbool.h>

#define TECLA_CONFIRMA 'A'
#define TECLA_VOLTAR 'B'
#define TECLA_APAGAR 'C'

typedef enum {
    INPUT_WAITING,   // Usuário digitou uma letra ou apagou, continua na tela
    INPUT_CONFIRMED, // Usuário apertou 'A' (Confirmar)
    INPUT_CANCELLED  // Usuário apertou 'B' (Voltar)
} InputResult;

InputResult ProcessInputPlaca(unsigned int tecla, char* buffer, uint8_t max_len);
InputResult ProcessNumericInput(unsigned int tecla, char* buffer, uint8_t max_len);

void DrawGenericInput(const char* titulo, const char* buffer, bool is_password);

void DrawLoopText(const char* text, uint8_t row, uint32_t current_time, bool first_screen_draw);

void SetLoopText(const char* text);
