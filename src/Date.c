#include <avr/io.h>
#include <avr/interrupt.h>
#include "Date.h"
#include "System.h"
#include "Display.h"
#include <avr/pgmspace.h>
#include <avr/eeprom.h>

static const uint8_t feriados_nacionais[][2] PROGMEM = {
    {1, 1},   // Confraternização Universal
    {21, 4},  // Tiradentes
    {1, 5},   // Dia do Trabalho
    {7, 9},   // Independência
    {12, 10}, // N. Sra. Aparecida
    {2, 11},  // Finados
    {15, 11}, // Proclamação da República
    {20, 11}, // Consciência Negra
    {25, 12}  // Natal
};
#define NUM_FERIADOS_FIXOS 9

// Cada linha guarda {dia, mes}. Posição vazia vale 0xFF (padrão de fábrica) ou 0x00.   
uint8_t EEMEM eep_feriados[MAX_FERIADOS_EEPROM][2];
uint8_t EEMEM eep_bloqueios[MAX_BLOQUEIOS_EEPROM][2];

static int8_t find_date_in_eeprom(uint8_t (*tabela_eep)[2], uint8_t max_itens, uint8_t dia, uint8_t mes) {
    if (dia == 0 || dia > 31 || mes == 0 || mes > 12) return -1;

    for (uint8_t i = 0; i < max_itens; i++) {
        uint8_t d = eeprom_read_byte(&tabela_eep[i][0]);
        uint8_t m = eeprom_read_byte(&tabela_eep[i][1]);
        if (d == dia && m == mes) {
            return i; // Encontrou no índice 'i'
        }
    }
    return -1; // Não encontrou
}

static uint8_t toggle_date_in_eeprom(uint8_t (*tabela_eep)[2], uint8_t max_itens, uint8_t dia, uint8_t mes) {
    if (dia == 0 || dia > 31 || mes == 0 || mes > 12) return 0;

    // 1. Se a data já está cadastrada, remove (marca com 0xFF) -> permite ao Admin apagar!
    int8_t idx = find_date_in_eeprom(tabela_eep, max_itens, dia, mes);
    if (idx >= 0) {
        eeprom_update_byte(&tabela_eep[idx][0], 0xFF);
        eeprom_update_byte(&tabela_eep[idx][1], 0xFF);
        return 2; // 2 = Removido
    }

    // 2. Se não existe, procura o primeiro slot livre (0xFF ou 0x00)
    for (uint8_t i = 0; i < max_itens; i++) {
        uint8_t d = eeprom_read_byte(&tabela_eep[i][0]);
        if (d == 0xFF || d == 0) {
            eeprom_update_byte(&tabela_eep[i][0], dia);
            eeprom_update_byte(&tabela_eep[i][1], mes);
            return 1; // 1 = Adicionado com sucesso
        }
    }

    return 0; // 0 = Lista cheia
}

bool Date_IsFeriado(uint8_t dia, uint8_t mes) {
    // 1. Checa os feriados nacionais na Flash
    for (uint8_t i = 0; i < NUM_FERIADOS_FIXOS; i++) {
        if (dia == pgm_read_byte(&feriados_nacionais[i][0]) &&
            mes == pgm_read_byte(&feriados_nacionais[i][1])) {
            return true;
        }
    }
    // 2. Checa os feriados cadastrados pelo Admin na EEPROM
    return (find_date_in_eeprom(eep_feriados, MAX_FERIADOS_EEPROM, dia, mes) >= 0);
}

bool Date_IsBloqueado(uint8_t dia, uint8_t mes) {
    return (find_date_in_eeprom(eep_bloqueios, MAX_BLOQUEIOS_EEPROM, dia, mes) >= 0);
}

uint8_t Date_ToggleFeriado(uint8_t dia, uint8_t mes) {
    return toggle_date_in_eeprom(eep_feriados, MAX_FERIADOS_EEPROM, dia, mes);
}

uint8_t Date_ToggleBloqueio(uint8_t dia, uint8_t mes) {
    return toggle_date_in_eeprom(eep_bloqueios, MAX_BLOQUEIOS_EEPROM, dia, mes);
}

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
#include <stdlib.h>

