#include "gd32f30x.h"
#include "FreeRTOS.h" // Keil::RTOS:FreeRTOS:Core
#include "task.h"     // Keil::RTOS:FreeRTOS:Core
#include <limits.h>
#include "mqtt_protocol.h"
#include "..\utils\co_debug.h"
#include "..\utils\utility.h"
#include "..\iot_app\app_sm.h"
#include "..\utils\c_defs.h"
#include "..\iot_driver\hal_dr_rtc.h"
#include "..\iot_driver\interface_driver.h"
#include "..\ota_mode\config_op.h"
#include "..\iot_task\rs485_task.h"
#include "..\iot_task\bg_task.h"
//MQTT payload compose and parse

extern LTE_STATE    gLteCurrentState;
extern GPS_INFO     gGPSInfo;
extern IOT_Info     gIOTInfo;
extern MC_INFO      gMCInfo;
extern OTA_Info     gOtaStat;
extern OTA_PARAM    gOTAParam;
extern MQTT_STATE   gMQTTInfo;

extern char RecvATString[RESPONSE_LEN_NO_GPS];
extern char ftp_cmd_str[128];
extern uint8_t gRebootCount;
extern uint8_t gFaultRecords[10];
extern uint8_t gCurFaultIndex;
uint8_t   gbInFindingReport=0;
int ComposeCMD(uint8_t Cmd, unsigned char* pPayload, int nPayloadLen, unsigned char* pCmdString)
{
    static int SeqNo = 0;
    if (pPayload == NULL || pCmdString==NULL)
        return -1;

    uint16_t TotalLen = nPayloadLen + CMD_FIX_LEN;

    pCmdString[CMD_OFFSET_HEAD]             = (CMD_HEAD>>8)&0xFF;
    pCmdString[CMD_OFFSET_HEAD+1]           =  CMD_HEAD & 0xFF;

    pCmdString[CMD_OFFSET_PAYLOAD_LEN]      = (TotalLen >> 8) & 0xFF;;
    pCmdString[CMD_OFFSET_PAYLOAD_LEN + 1]  =  TotalLen &0xFF;

    pCmdString[CMD_OFFSET_VERSION]          = PROTOCOL_VERSION;

    pCmdString[CMD_OFFSET_CMD]              = (uint8_t)Cmd;
    pCmdString[CMD_OFFSET_SEQ]              = SeqNo++;

    //fill payload
    memcpy(pCmdString + CMD_OFFSET_PAYLOAD, pPayload, nPayloadLen);

    //fill checksum
    int CheckSumOffset = CMD_OFFSET_PAYLOAD + nPayloadLen;
    unsigned short Check_Sum = fd_crc16(0,pCmdString + CMD_OFFSET_PAYLOAD_LEN, CMD_FIX_LEN + nPayloadLen-4);
    pCmdString[CheckSumOffset] = (Check_Sum>>8) & 0xff;
    pCmdString[CheckSumOffset+1] = Check_Sum & 0xff;

    return CMD_FIX_LEN + nPayloadLen;
}

int ComposeLoginPackage(uint8_t* pBuf)
{
    int Index = 0;
    int TotalLen = 0;
    static uint8_t pPayload[50] = { 0 };
    uint32_t HWInfo = 0x11;
    uint32_t SupportInfo = 1;
    unsigned char DeviceId[8] = { 0 };
    unsigned char CCID[10] = { 0 };

    if (StringToBCD(gLteCurrentState.IMEI, DeviceId) >= 0) //use IMEI as device ID
    {
        memcpy(pPayload + Index, DeviceId+3, 5); //last 5 bytes
       
    }
    Index += 5;

    ConvertIntToStringBig(GetSystemTime(), pPayload + Index);
    Index += 4;

    pPayload[Index++] = gLteCurrentState.LoginReason;

    if (StringToBCD(gLteCurrentState.CCID, CCID) >= 0) //No IMSI,pass CCID
    {
        memcpy(pPayload + Index, CCID + 2, 8);
        
    }
    Index += 8;

    memcpy(pPayload + Index, DeviceId, 8);
    Index += 8;

    pPayload[Index++] = 0; //reserve
    pPayload[Index++] = 0; //reserve

    memcpy(pPayload + Index, "XC", 2); //vendor code
    Index += 8; //fix to 8 bytes

    pPayload[Index++] = MAJOR_VERSION; //major sw version
    pPayload[Index++] = MINOR_VERSION; //minor sw version

    pPayload[Index++] = 'H';
    pPayload[Index++] = '-';
    ConvertIntToStringBig(HWInfo, pPayload + Index);
    Index += 4;

    pPayload[Index++] = 'S';
    pPayload[Index++] = '-';
    ConvertIntToStringBig(SupportInfo, pPayload + Index);
    Index += 4;

    TotalLen = ComposeCMD(SERVER_CMD_LOGIN, pPayload, Index, pBuf);
    return TotalLen;
}

int ComposeRegisterPackage(uint8_t* pBuf)
{
    int TotalLen = 0;

    TotalLen = ComposeCMD(SERVER_CMD_REGISTER, (uint8_t*)gLteCurrentState.IMEI, 15, pBuf);
    return TotalLen;
}

