/**
 * @file machine.c
 * @brief this file handles the core functionalities of the machine, including communication with
 *        sensors, screen, and user data processing. It coordinates the interactions between
 *        different components of the system such as UART, ADC, and NOR flash memory.
 * @date July 3, 2024
 * @author: NBK
 */

/**************************************************************************************/
/*------------------------------Includes----------------------------------------------*/
/**************************************************************************************/
/**
* @brief	Include necessary header files for machine operation.
* @include	machine.h	Main header file for machine related definitions.
* @include	uart.h		Handles UART communication with external devices ( DWIN HMI )screen.
* @include	screen.h	Manages interactions with the DWIN screen.
* @include	normem.h	Provides functions for NOR flash memory operations.
* @include	timer.h		Handles timing operations, used for PWM control and delays.
* @include	adc.h		Manages Analog to Digital Conversions for sensor data.
*/
#include "machine.h"
#include "uart.h"
#include "screen.h"
#include "normem.h"
#include "timer.h"
#include "adc.h"

/**************************************************************************************/
/*------------------------------Macros------------------------------------------------*/
/**************************************************************************************/

/**
 * @brief	Combines two bytes into a 16-bit value.
 * @param	high_byte: The high byte.
 * @param	low_byte: The low byte.
 * @return	Combined 16_bit value.
 */
#define MERGE(high_byte, low_byte)	(((uint16_t)(high_byte) << 8) | (uint16_t)(low_byte))

/**
* @brief	Defines base addresses and data lengths for NOR flash memory operations.
* NOR_BASE_ADDR		The base address of the NOR flash memory.
* NOR_HEADER_ADDR	The start address of the header (64 bytes ).
* NOR_DATA_ADDR		The start address of the data section.
* NOR_DATA_LEN		The length of data to be stored in NOR flash memory.
*/
#define NOR_BASE_ADDR		0x1000
#define NOR_HEADER_ADDR		NOR_BASE_ADDR			 // header start address, 64 byte
#define NOR_DATA_ADDR		(NOR_HEADER_ADDR + 0x40) // data start address
#define NOR_DATA_LEN		0x14

/**************************************************************************************/
/*------------------------------Global Variables--------------------------------------*/
/**************************************************************************************/

/**
* @brief	Variables used for screen management.
* @var		frameRx: Stores the current frame received from the screen.
* @var		isFrameRecived: Flag indicating whether a frame has been received.
* @var		lastPage: Stores the ID of the last page displayed on the screen.
* @var		screenSaverStatus: Indicates the current status of the screen saver.
*/
extern FrameTypeDef frameRX;
extern volatile uint8_t isFrameReceived;
extern uint8_t lastPage;
extern uint8_t screenSaverStatus;

/**************************************************************************************/
/*------------------------------Variables---------------------------------------------*/
/**************************************************************************************/

/**
* @brief	Machine data buffer for storing current machine state.
*/
machineTypeDef machineData = { 0 };

/**
* @brief	Sensor related variables for handling average value and PWM control.
* @var		avgValue: Stores the average sensor vlaue.
* @var		pwmVlaue: Controls the PWM output based on sensor data.
*/
extern uint32_t avgValue;
uint32_t pwmValue = 0;

