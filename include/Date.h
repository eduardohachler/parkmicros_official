#pragma once
#include "System.h"

uint32_t get_millis();

void SystemTick_Init();

void RTC_Init(void);

void RTC_SetDate(uint8_t dia, uint8_t mes, uint16_t ano, uint8_t hora, uint8_t min);

void RTC_DrawDate(SystemState* state);

uint8_t Date_GetDayOfWeek(uint8_t dia, uint8_t mes, uint16_t ano);