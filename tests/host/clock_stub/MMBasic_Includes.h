#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <setjmp.h>
#include <stdbool.h>
#define timegm sys_timegm
#include <time.h>
#undef timegm
typedef double MMFLOAT;
#define STRINGSIZE 256
struct option_s { int8_t TimeZone; uint8_t DST[4]; uint8_t RTCinstalled; };
extern struct option_s Option;
#define TIMEZONE_OFF (-128)
#define ZONE_NONE 0x7FFFFFFF
extern int ZoneSession;
#define ZoneInUse() (ZoneSession != ZONE_NONE || (Option.TimeZone != TIMEZONE_OFF && (Option.TimeZone || Option.DST[0] || Option.DST[1])))
typedef struct { int Hours, Minutes, Seconds, DayLightSaving, StoreOperation; } RTC_TimeTypeDef;
typedef struct { int WeekDay, Month, Date, Year; } RTC_DateTypeDef;
typedef int RTC_HandleTypeDef;
#define RTC_DAYLIGHTSAVING_NONE 0
#define RTC_STOREOPERATION_RESET 0
#define RTC_FORMAT_BIN 0
#define HAL_OK 0
#define RTC_BKP_DR3 3
int HAL_RTC_SetTime(RTC_HandleTypeDef *h, RTC_TimeTypeDef *t, int f);
int HAL_RTC_SetDate(RTC_HandleTypeDef *h, RTC_DateTypeDef *t, int f);
int HAL_RTCEx_SetSynchroShift(RTC_HandleTypeDef *h, int add, int sub);
#define RTC_SHIFTADD1S_SET 1
uint32_t HAL_RTCEx_BKUPRead(RTC_HandleTypeDef *h, int r);
void HAL_RTCEx_BKUPWrite(RTC_HandleTypeDef *h, int r, uint32_t v);
void error(char *msg, ...);
void MMPrintString(char *s);
char *checkstring(char *p, char *tkn);
void makeargs(char **tp, int maxargs, char *argbuf, char *argv[], int *argc, char *delim);
#define getargs(x, y, s) char argbuf[STRINGSIZE + STRINGSIZE/2]; char *argv[y]; int argc; makeargs(x, y, argbuf, argv, &argc, s)
MMFLOAT getnumber(char *p);
char *getCstring(char *p);
extern char *CurrentLinePtr;
void SaveOptions(int c);
void PO2Str(char *s1, const char *s2, int m);
extern int OptionErrorSkip, MMerrno;
extern char *MMErrMsg;
extern jmp_buf ErrNext;
void RtcRead(struct tm *t);
void RtcGetTime(void);
extern volatile int second, minute, hour, day, month, year, day_of_week;
long long ClockUTC(void);
void ClockSetUTC(long long utc, int state);
int ZoneOffset(long long utc);
long long ZoneToUTC(long long local);
void ZoneLocal(struct tm *t);
