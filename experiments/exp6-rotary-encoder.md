---
title: "Rotary Encoder Interface"
topics: "Incremental encoders, quadrature signals, the timer's encoder mode, computing position and speed"
short: "Rotary Encoder"
manual: "/ENCS4101-Manual.pdf#nameddest=section.6"
---
# Rotary Encoder Interface

In [Experiment 4](./exp4-timers) and [Experiment 5](./exp5-dc-motor-pwm) a timer counted its own clock. In this lab a timer counts **pulses from outside** instead: the two signals of a **rotary encoder**. The timer's **encoder mode** follows the knob in hardware, counting up one way and down the other, and a second timer works out the speed ten times a second. The LCD shows the angle, the direction and the speed in RPM.

## Objectives

- Understand how an incremental (quadrature) encoder reports position and direction.
- Configure a general-purpose timer in encoder mode, so it counts the encoder's edges without the CPU.
- Work out the angle from the count, and the speed from the change in count over a fixed time.
- Handle a 16-bit counter that wraps around in both directions.

::: tip Builds on Experiments 2, 4 and 5
You reuse the LCD wiring and library from [Experiment 2](./exp2-lcd-keypad), the TIM2 update interrupt and `LCD_displayFloat` from [Experiment 4](./exp4-timers), and PWM on TIM4_CH4 from [Experiment 5](./exp5-dc-motor-pwm) for the [Task](#task).
:::

## Pre-Lab

1. Explain the key difference between an **absolute** encoder and an **incremental** (quadrature) encoder. What is the main disadvantage of an incremental encoder?
2. In the [quadrature figure](#incremental-quadrature-encoders), channel A leads channel B on the left. Does the counter count up or down there? What tells the timer the direction?
3. Using the [counting table](#stm32-encoder-mode), what does the timer do when TI1 has a rising edge while TI2 is low? And when TI1 has a rising edge while TI2 is high?
4. An encoder gives 20 pulses per revolution on each channel, and the timer counts on both edges of TI1 and TI2.
   1. How many counts does the timer register for one full revolution?
   2. What is the angular resolution, in degrees per count?
5. The speed is worked out every 100 ms from the change in count. Explain the [speed formula](#angle-and-speed) in your own words. Why does it use the **change** in count, not the count itself?
6. In the [TIM2 callback](#step-5-work-out-the-position-and-speed), `lastCount` is 65533 and TIM3's counter now reads 3. What is `(int16_t)(count - lastCount)`? Which way did the knob turn, and by how many counts?

## Background

**Encoders** are sensors that turn rotation into pulses. They measure the speed, position and direction of motors, and the distance travelled by wheels and belts. Unlike a potentiometer, an encoder can be turned endlessly, which also makes it a good input knob: you find them as volume knobs on audio equipment and as the navigation dial on car dashboards. The program can tell not only how far the user turned the knob, but how fast.

### Incremental (quadrature) encoders

The encoder in this lab is an **incremental** encoder, also called a **quadrature** encoder. An **absolute** encoder outputs a code for every shaft position, so it always knows where it is, even right after power-up. An incremental encoder reports only **changes** in position and the direction of each change. Where it started is up to the program to remember.

It has two outputs, **A** and **B**. Each channel gives a fixed number of equally spaced **pulses per revolution (PPR)**, and the two are a quarter of a pulse apart, "in quadrature". Which one changes first gives the direction: turn one way and A leads B, turn the other way and B leads A.

![Quadrature signals in encoder mode: while A leads B the counter counts up; after the direction reverses, B leads A and the counter counts down. Each edge of A or B changes the count by one.](/images/exp6/quadrature.svg)

The edges of A and B fall between each other, so one pulse on each channel holds **four edges**. A counter can count only the edges of A (×1 or ×2) or every edge of both channels (**×4**), which gives four times the resolution:

$$
\text{Counts per revolution} = 4 \times \text{PPR} \qquad \text{(counting both edges of A and B)}
$$

### STM32 encoder mode

The general-purpose timers you used in [Experiment 4](./exp4-timers#stm32f4-general-purpose-timers) have an **encoder mode**. Channels 1 and 2 become the inputs **TI1** and **TI2**. After an input filter and edge detector (**TI1FP1**, **TI2FP2**), the encoder interface turns every valid edge into one count, and decides from the other input whether that count goes up or down. No clock, prescaler or CPU is involved: the counter **CNT** simply follows the shaft.

![Encoder interface: TxCH1 and TxCH2 go through the input filter and edge detector to the encoder interface, which clocks the CNT counter up or down](/images/exp6/encoder-mode.png)

The direction comes from the level of one input at the moment the other one changes. From the reference manual (RM0090, encoder interface mode):

| Edge on | Level of the other input | Rising edge | Falling edge |
| --- | --- | --- | --- |
| TI1 | TI2 high | Down | Up |
| TI1 | TI2 low | Up | Down |
| TI2 | TI1 high | Up | Down |
| TI2 | TI1 low | Down | Up |

At every edge the hardware also updates the **DIR** bit in `TIMx_CR1`: 0 while counting up, 1 while counting down. `__HAL_TIM_IS_TIM_COUNTING_DOWN()` reads it.

Two more details matter here:

- **The counter wraps.** TIM3 is 16 bits. Counting up past ARR = 65535 it goes to 0; counting down past 0 it goes to 65535. The program never uses CNT as the position directly, only the **difference** between two readings ([Step 5](#step-5-work-out-the-position-and-speed)).
- **Contact bounce mostly cancels out.** A mechanical encoder bounces like the push button in [Experiment 1](./exp1-gpio), but in a quadrature signal only one channel changes at a time. A bounce on A while B is steady makes the counter step up, down, up, down, and it settles on the right value. The **input filter** removes the shortest glitches as well.

::: info Polarity is not the counting edge
In encoder mode, CubeMX's **Polarity: Rising Edge** does not mean "count on rising edges only". It means the input is **not inverted**. Setting one channel to **Falling Edge** inverts it, which swaps the direction, just like swapping the two wires.
:::

### Angle and speed

With the position in counts since start-up, the angle is:

$$
\text{Angle}\ (^\circ) = \frac{\text{position} \times 360}{\text{counts per revolution}}
$$

The speed is the change in angle over the change in time. A second timer, TIM2, interrupts every **Δt = 100 ms**. At each interrupt the program reads how many counts **Δcount** TIM3 moved since the last one:

$$
\text{Speed (RPM)} = \frac{\Delta \text{count}}{\text{counts per revolution}} \times \frac{60}{\Delta t}
$$

With 60 counts per revolution and Δt = 0.1 s, one count in 100 ms is 10 RPM. That is the smallest speed you can see, and the step between two readings.

### The HW-040 encoder module

The **HW-040** is a mechanical rotary encoder on a small board, used as an input knob. It clicks into a fixed number of **detents** per turn and has a push button built in: pressing the knob closes it. The board has pull-up resistors on CLK and DT to its `+` pin.

![HW-040 rotary encoder module with the pins CLK, DT, SW, + and GND](/images/exp6/hw-040.jpg)

| Pin | Function |
| --- | --- |
| `CLK` | Encoder output A |
| `DT` | Encoder output B |
| `SW` | Push button, pulled to GND when the knob is pressed |
| `+` | Supply for the pull-ups (use 3.3 V) |
| `GND` | Ground, the encoder's common pin C |

The manual gives this module **30 pulses per revolution**. HW-040 boards are sold with 20 and with 30 detents, so [Step 7](#step-7-measure-the-counts-per-revolution) has you count your own.

## Materials and Equipment

- STM32F4 evaluation board and USB cable
- Breadboard and jumper wires
- HW-040 rotary encoder module
- 16×2 LCD with PCF8574 I²C adapter
- LED and current-limiting resistor (Nucleo only, for the [Task](#task))

## Relevant HAL APIs

```c
HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);   /* Start counting the encoder on CH1 and CH2   */
HAL_TIM_Encoder_Stop(&htim3, TIM_CHANNEL_ALL);    /* Stop it                                       */
__HAL_TIM_GET_COUNTER(&htim3);                    /* Read CNT                                      */
__HAL_TIM_SET_COUNTER(&htim3, 0);                 /* Write CNT                                     */
__HAL_TIM_IS_TIM_COUNTING_DOWN(&htim3);           /* DIR bit: 1 counting down, 0 counting up       */
HAL_TIM_Base_Start_IT(&htim2);                    /* Start TIM2 with its update interrupt          */
HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);         /* Start PWM on TIM4_CH4 (Task)                  */
```

`__HAL_TIM_GET_COUNTER(&htim3)` does the same as reading `TIM3->CNT` directly.

## Activity

Write firmware that reads the **angle**, **direction** and **speed** of a rotary encoder and shows them on the LCD in real time. TIM3 counts the encoder in encoder mode, and TIM2 works out the speed every 100 ms.

## Step 1: Wire the hardware

- Connect the **LCD** exactly as in [Experiment 2](./exp2-lcd-keypad#step-1-wire-the-hardware): SCL → **PB6**, SDA → **PB7**, +5 V and GND to the adapter board.
- Connect the **HW-040** to TIM3 channels 1 and 2:

| HW-040 | F407 Discovery | F411 Nucleo | Signal |
| --- | --- | --- | --- |
| `CLK` | **PA6** | **PA6** (D12) | TIM3_CH1, encoder A |
| `DT` | **PA7** | **PA7** (D11) | TIM3_CH2, encoder B |
| `SW` | | | Not used in the Activity |
| `+` | **3V** | **3V3** | Pull-ups for CLK and DT |
| `GND` | **GND** | **GND** | |

::: warning Power the module from 3.3 V
The `+` pin only feeds the pull-up resistors, so the module works the same on 3.3 V. On 5 V, CLK and DT would pull the STM32 pins up to 5 V.
:::

::: details PA6 and PA7 on the Discovery
On the Discovery, PA6 and PA7 also go to the on-board accelerometer (SPI1 MISO and MOSI). The accelerometer does not drive them while SPI1 is unused, so the encoder works normally, as the LDR on PA6 did in [Experiment 3](./exp3-adc). See the [pinout page](/setup/pinout#f407-discovery).
:::

## Step 2: Configure the peripherals

1. **Create the project.** Follow [Setup Guide → Create a lab project](/setup/#_3-create-a-lab-project) with the name `Exp6_Encoder`, including the maximum-frequency clock configuration. Check **APB1 Timer clocks** in **Clock Configuration**: **84 MHz** on the Discovery, **100 MHz** on the Nucleo.

2. **Configure I²C for the LCD.** Enable **I2C1** in **Standard Mode** at **100 kHz** on **PB6/PB7**, as in [Experiment 2](./exp2-lcd-keypad#step-2-configure-the-peripherals). On the Nucleo, make sure CubeMX did not put I2C1 on PB8/PB9: PB9 is the [Task](#task)'s PWM pin.

3. **Put TIM3 in encoder mode.** Under **Timers → TIM3**, set **Combined Channels** to **Encoder Mode**. Leave **Clock Source** disabled: the encoder is the clock now.

   ![TIM3 Mode and Configuration: Combined Channels set to Encoder Mode](/images/exp6/tim3-encoder-mode.png)

   In **Parameter Settings**:

   | Setting | Value |
   | --- | --- |
   | Prescaler (PSC) | `0` |
   | Counter Mode | Up |
   | Counter Period (ARR) | `65535` |
   | Encoder Mode | Encoder Mode TI1 and TI2 |
   | Channel 1 → Polarity / IC Selection / Input Filter | Rising Edge / Direct / `10` |
   | Channel 2 → Polarity / IC Selection / Input Filter | Rising Edge / Direct / `10` |

   **Encoder Mode TI1 and TI2** counts every edge of both channels, the ×4 mode. An input filter of 10 samples each input at 1/16 of the timer clock and accepts a change only after 8 equal samples in a row, so it ignores pulses shorter than about 1.5 µs.

   ![TIM3 encoder parameters: Encoder Mode TI1 and TI2, Rising Edge polarity and an input filter of 10 on both channels](/images/exp6/encoder-config.jpg)

   Check in the pinout view that TIM3_CH1 and TIM3_CH2 landed on **PA6** and **PA7**. Then, in TIM3's **GPIO Settings** tab, set both pins to **Pull-up**: the module has its own pull-ups, and these are a backup if a resistor is missing.

4. **Configure TIM2 as the speed clock.** Under **Timers → TIM2**, set **Clock Source** to **Internal Clock**. In **Parameter Settings**:

   | Setting | F407 Discovery (84 MHz) | F411 Nucleo (100 MHz) |
   | --- | --- | --- |
   | Prescaler (PSC) | `8400-1` | `10000-1` |
   | Counter Period (ARR) | `1000-1` | `1000-1` |
   | auto-reload preload | Enable | Enable |

   Both count at 10 kHz and roll over every **100 ms**. Then, in TIM2's **NVIC Settings** tab, tick **TIM2 global interrupt**, as in [Experiment 4](./exp4-timers#step-2-configure-the-peripherals).

5. **Configure TIM4 for PWM.** You only need it for the [Task](#task), but set it up now. Under **Timers → TIM4**, tick **Internal Clock** and set **Channel4** to **PWM Generation CH4**, as in [Experiment 5](./exp5-dc-motor-pwm#step-2-configure-the-peripherals):

   | Setting | F407 Discovery (84 MHz) | F411 Nucleo (100 MHz) |
   | --- | --- | --- |
   | Prescaler (PSC) | `84-1` | `100-1` |
   | Counter Period (ARR) | `1000-1` | `1000-1` |
   | auto-reload preload | Enable | Enable |
   | PWM Generation Channel 4 → Mode / Pulse | PWM mode 1 / 0 | PWM mode 1 / 0 |

   That is a 1 kHz PWM, fast enough that the LED does not flicker. Check that TIM4_CH4 landed on **PD15** (Discovery) or **PB9** (Nucleo).

6. **Generate the code.**

::: details Why not the manual's timers?
The manual works out the speed in a **TIM4** interrupt every **100 µs**, and adds or subtracts one count per interrupt whenever the counter has moved. Turn the knob quickly and the counter moves more than one count between interrupts, so counts are lost. And at 100 µs a single count already reads as hundreds of RPM. Here **TIM2** reads how far the counter moved every **100 ms**, however far that is. TIM4 stays free for the PWM LED in the Task, on the same pin as Experiments 4 and 5. The manual's 50 MHz APB1 timer clock is also replaced by the 84 / 100 MHz from the [Setup Guide](/setup/), and the module is powered from 3.3 V instead of 5 V.
:::

## Step 3: Enable float support in printf

The program prints the angle and speed with `snprintf("%8.1f", …)`, so tick **Use float with printf from newlib-nano** exactly as in [Experiment 3](./exp3-adc#step-3-enable-float-support-in-printf).

## Step 4: Add the LCD library and declarations

Copy [`LCD16x2_I2C.h`](/code/exp2/LCD16x2_I2C.h){target="_self" download=""} into `Core/Inc/` and [`LCD16x2_I2C.c`](/code/exp2/LCD16x2_I2C.c){target="_self" download=""} into `Core/Src/`, as in [Experiment 2](./exp2-lcd-keypad#step-3-add-the-libraries). Then add the includes, constants, variables and prototypes to `main.c`:

<<< @/snippets/exp6/globals.c{c}

- **`COUNTS_PER_REV`** is 60 for a 30-detent HW-040. Leave it for now; you check it in [Step 7](#step-7-measure-the-counts-per-revolution).
- **`encoderPosition`** and **`rpm`** are `volatile` because the TIM2 interrupt writes them and `main` reads them.
- **`encoderPosition`** is a signed 32-bit number: it can go negative, and it keeps counting long after TIM3's 16-bit counter has wrapped.

## Step 5: Work out the position and speed

Add the TIM2 callback and `LCD_displayFloat` in `USER CODE BEGIN 4`:

<<< @/snippets/exp6/callback.c{c}

- **TIM3 counts, TIM2 measures.** Every 100 ms the callback reads TIM3's counter once and compares it with the previous reading. Between two calls TIM3 may have moved by 0, 1 or 40 counts; all of them end up in `encoderPosition`.
- **The wrap.** CNT is read as `uint16_t`, the same width as the counter. The subtraction is done in 16 bits and read back as signed, so a step across 65535 → 0 still comes out as a small positive or negative number. This works as long as the knob moves less than 32768 counts in 100 ms.
- **The speed** is the [speed formula](#angle-and-speed) with Δt = `SPEED_PERIOD_S`. It is negative when the knob turns the counting-down way.
- **`LCD_displayFloat`** is the one from [Experiment 4](./exp4-timers#step-5-write-the-timer-functions), with one decimal and room for a minus sign.

## Step 6: Put it together

In `main`, after the generated init calls, initialise the LCD, then start both timers. TIM3 starts in **encoder** mode on both channels; TIM2 starts **with** its interrupt. The loop only converts the position to degrees and updates the display, ten times a second.

<<< @/snippets/exp6/main_loop.c{c}

Build the project and flash it. Turn the knob one click at a time: the angle should change by the same step each click, and the direction should follow the knob. Spin it quickly: the RPM should jump, then drop back to 0 within 100 ms of stopping.

::: tip Which way is CW?
That depends on the module and on which pin goes to TI1. If turning the knob clockwise shows `CCW` and a falling angle, swap the CLK and DT wires, or set one channel's **Polarity** to **Falling Edge**.
:::

## Step 7: Measure the counts per revolution

`COUNTS_PER_REV` must match your encoder, or every angle and speed is off by the same factor.

1. Start a debug session and add `encoderPosition` to **Live Expressions**.
2. Put a mark on the knob, and turn it slowly through exactly **one full turn**, counting the clicks.
3. Read `encoderPosition`. That is your counts per revolution. Divide it by the number of clicks to get counts per click.
4. If it is not 60, change `COUNTS_PER_REV`, rebuild and check that one turn now shows 360.0 on the LCD.

## After the lab activity

### Explore in debug mode

1. Open **Window → Show View → SFRs**. Find **TIM3 → CNT** and **CR1 → DIR**. Turn the knob each way, pause the program, and check CNT and DIR.
2. Turn the knob counting down from start-up until CNT wraps. What does CNT show? What does `encoderPosition` show?
3. Add `rpm` to **Live Expressions** and spin the knob as fast as you can. What is the highest speed you reach?

### Questions

1. How many counts does one click of your knob give? Using the [quadrature figure](#incremental-quadrature-encoders), how many edges of A and B pass in one click?
2. With 60 counts per revolution and a 100 ms speed period, what is the smallest speed (RPM) the system can measure? How could you measure slower speeds more accurately?
3. If TIM2 interrupted every 10 ms instead, what would happen to the speed reading? What is the trade-off in choosing Δt?
4. The manual adds one count per interrupt whenever the counter has moved. Why does that lose counts when the knob turns quickly? Why does this lab's callback not?
5. Hold the knob halfway between two clicks and wiggle it slightly. Does `encoderPosition` drift? Why does contact bounce not add up to extra counts?

## Common problems

| Symptom | Cause and fix |
| --- | --- |
| Angle never changes | `HAL_TIM_Encoder_Start` is missing, or TIM3_CH1/CH2 are not on **PA6/PA7**. Check the pinout view. |
| Angle changes but RPM stays 0 | `HAL_TIM_Base_Start_IT(&htim2)` is missing, or **TIM2 global interrupt** is not ticked in NVIC Settings. |
| Angle goes back and forth by one count, never further | Only one channel is connected: check the DT wire to **PA7**. |
| Angle jumps by thousands of degrees when CNT wraps | `count` or `lastCount` is not `uint16_t`, or the cast to `int16_t` is missing. |
| One full turn does not show 360° | `COUNTS_PER_REV` does not match your module. Measure it ([Step 7](#step-7-measure-the-counts-per-revolution)). |
| Direction is the wrong way round | CLK and DT are swapped. Swap the wires, or invert one channel's **Polarity**. |
| Angle and RPM are blank | Float formatting is off. Tick **Use float with printf** ([Step 3](#step-3-enable-float-support-in-printf)), then **Project → Clean** and rebuild. |
| LCD blank on the Nucleo | I2C1 ended up on PB8/PB9 and fights with TIM4_CH4. Move it back to **PB6/PB7**. |

## Task

Drive an LED from TIM4's **PWM** so its brightness follows the knob: the **duty cycle** is proportional to the angle within one turn, 0 % at 0° rising to 100 % just before 360°.

For example, at 480° the angle within the turn is $480 \bmod 360 = 120^\circ$, so the duty cycle is $120 / 360 \times 100 = \mathbf{33.3\,\%}$.

On the Discovery the LED is the on-board blue LED on **PD15**. On the Nucleo, connect an LED with its resistor from **PB9** (D14) to GND.

::: tip For the task
TIM4 is already configured for a 1 kHz PWM. Start it with `HAL_TIM_PWM_Start` and set the duty with `__HAL_TIM_SET_COMPARE`, as in [Experiment 5](./exp5-dc-motor-pwm#step-6-put-it-together): CCR = duty × (ARR + 1). The angle can be negative, and `%` does not work on a `float`. Look up `fmodf()` in `<math.h>`, and check what it returns for −90°: the duty there should be 75 %, not negative.
:::

## Things to try

- Wire `SW` to a free pin, such as **PB0** (A3 on the Nucleo), as a **GPIO_Input** with **Pull-up**. When the knob is pressed, set `encoderPosition` back to 0, so wherever the knob is becomes 0°. Does the RPM reading jump at that moment? Why not?
- Change TIM3's **Encoder Mode** to **TI1** only. Measure the counts per revolution again. What changed, and why?
- Bring back the motor from [Experiment 5](./exp5-dc-motor-pwm) and use the knob instead of the potentiometer to set its speed. What should happen when the knob is turned past full speed?
