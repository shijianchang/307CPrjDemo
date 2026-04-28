#ifndef _AT_CLI_H_
#define _AT_CLI_H_

#define HSCMD_FIFO_MAX 128
#define HSCMD_BUFFER_SIZE 128
#define HSCMD_ARG_SIZE 18
#define HSPRINTF_BUFFER_SIZE HSCMD_BUFFER_SIZE

typedef void (*hsCmdFunc) ( int, char  ** );

typedef struct hsCmds_st
{
        const char           *Cmd;
        hsCmdFunc          CmdHandler;
        const char           *CmdUsage;

} hsCmds, *PhsCmds;
extern const hsCmds ghsCmdTable[];


void hscmd_Reset_Buf(char * pCmdBuffer);
uint8_t AT_cmd_parse(char* pCmdBuffer);

#endif
