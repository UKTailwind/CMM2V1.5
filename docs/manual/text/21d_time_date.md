# Time and Date


MMBasic keeps the time and date in a clock that runs whether a program is using it or not. A program reads it with TIME$ and DATE$, and it can be set by hand, from a time server on the Internet or from a GPS receiver. Given a time zone, MMBasic also looks after daylight saving, if you ask it to.

A program that only reads TIME$ and DATE$, on a computer whose clock was set by hand, needs nothing in this chapter beyond the first two sections. Until a time zone is set with OPTION TIMEZONE the clock simply holds what was last put into it.

## Reading the Time and Date

{widths: 28,72}
| Function | Returns |
|---|---|
| TIME$ | The time as "HH:MM:SS" in 24 hour notation, for example "14:30:00". With OPTION MILLISECONDS ON it includes the milliseconds: "14:30:00.239". |
| DATE$ | The date as "DD-MM-YYYY", for example "28-07-2026". |
| DATETIME$(NOW) | Both in one string, "DD-MM-YYYY HH:MM:SS". |
| DAY$(NOW) | The day of the week, "Monday" to "Sunday". |
| EPOCH(NOW) | The date and time as a number: the seconds since midnight on 1 January 1970. |

All of these give local time: the time on the wall where you are. The date and time of a file on the SD card (shown by FILES), the names given to screen captures and the time on the status line are local time too.

EPOCH and DATETIME$ convert between the string and the number, so the difference between two times is a subtraction, and a time some seconds on is an addition:

```
start = EPOCH(NOW)
...
PRINT "That took"; EPOCH(NOW) - start; " seconds"
PRINT "One week from now is "; DATETIME$(EPOCH(NOW) + 7 * 86400)
```

For timing short intervals use TIMER, which counts milliseconds and does not depend on the clock.

## Setting the Clock by Hand

The time and date are set by assigning to TIME$ and DATE$:

```
TIME$ = "14:30:00"
DATE$ = "28-07-2026"
```

The minutes and seconds may be left out ("14:30" or "14"), and the year may be two digits. The clock holds the years 2000 to 2099.

A number rather than a string moves the clock by that many seconds, which is the easy way to correct one that is a little out. TIME$ = -3 puts it back three seconds, and the date changes with it if that crosses midnight.

Either form starts the new second as the command runs. So TIME$ = 0 changes nothing but that: it keeps the second the clock is in and starts it again, which lines the clock up with a pulse from outside, such as a GPS receiver's once-a-second output.

The time and date given are local time.

## The Clocks of the Colour Maximite 2

The clock is part of the processor and is kept running by the coin cell on the motherboard while the power is off (see Backup Battery in the chapter *Hardware Features*). If it gains or loses, OPTION RTC CALIBRATE corrects its rate.

A Generation 2 or 3 can also have a DS3231 real time clock, which is far more accurate. It is turned on with OPTION DS3231 ON (see the chapter *Colour Maximite 2 Generation 2*). MMBasic then keeps the two clocks together: TIME$ and DATE$ are read from the DS3231, and whatever sets the clock sets both. Their seconds change within a few thousandths of a second of each other, and once an hour the processor's clock is brought back to the DS3231's.

When the power is applied MMBasic checks the clock. If the battery has been out, or is flat, the clock has lost the time, and MMBasic asks for the time and date at the console before it does anything else. With a DS3231 it asks only when both clocks have lost them.

## Time Zones

Inside the computer the clock keeps UTC, the world's reference time (the time at Greenwich, without daylight saving). The time zone, set with OPTION TIMEZONE, says how far local time is from UTC, and MMBasic adds it each time the clock is read:

```
OPTION TIMEZONE hours [, rule]
OPTION TIMEZONE OFF
```

'hours' is your standard (winter) time's distance from UTC, from -12 to 14 in steps of a quarter of an hour: 0 for the United Kingdom, 1 for central Europe, -5 for New York, 5.75 for Nepal. 'rule' is the daylight saving rule, described in the next section. The option is saved, and OPTION LIST shows it.

OFF is how the option starts. With OFF, or with 0 and no rule, local time and UTC are the same thing and the clock is simply what was last put into it, as it was before this option existed. Nothing needs to be set for a program that only wants the time of day from a clock set by hand.

