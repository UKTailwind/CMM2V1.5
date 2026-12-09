/* Clock.c: the Colour Maximite 2's clock in UTC (Peter, 9 December 2026: "Time, time zones and daylight saving on the
   PicoMite and the Colour Maximite 2: a proposal for discussion", made here first).

   One clock, in UTC: the H743's RTC, and the DS3231 with OPTION DS3231 ON, both hold UTC. OPTION TIMEZONE is the only
   offset: its hours from UTC, with an optional daylight saving rule, are added when the time is read (RtcGetTime,
   I2C.c), so TIME$, DATE$, DATETIME$(NOW), EPOCH(NOW), DAY$(NOW), the status line and the files' dates are local time.
   TIME$ =, DATE$ = and the start-up's question take local time. WEB NTP and a GPS set UTC, with no offset. TLS and
   the loadable programs get UTC (NetClockSet, the loader's clock_utc).

   With OPTION TIMEZONE OFF, the default, or 0 with no rule, local time and UTC are the same thing and nothing here
   runs when the time is read: the clock is what was last put into it, as it always was.

   The clock's state is kept beside it, in the RTC's backup register 3 (the coin cell keeps it with both clocks):
   whether the clock holds UTC. It does once NTP or a GPS has set it, or the time was typed with a zone set. It does
   not when the time was typed with OPTION TIMEZONE OFF, or by a firmware before this: the clock is then the local
   time of a zone nobody has named. OPTION TIMEZONE given then keeps the time shown and moves the clock to UTC
   (ClockOption); given when the clock holds UTC, it leaves the clock alone and the time shown moves to the new zone.
   The options are erased by a firmware update and the backup register is not, so the zone typed again after one
   brings the right time back.

   The fraction of the second is kept (a forum reader, 9 December 2026: a clock set at an arbitrary point within the
   running second is up to a second out). The H743's RTC counts 4096ths of a second and can be shifted by them, so
   NTP's time goes in to a quarter of a millisecond (RtcSet) and a GPS's as near as its sentence allows (ClockGPS),
   and DATE$ = or a move to another zone keeps the fraction it had (TIME$ =, a string or a number of seconds, starts
   the second as the command runs, as it always did and as the PicoMite's does). A DS3231 cannot be shifted: its
   second starts when its seconds are written. So it is written twice, at once (TIME$ reads it) and again as the
   H743's next second starts; and its time is brought back into the H743's RTC by watching for its second to change,
   a read a millisecond for up to a second, from the routine checks between statements (ClockService), not by copying
   its whole seconds in at whatever point of the second it happened to be read, as every RUN, every line typed at
   the prompt and every hour used to.

   All of it runs in the foreground, so it is in bank 2 (the linker script's .bank2). */
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include <time.h>
#include "Loader.h"                                             // (MicrosNow)

extern RTC_HandleTypeDef hrtc;
extern time_t timegm(const struct tm *tm);                          // (GPS.c's, as its gmtime_r)
extern uint8_t DS3231_WR_Reg(uint16_t reg, uint8_t *buf, uint8_t len);
extern uint8_t DS3231_RD_Reg(uint16_t reg, uint8_t *buf, uint8_t len);
extern void NetClockSet(long long utc);                             // (Src/net/WebMite_cmm2.c: mbedTLS's time)

#define CLOCKTAG  0x434C4B00u           // RTC_BKP_DR3: "CLK", then the clock's state
#define CLOCK_UTC 1                     // the clock holds UTC (see above)
#define CLOCK_MIN 946684800LL           // 1 January 2000 and 31 December 2099 23:59:59: what the RTC and the DS3231 hold
#define CLOCK_MAX 4102444799LL

// a daylight saving rule's two halves (Option.DST): the month (1 to 12), the week of it (1 to 4, 5 the last), the day
// of the week (0 Sunday) and the hour (0 to 31), as POSIX's Mm.w.d/h; DST_UTC if the hour is UTC's (the EU's rule), else it is
// the local time in force until then (standard time at the start, daylight time at the end)
#define DSTR(m, w, d, h) ((m) | (w) << 4 | (d) << 7 | (h) << 10)
#define DST_UTC 0x8000
#define DstStart() ((unsigned)(Option.DST[0] | Option.DST[1] << 8))
#define DstEnd()   ((unsigned)(Option.DST[2] | Option.DST[3] << 8))
static const struct { const char *name; uint16_t start, end; } ZoneRules[] = {
    {"EU", DSTR(3, 5, 0, 1) | DST_UTC, DSTR(10, 5, 0, 1) | DST_UTC},    // last Sunday of March to last Sunday of October, 01:00 UTC
    {"US", DSTR(3, 2, 0, 2), DSTR(11, 1, 0, 2)},                        // second Sunday of March to first Sunday of November
    {"AU", DSTR(10, 1, 0, 2), DSTR(4, 1, 0, 3)},                        // first Sunday of October to first Sunday of April
    {"NZ", DSTR(9, 5, 0, 2), DSTR(4, 1, 0, 3)},                         // last Sunday of September to first Sunday of April
};
#define NRULES ((int)(sizeof(ZoneRules) / sizeof(ZoneRules[0])))