/**
* @brief	User data buffer for storing registered user information.
*			    The user data includes usernames and passwords stored at specific NOR flash addresses.
*			    The array supports up to REG_USER_NUM users, with hardcoded NOR flash addresses for each.
*/
userTypeDef regUser[REG_USER_NUM] = {
		{.nameAddr = USER1_NAME_VP_ADDR,
		 .passAddr = USER1_PASS_VP_ADDR,
		 .norNameAddr = (NOR_DATA_ADDR + (0*NOR_DATA_LEN)), // Hard coded NORFLASH address for user1
		 .norPassAddr = (NOR_DATA_ADDR + (1*NOR_DATA_LEN)), // Hard coded NORFLASH address for user1
		 .uname = {0},
		 .pass = {0}
		},
		{.nameAddr = USER2_NAME_VP_ADDR,
		 .passAddr = USER2_PASS_VP_ADDR,
		 .norNameAddr = (NOR_DATA_ADDR + (2*NOR_DATA_LEN)), // Hard coded NORFLASH address for user2
		 .norPassAddr = (NOR_DATA_ADDR + (3*NOR_DATA_LEN)), // Hard coded NORFLASH address for user2
		 .uname = {0},
		 .pass = {0}
		},
		{.nameAddr = USER3_NAME_VP_ADDR,
		 .passAddr = USER3_PASS_VP_ADDR,
		 .norNameAddr = (NOR_DATA_ADDR + (4*NOR_DATA_LEN)), // Hard coded NORFLASH address for user3
		 .norPassAddr = (NOR_DATA_ADDR + (5*NOR_DATA_LEN)), // Hard coded NORFLASH address for user3
		 .uname = {0},
		 .pass = {0}
		},
		{.nameAddr = USER4_NAME_VP_ADDR,
		 .passAddr = USER4_PASS_VP_ADDR,
		 .norNameAddr = (NOR_DATA_ADDR + (6*NOR_DATA_LEN)), // Hard coded NORFLASH address for user4
		 .norPassAddr = (NOR_DATA_ADDR + (7*NOR_DATA_LEN)), // Hard coded NORFLASH address for user4
		 .uname = {0},
		 .pass = {0}
		},
		{.nameAddr = USER5_NAME_VP_ADDR,
		 .passAddr = USER5_PASS_VP_ADDR,
		 .norNameAddr = (NOR_DATA_ADDR + (8*NOR_DATA_LEN)), // Hard coded NORFLASH address for user5
		 .norPassAddr = (NOR_DATA_ADDR + (9*NOR_DATA_LEN)), // Hard coded NORFLASH address for user5
		 .uname = {0},
		 .pass = {0}
		}};

/**************************************************************************************/
/*------------------------------Function Implementations------------------------------*/
/**************************************************************************************/

/**
* @brief	Initializes and starts the machine by setting up the screen, ADC, timers, and PWM.
*/
void start_machine(void) {

	start_screen();
	ReadDataFromScrn();
	startAdc();
	startTimers();
	startPWM();
	//current_machine.
}

/**
* @breif	Controls the fan operation based on the machine's logic.
* @note		This function is currently a placeholder and needs the actual fan control algorithm implemented.
*/
void process_fan_control(void) {

	// TODO: fan control algorithm will be here

}

/**
* @breif	Resets the machine to its initial state.
* @note		This function is currently a placeholder and needs the reset logic implemented.
*/
void reset_machine(void) {

	// TODO: machine reset process

}

/**
* @brief	Sets user data including name, last access time, total usage, and reservation details.
* @param	nameSurname: The full name of user.
* @param	lastAcess: The last access time of the user.
* @param	totalUsage: The total usage time of the machine by the user.
* @param	reservation: The reserved time slot for the user.
* @return	if the data was successfully set and displayed on the screen returns 1, 0 otherwise.
*/
uint8_t set_machine_user_data(char *nameSurname, char *lastAccess, char *totalUsage, char *reservation) {

	// set local variables
//	strcpy(machineData.user.nameSurname, nameSurname);
//	strcpy(machineData.user.lastAccess, lastAccess);
//	strcpy(machineData.user.totalUsage, totalUsage);
//	strcpy(machineData.user.reservedTime, reservation);
	data_copy(machineData.user.nameSurname, nameSurname, MAX_TEXT_SIZE);
	data_copy(machineData.user.lastAccess, lastAccess, MAX_TEXT_SIZE);
	data_copy(machineData.user.totalUsage, totalUsage, MAX_TEXT_SIZE);
	data_copy(machineData.user.reservedTime, reservation, MAX_TEXT_SIZE);


	// update on screen user info
	if (set_user_info()) {
		return 1;
	}
	return 0;
}

/**
* @brief	Sets the machines's server information including IP, port, database name, and password.
* @param	serverIp: The IP address of the server.
* @param	port: The port number for the server connection.
* @param	databaseName: The name of the database to connect to.
* @param	databasePass: The password for accessing the database.
* @return	if the data was successfully set and displayed on the screen returns 1, 0 otherwise.
*/
uint8_t set_machine_server_info_data(char *serverIp, char *port, char *databaseName, char *databasePass) {

	// set local variables
//	strcpy(machineData.settings.server.ip, serverIp);
//	strcpy(machineData.settings.server.port, port);
//	strcpy(machineData.settings.server.databaseName, databaseName);
//	strcpy(machineData.settings.server.databasePass, databasePass);
    data_copy(machineData.settings.server.ip, serverIp, (IP_MAX_SIZE - 1));
    data_copy(machineData.settings.server.port, port, (PORT_MAX_SIZE - 1));
    data_copy(machineData.settings.server.databaseName, databaseName, MAX_TEXT_SIZE);
    data_copy(machineData.settings.server.databasePass, databasePass, MAX_TEXT_SIZE);

	// update on screen user info
	if (set_user_info()) {
		return 1;
	}
	return 0;
}