int ComposeReportLocationPackage(uint8_t* pBuf)
{
    int Index = 0;
    int TotalLen = 0;
    static uint8_t pPayload[200] = { 0 };

    memset(pPayload,0,sizeof(pPayload));
    unsigned char DeviceId[8] = { 0 };
    if (StringToBCD(gLteCurrentState.IMEI, DeviceId) >= 0) //use IMEI as device ID
    {
        memcpy(pPayload + Index, DeviceId + 3, 5); //last 5 bytes
        Index += 5;
    }

    ConvertIntToStringBig(GetSystemTime(), pPayload + Index);
    Index += 4;

    int Lati = gGPSInfo.latitude_value * 60 * 30000;
    if(gGPSInfo.latitude=='N')
        ConvertIntToStringBig(Lati, pPayload + Index);
    else
        ConvertIntToStringBig(0- Lati, pPayload + Index);
    Index += 4;

    int Longti = gGPSInfo.longtitude_value * 60 * 30000;
    if (gGPSInfo.longtitude == 'E')
        ConvertIntToStringBig(Longti, pPayload + Index);
    else
        ConvertIntToStringBig(0- Longti, pPayload + Index);
    Index += 4;

    memset(pPayload + Index, 0, 2);//海拔 无效
    Index +=2;

    pPayload[Index++] =(uint8_t) (gGPSInfo.azimuth_angle/2); //运动方位角 360度除以2
    pPayload[Index++] = (uint8_t)(gGPSInfo.speed ); //运动速度

    s_adc_value AdcValue;
    get_voltage(&AdcValue);
    uint8_t BackupBatSoc = BackupBatVol2SOC(AdcValue.small_Bat);
    uint16_t SignalState = 0x1 | (gGPSInfo.StarNum << 2) | ((BackupBatSoc / 10) << 6) | (((gLteCurrentState.Csq+109)/2+2)/2 << 10);

    ConvertShortToStringBig(SignalState, pPayload + Index);
    Index += 2;

    ConvertShortToStringBig(0, pPayload + Index);//MMC 无效
    Index += 2;

    ConvertShortToStringBig(0, pPayload + Index);//MNC 无效
    Index += 2;

    uint16_t TempShort =(uint16_t) gLteCurrentState.LAC; //LAC
    ConvertShortToStringBig(TempShort, pPayload + Index);
    Index += 2;

    TempShort = (uint16_t)gLteCurrentState.CellId; //cellid
    ConvertShortToStringBig(TempShort, pPayload + Index);
    Index += 2;

    pPayload[Index++] = 0; //soc % percentage

    ConvertShortToStringBig(0, pPayload + Index);//left SOC mAh
    Index += 2;

    pPayload[Index++] = 0; //soh

    ConvertShortToStringBig(0, pPayload + Index);//battery cycle
    Index += 2;

    pPayload[Index++] = (uint8_t)gMCInfo.Cur*10; //current
    pPayload[Index++] = 0; //ECU Temperature

    uint16_t MainBatVol= (uint16_t)(AdcValue.big_Bat*1000); //mV
    ConvertShortToStringBig(MainBatVol, pPayload + Index);//main battery voltage
    Index += 2;

    ConvertShortToStringBig(gMCInfo.Mileage, pPayload + Index);//total mileage
    Index += 4;

    ConvertShortToStringBig(gMCInfo.SingleRideMileage, pPayload + Index);//single order mileage
    Index += 4;

    uint16_t Speed = (gMCInfo.Speed != 0) ? gMCInfo.Speed : (uint16_t)gGPSInfo.speed;
    ConvertShortToStringBig(Speed, pPayload + Index);//speed
    Index += 2;

    uint16_t val = 0;
    val = GetVechicleStatus();
    ConvertShortToStringBig(val, pPayload + Index);//veichle state
    Index += 2;

    pPayload[Index++] = 0; //TLV

    TotalLen = ComposeCMD(SERVER_CMD_LOCATION, pPayload, Index, pBuf);
    return TotalLen;
}

