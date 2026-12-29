---
title: "Project: Line Follower Robot"
description: "Open-ended course project: design and build a robot that follows a black line on its own, with an STM32 Discovery or Nucleo board."
pdf: "/projects/encs4101_line-follower.pdf"
prev: false
next: false
---
# Project: Line Follower Robot

Design and build a robot that follows a **black line** on a white surface by itself, and completes one lap of the track. The project is open-ended: the sensors, motors, chassis, wiring and control method are all your choice.

The track and the rules for leaving the line are based on the **Line Follower** class of the international RobotChallenge competition ([official rules, PDF](https://www.robotchallenge.org.cn/doc/en/RC-LineFollower.pdf)).

## Microcontroller

The robot must be controlled by one of the two lab boards:

- **STM32F407 Discovery**
- **STM32F411 Nucleo-64**

The STM32 is the **only controller** on the robot: it reads the sensors, makes the decisions and controls the motors. The [Board Pinout](/setup/pinout) page shows which pins are free on each board.

## Robot

- Once it crosses the start line, the robot must be **fully autonomous**. Any outside control disqualifies it.
- There are no restrictions on the equipment, apart from the microcontroller above.

## Track

| | Specification |
| --- | --- |
| Surface | White |
| Line | Black, **15 mm** wide |
| Shape | Closed loop, with the start and finish in the same place |
| Curves | Arc radius of at least 7.5 cm |
| Corners | Zigzags and sharp turns are possible, including angles of 90° or more |
| Crossings | None |
| Distance between neighbouring parallel lines | At least 15 cm, centre to centre |
| Distance from the line to the edge of the field | At least 15 cm, from the centre of the line |

## Completing the lap

Each robot gets **three attempts**. An attempt counts only if the robot completes **one full lap** without going off the line. It fails if the robot:

- leaves the line completely, so that no part of it is above the line any more, and does not continue along the track
- spins in place or reverses direction
- leaves the field, with any of its wheels completely off the surface