typedef enum {
    RTC_NONE,
    RTC_SEGUNDO,
    RTC_MINUTO,
    RTC_HORA,
    RTC_DIA,
    RTC_MES,
    RTC_ANO
} RTC_UpdateLayer;

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

volatile uint8_t rtc_segundos = 0;
volatile uint8_t rtc_minutos = 0;
volatile uint8_t rtc_horas = 10;
volatile uint8_t rtc_dia = 1;
volatile uint8_t rtc_mes = 1;
volatile uint16_t rtc_ano = 2026;

volatile RTC_UpdateLayer update_layer = 0;

// Prescaler escolhido = 1024
// Como o Timer2 tem 8 bits, ele transborda a cada 256 passos (0 a 255)
// Total de ciclos de CPU por interrupção = 1024 * 256 = 262144
#define CICLOS_POR_INTERRUPCAO (1024UL * 256UL)

void RTC_Init(void) {
    // 1. Configura o Modo Normal (O Timer simplesmente conta até 255 e zera)
    TCCR2A = 0;
    TCCR2B = 0;

    // 2. Habilita a Interrupção de Overflow (Transbordo) do Timer2
    TIMSK2 = (1 << TOIE2);

    // 3. Configura o Prescaler para 1024 e liga o Timer
    // Bits CS22 = 1, CS21 = 1, CS20 = 1
    TCCR2B |= (1 << CS22) | (1 << CS21) | (1 << CS20);
    system_state.is_blocked = Date_IsBloqueado(rtc_dia, rtc_mes);
    system_state.is_holiday = Date_IsFeriado(rtc_dia, rtc_mes);
}

void RTC_SetDate(uint8_t dia, uint8_t mes, uint16_t ano, uint8_t hora, uint8_t min) {
    // 1. Desliga as interrupções para garantir uma operação atómica
    cli(); 
    
    rtc_dia = dia;
    rtc_mes = mes;
    rtc_ano = ano;
    rtc_horas = hora;
    rtc_minutos = min;
    rtc_segundos = 0; // Sincroniza o arranque do minuto
    
    system_state.dia_semana = Date_GetDayOfWeek(dia, mes, ano);

    update_layer = RTC_ANO;

    // 2. Volta a ligar as interrupções
    sei();
    system_state.is_blocked = Date_IsBloqueado(rtc_dia, rtc_mes);
    system_state.is_holiday = Date_IsFeriado(rtc_dia, rtc_mes);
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
        update_layer = RTC_SEGUNDO;

        if (rtc_segundos >= 60) {
            rtc_segundos = 0;
            rtc_minutos++;
            update_layer = RTC_MINUTO;
            
            if (rtc_minutos >= 60) {
                rtc_minutos = 0;
                rtc_horas++;
                update_layer = RTC_HORA;
                
                if (rtc_horas >= 24) {
                    rtc_horas = 0;
                    rtc_dia++;
                    update_layer = RTC_DIA;

                    system_state.dia_semana = Date_GetDayOfWeek(rtc_dia, rtc_mes, rtc_ano);
                    system_state.is_blocked = Date_IsBloqueado(rtc_dia, rtc_mes);
                    system_state.is_holiday = Date_IsFeriado(rtc_dia, rtc_mes);
                    // Descobre quantos dias tem o mês atual
                    uint8_t dias_neste_mes = 31; // A maioria tem 31
                    
                    if (rtc_mes == 4 || rtc_mes == 6 || rtc_mes == 9 || rtc_mes == 11) {
                        dias_neste_mes = 30;
                    } 
                    else if (rtc_mes == 2) {
                        // Lógica de ano bissexto (Divisível por 4, mas exceção para viradas de século)
                        if ((rtc_ano % 4 == 0 && rtc_ano % 100 != 0) || (rtc_ano % 400 == 0)) {
                            dias_neste_mes = 29;
                        } else {
                            dias_neste_mes = 28;
                        }
                    }

                    // Verifica se o dia ultrapassou o limite do mês atual
                    if (rtc_dia > dias_neste_mes) {
                        rtc_dia = 1; // Volta ao dia 1
                        rtc_mes++;   // Avança o mês
                        update_layer = RTC_MES;

                        // Verifica se o ano virou
                        if (rtc_mes > 12) {
                            rtc_mes = 1;
                            rtc_ano++;
                            update_layer = RTC_ANO;
                        }
                    }
                }
            }
        }
    }
}