int ComposeHeatbeatPackage(uint8_t* pBuf)
{
    int Index = 0;
    int TotalLen = 0;
    static uint8_t pPayload[50] = { 0 };

    unsigned char DeviceId[8] = { 0 };
    if (StringToBCD(gLteCurrentState.IMEI, DeviceId) >= 0) //use IMEI as device ID
    {
        memcpy(pPayload + Index, DeviceId + 3, 5); //last 5 bytes
        Index += 5;
    }

    s_adc_value AdcValue;
    get_voltage(&AdcValue);
    uint8_t BackupBatSoc = BackupBatVol2SOC(AdcValue.small_Bat);
    uint8_t GPSState = 0;

    if (gGPSInfo.GPSState == GPS_NOT_START || gGPSInfo.GPSState == GPS_RESTART)
        GPSState = 0;
    else if (gGPSInfo.GPSState == GPS_FAIL)
        GPSState = 2;
    else if (gGPSInfo.GPSState == GPS_NORMAL)
        GPSState = 1;

    uint8_t StarNum = gGPSInfo.StarNum>16 ? 0xF: (gGPSInfo.StarNum&0xF);
    log_debug("StarNum=%d\r\n", StarNum);
    uint16_t SignalState = GPSState | (StarNum << 2) | (((BackupBatSoc / 10)&0xF) << 6) | ((((gLteCurrentState.Csq + 111) / 2 + 2) / 2)&0xf << 10);

    ConvertShortToStringBig(SignalState, pPayload + Index);
    Index += 2;

    uint16_t val = 0;
    val = GetVechicleStatus();
    ConvertShortToStringBig(val, pPayload + Index); //车辆状态
    Index += 2;

    uint16_t VolInt = (uint16_t)AdcValue.big_Bat * 1000;
    ConvertShortToStringBig(VolInt, pPayload + Index);//大电池电压
    Index += 2;

    pPayload[Index++] = 0; //soc

    ConvertShortToStringBig(0, pPayload + Index);//剩余容量
    Index += 2;

    pPayload[Index++] = gRebootCount; //TLV
    pPayload[Index++] = gCurFaultIndex; //TLV
    memcpy(pPayload + Index, gFaultRecords, sizeof(gFaultRecords));
    Index += sizeof(gFaultRecords); 

    TotalLen = ComposeCMD(SERVER_CMD_HB, pPayload, Index, pBuf);
    return TotalLen;
}

int ComposeAlarmPackage(uint8_t* pBuf, ALARM_TYPE Alarm)
{
    int Index = 0;
    int TotalLen = 0;
    static uint8_t pPayload[50] = { 0 };

    memset(pPayload, 0, sizeof(pPayload));
    unsigned char DeviceId[8] = { 0 };
    if (StringToBCD(gLteCurrentState.IMEI, DeviceId) >= 0) //use IMEI as device ID
    {
        memcpy(pPayload + Index, DeviceId + 3, 5); //last 5 bytes
    }
    Index += 5;

    ConvertIntToStringBig(GetSystemTime(), pPayload + Index);
    Index += 4;

    pPayload[Index++] = (uint8_t)(Alarm); 

    ConvertIntToStringBig(gIOTInfo.Warning, pPayload + Index);
    Index += 4;

    memcpy(pPayload + Index, gFaultRecords, 8);
    Index += 8; //only report 8 bytes due to length

    TotalLen = ComposeCMD(SERVER_CMD_ALERT, pPayload, Index, pBuf);
    return TotalLen;
}

int ParsePackage(uint8_t* pBuf,int BufLen, uint8_t* pPayload,int MaxPayloadLen,uint32_t* PayloadLen)
{
    uint16_t Head = pBuf[CMD_OFFSET_HEAD] << 8 | pBuf[CMD_OFFSET_HEAD + 1];
    uint16_t Len = 0;
    uint8_t Cmd = 0;

    if (Head != CMD_HEAD)
        log_warn("Wrong MQTT MSG head ..................\n");

    Len = pBuf[CMD_OFFSET_PAYLOAD_LEN] << 8 | pBuf[CMD_OFFSET_PAYLOAD_LEN + 1];
		log_debug_t("SJC ParsePackage PackageLen:%02X\r\n",Len);
    //need to handle the package seperate, todo, ringbuf to store
    if (BufLen < Len)
    {
        log_warn("MQTT MSG package is imcomplete, expect %d bytes, got %d bytes .......\n", Len, BufLen);
        return -1;
    }

    //check crc
    uint16_t Crc = fd_crc16(0,pBuf + 2, Len - 4);
    uint16_t CrcInPackage = (pBuf[Len - 2] << 8) | pBuf[Len-1];

    if (Crc != CrcInPackage)
    {
        log_warn("MQTT MSG package CRC mismatch, expect CRC= 0x%x , got CRC= 0x%x  .......\n", Crc, CrcInPackage);
        return -2;
    }

    Cmd = pBuf[CMD_OFFSET_CMD];     // &0x0F; //if > 0x80 ,remvoe 0x80, otherwise, no change
    if ((Cmd >> 4) == 0x8)
    {
        Cmd = Cmd & 0x0F;
    }
    Len = (Len- CMD_FIX_LEN) > MaxPayloadLen ? MaxPayloadLen : (Len - CMD_FIX_LEN);

    memcpy(pPayload, pBuf + CMD_OFFSET_PAYLOAD, Len);
    *PayloadLen = Len;

    return Cmd;
}

