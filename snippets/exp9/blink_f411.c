int main(void)
{
    RCC_AHB1ENR |= (1 << 0);              /* bit 0 = GPIOAEN: clock on for port A */

    GPIOA_MODER &= ~(3 << (5 * 2));       /* PA5 mode bits 11:10 = 00 */
    GPIOA_MODER |=  (1 << (5 * 2));       /* PA5 mode bits 11:10 = 01: output */

    for (;;) {
        GPIOA_ODR ^= (1 << 5);            /* toggle PA5, the green LED LD2 */
        delay(500000);
    }
}