There are three reasons to set a time zone:

- Daylight saving can then change by itself. It does so only when the option is given a rule, as the next section describes: with none, MMBasic never changes the hour.
- The clock can be set from sources that know UTC exactly, a time server or a GPS receiver, and still show local time.
- Secure connections over the Internet (HTTPS) check a web site's certificate against the date and time in UTC, so they need the clock to know what UTC is.

With a zone set, MMBasic also keeps the clock right by itself where it can: from a time server when the WiFi connects at power up, and from a GPS receiver while one is open. With OPTION TIMEZONE OFF it never sets the clock itself.

## Daylight Saving

The daylight saving rule says when the clocks go forward an hour and when they go back. Four rules are built in:

{widths: 12,44,44}
| Rule | Daylight saving starts | And ends |
|---|---|---|
| EU | The last Sunday of March | The last Sunday of October |
| US | The second Sunday of March | The first Sunday of November |
| AU | The first Sunday of October | The first Sunday of April |
| NZ | The last Sunday of September | The first Sunday of April |

EU is the rule of the United Kingdom and Ireland as well as the rest of Europe, and US is also Canada's. For example:

```
OPTION TIMEZONE 0, EU      ' the United Kingdom, Ireland, Portugal
OPTION TIMEZONE 1, EU      ' most of western Europe
OPTION TIMEZONE -5, US     ' New York, Toronto
OPTION TIMEZONE -8, US     ' Los Angeles, Vancouver
OPTION TIMEZONE 9.5, AU    ' Adelaide
OPTION TIMEZONE 10, AU     ' Sydney, Melbourne, Hobart
OPTION TIMEZONE 12, NZ     ' New Zealand
```

A place with no daylight saving has no rule:

```
OPTION TIMEZONE 8          ' Perth, and China
OPTION TIMEZONE 9.5        ' Darwin
OPTION TIMEZONE 10         ' Brisbane
OPTION TIMEZONE -7         ' Arizona
```

Anywhere else can write its rule out, in the form that Linux uses. It is a string of two parts, when daylight saving starts and when it ends, each "Mm.w.d": the month, the week of the month (5 means the last) and the day of the week (0 is Sunday). The change is taken to be at 2 o'clock unless "/hour" follows. So the EU's rule for central Europe, written out, is "M3.5.0,M10.5.0/3", and Lebanon's, the last Sundays of March and October at midnight, is:

```
OPTION TIMEZONE 2, "M3.5.0/0,M10.5.0/0"
```

On the day of the change nothing is altered inside the computer. The clock goes on keeping UTC, and TIME$ reads an hour different from one second to the next.

Three things to know:

- The rule always adds one hour. A place that changes by half an hour (Lord Howe Island) cannot be described.
- A rule tied to a religious calendar, as Morocco's is, cannot be written this way.
- When a government changes its rule, or gives daylight saving up, type the option again with the new rule or with none.

When a clock goes forward an hour, an hour of local time does not exist, and when it goes back an hour comes twice. If the clock is set by hand to a time in the missing hour, MMBasic takes it as an hour later; a time in the repeated hour is taken as the first of the two.

## Daylight Saving by Hand

The rule is optional, and MMBasic changes the hour only when it has been given one. If you live where the clocks change but would rather change this one yourself, give the zone and no rule:

```
OPTION TIMEZONE 1          ' central Europe: the hour is left to you
```

TIME$ then stays on standard (winter) time until you say otherwise. When your clocks go forward, give the zone an hour further on; when they go back, give the standard one again:

```
OPTION TIMEZONE 2          ' in spring: summer time
OPTION TIMEZONE 1          ' in autumn: standard time
```

The time shown moves by the hour at once, and the clock does not need setting: inside it holds UTC, and only its distance from UTC has changed. A time server and a GPS receiver go on setting the clock as before, because they set UTC, which daylight saving does not touch. A program can make the change too, when a button is pressed for example (see Changing the Time Zone in a Program, below).

To stop the automatic change on a computer that has a rule, type the option again without it. OPTION LIST shows which it is: "OPTION TIMEZONE 1, EU" with a rule, "OPTION TIMEZONE 1" with none.

