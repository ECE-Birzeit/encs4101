int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_ADC1_Init();
    MX_TIM4_Init();

    /* USER CODE BEGIN 2 */
    Stepper_SetPins(coilsOff);

    LCD_init();
    LCD_clear();
    LCD_setCursor(0, 0);
    LCD_displayText("LAB7 STEPPER");
    HAL_Delay(1000);
    LCD_clear();
    /* USER CODE END 2 */

    /* USER CODE BEGIN WHILE */
    while (1)
    {
        /* One turn forward in full steps ... */
        Stepper_MoveByDegree(360, FULL_STEP, 500);
        Stepper_WaitUntilDone();
        HAL_Delay(1000);

        /* ... and one turn back in half steps, at the same step rate. */
        Stepper_MoveByDegree(-360, HALF_STEP, 500);
        Stepper_WaitUntilDone();
        HAL_Delay(1000);
    }
    /* USER CODE END WHILE */
}
