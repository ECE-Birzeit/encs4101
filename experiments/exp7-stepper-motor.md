---
title: "Stepper Motor Control"
topics: "Full-step and half-step sequences, the ULN2003 driver, position, speed and direction"
short: "Stepper Motor"
manual: "/ENCS4101-Manual.pdf#nameddest=section.7"
---
# Stepper Motor Control

The DC motor in [Experiment 5](./exp5-dc-motor-pwm) turned as long as it had power, and PWM only set how fast. A **stepper motor** turns in fixed **steps** instead: energise its coils in the right order and it moves exactly one step each time, so the program knows where the shaft is without any sensor. In this lab a timer interrupt makes the steps, one per update, so the timer's period sets the speed. The firmware turns a **28BYJ-48** stepper through a **ULN2003** driver by an exact angle, in full-step and half-step mode, and the LCD shows the angle.

## Objectives

- Understand how a stepper motor turns in steps, and the difference between bipolar and unipolar motors.
- Drive a unipolar stepper with the full-step and half-step sequences through a ULN2003 driver.
- Use a timer's update interrupt to make the steps, and set the speed with ARR.
- Convert an angle to a number of steps, and keep track of the position in software.

::: tip Builds on Experiments 2, 3, 4 and 5
You reuse the LCD wiring and library from [Experiment 2](./exp2-lcd-keypad), the update interrupt and `LCD_displayFloat` from [Experiment 4](./exp4-timers), and, for the [Task](#task), the potentiometer and `ADC_Get_Value` from [Experiment 3](./exp3-adc) and the polled user button from [Experiment 5](./exp5-dc-motor-pwm).
:::

## Pre-Lab

1. Why does this lab use a timer interrupt to make the steps, instead of a loop with `HAL_Delay()` between steps?
2. Read the [stepper functions](#step-5-write-the-stepper-functions) and explain in a sentence what each one does: `Stepper_SetPins`, `Stepper_SetSpeed`, `Stepper_Move`, `Stepper_MoveByDegree` and `HAL_TIM_PeriodElapsedCallback`.
3. Write the relationship between the step speed (steps per second) and the timer clock, PSC and ARR. With an 84 MHz timer clock and PSC = 84 − 1, what ARR gives 250 steps per second?
4. The 28BYJ-48 has 32 full steps per turn of its motor and a 63.68 : 1 gearbox. How many full steps, and how many half-steps, turn the **output shaft** once? What angle does the output shaft turn per full step?
5. In the [half-step table](#full-step-and-half-step), which rows have two coils on? Compare them with the full-step table.
6. At 500 steps per second, how long does one turn of the output shaft take in full-step mode? In half-step mode? Give both speeds in RPM.
7. Describe in simple words how you would drive a stepper motor without any library: which pins change, in what order, and what sets the speed.

## Background

### How a stepper motor works

A stepper motor is an electric motor that moves in **discrete steps**. A DC motor turns continuously as long as it has power; a stepper turns by a precise angle each time it gets a pulse, and holds still in between.

The fixed part, the **stator**, carries the coils. The moving part, the **rotor**, is a permanent magnet (or soft iron). When a coil is energised it becomes an electromagnet, and the rotor turns to line up with it, the position of lowest energy. Energise the coils one after the other and the field moves round the stator; the rotor follows it, one step at a time.

![Permanent-magnet stepper motor: a magnet rotor with N and S poles between four stator windings A, A1, B and B1](/images/exp7/stepper-pm.png)

So the program controls three things, all with the coil pattern:

- **Direction**: the order in which the coils are energised.
- **Position**: how many steps are made. Each step is a fixed angle, so no sensor is needed, as long as the motor never skips a step.
- **Speed**: how fast the steps follow each other.

### Bipolar and unipolar

Most stepper motors have **two phases**, two sets of coils. In a **bipolar** motor (a) each phase is a single winding, and the current through it has to flow both ways, so each winding needs an H-bridge like the one in [Experiment 5](./exp5-dc-motor-pwm#driving-the-motor-the-h-bridge). In a **unipolar** motor (b) each winding has a **centre tap**. The tap goes to the supply, and grounding one end or the other sends current through one half of the winding or the other, so the field reverses with simple on/off switches.

![Bipolar stepper (a): each winding A-A̅ and B-B̅ has two ends. Unipolar stepper (b): each winding also has a centre tap, A com and B com](/images/exp7/bipolar-unipolar.png)

### Full step and half step

Two step sequences are common:

- **Full step**: two coils are on at a time, and the rotor sits between them. Four steps make one cycle of the sequence. With two coils pulling, this gives the most torque.
- **Half step**: one coil and two coils alternate. The rotor stops at every coil **and** between each pair, so there are eight steps per cycle, each half the size. That doubles the resolution and runs more smoothly, with a little less torque on the one-coil steps.

![Full-step sequence: four positions with two adjacent coils on. Half-step sequence: eight positions, alternating one coil and two coils on](/images/exp7/step-sequences.png)

The tables give the level of each driver input; 1 energises that coil.

**Full step**

| Step | IN1 | IN2 | IN3 | IN4 |
| :-: | :-: | :-: | :-: | :-: |
| 1 | 1 | 1 | 0 | 0 |
| 2 | 0 | 1 | 1 | 0 |
| 3 | 0 | 0 | 1 | 1 |
| 4 | 1 | 0 | 0 | 1 |

**Half step**

| Step | IN1 | IN2 | IN3 | IN4 |
| :-: | :-: | :-: | :-: | :-: |
| 1 | 1 | 0 | 0 | 0 |
| 2 | 1 | 1 | 0 | 0 |
| 3 | 0 | 1 | 0 | 0 |
| 4 | 0 | 1 | 1 | 0 |
| 5 | 0 | 0 | 1 | 0 |
| 6 | 0 | 0 | 1 | 1 |
| 7 | 0 | 0 | 0 | 1 |
| 8 | 1 | 0 | 0 | 1 |

Run a table top to bottom and the motor turns one way; run it bottom to top and it turns the other way. After the last row comes the first again.

Rows 2, 4, 6 and 8 of the half-step table are exactly the full-step table. So the firmware keeps only the half-step table: half step moves one row at a time, full step moves two rows at a time and lands only on the two-coil rows.

### The 28BYJ-48 stepper motor

The **28BYJ-48** is a small 5 V **unipolar** stepper. The motor itself has **32 full steps** per turn (11.25° each), and it drives the output shaft through a gearbox of about **63.68 : 1**. At the output shaft:

$$
\begin{aligned}
\text{Full steps per turn} &= 32 \times 63.68 \approx 2038 \\
\text{Half-steps per turn} &= 64 \times 63.68 \approx 4076
\end{aligned}
$$

That is about 0.18° per full step at the shaft: slow, but strong and precise. The two centre taps are joined inside and come out as the fifth, **red** wire, which goes to +5 V.

![28BYJ-48 stepper motor and its wiring: coil 1 orange, coil 2 pink, coil 3 yellow, coil 4 blue, and the common +5 V on red](/images/exp7/28byj-48.png)

The motor draws about 200–250 mA with its coils on, far more than an STM32 pin can give, and it should not be powered from the evaluation board. Use an external 5 V supply.

### The ULN2003 driver board

The **ULN2003** is an array of seven **Darlington** transistors, each a high-gain switch that sinks up to 500 mA. A logic-level signal from the STM32 on an input switches the matching output to ground, which pulls current through one coil of the motor from the red +5 V wire. The chip also has the flyback diodes that absorb the voltage spike when a coil switches off.

The driver board uses four of the seven channels. The motor plugs straight into its white connector, and four LEDs, A–D, light with IN1–IN4, so you can see the sequence at low speed.

![ULN2003 driver board: input signals IN1-IN4, the ULN2003 IC, the motor connector, the step indicator LEDs A-D, the 5-12 V power pins and the ON/OFF jumper](/images/exp7/uln2003-board.png)

The ULN2003 is designed for 5 V logic, but 3.3 V from an STM32 pin still drives it fully on.

### Timing the steps with a timer

Each step is one **update** of TIM4. As in [Experiment 4](./exp4-timers#how-a-timer-works), the update rate is set by PSC and ARR:

$$
\text{Step rate (steps/s)} = \frac{\text{timer clock}}{(\text{PSC} + 1) \times (\text{ARR} + 1)}
$$

This lab sets PSC so that TIM4 counts at **1 MHz** on both boards. Then ARR + 1 is the time between steps in microseconds:

$$
\begin{aligned}
\text{ARR} &= \frac{1\,000\,000}{\text{step rate}} - 1 \\
\text{Speed (RPM)} &= \frac{\text{step rate} \times 60}{\text{steps per turn}}
\end{aligned}
$$

At 500 steps per second, ARR = 1999. TIM4 is 16 bits, so ARR can be at most 65535: at 1 MHz that is about 15 steps per second, the slowest this setup can go.

Making a step takes the CPU a few microseconds in the interrupt. Between steps it is free, so `main` can update the LCD or read a button while the motor turns.

## Materials and Equipment

- STM32F4 evaluation board and USB cable
- Breadboard and jumper wires
- 28BYJ-48 stepper motor
- ULN2003 driver board
- External 5 V supply for the motor
- 16×2 LCD with PCF8574 I²C adapter
- Potentiometer (e.g. 10 kΩ), for the [Task](#task)

## Relevant HAL APIs

```c
HAL_TIM_Base_Start_IT(&htim4);                          /* Start TIM4 with its update interrupt     */
HAL_TIM_Base_Stop_IT(&htim4);                           /* Stop it                                   */
__HAL_TIM_SET_AUTORELOAD(&htim4, arr);                  /* Write ARR: the time between steps         */
HAL_TIM_GenerateEvent(&htim4, TIM_EVENTSOURCE_UPDATE);  /* Force an update: load ARR, reset CNT      */
__HAL_TIM_CLEAR_FLAG(&htim4, TIM_FLAG_UPDATE);          /* Clear the update flag                     */
HAL_GPIO_WritePin(GPIOx, GPIO_PIN_x, GPIO_PIN_SET);     /* Drive IN1-IN4                             */
```

`__HAL_TIM_SET_AUTORELOAD(&htim4, x)` does the same as writing `TIM4->ARR = x` directly.

## Activity

Write firmware that turns a stepper motor by an exact **angle** in either **direction**, in **full-step** or **half-step** mode, at a set **speed**. TIM4's update interrupt makes one step per period, and the LCD shows the angle of the output shaft. The demo turns the shaft one turn forward in full steps, then one turn back in half steps.

## Step 1: Wire the hardware

![The ULN2003 board between the microcontroller and the motor: IN1-IN4 from four STM32 pins, the motor on the white connector, and an external supply on the power pins with its ground joined to the microcontroller's GND](/images/exp7/wiring.png)

Plug the motor into the driver board's white connector; it only fits one way. Then connect the board. Leave the motor supply **off** until everything is wired.

| ULN2003 board | F407 Discovery | F411 Nucleo | Signal |
| --- | --- | --- | --- |
| `IN1` | **PB12** | **PB12** (CN10-16) | GPIO output |
| `IN2` | **PB13** | **PB13** (CN10-30) | GPIO output |
| `IN3` | **PB14** | **PB14** (CN10-28) | GPIO output |
| `IN4` | **PB15** | **PB15** (CN10-26) | GPIO output |
| `+` (5–12 V) | | | External 5 V supply + |
| `−` | **GND** | **GND** | External supply − **and** the board's GND |

- Keep the **ON/OFF jumper** on the driver board in place, or the motor gets no power.
- The **common ground** is required, as for the L298 in [Experiment 5](./exp5-dc-motor-pwm#step-1-wire-the-hardware).
- On the Nucleo, PB12–PB15 are on the long **CN10** morpho header, not the Arduino header. Each one is in the same row as a pin with an Arduino name: PB12 beside D11, PB13 beside D4, PB14 beside D5 and PB15 beside D6. See the [pinout page](/setup/pinout#f411-nucleo-64-headers).

Connect the **LCD** exactly as in [Experiment 2](./exp2-lcd-keypad#step-1-wire-the-hardware): SCL → **PB6**, SDA → **PB7**, +5 V and GND to the adapter board.

For the [Task](#task), also connect the **potentiometer** as in [Experiment 3](./exp3-adc#step-1-wire-the-hardware): the ends to **3.3 V** and **GND**, the wiper to **PA4**. The button is the blue **user button** on the board: **PA0** on the Discovery, **PC13** on the Nucleo.

## Step 2: Configure the peripherals

1. **Create the project.** Follow [Setup Guide → Create a lab project](/setup/#_3-create-a-lab-project) with the name `Exp7_Stepper`, including the maximum-frequency clock configuration. Check **APB1 Timer clocks** in **Clock Configuration**: **84 MHz** on the Discovery, **100 MHz** on the Nucleo.

2. **Configure the driver pins.** In the pinout view, click **PB12**, **PB13**, **PB14** and **PB15**, set each to **GPIO_Output**, and give them the user labels `IN1`, `IN2`, `IN3` and `IN4`, in that order.

3. **Configure I²C for the LCD.** Enable **I2C1** in **Standard Mode** at **100 kHz**, and check it landed on **PB6/PB7**, as in [Experiment 2](./exp2-lcd-keypad#step-2-configure-the-peripherals).

4. **Configure TIM4 as the step clock.** Under **Timers → TIM4**, set **Clock Source** to **Internal Clock**. No channels are needed. In **Parameter Settings**:

   | Setting | F407 Discovery (84 MHz) | F411 Nucleo (100 MHz) |
   | --- | --- | --- |
   | Prescaler (PSC) | `84-1` | `100-1` |
   | Counter Period (ARR) | `2000-1` | `2000-1` |
   | auto-reload preload | Enable | Enable |

   Both count at 1 MHz, and ARR = 1999 makes 500 steps per second. The code changes ARR for every move; this is only the starting value. Then, in TIM4's **NVIC Settings** tab, tick **TIM4 global interrupt**.

5. **Configure the ADC and the button.** You only need them for the [Task](#task), but set them up now. Under **Analog → ADC1**, tick **IN4** and keep the settings from [Experiment 3](./exp3-adc#step-2-configure-the-peripherals). Click the button's pin (**PA0** on the Discovery, **PC13** on the Nucleo), set it to **GPIO_Input** and label it `BluePushButton`, as in [Experiment 5](./exp5-dc-motor-pwm#step-2-configure-the-peripherals).

6. **Generate the code.**

::: details Why not the manual's pins and library?
The manual leaves IN1–IN4 to you; PB12–PB15 are free on both boards and on one port, so one table covers both. It also adds a stepper library with separate full-step and half-step tables. Switching from half step to full step there can leave the step index at 4–7, past the end of the four-row full-step table, and calling `Stepper_Move` while a move is running does not restart the timer. Its angles are at the motor, before the gearbox, so one turn of the shaft needs `64*360` degrees. The code here keeps one table, counts in degrees at the output shaft, and stops the old move before starting a new one. The half-step table in the manual also has a typo in row 3 (it should be 0 1 0 0).
:::

## Step 3: Enable float support in printf

The LCD shows the angle with `snprintf("%8.1f", …)`, so tick **Use float with printf from newlib-nano** exactly as in [Experiment 3](./exp3-adc#step-3-enable-float-support-in-printf).

## Step 4: Add the LCD library and declarations

Copy [`LCD16x2_I2C.h`](/code/exp2/LCD16x2_I2C.h){target="_self" download=""} into `Core/Inc/` and [`LCD16x2_I2C.c`](/code/exp2/LCD16x2_I2C.c){target="_self" download=""} into `Core/Src/`, as in [Experiment 2](./exp2-lcd-keypad#step-3-add-the-libraries). Then add the includes, step-mode type, constants, variables and prototypes to `main.c`:

<<< @/snippets/exp7/globals.c{c}

- **`StepMode`** is an `enum` like `MotorDirection` in [Experiment 5](./exp5-dc-motor-pwm#step-4-add-the-declarations). Its values are chosen on purpose: `HALF_STEP` is 1 and `FULL_STEP` is 2, the number of table rows one step moves.
- **`stepSequence`** is the [half-step table](#full-step-and-half-step), counted from 0. Rows 1, 3, 5 and 7 are the full-step table.
- **`position`** counts **half-steps** in both modes, so the angle is right however you mix them. A full step adds 2.
- **`stepsRemaining`**, **`position`** and the others are `volatile` because the TIM4 interrupt changes them and `main` reads them.

## Step 5: Write the stepper functions

Add the stepper functions and the timer callback in `USER CODE BEGIN 4`:

<<< @/snippets/exp7/stepper_functions.c{c}

- **`Stepper_Move` only starts the move.** It sets the direction, the number of steps and the speed, starts TIM4 and returns at once. The callback then makes one step per TIM4 period and stops the timer after the last one.
- **The speed is ARR.** `Stepper_SetSpeed` turns steps per second into ARR with the [formula above](#timing-the-steps-with-a-timer), limited to 16–500 steps per second.
- **The first step.** With auto-reload preload on, a new ARR only takes effect at the next update. `HAL_TIM_GenerateEvent` forces that update, so even the first step gets the new speed, and clearing the flag stops it from counting as a step.
- **Going backwards** subtracts from `stepIndex`. Adding 8 before `% 8` keeps it from going negative: from row 0, one row back is row 7.
- **Coils off.** After the last step all four inputs go low, so the motor does not draw current while it stands still. The gearbox holds the shaft well enough for this lab.

::: details Check your numbers
`Stepper_MoveByDegree(360, FULL_STEP, 500)`: $360 \times 4076 / 360 = 4076$ half-steps, $\div\, 2 = \mathbf{2038}$ full steps. $\text{ARR} = 1\,000\,000 / 500 - 1 = \mathbf{1999}$, so one turn takes $2038 / 500 \approx \mathbf{4.1}$ s. The same turn in half steps is 4076 steps: **8.2 s**.
:::

## Step 6: Put it together

Add the display functions after the stepper functions, before `USER CODE END 4`:

<<< @/snippets/exp7/display_functions.c{c}

In `main`, after the generated init calls, switch the coils off and initialise the LCD. The loop turns the shaft one turn forward in full steps, then one turn back in half steps, and shows the angle while it moves:

<<< @/snippets/exp7/main_loop.c{c}

Build the project and flash it, then turn the motor supply on. The LEDs on the driver board should flicker, and the shaft should turn one full turn in about 4 seconds, stop for a second, then turn back in about 8. The LCD angle should go from 0.0 up to 360.0 and back to 0.0.

::: tip Which way is forward?
That depends on the motor's wiring. If "forward" turns the shaft the other way from what you want, swap the labels: give `IN1`–`IN4` to PB15–PB12 instead, or pass a negative angle.
:::

## Step 7: Check one full turn

The position is counted, not measured, so check that the count is right.

1. Stick a small piece of tape on the shaft as a pointer, and note where it points.
2. Watch it through one forward turn. Does it stop exactly where it started? Through the reverse turn too?
3. Leave the demo running for ten turns or so. Does the pointer slowly drift away from its mark? If so, which way?
4. Change the speed in both calls to `MAX_SPEED` and then to `MIN_SPEED`. Does the motor still keep up at the top speed?

## After the lab activity

### Explore in debug mode

1. Start a debug session and add `position`, `stepsRemaining` and `stepIndex` to **Live Expressions**. Watch them through one forward and one reverse turn.
2. Open **Window → Show View → SFRs** and find **TIM4 → ARR** and **CNT**. Check ARR against the [formula](#timing-the-steps-with-a-timer) for 500 steps per second.
3. Change the demo so both turns use the same mode, first `FULL_STEP` and then `HALF_STEP`. Compare the time, the sound and how smoothly the shaft turns.

### Questions

1. Explain how changing TIM4's ARR changes the motor speed. Does it change the size of a step?
2. At the same 500 steps per second, why does a turn in half-step mode take twice as long as in full-step mode?
3. What is the slowest step rate this setup can make, and what limits it? How would you go slower?
4. Why does the program count `position` in half-steps, even in full-step mode?
5. The gearbox ratio is really 63.68 : 1, not 64 : 1. If you used 2048 full steps per turn, how far off would the shaft be after one turn? After ten?
6. The callback switches the coils off at the end of a move. What would you gain by leaving them on, and what does it cost?

## Common problems

| Symptom | Cause and fix |
| --- | --- |
| Nothing moves, LEDs off | The motor supply is off, the ON/OFF jumper is missing, or there is no common ground. |
| LEDs flicker but the shaft does not turn | The motor is not plugged into the white connector, or the supply cannot give 250 mA. |
| Motor hums and shakes in place | IN1–IN4 are in the wrong order. Check PB12–PB15 go to IN1–IN4 in order. |
| Motor turns at first, then stalls or misses steps | Too fast. Lower the speed below `MAX_SPEED`, or check the supply is a full 5 V. |
| Nothing moves, the LCD angle stays at 0.0 | `TIM4 global interrupt` is not ticked in NVIC Settings, so the callback never runs. |
| The first move works, later moves do not start | `HAL_TIM_Base_Stop_IT` is missing at the start of `Stepper_Move`, so `HAL_TIM_Base_Start_IT` fails while the timer is busy. |
| Angle is blank on the LCD | Float formatting is off. Tick **Use float with printf** ([Step 3](#step-3-enable-float-support-in-printf)), then **Project → Clean** and rebuild. |
| Motor and driver get hot | The coils are left on. Check the callback writes `coilsOff` after the last step. |

## Task

Make the motor run **continuously**, with its **direction** reversed by each press of the **user button** and its **speed** set by the **potentiometer**, from `MIN_SPEED` with the pot at 0 to `MAX_SPEED` with it at the top. Show the speed on the LCD in RPM.

::: tip For the task
The ADC and the button are already configured. Copy `ADC_Get_Value` from [Experiment 3](./exp3-adc#step-5-write-the-adc-functions), and the polled, debounced button and `BUTTON_PRESSED` from [Experiment 5](./exp5-dc-motor-pwm#step-6-put-it-together). To keep the motor running, start a new move whenever `stepsRemaining` reaches 0. `Stepper_SetSpeed` changes the speed of the move that is running, from the next step on, so call it from the loop as the pot moves, without restarting the move. Don't use `Stepper_WaitUntilDone` here: it blocks until the move is done, so the button and the pot would not be read.
:::

## Things to try

- **Wave drive** uses only the one-coil rows 0, 2, 4 and 6. Add it as a third mode. How does its torque compare with full step? Hold the shaft lightly between your fingers to feel it.
- Set the speed to `MIN_SPEED` in half-step mode and watch the LEDs A–D on the driver board. Do they follow the [half-step table](#full-step-and-half-step)?
- Raise `MAX_SPEED` a little at a time in half-step mode. At what step rate does the motor start to skip? Is it the same in full-step mode?
- Add the keypad from [Experiment 2](./exp2-lcd-keypad) and type an angle. Turn the shaft to that **absolute** angle: the move is the target minus the current angle.
