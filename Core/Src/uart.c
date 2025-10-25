/*
 * uart.c
 *
 *  Created on: Jul 19, 2024
 *      Author: NBK
 */
/**************************************************************************************/
/*------------------------------Includes----------------------------------------------*/
/**************************************************************************************/
#include "uart.h"

/**************************************************************************************/
/*------------------------------Global Variables--------------------------------------*/
/**************************************************************************************/
/* External UART Variables*/
extern UART_HandleTypeDef huart5;
extern FrameTypeDef frameRX;

/**************************************************************************************/
/*------------------------------Variables---------------------------------------------*/
/**************************************************************************************/
/* Received frame buffer variables & uart interrupt variables */
uint8_t *dataRX = (uint8_t*) &frameRX;
uint8_t isFrameReceived = 0;
uint8_t isMessageOK = 0;
uint8_t indexRX = 0;

/**************************************************************************************/
/*------------------------------Function Implementations------------------------------*/
/**************************************************************************************/
/**
 * @brief  This function initialise the screen UART interrupt.
 * @note   It needs to be called for starting get data from the screen.
 * @param  None.
 * @retval None.
 */
uint8_t startScreenUart(void) {
	return HAL_UART_Receive_IT(&huart5, &dataRX[indexRX], 1);
}
/**
 * @brief  This function flushes the uart callback variables.
 * @note   It flushes the variable when incoming frame is processed.
 * @param  None.
 * @retval None.
 */
void flush_RX_frame_buffer(void) {
	isFrameReceived = 0;
	memset(dataRX, 0, RX_BUFF_SIZE);
	indexRX = 0;
}
/**
 * @brief  Screen Uart receive handle function.
 * @note   It hanles the incoming data from screen byte byte.
 * 		When it receives full frame from screen, it makes
 * 		cmdRcv flag 1. Later, the frame processed in the
 * 		CmdProcess() function.
 * @param  huart: It is USART handle.
 * @retval None.
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {

	// DO NOT CHANGE THIS FUNCTION UNLESS YOU KNOW WHAT YOU ARE DOING!!!
	if (huart->Instance == UART5) {
		static uint8_t flag = 0;
		uint8_t setLenghtBuff = 1;
		uint8_t receivedByte = dataRX[indexRX];

		// Handle buffer wrap-around
		if (indexRX >= RX_BUFF_SIZE) {
			indexRX = 0;
		}
		if ((FRAME_H1 == receivedByte) && (0 == flag)) {
			flag = 1;
		} else if ((FRAME_H2 == receivedByte) && (1 == flag)) {
			flag = 2;
		} else if (2 == flag) {
			flag = 3;
			if (receivedByte != 0) {
				setLenghtBuff = receivedByte;
			} else {
				isFrameReceived = 1;
				indexRX = -1;
				flag = 0;
			}
		} else if (3 == flag) {
			isFrameReceived = 1;
			indexRX = -1;
			flag = 0;
		} else {
			flag = 0;
			indexRX = -1;
			isFrameReceived = 0;
			memset(dataRX, 0, RX_BUFF_SIZE);
		}
		if (HAL_UART_Receive_IT(&huart5, &dataRX[++indexRX], setLenghtBuff)
				!= HAL_OK) {
			Error_Handler();
		}
	}
}
