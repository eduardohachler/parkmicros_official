#pragma once
#include "System.h"

#define KEY_CONFIRM 'A'
#define KEY_BACK 'B'
#define KEY_BACKSPACE 'C'

void ProcessKey_Relogio(unsigned int tecla, SystemState* state);
void ProcessKey_DigitarPlaca(unsigned int tecla, SystemState* state);
void ProcessKey_EscolherModalidade(unsigned int tecla, SystemState* state);
void ProcessKey_Pagamento(unsigned int tecla, SystemState* state);
void ProcessCoin_Pagamento(uint8_t centavos, SystemState* state);
void ProcessKey_CartaoSenha(unsigned int tecla, SystemState* state);
void ProcessKey_SetCartao(const char* cartao);
char* ProcessKey_GetSenhaCartao();