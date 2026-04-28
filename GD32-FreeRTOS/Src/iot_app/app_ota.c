/**
 * @file app_ota.c
 * @author kaka (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-03-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#include "gd32f30x.h"
#include "app_ota.h"
#include "c_defs.h"
#include "co_debug.h"
#include "app_common.h"
#include "app_sm.h"

#include "boot_flash.h"
#include "inflash.h"
#include "config_op.h"

/**
 * Macro
 *
 */

#define FTP_MCU_PKG_SIZE 32   //每次1024数据不正确 32*32=1024
#define FLASH_PAGE_SIZE 0x800 // 2048 每次写入flash一整页

/**
 * Variate
 *
 */
char ftp_cmd_str[128];       //"AT+FTPOPEN=\"111.231.250.105\",\"ftpuser1\",\"test\" ,,,21,,0\r\n"
uint32_t g_mcu_bin_size = 0; // MCU文件大小

int total_read = 0;
unsigned char fw_page[FLASH_PAGE_SIZE];
int read_offset = 0;     //读取偏移指针 满一页清零
int fw_total_offset = 0; //写入的总偏移
bool ota_uart_err = false;
static uint8_t g_current_run = CURRENT_RUN_A;
static s_boot_flash g_boot_info;
extern OTA_Info     gOtaStat;
extern AT_CMD       LastATCmd;

OTA_PARAM gOTAParam;
/**
 * Function
 *
 */

// TODO 读回写入的flash数据进行CRC校验 CRC一致 才会更新config区 重启
static uint16_t get_crc_result()
{
    log_debug_t("[get_crc_result]>\r\n");
    uint8_t *FlashAddr;

    if (CURRENT_RUN_A == g_current_run)
    {
        FlashAddr = (uint8_t*)ADDRESS_APP_B;
    }
    else
    {
        FlashAddr = (uint8_t*)ADDRESS_APP_A;
    }

    uint16_t crc = fd_crc16(0, FlashAddr, g_mcu_bin_size);

    log_debug_t("[get_crc_result]crc=0x%04x size=%d addr=0x%x\r\n", crc, g_mcu_bin_size, FlashAddr);
    return crc;
}

void ota_reboot(void)
{
    log_info_t("!!!OTA SUCCESS REBOOT AFTER 500MS\r\n");
    vTaskDelay(500);
    // reboot
    // __disable_irq();    // 关闭总中断
    // __set_FAULTMASK(1); // 关闭中断,确保跳转过程中 不会进入中断,导致跳转失败， 为什么注释掉？
    NVIC_SystemReset();
}


void ota_prepare(void)
{
    //  APP 读取 SCB->VTOR 判断当前运行的是哪个区
    log_info_t("START erase_app ;\r\nNOW RUN SCB->VTOR=[0x%08X] \r\n", SCB->VTOR);
    if (ADDRESS_APP_A == SCB->VTOR)
    {
        erase_app(CURRENT_RUN_B);
        g_current_run = CURRENT_RUN_A;
        log_info_t("erase_app(B) END\r\n");
    }
    else if (ADDRESS_APP_B == SCB->VTOR)
    {
        erase_app(CURRENT_RUN_A); //TODO 正确引导到B之后 擦除A 卡死在这里 A已经被擦除但是没有返回
        g_current_run = CURRENT_RUN_B;
        log_info_t("erase_app(A) END\r\n");
    }
    else
    {
        log_error_t("error nerver go here!!!\r\n");
    }
}

/**
 * @brief 每次接收32字节 2048写入flash
 *
 * @param data
 * @param len
 */
