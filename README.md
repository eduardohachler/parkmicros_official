# ParkMicros — Bare-Metal Embedded Parking Meter

**ParkMicros** is a bare-metal embedded parking meter firmware developed in C for the **AVR ATmega328P (16 MHz)** microcontroller. Written directly against hardware registers (`avr-libc`, zero Arduino HAL overhead), the system manages up to 50 concurrent parking spaces, multi-tier pricing and upgrades, coin/card payments, real-time violation tracking, and bidirectional serial communication with a central server.

---

## Key Engineering Highlights

* **Non-Blocking Cooperative Scheduler:** Driven by a 1 ms hardware tick (`Timer0` CTC), the super-loop schedules keypad scanning (15 ms), display refresh (100 ms), alarm wave generation (500 ms), violation audits (1 s), and continuous serial parsing without blocking delays.
* **Zero-Drift Software RTC:** Uses `Timer2` overflow interrupts with a cycle-remainder accumulator (`cycles += 262144; if >= F_CPU`) to eliminate cumulative clock drift without requiring an external 32.768 kHz crystal.
* **Memory Optimization for 2 KB SRAM:** Constant UI strings, the T9 keypad lookup table, and fixed national holidays are stored in Flash (`PROGMEM`), while custom admin holidays and blocked dates persist in internal **EEPROM** (`eeprom_update_byte` to minimize wear).
* **Integer-Only Financial Math:** All monetary values and virtual card balances are computed in cents (`uint16_t`) to avoid floating-point overhead and rounding errors.
* **Interrupt-Driven USART & Circular Buffer:** Incoming serial frames (19200 bps) are captured inside `USART_RX_vect` into a 128-byte ring buffer, preventing byte loss during LCD updates.

---

## Architecture Overview

The firmware is cleanly split into **Bare-Metal Drivers** (hardware abstraction) and **System Modules** (business logic and UI):

### Bare-Metal Drivers 

| Module | Implementation & Design Rationale |
| :--- | :--- |
| **`Display`** | Drives a 16x2 HD44780-compatible LCD in **4-bit parallel mode** (6 GPIO pins total) to conserve I/O. Includes datasheet-compliant initialization and `PROGMEM` text output (`display_send_text_P`) to preserve SRAM. |
| **`Keyboard`** | Scans a 4x4 matrix keypad (`PD4–PD7` rows, `PB0–PB3` columns with internal pull-ups) using a `NOP` settling delay, 3-cycle software debouncing, key-combination validation, edge detection (pressed/released/down), and atomic interrupt-safe getters (`cli()`/`sei()`). |
| **`Serial`** | Bare-metal USART at **19200 bps** with interrupt-driven RX into a 128-byte ring buffer. Supports compile-time switching (`MODO_DEBUG_ATIVO`) between **8-O-1** (Odd parity, production server protocol) and **8-N-1** (debug logging, completely stripped in release builds to save ~1.5 KB of Flash). |
| **`Date`** | Combines two hardware timers: `Timer0` (CTC, prescaler 64) for atomic 32-bit `get_millis()` ticks, and `Timer2` (Normal overflow, prescaler 1024) for a full leap-year RTC with incremental LCD redraw (`RTC_UpdateLayer`) to prevent screen flicker. Also manages national holidays (`PROGMEM`) and admin-defined holidays/blocked days (`EEPROM`). |

### System & Application Modules

* **`System`:** Core state machine and business logic. Uses **function pointers** (`current_DrawScreen`, `current_ProcessKey`) for clean $O(1)$ screen transitions. Manages:
  * **Slot & Irregularity Tracking:** Tracks up to 50 vehicles in RAM (`vagas[50]`), enforces a 5-minute arrival grace period (300 s), validates operating hours (Mon–Fri 08:00–18:00, Sat 08:00–12:00; free on Sundays/holidays), reconciles departed cars during street syncs, and triggers a 1 Hz square-wave alarm on `PB5` (D13) on violations or >2h overstays.
  * **Payments & Upgrades:** Polls physical coin acceptors (`PD2` = R$ 1.00, `PD3` = R$ 0.50 with 50 ms debounce), processes virtual card auto-debit, handles server-authorized card payments, and computes upgrade price differentials when extending an active ticket.
