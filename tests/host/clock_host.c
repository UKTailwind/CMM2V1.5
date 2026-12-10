// clock_host.c: Src/Zone.c (OPTION TIMEZONE and its daylight saving rules: the file the PicoMite shares) and Src/Clock.c
// (the CMM2's clock in UTC) run on a PC against the system's time zone database, with the firmware's side stubbed
// (clock_stub/). On Linux or WSL, from tests/host:
//   gcc -std=c99 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Wall -Wno-unused-parameter -Iclock_stub -I../../Inc clock_host.c -lm -o /tmp/clock_host && /tmp/clock_host
// It checks: each preset rule (EU, US, AU, NZ) and several written out, every half hour from 2024 to 2040, against
// zoneinfo's zone; local time back to UTC; the TZ string a loadable program is given, read by glibc; OPTION TIMEZONE's
// errors and listing; what the clock does when a zone is set, changed and typed under; and, with both clocks
// simulated as running ones, that the fraction of the second is kept: NTP's and a GPS's time, a move by whole
// seconds, the DS3231 written as the second starts and read back by watching for its second. "n checks, 0 failed" at
// its end. (A zone whose government changes its rules will show here as wrong: check zoneinfo's own rule first,
// tail -1 /usr/share/zoneinfo/<zone>.)
#include "../../Src/Zone.c"
#include "../../Src/Clock.c"


// the firmware's own timegm (Src/GPS.c)
static const int monoff[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
static int is_leap_year(int year) { return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0); }
static int leap_days(int y1, int y2) { --y1; --y2; return (y2/4 - y1/4) - (y2/100 - y1/100) + (y2/400 - y1/400); }
time_t timegm(const struct tm *tm) {
    int year = 1900 + tm->tm_year;
    time_t days = 365 * (year - 1970) + leap_days(1970, year);
    days += monoff[tm->tm_mon];
    if(tm->tm_mon > 1 && is_leap_year(year)) ++days;
    days += tm->tm_mday - 1;
    return ((days * 24 + tm->tm_hour) * 60 + tm->tm_min) * 60 + tm->tm_sec;
}

struct option_s Option;
RTC_HandleTypeDef hrtc;
char *CurrentLinePtr;
int OptionErrorSkip, MMerrno;
char *MMErrMsg;
jmp_buf ErrNext;
volatile int second, minute, hour, day, month, year, day_of_week;
volatile int WIFIconnected;
bool optionsuppressstatus;
uint32_t DefinedSubFunMem;

/* The simulated clocks. Time passes only as now_us is moved on, and by 10 us at each MicrosNow, 5 at each RtcRead and
   200 at each read of the DS3231. The H743's RTC: rtc is the calendar as it was last written, which was the time at
   rtc_at, and rtc_shift what SHIFTR has put on since. (The second it reads ahead after a shift, which I2C.c's RtcRead
   takes off, is not simulated: this RtcRead gives the time the RTC keeps.) The DS3231: ds_secs, the second written,
   at ds_at; it gives whole seconds, and is there only with ds_present */
static struct tm rtc;
static uint64_t now_us = 1, rtc_at, ds_at;
static long long rtc_shift, ds_secs;
static int ds_present, ds_writes;
int RtcSubTicks;
volatile int CopyClockDue;
static uint32_t bkp;
static jmp_buf errjmp;
static char lasterr[128], lastlist[128];
static int saves;

