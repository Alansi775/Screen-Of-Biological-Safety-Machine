/*
 * screen_io.c
 *
 *  Created on: Jun 14, 2024
 *      Author: NBK
 */
/**************************************************************************************/
/*------------------------------Includes----------------------------------------------*/
/**************************************************************************************/

#include "screen.h"
#include "machine.h"
#include "uart.h"

/**************************************************************************************/
/*------------------------------Global Variables--------------------------------------*/
/**************************************************************************************/

extern RTC_HandleTypeDef hrtc;
extern UART_HandleTypeDef huart5;
extern uint8_t isFrameReceived;
extern machineTypeDef machineData;

/**************************************************************************************/
/*------------------------------Variables---------------------------------------------*/
/**************************************************************************************/

/* Screen saver variables */
uint32_t screenSaverTime = 0;
uint8_t screenSaverStatus = 0;
uint8_t lastPage = 0;

/* Screen received frame variables */
FrameTypeDef frameRX = { 0 };

/* RTC time variables */
RTC_TimeTypeDef onScreenRTCTime = { 0 };
RTC_DateTypeDef onScreenRTCDate = { 0 };

/* Transmit frame buffer variable */
uint8_t scrnTxBuff[TX_BUFF_SIZE] = { FRAME_H1, FRAME_H2 };

/* Other variables */

/**************************************************************************************/
/*------------------------------Private Function Prototypes---------------------------*/
/**************************************************************************************/
static ScreenStatusTypeDef set_progress_bar(uint8_t);
static ScreenStatusTypeDef set_time(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t);
static ScreenStatusTypeDef reset_screen();

/**************************************************************************************/
/*------------------------------Function Implementations------------------------------*/
/**************************************************************************************/

/**
* @brief	Screen init function. It reset the screen.
* @note		It sets up the uart interrupt. It resets the screen and start fresh.
* 			Shows the progressbar here. Also, it checks the wifi and server connection.
* 			Also, flush the uart callback func variables.
* @param	None.
* @retval	Function returns the status of init func.
*/
ScreenStatusTypeDef start_screen(void) {

	// TODO: remove all unnecessary, make more comprehensible
	uint8_t ret = 0;
	if (startScreenUart() == HAL_OK) {
		ret = SCREEN_OK;
	} else {
		ret = SCREEN_ERROR;
	}
	ret = reset_screen();
	HAL_Delay(2000);
	ret = set_progress_bar(10);
	//beepHMI();
	ret = set_page(1);
	if (machineData.settings.wifi.isConnect == 0) {
		uint8_t temp[] = { 0x00, 0x01 };
		ret = send_to_Vp_and_Sp(CMD_WRITE, WIFI_ICN_VP_ADDR, temp, sizeof(temp));
	}
	if (machineData.settings.server.isConnect == 0) {
		uint8_t temp[] = { 0x00, 0x01 };
		ret = send_to_Vp_and_Sp(CMD_WRITE, SERVER_ICN_VP_ADDR, temp, sizeof(temp));
	}
	ret = update_time_date();
	flush_RX_frame_buffer();
	return ret;
}

/**
* @brief	It deinits the screen uart.
* @note		None.
* @param	None.
* @retval	Function returns the status of func.
*/
ScreenStatusTypeDef stop_screen(void) {
	if ((HAL_UART_DeInit(&huart5)) == HAL_OK) {
		return SCREEN_OK;
	}
	return SCREEN_ERROR;
}

/**
* @brief	Sends screen command frame via uart.
* @note		The frame is already created. It sends that frame with length.
* @param	sBuff: It is pointer that shows frame array.
* @param	len: It is length of the frame.
* @retval	Function returns the status of func.
*/
ScreenStatusTypeDef screen_send_IO(uint8_t *sBuff, uint32_t len) {
	if ((HAL_UART_Transmit(&huart5, (uint8_t*) sBuff, len, SCRN_RX_TIMEOUT)) == HAL_OK) {
		return SCREEN_OK;
	}
	return SCREEN_ERROR;
}

/**
* @brief	This function set page on the screen
* @note		It change the page on the screen.
* @param	page: This is the page number that will be sent.
* @retval	Function returns the status of func.
*/
ScreenStatusTypeDef set_page(uint8_t page) {
	uint8_t frame[] = { FRAME_H1, FRAME_H2, 0x07, CMD_WRITE, 0x00, 0x84, 0x5A, 0x01, 0x00, page };
	return screen_send_IO(frame, sizeof(frame));
}

ScreenStatusTypeDef get_page(void) {
	// TODO: write function to get which page is on
	// 5a a5 04 83 00 14 01
	uint8_t temp[] = {0x01};
	return send_to_Vp_and_Sp(CMD_READ, 0x0014, temp, 1);
}