int ZoneSession = ZONE_NONE;            // WEB NTP offset: its seconds from UTC, in OPTION TIMEZONE's place until a restart

#define RTC_TICKS 4096                  // the RTC's fraction of a second (MX_RTC_Init's SynchPrediv is 4095): RtcSubTicks
extern int RtcSubTicks;                 // how far into its second RtcRead found the RTC (I2C.c)
long long ClockLastMove;                // how far the clock was last moved when it was set, in microseconds (for a test
                                        // to read: the second of two WEB NTPs moves it by the network's error alone)
static uint64_t NtpAt;                  // MicrosNow() when NTP last set the clock (0: it has not)
static int DsWriteDue;                  // the DS3231 is to be written again as the H743's next second starts
static int DsHunt;                      // the DS3231's second is being watched for its change: 1 started, 2 a read made
static uint64_t HuntLast, HuntEnd;      // when it was last read, and when the watch gives up
static uint8_t HuntSec;                 // its seconds register at that read

/* ---- the zone ---- */
// a rule's moment in the year y, in UTC. std: the zone's standard time, seconds from UTC
static long long RuleUTC(unsigned r, int y, int std, int end) {
    static const uint8_t len[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int mo = r & 15, wk = (r >> 4) & 7, dw = (r >> 7) & 7, hr = (r >> 10) & 31, days, wd, d;
    struct tm t;
    long long first, at;
    memset(&t, 0, sizeof(t));
    t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = 1;
    first = (long long)timegm(&t);                                  // the 1st of the month
    wd = (int)((first / 86400 + 4) % 7);                            // its day of the week (1 January 1970 was a Thursday)
    days = len[mo - 1] + (mo == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
    d = 1 + (dw - wd + 7) % 7 + (wk - 1) * 7;                       // the wk'th such day of the month,
    if(d > days) d -= 7;                                            // or its last
    at = first + (long long)(d - 1) * 86400 + hr * 3600;
    if(r & DST_UTC) return at;
    return at - std - (end ? 3600 : 0);
}

// 1 if OPTION TIMEZONE's rule has daylight saving in force at utc
static int ZoneDaylight(long long utc, int std) {
    struct tm t;
    time_t s = (time_t)(utc + std);
    long long a, b;
    gmtime_r(&s, &t);                                               // (the year, in the zone's standard time)
    a = RuleUTC(DstStart(), t.tm_year + 1900, std, 0);
    b = RuleUTC(DstEnd(), t.tm_year + 1900, std, 1);
    return a < b ? (utc >= a && utc < b) : (utc >= a || utc < b);  // (the southern hemisphere's runs over the new year)
}

// the seconds to add to UTC for the local time at utc: WEB NTP offset's, else OPTION TIMEZONE's with its rule
int ZoneOffset(long long utc) {
    int std;
    if(ZoneSession != ZONE_NONE) return ZoneSession;
    if(Option.TimeZone == TIMEZONE_OFF) return 0;
    std = Option.TimeZone * 900;
    if(DstStart() && DstEnd() && ZoneDaylight(utc, std)) std += 3600;
    return std;
}

// a local time (in seconds, as if it were UTC) as UTC. The hour that daylight saving skips is taken as standard time,
// and the hour that comes twice as its first time round
long long ZoneToUTC(long long local) {
    int std;
    if(ZoneSession != ZONE_NONE) return local - ZoneSession;
    if(Option.TimeZone == TIMEZONE_OFF) return local;
    std = Option.TimeZone * 900;
    if(DstStart() && DstEnd() && ZoneDaylight(local - std - 3600, std)) return local - std - 3600;
    return local - std;
}

// t, a UTC date and time, as the local one (RtcGetTime's, when a zone is in use)
void ZoneLocal(struct tm *t) {
    time_t s = timegm(t);
    s += ZoneOffset((long long)s);
    gmtime_r(&s, t);
}

// MM.INFO(TIMEZONE): the hours from UTC in force now, daylight saving included
MMFLOAT ZoneHours(void) {
    return (MMFLOAT)ZoneOffset(ClockUTC()) / 3600.0;
}

/* ---- the two clocks ---- */
static int ClockIsUTC(void) {
    uint32_t v = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR3);
    return (v & 0xFFFFFF00u) == CLOCKTAG && (v & CLOCK_UTC);
}
static void ClockMark(int utc) {
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR3, CLOCKTAG | (utc ? CLOCK_UTC : 0));
}

