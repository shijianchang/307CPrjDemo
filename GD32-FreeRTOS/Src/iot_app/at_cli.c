#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "at_cli.h"
#include "hw_test.h"
#include "app_cli.h"
#include "..\iot_driver\bsp_dr_rs485_uart.h"
#include "co_debug.h"

#define HSCMD_FIFO_MAX 128
#define HSCMD_BUFFER_SIZE 128
#define HSCMD_ARG_SIZE 18
#define HSPRINTF_BUFFER_SIZE HSCMD_BUFFER_SIZE

static char *sgArgV[HSCMD_ARG_SIZE];
static uint32_t sgArgC;
static uint32_t sgCurPos;


const hsCmds ghsCmdTable[] =
{
    {"AT+VER",           At_VER,          "VER"           },     // AT+VER
    {"AT+LED",           At_LED,          "LED DRIVER"    },     // AT+LED=R/G/B,0/1
    {"AT+MTF",           At_MTF,          "MOTOR F"       },     // AT+MTF £¬control 2 lock motor 
    {"AT+MTR",           At_MTR,          "MOTOR R"       },     // AT+MTR
    {"AT+ADC",           At_ADC,          "ADC"           },     // AT+ADC
    {"AT+BAT",           At_BAT,          "BAT EN"        },     // AT+BAT=0/1
    {"AT+ACC",           At_ACC,          "ACC EN"        },     // AT+ACC=0/1
    {"AT+LOCK",          At_LOCK,         "LOCK"          },     // AT+LOCK=0/1
    {"AT+LTE",           At_LTE,          "LTE"           },     // AT+LTE=0/1
    {"AT+SWA2",          At_SWA2,         "GPIO"          },     // AT+SWA2=0/1
    {"AT+REBOOT",        At_REBOOT,       "Reboot"        },     // AT+REBOOT=1
    {"AT+DBGLEVEL",      At_DBGLEVEL,     "DbgLevel"      },     // AT+DBGLEVEL=1
    {"AT+TTS",           At_TTS,          "TTS"           },     // AT+TTS=0
    {"AT+RMTLOCK",       At_RMTLOCK,      "RMT LOCK",     },     // AT+LOCK=0/1
    {"AT+RMTLOC",        At_RMTLOC,       "RMT LOCATION", },     // AT+LOC
    {"AT+RMTLOCKBAT",    At_RMTLOCKBAT,   "RMT LOCK BAT", },     // AT+RMTLOCKBAT=0/1
    {"AT+RMTUFIND",      At_RMTUFIND,     "RMT Usr FIND", },     // AT+RMTUFIND
    {"AT+RMTOFIND",      At_RMTOFIND,     "RMT Opr FIND", },     // AT+RMTOFIND
    {"AT+MAC",           At_MAC,          "BLE MAC"       },     // reserve
    {"AT+CPIN",          At_CPIN,         "CPIN",         },     // AT+CPIN
    {"AT+CSQ",           At_CSQ,          "CSQ",          },     // AT+CSQ
    {"AT+IDBAND",        At_IDBAND,       "IDBAND",       },     // AT+IDBAND
    {"AT+MAC",           At_MAC,          "BLE MAC",      },     // AT+MAC
    {"AT+TEMP",          At_TEMP,         "Sensor TEMP",  },     // AT+TEMP, backup bat temperature
    {"AT+SENSOR",        At_SENSOR,       "SENSOR"        },     // AT+SENSOR
    {"AT+BATLEVEL",      At_BATLVL,       "BAT LEVEL",    },     // AT+BATLEVEL
    {"AT+BACKUPBATLEVEL",At_BKPBATLVL,    "Bkp BAT LEVEL",},     // AT+BACKUPBATLEVEL
    {"AT+GPS",           At_GPSInfo,      "GPS"           },     // AT+GPS
    {"AT+MQTT",          At_SetMQTT,      "MQTT"           },    // AT+MQTT
    {"AT+BATCALIB",      At_CalibBat,     "BATCALIB"       },    // AT+BATCALIB
    {"AT+STARTTEST",     At_StartTest,    "StartStopTest"  },    // AT+STARTTEST
    {"AT+WHEEL",         At_WheelIOTest,  "WheelTOTest"    },     //
    {"AT+HBCONFIG",      At_HBConfig ,    "HBInterval"     },     // AT+HBCONFIG
    {"AT+GPSCONFIG",     At_GPSConfig ,   "GPSInterval"    },    // AT+GPSCONFIG
    {"AT+NAME",          At_BLEName ,     "BLEName"        },    //ble name
    {"AT+ADVDATA",       At_AdvData ,     "AdvData"        },    // ble adv data
    {"AT+TS",            At_TSMode ,      "TSMode"         },    // ble transparent mode
    {"AT+TOKEN",         At_Token ,       "GetToken"       },    // GetToken
    {(const char *)NULL, (hsCmdFunc)NULL, (const char *)NULL},
};


