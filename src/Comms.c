// --- MENSAGENS ENVIADAS PELO PARKMICROS ---
// Primeiro byte: 'P' (Parkmicros)
//
// Segundo byte: Tipo da mensagem
    // E -> Estacionamento registrado.
    //  Ex.: "PEABC12340" (Mensagem do parkmicros 'P', estacionamento registrado 'E', placa 'ABC1234', modalidade '0')
    //
    // P -> Requisição de pagamento por cartão.
    //  Ex.: "PP12345612345250" (Mensagem do parkmicros 'P', requisição de pagamento 'P', número do cartão '123456', senha '12345', valor '250' (em centavos))
    //
    // I -> Imprimir comprovante.
    //  Ex.: "PI" + {2 bytes: número de bytes até o fim da mensagem} + {n bytes: texto do comprovante} (Mensagem do parkmicros 'P', impressão de comprovante 'I', tamanho do texto do comprovante, texto do comprovante)
    //
    // H -> Resposta de confirmação de recebimento de horário.
    //  Ex.: "PH" (Mensagem do parkmicros 'P', resposta de confirmação de recebimento de horário 'H')
    //
    // V -> Resposta de confirmação de recebimento de situação da via.
    //  Ex.: "PV" (Mensagem do parkmicros 'P', resposta de confirmação de recebimento de situação da via 'V')

// --- MENSAGENS RECEBIDAS PELO PARKMICROS ---
// Primeiro byte: 'S' (Servidor)
//
// Segundo byte: Tipo da mensagem
    // H -> Informação de data e horário informado pelo servidor.
    //  Ex.: "SH" + {1 byte dia} + {1 byte mês} + {2 bytes ano} + {1 byte hora} + {1 byte minuto}
    //
    // V -> Informação de situação da via.
    //  Ex.: "SV" + {1 byte: número de bytes até o fim da mensagem} + {7 bytes: nome da via} + {n-7 bytes: lista de placas}
    //
    // E -> Resposta de confirmação de recebimento de estacionamento registrado.
    //  Ex.: "SE" (Mensagem do servidor 'S', resposta de confirmação de recebimento de estacionamento registrado 'E')
    //
    // P -> Resposta de confirmação de recebimento de requisição de pagamento por cartão.
    //  Ex.: "SPS", "SPF" ou "SPI" (Mensagem do servidor 'S', resposta de confirmação de recebimento de requisição de pagamento por cartão 'P', status da requisição 'S' (sucesso), 'F' (falha, número do cartão ou senha incorretos) ou 'I' (falha, saldo insuficiente))
    //
    // I -> Resposta de confirmação de recebimento de impressão de comprovante.
    //  Ex.: "SI" (Mensagem do servidor 'S', resposta de confirmação de recebimento de impressão de comprovante 'I')

// ========================================================================

#include "Comms.h"
#include "Serial.h"
#include <string.h>
#include "Date.h"

#define MSG_T_NONE '\0'
#define MSG_T_ESTACIONAMENTO_REGISTRADO 'E'
#define MSG_T_REQ_PAG_CARTAO 'P'
#define MSG_T_IMPR_COMPROVANTE 'I'
#define MSG_T_RECEB_HORARIO 'H'
#define MSG_T_RECEB_SITUACAO_VIA 'V'
#define MSG_T_RECEB_CARTAO 'C'

#define PARKMICROS_TAG 'P'
#define SERVER_TAG 'S'

#define MSG_PAG_CARTAO_SUCESSO 'S'
#define MSG_PAG_CARTAO_FALHA 'F'
#define MSG_PAG_CARTAO_INSUFICIENTE 'I'

static OnPaymentResult_cb cb_payment = NULL;
static OnTimeReceived_cb  cb_time = NULL;
static OnViaStatus_cb     cb_via = NULL;
static OnSimpleAck_cb     cb_ack = NULL;
static OnCardInserted_cb  cb_card = NULL;

void Comms_Init(OnPaymentResult_cb pay_cb, OnTimeReceived_cb time_cb, OnViaStatus_cb via_cb, OnSimpleAck_cb ack_cb, OnCardInserted_cb card_cb) {
    cb_payment = pay_cb;
    cb_time = time_cb;
    cb_via = via_cb;    
    cb_ack = ack_cb;
    cb_card = card_cb;
    Serial_Init();
}

