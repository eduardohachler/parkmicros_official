#pragma once

#include <avr/io.h>
#include <util/delay.h>
#include <string.h>
#include <avr/pgmspace.h>

// definição dos pinos que serão usados pelo LCD
#define PORT_LCD PORTC
#define DDR_LCD DDRC
#define RS_LCD PORTC4
#define EN_LCD PORTC5
// NAO USAR OS PINOS 0 E 1 - SERVEM PARA COMUNICAÇÃO SERIAL

// protótipos das funções básicas de todo LCD
void display_send_comand_data(char byte, char rs);
void display_send_text(const char* texto);
void Display_Init(void);
void display_set_cursor_position(char linha, char coluna);
void clear_display(void);
void display_send_text_P(PGM_P str);