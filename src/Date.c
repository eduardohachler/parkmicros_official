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

// ========================================================================
// SISTEMA DE DATA (RTC)
// ========================================================================
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

volatile uint8_t rtc_segundos = 0;
volatile uint8_t rtc_minutos = 0;
volatile uint8_t rtc_horas = 0;

// Prescaler escolhido = 1024
// Como o Timer2 tem 8 bits, ele transborda a cada 256 passos (0 a 255)
// Total de ciclos de CPU por interrupção = 1024 * 256 = 262144
#define CICLOS_POR_INTERRUPCAO (1024UL * 256UL)

void Timer2_RTC_Init(void) {
    // 1. Configura o Modo Normal (O Timer simplesmente conta até 255 e zera)
    TCCR2A = 0;
    TCCR2B = 0;

    // 2. Habilita a Interrupção de Overflow (Transbordo) do Timer2
    TIMSK2 = (1 << TOIE2);

    // 3. Configura o Prescaler para 1024 e liga o Timer
    // Bits CS22 = 1, CS21 = 1, CS20 = 1
    TCCR2B |= (1 << CS22) | (1 << CS21) | (1 << CS20);
}

// ---------------------------------------------------------
// INTERRUPÇÃO: Dispara automaticamente quando o Timer zera
// ---------------------------------------------------------
ISR(TIMER2_OVF_vect) {
    // Variável estática retém o valor entre as interrupções
    static uint32_t ciclos_acumulados = 0;

    // Adiciona exatamente os ciclos físicos que passaram nesta volta
    ciclos_acumulados += CICLOS_POR_INTERRUPCAO;

    // F_CPU representa a quantidade de ciclos que o chip executa em 1 segundo.
    // Se ultrapassamos esse valor, 1 segundo inteiro aconteceu.
    if (ciclos_acumulados >= F_CPU) {

        // Preserva o "resto" da divisão para compensar matematicamente na próxima
        // volta, eliminando qualquer atraso ao longo do dia.
        ciclos_acumulados -= F_CPU; 
        
        rtc_segundos++;
        
        if (rtc_segundos >= 60) {
            rtc_segundos = 0;
            rtc_minutos++;
            
            if (rtc_minutos >= 60) {
                rtc_minutos = 0;
                rtc_horas++;
                
                if (rtc_horas >= 24) {
                    rtc_horas = 0;
                }
            }
        }
    }
}