typedef enum {
    SERVER_R_UNFINISHED,
    SERVER_R_ESTACIONAMENTO_REGISTRADO,
    SERVER_R_REQ_PAG_CARTAO_SUCESSO,
    SERVER_R_REQ_PAG_CARTAO_FALHA,
    SERVER_R_REQ_PAG_CARTAO_INSUFICIENTE,
    SERVER_R_IMPR_COMPROVANTE
} Comms_Response;

typedef struct {
    uint8_t is_reading_received : 1; // 1 bit para indicar se o Comms está no meio da leitura de uma mensagem recebida no buffer serial.
    uint8_t is_card_pay : 1;
    uint8_t read_buffer_idx : 3;
    uint8_t via : 2;
    uint8_t bytes_left;
    char received_msg_type;
    char read_buffer[8];
} CommsStatus;

static uint32_t tempo_ultimo_byte = 0;

CommsStatus status;

bool is_valid_msg_type(char msg_type) {
    return (
        (msg_type == MSG_T_ESTACIONAMENTO_REGISTRADO) ||
        (msg_type == MSG_T_REQ_PAG_CARTAO) ||
        (msg_type == MSG_T_IMPR_COMPROVANTE) ||
        (msg_type == MSG_T_RECEB_HORARIO) ||
        (msg_type == MSG_T_RECEB_SITUACAO_VIA) ||
        (msg_type == MSG_T_RECEB_CARTAO)
    );
}

bool is_valid_card_pay_response(char r) {
    return (
        (r == MSG_PAG_CARTAO_SUCESSO) ||
        (r == MSG_PAG_CARTAO_FALHA) ||
        (r == MSG_PAG_CARTAO_INSUFICIENTE)
    );
}

void clear_status() {
    status.is_reading_received = 0;
    status.received_msg_type = 0;
    status.is_card_pay = 0;
    status.bytes_left = 0;
    status.read_buffer_idx = 0;
    status.via = 0;
    strcpy((char*)status.read_buffer, "");
}

void Comms_CheckTimeout() {
    // Se a máquina estiver no meio de uma leitura e o silêncio passar de 50ms.
    if (status.is_reading_received || status.received_msg_type != MSG_T_NONE) {
        if ((get_millis() - tempo_ultimo_byte) > 500) {
            clear_status(); // Aborta a leitura corrompida e zera a máquina.
            
            // Opcional: disparar callback de erro aqui.
        }
    }
}