Leaving the option OFF also means that nothing changes by itself, but then MMBasic does not know how far local time is from UTC: a time server would set the clock to UTC, and secure connections would check certificates against the wrong hour. A zone with no rule is the better choice.

## Setting the Clock from the Internet

With the WiFi, the module or the USB Wi-Fi adapter (see the chapter *WiFi and Internet Functions*), the WEB NTP command sets the clock from a time server:

```
> WEB NTP
ntp address 162.159.200.123
got ntp response: 09/12/2026 12:52:28
```

The clock is set to UTC and the time printed, and returned by TIME$ from then on, is local time by OPTION TIMEZONE. With a time zone set this also happens by itself each time the WiFi connects at power up, so a computer with WiFi and a time zone never needs its clock set. Power up does not wait for the time server: the clock is corrected a moment later, when the answer arrives, and nothing is said if none does. Only when the clock has lost its time does MMBasic wait for the answer, for up to five seconds. A program started by OPTION AUTORUN is then held until the network has been joined and the clock set, or for 30 seconds if the network cannot be joined, so that it finds the date right.

WEB NTP takes no time offset: the time zone is OPTION TIMEZONE's. Programs written before that option gave one, as in WEB NTP 10, and that is now the error "Time offset not allowed: use OPTION TIMEZONE". Take the offset out and set the zone once with OPTION TIMEZONE, at the prompt or in the program. The offset's place is still there, left empty, when a time server is named:

```
WEB NTP , "pool.ntp.org"
```

## Setting the Clock from a GPS Receiver

A GPS receiver knows UTC to a fraction of a second. When one is opened with OPEN comspec$ AS GPS and a time zone is set, MMBasic sets the clock from it whenever it finds the clock a tenth of a second or more out. It looks when the receiver's fixes start to arrive, again a quarter of an hour later, and then once an hour. Nothing has to be written in the program.

The second look is there because a receiver that has just been switched on can give a time a second or two wrong for its first quarter of an hour, while reporting its fix as valid: the satellites have not yet told it how many leap seconds there have been. A clock set wrong by the first look is put right by the second.

A time server is the more exact of the two (see How Accurate the Clock Is, below). So for an hour after WEB NTP has set the clock, a GPS receiver does not set it.

The functions GPS(TIME) and GPS(DATE) return the receiver's own time and date, as local time by OPTION TIMEZONE with its daylight saving, so they agree with TIME$ and DATE$. With OPTION TIMEZONE OFF they are UTC.

OPEN ... AS GPS takes no time offset. Programs written before OPTION TIMEZONE gave one, as in OPEN "COM1:9600" AS GPS, 10, and that is now the error "Time offset not allowed: use OPTION TIMEZONE". Take the offset out and set the zone with OPTION TIMEZONE. Its place is still there, left empty, when the receiver's sentences are to be shown on the console:

```
OPEN "COM1:9600" AS GPS, , 1
```

## How Accurate the Clock Is

The clock counts fractions of a second as well as seconds, and whatever sets it sets the fraction too. OPTION MILLISECONDS ON adds the milliseconds to TIME$, which shows it.

| Set by | The clock is then right to about |
|---|---|
| WEB NTP | A few hundredths of a second. The time server's answer is corrected for the time it took to arrive. |
| A GPS receiver | A tenth of a second, and always on the slow side. |
| TIME$ = "HH:MM:SS" or TIME$ = seconds | As well as Enter was pressed: that second starts as the command runs. |

