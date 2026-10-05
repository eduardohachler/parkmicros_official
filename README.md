# parkmicros
## Módulos Bare-metal
- Display: controle do display
- Keyboard: controle do teclado
- Serial: controle da comunicação serial
- Relógio/data
  - Usa timer2 com cristal externo
  - long getCurrentMs() - Retorna o tempo atual em milissegundos (sim ou não?)
  - void getTimeString(char* dest)

## Módulos do Sistema
### System
- Controle de permanência / regularidade
- Pagamento
  - Detecção/contagem de moedas
  - Lógica do cartão de crédito

### UI
Contém as funções genéricas de desenho.

### Administrador
- Trocar data e horário pela máquina
- Visualizar placa e rua onde está o estacionamento irregular

### DrawScreen
Contém as funções de desenho de diferentes telas.

### ProcessKey
Contém as funções que definem o que cada pressionar de tecla faz nas diferentes telas.

### Comms
Contém as funções da interface de comunicação com servidor externo.

### Date
Contém as funções que expõem e controlam a data do RTC (Real Time Clock).

### Misc
Contém funções genéricas de uso geral no código.
- Parsing de texto.


## Telas
0. Relógio
1. DigitarPlaca
2. InsiraMoedasOuCartao
3. AdmSenha
4. AdmMenu