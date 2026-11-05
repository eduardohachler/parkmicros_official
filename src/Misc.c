#include "Misc.h"
#include "Keyboard.h"

const char lista_placas_especiais[5][8] PROGMEM = { // const para não salvar na ram
	"IOS0098",
	"PEI1Z92",
	"IDO0192",
	"IDS0090",
	"PDE3400" };

bool is_pcd_idoso(const char* plate) {
    for (uint8_t i = 0; i < 5; i++) {
        // strcmp_P(ponteiro_na_ram, ponteiro_na_progmem)
        if (strcmp_P(plate, lista_placas_especiais[i]) == 0) {
            return true;
        }
    }

    return false;
}

char its_a_letter (char c) {
    // 65 - A e 90 - Z          97 - a e 122 - z    EM ASCII
    if ((c >= 65 && c <= 90) || (c >= 97 && c <= 122)) return 1;   // retorna 1 se for uma letra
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

char MapKeyToChar(unsigned int tecla) {
    if (IS_KEY_SET(tecla, MK_K0)) return '0';
    if (IS_KEY_SET(tecla, MK_K1)) return '1';
    if (IS_KEY_SET(tecla, MK_K2)) return '2';
    if (IS_KEY_SET(tecla, MK_K3)) return '3';
    if (IS_KEY_SET(tecla, MK_K4)) return '4';
    if (IS_KEY_SET(tecla, MK_K5)) return '5';
    if (IS_KEY_SET(tecla, MK_K6)) return '6';
    if (IS_KEY_SET(tecla, MK_K7)) return '7';
    if (IS_KEY_SET(tecla, MK_K8)) return '8';
    if (IS_KEY_SET(tecla, MK_K9)) return '9';
    if (IS_KEY_SET(tecla, MK_KA)) return 'A';
    if (IS_KEY_SET(tecla, MK_KB)) return 'B';
    if (IS_KEY_SET(tecla, MK_KC)) return 'C';
    if (IS_KEY_SET(tecla, MK_KD)) return 'D';
    if (IS_KEY_SET(tecla, MK_KASTERISK)) return '*'; 
    if (IS_KEY_SET(tecla, MK_KSHARP)) return '#';
    
    return '\0'; // Nenhuma tecla válida detectada
}

uint16_t get_seconds() {
    return (uint16_t)(get_millis()/1000);
}

char lista_cartao_virtual[5][8] = {
    "WCC9850",
    "PIN0C20",
    "CAR0230",
    "VIR7960",
    "PAR8320" 
};

// como todo o nosso programa funciona em centavos, usaremos centavos, sem vírgula, para não ter problemas de arredondamento
uint16_t saldo_cartao_virtual_centavos[5] = {
    5000, // R$ 50,00
    2000, // R$ 20,00
    3000,
    6000,
    2000 
};

// Retorna 1 - Sucesso, 2 - Sem Crédito e 0 - Não possui cartão virtual
uint8_t Misc_ProcessVirtualCard(const char* plate, uint16_t cents) {
    for (uint8_t i = 0; i < 5; i++) {
        if (strcmp(plate, lista_cartao_virtual[i]) == 0) {
            if (saldo_cartao_virtual_centavos[i] >= cents) {
                saldo_cartao_virtual_centavos[i] -= cents;  // será debitado da conta
                return 1; // Pagamento bem-sucedido
            } else {
                return 2; // Saldo insuficiente
            }
        }
    }
    return 0; // Cartão não encontrado
}