static void hscmd_Reset_Buf(char * pCmdBuffer)
{
    //memset(pCmdBuffer, 0x0, HSCMD_BUFFER_SIZE + 1);
    sgCurPos = 0;
}

uint8_t AT_cmd_parse(char* pCmdBuffer)
{
    const hsCmds *CmdPtr;
    uint8_t ch;
    char *pch;
    static uint8_t swtich_cnt = 0;
    uint8_t str_cnt = 0;

    // ch = getchar();
    // printf("%c",ch);
    // printf("\n[D]: %c\n",ch);
    ch = 0x0d;

    switch (ch)
    {
    case 0x0a: /* LF: Line Feed */
    case 0x0d: /* CR: Carriage Return */
        if (strlen(pCmdBuffer) == 0)
        {
            break;
        }
        // printf("printf buffer\n");
        // for(int i=0;i<32;i++)
        // printf("%c",sgCmdBuffer[i]);
        // printf("\n");
        // for(int i=0;i<32;i++)
        // printf("%x",sgCmdBuffer[i]);
        // printf("\n");
        // printf("\nsgCurPos: %lu\n", sgCurPos);

        for (sgArgC = 0, ch = 0, pch = pCmdBuffer; (*pch != 0x00) && (sgArgC < HSCMD_ARG_SIZE); pch++)
        {
            if (*pch == '"')
            {
                str_cnt++;
            }

            if ((ch == 0) && (*pch != ' ') && ((*pch != '"') || str_cnt == 2))
            {
                ch = 1;
                sgArgV[sgArgC] = pch;
            }

            // change AT=? to AT=!

            if ((ch == 1) && (*pch == '=') && (sgArgC == 0))
            {
                *pch = 0x00;
                ch = 0;
                sgArgC++;
                //          printf("%d\n",__LINE__);
                //          printf("pase = argc ++\n");
                if (*(pch + 1) == '?')
                    *(pch + 1) = '!';
            }

            if ((ch == 1) && (*pch == '?') && (sgArgC == 0))
            {
                *pch = 0x00;
                ch = 0;
                *(pch + 1) = '?';
                sgArgC++;
                //              printf("%d\n",__LINE__);
            }

            if ((ch == 1) && (*pch == ',') && *(pch - 1) == '"' && str_cnt > 1)
            {
                *(pch - 1) = 0x00;
                *pch = 0x00;
                str_cnt = 0;
                ch = 0;
                sgArgC++;
                //              printf("%d\n",__LINE__);
            }

            if ((ch == 1) && (*pch == ',') && (sgArgC != 0) && str_cnt == 0)
            {
                *pch = 0x00;
                ch = 0;
                sgArgC++;
                //              printf("%d\n",__LINE__);
            }
        }

        if (ch == 1 || *(pch - 1) == '"')
        {
            sgArgC++;
            if (*(pch - 1) == '"')
                *(pch - 1) = 0x00;
        }
        else if (sgArgC > 0)
        {
            *(pch - 1) = ' ';
        }

        if (sgArgC > 0)
        {
            /* Dispatch command */
            for (CmdPtr = ghsCmdTable; CmdPtr->Cmd; CmdPtr++)
            {
                if (!strcmp(sgArgV[0], CmdPtr->Cmd))
                {
                    CmdPtr->CmdHandler(sgArgC - 1, &sgArgV[1]);

                    vTaskDelay(5); // for debug
                    hscmd_Reset_Buf(pCmdBuffer);
                    return 1;
                    // break;
                }
            }
            if ((NULL == CmdPtr->Cmd) && (0 != sgCurPos))
            {
                //log_debug_t("\nCommand %s not found!!\r\n", sgArgV[0]);
            }
        }

        hscmd_Reset_Buf(pCmdBuffer);
        break;
    case 0x5c:
        swtich_cnt++;

    default: /* other characters */

        if ((HSCMD_BUFFER_SIZE - 1) > sgCurPos)
        {
            if ((swtich_cnt == 2) || (swtich_cnt == 1 && (ch == ',' || ch == '"')))
            {
                sgCurPos--;
                swtich_cnt = 0;
            }

            if (ch == 0x0d)
            {
                sgCurPos--;
                break;
            }

            if (swtich_cnt == 1 && ch != 0x5c)
            {
                swtich_cnt = 0;
            }

            pCmdBuffer[sgCurPos++] = ch;
            pCmdBuffer[sgCurPos] = 0x00;
        }
        break;
    }

    return 0;
}
