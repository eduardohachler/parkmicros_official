#include "Misc.h"

const char lista_placas_especiais[5][8] PROGMEM = { // const para não salvar na ram
	"IOS0098",
	"PEI1Z92",
	"IDO0192",
	"IDS0090",
	"PDE3400" };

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