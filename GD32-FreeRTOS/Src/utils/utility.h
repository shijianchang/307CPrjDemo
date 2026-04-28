#ifndef __UTILITY_H
#define __UTILITY_H
#include "c_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/******************************Macro declaration***************************/
/* crc32 seed */
#define CRC32_SEED             (0xFFFFFFFF)
/* crc32 data length */
#define CRC32_DATA_LEN         (4)

/******************************Type define***************************/


/******************************Function declaration***************************/
uint16_t fd_crc16(uint16_t crc, const uint8_t  *buffer, uint16_t len);
//void printData(const uint8_t *pbuf, uint8_t len);
uint32_t GetCRC32(const uint8_t *p_buffer, uint32_t buffer_len, uint32_t crc32);
BOOL IsValidPoint(const void *point);

BOOL BeTimeOutM(uint32_t *p_u32_lastTick, uint32_t u32_ms);
BOOL BeTimeOutMN(uint32_t u32_lastTick, uint32_t u32_ms);
int StringToBCD(char* pString, unsigned char* pBCD);
unsigned char crc(const unsigned char * ptr, uint16_t size);
void dump_hex(uint8_t *data, int len);
void dump_context(uint8_t *data, int len);
bool UnixToDate(uint32_t UnixTime, Date* pDate,int OutTimeZone);
uint32_t DateToUnix(Date* pDate, int OutTimeZone);
bool UnixToDate23To30(uint32_t UnixTime, Date* pDate, int OutTimeZone);
int IsTimeValid(uint32_t TimeSec);
int atof_s(char* pStr, int Len, float* pRet);
int GetSection(char* pSource, char* pSection, int MaxLen, int Index, char* SeperateStr, bool bSkipSpecialChar);
char* GetSectionLastPos(char* pSource, int Index, char* SeperateStr);
int SeperateString(char* pSource, char* pSeperatorStr, char* pLeftStr, int MaxLeftBufLen, char* pRightString, int MaxRightBufLen, bool bSkipSpecialChar);
bool RetrieveBit(uint32_t data, short bitoffset);
uint16_t ASC2HexStr(char *Hex, int len);
char* memstrstr(char* pSource, uint8_t SourceLen, char* pFind, uint8_t FindLen);

//short
static unsigned short ConvertStringToShortBig(unsigned char* pLen)
{
    unsigned short result = 0;
    result = (pLen[0] << 8)&0xff00;
    result = result | pLen[1];
    return result;
}

static unsigned short ConvertStringToShortSmall(unsigned char* pLen)
{
    unsigned short result = 0;
    result = (pLen[1] << 8) & 0xff00;
    result = result | pLen[0];
    return result;
}

static void ConvertShortToStringBig(unsigned short Data, unsigned char* pString)
{
    pString[0] = (Data >> 8) & 0xff;
    pString[1] = (Data) & 0xff;

}
static void ConvertShortToStringSmall(unsigned short Data, unsigned char* pString)
{
    pString[1] = (Data >> 8) & 0xff;
    pString[0] = (Data) & 0xff;

}

//int
static unsigned int ConvertStringToIntBig(unsigned char* pBuf)//big endian
{
    unsigned int Result = pBuf[0];
    unsigned int tmp;
    Result = (Result << 24) & 0xff000000;

    tmp = (pBuf[1] << 16) & 0xff0000;
    Result = Result | tmp;

    tmp = (pBuf[2] << 8) & 0xff00;
    Result = Result | tmp;

    tmp = (pBuf[3]) & 0xff;
    Result = Result | tmp;
    return Result;
}

static unsigned int ConvertStringToIntSmall(unsigned char* pBuf)//small endian
{
    unsigned int Result = 0;
    for (int i = 0; i < 4; i++)
    {
        Result = Result | (pBuf[i] << (i * 8));
    }
    return Result;
}

static void ConvertIntToStringBig(unsigned int Data, unsigned char* pString)
{
    pString[0] = (Data >> 24) & 0xff;
    pString[1] = (Data >> 16) & 0xff;
    pString[2] = (Data >> 8) & 0xff;
    pString[3] = (Data) & 0xff;

}

static void ConvertIntToStringSmallEndian(unsigned int Data, unsigned char* pString)
{
    pString[3] = (Data >> 24) & 0xff;
    pString[2] = (Data >> 16) & 0xff;
    pString[1] = (Data >> 8) & 0xff;
    pString[0] = (Data) & 0xff;

}

//QWORD
static void ConvertDoubleToStringSmall(uint64_t DoubleData, unsigned char* pString)
{
    pString[7] = (DoubleData >> 56) & 0xff;
    pString[6] = (DoubleData >> 48) & 0xff;
    pString[5] = (DoubleData >> 40) & 0xff;
    pString[4] = (DoubleData >> 32) & 0xff;
    pString[3] = (DoubleData >> 24) & 0xff;
    pString[2] = (DoubleData >> 16) & 0xff;
    pString[1] = (DoubleData >> 8) & 0xff;
    pString[0] = (DoubleData) & 0xff;
}
static void ConvertDoubleToStringBig(uint64_t DoubleData, unsigned char* pString)
{
    pString[0] = (DoubleData >> 56) & 0xff;
    pString[1] = (DoubleData >> 48) & 0xff;
    pString[2] = (DoubleData >> 40) & 0xff;
    pString[3] = (DoubleData >> 32) & 0xff;
    pString[4] = (DoubleData >> 24) & 0xff;
    pString[5] = (DoubleData >> 16) & 0xff;
    pString[6] = (DoubleData >> 8) & 0xff;
    pString[7] = (DoubleData) & 0xff;

}

#ifdef __cplusplus
}
#endif

#endif
