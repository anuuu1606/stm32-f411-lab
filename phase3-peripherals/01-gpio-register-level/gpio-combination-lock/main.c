#define RCC_AHB1ENR (*(volatile unsigned int *)0x40023830)
#define GPIOA_MODER (*(volatile unsigned int *)0x40020000)
#define GPIOB_MODER (*(volatile unsigned int *)0x40020400)
#define GPIOA_PUPDR (*(volatile unsigned int *)0x4002000C)
#define GPIOA_IDR (*(volatile unsigned int *)0x40020010)
#define GPIOB_BSRR (*(volatile unsigned int *)0x40020418)
#define STK_CTRL (*(volatile unsigned int *)0xE000E010)
#define STK_LOAD (*(volatile unsigned int *)0xE000E014)
#define STK_VAL (*(volatile unsigned int *)0xE000E018)

#include <stdint.h>
#include <stdbool.h>

#define CODE_LEN      4
#define MAX_ATTEMPTS  3
#define ERROR_MS      1000     // PB2 solid after a wrong code
#define UNLOCK_MS     5000     // PB1 solid after a right code
#define LOCKOUT_MS    10000    // PB2 slow blink, presses ignored

typedef enum { LOCKED, UNLOCKED, LOCKOUT } state_t;

// secret code as button numbers: 0 = PA0, 1 = PA1, 2 = PA2
static const uint8_t secret[CODE_LEN] = {0, 1, 2, 1};

volatile uint32_t tick_count = 0;
volatile state_t state = LOCKED;    // readable in GDB
volatile uint8_t attempts = 0;      // readable in GDB

static uint8_t entered[CODE_LEN];
static uint8_t entered_count = 0;
static uint32_t state_start = 0;
static uint32_t error_until = 0;

void systick_poll(void) {
    // check if COUNTFLAG is set (timer hit 0)
    // will give 0 only if COUNTFLAG is not set, otherwise it will give non-zero value
    // reading STK_CTRL clears COUNTFLAG automatically
    if (STK_CTRL & (1 << 16)) {
        tick_count++;
    }
}

// set LEDs on PB0-PB2 from a 3-bit mask using BSRR (atomic, no read-modify-write)
// lower 16 bits set pins, upper 16 bits reset pins
void leds_show(uint8_t mask) {
    mask &= 0x7;
    GPIOB_BSRR = mask | ((uint32_t)(~mask & 0x7) << 16);
}

// function to check whether button has been properly pressed and not just electrical noise
// returns true once per press, after it has been held low for 20 ms
bool ButtonPressed(uint8_t num) {
    static uint32_t press_start[3];        // static arrays start zeroed
    static bool pressing[3];
    static bool already_fired[3];

    if (((GPIOA_IDR >> num) & 1) == 0) {   // pressed (active low)
        if (!pressing[num]) {              // first time seeing it pressed
            pressing[num] = true;
            press_start[num] = tick_count; // mark when it started
        }
        // requires 20ms minimum debounce for button to be considered pressed
        if (!already_fired[num] && (tick_count - press_start[num] >= 20)) {
            already_fired[num] = true;
            return true;
        }
    } else {                               // released or bounced
        pressing[num] = false;
        already_fired[num] = false;        // released -> allow next press to fire
    }
    return false;
}

// pure logic, no hardware access, so it can be unit tested on the PC
bool code_matches(const uint8_t *entry, const uint8_t *code, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) {
        if (entry[i] != code[i]) return false;
    }
    return true;
}

int main() {
    // enable clocks for GPIOA and GPIOB in RCC_AHB1ENR
    RCC_AHB1ENR |= ((1 << 0) | (1 << 1));
    // read back once so the clock has time to take effect before touching GPIO
    volatile unsigned int dummy = RCC_AHB1ENR;
    (void)dummy;

    // set input mode for buttons at PA0, PA1, PA2
    GPIOA_MODER &= ~((1 << 0) | (1 << 1)); // PA0
    GPIOA_MODER &= ~((1 << 2) | (1 << 3)); // PA1
    GPIOA_MODER &= ~((1 << 4) | (1 << 5)); // PA2

    // set general purpose output mode for LEDS at PB0, PB1 and PB2
    GPIOB_MODER |= (1 << 0); // PB0
    GPIOB_MODER &= ~(1 << 1);

    GPIOB_MODER |= (1 << 2); // PB1
    GPIOB_MODER &= ~(1 << 3);

    GPIOB_MODER |= (1 << 4); // PB2
    GPIOB_MODER &= ~(1 << 5);

    // pull up configuration for buttons
    GPIOA_PUPDR |= (1 << 0); // PA0
    GPIOA_PUPDR &= ~(1 << 1);

    GPIOA_PUPDR |= (1 << 2); // PA1
    GPIOA_PUPDR &= ~(1 << 3);

    GPIOA_PUPDR |= (1 << 4); // PA2
    GPIOA_PUPDR &= ~(1 << 5);

    // using SysTick for measurement of passing of 1 ms
    // reload_value = (desired_time_seconds × SystemCoreClock) − 1
    // reload_value = (0.001 * 16,000,000) − 1 = 15999
    STK_LOAD = 15999;
    // starting value for SysTick
    STK_VAL = 0;
    // enable SysTick, use core clock (not divided)
    STK_CTRL |= (1 << 0) | (1 << 2);

    while (1) {
        systick_poll();

        // poll all three buttons every pass so debounce state never goes stale
        bool fired[3];
        for (uint8_t i = 0; i < 3; i++) {
            fired[i] = ButtonPressed(i);
        }

        switch (state) {
            case LOCKED:
                // PB0 solid, PB2 solid for a moment after a wrong code
                leds_show((tick_count < error_until) ? 0x4 : 0x1);

                for (uint8_t i = 0; i < 3; i++) {
                    if (!fired[i]) continue;
                    entered[entered_count++] = i;

                    if (entered_count == CODE_LEN) {   // full code entered, check it
                        entered_count = 0;
                        state_start = tick_count;
                        if (code_matches(entered, secret, CODE_LEN)) {
                            attempts = 0;
                            state = UNLOCKED;
                        } else if (++attempts >= MAX_ATTEMPTS) {
                            state = LOCKOUT;
                        } else {
                            error_until = tick_count + ERROR_MS;
                        }
                        break;
                    }
                }
                break;

            case UNLOCKED:
                leds_show(0x2);                        // PB1 solid
                if (tick_count - state_start >= UNLOCK_MS) {
                    state = LOCKED;
                }
                break;

            case LOCKOUT:
                // PB2 slow blink (500 ms), all presses ignored
                leds_show((((tick_count - state_start) / 500) % 2 == 0) ? 0x4 : 0x0);
                if (tick_count - state_start >= LOCKOUT_MS) {
                    attempts = 0;
                    state = LOCKED;
                }
                break;
        }
    }
}