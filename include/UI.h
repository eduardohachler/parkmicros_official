#pragma once

typedef enum {
    INPUT_WAITING,   // Usuário digitou uma letra ou apagou, continua na tela
    INPUT_CONFIRMED, // Usuário apertou 'A' (Confirmar)
    INPUT_CANCELLED  // Usuário apertou 'B' (Voltar)
} InputResult;