void Comms_ReadReceivedChar(char received) {
    tempo_ultimo_byte = get_millis();

    if (status.is_reading_received) {
        if (status.received_msg_type != MSG_T_NONE) {
            // Já se sabe o tipo de mensagem que está sendo recebida (segundo byte já foi recebido).
            // Só pode ser horário ou lista de estacionamentos recentes.

            if (status.received_msg_type == MSG_T_RECEB_SITUACAO_VIA) {
                if (status.bytes_left == 0) {
                    status.bytes_left = (uint8_t)received;
                } else {
                    status.read_buffer[status.read_buffer_idx] = received;
                    status.read_buffer_idx++;
                    status.bytes_left--;
                    
                    // if (status.read_buffer_idx == 7) {
                    //     status.read_buffer[7] = '\0'; // Finaliza a string com segurança

                    //     if (status.via == 0) {
                    //         // Era o nome da rua (os primeiros 7 bytes)
                    //         if (status.read_buffer[0] == 'O') status.via = 1;
                    //         else if (status.read_buffer[0] == 'S') status.via = 2;
                    //         else if (status.read_buffer[0] == 'J') status.via = 3;
                    //     } else {
                    //         // Era uma placa.
                    //         if (cb_via != NULL) {
                    //             cb_via(status.via, status.read_buffer);
                    //         }
                    //     }

                    //     // Zera o índice para começar a montar o próximo bloco de 7 bytes
                    //     status.read_buffer_idx = 0;
                    // }

                    // if (status.bytes_left == 0) {
                    //     // Terminou de receber todas as placas.
                    //     Comms_SendSimpleAck('V');
                    //     clear_status();
                    // }

                    if (status.read_buffer_idx == 7) {
                        status.read_buffer[7] = '\0'; // Finaliza a string com segurança

                        if (status.via == 0) {
                            // Era o nome da rua (os primeiros 7 bytes)
                            if (status.read_buffer[0] == 'O') status.via = 1;
                            else if (status.read_buffer[0] == 'S') status.via = 2;
                            else if (status.read_buffer[0] == 'J') status.via = 3;
                            
                            // --- ADICIONADO: Avisa o sistema para preparar a rua
                            extern void System_PrepareViaSync(uint8_t via_id);
                            System_PrepareViaSync(status.via);
                        } else {
                            // Era uma placa. Avisa o sistema que ela continua estacionada
                            if (cb_via != NULL) {
                                cb_via(status.via, status.read_buffer);
                            }
                        }
                        status.read_buffer_idx = 0;
                    }

                    if (status.bytes_left == 0) {
                        // Terminou de receber todas as placas desta rua.
                        // --- ADICIONADO: Avisa o sistema para excluir quem não foi lido
                        extern void System_FinishViaSync(uint8_t via_id);
                        if (status.via != 0) {
                            System_FinishViaSync(status.via);
                        }
                        
                        Comms_SendSimpleAck('V');
                        clear_status();
                    }
                }
            }
            else if (status.received_msg_type == MSG_T_RECEB_HORARIO){
                status.read_buffer[status.read_buffer_idx] = received;
                status.bytes_left--;
                status.read_buffer_idx++;
                if (status.bytes_left == 0) {
                    uint16_t ano = ((uint16_t)status.read_buffer[2] << 8) | (uint8_t)status.read_buffer[3];
                    cb_time(
                        status.read_buffer[0],
                        status.read_buffer[1],
                        ano,
                        status.read_buffer[4],
                        status.read_buffer[5]
                    );
                    clear_status();
                }
            } 
            else if (status.received_msg_type == MSG_T_RECEB_CARTAO) {
                status.read_buffer[status.read_buffer_idx] = received;
                status.bytes_left--;
                status.read_buffer_idx++;

                if (status.bytes_left == 0) {
                    status.read_buffer[6] = '\0';

                    Comms_SendSimpleAck('C');   // responde o PC exigido no protocolo
                    if (cb_card != NULL) {      // sistema será avisado que o cartao chegou
                        cb_card(status.read_buffer);
                    }
                    clear_status();
                }
            }
        }
        else if (status.is_card_pay) {
            if (is_valid_card_pay_response(received)) {
                char status_pagamento = received;
                clear_status();
                
                if (cb_payment != NULL) {
                    cb_payment(status_pagamento);
                }
            }
            else 
                clear_status(); // ERRO
        }
        else if (is_valid_msg_type(received)) {
            if (received == MSG_T_ESTACIONAMENTO_REGISTRADO) {
                // Mensagem recebida era uma confirmação simples.
                clear_status();
                cb_ack(received);
            }
            else if (received == MSG_T_REQ_PAG_CARTAO) {
                status.is_card_pay = 1;
            }
            else if (received == MSG_T_IMPR_COMPROVANTE) {
                // Mensagem recebida foi a confirmação da requisição de impressão do comprovante.
                clear_status();
                cb_ack(received);
            } else {
                status.received_msg_type = received;
                if (received == MSG_T_RECEB_HORARIO) {
                    status.bytes_left = 6;
                }
                else if (received == MSG_T_RECEB_CARTAO) {
                    status.bytes_left = 6;
                }
            }
        }
        else // Não deve chegar aqui se o recebimento está funcionando.
            clear_status();
    } 
    else if (received == SERVER_TAG)
        status.is_reading_received = 1;
    else // Não deve chegar aqui se o recebimento está funcionando.
        clear_status();
}

void Comms_SendEstacionamentoRegistrado(ParkingTicket* ticket) {
    Serial_SendString("PE");
    Serial_SendString(ticket->plate);
    Serial_SendChar(ticket->modalidade + '0');
}

void Comms_SendReqPagCartao(const char* numero_cartao, const char* senha_cartao, const char* valor) {
    Serial_SendString("PP");
    Serial_SendChar((char)14U); // novo
    Serial_SendString(numero_cartao);
    Serial_SendString(senha_cartao);
    Serial_SendString(valor);
}

void Comms_SendImprComprovante(const char* mensagem) {
    uint16_t n = strlen(mensagem);
    uint8_t byte_alto = (uint8_t)(n >> 8);
    uint8_t byte_baixo = (uint8_t)(n & 0xFF);

    Serial_SendString("PI");
    Serial_SendChar((char)byte_alto);
    Serial_SendChar((char)byte_baixo);
    Serial_SendString(mensagem);
}

void Comms_SendSimpleAck(char ack) {
    Serial_SendChar('P');
    Serial_SendChar(ack);
}
