#include <avr/io.h>
#include <util/delay.h>

int main(void) {
    DDRB |= (1 << DDB5);          // pin 13 (PB5) as an output
    for (;;) {
        PORTB ^= (1 << PORTB5);   // flip only bit 5
        _delay_ms(500);
    }
}
