// clock_host.c: Src/Clock.c (the clock in UTC, OPTION TIMEZONE and its daylight saving rules) run on a PC against the
// system's time zone database, with the firmware's side stubbed (clock_stub/). On Linux or WSL, from tests/host:
//   gcc -std=c99 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Wall -Wno-unused-parameter -Iclock_stub clock_host.c -lm -o /tmp/clock_host && /tmp/clock_host
// It checks: each preset rule (EU, US, AU, NZ) and several written out, every half hour from 2024 to 2040, against
// zoneinfo's zone; local time back to UTC; the TZ string a loadable program is given, read by glibc; OPTION TIMEZONE's
// errors and listing; and what the clock does when a zone is set, changed and typed under. "n checks, 0 failed" at
// its end. (A zone whose government changes its rules will show here as wrong: check zoneinfo's own rule first,
// tail -1 /usr/share/zoneinfo/<zone>.)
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

static struct tm rtc;                   // the simulated RTC
static uint32_t bkp;
static jmp_buf errjmp;
static char lasterr[128], lastlist[128];
static int saves;

int HAL_RTC_SetTime(RTC_HandleTypeDef *h, RTC_TimeTypeDef *t, int f) { rtc.tm_hour = t->Hours; rtc.tm_min = t->Minutes; rtc.tm_sec = t->Seconds; return 0; }
int HAL_RTC_SetDate(RTC_HandleTypeDef *h, RTC_DateTypeDef *t, int f) { rtc.tm_wday = t->WeekDay; rtc.tm_mon = t->Month - 1; rtc.tm_mday = t->Date; rtc.tm_year = t->Year + 100; return 0; }
uint32_t HAL_RTCEx_BKUPRead(RTC_HandleTypeDef *h, int r) { return bkp; }
void HAL_RTCEx_BKUPWrite(RTC_HandleTypeDef *h, int r, uint32_t v) { bkp = v; }
void RtcRead(struct tm *t) { *t = rtc; }
void RtcGetTime(void) {
    struct tm t;
    RtcRead(&t);
    if(ZoneInUse()) ZoneLocal(&t);
    second = t.tm_sec; minute = t.tm_min; hour = t.tm_hour; day = t.tm_mday; month = t.tm_mon + 1; year = t.tm_year + 1900;
    day_of_week = t.tm_wday ? t.tm_wday : 7;
}
uint8_t DS3231_WR_Reg(uint16_t reg, uint8_t *buf, uint8_t len) { return 0; }
uint8_t DS3231_RD_Reg(uint16_t reg, uint8_t *buf, uint8_t len) { return 1; }
void NetClockSet(long long utc) {}
void NtpSetClock(int timeout) {}
static uint64_t now_us = 1;
uint64_t MicrosNow(void) { return now_us; }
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

// OPTION <text> through ClockOption; 0, or 1 with lasterr
static int option(const char *text) {
    char b[128];
    strcpy(b, text);
    lasterr[0] = 0;
    if(setjmp(errjmp)) return 1;
    if(!ClockOption(b)) { strcpy(lasterr, "not taken"); return 1; }
    return 0;
}
static const char *listed(void) { lastlist[0] = 0; ClockOptionList(); return lastlist; }

static long gmtoff_at(time_t t) { struct tm l; localtime_r(&t, &l); return l.tm_gmtoff; }

