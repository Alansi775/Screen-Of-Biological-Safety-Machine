/*
 * uart.h
 *
 *  Created on: Jul 30, 2024
 *      Author: NBK
 */

#ifndef INC_UART_H_
#define INC_UART_H_

#include "machine.h"

uint8_t startScreenUart(void);
void flush_RX_frame_buffer(void);

#endif /* INC_UART_H_ */
