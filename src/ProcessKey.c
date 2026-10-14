#include "ProcessKey.h"
#include "System.h"
#include "Keyboard.h"
#include "Misc.h"
#include "UI.h"
#include <string.h>
#include "DrawScreen.h"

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

void ProcessKey_Pagamento(unsigned int tecla, SystemState* state) {
    if (IS_KEY_SET(tecla, MK_KB)) { // Volta
        strcpy(state->valor_pagar, "");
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