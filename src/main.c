#include <avr/io.h>
#include <avr/interrupt.h>
#include "Date.h"
#include "Keyboard.h"
#include "System.h"
#include "Display.h"
#include "Serial.h"
#include "Comms.h"

int main() {
    System_Init();

    sei(); // Habilita interrupções globais

    uint32_t ultimo_tempo_teclado = 0;
    uint32_t ultimo_tempo_display = 0;
    uint32_t ultimo_tempo_verificar_irregularidade = 0;

    // para testar puramente a exibição das mensagens
    System_SetScreen(SCREEN_RELOGIO);

    while (1) {
        uint32_t current_time = get_millis();
        System_UpdateTime(current_time);

        // ----------------------------------------------------
        // TAREFA 1: Varredura do Teclado (a cada 15ms)
        // ----------------------------------------------------
        if (current_time - ultimo_tempo_teclado >= 15) {
            ultimo_tempo_teclado = current_time;
            
            MK_CheckKeysState();
            
            // Se alguém apertou algo, você processa aqui instantaneamente
            if (flag_key_pressed) {
                unsigned int teclas = MK_GetPressedKeys();
                
                System_ProcessKey(teclas);

                flag_key_pressed = 0; // Limpa a flag
            } 
            System_CheckCoins();
        }

        // ----------------------------------------------------
        // TAREFA 2: Onda Quadrada de 1Hz (Muda a cada 500ms)
        // Quando o alarme estiver ativo, o pino PB5 (D13) vai gerar uma onda quadrada de 1Hz.
        // ----------------------------------------------------
        System_Alarm(current_time);
    
        // ----------------------------------------------------
        // TAREFA 3: Atualizar o Display (a cada 100ms)
        // ----------------------------------------------------
        if (current_time - ultimo_tempo_display >= 100) {
            ultimo_tempo_display = current_time;
            System_DrawScreen(current_time);
        }

        // ----------------------------------------------------
        // TAREFA 4: Verificar irregularidades (a cada 1s)
        // ----------------------------------------------------
        if (current_time - ultimo_tempo_verificar_irregularidade >= 1000) {
            ultimo_tempo_verificar_irregularidade = current_time;
            System_VerifyIrregularities(); // Ativa o alarme se houver irregularidades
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
