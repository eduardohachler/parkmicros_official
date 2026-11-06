#pragma once
#include <avr/pgmspace.h>
#include <stdbool.h>

typedef enum {
    VIA_DESCONHECIDA = 0, // 00 (Padrão ao registrar no parquímetro)
    VIA_OSVALDO = 1,      // 01
    VIA_SARMENT = 2,      // 10
    VIA_JPESSOA = 3       // 11
} ViaName;

typedef enum {
    SCREEN_RELOGIO = 0,
    SCREEN_DIGITAR_PLACA,
    SCREEN_ERRO_PLACA,
    SCREEN_ESCOLHER_MODALIDADE,
    SCREEN_PAGAMENTO,
    SCREEN_CARTAO_SENHA,
    SCREEN_ADMIN_SENHA,
    SCREEN_ADMIN_MENU,
    SCREEN_ADMIN_HORA,
    SCREEN_ADMIN_MULTAS,
    SCREEN_ADMIN_FERIADO,
    SCREEN_ADMIN_BLOQUEIO,
    SCREEN_DESEJA_COMPROVANTE,
} Screen;

typedef struct {
    char plate[8]; // placa do carro, 7 caracteres + '\0'
    uint16_t start_time; // tempo de início do estacionamento, em segundos desde o boot do sistema
    uint16_t expiration_time; // tempo de expiração do estacionamento, em segundos
    // Nota: 65536 segundos equivale a 18,2 horas. O suficiente para o expediente.
    uint8_t dia_criacao;
    uint8_t is_pcd_idoso : 1; // flag para indicar se o estacionamento é de idosos ou PCD
    uint8_t modalidade : 3; // modalidade de estacionamento, 0 = 30 minutos, 1 = 1 hora, 2 = 1 hora e 30 minutos, 3 = 2 horas, 4 = ilimitado
    uint8_t via : 2; // via de estacionamento, 0 = desconhecida, 1 = Osvaldo, 2 = Sarmento, 3 = João Pessoa
    uint8_t irregular : 1; // flag para indicar se o estacionamento é irregular, ou seja, se o tempo de estacionamento expirou e o pagamento não foi realizado
    uint8_t pendente_pagamento : 1;
    uint8_t presente_na_varredura : 1;
} ParkingTicket; // 16 bytes

typedef struct { 
    uint8_t current_screen : 4;
    uint8_t first_screen_draw : 1;
    uint8_t alarm_active : 1; // 1 bit para o estado do alarme. Quando o estado de algum estacionamento passou do tempo permitido, o alarme é ativado. O alarme só pode ser desativado manualmente pelo administrador.
    uint8_t update_display : 1; // 1 bit para indicar se o display precisa ser atualizado. Quando o estado do sistema muda, essa flag é setada para 1. O display só será atualizado quando essa flag estiver em 1, e após a atualização, ela volta para 0.
    uint8_t is_pcd_idoso : 1; // 1 bit para indicar se o estacionamento é de idosos ou PCD. Quando uma placa especial é digitada, essa flag é setada para 1. Caso contrário, ela é 0.
    uint8_t dia_semana : 3; // 0 - Domingo, 1 - Segundo, ... 6 - Sábado, precisa de 3 bits
    uint8_t show_message : 1; // 1 bit para indicar se uma mensagem deve ser mostrada no display. Quando uma mensagem é mostrada, essa flag é setada para 1. O display só será atualizado quando essa flag estiver em 1, e após a atualização, ela volta para 0.
    uint8_t modalidade_atual : 3;
    uint8_t is_blocked : 1;
    uint8_t is_holiday : 1;
    uint8_t multas_idx;
    uint8_t text_buffer[12]; // buffer para armazenar o texto a ser exibido no display. Me parece que não é necessário mais de 8 bytes.
    uint32_t message_expiration_time; // tempo de expiração da mensagem a ser exibida no display, em milissegundos desde o boot do sistema. Quando uma mensagem é mostrada, essa variável é setada para o tempo atual + a duração da mensagem. O display só será atualizado quando o tempo atual for maior ou igual a essa variável.
    uint8_t valor_pagar[4]; // valor a ser pago pelo estacionamento, em centavos. Quando o tempo de estacionamento é selecionado, essa variável é setada para o valor correspondente. O valor a ser pago só será cobrado quando o pagamento for realizado.
    uint16_t valor_inserido; // para salvar o valor inserido dentro desse estado
    uint32_t current_time;
    ParkingTicket* current_ticket;
} SystemState; // 27 bytes

extern SystemState system_state;

// ========================================================================
// GERENCIAMENTO DO SISTEMA E VAGAS
// ========================================================================

/**
 * @brief Inicializa o hardware (Display, Teclado, Timer) e o estado inicial do sistema.
 */
void System_Init();

/**
 * @brief Adiciona um novo veículo ao pool de memória.
 * @param ticket Estrutura preenchida com os dados do estacionamento.
 * @return true se salvo com sucesso, false se o limite de vagas foi atingido.
 */
bool System_AddTicket(ParkingTicket ticket);

/**
 * @brief Libera uma vaga no pool de memória inserindo '\0' no início da placa.
 * @param plate String contendo a placa do veículo a ser removido.
 */
// void System_RemoveTicket(const char* plate);
void System_RemoveTicket(ParkingTicket* ticket);

/**
 * @brief Varre todas as vagas ativas e verifica se o tempo expirou (incluindo 3 min de tolerância).
 * @return true se houver pelo menos um veículo irregular (aciona o alarme), false caso contrário.
 */
void System_VerifyIrregularities();

/**
 * @brief Estende o tempo de um veículo já estacionado.
 * @param plate String contendo a placa do veículo.
 * @param new_modality Novo código de modalidade (0 a 4) para recálculo do tempo.
 */
void System_UpgradeTicket(ParkingTicket* ticket, uint8_t new_modality);

// ========================================================================
// VARIÁVEIS GLOBAIS EXPORTADAS
// ========================================================================

void System_SetScreen(Screen newScreen);

/** 
 * @brief Estado global da interface e do hardware. 
 * Declarada como extern para que outros arquivos (.c) possam ler e alterar 
 * a tela atual ou acionar alertas sem precisar de funções Get/Set complexas.
 */
// extern SystemState system_state;

void System_DrawScreen(uint32_t current_time);

void System_ProcessKey(unsigned int tecla);

void System_SetScreen(Screen screen);

void System_Alarm(uint32_t last_alarm_time);

void System_UpdateDisplay();

void System_UpdateTime(uint32_t current_time);

void System_CheckCoins(void);

void System_ImprimirComprovante(ParkingTicket* ticket);

ParkingTicket* System_FindTicket(const char* plate);

int8_t System_TryVirtualCardPayment(const char* plate, uint16_t amount);

bool System_IsForaDeExpediente();