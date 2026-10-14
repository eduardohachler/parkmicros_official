#pragma once

#include <stdbool.h>

// Configura o hardware (chamada uma única vez no System_Init)
void Serial_Init(void);

// Funções de Transmissão (TX)
void Serial_SendChar(char data);
void Serial_SendString(const char* str);

// Funções de Recepção (RX)
bool Serial_Available(void);
char Serial_ReadChar(void);

void Serial_Debug(const char *format, ...);