// the H743's RTC set to t (tm_wday 0 or 7 is Sunday)
static void RtcWrite(const struct tm *t) {
    RTC_TimeTypeDef sTime;
    RTC_DateTypeDef sDate;
    memset(&sTime, 0, sizeof(sTime));
    sTime.Hours = t->tm_hour;
    sTime.Minutes = t->tm_min;
    sTime.Seconds = t->tm_sec;
    sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    sTime.StoreOperation = RTC_STOREOPERATION_RESET;
    if(HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK) error("RTC hardware error");
    sDate.WeekDay = t->tm_wday ? t->tm_wday : 7;
    sDate.Month = t->tm_mon + 1;
    sDate.Date = t->tm_mday;
    sDate.Year = t->tm_year - 100;
    if(HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK) error("RTC hardware error");
}

static uint8_t Bcd(int d) { return (uint8_t)(((d / 10) << 4) | (d % 10)); }

// and the DS3231 (OPTION DS3231 ON), its registers 0 to 6
static void DS3231Write(const struct tm *t) {
    uint8_t c[7];
    if(Option.RTCinstalled == 0) return;
    c[0] = Bcd(t->tm_sec);
    c[1] = Bcd(t->tm_min);
    c[2] = Bcd(t->tm_hour);
    c[3] = t->tm_wday ? t->tm_wday : 7;
    c[4] = Bcd(t->tm_mday);
    c[5] = Bcd(t->tm_mon + 1);
    c[6] = Bcd(t->tm_year - 100);
    DS3231_WR_Reg(0, c, 7);
}

// the DS3231's time and date (BCD, its registers 0 to 6) sensible: 24-hour, every field in range and a year from 2018,
// as MX_RTC_Init's test of the H743's RTC (main.c). A DS3231 that lost power starts again at 00:00:00 on 01/01/00,
// which fails, as do the 0xFF bytes of one that did not answer
static int ClockSensible(uint8_t *c) {
    int s = ((c[0] & 0x70) >> 4) * 10 + (c[0] & 0x0f), m = ((c[1] & 0x70) >> 4) * 10 + (c[1] & 0x0f);
    int h = ((c[2] & 0x30) >> 4) * 10 + (c[2] & 0x0f), d = ((c[4] & 0x30) >> 4) * 10 + (c[4] & 0x0f);
    int mo = ((c[5] & 0x10) >> 4) * 10 + (c[5] & 0x0f), y = ((c[6] & 0xf0) >> 4) * 10 + (c[6] & 0x0f);
    return !(c[2] & 0x40) && s < 60 && m < 60 && h < 24 && c[3] >= 1 && c[3] <= 7 &&
           d >= 1 && d <= 31 && mo >= 1 && mo <= 12 && y >= 18 && y <= 99;
}

// the DS3231's time and date into t: 1, or 0 if it did not answer (-1 in *r) or has no sensible time
static int DS3231Read(struct tm *t, int *r) {
    uint8_t c[7];
    if(r) *r = 0;
    if(DS3231_RD_Reg(0, c, 7)) { if(r) *r = -1; return 0; }
    if(!ClockSensible(c)) return 0;
    memset(t, 0, sizeof(*t));
    t->tm_sec = ((c[0] & 0x70) >> 4) * 10 + (c[0] & 0x0f);
    t->tm_min = ((c[1] & 0x70) >> 4) * 10 + (c[1] & 0x0f);
    t->tm_hour = ((c[2] & 0x30) >> 4) * 10 + (c[2] & 0x0f);
    t->tm_wday = c[3];
    t->tm_mday = ((c[4] & 0x30) >> 4) * 10 + (c[4] & 0x0f);
    t->tm_mon = ((c[5] & 0x10) >> 4) * 10 + (c[5] & 0x0f) - 1;
    t->tm_year = ((c[6] & 0xf0) >> 4) * 10 + (c[6] & 0x0f) + 100;
    return 1;
}

// the clock, UTC, in seconds since 1 January 1970
long long ClockUTC(void) {
    struct tm t;
    RtcRead(&t);
    return (long long)timegm(&t);
}

// and in microseconds (to the RTC's 4096th of a second, 244 of them)
long long ClockMicros(void) {
    struct tm t;
    RtcRead(&t);
    return (long long)timegm(&t) * 1000000 + (long long)RtcSubTicks * 1000000 / RTC_TICKS;
}

