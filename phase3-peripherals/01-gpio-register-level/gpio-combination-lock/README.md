# GPIO Combination Lock

Register level GPIO mini project for the STM32F411CEU6 (WeAct Black Pill), no HAL. Three buttons enter a 4 press code and three LEDs show the lock state. Built to exercise MODER, PUPDR, IDR, BSRR, and the SysTick registers together in one working program, with a polled millisecond timebase replacing the iteration counts used in the control panel.

## Behavior

The lock is always in one of three states.

1. **Locked** — LED1 (PB0) solid. Press 4 buttons to enter a code. The secret is set in `secret[]` as button numbers, with a default of PA0, PA1, PA2, PA1. A wrong code lights LED3 (PB2) solid for 1 second and returns to locked.
2. **Unlocked** — LED2 (PB1) solid for 5 seconds after the correct code, then relocks.
3. **Lockout** — after 3 wrong codes in a row, LED3 blinks slowly for 10 seconds and all button presses are ignored. The attempt counter then resets and the lock returns to locked.

Button presses are software debounced: a button must read low for 20 ms before it counts, and it must be released before it can fire again. All timing comes from a SysTick based millisecond counter, so no blocking delays are used. All three buttons are polled on every loop pass, even in states that ignore them, so debounce timing never goes stale.

## Pin Configuration

| Signal | Pin | Mode | Extra Config |
|---|---|---|---|
| Button 0 | PA0 | Input | Internal pull up, active low |
| Button 1 | PA1 | Input | Internal pull up, active low |
| Button 2 | PA2 | Input | Internal pull up, active low |
| LED1 (locked) | PB0 | Output | Push pull |
| LED2 (unlocked) | PB1 | Output | Push pull |
| LED3 (error) | PB2 | Output | Push pull |

Clocks enabled: `RCC_AHB1ENR` bits for GPIOA and GPIOB.

SysTick: `STK_LOAD = 15999` gives a 1 ms tick on the default 16 MHz HSI clock. The main loop polls `COUNTFLAG` (bit 16 of `STK_CTRL`) and increments `tick_count` each time it is set. No interrupt is used.

LED writes go through `GPIOB_BSRR`, which sets and resets all three pins in a single atomic store.

All components are external on breadboard, nothing onboard used. Each LED has its own 220 Ω current limiting resistor, and each button connects its pin to GND with no external resistor.

## Schematic

![GPIO Combination Lock schematic](schematic.png)

Wiring diagram created in Cirkit Designer. See `schematic.png` in this folder for the full breadboard layout, including button wiring and LED orientation.

## Build

```
make clean
make
make flash
```

## Notes

- **All three LEDs are push pull here.** The open drain LED and its external pull up resistor from the control panel are not used in this project, so remove that resistor from the breadboard if it is still in place.
- **Wire buttons on diagonal legs.** On many tactile switches the two legs on the same side are always connected, which would hold the pin low permanently. To check on hardware, halt in GDB with nothing pressed and read `entered_count`. It should be 0.
- **No idle timeout.** A half entered code stays in the buffer until it is completed, so the next person's presses continue where the last ones stopped.
- **Lockout is not real security.** The attempt counter lives in RAM, so a power cycle clears it, and the secret is stored in plain flash. This project demonstrates the logic, not a secure lock.
- **Polling only.** If the main loop ever blocked for more than 1 ms, SysTick ticks would be missed. Interrupt based timing comes later in the roadmap.
- **`code_matches()` is pure logic.** It touches no hardware, so it can be moved into its own file and unit tested on the PC.
- **Makefile target name.** Change `TARGET` in the Makefile to `combination-lock` so the output filenames match this project.