* **`Comms`:** Event-driven, byte-by-byte binary/ASCII protocol parser (`P` = ParkMicros, `S` = Server) using bit-fields (`CommsStatus`) for minimal RAM footprint, callback registration, and a 500 ms silence timeout (`Comms_CheckTimeout`) to recover from corrupted frames.
* **`UI`:** Reusable interface primitives including **T9 multi-tap alphanumeric input** (`ProcessInputPlaca`, 900 ms window) for license plates, direct numeric input (`ProcessNumericInput`), password masking (`*`), and non-blocking marquee text scrolling (`DrawLoopText`).
* **`DrawScreen`:** Dedicated view renderer for each screen, non-blocking timed notification banners (`DrawMessage` / `DrawMessage2Lines`), and the irregular-vehicle browser.
* **`ProcessKey`:** Dedicated input controller for each screen, handling license plate validation, hidden admin access (`ADMPARK`), dynamic pricing tiers (standard, Saturday, and elderly/PCD), and admin configuration flows.
* **`Misc`:** Shared utilities including license plate format validation, special/PCD plate lookup, and key-to-character mapping.

---

## State Machine Screens

| ID | Screen | Description |
| :--- | :--- | :--- |
| `0` | `SCREEN_RELOGIO` | Idle screen displaying live RTC date/time (alternates with off-hours notice when closed). |
| `1` | `SCREEN_DIGITAR_PLACA` | 7-character license plate entry via T9 keypad (typing `ADMPARK` triggers admin login). |
| `2` | `SCREEN_ESCOLHER_MODALIDADE` | Time-tier selection (`30m`, `1h`, `1h30`/`2h`, `2h`/`Unlimited` for PCD/elderly) and upgrade pricing. |
| `3` | `SCREEN_PAGAMENTO` | Payment prompt showing remaining balance, listening for coins (`PD2`/`PD3`) or card insertion. |
| `4` | `SCREEN_CARTAO_SENHA` | Masked 5-digit PIN entry for physical card authorization via server. |
| `5` | `SCREEN_DESEJA_COMPROVANTE` | Optional receipt printing confirmation (`1: YES` / `2: NO`). |
| `6` | `SCREEN_ADMIN_SENHA` | Password-protected gateway to the administration panel. |
| `7` | `SCREEN_ADMIN_MENU` | Admin menu (`1: Time`, `2: Fines`, `3: Holidays`, `4: Blocked Days`). |
| `8` | `SCREEN_ADMIN_HORA` | Manual RTC date/time override (`DDMMAAHHMM`). |
| `9` | `SCREEN_ADMIN_MULTAS` | Interactive viewer (`C`/`D` navigation) listing irregular vehicles by street and plate. |
| `10` | `SCREEN_ADMIN_FERIADO` | Add or remove custom holidays (`DDMM`) in non-volatile EEPROM. |
| `11` | `SCREEN_ADMIN_BLOQUEIO` | Add or remove blocked/restricted days (`DDMM`) in non-volatile EEPROM. |

---

## Serial Communication Protocol (19200 bps, 8-O-1)

* **ParkMicros $\rightarrow$ Server (`P`):** `PE` (register parking), `PP` (card payment request), `PI` (print receipt), `PH`/`PV`/`PC` (acknowledgments).
* **Server $\rightarrow$ ParkMicros (`S`):** `SH` (sync RTC date/time), `SV` (sync active vehicles per street), `SC` (card inserted), `SP[S|F|I]` (payment approved / invalid credentials / insufficient funds), `SE`/`SI` (acknowledgments).

---

## Hardware Pinout & Prototype (ATmega328P)

<p align="center">
  <img src="assets/assets_prototype.jpg" alt="ParkMicros benchtop prototype" width="500"/>
  <br>
  <em>Benchtop functional prototype running on an ATmega328P with a 16x2 LCD and 4x4 matrix keypad.</em>
</p>

<p align="center">
  <img src="assets/Matrix_4x4.jpg" alt="ParkMicros Keyboard" width="500"/>
  <br>
  <em>Keyboard prototype running on an ATmega328P with a 4x4 matrix keypad.</em>
</p>

| Peripheral | Pins |
| :--- | :--- |
| **16x2 LCD (4-bit mode)** | `PORT_LCD` bits `0–5` (D4–D7, RS, EN) |
| **4x4 Matrix Keypad** | Rows: `PD4–PD7` (Outputs) \| Columns: `PB0–PB3` (Inputs w/ Pull-up) |
| **Coin Acceptors** | `PD2` (R$ 1.00), `PD3` (R$ 0.50) — Active-Low w/ Pull-up |
| **Violation Alarm (1 Hz)** | `PB5` (Digital Pin 13) |
| **Server Interface (USART)** | `PD0` (RX), `PD1` (TX) |

---

## Authors & Context

Developed as a university project for **Microprocessors I** at **UFRGS** (Federal University of Rio Grande do Sul).
* **Authors:** Eduardo Lenhard Hachler & Luiz Gustavo Travessas de Bem *[(Luiz's Github)](https://github.com/alifepretend)*
