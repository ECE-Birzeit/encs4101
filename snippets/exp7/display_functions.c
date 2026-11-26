/* Wait for the current move to finish. The timer makes the steps,
   so the CPU is free to keep the LCD up to date meanwhile. */
void Stepper_WaitUntilDone(void)
{
    while (stepsRemaining > 0)
    {
        LCD_showStatus();
        HAL_Delay(100);
    }
    LCD_showStatus();
}

/* Line 1: the output shaft angle. Line 2: the step mode and what the motor is doing. */
void LCD_showStatus(void)
{
    LCD_setCursor(0, 0);
    LCD_displayText("Ang:");
    LCD_displayFloat(position * 360.0f / HALF_STEPS_PER_REV);

    LCD_setCursor(1, 0);
    LCD_displayText(stepMode == FULL_STEP ? "FULL " : "HALF ");
    if (stepsRemaining == 0)
    {
        LCD_displayText("STOP");
    }
    else
    {
        LCD_displayText(stepDir > 0 ? "FWD " : "REV ");
    }
}

/* Show a float with 1 decimal, padded to 8 characters so a shorter number
   overwrites a longer one cleanly ("    90.0" after "  -360.0"). */
void LCD_displayFloat(float value)
{
    char text[12];
    snprintf(text, sizeof text, "%8.1f", value);
    LCD_displayText(text);
}
/* USER CODE END 4 */
