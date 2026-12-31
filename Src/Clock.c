/* Clock.c: the Colour Maximite 2's clock in UTC (Peter, 9 December 2026: "Time, time zones and daylight saving on the
   PicoMite and the Colour Maximite 2: a proposal for discussion", made here first).

   One clock, in UTC: the H743's RTC, and the DS3231 with OPTION DS3231 ON, both hold UTC. OPTION TIMEZONE is the only
   offset: its hours from UTC, with an optional daylight saving rule, are added when the time is read (RtcGetTime,
   I2C.c), so TIME$, DATE$, DATETIME$(NOW), EPOCH(NOW), DAY$(NOW), the status line and the files' dates are local time.
   TIME$ =, DATE$ = and the start-up's question take local time. WEB NTP and a GPS set UTC, and take no offset of
   their own (10 December 2026, as the PicoMite: a value in the place of either's is an error that names OPTION
   TIMEZONE). TLS and the loadable programs get UTC (NetClockSet, the loader's clock_utc).

   The zone itself, its rule's dates, the option's reading and listing, and the TZ string for the loadable programs,
   is Zone.c, which is the same file in the PicoMite's repository. What is here is the CMM2's own: the two clocks.

   With OPTION TIMEZONE OFF, the default, or 0 with no rule, local time and UTC are the same thing and nothing here
   runs when the time is read: the clock is what was last put into it, as it always was.

   The clock's state is kept beside it, in the RTC's backup register 3 (the coin cell keeps it with both clocks):
   whether the clock holds UTC. It does once NTP or a GPS has set it, or the time was typed with a zone set. It does
   not when the time was typed with OPTION TIMEZONE OFF, or by a firmware before this: the clock is then the local
   time of a zone nobody has named. OPTION TIMEZONE given then keeps the time shown and moves the clock to UTC
   (ZoneApply); given when the clock holds UTC, it leaves the clock alone and the time shown moves to the new zone.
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

#define RTC_TICKS 4096                  // the RTC's fraction of a second (MX_RTC_Init's SynchPrediv is 4095): RtcSubTicks
extern int RtcSubTicks;                 // how far into its second RtcRead found the RTC (I2C.c)
long long ClockLastMove;                // how far the clock was last moved when it was set, in microseconds (for a test
                                        // to read: the second of two WEB NTPs moves it by the network's error alone)
static uint64_t NtpAt;                  // MicrosNow() when NTP last set the clock (0: it has not, or the clock has been set
                                        // by something else since: typed, a GPS, the DS3231 copied in)
static int ClockLost;                   // the start-up found no time in either clock (ClockStart): NTP is then waited for
static int DsWriteDue;                  // the DS3231 is to be written again as the H743's next second starts
static int DsHunt;                      // the DS3231's second is being watched for its change: 1 started, 2 a read made
static uint64_t HuntLast, HuntEnd;      // when it was last read, and when the watch gives up
static uint8_t HuntSec;                 // its seconds register at that read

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
    NtpAt = 0;                                                      // (the time is no longer NTP's: ClockNTP sets it after this)
}
void ClockSetMicros(long long us, int state) { ClockSetAt(us, MicrosNow(), state); }

// the clock set to utc, seconds since 1970, which starts now
void ClockSetUTC(long long utc, int state) { ClockSetAt(utc * 1000000, MicrosNow(), state); }

// WEB NTP's time (set_time_epoch_us, Src/net/WebMite_cmm2.c). A GPS then leaves the clock alone for an hour (ClockGPS)
void ClockNTP(long long us) {
    const uint64_t at = MicrosNow();
    ClockSetAt(us, at, 1);
    NtpAt = at ? at : 1;
}

// the clock set to a local date and time: TIME$ =, DATE$ = and the start-up's question. With a zone set it is that
// zone's, and the clock holds UTC; with OPTION TIMEZONE OFF it goes in as it is. us: how far into the second s it is,
// in microseconds (DATE$ =, which keeps the time of day)
void ClockSetLocal(int y, int mo, int d, int h, int mi, int s, int us) {
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d;
    t.tm_hour = h; t.tm_min = mi; t.tm_sec = s;
    ClockSetMicros(ZoneToUTC((long long)timegm(&t)) * 1000000 + us, Option.TimeZone != TIMEZONE_OFF);
}

// the clock moved by secs seconds, the fraction of the second kept: the moves to UTC of a clock that held a local time
// (ZoneApply, ClockStart). Not TIME$ = n, which starts the second afresh as TIME$ = "hh:mm:ss" does (cmd_time)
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
    NtpAt = 0;                                                      // (the DS3231's time now, not NTP's)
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
    ClockLost = lost;
    return lost;
}

/* A GPS's time (UTC, from a valid RMC sentence: GPS.c) into the clock, with a zone set (with OPTION TIMEZONE OFF the
   firmware never sets the clock itself). utc and ms: the sentence's time. age: the microseconds since the sentence
   began to arrive (processgps), so the time now is the sentence's and that. The clock is then late by what the
   receiver took to work out the fix and start sending it, which only its 1PPS pin would tell: 0.1 to 0.4 s as a
   rule, and much the same each time. So NTP's time is the better one.

   When it is looked at (10 December 2026, as the PicoMite's, where it was measured: a receiver that has just started
   gave UTC 2 seconds ahead for the first eight minutes of its fix, marked valid throughout. Until it has the leap
   second count, which the satellites send once in 12.5 minutes, it uses the one it was built with, and nothing in the
   sentence says so):
   - when the receiver's sentences start coming (the first live one, or the first after a gap: a receiver opened or
     plugged in again), again a quarter of an hour later, which puts right a clock that the first look set 2 seconds
     wrong, and then hourly;
   - never for an hour after NTP has set the clock (it was a day, and a GPS a second or more out still set it: that
     receiver put NTP's right time 2 seconds wrong). An hour is the PicoMite's figure (Peter chose the same here).
     The H743's 32 kHz crystal drifts more than the PicoMite's clock: a G3 measured against NTP gained 0.27 s an
     hour, uncalibrated (OPTION RTC CALIBRATE), so the clock can be that far out at the hour's end, where a GPS's
     own lateness is under 0.1 s. A time typed, or the DS3231's copied in, ends NTP's hour;
   - the clock is set if it is 0.1 s or more out.

   A sentence that waited over 0.8 s to be parsed is passed over for the next: its age is known only to the
   millisecond tick, but a program that held it that long may have held the USB up too.
   Not a date before 2026: a receiver whose week number has rolled over.
   Only from sentences that are arriving as they are made: one whose time is as far on from the last one's as the
   time between their arrivals, within a second (half a second to ten seconds apart). What a USB serial device held
   while its port was closed comes in at OPEN all at once, old sentences marked valid among them, and would have set
   the clock back by however long the port had been closed */
