#include "DrawScreen.h"
#include "System.h"

void DrawScreen_DigitarPlaca(SystemState* state) {
    // Lógica para desenhar a tela de digitar placa
    clear_display();
    position_cursor(1, 2);
    send_text("DIGITE PLACA");
    position_cursor(2, 4);
    send_text(state->text_buffer); // Exibe o texto armazenado no buffer do estado do sistema
}

void DrawScreen_Tempo(SystemState* state) {
    clear_display();
    if (state->is_pcd_idoso) {
        position_cursor(1, 2);
        send_text("1)30M   2)1H");

        position_cursor(2, 2);
        send_text("3)2H   4)ILIMITADO"); 
    } else {
        position_cursor(1, 2);
        send_text("1)30M   2)1H");

        position_cursor(2, 2);
        send_text("3)1H30   4)2H"); 
    }
}

void DrawMessage(const char* message, uint32_t duration_ms, SystemState* state) {
    clear_display();
    position_cursor(1, 0);
    send_text(message);
    state->show_message = 1; // Ativa a exibição da mensagem
    state->message_expiration_time = get_millis() + duration_ms; // Define o

}