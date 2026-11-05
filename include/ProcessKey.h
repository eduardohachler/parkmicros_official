#pragma once
#include "System.h"

#define KEY_CONFIRM 'A'
#define KEY_BACK 'B'
#define KEY_BACKSPACE 'C'

void ProcessKey_Relogio(unsigned int tecla, SystemState* state);

void ProcessKey_DigitarPlaca(unsigned int tecla, SystemState* state);

void ProcessKey_EscolherModalidade(unsigned int tecla, SystemState* state);

void ProcessKey_Pagamento(unsigned int tecla, SystemState* state);

void ProcessKey_CartaoSenha(unsigned int tecla, SystemState* state);

void ProcessKey_SetCartao(const char* cartao);

void ProcessKey_AdminMenu(unsigned int tecla, SystemState* state);

void ProcessKey_AdminSenha(unsigned int tecla, SystemState* state);

void ProcessKey_AdminHora(unsigned int tecla, SystemState* state);

void ProcessKey_AdminMultas(unsigned int tecla, SystemState* state);

void ProcessKey_AdminFeriado(unsigned int tecla, SystemState* state);

char* ProcessKey_GetSenhaCartao();

void ProcessKey_AdminBloqueio(unsigned int tecla, SystemState* state);

void ProcessKey_DesejaComprovante(unsigned int tecla, SystemState* state);