ScreenStatusTypeDef receive_data_from_VP(uint16_t address, char *data, uint8_t length, uint32_t timeOut) {

	flush_RX_frame_buffer();

	// extract the high byte & low byte, create frame and calculate the data length; 3 is (address byte + cmd byte)
	uint8_t frame[TX_BUFF_SIZE] = { FRAME_H1, FRAME_H2, 0x04, CMD_READ, ((address >> 8) & 0xFF), (address & 0xFF), ceil(length / 2) };
	screen_send_IO(frame, 0x07);

	// wait for frame to be received
	uint32_t oldTime = HAL_GetTick();
	uint32_t currentTime = 0;
	while (!isFrameReceived) {
		currentTime = HAL_GetTick();
		if ((currentTime - oldTime) > timeOut) {
			return SCREEN_TIMEOUT;
		}
	}

	// copy received values into data variable
	data_copy(data, frameRX.dataBytes, length);

	flush_RX_frame_buffer();

	// frame length is (headers + data length)
	return SCREEN_OK;
}

ScreenStatusTypeDef send_to_Vp_and_Sp(uint8_t command, uint16_t address, uint8_t *data,	uint8_t length) {

	// check for overflow, plus 1 is for allow 0xFF and 0xFF character to be added send frame
	if (length > (MAX_TEXT_SIZE + 1)) {
		return SCREEN_ERROR;
	}

	// extract the high byte & low byte, create frame and calculate the data length;
	// 3 is (address byte + cmd byte)
	uint8_t frame[TX_BUFF_SIZE] = { FRAME_H1, FRAME_H2, (length + 3), command,
									((address >> 8) & 0xFF), (address & 0xFF) };

	// put data in frame
	for (int i = 0; i < length; i++) {
		frame[6 + i] = (uint8_t) data[i];
	}

	// frame length is (headers + data length)
	return screen_send_IO(frame, (length + 6));
}

ScreenStatusTypeDef mask_pass_input(uint16_t address, uint8_t lenght) {

	// Mask the password input
	char temp[MAX_TEXT_SIZE];
	for (int i = 0; i < lenght; i++) {
		temp[i] = '*';
	}
	return set_text_input(address, temp, lenght);
}

ScreenStatusTypeDef set_progress_bar(uint8_t progress) {
	uint8_t frame[] = { FRAME_H1, FRAME_H2, 0x05, CMD_WRITE, 0x10, 0x00, 0x00, progress };
	return screen_send_IO(frame, sizeof(frame));
}

ScreenStatusTypeDef beep_HMI(void) {
	uint8_t frame[] = { FRAME_H1, FRAME_H2, 0x05, CMD_WRITE, 0x00, 0xA0, 0x00, 0x1F };
	return screen_send_IO(frame, sizeof(frame));
}

static ScreenStatusTypeDef set_time(uint8_t year,uint8_t month, uint8_t day, uint8_t weekday, uint8_t hour, uint8_t minute, uint8_t second) {
	uint8_t frame[] = { FRAME_H1, FRAME_H2, 0x0B, CMD_WRITE, 0x00, 0x10, year, month, day, weekday, hour, minute, second, 0x00 };
	return screen_send_IO(frame, sizeof(frame));
}

static ScreenStatusTypeDef reset_screen() {

//	// screen reset frame
//	uint8_t frame[] = {FRAME_H1, FRAME_H2, 0x07, CMD_WRITE, 0x00, 0x04, 0x55, 0xaa, FRAME_H1, FRAME_H2};
//	return screen_send_IO(frame, sizeof(frame));
	return 0;
}

ScreenStatusTypeDef set_text_input(uint16_t address, char *data, uint8_t length) {

	// create buffer with extra 2 more byte for 0xFF which is end of string
	uint8_t TXBuffer[MAX_TEXT_SIZE + 1];
	for (int i = 0; i < length; i++) {
		TXBuffer[i] = data[i];
	}
	TXBuffer[length++] = 0xFF;
	TXBuffer[length++] = 0xFF;
	return send_to_Vp_and_Sp(CMD_WRITE, address, (uint8_t*) TXBuffer, length);
}