int HAL_RTC_SetTime(RTC_HandleTypeDef *h, RTC_TimeTypeDef *t, int f) { rtc.tm_hour = t->Hours; rtc.tm_min = t->Minutes; rtc.tm_sec = t->Seconds; return 0; }
int HAL_RTC_SetDate(RTC_HandleTypeDef *h, RTC_DateTypeDef *t, int f) {
    rtc.tm_wday = t->WeekDay; rtc.tm_mon = t->Month - 1; rtc.tm_mday = t->Date; rtc.tm_year = t->Year + 100;
    rtc_at = now_us; rtc_shift = 0;                                 // (writing the calendar starts the second afresh)
    return 0;
}
int HAL_RTCEx_SetSynchroShift(RTC_HandleTypeDef *h, int add, int sub) { rtc_shift += (add ? 1000000 : 0) - (long long)sub * 1000000 / 4096; return 0; }
uint32_t HAL_RTCEx_BKUPRead(RTC_HandleTypeDef *h, int r) { return bkp; }
void HAL_RTCEx_BKUPWrite(RTC_HandleTypeDef *h, int r, uint32_t v) { bkp = v; }
time_t timegm(const struct tm *tm);
static long long rtc_us(void) { return (long long)timegm(&rtc) * 1000000 + rtc_shift + (long long)(now_us - rtc_at); }
void RtcRead(struct tm *t) {
    long long us;
    time_t s;
    now_us += 5;
    us = rtc_us();
    s = (time_t)(us / 1000000);
    gmtime_r(&s, t);
    if(t->tm_wday == 0) t->tm_wday = 7;                             // (the RTC's own: 1 Monday to 7)
    RtcSubTicks = (int)(us % 1000000 * 4096 / 1000000);
}
void RtcGetTime(void) {
    struct tm t;
    RtcRead(&t);
    if(ZoneInUse()) ZoneLocal(&t);
    second = t.tm_sec; minute = t.tm_min; hour = t.tm_hour; day = t.tm_mday; month = t.tm_mon + 1; year = t.tm_year + 1900;
    day_of_week = t.tm_wday ? t.tm_wday : 7;
}
static int unbcd(uint8_t c) { return (c >> 4) * 10 + (c & 15); }
static uint8_t bcd(int d) { return (uint8_t)(((d / 10) << 4) | (d % 10)); }
uint8_t DS3231_WR_Reg(uint16_t reg, uint8_t *buf, uint8_t len) {
    struct tm t;
    if(!ds_present) return 1;
    if(reg != 0 || len != 7) return 0;
    memset(&t, 0, sizeof(t));
    t.tm_sec = unbcd(buf[0]); t.tm_min = unbcd(buf[1]); t.tm_hour = unbcd(buf[2]);
    t.tm_mday = unbcd(buf[4]); t.tm_mon = unbcd(buf[5]) - 1; t.tm_year = unbcd(buf[6]) + 100;
    ds_secs = (long long)timegm(&t); ds_at = now_us; ds_writes++;   // (its second starts as it is written)
    return 0;
}
uint8_t DS3231_RD_Reg(uint16_t reg, uint8_t *buf, uint8_t len) {
    uint8_t c[7];
    struct tm t;
    time_t s;
    int i;
    if(!ds_present) { memset(buf, 0xFF, len); return 1; }
    now_us += 200;
    s = (time_t)(ds_secs + (long long)((now_us - ds_at) / 1000000));
    gmtime_r(&s, &t);
    c[0] = bcd(t.tm_sec); c[1] = bcd(t.tm_min); c[2] = bcd(t.tm_hour); c[3] = t.tm_wday ? t.tm_wday : 7;
    c[4] = bcd(t.tm_mday); c[5] = bcd(t.tm_mon + 1); c[6] = bcd(t.tm_year - 100);
    for(i = 0; i < len && reg + i < 7; i++) buf[i] = c[reg + i];
    return 0;
}
void NetClockSet(long long utc) {}
void NtpSetClock(int timeout) {}
void NtpStart(void) {}
uint64_t MicrosNow(void) { now_us += 10; return now_us; }
void error(char *msg, ...) { strcpy(lasterr, msg); longjmp(errjmp, 1); }
void MMPrintString(char *s) { fputs(s, stdout); }
void SaveOptions(int c) { saves++; }
void PO2Str(char *s1, const char *s2, int m) { sprintf(lastlist, "OPTION %s %s", s1, s2); }
char *checkstring(char *p, char *tkn) {
    while(*p == ' ') p++;
    while(*tkn && toupper((unsigned char)*tkn) == toupper((unsigned char)*p)) { tkn++; p++; }
    if(*tkn == 0 && (*p == ' ' || *p == ',' || *p == '\'' || *p == '(' || *p == 0)) { while(*p == ' ') p++; return p; }
    return NULL;
}
void makeargs(char **tp, int maxargs, char *argbuf, char *argv[], int *argc, char *delim) {
    char *p = *tp, *o = argbuf;
    int inq = 0;
    *argc = 0;
    while(*p == ' ') p++;
    if(!*p) return;
    argv[(*argc)++] = o;
    for(; *p; p++) {
        if(*p == '"') inq = !inq;
        if(*p == ',' && !inq) { *o++ = 0; argv[(*argc)++] = o; *o++ = ','; *o++ = 0; argv[(*argc)++] = o; while(p[1] == ' ') p++; continue; }
        *o++ = *p;
    }
    *o = 0;
}
MMFLOAT getnumber(char *p) { return strtod(p, NULL); }
char *getCstring(char *p) {
    static char b[128];
    while(*p == ' ') p++;
    if(*p != '"') error("Expected a string");
    strcpy(b, p + 1);
    if(strrchr(b, '"')) *strrchr(b, '"') = 0;
    return b;
}

static int fails, checks;
#define CHECK(c, ...) do { checks++; if(!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while(0)

// OPTION <text> through ZoneOption; 0, or 1 with lasterr
static int option(const char *text) {
    char b[128];
    strcpy(b, text);
    lasterr[0] = 0;
    if(setjmp(errjmp)) return 1;
    if(!ZoneOption(b)) { strcpy(lasterr, "not taken"); return 1; }
    return 0;
}
static const char *listed(void) { lastlist[0] = 0; ClockOptionList(); return lastlist; }

