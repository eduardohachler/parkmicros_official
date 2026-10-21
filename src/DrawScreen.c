#include "DrawScreen.h"
#include "System.h"
#include "UI.h"
#include "Display.h"
#include "Date.h"
#include <stdbool.h>
#include "ProcessKey.h"

void DrawScreen_Relogio(SystemState* state) {
    RTC_DrawDate(state);
    state->update_display = 1;
}

void DrawScreen_DigitarPlaca(SystemState* state) {
    // Lógica para desenhar a tela de digitar placa
    DrawGenericInput("DIGITE PLACA", (char*)state->text_buffer, false);
}

void DrawScreen_AdminSenha(SystemState* state) {
    // true = transforma tudo em *
    DrawGenericInput("SENHA ADMIN", (char*)state->text_buffer, true);
}

void DrawScreen_EscolherModalidade(SystemState* state) {
    clear_display();
    if (state->is_pcd_idoso) {
        display_set_cursor_position(1, 0);
        display_send_text("1)30M   2)1H");

        display_set_cursor_position(2, 0);
        display_send_text("3)2H   4)ILIMIT."); 
    } else {
        display_set_cursor_position(1, 0);
        display_send_text("1)30M   2)1H");

        display_set_cursor_position(2, 0);
        display_send_text("3)1H30  4)2H"); 
    }
}

void DrawScreen_Pagamento(SystemState* state) {
    if (state->first_screen_draw)
        clear_display();

    DrawLoopText("Insira moedas ou cartao", 1, state->current_time, state->first_screen_draw);
    state->update_display = 1; // Necessário para o LoopText
}

void DrawMessage(const char* message, uint32_t duration_ms, SystemState* state) {
    clear_display();
    display_set_cursor_position(1, 0);
    display_send_text(message);
    state->show_message = 1; // Ativa a exibição da mensagem
    state->message_expiration_time = get_millis() + duration_ms; // Define o
    state->first_screen_draw = 1;
}

void DrawScreen_CartaoSenha(SystemState* state) {
    DrawGenericInput("SENHA CARTAO", ProcessKey_GetSenhaCartao(), true);    // lembrando do true para asteriscos
}