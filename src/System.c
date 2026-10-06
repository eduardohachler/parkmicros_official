#include "Display.h"
#include "Keyboard.h"
#include "System.h"
#include "Comms.h"
#include "Date.h"

#define MAX_TICKETS 50

SystemState system_state = {0};

// ----------------------------------------------------------
// Callbacks de recebimento de mensagens pela porta serial.
// ----------------------------------------------------------
void onPaymentResult(char status) {
    if (status == 'S') {
        DrawMessage("PAGAMENTO ACEITO", 2000, &system_state);
        // Atualizar a vaga no sistema. TO-DO
    } else if (status == 'I') {
        DrawMessage("SALDO INSUFICIENTE", 2000, &system_state);
    } else {
        DrawMessage("SENHA INVALIDA", 2000, &system_state);
    }
}

void onTimeReceived(uint8_t dia, uint8_t mes, uint16_t ano, uint8_t hora, uint8_t min) {

}

void onViaStatus(uint8_t via_id, const char* placa) {

}

void onSimpleAck() {

}

// ----------------------------------------------------------

ParkingTicket vagas[MAX_TICKETS] = {0}; // Inicializa todas as vagas como vazias. 50 * 17 bytes = 850 bytes.

/*TO-DO*/
void System_Init() {
    // 1. Descobrir e setar a data atual.

    // 2. Inicializar o "tick do sistema" para ter o tempo em milissegundos desde o boot do sistema.
    SystemTick_Init();

    // 3. Inicializar o display.
    Display_Init();

    // 4. Inicializar o teclado.
    Keyboard_Init();

    // 5. Inicializar módulo de comunicação (inicia módulo serial junto).
    Comms_Init(onPaymentResult, onTimeReceived, onViaStatus, onSimpleAck);

    // 6. Inicializar o estado do sistema.
    system_state.current_screen = SCREEN_RELOGIO;

}

bool System_AddTicket(ParkingTicket ticket) {
    for (int i = 0; i < MAX_TICKETS; i++) {
        if (vagas[i].plate[0] == '\0') { // Verifica se a vaga está vazia
            vagas[i] = ticket; // Adiciona o ticket na primeira vaga vazia
            return true; // Ticket adicionado com sucesso
        }
    }
    return false; // Não há vagas disponíveis
}

void System_RemoveTicket(const char* plate) {
    for (uint8_t i = 0; i < MAX_TICKETS; i++) {
        if (strcmp(vagas[i].plate, plate) == 0) { // Verifica se a placa corresponde
            vagas[i].plate[0] = '\0'; // Marca a vaga como vazia
            return; // Ticket removido com sucesso
        }
    }
}

bool System_VerifyIrregularities() {
    uint32_t current_time = get_millis();
    bool any_irregular = 0;

    for (uint8_t i = 0; i < MAX_TICKETS; i++) {
        // Pula vagas vazias.
        if (vagas[i].plate[0] == '\0') continue;

        if (current_time >= (vagas[i].expiration_time + 180000)) { // Tempo de expiração + 3 minutos
            vagas[i].irregular = 1;
            any_irregular = 1;
        }
        else {
            vagas[i].irregular = 0;
        }
    }

    return any_irregular;
}

void System_UpgradeTicket(const char* plate, uint8_t new_modality) {
    for (uint8_t i = 0; i < MAX_TICKETS; i++) {
        if (strcmp(vagas[i].plate, plate) == 0) { // Verifica se a placa corresponde
            vagas[i].modalidade = new_modality; // Atualiza a modalidade

            // Matemática para atualizar o tempo de expiração com base na nova modalidade
            uint32_t duration_ms = 0;

            // Define o tempo total em milissegundos baseado na modalidade do protocolo[cite: 38]
            switch (new_modality) {
                case 0: // 30 min (Comum ou Isenção PCD)
                    duration_ms = 30UL * 60UL * 1000UL; 
                    break;
                case 1: // 1 hora
                    duration_ms = 60UL * 60UL * 1000UL; 
                    break;
                case 2: // 1h30 (Normal)
                    duration_ms = 90UL * 60UL * 1000UL; 
                    break;
                case 3: // 2 horas (Limite máximo normal)
                    duration_ms = 120UL * 60UL * 1000UL; 
                    break;
                case 4: // Ilimitado (Exclusivo PCD/Idoso)
                    if (vagas[i].is_pcd_idoso) {
                        duration_ms = 0xFFFFFFFF; // Valor máximo possível em 32 bits
                    }
                    break;
            }

            // Aplica a matemática do recálculo
            if (duration_ms == 0xFFFFFFFF) {
                vagas[i].expiration_time = 0xFFFFFFFF; // Nunca expira
            } else {
                // O novo limite é o momento em que estacionou + o novo tempo total comprado
                vagas[i].expiration_time = vagas[i].start_time + duration_ms;
            }
            return; // Ticket atualizado com sucesso
        }
    }
}