void ParseLoginAckPackage(uint8_t* pBuf,int BufLen)
{
    //pBuf is payload
    if (BufLen < 5)
    {
        log_warn("ParseLoginAckPackage failed, len=%d........\n", BufLen);
        return;
    }

//  uint32_t ServerTime = 0;
    if (pBuf[0] == 0) //login success
        gLteCurrentState.LteState = SERVER_LOGIN;
    else
        log_warn("ParseLoginAckPackage failed, login result=%d........\n", pBuf[0]);
    //ServerTime = ConvertStringToIntBig(pBuf + 1);
    return;
}
void ParseRegisterAckPackage(uint8_t* pBuf, int BufLen)
{
    //pBuf is payload
    if (BufLen < 5)
    {
        log_warn("ParseRegisterAckPackage failed, len=%d........\n", BufLen);
        return;
    }

    //  uint32_t ServerTime = 0;
    if (pBuf[0] == 0) //login success
        gLteCurrentState.LteState = SERVER_REGISTERED;
    else
        log_warn("ParseRegisterAckPackage failed, login result=%d........\n", pBuf[0]);

    return;
}


void ParseRemotePlayPromptCmd(uint8_t* pBuf, int BufLen)
{
    int VoiceIndex = pBuf[0] & 0xFF;

    static char msgId[40] = { 0 };
    uint8_t MsgLen = BufLen - 1;
    memcpy(msgId, pBuf + 1, BufLen - 1);
    
    if (BufLen < 2)
    {
        log_warn("ParseLoginAckPackage failed, len=%d........\n", BufLen);
        MQTTSendPlayVoiceAck(0, VoiceIndex, msgId, MsgLen);
        return;
    }

    switch (VoiceIndex)
    {
        case 1:
            PlayVoiceTTS("欢迎使用共享电单车", 1);
            break;
        case 2:
            PlayVoiceTTS("没电了，请换一辆", 1);
            break;
        case 3:
            PlayVoiceTTS("骑出运营区，请尽快返回", 1);
            break;
        case 4:
            PlayVoiceTTS("报警音，车辆未解锁，请扫描骑行", 1);
            break;
        case 5:
            PlayVoiceTTS("嗨，主人，我在这里哦", 1);
            break;
        case 6:
            PlayVoiceTTS("还车成功，欢迎再次使用共享电单车", 1);
            break;
        case 7:
            PlayVoiceTTS("寻车提示音", 1);
            break;
        case 8:
            PlayVoiceTTS("临时锁车", 1);
            break;
        case 9:
            PlayVoiceTTS("当前不在停车点，请在手机上查看停车点", 1);
            break;
        case 10:
            PlayVoiceTTS("电池锁已打开", 1);
            break;
        case 11:
            PlayVoiceTTS("电池锁已关闭", 1);
            break;
        case 12:
            PlayVoiceTTS("距离服务区过远，车辆已断电", 1);
            break;
        case 13:
            break;
        case 14:
            PlayVoiceTTS("已超速，请注意减速慢行", 1);
            break;
        case 15:
            PlayVoiceTTS("我是铃声 丁丁丁", 1);
        case 16:
            PlayVoiceTTS("已驶入禁行区，车辆已断电", 1);
            break;
        case 17:
            PlayVoiceTTS("请注意，即将驶出运营区", 1);
            break;
        default:
            break;
    }

    MQTTSendPlayVoiceAck(1, VoiceIndex, msgId, MsgLen);
}