// the H743's RTC set to us, microseconds of UTC since 1970, which was the time when MicrosNow() gave at. Writing the
// calendar starts the RTC's second afresh, so the whole second goes in and then the rest is put on with the RTC's
// shift (SHIFTR: a second added, less so many 4096ths): the fraction, and the time the writing took. RtcRead (I2C.c)
// knows the state that leaves the RTC in for the rest of that second. In the last 30 ms of a second the writing might
// not be over before the next one, so that second is waited for
static void RtcSet(long long us, uint64_t at) {
    struct tm t;
    time_t s;
    long long now = us + (long long)(MicrosNow() - at), f;
    int sub;
    if(now % 1000000 > 970000) {
        now += 1000000 - now % 1000000;
        while(us + (long long)(MicrosNow() - at) < now) {}
    }
    s = (time_t)(now / 1000000);
    gmtime_r(&s, &t);
    RtcWrite(&t);
    f = us + (long long)(MicrosNow() - at) - (long long)s * 1000000;    // how far into that second it is by now
    sub = RTC_TICKS - (int)(f * RTC_TICKS / 1000000);
    if(sub < 1) sub = 1;
    if(sub < RTC_TICKS) HAL_RTCEx_SetSynchroShift(&hrtc, RTC_SHIFTADD1S_SET, sub);
}

// the clock set to us, microseconds of UTC since 1970, which was the time when MicrosNow() gave at: the H743's RTC,
// the DS3231 with OPTION DS3231 ON, and TLS's time. state: 1 the clock now holds UTC, 0 it holds a local time of no
// known zone, -1 as it was. The DS3231's second starts when it is written, so it is now behind by however far into
// its second the H743 is: it is written again as the H743's next second starts (ClockService), and until then the
// H743's RTC is not checked against it
static void ClockSetAt(long long us, uint64_t at, int state) {
    const long long was = ClockMicros() - (long long)(MicrosNow() - at);
    if(us < CLOCK_MIN * 1000000) us = CLOCK_MIN * 1000000;
    if(us > CLOCK_MAX * 1000000) us = CLOCK_MAX * 1000000;
    RtcSet(us, at);
    ClockLastMove = us - was;
    DsHunt = 0;
    if(Option.RTCinstalled) {
        struct tm t;
        RtcRead(&t);
        DS3231Write(&t);
        DsWriteDue = RtcSubTicks > 4;                               // (a millisecond: near enough)
    }
    if(state >= 0) ClockMark(state);
    NetClockSet(us / 1000000);
}
void ClockSetMicros(long long us, int state) { ClockSetAt(us, MicrosNow(), state); }

// the clock set to utc, seconds since 1970, which starts now
void ClockSetUTC(long long utc, int state) { ClockSetAt(utc * 1000000, MicrosNow(), state); }

// WEB NTP's time (set_time_epoch_us, Src/net/WebMite_cmm2.c). A GPS then leaves the clock alone for a day unless it is
// a second out (ClockGPS)
void ClockNTP(long long us) {
    const uint64_t at = MicrosNow();
    NtpAt = at ? at : 1;
    ClockSetAt(us, at, 1);
}

// the clock set to a local date and time: TIME$ =, DATE$ = and the start-up's question. With a zone set it is that
// zone's, and the clock holds UTC; with OPTION TIMEZONE OFF it goes in as it is. us: how far into the second s it is,
// in microseconds (DATE$ =, which keeps the time of day)
void ClockSetLocal(int y, int mo, int d, int h, int mi, int s, int us) {
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d;
    t.tm_hour = h; t.tm_min = mi; t.tm_sec = s;
    ClockSetMicros(ZoneToUTC((long long)timegm(&t)) * 1000000 + us, ZoneSession != ZONE_NONE || Option.TimeZone != TIMEZONE_OFF);
}

// the clock moved by secs seconds, the fraction of the second kept: the moves to UTC of a clock that held a local time
// (ClockOption, ClockStart). Not TIME$ = n, which starts the second afresh as TIME$ = "hh:mm:ss" does (cmd_time)
void ClockMove(long long secs, int state) {
    const uint64_t at = MicrosNow();
    if(secs) ClockSetAt(ClockMicros() + secs * 1000000, at, state);
    else if(state >= 0) ClockMark(state);
}

// TIME$ and DATE$ with OPTION DS3231 ON: the date and time counters from the DS3231 itself, as local time (from the
// H743's RTC, which is set from it, if it does not answer or has lost its time)
void DS3231GetTime(void) {
    struct tm t;
    if(!DS3231Read(&t, NULL)) { RtcGetTime(); return; }
    if(ZoneInUse()) ZoneLocal(&t);
    second = t.tm_sec; minute = t.tm_min; hour = t.tm_hour;
    day = t.tm_mday; month = t.tm_mon + 1; year = t.tm_year + 1900;
    day_of_week = t.tm_wday ? t.tm_wday : 7;
}

