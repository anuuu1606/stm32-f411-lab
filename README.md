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

The goal is to understand what the hardware does, then build firmware the way it is built in industry.

- **Bare-metal first, where it teaches the most.** GPIO is written at register level with no HAL, straight from the reference manual, to learn memory-mapped I/O, clock gating and how peripherals are configured.
- **HAL/LL after that.** Later peripherals use ST's HAL and LL drivers, as most real projects do. Each README includes a section on the register-level logic behind the HAL code, checked in GDB against the reference manual.

## Phases

### Phase 0: Setup and Tooling
**Purpose:** a working, repeatable development environment.
Git/GitHub workflow, the `arm-none-eabi-gcc` toolchain with Makefiles, OpenOCD + GDB over ST-Link, and learning to read datasheets and the RM0383 reference manual.

### Phase 1: C Fundamentals for Embedded
**Purpose:** the C that firmware actually depends on.
Pointers and pointer arithmetic, function pointers, structs, unions and bitfields, bitwise operations (masks, shifts, set/clear/toggle), `volatile` and `const`, storage classes, and the memory layout (`.text`, `.data`, `.bss`, heap, stack).

### Phase 2: MCU Architecture
**Purpose:** understand what happens between power-on and `main()`.
The Cortex-M4 core (registers, pipeline basics, NVIC), the memory map and bus regions (AHB/APB1/APB2), the reset and clock system (RCC, PLL, `SystemInit`), and a startup file and linker script written from scratch.

### Phase 3: Peripherals (bare-metal to HAL/LL)
**Purpose:** learn to drive the core STM32 peripherals, then write real drivers on top of them.

| # | Subunit | Approach | What it covers |
|---|---|---|---|
| 01 | GPIO | Register-level | Memory-mapped I/O, clock gating, atomic set/reset (BSRR), push-pull vs open-drain, pull-ups, debouncing |
| 02 | HAL bring-up | HAL | CubeMX project structure, clock tree, HAL init patterns and error handling, HardFault handler, watchdog, assert macro, compiler warnings |
| 03 | Timers | SysTick bare-metal, rest HAL | SysTick timebase, PWM output, input capture |
| 04 | Interrupts and NVIC | HAL | EXTI, priorities and nesting, ISR design, HAL callbacks, event-driven state machines |
| 05 | UART | HAL | Polling, interrupt-driven with a custom ring buffer, DMA, a command shell |
| 06 | I2C | HAL | A sensor device driver written from the datasheet, bus abstraction, logic analyzer verification |
| 07 | SPI | HAL | A second bus backend for the same driver, or an SPI device |
| 08 | ADC and DMA | HAL | Single, scan and circular DMA conversions, simple digital filtering |

Debugging skills (GDB, fault decoding, logic analyzer) are practiced inside these subunits rather than as a separate phase.

### What comes next
- **FreeRTOS:** tasks, queues, semaphores and mutexes, using the Phase 3 drivers inside an RTOS.
- **Zephyr:** devicetree, Kconfig and the Zephyr driver model, porting a driver from this repo.

## Build and flash

Each project has its own README with wiring and exact steps. General flow:

```
make            # build
make flash      # flash via OpenOCD + ST-Link
```

Debug with OpenOCD and `gdb-multiarch` over SWD.

## Per-project checklist

Every project aims to include: working hardware demo, README with wiring and behavior and register-level explanation.
