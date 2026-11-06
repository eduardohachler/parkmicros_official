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
#include "Serial.h"

extern const char lista_placas_especiais[5][8];

extern volatile uint8_t rtc_dia, rtc_mes, rtc_horas;

void ProcessKey_Relogio(unsigned int tecla, SystemState* state) {
    System_SetScreen(SCREEN_DIGITAR_PLACA);
}

void ProcessKey_DigitarPlaca(unsigned int tecla, SystemState* system_state) {     // função para digitar a placa e avaliar se ela é verídica
    if (IS_KEY_SET(tecla, MK_KA)) { // Confirma
        // interceptação para ver se é adm
        if (strcmp((char*)system_state->text_buffer, "ADMPARK") == 0) {
            system_state->text_buffer[0] = '\0';
            System_SetScreen(SCREEN_ADMIN_SENHA);
            return;
        }
        
        if (strlen((char*)system_state->text_buffer) == 7) {
            // Lógica de validação
            if (plate_validation((char*)system_state->text_buffer)) {
                if (system_state->is_blocked) {
                    DrawMessage(PSTR("DIA BLOQUEADO"), 2000, system_state);
                    system_state->text_buffer[0] = '\0';
                    System_SetScreen(SCREEN_RELOGIO);
                    return;
                }
                ParkingTicket* ticket = System_FindTicket((const char*)system_state->text_buffer);

                // if (ticket == NULL) { // Caso o ticket não tenha sido recebido pelo sistema.
                //     system_state->is_pcd_idoso = is_pcd_idoso((const char*)system_state->text_buffer);
                // } NAO FAZ SENTIDO ISSO ACONTECER

                if (ticket == NULL) {
                    // TO-DO: Verificar o que fazer se o ticket não foi previamente registrado no sistema.
                    // Serial_Debug("ERRO - ProcessKey_DigitarPlaca: O ticket não está registrado no sistema.\n");
                    DrawMessage(PSTR("Ticket nao registrado"), 2000, system_state);
                } else {
                    system_state->current_ticket = ticket;
                    // VERIFICAÇÃO DE FERIADO / DOMINGO / FORA DE HORÁRIO COMERCIAL:
                    if (system_state->is_holiday || system_state->dia_semana == 0 || rtc_horas < 8 || rtc_horas >= 18) {
                        strcpy((char*)system_state->valor_pagar, "0");
                        system_state->modalidade_atual = 4; // Modalidade 4 = Ilimitado
                        onCoinInserted(0); // Aprova na hora, envia "PE<placa>4" e imprime comprovante!
                    } else {
                        // Dia normal em horário comercial: vai escolher 30min, 1h, 1h30 ou 2h
                        System_SetScreen(SCREEN_ESCOLHER_MODALIDADE);
                    }
                }

            } else {
                DrawMessage(PSTR("PLACA INVALIDA"), 2000, system_state);
                system_state->text_buffer[0] = '\0';
            }
        } else {
            DrawMessage(PSTR("FALTAM NUMEROS"), 2000, system_state);
        }
    }
    else if (IS_KEY_SET(tecla, MK_KB)) { // Volta
        System_SetScreen(SCREEN_RELOGIO);
        system_state->text_buffer[0] = '\0';
        system_state->valor_inserido = 0;   // caso desista totalmente, perderá as moedas
        system_state->current_ticket = NULL;
    }
    else { // Outra tecla.
        ProcessInputPlaca(tecla, (char*)system_state->text_buffer, 7);
    }
    
    // Se for só INPUT_WAITING, ele só atualiza a tela para mostrar a nova letra
    system_state->update_display = 1;
}
/*
void ProcessKey_EscolherModalidade (unsigned int tecla, SystemState* state) { 
    if (IS_KEY_SET(tecla, MK_KB)) { // Volta
        System_SetScreen(SCREEN_DIGITAR_PLACA); return; 
    }

    if (state->dia_semana == 0 || Date_IsFeriado(rtc_dia, rtc_mes)) {
        strcpy((char*)state->valor_pagar, "0");
        state->modalidade_atual = 4;
        onCoinInserted(0);
        return;
    }

    // para os dias da semana, de segunda a sexta (dias 1 a 5), e sábados sendo o dia 6
    if (IS_KEY_SET(tecla, MK_K1)) {     // tecla 1, para até 30 min
        state->modalidade_atual = 0; // código 0 - 30 min
        if (state->current_ticket->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "0"); // estacionamento gratuito para idosos / pcd
        } else if (state->dia_semana == 6) {
            strcpy((char*)state->valor_pagar, "150"); // caso do sábado
        } else {
            strcpy((char*)state->valor_pagar, "250"); // 30 minutos em dia de semana
        }
    }
    else if (IS_KEY_SET(tecla, MK_K2)) {        // tecla 2, para até 1H
        state->modalidade_atual = 1; // código 1 - 1 h
        if (state->current_ticket->is_pcd_idoso) {
            strcpy((char*)state->valor_pagar, "200");
        } else if (state->dia_semana == 6) {
            strcpy((char*)state->valor_pagar, "250");
        } else {
            strcpy((char*)state->valor_pagar, "350");
        }
    }
    else if (IS_KEY_SET(tecla, MK_K3)) {        // tecla 3, para até 1H30 (normal) ou 2H (idoso)
        if (state->current_ticket->is_pcd_idoso) {
            state->modalidade_atual = 3; // código 3 - 2h
            strcpy((char*)state->valor_pagar, "350");
        } else {
            state->modalidade_atual = 2; // código 2 - 1h30min
            if (state->dia_semana == 6) {
                strcpy((char*)state->valor_pagar, "400");
            } else {
                strcpy((char*)state->valor_pagar, "450");
            }
        }
    }
    else if (IS_KEY_SET(tecla, MK_K4)) {        // tecla 4, para até 2H ou ilimitado idoso
        if (state->current_ticket->is_pcd_idoso) {
            state->modalidade_atual = 4; // código 4 - tempo ilimitado
            strcpy((char*)state->valor_pagar, "450");
        } else {
            state->modalidade_atual = 3; // código 3 - 2 horas
            if (state->dia_semana == 6) {
                strcpy((char*)state->valor_pagar, "400");   // sábados
            } else {
                strcpy((char*)state->valor_pagar, "600");   // dias semana
            }
        }
    } else {
        return; // Botão inválido apertado
    }

    // TO-DO: Que porra é essa? >:(
    if (state->valor_pagar[0] != '\0') {
        if (strcmp((char*)state->valor_pagar, "0") == 0) {
            // TO-DO: Mais especificamente, isso aqui.
            onCoinInserted(0);
        } else {
            System_SetScreen(SCREEN_PAGAMENTO);
        }
    }
}
*/

