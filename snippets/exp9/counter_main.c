volatile uint8_t count = 0;                /* global and volatile, so Live Expressions can show it */

int main(void)
{
    SevenSeg_init();

    for (;;) {
        SevenSeg_writeDigit(count);
        delay(1000000);
        count++;
        if (count == 10) {
            count = 0;
        }
    }
}
