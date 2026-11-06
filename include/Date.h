#pragma once
#include "System.h"
#include <stdbool.h>

#define MAX_FERIADOS_EEPROM  10
#define MAX_BLOQUEIOS_EEPROM 10

uint32_t get_millis();

void SystemTick_Init();

void RTC_Init(void);

void RTC_SetDate(uint8_t dia, uint8_t mes, uint16_t ano, uint8_t hora, uint8_t min);

void RTC_DrawDate(SystemState* state);

uint8_t Date_GetDayOfWeek(uint8_t dia, uint8_t mes, uint16_t ano);

// Checagem e cadastro de múltiplos feriados e bloqueios na EEPROM
bool Date_IsFeriado(uint8_t dia, uint8_t mes);
bool Date_IsBloqueado(uint8_t dia, uint8_t mes);

// Retornam: 1 = Adicionado, 2 = Removido (se já existia), 0 = Memória cheia
uint8_t Date_ToggleFeriado(uint8_t dia, uint8_t mes);
uint8_t Date_ToggleBloqueio(uint8_t dia, uint8_t mes);

uint16_t RTC_GetSecondsSinceMidnight();