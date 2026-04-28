
#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "daxiang_protocol.h"
#include "..\utils\co_debug.h"
#include "..\utils\utility.h"
#include "..\iot_app\app_common.h"
extern MC_INFO gMCInfo;

/* CRC16 implementation acording to CCITT standards */
static const unsigned short crc16tab[256]= {
		0x0000,0x1021,0x2042,0x3063,0x4084,0x50a5,0x60c6,0x70e7,
		0x8108,0x9129,0xa14a,0xb16b,0xc18c,0xd1ad,0xe1ce,0xf1ef,
		0x1231,0x0210,0x3273,0x2252,0x52b5,0x4294,0x72f7,0x62d6,
		0x9339,0x8318,0xb37b,0xa35a,0xd3bd,0xc39c,0xf3ff,0xe3de,
		0x2462,0x3443,0x0420,0x1401,0x64e6,0x74c7,0x44a4,0x5485,
		0xa56a,0xb54b,0x8528,0x9509,0xe5ee,0xf5cf,0xc5ac,0xd58d,
		0x3653,0x2672,0x1611,0x0630,0x76d7,0x66f6,0x5695,0x46b4,
		0xb75b,0xa77a,0x9719,0x8738,0xf7df,0xe7fe,0xd79d,0xc7bc,
		0x48c4,0x58e5,0x6886,0x78a7,0x0840,0x1861,0x2802,0x3823,
		0xc9cc,0xd9ed,0xe98e,0xf9af,0x8948,0x9969,0xa90a,0xb92b,
		0x5af5,0x4ad4,0x7ab7,0x6a96,0x1a71,0x0a50,0x3a33,0x2a12,
		0xdbfd,0xcbdc,0xfbbf,0xeb9e,0x9b79,0x8b58,0xbb3b,0xab1a,
		0x6ca6,0x7c87,0x4ce4,0x5cc5,0x2c22,0x3c03,0x0c60,0x1c41,
		0xedae,0xfd8f,0xcdec,0xddcd,0xad2a,0xbd0b,0x8d68,0x9d49,
		0x7e97,0x6eb6,0x5ed5,0x4ef4,0x3e13,0x2e32,0x1e51,0x0e70,
		0xff9f,0xefbe,0xdfdd,0xcffc,0xbf1b,0xaf3a,0x9f59,0x8f78,
		0x9188,0x81a9,0xb1ca,0xa1eb,0xd10c,0xc12d,0xf14e,0xe16f,
		0x1080,0x00a1,0x30c2,0x20e3,0x5004,0x4025,0x7046,0x6067,
		0x83b9,0x9398,0xa3fb,0xb3da,0xc33d,0xd31c,0xe37f,0xf35e,
		0x02b1,0x1290,0x22f3,0x32d2,0x4235,0x5214,0x6277,0x7256,
		0xb5ea,0xa5cb,0x95a8,0x8589,0xf56e,0xe54f,0xd52c,0xc50d,
		0x34e2,0x24c3,0x14a0,0x0481,0x7466,0x6447,0x5424,0x4405,
		0xa7db,0xb7fa,0x8799,0x97b8,0xe75f,0xf77e,0xc71d,0xd73c,
		0x26d3,0x36f2,0x0691,0x16b0,0x6657,0x7676,0x4615,0x5634,
		0xd94c,0xc96d,0xf90e,0xe92f,0x99c8,0x89e9,0xb98a,0xa9ab,
		0x5844,0x4865,0x7806,0x6827,0x18c0,0x08e1,0x3882,0x28a3,
		0xcb7d,0xdb5c,0xeb3f,0xfb1e,0x8bf9,0x9bd8,0xabbb,0xbb9a,
		0x4a75,0x5a54,0x6a37,0x7a16,0x0af1,0x1ad0,0x2ab3,0x3a92,
		0xfd2e,0xed0f,0xdd6c,0xcd4d,0xbdaa,0xad8b,0x9de8,0x8dc9,
		0x7c26,0x6c07,0x5c64,0x4c45,0x3ca2,0x2c83,0x1ce0,0x0cc1,
		0xef1f,0xff3e,0xcf5d,0xdf7c,0xaf9b,0xbfba,0x8fd9,0x9ff8,
		0x6e17,0x7e36,0x4e55,0x5e74,0x2e93,0x3eb2,0x0ed1,0x1ef0
};
//CRC-CCITT (XModem)
unsigned short crc16_ccitt(const char *buf, int len)
{
		int counter;
		unsigned short crc = 0;
	
		for( counter = 0; counter < len; counter++)
				crc = (crc<<8) ^ crc16tab[( (crc>>8) ^ (*(buf++)) )&0x00FF];
	
		return crc;
}

uint16_t CrcSum16(uint8_t* pStart, uint8_t Len)
{
    if (pStart == NULL)
        return 0;
    uint16_t Sum = 0;
    for (int i = 0; i < Len; i++)
    {
        Sum += pStart[i];
    }
    return Sum;
}

