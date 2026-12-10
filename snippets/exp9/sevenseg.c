/* Segments a-g are bits 0-6, wired to PB0-PB6. 1 = segment lit (common cathode). */
static const uint8_t digits[10] = {
    0x3F,   /* 0: a b c d e f   */
    0x06,   /* 1:   b c         */
    0x5B,   /* 2: a b   d e   g */
    0x4F,   /* 3: a b c d     g */
    0x66,   /* 4:   b c     f g */
    0x6D,   /* 5: a   c d   f g */
    0x7D,   /* 6: a   c d e f g */
    0x07,   /* 7: a b c         */
    0x7F,   /* 8: a b c d e f g */
    0x6F,   /* 9: a b c d   f g */
};

static void SevenSeg_init(void)
{
    RCC_AHB1ENR |= (1 << 1);              /* bit 1 = GPIOBEN: clock on for port B */

    for (int pin = 0; pin <= 6; pin++) {
        GPIOB_MODER &= ~(3 << (pin * 2)); /* mode bits = 00 */
        GPIOB_MODER |=  (1 << (pin * 2)); /* mode bits = 01: output */
    }
}

static void SevenSeg_writeDigit(uint8_t digit)
{
    uint32_t on  = digits[digit];          /* segments to light */
    uint32_t off = ~on & 0x7F;             /* the other segments of a-g */

    GPIOB_BSRR = on | (off << 16);         /* set the "on" pins, reset the "off" pins, in one write */
}
