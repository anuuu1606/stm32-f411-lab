#define RCC_AHB1ENR (*(volatile unsigned int *)0x40023830)
#define GPIOA_MODER (*(volatile unsigned int *)0x40020000)
#define GPIOB_MODER (*(volatile unsigned int *)0x40020400)
#define GPIOA_PUPDR (*(volatile unsigned int *)0x4002000C)
#define GPIOA_IDR (*(volatile unsigned int *)0x40020010)
#define GPIOB_ODR (*(volatile unsigned int *)0x40020414)
#define STK_CTRL (*(volatile unsigned int *)0xE000E010)
#define STK_LOAD (*(volatile unsigned int *)0xE000E014)
#define STK_VAL (*(volatile unsigned int *)0xE000E018)

#include <stdint.h>
#include <stdbool.h>

volatile uint32_t tick_count = 0;

void systick_poll(void) {
    // check if COUNTFLAG is set (timer hit 0)
    // will give 0 only if COUNTFLAG is not set, otherwise it will give non-zero value
    if (STK_CTRL & (1 << 16)) {
        tick_count++;
    }
}

// function to check whether button has been properly pressed and not just electrical noise
bool ButtonPressed (int num) {
    static int press_start[3] = {0, 0, 0}; // one slot per button & initializer only runs once
    static bool already_fired[3] = {false, false, false};

    int pin_val = (GPIOA_IDR >> num) & 1;

    if (pin_val == 0 ) { // pressed
        if (press_start[num] == 0) {          // first time seeing it pressed
        press_start[num] = tick_count;    // mark when it started
        }
        if (tick_count - press_start[num] >= 20 && !already_fired[num]) { 
            // requires 20ms minimum debounce for button to be considered pressed
            press_count[num] = 0;
            already_fired[num] = true;
            return true;
        } else {
            return false;
        }
    } else {
        press_count[num] = 0;
        already_fired[num] = false;  // released -> allow next press to fire
    }
    return false;
}

int main() {
    // enable clocks for GPIOA and GPIOB in RCC_AHB1ENR
    RCC_AHB1ENR |= ((1 << 0) | (1 << 1));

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
    
}