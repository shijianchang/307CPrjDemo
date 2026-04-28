#ifndef _HW_TEST_H_
#define _HW_TEST_H_

/**
 * Includes
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Macros
 */

#define LogTo485(format, ...)  do{memset(OutputBuf,0,sizeof(OutputBuf));sprintf(OutputBuf,format,  ## __VA_ARGS__);HALRS485Send(OutputBuf,strlen(OutputBuf));}while(0)

void At_SWA2(int argc, char **argv);
void At_WheelIOTest(int argc, char **argv);
void At_WHEEL(int argc, char **argv);
void At_SENSOR(int argc, char **argv);
void At_LTE(int argc, char **argv);
void At_LOCK(int argc, char **argv);
void At_ACC(int argc, char **argv);
void At_BAT(int argc, char **argv);
void At_ADC(int argc, char **argv);
void At_LED(int argc, char **argv);
void At_MTF(int argc, char **argv);
void At_MTR(int argc, char **argv);
void At_REBOOT(int argc, char **argv);
void At_DBGLEVEL(int argc, char **argv);
void At_TTS(int argc, char **argv);
void At_CPIN(int argc, char **argv);
void At_CSQ(int argc, char **argv);
void At_IDBAND(int argc, char **argv);
void At_MAC(int argc, char **argv);
void At_BLEName(int argc, char **argv);
void At_AdvData(int argc, char **argv);
void At_TSMode(int argc, char **argv);
void At_TEMP(int argc, char **argv);
void At_BATLVL(int argc, char **argv);
void At_BKPBATLVL(int argc, char **argv);
void At_VER(int argc, char **argv);
void At_GPSInfo(int argc, char **argv);
void At_SetMQTT(int argc, char **argv);
void At_CalibBat(int argc, char **argv);
void At_StartTest(int argc, char **argv);
void At_HBConfig(int argc, char **argv);
void At_GPSConfig(int argc, char **argv);
void At_Token(int argc, char **argv);
#ifdef __cplusplus
}
#endif

#endif  /**/

