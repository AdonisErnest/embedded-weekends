#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>

#define BTN_BIT     PD2   // Arduino pin 2
#define LED_BIT     PB5   // Arduino pin 13
#define DEBOUNCE_MS 20

static volatile uint32_t g_ms = 0;
static volatile uint16_t g_raw_edges = 0;

ISR(TIMER0_COMPA_vect) { g_ms++; }          // runs every 1 ms
ISR(PCINT2_vect)       { g_raw_edges++; }   // runs on every edge of PD2

// 32- and 16-bit reads aren't atomic on an 8-bit CPU: block interrupts while copying
static uint32_t millis(void) {
    uint32_t m;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { m = g_ms; }
    return m;
}
static uint16_t raw_edges(void) {
    uint16_t e;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { e = g_raw_edges; }
    return e;
}

static void timer0_init_1ms(void) {
    TCCR0A = (1 << WGM01);                 // CTC mode
    TCCR0B = (1 << CS01) | (1 << CS00);    // prescaler 64
    OCR0A  = 249;                          // 250 counts = 1 ms
    TIMSK0 = (1 << OCIE0A);                // interrupt on compare match
}

static void uart_init_9600(void) {
    UBRR0  = 103;                          // 16e6 / (16 * 9600) - 1
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);   // 8 data bits, no parity, 1 stop
}
static void uart_putc(char c) {
    while (!(UCSR0A & (1 << UDRE0))) { }   // wait for an empty transmit buffer
    UDR0 = c;
}
static void uart_puts(const char *s) { while (*s) uart_putc(*s++); }
static void uart_putu(uint32_t v) {
    char buf[11];
    int i = 0;
    do { buf[i++] = '0' + (v % 10); v /= 10; } while (v);
    while (i) uart_putc(buf[--i]);
}

typedef enum { RELEASED, MAYBE_PRESSED, PRESSED, MAYBE_RELEASED } btn_state_t;

int main(void) {
    DDRB  |=  (1 << LED_BIT);              // LED output
    DDRD  &= ~(1 << BTN_BIT);              // button input
    PORTD |=  (1 << BTN_BIT);              // internal pull-up on

    PCICR  |= (1 << PCIE2);                // enable pin-change group 2 (port D)
    PCMSK2 |= (1 << PCINT18);              // only PD2 in that group

    timer0_init_1ms();
    uart_init_9600();
    sei();                                 // global interrupts on
    uart_puts("ready\r\n");

    btn_state_t state = RELEASED;
    uint32_t t_change = 0;
    uint16_t presses = 0;

    for (;;) {
        uint8_t down = !(PIND & (1 << BTN_BIT));   // pressed = pin low
        uint32_t now = millis();

        switch (state) {
        case RELEASED:
            if (down) { state = MAYBE_PRESSED; t_change = now; }
            break;
        case MAYBE_PRESSED:
            if (!down) {
                state = RELEASED;                    // it was a bounce
            } else if (now - t_change >= DEBOUNCE_MS) {
                state = PRESSED;                     // stable for 20 ms: real press
                presses++;
                PORTB ^= (1 << LED_BIT);
                uart_puts("presses=");   uart_putu(presses);
                uart_puts(" raw_edges="); uart_putu(raw_edges());
                uart_puts("\r\n");
            }
            break;
        case PRESSED:
            if (!down) { state = MAYBE_RELEASED; t_change = now; }
            break;
        case MAYBE_RELEASED:
            if (down) state = PRESSED;
            else if (now - t_change >= DEBOUNCE_MS) state = RELEASED;
            break;
        }
    }
}