void ParseRemoteControlCmd(uint8_t* pBuf, int BufLen)
{
    static char msgId[40] = { 0 };
    uint8_t MsgLen= BufLen - 1;
    memcpy(msgId, pBuf + 1, BufLen - 1);

    REMOTE_CONTROL_CMD Cmd = (REMOTE_CONTROL_CMD)(pBuf[0] & 0xFF);

    if (BufLen < 2)
    {
        log_warn("[ParseRemoteControlCmd]ParseLoginAckPackage failed, len=%d........\n", BufLen);
        MQTTSendRemoteCtrlAck(0, msgId, MsgLen);
        return;
    }
    
    int AckResult = 1;
    int Count = 0;
    switch (Cmd)
    {
        case REMOTE_CTRL_LOCK:
            if (gIOTInfo.IotState != DEVICE_STATE_LOCK)
            {
                gIOTInfo.IotState = DEVICE_STATE_UNLOCK2LOCK;
            }
            else
            {
                AckResult = 2;
            }
            break;

        case REMOTE_CTRL_UNLOCK: //UNLOCK AND POWER OFF ACC

            gIOTInfo.IotState = DEVICE_STATE_UNLOCK_POWER_OFF;
            SaveIOTConfig(&gIOTInfo);
            break;

        case REMOTE_CTRL_REBOOT:
            MQTTSendRemoteCtrlAck(1, msgId, MsgLen);
            vTaskDelay(300);
            RebootSystem(0x11); //not abnormal fault
            break;

        case REMOTE_CTRL_REPORT_LOCATION:
            TriggerGPSReport();
            break;

        case REMOTE_CTRL_USER_FIND:
			if(hal_get_acc())
			{
				PlayVoiceTTS("车辆在这里，车辆在这里", 1);
			}
			else
			{
				gbInFindingReport = 1;
				hal_acc_en(ON);
				PlayVoiceTTS("车辆在这里，车辆在这里", 1);
				vTaskDelay(2000);
				hal_acc_en(OFF);
				gbInFindingReport = 0;
            
			}
            break;

        case REMOTE_CTRL_FORCE_LOCK:
            if (gIOTInfo.IotState != DEVICE_STATE_LOCK)
            {
                gIOTInfo.IotState = DEVICE_STATE_FORCE_UNLOCK2LOCK;
            }
            else
            {
                AckResult = 2;
            }
            break;

        case REMOTE_CTRL_FORCE_UNLOCK:
            /*if (gIOTInfo.IotState == DEVICE_STATE_LOCK)
            {
                gIOTInfo.IotState = DEVICE_STATE_FORCE_LOCK2UNLOCK;
            }
            else
            {
                AckResult = 0;
            }*/
            if (gIOTInfo.IotState != DEVICE_STATE_UNLOCK )
            {
                gIOTInfo.IotState = DEVICE_STATE_LOCK2UNLOCK;
            }
            else
            {
                AckResult = 2;
            }
            break;
        case REMOTE_CTRL_REPORT_BMS:
            break;
        case REMOTE_CTRL_UNLOCK_BAT:
            if(GetLockSwitchState(1) == 1)
            {
                hal_motor_reverse();
                //vTaskDelay(pdMS_TO_TICKS(500));
                Count = 0;
                while (GetLockSwitchState(1) == 0 && Count++ < 50)  //need timeout
                {
                    vTaskDelay(pdMS_TO_TICKS(100));
                }
                vTaskDelay(pdMS_TO_TICKS(200));
                hal_motor_stop();

                vTaskDelay(pdMS_TO_TICKS(500));
                hal_motor_forward();
                vTaskDelay(pdMS_TO_TICKS(500));
                hal_motor_stop();
                vTaskDelay(pdMS_TO_TICKS(200));
            }
            
            if (GetLockSwitchState(1) == 1)//still locked
            {
                gIOTInfo.Warning |= 1 << DEVICE_WARNING_BAT_LOCK;
            }
            else
            {
                gIOTInfo.Warning &= ~(1 << DEVICE_WARNING_BAT_LOCK);
            }
            
            break;
        case REMOTE_CTRL_LOCK_BAT:
            hal_motor_forward();
            vTaskDelay(pdMS_TO_TICKS(500));
            hal_motor_stop();
            gIOTInfo.BatLockState = BAT_LOCK;
            break;
        case REMOTE_CTRL_UNLOCK_HELMET:
            hal_motor1_forward();
            vTaskDelay(pdMS_TO_TICKS(3000));
            hal_motor1_stop();
            break;
        case REMOTE_CTRL_LOCK_HELMET:
            hal_motor_reverse();
            vTaskDelay(pdMS_TO_TICKS(3000));
            hal_motor_stop();
            break;
        case REMOTE_CTRL_DISABLE_ACC:
            hal_acc_en(OFF);
            break;
        case REMOTE_CTRL_ENABLE_ACC:
            hal_acc_en(ON);
            break;
        case REMOTE_CTRL_TEMP_LOCK:
            if (gIOTInfo.IotState != DEVICE_STATE_LOCK)
            {
                gIOTInfo.IotState = DEVICE_STATE_UNLOCK2LOCK_TEMP;
            }
            else
            {
                AckResult = 2;
            }
            break;
        case REMOTE_CTRL_TEMP_UNLOCK:
            if (gIOTInfo.IotState != DEVICE_STATE_UNLOCK)
            {
                gIOTInfo.IotState = DEVICE_STATE_LOCK2UNLOCK_TEMP;
            }
            else
            {
                AckResult = 2;
            }
            break;
        case REMOTE_CTRL_OPERATOR_FIND:
            if(hal_get_acc())
			{
				PlayVoiceTTS("车辆在这里，车辆在这里", 1);
			}
			else
			{
				gbInFindingReport = 1;
				hal_acc_en(ON);
				PlayVoiceTTS("车辆在这里，车辆在这里", 1);
				vTaskDelay(2000);
				hal_acc_en(OFF);
				gbInFindingReport = 0;
            
			}
            break;
        default:
            break;
    }
    log_debug_t("Sending Ack/r/n/r/n");
    MQTTSendRemoteCtrlAck(AckResult, msgId, MsgLen);
}