static long gmtoff_at(time_t t) { struct tm l; localtime_r(&t, &l); return l.tm_gmtoff; }

// OPTION TIMEZONE opt against the zoneinfo zone, hour by hour and around each change, 2024 to 2040; then the TZ
// string ZoneTZ gives, read by glibc, against the same
static long long zone_from = 1704067200LL;                          // 1 Jan 2024
static int zone_tz = 1;
static void zone(const char *opt, const char *iana) {
    char cmd[96], tz[64];
    int bad = 0, n = 0;
    long long t;
    bkp = CLOCKTAG | CLOCK_UTC;
    sprintf(cmd, "TIMEZONE %s", opt);
    if(option(cmd)) { CHECK(0, "%s: %s", cmd, lasterr); return; }
    setenv("TZ", iana, 1); tzset();
    for(t = zone_from; t < 2208988800LL; t += 1800) {               // 1 Jan 2024 to 1 Jan 2040, every half hour
        long ref = gmtoff_at((time_t)t);
        int got = ZoneOffset(t);
        long long back = ZoneToUTC(t + got);
        n++;
        if(got != ref) { if(bad++ < 3) printf("  %s at %lld: %d, zoneinfo %ld\n", opt, t, got, ref); }
        // a local time that exists goes back to a UTC that shows it again (the first, if it comes twice)
        if(back + ZoneOffset(back) != t + got || back > t) { if(bad++ < 3) printf("  %s at %lld: back to %lld\n", opt, t, back); }
    }
    CHECK(bad == 0, "OPTION TIMEZONE %s against %s: %d of %d wrong", opt, iana, bad, n);
    rtc.tm_year = 126; rtc.tm_mon = 6; rtc.tm_mday = 1; rtc.tm_hour = 12; rtc.tm_min = rtc.tm_sec = 0;
    ZoneTZ(tz, sizeof(tz));
    setenv("TZ", tz, 1); tzset();
    bad = 0;
    for(t = zone_from; t < 2208988800LL && zone_tz; t += 1800)
        if(ZoneOffset(t) != gmtoff_at((time_t)t)) { if(bad++ < 3) printf("  TZ %s at %lld: %d, glibc %ld\n", tz, t, ZoneOffset(t), gmtoff_at((time_t)t)); }
    CHECK(bad == 0, "TZ string %s for OPTION TIMEZONE %s: %d wrong", tz, opt, bad);
    printf("%-34s %-22s TZ=%-32s list: %s\n", opt, iana, tz, listed());
}

static long long rtc_epoch(void) { return ClockUTC(); }
static void rtc_set(int y, int mo, int d, int h, int mi, int s) {
    time_t e;
    rtc.tm_year = y - 1900; rtc.tm_mon = mo - 1; rtc.tm_mday = d; rtc.tm_hour = h; rtc.tm_min = mi; rtc.tm_sec = s;
    e = timegm(&rtc);
    rtc.tm_wday = (int)((e / 86400 + 3) % 7) + 1;                   // (the RTC's own: 1 Monday to 7)
    rtc_at = now_us; rtc_shift = 0;
}

// the real time, UTC in microseconds: world0 and the time passed; how far the two clocks are from it (ahead is +: the
// DS3231's as its second's start stands); and a GPS's RMC sentence, whose fix was late + age microseconds ago and
// which began to arrive age ago (late: what the receiver took over it)
static long long world0;
static long long truth(void) { return world0 + (long long)now_us; }
static long long rtc_err(void) { return rtc_us() - truth(); }
static long long ds_err(void) { return ds_secs * 1000000 + (long long)(now_us - ds_at) - truth(); }
static void gps(long long late, unsigned age) {
    const long long t = truth() - late - age;
    ClockGPS(t / 1000000, (int)(t % 1000000 / 1000), age);
}
static void gps2(long long late, unsigned age) { gps(late, age); now_us += 1000000; gps(late, age); }
// the routine checks between statements, one every step microseconds, for ms milliseconds
static void run(int ms, int step) {
    const uint64_t end = now_us + (uint64_t)ms * 1000;
    while(now_us < end) { now_us += step; ClockService(); }
}
static long long absll(long long v) { return v < 0 ? -v : v; }
static const char *shown(void) {
    static char b[40];
    RtcGetTime();
    sprintf(b, "%02d-%02d-%04d %02d:%02d:%02d d%d", day, month, year, hour, minute, second, day_of_week);
    return b;
}

