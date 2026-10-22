#include "ProcessKey.h"
#include "System.h"
#include "Keyboard.h"
#include "Misc.h"
#include "UI.h"
#include <string.h>
#include "DrawScreen.h"
#include <stdlib.h>
#include "Comms.h"
#include "Date.h"
#include <avr/pgmspace.h>

// void ProcessKey_DigitarPlaca(unsigned int tecla, SystemState* system_state) {     // função para digitar a placa e avaliar se ela é verídica
//     InputResult res = ProcessInputPlaca(tecla, (char*)system_state->text_buffer, 7);   
//     if (res == INPUT_CANCELLED) {
//         System_SetScreen(SCREEN_RELOGIO);
//         system_state->text_buffer[0] = '\0';    
//     } else if (res == INPUT_CONFIRMED) {
//         if (strlen((char*)system_state->text_buffer) == 7) {
//             // Lógica de validação
//             if (plate_validation((char*)system_state->text_buffer)) {
//                 System_SetScreen(SCREEN_ESCOLHER_MODALIDADE);
//                 system_state->text_buffer[0] = '\0';
//             } else {
//                 DrawMessage("PLACA INVALIDA", 2000, system_state);
//                 system_state->text_buffer[0] = '\0';
//             }
//         } else {
//             DrawMessage("FALTAM NUMEROS", 2000, system_state);
//         }
//     }
//     // Se for só INPUT_WAITING, ele só atualiza a tela para mostrar a nova letra
//     system_state->update_display = 1;
// }

extern const char lista_placas_especiais[5][8];

void ProcessKey_Relogio(unsigned int tecla, SystemState* state) {
    System_SetScreen(SCREEN_DIGITAR_PLACA);
}

void ProcessKey_DigitarPlaca(unsigned int tecla, SystemState* system_state) {     // função para digitar a placa e avaliar se ela é verídica
    if (IS_KEY_SET(tecla, MK_KA)) { // Confirma
        if (strlen((char*)system_state->text_buffer) == 7) {
            // Lógica de validação
            if (plate_validation((char*)system_state->text_buffer)) {
                
                system_state->is_pcd_idoso = 0;     // verificação das placas pcd
                for (uint8_t i = 0; i < 5; i++) {
                    char placa_ram[8];
                    strcpy_P(placa_ram, lista_placas_especiais[i]); // vai essencialmente puxar da PROGMEM para a RAM
                    if (strcmp((char*)system_state->text_buffer, placa_ram) == 0) {
                        system_state->is_pcd_idoso = 1;
                        break;
                    }
                }
                
                System_SetScreen(SCREEN_ESCOLHER_MODALIDADE);

            } else {
                DrawMessage("PLACA INVALIDA", 2000, system_state);
                system_state->text_buffer[0] = '\0';
            }
        } else {
            DrawMessage("FALTAM NUMEROS", 2000, system_state);
        }
    }
    else if (IS_KEY_SET(tecla, MK_KB)) { // Volta
        System_SetScreen(SCREEN_RELOGIO);
        system_state->text_buffer[0] = '\0';
        system_state->valor_inserido = 0;   // caso desista totalmente, perderá as moedas
    }
    else { // Outra tecla.
        ProcessInputPlaca(tecla, (char*)system_state->text_buffer, 7);
    }
    
    // Se for só INPUT_WAITING, ele só atualiza a tela para mostrar a nova letra
    system_state->update_display = 1;
}

