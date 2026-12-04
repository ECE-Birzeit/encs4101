/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PD */
#define DEBOUNCE_MS  150     /* ignore edges closer together than this */
/* USER CODE END PD */

/* USER CODE BEGIN PV */
volatile uint32_t pressCount = 0;    /* counted by the EXTI callback, read by main */
uint32_t lastPressTick = 0;          /* HAL_GetTick() at the last counted press    */
/* USER CODE END PV */

/* USER CODE BEGIN PFP */
void UART_SendCount(uint32_t count);
/* USER CODE END PFP */
