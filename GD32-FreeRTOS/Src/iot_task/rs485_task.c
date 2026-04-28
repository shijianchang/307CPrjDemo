/**
 * @file rs485_task.c
 * @author eason (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2023-03-03
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#include "FreeRTOS.h"                   // Keil::RTOS:FreeRTOS:Core
#include "task.h"                       // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "..\utils\co_debug.h"
#include "rs485_task.h"
#include "gd32f30x.h"
#include "..\iot_driver\bsp_dr_rs485_uart.h"
#include "..\utils\ringbuf.h"
#include "semphr.h"
#include "..\iot_app\app_common.h"
#include "..\iot_driver\interface_driver.h"
#include "..\utils\utility.h"

TaskHandle_t RS485TaskHandle;

struct ringbuf_t* RxBuffer485;
struct ringbuf_t* TxBuffer485;
extern uint8_t RxBufferTmp[RS485_RX_BUF_SIZE];//can not operate ringbuffer in ISR
uint8_t ReadReg[100] = { 0 };
ModbusRWHead RWHead;
//EventGroupHandle_t RS485AckEvent = NULL;
SemaphoreHandle_t RxSemaphore = NULL;

extern IOT_Info gIOTInfo;
MC_INFO gMCInfo;

void MCInit()
{
    memset(&gMCInfo, 0, sizeof(gMCInfo));
    gMCInfo.SwVer = 1;
    gMCInfo.SpeedLimit = 0x0F;
}


uint8_t CmdStr[256] = { 0 };

uint8_t RS485ReadWriteReg(ModbusRWHead* Head, uint8_t* pReadReg, uint8_t* pWriteReg, uint8_t MaxWriteDataLen) //byte unit
{
    if (xSemaphoreTake(RxSemaphore, portMAX_DELAY) == pdFALSE)
    {
        log_error_t("abnormal condition\r\n");
    }
   
    uint8_t Ret = 0;
    if (Head->FunCode == MODBUS_READ_MULTI_FUN_CODE)
    {
        //log_debug("RS485ReadWriteReg: Reading Register.........\r\n");
        
        memset(CmdStr, 0, sizeof(CmdStr));
        if ((Ret=ComposeReadMultiRegisterCmd(CmdStr, Head->Type, Head->Addr, Head->RegCount) )> 0)
        {
            memset(ReadReg, 0, sizeof(ReadReg)); 
            memset(&RWHead, 0, sizeof(RWHead));

            Send485Cmd(CmdStr, Ret, false);

            vTaskDelay(pdMS_TO_TICKS(RS485_TIMEOUT_MS));

            if (RWHead.ByteCount > 0 && RWHead.ByteCount == Head->ByteCount)
            {
                memcpy(pReadReg, ReadReg, RWHead.ByteCount);
                Ret = RWHead.ByteCount;
                //log_debug("RS485ReadWriteReg: Read %d bytes successfully.........\r\n", RWHead.ByteCount);
               
            }
            else
            {
                Ret = 0;
                log_debug("RS485ReadWriteReg: Read %d bytes failed, actually read %d bytes.........\r\n", Head->ByteCount,RWHead.ByteCount);
            }
           //dump_hex(ReadReg, RWHead.ByteCount);
        }

    }
    else if (Head->FunCode == MODBUS_WRITE_MULTI_FUN_CODE)
    {
        log_debug_t("RS485ReadWriteReg: Writing Register.........\r\n");
        memset(CmdStr, 0, sizeof(CmdStr));

        if ((Ret = ComposeWriteMultiRegisterToMC(CmdStr, Head, pWriteReg, MaxWriteDataLen)) > 0)
        {
            memset(&RWHead, 0, sizeof(RWHead));
            Send485Cmd(CmdStr, Ret,true);

            vTaskDelay(pdMS_TO_TICKS(RS485_TIMEOUT_MS));

            if (RWHead.RegCount == Head->RegCount)//write success
            {
                Ret = RWHead.ByteCount;
                log_debug("RS485ReadWriteReg: Written %d bytes successfully.........\r\n", RWHead.ByteCount);
            }
            else
            {
                log_debug("RS485ReadWriteReg: Writing Register failed,sending Regcount=%d, Response reg count=%d.........\r\n", Head->RegCount, RWHead.RegCount);
                Ret = 0;
            }
        }       
    }

    xSemaphoreGive(RxSemaphore);
    return Ret;
}


void Send485Cmd(uint8_t *CmdStr,uint8_t Len, bool bLog)
{
    if (CmdStr == NULL)
        return;

    if (bLog)
    {
        log_info_t("Sending 485 CMD\r\n");
        dump_hex(CmdStr,Len);
    }

    //RS485RespBufUsedLen = 0; //new cmd

    HALRS485Send((char*)CmdStr, Len);

    return;
}

void ProcessRxData(pringbuf_t pRxBuf)
{
    if (pRxBuf == NULL)
        return;

    static uint8_t RS485RespBuf[BUFFER_LEN_MAX] = { 0 }; //only need one buf,since do not allow to handle more than one 485 cmd at the same time

    int length = ringbuf_bytes_used(pRxBuf);
    if (length <= sizeof(RS485RespBuf))
    {
        memset(RS485RespBuf, 0, sizeof(RS485RespBuf));

        ringbuf_memcpy_from_no_change(RS485RespBuf, pRxBuf, length);
        //log_debug_t("Received 485 package:  ");
        //dump_hex(RS485RespBuf, length);

        if (AT_cmd_parse((char*)RS485RespBuf)) //debug AT
        {
            //HALRS485Send((char*)RS485RespBuf, length); //echo
            char temp[] = "\r\ncmd match\r\n";
            HALRS485Send(temp, strlen(temp));

            memset(RS485RespBuf, 0, sizeof(RS485RespBuf));
            ringbuf_drop(pRxBuf, length);
            return;
        }
				
        if (gIOTInfo.ViechleModel == VIECHLE_DAXIANG)
				{
            static uint8_t Payload[20] = { 0 };
            memset(Payload, 0, sizeof(Payload));
            uint8_t PayloadLen = 0;
							
            int Cmd = ParseDaxiangPackage(RS485RespBuf, length, Payload,sizeof(Payload),&PayloadLen);
            length = PayloadLen + DAXIANG_CMD_FIX_LEN;
            if (Cmd == -1) //package is too short
            {
                return;
            }
            else if (Cmd == -2) 
            {
                log_warn("ProcessRxData, Payload Len %d is not enough\n", sizeof(Payload));
                ringbuf_drop(pRxBuf, length);
                return;
            }
            else //valid package
            {
                ringbuf_memcpy_from(RS485RespBuf, pRxBuf, length); //length may be adjusted 
            }
					
            switch (Cmd)
            {
            case DAXIANG_CMD_GET_INFO:
                if (ParseDaxiangMCInfoPackage(Payload, PayloadLen) > 0)
                {
                }
                break;

            default:
               break;
            }						
				}
        else if (gIOTInfo.ViechleModel == VIECHLE_MOPED)
        {
            static uint8_t Payload[20] = { 0 };
            memset(Payload, 0, sizeof(Payload));
            uint8_t PayloadLen = 0;

            int Cmd = ParseSantrollPackage(RS485RespBuf, length, Payload,sizeof(Payload),&PayloadLen);
            length = PayloadLen + SANTROLL_CMD_FIX_LEN;
            if (Cmd == -1) //package is too short
            {
                return;
            }
            else if (Cmd == -2) 
            {
                log_warn("ProcessRxData, Payload Len %d is not enough\n", sizeof(Payload));
                ringbuf_drop(pRxBuf, length);
                return;
            }
            else //valid package
            {
                ringbuf_memcpy_from(RS485RespBuf, pRxBuf, length); //length may be adjusted 
            }

            switch (Cmd)
            {
            case SANTROLL_CMD_GET_INFO:
                if (ParseSantrollMCInfoPackage(Payload, PayloadLen) > 0)
                {
                }
                break;

            default:
               break;
            }
        }
        else if (gIOTInfo.ViechleModel == VIECHLE_C5)
        {
            int FunCode = CheckPackageValid(RS485RespBuf, &length);
            if (FunCode == -1) //package is too short
            {
                return;
            }
            else if (FunCode == -2) //invalid function code
            {
                ringbuf_drop(pRxBuf, length);
                return;
            }
            else //valid package
            {
                ringbuf_memcpy_from(RS485RespBuf, pRxBuf, length); //length may be adjusted in CheckPackageValid
            }

            if (FunCode == MODBUS_READ_MULTI_FUN_CODE) //read
            {
                memset(ReadReg, 0, sizeof(ReadReg));
                if (ParseReadResponse(RS485RespBuf, ReadReg, sizeof(ReadReg), &RWHead) < 0)
                {
                    memset(&RWHead, 0, sizeof(RWHead));
                }
            }
            else if (FunCode == MODBUS_WRITE_MULTI_FUN_CODE) //write
            {
                if (ParseWriteResponse(RS485RespBuf, &RWHead) < 0)
                {
                    memset(&RWHead, 0, sizeof(RWHead));
                }
            }
        }
    }
    else
    {
        log_warn("ProcessRxData, RS485RespBuf is too short, ringbuf used %d bytes\n ", length);
        return;
    }
}


/**
 * @brief 
 * 
 * @param argument 
 */