// the watch for the DS3231's second to change is started (ClockService does the watching), unless the DS3231 is itself
// waiting to be written. It gives up after 10 seconds: a program whose statements each take over 6 ms never shows it
// two reads close enough together
static void HuntStart(void) {
    if(Option.RTCinstalled == 0 || DsWriteDue) return;
    DsHunt = 1;
    HuntEnd = MicrosNow() + 10000000;
}

// the DS3231's time into the H743's RTC as whole seconds, at the start-up (ClockStart) and when the two are found
// apart (ClockCheck): the H743 is then up to a second behind, as the DS3231 was read at some point within its second,
// and the watch for its second's change, which puts that right, is started. 1 if it was copied; 0 if not: OPTION
// DS3231 OFF, or no sensible time in the DS3231 (ClockSensible), which is kept out of the H743's RTC; -1 if the DS3231
// did not answer. Both hold UTC
int copy_clock(void) {
    struct tm t;
    int r;
    if(Option.RTCinstalled == 0) return 0;
    if(!DS3231Read(&t, &r)) return r;
    RtcWrite(&t);
    NetClockSet((long long)timegm(&t));
    HuntStart();
    return 1;
}

// at every RUN and line typed at the prompt (PrepareProgram), with OPTION DS3231 ON: the H743's RTC against the
// DS3231. The DS3231 gives whole seconds, so the two agree when the H743 is anywhere within the DS3231's second (a
// quarter of a second more is allowed each side: the H743's crystal drifts by up to 0.2 s in the hour between the
// watches for the second's change). Then the H743 is left alone, with its fraction of the second. (The DS3231 was
// copied in here every time, which set the H743's second to start wherever in the DS3231's the read fell.) If they
// are apart the DS3231's time goes in
void ClockCheck(void) {
    struct tm t;
    long long d;
    if(Option.RTCinstalled == 0 || DsWriteDue) return;
    if(!DS3231Read(&t, NULL)) return;
    d = ClockMicros() - (long long)timegm(&t) * 1000000;
    if(d < -250000 || d >= 1250000) copy_clock();
}

/* The DS3231's part of the routine checks between statements (routinechecks, main.c: every 2 ms at OPTION USB POLLING's
   default, while statements are short). Nothing unless OPTION DS3231 ON, and then nothing but a flag or two looked at
   unless one of these is under way:

   The DS3231 written as the H743's second starts, after the clock was set (ClockSetAt): done on the first check
   within 3 ms after a second's start, or one within 10 ms before it, which waits for it.

   The DS3231's time into the H743's RTC to the millisecond: at the start-up, hourly (Timers.c's CopyClockDue) and
   after ClockCheck found them apart. The DS3231's seconds register is read, once a millisecond at most (the read
   takes about 0.2 ms), until it differs from the read before. If those two reads were within 6 ms of each other the
   second changed midway between them, give or take 3 ms, and the H743's RTC is set from that if it is more than 8 ms
   out; if they were further apart (a slow statement came between) the watch goes on to the next second. */
void ClockService(void) {
    extern volatile int CopyClockDue;
    struct tm t;
    if(CopyClockDue) { CopyClockDue = 0; HuntStart(); }
    if(!DsWriteDue && !DsHunt) return;
    if(Option.RTCinstalled == 0) { DsWriteDue = DsHunt = 0; return; }
    if(DsWriteDue) {
        RtcRead(&t);
        if(RtcSubTicks > 12) {
            const int sec = t.tm_sec;
            if(RtcSubTicks < RTC_TICKS - 41) return;
            do RtcRead(&t); while(t.tm_sec == sec);
        }
        DS3231Write(&t);
        DsWriteDue = 0;
        return;
    }
    {
        const uint64_t now = MicrosNow();
        uint8_t c;
        if(DsHunt == 2 && now - HuntLast < 1000) return;
        if(now > HuntEnd || DS3231_RD_Reg(0, &c, 1)) { DsHunt = 0; return; }
        if(DsHunt == 2 && c != HuntSec && now - HuntLast <= 6000) {
            const uint64_t mid = HuntLast + (now - HuntLast) / 2;
            long long d;
            DsHunt = 0;
            if(!DS3231Read(&t, NULL)) return;
            d = (long long)timegm(&t) * 1000000 + (long long)(MicrosNow() - mid) - ClockMicros();
            if(d > 8000 || d < -8000) {
                RtcSet((long long)timegm(&t) * 1000000, mid);
                ClockLastMove = d;
                NetClockSet(ClockUTC());
            }
            return;
        }
        HuntSec = c;
        HuntLast = now;
        DsHunt = 2;
    }
}

