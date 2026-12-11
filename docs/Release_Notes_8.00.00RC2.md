# Colour Maximite 2: MMBasic 8.00.00RC2 (release candidate) release notes

*11 December 2026. Compared with 8.00.00RC1, the last version released.*

This is the second release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC2 brings:

- **Time zones and daylight saving.** OPTION TIMEZONE says where you are, on every board: the hours from UTC and, if you want it, a daylight saving rule (EU, US, AU, NZ, or one written out). The clock itself now keeps UTC, and TIME$ and DATE$ show local time. With no zone set, nothing is different.
- **The clock set for you.** With a zone set, a Colour Maximite 2 with WiFi sets its clock from a time server each time it starts, and a GPS receiver sets it while one is open. Both set it to a fraction of a second.
- **UTC in a program:** EPOCH(UTC), DATETIME$(UTC), MM.INFO(TIMEZONE) and MM.INFO(OPTION TIMEZONE).
- **WEB NTP and OPEN ... AS GPS take no time offset** any more: OPTION TIMEZONE is the one place for it. A program that gives either an offset stops there with a message that says so (see What behaves differently).
- **USB serial devices that stopped sending.** A USB GPS receiver sent a few seconds of data after each OPEN and then nothing. Fixed.
- **A COM port's interrupt on a character:** OPEN "COM1: 9600, 256, MyInt, =13" calls the subroutine once for each line that arrives.
- **The WiFi network put right:** it could stop answering after a program's error, a request to the web server could throw a loadable program out, and TFTP could refuse a transfer. All three are fixed, and WEB TCP CLIENT READ no longer misses what a server sends first.
- **A crash restarts the Colour Maximite 2,** which says what crashed, where it used to freeze. It turns OPTION AUTORUN off unless NORESET was given, as on the PicoMite.
- **The internet radio worked from a touch screen,** in the programs zip.
- **A new chapter in the User Manual, Time and Date.**

## Before you update

**From 8.00.00RC1:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under 8.00.00RC1 loads into 8.00.00RC2, with no time zone set (OPTION TIMEZONE OFF). The options now keep the time zone and its daylight saving rule as well, so they are of a newer form: keep the file saved under 8.00.00RC1 for going back. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC1 load: no command or function has been added, so no token has moved. The loadable programs' services have only grown (version 26): the programs of 8.00.00RC1's zip run as they are.

**A program that gives WEB NTP or OPEN ... AS GPS a time offset** must be changed before it will run: see What behaves differently.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00RC2_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC2 too.

**Going back to 8.00.00RC1:** write it as you wrote this one, and OPTION DISK LOAD the options file saved under 8.00.00RC1. If you had set a time zone, the clock holds UTC: set it again with TIME$ = if your time is not UTC.

CMM2_Programs_8.00.00RC2.zip holds 8.00.00RC1's programs, with a new internet radio: see The programs.

## What is new

### Time zones and daylight saving

The User Manual's new chapter, Time and Date, describes all of this with examples.

```
OPTION TIMEZONE hours [, rule]
OPTION TIMEZONE OFF
```

- **'hours'** is your standard (winter) time's distance from UTC, from -12 to 14 in quarters of an hour: 0 for the United Kingdom, 1 for central Europe, -5 for New York, 9.5 for Adelaide.
- **'rule'** is the daylight saving rule, which adds an hour between two dates: EU (also the United Kingdom's), US (also Canada's), AU or NZ, or any other written out as Linux has it, for example "M3.5.0/0,M10.5.0/0" for Lebanon. A place with no daylight saving gives none.
- **The clock keeps UTC** inside, and the zone is added each time it is read. TIME$, DATE$, DATETIME$(NOW), EPOCH(NOW), DAY$(NOW), the status line, the dates of files and the names of screen captures are local time. TIME$ = and DATE$ = take local time. On the day the clocks change, TIME$ simply reads an hour different.
- **OFF is how it starts,** and with OFF nothing is different from before: the clock holds what was last put into it, and the firmware never sets it by itself.
- **The first time a zone is given** the time shown stays as it is. After that, a different zone changes the time shown, as on a telephone.
- **It can be used in a program,** for a clock that travels, and is saved. The saved options are written only when the zone really changes.
- **Daylight saving by hand.** If you would rather change the hour yourself, give the zone with no rule: nothing then changes by itself. Give the zone an hour further on for the summer (OPTION TIMEZONE 1 in winter, OPTION TIMEZONE 2 in summer); the time shown moves at once and the clock does not need setting.
- **A firmware update** puts the option back to OFF, and the time shown becomes UTC. Give the zone again and the right time is back: the clock does not need setting.

