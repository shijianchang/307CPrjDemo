#include "FreeRTOS.h"
#include "task.h"
#include "c_defs.h"
#include "utility.h"
#include "co_debug.h"


static const uint32_t g_crc32tab[] = {
    0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL,
    0x076dc419L, 0x706af48fL, 0xe963a535L, 0x9e6495a3L,
    0x0edb8832L, 0x79dcb8a4L, 0xe0d5e91eL, 0x97d2d988L,
    0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L, 0x90bf1d91L,
    0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
    0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L,
    0x136c9856L, 0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL,
    0x14015c4fL, 0x63066cd9L, 0xfa0f3d63L, 0x8d080df5L,
    0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L, 0xa2677172L,
    0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
    0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L,
    0x32d86ce3L, 0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L,
    0x26d930acL, 0x51de003aL, 0xc8d75180L, 0xbfd06116L,
    0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L, 0xb8bda50fL,
    0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
    0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL,
    0x76dc4190L, 0x01db7106L, 0x98d220bcL, 0xefd5102aL,
    0x71b18589L, 0x06b6b51fL, 0x9fbfe4a5L, 0xe8b8d433L,
    0x7807c9a2L, 0x0f00f934L, 0x9609a88eL, 0xe10e9818L,
    0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
    0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL,
    0x6c0695edL, 0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L,
    0x65b0d9c6L, 0x12b7e950L, 0x8bbeb8eaL, 0xfcb9887cL,
    0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L, 0xfbd44c65L,
    0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
    0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL,
    0x4369e96aL, 0x346ed9fcL, 0xad678846L, 0xda60b8d0L,
    0x44042d73L, 0x33031de5L, 0xaa0a4c5fL, 0xdd0d7cc9L,
    0x5005713cL, 0x270241aaL, 0xbe0b1010L, 0xc90c2086L,
    0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
    0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L,
    0x59b33d17L, 0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL,
    0xedb88320L, 0x9abfb3b6L, 0x03b6e20cL, 0x74b1d29aL,
    0xead54739L, 0x9dd277afL, 0x04db2615L, 0x73dc1683L,
    0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
    0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L,
    0xf00f9344L, 0x8708a3d2L, 0x1e01f268L, 0x6906c2feL,
    0xf762575dL, 0x806567cbL, 0x196c3671L, 0x6e6b06e7L,
    0xfed41b76L, 0x89d32be0L, 0x10da7a5aL, 0x67dd4accL,
    0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
    0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L,
    0xd1bb67f1L, 0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL,
    0xd80d2bdaL, 0xaf0a1b4cL, 0x36034af6L, 0x41047a60L,
    0xdf60efc3L, 0xa867df55L, 0x316e8eefL, 0x4669be79L,
    0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
    0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL,
    0xc5ba3bbeL, 0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L,
    0xc2d7ffa7L, 0xb5d0cf31L, 0x2cd99e8bL, 0x5bdeae1dL,
    0x9b64c2b0L, 0xec63f226L, 0x756aa39cL, 0x026d930aL,
    0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
    0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L,
    0x92d28e9bL, 0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L,
    0x86d3d2d4L, 0xf1d4e242L, 0x68ddb3f8L, 0x1fda836eL,
    0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L, 0x18b74777L,
    0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
    0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L,
    0xa00ae278L, 0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L,
    0xa7672661L, 0xd06016f7L, 0x4969474dL, 0x3e6e77dbL,
    0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L, 0x37d83bf0L,
    0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
    0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L,
    0xbad03605L, 0xcdd70693L, 0x54de5729L, 0x23d967bfL,
    0xb3667a2eL, 0xc4614ab8L, 0x5d681b02L, 0x2a6f2b94L,
    0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL, 0x2d02ef8dL
};