// the start-up's check of the clocks (main.c, before MM.STARTUP and AUTORUN). lost: the H743's RTC had no sensible
// time (MX_RTC_Init set it to 2000). With OPTION DS3231 ON a sensible time in either clock goes into the other, the
// DS3231's first. 1 if there is no time: it is then asked for (firstinit).
// Then, with a zone set and a clock not marked as UTC: the time is from a firmware before the clock was UTC (8 December
// 2026's OPTION TIMEZONE, where WEB NTP set the zone's time), so it is that zone's local time and is moved to UTC
int ClockStart(int lost) {
    if(Option.RTCinstalled) {
        struct tm t;
        int r = copy_clock();
        if(r > 0) lost = 0;                                         // the DS3231's time: the H743's RTC set from it
        else if(r == 0 && !lost) {                                  // the H743's RTC kept its time and the DS3231 lost
            RtcRead(&t);                                            // its: the DS3231 set from it (r < 0: no DS3231
            DS3231Write(&t);                                        // answered, the H743's RTC alone), and again as
            DsWriteDue = 1;                                         // the H743's next second starts (ClockService)
        }
    }
    if(!lost && Option.TimeZone != TIMEZONE_OFF && !ClockIsUTC()) {
        const long long utc = ClockUTC();
        ClockMove(ZoneToUTC(utc) - utc, 1);
    }
    return lost;
}

// a GPS's time (UTC, from a valid RMC sentence: GPS.c) into the clock, with a zone set (with OPTION TIMEZONE OFF the
// firmware never sets the clock itself): at the first fix and then hourly. utc and ms: the sentence's time. age: the
// microseconds since the sentence began to arrive (processgps), so the time now is the sentence's and that. The clock
// is then late by what the receiver took to work out the fix and start sending it, which only its 1PPS pin would
// tell: 0.1 to 0.4 s as a rule, and much the same each time. So NTP's time is the better one, and for a day after
// NTP has set the clock a GPS sets it only if it is a second or more out; otherwise if it is 0.1 s or more out.
// (It was 2 seconds, and the clock was set to the whole second when the sentence was parsed.) A sentence that waited
// over 0.8 s to be parsed is passed over for the next: its age is known only to the millisecond tick, but a program
// that held it that long may have held the USB up too.
// Not a date before 2026: a receiver whose week number has rolled over.
// Only from sentences that are arriving as they are made: one whose time is as far on from the last one's as the
// time between their arrivals, within a second (half a second to ten seconds apart). What a USB serial device held
// while its port was closed comes in at OPEN all at once, old sentences marked valid among them, and would have set
// the clock back by however long the port had been closed
void ClockGPS(long long utc, int ms, unsigned int age) {
    static uint64_t next, lastus;
    static long long lastutc;
    const uint64_t now = MicrosNow(), came = now - age;
    const long long gap = (long long)(came - lastus), step = utc - lastutc;
    const int live = lastus != 0 && gap >= 500000 && gap <= 10000000 && step * 1000000 - gap <= 1000000 && gap - step * 1000000 <= 1000000;
    long long us, d, limit;
    lastus = came;
    lastutc = utc;
    if(!live || age > 800000) return;
    if(Option.TimeZone == TIMEZONE_OFF || utc < 1767225600LL || utc > CLOCK_MAX) return;
    if(next && now < next) return;
    next = now + 3600000000ull;
    us = utc * 1000000 + ms * 1000 + age;                           // the time at now
    d = us - ClockMicros() + (long long)(MicrosNow() - now);
    limit = NtpAt && now - NtpAt < 86400000000ull ? 1000000 : 100000;
    if(d >= limit || d <= -limit) ClockSetAt(us, now, 1);
    else if(!ClockIsUTC()) ClockMark(1);
}