/**
* @brief	Handles the input of the username for the login process.
* @param	userNameData: The username data received from the user.
*/
static void user_name_func(char *userNameData) {

	// this for know it is being filled
	machineData.login.staLoginName = 1;

	// get user name & put it into local variable
	data_copy(machineData.login.name, userNameData, MAX_TEXT_SIZE);
}

/**
* @brief	Handles the input of the password for the login process.
* @param	userPassData:  The password data received from the user.
*/
static void user_pass_func(char *userPassData) {

	// this for know it is filled
	machineData.login.staLoginPass = 1;

	// get password & put it into local variable
	data_copy(machineData.login.pass, userPassData, MAX_TEXT_SIZE);

	// mask the password input
	mask_pass_input(USER_PASS_VP_ADDR, (strlen(machineData.login.pass)));
}

/**
* @brief	Handles the login button press event. Validates the username and password
*			entered by the user.If correct, logs in the user and proceeds to the next
*			page. If the credentials are incorrect, it flushes the login data and
*			shows an error message.
*/
static void login_btn_func(void) {

	// when login pressed, here; since we check both uname and pass we cannot
	// differentiate which one is wrong if one of the input is wrong
	// we need check separetly if we want to know which one is wrong
	if (machineData.login.staLoginName && machineData.login.staLoginPass) {
		for(int i = 0; i < REG_USER_NUM; i++){

			// traverse and check each user name and it's password
			if( (0 == strcmp(machineData.login.pass, regUser[i].pass)) && (0 == strcmp(machineData.login.name, regUser[i].uname)) ){
				set_page(2);
				machineData.login.isLogin = 1;
				return;
			}
		}

		// TODO: show on screen username not correct
		logout_and_flush();
	} else {

		// TODO: show on screen username not correct
		logout_and_flush();
	}
}

/**
* @brief	Handles the UV button press event.
*			Turns the UV light on or off based on the button state received from the screen.
* @param	uvBtnData: The data indicating the current state of the UV button.
*/
static void uv_btn_func(char *uvBtnData) {
	if (uvBtnData[1] == 0x01) {

		// save status to machineTypeDef variables
		machineData.uv = 1;

		// set the output
		HAL_GPIO_WritePin(MCU_OUT1_GPIO_Port, MCU_OUT1_Pin, GPIO_PIN_SET);
	} else if (uvBtnData[1] == 0x00) {

		// save status to machineTypeDef variables
		machineData.uv = 0;

		// set the output
		HAL_GPIO_WritePin(MCU_OUT1_GPIO_Port, MCU_OUT1_Pin, GPIO_PIN_RESET);
	}
}

/**
* @brief	Handles the LED button press event.
*			Turns the LED on or off based on the button state received from the screen.
* @param	ledBtnData: The data indicating the current state of the LED button.
*/
static void led_btn_func(char *ledBtnData) {
	if (ledBtnData[1] == 0x01) {

		// save status to machineTypeDef variables
		machineData.led = 1;

		// set the output
		HAL_GPIO_WritePin(MCU_OUT2_GPIO_Port, MCU_OUT2_Pin, GPIO_PIN_SET);
	} else if (ledBtnData[1] == 0x00) {

		// save status to machineTypeDef variables
		machineData.led = 0;

		// set the output
		HAL_GPIO_WritePin(MCU_OUT2_GPIO_Port, MCU_OUT2_Pin, GPIO_PIN_RESET);
	}
}

