/* USER CODE BEGIN 4 */
/* Drive IN1-IN4 from one row of stepSequence. */
void Stepper_SetPins(const uint8_t pins[4])
{
    HAL_GPIO_WritePin(IN1_GPIO_Port, IN1_Pin, pins[0] ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN2_GPIO_Port, IN2_Pin, pins[1] ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN3_GPIO_Port, IN3_Pin, pins[2] ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN4_GPIO_Port, IN4_Pin, pins[3] ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* One TIM4 update = one step. At 1 MHz, ARR + 1 microseconds between steps.
   ARR is preloaded, so a new speed takes effect from the next step: safe while moving. */
void Stepper_SetSpeed(uint32_t stepsPerSec)
{
    if (stepsPerSec < MIN_SPEED) stepsPerSec = MIN_SPEED;
    if (stepsPerSec > MAX_SPEED) stepsPerSec = MAX_SPEED;

    __HAL_TIM_SET_AUTORELOAD(&htim4, TIMER_TICK_HZ / stepsPerSec - 1);
}

/* Start a move of `steps` steps: + forward, - reverse. Returns at once;
   the TIM4 interrupt makes the steps while the CPU does something else. */
void Stepper_Move(int32_t steps, StepMode mode, uint32_t stepsPerSec)
{
    HAL_TIM_Base_Stop_IT(&htim4);          /* cancel a move that is still running */

    stepMode       = mode;
    stepDir        = (steps < 0) ? -1 : 1;
    stepsRemaining = abs(steps);
    if (stepsRemaining == 0)
    {
        return;
    }

    Stepper_SetSpeed(stepsPerSec);

    /* Load the new ARR now instead of at the next update, so the first step already
       has the new speed. That sets the update flag too: clear it, or a step is made at once. */
    HAL_TIM_GenerateEvent(&htim4, TIM_EVENTSOURCE_UPDATE);
    __HAL_TIM_CLEAR_FLAG(&htim4, TIM_FLAG_UPDATE);

    HAL_TIM_Base_Start_IT(&htim4);
}

/* Turn the output shaft by `degrees`: + forward, - reverse. */
void Stepper_MoveByDegree(float degrees, StepMode mode, uint32_t stepsPerSec)
{
    float halfSteps = degrees * HALF_STEPS_PER_REV / 360.0f;

    /* stepMode is 1 or 2 half-steps per step */
    Stepper_Move((int32_t)roundf(halfSteps / mode), mode, stepsPerSec);
}

/* Runs at every TIM4 update: one step per call, until stepsRemaining is 0. */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM4 && stepsRemaining > 0)
    {
        int stride = stepMode;

        /* Full step uses only the odd rows. If a half-step move left the motor on an
           even row, take one half-step to get back onto an odd one. */
        if (stepMode == FULL_STEP && stepIndex % 2 == 0)
        {
            stride = 1;
        }

        stepIndex = (stepIndex + stepDir * stride + 8) % 8;   /* +8 keeps it positive going back */
        Stepper_SetPins(stepSequence[stepIndex]);
        position += stepDir * stride;

        stepsRemaining--;
        if (stepsRemaining == 0)
        {
            HAL_TIM_Base_Stop_IT(&htim4);
            Stepper_SetPins(coilsOff);      /* switch the coils off so they don't heat up */
        }
    }
}
