int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART6_UART_Init();

    /* USER CODE BEGIN 2 */
    LCD_init();
    LCD_clear();
    LCD_showStatus();

    HAL_UART_Receive_IT(&huart6, &rxByte, 1);       /* wait for the first byte */
    /* USER CODE END 2 */

    /* USER CODE BEGIN WHILE */
    uint32_t shownErrors = 0;

    while (1)
    {
        if (newCount || rxErrors != shownErrors)
        {
            newCount = 0;
            shownErrors = rxErrors;
            LCD_showStatus();
        }
    }
    /* USER CODE END WHILE */
}
