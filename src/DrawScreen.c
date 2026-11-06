#include "DrawScreen.h"
#include "System.h"
#include "UI.h"
#include "Display.h"
#include "Date.h"
#include <stdbool.h>
#include "ProcessKey.h"
#include <stdlib.h>

extern ParkingTicket vagas[];

void DrawScreen_Relogio(SystemState* state) {
    RTC_DrawDate(state);
    state->update_display = 1;
}

void DrawScreen_DigitarPlaca(SystemState* state) {
    // Lógica para desenhar a tela de digitar placa
    DrawGenericInput(PSTR("DIGITE PLACA"), (char*)state->text_buffer, false);
}

void DrawScreen_AdminSenha(SystemState* state) {
    // true = transforma tudo em *
    DrawGenericInput(PSTR("SENHA ADMIN"), (char*)state->text_buffer, true);
}

void DrawScreen_EscolherModalidade(SystemState* state) {
    clear_display();
    if (state->current_ticket->is_pcd_idoso) {
        display_set_cursor_position(1, 0);
        display_send_text_P(PSTR("1)30M   2)1H"));

        display_set_cursor_position(2, 0);
        display_send_text_P(PSTR("3)2H   4)ILIMIT.")); 
    } else {
        display_set_cursor_position(1, 0);
        display_send_text_P(PSTR("1)30M   2)1H"));

        display_set_cursor_position(2, 0);
        display_send_text_P(PSTR("3)1H30  4)2H")); 
    }
}

void DrawScreen_Pagamento(SystemState* state) {
    if (state->first_screen_draw)
        clear_display();

    DrawLoopText("Insira moedas ou cartao", 1, state->current_time, state->first_screen_draw);
    
    char linha2[17] = "TOTAL: R$";
    char num[5];
    uint16_t meta = atoi((char*)state->valor_pagar);
    uint8_t cent = 0;

    itoa(meta / 100, num, 10);
    strcat(linha2, num);
    strcat(linha2, ",");
    cent = meta % 100;
    if (cent < 10) strcat(linha2, "0");
    itoa(cent, num, 10);
    strcat(linha2, num);

    // preenche o resto da linha com espaço para limpar caracteres velhos
    while(strlen(linha2) < 16) {
        strcat(linha2, " ");
    }

    display_set_cursor_position(2, 0);  // para escrever na linha de baixo
    display_send_text(linha2);
    
    state->update_display = 1; // Necessário para o LoopText
}

void DrawMessage(PGM_P message, uint32_t duration_ms, SystemState* state) {
    clear_display();
    display_set_cursor_position(1, 0);
    display_send_text_P(message);
    state->show_message = 1; // Ativa a exibição da mensagem
    state->message_expiration_time = get_millis() + duration_ms; // Define o
    state->first_screen_draw = 1;
}

// para não ter que mudar todas as outras DrawMessages, vou criar essa
void DrawMessage2Lines(const char* msg1, const char* msg2, uint32_t duration_ms, SystemState* state) {
    clear_display();
    
    // Escreve a linha de cima
    display_set_cursor_position(1, 0);
    display_send_text(msg1);
    
    // Escreve a linha de baixo
    display_set_cursor_position(2, 0);
    display_send_text(msg2);
    
    state->show_message = 1; 
    state->message_expiration_time = get_millis() + duration_ms; 
    state->first_screen_draw = 1;
}

void DrawScreen_CartaoSenha(SystemState* state) {
    DrawGenericInput(PSTR("SENHA CARTAO"), ProcessKey_GetSenhaCartao(), true);    // lembrando do true para asteriscos
}

void DrawScreen_AdminMenu(SystemState* state) {
    clear_display();
    display_set_cursor_position(1, 0);
    display_send_text_P(PSTR("1)HORA 2)MULTAS"));

    display_set_cursor_position(2, 0);
    display_send_text_P(PSTR("3)FER 4)BLOQ B)X"));
}

void DrawScreen_AdminBloqueio(SystemState* state) {
    DrawGenericInput(PSTR("BLOQUEIO (DDMM)"), (char*)state->text_buffer, false);
}

void DrawScreen_AdminHora(SystemState* state) {
    DrawGenericInput(PSTR("DDMMAAHHMM"), (char*)state->text_buffer, false);
}

// void DrawScreen_AdminMultas(SystemState* state) {
//     clear_display();
//     display_set_cursor_position(1, 0);
//     display_send_text_P(PSTR("CARROS VENCIDOS:"));
//     display_set_cursor_position(2, 0);

//     uint8_t encontrado = 0;
//     for (uint8_t i = 0; i < 50; i++) {
//         if (vagas[i].plate[0] != '\0' && vagas[i].irregular == 1) {
//             display_send_text(vagas[i].plate);
//             encontrado = 1;
//             break;      // a lógica aqui é de mostrar apenas o primeiro encontrado
//         }
//     }

//     if (!encontrado) {
//         display_send_text_P(PSTR("NENHUM CARRO"));
//     }
// }

void DrawScreen_AdminFeriado(SystemState* state) {
    DrawGenericInput(PSTR("FERIADO (DDMM)"), (char*)state->text_buffer, false);
}

void DrawScreen_DesejaComprovante(SystemState* state) {
    clear_display();
    display_set_cursor_position(1, 0);
    display_send_text_P(PSTR("IMPRIMIR RECIBO?"));
    display_set_cursor_position(2, 0);
    display_send_text_P(PSTR("1) SIM    2) NAO"));
}

void DrawScreen_AdminMultas(SystemState* state) {
    clear_display();
    
    // Se o índice for inválido ou o carro atual não estiver irregular,
    // procura automaticamente o primeiro carro irregular da lista.
    if (state->multas_idx >= 50 || vagas[state->multas_idx].irregular == 0 || vagas[state->multas_idx].plate[0] == '\0') {
        uint8_t achou = 0;
        for (uint8_t i = 0; i < 50; i++) {
            if (vagas[i].plate[0] != '\0' && vagas[i].irregular == 1) {
                state->multas_idx = i;
                achou = 1;
                break;
            }
        }
        
        if (!achou) {
            display_set_cursor_position(1, 0);
            display_send_text_P(PSTR("NENHUM CARRO"));
            display_set_cursor_position(2, 0);
            display_send_text_P(PSTR("IRREGULAR"));
            return;
        }
    }

    // Pega o ticket irregular atual
    ParkingTicket* t = &vagas[state->multas_idx];

    // Linha 1: Mostra a tecla C e a Via (Ex: "C^ RUA:OSVALDO")
    display_set_cursor_position(1, 0);
    display_send_text_P(PSTR("C^ RUA:"));
    if (t->via == 1) display_send_text_P(PSTR("OSVALDO"));
    else if (t->via == 2) display_send_text_P(PSTR("SARMENT"));
    else if (t->via == 3) display_send_text_P(PSTR("JPESSOA"));
    else display_send_text_P(PSTR("DESCONH"));

    // Linha 2: Mostra a tecla D e a Placa (Ex: "Dv PLA:ABC1234")
    display_set_cursor_position(2, 0);
    display_send_text_P(PSTR("Dv PLA:"));
    display_send_text(t->plate);
}