void ParseRemoteSetPackage(uint8_t* pBuf, int BufLen)
{
    //pBuf is payload
    if (BufLen < 5)
    {
        log_warn("ParseRemoteSetPackage failed, len=%d........\n", BufLen);
        return;
    }

    static char Section[50] = { 0 }; //each cmd length not over 50, eg. serverurl=xc.hzxiaochao.com
    static char ResultString[100] = { 0 };
    uint8_t ResultStringIndex = 0, SeperatorPos=0;
    static char Cmd[19]   = { 0 };
    static char Value[30] = { 0 };
    static char msgId[40] = { 0 };
    uint8_t MsgIdLen = 0;
    int Index = 0;
    bool bSaveIotInfo = false;

    while (true)
    {
        bSaveIotInfo = false;
        memset(Section, 0, sizeof(Section));
        memset(Value, 0, sizeof(Value));
        memset(Cmd, 0, sizeof(Cmd));

        if (GetSection((char*)pBuf, Section, sizeof(Section), Index++, ";", true) > 0)
        {
            if ((SeperatorPos=SeperateString(Section, "=", Cmd, sizeof(Cmd), Value, sizeof(Value), true)) > 0)
            {
                if (ResultStringIndex + SeperatorPos + 1 < sizeof(ResultString))
                {
                    memcpy(ResultString + ResultStringIndex, Section, SeperatorPos + 1);//include =
                    ResultStringIndex += SeperatorPos + 1;
                }
                else
                {
                    log_warn("ParseRemoteSetPackage: Ack result string overflow\n");
                }
                
                if (strcmp(Cmd, CMD_SET_GPS_LOCK_INTERVAL) == 0)
                {
                    float Interval = 0;
                    if (atof_s(Value, sizeof(Value), &Interval) >= 0)
                    {
                        if (Interval >= MIN_GPS_QUERY_INTERVAL)
                        {
                            gIOTInfo.LockQueryInterval = (uint16_t)Interval;
                            bSaveIotInfo = true;
                        }
                    }
                }
                else if (strcmp(Cmd, CMD_SET_GPS_UNLOCK_INTERVAL) == 0)
                {
                    float Interval = 0;
                    if (atof_s(Value, sizeof(Value), &Interval) >= 0)
                    {
                        if (Interval >= MIN_GPS_QUERY_INTERVAL)
                        {
                            gIOTInfo.UnlockQueryInterval = (uint16_t)Interval;
                            bSaveIotInfo = true;
                        }
                    }
                }
                else if (strcmp(Cmd, CMD_SET_HB_LOCKINTERVAL) == 0)
                {
                    float Interval = 0;
                    if (atof_s(Value, sizeof(Value), &Interval) >= 0)
                    {
                        if (Interval >= MIN_HB_INTERVAL)
                        {
                            gIOTInfo.LockHeatBeatInterval = (uint16_t)Interval;
                            bSaveIotInfo = true;
                        }
                    }
                }
                else if (strcmp(Cmd, CMD_SET_HB_UNLOCKINTERVAL) == 0)
                {
                    float Interval = 0;
                    if (atof_s(Value, sizeof(Value), &Interval) >= 0)
                    {
                        if (Interval >= MIN_HB_INTERVAL)
                        {
                            gIOTInfo.UnLockHeatBeatInterval = (uint16_t)Interval;
                            bSaveIotInfo = true;
                        }
                    }
                }
                else if (strcmp(Cmd, CMD_SET_MODEL) == 0)
                {
                    if (strstr(Value, "C5") !=NULL)
                    {
                        gIOTInfo.ViechleModel = VIECHLE_C5;
                        bSaveIotInfo = true;
                    }
                    else if (strstr(Value, "C7") != NULL)
                    {
                        gIOTInfo.ViechleModel = VIECHLE_C7;
                        bSaveIotInfo = true;
                    }
                    else if (strstr(Value, "Moped") != NULL)
                    {
                        gIOTInfo.ViechleModel = VIECHLE_MOPED;
                        bSaveIotInfo = true;
                    }
										else if(strstr(Value, "Daxiang") != NULL)
										{
                        gIOTInfo.ViechleModel = VIECHLE_DAXIANG;
                        bSaveIotInfo = true;  
										}
                }
                else if (strcmp(Cmd, CMD_SET_OTA_ADDR) == 0)
                {
                    strcpy(gOTAParam.Url, Value);
                    log_debug("New OTA url=%s~~~~~~~~~~~~~~~\n",Value);
                    bSaveIotInfo = true;
                }
                else if (strcmp(Cmd, CMD_SET_OTA_ACCOUNT) == 0)
                {
                    strcpy(gOTAParam.UserName, Value);
                    log_debug("New OTA UserName=%s~~~~~~~~~~~~~~~\n", Value);
                    bSaveIotInfo = true;
                }
                else if (strcmp(Cmd, CMD_SET_OTA_PORT) == 0)
                {
                    float Port = 0;
                    if (atof_s(Value, sizeof(Value), &Port) >= 0)
                    {
                        gOTAParam.Port = (int)Port;
                        log_debug("New OTA Port=%d~~~~~~~~~~~~~~~\n", gOTAParam.Port);
                        bSaveIotInfo = true;
                    }
                }
                else if (strcmp(Cmd, CMD_SET_OTA_PWD) == 0)
                {
                    strcpy(gOTAParam.Password, Value);
                    log_debug("New OTA Password=%s~~~~~~~~~~~~~~~\n", Value);
                    bSaveIotInfo = true;
                }
                else if (strcmp(Cmd, CMD_SET_OTA_CRCA) == 0)
                {
                    gOTAParam.CrcA = ASC2HexStr(Value, 4);
                    log_debug("New OTA CrcA=0x%0x~~~~~~~~~~~~~~~\n", gOTAParam.CrcA);
                    bSaveIotInfo = true;
                }
                else if (strcmp(Cmd, CMD_SET_OTA_CRCB) == 0)
                {
                    gOTAParam.CrcB = ASC2HexStr(Value, 4);
                    log_debug("New OTA CrcB=0x%0x~~~~~~~~~~~~~~~\n", gOTAParam.CrcB);
                    bSaveIotInfo = true;
                }
                else if (strcmp(Cmd, CMD_SET_OTA_IMGNAME) == 0)
                {
                    strcpy(gOTAParam.FileName, Value);
                    log_debug("New OTA imgName=%s~~~~~~~~~~~~~~~\n", Value);
                    bSaveIotInfo = true;
                }
                else if (strcmp(Cmd, CMD_SET_MQTT_URL) == 0)
                {
                    if (strlen(Value) > 0 && strlen(Value) < sizeof(gMQTTInfo.Url) - 1)
                    {
                        strcpy(gMQTTInfo.Url, Value);
                        log_debug("New MQTT URL=%s~~~~~~~~~~~~~~~\n", Value);
                        bSaveIotInfo = true;
                    }
                }
                else if (strcmp(Cmd, CMD_SET_MQTT_USERNAME) == 0)
                {
                    if (strlen(Value) > 0 && strlen(Value) < sizeof(gMQTTInfo.UserName) - 1)
                    {
                        strcpy(gMQTTInfo.UserName, Value);
                        log_debug("New MQTT UserName=%s~~~~~~~~~~~~~~~\n", Value);
                        bSaveIotInfo = true;
                    }
                }
                else if (strcmp(Cmd, CMD_SET_MQTT_PWD) == 0)
                {
                    if (strlen(Value) > 0 && strlen(Value) < sizeof(gMQTTInfo.Pwd) - 1)
                    {
                        strcpy(gMQTTInfo.Pwd, Value);
                        log_debug("New MQTT Pwd=%s~~~~~~~~~~~~~~~\n", Value);
                        bSaveIotInfo = true;
                     }
                }

            }
        }
        else
        {
            break;
        }

        if (bSaveIotInfo)
        {
            if (ResultStringIndex + 3 < sizeof(ResultString))
            {
                memcpy(ResultString + ResultStringIndex, "OK;", 3);//
                ResultStringIndex += 3;
            }
            else
            {
                log_warn("ParseRemoteSetPackage: Ack result string overflow\n");
            }
        }
        else
        {
            if (ResultStringIndex + 5 < sizeof(ResultString))
            {
                memcpy(ResultString + ResultStringIndex, "Fail;", 5);//
                ResultStringIndex += 5;
            }
            else
            {
                log_warn("ParseRemoteSetPackage: Ack result string overflow\n");
            }
        }
    }
    SaveIOTConfig(&gIOTInfo);
    //send ack to server
    char* pCmdEnd = NULL;
    if (Index > 1)
    {
        if ((pCmdEnd = GetSectionLastPos((char*)pBuf, Index - 2, ";")) > 0)
        {
            pCmdEnd++; //skip ;
            MsgIdLen =  BufLen - (pCmdEnd-(char*)pBuf);
            if (MsgIdLen <= sizeof(msgId))
            {
                memcpy(msgId, pCmdEnd, MsgIdLen);
                MQTTSendRemoteSetAck(ResultString, ResultStringIndex, msgId, MsgIdLen);
            }
            else
            {
                log_warn("ParseRemoteSetPackage : MSGid overflow\n");
            }
        }
    }
    
    return;
}


