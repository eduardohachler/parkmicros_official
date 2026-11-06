#include "Display.h"
#include "Keyboard.h"
#include "System.h"
#include "Comms.h"
#include "Date.h"
#include "ProcessKey.h"
#include "DrawScreen.h"
#include "Serial.h"
#include <stdlib.h>
#include "Misc.h"

#define MAX_TICKETS 50
#define TEMPO_DE_TOLERANCIA (60*60*2) // 2 horas até o alarme disparar.

SystemState system_state = {0};
uint32_t ultimo_tempo_onda = 0;
typedef void (*DrawScreen_t)(SystemState*);
typedef void (*ProcessKey_t)(unsigned int, SystemState*);

DrawScreen_t current_DrawScreen = NULL;
ProcessKey_t current_ProcessKey = NULL;

extern uint8_t rtc_horas, rtc_dia;

ParkingTicket vagas[MAX_TICKETS] = {0}; // Inicializa todas as vagas como vazias. 50 * 17 bytes = 850 bytes.

ParkingTicket* System_FindTicket(const char* plate) {
    for (uint8_t i = 0; i < MAX_TICKETS; i++) {
        if (strcmp(vagas[i].plate, plate) == 0) { // Verifica se a placa corresponde
            return &vagas[i];
        }
    }
    return NULL;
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

void System_RemoveTicket(ParkingTicket* ticket) {
    ticket->plate[0] = '\0';
}

// ----------------------------------------------------------
// Callbacks de recebimento de mensagens pela porta serial.
// ----------------------------------------------------------
void System_ImprimirComprovante(ParkingTicket* ticket) {
    char recibo[64] = " PARKMICROS\r\nPlaca: ";
    strcat(recibo, ticket->plate);

    strcat(recibo, "\r\nMod: ");
    char mod_str[2];
    itoa(ticket->modalidade, mod_str, 10);
    strcat(recibo, mod_str);
    strcat(recibo, "\r\nBom passeio!");

    Comms_SendImprComprovante(recibo);
}

void onPaymentAccepted(ParkingTicket* ticket, uint8_t modalidade) {
    DrawMessage(PSTR("PAGAMENTO ACEITO"), 2000, &system_state);
    system_state.valor_inserido = 0;

    System_UpgradeTicket(ticket, system_state.modalidade_atual);
    Comms_SendEstacionamentoRegistrado(ticket);

    // System_ImprimirComprovante(ticket);

    system_state.text_buffer[0] = '\0';
    system_state.valor_pagar[0] = '\0';
    // System_SetScreen(SCREEN_RELOGIO);
    System_SetScreen(SCREEN_DESEJA_COMPROVANTE);
}


void onPaymentResult(char status) {
    if (status == 'S') {
        onPaymentAccepted(system_state.current_ticket, system_state.modalidade_atual);
    } else if (status == 'I') {
        DrawMessage(PSTR("SALDO INSUFICIENTE"), 2000, &system_state);
        System_SetScreen(SCREEN_PAGAMENTO);
    } else {
        DrawMessage(PSTR("SENHA INVALIDA"), 2000, &system_state);
        System_SetScreen(SCREEN_PAGAMENTO);
    }
}

void onTimeReceived(uint8_t dia, uint8_t mes, uint16_t ano, uint8_t hora, uint8_t min) {
    RTC_SetDate(dia, mes, ano, hora, min);
    // Serial_Debug("Time received.\n");
    Comms_SendSimpleAck('H');       // manda a resposta 'PH' de volta ao servidor
    System_UpdateDisplay();
}
/*
void onViaStatus(uint8_t via_id, const char* placa) {
    // Pode ser uma placa de um carro que estacionou ou que saiu do estacionamento.
    uint16_t current_time = (uint16_t)(get_millis()/1000.0f);

    ParkingTicket* ticket = System_FindTicket(placa);

    if (ticket == NULL) {   // O carro estacionou (Criado via PC)
        ParkingTicket newTicket = {0};
        newTicket.start_time = current_time;
        strcpy(newTicket.plate, placa);
        newTicket.via = via_id;
        
        // 5 minutos (300 seg) de tolerância para caminhar até a máquina e pagar
        newTicket.expiration_time = current_time + 300; 
        
        // Define explicitamente como pendente, para não poluir a modalidade final
        newTicket.pendente_pagamento = 1;
        newTicket.modalidade = 0; // Pode zerar a modalidade provisoriamente
        
        newTicket.is_pcd_idoso = is_pcd_idoso(placa);
        System_AddTicket(newTicket);
    }

}*/

void System_PrepareViaSync(uint8_t via_id) {
    // Antes da lista do PC chegar, marca todos os carros daquela rua como "ausentes"
    for (uint8_t i = 0; i < MAX_TICKETS; i++) {
        if (vagas[i].plate[0] != '\0' && vagas[i].via == via_id) {
            vagas[i].presente_na_varredura = 0; 
        }
    }
}

void System_FinishViaSync(uint8_t via_id) {
    for (uint8_t i = 0; i < MAX_TICKETS; i++) {
        // Se o carro é desta rua, mas o PC não enviou o nome dele, significa que ele foi embora
        if (vagas[i].plate[0] != '\0' && vagas[i].via == via_id && vagas[i].presente_na_varredura == 0) {
            System_RemoveTicket(&vagas[i]);
        }
    }
}

void onViaStatus(uint8_t via_id, const char* placa) {
    uint16_t current_time = RTC_GetSecondsSinceMidnight();
    ParkingTicket* ticket = System_FindTicket(placa);

    if (ticket == NULL) {   // O carro estacionou (Criado via PC)
        ParkingTicket newTicket = {0};
        newTicket.start_time = current_time;
        strcpy(newTicket.plate, placa);
        newTicket.via = via_id;
        
        // 5 minutos (300 seg) de tolerância inicial baseada no RTC
        newTicket.expiration_time = current_time + 300; 
        newTicket.dia_criacao = rtc_dia;
        newTicket.pendente_pagamento = 1;
        newTicket.modalidade = 0; 
        newTicket.is_pcd_idoso = is_pcd_idoso(placa);
        
        newTicket.presente_na_varredura = 1; // Salva da deleção
        System_AddTicket(newTicket);
    } else {    
        // O carro já estava estacionado e continua lá. Salva da deleção!
        ticket->presente_na_varredura = 1;
    }
}

void onSimpleAck(char status) {
    Serial_Debug("Received confirmation. Status: %c\n", status);
}

void onCardInserted(const char* cartao) {
    if (system_state.current_screen == SCREEN_PAGAMENTO) {  // definitivamente só deve aceitar o cartão na tela de aguardar pagamento
        ProcessKey_SetCartao(cartao);
        System_SetScreen(SCREEN_CARTAO_SENHA);
        Comms_SendSimpleAck('C');
    }
}


// uint32_t getModalityTime(uint8_t modality) {
//     // Matemática para atualizar o tempo de expiração com base na nova modalidade
//     uint32_t duration_ms = 0;

//     // Define o tempo total em milissegundos baseado na modalidade do protocolo[cite: 38]
//     switch (modality) {
//         case 0: // 30 min (Comum ou Isenção PCD)
//             duration_ms = 30UL * 60UL * 1000UL; 
//             break;
//         case 1: // 1 hora
//             duration_ms = 60UL * 60UL * 1000UL; 
//             break;
//         case 2: // 1h30 (Normal)
//             duration_ms = 90UL * 60UL * 1000UL; 
//             break;
//         case 3: // 2 horas (Limite máximo normal)
//             duration_ms = 120UL * 60UL * 1000UL; 
//             break;
//         case 4: // Ilimitado (Exclusivo PCD/Idoso)
//             duration_ms = 0xFFFFFFFF; // Valor máximo possível em 32 bits
//             break;
//     }

//     return duration_ms;
// }

// Retorna os segundos diretos (não precisa mais multiplicar por 1000)
uint16_t getModalitySeconds(uint8_t modality) {
    switch (modality) {
        case 0: return 30U * 60U;
        case 1: return 60U * 60U;
        case 2: return 90U * 60U;
        case 3: return 120U * 60U;
        case 4: return 0xFFFF; // Usa 0xFFFF para o infinito do PCD (maior que 18:00)
    }
    return 0;
}

// ----------------------------------------------------------

// ----------------------------------------------------------
// Callback de entrada de moedas.
// ----------------------------------------------------------

void onCoinInserted(uint8_t centavos) {     // aqui podemos receber de 8 bits, pois será ou 100 ou 50 centavos
    system_state.valor_inserido += centavos;
    uint16_t meta_pagamento = atoi((char*)system_state.valor_pagar);

    if (system_state.valor_inserido >= meta_pagamento) {
        // DrawMessage("PAGAMENTO ACEITO", 2000, &system_state);
        // system_state.valor_inserido = 0;

        // ParkingTicket novo_ticket = {0};
        // strcpy(novo_ticket.plate, (char*)system_state.text_buffer);
        // novo_ticket.start_time = get_millis();
        // novo_ticket.is_pcd_idoso = system_state.is_pcd_idoso;
        // novo_ticket.modalidade = system_state.modalidade_atual;

        // if (System_AddTicket(novo_ticket)) {
        //     System_UpgradeTicket(novo_ticket.plate, system_state.modalidade_atual);
        //     Comms_SendEstacionamentoRegistrado(novo_ticket.plate, system_state.modalidade_atual);
        
        //     System_ImprimirComprovante(novo_ticket.plate, system_state.modalidade_atual);
        // }

        // system_state.text_buffer[0] = '\0';
        // system_state.valor_pagar[0] = '\0';
        // System_SetScreen(SCREEN_RELOGIO);
        onPaymentAccepted(system_state.current_ticket, system_state.modalidade_atual);

    } else {
        char linha2[17] = "INSERIDO: R$";
        char num[5];

        itoa(system_state.valor_inserido / 100, num, 10);
        strcat(linha2, num);
        strcat(linha2, ",");
        uint8_t cent = system_state.valor_inserido % 100;
        if (cent < 10) strcat(linha2, "0");
        itoa(cent, num, 10);
        strcat(linha2, num);
        
        if (centavos == 100) DrawMessage2Lines("MOEDA: R$ 1,00", linha2, 1000, &system_state);
        else DrawMessage2Lines("MOEDA: R$ 0,50", linha2, 1000, &system_state);
    }
}

// ----------------------------------------------------------

void System_Init() {
    // 1. Descobrir e setar a data atual.
    RTC_Init();

    // 2. Inicializar o "tick do sistema" para ter o tempo em milissegundos desde o boot do sistema.
    SystemTick_Init();

    // 3. Inicializar o display.
    Display_Init();

    // 4. Inicializar o teclado.
    Keyboard_Init();

    // Pinos de sinal das duas moedas (R$ 0,50 e R$ 1,00)
    DDRD &= ~((1 << PD2) | (1 << PD3)); // define o pino PD2 e PD3 como entrada
    PORTD |= (1 << PD2) | (1 << PD3); // ativa o pull-up interno para os pinos PD2 e PD3
    
    // Coloca o pino do alarme (D13) como saída.
    DDRB |= (1 << PB5); 

    // 5. Inicializar módulo de comunicação (inicia módulo serial junto).
    Comms_Init(onPaymentResult, onTimeReceived, onViaStatus, onSimpleAck, onCardInserted);

    // 6. Inicializar o estado do sistema.
    System_SetScreen(SCREEN_RELOGIO);
}

void System_VerifyIrregularities() {
    // Se for fora de expediente ou dia bloqueado, desliga o alarme e aborta as multas
    if (System_IsForaDeExpediente() || system_state.is_blocked) {
        system_state.alarm_active = 0;
        PORTB &= ~(1 << PB5);
        return;
    }

    uint16_t current_time = RTC_GetSecondsSinceMidnight();
    bool any_irregular = 0;

    for (uint8_t i = 0; i < MAX_TICKETS; i++) {
        if (vagas[i].plate[0] == '\0') continue;

        // Se o admin pulou de dia (ou o carro dormiu na vaga), o ticket já era.
        if (vagas[i].dia_criacao != rtc_dia) {
            vagas[i].irregular = 1;
            any_irregular = 1;
            continue;
        }

        if (vagas[i].expiration_time != 0xFFFF && (current_time >= vagas[i].expiration_time + 180)) {
            vagas[i].irregular = 1;
            any_irregular = 1;
        } else {
            vagas[i].irregular = 0;
        }
    }

    if (any_irregular) {
        system_state.alarm_active = 1;
    } else if (!system_state.show_message) {
        system_state.alarm_active = 0;
        PORTB &= ~(1 << PB5);
    }
}

// void System_UpgradeTicket(ParkingTicket* ticket, uint8_t new_modality) {
//     ticket->modalidade = new_modality; // Atualiza a modalidade

//     // Matemática para atualizar o tempo de expiração com base na nova modalidade
//     uint32_t duration_ms = getModalityTime(new_modality);

//     // Aplica a matemática do recálculo
//     if (duration_ms == 0xFFFFFFFF) {
//         ticket->expiration_time = (uint16_t)(0xFFFF); // Nunca expira
//     } else {
//         // O novo limite é o momento em que estacionou + o novo tempo total comprado
//         ticket->expiration_time = ticket->start_time + duration_ms/1000;
//     }
//     return; // Ticket atualizado com sucesso
// }

void System_UpgradeTicket(ParkingTicket* ticket, uint8_t new_modality) {
    ticket->modalidade = new_modality; 
    ticket->pendente_pagamento = 0; // Limpa a flag provisória

    uint16_t duration_sec = getModalitySeconds(new_modality);

    if (duration_sec == 0xFFFF) {
        ticket->expiration_time = 0xFFFF; // PCD ilimitado
    } else {
        ticket->expiration_time = ticket->start_time + duration_sec;
    }
}

void System_DrawScreen(uint32_t current_time) {
    if (system_state.show_message) {
        if (system_state.message_expiration_time <= current_time) {
            system_state.show_message = 0; // Desativa a exibição da mensagem
            system_state.update_display = 1; // Atualiza a tela para voltar ao estado anterior
            
            system_state.first_screen_draw = 1; 
        }
    }
    if (system_state.update_display && !system_state.show_message) {
        system_state.update_display = 0; // Limpa a flag após atualizar
        current_DrawScreen(&system_state);
        
        system_state.first_screen_draw = 0;     // flag será apagada somente após desenhar na tela
    }
}

void System_ProcessKey(unsigned int tecla) {
    system_state.show_message = 0; // Desativa a exibição da mensagem ao pressionar qualquer tecla
    system_state.update_display = 1; // Atualiza a tela para voltar ao estado anterior
    
    current_ProcessKey(tecla, &system_state);
}

void System_SetScreen(Screen screen) {
    system_state.current_screen = screen;
    
    switch (screen) {
        case SCREEN_RELOGIO: 
            current_ProcessKey = ProcessKey_Relogio; 
            current_DrawScreen = DrawScreen_Relogio;
            break;
        case SCREEN_DIGITAR_PLACA: 
            current_ProcessKey = ProcessKey_DigitarPlaca; 
            current_DrawScreen = DrawScreen_DigitarPlaca;
            break;
        case SCREEN_ESCOLHER_MODALIDADE: 
            current_ProcessKey = ProcessKey_EscolherModalidade; 
            current_DrawScreen = DrawScreen_EscolherModalidade;
            break;
        case SCREEN_PAGAMENTO: 
            current_ProcessKey = ProcessKey_Pagamento; 
            current_DrawScreen = DrawScreen_Pagamento;
            break;
        case SCREEN_CARTAO_SENHA: 
            current_ProcessKey = ProcessKey_CartaoSenha;
            current_DrawScreen = DrawScreen_CartaoSenha; 
            break;
        case SCREEN_ADMIN_SENHA: 
            current_ProcessKey = ProcessKey_AdminSenha; 
            current_DrawScreen = DrawScreen_AdminSenha;
             break;
        case SCREEN_ADMIN_MENU: 
            current_ProcessKey = ProcessKey_AdminMenu; 
            current_DrawScreen = DrawScreen_AdminMenu;
            break;
        case SCREEN_ADMIN_HORA:
            current_ProcessKey = ProcessKey_AdminHora;
            current_DrawScreen = DrawScreen_AdminHora;
            break;
        case SCREEN_ADMIN_MULTAS:
            current_ProcessKey = ProcessKey_AdminMultas;
            current_DrawScreen = DrawScreen_AdminMultas;
            break;
        case SCREEN_ADMIN_FERIADO:
            current_ProcessKey = ProcessKey_AdminFeriado;
            current_DrawScreen = DrawScreen_AdminFeriado;
            break;
        case SCREEN_ADMIN_BLOQUEIO:
            current_ProcessKey = ProcessKey_AdminBloqueio;
            current_DrawScreen = DrawScreen_AdminBloqueio;
            break;
        case SCREEN_DESEJA_COMPROVANTE:
            current_ProcessKey = ProcessKey_DesejaComprovante;
            current_DrawScreen = DrawScreen_DesejaComprovante;
            break;
        default:
            break;
    }

    system_state.update_display = 1;
    system_state.first_screen_draw = 1;
}

void System_Alarm(uint32_t current_time) {
    if (system_state.alarm_active) 
            if (current_time - ultimo_tempo_onda >= 500) {
                ultimo_tempo_onda = current_time;
                
                // Inverte o estado do pino (Gera a onda quadrada)
                PORTB ^= (1 << PB5);
            }
}

void System_UpdateDisplay() {
    system_state.update_display = 1;
}

void System_UpdateTime(uint32_t current_time) {
    system_state.current_time = current_time;
}

void System_CheckCoins(void) {
    if (system_state.current_screen != SCREEN_PAGAMENTO) return;

    static uint8_t estado_anterior_m1 = 1;
    static uint8_t estado_anterior_m2 = 1;
    static uint32_t tempo_ultimo_toque = 0;

    uint32_t tempo_atual = get_millis();

    if (tempo_atual - tempo_ultimo_toque > 50) {
        uint8_t leitura_m1 = (PIND & (1 << PD2)) ? 1 : 0; 
        uint8_t leitura_m2 = (PIND & (1 << PD3)) ? 1 : 0;    
        
        if (leitura_m1 == 0 && estado_anterior_m1 == 1) onCoinInserted(100);
        if (leitura_m2 == 0 && estado_anterior_m2 == 1) onCoinInserted(50);
    
        estado_anterior_m1 = leitura_m1;
        estado_anterior_m2 = leitura_m2;
        tempo_ultimo_toque = tempo_atual;
    }
}

int8_t System_TryVirtualCardPayment(const char* plate, uint16_t amount) {
    for (uint8_t i = 0; i < NUM_CARTOES_VIRTUAIS; i++) {
        // Se a placa estiver cadastrada na lista de cartões virtuais
        if (strcmp(cartoes_virtuais[i].plate, plate) == 0) {
            
            // Verifica se tem limite suficiente
            if (cartoes_virtuais[i].saldo_centavos >= amount) {
                cartoes_virtuais[i].saldo_centavos -= amount; // Debita o saldo
                
                // Força a aprovação e já encaminha para a tela de impressão do comprovante
                onPaymentAccepted(system_state.current_ticket, system_state.modalidade_atual);
                return 1; // Sucesso
            } else {
                return -1; // Cartão existe, mas o saldo é insuficiente
            }
        }
    }
    return 0; // A placa não possui cartão virtual
}

bool System_IsForaDeExpediente() {
    if (system_state.is_holiday) return true; 
    if (system_state.dia_semana == 0) return true; // Domingo
    if (rtc_horas < 8) return true; // Antes das 8h (Qualquer dia)
    if (system_state.dia_semana == 6 && rtc_horas >= 12) return true; // Sábado acaba 12h
    if (rtc_horas >= 18) return true; // Segunda a sexta acaba 18h
    return false;
}


