typedef enum {
    SCREEN_RELOGIO = 0,
    SCREEN_DIGITAR_PLACA,
    SCREEN_ERRO_PLACA,
    SCREEN_PAGAMENTO,
    SCREEN_CARTAO_SENHA,
    SCREEN_ADMIN_SENHA,
    SCREEN_ADMIN_MENU
} Screen;

typedef struct {
    uint8_t current_screen : 4; // 4 bits são suficientes para armazenar os valores de 0 a 5
    uint8_t alarm_active : 1; // 1 bit para o estado do alarme. Quando o estado de algum estacionamento passou do tempo permitido, o alarme é ativado. O alarme só pode ser desativado manualmente pelo administrador.
    uint8_t update_display : 1; // 1 bit para indicar se o display precisa ser atualizado. Quando o estado do sistema muda, essa flag é setada para 1. O display só será atualizado quando essa flag estiver em 1, e após a atualização, ela volta para 0.
} SystemState;

void System_Init();


extern SystemState system_state;