A GPS receiver sends the time as text a little after the moment it belongs to. MMBasic allows for how long the text took to arrive, but it cannot know how long the receiver spent working the fix out. That is usually about a tenth of a second and much the same every time, so a clock set by GPS runs steadily that much slow. (The receiver's own time is far better than this, but only its 1PPS output carries it, and MMBasic does not use that.)

To set the clock by hand to better than a second, type the command with a time a few seconds ahead and press Enter as that second arrives.

DATE$ = does not disturb the fraction of the second: it leaves the time of day as it was. Nor does setting or changing the time zone, which moves only the hours.

Between settings the clock drifts with its crystal, typically by a second or two a day.

## UTC in a Program

A program that logs data, or talks to other computers, often wants UTC rather than local time, because UTC never jumps and means the same everywhere.

{widths: 34,66}
| Function | Returns |
|---|---|
| EPOCH(UTC) | The seconds since midnight UTC on 1 January 1970: "Unix time", as other computers count it. |
| DATETIME$(UTC) | The date and time in UTC, as "DD-MM-YYYY HH:MM:SS". |
| MM.INFO(TIMEZONE) | How many hours local time is ahead of UTC at this moment, daylight saving included (negative when it is behind). |
| MM.INFO$(OPTION TIMEZONE) | The option as it was typed, "1, EU" for example, or "OFF". |

EPOCH(NOW) is the number for the local date and time, so that DATETIME$(EPOCH(NOW)) is the same as DATETIME$(NOW). The two numbers differ by the zone:

```
PRINT EPOCH(NOW) - EPOCH(UTC)   ' Berlin: 3600, or 7200 in summer
PRINT MM.INFO(TIMEZONE)         ' Berlin: 1, or 2 in summer
```

It is best not to name a variable NOW or UTC. Inside DATETIME$( ) the word NOW always means the clock. UTC means the clock only when the program has no numeric variable called utc: if it has one, DATETIME$(UTC) converts the number that the variable holds. A string utc$ is not in the way, so utc$ = DATETIME$(UTC) does what it says.

## Changing the Time Zone in a Program

OPTION TIMEZONE can be used in a program, for a clock that travels. This subroutine sets one of Australia's five combinations of zone and daylight saving, and could be called when a button is pressed:

```
SUB SetZone n
  SELECT CASE n
    CASE 0 : OPTION TIMEZONE 8         ' Western Australia
    CASE 1 : OPTION TIMEZONE 9.5       ' Northern Territory
    CASE 2 : OPTION TIMEZONE 9.5, AU   ' South Australia
    CASE 3 : OPTION TIMEZONE 10        ' Queensland
    CASE 4 : OPTION TIMEZONE 10, AU    ' NSW, ACT, Victoria, Tasmania
  END SELECT
END SUB
```

The time shown changes at once, and the zone is saved, so it is still set after the power has been off. The saved options are only written when the zone really changes, which takes about a second; a program that sets the same zone every time it starts loses nothing.

## When the Time Zone Is Set or Changed

The first time a zone is given, the clock holds whatever was typed into it: local time. MMBasic keeps the time shown as it is and moves the clock inside to UTC. So if the time was right before OPTION TIMEZONE it is right after it.

From then on the clock holds UTC, as it also does once a time server or a GPS receiver has set it. Giving a different zone then changes the time shown, as it does on any computer or telephone: the clock is right, and you have said that you are somewhere else.

A firmware update puts every option back to its default, OPTION TIMEZONE included, and the time shown becomes UTC. Type the option again and the right time comes back; the clock does not need setting.

## Programs That Read the Clock Chip Themselves

A program that reads the DS3231's registers directly, rather than through TIME$ and DATE$, reads UTC once a time zone is set. That includes the day of the week, which near midnight is not the local day (DAY$(NOW) gives that), and the alarm registers: an alarm set in the chip goes off at that time in UTC. With OPTION TIMEZONE OFF nothing is different.

## Summary

{widths: 36,64 keep}
| To | Use |
|---|---|
| Read the local time and date | TIME$, DATE$, DATETIME$(NOW), DAY$(NOW), EPOCH(NOW) |
| Set the clock by hand, in local time | TIME$ = and DATE$ = |
| Move the clock by a few seconds | TIME$ = seconds |
| Say where you are | OPTION TIMEZONE hours [, rule] |
| Change daylight saving by hand | OPTION TIMEZONE hours, with no rule, and an hour more in summer |
| Set the clock from the Internet | WEB NTP, or nothing: it happens at power up when a zone is set |
| Set the clock from a GPS receiver | OPEN comspec$ AS GPS, with a zone set |
| Read UTC | EPOCH(UTC), DATETIME$(UTC) |
| Find the offset in force | MM.INFO(TIMEZONE) |
| Read the option | MM.INFO$(OPTION TIMEZONE) |
| Correct the clock's rate | OPTION RTC CALIBRATE |