void ParseOtaCmd(uint8_t* pBuf, uint32_t BufLen)
{
    log_debug_t("[ParseOTACmd]> BufLen=%d\r\n", BufLen);
    char* pRecvBuf = NULL;
    static char msgId[40] = { 0 };
    int RecvLen = sizeof(RecvATString);

    if (BufLen < 30)
    {
        log_warn("[ParseOTACmd]failed! len=%d\n", BufLen);
        return;
    }

    PlayVoiceTTS("进入OTA模式", 1);
    memcpy(msgId, pBuf, 40);

    log_debug_t("[ParseOTACmd]msgid:");
    dump_hex((uint8_t*)msgId, 40);
    log_debug("\r\n");

    s_adc_value AdcValue;
    get_voltage(&AdcValue);

    pRecvBuf = SendRecvATCmd("AT+CSQ\r\n", CSQ, AT_QUERY, RecvATString, &RecvLen, 17, AT_RECV_TIMEOUT);
    if (pRecvBuf != NULL && RecvLen != -1)
    {
        if (ParseCSQPackage(RecvATString, RecvLen) != AT_SUCCESS)
        {
            log_debug_t("[ParseCSQPackage]ret failed!\r\n");
        }
    }

    //check the signal strength
    if (gLteCurrentState.Csq < OTA_RSSI_MIN)
    {
        log_debug_t("[ParseCSQPackage]Alarm:rssi too low![%d/%d]\r\n", gLteCurrentState.Csq, OTA_RSSI_MIN);

        MQTTSendOtaAck(0, msgId);
        return;
    }

    if(gIOTInfo.IotState == DEVICE_STATE_UNLOCK || gIOTInfo.IotState == DEVICE_STATE_FORCE_LOCK2UNLOCK
        || AdcValue.small_Bat < BACKUP_BAT_PROTECTION_OTA_VOL)
    {
        log_debug_t("[ParseOtaCmd]Alarm:iot=%d bat=%f\r\n", gIOTInfo.IotState, AdcValue.small_Bat);

        MQTTSendOtaAck(0, msgId);
        return;
    }

    log_error_t("[ParseOtaCmd]lte=%d url=%s:%d usr=%s\r\n", gLteCurrentState.LteState, gOTAParam.Url, gOTAParam.Port, gOTAParam.UserName);

    if(gLteCurrentState.LteState < SERVER_CONNECTED)
    {
        log_error_t("[setOta]lteStat=%d\r\n", gLteCurrentState.LteState);
        return;
    }

    memset(ftp_cmd_str, 0, sizeof(ftp_cmd_str));

    if(strlen(gOTAParam.Url) == 0 || strlen(gOTAParam.UserName) == 0 || gOTAParam.Port == 0)
    {
        sprintf(ftp_cmd_str, "AT+FTPOPEN=%s,%s,%s,,,%d,,0\r\n", FTP_URL, FTP_USERNAME, FTP_PASSWORD, FTP_PORT);
    }
    else
    {
        sprintf(ftp_cmd_str, "AT+FTPOPEN=%s,%s,%s,,,%d,,0\r\n", gOTAParam.Url, gOTAParam.UserName, gOTAParam.Password, gOTAParam.Port);
    }

    MQTTSendOtaAck(1, msgId);

    rgu_state = OTA_PROCESS;
    gOtaStat.Count = 0;
    SendATCmd(ftp_cmd_str, true, FTPOPEN, AT_SET);

    vTaskDelay(100);
}