static uint16_t const crc16_table[256] =
{
 0X0000, 0X1189, 0X2312, 0X329B, 0X4624, 0X57AD, 0X6536, 0X74BF,
 0X8C48, 0X9DC1, 0XAF5A, 0XBED3, 0XCA6C, 0XDBE5, 0XE97E, 0XF8F7,
 0X1081, 0X0108, 0X3393, 0X221A, 0X56A5, 0X472C, 0X75B7, 0X643E,
 0X9CC9, 0X8D40, 0XBFDB, 0XAE52, 0XDAED, 0XCB64, 0XF9FF, 0XE876,
 0X2102, 0X308B, 0X0210, 0X1399, 0X6726, 0X76AF, 0X4434, 0X55BD,
 0XAD4A, 0XBCC3, 0X8E58, 0X9FD1, 0XEB6E, 0XFAE7, 0XC87C, 0XD9F5,
 0X3183, 0X200A, 0X1291, 0X0318, 0X77A7, 0X662E, 0X54B5, 0X453C,
 0XBDCB, 0XAC42, 0X9ED9, 0X8F50, 0XFBEF, 0XEA66, 0XD8FD, 0XC974,
 0X4204, 0X538D, 0X6116, 0X709F, 0X0420, 0X15A9, 0X2732, 0X36BB,
 0XCE4C, 0XDFC5, 0XED5E, 0XFCD7, 0X8868, 0X99E1, 0XAB7A, 0XBAF3,
 0X5285, 0X430C, 0X7197, 0X601E, 0X14A1, 0X0528, 0X37B3, 0X263A,
 0XDECD, 0XCF44, 0XFDDF, 0XEC56, 0X98E9, 0X8960, 0XBBFB, 0XAA72,
 0X6306, 0X728F, 0X4014, 0X519D, 0X2522, 0X34AB, 0X0630, 0X17B9,
 0XEF4E, 0XFEC7, 0XCC5C, 0XDDD5, 0XA96A, 0XB8E3, 0X8A78, 0X9BF1,
 0X7387, 0X620E, 0X5095, 0X411C, 0X35A3, 0X242A, 0X16B1, 0X0738,
 0XFFCF, 0XEE46, 0XDCDD, 0XCD54, 0XB9EB, 0XA862, 0X9AF9, 0X8B70,
 0X8408, 0X9581, 0XA71A, 0XB693, 0XC22C, 0XD3A5, 0XE13E, 0XF0B7,
 0X0840, 0X19C9, 0X2B52, 0X3ADB, 0X4E64, 0X5FED, 0X6D76, 0X7CFF,
 0X9489, 0X8500, 0XB79B, 0XA612, 0XD2AD, 0XC324, 0XF1BF, 0XE036,
 0X18C1, 0X0948, 0X3BD3, 0X2A5A, 0X5EE5, 0X4F6C, 0X7DF7, 0X6C7E,
 0XA50A, 0XB483, 0X8618, 0X9791, 0XE32E, 0XF2A7, 0XC03C, 0XD1B5,
 0X2942, 0X38CB, 0X0A50, 0X1BD9, 0X6F66, 0X7EEF, 0X4C74, 0X5DFD,
 0XB58B, 0XA402, 0X9699, 0X8710, 0XF3AF, 0XE226, 0XD0BD, 0XC134,
 0X39C3, 0X284A, 0X1AD1, 0X0B58, 0X7FE7, 0X6E6E, 0X5CF5, 0X4D7C,
 0XC60C, 0XD785, 0XE51E, 0XF497, 0X8028, 0X91A1, 0XA33A, 0XB2B3,
 0X4A44, 0X5BCD, 0X6956, 0X78DF, 0X0C60, 0X1DE9, 0X2F72, 0X3EFB,
 0XD68D, 0XC704, 0XF59F, 0XE416, 0X90A9, 0X8120, 0XB3BB, 0XA232,
 0X5AC5, 0X4B4C, 0X79D7, 0X685E, 0X1CE1, 0X0D68, 0X3FF3, 0X2E7A,
 0XE70E, 0XF687, 0XC41C, 0XD595, 0XA12A, 0XB0A3, 0X8238, 0X93B1,
 0X6B46, 0X7ACF, 0X4854, 0X59DD, 0X2D62, 0X3CEB, 0X0E70, 0X1FF9,
 0XF78F, 0XE606, 0XD49D, 0XC514, 0XB1AB, 0XA022, 0X92B9, 0X8330,
 0X7BC7, 0X6A4E, 0X58D5, 0X495C, 0X3DE3, 0X2C6A, 0X1EF1, 0X0F78,
};
/**
 * crc16 - compute the CRC-16 for the data buffer
 * @crc: previous CRC value
 * @buffer: data pointer
 * @len: number of in the buffer
 *
 * Returns the updated CRC value.
 */