int ComposeDaxiangCMD(uint8_t Cmd, unsigned char* pPayload, uint8_t nPayloadLen, unsigned char* pCmdString)
{
    if ((pPayload == NULL&& nPayloadLen>0) || pCmdString == NULL)
        return -1;

    int Index = 0;
    
    pCmdString[Index++] = 0X4F;
    pCmdString[Index++] = 0X2A;
    pCmdString[Index++] = Cmd;
    pCmdString[Index++] = nPayloadLen;

    //fill payload
    if (nPayloadLen > 0 && pPayload != NULL)
    {
        memcpy(pCmdString + Index, pPayload, nPayloadLen);
        Index += nPayloadLen;
    }
    //fill checksum
    uint8_t crc16 = CrcSum16(pCmdString+1, Index-1);
    pCmdString[Index++] = (crc16) & 0xFF;//Check_Sum;
    pCmdString[Index++] = (crc16>>8) & 0xFF;
		
		pCmdString[Index++] = 0X0D;
		pCmdString[Index++] = 0X0A;
		
    return Index;
}

//int ComposeSwitchMotorLock_Daxiang(uint8_t* pBuf, uint8_t bLock)
//{
//    int TotalLen = 0;
//	  uint8_t paylaod[2] = {0xc0,0x00};
//    TotalLen = ComposeDaxiangCMD(DAXIANG_CMD_GET_INFO, paylaod, 2, pBuf); 
//    return TotalLen;
//}

int ComposeGetMCInfo_Daxiang(uint8_t* pBuf)
{
//    int TotalLen = 0;

//    TotalLen = ComposeDaxiangCMD(DAXIANG_CMD_GET_INFO, NULL, 0, pBuf);
//    return TotalLen;
	

    int TotalLen = 0;
	  uint8_t paylaod[2] = {0xc0,0x00};
    TotalLen = ComposeDaxiangCMD(DAXIANG_CMD_GET_INFO, paylaod, 2, pBuf);
    return TotalLen;	
	
	
}

#if 0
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
#endif
int ComposeConfigIOTDetection_Daxiang(uint8_t* pBuf,uint8_t bDetect)
{
    int TotalLen = 0;
 //   TotalLen = ComposeDaxiangCMD(SANTROLL_CMD_SET_DETECT_IOT, &bDetect, 1, pBuf);
    return TotalLen;
}

int ComposeSwitchMotorLock_Daxiang(uint8_t* pBuf, uint8_t bLock)
{
    int TotalLen = 26;
  	uint8_t paylaod[26] = {0xc0,0x00};
	  paylaod[0] |= (1<<6) | ((bLock&0x01)<<1);
		
    TotalLen = ComposeDaxiangCMD(DAXIANG_CMD_SWITCH_MOTOR_LOCK, paylaod, 26, pBuf);
    return TotalLen;
}

int ParseDaxiangPackage(uint8_t* pBuf, int BufLen, uint8_t* pPayload, int MaxPayloadLen, uint8_t* PayloadLen)
{
    int Index = 0;
    uint8_t Head = pBuf[Index]; 
    Index += 1;

    uint8_t Cmd = DAXIANG_CMD_NONE;
	  uint8_t i;
	
		log_warn("Daxaing Package[%d]:\n",BufLen);//debug info 
		for(i = 0; i < BufLen;i++)                // 
				log_warn("0X%02X, ",pBuf[i]);         //	
		log_warn("\n"); 
	  
	  for(i = 0; i < BufLen;i++)                //find header 
	      if(pBuf[0+i] == DAXIANG_CMD_HEAD && (pBuf[1+i] == DAXIANG_MC_ADDR))
					break;
				
		Index = i;
		Head = pBuf[Index++];
				
    if (Head != DAXIANG_CMD_HEAD || pBuf[Index++]!= DAXIANG_MC_ADDR)
    {   
			  log_warn("\n Wrong Daxaing MC package head ..................\n");
        return DAXIANG_CMD_ERR;
    }

    Cmd = pBuf[Index++];
    uint8_t Len = pBuf[Index++];
    if (Len + DAXIANG_CMD_FIX_LEN > BufLen)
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
    uint16_t Crc = CrcSum16(pBuf+1+i, Index - 1-i);
    uint16_t CrcInPackage = *((uint16_t *)(pBuf+Index));
    if (Crc != CrcInPackage)
    {
        log_warn("ParseDaxiangPackage CRC mismatch, expect CRC= 0x%x , got CRC= 0x%x  .......\n", Crc, CrcInPackage);
        return DAXIANG_CMD_ERR;
    }

    return Cmd;
}

int ParseDaxiangMCInfoPackage(uint8_t *pPayload, int PayloadLen)
{
    MC_INFO* pInfo = &gMCInfo;
    int Index = 0;
    if (PayloadLen != 0x0B)
        return -1;
		
		pInfo->Vol = 0;

		pInfo->Fault      = pPayload[Index];
		Index += 1;
		pInfo->bWheelLock = ((pPayload[Index]>>1) & 0X01);
	 // pInfo->SpeedLimit = ((pPayload[Index]>>3) & 0X07);
		pInfo->Model      = ((pPayload[Index]>>6) & 0X03);
		
		Index += 1;
		pInfo->Pulse      = ConvertStringToShortSmall(pPayload+Index);
		
		log_warn("ParseDaxiangMCInfoPackage Pulse = %d ,bWheelLock= 0x%x.......\n",pInfo->Pulse,pInfo->bWheelLock );
		return Index;
}