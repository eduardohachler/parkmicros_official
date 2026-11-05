#pragma once
#include <avr/pgmspace.h>
#include <stdbool.h>

#define NUM_CARTOES_VIRTUAIS 5

typedef struct {
    char plate[8];
    uint16_t saldo_centavos;
} CartaoVirtual;

CartaoVirtual cartoes_virtuais[NUM_CARTOES_VIRTUAIS];

extern const char lista_placas_especiais[5][8] PROGMEM;

bool is_pcd_idoso(const char* plate);

char its_a_letter (char c);

char its_a_number (char c);

char plate_validation(char plate[]);

char MapKeyToChar(unsigned int tecla);

uint16_t get_seconds();

uint8_t Misc_ProcessVirtualCard(const char* plate, uint16_t cents);