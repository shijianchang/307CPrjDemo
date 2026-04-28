#ifndef _MODBUS_PROTOCOL_H
#define _MODBUS_PROTOCOL_H

#include "gd32f30x.h"
#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "c_defs.h"




#define MC_CONTROL_ADDR                     0xA100 //RW
#define MC_VEHICLE_FAULT_ADDR               0xA101 //RO
#define MC_VEHICLE_STATUS_ADDR              0xA102 //RO
#define MC_VEHICLE_WHEEL_D_ADDR             0xA103 //RO
#define MC_VEHICLE_MILEAGE_SINGLERIDE_ADDR  0xA104 //RO
#define MC_VEHICLE_MILEAGE_TOTAL_ADDR       0xA106 //RO
#define MC_VOL_CUR_LIMIT_ADDR               0xA10D //RW
#define MC_LOW_VOL_PROTECTION_ADDR          0xA10F //RO

#define MODBUS_READ_MULTI_FUN_CODE          0x3
#define MODBUS_WRITE_MULTI_FUN_CODE         0x10

#define MODBUS_READ_RESP_FIX_LEN            5
#define MODBUS_WRITE_RESP_FIX_LEN           8


typedef enum _rs485_cmd_type { RS485_CMD_UNKNOWN, RS485_INCOMPLETE, RS485_CMD_READ, RS485_CMD_WRITE } RS485_CMD_TYPE;

typedef enum {
    MODBUS_SLAVE_UNKNOWN,
    MODBUS_SLAVE_TEST1,
    MODBUS_SLAVE_TEST2,
    MODBUS_SLAVE_BMS,
    MODBUS_SLAVE_MC//MOTOR CONTROLLER
}SlaveType;

typedef enum {
    START_MODE_ZERO,
    START_MODE_NOT_ZERO
}StartMode;

typedef struct _MC_CONTROL_DATA {
    ByteField   HighByte;
    uint8_t     LowByte;
}MCCtrlData, *PMCCtrlData;

typedef struct _MODBUS_RW_HEAD {
    SlaveType Type;
    uint16_t Addr;
    uint16_t RegCount;
    uint8_t ByteCount;
    uint8_t FunCode;
}ModbusRWHead, *PModbusRWHead;


int ComposeReadMultiRegisterCmd(uint8_t * pData, SlaveType Type, uint16_t Addr, uint16_t Len);
int ComposeReadAllRegisterFromMC(uint8_t * pData);
int ComposeReadSingleRideMileageFromMC(uint8_t * pData);
int ComposeReadTotalRideMileageFromMC(uint8_t * pData);
int ComposeWriteMultiRegisterToMC(uint8_t * pData, ModbusRWHead* pHead, uint8_t* pWriteData, int DataLen);
int ParseReadResponse(uint8_t * pInputData, uint8_t*pRegData, uint8_t MaxByteLen, ModbusRWHead* pHead);
int ParseWriteResponse(uint8_t * pInputData, ModbusRWHead* pHead);
int CheckPackageValid(uint8_t* pData, int* pLen);
int CalcSpeed(uint8_t* RegData, int ByteLen);

static void InvertUint8(uint8_t *dBuf, uint8_t *srcBuf)
{
    int i;
    unsigned char tmp[4];
    tmp[0] = 0;
    for (i = 0; i < 8; i++)
    {
        if (srcBuf[0] & (1 << i))
            tmp[0] |= 1 << (7 - i);
    }
    dBuf[0] = tmp[0];
}

static void InvertUint16(uint16_t *dBuf, uint16_t *srcBuf)
{
    int i;
    unsigned short tmp[4];
    tmp[0] = 0;
    for (i = 0; i < 16; i++)
    {
        if (srcBuf[0] & (1 << i))
            tmp[0] |= 1 << (15 - i);
    }
    dBuf[0] = tmp[0];
}

static uint16_t CRC16_MODBUS(uint8_t *puchMsg, uint8_t usDataLen)
{
    uint16_t wCRCin = 0xFFFF;
    uint16_t wCPoly = 0x8005;
    uint8_t wChar = 0;
    while (usDataLen--)
    {
        wChar = *(puchMsg++);
        InvertUint8(&wChar, &wChar);
        wCRCin ^= (wChar << 8);
        for (int i = 0; i < 8; i++)
        {
            if (wCRCin & 0x8000) wCRCin = (wCRCin << 1) ^ wCPoly;
            else wCRCin = wCRCin << 1;
        }
    }
    InvertUint16(&wCRCin, &wCRCin);
    return (wCRCin);
}


#endif
