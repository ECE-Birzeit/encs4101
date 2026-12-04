/* USER CODE BEGIN 4 */
/* Runs once for every byte, because HAL_UART_Receive_IT asks for 1 byte at a time. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART6)
    {
        if (rxByte == '\n')                         /* end of a line: use it */
        {
            if (rxLength > 0 && !lineBad)
            {
                rxLine[rxLength] = '\0';
                receivedCount = strtoul(rxLine, NULL, 10);
                newCount = 1;
            }
            rxLength = 0;
            lineBad = 0;
        }
        else if (rxByte >= '0' && rxByte <= '9' && rxLength < LINE_MAX - 1)
        {
            rxLine[rxLength++] = rxByte;            /* one more digit */
        }
        else
        {
            lineBad = 1;                            /* not a digit, or too long */
        }

        HAL_UART_Receive_IT(&huart6, &rxByte, 1);   /* ask for the next byte */
    }
}

/* A framing, noise or overrun error. An overrun stops the reception, so start it again. */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART6)
    {
        rxErrors++;
        lineBad = 1;                                /* this line is damaged */
        HAL_UART_Receive_IT(&huart6, &rxByte, 1);
    }
}

/* Line 1: the count. Line 2: how many bytes arrived damaged. */
void LCD_showStatus(void)
{
    char text[17];

    LCD_setCursor(0, 0);
    snprintf(text, sizeof text, "Count: %-9lu", (unsigned long)receivedCount);
    LCD_displayText(text);

    LCD_setCursor(1, 0);
    snprintf(text, sizeof text, "Errors: %-8lu", (unsigned long)rxErrors);
    LCD_displayText(text);
}
/* USER CODE END 4 */
