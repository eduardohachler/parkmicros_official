#include <avr/io.h>
#include <avr/interrupt.h>
#include "Date.h"


// ========================================================================
// SISTEMA DE TEMPO (MILLIS)
// ========================================================================

// Variável que vai contar os milissegundos.
// 'volatile' obriga o compilador a sempre ler ela da RAM, pois ela muda "invisivelmente" na interrupção.
volatile uint32_t system_millis = 0;

// Interrupção do Timer0 chamada EXATAMENTE a cada 1 milissegundo
ISR(TIMER0_COMPA_vect) {
    system_millis++;
}

// Função para pegar o tempo com segurança
uint32_t get_millis() {
    uint32_t tempo_atual;
    // Precisamos pausar as interrupções rapidamente para ler a variável de 32 bits,
    // caso contrário, a interrupção pode corromper a leitura no meio do processo.
    cli(); 
    tempo_atual = system_millis;
    sei();
    return tempo_atual;
}

void SystemTick_Init() {
    // Configura o Timer0 para o Modo CTC (Clear Timer on Compare Match)
    TCCR0A |= (1 << WGM01);
    
    // Configura o Prescaler para 64
    // Com clock de 16MHz: 16.000.000 / 64 = 250.000 "ticks" por segundo
    TCCR0B |= (1 << CS01) | (1 << CS00);
    
    // Para ter 1ms (1000 vezes por segundo): 250.000 / 1000 = 250
    // Como começa do 0, colocamos 249.
    OCR0A = 249;
    
    // Habilita a interrupção de Comparação A do Timer0
    TIMSK0 |= (1 << OCIE0A);
}