static void ota_process(uint8_t *data, uint16_t len)
{
    // log_debug_array_ex("IMAGE : ", data, len);
    memcpy(fw_page + read_offset, data, FTP_MCU_PKG_SIZE);
    read_offset += FTP_MCU_PKG_SIZE;

    // if (read_offset == FLASH_PAGE_SIZE)
    //     read_offset = 0;

    if ((read_offset == FLASH_PAGE_SIZE) || (total_read >= g_mcu_bin_size)) //达到一页就写入 最后一页不足一页
    {
        if (CURRENT_RUN_A == g_current_run)
        {
            fmc_flash_write(ADDRESS_APP_B + fw_total_offset, (uint32_t *)fw_page, read_offset);
            fw_total_offset += read_offset;
            read_offset = 0;

            // log_debug_t("offset: [0X%02X]",fw_total_offset);
            // log_debug_array_ex("IMAGE: ", fw_page, FTP_MCU_PKG_SIZE);
            // log_debug_t("fmc_flash_write(ADDRESS_APP_B)\r\n");
            memset(fw_page, 0x0, FLASH_PAGE_SIZE);

            if (total_read >= g_mcu_bin_size) // updage config
            {
                if (1)
                {
                    ReadBootConfig(&g_boot_info);
                    // memset(g_boot_info.m_sw, /**/, sizeof(g_boot_info.m_sw));
                    g_boot_info.m_current_app = CURRENT_RUN_B; // bootloader跳转只判断这个
                    g_boot_info.m_crc         = get_crc_result();

                    if(g_boot_info.m_crc == gOTAParam.CrcB)
                    {
                        SaveBootConfig(g_boot_info);
                        ota_reboot();
                    }
                    else
                    {
                        log_debug_t("[ota_process]A:crc error. OTA failed! now=0x%04x cfg=0x%04x\r\n", g_boot_info.m_crc, gOTAParam.CrcB);
                    }
                }
            }
        }
        else
        {
            fmc_flash_write(ADDRESS_APP_A + fw_total_offset, (uint32_t *)fw_page, read_offset);
            fw_total_offset += read_offset;
            read_offset = 0;

            // log_debug_t("offset: [0X%02X]",fw_total_offset);
            // log_debug_array_ex("IMAGE: ", fw_page, FTP_MCU_PKG_SIZE);
            // log_debug_t("fmc_flash_write(ADDRESS_APP_A)\r\n");

            memset(fw_page, 0x0, FLASH_PAGE_SIZE);
            if (total_read >= g_mcu_bin_size) // updage config
            {
                if (1)
                {
                    ReadBootConfig(&g_boot_info);

                    // memset(g_boot_info.m_sw, /**/, sizeof(g_boot_info.m_sw));
                    g_boot_info.m_current_app = CURRENT_RUN_A; // bootloader跳转只判断这个
                    g_boot_info.m_crc         = get_crc_result();

                    if(g_boot_info.m_crc == gOTAParam.CrcA)
                    {
                        SaveBootConfig(g_boot_info);
                        ota_reboot();
                    }
                    else
                    {
                        log_debug_t("[ota_process]B:crc error. OTA failed! now=0x%04x cfg=0x%04x\r\n", g_boot_info.m_crc, gOTAParam.CrcA);
                    }
                }
            }
        }
    }
}


