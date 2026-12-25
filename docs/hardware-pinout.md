# Hardware Pinout & Register Reference

Target MCU: **Microchip PIC16F877A** (`20 MHz` HS Crystal)  
Target Development Board: **PICGenios** (supported natively in **PICSimLab**)

---

## 1. Complete Pinout Table

| PIC16F877A Pin | Register / Bit | Direction | Connected Peripheral | Notes |
| :---: | :---: | :---: | :--- | :--- |
| **Pin 16** | `RC1` / `TRISC1` | Output (`0`) | Buzzer (`BUZZER`) | Active-HIGH alert (`TIME UP`, invalid temp, door open) |
| **Pin 17** | `RC2` / `TRISC2` | Output (`0`) | Cooling Fan (`FAN`) | Active-HIGH cooler/magnetron drive during cooking |
| **Pin 19** | `RD0` / `TRISD0` | Output (`0`) | Keypad `ROW4` (`*`, `0`, `#`) | Active-LOW scan; restored HIGH at idle |
| **Pin 20** | `RD1` / `TRISD1` | Output (`0`) | Keypad `ROW3` (`7`, `8`, `9`) | Active-LOW scan; restored HIGH at idle |
| **Pin 21** | `RD2` / `TRISD2` | Output (`0`) | Keypad `ROW2` (`4`, `5`, `6`) | Active-LOW scan; restored HIGH at idle |
| **Pin 22** | `RD3` / `TRISD3` | Output (`0`) | Keypad `ROW1` (`1`, `2`, `3`) | Active-LOW scan; restored HIGH at idle |
| **Pin 27** | `RD4` / `TRISD4` | Output (`0`) | CLCD `D4` | 4-bit data nibble bit 0 (masked write preserves `RD0`–`RD3`) |
| **Pin 28** | `RD5` / `TRISD5` | Output (`0`) | CLCD `D5` | 4-bit data nibble bit 1 |
| **Pin 29** | `RD6` / `TRISD6` | Output (`0`) | CLCD `D6` | 4-bit data nibble bit 2 |
| **Pin 30** | `RD7` / `TRISD7` | Output (`0`) | CLCD `D7` | 4-bit data nibble bit 3 |
| **Pin 33** | `RB0` / `TRISB0` | Input (`1`) | Keypad `COL1` (`1`, `4`, `7`, `*`) | Active-LOW with internal PORTB pull-up (`nRBPU = 0`) |
| **Pin 34** | `RB1` / `TRISB1` | Input (`1`) | Keypad `COL2` (`2`, `5`, `8`, `0`) | Active-LOW with internal PORTB pull-up (`nRBPU = 0`) |
| **Pin 35** | `RB2` / `TRISB2` | Input (`1`) | Keypad `COL3` (`3`, `6`, `9`, `#`) | Active-LOW with internal PORTB pull-up (`nRBPU = 0`) |
| **Pin 36** | `RB3` / `TRISB3` | Input (`1`) | Door Sensor (`DOOR`) | Active-LOW (`LOW` = Open, `HIGH` = Closed); requires `LVP = OFF` |
| **Pin 9** | `RE1` / `TRISE1` | Output (`0`) | CLCD `EN` (Enable) | Requires `ADCON1 = 0x06` for digital mode |
| **Pin 10** | `RE2` / `TRISE2` | Output (`0`) | CLCD `RS` (Register Select) | `0` = Instruction, `1` = Data; requires `ADCON1 = 0x06` |

> **CLCD `RW` Pin:** Tied to `GND` (write-only mode) on the PICGenios board.

---

## 2. PIC16F877A Configuration Bits (`#pragma config`)

Configured in `src/app/main.c`:

| Configuration Bit | Setting | Purpose |
| :--- | :---: | :--- |
| `FOSC` | `HS` | High-Speed crystal oscillator (`20 MHz` quartz resonator) |
| `WDTE` | `OFF` | Watchdog Timer disabled |
| `PWRTE` | `ON` | 72 ms Power-Up Timer ensures stable `VDD` before execution |
| `BOREN` | `ON` | Brown-Out Reset protects against low-voltage glitches |
| `LVP` | `OFF` | **Critical:** Frees `RB3/PGM` for the door safety sensor |
| `CPD` / `WRT` / `CP` | `OFF` | Memory protection disabled for development & debugging |

---

## 3. Critical Silicon Register Notes

### `ADCON1 = 0x06` & `CMCON = 0x07` (PORTE Digital Mode)
On PIC16F877A power-on reset, `ADCON1 = 0x00`, which configures `PORTA` and `PORTE` (`RE0`–`RE2` / `AN5`–`AN7`) as **analog inputs**. Because PIC16F877A lacks `LATx` output latches, toggling `CLCD_EN = HI` (`BSF PORTE, 1`) performs a Read-Modify-Write on `PORTE`; analog pins always read back as `0`, silently clearing `CLCD_RS` (`RE2`) and breaking every LCD character write on real silicon. Configuring `ADCON1 = 0x06` and `CMCON = 0x07` sets all `PORTA`/`PORTE` pins to digital I/O before `init_clcd()`.

### Shared `PORTD` Masking (CLCD + Matrix Keypad)
`PORTD` is shared between two peripherals:
- Upper nibble `RD4`–`RD7`: 4-bit HD44780 CLCD data bus
- Lower nibble `RD0`–`RD3`: 4×3 Matrix Keypad row scan outputs

`src/drivers/clcd.c` performs read-masked writes:
```c
CLCD_DATA_PORT = (unsigned char)((CLCD_DATA_PORT & 0x0FU) | (upper_nibble & 0xF0U));
```
and `init_clcd()` masks `CLCD_DATA_PORT_DDR &= 0x0FU;` so keypad row pin states and directions are never clobbered.

---

## 4. 16×4 HD44780 CLCD DDRAM Map

The PICGenios 16×4 LCD maps rows to the following HD44780 DDRAM base addresses:

| Display Row | DDRAM Range | Macro (`include/clcd.h`) |
| :---: | :---: | :--- |
| **Line 1** | `0x00` – `0x0F` | `LINE1(x)` → `0x80 + x` |
| **Line 2** | `0x40` – `0x4F` | `LINE2(x)` → `0xC0 + x` |
| **Line 3** | `0x10` – `0x1F` | `LINE3(x)` → `0x90 + x` |
| **Line 4** | `0x50` – `0x5F` | `LINE4(x)` → `0xD0 + x` |
