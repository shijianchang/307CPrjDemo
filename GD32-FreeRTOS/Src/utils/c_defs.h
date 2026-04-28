/*
 * c_def.h
 *
 */

#ifndef _C_DEF_H_
#define _C_DEF_H_
/**
 * Includes
 */
#include <stdint.h> // standard integer definition

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * Macros
 */
#ifndef NULL
#ifdef __cplusplus
#define NULL 0
#else
#define NULL ((void *)0)
#endif
#endif

#define ON 1
#define OFF 0

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#ifndef true
#define true 1
#endif

#ifndef false
#define false 0
#endif

#ifndef bool
#define bool BOOL
#endif

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned int BOOL;
typedef unsigned char UINT8;
typedef unsigned short UINT16;
typedef signed short INT16;
typedef unsigned int UINT32;
typedef signed int INT32;
typedef unsigned int UINT;
typedef int INT;

//fatfs/integer
/* These types must be 8-bit integer */
typedef char CHAR;
typedef unsigned char UCHAR;
typedef unsigned char BYTE;

/* These types must be 16-bit integer */
typedef short SHORT;
typedef unsigned short USHORT;
typedef unsigned short WORD;
typedef unsigned short WCHAR;

/* These types must be 32-bit integer */
typedef long LONG;
typedef unsigned long ULONG;

typedef struct _date { //queue item size of rs232Queue is uint32_t so we can use 2 uint16_t here.
    uint16_t Year;
    uint8_t Month;
    uint8_t Day;
    uint8_t Hour;
    uint8_t Min;
    uint8_t Sec;
}Date;

//define storage type operate that's independence CPU type
#define LOBYTE(w) ((BYTE)(w))
#define HIBYTE(w) ((BYTE)((WORD)(w) >> 8))
#define LOWORD(l) ((WORD)(l))
#define HIWORD(l) ((WORD)((DWORD)(l) >> 16))
#define WORD2TODWORD(low, high) ((DWORD)(((DWORD)(low)) | (((DWORD)(high)) << 16)))
#define MAKEDWORD(ll, lh, hl, hh) ((DWORD)(((DWORD)ll) | (((DWORD)lh) << 8) | (((DWORD)hl) << 16) | (((DWORD)hh) << 24)))
#define MAKEWORD(low, high) ((WORD)(((BYTE)(low)) | (((WORD)((BYTE)(high))) << 8)))
#define MAKEADDR(ptr) ((LONG)((LPBYTE)ptr))
#define LLBYTE(w) ((BYTE)(w))
#define LHBYTE(w) ((BYTE)((WORD)(w) >> 8))
#define HLBYTE(w) ((BYTE)((DWORD)(w) >> 16))
#define HHBYTE(w) ((BYTE)((DWORD)(w) >> 24))

typedef union BYTE_FIELD
{
    uint8_t Byte;
    struct {
        uint8_t Bit0 : 1;
        uint8_t Bit1 : 1;
        uint8_t Bit2 : 1;
        uint8_t Bit3 : 1;
        uint8_t Bit4 : 1;
        uint8_t Bit5 : 1;
        uint8_t Bit6 : 1;
        uint8_t Bit7 : 1;
    } Bits;
}ByteField;
#ifdef __cplusplus
}
#endif

#endif