void ClockGPS(long long utc, int ms, unsigned int age) {
    static uint64_t next, lastus;
    static long long lastutc;
    static int first = 1;               // the receiver's sentences have just started: the next look is a quarter of an hour on
    const uint64_t now = MicrosNow(), came = now - age;
    const long long gap = (long long)(came - lastus), step = utc - lastutc;
    const int live = lastus != 0 && gap >= 500000 && gap <= 10000000 && step * 1000000 - gap <= 1000000 && gap - step * 1000000 <= 1000000;
    long long us, d;
    lastus = came;
    lastutc = utc;
    if(!live) { first = 1; next = 0; return; }
    if(age > 800000) return;
    if(Option.TimeZone == TIMEZONE_OFF || utc < 1767225600LL || utc > CLOCK_MAX) return;
    if(NtpAt && now - NtpAt < 3600000000ull) return;                // NTP's hour
    if(next && now < next) return;
    next = now + (first ? 900000000ull : 3600000000ull);
    first = 0;
    us = utc * 1000000 + ms * 1000 + age;                           // the time at now
    d = us - ClockMicros() + (long long)(MicrosNow() - now);
    if(d >= 100000 || d <= -100000) ClockSetAt(us, now, 1);
    else if(!ClockIsUTC()) ClockMark(1);
}

