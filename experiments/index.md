---
title: Lab Overview
description: The ENCS4101 experiments, in order, with their manual chapters.
---

# Lab Overview

Each guide is a step-by-step replacement for the matching chapter of the [department manual](/ENCS4101-Manual.pdf){target="_blank"}, written for current STM32CubeIDE. Finish the [Setup Guide](/setup/) before your first lab.

<!-- The cards are built from the pages in this folder -->
<ExperimentIndex lab="encs4101" :planned="[{ n: 9, title: 'Bare Metal Programming', topics: 'Driving RCC and GPIO registers directly, no HAL, memory-mapped peripherals, what CubeMX generates for you' }]" />

::: info
Lab tasks and pre-lab questions are graded by your TA during the session. The **Task** section at the end of each guide is the work you hand in, not a worked solution.
:::

## How each guide is laid out

Every page follows the same shape, matching the manual:

- **Objectives** and **Pre-Lab** — what to read and answer *before* you come in.
- **Theory** — the background you need, with the figures from the manual.
- **Materials** — what to collect from the lab technician.
- **Relevant HAL APIs** — the handful of functions this experiment needs.
- **Procedure** — hardware wiring, then CubeMX configuration, then code.
- **After the lab** — what to observe and the questions to answer.
- **Task** — the hand-in work.
