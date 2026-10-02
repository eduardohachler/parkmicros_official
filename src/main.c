#include <avr/io.h>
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
                
                switch (system_state.current_screen) {
                    case SCREEN_RELOGIO: ProcessKey_Relogio(teclas); break;
                    case SCREEN_DIGITAR_PLACA: ProcessKey_DigitarPlaca(teclas); break;
                    case SCREEN_TEMPO: ProcessKey_SelectTime(teclas); break;
                    case SCREEN_PAGAMENTO: ProcessKey_Pagamento(teclas); break;
                    case SCREEN_CARTAO_SENHA: ProcessKey_CartaoSenha(teclas); break;
                    case SCREEN_ADMIN_SENHA: ProcessKey_AdminSenha(teclas); break;
                    case SCREEN_ADMIN_MENU: ProcessKey_AdminMenu(teclas); break;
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
            
            if (system_state.update_display) {
                switch (system_state.current_screen) {
                    case SCREEN_RELOGIO:
                        // Lógica para desenhar a tela de relógio
                        break;
                    case SCREEN_DIGITAR_PLACA:
                        // Lógica para desenhar a tela de digitar placa
                        send_comand_data(0x01, 0);  // ou isso vai dentro de uma função separada? tanto faz
                        _delay_ms(2);
                        position_cursor(1,2);
                        send_text("DIGITE PLACA");

                        position_cursor(2, 4);
                        send_text(plate_buffer);
                        break;
                    case SCREEN_TEMPO:
                        send_comand_data(0x01, 0); _delay_ms(2);
                        position_cursor(1, 2);
                        send_text("1)30M   2)1H");

                        position_cursor(2, 2);
                        send_text("3)1H30   4)2H"); 
                        break;
                    case SCREEN_PAGAMENTO:
                        // Lógica para desenhar a tela de pagamento
                        break;
                    case SCREEN_CARTAO_SENHA:
                        // Lógica para desenhar a tela de cartão/senha
                        break;
                    case SCREEN_ADMIN_SENHA:
                        // Lógica para desenhar a tela de senha do admin
                        break;
                    case SCREEN_ADMIN_MENU:
                        // Lógica para desenhar a tela de menu do admin
                        break;
                    default:
                        // Caso padrão, se necessário
                        break;
                }
                system_state.update_display = 0; // Limpa a flag após atualizar
            }
        }

        // vigiar a tela de erro, sem delay clássico
        if (system_state.current_screen == SCREEN_ERRO_PLACA) {
            if (current_time - tempo_inicio_erro >= 2000) { // 2 segundos
                system_state.current_screen = SCREEN_DIGITAR_PLACA;
                system_state.update_display = 1; // Atualiza a tela para digitar placa novamente
            }
        }
    }
    return 0;
}
