#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdbool.h>

// ~20ms com as teclas iguais para contar como um conjunto válido.
// Depende da frequência em que a função MK_CheckKeysState() é chamada!
#define CYCLES_UNTIL_VALID 3

// VÁLIDA SOMENTE PARA TECLADO 4x3!!!
#define MASCARA_MODIFICADORES ((1 << 9) | (1 << 11))

// --- MAPEAMENTO DE PINOS (Exemplo para o Arduino Nano) ---
// Linhas como Saídas: PD7(D7), PD6(D6), PD5(D5), PD4(D4)
#define ROW_PORT PORTD
#define ROW_DDR  DDRD
#define R0_PIN   PD7
#define R1_PIN   PD6
#define R2_PIN   PD5
#define R3_PIN   PD4

// Colunas como Entradas: PB0(D8), PB1(D9), PB2(D10)
#define COL_PORT PORTB
#define COL_PIN  PINB
#define COL_DDR  DDRB
#define C0_PIN   PB0
#define C1_PIN   PB1
#define C2_PIN   PB2
#define C3_PIN   PB3
// ---------------------------------------------------------

bool flag_key_pressed = 0;
bool flag_key_released = 0;
static unsigned int valid_mk_state = 0;
static unsigned int last_mk_state = 0;
static unsigned char counter = 0;
static unsigned int pressed_keys = 0;
static unsigned int released_keys = 0;
static unsigned int down_keys = 0;

// NOVA FUNÇÃO: O AVR precisa que você declare quem é entrada e saída
void Keyboard_Init() {
    // 1. Configura os pinos das Linhas como SAÍDA
    ROW_DDR |= (1 << R0_PIN) | (1 << R1_PIN) | (1 << R2_PIN) | (1 << R3_PIN);
    
    // 2. Mantém todas as Linhas em ALTO (desligadas por padrão)
    ROW_PORT |= (1 << R0_PIN) | (1 << R1_PIN) | (1 << R2_PIN) | (1 << R3_PIN);

    // 3. Configura os pinos das Colunas como ENTRADA
    COL_DDR &= ~((1 << C0_PIN) | (1 << C1_PIN) | (1 << C2_PIN) | (1 << C3_PIN));
    
    // 4. Habilita os resistores de PULL-UP internos do ATmega nas Colunas
    // (Isso evita que o pino fique flutuando, mantendo-o em 5V até a linha aterrá-lo)
    COL_PORT |= (1 << C0_PIN) | (1 << C1_PIN) | (1 << C2_PIN) | (1 << C3_PIN);
}

// Macro adaptada para os registradores PORT e PIN do AVR
#define ROW_SWEEP_STATE_CHK(row_idx, pin_name, state_var) do { \
    ROW_PORT &= ~(1 << pin_name); /* Aterra a linha específica (LOW). */ \
    \
    /* Pequeno delay de 1 ciclo de máquina (NOP) para estabilizar a capacitância do pino */ \
    __asm__ __volatile__("nop\n\t"); \
    \
    /* Lê a coluna. Se o pino for 0 (LOW), a tecla foi pressionada. */ \
    if (!(COL_PIN & (1 << C0_PIN))) state_var |= (1 << (row_idx * 4 + 0)); \
    if (!(COL_PIN & (1 << C1_PIN))) state_var |= (1 << (row_idx * 4 + 1)); \
    if (!(COL_PIN & (1 << C2_PIN))) state_var |= (1 << (row_idx * 4 + 2)); \
    if (!(COL_PIN & (1 << C3_PIN))) state_var |= (1 << (row_idx * 4 + 3)); \
    \
    ROW_PORT |= (1 << pin_name); /* Remove aterramento (Volta pra HIGH). */ \
} while(0)

bool validate_keys(unsigned int mk_state) {
    unsigned int normal_keys;
    unsigned int modifier_keys;
    
    normal_keys = mk_state & ~MASCARA_MODIFICADORES;
    modifier_keys = mk_state & MASCARA_MODIFICADORES;
    
    if (modifier_keys != 0) {
        normal_keys &= (normal_keys - 1); 
        if (normal_keys != 0) return 0; 
    } else {
        normal_keys &= (normal_keys - 1); 
        normal_keys &= (normal_keys - 1); 
        if (normal_keys != 0) return 0; 
    }
    
    return 1;
}

void MK_CheckKeysState() {
    unsigned int current_mk_state = 0;
    
    // Varredura
    ROW_SWEEP_STATE_CHK(0, R0_PIN, current_mk_state);
    ROW_SWEEP_STATE_CHK(1, R1_PIN, current_mk_state);
    ROW_SWEEP_STATE_CHK(2, R2_PIN, current_mk_state);
    ROW_SWEEP_STATE_CHK(3, R3_PIN, current_mk_state);
    
    // Debounce
    if (current_mk_state != last_mk_state)
        counter = 0;
    else
        if (counter <= CYCLES_UNTIL_VALID)
            counter++;
            
    last_mk_state = current_mk_state;
        
    // Validação
    if (counter == CYCLES_UNTIL_VALID) {
        if (validate_keys(current_mk_state)) {
            pressed_keys = current_mk_state & ~valid_mk_state;
            down_keys |= pressed_keys;
            released_keys = valid_mk_state & ~current_mk_state;
            down_keys &= ~released_keys;
            valid_mk_state = current_mk_state;
            
            if (pressed_keys != 0) flag_key_pressed = 1;
            if (released_keys != 0) flag_key_released = 1;
        }
    }
}

// EA = 0/1 no 8051 vira cli() e sei() no AVR
unsigned int MK_GetPressedKeys() {
    unsigned int safe_keys;
    cli(); // Pausa interrupções
    safe_keys = pressed_keys;
    sei(); // Religa interrupções
    return safe_keys;
}

unsigned int MK_GetReleasedKeys() {
    unsigned int safe_keys;
    cli();
    safe_keys = released_keys;
    sei();
    return safe_keys;
}

unsigned int MK_GetDownKeys() {
    unsigned int safe_keys;
    cli();
    safe_keys = down_keys;
    sei();
    return safe_keys;
}