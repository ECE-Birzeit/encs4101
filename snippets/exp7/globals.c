/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <LCD16x2_I2C.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PTD */
typedef enum
{
    HALF_STEP = 1,    /* move 1 row of stepSequence per step */
    FULL_STEP = 2     /* move 2 rows per step: only the rows with two coils on */
} StepMode;
/* USER CODE END PTD */

/* USER CODE BEGIN PD */
#define HALF_STEPS_PER_REV  4076      /* one turn of the output shaft: 64 half-steps x 63.68 gearbox */
#define TIMER_TICK_HZ       1000000   /* TIM4 counts at 1 MHz (PSC from Step 2)                      */
#define MIN_SPEED           16        /* steps per second: slower needs ARR > 65535                  */
#define MAX_SPEED           500       /* steps per second: faster and the 28BYJ-48 skips steps       */
/* USER CODE END PD */

/* USER CODE BEGIN PV */
/* The half-step sequence. Rows 1, 3, 5 and 7 (two coils on) on their own are the full-step sequence. */
const uint8_t stepSequence[8][4] = {
    /* IN1 IN2 IN3 IN4 */
    {   1,  0,  0,  0 },    /* 0 */
    {   1,  1,  0,  0 },    /* 1 */
    {   0,  1,  0,  0 },    /* 2 */
    {   0,  1,  1,  0 },    /* 3 */
    {   0,  0,  1,  0 },    /* 4 */
    {   0,  0,  1,  1 },    /* 5 */
    {   0,  0,  0,  1 },    /* 6 */
    {   1,  0,  0,  1 },    /* 7 */
};
const uint8_t coilsOff[4] = { 0, 0, 0, 0 };

volatile int32_t  stepsRemaining = 0;    /* steps left in the current move; TIM4 counts it down */
volatile int32_t  position = 0;          /* half-steps since reset, + forward and - reverse     */
volatile uint8_t  stepIndex = 1;         /* row of stepSequence the motor is on now             */
volatile int8_t   stepDir = 1;           /* +1 forward, -1 reverse                              */
volatile StepMode stepMode = FULL_STEP;
/* USER CODE END PV */

/* USER CODE BEGIN PFP */
void Stepper_SetPins(const uint8_t pins[4]);
void Stepper_SetSpeed(uint32_t stepsPerSec);
void Stepper_Move(int32_t steps, StepMode mode, uint32_t stepsPerSec);
void Stepper_MoveByDegree(float degrees, StepMode mode, uint32_t stepsPerSec);
void Stepper_WaitUntilDone(void);
void LCD_showStatus(void);
void LCD_displayFloat(float value);
/* USER CODE END PFP */
