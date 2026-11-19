/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <LCD16x2_I2C.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PD */
#define COUNTS_PER_REV   60      /* TIM3 counts for one full turn of the knob: measure yours (Step 7) */
#define SPEED_PERIOD_S   0.1f    /* TIM2 period: how often the speed is worked out, in seconds         */
/* USER CODE END PD */

/* USER CODE BEGIN PV */
volatile int32_t encoderPosition = 0;  /* counts since reset, + one way and - the other; written by TIM2 */
volatile float   rpm = 0;              /* speed over the last TIM2 period, in revolutions per minute     */
float            rotationAngle;        /* encoderPosition in degrees, worked out in the main loop        */
uint8_t          encoderDir;           /* DIR bit of TIM3: 0 counting up, 1 counting down                */
/* USER CODE END PV */

/* USER CODE BEGIN PFP */
void LCD_displayFloat(float value);
/* USER CODE END PFP */
