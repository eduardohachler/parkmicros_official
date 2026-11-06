#include "Serial.h"
#include <avr/interrupt.h>


#define UBRR_VALUE 51

// Tamanho do buffer (64 bytes é suficiente para as mensagens mais longas do protocolo)
#define RX_BUFFER_SIZE (64 + 64)

// Variáveis do Buffer Circular
// Usamos 'volatile' porque elas são alteradas invisivelmente pela interrupção
volatile char rx_buffer[RX_BUFFER_SIZE];
volatile uint8_t rx_head = 0; // Onde a interrupção ESCREVE
volatile uint8_t rx_tail = 0; // Onde a sua main LÊ

void Serial_Init(void) {
    UCSR0A &= ~(1 << U2X0);

    UBRR0H = (unsigned char)(UBRR_VALUE >> 8);
    UBRR0L = (unsigned char)UBRR_VALUE;

    // Habilita RX, TX e o RXCIE0 (Interrupção de Recepção Completa)
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);

#ifdef MODO_DEBUG_ATIVO
    // ==========================================
    // MODO DEBUG: 8-N-1 (Sem Paridade)
    // Permite ler os prints no monitor serial padrão do VS Code/Wokwi
    // ==========================================
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
#else
    // ==========================================
    // MODO PRODUÇÃO: 8-Odd-1 (Paridade Ímpar)
    // Padrão exigido pelo protocolo do servidor do professor
    // ==========================================
    UCSR0C = (1 << UPM01) | (1 << UPM00) | (1 << UCSZ01) | (1 << UCSZ00);
#endif
}
// ---------------------------------------------------------
// O CORAÇÃO DO SISTEMA: Interrupção de hardware (dispara sozinha)
// ---------------------------------------------------------
ISR(USART_RX_vect) {
    char data = UDR0; // Puxa o byte do registrador físico do ATmega
    
    // Calcula a próxima posição da cabeça, voltando a zero se chegar no fim do array
    uint8_t next_head = (rx_head + 1) % RX_BUFFER_SIZE;
    
    // Se o buffer não estiver lotado, salva o dado
    if (next_head != rx_tail) {
        rx_buffer[rx_head] = data;
        rx_head = next_head;
    }
}

bool Serial_Available(void) {
    // Se a cabeça está diferente da cauda, significa que há dados não lidos
    return (rx_head != rx_tail); 
}

char Serial_ReadChar(void) {
    if (rx_head == rx_tail) return '\0'; // Segurança: buffer vazio
    
    char data = rx_buffer[rx_tail];
    // Avança a cauda para "consumir" o dado
    rx_tail = (rx_tail + 1) % RX_BUFFER_SIZE; 
    return data;
}

void Serial_SendChar(char data) {
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = data;
}

void Serial_SendString(const char* str) {
    while (*str != '\0') {
        Serial_SendChar(*str);
        str++;
    }
}

#include <stdio.h>
#include <stdarg.h>

// Define um tamanho máximo seguro para a sua mensagem de log
#define DEBUG_BUFFER_SIZE 64 

// Apenas compila a função se estiver no ambiente de teste
#ifdef MODO_DEBUG_ATIVO

void Serial_Debug(const char *format, ...) {
    char buffer[DEBUG_BUFFER_SIZE];
    
    // Inicializa a lista de argumentos variáveis
    va_list args;
    va_start(args, format);
    
    // Formata a string de forma segura (evitando buffer overflow)
    vsnprintf(buffer, DEBUG_BUFFER_SIZE, format, args);
    
    va_end(args);
    
    // Usa a sua função de envio já existente para despachar o texto final
    Serial_SendString(buffer);
}

#else
// Se for produção, a função fica vazia e o compilador a remove inteiramente, 
// economizando ~1.5KB de Flash e mantendo o sistema leve.
void Serial_Debug(const char *format, ...) {}

#endif