uint16_t fd_crc16(uint16_t crc, const uint8_t  *buffer, uint16_t len)
{
    uint16_t fcs = 0xffff; // 
    while (len > 0) {
        fcs = (fcs >> 8) ^ crc16_table[(fcs ^ *buffer) & 0xff];
        len--;
        buffer++;
    }
    return ~fcs; // 
}

/**
 * @brief Print buffer data in console.
 * @param pbuf: the print buff of the specified.
 * @param len: the buff len.
 * @retval None.
 */
//void printData(const uint8_t *pbuf, uint8_t len)
//{
//    uint8_t i;
//    uint8_t buf[1024];
//    memcpy(buf, pbuf, len);
//    printf("packet: ");
//    // ESP_LOGI(TAG, "command code: 0x%x", command_code);
//    for (i = 0; i < len; i++)
//    {
//        printf("%02x ", buf[i]);
//    }
//    printf("\r\n");
//}

/**
 * @brief Calibration crc32 value of the specified buffer
 * @param p_buffer: new p_buffer of the specified.
 * @param buffer_len: the buffer len.
 * @param crc32: crc32 feed value.
 * @retval The new crc32 value
 */
uint32_t GetCRC32(const uint8_t *p_buffer, uint32_t buffer_len, uint32_t crc32)
{
    uint32_t i;

    for (i = 0; i < buffer_len; i++)
    {
        crc32 = g_crc32tab[(crc32 ^ p_buffer[i]) & 0xff] ^ (crc32 >> 8);
    }

    return crc32;
}

BOOL IsValidPoint(const void *point)
{
    if (point == NULL)
        return FALSE;
    
    return TRUE;
}

BOOL BeTimeOutM(uint32_t *p_u32_lastTick, uint32_t u32_ms)
{
    uint32_t u32_curTick = 0;
    uint32_t u32_interValTick = 0;

    if (NULL == p_u32_lastTick)
    {
        return FALSE;
    }
   
    u32_curTick = (uint32_t)xTaskGetTickCount();
    u32_interValTick = (uint32_t)pdMS_TO_TICKS(u32_ms);
    
    if ((u32_curTick - *p_u32_lastTick) >= u32_interValTick)
    {
        *p_u32_lastTick = u32_curTick;
        return TRUE;
    } 
    else 
    {
        return FALSE;
    }
}

BOOL BeTimeOutMN(uint32_t u32_lastTick, uint32_t u32_ms)
{
    uint32_t u32_curTick = 0;
    uint32_t u32_interValTick = 0;

    u32_curTick = (uint32_t)xTaskGetTickCount();
    u32_interValTick = (uint32_t)pdMS_TO_TICKS(u32_ms);
    
    if ((u32_curTick - u32_lastTick) >= u32_interValTick)
    {
        return TRUE;
    }
    else 
    {
        return FALSE;
    }
}



/*static int CompareDate(Date* pD1, Date* pD2) //D1 > D2 return 1; D1<D2 return -1; D1=D2 return 0
{
    if (pD1->Year != pD2->Year)
        return (pD1->Year > pD2->Year) ? 1 : -1;
    if (pD1->Month != pD2->Month)
        return (pD1->Month > pD2->Month) ? 1 : -1;
    if (pD1->Day != pD2->Day)
        return (pD1->Day > pD2->Day) ? 1 : -1;
    return 0;
}

static int CompareTime(Date* pD1, Date* pD2) //D1 > D2 return 1; D1<D2 return -1; D1=D2 return 0
{
    if (pD1->Year != pD2->Year)
        return (pD1->Year > pD2->Year) ? 1 : -1;
    if (pD1->Month != pD2->Month)
        return (pD1->Month > pD2->Month) ? 1 : -1;
    if (pD1->Day != pD2->Day)
        return (pD1->Day > pD2->Day) ? 1 : -1;
    if (pD1->Hour != pD2->Hour)
        return (pD1->Hour > pD2->Hour) ? 1 : -1;
    if (pD1->Min != pD2->Min)
        return (pD1->Min > pD2->Min) ? 1 : -1;
    if (pD1->Sec != pD2->Sec)
        return (pD1->Sec > pD2->Sec) ? 1 : -1;
    return 0;
}*/

int gDebugFlag;

