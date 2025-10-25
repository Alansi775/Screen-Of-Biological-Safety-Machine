/*
 * screen_io.h
 *
 *  Created on: Jun 14, 2024
 *      Author: NBK
 */

#ifndef INC_SCREEN_H_SCREEN_IO_H_
#define INC_SCREEN_H_SCREEN_IO_H_

/**************************************************************************************/
/*------------------------------Includes----------------------------------------------*/
/**************************************************************************************/
#include "main.h"
#include <math.h>

/**************************************************************************************/
/*------------------------------Macros------------------------------------------------*/
/**************************************************************************************/
#define SCRN_RX_TIMEOUT		100
//#define CMD_TIMEOUT		50
#define RX_BUFF_SIZE		32					// total frame # byte
#define TX_BUFF_SIZE		RX_BUFF_SIZE		// total frame # byte
#define MAX_TEXT_SIZE		21					/* 20 is maximum character +1 is null character */
#define MAX_STRING_SIZE		(RX_BUFF_SIZE - 9)	// 9 is default # bytes such as header, length

/* Screen Data Frame Constants */
#define FRAME_H1			(0x5A)
#define FRAME_H2			(0xA5)
#define CMD_WRITE				(0x82)
#define CMD_READ				(0x83)

/* Ok Message */
#define CMD_ACKH				(0x4F)
#define CMD_ACKL				(0x4B)
#define OK_MSG_VAL  			((CMD_ACKH << 8) | CMD_ACKL)	/* OK response */

/* Splash Screen */
#define PROGRESS_ADDR			0x6000
#define CURRENT_PAGE			0x0014

/* Login Page */
#define USER_NAME_VP_ADDR		0x1032
#define USER_PASS_VP_ADDR		0x1064
#define LOGIN_BTN_VP_ADDR		0x1096
#define LOGIN_BT_VAL			0x00AB

/* Main Page */
#define UV_BTN_VP_ADDR			0x10C8
#define LED_BTN_VP_ADDR			0x10FA
#define WIFI_ICN_VP_ADDR		0x16A4
#define SERVER_ICN_VP_ADDR		0x16D6
#define STANDBY_BTN_VP_ADDR		0x112C
#define FAN_SPEED_SP_ADDR		0x119B
#define FLOW_SLDR_VP_ADDR		0x1672
#define UP_BTN_P_VP_ADDR		0x11C2
#define UP_BTN_L_VP_ADDR		0x16E0
#define DOWN_BTN_P_VP_ADDR		0x11F4
#define DOWN_BTN_L_VP_ADDR		0x16E6

/* User Page */
#define NAME_VP_ADDR			0x1226
#define LAST_ACCS_VP_ADDR		0x1258
#define TOTAL_USG_VP_ADDR		0x128A
#define RSRVD_TIME_VP_ADDR		0x12BC
#define LOGOUT_BT_VP_ADDR		0x12EE

/* Settings Page */
#define MUTE_BT_VP_ADDR			0x1384
/* Settings->Wifi Button */
#define WIFI_NAME_VP_ADDR		0x1546
#define WIFI_PASS_VP_ADDR		0x1578
#define WIFI_OK_BTN_VP_ADDR	0x15AA
#define WIFI_SUBMIT_BTN_VAL		0x00AF
/* Settings->Cloud Button */
#define SERVER_IP_VP_ADDR		0x144C
#define SERVER_PORT_VP_ADDR		0x147E
#define DB_NAME_VP_ADDR	0x14B0
#define DB_PASS_VP_ADDR	0x14E2
#define SERVER_OK_BTN_VP_ADDR		0x1514
/* Screensaver Page */
#define SCREEN_SAVER_VP_ADDR	0x160E

/* User Add/Remove Page */
#define USER_PAGE_VP_ADDR		0x2000
#define USER_SAVE_BTN_ADDR		0x2210
#define	USER1_NAME_VP_ADDR		0x3000
#define	USER1_PASS_VP_ADDR		0x3064
#define	USER2_NAME_VP_ADDR		0x30C8
#define	USER2_PASS_VP_ADDR		0x312C
#define	USER3_NAME_VP_ADDR		0x3190
#define	USER3_PASS_VP_ADDR		0x31F4
#define	USER4_NAME_VP_ADDR		0x3258
#define	USER4_PASS_VP_ADDR		0x32BC
#define	USER5_NAME_VP_ADDR		0x3320
#define	USER5_PASS_VP_ADDR		0x3384

/**************************************************************************************/
/*------------------------------Data Structures---------------------------------------*/
/**************************************************************************************/
typedef enum {
	SCREEN_OK = 0,
	SCREEN_ERROR = 1,
	SCREEN_BUSY = 2,
	SCREEN_TIMEOUT = 3,
	SCREEN_IO_ERROR = 4,
} ScreenStatusTypeDef;

typedef enum {
	READ = 0, WRITE = 1
} FlashStatusTypeDef;

typedef struct {
	char StartByteHigh;
	char StartByteLow;
	char dataLengthByte;
	char commandByte;
	char addressByteHigh;
	char addressByteLow;
	char dataWordCount;
	char dataBytes[MAX_STRING_SIZE];
} FrameTypeDef;

/**************************************************************************************/
/*------------------------------Function Prototypes-----------------------------------*/
/**************************************************************************************/
ScreenStatusTypeDef start_screen(void);
ScreenStatusTypeDef stop_screen(void);
ScreenStatusTypeDef screen_send_IO(uint8_t*, uint32_t);
ScreenStatusTypeDef set_page(uint8_t);
ScreenStatusTypeDef get_page(void);
ScreenStatusTypeDef update_time_date(void);
ScreenStatusTypeDef beep_HMI(void);
ScreenStatusTypeDef mask_pass_input(uint16_t, uint8_t);
ScreenStatusTypeDef send_to_Vp_and_Sp(uint8_t, uint16_t, uint8_t*, uint8_t);
ScreenStatusTypeDef logout_and_flush(void);
ScreenStatusTypeDef receive_data_from_VP(uint16_t, char *, uint8_t, uint32_t);
ScreenStatusTypeDef data_copy(char* volatile, const char* volatile, const int);
ScreenStatusTypeDef set_user_info(void);
ScreenStatusTypeDef set_server_info(void);
ScreenStatusTypeDef set_text_input(uint16_t, char *, uint8_t);

#endif /* INC_SCREEN_H_SCREEN_IO_H_ */
