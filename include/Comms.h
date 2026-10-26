#pragma once

#include <avr/pgmspace.h>
#include <stddef.h>
#include "System.h"

// ========================================================================
// DEFINIÇÃO DOS CALLBACKS (EVENTOS DE RECEPÇÃO)
// ========================================================================

/**
 * @brief Callback acionado ao receber o resultado de uma requisição de pagamento.
 * @param status 'S' (Sucesso), 'F' (Falha/Senha Incorreta) ou 'I' (Saldo Insuficiente).
 */
typedef void (*OnPaymentResult_cb)(char status);

/**
 * @brief Callback acionado quando a sincronização de data/hora é concluída.
 * @param dia Dia do mês (1-31).
 * @param mes Mês (1-12).
 * @param ano Ano completo com 4 dígitos (ex: 2026).
 * @param hora Hora (0-23).
 * @param min Minuto (0-59).
 */
typedef void (*OnTimeReceived_cb)(uint8_t dia, uint8_t mes, uint16_t ano, uint8_t hora, uint8_t min);

/**
 * @brief Callback acionado sequencialmente para cada placa recebida na consulta de via.
 * @param via_id Código numérico mapeado da via (1=OSVALDO, 2=SARMENT, 3=JPESSOA).
 * @param placa String terminada em '\0' contendo os 7 caracteres da placa.
 */
typedef void (*OnViaStatus_cb)(uint8_t via_id, const char* placa);

/**
 * @brief Callback acionado ao receber confirmações simples (Acknowledge) do servidor.
 * @param status 'E' (Confirmação de estacionamento) ou 'I' (Confirmação de impressão).
 */
typedef void (*OnSimpleAck_cb)(char status);

/**
 * @brief Callback acionado quando o servidor avisa que um cartão foi inserido.
 * @param cartao String contendo os 6 dígitos do cartão.
 */
typedef void (*OnCardInserted_cb)(const char* cartao);

// ========================================================================
// FUNÇÕES DO MÓDULO DE COMUNICAÇÃO
// ========================================================================

/**
 * @brief Inicializa o módulo e registra as funções que vão reagir às mensagens do servidor.
 * @param pay_cb Função de tratamento para resultados de pagamento por cartão.
 * @param time_cb Função de tratamento para atualização de horário do sistema.
 * @param via_cb Função de tratamento para processar as placas ativas de uma via.
 * @param ack_cb Função de tratamento para retornos simples (estacionamento/impressão).
 */
void Comms_Init(OnPaymentResult_cb pay_cb, 
                OnTimeReceived_cb time_cb, 
                OnViaStatus_cb via_cb,
                OnSimpleAck_cb ack_cb,
                OnCardInserted_cb card_cb);

/**
 * @brief Previne o travamento da máquina de estados (Framing Error).
 * Deve ser chamada constantemente no loop principal (main). Se o tempo desde o 
 * último caractere lido exceder 50ms, a leitura incompleta/corrompida é descartada.
 */
void Comms_CheckTimeout();

/**
 * @brief Alimenta a máquina de estados do protocolo com um novo caractere recebido.
 * Deve ser chamada na main() para cada byte retirado do buffer da comunicação serial.
 * @param received Caractere extraído do buffer RX da Serial.
 */
void Comms_ReadReceivedChar(char received);

// ========================================================================
// FUNÇÕES DE TRANSMISSÃO (ENVIO PARA O SERVIDOR)
// ========================================================================

/**
 * @brief Notifica o servidor sobre um novo estacionamento registrado.
 * Monta e envia o pacote "PE" seguido da placa e da modalidade.
 * 
 * @param placa String contendo a placa do veículo (ex: "ABC1234").
 * @param modalidade Código numérico da modalidade (0 a 4). A função converte 
 *                   automaticamente para o respectivo caractere ASCII.
 */
void Comms_SendEstacionamentoRegistrado(ParkingTicket* ticket);

/**
 * @brief Envia uma requisição de autorização de pagamento por cartão ao servidor.
 * Monta e envia o pacote "PP" seguido dos dados do cartão e do valor da cobrança.
 * 
 * @param numero_cartao String contendo o número do cartão digitado (ex: "123456").
 * @param senha_cartao  String contendo a senha do cartão (ex: "12345").
 * @param valor         String contendo o valor da transação em centavos (ex: "250" para R$ 2,50).
 */
void Comms_SendReqPagCartao(const char* numero_cartao, const char* senha_cartao, const char* valor);

/**
 * @brief Envia o texto de um comprovante para ser impresso ou registrado no servidor.
 * Calcula automaticamente o tamanho da string, divide em 2 bytes (Big-Endian) 
 * e monta o pacote "PI".
 * 
 * @param mensagem String contendo o texto completo do comprovante a ser impresso.
 */
void Comms_SendImprComprovante(const char* mensagem);

/**
 * @brief Envia uma confirmação simples (Acknowledge) de recebimento para o servidor.
 * Usado para confirmar pacotes que não possuem carga útil de resposta.
 * 
 * @param ack Caractere do tipo de confirmação. Exemplos: 'H' (Confirmação de 
 *            recebimento de Horário) ou 'V' (Confirmação de situação da Via).
 */
void Comms_SendSimpleAck(char ack);