
#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "modbus_protocol.h"
#include "..\iot_app\app_common.h"
#include "..\utils\co_debug.h"
#include "..\utils\utility.h"
#include "..\utils\c_defs.h"
extern MC_INFO gMCInfo;
//read
int ComposeReadMultiRegisterCmd(uint8_t * pData, SlaveType Type,uint16_t Addr, uint16_t Len) //len is Word number
{
    int Index = 0;
    pData[Index++] = (uint8_t)Type;
    pData[Index++] = MODBUS_READ_MULTI_FUN_CODE; //fun code, read multi registers
    pData[Index++] = (Addr>>8)&0xff;
    pData[Index++] = Addr & 0xff;
    pData[Index++] = (Len >> 8) & 0xff;
    pData[Index++] = Len & 0xff;

    uint16_t Crc = CRC16_MODBUS(pData, Index);
    pData[Index++] = Crc & 0xff;
    pData[Index++] = (Crc >> 8) & 0xff;
    return Index;
}

int ComposeReadAllRegisterFromMC(uint8_t * pData)
{
    return ComposeReadMultiRegisterCmd(pData, MODBUS_SLAVE_MC, MC_CONTROL_ADDR, 0xC);
}

int ComposeReadSingleRideMileageFromMC(uint8_t * pData)
{
    return ComposeReadMultiRegisterCmd(pData, MODBUS_SLAVE_MC, MC_VEHICLE_MILEAGE_SINGLERIDE_ADDR, 0x2);
}

int ComposeReadTotalRideMileageFromMC(uint8_t * pData)
{
    return ComposeReadMultiRegisterCmd(pData, MODBUS_SLAVE_MC, MC_VEHICLE_MILEAGE_TOTAL_ADDR, 0x2);
}


///write
int ComposeWriteMultiRegisterToMC(uint8_t * pData, ModbusRWHead* pHead,uint8_t* pWriteData,int DataLen)
{
    if (pHead->ByteCount > DataLen)
        return -1;
    int Index = 0;
    pData[Index++] = (uint8_t)pHead->Type;
    pData[Index++] = MODBUS_WRITE_MULTI_FUN_CODE; //fun code, write multi registers
    pData[Index++] = (pHead->Addr >> 8) & 0xff;
    pData[Index++] = pHead->Addr & 0xff;
    pData[Index++] = (pHead->RegCount >> 8) & 0xff;
    pData[Index++] = pHead->RegCount & 0xff;
    pData[Index++] = pHead->ByteCount;

    memcpy(pData + Index, pWriteData, pHead->ByteCount);
    Index += pHead->ByteCount;

    uint16_t Crc = CRC16_MODBUS(pData, Index);
    pData[Index++] = Crc & 0xff;
    pData[Index++] = (Crc >> 8) & 0xff;
    return Index;
}

int ParseReadResponse(uint8_t * pInputData, uint8_t*pRegData, uint8_t MaxByteLen, ModbusRWHead* pHead)
{
    int Index = 0;
    pHead->Type = (SlaveType)pInputData[Index++];
    Index++; //skip fuc code
    pHead->ByteCount= pInputData[Index++];
    if (pHead->ByteCount > MaxByteLen)
        return -1;
    memcpy(pRegData, pInputData + Index, pHead->ByteCount);
    Index += pHead->ByteCount;

    uint16_t Crc = CRC16_MODBUS(pInputData, Index);
    if ((Crc & 0xff) == pInputData[Index] && ((Crc >> 8) & 0xff) == pInputData[Index + 1])
    {
        return Index;
    }
    else
        return -2;
}

int ParseWriteResponse(uint8_t * pInputData, ModbusRWHead* pHead)
{
    int Index = 0;
    pHead->Type = (SlaveType)pInputData[Index++];
    Index++; //skip fuc code

    pHead->Addr = (pInputData[Index] << 8) | pInputData[Index + 1];
    Index += 2;

    pHead->RegCount = (pInputData[Index] << 8) | pInputData[Index + 1];
    Index += 2;

    pHead->ByteCount = pHead->RegCount * 2;

    uint16_t Crc = CRC16_MODBUS(pInputData, Index);
    if ((Crc & 0xff) == pInputData[Index] && ((Crc >> 8) & 0xff) == pInputData[Index + 1])
    {
        return Index;
    }
    else
        return -2;

}

int CalcSpeed(uint8_t* RegData, int ByteLen) //from A103 to A109
{
    if (ByteLen < 14)
        return -1;
    int Index = 6; //skip A100~A102
    uint8_t R = RegData[Index];// inch
    Index += 2;
    gMCInfo.SingleRideMileage = ConvertStringToIntBig(RegData + Index);
    Index += 4;
    gMCInfo.Mileage = ConvertStringToIntBig(RegData + Index);
    Index += 4;
    uint16_t HallCount = ConvertStringToShortBig(RegData + Index); //0xA108
    Index += 2;
    uint16_t PoleNum = ConvertStringToShortBig(RegData + Index);
    Index += 2;
    //PoleNum = 26;
    R = 10;
    float Speed =  ((float)HallCount/ (PoleNum*2.0f)) * ((float)R*2.54f*3.14f / 100)*3.6f*10; //0.1km/h,  0.3525Ȧ/s=1km/h
    if (Speed >= 0 && Speed < 300)
    {
        log_debug("HallCount=%d,Speed=%d\r\n", HallCount, (int)Speed);
        return (int)Speed;
    }
    else
        return -1;
}
int CheckPackageValid(uint8_t* pData,int* pLen)
{
    uint16_t ByteCount = 0;
    int Len = *pLen;
    if (pData[1] == MODBUS_READ_MULTI_FUN_CODE)
    {
        ByteCount = pData[2];
        if (ByteCount + MODBUS_READ_RESP_FIX_LEN > Len)
            return -1;
        else
        {
            *pLen = ByteCount + MODBUS_READ_RESP_FIX_LEN;
            return MODBUS_READ_MULTI_FUN_CODE;
        }

    }
    else if (pData[1] == MODBUS_WRITE_MULTI_FUN_CODE)
    {
        if (MODBUS_WRITE_RESP_FIX_LEN > Len)
            return -1;
        else
        {
            *pLen = ByteCount + MODBUS_READ_RESP_FIX_LEN;
            return MODBUS_WRITE_MULTI_FUN_CODE;
        }
    }
    else
    {
        return -2;
    }
}
