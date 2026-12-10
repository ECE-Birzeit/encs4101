int main(void)
{
    RCC_AHB1ENR |= (1 << 3);              /* bit 3 = GPIODEN: clock on for port D */

    GPIOD_MODER &= ~(3 << (12 * 2));      /* PD12 mode bits 25:24 = 00 */
    GPIOD_MODER |=  (1 << (12 * 2));      /* PD12 mode bits 25:24 = 01: output */

    for (;;) {
        GPIOD_ODR ^= (1 << 12);           /* toggle PD12, the green LED */
        delay(500000);
    }
}
