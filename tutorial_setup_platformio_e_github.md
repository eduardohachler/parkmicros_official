# Guia Definitivo: PlatformIO + AVR (Bare-Metal) + GitHub

Este tutorial ensina como configurar um ambiente de desenvolvimento profissional em C/C++ puro (sem framework Arduino) para o microcontrolador ATmega328P (Arduino Nano) utilizando o VS Code, a extensão PlatformIO e o GitHub para trabalho em equipe.

## Pré-requisitos
1. [Visual Studio Code (VS Code)](https://code.visualstudio.com/) instalado.
2. [Git](https://git-scm.com/downloads) instalado no computador.
3. Uma conta no [GitHub](https://github.com/).

---

## Passo 1: Instalação do PlatformIO
O PlatformIO gerencia automaticamente o download de compiladores (AVR-GCC, AVRDude), eliminando a necessidade de instalar o Atmel Studio manualmente.

1. Abra o VS Code.
2. Vá na aba de **Extensões** (atalho `Ctrl+Shift+X`).
3. Pesquise por **PlatformIO IDE** (ícone de uma cabeça de formiga/alienígena).
4. Clique em **Install** e aguarde. O VS Code pode pedir para ser reiniciado após a instalação.

---

## Passo 2: Criando o Projeto (Bare-Metal)
Vamos criar o projeto e configurá-loc para rodar C puro, acessando diretamente os registradores do microcontrolador.

1. No VS Code, clique no ícone do PlatformIO na barra lateral esquerda.
2. No menu lateral, clique em **PIO Home > Open**.
3. Na tela principal, clique em **New Project**:
   * **Name:** `meu-projeto-nano` (ou o nome que preferir)
   * **Board:** `Arduino Nano ATmega328`
   * **Framework:** `Arduino` (vamos remover isso no próximo passo)
   * Clique em **Finish** e aguarde a criação das pastas.

### 2.1 Removendo a dependência do Arduino
Para programar em *Bare-Metal* (C puro):
1. Abra o arquivo `platformio.ini` que está na raiz do projeto.
2. **Apague ou comente** a linha `framework = arduino`. O arquivo deve ficar assim:

```ini
[env:nanoatmega328]
platform = atmelavr
board = nanoatmega328
```

3. Vá na pasta `src/`, renomeie o arquivo de `main.cpp` para `main.c`.
4. Substitua o conteúdo do `main.c` pelo código C padrão:

```c
#include <avr/io.h>
#include <util/delay.h>

int main(void) {
    // Configura o pino 13 (PB5) como saída
    DDRB |= (1 << DDB5);

    while (1) {
        PORTB ^= (1 << PORTB5); // Pisca o LED
        _delay_ms(1000);
    }
    return 0;
}
```

5. Clique no ícone de **Check (Build)** na barra inferior azul do VS Code. Neste momento, o PlatformIO fará o download automático de todos os compiladores necessários.

---

## Passo 3: Vinculando o Projeto ao GitHub (Para quem criou o projeto)
Se você já criou um repositório no site do GitHub (mesmo que ele tenha um arquivo `README.md` ou `LICENSE`), siga estes passos no terminal do VS Code (`Ctrl + \``) para enviar seus arquivos:

1. **Inicialize o Git na pasta:**
   ```bash
   git init
   ```
2. **Adicione os arquivos:**
   *(O arquivo `.gitignore` gerado pelo PlatformIO vai garantir que os compiladores pesados não sejam enviados)*
   ```bash
   git add .
   ```
3. **Faça o primeiro commit:**
   ```bash
   git commit -m "Commit inicial: Setup PlatformIO bare-metal"
   ```
4. **Renomeie a branch principal para main:**
   ```bash
   git branch -M main
   ```
5. **Conecte ao seu repositório na nuvem:**
   *(Substitua a URL abaixo pelo link do seu repositório)*
   ```bash
   git remote add origin https://github.com/alifepretend/parkmicros.git
   ```
6. **Sincronize arquivos existentes na nuvem (como README):**
   ```bash
   git pull origin main --rebase
   ```
7. **Envie os arquivos para o GitHub:**
   ```bash
   git push -u origin main
   ```

---

## Passo 4: Como um colega baixa e edita o projeto
A maior vantagem deste setup é a facilidade para trabalhar em equipe. O seu colega **não precisa configurar compiladores**.

**O que o colega deve fazer:**
1. Instalar o VS Code, Git e a extensão do PlatformIO.
2. Abrir o terminal no PC dele e clonar o repositório:
   ```bash
   git clone https://github.com/alifepretend/parkmicros.git
   ```
3. Abrir a pasta baixada no VS Code.
4. **Pronto!** O PlatformIO vai ler o arquivo `platformio.ini` e automaticamente baixar o *AVR-GCC* e *AVRDude* na máquina do colega. Ele já pode clicar em Build e Upload sem configurar mais nada.