// Função auxiliar para retornar o preço (em centavos) de uma modalidade
static uint16_t calcular_preco(uint8_t mod, SystemState* state) {
    if (state->current_ticket->is_pcd_idoso) {
        if (mod == 0) return 0;
        if (mod == 1) return 200;
        if (mod == 2 || mod == 3) return 350;
        if (mod == 4) return 450;
    } else {
        if (state->dia_semana == 6) { // Sábado
            if (mod == 0) return 150;
            if (mod == 1) return 250;
            if (mod == 2 || mod == 3) return 400; // 1h30 e 2h são R$ 4,00
        } else { // Segunda a Sexta
            if (mod == 0) return 250;
            if (mod == 1) return 350;
            if (mod == 2) return 450;
            if (mod == 3) return 600;
        }
    }
    return 0;
}

void ProcessKey_EscolherModalidade(unsigned int tecla, SystemState* state) { 
    if (IS_KEY_SET(tecla, MK_KB)) { // Volta
        System_SetScreen(SCREEN_DIGITAR_PLACA); return; 
    }

    if (state->dia_semana == 0 || Date_IsFeriado(rtc_dia, rtc_mes)) {
        strcpy((char*)state->valor_pagar, "0");
        state->modalidade_atual = 4;
        onCoinInserted(0);
        return;
    }

    uint8_t nova_mod = 0xFF;

    // Identifica qual tecla foi apertada
    if (IS_KEY_SET(tecla, MK_K1)) nova_mod = 0;
    else if (IS_KEY_SET(tecla, MK_K2)) nova_mod = 1;
    else if (IS_KEY_SET(tecla, MK_K3)) nova_mod = state->current_ticket->is_pcd_idoso ? 3 : 2;
    else if (IS_KEY_SET(tecla, MK_K4)) nova_mod = state->current_ticket->is_pcd_idoso ? 4 : 3;
    else return; // Tecla inválida

    // // Se a modalidade salva for 7, significa que o carro acabou de estacionar e não pagou nada ainda
    // if (state->current_ticket->modalidade != 7) { 
        
    //     // Impede de comprar um tempo menor ou igual ao que já tem
    //     if (nova_mod <= state->current_ticket->modalidade) {
    //         DrawMessage(PSTR("TEMPO JA PAGO"), 2000, state);
    //         return;
    //     }
        
    //     // MATEMÁTICA DO UPGRADE: Subtrai o que ele já pagou
    //     uint16_t preco_novo = calcular_preco(nova_mod, state);
    //     uint16_t preco_antigo = calcular_preco(state->current_ticket->modalidade, state);
    //     uint16_t diferenca = preco_novo - preco_antigo;
        
    //     itoa(diferenca, (char*)state->valor_pagar, 10);
    // } else {
    //     // Primeira vez pagando, cobra o valor cheio
    //     uint16_t preco_novo = calcular_preco(nova_mod, state);
    //     itoa(preco_novo, (char*)state->valor_pagar, 10);
    // }

    // Se não estiver pendente de pagamento, significa que é um upgrade
    if (state->current_ticket->pendente_pagamento == 0) { 
        
        // Impede de comprar um tempo menor ou igual ao que já tem
        if (nova_mod <= state->current_ticket->modalidade) {
            DrawMessage(PSTR("TEMPO JA PAGO"), 2000, state);
            return;
        }
        
        // MATEMÁTICA DO UPGRADE: Subtrai o que ele já pagou
        uint16_t preco_novo = calcular_preco(nova_mod, state);
        uint16_t preco_antigo = calcular_preco(state->current_ticket->modalidade, state);
        uint16_t diferenca = preco_novo - preco_antigo;
        
        itoa(diferenca, (char*)state->valor_pagar, 10);
    } else {
        // Primeira vez pagando, cobra o valor cheio
        uint16_t preco_novo = calcular_preco(nova_mod, state);
        itoa(preco_novo, (char*)state->valor_pagar, 10);
    }

    state->modalidade_atual = nova_mod;

    if (strcmp((char*)state->valor_pagar, "0") == 0) {
        onCoinInserted(0); // Gratuito (Feriado, Domingo, PCD), aprova direto
    } else {
        // Verifica se a placa possui o benefício do débito automático
        uint16_t valor_a_pagar = atoi((char*)state->valor_pagar);
        int8_t status_cartao = System_TryVirtualCardPayment(state->current_ticket->plate, valor_a_pagar);
        
        if (status_cartao == 1) {
            // Sucesso! A função já abateu o saldo e mudou a tela para SCREEN_DESEJA_COMPROVANTE
            return;
        } 
        else if (status_cartao == -1) {
            // Cartão cadastrado, mas sem saldo
            DrawMessage(PSTR("SEM CREDITO"), 2000, state);
            
            // Permite que o motorista pague a dívida no dinheiro/cartão físico
            System_SetScreen(SCREEN_PAGAMENTO); 
        }
        else {
            // A placa não possui cartão virtual. Segue o fluxo normal cobrando moedas/cartão físico.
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
            DrawMessage(PSTR("SENHA INCORRETA"), 2000, state);
            state->text_buffer[0] = '\0';       // Limpar o buffer de texto
        }
    } else {
        state->update_display = 1;
    }
}

