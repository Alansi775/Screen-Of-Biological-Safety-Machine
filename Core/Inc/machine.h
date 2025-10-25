/*
 * machine.h
 *
 *  Created on: Jul 3, 2024
 *      Author: NBK
 */
#ifndef INC_MACHINE_H_MACHINE_H_
#define INC_MACHINE_H_MACHINE_H_
/**************************************************************************************/
/*------------------------------Includes----------------------------------------------*/
/**************************************************************************************/
#include "screen.h"
#include "main.h"

/**************************************************************************************/
/*------------------------------Macros-----------------------------------------------*/
/**************************************************************************************/
#define IP_MAX_SIZE			16
#define PORT_MAX_SIZE		5
#define REG_USER_NUM		5

/**************************************************************************************/
/*------------------------------Data Structures---------------------------------------*/
/**************************************************************************************/
typedef struct {
	uint8_t uv;
	uint8_t led;
	uint8_t motorStatus;
	uint8_t fanStatus;
	struct {
		char name[MAX_TEXT_SIZE]; /* This is variable contains logged user name */
		uint8_t staLoginName;
		char pass[MAX_TEXT_SIZE];
		uint8_t staLoginPass;
		uint8_t isLogin;
	} login;
	struct {
		char nameSurname[MAX_TEXT_SIZE];
		char lastAccess[MAX_TEXT_SIZE];
		char totalUsage[MAX_TEXT_SIZE];
		char reservedTime[MAX_TEXT_SIZE];
		uint8_t isLogin;
	} user;
	struct {
		uint8_t beep;
		struct {
			char ssid[MAX_TEXT_SIZE];
			uint8_t staSsid;
			char pass[MAX_TEXT_SIZE];
			uint8_t staPass;
			uint8_t isConnect;
		} wifi;
		struct {
			char ip[IP_MAX_SIZE];
			uint8_t staIp;
			char port[PORT_MAX_SIZE];
			uint8_t staPort;
			char databaseName[MAX_TEXT_SIZE];
			uint8_t staDtbsName;
			char databasePass[MAX_TEXT_SIZE];
			uint8_t staDtbsPass;
			uint8_t isConnect;
		} server;
	} settings;
} machineTypeDef;

typedef struct {
	uint16_t nameAddr;
	uint16_t passAddr;
	uint16_t norNameAddr;
	uint16_t norPassAddr;
	char uname[MAX_TEXT_SIZE];
	char pass[MAX_TEXT_SIZE];
} userTypeDef;
/**************************************************************************************/
/*------------------------------Function Prototypes-----------------------------------*/
/**************************************************************************************/
void start_machine(void);
void process_machine(void);
void process_fan_control(void);
void reset_machine(void);
uint8_t set_machine_user_data(char*, char*, char*, char*);
uint8_t set_machine_server_info_data(char*, char*, char*, char*);
void trimInputText(void);

#endif /* INC_MACHINE_H_MACHINE_H_ */
