
#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "santroll_protocol.h"
#include "..\utils\co_debug.h"
#include "..\utils\utility.h"
#include "..\iot_app\app_common.h"
extern MC_INFO gMCInfo;


uint8_t CrcSum(uint8_t* pStart, uint8_t Len)
{
    if (pStart == NULL)
        return 0;
    uint8_t Sum = 0;
    for (int i = 0; i < Len; i++)
    {
        Sum += pStart[i];
    }
    return Sum;
}

int ComposeSantrollCMD(uint8_t Cmd, unsigned char* pPayload, uint8_t nPayloadLen, unsigned char* pCmdString)
{
    if ((pPayload == NULL&& nPayloadLen>0) || pCmdString == NULL)
        return -1;

    int Index = 0;

    pCmdString[Index++] = (SANTROLL_CMD_HEAD >> 8) & 0xFF;
    pCmdString[Index++] = SANTROLL_CMD_HEAD & 0xFF;
    pCmdString[Index++] = MC_ADDR & 0xFF;
    pCmdString[Index++] = Cmd;
    pCmdString[Index++] = nPayloadLen;

    //fill payload
    if (nPayloadLen > 0 && pPayload != NULL)
    {
        memcpy(pCmdString + Index, pPayload, nPayloadLen);
        Index += nPayloadLen;
    }
    //fill checksum
    uint8_t Check_Sum = CrcSum(pCmdString+2, Index-2);
    pCmdString[Index++] = Check_Sum;

    return Index;
}
int ComposeGetMCInfo(uint8_t* pBuf)
{
    int TotalLen = 0;

    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_GET_INFO, NULL, 0, pBuf);
    return TotalLen;
}

int ComposeSetSpeedLimit(uint8_t* pBuf,uint8_t SpeedPercentage) //最高转速的百分比
{
    int TotalLen = 0;

    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_SET_SPEED_LIMIT, &SpeedPercentage, 1, pBuf);
    return TotalLen;
}

int ComposeSetUnderVolProtection(uint8_t* pBuf, uint16_t Vol) //unit 0.1v
{
    int TotalLen = 0;
    uint8_t Payload[2] = { 0 };
    ConvertShortToStringBig(Vol, Payload);
    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_SET_UNDERVOL_PROTECTION, Payload, 2, pBuf);
    return TotalLen;
}

int ComposeSetCurrentLimit(uint8_t* pBuf, uint16_t Current) //unit 0.1A
{
    int TotalLen = 0;
    uint8_t Payload[2] = { 0 };
    ConvertShortToStringBig(Current, Payload);
    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_SET_CURRENT_LIMIT, Payload, 2, pBuf);
    return TotalLen;
}

int ComposeSetSoftStart(uint8_t* pBuf, uint8_t bSoftStart)
{
    int TotalLen = 0;
    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_SWITCH_SOFT_START, &bSoftStart, 1, pBuf);
    return TotalLen;
}

int ComposeSwithHeadLight(uint8_t* pBuf, uint8_t bOn)
{
    int TotalLen = 0;
    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_SWITCH_HEAD_LIGHT, &bOn, 1, pBuf);
    return TotalLen;
}

int ComposeAccOn(uint8_t* pBuf)
{
    int TotalLen = 0;
    uint8_t Magic = 0xA5;
    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_SWITCH_ACC, &Magic, 1, pBuf);
    return TotalLen;
}

int ComposeConfigIOTDetection(uint8_t* pBuf,uint8_t bDetect)
{
    int TotalLen = 0;
    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_SET_DETECT_IOT, &bDetect, 1, pBuf);
    return TotalLen;
}

int ComposeSwitchMotorLock(uint8_t* pBuf, uint8_t bLock)
{
    int TotalLen = 0;
    TotalLen = ComposeSantrollCMD(SANTROLL_CMD_SWITCH_MOTOR_LOCK, &bLock, 1, pBuf);
    return TotalLen;
}


int ParseSantrollPackage(uint8_t* pBuf, int BufLen, uint8_t* pPayload, int MaxPayloadLen, uint8_t* PayloadLen)
{
    int Index = 0;
    uint16_t Head = pBuf[Index] << 8 | pBuf[Index + 1];
    Index += 2;

    uint8_t Cmd = SANTROLL_CMD_NONE;
    if (Head != SANTROLL_CMD_HEAD || pBuf[Index++]!= MC_ADDR)
    {
        log_warn("Wrong MC package head ..................\n");
        return SANTROLL_CMD_ERR;
    }

    Cmd = pBuf[Index++];
    uint8_t Len = pBuf[Index++];
    if (Len + SANTROLL_CMD_FIX_LEN > BufLen)
        return -1;

    *PayloadLen = Len;
    if (Len > 0)
    {

        if (Len <= MaxPayloadLen)
        {
            memcpy(pPayload, pBuf + Index, Len);
            Index += Len;
        }
        else
        {
            return -2;
        }
    }


    //check crc
    uint8_t Crc = CrcSum(pBuf+2, Index - 2);
    uint8_t CrcInPackage = pBuf[Index++];

    if (Crc != CrcInPackage)
    {
        log_warn("ParseSantrollPackage CRC mismatch, expect CRC= 0x%x , got CRC= 0x%x  .......\n", Crc, CrcInPackage);
        return SANTROLL_CMD_ERR;
    }


    return Cmd;

}

int ParseSantrollMCInfoPackage(uint8_t *pPayload, int PayloadLen)
{
    MC_INFO* pInfo = &gMCInfo;
    int Index = 0;
    if (PayloadLen != 13)
        return -1;
    if (pPayload[Index] < 3)
    {
        Index++;
        pInfo->Vol = ConvertStringToShortBig(pPayload + Index);
        Index += 2;
        pInfo->Cur = ConvertStringToShortBig(pPayload + Index);
        Index += 2;
        pInfo->Pulse = ConvertStringToShortBig(pPayload + Index);
        Index += 2;
        pInfo->Speed = pPayload[Index++];//todo translate to 0.1 km/h
        pInfo->UnderVol = ConvertStringToShortBig(pPayload + Index);
        Index += 2;
        pInfo->CurrentLimit = ConvertStringToShortBig(pPayload + Index);
        Index += 2;
        pInfo->Fault = pPayload[Index++];
    }
    else if (pPayload[Index] == 3)
    {
        Index++;
        pInfo->Manufacturer = pPayload[Index++];
        pInfo->Model = pPayload[Index++];
        pInfo->SwVer = pPayload[Index++];
        pInfo->Vol = ConvertStringToShortBig(pPayload + Index);
        Index += 2;
        pInfo->Cur = ConvertStringToShortBig(pPayload + Index);
        Index += 2;
        pInfo->Pulse = ConvertStringToShortBig(pPayload + Index);
        Index += 2;
        pInfo->Speed = pPayload[Index++]; //todo translate to 0.1 km/h
        pInfo->Fault = pPayload[Index++];
        pInfo->FunctionState = pPayload[Index++];
    }
    return Index;
}