New for programs:

| | Gives |
|---|---|
| EPOCH(UTC) | The seconds since 1 January 1970 in UTC: Unix time |
| DATETIME$(UTC) | The date and time in UTC |
| MM.INFO(TIMEZONE) | The hours local time is ahead of UTC now, daylight saving included |
| MM.INFO(OPTION TIMEZONE) | The option as it was typed, "1, EU" for example, or "OFF" |

EPOCH(NOW) and DATETIME$(NOW) are local time, as before. In DATETIME$(UTC) the word gives way to a numeric variable called utc if the program has one, as DATETIME$ takes a number of seconds.

### The clock set by a time server and by a GPS receiver

- **WEB NTP** sets the clock to UTC, to within a few hundredths of a second (it was set to the whole second, up to a second slow). The time it prints, and TIME$ from then on, are local time by OPTION TIMEZONE.
- **At power up,** with a zone set and the WiFi joined, the clock is set from a time server by itself. The start does not wait for the answer: the clock is corrected a moment later, and nothing is said if no answer comes. Only when the clock had lost its time does the start wait for it, for up to five seconds.
- **A GPS receiver** (OPEN comspec$ AS GPS) sets the clock, with a zone set, when it finds it a tenth of a second or more out: when its fixes start to arrive, a quarter of an hour later, and then hourly. The second look is there because a receiver that has just started can be a second or two wrong at first. For an hour after a time server has set the clock a GPS receiver leaves it alone, as the time server is the more exact. A clock set by GPS is about a tenth of a second slow.
- **GPS(TIME) and GPS(DATE)** give local time by OPTION TIMEZONE, so they agree with TIME$ and DATE$ (UTC with the option OFF).
- **The fraction of the second is kept** by whatever sets the clock. DATE$ = and a change of zone leave it as it was; TIME$ = starts the second as the command runs.
- **OPTION DS3231 ON:** the DS3231 holds UTC too, once a zone is set. Its seconds and the processor's clock change within a few thousandths of a second of each other: it is written as a second starts, and read back by watching for its second to change, where its whole seconds were copied in at every RUN and every line typed. WEB NTP sets it. If it does not answer or has lost its time, TIME$ and DATE$ come from the processor's clock.
- **Secure connections (HTTPS)** check a certificate's dates against UTC, and follow the clock whenever it is set; they followed it only as it stood when the WiFi started.

### A COM port's interrupt on a character

