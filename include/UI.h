#pragma once
#include <avr/pgmspace.h>
#include <stdbool.h>

typedef enum {
    INPUT_WAITING,   // Usuário digitou uma letra ou apagou, continua na tela
    INPUT_CONFIRMED, // Usuário apertou 'A' (Confirmar)
    INPUT_CANCELLED  // Usuário apertou 'B' (Voltar)
} InputResult;

InputResult ProcessGenericInput(unsigned int tecla, char* buffer, uint8_t max_len);

void DrawGenericInput(const char* titulo, const char* buffer, bool is_password);

