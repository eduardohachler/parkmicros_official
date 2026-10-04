#include "Display.h"
#include "Keyboard.h"
#include "System.h"
#include <string.h>

SystemState system_state = {0};

// char time_chosen;   // 1 = 30 min, 2 = 60 min, 3 = 90 min, 4 = 120 min
// unsigned int valor_pagar;     // guardar em int para não usar float, mais leve para o microcontrolador

// uint32_t tempo_inicio_erro = 0;

/*TO-DO*/
void System_Init() {
    // 1. Descobrir e setar a data atual.

    // 2. Inicializar o "tick do sistema" para ter o tempo em milissegundos desde o boot do sistema.
    SystemTick_Init();

    // 3. Inicializar o display.
    Display_Init();

    // 4. Inicializar o teclado.
    Keyboard_Init();

    // 5. Inicializar porta serial.


    // 6. Inicializar o estado do sistema.
    system_state.current_screen = SCREEN_RELOGIO;

}

