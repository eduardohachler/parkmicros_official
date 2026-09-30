# parkmicros

- Display (Dado)
- Teclado (Lugu)
  - getLastKeyPressed() - Retorna última tecla pressionada.
- Relógio/data
  - Usa timer2 com cristal externo
  - long getCurrentMs() - Retorna o tempo atual em milissegundos (sim ou não?)
  - void getTimeString(char* dest)
- Comunicação serial
- Detecção/contagem de moedas
- Controle de permanência
- Administrador
  - Trocar data e horário pela máquina
  - Visualizar placa e rua onde está o estacionamento irregular
- UI
  - DrawTextInputField()
  - DrawClock()
  - DrawPasswordInputField()
- Sistema
  - void sleepUntil(date_t date) - Coloca o processador para dormir até a data passada.
  - void setCurrentDate(date_t date) - Configura a data atual do sistema.
  - void showMessage(const char* message)
  - void setScreen(int screen) - Muda para a tela passada.

## Telas
- 1. DigitarPlaca
- 2. InsiraMoedasOuCartao
- 3. AdmSenha
- 4. AdmMenu