// OPTION TIMEZONE opt against the zoneinfo zone, hour by hour and around each change, 2024 to 2040; then the TZ
// string ClockZone gives, read by glibc, against the same
static long long zone_from = 1704067200LL;                          // 1 Jan 2024
static int zone_tz = 1;
static void zone(const char *opt, const char *iana) {
    char cmd[96], tz[64];
    int bad = 0, n = 0;
    long long t;
    ZoneSession = ZONE_NONE;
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
    ClockZone(tz, sizeof(tz));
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
}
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
    CHECK(!ClockOption("WIFI x"), "another option taken");
    { char tz[48];                                                 // in a program too, and as MM.INFO(OPTION TIMEZONE) gives it
      CurrentLinePtr = "x";
      CHECK(!option("TIMEZONE 9.5, AU"), "refused in a program: %s", lasterr);
      CurrentLinePtr = NULL;
      ClockOptionText(tz); CHECK(!strcmp(tz, "9.5, AU"), "the option's text: %s", tz);
      option("TIMEZONE 2, \"M3.5.0/0,M10.5.0/0\""); ClockOptionText(tz); CHECK(!strcmp(tz, "2, \"M3.5.0/0,M10.5.0/0\""), "the option's text: %s", tz);
      option("TIMEZONE OFF"); ClockOptionText(tz); CHECK(!strcmp(tz, "OFF"), "the option's text: %s", tz);
      option("TIMEZONE 0"); }

    // the clock's state. A clock from an older firmware (local time, 14:00 in Berlin's summer), no zone:
    Option.TimeZone = TIMEZONE_OFF; memset(Option.DST, 0, 4); ZoneSession = ZONE_NONE; bkp = 0;
    rtc_set(2026, 7, 1, 14, 0, 0);
    CHECK(!strcmp(shown(), "01-07-2026 14:00:00 d3"), "before a zone: %s", shown());
    option("TIMEZONE 1, EU");                                       // the time shown stays, the clock moves to UTC
    CHECK(!strcmp(shown(), "01-07-2026 14:00:00 d3") && rtc.tm_hour == 12 && ClockIsUTC(), "zone given to a local clock: %s, RTC hour %d", shown(), rtc.tm_hour);
    option("TIMEZONE 0, EU");                                       // the clock holds UTC now: it stays, the time shown moves
    CHECK(!strcmp(shown(), "01-07-2026 13:00:00 d3") && rtc.tm_hour == 12, "zone changed: %s", shown());
    option("TIMEZONE OFF");
    CHECK(!strcmp(shown(), "01-07-2026 12:00:00 d3") && rtc.tm_hour == 12, "zone off: %s", shown());
    ClockSetLocal(2026, 7, 1, 14, 30, 0);                           // typed with no zone: a local time again
    CHECK(!ClockIsUTC() && rtc.tm_hour == 14, "typed with no zone: RTC hour %d", rtc.tm_hour);
    option("TIMEZONE 10, AU");                                      // (July: Sydney's winter, UTC+10)
    CHECK(!strcmp(shown(), "01-07-2026 14:30:00 d3") && rtc.tm_hour == 4 && ClockIsUTC(), "zone given again: %s, RTC hour %d", shown(), rtc.tm_hour);
    ClockSetLocal(2026, 12, 25, 8, 0, 0);                           // TIME$ = with a zone: Sydney's summer, UTC+11
    CHECK(rtc.tm_mday == 24 && rtc.tm_hour == 21 && rtc.tm_wday == 4 && !strcmp(shown(), "25-12-2026 08:00:00 d5"), "typed in Sydney: %s, RTC day %d hour %d wday %d", shown(), rtc.tm_mday, rtc.tm_hour, rtc.tm_wday);

    // the start-up: a zone and a clock not marked (8 December's firmware: WEB NTP set the zone's time)
    Option.TimeZone = 4; memset(Option.DST, 0, 4); bkp = 0;
    rtc_set(2026, 12, 9, 10, 0, 0);
    CHECK(ClockStart(0) == 0 && rtc.tm_hour == 9 && ClockIsUTC() && !strcmp(shown(), "09-12-2026 10:00:00 d3"), "start-up's move: %s, RTC hour %d", shown(), rtc.tm_hour);
    CHECK(ClockStart(0) == 0 && rtc.tm_hour == 9, "moved twice: RTC hour %d", rtc.tm_hour);
    CHECK(ClockStart(1) == 1, "a lost clock not asked for");
    Option.TimeZone = TIMEZONE_OFF; bkp = 0; rtc_set(2026, 12, 9, 10, 0, 0);
    CHECK(ClockStart(0) == 0 && rtc.tm_hour == 10 && !ClockIsUTC(), "start-up with no zone touched the clock");

    // WEB NTP offset: the session's zone, the clock in UTC; TIME$ = n; the year's ends
    option("TIMEZONE 1, EU");
    ClockSetUTC(1781006400LL, 1);                                   // 9 June 2026 12:00:00 UTC
    CHECK(!strcmp(shown(), "09-06-2026 14:00:00 d2"), "NTP's time in Berlin: %s", shown());
    ZoneSession = -8 * 3600;
    CHECK(!strcmp(shown(), "09-06-2026 04:00:00 d2") && rtc_epoch() == 1781006400LL, "WEB NTP -8: %s", shown());
    ClockSetLocal(2026, 6, 9, 5, 0, 0);
    CHECK(rtc_epoch() == 1781006400LL + 3600, "typed under WEB NTP -8: %lld", rtc_epoch());
    ZoneSession = ZONE_NONE;
    ClockSetUTC(100, -1);
    CHECK(rtc.tm_year == 100 && rtc.tm_mon == 0 && rtc.tm_mday == 1 && rtc.tm_hour == 0, "before 2000 not held at 2000");
    ClockSetUTC(5000000000LL, -1);
    CHECK(rtc.tm_year == 199 && rtc.tm_mon == 11 && rtc.tm_mday == 31 && rtc.tm_hour == 23, "after 2099 not held at 2099");

    // a GPS's time: never with OPTION TIMEZONE OFF, nor a date before 2026 (a receiver whose week number has rolled
    // over), nor from sentences that arrive all at once (what a USB device held while its port was closed); at the
    // first fix that arrives a second after the one before it, then hourly, when the clock is 2 seconds or more out