OPEN's interrupt trigger can be "=n", a character's code from 1 to 255: the interrupt subroutine is called when that character arrives, and again on its return while another is still waiting to be read. So with =13 (or =10) a subroutine that reads one line with LINE INPUT is called once for each line. It works on COM1 to COM3, the USB serial ports COM4 to COM7 and the Bluetooth port COM8 (the PicoMite's, from its 8.00.00RC2). Appendix A of the User Manual has an example.

### WEB TCP CLIENT READ has what came before it

WEB TCP CLIENT READ now gives what the server has sent since the last WEB TCP CLIENT READ or REQUEST, and waits only if nothing has come. Anything that came before the READ was run used to be lost: a mail server's greeting, above all on a secure connection, or an answer that arrived while the program was doing something else. Up to about 10KB is kept, and anything more is lost, so a program that expects a long answer should read it straight away. WEB TCP CLIENT REQUEST discards what came before it, and has only its own answer.

### A crash restarts the board

When a loadable program or a CSUB goes wrong badly enough to crash the processor, or the firmware itself does, the Colour Maximite 2 now restarts and says where, for example "Restarted after a crash in name.app at &HD1801234". It used to freeze until it was reset or switched off.

- **OPTION AUTORUN is turned off** by a crash, as on the PicoMite, so that a program that crashes each time it starts does not do so for ever.
- **With NORESET** (OPTION AUTORUN ON, NORESET or OPTION AUTORUN n, NORESET) it stays on, and the program is run again. NORESET was accepted before, and did nothing.
- **An error in a BASIC program** is not a crash, nor is a restart by the WATCHDOG timer: the option stays on after both.
- **MM.INFO$(RESET)** returns "Crash" after one.
- **A crash while the board starts,** before it has run a program or shown the prompt, three times in a row, leaves it stopped until it is reset or switched off, so that it does not restart for ever.

The App User Guide now tells how to have one of its programs start by itself when the Colour Maximite 2 is switched on.

### USB serial devices

- **A device's data no longer stops** after a few seconds. A u-blox 7 USB GPS receiver sent sentences for 2 to 60 seconds after each OPEN and then nothing more until CLOSE and OPEN. Three faults in the USB host's handling of a transfer that fails were behind it; with them fixed the receiver ran for six minutes without a bad checksum.
- **OPEN of a USB serial device** failed about three times in 25 with "did not accept DTR/RTS" or "the baud rate". Its requests are now tried up to three times, and 30 OPENs in a row worked.

### For loadable programs

Three versions of the services since 8.00.00RC1 (the guide Colour Maximite 2 Loadable Programs describes them):

- **24: clock_ntp,** the clock set from a time server, as WEB NTP does.
- **25: touch,** a USB touch screen's position and whether it is touched.
- **26: clock_utc, clock_zone and clock_to_utc.** A program built with this release's tools has time() in UTC and localtime() in the zone of OPTION TIMEZONE; a program built before runs as it did.

### Fixes

- **The WiFi stopped answering after "No response to request".** With Bluetooth off, a web server program that stopped with that error left the network dead until the next restart.
- **A web request could throw out a loadable program.** When a BASIC program had run a loadable program (the internet radio, say) and a request came to its web server, the loadable program was stopped five seconds later by "No response to request". The network was then dead, and Ctrl-C did not stop a BASIC program, until a restart. Such a request is now refused, and the loadable program carries on.
- **TFTP: "Only one connection at a time is supported"** was the answer to a transfer asked for straight after another, about one time in three, with Bluetooth and the telnet console both on.
- **INPUT and LINE INPUT** left part of the Enter that ended the line behind, so that INKEY$ then gave CHR$(10), and "press any key" after an INPUT did not wait.
- **A loadable program's file that was not copied whole,** or was added to as XMODEM does, gives "The program file is damaged", where the App User Guide says to copy it again. It was "Not a program this firmware can load".
- **LIBRARY LIST ALL** can be used in a program.
- **EXECUTE "RUN ..."** of a loadable program (an .app, or a compiled .bc or .c) ended the BASIC program. It now goes on with the next statement, as RUN written as a statement does.
- **RGB(MAGENTA)** is &HFF00FF, as on the PicoMite. It was &HFF00C0.
- **A USER module that calls leave()** crashed the Colour Maximite 2. It is now an error.
- **FLASH LIST n and LIST FLASH** no longer show a first line that is not in the program.
- **Error messages after a failed TFTP transfer** came out cut short, wrong or not at all (and could after RUN, ON ERROR CLEAR, an interrupt or the mouse): code that came from the PicoMite wrote onto the message's text.
- **A flood of refused TFTP requests** each left a timer running for a second; the timer is now started only when a transfer starts.
- **TIME$'s milliseconds** (OPTION MILLISECONDS ON) ran from 1 to 1000; they run from 0 to 999.

## What behaves differently

- **WEB NTP takes no time offset.** The command is WEB NTP [, server$ [, timeout]], and a value in the offset's place is the error "Time offset not allowed: use OPTION TIMEZONE". Take the offset out of the program (WEB NTP, or WEB NTP , "pool.ntp.org" with a server) and set the zone once with OPTION TIMEZONE, at the prompt or in the program.
- **OPEN comspec$ AS GPS takes no time offset** either: the same error. Take it out (AS GPS, or AS GPS, , 1 with the monitor) and set OPTION TIMEZONE. GPS(TIME) and GPS(DATE) then give the same local time as before.
- **WEB NTP sets the clock to UTC.** With no zone set, TIME$ after WEB NTP is UTC.
- **With a zone set the firmware sets the clock by itself:** from a time server at power up, and from a GPS receiver. With OPTION TIMEZONE OFF it never does.
- **With a zone set, the clock chip's registers hold UTC.** A program that reads the DS3231's registers itself reads UTC, its day of the week and alarms included.
- **WEB TCP CLIENT READ** returns at once if the server has sent something since the last READ or REQUEST. A program that relied on it to skip what had already come should send its next command with WEB TCP CLIENT REQUEST, which still does.
- **RGB(MAGENTA)** is a slightly different colour, except in the 8-bit depth, where it is the same.
- **A web request while a loadable program runs** is refused with "404 not found", as at the command prompt. It was kept for the BASIC program that had run the loadable program.
- **A crash** restarts the Colour Maximite 2 and turns OPTION AUTORUN off, unless NORESET was given with it. A Colour Maximite 2 that runs a program unattended should have NORESET.
- **A variable called NOW or UTC:** inside DATETIME$( ) NOW always means the clock, and UTC means the clock unless the program has a numeric variable of that name.
- **The options record** has the time zone and its rule.

## Structural changes

For those who build the firmware or study its source:

- **The clock** (Src/Clock.c, in flash bank 2): one clock in UTC, the H743's RTC and, with OPTION DS3231 ON, the DS3231. Whether it holds UTC is kept in the RTC's backup register 3, beside the clock and through a firmware update. The fraction of the second goes in by the RTC's shift register (SHIFTR), to a 4096th of a second. ClockService, from the routine checks, writes the DS3231 as a second starts and watches for its second to change.
- **The zone** (Src/Zone.c and Inc/Zone.h, in bank 2): the rule's dates, the offset in force, local time to UTC, OPTION TIMEZONE's reading and text, and the zone as a POSIX TZ string for a loadable program's C library. These two files are the same in the PicoMite's repository (core/Zone.c); each platform gives them ClockUTC and ZoneApply, and CLOCK_DST, always defined here, is the PicoMite's build switch for the rule.
- **tests/host/clock_host.c** runs Zone.c and Clock.c on a PC against the Linux time zone database (each rule every half hour from 2024 to 2040) with both clocks, a time server and a GPS receiver simulated: 129 checks.
- **The options record** is layout 9: TimeZone (quarters of an hour, or off) and DST[4] (the rule). LoadOptions gives an older record OFF and no rule; OPTION DISK LOAD takes a layout 7 file.
- **WEB NTP** (Src/net/picomite/MMntp.c): NtpStart sends the start-up's query without waiting, and NtpService, called from WebPoll, sets the clock when the answer comes. mbedTLS's time follows the clock through NetClockSet.
- **The USB host** (Middlewares/Third_Party/tinyusb, listed in its README.md): hcd_dwc2.c saves the data toggle a failed IN transfer reached, keeps the data toggle error's interrupt on, and clears the error count on a NAK; cdc_host.c recovers a stalled bulk IN.
- **The serial ports** (Src/Serial.c): a count of the trigger character waiting in each port's buffer, kept in the receive interrupts; SerialIntDue (in .extra) answers IntScan.
- **The network's poll** is not entered again from one of its own callbacks: WebInCallback is set for as long as it runs (Src/net/cyw43_arch_cmm2.c) and while the radio's driver hands a packet to lwIP (the linker's --wrap of cyw43_cb_process_ethernet), and WebPoll and BtPoll return while it is set. A callback that printed polled the network in the middle of itself. error() clears the poll's flags (NetErrorRelease), which an error raised in the poll used to leave set.
- **An error inside a loadable program** (LoaderError, Src/Loader.c): error() ends the program first, with all its clean-up and the main stack taken back, and then goes on to where it was going. ProcessWeb raises none while a program runs.
- **A crash** (CrashRestart, Src/stm32h7xx_it.c): the four fault handlers note the address, the fault status and the program running in RAM that a reset keeps, and restart the board; CrashStart (Src/Loader.c) reports it as the board starts, and turns OPTION AUTORUN off there, so that nothing is written to the flash in the crash itself. Three crashes in a row in the start-up, before AUTORUN's turn, stop the board as before.
- **MMgetchar** takes the line feed with its carriage return (EnterLF, Src/main.c).
- **MMErrMsg** is a pointer here and an array on the PicoMite: ErrMsgWritable() (Src/Commands.c) moves a constant's text to a buffer before code from the PicoMite writes to it, and tools/port_net.py puts it into the ported network files.
- **findvar** has V_QUIET: with V_NOFIND_NULL, no error for a variable that exists by another type or as an array.
- **The loadable programs' services** are version 26 (Inc/cmm2img.h): clock_ntp, touch, clock_utc, clock_zone, clock_to_utc. tools/sdk's time() and gettimeofday() are UTC, TZ is put in the environment at the program's start, and stat()'s time is UTC.
- **Bank 1 has 5KB more room:** mktime and the C library's time zone code are no longer linked.
- **Unchanged:** the tokens (image format 7).

## The programs

CMM2_Programs_8.00.00RC2.zip is 8.00.00RC1's zip (as replaced on 8 December) with:

- **radio:** radio.app is worked from a USB touch screen as well as from the keys. With one plugged in it lays its screen out for a finger, with two rows of buttons for what the keys do, and brings up a keyboard on the screen for a search, an address or a time; -keys gives the keyboard's screen. Its top line has the time of day, and it says at its start when the clock has not been set. With OPTION TIMEZONE set it sets the clock from a time server as it starts. A search that fails gives the directory server's reason, an arrow key from a terminal is no longer taken as Esc, and a podcast no longer drops out while its episode downloads. The touch screen and the time server need this firmware; with 8.00.00RC1 or 8.00.00b7 it runs from the keys as before. Built from the PicoMite's repository (apps/radio at 569decc), where its source is.
- **README.txt** for this version.

Every other program is the file of 8.00.00RC1's zip: none has changed. They were built before the clock kept UTC, and read the time as they did: with a zone set, the local time. So curl and the web browser check a certificate's dates against local time, which matters only on a certificate's first or last day.

## Tested

**Two builds of 8.00.00RC2's firmware were tested.** The released file, of 11 December, was written to each of the three boards in one session (full erase, write, verify), each board's options saved first and loaded back after, and the tests run again; each board's results were compared with its run of the first build, of 10 December, which is set out further down. The sprite test's picture checks differ wherever it draws in magenta, now &HFF00FF (the rest of its output is the same), and the options test lists each board's own options, among which two boards now have OPTION RTC CALIBRATE.

On a **Generation 2** (OPTION RADIO BOTH, the console at 460800 baud, as for the first build):

- **The test suites,** in OPTION DEFAULT MODE 1,8: the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 115 of 117 the same as the first build (the sprite test and the options test, as above); the PicoMite tests the same (no wrong pixel); the crash tests all passed; the corpus 236 of 248 the same, the rest in their times, a Wi-Fi scan's list, a file now on the card and a thread's place at the moment another failed (which the second run gave as before); the test files 57 of 61 the same, the rest in their times; SP Tools 686 of 727, as before. (The test files and SP Tools were run again after the board's power was cut in the middle of the first try.)
- **The programs:** the zip fetched onto the card by its curl.app (in 234 seconds), every file the right size, and each program started once from the prompt with no error, the internet radio and the web browser among them; the Amiga asked for the Kickstart a user supplies.
- **The C compiler:** as with the first build. **curl's tests:** 41 of 41. **The network,** with Bluetooth on: nine downloads of 8MB at about 0.7MB a second, the board answering pings after each; the 1MB file sent by TFTP and read back identical.

On a **Generation 3 with the Wi-Fi module on its board:**

- **The test suites:** the thread tests match (OFF, ON and SHADOW); tests/cmm2 116 of 117 the same (the sprite test); the PicoMite tests the same; the crash tests all passed; the corpus 238 of 248 the same, the rest in their times and the scan's list; the test files 58 of 61 the same, the rest in their times; SP Tools 686 of 727, as before (the first try stopped while its files were being sent to the board by ZMODEM; the second went through).
- **The programs:** the zip fetched again (in 135 seconds), every file the right size; each program started with no error.
- **The C compiler:** as with the first build. **curl's tests:** 41 of 41. **The network:** nine downloads of 8MB at about 2.3MB a second, the board answering pings after each; the 1MB file by TFTP identical, in 4 to 5 seconds each way.

On a **Generation 1** (OPTION COMPILE ON, OPTION RADIO BOTH): the thread tests match; tests/cmm2 115 of 117 the same (the sprite test and the options test); the PicoMite tests the same; the crash tests all passed; the corpus 238 of 248 the same, the rest in their times and the scan's list; and 53 of the 61 test files, 51 the same and two in their times, before the board's power was cut. The programs, the C compiler and the network were not tested again on it with the released file.

On a **Generation 1,** with the fixes as they were made and not the released file:

- **INPUT's Enter, the damaged file's message, LIBRARY LIST ALL and WEB TCP CLIENT READ:** each tested before and after; the thread tests, the crash tests and the test files the same as the first build; and the conformance suite, written for this firmware and the PicoMite's, 1,594 passed and none failed.
- **Magenta, leave() in a USER module, EXECUTE "RUN" and FLASH LIST:** RGB(MAGENTA) gave &HFF00FF; a module's leave() gave its error, and the module carried on; EXECUTE "RUN" of a loadable program came back to the BASIC program, at the next statement, and of a .bas file ran it in place of the program; FLASH LIST n and LIST FLASH showed the program and no line before it.
- **A crash:** a loadable program's bus fault, read through a null pointer, undefined instruction, stack overflow and crash inside a firmware service, and a CSUB's crash, each restarted the board with its message and the right place, and MM.INFO$(RESET) gave "Crash". With OPTION AUTORUN ON, and with a program in a flash slot and OPTION AUTORUN 2, a program that crashes at once crashed once and OPTION AUTORUN was then OFF, and stayed off. With NORESET it was run again after each crash, seven times in 75 seconds, until Ctrl-C stopped it. A crash while the options were being saved was not repeated, and a crash at every start stopped the board after the third, where it waits to be reset.
- **Programs started at switch-on** by OPTION AUTORUN and an AUTORUN.BAS on the card: twenty of the zip's programs, each running half a minute after a reset; and one from a flash slot, with OPTION AUTORUN n. The App User Guide's steps were typed as written, and Ctrl-C on the console while the board started stopped the program.

On a **Generation 3,** with the new internet radio: podcasts during and after a download, jumps and a pause, and two stations, with no dropouts; a web request refused with "404 not found" and the sound unbroken, with the radio run from the prompt and from a BASIC program; and the radio left with Q and with Ctrl-C, and run again.

**The first build,** written to each board in one session (full erase, write, verify), its options saved first and loaded back after. Each board's results were compared with its own run of 8.00.00RC1.

On a **Generation 3 with the Wi-Fi module on its board** (480MHz, the picture through HDMI; the console at 115200 baud; its Wi-Fi turned on for the tests). Its options came back unchanged.

- **The test suites,** in OPTION DEFAULT MODE 1,8: the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 (117 programs) 115 the same as 8.00.00RC1, the other two printing the version; the PicoMite tests the same (the AFFINE and SPAN test picks its cases at random: no wrong pixel); the crash tests all passed. The corpus (248 programs): 237 the same, the rest only in their times (within 5%), a Wi-Fi scan's list and a file from the card; the test files (61): 58 the same, the rest in their times and the version. SP Tools: 686 of 727, as before (the others need the USB flash drive).
- **The programs:** the whole zip fetched onto the card by its own curl.app from a PC on the network (354 files, 119MB, in 138 seconds), every file the right size. Each program started once from the prompt with no error, the new internet radio among them; the Amiga asked for the Kickstart a user supplies.
- **The C compiler:** twelve test programs compiled; eleven gave the interpreter's output byte for byte, and the twelfth, with 1,100 names, compiled and gave the right answer. The guide's shapes.c compiled and ran.
- **curl's tests:** 41 of 41. **The network:** nine downloads of 8MB in a row at about 2.1MB a second, the board answering pings after each, and a 1MB file of random bytes sent by TFTP and read back identical (in 5 seconds each way).
- **The clock:** the tests listed under the Generation 1 below, all passed; and with OPTION DS3231 ON and OPTION TIMEZONE 1, EU, both clocks within half a second of the PC after WEB NTP and after a restart, TIME$ an hour ahead of DATETIME$(UTC).
- **A GPS receiver** on USB (COM4), its fix valid, the clock measured against a time server's time. With OPTION TIMEZONE OFF, GPS(TIME) was UTC and the clock, put 4.6 seconds fast, was left alone. With OPTION TIMEZONE 1, EU the clock was set within a second of OPEN, to 0.09 seconds behind true time, and GPS(TIME) and GPS(DATE) were TIME$ and DATE$, an hour ahead of UTC. Then, with the clock put 0.2 seconds fast and the receiver sending a fix every second, the clock was left for a quarter of an hour and corrected at the second look, to 0.08 seconds behind. Over those minutes this board's clock gained about 0.3 seconds an hour.

On a **Generation 2** (480MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH, its sound to a Bluetooth speaker; the console at 460800 baud; an SD card new to it). Its options came back unchanged.

- **The test suites,** in OPTION DEFAULT MODE 1,8: the thread tests match (OFF, ON and SHADOW); tests/cmm2 115 of 117 the same (the other two print the version); the PicoMite tests the same (no wrong pixel); the crash tests all passed; the corpus 237 of 248 the same, the rest only in their times (within 5%, one short one by more), a Wi-Fi scan's list and a file the new card does not have; the test files 58 of 61 the same, the rest in their times and the version. SP Tools: 686 of 727, as before.
- **The programs:** curl.app sent to the new card over the console, then the zip fetched by it (in 237 seconds), every file the right size. Each program started once from the prompt with no error, Quake, the web browser and the new internet radio among them; the Amiga asked for the Kickstart a user supplies.
- **The C compiler:** ten of the twelve test programs gave the interpreter's output byte for byte; the one with 1,100 names compiled and gave the right answer; the twelfth looks for a folder this card does not have, and said so both ways.
- **curl's tests:** 41 of 41. **The network,** with Bluetooth on: nine downloads of 8MB at about 0.8MB a second, the board answering pings after each; the 1MB file sent by TFTP and read back identical.
- **The clock:** the tests listed under the Generation 1 below, all passed.

On a **Generation 1** (400MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH; OPTION COMPILE ON; the console at 115200 baud). Its options came back unchanged.

- **The update from 8.00.00RC1,** as a user does it: 8.00.00RC1 as published written fresh, this board's options loaded, a library (using EOF( LOF( INPUT$( ) loaded and saved to a .lib file, OPTION DEFAULT MODE 1,16,1 set, and the options saved; then 8.00.00RC2 written without a full erase. The library was back once the options file was loaded, and worked; the .lib file loaded and worked; the options came back with the default mode as 1,16 in font 1 and no time zone.
- **The test suites,** under the board's own options: the thread tests match (OFF, ON and SHADOW); tests/cmm2 115 of 117 the same (the other two print the version); the PicoMite tests the same (no wrong pixel); the crash tests all passed; the corpus 237 of 248 the same, the rest only in their times (within 5%), a Wi-Fi scan's list and a file from the card; the test files 57 of 61 the same, the rest in their times and the version. SP Tools: 686 of 727, as before.
- **The programs:** the zip fetched onto the card by curl.app (in 363 seconds), every file the right size. Each program started once with no error, zeptoforth with its Generation 1 file and the new internet radio among them; Quake, the Amiga and the web browser refused with "Needs a G2", as they should. MicroPython, the first started after the card was filled, stopped with "Needs 3500 KB, 2644 KB free in one block", and started after a restart (the known problem below).
- **The C compiler:** as on the Generation 2.
- **curl's tests:** 41 of 41 (one of the tests gave WEB NTP an offset, and was changed). **The network,** with Bluetooth on: nine downloads of 8MB at about 0.47MB a second, the board answering pings after each. The 1MB file by TFTP came back identical, in 90 to 120 seconds each way with Bluetooth on and in 5 to 8 seconds with it off (OPTION RADIO WEB): with both on they share the one radio.
- **The clock,** on all three boards: WEB NTP with a value in the offset's place gave the error, four ways, and WEB NTP, WEB NTP , "pool.ntp.org" and with a timeout set the clock (within a second of the PC's); DATETIME$(UTC) in nine cases (no variable, a float and a declared integer called utc, then utc$, utc%, arrays and a declared string, where it stays the clock); OPEN ... AS GPS with an offset gave the error, and without one opened; OPTION TIMEZONE 1, EU then OPTION TIMEZONE 1 listed as 1, and OPTION TIMEZONE 2 moved TIME$ an hour on with the clock left alone; and with the clock put 90 seconds fast, a restart reached the prompt in 5 to 7 seconds with nothing said and the clock was right within a second of that.

**On a PC:** tests/host/clock_host.c, 129 checks, none failed: the four built-in rules and several written out against the Linux time zone database, every half hour from 2024 to 2040; the option's errors and listing; daylight saving by hand; and, with the clocks simulated, the time server's and a GPS receiver's time, the GPS receiver's three looks and the hour it leaves a time server's time alone.

**The internet radio by touch** was worked by hand, with a USB touch screen, by Peter Mather. No touch screen was connected for the runs above, where it started on all three boards with its keyboard's screen.

**Not tried on a board with this firmware file:** the hour for which a GPS receiver leaves a time server's time alone, and a receiver that has just started and is a second or two wrong (both run on the PC); the start that waits for the time server after the clock has lost its time; EXECUTE "RUN" of a compiled .bc or .c file (an .app was tried); and a COM port's character interrupt, which was run on a Generation 2 on 8 December (21 of 21).

## Known problems

- **After OPTION DISK LOAD's restart the WiFi sometimes does not join** ("failed to connect"), seen twice in five on a Generation 1 straight after the firmware was written. WEB CONNECT, or the next restart, joins.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, once minutes after the board's power had been cut and restored, while the Colour Maximite 2 ran on. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly (a loop took 60% longer), as the firmware goes on asking the chip. A restart (CPU RESTART) brings it back. The firmware does not yet notice it by itself.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio; OPTION RADIO WEB while a large file is sent gives about 150KB a second.
- **The web browser is new.** It has been used on a Generation 2 and a Generation 3. Some tearing of the picture remains while a page loads. Some pages put parts over each other. Dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen is new,** and has been played only in its demo version: saving, loading and the hubs' travel between maps have not yet been tried with a full hexen.wad.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN in a compiled program** stop it with "not available on this machine": the firmware's commands read BASIC arrays, which a compiled program does not have. The interpreter runs them as before.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE) in a compiled program:** CC refuses STACK FREE, and takes THREAD FREE as MM.INFO(THREAD n) with FREE a variable, so it gives a wrong answer without an error (a compiled program has no threads).
- **WEB SCAN in a compiled program** prints "Performing wifi scan" and finds nothing: a compiled program has no way to the firmware's network yet.
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; the firmware starts it again, and the network carries on, but a connection made in the middle of a busy download can leave it needing a restart (two of five tries survived one).
- **Threads are new.** They have run their tests on all three generations, but few programs have been written for them yet.
- **Loadable programs, the C compiler's programs and MicroPython do not use threads.**
- **A statement that takes a long time holds every thread** until it ends: a COPY of a big file, LOAD PNG, the SD card's and USB drive's transfers.
- **Opening the console's own port as COM1 or COM2 under OPTION CONSOLE PORT** in a program has not been tried on a board since 8.00.00b3's OPTION CONSOLE change.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms without letting the MOD player in.
- **FRAMEBUFFER WARPV a column at a time over a whole 800 x 600 page** is slow, and so is AFFINE of a large page in the 12 and 16-bit depths on a Generation 1.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **A Bluetooth keyboard does not type into a loadable program,** and a Bluetooth speaker does not play its sound.
- **The Bluetooth serial device:** a Bluetooth LE module passes on only part of a long burst at 115200 baud (the module's limit): send in pieces or more slowly.
- **MicroPython on a Generation 1** has about 1.6MB for Python; two of the book's games can run out of memory after the examples before them in one long session (each runs after Ctrl-D).
- **The WebMite's own example programs** have not all been tried yet.
- **The mouse changes** of 8.00.00RC1 were tried with a USB mouse on a Generation 2; a PS/2, I2C or Bluetooth mouse only by reading the code.
- **A COM port's character interrupt** was tried on COM1, COM2 and a USB serial device; COM3 and the Bluetooth port COM8 only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual** is for 8.00.00RC2. New in it: the chapter Time and Date (reading and setting the clock, time zones, daylight saving and how to change it by hand, the time server, a GPS receiver, how accurate the clock is, UTC in a program); OPTION TIMEZONE, MM.INFO(TIMEZONE), EPOCH and DATETIME$ with UTC, WEB NTP, OPEN ... AS GPS, GPS(TIME) and GPS(DATE), OPTION DS3231, TIME$ and DATE$ in the reference; the WiFi chapter's Getting the Time; WEB TCP CLIENT READ, WEB CLOSE TCP CLIENT and LIBRARY LIST ALL; what a web request gets while a loadable program runs; OPTION AUTORUN's NORESET and MM.INFO$(RESET)'s "Crash"; and OPEN's "=n" interrupt trigger, with an example in Appendix A.
- **Colour Maximite 2 Loadable Programs:** the services of versions 24, 25 and 26, the C library's time, the messages for a damaged file, and what the board says after a crash.
- **The App User Guide:** how to have a program start by itself when the Colour Maximite 2 is switched on (Starting a Program at Switch-On, in the Introduction); the internet radio with a touch screen and its clock; and the zip's name.
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and the Stepper reference** are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: the changes to TinyUSB are listed in its README.md, under TinyUSB's own MIT licence. The programs' licences are as in 8.00.00RC1's notes, and the App User Guide's Appendix A lists them. The licences of the WiFi and Bluetooth code in the firmware are as in 8.00.00b5's notes.
