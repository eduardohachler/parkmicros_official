#include "Display.h"
#include "Keyboard.h"
#include "System.h"
#include <string.h>

const char lista_placas_especiais[5][8] PROGMEM = { // const para não salvar na ram
	"IOS0098",
	"PEI1Z92",
	"IDO0192",
	"IDS0090",
	"PDE3400" };

SystemState system_state = {0};
char plate_buffer[8];
char flag_idosos_cpd = 0; // flag para indicar se o estacionamento é de idosos / cpd ou não

char time_chosen;   // 1 = 30 min, 2 = 60 min, 3 = 90 min, 4 = 120 min
unsigned int valor_pagar;     // guardar em int para não usar float, mais leve para o microcontrolador

uint32_t tempo_inicio_erro = 0;

/*TO-DO*/
void System_Init() {
    // 1. Descobrir e setar a data atual.

    // 2. Inicializar o "tick do sistema" para ter o tempo em milissegundos desde o boot do sistema.
    SystemTick_Init();

    // 3. Inicializar o display.
    Display_Init();

    // 4. Inicializar o teclado.
    Keyboard_Init();

    // 5. Inicializar porta serial.


    // 6. Inicializar o estado do sistema.
    system_state.current_screen = SCREEN_RELOGIO;

}

char its_a_letter (char c) {
    // 65 - A e 90 - Z          97 - a e 122 - z    EM ASCII
    if (c >= 65 && c <= 90 || c >= 97 && c <= 122) return 1;   // retorna 1 se for uma letra
    else return 0;                                            // retorna 0 caso contrário
}

char its_a_number (char c) {
    // Em ASCII 48 - 0 e 57 - 9
    if (c >= 48 && c <=57 ) return 1;    // retorna 1 se for um numero
    else return 0;                       // retorna 0 caso contrário
}

char plate_validation(char plate[]) {
    // importante notar que as posições 0, 1 e 2 são sempre letras, e 3, 5 e 6 são sempre numeros
    if (its_a_letter(plate[0]) && its_a_letter(plate[1]) && its_a_letter(plate[2]) &&
        its_a_number(plate[3]) && its_a_number(plate[5]) && its_a_number(plate[6])) {

            if (its_a_letter(plate[4]) || its_a_number(plate[4])) {     // verificação necessária para não ser um caractere bizarro
                return 1;   // placa dentro dos padrões
            }
        }
    return 0;   // representa uma placa inválida
}

void ProcessKey_DigitarPlaca(unsigned int tecla) {     // função para digitar a placa e avaliar se ela é verídica
    static char pos_cursor = 0;             // POR ENQUANTO ELA SÓ VE SE A PLACA ESTÁ DENTRO DAS NORMAS
    char char_pressed = '\0';

    if (char_pressed != '\0') {
        plate_buffer[pos_cursor] = char_pressed; // char_pressed vai ser a key processada que será atribuida mais tarde
        pos_cursor++;

        plate_buffer[pos_cursor] = '\0';
        system_state.update_display = 1;

        if (pos_cursor == 7) {
            pos_cursor = 0;

            if (strcmp(plate_buffer, "ADMPARK") == 0) {             // caso do administrador
                system_state.current_screen = SCREEN_ADMIN_SENHA;
            } else if (plate_validation(plate_buffer)) {            // placa validada, falta conferir com alguma das existentes
                flag_idosos_cpd = 0; // resetando a flag

                for (char i = 0; i < 5; i++) {
                    if (strcmp_P(plate_buffer, lista_placas_especiais[i]) == 0) { // strcmp_P compara uma string na RAM com uma na PROGMEM
                        flag_idosos_cpd = 1; // placa especial, estacionamento é de idosos / cpd
                        break;
                    } 
                }
                system_state.current_screen = SCREEN_TEMPO;
            } else {                                                // placa inválida
                system_state.current_screen = SCREEN_ERRO_PLACA;   
                tempo_inicio_erro = get_millis(); 
            }
            system_state.update_display = 1;
        }
    }
}

void DrawScreen_DigitarPlaca() {
    // Lógica para desenhar a tela de digitar placa
    send_comand_data(0x01, 0);  // Limpa a tela. // ou isso vai dentro de uma função separada? tanto faz
    _delay_ms(2);
    position_cursor(1, 2);
    send_text("DIGITE PLACA");
    position_cursor(2, 4);
    send_text(plate_buffer);
}

void DrawScreen_Tempo() {
    send_comand_data(0x01, 0); _delay_ms(2);
    position_cursor(1, 2);
    send_text("1)30M   2)1H");

    position_cursor(2, 2);
    send_text("3)1H30   4)2H"); 
}

void ProcessKey_SelectTime (unsigned int tecla) { // precisa ser unsigned int??
        if (IS_KEY_SET(tecla, MK_K1)) {     // tecla 1, para até 30 min
            if (flag_idosos_cpd) {
                valor_pagar = 0; // estacionamento gratuito para idosos / cpd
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
        else if (IS_KEY_SET(tecla, MK_K3)) {        // tecla 3, para até 1H30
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
