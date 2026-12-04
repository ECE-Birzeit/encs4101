/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdlib.h>
#include <LCD16x2_I2C.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PD */
#define LINE_MAX  12         /* up to 10 digits, the '\n' and the '\0' */
/* USER CODE END PD */

/* USER CODE BEGIN PV */
uint8_t rxByte;                        /* HAL_UART_Receive_IT puts each byte here */
char    rxLine[LINE_MAX];              /* the digits of the line so far           */
uint8_t rxLength = 0;
uint8_t lineBad = 0;                   /* 1: this line had a wrong byte, drop it  */

volatile uint32_t receivedCount = 0;   /* the last complete value                 */
volatile uint8_t  newCount = 0;        /* 1: receivedCount changed, update the LCD */
volatile uint32_t rxErrors = 0;        /* framing, noise and overrun errors       */
/* USER CODE END PV */

/* USER CODE BEGIN PFP */
void LCD_showStatus(void);
/* USER CODE END PFP */
