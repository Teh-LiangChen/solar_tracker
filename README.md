# WIC3003 Capstone Project — Option 3: Smart Solar Energy Tracking & Low-Power Storage Manager

**Target Board:** ST NUCLEO-L552ZE-Q (Arm Cortex-M33, Non-TrustZone, `110 MHz` SYSCLK)  
**Toolchain:** STM32CubeMX + Keil MDK-ARM v5 (`ARMCLANG` V6, HAL + CMSIS)  
**Project Name:** `solar_tracker`

---

## 1. Team Ownership & Git Branch Structure

| Role | Member | Git Branch | Owned Files (`Core/Src/`) | Core Responsibilities |
| :--- | :--- | :--- | :--- | :--- |
| **Person 1** | [@trinuro](https://github.com/trinuro) | `feature/fsm-telemetry` | `fsm.c`, `telemetry.c` *(plus `callbacks.c`, `scheduler.h`)* | 7-state deterministic FSM (`STATE_INIT`, `STATE_SUN_TRACKING`, `STATE_NIGHT_SLEEP`, `STATE_BATTERY_LOW`, `STATE_OVERVOLTAGE`, `STATE_STORM_STOW`, `STATE_FAULT`), `__WFI()` night sleep, non-blocking `USART3` telemetry & CLI (`RESET`, `STATUS`) |
| **Person 2** | [@katakbodo](https://github.com/Teh-LiangChen) | `feature/sensing-servo` | `sensing.c`, `servo.c` | `ADC1` DMA snapshot (`adc_dma_buf[4]`), power-of-two FIR moving-average filter, `VREFINT` rail calibration (`3000 mV` ref), `TIM1_CH1` SG90 servo control, `EXTI2` home limit & `15 s` homing timeout |
| **Person 3** | [@Psyduck](https://github.com/PsyDuck0v0) | `feature/power-storage` | `battery.c`, `leds.c`, `sd_log.c` | Potentiometer-to-battery scaling, charge/fault thresholds, `TIM4_CH2` Blue LED PWM, Green/Red LEDs & buzzer, `EXTI13` storm interrupt, `SPI1` MicroSD logger |

---

## 2. Locked Hardware Pin Assignment Table

> **Repo Rules:** Do **not** regenerate `solar_tracker.ioc` or modify `main.c` / `callbacks.c` without coordinating with the repo maintainer. 

| Function | Pin | Peripheral / Mode | Configuration & Notes | Owner |
| :--- | :--- | :--- | :--- | :--- |
| **LDR East** | `PA3` | `ADC1_IN8` (DMA Rank 1) | Single-ended, `640.5` cycles (`ADC1` @ `55 MHz`) | Person 2 |
| **LDR West** | `PA4` | `ADC1_IN9` (DMA Rank 2) | Single-ended, `640.5` cycles | Person 2 |
| **Battery Potentiometer** | `PA0` | `ADC1_IN5` (DMA Rank 3) | Single-ended; P2 filters raw mV, P3 scales to Li-ion mV | P2 / P3 |
| **Internal Reference** | Internal | `ADC1` `VREFINT` (DMA Rank 4) | Factory calibrated at `3000 mV` (`VREFINT_CAL_ADDR`) | Person 2 |
| **SG90 360° Servo** | `PE9` | `TIM1_CH1` (`50 Hz` PWM) | `PSC = 109` (`1 µs`/tick), `ARR = 19999`, `1500 = STOP` | Person 2 |
| **Home-Limit Sensor (Item 18)** | `PE2` | `GPIO_EXTI2` (Pull-Up, Rising) | Triggers `Servo_HomeISR()` when slot is blocked (output goes HIGH) | Person 2 |
| **Storm-Stow Button** | `PC13` | `GPIO_EXTI13` (Pull-Down, Rising) | Onboard Blue User Button (`B1`, active-high) $\rightarrow$ `Storm_ISR()` | Person 3 |
| **Blue Charge LED (LD2)** | `PB7` | `TIM4_CH2` (`1 kHz` PWM) | `PSC = 109`, `ARR = 999`; `CCR2 = 1000` (100%), `500` (50%), `0` (0%) | Person 3 |
| **Green LED (LD1)** | `PC7` | `GPIO_Output` | Tracking / Normal indicator | Person 3 |
| **Red LED (LD3)** | `PA9` | `GPIO_Output` | Overvoltage / Fault / Storm indicator | Person 3 |
| **Alert Buzzer (Item 5)** | `PB3` | `GPIO_Output` | SWO disabled (`Serial Wire` debug); drive via `2N2222` NPN | Person 3 |
| **PuTTY Telemetry & CLI** | `PD8` / `PD9` | `USART3` (`115200` 8-N-1) | ST-LINK Virtual COM Port (must use `_IT` / DMA, non-blocking) | Person 1 |
| **MicroSD Module (Item 26)** | `PA5/6/7` + `PD14` | `SPI1` (8-bit) + `GPIO_Output` CS | Starts at Prescaler `256` ($\approx 430\text{ kHz}$); switch to `16` after SD init | Person 3 |

---

## 3. NVIC Interrupt Priority Table

| Interrupt Source | Preemption Priority | Purpose |
| :--- | :--- | :--- |
| `SysTick` (`Time base`) | `0` (Highest) | Guarantees `HAL_GetTick()` never stalls inside ISRs |
| `EXTI2` & `EXTI13` | `1` | Sub-millisecond Home-Limit detection & Storm-Stow motor cutoff |
| `USART3 global interrupt` | `2` | Non-blocking ring-buffered telemetry TX & CLI RX (`115200` baud) |
| `DMA1_Channel1` (`ADC1`) | `3` (Lowest) | Circular DMA fills `adc_dma_buf[4]` (`TC`/`HT` interrupts masked in `main.c`) |

---

## 4. Breadboard & Hardware Wiring Notes

* **SG90 Continuous Servo (`PE9`):** Power from **`5 V`** (never `3.3 V`) with a common `GND` and a **`100–470 µF` decoupling capacitor** across `5 V` and `GND` to prevent brownouts during motor stall. Adjust the servo's onboard trim pot with a small screwdriver until a `1500 µs` pulse holds completely motionless.
* **LDR Voltage Dividers (`PA3`, `PA4`):** Connect the **5506 LDR to `3.3 V`** and a **`10 kΩ` resistor to `GND`** so darkness reads `< 300 mV` (`NIGHT_THRESHOLD_MV`).
* **Slotted Photointerrupter (`PE2`, Item 18):** Wire a **`220 Ω`** current-limiting resistor on the IR emitter LED and a **`10 kΩ`** pull-up resistor on the phototransistor output.
* **Active Buzzer (`PB3`, Item 5):** Drive through the **`2N2222` NPN transistor (Item 6)** with a **`1 kΩ–4.7 kΩ`** base resistor rather than directly from `PB3`.
* **MicroSD Card Module (`SPI1`, Item 26):** Verify onboard `3.3 V` regulator and `MISO` level-shifting specs before wiring `VCC` (`5 V` vs. `3.3 V`). Send $\ge 74$ dummy clock cycles with `CS` (`PD14`) HIGH at Prescaler `256` before issuing `CMD0`, then switch `SPI1` to Prescaler `16` ($\approx 6.9\text{ MHz}$) for logging.

---

## 5. Mandatory Firmware & Git Rules

1. **Zero Blocking Delays:** `HAL_Delay()` or busy-wait `while` loops are strictly forbidden (carries an automatic 50% integration penalty). Use `Elapsed(&last_tick, PERIOD_MS)` from `scheduler.h` for all periodic tasks.
2. **Non-Blocking UART:** Never call blocking `HAL_UART_Transmit()` for multi-byte telemetry strings; use interrupt-driven `HAL_UART_Transmit_IT()` with a ring buffer.
3. **ISR & Concurrency Safety:**
   * All variables shared between ISRs and the superloop (`shared.h`) are `volatile`.
   * Wrap multi-byte shared reads/writes in `uint32_t key = Critical_Enter(); ... Critical_Exit(key);`.
   * Do not define `HAL_GPIO_EXTI_Rising_Callback()` in module files—it is already routed in `callbacks.c` to `Servo_HomeISR()` and `Storm_ISR()`.
   * `Servo_Stop()` sets `servo_locked = 1` so `Servo_Update()` cannot restart motion until the FSM explicitly unlocks it.
4. **Single Source of Truth:** Put all thresholds, pulse widths, and intervals in `config.h`—no magic numbers in `.c` files.
5. **Continuous Git History:** Every member must commit weekly from their own GitHub account to their feature branch with descriptive commit messages (`feat(servo): add 200ms non-blocking tracking pulse`) and merge via Pull Requests into `main`. Single-author bulk commits incur a 50% audit penalty.