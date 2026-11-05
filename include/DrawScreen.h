#pragma once
#include "System.h"

void DrawScreen_Relogio(SystemState* state);

void DrawScreen_DigitarPlaca(SystemState* state);

void DrawScreen_EscolherModalidade(SystemState* state);

void DrawScreen_Pagamento(SystemState* state);

void DrawMessage(PGM_P message, uint32_t duration_ms, SystemState* state);

void DrawMessage2Lines(const char* msg1, const char* msg2, uint32_t duration_ms, SystemState* state);

void DrawScreen_CartaoSenha(SystemState* state);

void DrawScreen_AdminMenu(SystemState* state);

void DrawScreen_AdminSenha(SystemState* state);

void DrawScreen_AdminHora(SystemState* state);

void DrawScreen_AdminMultas(SystemState* state);

void DrawScreen_AdminFeriado(SystemState* state);

void DrawScreen_AdminBloqueio(SystemState* state);

void DrawScreen_DesejaComprovante(SystemState* state);
