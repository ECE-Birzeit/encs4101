#include <stdint.h>

/* Base addresses, from the register boundary table of the reference manual */
#define RCC_BASE      0x40023800UL
#define GPIOA_BASE    0x40020000UL
#define GPIOB_BASE    0x40020400UL
#define GPIOC_BASE    0x40020800UL
#define GPIOD_BASE    0x40020C00UL

/* The 32-bit register at base + offset, used like a variable */
#define REG(base, offset)   (*(volatile uint32_t *)((base) + (offset)))

#define RCC_AHB1ENR   REG(RCC_BASE,   0x30)   /* clock on/off for each GPIO port */

#define GPIOA_MODER   REG(GPIOA_BASE, 0x00)   /* 2 bits per pin: 00 input, 01 output */
#define GPIOA_IDR     REG(GPIOA_BASE, 0x10)   /* input levels, 1 bit per pin */
#define GPIOA_ODR     REG(GPIOA_BASE, 0x14)   /* output levels, 1 bit per pin */

#define GPIOB_MODER   REG(GPIOB_BASE, 0x00)
#define GPIOB_PUPDR   REG(GPIOB_BASE, 0x0C)   /* 2 bits per pin: 00 none, 01 pull-up, 10 pull-down */
#define GPIOB_ODR     REG(GPIOB_BASE, 0x14)
#define GPIOB_BSRR    REG(GPIOB_BASE, 0x18)   /* write 1 to bit n: pin n HIGH; to bit n+16: pin n LOW */

#define GPIOC_MODER   REG(GPIOC_BASE, 0x00)
#define GPIOC_IDR     REG(GPIOC_BASE, 0x10)

#define GPIOD_MODER   REG(GPIOD_BASE, 0x00)
#define GPIOD_ODR     REG(GPIOD_BASE, 0x14)

/* Busy-wait: count down to zero. volatile stops the compiler from deleting the loop. */
static void delay(volatile uint32_t count)
{
    while (count--) {
    }
}