void RTC_DrawDate(SystemState* state) {
    char buffer[6];
    uint8_t current_layer;

    cli();
    current_layer = update_layer;
    update_layer = RTC_NONE;
    sei();

    if (state->first_screen_draw) {
        clear_display();
        current_layer = RTC_ANO;

        display_set_cursor_position(1, 6);
        display_send_text(":");
        display_set_cursor_position(1, 9);
        display_send_text(":");
        display_set_cursor_position(0, 5);
        display_send_text("/");
        display_set_cursor_position(0, 8);
        display_send_text("/");
    }

    switch (current_layer) {
        case RTC_ANO:
            display_set_cursor_position(0, 9);
            utoa(rtc_ano, buffer, 10);
            display_send_text(buffer);
        case RTC_MES:
            display_set_cursor_position(0, 6);
            if (rtc_mes < 10) { buffer[0] = '0'; utoa(rtc_mes, buffer + 1, 10); } 
            else { utoa(rtc_mes, buffer, 10); }
            display_send_text(buffer);
        case RTC_DIA:
            display_set_cursor_position(0, 3);
            if (rtc_dia < 10) { buffer[0] = '0'; utoa(rtc_dia, buffer + 1, 10); } 
            else { utoa(rtc_dia, buffer, 10); }
            display_send_text(buffer);
        case RTC_HORA:
            display_set_cursor_position(1, 4);
            if (rtc_horas < 10) { buffer[0] = '0'; utoa(rtc_horas, buffer + 1, 10); } 
            else { utoa(rtc_horas, buffer, 10); }
            display_send_text(buffer);
        case RTC_MINUTO:
            display_set_cursor_position(1, 7);
            if (rtc_minutos < 10) { buffer[0] = '0'; utoa(rtc_minutos, buffer + 1, 10); } 
            else { utoa(rtc_minutos, buffer, 10); }
            display_send_text(buffer);
        case RTC_SEGUNDO:
            display_set_cursor_position(1, 10);
            if (rtc_segundos < 10) { buffer[0] = '0'; utoa(rtc_segundos, buffer + 1, 10); } 
            else { utoa(rtc_segundos, buffer, 10); }
            display_send_text(buffer);
        case RTC_NONE:
            break;
    }

    update_layer = 0;
}

uint8_t Date_GetDayOfWeek(uint8_t dia, uint8_t mes, uint16_t ano) {
    uint16_t dias_totais = 0;
    const uint8_t dias_por_mes[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    for (uint16_t y = 2000; y < ano; y++) {
        dias_totais += 365;

        if ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)) {
            dias_totais += 1;
        }
    }

    for (uint8_t m = 1; m < mes; m++) {
        dias_totais += dias_por_mes[m-1];

        if (m == 2) {
            if ((ano % 4 == 0 && ano % 100 != 0) || (ano % 400 == 0)) {
                dias_totais += 1;
            }
        }
    }
    // soma os dias do mês atual, com um -1 pois 01/01/2000 é o "dia 0"
    dias_totais += (dia - 1);

    return (dias_totais + 6) % 7;   // domingo = 0, segunda = 1. ...
}


uint16_t RTC_GetSecondsSinceMidnight() {
    uint16_t total = 0;
    
    // Pausa as interrupções para não ler uma hora quebrada caso o Timer vire no meio da leitura
    cli(); 
    uint8_t h = rtc_horas;
    uint8_t m = rtc_minutos;
    uint8_t s = rtc_segundos;
    sei();
    
    total += (uint16_t)h * 3600;
    total += (uint16_t)m * 60;
    total += (uint16_t)s;
    
    return total;
}