/**
* @brief	Handles the standby mode activation and deactivation.
*			Turns on or off the standby mode based on the state received from the screen,
*			and updates various machine parameters accordingly.
* @param	standbyData: The data indicating the current state of the standby mode.
*/
static void standby_func(char *standbyData) {
	if (standbyData[1] == 0x01) {
		HAL_GPIO_WritePin(MCU_OUT4_GPIO_Port, MCU_OUT4_Pin, GPIO_PIN_SET);

		// TODO: remove this block
		/************** For Test Purpose **************/
		uint8_t temp[] = { (HAL_GetTick() % 64), 0x00 };
		send_to_Vp_and_Sp(CMD_WRITE, FLOW_SLDR_VP_ADDR, temp, sizeof(temp));
		
		// 5a a5 05 82 31 0b 00 01 fan cycle
		temp[0] = 0x00;
		temp[1] = (HAL_GetTick() % 6);
		send_to_Vp_and_Sp(CMD_WRITE, FAN_SPEED_SP_ADDR, temp, sizeof(temp));
		/**********************************************/

	} else if (standbyData[1] == 0x00) {
		HAL_GPIO_WritePin(MCU_OUT4_GPIO_Port, MCU_OUT4_Pin, GPIO_PIN_RESET);
		uint8_t temp[] = { 0x64, 0x00 };
		send_to_Vp_and_Sp(CMD_WRITE, FLOW_SLDR_VP_ADDR, temp, sizeof(temp));
	}
}

/**
* @brief	Handles the mute button press event.
*			Toggles the mute status of the machine and updates the screen accordingly.
* @param	muteBtnData: The data indicating the current state of the mute button.
*/
static void mute_btn_func(char *muteBtnData) {
	if (muteBtnData[1] == 0x00) {

		// save status to machineTypeDef variables
		machineData.settings.beep = 0;

		// buzzer active
		uint8_t tempFrame[] = { FRAME_H1, FRAME_H2, 0x07, CMD_WRITE, 0x00, 0x80, 0x5A, 0x00, 0x00, 0x38 };
		screen_send_IO(tempFrame, sizeof(tempFrame));
	} else if (muteBtnData[1] == 0x01) {

		// save status to machineTypeDef variables
		machineData.settings.beep = 0;

		// buzzer deactive
		uint8_t tempFrame[] = { FRAME_H1, FRAME_H2, 0x07, CMD_WRITE, 0x00, 0x80, 0x5A, 0x00, 0x00, 0x30 };
		screen_send_IO(tempFrame, sizeof(tempFrame));
	}
}

/**
* @brief	Sets the Wi-Fi SSID.
* @param	wifiNameData: Pointer to the SSID string.
* @retval	None
*/
static void wifi_name_func(char *wifiNameData) {

	// this for know it is being filled
	machineData.settings.wifi.staSsid = 1;

	// get ssid & put it into local variable
	data_copy(machineData.settings.wifi.ssid, wifiNameData, MAX_TEXT_SIZE);

}

/**
* @brief	Sets the Wi-Fi password.
* @param	wifiPassData: Pointer to the password string.
* @retval	None
*/
static void wifi_pass_func(char *wifiPassData) {

	// this for know it is filled
	machineData.settings.wifi.staPass = 1;

	// get password & put it into local variable
	data_copy(machineData.settings.wifi.pass, wifiPassData, MAX_TEXT_SIZE);

	// Mask the password input
	mask_pass_input(WIFI_PASS_VP_ADDR, strlen(machineData.settings.wifi.pass));
}

/**
* @brief	Submits Wi-Fi credentials and attempts connection.
* @retval	None
*/
static void wifi_submit_func(void) {
	if (machineData.settings.wifi.staSsid) {
		if (machineData.settings.wifi.staPass) {
			set_page(4);
			machineData.settings.wifi.isConnect = 1;
			uint8_t temp[] = { 0x00, 0x00 };
			send_to_Vp_and_Sp(CMD_WRITE, WIFI_ICN_VP_ADDR, temp, sizeof(temp));
		} else {
			// TODO: show on screen password not correct
		}
	} else {
		// TODO: show on screen ssid not correct
	}
}

/**
* @brief	Sets the server IP address.
* @param	serverIPData: Pointer to the server IP address string.
* @retval	None
*/
static void server_IP_func(char *serverIPData) {

	// this for know it is filled
	machineData.settings.server.staIp = 1;

	// get password & put it into local variable
	data_copy(machineData.settings.server.ip, serverIPData, (IP_MAX_SIZE - 1));
	mask_pass_input(SERVER_IP_VP_ADDR, strlen(machineData.settings.server.ip));
}

