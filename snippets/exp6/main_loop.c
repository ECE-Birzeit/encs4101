int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_TIM2_Init();
    MX_TIM3_Init();
    MX_TIM4_Init();

    /* USER CODE BEGIN 2 */
    LCD_init();
    LCD_clear();
    LCD_setCursor(0, 0);
    LCD_displayText("LAB6 ENCODER");
    HAL_Delay(1000);
    LCD_clear();

    HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);   /* TIM3 counts the A and B edges by itself */
    HAL_TIM_Base_Start_IT(&htim2);                     /* work out the speed every 100 ms         */
    /* USER CODE END 2 */

    /* USER CODE BEGIN WHILE */
    while (1)
    {
        rotationAngle = encoderPosition * 360.0f / COUNTS_PER_REV;
        encoderDir    = __HAL_TIM_IS_TIM_COUNTING_DOWN(&htim3);

        LCD_setCursor(0, 0);
        LCD_displayText("Ang:");
        LCD_displayFloat(rotationAngle);
        LCD_displayText(encoderDir ? " CCW" : " CW ");

        LCD_setCursor(1, 0);
        LCD_displayText("RPM:");
        LCD_displayFloat(rpm);

        HAL_Delay(100);
    }
    /* USER CODE END WHILE */
}