#define GPS2(u) do { ClockGPS((u) - 1); now_us += 1000000; ClockGPS(u); now_us += 1000000; } while(0)
    option("TIMEZONE OFF"); rtc_set(2026, 12, 9, 10, 0, 0); bkp = 0;
    GPS2(1796817600LL);                                             // 9 December 2026 12:00:00 UTC
    CHECK(rtc.tm_hour == 10 && !ClockIsUTC(), "a GPS set the clock with no zone");
    option("TIMEZONE 0, EU"); bkp = 0;
    GPS2(1167652800LL);                                             // 1 January 2007
    CHECK(rtc.tm_hour == 10 && rtc.tm_year == 126, "a GPS's date of 2007 set the clock");
    now_us += 5000000;
    ClockGPS(1796817500LL); now_us += 1000;                         // three old sentences a millisecond apart,
    ClockGPS(1796817501LL); now_us += 1000;                         // a second on in their own time each
    ClockGPS(1796817502LL);
    CHECK(rtc.tm_hour == 10, "sentences that came all at once set the clock: %s", shown());
    now_us += 1000000;
    ClockGPS(1796817599LL);                                         // the first live one: 97 seconds on from the last, 1 s later
    CHECK(rtc.tm_hour == 10, "the first sentence after a backlog set the clock: %s", shown());
    now_us += 1000000;
    ClockGPS(1796817600LL);                                         // and the next, a second on in both: the clock is set
    CHECK(rtc.tm_hour == 12 && rtc.tm_min == 0 && ClockIsUTC(), "the first live fix did not set the clock: %s", shown());
    now_us += 1000000;
    GPS2(1796817700LL);                                             // within the hour: left
    CHECK(rtc_epoch() == 1796817600LL, "a second fix within the hour set the clock");
    now_us += 3600000001ull;
    GPS2(1796817601LL);                                             // an hour on, a second out: left
    CHECK(rtc_epoch() == 1796817600LL, "a clock a second out was set");
    now_us += 3600000001ull;
    GPS2(1796817602LL);                                             // and 2 seconds out: set
    CHECK(rtc_epoch() == 1796817602LL, "a clock 2 seconds out was not set");
    option("TIMEZONE 1, EU");

    // the hour that daylight saving skips (Berlin, 29 March 2026, 02:30 does not exist) and the one that comes twice
    ClockSetLocal(2026, 3, 29, 2, 30, 0);
    CHECK(!strcmp(shown(), "29-03-2026 03:30:00 d7"), "the skipped hour: %s", shown());
    ClockSetLocal(2026, 10, 25, 2, 30, 0);
    CHECK(!strcmp(shown(), "25-10-2026 02:30:00 d7") && rtc.tm_hour == 0, "the hour that comes twice: %s, RTC hour %d", shown(), rtc.tm_hour);

    // the loader's TZ string with a WEB NTP offset, and with no zone
    { char tz[64];
      ZoneSession = 19800; ClockZone(tz, sizeof(tz)); CHECK(!strcmp(tz, "LCL-5:30"), "session TZ: %s", tz);
      ZoneSession = ZONE_NONE; option("TIMEZONE OFF"); CHECK(ClockZone(tz, sizeof(tz)) == 0 && !strcmp(tz, "UTC0"), "no zone TZ: %s", tz);
      option("TIMEZONE -3.5"); ClockZone(tz, sizeof(tz)); CHECK(!strcmp(tz, "LCL3:30"), "TZ -3.5: %s", tz); }

    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
