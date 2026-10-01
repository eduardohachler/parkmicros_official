#ifndef MATRIX_KEYBOARD_H
#define MATRIX_KEYBOARD_H


#include <stdbool.h> 

/**
 * @brief Verifica se uma tecla específica está pressionada dentro de um conjunto de teclas.
 * 
 * Esta macro facilita a leitura do estado das teclas retornadas pelas funções Get.
 * Ela aplica uma máscara bit a bit (AND) para verificar se o bit correspondente
 * à tecla desejada está em nível lógico 1 (ativo).
 * 
 * @example if (IS_KEY_SET(teclas_pressionadas, MK_KASTERISK)) { ... }
 */
#define IS_KEY_SET(keys, bit_position) (((keys) & (1 << (bit_position))) != 0)

/* =========================================================================
 * MAPEAMENTO DE BITS PARA O TECLADO 4x4
 * =========================================================================
 * Estes valores NÃO são os caracteres ASCII (como '1' ou 'A'), mas sim as 
 * POSIÇÕES DOS BITS (de 0 a 15) dentro da variável 'unsigned int' (16 bits)
 * que armazena o estado do teclado.
 */
 
// Linha 0
#define MK_K1 0         // Bit 0
#define MK_K2 1         // Bit 1
#define MK_K3 2         // Bit 2
#define MK_KA 3         // Bit 3

// Linha 1
#define MK_K4 4         // Bit 4
#define MK_K5 5         // Bit 5
#define MK_K6 6         // Bit 6
#define MK_KB 7         // Bit 7

// Linha 2
#define MK_K7 8         // Bit 8
#define MK_K8 9         // Bit 9
#define MK_K9 10        // Bit 10
#define MK_KC 11        // Bit 11

// Linha 3
#define MK_KASTERISK 12 // Bit 12 (Tecla *)
#define MK_K0 13        // Bit 13
#define MK_KSHARP 14    // Bit 14 (Tecla #)
#define MK_KD 15        // Bit 15


/* =========================================================================
 * FLAGS GLOBAIS DE EVENTO
 * =========================================================================
 * Estas flags são ativadas (setadas para 1) automaticamente pela função 
 * MK_CheckKeysState() sempre que ocorre uma alteração no estado do teclado.
 * 
 * IMPORTANTE: O desenvolvedor deve redefinir essas flags para 0 manualmente 
 * na função main() após processar o evento, para evitar leituras repetidas.
 */
extern bool flag_key_pressed;  // Vai para 1 quando uma ou mais teclas são apertadas
extern bool flag_key_released; // Vai para 1 quando uma ou mais teclas são soltas


/* =========================================================================
 * PROTÓTIPOS DAS FUNÇÕES PRINCIPAIS
 * =========================================================================
 */

/**
 * @brief Inicializa os pinos de hardware do microcontrolador.
 * 
 * Configura os registradores DDR e PORT do ATmega328P. Define as linhas 
 * como saídas e as colunas como entradas com resistores de pull-up ativados.
 * DEVE ser chamada uma única vez dentro da função main() antes do loop principal.
 */
void Keyboard_Init();

/**
 * @brief Realiza a varredura física do teclado, debounce e validação (anti-ghosting).
 * 
 * Atualiza os estados internos das teclas. Para que o teclado responda corretamente,
 * esta função DEVE ser chamada continuamente (ex: a cada ciclo do loop infinito 
 * na main, ou dentro da interrupção de um Timer a cada ~5ms a 20ms).
 */
void MK_CheckKeysState();

/**
 * @brief Retorna as teclas que acabaram de ser pressionadas neste exato momento.
 * 
 * Útil para disparar eventos únicos (como digitar um número em uma tela).
 * Se o usuário mantiver a tecla segurada, ela só aparecerá aqui na primeira leitura.
 * 
 * @return unsigned int (Cada bit em '1' representa uma tecla recém-pressionada).
 */
unsigned int MK_GetPressedKeys();

/**
 * @brief Retorna as teclas que acabaram de ser soltas neste exato momento.
 * 
 * Útil para eventos que devem ocorrer ao finalizar o clique (onRelease).
 * 
 * @return unsigned int (Cada bit em '1' representa uma tecla recém-solta).
 */
unsigned int MK_GetReleasedKeys();

/**
 * @brief Retorna as teclas que estão atualmente sendo seguradas (pressionadas continuamente).
 * 
 * Útil para ações contínuas (ex: segurar um botão para acelerar um motor).
 * 
 * @return unsigned int (Cada bit em '1' representa uma tecla mantida pressionada).
 */
unsigned int MK_GetDownKeys();

#endif // MATRIX_KEYBOARD_H