void ProcessKey_AdminMenu(unsigned int tecla, SystemState* state) {
    if (IS_KEY_SET(tecla, MK_KB)) {
        System_SetScreen(SCREEN_RELOGIO);
    }
    else if (IS_KEY_SET(tecla, MK_K1)) {
        state->text_buffer[0] = '\0';
        System_SetScreen(SCREEN_ADMIN_HORA);
    }
    else if (IS_KEY_SET(tecla, MK_K2)) {
        state->multas_idx = 50;
        System_SetScreen(SCREEN_ADMIN_MULTAS);
    }
    else if (IS_KEY_SET(tecla, MK_K3)) {
        state->text_buffer[0] = '\0';
        System_SetScreen(SCREEN_ADMIN_FERIADO);
    }
    else if (IS_KEY_SET(tecla, MK_K4)) {
        state->text_buffer[0] = '\0';
        System_SetScreen(SCREEN_ADMIN_BLOQUEIO);
    }
}

void ProcessKey_AdminHora(unsigned int tecla, SystemState* state) {
    InputResult res = ProcessNumericInput(tecla, (char*)state->text_buffer, 10);

    if (res == INPUT_CANCELLED) {
        System_SetScreen(SCREEN_ADMIN_MENU);
        state->text_buffer[0] = '\0';
    } else if (res == INPUT_CONFIRMED) {
        if (strlen((char*)state->text_buffer) == 10) {
            char buf[3];
            // para separar os dados 
            strncpy(buf, (char*)&state->text_buffer[0], 2); buf[2] = '\0'; uint8_t dia = atoi(buf);
            strncpy(buf, (char*)&state->text_buffer[2], 2); buf[2] = '\0'; uint8_t mes = atoi(buf);
            strncpy(buf, (char*)&state->text_buffer[4], 2); buf[2] = '\0'; uint16_t ano = 2000 + atoi(buf);
            strncpy(buf, (char*)&state->text_buffer[6], 2); buf[2] = '\0'; uint8_t hora = atoi(buf);
            strncpy(buf, (char*)&state->text_buffer[8], 2); buf[2] = '\0'; uint8_t min = atoi(buf);

            RTC_SetDate(dia, mes, ano, hora, min);

            DrawMessage(PSTR("HORA ATUALIZADA"), 2000, state);
            System_SetScreen(SCREEN_ADMIN_MENU);
            state->text_buffer[0] = '\0';
        } else {
            DrawMessage(PSTR("FALTAM NUMEROS"), 2000, state);
        }
        
    } else {
        state->update_display = 1;
    }
}

