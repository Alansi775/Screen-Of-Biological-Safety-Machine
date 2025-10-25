/*
 * normem.c
 *
 *  Created on: Aug 16, 2024
 *      Author: NBK
 */
/**************************************************************************************/
/*------------------------------Includes----------------------------------------------*/
/**************************************************************************************/
#include "normem.h"
#include "screen.h"
#include "machine.h"

/**************************************************************************************/
/*------------------------------Global Variables--------------------------------------*/
/**************************************************************************************/
/* User variables*/
extern userTypeDef regUser[REG_USER_NUM];

/**************************************************************************************/
/*------------------------------Variables---------------------------------------------*/
/**************************************************************************************/


/**************************************************************************************/
/*------------------------------Private Function Prototypes---------------------------*/
/**************************************************************************************/


/**************************************************************************************/
/*------------------------------Function Implementations------------------------------*/
/**************************************************************************************/

static ScreenStatusTypeDef flashMemoryRW(FlashStatusTypeDef Status, uint16_t VPAddress, uint16_t NORAddress) {
	uint8_t RW;
	(Status) ? (RW = 0xa5) : (RW = 0x5a);
	uint8_t frame[] = { FRAME_H1, FRAME_H2, 0x0B, CMD_WRITE, 0x00, 0x08, RW,
						(uint8_t) ((NORAddress >> 16) & 0xFF),
						(uint8_t) ((NORAddress >> 8) & 0xFF),
						(uint8_t) ((NORAddress) & 0xFF),
						(uint8_t) ((VPAddress >> 8) & 0xFF),
						(uint8_t) ((VPAddress) & 0xFF), 0x00, 0x14 };

	// TODO: write interval is 1 ms, but read interval unknown. Check it!
	HAL_Delay(80);
	return screen_send_IO(frame, sizeof(frame));
}
static void writeDataScrnNORFlash(void) {

	// send command to screen to write from VP address to put in NORFLASH
	for (uint8_t i = 0; i < REG_USER_NUM; i++) {
		flashMemoryRW(WRITE, regUser[i].nameAddr, regUser[i].norNameAddr);
		flashMemoryRW(WRITE, regUser[i].passAddr, regUser[i].norPassAddr);
	}
}
static void readDataScrnNORFlash(void) {

	// send command to screen to read from NORFLASH to put in VP address
	for (uint8_t i = 0; i < REG_USER_NUM; i++) {
		flashMemoryRW(READ, regUser[i].nameAddr, regUser[i].norNameAddr);
		flashMemoryRW(READ, regUser[i].passAddr, regUser[i].norPassAddr);
	}

}
void write_data_to_scrn(void) {
	writeDataScrnNORFlash();
	set_page(4);
}
void ReadDataFromScrn(void) {

	{
		set_page(11);
		HAL_Delay(300);
		// declare and initialize a temporary buffer
		char temps[MAX_TEXT_SIZE] = {0};
		strcpy((char*)temps, "adrmin");
		set_text_input(regUser[0].nameAddr, temps, strlen(temps));
		flashMemoryRW(WRITE, regUser[0].nameAddr, regUser[0].norNameAddr);
	}


	// this will check whether admnin is registered in memory or not
	// read data from a certain address and check if it is "admin"
	// If it is not "admin", it will try reading again, up to 3 times
	// If after 3 attempts it is still not reads "admin",
	// it assumes it is first time it accesses data or something went wrong
	// thus, it will write "admin" to that address and reset all users

	// first, tell the screen to read data on the NORFLASH
	flashMemoryRW(READ, regUser[0].nameAddr, regUser[0].norNameAddr);

	// declare and initialize a temporary buffer
	char temp[MAX_TEXT_SIZE] = {0};
	uint8_t attempts = 0;

	// read the data from the VP address
	for (attempts = 0; attempts < 3; attempts++) {
		HAL_Delay(1);
	    receive_data_from_VP(regUser[0].nameAddr, temp, MAX_TEXT_SIZE, SCRN_RX_TIMEOUT);
	    if (strcmp((char*)temp, "admin") == 0) {
	        // temp is equal to "admin"
	        break;
	    }
	}
	if (attempts == 3) {
	    // "admin" was not found after 3 attempts
		// TODO: put warning message on screen to inform user that all users will reset
		// TODO: reseted users will have 0 name and 0 password so that they will not be able to login

		// write "admin" to the address
	    strcpy((char*)temp, "admin");
	    set_text_input(regUser[0].nameAddr, temp, strlen(temp));
		HAL_Delay(1);
	    flashMemoryRW(WRITE, regUser[0].nameAddr, regUser[0].norNameAddr);

	    // write "pass" to the address
	    strcpy((char*)temp, "pass");
		set_text_input(regUser[0].passAddr, temp, strlen(temp));
		HAL_Delay(1);
		flashMemoryRW(WRITE, regUser[0].passAddr, regUser[0].norPassAddr);

		// TODO: reset all users
	}

	// if admin user is present, it will read all users from memory
	readDataScrnNORFlash();

	receive_data_from_VP(regUser[0].nameAddr, regUser[0].uname, MAX_TEXT_SIZE, SCRN_RX_TIMEOUT);
	HAL_Delay(30);
	// read data from VP address which is filled with NORFLASH data
	for (uint8_t i = 0; i < REG_USER_NUM; i++){ // burada SORUN VAR, admini okuyamıyor!
		receive_data_from_VP(regUser[i].nameAddr, regUser[i].uname, MAX_TEXT_SIZE, SCRN_RX_TIMEOUT);
		HAL_Delay(30);
	}
	// read data from VP address which is filled with NORFLASH data
	for (uint8_t i = 0; i < REG_USER_NUM; i++){
		receive_data_from_VP(regUser[i].passAddr, regUser[i].pass, MAX_TEXT_SIZE, SCRN_RX_TIMEOUT);
		HAL_Delay(30);
	}
}