void RS485_Task(void *argument)
{  
    static uint32_t RxCount=0;
    RxSemaphore = xSemaphoreCreateMutex();
    if (RxSemaphore == NULL)
    {
        log_error_t("RxSemaphore Create Failed!\r\n");
    }
    else
    {
        xSemaphoreGive(RxSemaphore); //set to 1 
    }

//  RS485AckEvent = xEventGroupCreate();
//  if (RS485AckEvent != NULL)
//  {
//      xEventGroupClearBits(RS485AckEvent, RS485_ACK_EVENT_BIT);
//  }

    HALRS485Send("RS485 TASK STARTED\n", 19);

    while (1)
    {
        /* code */
        // log_debug("rs485 s > AT+rs485?\r");
        BaseType_t xReturn = pdFALSE;

        xReturn = xQueueReceive(RS485QueueHandle, /* 娑堟伅闃熷垪鐨勫彞鏌?*/
            &RxCount, /* 鍙戦�佺殑娑堟伅鍐呭 */
            portMAX_DELAY);   /* 绛夊緟鏃堕棿 涓�鐩寸瓑 */

        if (pdTRUE == xReturn)
        {
            gTaskAliveMonitor.RS485TaskTime = rtc_time_get();

            //log_info_t("in RS485_Task.RxCount=%d, %s,0x%2x \n", RxCount, RxBufferTmp, RxBufferTmp[0]);

            if(ringbuf_memcpy_into(RxBuffer485,RxBufferTmp , RxCount)!=NULL)
            {
                ProcessRxData(RxBuffer485);
            }
            else
            {
                log_warn("ringbuf_memcpy_into failed in RS485_Task.\n");
            }

            memset(RxBufferTmp, 0, RxCount);
            RxCount = 0;
            
            vTaskDelay(200);
            gTaskAliveMonitor.RS485TaskTime = 0;
        }
    }
}


