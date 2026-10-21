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
        state->modalidade_atual = 2; // código 2 - 1h30min
        if (state->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "350");
        } else {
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

        // criando a estrutura da vaga na memória
        ParkingTicket novo_ticket = {0};
        strcpy(novo_ticket.plate, (char*)state->text_buffer);
        novo_ticket.start_time = get_millis();
        novo_ticket.is_pcd_idoso = state->is_pcd_idoso;
        novo_ticket.modalidade = state->modalidade_atual;

        // salvando no arduino
        if (System_AddTicket(novo_ticket)) {
            System_UpgradeTicket(novo_ticket.plate, state->modalidade_atual);   // verifica quando a vaga vai vencer
            
            Comms_SendEstacionamentoRegistrado(novo_ticket.plate, state->modalidade_atual); // manda para o servidor
        }

        // limpando para o próximo cliente usar o parkmicros
        state->text_buffer[0] = '\0';
        state->valor_pagar[0] = '\0';

        System_SetScreen(SCREEN_RELOGIO);   // de volta ao primeiro estado

    } else {
        char msg_saldo[18] = "INSERIDO: R$";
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