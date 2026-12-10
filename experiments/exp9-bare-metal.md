---
title: "Bare Metal Programming"
topics: "Driving RCC and GPIO registers directly, no HAL: the memory map, base address plus offset, volatile register pointers, MODER, IDR, ODR and BSRR, a 7-segment counter"
short: "Bare Metal"
manual: "/ENCS4101-Manual.pdf#nameddest=section.9"
---
# Bare Metal Programming

Every lab so far let CubeMX and the HAL talk to the hardware: you ticked a box, called `HAL_GPIO_WritePin`, and a pin changed. In this lab there is no CubeMX and no HAL. You find each register's address in the reference manual, and write its bits yourself from C. That is **bare-metal** programming, and it is exactly what the HAL does for you underneath. The circuit is a 7-segment display that counts from 0 to 9.

## Objectives

- Find a peripheral's base address in the memory map, and a register's address from its offset.
- Read and write a register through a `volatile` pointer in C.
- Turn on a GPIO port's clock in `RCC_AHB1ENR`, and set a pin's mode in `GPIOx_MODER`.
- Set, clear and test single bits with `|=`, `&= ~` and `&`, and drive several pins at once with `GPIOx_BSRR`.
- Watch registers and variables change with the debugger's SFRs and Live Expressions views.

::: tip Builds on Experiment 1
This lab redoes the GPIO work of [Experiment 1](./exp1-gpio) one level lower, so read its [GPIO background](./exp1-gpio#the-structure-of-a-gpio-pin) again. You need binary and hex: `0x7F` is `0b1111111`. Keep the reference manual open: [RM0090](https://www.st.com/resource/en/reference_manual/rm0090-stm32f405415-stm32f407417-stm32f427437-and-stm32f429439-advanced-armbased-32bit-mcus-stmicroelectronics.pdf) for the F407, [RM0383](https://www.st.com/resource/en/reference_manual/rm0383-stm32f411xce-advanced-armbased-32bit-mcus-stmicroelectronics.pdf) for the F411. Both boards have the same addresses for everything in this lab.
:::

## Pre-Lab

1. Write one line of C that defines the base address of **GPIOE**.
2. Define `GPIOE_MODER` and `GPIOE_PUPDR` as registers you can read and write, the way [Step 3](#step-3-define-the-registers) defines the GPIOB registers.
3. Write the C code that configures, at register level: **PE4** as output, **PE5** as input with its internal **pull-down** on, and **PE6** as analog. Do not forget the port's clock.
4. Write one line that reads the state of PE5 into a variable, as 0 or 1.
5. Write one line that drives PE4 **high**, without changing any other pin of port E.
6. Why must every register pointer be `volatile`?

## Background

### The memory map

The Cortex-M4 sees everything through one 4 GB address space. Flash, RAM and every peripheral register sit at fixed addresses, so the CPU reads a GPIO pin the same way it reads a variable: with a load from an address. The reference manual lists where each peripheral starts in its **register boundary addresses** table:

![STM32F4 register boundary addresses: RCC at 0x4002 3800 and GPIOB at 0x4002 0400, among the AHB1 peripherals](/images/exp9/register-boundaries.jpg)

The **base address** of a peripheral is the lower number of its range. Each peripheral then has a block of 32-bit registers, at a fixed **offset** from its base:

$$
\text{Register address} = \text{Base address of the peripheral} + \text{Register offset}
$$

| Peripheral | Base address | Bus |
| --- | --- | --- |
| GPIOA | `0x40020000` | AHB1 |
| GPIOB | `0x40020400` | AHB1 |
| GPIOC | `0x40020800` | AHB1 |
| GPIOD | `0x40020C00` | AHB1 |
| RCC | `0x40023800` | AHB1 |

The ports are `0x400` apart, so GPIOE is at `0x40021000`.

### Registers from C

C has no "register" type, but a pointer can hold any address. Cast the address to a pointer to a 32-bit value, and dereference it:

```c
#define GPIOB_ODR   (*(volatile uint32_t *)(0x40020400UL + 0x14))

GPIOB_ODR = 0x7F;           /* store 0x7F at address 0x40020414: PB0-PB6 high */
uint32_t x = GPIOB_ODR;     /* load from the same address */
```

- **`uint32_t *`** says the address holds a 32-bit value.
- **`*( ... )`** reads or writes that value, so `GPIOB_ODR` works like a variable.
- **`volatile`** tells the compiler that the value can change by itself (an input pin) and that every write matters (an output pin). Without it, the optimiser may keep the value in a CPU register, merge two writes into one, or delete a loop that reads an input.

### The clock comes first

To save power, every GPIO port starts with its **clock off**. While its clock is off, a port ignores every write, and reading its registers gives 0. So the first step for any port is to set its bit in **`RCC_AHB1ENR`**, at offset `0x30` from the RCC base:

![RCC_AHB1ENR: bit 0 GPIOAEN, bit 1 GPIOBEN, bit 2 GPIOCEN, bit 3 GPIODEN, bit 4 GPIOEEN](/images/exp9/rcc-ahb1enr.png)

Bit 0 is port A, bit 1 port B, bit 2 port C, and so on. CubeMX did this for you with `__HAL_RCC_GPIOB_CLK_ENABLE()`, hidden in `MX_GPIO_Init`.

### The pin mode: GPIOx_MODER

`MODER` has **two bits per pin**: bits 1:0 for pin 0, bits 3:2 for pin 1, and in general bits $2n+1 : 2n$ for pin $n$.

![GPIOx_MODER: two bits per pin. 00 input, 01 general-purpose output, 10 alternate function, 11 analog](/images/exp9/gpio-moder.png)

To make pin $n$ an output, its two bits must become `01`. Clear both first, then set the low one, so that whatever was there before cannot leave a stray `1`:

```c
GPIOB_MODER &= ~(3 << (n * 2));    /* both mode bits of pin n = 00 */
GPIOB_MODER |=  (1 << (n * 2));    /* low bit = 1: mode 01, output */
```

This matters: `MODER` does not always start at 0. On port A and port B some pins start in alternate-function mode (`10`), for the debugger.

### The registers you need

| Register | Offset | What it does |
| --- | --- | --- |
| `RCC_AHB1ENR` | `0x30` from RCC | Bit $n$ = 1 turns on the clock of port $n$ (A = 0, B = 1, C = 2, D = 3) |
| `GPIOx_MODER` | `0x00` | 2 bits per pin: `00` input, `01` output, `10` alternate function, `11` analog |
| `GPIOx_PUPDR` | `0x0C` | 2 bits per pin: `00` none, `01` pull-up, `10` pull-down |
| `GPIOx_IDR` | `0x10` | Read only. Bit $n$ = the level on pin $n$ |
| `GPIOx_ODR` | `0x14` | Bit $n$ = the level driven on pin $n$ |
| `GPIOx_BSRR` | `0x18` | Write only. A 1 in bit $n$ drives pin $n$ **high**, a 1 in bit $n+16$ drives it **low**. Zeros change nothing. |

### Bit operations

| C | Effect on bit $n$ | Other bits |
| --- | --- | --- |
| `R \|= (1 << n);` | Set to 1 | Unchanged |
| `R &= ~(1 << n);` | Clear to 0 | Unchanged |
| `R ^= (1 << n);` | Toggle | Unchanged |
| `if (R & (1 << n))` | True if bit $n$ is 1 | Ignored |

Bit 31 is the one exception: `1 << 31` overflows a signed `int`, so write `1U << 31` there.

`ODR |= ...` is a **read-modify-write**: the CPU reads `ODR`, changes a bit, and writes it all back. If an interrupt changes another pin of the same port between the read and the write, its change is lost. A write to `BSRR` is a single store that only touches the pins with a 1, so it is safe, and one write can set some pins and clear others at the same time. `HAL_GPIO_WritePin` uses `BSRR` for this reason.

### 7-segment displays

A 7-segment display is seven LEDs, the segments **a**–**g**, plus a decimal point **DP**. On a **common-cathode** display all the cathodes join on the common pin, which goes to GND, and a segment lights when its own pin is driven **high**. On a **common-anode** display the common pin goes to 3.3 V, and a segment lights when its pin is driven **low**.

With segment a on bit 0 through g on bit 6, each digit is one byte:

| Digit | Segments lit | Byte (common cathode) | Digit | Segments lit | Byte (common cathode) |
| :-: | --- | :-: | :-: | --- | :-: |
| 0 | a b c d e f | `0x3F` | 5 | a c d f g | `0x6D` |
| 1 | b c | `0x06` | 6 | a c d e f g | `0x7D` |
| 2 | a b d e g | `0x5B` | 7 | a b c | `0x07` |
| 3 | a b c d g | `0x4F` | 8 | a b c d e f g | `0x7F` |
| 4 | b c f g | `0x66` | 9 | a b c d f g | `0x6F` |

For a common-anode display, use the inverted byte: `~0x3F & 0x7F` for 0, and so on.

## Materials and Equipment

- STM32F4 evaluation board and USB cable
- 7-segment display, common cathode or common anode
- 7 × 220 Ω resistors
- Breadboard and jumper wires

## Registers used

```c
RCC_AHB1ENR |= (1 << port);          /* Clock on for a GPIO port (A = 0, B = 1, ...) */
GPIOx_MODER &= ~(3 << (pin * 2));    /* Pin mode = 00 (input) ...                    */
GPIOx_MODER |=  (1 << (pin * 2));    /* ... then 01 (output)                         */
GPIOx_ODR   ^=  (1 << pin);          /* Toggle an output pin                         */
GPIOx_BSRR   =  set | (reset << 16);  /* Drive several pins high and low in one write */
level = (GPIOx_IDR >> pin) & 1;      /* Read an input pin as 0 or 1                  */
```

## Activity

Write a program with no HAL that blinks the on-board LED, then counts from 0 to 9 on a 7-segment display, about once a second, using nothing but register writes.

## Step 1: Wire the hardware

Connect segments a–g to **PB0–PB6**, each through a 220 Ω resistor. The same pins work on both boards:

| Segment | a | b | c | d | e | f | g | Common |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Pin | PB0 | PB1 | PB2 | PB3 | PB4 | PB5 | PB6 | GND (common cathode) or 3.3 V (common anode) |

![Wiring of the 7-segment display to PB0–PB6 through resistors, on the Nucleo-F411RE (top) and the F407 Discovery (bottom)](/images/exp9/schematic.jpg)

Check your display's datasheet for which pin is which segment, and whether it is common cathode or common anode. Leave DP unconnected. See the [pinout page](/setup/pinout) to find PB0–PB6 on your board.

::: tip PB2 and PB3 are fine to use
On the Discovery, PB2 is also the BOOT1 pin, with a resistor to GND that only matters at reset. On both boards PB3 can carry the debugger's SWO trace, which this lab does not use.
:::

## Step 2: Create an empty project

1. **File → New → STM32 Project**, and select your MCU as in [Setup Guide → Create a lab project](/setup/#_3-create-a-lab-project).
2. Name the project `Exp9_BareMetal`, and set **Targeted Project Type** to **Empty**. This is the one experiment that does not use STM32Cube.
3. Click **Finish**.

The project has no `.ioc` file and no `Drivers` folder. Look at what it does have:

| File | What it is |
| --- | --- |
| `Src/main.c` | Your program, with an empty `main` |
| `Startup/startup_stm32f4...s` | Runs at reset: copies initial values into RAM, then calls `main` |
| `Src/syscalls.c`, `Src/sysmem.c` | Small helpers for the C library |
| `STM32F4...FLASH.ld` | The linker script: where flash and RAM are |

Nothing configures the clock, so the chip runs on its internal 16 MHz HSI oscillator, the reset default. That is fine for this lab.

## Step 3: Define the registers

Open `Src/main.c` and replace everything in it with the register definitions:

<<< @/snippets/exp9/registers.c{c}

- **`REG(base, offset)`** builds the `volatile` pointer of the [background](#registers-from-c) once, so each register is one readable line.
- The values come from the [register boundary table](#the-memory-map) and the [register list](#the-registers-you-need).
- **`delay`** waits by counting down. Its parameter is `volatile`, so the compiler must really do every step. It is not an exact time: about a second for `delay(1000000)` at 16 MHz, depending on the optimisation level.

## Step 4: Blink the on-board LED

Before you touch the display, prove that your registers work with the board's own LED. Add the `main` for your board below the definitions:

::: code-group

<<< @/snippets/exp9/blink_f407.c [F407 Discovery: PD12]

<<< @/snippets/exp9/blink_f411.c [F411 Nucleo: PA5]

:::

Build and run. The green LED blinks. Every line is one of the three steps: clock on, pin mode, then drive the pin.

## Step 5: Drive the display

Replace your `main` with the display functions. They go below the definitions in Step 3:

<<< @/snippets/exp9/sevenseg.c{c}

- **`SevenSeg_init`** turns on port B's clock and makes PB0–PB6 outputs, clearing each pair of mode bits before setting the low one.
- **`SevenSeg_writeDigit`** splits the seven segments into the ones to light and the ones to turn off, and writes both halves of `BSRR` in **one** store: `on` in bits 0–6 sets those pins, `off << 16` in bits 16–22 resets the others.

::: tip Common-anode display
Swap the two halves, so the lit segments are driven low: `GPIOB_BSRR = off | (on << 16);`
:::

## Step 6: Count from 0 to 9

Add `main` at the end of the file:

<<< @/snippets/exp9/counter_main.c{c}

Build and run. The display counts 0, 1, 2 … 9, 0, about once a second. `count` is a **global** `volatile` variable, so the debugger can show it while the program runs.

## After the lab activity

### Explore in debug mode

1. Start a debug session. Add `count` to **Live Expressions** and press **Resume**: it follows the display.
2. Open the **SFRs** view, expand **GPIOB** and select **ODR**. Pause the program a few times and compare bits 0–6 with the digit on the display and the table in the [background](#_7-segment-displays).
3. Restart the program and pause it on the first line of `main`, before `SevenSeg_init`. In **SFRs**, look at **RCC → AHB1ENR** and **GPIOB → MODER**. Step over `SevenSeg_init` with **Step Over** and look again: which bits changed?
4. Put a breakpoint inside `SevenSeg_writeDigit`. Each time it stops, check the values of `on` and `off` in the **Variables** view.
5. With the program paused, find the **ODR** row of GPIOB in **SFRs**, type a new value such as `0x49` and press <kbd>Enter</kbd>. What does the display show? The debugger writes the register just as your code does.

### Forget the clock

Comment out the `RCC_AHB1ENR` line in `SevenSeg_init`, build and debug. Does the display change? What does **GPIOB → MODER** show in **SFRs** after `SevenSeg_init`? Put the line back.

### Questions

1. What is the address of `GPIOB_BSRR`? Of `GPIOD_ODR`? Show how you got each from the base address and the offset.
2. Why must the GPIO clock be turned on before `MODER` is written? What happened when you forgot it?
3. Why does `SevenSeg_init` clear both mode bits before setting one? Which pins of port B do not start at `00`?
4. `SevenSeg_writeDigit` writes `BSRR` once. Write the same thing with `ODR` instead, without changing PB7–PB15. Why is the `BSRR` version safer if an interrupt also drives a pin of port B?
5. What could the compiler do to `delay` if its parameter were not `volatile`? Try it at **-O2** and see.
6. Which HAL calls of [Experiment 1](./exp1-gpio) did the same job as the register writes in this lab?

## Common problems

| Symptom | Cause and fix |
| --- | --- |
| Nothing lights at all | The port's clock is not on: check the bit number in `RCC_AHB1ENR`. Or the display is common anode wired as common cathode. |
| All segments lit, the digits look inverted | Common-anode display: use `GPIOB_BSRR = off \| (on << 16);`. |
| Wrong segments light | The display's pins are not where you think. Find each segment with a resistor from 3.3 V, then rewire to a–g on PB0–PB6. |
| One segment never lights | Its resistor or wire is loose, or its pin is still not in output mode. Check **GPIOB → MODER** in **SFRs**. |
| The display counts too fast or too slow | The busy-wait depends on the optimisation level. Change the number in `delay(...)`. |
| The counter freezes on one digit at -O2 | `delay` lost its `volatile`, or a register macro lost its `volatile`. |
| `undefined reference to HAL_...` | This project has no HAL. Use registers only. |
| `REG` or `uint32_t` undeclared | The definitions of Step 3 are missing, or below the code that uses them. |
| The debugger cannot connect any more | PA13 or PA14 was changed in `GPIOA_MODER`. Leave them alone, and recover with "connect under reset". |

## Task

Make the counter **manual**: each press of the on-board user button adds 1 to the displayed digit, from 9 back to 0. Holding the button down counts only once. Use registers only.

::: tip For the task
- The button is on **PA0** on the Discovery, active **high**, and on **PC13** on the Nucleo, active **low**. Both boards already have a resistor on it, so leave `PUPDR` at `00`.
- Turn on the button port's clock in `RCC_AHB1ENR`, and clear its two mode bits in `MODER` to make it an input.
- Read it with `(GPIOA_IDR >> 0) & 1` or `(GPIOC_IDR >> 13) & 1`.
- Count a press when the button goes from released to pressed: keep the previous reading in a variable and compare. After a press, call `delay(100000)` so the bouncing is over before you read again.
:::

## Things to try

- Wire an external button between **PB8** and GND, and turn on its internal **pull-up** in `GPIOB_PUPDR`. Use it to count down.
- Replace `delay` with an exact 1 s from the **SysTick** timer: its registers are at `0xE000E010` (control), `0xE000E014` (reload) and `0xE000E018` (current value), in the Cortex-M4 Generic User Guide.
- Show the digit on the Discovery's four LEDs in binary as well, by writing `GPIOD_ODR` bits 12–15.
- Add a second display and **multiplex** them: light one display at a time, switching every few milliseconds, to count 00–99.
- Open `stm32f4xx.h` in a Cube project and find `GPIO_TypeDef`. How does `GPIOB->BSRR` work, compared with your `GPIOB_BSRR`?
