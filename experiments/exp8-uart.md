---
title: "UART Protocol"
topics: "UART frames, baud rate and parity, two boards over USART6, HAL_UART_Transmit, interrupt-driven reception with HAL_UART_Receive_IT, recovering from receive errors"
short: "UART"
manual: "/ENCS4101-Manual.pdf#nameddest=section.8"
---
# UART Protocol

Until now each board worked alone. In this lab two boards talk to each other over a **UART**, the simplest serial link there is: one wire each way and a shared ground, with no clock. Board **A** counts presses of its user button with an interrupt and sends the count to board **B**. Board B receives it with an interrupt, one byte at a time, and shows it on the LCD.

## Objectives

- Describe a UART frame: start bit, data bits, optional parity bit and stop bit, and how the baud rate sets the timing.
- Configure a USART in asynchronous mode with STM32CubeMX, and wire two boards together.
- Send data with `HAL_UART_Transmit`, and receive it with `HAL_UART_Receive_IT` and the receive-complete callback.
- Turn a number into bytes and back, and recover from a receive error.

::: tip Builds on Experiments 1 and 2
You reuse the debounced button interrupt from [Experiment 1](./exp1-gpio#step-3-handle-the-interrupt), and the LCD wiring and library from [Experiment 2](./exp2-lcd-keypad). Work in pairs: this lab needs **two boards**, each with its own USB cable. They can be the same model or one of each.
:::

## Pre-Lab

1. Why is UART called an **asynchronous** protocol? What tells the receiver that a byte is starting?
2. Explain the difference between full duplex, half duplex and simplex. Which one does this lab use?
3. Why must both boards use the same baud rate, data bits, parity and stop bits?
4. At 9600 baud with 8N1 frames, how long does one byte take on the wire? How long does the count `1234` take, sent the way [Step 4](#step-4-write-board-a-the-sender) sends it?
5. Work out the even and the odd parity bit for the data byte `0x5A`.
6. Why is the count sent from `main`, and not from inside the EXTI callback?
7. Why must the two boards share a ground?

## Background

### Serial communication

Data can travel between two chips in **parallel**, one wire per bit, or in **serial**, one bit after another on the same wire. Serial needs far fewer wires, so almost every link between boards is serial: UART, I²C (which the LCD uses since [Experiment 2](./exp2-lcd-keypad)), SPI, USB, CAN.

**UART** stands for *Universal Asynchronous Receiver/Transmitter*. Each device has two signal pins: **TX**, which it transmits on, and **RX**, which it listens on. The wires **cross**: one device's TX goes to the other's RX, because what one says the other must hear. The grounds are joined too, or the receiver has no reference for high and low.

![Device 1 TX to device 2 RX, device 2 TX to device 1 RX, and GND to GND](/images/exp8/uart-connection.jpg)

With a wire in each direction, both devices can send at the same time: that is **full duplex**. **Half duplex** shares one wire, so only one side talks at a time, and **simplex** has one wire in one direction only. Unlike I²C, there is no master and no address. A UART joins exactly two devices, and either side can start sending whenever it likes.

### The UART frame

There is no clock wire, so the two sides agree on the speed in advance: the **baud rate**, in bits per second. Common rates are 9600, 19200, 57600 and 115200. Each byte is then wrapped in a **frame** that tells the receiver where it starts and ends:

![UART frame: the line idles high, a low start bit, the data bits, an optional parity bit, a high stop bit, then idle again](/images/exp8/uart-frame.jpg)

| Part | What it is |
| --- | --- |
| Idle | The line rests **high** between frames. |
| Start bit | One **low** bit: "a byte is coming". The falling edge starts the receiver's timing. |
| Data bits | 5 to 9 bits, usually 8, **least significant bit first**. |
| Parity bit | Optional. Makes the number of 1s even (**even parity**) or odd (**odd parity**), so a single flipped bit is detected. |
| Stop bit | One or two **high** bits, back to idle. A low level here means the frame was not received correctly: a **framing error**. |

The usual setting is **8N1**: 8 data bits, no parity, 1 stop bit. That is 10 bits on the wire per byte, so at 9600 baud one byte takes about 1 ms.

The receiver finds the falling edge of the start bit, then samples the line in the **middle** of each bit, one bit time apart. Its clock only has to stay close to the sender's for the 10 bits of one frame, and the next start bit lines it up again. If the two baud rates differ by more than a few percent, the samples drift into the wrong bits, and the receiver gets the wrong bytes or a framing error.

### Parity

| Data (7 bits) | Number of 1s | Even parity bit | Odd parity bit |
| :-: | :-: | :-: | :-: |
| 0000000 | 0 | 0 | 1 |
| 1010001 | 3 | 1 | 0 |
| 1101001 | 4 | 0 | 1 |
| 1111111 | 7 | 1 | 0 |

Parity catches any odd number of flipped bits, but not two. In CubeMX the parity bit counts as one of the word length's bits, so 8 data bits **with** parity needs a word length of 9 bits.

### UARTs on the STM32F4

Both boards have several serial peripherals. A **USART** can also run synchronously, with a clock pin; a **UART** cannot. In **Asynchronous** mode they behave the same, and that is the mode this lab uses.

| Peripheral | F407 Discovery | F411 Nucleo-64 |
| --- | --- | --- |
| USART1, USART2, USART6 | Yes | Yes |
| USART3, UART4, UART5 | Yes | No |

This lab uses **USART6** on **PC6 (TX)** and **PC7 (RX)**, which both boards have free on their headers. On the Nucleo, USART2 is already taken: it goes to the ST-LINK and appears on your laptop as a virtual COM port.

### Sending a number as bytes

A UART moves single bytes, 0 to 255, so a bigger number has to be split up. There are two common ways:

| | As binary | As text |
| --- | --- | --- |
| The count 1234 is sent as | 4 bytes: `0x00 0x00 0x04 0xD2` | 5 bytes: `'1' '2' '3' '4' '\n'` |
| Receiver knows where a value ends | Only by counting bytes. Miss one and every value after it is wrong. | At the `'\n'`. A lost byte spoils one value, and the next line is fine again. |
| You can read it in a serial terminal | No | Yes |

This lab sends **text**, one line per value. The sender builds the line with `snprintf`, and the receiver collects digits until the `'\n'` and turns them into a number with `strtoul`.

### Receiving with interrupts

`HAL_UART_Receive` with polling waits inside the call until the bytes arrive, and the CPU can do nothing else meanwhile. Worse, a byte that arrives while the program is busy elsewhere is lost: the USART holds only one received byte, and the next one overwrites it, an **overrun error**.

`HAL_UART_Receive_IT(&huart6, &rxByte, 1)` returns at once. When the byte has arrived, the USART6 interrupt calls **`HAL_UART_RxCpltCallback`**, and the byte is in `rxByte`. Each call receives exactly the number of bytes you asked for, once, so the callback asks for the next byte before it returns. If something goes wrong (a framing error, noise, or an overrun) the HAL calls **`HAL_UART_ErrorCallback`** instead. An overrun stops the reception, so that callback starts it again.

## Materials and Equipment

- 2 × STM32F4 evaluation board and USB cable
- Breadboard and jumper wires
- 16×2 LCD with PCF8574 I²C adapter

## Relevant HAL APIs

```c
HAL_UART_Transmit(&huart6, data, length, timeout);     /* Send bytes; waits until they are sent    */
HAL_UART_Receive_IT(&huart6, buffer, length);          /* Start receiving; returns at once         */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);   /* Called when those bytes have arrived */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart);    /* Called on a framing, noise or overrun error */
```

Like `HAL_GPIO_EXTI_Callback`, the two callbacks are `__weak` in the HAL: define your own in `main.c` and it replaces the empty one. Every UART shares them, so check `huart->Instance` first.

## Activity

Board **A** counts presses of its user button, with the debounced interrupt from [Experiment 1](./exp1-gpio), and sends the count to board **B** over USART6 each time it changes. Board B receives it with an interrupt and shows it on the LCD, together with the number of receive errors.

## Step 1: Wire the hardware

Join the two boards with three wires, **crossed**. Leave both USB cables in: each board is powered from its own.

| Board A | Board B | Signal |
| --- | --- | --- |
| **PC6** (USART6 TX) | **PC7** (USART6 RX) | A sends, B listens |
| **PC7** (USART6 RX) | **PC6** (USART6 TX) | For the [Task](#task): B sends, A listens |
| **GND** | **GND** | Common ground |

Where the pins are:

| Pin | F407 Discovery | F411 Nucleo |
| --- | --- | --- |
| PC6 | P2-47 | CN10-4 |
| PC7 | P2-48 | CN10-19 (also D9) |
| GND | P2-49 or P2-50 | CN10-20, among others |

See the [pinout page](/setup/pinout) for drawings of both boards. On the Discovery, PC7 is also wired to the audio chip's clock input. The chip only listens on that pin, so it does not disturb USART6.

::: tip Only the ground is shared
Each board is powered from its own USB cable. Leave the +5 V pins unconnected: joining them would tie two USB supplies together.
:::

Then connect the **LCD** to **board B** exactly as in [Experiment 2](./exp2-lcd-keypad#step-1-wire-the-hardware): SCL → **PB6**, SDA → **PB7**, +5 V and GND to the adapter board.

The button is the blue **user button** on each board: **PA0** on the Discovery, **PC13** on the Nucleo.

## Step 2: Configure the peripherals

Make **two projects**, `Exp8_UART_A` and `Exp8_UART_B`, one for each board. Configure them the same way, except that only B gets the LCD's I²C.

1. **Create the project.** Follow [Setup Guide → Create a lab project](/setup/#_3-create-a-lab-project), including the maximum-frequency clock configuration.

2. **Configure USART6.** Under **Connectivity → USART6**, set **Mode** to **Asynchronous**. Check that the pinout view put **USART6_TX** on **PC6** and **USART6_RX** on **PC7**. In **Parameter Settings**:

   | Setting | Value |
   | --- | --- |
   | Baud Rate | `9600` Bits/s |
   | Word Length | 8 Bits (including Parity) |
   | Parity | None |
   | Stop Bits | 1 |
   | Data Direction | Receive and Transmit |
   | Over Sampling | 16 Samples |

   Then, in the **NVIC Settings** tab, tick **USART6 global interrupt**.

3. **Configure the button as an interrupt.** Click the button's pin and set it to **GPIO_EXTI0** on the Discovery (PA0) or **GPIO_EXTI13** on the Nucleo (PC13). Label it `BluePushButton`. Under **System Core → GPIO**, set its mode:

   | Board | GPIO mode | Why |
   | --- | --- | --- |
   | F407 Discovery | External Interrupt Mode with **Rising** edge trigger detection | The button is active high: pressing it pulls PA0 up |
   | F411 Nucleo | External Interrupt Mode with **Falling** edge trigger detection | The button is active low: pressing it pulls PC13 down |

   Then, under **System Core → NVIC**, tick **EXTI line0 interrupt** (Discovery) or **EXTI line[15:10] interrupts** (Nucleo). Board B only needs the button for the [Task](#task), but set it up now on both.

4. **Board B only: configure I²C for the LCD.** Enable **I2C1** in **Standard Mode** at **100 kHz**, on **PB6/PB7**, as in [Experiment 2](./exp2-lcd-keypad#step-2-configure-the-peripherals).

5. **Check the priorities.** Under **System Core → NVIC**, give the EXTI line a **different** preemption priority from USART6, for example EXTI 1 and USART6 2. A unique number per interrupt lets the more urgent one interrupt the other. Neither callback here waits for anything, so either order works.

6. **Generate the code.**

## Step 3: Board A, the declarations

Open board A's `main.c` and add the include, constant, variables and prototype:

<<< @/snippets/exp8/sender_globals.c{c}

`pressCount` is `volatile` because the EXTI callback changes it and `main` reads it, as in [Experiment 1](./exp1-gpio).

## Step 4: Write board A, the sender

Add the EXTI callback and the send function in `USER CODE BEGIN 4`:

<<< @/snippets/exp8/sender_functions.c{c}

- **The callback only counts.** It runs in the interrupt, so it stays short: no sending, no waiting.
- **`snprintf`** writes the count as decimal digits and a `'\n'` into `text`, and returns how many characters it wrote. That is the number of bytes to send.
- **`HAL_UART_Transmit`** waits until the last byte has gone out, or until the timeout of 100 ms. At 9600 baud a 5-byte line takes about 5 ms.

In `main`, send the count each time it changes:

<<< @/snippets/exp8/sender_main.c{c}

`sentCount` remembers what B has already been told. The loop sends only when the count is different, so the line stays quiet while nobody presses the button.

## Step 5: Board B, the declarations

Copy [`LCD16x2_I2C.h`](/code/exp2/LCD16x2_I2C.h){target="_self" download=""} into `Core/Inc/` and [`LCD16x2_I2C.c`](/code/exp2/LCD16x2_I2C.c){target="_self" download=""} into `Core/Src/` of board B's project, as in [Experiment 2](./exp2-lcd-keypad#step-3-add-the-libraries). Then add to board B's `main.c`:

<<< @/snippets/exp8/receiver_globals.c{c}

- **`rxByte`** is where the HAL puts each received byte.
- **`rxLine`** collects the digits of one line until the `'\n'`.
- **`receivedCount`**, **`newCount`** and **`rxErrors`** are `volatile`: the USART6 interrupt writes them and `main` reads them.

## Step 6: Write board B, the receiver

Add the two UART callbacks and the display function in `USER CODE BEGIN 4`:

<<< @/snippets/exp8/receiver_functions.c{c}

- **One byte at a time.** Each callback handles one byte, then calls `HAL_UART_Receive_IT` again for the next. Forget that call and B receives exactly one byte, ever.
- **A digit** is added to `rxLine`. **A `'\n'`** ends the line: `strtoul` turns the digits into a number, and `newCount` tells `main` to update the LCD.
- **Anything else**, or a line longer than 10 digits, marks the line as bad, and it is dropped at its `'\n'`. A damaged line never reaches the LCD as a wrong count.
- **The LCD is updated in `main`**, not in the callback. Writing to the LCD over I²C takes milliseconds, and the next byte would arrive meanwhile.

In `main`, start the first reception and update the LCD when something changes:

<<< @/snippets/exp8/receiver_main.c{c}

Build and flash both boards. B's LCD should show `Count: 0` as soon as A starts. Press A's user button: the count on B goes up by one per press. Press B's reset button: B shows 0 until the next press on A, then the right count again.

::: tip Flash both from one laptop
Plug both boards into the same laptop if you like. Each project's debug configuration picks the board by its ST-LINK serial number: if CubeIDE asks which probe to use, pick the one for that board.
:::

## Step 7: Watch a baud-rate mismatch

1. Note B's count. In board A's project, change USART6's **Baud Rate** to `19200`, generate the code, and flash only A.
2. Press A's button a few times. What does B show? Does the error count change?
3. Try A at `4800`. Is it the same?
4. Set A back to `9600` and flash it. Does B work again **without** being reset?

## After the lab activity

### Explore in debug mode

1. Debug board **B**. Add `receivedCount`, `rxLength` and `rxErrors` to **Live Expressions**, and watch them as you press A's button.
2. Put a breakpoint inside `HAL_UART_RxCpltCallback`, on the `if (rxByte == '\n')` line. Press A's button once and step through. How many times does the callback run for one press when the count is 9? When it is 10?
3. With the breakpoint still set, press A's button twice quickly, then continue. Does B miss a count? Look at `rxErrors`.
4. Remove the breakpoints. Select `receivedCount` in the editor, choose **Run → Toggle Watchpoint**, tick **Write**, and run. Execution now stops each time a new value is written to it.

### Questions

1. Why does A send the count only when it changes? What would happen on B if A sent it on every pass of the loop?
2. What happened in [Step 7](#step-7-watch-a-baud-rate-mismatch) at 19200 and at 4800 baud? Explain it with the receiver sampling in the middle of each bit.
3. How many bytes does A send for the count 1234? How long do they take at 9600 baud, and how many presses per second could the link keep up with?
4. Why does B ask for one byte at a time, and not for a whole line at once?
5. What would happen to B without `HAL_UART_ErrorCallback`, after one overrun error?
6. A sends `"1234\n"`. Which bytes does B see if one bit of the `'3'` is flipped on the wire? Would parity have caught it?

## Common problems

| Symptom | Cause and fix |
| --- | --- |
| B shows nothing at all | The LCD wiring or address, as in [Experiment 2](./exp2-lcd-keypad#common-problems). Check the LCD works before looking at the UART. |
| B stays at `Count: 0` | TX and RX are not crossed (A's PC6 must go to B's PC7), the grounds are not joined, or **USART6 global interrupt** is not ticked on B. |
| B shows one count, then never changes | `HAL_UART_Receive_IT` is not called again at the end of the callback. |
| B stops after a while and `Errors` went up | `HAL_UART_ErrorCallback` is missing or does not restart the reception. |
| `Errors` goes up on every press, the count does not change | The two boards use different baud rates, word lengths, parity or stop bits. |
| The count goes up by 2 or 3 per press | Bouncing: the debounce check is missing, or `DEBOUNCE_MS` is too small. |
| Nothing happens when A's button is pressed | The EXTI interrupt is not ticked in NVIC, the edge is wrong for your board, or the label is not `BluePushButton`. |
| `huart6` undeclared | USART6 is not enabled in CubeMX, or the code was not regenerated. |

## Task

Make the link **two-way**. Pressing **B**'s user button sends the character `R` to A. A resets its count to 0, and sends the new count back, so B's LCD shows 0. A's own button keeps counting as before.

::: tip For the task
Both boards already have the button interrupt and the USART6 interrupt, and the second wire (B's PC6 to A's PC7) is already in place. On **B**, add a debounced EXTI callback that sets a flag, and send the `R` from `main` when the flag is set. On **A**, receive one byte with `HAL_UART_Receive_IT` as on B, and in A's `HAL_UART_RxCpltCallback`, set `pressCount` to 0 when the byte is `'R'`. A's loop then sends the 0 by itself, because the count changed.
:::

## Things to try

- Turn on **even parity** on both boards: Parity **Even**, Word Length **9 Bits**. Then set one board to **Odd**. What happens to the count and to `Errors`?
- Raise the baud rate on both boards to 115200. Does the link still work? How long does one line take now?
- On a Nucleo, send the same lines to **USART2** as well, and open the ST-LINK's virtual COM port in PuTTY at the same baud rate. You see exactly the text that goes to B.
- Send the potentiometer reading from [Experiment 3](./exp3-adc) from A to B ten times a second, and show it on B's LCD as a voltage.
