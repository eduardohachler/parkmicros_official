#include <avr/pgmspace.h>

typedef enum {
    SCREEN_RELOGIO = 0,
    SCREEN_DIGITAR_PLACA,
    SCREEN_ERRO_PLACA,
    SCREEN_TEMPO,
    SCREEN_PAGAMENTO,
    SCREEN_CARTAO_SENHA,
    SCREEN_ADMIN_SENHA,
    SCREEN_ADMIN_MENU
} Screen;

typedef struct {
    uint8_t current_screen : 4; // 4 bits são suficientes para armazenar os valores de 0 a 5
    uint8_t alarm_active : 1; // 1 bit para o estado do alarme. Quando o estado de algum estacionamento passou do tempo permitido, o alarme é ativado. O alarme só pode ser desativado manualmente pelo administrador.
    uint8_t update_display : 1; // 1 bit para indicar se o display precisa ser atualizado. Quando o estado do sistema muda, essa flag é setada para 1. O display só será atualizado quando essa flag estiver em 1, e após a atualização, ela volta para 0.
    uint8_t is_pcd_idoso : 1; // 1 bit para indicar se o estacionamento é de idosos ou PCD. Quando uma placa especial é digitada, essa flag é setada para 1. Caso contrário, ela é 0.
    uint8_t show_message : 1; // 1 bit para indicar se uma mensagem deve ser mostrada no display. Quando uma mensagem é mostrada, essa flag é setada para 1. O display só será atualizado quando essa flag estiver em 1, e após a atualização, ela volta para 0.
    uint8_t text_buffer[8]; // buffer para armazenar o texto a ser exibido no display. Me parece que não é necessário mais de 8 bytes.
    uint32_t message_expiration_time; // tempo de expiração da mensagem a ser exibida no display, em milissegundos desde o boot do sistema. Quando uma mensagem é mostrada, essa variável é setada para o tempo atual + a duração da mensagem. O display só será atualizado quando o tempo atual for maior ou igual a essa variável.
    uint8_t valor_pagar[4]; // valor a ser pago pelo estacionamento, em centavos. Quando o tempo de estacionamento é selecionado, essa variável é setada para o valor correspondente. O valor a ser pago só será cobrado quando o pagamento for realizado.
} SystemState;

typedef struct {
    char plate[8]; // placa do carro, 7 caracteres + '\0'
    uint32_t start_time; // tempo de início do estacionamento, em milissegundos desde o boot do sistema
    uint32_t expiration_time; // tempo de expiração do estacionamento, em milissegundos
    uint8_t is_pcd_idoso : 1; // flag para indicar se o estacionamento é de idosos ou PCD
} ParkingSpot;

// extern char plate_buffer[8]; // buffer para armazenar a placa digitada
// extern char flag_idosos_cpd; // flag para indicar se o estacionamento é de idosos ou cpd
// extern unsigned int valor_pagar; // valor a ser pago pelo estacionamento, em centavos!!!
// extern uint32_t tempo_inicio_erro; // variável para armazenar o tempo de início do erro de placa

void System_Init();


extern SystemState system_state;