void ProcessKey_EscolherModalidade (unsigned int tecla, SystemState* state) { 
    if (IS_KEY_SET(tecla, MK_KB)) { // Volta
        System_SetScreen(SCREEN_DIGITAR_PLACA);
    }
    else if (IS_KEY_SET(tecla, MK_K1)) {     // tecla 1, para até 30 min
        state->modalidade_atual = 0; // código 0 - 30 min
        if (state->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "0"); // estacionamento gratuito para idosos / pcd
        } else {
            strcpy((char*)state->valor_pagar, "200"); // 30 minutos
        }
    }
    else if (IS_KEY_SET(tecla, MK_K2)) {        // tecla 2, para até 1H
        state->modalidade_atual = 1; // código 1 - 1 h
        if (state->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "200");
        } else {
            strcpy((char*)state->valor_pagar, "350");
        }
    }
    else if (IS_KEY_SET(tecla, MK_K3)) {        // tecla 3, para até 1H30 (normal) ou 2H (idoso)
        if (state->is_pcd_idoso) {
            state->modalidade_atual = 3; // código 3 - 2h
            strcpy((char*)state->valor_pagar, "350");
        } else {
            state->modalidade_atual = 2; // código 2 - 1h30min
            strcpy((char*)state->valor_pagar, "450");
        }
    }
    else if (IS_KEY_SET(tecla, MK_K4)) {        // tecla 4, para até 2H ou ilimitado idoso
        if (state->is_pcd_idoso) {
            state->modalidade_atual = 4; // código 4 - tempo ilimitado
            strcpy((char*)state->valor_pagar, "450");
        } else {
            state->modalidade_atual = 3; // código 3 - 2 horas
            strcpy((char*)state->valor_pagar, "600");
        }
    } else {
        return; // Botão inválido apertado
    }

    if (state->valor_pagar[0] != '\0') {
        if (strcmp((char*)state->valor_pagar, "0") == 0) {
            System_ProcessCoins(0);
        } else {
            System_SetScreen(SCREEN_PAGAMENTO);
        }
    }
}

void ProcessKey_Pagamento(unsigned int tecla, SystemState* state) {
    if (IS_KEY_SET(tecla, MK_KB)) { // Volta
        state->valor_pagar[0] = '\0';    // agora vai apagar a dívida da tela anterior, mas manterá o dinheiro
        System_SetScreen(SCREEN_ESCOLHER_MODALIDADE);
        
    }
}

void ProcessKey_AdminSenha (unsigned int tecla, SystemState* state) {
    InputResult res = ProcessInputPlaca(tecla, (char*)state->text_buffer, 5); 

    if (res == INPUT_CANCELLED) {
        // se o usuário pressionar B, volta para a tela anterior
        System_SetScreen(SCREEN_DIGITAR_PLACA);
        state->text_buffer[0] = '\0';       // Limpar o buffer de texto
    } else if (res == INPUT_CONFIRMED) {
        // caso ele aperte A, verificamos se a senha está correta
        if (strcmp((char*)state->text_buffer, "12345") == 0) { // senha correta
            System_SetScreen(SCREEN_ADMIN_MENU);
            state->text_buffer[0] = '\0';       // Limpar o buffer de texto
        } else {
            // senha incorreta, limpa a tela e aparece a mensagem de incorreta
            DrawMessage("SENHA INCORRETA", 2000, state);
            state->text_buffer[0] = '\0';       // Limpar o buffer de texto
        }
    } else {
        System_UpdateDisplay();
    }
}

// variáveis para guardar cartão e senha
static char cartao_inserido[7] = "";
static char senha_cartao[6] = "";

void ProcessKey_SetCartao(const char* cartao) {
    strcpy(cartao_inserido, cartao);
}

char* ProcessKey_GetSenhaCartao() {
    return senha_cartao;
}

void ProcessKey_CartaoSenha(unsigned int tecla, SystemState* state) {
    InputResult res = ProcessNumericInput(tecla, senha_cartao, 5);

    if (res == INPUT_CANCELLED) {   // caso aperte para voltar
        System_SetScreen(SCREEN_PAGAMENTO);
        senha_cartao[0] = '\0';
    }
    else if (res == INPUT_CONFIRMED) {
        if (strlen(senha_cartao) == 5) {
            Comms_SendReqPagCartao(cartao_inserido, senha_cartao, (char*)state->valor_pagar);

            DrawMessage("PROCESSANDO", 2000, state);
            senha_cartao[0] = '\0';
        } else {
            DrawMessage("SENHA PEQUENA", 1500, state);
        }
    }
    else {
        state->update_display = 1;      // atualiza a tela a cada asterisco digitado
    }
}