# stm32-f411-lab

Embedded firmware lab on the STM32F411 (Black Pill): from register-level code to HAL drivers, RTOS and Zephyr.

## Hardware

| Item | Details |
|---|---|
| Board | WeAct Black Pill (STM32F411CEU6, Cortex-M4) |
| Programmer | ST-Link V2 (SWD) |
| Bench | Breadboard, LEDs, buttons, resistors, sensors and modules as needed |

## Toolchain

- `arm-none-eabi-gcc`, GNU Make
- OpenOCD + `gdb-multiarch`
- STM32CubeMX (HAL projects)
- Ubuntu, VS Code

References: RM0383 (reference manual), PM0214 (Cortex-M4 programming manual), STM32F411CE datasheet, Black Pill schematic.

## Approach

GPIO is written at register level, with no HAL, to learn how peripherals work from the reference manual. Later peripherals use HAL/LL, with each README explaining the register-level logic behind the HAL code. Device drivers, ring buffers and parsers are written by hand and unit tested on the host.

## Roadmap and progress

| Phase | Topic | Status |
|---|---|---|
| 0 | Setup and tooling | Done |
| 1 | Embedded C fundamentals | Done |
| 2 | MCU architecture (clocks, startup, linker script) | Done |
| 3 | Peripherals (details below) | In progress |
| 4 | RTOS (FreeRTOS) | Planned |
| 5 | Zephyr | Planned |
| 6 | Advanced topics (CAN, bootloader, USB, low power) | Planned |

### Phase 3: Peripherals

| # | Subunit | Approach | Status |
|---|---|---|---|
| 01 | GPIO | Register-level | Done |
| 02 | HAL bring-up (clocks, HardFault handler, watchdog, assert) | HAL | Planned |
| 03 | Timers (PWM, input capture), SysTick | Bare-metal SysTick done, rest HAL | In progress |
| 04 | Interrupts and NVIC | HAL | Planned |
| 05 | UART (polling, interrupt, DMA) | HAL | Planned |
| 06 | I2C sensor driver | HAL | Planned |
| 07 | SPI | HAL | Planned |
| 08 | ADC and DMA | HAL | Planned |

## Repository layout

```
phase0-fundamentals/
phase1-embedded-c/
phase2-mcu-architecture/
phase3-peripherals/
```

Later phases get their own folders when they have content. Shared code (`common/`), unit tests (`tests/`), images (`docs/images/`) and CI (`.github/workflows/`) will be added as they are used.

## Build and flash

Each project has its own README with wiring and exact steps. General flow:

```
make            # build
make flash      # flash via OpenOCD + ST-Link
```

Debug with OpenOCD and `gdb-multiarch` over SWD.

## Per-project checklist

Every project aims to include: working hardware demo, README with wiring and behavior, a register-level explanation, unit tests for pure logic, a passing CI build, and logic analyzer captures for bus peripherals.
