#pragma once

// --- MENSAGENS ENVIADAS PELO PARKMICROS ---
// Primeiro byte: 'P' (Parkmicros)

// Segundo byte: Tipo da mensagem
    // E -> Estacionamento registrado.
    //  Ex.: "PEABC12340" (Mensagem do parkmicros 'P', estacionamento registrado 'E', placa 'ABC1234', modalidade '0')

    // P -> Requisição de pagamento por cartão.
    //  Ex.: "PP12345612345250" (Mensagem do parkmicros 'P', requisição de pagamento 'P', número do cartão '123456', senha '12345', valor '250' (em centavos))

    // I -> Imprimir comprovante.
    //  Ex.: "PI" + {2 bytes: número de bytes até o fim da mensagem} + {n bytes: texto do comprovante} (Mensagem do parkmicros 'P', impressão de comprovante 'I', tamanho do texto do comprovante, texto do comprovante)

    // H -> Resposta de confirmação de recebimento de horário.
    //  Ex.: "PH" (Mensagem do parkmicros 'P', resposta de confirmação de recebimento de horário 'H')

    // V -> Resposta de confirmação de recebimento de situação da via.
    //  Ex.: "PV" (Mensagem do parkmicros 'P', resposta de confirmação de recebimento de situação da via 'V')

    
// --- MENSAGENS RECEBIDAS PELO PARKMICROS ---
// Primeiro byte: 'S' (Servidor)

// Segundo byte: Tipo da mensagem
    // H -> Informação de data e horário informado pelo servidor.
    //  Ex.: "SH" + {1 byte dia} + {1 byte mês} + {2 bytes ano} + {1 byte hora} + {1 byte minuto}

    // V -> Informação de situação da via.
    //  Ex.: "SV" + {1 byte: número de bytes até o fim da mensagem} + {7 bytes: nome da via} + {n-7 bytes: lista de placas}

    // E -> Resposta de confirmação de recebimento de estacionamento registrado.
    //  Ex.: "SE" (Mensagem do servidor 'S', resposta de confirmação de recebimento de estacionamento registrado 'E')

    // P -> Resposta de confirmação de recebimento de requisição de pagamento por cartão.
    //  Ex.: "SPS", "SPF" ou "SPI" (Mensagem do servidor 'S', resposta de confirmação de recebimento de requisição de pagamento por cartão 'P', status da requisição 'S' (sucesso), 'F' (falha, número do cartão ou senha incorretos) ou 'I' (falha, saldo insuficiente))

    // I -> Resposta de confirmação de recebimento de impressão de comprovante.
    //  Ex.: "SI" (Mensagem do servidor 'S', resposta de confirmação de recebimento de impressão de comprovante 'I')