// NTP at the start-up, once the WiFi has joined, with a zone set (OPTION TIMEZONE OFF, the default: the firmware never
// sets the clock itself). As the PicoMite's BootNTP: its status lines are not printed; a failure is, in one line, and
// the start-up goes on (error() is trapped as the loader's ld_try traps it)
void ClockBootNTP(void) {
    extern volatile int WIFIconnected;
    extern void NtpSetClock(int timeout);
    extern bool optionsuppressstatus;
    extern uint32_t DefinedSubFunMem;
    jmp_buf save;
    int skip = OptionErrorSkip, en = MMerrno;
    bool quiet = optionsuppressstatus;
    uint32_t sub = DefinedSubFunMem;
    char *msg = MMErrMsg;
    volatile int failed = 0;
    if(!WIFIconnected || Option.TimeZone == TIMEZONE_OFF) return;
    memcpy(save, ErrNext, sizeof(jmp_buf));
    OptionErrorSkip = 1;
    DefinedSubFunMem = 0;
    optionsuppressstatus = 1;
    if(setjmp(ErrNext) == 0) NtpSetClock(5000);
    else failed = 1;
    memcpy(ErrNext, save, sizeof(jmp_buf));
    optionsuppressstatus = quiet;
    if(failed) {
        MMPrintString("NTP at start-up: ");
        MMPrintString(MMErrMsg ? MMErrMsg : "failed");
        MMPrintString("\r\n");
    }
    OptionErrorSkip = skip;
    MMerrno = en;
    DefinedSubFunMem = sub;
    MMErrMsg = msg;
}

/* ---- OPTION TIMEZONE ---- */
// one half of a rule written out, Mm.w.d[/h] (h 2 if it is not given, as POSIX; up to 31, as Egypt's /24 and Israel's
// /26 run into the next day)
static unsigned RulePart(char **pp) {
    char *p = *pp;
    int m, w, d, h = 2;
    while(*p == ' ') p++;
    if(toupper((unsigned char)*p) != 'M') error("Invalid daylight saving rule");
    m = (int)strtol(p + 1, &p, 10);
    if(*p != '.') error("Invalid daylight saving rule");
    w = (int)strtol(p + 1, &p, 10);
    if(*p != '.') error("Invalid daylight saving rule");
    d = (int)strtol(p + 1, &p, 10);
    if(*p == '/') h = (int)strtol(p + 1, &p, 10);
    while(*p == ' ') p++;
    if(m < 1 || m > 12 || w < 1 || w > 5 || d < 0 || d > 6 || h < 0 || h > 31) error("Invalid daylight saving rule");
    *pp = p;
    return (unsigned)DSTR(m, w, d, h);
}

/* OPTION TIMEZONE hours [, rule] | OFF: the standard (winter) time's offset from UTC, -12 to 14 hours in whole quarters
   (Nepal's 5.75), and the daylight saving rule, which adds an hour between its two dates: EU, US, AU or NZ, or written
   out as Linux's TZ has it, "M3.5.0,M10.5.0" (month.week.day, with /hour if it is not 2). Saved, with no restart. With
   OFF the firmware never sets the clock itself (no NTP at the start-up, none from a GPS or radio.app). 1 if the
   command was this one.
   In a program too (a forum reader, 9 Dec 2026: a clock in a vehicle that crosses Australia's zones, set by two
   buttons): it is saved like any option, and SaveOptions writes the flash only when the setting has changed, so a
   program that gives the same zone at every start costs nothing.
   A clock that does not hold UTC (see the top) is moved so that the time shown stays as it was; one that does is left,
   and the time shown moves to the new zone. A WEB NTP offset's zone ends here. */
int ClockOption(char *cmdline) {
    char *tp = checkstring(cmdline, "TIMEZONE");
    int zone = TIMEZONE_OFF, i;
    unsigned a = 0, b = 0;
    long long utc, shown;
    if(!tp) return 0;
    if(!checkstring(tp, "OFF")) {
        getargs(&tp, 3, ",");
        MMFLOAT h;
        if(argc != 1 && argc != 3) error("Syntax");
        h = getnumber(argv[0]);
        if(h < -12.0 || h > 14.0) error("Invalid Time Offset");
        if(h * 4 != floor(h * 4)) error("Time offset must be in quarter hours");
        zone = (int)(h * 4);
        if(argc == 3) {
            for(i = 0; i < NRULES; i++) {
                char *e = checkstring(argv[2], (char *)ZoneRules[i].name);
                if(e && !*e) break;
            }
            if(i < NRULES) { a = ZoneRules[i].start; b = ZoneRules[i].end; }
            else {
                char *p = getCstring(argv[2]);
                a = RulePart(&p);
                if(*p++ != ',') error("Invalid daylight saving rule");
                b = RulePart(&p);
                if(*p) error("Invalid daylight saving rule");
            }
        }
    }
    utc = ClockUTC();
    shown = utc + ZoneOffset(utc);
    Option.TimeZone = (int8_t)zone;
    Option.DST[0] = a & 0xFF; Option.DST[1] = a >> 8;
    Option.DST[2] = b & 0xFF; Option.DST[3] = b >> 8;
    ZoneSession = ZONE_NONE;
    if(!ClockIsUTC()) ClockMove(ZoneToUTC(shown) - utc, zone != TIMEZONE_OFF);  // (the fraction of the second kept)
    SaveOptions(1);
    return 1;
}