/* NTP at the start-up, once the WiFi has joined, with a zone set (OPTION TIMEZONE OFF, the default: the firmware never
   sets the clock itself).
   The start-up waits for the answer only when the clock had no time (ClockStart: the battery flat or out, and no
   DS3231 with one), whatever was then typed at the question: anything that uses TLS needs the date right. As the
   PicoMite's BootNTP: its status lines are not printed; a failure is, in one line, and the start-up goes on (error()
   is trapped as the loader's ld_try traps it).
   When the clock has a time, as it nearly always has, the request is sent and the start-up goes on (10 December 2026,
   as the PicoMite: a board on a network with no internet took 5 seconds longer to start). The clock is corrected when
   the answer comes (NtpService, from the routine checks), and nothing is said if none does */
int ClockNtpWaits(void) {
    return ClockLost;
}
void ClockBootNTP(void) {
    extern volatile int WIFIconnected;
    extern int WifiJoinNTP;
    extern void NtpSetClock(int timeout);
    extern void NtpStart(void);
    extern bool optionsuppressstatus;
    extern uint32_t DefinedSubFunMem;
    jmp_buf save;
    int skip = OptionErrorSkip, en = MMerrno, depth = ExecDepth;
    uint64_t noescape = EscapeOff, noexplicit = ExplicitOff;        // (error() takes them away)
    bool quiet = optionsuppressstatus;
    uint32_t sub = DefinedSubFunMem;
    char *msg = MMErrMsg;
    volatile int failed = 0;
    if(Option.TimeZone == TIMEZONE_OFF) return;
    if(!WIFIconnected) {                    // (the start-up does not wait for the join: from it, once it has: net/picomite/WiFi.c)
        WifiJoinNTP = 1;
        return;
    }
    if(!ClockLost) { NtpStart(); return; }
    memcpy(save, ErrNext, sizeof(jmp_buf));
    OptionErrorSkip = 1;
    DefinedSubFunMem = 0;
    optionsuppressstatus = 1;
    ExecDepth = depth + 1;                  // (deeper than the WEB command that waits for the join: a failure here does not end that)
    if(setjmp(ErrNext) == 0) NtpSetClock(5000);
    else failed = 1;
    ExecDepth = depth;
    EscapeOff = noescape;
    ExplicitOff = noexplicit;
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
/* OPTION TIMEZONE's values, read and checked by Zone.c (ZoneOption), put into the option and saved, with no restart.
   With OFF the firmware never sets the clock itself (no NTP at the start-up, none from a GPS or radio.app).
   SaveOptions writes the flash only when the setting has changed, so a program that gives the same zone at every
   start costs nothing.
   A clock that does not hold UTC (see the top) is moved so that the time shown stays as it was; one that does is left,
   and the time shown moves to the new zone */
void ZoneApply(int zone, unsigned a, unsigned b) {
    const long long utc = ClockUTC(), shown = utc + ZoneOffset(utc);
    Option.TimeZone = (int8_t)zone;
    Option.DST[0] = a & 0xFF; Option.DST[1] = a >> 8;
    Option.DST[2] = b & 0xFF; Option.DST[3] = b >> 8;
    if(!ClockIsUTC()) ClockMove(ZoneToUTC(shown) - utc, zone != TIMEZONE_OFF);  // (the fraction of the second kept)
    SaveOptions(1);
}

// OPTION LIST's line (OFF is the default and is not listed; 0 is UTC)
void ClockOptionList(void) {
    char tz[48];
    if(Option.TimeZone == TIMEZONE_OFF) return;
    ZoneOptionText(tz);
    PO2Str("TIMEZONE", tz, 1);
}