bool is_little_endian()
{
    unsigned short flag = 0x4321;
    if (*(unsigned char*)&flag == 0x21)
        return true;
    else
        return false;
}

//static unsigned short ConvertStringToShort(unsigned char* pLen)
//{
//  unsigned short result = 0;
//  if (is_little_endian())
//  {
//      result = (pLen[0] << 4) && pLen[1];
//  }
//  else
//  {
//      result = (pLen[1] << 4) && pLen[0];
//  }
//  return result;
//}


void ConvertHexToString(unsigned char * pResult, unsigned char* pHex, int Len)
{
    int tmp;
    int j = 0;
    for (int i = 0; i < Len; i++)
    {
        tmp = (pHex[i] >> 4) & 0x0f;
        if (tmp >= 0 && tmp <= 9)
        {
            pResult[j] = '0' + tmp;
        }
        else if (tmp >= 0xA && tmp <= 0xF)
        {
            pResult[j] = 'A' + tmp - 0xA;
        }
        else
        {
            pResult[j] = ' ';
        }
        j++;

        tmp = (pHex[i]) & 0x0f;
        if (tmp >= 0 && tmp <= 9)
        {
            pResult[j] = '0' + tmp;
        }
        else if (tmp >= 0xA && tmp <= 0xF)
        {
            pResult[j] = 'A' + tmp - 0xA;
        }
        else
        {
            pResult[j] = ' ';
        }
        j++;

    }
}

void dump_hex(uint8_t *data, int len)
{
    int i;
    for (i = 0; i < len; i++) {
        log_info("%02x ", data[i]);
    }
    log_info("\r\n");
}
void dump_context(uint8_t *data, int len)
{
    int i;
    for (i = 0; i < len; i++) {
        if (
            (data[i] >= 'a' && data[i] <= 'z') ||
            (data[i] >= 'A' && data[i] <= 'Z') ||
            (data[i] >= '0' && data[i] <= '9') ||
            data[i] == ' '                     ||
            data[i] == '\r' ||
            data[i] == '\n' ||
            data[i] == '\"' ||
            data[i] == '}' ||
            data[i] == '{' ||
            data[i] == '(' ||
            data[i] == ')' ||
            data[i] == ':' ||
            data[i] == ',' ||
            data[i] == '!' ||
            data[i] == ';' ||
            data[i] == '>' ||
            data[i] == '\\'||
            data[i] == '/' ||
            data[i] == '?' ||
            data[i] == '+' ||
            data[i] == '=' ||
            data[i] == '$'
            )
        {
            log_info("%c", data[i]);
        }
        else
            log_info("%02x ", data[i]);
    }
    log_info("\r\n");
}

void SetByteBit(unsigned char* pData, bool Bit0, bool Bit1, bool Bit2, bool Bit3, bool Bit4, bool Bit5, bool Bit6, bool Bit7)
{

    *pData = (Bit0 & 0x1);
    *pData = *pData | ((Bit1 << 1) & 0x2);
    *pData = *pData | ((Bit2 << 2) & 0x4);
    *pData = *pData | ((Bit3 << 3) & 0x8);
    *pData = *pData | ((Bit4 << 4) & 0x10);
    *pData = *pData | ((Bit5 << 5) & 0x20);
    *pData = *pData | ((Bit6 << 6) & 0x40);
    *pData = *pData | ((Bit7 << 7) & 0x80);

}

bool RetrieveBit(uint32_t data, short bitoffset)
{
    bool Result = false;
    Result = (data >> bitoffset) & 0x1;
    return Result;
}

