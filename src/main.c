#include <avr/io.h>
#include <avr/interrupt.h>
#include "Date.h"
#include "Keyboard.h"
#include "System.h"
#include "Display.h"

int main() {
    System_Init();

    sei(); // Habilita interrupções globais

    uint32_t ultimo_tempo_teclado = 0;
    uint32_t ultimo_tempo_onda = 0;
    uint32_t ultimo_tempo_display = 0;
    uint32_t ultimo_tempo_verificar_irregularidade = 0;

    // para testar puramente a exibição das mensagens
    system_state.current_screen = SCREEN_DIGITAR_PLACA;
    system_state.update_display = 1;

    while (1) {
        uint32_t current_time = get_millis();

        // ----------------------------------------------------
        // TAREFA 1: Varredura do Teclado (a cada 15ms)
        // ----------------------------------------------------
        if (current_time - ultimo_tempo_teclado >= 15) {
            ultimo_tempo_teclado = current_time;
            
            MK_CheckKeysState();
            
            // Se alguém apertou algo, você processa aqui instantaneamente
            if (flag_key_pressed) {
                unsigned int teclas = MK_GetPressedKeys();
                
                system_state.show_message = 0; // Desativa a exibição da mensagem ao pressionar qualquer tecla
                system_state.update_display = 1; // Atualiza a tela para voltar ao estado anterior
                
                switch (system_state.current_screen) {
                    // case SCREEN_RELOGIO: ProcessKey_Relogio(teclas); break;
                    case SCREEN_DIGITAR_PLACA: ProcessKey_DigitarPlaca(teclas, &system_state); break;
                    case SCREEN_ESCOLHER_MODALIDADE: ProcessKey_EscolherModalidade(teclas, &system_state); break;
                    // case SCREEN_PAGAMENTO: ProcessKey_Pagamento(teclas); break;
                    // case SCREEN_CARTAO_SENHA: ProcessKey_CartaoSenha(teclas); break;
                    case SCREEN_ADMIN_SENHA: ProcessKey_AdminSenha(teclas, &system_state); break;
                    // case SCREEN_ADMIN_MENU: ProcessKey_AdminMenu(teclas); break;
                }

                flag_key_pressed = 0; // Limpa a flag
            }
        }

        // ----------------------------------------------------
        // TAREFA 2: Onda Quadrada de 1Hz (Muda a cada 500ms)
        // Quando o alarme estiver ativo, o pino PB5 (D13) vai gerar uma onda quadrada de 1Hz.
        // ----------------------------------------------------
        if (system_state.alarm_active) 
            if (current_time - ultimo_tempo_onda >= 500) {
                ultimo_tempo_onda = current_time;
                
                // Inverte o estado do pino (Gera a onda quadrada)
                PORTB ^= (1 << PB5);
            }
    

        // ----------------------------------------------------
        // TAREFA 3: Atualizar o Display (a cada 100ms)
        // ----------------------------------------------------
        if (current_time - ultimo_tempo_display >= 100) {
            ultimo_tempo_display = current_time;
            if (system_state.show_message) {
                if (system_state.message_expiration_time <= current_time) {
                    system_state.show_message = 0; // Desativa a exibição da mensagem
                    system_state.update_display = 1; // Atualiza a tela para voltar ao estado anterior
                }
            }
            if (system_state.update_display && !system_state.show_message) {
                switch (system_state.current_screen) {
                    // case SCREEN_RELOGIO: DrawScreen_Relogio(&system_state); break;
                    case SCREEN_DIGITAR_PLACA: DrawScreen_DigitarPlaca(&system_state); break;
                    case SCREEN_ESCOLHER_MODALIDADE: DrawScreen_EscolherModalidade(&system_state); break;
                    // case SCREEN_PAGAMENTO: DrawScreen_Pagamento(&system_state); break;
                    // case SCREEN_CARTAO_SENHA: DrawScreen_CartaoSenha(&system_state); break;
                    case SCREEN_ADMIN_SENHA: DrawScreen_AdminSenha(&system_state); break;
                    // case SCREEN_ADMIN_MENU: DrawScreen_AdminMenu(&system_state); break;
                    default:
                        // Caso padrão, se necessário
                        break;
                }
                system_state.update_display = 0; // Limpa a flag após atualizar
            }
        }

        // ----------------------------------------------------
        // TAREFA 4: Verificar irregularidades (a cada 1s)
        // ----------------------------------------------------
        if (current_time - ultimo_tempo_verificar_irregularidade >= 1000) {
            ultimo_tempo_verificar_irregularidade = current_time;
            system_state.alarm_active = System_VerifyIrregularities(); // Ativa o alarme se houver irregularidades
        }

        // ----------------------------------------------------
        // TAREFA 5: Processar a Serial
        // ----------------------------------------------------
        while (Serial_Available()) {
            char c = Serial_ReadChar();
            Comms_ReadReceivedChar(c); 
        }
        
        // Se a serial ficou vazia por muito tempo no meio de uma mensagem, reseta
        Comms_CheckTimeout();
    }
    return 0;
}
