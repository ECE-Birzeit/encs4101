/* USER CODE BEGIN 4 */
/* Runs every TIM2 overflow, every SPEED_PERIOD_S. TIM3 does the counting in hardware;
   this only looks at how far its counter moved since the last time. */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    static uint16_t lastCount = 0;     /* TIM3 counter at the previous call */

    if (htim->Instance == TIM2)
    {
        uint16_t count = __HAL_TIM_GET_COUNTER(&htim3);

        /* TIM3 is 16 bits, so it wraps from 65535 to 0 (and back). Subtracting as
           unsigned and reading the result as signed gives the right step across
           the wrap: 2 - 65534 = 4, and 65534 - 2 = -4. */
        int16_t delta = (int16_t)(count - lastCount);
        lastCount = count;

        encoderPosition += delta;

        /* delta counts in SPEED_PERIOD_S seconds -> revolutions per minute */
        rpm = (delta / (float)COUNTS_PER_REV) * (60.0f / SPEED_PERIOD_S);
    }
}

/* Show a float with 1 decimal, padded to 8 characters so a shorter number
   overwrites a longer one cleanly ("    36.0" after " -1440.0"). */
void LCD_displayFloat(float value)
{
    char text[12];
    snprintf(text, sizeof text, "%8.1f", value);
    LCD_displayText(text);
}
/* USER CODE END 4 */