//static void UnixTimeToDate(Date* Time, time_t timer)
//{
//  //struct tm* t_tm;
//  //t_tm = localtime(&timer);
//
//  //Time->Year = t_tm->tm_year + 1900;
//  //Time->Month = t_tm->tm_mon + 1;
//  //Time->Day = t_tm->tm_mday;
//  //Time->Hour = t_tm->tm_hour;
//  //Time->Minute = t_tm->tm_min;
//  //Time->Second = t_tm->tm_sec;
//  ////printf("today is %4d%02d%02d%02d%02d%02d/n", t_tm->tm_year+1900,  t_tm->tm_mon+1, t_tm->tm_mday, t_tm->tm_hour, t_tm->tm_min, t_tm->tm_sec);   
//  return;
//}
//static time_t getSystemTime(Date* Time)
//{
//  time_t timer;
//  struct tm* t_tm;
//  time(&timer);
//  t_tm = localtime(&timer);
//
//  Time->Year = t_tm->tm_year + 1900;
//  Time->Month = t_tm->tm_mon + 1;
//  Time->Day = t_tm->tm_mday;
//  Time->Hour = t_tm->tm_hour;
//  Time->Minute = t_tm->tm_min;
//  Time->Second = t_tm->tm_sec;
//  //printf("today is %4d%02d%02d%02d%02d%02d/n", t_tm->tm_year+1900,  t_tm->tm_mon+1, t_tm->tm_mday, t_tm->tm_hour, t_tm->tm_min, t_tm->tm_sec);   
//  return timer;
//}

int IsTimeValid(uint32_t TimeSec)
{
    if (TimeSec< 1672502400 || TimeSec > 2524579200)//2023-01-1 0:0:0 ~ 2050/01/01 00:00:00
        return 0;
    else
        return 1;
}



int RoundUpAndDown(double Data)
{
    return (int)(Data + 0.5);
}

int StringToBCD(char* pString, unsigned char* pBCD)
{
    if (pString == NULL || pBCD == NULL)
        return -1;

    int Len = strlen(pString);
    if (Len <= 0)
        return -2;

    for (int i = 0; i < Len; i++)
    {
        unsigned char Temp = 0;
        if (pString[i] >= '0' && pString[i] <= '9')
            Temp = pString[i] - '0';
        else if(pString[i] >= 'A' && pString[i] <= 'F')
            Temp = pString[i] - 'A'+10;
        if (pString[i] >= 'a' && pString[i] <= 'f')
            Temp = pString[i] - 'a' + 10;
            
        if (i % 2 == 1)
            pBCD[i / 2] = (pBCD[i / 2] << 4)|Temp;
        else
            pBCD[i / 2] = Temp & 0xFF;
            
    }
    return 0;
}

unsigned char crc(const unsigned char * ptr, uint16_t size)
{
    unsigned char chksum = 0u;

    for (uint16_t i = 0u; i < size; i++)
    {
        chksum += ptr[i];
    }

    chksum = (~chksum) + (unsigned char)1;

    return chksum;
}


////unix 时间转换
//////////////////////////////////////
#define SEC_PER_DAY (3600*24)


bool isIeapYear(uint32_t year); //判断是不是闰年
uint32_t date_day(uint32_t year, uint32_t month, uint32_t day); //一年中的第几天
uint32_t days_remaining(uint32_t year, uint32_t month, uint32_t total);//一年中剩余的天数
uint32_t years_apart(uint32_t styear, uint32_t endyear); //计算相隔年数的总天数

