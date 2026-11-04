#include "Display.h"

void pulse_lcd() {

    PORT_LCD |= (1 << EN_LCD);     // subida do pino EN
    _delay_us(2); // pulso de clock dura um nínimo de 450ns
    PORT_LCD &= ~(1 << EN_LCD);    // descida do pino EN, zera apenas o pino EN
    _delay_us(2);
}

// mesma ideia do laboratório, deverá ser repatirdo os 8 bits em parte alta e parte baixa, enviá-los um por vez
void display_send_comand_data(char byte, char rs) {

    PORT_LCD &= ~(1 << RS_LCD);     // limpa o valor anterior de rs, forçando-o para 0
    PORT_LCD |= (rs << RS_LCD);     // vai deixar 0 ou 1 em rs dependendo do valor recebido

    // importante, estamos enviando a parte baixa dessa vez, não a parte alta
    PORT_LCD &= 0xF0;              // zera a parte baixa parra receber o novo byte
    PORT_LCD |= ((byte >> 4) & 0x0F);     // muda a parte alta do byte para a parte baixa, e introduz nos pinos
    pulse_lcd();

    PORT_LCD &= 0xF0;             // novamente limpa a parte alta
    // agora a parte baixa será movida para a parte alta, e introduzida nos pinos
    PORT_LCD |= (byte  & 0x0F);
    pulse_lcd();

    _delay_us(40);                   // no datasheet, o delay recomendado é de 37 a 40 microsegundos, 40 é um valor seguro
}

void Display_Init(void) {
    DDR_LCD |= 0x3F; // definindo os pinos como saída, 0 ao 5

    _delay_ms(50); // para a energia da placa estabilizar, o tempo recomendado é esse

    PORT_LCD &= ~(1 << RS_LCD);     // forçar o pino rs para 0, enviaremos comandos
    // os comandos enviados serão para acordar o LCD
    // recomendado usar apenas 1 uso de clock para esses comandos
    PORT_LCD &= 0xF0;
    PORT_LCD |= 0x03;   // acordando o dorminhoco
    pulse_lcd();
    _delay_ms(5);       // espera 5ms, recomendado no datasheet

    PORT_LCD &= 0xF0;
    PORT_LCD |= 0x03;   // acordando o dorminhoco de novo, mas com delay menor
    pulse_lcd();
    _delay_us(150);     // espera 150us, recomendado no datasheet > 100us

    PORT_LCD &= 0xF0;
    PORT_LCD |= 0x03;   // acordando o dorminhoco pela 3 vez
    pulse_lcd();
    _delay_us(150);     // espera 150us, recomendado no datasheet > 100us

    // mudando para o modo de 4 bits agora
    PORT_LCD &= 0xF0;
    PORT_LCD |= 0x02;   
    pulse_lcd();
    _delay_ms(2);           // espera 2ms, recomendado no datasheet

    display_send_comand_data(0x28, 0);   // display possui 2 linhas
    display_send_comand_data(0x08, 0);   // liga a tela, sem cursor 
    display_send_comand_data(0x01, 0);   // limpar a tela, exige um delay maior
    _delay_ms(2);                   // recomendado no datasheet
    display_send_comand_data(0x0C, 0);   // liga a tela novamente, mas sem o cursor
}

void display_send_text(const char* texto) {
    while(*texto != '\0') {
        display_send_comand_data(*texto, 1);  // 1 em rs para dizer que é um dado
        texto++;
    }
}

void display_set_cursor_position(char line, char column) {

    char adress = 0;
    if (line == 1) {
        adress = 0x80 + column;     // primeira linha começa no endereço 0x80
    } else {
        adress = 0xC0 + column;     // segunda linha começa no endereço 0xC0
    }
    display_send_comand_data(adress, 0);    // instrução para o cursor ir para essa posição desejada
}

void clear_display() {
    display_send_comand_data(0x01, 0);   // comando para limpar a tela
    _delay_ms(2);                // delay recomendado no datasheet
}

void display_send_text_P(PGM_P str) {
    char c;
    while ((c = pgm_read_byte(str++)) != '\0') {
        display_send_comand_data(c, 1);
    }
}