/**
* @brief	Sets the server port number.
* @param	serverPortData: Pointer to the server port number string.
* @retval	None
*/
static void server_port_func(char *serverPortData) {

	// this for know it is filled
	machineData.settings.server.staPort = 1;

	// get password & put it into local variable
	data_copy(machineData.settings.server.port, serverPortData, (PORT_MAX_SIZE - 1));
	mask_pass_input(SERVER_PORT_VP_ADDR, strlen(machineData.settings.server.port));
}

/**
* @brief	Sets the database name.
* @param	databaseNameData: Pointer to the database name string.
* @retval	None
*/
static void database_name_func(char *databaseNameData) {

	// this for know it is filled
	machineData.settings.server.staDtbsName = 1;

	// get password & put it into local variable
	data_copy(machineData.settings.server.databaseName, databaseNameData, MAX_TEXT_SIZE);
	mask_pass_input(DB_NAME_VP_ADDR, strlen(machineData.settings.server.databaseName));
}

/**
* @brief	Sets the database password.
* @param	databasePassData: Pointer to the database password string.
* @retval	None
*/
static void database_pass_func(char *databasePassData) {

	// this for know it is filled
	machineData.settings.server.staDtbsPass = 1;

	// get password & put it into local variable
	data_copy(machineData.settings.server.databasePass, databasePassData, MAX_TEXT_SIZE);

	// mask the password input
	mask_pass_input(DB_PASS_VP_ADDR, strlen(machineData.settings.server.databasePass));
}

/**
* @brief	Submits server and database credentials.
* @retval	None
*/
static void server_submit_func(void) {
	if (machineData.settings.server.staDtbsName
			&& machineData.settings.server.staDtbsPass
			&& machineData.settings.server.staIp
			&& machineData.settings.server.staPort
			&& machineData.settings.wifi.isConnect) {

		set_page(4);
		uint8_t temp[] = { 0x00, 0x00 };
		send_to_Vp_and_Sp(CMD_WRITE, SERVER_ICN_VP_ADDR, temp, sizeof(temp));
	}
}