int SetStartModeToMC(StartMode Mode)
{
    MCCtrlData OrgRegData;

    //read the current reg data on 0xA100
    ModbusRWHead Head;
    Head.Type = MODBUS_SLAVE_MC;
    Head.Addr = MC_CONTROL_ADDR;
    Head.FunCode = MODBUS_READ_MULTI_FUN_CODE;
    Head.RegCount = 1;
    Head.ByteCount = 2;

    if (RS485ReadWriteReg(&Head,(uint8_t*)&OrgRegData, NULL, 0) == Head.ByteCount)
    {
        OrgRegData.HighByte.Bits.Bit5 = (Mode == START_MODE_ZERO) ? 0 : 1;

        Head.FunCode = MODBUS_WRITE_MULTI_FUN_CODE;
        if (RS485ReadWriteReg(&Head, NULL, (uint8_t*)&OrgRegData, sizeof(OrgRegData)) == Head.ByteCount)
        {
            return 0;
        }
        else
        {
            return -2;
        }
    }
    else
    {
        return -1;
    }
}


int LockMotorC5(bool bLock)
{
    MCCtrlData RegData;
    ModbusRWHead Head;
    Head.Type = MODBUS_SLAVE_MC;
    Head.Addr = MC_CONTROL_ADDR;
    Head.FunCode = MODBUS_WRITE_MULTI_FUN_CODE;
    Head.RegCount = 1;
    Head.ByteCount = 2;

    //限速15 非零启动 混合模式
    RegData.HighByte.Byte = bLock?(uint8_t)0xF7: (uint8_t)0xF4;
    RegData.LowByte = gMCInfo.SpeedLimit;

    int Retry = 5;
    while (Retry-- > 0)
    {
        if (RS485ReadWriteReg(&Head, NULL, (uint8_t*)&RegData, sizeof(RegData)) == Head.ByteCount)
        {
            log_debug("LockMotorC5, Lock/unlock success~~~~~~~~~~~~~~\n");
            return 0;
        }
        else
        {
            log_debug("LockMotorC5 write bytes count is wrong, write reg count=%d~~~~~~~~~~~~~~\n", Head.ByteCount);
        }
    }

    return -1;
}
int QuerySpeedC5(void)
{
    if (GetACCState() == 0)
    {
        //log_debug("QuerySpeedC5, ACC off,return\r\n");
        gMCInfo.Speed = -1;
        return -1;
    }
        
    ModbusRWHead Head;
    //uint8_t ReadRegDataFake[24] = { 0xC0, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x12, 0x00, 0x1A, 0x00, 0x00, 0x00, 0x01 };
    uint8_t ReadRegData[24] = { 0 };
    Head.Type = MODBUS_SLAVE_MC;
    Head.Addr = MC_CONTROL_ADDR; //must read from start, the MC will response 24 bytes starting from A100, no matter this value is
    Head.FunCode = MODBUS_READ_MULTI_FUN_CODE;
    Head.RegCount = 12; //from A100 to A10B 
    Head.ByteCount = 24;

    int Retry = 5;
    while (Retry-- > 0)
    {
        if (RS485ReadWriteReg(&Head, ReadRegData, NULL, 0) == Head.ByteCount)
        {
            //log_debug("QuerySpeed,  success~~~~~~~~~~~~~~\n");
            gMCInfo.Speed = CalcSpeed(ReadRegData, sizeof(ReadRegData));
            return 0;
        }
        else
        {
            log_debug("QuerySpeed read bytes count is wrong, read reg count=%d~~~~~~~~~~~~~~\n", Head.ByteCount);
        }
    }
    gMCInfo.Speed = -1;
    return -1;
}