/**
* @brief	This function handle the logout process.
* @note		It clear the login status, clear the user info.
* @param	None.
* @retval	Function returns the status of func.
*/
ScreenStatusTypeDef logout_and_flush(void) {

	beep_HMI();
	machineData.login.isLogin = 0;
	if (set_text_input(USER_NAME_VP_ADDR, "", 0)) {
		return SCREEN_ERROR;
	}
	if (set_text_input(USER_PASS_VP_ADDR, "", 0)) {
		return SCREEN_ERROR;
	}
	machineData.login.staLoginPass = 0;
	machineData.login.staLoginName = 0;
	memset(machineData.login.name, '\0', sizeof(machineData.login.name));
	memset(machineData.login.pass, '\0', sizeof(machineData.login.pass));
	return SCREEN_OK;
}

/**
* @brief	This function updates time on the screen
* @note		It change the time on the screen.
* @param	None.
* @retval	Function returns the status of func.
*/
ScreenStatusTypeDef update_time_date(void) {

	// get the RTC current Time
	if (HAL_RTC_GetTime(&hrtc, &onScreenRTCTime, RTC_FORMAT_BIN) != HAL_OK) {

		// time get Error
		return SCREEN_ERROR;
	}

	// get the RTC current Date
	if (HAL_RTC_GetDate(&hrtc, &onScreenRTCDate, RTC_FORMAT_BIN) != HAL_OK) {

		// Date get Error
		return SCREEN_ERROR;
	}

	// display time and date (for example purposes)
	set_time(onScreenRTCDate.Year,
			onScreenRTCDate.Month,
			onScreenRTCDate.Date,
			onScreenRTCDate.WeekDay,
			onScreenRTCTime.Hours,
			onScreenRTCTime.Minutes,
			onScreenRTCTime.Seconds);

	return SCREEN_OK;
}

/**
* @brief	This function sets the user info on the user page.
* @note		It change the user info. Those info wil be received from server.
* @param	None.
* @retval	Function returns the status of func.
*/
ScreenStatusTypeDef set_user_info(void) {

	// set new text to screen memory
	if (set_text_input(NAME_VP_ADDR, machineData.user.nameSurname, strlen(machineData.user.nameSurname))) {
		return SCREEN_ERROR;
	}
	if (set_text_input(LAST_ACCS_VP_ADDR, machineData.user.lastAccess, strlen(machineData.user.lastAccess))) {
		return SCREEN_ERROR;
	}
	if (set_text_input(TOTAL_USG_VP_ADDR, machineData.user.totalUsage, strlen(machineData.user.totalUsage))) {
		return SCREEN_ERROR;
	}
	if (set_text_input(RSRVD_TIME_VP_ADDR, machineData.user.reservedTime, strlen(machineData.user.reservedTime))) {
		return SCREEN_ERROR;
	}
	return SCREEN_OK;
}

/**
* @brief	This function sets the server info on the server page.
* @note		It change the server info. Those info wil be changed by user.
* @param	None.
* @retval	Function returns the status of func.
*/
ScreenStatusTypeDef set_server_info(void) {

	// set new text to screen memory
	if (set_text_input(SERVER_IP_VP_ADDR, machineData.settings.server.ip, strlen(machineData.settings.server.ip))) {
		return SCREEN_ERROR;
	}
	if (set_text_input(SERVER_PORT_VP_ADDR, machineData.settings.server.port, strlen(machineData.settings.server.port))) {
		return SCREEN_ERROR;
	}
	if (set_text_input(DB_NAME_VP_ADDR,
			machineData.settings.server.databaseName, strlen(machineData.settings.server.databaseName))) {
		return SCREEN_ERROR;
	}
	if (set_text_input(DB_PASS_VP_ADDR,
			machineData.settings.server.databasePass, strlen(machineData.settings.server.databasePass))) {
		return SCREEN_ERROR;
	}
	return SCREEN_OK;
}

ScreenStatusTypeDef data_copy(char* volatile destination, const char* volatile source, const int maxlen){

	// check for maksimum length
	if (maxlen <= 0){
		return SCREEN_ERROR;

		// check first two character for end of string in 0xFF format
	}else if((source[0] == (char)0xFF) && (source[1] == (char)0xFF)){
		return SCREEN_ERROR;

		// check first character for end of string (null character)
	}else if(source[0] == '\0'){
		return SCREEN_ERROR;
	}

	// start copy character by character
	int i = 0;
	do{

		// if it finds 0xFF change it to null character an return 0 otherwise continue copying
		if((source[i] == (char)0xFF) && (source[i+1] == (char)0xFF)){
			if (MAX_TEXT_SIZE > i ){
				memset((&destination[i]), '\0', (maxlen - i));
				return SCREEN_OK;
			}

			// put null character to end of the string
			destination[i] = '\0';
			return SCREEN_OK;
		}else{
			destination[i] = source[i];
		}
	}while((++i)< maxlen);

	// put null character to end of the string
	destination[i] = '\0';
	return SCREEN_OK;
}
