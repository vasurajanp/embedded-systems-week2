/*
WEEK 2: FIRMWARE DEVELOPMENT AND IMPLEMENTATION
Project: Timer Interrupt LED Controller (ATmega328P, 16 MHz)

README
Purpose: Toggle the Arduino Uno onboard LED (PB5) every 500 ms using a
1 ms Timer1 compare interrupt. The main loop is non-blocking; the ISR sets
a flag and the main loop toggles the LED.

Hardware: ATmega328P at 16 MHz; onboard LED on PB5. Verify pin mapping for
your board before connecting an external LED.

AVR-GCC BUILD:
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -Wall -Wextra \
  week2_led_controller.c -o week2_led_controller.elf
avr-objcopy -O ihex -R .eeprom week2_led_controller.elf \
  week2_led_controller.hex

HOST LOGIC SIMULATION:
gcc -DHOST_SIM -std=c11 -Wall -Wextra week2_led_controller.c -o led_test
./led_test
Expected transitions: 500, 1000, 1500 and 2000 ms. Host mode checks timing
logic only; it does not emulate AVR registers or physical hardware.

TEST PLAN:
1. Compile with warnings enabled; expect no compiler errors.
2. Run HOST_SIM; expect LED state to alternate every 500 ms.
3. On compatible hardware, flash the AVR build; expect half-second ON/OFF.
4. Observe for 60 seconds and record actual results.
No physical hardware test is claimed in this report. Replace expected results
with real logs/screenshots if you perform a simulator or board test.

Architecture:
- timer1_init(): Timer1 CTC mode, 1 ms compare interrupt.
- TIMER1_COMPA_vect: counts milliseconds and raises a flag every 500 ms.
- led_init()/led_toggle(): configure and toggle PB5.
- main(): handles the flag outside the ISR.

At 16 MHz with prescaler 64, timer frequency is 250 kHz. 250 timer counts
produce 1 ms, so OCR1A is set to 249.
*/

#ifdef HOST_SIM
#include <stdio.h>
#include <stdint.h>

static uint16_t elapsed_ms = 0;
static uint8_t led_state = 0;
static uint8_t toggle_requested = 0;

/* Simulate the hardware compare interrupt once per millisecond. */
static void simulated_timer_isr(void)
{
    elapsed_ms++;
    if (elapsed_ms >= 500U) {
        elapsed_ms = 0;
        toggle_requested = 1;
    }
}

int main(void)
{
    uint32_t now;
    puts("HOST SIMULATION: LED controller");
    for (now = 1; now <= 2000; now++) {
        simulated_timer_isr();
        if (toggle_requested) {
            toggle_requested = 0;
            led_state ^= 1U;
            printf("%lu ms: LED %s\n", (unsigned long)now,
                   led_state ? "ON" : "OFF");
        }
    }
    puts("Simulation complete.");
    return 0;
}

#else
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#define LED_PIN PB5
static volatile uint16_t elapsed_ms = 0;
static volatile uint8_t toggle_requested = 0;

static void led_init(void)
{
    DDRB |= (1U << LED_PIN);
    PORTB &= ~(1U << LED_PIN);
}

static void led_toggle(void)
{
    PORTB ^= (1U << LED_PIN);
}

static void timer1_init(void)
{
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    OCR1A = (uint16_t)((F_CPU / 64UL / 1000UL) - 1UL);
    TCCR1B |= (1U << WGM12);                 /* CTC mode */
    TCCR1B |= (1U << CS11) | (1U << CS10);  /* Prescaler 64 */
    TIMSK1 |= (1U << OCIE1A);               /* Enable compare interrupt */
}

/* Timer1 interrupt runs every 1 ms; keep ISR short. */
ISR(TIMER1_COMPA_vect)
{
    elapsed_ms++;
    if (elapsed_ms >= 500U) {
        elapsed_ms = 0;
        toggle_requested = 1;
    }
}

int main(void)
{
    led_init();
    timer1_init();
    sei();

    while (1) {
        if (toggle_requested) {
            toggle_requested = 0;
            led_toggle();
        }
    }
}
#endif
