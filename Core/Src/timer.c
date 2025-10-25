/*
 * timer.c
 *
 *  Created on: Jul 19, 2024
 *      Author: NBK
 */
/**************************************************************************************/
/*------------------------------Includes----------------------------------------------*/
/**************************************************************************************/

#include "screen.h"
#include "timer.h"
#include "machine.h"
#include "uart.h"

/**************************************************************************************/
/*------------------------------Macros------------------------------------------------*/
/**************************************************************************************/

#define MSECOND	1
#define SECOND	(MSECOND*1000)
#define MINUTE	(60*SECOND)

/**************************************************************************************/
/*------------------------------Global Variables--------------------------------------*/
/**************************************************************************************/

/* Screensaver, Time and PWM timer */
extern TIM_HandleTypeDef htim7;
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim3;

/**************************************************************************************/
/*------------------------------Variables---------------------------------------------*/
/**************************************************************************************/

/* Screen saver variables */
extern uint32_t screenSaverTime;
extern uint8_t screenSaverStatus;
extern uint8_t lastPage;

/* RTC time variables */
uint32_t onScreenTime = 0;

/* Reference time */
uint32_t currentTime = 0;

/**************************************************************************************/
/*------------------------------Function Implementations------------------------------*/
/**************************************************************************************/

void startTimers(void) {

	// start timer7, it is for checking internal stuff; time on screen, screensaver etc
	if (HAL_TIM_Base_Start_IT(&htim7) != HAL_OK) {
		Error_Handler();
	}

	// start timer3, it is for reading ADC1, it is triggering adc to read
	if (HAL_TIM_Base_Start(&htim3) != HAL_OK) {
		Error_Handler();
	}
}

void stopTimers(void) {
	// TODO: write appropriate stopTimers functions
}

void startPWM(void) {

	// start PWM-timer
	if (HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3) != HAL_OK) {
		Error_Handler();
	}
}

void stopPWM(void) {
	// TODO: write appropriate stopPWM functions
}

void set_duty_cycle(uint32_t Channel, uint16_t Pulse) {
	__HAL_TIM_SET_COMPARE(&htim1, Channel, Pulse);
}

void ScreenSaverReset(void) {
	screenSaverTime = HAL_GetTick();
	screenSaverStatus = 0;
}

/**
* @brief	Screen saver, time update and toggle led control timer.
* @note	It updates time and data on the screen here. Also, It checks the screen saver
*			time and toggle led for showing the mcu is running.
* @param	htim: It is TIM handle.
* @retval	None.
*/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	// DO NOT CHANGE THIS FUNCTION UNLESS YOU KNOW WHAT YOU ARE DOING!!!

	if (htim->Instance == TIM7) {

		// see if the mcu is running
		HAL_GPIO_TogglePin(LED4_GPIO_Port, LED4_Pin);

		// this variable is for see which task needs to be done
		currentTime = HAL_GetTick();

		// update time&date on screen
		if ((currentTime - onScreenTime) >= (1 * MINUTE)) {

			// update on screen time
			update_time_date();

			// update old time
			onScreenTime = currentTime;
		}

		// scrensaver logic
		if (!screenSaverStatus && ((currentTime - screenSaverTime) >= (5 * MINUTE))) {
			get_page();
		}
	}
}
