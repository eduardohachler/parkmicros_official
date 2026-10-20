#include "ProcessKey.h"
#include "System.h"
#include "Keyboard.h"
#include "Misc.h"
#include "UI.h"
#include <string.h>
#include "DrawScreen.h"
#include <stdlib.h>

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

void ProcessKey_Relogio(unsigned int tecla, SystemState* state) {
    System_SetScreen(SCREEN_DIGITAR_PLACA);
}

void ProcessKey_DigitarPlaca(unsigned int tecla, SystemState* system_state) {     // função para digitar a placa e avaliar se ela é verídica
    if (IS_KEY_SET(tecla, MK_KA)) { // Confirma
        if (strlen((char*)system_state->text_buffer) == 7) {
            // Lógica de validação
            if (plate_validation((char*)system_state->text_buffer)) {
                System_SetScreen(SCREEN_ESCOLHER_MODALIDADE);
                system_state->text_buffer[0] = '\0';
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
        if (state->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "0"); // estacionamento gratuito para idosos / pcd
        } else {
            strcpy((char*)state->valor_pagar, "200"); // 30 minutos
        }
    }
    else if (IS_KEY_SET(tecla, MK_K2)) {        // tecla 2, para até 1H
        if (state->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "200");
        } else {
            strcpy((char*)state->valor_pagar, "350");
        }
    }
    else if (IS_KEY_SET(tecla, MK_K3)) {        // tecla 3, para até 1H30 (normal) ou 2H (idoso)
        if (state->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "350");
        } else {
            strcpy((char*)state->valor_pagar, "450");
        }
    }
    else if (IS_KEY_SET(tecla, MK_K4)) {        // tecla 4, para até 2H ou ilimitado idoso
        if (state->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "450");
        } else {
            strcpy((char*)state->valor_pagar, "600");
        }
    } else {
        return; // Botão inválido apertado
    }

    if (state->valor_pagar[0] != '\0') {
        System_SetScreen(SCREEN_PAGAMENTO);
    }
}

static uint16_t valor_inserido_centavos = 0; // 16 bits pois vai passar de 255

void ProcessKey_Pagamento(unsigned int tecla, SystemState* state) {
    if (IS_KEY_SET(tecla, MK_KB)) { // Volta
        strcpy((char*)state->valor_pagar, "");  // zera a dívida e o valor inserido
        valor_inserido_centavos = 0;
        System_SetScreen(SCREEN_ESCOLHER_MODALIDADE);
        
    }
}

void ProcessCoin_Pagamento(uint8_t centavos, SystemState* state) {
    valor_inserido_centavos += centavos;
    
    uint16_t meta_pagamento = atoi((char*)state->valor_pagar);

    if (valor_inserido_centavos >= meta_pagamento) {
        DrawMessage("PAGAMENTO ACEITO", 2000, state);
        valor_inserido_centavos = 0;
        System_SetScreen(SCREEN_RELOGIO);

    } else {
        char msg_saldo[16] = "INSERIDO: R$";
        char num_str[6];

        itoa(valor_inserido_centavos / 100, num_str, 10);
        strcat(msg_saldo, num_str);
        strcat(msg_saldo, ",");

        uint8_t centavos_restantes = valor_inserido_centavos % 100;
        itoa(centavos_restantes, num_str, 10);

        if (centavos_restantes == 0) strcat(msg_saldo, "00");
        else if(centavos_restantes < 10) {
            strcat(msg_saldo, "0");
            strcat(msg_saldo, num_str);
        } else {
            strcat(msg_saldo, num_str);
        }

        DrawMessage(msg_saldo, 1500, state);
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