// void ProcessKey_AdminMultas(unsigned int tecla, SystemState* state) {
//     if (IS_KEY_SET(tecla, MK_KB)){
//         System_SetScreen(SCREEN_ADMIN_MENU);
//     }
// }

extern ParkingTicket vagas[50];

void ProcessKey_AdminMultas(unsigned int tecla, SystemState* state) {
    if (IS_KEY_SET(tecla, MK_KB)){
        System_SetScreen(SCREEN_ADMIN_MENU);
    }
    else if (IS_KEY_SET(tecla, MK_KD)) { // PRÓXIMO CARRO
        uint8_t next_idx = state->multas_idx + 1;
        
        // Varre o array para frente buscando o próximo irregular
        while (next_idx < 50) { 
            if (vagas[next_idx].plate[0] != '\0' && vagas[next_idx].irregular == 1) {
                state->multas_idx = next_idx;
                state->update_display = 1;
                break;
            }
            next_idx++;
        }
    }
    else if (IS_KEY_SET(tecla, MK_KC)) { // CARRO ANTERIOR
        int8_t prev_idx = state->multas_idx - 1; // int8_t para permitir ficar negativo
        
        // Varre o array para trás buscando o irregular anterior
        while (prev_idx >= 0) {
            if (vagas[prev_idx].plate[0] != '\0' && vagas[prev_idx].irregular == 1) {
                state->multas_idx = prev_idx;
                state->update_display = 1;
                break;
            }
            prev_idx--;
        }
    }
}

