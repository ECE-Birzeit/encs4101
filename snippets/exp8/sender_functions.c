/* USER CODE BEGIN 4 */
/* Count debounced presses of the user button, as in Experiment 1. */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BluePushButton_Pin)
    {
        uint32_t now = HAL_GetTick();

        if (now - lastPressTick > DEBOUNCE_MS)
        {
            pressCount++;
            lastPressTick = now;
        }
    }
}

/* Send the count as text, one line per value: 12 goes out as the
   three bytes '1', '2' and '\n'. */
void UART_SendCount(uint32_t count)
{
    char text[12];
    int length = snprintf(text, sizeof text, "%lu\n", (unsigned long)count);

    HAL_UART_Transmit(&huart6, (uint8_t *)text, length, 100);
}
/* USER CODE END 4 */