int main(void) {
    static const struct { const char *opt, *iana; } zones[] = {
        {"0, EU", "Europe/London"}, {"1, EU", "Europe/Berlin"}, {"2, EU", "Europe/Helsinki"}, {"-1, EU", "Atlantic/Azores"},
        {"-5, US", "America/New_York"}, {"-8, US", "America/Los_Angeles"}, {"-3.5, US", "America/St_Johns"},
        {"10, AU", "Australia/Sydney"}, {"9.5, AU", "Australia/Adelaide"}, {"12, NZ", "Pacific/Auckland"},
        {"5.75", "Asia/Kathmandu"}, {"9.5", "Australia/Darwin"}, {"0", "UTC"}, {"-7", "America/Phoenix"},
        {"2, \"M3.5.0/0,M10.5.0/0\"", "Asia/Beirut"}, {"2, \"M4.5.5/0,M10.5.4/24\"", "Africa/Cairo"},
        {"-4, \"M9.1.6/24,M4.1.6/24\"", "America/Santiago"}, {"2, \"M3.4.4/26,M10.5.0\"", "Asia/Jerusalem"},
        {"-6, \"M9.1.6/22,M4.1.6/22\"", "Pacific/Easter"}, {"11, AU", "Pacific/Norfolk"}, {"-3, US", "America/Miquelon"},
        {"2, EU", "Europe/Chisinau"},
        {"1, \"M3.5.0,M10.5.0/3\"", "Europe/Paris"}, {"12.75, \"M9.5.0/2:45,M4.1.0/3:45\"", ""},
    };
    int i;
    Option.TimeZone = TIMEZONE_OFF;
    rtc_set(2026, 7, 1, 12, 0, 0);
    for(i = 0; i < (int)(sizeof(zones) / sizeof(zones[0])); i++) {
        if(!*zones[i].iana) {                                       // (Chatham's rule is at 2:45: not a whole hour, refused)
            char cmd[96];
            sprintf(cmd, "TIMEZONE %s", zones[i].opt);
            CHECK(option(cmd) == 1, "%s was taken", cmd);
            continue;
        }
        zone(zones[i].opt, zones[i].iana);
    }

    zone_from = 1735689600LL; zone_tz = 0;                          // Greenland, at UTC-2 since 2024: its rule is the EU's, at
    zone("-2, EU", "America/Nuuk");                                 // 23:00 on the Saturday (not its TZ string: Clock.c)
    zone_from = 1704067200LL; zone_tz = 1;

    // the option's errors and its listing
    CHECK(option("TIMEZONE 15") && !strcmp(lasterr, "Invalid Time Offset"), "15: %s", lasterr);
    CHECK(option("TIMEZONE 1.1") && !strcmp(lasterr, "Time offset must be in quarter hours"), "1.1: %s", lasterr);
    CHECK(option("TIMEZONE 1, \"M13.5.0,M10.5.0\"") && !strcmp(lasterr, "Invalid daylight saving rule"), "M13: %s", lasterr);
    CHECK(option("TIMEZONE 1, \"M3.5.0\"") && !strcmp(lasterr, "Invalid daylight saving rule"), "half a rule: %s", lasterr);
    CHECK(option("TIMEZONE 1, \"M3.5.0,M10.5.0x\"") && !strcmp(lasterr, "Invalid daylight saving rule"), "trailing: %s", lasterr);
    CHECK(option("TIMEZONE 1, \"M3.6.0,M10.5.0\"") && !strcmp(lasterr, "Invalid daylight saving rule"), "week 6: %s", lasterr);
    CHECK(option("TIMEZONE 1, 2, 3") == 1, "three arguments taken");
    CHECK(!option("TIMEZONE 1, eu") && !strcmp(listed(), "OPTION TIMEZONE 1, EU"), "eu: %s", listed());
    CHECK(!option("TIMEZONE -3.5, \"m3.2.0 , m11.1.0\"") && !strcmp(listed(), "OPTION TIMEZONE -3.5, US"), "US written out: %s", listed());
    CHECK(!option("TIMEZONE 2, \"M3.5.5/0,M10.5.0/1\"") && !strcmp(listed(), "OPTION TIMEZONE 2, \"M3.5.5/0,M10.5.0/1\""), "written out: %s", listed());
    CHECK(!option("TIMEZONE OFF") && !*listed(), "OFF listed: %s", listed());
    CHECK(!option("TIMEZONE 0") && !strcmp(listed(), "OPTION TIMEZONE 0"), "0: %s", listed());
    CHECK(!ZoneOption("WIFI x"), "another option taken");
    { char tz[48];                                                 // in a program too, and as MM.INFO(OPTION TIMEZONE) gives it
      CurrentLinePtr = "x";
      CHECK(!option("TIMEZONE 9.5, AU"), "refused in a program: %s", lasterr);
      CurrentLinePtr = NULL;
      ZoneOptionText(tz); CHECK(!strcmp(tz, "9.5, AU"), "the option's text: %s", tz);
      option("TIMEZONE 2, \"M3.5.0/0,M10.5.0/0\""); ZoneOptionText(tz); CHECK(!strcmp(tz, "2, \"M3.5.0/0,M10.5.0/0\""), "the option's text: %s", tz);
      option("TIMEZONE OFF"); ZoneOptionText(tz); CHECK(!strcmp(tz, "OFF"), "the option's text: %s", tz);
      option("TIMEZONE 0"); }

    // the clock's state. A clock from an older firmware (local time, 14:00 in Berlin's summer), no zone:
    Option.TimeZone = TIMEZONE_OFF; memset(Option.DST, 0, 4); bkp = 0;
    rtc_set(2026, 7, 1, 14, 0, 0);
    CHECK(!strcmp(shown(), "01-07-2026 14:00:00 d3"), "before a zone: %s", shown());
    option("TIMEZONE 1, EU");                                       // the time shown stays, the clock moves to UTC
    CHECK(!strcmp(shown(), "01-07-2026 14:00:00 d3") && rtc.tm_hour == 12 && ClockIsUTC(), "zone given to a local clock: %s, RTC hour %d", shown(), rtc.tm_hour);
    option("TIMEZONE 0, EU");                                       // the clock holds UTC now: it stays, the time shown moves
    CHECK(!strcmp(shown(), "01-07-2026 13:00:00 d3") && rtc.tm_hour == 12, "zone changed: %s", shown());
    option("TIMEZONE OFF");
    CHECK(!strcmp(shown(), "01-07-2026 12:00:00 d3") && rtc.tm_hour == 12, "zone off: %s", shown());
    ClockSetLocal(2026, 7, 1, 14, 30, 0, 0);                         // typed with no zone: a local time again
    CHECK(!ClockIsUTC() && rtc.tm_hour == 14, "typed with no zone: RTC hour %d", rtc.tm_hour);
    option("TIMEZONE 10, AU");                                      // (July: Sydney's winter, UTC+10)
    CHECK(!strcmp(shown(), "01-07-2026 14:30:00 d3") && rtc.tm_hour == 4 && ClockIsUTC(), "zone given again: %s, RTC hour %d", shown(), rtc.tm_hour);
    ClockSetLocal(2026, 12, 25, 8, 0, 0, 0);                         // TIME$ = with a zone: Sydney's summer, UTC+11
    CHECK(rtc.tm_mday == 24 && rtc.tm_hour == 21 && rtc.tm_wday == 4 && !strcmp(shown(), "25-12-2026 08:00:00 d5"), "typed in Sydney: %s, RTC day %d hour %d wday %d", shown(), rtc.tm_mday, rtc.tm_hour, rtc.tm_wday);

    // the start-up: a zone and a clock not marked (8 December's firmware: WEB NTP set the zone's time)
    Option.TimeZone = 4; memset(Option.DST, 0, 4); bkp = 0;
    rtc_set(2026, 12, 9, 10, 0, 0);
    CHECK(ClockStart(0) == 0 && rtc.tm_hour == 9 && ClockIsUTC() && !strcmp(shown(), "09-12-2026 10:00:00 d3"), "start-up's move: %s, RTC hour %d", shown(), rtc.tm_hour);
    CHECK(ClockStart(0) == 0 && rtc.tm_hour == 9, "moved twice: RTC hour %d", rtc.tm_hour);
    CHECK(ClockStart(1) == 1, "a lost clock not asked for");
    Option.TimeZone = TIMEZONE_OFF; bkp = 0; rtc_set(2026, 12, 9, 10, 0, 0);
    CHECK(ClockStart(0) == 0 && rtc.tm_hour == 10 && !ClockIsUTC(), "start-up with no zone touched the clock");

    // NTP's time, the clock in UTC; the year's ends
    option("TIMEZONE 1, EU");
    ClockSetUTC(1781006400LL, 1);                                   // 9 June 2026 12:00:00 UTC
    CHECK(!strcmp(shown(), "09-06-2026 14:00:00 d2"), "NTP's time in Berlin: %s", shown());

    // daylight saving by hand (Peter, 10 December 2026: a user where there is daylight saving may not want the firmware
    // to change the hour). The zone given without a rule takes the rule off, and the time then never moves by itself;
    // the hour is put on by giving the zone an hour further on, which moves the time shown and leaves the clock alone
    { char tz[48];
      CHECK(!option("TIMEZONE 1") && !DstStart() && !DstEnd(), "the rule not taken off by a zone given without one");
      CHECK(ZoneOffset(1781006400LL) == 3600 && ZoneOffset(1765281600LL) == 3600, "no rule, and summer is not winter: %d, %d", ZoneOffset(1781006400LL), ZoneOffset(1765281600LL));
      CHECK(!strcmp(shown(), "09-06-2026 13:00:00 d2") && rtc_epoch() == 1781006400LL, "the rule taken off: %s", shown());
      ZoneOptionText(tz); CHECK(!strcmp(tz, "1") && !strcmp(listed(), "OPTION TIMEZONE 1"), "listed with no rule: %s", tz);
      CHECK(!option("TIMEZONE 2") && !strcmp(shown(), "09-06-2026 14:00:00 d2") && rtc_epoch() == 1781006400LL, "the hour put on by hand: %s", shown());
      ZoneTZ(tz, sizeof(tz)); CHECK(!strcmp(tz, "LCL-2"), "TZ with the hour put on by hand: %s", tz);
      option("TIMEZONE 1, EU"); }
    ClockSetUTC(100, -1);
    CHECK(rtc.tm_year == 100 && rtc.tm_mon == 0 && rtc.tm_mday == 1 && rtc.tm_hour == 0, "before 2000 not held at 2000");
    ClockSetUTC(5000000000LL, -1);
    CHECK(rtc.tm_year == 199 && rtc.tm_mon == 11 && rtc.tm_mday == 31 && rtc.tm_hour == 23, "after 2099 not held at 2099");

    /* ---- the fraction of the second (a forum reader, 9 December 2026). The real time is 12:00:00 UTC on 9 December
       2026 as this starts ---- */
    option("TIMEZONE 0"); Option.RTCinstalled = 0; ds_present = 0;
    world0 = 1796817600000000LL - (long long)now_us;
    { int k; long long worst = 0;
      for(k = 0; k < 40; k++) {                                     // NTP's time, at 40 points in the second
          now_us += 137911;
          ClockNTP(truth());
          if(absll(rtc_err()) > worst) worst = absll(rtc_err());
      }
      CHECK(worst <= 300, "NTP's time went in %lld us out", worst); }
    now_us += 400000;
    { long long e = rtc_err();
      ClockMove(3600, -1);                                          // a move by whole seconds, as a zone's
      CHECK(absll(rtc_err() - e - 3600000000LL) <= 300, "a move of an hour lost the fraction: %lld us", rtc_err() - e - 3600000000LL);
      ClockMove(-3600, -1);
      CHECK(absll(rtc_err() - e) <= 600, "a move back lost the fraction: %lld us", rtc_err() - e);
      { long long u = ClockUTC();                                   // TIME$ = 0: the second kept, and started afresh
        ClockSetUTC(u, -1);
        CHECK(rtc_us() / 1000000 == u && rtc_us() % 1000000 < 400, "TIME$ = 0: second %lld, %lld us into it", rtc_us() / 1000000 - u, rtc_us() % 1000000);
        ClockNTP(truth()); e = rtc_err(); }
      RtcGetTime();                                                 // DATE$ = the same date: the time of day, with its fraction
      ClockSetLocal(year, month, day, hour, minute, second, RtcSubTicks * 15625 / 64);
      CHECK(absll(rtc_err() - e) <= 900, "DATE$ = lost the fraction: %lld us", rtc_err() - e);
      bkp = 0; Option.TimeZone = TIMEZONE_OFF; e = rtc_err();
      option("TIMEZONE 2");                                         // a zone given to a clock that held a local time: moved 2 hours
      CHECK(absll(rtc_err() - e + 7200000000LL) <= 300, "the move to UTC lost the fraction: %lld us", rtc_err() - e + 7200000000LL);
      option("TIMEZONE 0"); ClockNTP(truth()); }

    // with a DS3231: written at once, and again as the H743's second starts
    Option.RTCinstalled = 1; ds_present = 1; ds_writes = 0;
    now_us += 430000;
    ClockNTP(truth());
    CHECK(ds_writes == 1 && DsWriteDue && absll(rtc_err()) <= 300, "set with a DS3231: %d writes, due %d, %lld us", ds_writes, DsWriteDue, rtc_err());
    ClockCheck();                                                   // (a RUN meanwhile: the H743 is not put back to the DS3231's)
    CHECK(absll(rtc_err()) <= 300, "the check before the DS3231 was written again moved the clock: %lld us", rtc_err());
    run(1100, 2000);
    CHECK(ds_writes == 2 && !DsWriteDue && absll(ds_err()) <= 3500, "the DS3231's second: %d writes, %lld us out", ds_writes, ds_err());
    now_us += 990500 - (truth() % 1000000);                         // the check that comes 9.5 ms before the second waits for it
    ClockNTP(truth() + 400000); DsHunt = 0;
    now_us += (uint64_t)((590500 - truth() % 1000000 + 1000000) % 1000000);
    ClockService();
    CHECK(ds_writes == 4 && absll(ds_err() - 400000) <= 600, "the DS3231 written at the second's start: %d writes, %lld us out", ds_writes, ds_err() - 400000);
    ClockNTP(truth()); run(1100, 2000);

    // the DS3231's time back into the H743's RTC: the H743 0.3 s ahead, and the hour's watch for the DS3231's second
    { uint64_t at;
      rtc_shift += 300000;
      ClockCheck();                                                 // (within the DS3231's second and a quarter: left)
      CHECK(absll(rtc_err() - 300000) <= 300 && !DsHunt, "a clock 0.3 s ahead was copied over: %lld us", rtc_err());
      CopyClockDue = 1; run(1200, 2000);
      CHECK(!DsHunt && absll(rtc_err() - ds_err()) <= 3500, "the watch left the H743 %lld us from the DS3231", rtc_err() - ds_err());
      at = rtc_at;
      CopyClockDue = 1; run(1200, 2000);                            // and again: within 8 ms, so not written
      CHECK(!DsHunt && rtc_at == at, "a clock already right was written again");
      rtc_shift -= 200000;
      CopyClockDue = 1; run(1200, 5000);                            // checks 5 ms apart find it too
      CHECK(!DsHunt && absll(rtc_err() - ds_err()) <= 3500, "the watch at 5 ms left the H743 %lld us from the DS3231", rtc_err() - ds_err());
      rtc_shift -= 200000; at = rtc_at;
      CopyClockDue = 1; run(9000, 7000);                            // 7 ms apart: never two reads close enough, the clock left
      CHECK(DsHunt && rtc_at == at, "the watch set the clock from reads 7 ms apart");
      run(2000, 7000);
      CHECK(!DsHunt && rtc_at == at, "the watch did not give up after 10 s");
      rtc_shift += 5000000;                                         // 5 s out, at a RUN: the DS3231's seconds in, and the watch
      ClockCheck();
      CHECK(DsHunt && rtc_err() - ds_err() <= 0 && rtc_err() - ds_err() > -1001000, "a clock 5 s out after the check: %lld us", rtc_err() - ds_err());
      run(1200, 2000);
      CHECK(!DsHunt && absll(rtc_err() - ds_err()) <= 3500, "and after the watch: %lld us", rtc_err() - ds_err());
      rtc_shift -= 3300000;                                         // the start-up
      CHECK(ClockStart(0) == 0 && DsHunt, "the start-up did not start the watch");
      run(1200, 2000);
      CHECK(!DsHunt && absll(rtc_err() - ds_err()) <= 3500, "after the start-up's watch: %lld us", rtc_err() - ds_err());
      ds_present = 0;                                               // a DS3231 that stops answering ends the watch
      CopyClockDue = 1; run(10, 2000);
      CHECK(!DsHunt, "the watch went on without a DS3231");
      Option.RTCinstalled = 0; }

    // a GPS's time: never with OPTION TIMEZONE OFF, nor a date before 2026 (a receiver whose week number has rolled
    // over), nor from sentences that arrive all at once (what a USB device held while its port was closed); at the
    // first fix that arrives a second after the one before it, a quarter of an hour after that and then hourly, when
    // the clock is 0.1 s or more out, and never for an hour after NTP set it. The receiver here takes 150 ms over a
    // fix, so the clock ends 150 ms late. (Each gps2 after a gap of an hour is a receiver starting again.)
    ClockNTP(truth()); NtpAt = 0;
    option("TIMEZONE OFF"); rtc_shift += 5000000; bkp = 0;
    gps2(150000, 0);
    CHECK(absll(rtc_err() - 5000000) <= 600 && !ClockIsUTC(), "a GPS set the clock with no zone");
    option("TIMEZONE 0, EU"); bkp = 0;
    now_us += 1000000;
    ClockGPS(1167652800LL, 0, 0); now_us += 1000000; ClockGPS(1167652801LL, 0, 0);     // 1 January 2007
    CHECK(absll(rtc_err() - 5000000) <= 600, "a GPS's date of 2007 set the clock");
    now_us += 5000000;
    { long long t = truth() / 1000000 - 100;
      ClockGPS(t, 0, 0); now_us += 1000;                            // three old sentences a millisecond apart,
      ClockGPS(t + 1, 0, 0); now_us += 1000;                        // a second on in their own time each
      ClockGPS(t + 2, 0, 0); }
    CHECK(absll(rtc_err() - 5000000) <= 600, "sentences that came all at once set the clock: %lld", rtc_err());
    now_us += 1000000;
    gps(150000, 0);                                                 // the first live one: 98 seconds on from the last, 1 s later
    CHECK(absll(rtc_err() - 5000000) <= 600, "the first sentence after a backlog set the clock: %lld", rtc_err());
    now_us += 1000000;
    gps(150000, 0);                                                 // and the next, a second on in both: the clock is set
    CHECK(absll(rtc_err() + 150000) <= 1500 && ClockIsUTC(), "the first live fix: the clock %lld us out", rtc_err());
    rtc_shift += 3000000; now_us += 1000000;
    gps2(150000, 0);                                                // within the hour: left
    CHECK(absll(rtc_err() - 2850000) <= 1500, "a second fix within the hour set the clock");
    rtc_shift -= 3000000 - 60000; now_us += 3600000001ull;
    gps2(150000, 0);                                                // an hour on, 60 ms from the GPS's time: left
    CHECK(absll(rtc_err() + 90000) <= 1500, "a clock 60 ms from the GPS's time was set: %lld", rtc_err());
    rtc_shift += 80000; now_us += 3600000001ull;
    gps2(150000, 250000);                                           // and 140 ms from it: set, from a sentence parsed 250 ms late
    CHECK(absll(rtc_err() + 150000) <= 1500, "a clock 140 ms from the GPS's time: %lld us out", rtc_err());
    rtc_shift += 400000; now_us += 3600000001ull;
    gps2(150000, 900000);                                           // sentences parsed 0.9 s late are passed over,
    CHECK(absll(rtc_err() - 250000) <= 1500, "a sentence held 0.9 s set the clock: %lld", rtc_err());
    now_us += 1000000; gps(150000, 900000); now_us += 1000000;
    gps(150000, 3000);                                              // and the next prompt one is used (the hour was not spent)
    CHECK(absll(rtc_err() + 150000) <= 1500, "the sentence after the held ones: %lld us out", rtc_err());
    // NTP: for an hour a GPS leaves the clock alone, however far out it finds it (a receiver that has just started
    // gives UTC 2 seconds wrong, with its fix marked valid: the PicoMite's measurement, 10 December 2026)
    ClockNTP(truth());
    now_us += 1800000000ull; rtc_shift += 2000000;
    gps2(150000, 0);
    CHECK(absll(rtc_err() - 2000000) <= 1500, "a GPS moved NTP's time within its hour: %lld", rtc_err());
    now_us += 1800000001ull;
    gps2(150000, 0);                                                // the hour over: set, as before
    CHECK(absll(rtc_err() + 150000) <= 1500, "after NTP's hour: %lld", rtc_err());
    // the second look, a quarter of an hour after the receiver's first, then hourly: the sentences a second apart
    { int i;
      rtc_shift += 2000000;                                         // (as if that first fix had been 2 s wrong)
      for(i = 0; i < 890; i++) { now_us += 1000000; gps(150000, 0); }
      CHECK(absll(rtc_err() - 1850000) <= 3000, "a look before the quarter of an hour was up: %lld", rtc_err());
      for(i = 0; i < 20; i++) { now_us += 1000000; gps(150000, 0); }
      CHECK(absll(rtc_err() + 150000) <= 1500, "the look a quarter of an hour after the first: %lld", rtc_err());
      rtc_shift += 500000;
      for(i = 0; i < 3500; i++) { now_us += 1000000; gps(150000, 0); }
      CHECK(absll(rtc_err() - 350000) <= 3000, "a third look within the hour of the second: %lld", rtc_err());
      for(i = 0; i < 200; i++) { now_us += 1000000; gps(150000, 0); }
      CHECK(absll(rtc_err() + 150000) <= 1500, "the hourly look: %lld", rtc_err()); }
    // a time typed ends NTP's hour
    ClockNTP(truth());
    ClockSetMicros(truth() + 3000000, -1);
    now_us += 60000000;
    gps2(150000, 0);
    CHECK(absll(rtc_err() + 150000) <= 1500, "a typed time did not end NTP's hour: %lld", rtc_err());
    option("TIMEZONE 1, EU");

    // the hour that daylight saving skips (Berlin, 29 March 2026, 02:30 does not exist) and the one that comes twice
    ClockSetLocal(2026, 3, 29, 2, 30, 0, 0);
    CHECK(!strcmp(shown(), "29-03-2026 03:30:00 d7"), "the skipped hour: %s", shown());
    ClockSetLocal(2026, 10, 25, 2, 30, 0, 0);
    CHECK(!strcmp(shown(), "25-10-2026 02:30:00 d7") && rtc.tm_hour == 0, "the hour that comes twice: %s, RTC hour %d", shown(), rtc.tm_hour);

    // the loader's TZ string with no rule, and with no zone
    { char tz[64];
      option("TIMEZONE 5.5"); ZoneTZ(tz, sizeof(tz)); CHECK(!strcmp(tz, "LCL-5:30"), "TZ 5.5: %s", tz);
      option("TIMEZONE OFF"); CHECK(ZoneTZ(tz, sizeof(tz)) == 0 && !strcmp(tz, "UTC0"), "no zone TZ: %s", tz);
      option("TIMEZONE -3.5"); ZoneTZ(tz, sizeof(tz)); CHECK(!strcmp(tz, "LCL3:30"), "TZ -3.5: %s", tz); }

    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
