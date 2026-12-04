int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART6_UART_Init();

    /* USER CODE BEGIN 2 */
    uint32_t sentCount = 0;
    UART_SendCount(sentCount);              /* B shows 0 straight away */
    /* USER CODE END 2 */

    /* USER CODE BEGIN WHILE */
    while (1)
    {
        uint32_t count = pressCount;        /* read the volatile once */

        if (count != sentCount)             /* send only when it changed */
        {
            UART_SendCount(count);
            sentCount = count;
        }
    }
    /* USER CODE END WHILE */
}