// a rule's half written out, as RulePart reads it
static char *RuleText(char *s, unsigned r) {
    s += sprintf(s, "M%d.%d.%d", (int)(r & 15), (int)((r >> 4) & 7), (int)((r >> 7) & 7));
    if(((r >> 10) & 31) != 2) s += sprintf(s, "/%d", (int)((r >> 10) & 31));
    return s;
}

// the option as it is typed, for OPTION LIST and MM.INFO(OPTION TIMEZONE): "1, EU", "9.5", "2, \"M3.5.0/0,M10.5.0/0\"",
// or "OFF". tz holds 48 characters
void ClockOptionText(char *tz) {
    static const char *const quarter[4] = {"", ".25", ".5", ".75"};
    char *s = tz;
    int q = Option.TimeZone < 0 ? -Option.TimeZone : Option.TimeZone, i;
    unsigned a = DstStart(), b = DstEnd();
    if(Option.TimeZone == TIMEZONE_OFF) { strcpy(tz, "OFF"); return; }
    s += sprintf(s, "%s%d%s", Option.TimeZone < 0 ? "-" : "", q / 4, quarter[q % 4]);
    if(a && b) {
        for(i = 0; i < NRULES && !(ZoneRules[i].start == a && ZoneRules[i].end == b); i++);
        if(i < NRULES) sprintf(s, ", %s", ZoneRules[i].name);
        else {
            s += sprintf(s, ", \"");
            s = RuleText(s, a);
            *s++ = ',';
            s = RuleText(s, b);
            strcpy(s, "\"");
        }
    }
}

// OPTION LIST's line (OFF is the default and is not listed; 0 is UTC)
void ClockOptionList(void) {
    char tz[48];
    if(Option.TimeZone == TIMEZONE_OFF) return;
    ClockOptionText(tz);
    PO2Str("TIMEZONE", tz, 1);
}

/* ---- for the loadable programs (Loader.c's clock_zone, services 26) ---- */
// h:mm:ss as POSIX's TZ takes an offset or a time, without what is zero at its end
static char *TzTime(char *s, int secs) {
    if(secs < 0) { *s++ = '-'; secs = -secs; }
    s += sprintf(s, "%d", secs / 3600);
    if(secs % 3600) s += sprintf(s, ":%02d", secs % 3600 / 60);
    if(secs % 60) s += sprintf(s, ":%02d", secs % 60);
    return s;
}

// a rule's half for TZ: ,Mm.w.d/time, the time being the local time in force until then. A rule in UTC (the EU's) is
// put into the zone's. A time before midnight is given as midnight, as not every C library reads a negative one:
// Greenland's (-2, EU: 23:00 on the Saturday), where a loadable program's local time is an hour out for that hour.
// TIME$ and DATE$ are right there (ZoneOffset)
static char *TzRule(char *s, unsigned r, int std, int end) {
    int at = (int)((r >> 10) & 31) * 3600;
    if(r & DST_UTC) at += std + (end ? 3600 : 0);
    if(at < 0) at = 0;
    s += sprintf(s, ",M%d.%d.%d/", (int)(r & 15), (int)((r >> 4) & 7), (int)((r >> 7) & 7));
    return TzTime(s, at);
}

// the seconds to add to UTC for the local time now; and in tz, if it is not NULL, the zone as a POSIX TZ string for the
// C library's tzset(): "LCL-1LDT,M3.5.0/2,M10.5.0/3" for OPTION TIMEZONE 1, EU (TZ's offset is west of UTC), "UTC0"
// with none. size is at least 48
int ClockZone(char *tz, int size) {
    char b[64], *s = b;
    int std = ZoneSession != ZONE_NONE ? ZoneSession : Option.TimeZone == TIMEZONE_OFF ? 0 : Option.TimeZone * 900;
    if(tz && size > 0) {
        if(std == 0 && !(ZoneSession == ZONE_NONE && Option.TimeZone != TIMEZONE_OFF && DstStart() && DstEnd())) strcpy(b, "UTC0");
        else {
            strcpy(s, "LCL"); s += 3;
            s = TzTime(s, -std);
            if(ZoneSession == ZONE_NONE && DstStart() && DstEnd()) {
                strcpy(s, "LDT"); s += 3;
                s = TzRule(s, DstStart(), std, 0);
                s = TzRule(s, DstEnd(), std, 1);
            }
        }
        strncpy(tz, b, size - 1);
        tz[size - 1] = 0;
    }
    return ZoneOffset(ClockUTC());
}
