#include "ProcessKey.h"
#include "System.h"
#include "Keyboard.h"
#include "Misc.h"

void ProcessKey_DigitarPlaca(unsigned int tecla, SystemState* state) {     // função para digitar a placa e avaliar se ela é verídica
    static char pos_cursor = 0;             // POR ENQUANTO ELA SÓ VE SE A PLACA ESTÁ DENTRO DAS NORMAS
    char char_pressed = '\0';

    if (char_pressed != '\0') {
        state->text_buffer[pos_cursor] = char_pressed; // char_pressed vai ser a key processada que será atribuida mais tarde
        pos_cursor++;

        state->text_buffer[pos_cursor] = '\0';

        if (pos_cursor == 7) {
            pos_cursor = 0;

            if (strcmp(state->text_buffer, "ADMPARK") == 0) {             // caso do administrador
                system_state.current_screen = SCREEN_ADMIN_SENHA;
            } else if (plate_validation(state->text_buffer)) {            // placa validada, falta conferir com alguma das existentes
                flag_idosos_cpd = 0; // resetando a flag

                for (char i = 0; i < 5; i++) {
                    if (strcmp_P(state->text_buffer, lista_placas_especiais[i]) == 0) { // strcmp_P compara uma string na RAM com uma na PROGMEM
                        flag_idosos_cpd = 1; // placa especial, estacionamento é de idosos / cpd
                        break;
                    } 
                }
                system_state.current_screen = SCREEN_TEMPO;
            } else {                                                // placa inválida
                // !!! system_state.current_screen = SCREEN_ERRO_PLACA;  // Aqui deve ser substituido por uma mensagem de erro, e depois voltar para a tela de digitar placa 
                // tempo_inicio_erro = get_millis(); TODO
                // Deve ser algo como:
                Show_Message("PLACA INVALIDA", 2000); // mostra a mensagem por 2 segundos
                // Deixa q eu faço a lógica disso, mas a ideia é que a função Show_Message() seja chamada, e ela vai cuidar de mostrar a mensagem e depois voltar para a tela de digitar placa
            }
            // system_state.update_display = 1; // Desnecessário
        }

        system_state.update_display = 1;
    }
}

void ProcessKey_SelectTime (unsigned int tecla, SystemState* state) { // precisa ser unsigned int??
        if (IS_KEY_SET(tecla, MK_K1)) {     // tecla 1, para até 30 min
            if (flag_idosos_cpd) {
                valor_pagar = 0; // estacionamento gratuito para idosos / pcd
            } else {
                valor_pagar = 200; // 30 minutos
            }
        }
        else if (IS_KEY_SET(tecla, MK_K2)) {        // tecla 2, para até 1H
            if (flag_idosos_cpd) {
                valor_pagar = 200; 
            } else {
                valor_pagar = 350; 
            }
        }
        else if (IS_KEY_SET(tecla, MK_K3)) {        // tecla 3, para até 1H30 (normal) ou 2H (idoso)
            if (flag_idosos_cpd) {
                valor_pagar = 350; 
            } else {
                valor_pagar = 450; 
            }
        }
        else if (IS_KEY_SET(tecla, MK_K4)) {        // tecla 4, para até 2H ou ilimitado idoso
            if (flag_idosos_cpd) {
                valor_pagar = 450; 
            } else {
            valor_pagar = 600; 
            }
        } else {
            return; // Botão inválido apertado
        }
    system_state.current_screen = SCREEN_PAGAMENTO;
    system_state.update_display = 1;
}
