#include "Display.h"
#include "Keyboard.h"
#include "System.h"

SystemState system_state = {0};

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
