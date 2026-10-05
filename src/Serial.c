#include "Serial.h"
#include <avr/interrupt.h>


#define UBRR_VALUE 51

// Tamanho do buffer (64 bytes é suficiente para as mensagens mais longas do protocolo)
#define RX_BUFFER_SIZE 64 

// Variáveis do Buffer Circular
// Usamos 'volatile' porque elas são alteradas invisivelmente pela interrupção
volatile char rx_buffer[RX_BUFFER_SIZE];
volatile uint8_t rx_head = 0; // Onde a interrupção ESCREVE
volatile uint8_t rx_tail = 0; // Onde a sua main LÊ

void Serial_Init(void) {
    UBRR0H = (unsigned char)(UBRR_VALUE >> 8);
    UBRR0L = (unsigned char)UBRR_VALUE;

    // Habilita RX, TX e agora o RXCIE0 (Interrupção de Recepção Completa)
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);

    // Configuração 8-Odd-1
    UCSR0C = (1 << UPM01) | (1 << UPM00) | (1 << UCSZ01) | (1 << UCSZ00);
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