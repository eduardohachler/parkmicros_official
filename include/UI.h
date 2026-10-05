#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    INPUT_WAITING,   
    INPUT_CONFIRMED, 
    INPUT_CANCELLED  
} InputResult;

InputResult ProcessGenericInput(unsigned int tecla, char* buffer, uint8_t max_len);
void DrawGenericInput(const char* titulo, const char* buffer, bool is_password);