/**
* @brief 	Process the incoming command from screen.
* @note		The commands can be change from header file. Some command have its value, for example,
*			toggle buttons sends 1 or 0 depending on its state.
* @param 	None
* @retval 	None
*/
void process_machine(void) {

	if (isFrameReceived) {

		// reset frame received flag
		isFrameReceived = 0;
		//trimInputText();

		// process the received frame
		uint16_t address = MERGE(frameRX.addressByteHigh, frameRX.addressByteLow);

		// Processing & handle write command
		if (frameRX.commandByte == CMD_WRITE) {
			switch (address) {

			/********************** Returned Msg **********************/
			// if it is OK message:{0x5A, 0x5A, 0x03, 0x82, 0x4f, 0x4b}
			case OK_MSG_VAL:
				HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
				break;
			default:
			}

			// Processing & handle read command
		} else if (frameRX.commandByte == CMD_READ) {

			// when it received command it reset time
			ScreenSaverReset();

			// address and data processed here
			switch (address) {
			/********************** Others Msg **********************/
			case CURRENT_PAGE:
				if (frameRX.dataBytes[1] == 0x10){
					break;
				}else{
					screenSaverStatus = 1;
					lastPage = frameRX.dataBytes[1];
					set_page(10);
				}
				break;
			case SCREEN_SAVER_VP_ADDR:
				if (machineData.login.isLogin) {
					set_page(lastPage);
				} else {
					set_page(1);
				}
				break;
				/********************** Login page **********************/
			case USER_NAME_VP_ADDR:		user_name_func(frameRX.dataBytes);	break;
			case USER_PASS_VP_ADDR:		user_pass_func(frameRX.dataBytes);	break;
			case LOGIN_BTN_VP_ADDR:		login_btn_func();			break;
				/********************** Main Page **********************/
			case UV_BTN_VP_ADDR:		uv_btn_func(frameRX.dataBytes);		break;
			case LED_BTN_VP_ADDR:		led_btn_func(frameRX.dataBytes);	break;
			case STANDBY_BTN_VP_ADDR:	standby_func(frameRX.dataBytes);	break;
			case UP_BTN_P_VP_ADDR:
				HAL_GPIO_WritePin(MCU_OUT6_GPIO_Port, MCU_OUT6_Pin, GPIO_PIN_RESET);
				HAL_GPIO_WritePin(MCU_OUT7_GPIO_Port, MCU_OUT7_Pin, GPIO_PIN_SET);
				break;
			case DOWN_BTN_P_VP_ADDR:
				HAL_GPIO_WritePin(MCU_OUT7_GPIO_Port, MCU_OUT7_Pin, GPIO_PIN_RESET);
				HAL_GPIO_WritePin(MCU_OUT6_GPIO_Port, MCU_OUT6_Pin, GPIO_PIN_SET);
				break;
			case UP_BTN_L_VP_ADDR:
			case DOWN_BTN_L_VP_ADDR:
				HAL_GPIO_WritePin(MCU_OUT7_GPIO_Port, MCU_OUT7_Pin, GPIO_PIN_RESET);
				HAL_GPIO_WritePin(MCU_OUT6_GPIO_Port, MCU_OUT6_Pin, GPIO_PIN_RESET);
				break;
				/********************** User Page **********************/
				/*
				 case NAME_VP_ADDR:			break;
				 case LAST_ACCS_VP_ADDR:	break;
				 case TOTAL_USG_VP_ADDR:	break;
				 case RSRVD_TIME_VP_ADDR:	break;
				 */
			case LOGOUT_BT_VP_ADDR:		logout_and_flush();						break;
				/********************** Settings **********************/
			case MUTE_BT_VP_ADDR:		mute_btn_func(frameRX.dataBytes);				break;
				/********************** Settings->Wifi **********************/
			case WIFI_NAME_VP_ADDR:		wifi_name_func(frameRX.dataBytes);				break;
			case WIFI_PASS_VP_ADDR:		wifi_pass_func(frameRX.dataBytes);				break;
			case WIFI_OK_BTN_VP_ADDR:	wifi_submit_func();						break;
				/********************** Settings->Cloud **********************/
			case SERVER_IP_VP_ADDR:		server_IP_func(frameRX.dataBytes);				break;
			case SERVER_PORT_VP_ADDR:	server_port_func(frameRX.dataBytes);				break;
			case DB_NAME_VP_ADDR:		database_name_func(frameRX.dataBytes);				break;
			case DB_PASS_VP_ADDR:		database_pass_func(frameRX.dataBytes);				break;
			case SERVER_OK_BTN_VP_ADDR:	server_submit_func();						break;
				/********************** Settings->User Add/Remove **********************/
			case USER_PAGE_VP_ADDR:		set_page(11);							break;
			case USER_SAVE_BTN_ADDR:	write_data_to_scrn();						break;
			// get users data when user input the text area so that we do not need to readback again
			case USER1_PASS_VP_ADDR:	data_copy(regUser[0].pass,frameRX.dataBytes,MAX_TEXT_SIZE);	break;
			case USER2_NAME_VP_ADDR:	data_copy(regUser[1].uname,frameRX.dataBytes,MAX_TEXT_SIZE);	break;
			case USER2_PASS_VP_ADDR:	data_copy(regUser[1].pass,frameRX.dataBytes,MAX_TEXT_SIZE);	break;
			case USER3_NAME_VP_ADDR:	data_copy(regUser[2].uname,frameRX.dataBytes,MAX_TEXT_SIZE);	break;
			case USER3_PASS_VP_ADDR:	data_copy(regUser[2].pass,frameRX.dataBytes,MAX_TEXT_SIZE);	break;
			case USER4_NAME_VP_ADDR:	data_copy(regUser[3].uname,frameRX.dataBytes,MAX_TEXT_SIZE);	break;
			case USER4_PASS_VP_ADDR:	data_copy(regUser[3].pass,frameRX.dataBytes,MAX_TEXT_SIZE);	break;
			case USER5_NAME_VP_ADDR:	data_copy(regUser[4].uname,frameRX.dataBytes,MAX_TEXT_SIZE);	break;
			case USER5_PASS_VP_ADDR:	data_copy(regUser[4].pass,frameRX.dataBytes,MAX_TEXT_SIZE);	break;

			default:
			}
		}

		// Clear the buffer after it is processed
		flush_RX_frame_buffer();
	}

	// TODO: it is for test purposes, remove later
//	pwmValue = Map(avgValue);
	set_duty_cycle(TIM_CHANNEL_3, 2000);
}