int ComposePlayVoiceAckPackage(uint8_t* pBuf, uint8_t Result, uint8_t Voice, char *pMsgId, int msgLen)
{
    int Index = 0;
    int TotalLen = 0;
    static uint8_t pPayload[40] = { 0 };

    ConvertIntToStringBig(GetSystemTime(), pPayload + Index);
    Index += 4;
    pPayload[Index++] = Result; //
    pPayload[Index++] = Voice;

    if(msgLen > 40)
        msgLen = 40;

    memcpy(pPayload, pMsgId, msgLen);
    Index += msgLen;

//  pPayload[Index++] = 0; //msgid
//  pPayload[Index++] = 0; //msgid
//  pPayload[Index++] = 0; //msgid

    TotalLen = ComposeCMD(SERVER_CMD_PLAY_PROMPT + 0x80, pPayload, Index, pBuf);
    return TotalLen;
}

int ComposeRemoteControlAckPackage(uint8_t* pBuf, uint8_t Result, char *pMsgId, int msgLen)
{
    int Index = 0;
    int TotalLen = 0;
    static uint8_t pPayload[41] = { 0 };

    pPayload[Index++] = Result; //

    if(msgLen > 40)
        msgLen = 40;

    memcpy(pPayload+Index, pMsgId, msgLen);
    Index += msgLen;

    TotalLen = ComposeCMD(SERVER_CMD_REMOTE_CONTROL+0x80, pPayload, Index, pBuf);
    return TotalLen;
}


int ComposeRemoteSetAckPackage(uint8_t* pBuf, char* pResultStr, int ResultStrLen, char *pMsgId, int msgLen)
{
    int Index = 0;
    int TotalLen = 0;
    static uint8_t pPayload[100] = { 0 };
    if (pBuf == NULL || pResultStr == NULL || pMsgId == NULL)
        return -1;

    memcpy(pPayload, pResultStr, ResultStrLen);
    Index += ResultStrLen;

    if (msgLen > 40)
        msgLen = 40;

    memcpy(pPayload + Index, pMsgId, msgLen);
    Index += msgLen;

    TotalLen = ComposeCMD(SERVER_CMD_SET + 0x80, pPayload, Index, pBuf);
    return TotalLen;
}

uint16_t GetVechicleStatus()
{
    uint16_t val = 0;
    if (gIOTInfo.IotState == DEVICE_STATE_LOCK)
    {
        val = 0x01;
    }
    if (CheckMovement())
    {
        val |= (1 << 1); //1 - 运动  0 - 静止
        val |= (1 << 8); //1 - 骑行  0 - 非骑行
    }

    val |= (gMCInfo.bWheelLock << 2); //1 - wheel lock  0 - wheel unlock

    val |= (GetACCState() << 3); //1 - ACC On  0 - ACC Off

    val |= (GetLockSwitchState(1) << 7);

    return val;
}


int ComposeOtaAckPackage(uint8_t *pBuf, int rc, char *pMsgId)
{
    int Index = 0;
    int TotalLen = 0;
    static uint8_t pPayload[100] = { 0 };

    if (pBuf == NULL || pMsgId == NULL)
        return -1;

    memcpy(pPayload + Index, pMsgId, 40);
    Index += 40;
    pPayload[Index++] = rc;

    TotalLen = ComposeCMD(SERVER_CMD_SET + 0x80, pPayload, Index, pBuf);
    return TotalLen;
}


