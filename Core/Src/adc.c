/*
 * adc.c
 *
 *  Created on: Jul 26, 2024
 *      Author: NBK
 */
/**************************************************************************************/
/*------------------------------Includes----------------------------------------------*/
/**************************************************************************************/
#include "adc.h"

/**************************************************************************************/
/*------------------------------Global Variables--------------------------------------*/
/**************************************************************************************/
/* External ADC variables */
extern ADC_HandleTypeDef hadc1;
extern DMA_HandleTypeDef hdma_adc1;

/**************************************************************************************/
/*------------------------------Variables---------------------------------------------*/
/**************************************************************************************/
/* Sensor buffer */
uint32_t sensorBuffer[SAMPLE_NUM] = { 0 };
uint32_t avgValue = 0;

/**************************************************************************************/
/*------------------------------Function Implementations------------------------------*/
/**************************************************************************************/
void startAdc(void) {

	// start ADC1 with DMA
	if (HAL_ADC_Start_DMA(&hadc1, sensorBuffer, SAMPLE_NUM) != HAL_OK) {
		Error_Handler();
	}
}
void stopAdc(void) {

	// stop the ADC1 with DMA
	if (HAL_ADC_Stop_DMA(&hadc1) != HAL_OK) {
		Error_Handler();
	}
}
void FilterAdc(void) {
	// TODO: if needed, there will be some digital filter.
}
uint32_t Map(uint32_t x) {

	// mapping factor, it is for 12bit and 10^3 = 4095
	// return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min
	// return (x - 0) * (4095 - 0) / (47999 - 0) + 0
	x = (x * 8531) / 1000;
	return x; // for test purpose
}
//void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc){
//
//  HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET);
//}
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {

	// TODO: when testing with actual sensor, these code needs to be rewritten

	// temp variable
	uint32_t temp = 0;

	// check which adc is callback from hadc1
	if (hadc->Instance == ADC1) {
		//HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);
		HAL_GPIO_TogglePin(LED3_GPIO_Port, LED3_Pin);
		// get the rest of the values

		for (uint8_t i = 0; i < SAMPLE_NUM; i++) {
			temp += sensorBuffer[i];
		}
		avgValue = temp / SAMPLE_NUM;
	}
}