static bool parse_ddmm(const char* buffer, uint8_t* dia, uint8_t* mes) {
    if (strlen(buffer) != 4) return false;
    char buf[3] = {buffer[0], buffer[1], '\0'};
    *dia = atoi(buf);
    buf[0] = buffer[2];
    buf[1] = buffer[3];
    *mes = atoi(buf);
    return (*dia >= 1 && *dia <= 31 && *mes >= 1 && *mes <= 12);
}

void ProcessKey_AdminFeriado(unsigned int tecla, SystemState* state) {
    InputResult res = ProcessNumericInput(tecla, (char*)state->text_buffer, 4);

    if (res == INPUT_CANCELLED) {
        state->text_buffer[0] = '\0';
        System_SetScreen(SCREEN_ADMIN_MENU);
    } else if (res == INPUT_CONFIRMED) {
        uint8_t dia, mes;
        if (parse_ddmm((char*)state->text_buffer, &dia, &mes)) {
            uint8_t status = Date_ToggleFeriado(dia, mes);
            if (status == 1)      DrawMessage(PSTR("FERIADO SALVO"), 2000, state);
            else if (status == 2) DrawMessage(PSTR("FERIADO REMOVIDO"), 2000, state);
            else                  DrawMessage(PSTR("MEMORIA CHEIA"), 2000, state);
            state->is_holiday = Date_IsFeriado(rtc_dia, rtc_mes);
            state->text_buffer[0] = '\0';
            System_SetScreen(SCREEN_ADMIN_MENU);
        } else {
            DrawMessage(PSTR("DATA INVALIDA"), 2000, state);
            state->text_buffer[0] = '\0';
        }
    } else {
        state->update_display = 1;
    }
}

void ProcessKey_AdminBloqueio(unsigned int tecla, SystemState* state) {
    InputResult res = ProcessNumericInput(tecla, (char*)state->text_buffer, 4);

    if (res == INPUT_CANCELLED) {
        state->text_buffer[0] = '\0';
        System_SetScreen(SCREEN_ADMIN_MENU);
    } else if (res == INPUT_CONFIRMED) {
        uint8_t dia, mes;
        if (parse_ddmm((char*)state->text_buffer, &dia, &mes)) {
            uint8_t status = Date_ToggleBloqueio(dia, mes);
            if (status == 1)      DrawMessage(PSTR("BLOQUEIO SALVO"), 2000, state);
            else if (status == 2) DrawMessage(PSTR("BLOQ. REMOVIDO"), 2000, state);
            else                  DrawMessage(PSTR("MEMORIA CHEIA"), 2000, state);

            state->text_buffer[0] = '\0';
            System_SetScreen(SCREEN_ADMIN_MENU);
        } else {
            DrawMessage(PSTR("DATA INVALIDA"), 2000, state);
            state->text_buffer[0] = '\0';
        }
    } else {
        state->update_display = 1;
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

            DrawMessage(PSTR("PROCESSANDO"), 2000, state);
            senha_cartao[0] = '\0';
        } else {
            DrawMessage(PSTR("SENHA PEQUENA"), 1500, state);
        }
    }
    else {
        state->update_display = 1;      // atualiza a tela a cada asterisco digitado
    }
}

void ProcessKey_DesejaComprovante(unsigned int tecla, SystemState* state) {
    if (IS_KEY_SET(tecla, MK_K1)) { // Usuário apertou 1 (SIM)
        System_ImprimirComprovante(state->current_ticket);
        DrawMessage(PSTR("IMPRIMINDO..."), 2000, state);
        System_SetScreen(SCREEN_RELOGIO);
        state->current_ticket = NULL; // Limpa o ticket ativo
    }
    else if (IS_KEY_SET(tecla, MK_K2) || IS_KEY_SET(tecla, MK_KB)) { // NAO ou Voltar
        System_SetScreen(SCREEN_RELOGIO);
        state->current_ticket = NULL; // Limpa o ticket ativo
    }
}