bool UnixToDate23To30(uint32_t UnixTime, Date* pDate,int OutTimeZone)  //timezone is for Unixtime, output is BJ time only
{
    uint32_t Months[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    //2023/1/1 0:0:0 1672502400
    uint32_t TimeTable2023To2030[] = { 1672502400,1704038400 ,1735660800 ,1767196800 ,1798732800,1830268800,1861891200,1893427200 };// BJ time
    bool bIeap = false;
    UnixTime = UnixTime + (0 - OutTimeZone) * 3600; //transfer to BJ time

    int Size = sizeof(TimeTable2023To2030) / sizeof(uint32_t);
    int i = 0;
    for (i = 0; i < Size; i++)
    {
        if (UnixTime < TimeTable2023To2030[i])
            break;
    }
    if (i == 0 || i == Size) // the input time must be between 2023(include)~2030(not include)
        return false;

    bIeap = isIeapYear(2023 + i - 1);

    uint32_t DaysThisYear = (UnixTime - TimeTable2023To2030[i - 1]) / SEC_PER_DAY;
    uint32_t LeftSecToday = (UnixTime - TimeTable2023To2030[i - 1]) % SEC_PER_DAY;

    uint32_t j = 0, DaysTotalMonth = 0;
    for (j = 0; j < 12; j++)
    {
        if (j == 1 && bIeap) //Feb
        {
            if (DaysThisYear <= DaysTotalMonth + Months[j] + 1)
                break;
            DaysTotalMonth += Months[j] + 1;
        }
        else
        {
            if (DaysThisYear <= DaysTotalMonth + Months[j])
                break;
            DaysTotalMonth += Months[j];
        }
    }
    if (j == 12)//DaysThisYear is wrong, impossible  to large than total days in the year
        return false;


    pDate->Year = 2023 + i - 1;
    pDate->Month = j + 1;
    pDate->Day = (DaysThisYear - DaysTotalMonth) + 1;

    pDate->Hour = LeftSecToday / 3600;
    pDate->Min = (LeftSecToday % 3600) / 60;
    pDate->Sec = LeftSecToday % 60;
    return true;
}

bool UnixToDate(uint32_t UnixTime, Date* pDate,int OutTimeZone)  //timezone is for Unixtime
{
    uint32_t Months[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };

    uint32_t StartUnixTime = 0, StartYear = 1970;

    uint32_t AccumulativeSecByYear = StartUnixTime;

    UnixTime = UnixTime + (0 - OutTimeZone) * 3600; //transfer to BJ time

    int i = 0, DaysWholeYear = 0;

    if (UnixTime < StartUnixTime)// the input time must be larger than StartUnixTime
        return false;

    for (i = 0;; i++)//year by year to try
    {
        if (isIeapYear(i + StartYear))
            DaysWholeYear += 366 * SEC_PER_DAY * (i + 1);
        else
            DaysWholeYear += 365 * SEC_PER_DAY * (i + 1);

        if (AccumulativeSecByYear + DaysWholeYear > UnixTime)
            break;
        AccumulativeSecByYear += DaysWholeYear;
    }

    bool bIeap = isIeapYear(StartYear + i);

    uint32_t DaysThisYear = (UnixTime - AccumulativeSecByYear) / SEC_PER_DAY;
    uint32_t LeftSecToday = (UnixTime - AccumulativeSecByYear) % SEC_PER_DAY;

    uint32_t j = 0, DaysTotalMonth = 0;
    for (j = 0; j < 12; j++)
    {
        if (j == 1 && bIeap) //Feb
        {
            if (DaysThisYear <= DaysTotalMonth + Months[j] + 1)
                break;
            DaysTotalMonth += Months[j] + 1;
        }
        else
        {
            if (DaysThisYear <= DaysTotalMonth + Months[j])
                break;
            DaysTotalMonth += Months[j];
        }
    }
    if (j == 12)//DaysThisYear is wrong, impossible  to large than total days in the year
        return false;


    pDate->Year = StartYear + i;
    pDate->Month = j + 1;
    pDate->Day = DaysThisYear - DaysTotalMonth + 1;

    pDate->Hour = LeftSecToday / 3600;
    pDate->Min = (LeftSecToday % 3600) / 60;
    pDate->Sec = LeftSecToday % 60;
    return true;
}

uint32_t DateToUnix(Date* pDate, int OutTimeZone) //Timezone BJ time is GMT+8, Timezone=8
{
    uint32_t styear = 1970, stmonth = 1, stday = 1; //开始日期
    uint32_t endyear = pDate->Year, endmonth = pDate->Month, endday = pDate->Day; //结束日期

    uint32_t stTotal, endTotal; //两个日期在一年中的第几天
    uint32_t stRemaining;//开始日期一年中剩余的天数
    uint32_t daysApart = 0; //相隔年的总天数

    uint32_t SecInDay = pDate->Hour * 3600 + pDate->Min * 60 + pDate->Sec;

    stTotal = date_day(styear, stmonth, stday); //开始日期在一年中的的第几天
    stRemaining = days_remaining(styear, stmonth, stTotal); //开始日期在一年中剩余的天数


    endTotal = date_day(endyear, endmonth, endday); //结束日期在一年中的的第几天
    daysApart = years_apart(styear, endyear);//获取相隔年的总天数


    if (styear == endyear) {
        //同年份
        return (endTotal - stTotal)*SEC_PER_DAY + SecInDay - (OutTimeZone) * 3600;
    }
    else {
        //不同年份
        return (stRemaining + endTotal + daysApart)*SEC_PER_DAY + SecInDay - (OutTimeZone) * 3600;
    }
}

//判断是否润年函数
bool isIeapYear(uint32_t year) {
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
        return 1; //返回0代表闰年(效率高)
    else
        return 0;
}

//一年中的第几天
uint32_t date_day(uint32_t year, uint32_t month, uint32_t day) {
    uint32_t months[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    uint32_t totalDays = 0;
    int i;
    for (i = 0; i < month - 1; i++) {
        //如果是1月份直接返回天数
        if (month == 1) {
            return totalDays = day;
        }
        totalDays += months[i];
    }
    //如果是闰年且月份大于等于3月份则加1天
    if (isIeapYear(year) && month >= 3) {
        totalDays++;
    }
    return totalDays + day;
}

//一年中剩余的天数
uint32_t days_remaining(uint32_t year, uint32_t month, uint32_t total) {
    //如果是闰年并且月份小于等3则减去366天，反之减365
    if (isIeapYear(year) && month <= 3)
        return 366 - total;
    else
        return 365 - total;
}

//计算相隔年数的总天数
uint32_t years_apart(uint32_t styear, uint32_t endyear) {
    int sum = 0;
    int i = styear + 1, j = endyear;
    //如果开始大于结束日期则让两个变量的值相换
    i = endyear < styear ? endyear : styear + 1;
    j = endyear < styear ? styear + 1 : endyear;
    sum = ((endyear - styear) - 1) * 365 == 0 ? 0 : ((endyear - styear) - 1) * 365;
    for (i = i; i < j; i++) {
        //闰年则天数加1天（365+1=366，-365-1=-366）
        if (isIeapYear(i)) {
            if (endyear > styear)
                sum += 1;
            else
                sum -= 1;
        }
    }
    return sum;
}

float Power(float Base, int Index)
{
    float Result = 1;
    
    while (Index-- > 0)
    {
        Result *= Base;
    }
    return Result;
}

int atof_s(char* pStr, int Len, float* pRet) //len is string length , to check for safe consideration
{
    bool bMinus = false;
    char* pDecimal = NULL;
    int IntPartLen = 0, DecPartLen = 0;
    float Result = 0;
    if (strlen(pStr) < Len)
    {
        Len = strlen(pStr);
    }

    if (pStr[0] == '-')
    {
        bMinus = true;
        pStr++;
        Len--;
    }


    if ((pDecimal = strstr(pStr, ".")) != 0) //有小数点
    {
        IntPartLen = (pStr - pDecimal) > 0 ? (pStr - pDecimal) : (pDecimal - pStr);
        DecPartLen = Len - 1 - IntPartLen;
        pDecimal++; //point to the char next to .
    }
    else
    {
        IntPartLen = Len;
    }

    int i = 0;
    while (IntPartLen > 0)
    {
        if (pStr[i]<'0' || pStr[i] > '9') //invalid charactor
            return -1;
        Result += (pStr[i] - '0')*Power(10, IntPartLen - 1);
        IntPartLen--;
        i++;
    }

    if (pDecimal && DecPartLen > 0) //calc Decimal part
    {
        i = 0;
        while (DecPartLen > 0)
        {
            if (pDecimal[i]<'0' || pDecimal[i] > '9') //invalid charactor
                return -1;
            Result += (pDecimal[i] - '0')*Power(0.1, i + 1);
            DecPartLen--;
            i++;
        }
    }

    *pRet = bMinus ? 0 - Result : Result;

    return 0;

}

char* GetSectionLastPos(char* pSource,  int Index, char* SeperateStr) 
{
    char* pStart = pSource, *pEnd = 0;
    if (SeperateStr == NULL || pSource == NULL )
        return NULL;

    while (Index-- > 0)
    {
        if ((pStart = strstr(pStart, SeperateStr)) == NULL)
            return NULL;
        pStart++;
    }
    if ((pEnd = strstr(pStart, SeperateStr)) == NULL)
        return NULL;
    return pEnd;
}

int GetSection(char* pSource, char* pSection, int MaxLen, int Index, char* SeperateStr,bool bSkipSpecialChar) 
{
    char* pStart = pSource, *pEnd = 0;
    if (SeperateStr == NULL || pSource == NULL || pSection == NULL)
        return -1;

    while (Index-- > 0)
    {
        if ((pStart = strstr(pStart, SeperateStr)) == NULL)
            return -2;
        pStart++;
    }
    if ((pEnd = strstr(pStart, SeperateStr)) == NULL)
        return -3;

    int Len = pEnd - pStart;
    if (Len > MaxLen)
        return -4;

    if (bSkipSpecialChar)
    {
        int i = 0, j = 0;
        for (i = 0, j = 0; i < Len; i++)
        {
            if (pStart[i] != ' ' && pStart[i] != '\r' && pStart[i] != '\n' && pStart[i] != '$')
                pSection[j++] = pStart[i];
        }
        return j;
    }
    else
    {
        memcpy(pSection, pStart, Len);
        return Len;
    }
    
}

int SeperateString(char* pSource,  char* pSeperatorStr,char* pLeftStr, int MaxLeftBufLen, char* pRightString, int MaxRightBufLen, bool bSkipSpecialChar)
{
    char* pSeperatorPos = NULL, *pStart=NULL;
    int LeftLen = 0, RightLen = 0;

    if ((pSeperatorPos = strstr(pSource, pSeperatorStr)) == NULL)
        return -1;

    if (strlen(pSource) <= 3)
        return -2;

    LeftLen = pSeperatorPos - pSource;
    RightLen = strlen(pSource) - LeftLen - 1;

    if (bSkipSpecialChar)
    {
        //process left string
        int i = 0, j = 0;
        pStart = pSource;
        for (i = 0, j = 0; i < LeftLen && j < MaxLeftBufLen-1; i++) //need to add \0 at the end
        {
            if (pStart[i] != ' ' && pStart[i] != '\r' && pStart[i] != '\n' && pStart[i] != '$')
                pLeftStr[j++] = pStart[i];
        }
        if (i < LeftLen) //overflow
            return -3;
        pLeftStr[j] = '\0';

        //process right string
        pStart = pSeperatorPos+1;
        for (i = 0, j = 0; i < RightLen && j < MaxRightBufLen - 1; i++) //need to add \0 at the end
        {
            if (pStart[i] != ' ' && pStart[i] != '\r' && pStart[i] != '\n' && pStart[i] != '$')
                pRightString[j++] = pStart[i];
        }
        if (i < RightLen) //overflow
            return -4;
        pRightString[j] = '\0';
    }
    else
    {
        if (LeftLen + 1 > MaxLeftBufLen)
            return -3;
        if (RightLen + 1 > MaxRightBufLen)
            return -4;
        memcpy(pLeftStr, pSource, LeftLen);
        pLeftStr[LeftLen] = '\0';
        memcpy(pRightString, pSeperatorPos+1, RightLen);
        pRightString[RightLen] = '\0';
    }

    return pSeperatorPos- pSource;

}
uint8_t ASC2Hex(uint8_t number)
{
    if (number >= '0' && number <= '9')
        return (number - 0x30);

    else if (number >= 'a' && number <= 'f')
        return ((number - 'a') + 10);

    else if (number >= 'A' && number <= 'F')
        return ((number - 'A') + 10);

    return (0);
}


uint16_t ASC2HexStr(char *Hex, int len)
{
    uint8_t buff[2] = {0};
    uint8_t i,k;
    uint8_t ch1;
    uint8_t ch2;

    char *p = Hex;
    k = len/2;

    for (i=0; i < k; i++)
    {
        ch1 = *p++;
        ch2 = *p++;

        ch1 = ASC2Hex(ch1);
        ch2 = ASC2Hex(ch2);

        buff[i] = (ch1 << 0x04) | ch2;
    }

    ch1 = buff[0];
    buff[0] = buff[1];
    buff[1] = ch1;

    return *((uint16_t*)buff);
}
char* memstrstr(char* pSource, uint8_t SourceLen, char* pFind, uint8_t FindLen)
{
    int SourceIdx = 0, FindIdx = 0;
    while (SourceIdx + FindLen <= SourceLen)
    {
        while (FindIdx < FindLen)
        {
            if (pSource[SourceIdx + FindIdx] != pFind[FindIdx])
            {
                break;
            }
            FindIdx++;
        }
        if (FindIdx == FindLen)//found the sub string
        {
           break;
        }
        SourceIdx++;
        FindIdx = 0;
    }
    if (SourceIdx + FindLen > SourceLen)//not found
    {
        return 0;
    }
		else
		{
			 return pSource + SourceIdx;
		}
}