void lte_ota_process(const char *data, int length)
{
    char *p = NULL, *info = NULL;
    char *pD = NULL;

    info = (char *)data;
    if (info == NULL)
        return;

    // log_debug_t("\r\n##%s: Recv info{%s}##\r\n", __FUNCTION__, info);
    //收到FOTA指令会进入这里
//    if (0 != (p = strstr(info, "+MIPCALL:")))
//    {
//        int IP[4] = {0};
//        memset(ftp_cmd_str, 0, sizeof(ftp_cmd_str));
//
//        sscanf(p, "+MIPCALL: %d.%d.%d.%d", &IP[0], &IP[1], &IP[2], &IP[3]);
//        log_debug_t("[lte_ota_process]ip: %d.%d.%d.%d\r\n", IP[0], IP[1], IP[2], IP[3]);
//
//        sprintf(ftp_cmd_str, "AT+FTPOPEN=%s,%s,%s,,,%d,,0\r\n", FTP_URL, FTP_USERNAME, FTP_PASSWORD, FTP_PORT);
//        AT_COMMAND(ftp_cmd_str, true);
//        vTaskDelay(2000);
//    }

    if (0 != (p = strstr(info, "+FTPOPEN:")))
    {
//        log_debug_t("last_at_command={%s}\r\n", last_at_command);
        //if (strstr(last_at_command, "AT+FTPOPEN="))
        {
            int result = 0;

            sscanf(p, "+FTPOPEN: %d", &result);
            log_info_t("FTPOPEN = [%d]\r\n", result);

            if (1 == result) // ok
            {
                gOtaStat.Count = 0;
                gOtaStat.OtaState = OTA_STATE_FTPOPEN;
            }
            else
            {
                log_info_t("[lte_ota_process]FTPOPEN failed! rc=%d.\r\n", result);
            }
        }
    }

    if (0 != (p = strstr(info, "+FTPGET:")))
    {
        int result = 0;

        sscanf(p, "+FTPGET: %d", &result);
        log_debug_t("[lte_ota_process]rc=%d\r\n", result);

        //+FTPGET: 2   [0-失败 1-成功 2-已经下载到缓存500K]
        if (1 == result)
        {
            log_debug_t("[lte_ota_GET]rc=1\r\n");
            gOtaStat.Count = 0;
            gOtaStat.OtaState = OTA_STATE_FTPGET;
        }
    }

    // data  +FTPRECV:
    if (0 != (p = strstr(info, "+FTPRECV:")))
    {
        // 1.查询缓存区长度 2.读空数据
        if (LastATCmd.Cmd == FTPRECV1)
        {
            sscanf(p, "+FTPRECV: %d", &g_mcu_bin_size);
            log_debug_t("[lte_ota_process]MCU BIN=[%d]\r\n", g_mcu_bin_size);

            if (g_mcu_bin_size > 0)
            {
                gOtaStat.Count = 0;
                gOtaStat.OtaState = OTA_STATE_FTPRCV;
            }
        }
        else if (LastATCmd.Cmd == FTPRECV2)
        {
            if (0 != (pD = strstr(p, "\r\n")))
            {
                total_read += FTP_MCU_PKG_SIZE;
                // log_debug_array_ex("Total size = [%d]\r\n+FTPRECV ",pD+2,FTP_MCU_PKG_SIZE); //+2 去掉 \r\n  pD+2  raw data 32

                ota_process((uint8_t*)pD + 2, FTP_MCU_PKG_SIZE);
            }

            //接收数据大于mcu 退出FTP download
            if (total_read >= g_mcu_bin_size)
            {
                log_info_t("[lte_ota_process]OVER: down=[%d] total=[%d]\r\n", total_read, g_mcu_bin_size);
                gOtaStat.Count = 0;
                gOtaStat.OtaState = OTA_STATE_FTPEOF;
            }
            else
            {
                log_info_t("dn:%d/%d\r\n", total_read, g_mcu_bin_size);

                //vTaskDelay(500);
                //sprintf(ftp_cmd_str, "AT+FTPRECV=%d\r\n", FTP_MCU_PKG_SIZE);
                //SendATCmd(ftp_cmd_str, true, FTPRECV2, AT_SET);

                gOtaStat.Count = 0;
                gOtaStat.OtaState = OTA_STATE_FTPRCV;
            }
        }
    }

    // after 120s +FTPCLOSE:?1
    if (0 != (p = strstr(info, "+FTPCLOSE:")))
    {
        int result = 0;

        sscanf(p, "+FTPCLOSE: %d", &result);

        if (1 == result) // ok
        {
            log_info_t("[lte_ota_process] exit FTP!\r\n");
            gOtaStat.Count = 0;
            gOtaStat.OtaState = OTA_STATE_FTPCLOSE;
        }
    }

    if (0 != (p = strstr(info, "ERROR"))) // some at cmd only reply OK or ERROR
    {
        log_debug_t("[lte_ota_process][E]LastCmd=%d\r\n", LastATCmd.Cmd);

        if (LastATCmd.Cmd == FTPOPEN)
        {
            // g_timer_param.param = 0;
            // strcpy(g_timer_param.at_cmd, "AT+FTPOPEN=\"111.231.250.105\",\"ftpuser1\",\"test\"\r\n");
            // strcpy(g_timer_param.at_cmd, "AT+FTPOPEN=\"111.231.250.105\",\"ftpuser1\",\"test\" ,,,21,,0\r\n");
            // xTimerStart(SwtmrAT_GPS_Handle, 0); //开启周期定时器
            // send("AT+FTPOPEN=\"111.231.250.105\",\"ftpuser1\",\"test\" ,,,21,,0\r\n", true);
        }
    }
}

void InitOTA(void)
{
    strcpy(gOTAParam.Url, FTP_URL);
    strcpy(gOTAParam.UserName, FTP_USERNAME);
    strcpy(gOTAParam.Password, FTP_PASSWORD);
    gOTAParam.Port = FTP_PORT;
}
