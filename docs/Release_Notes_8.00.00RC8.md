# Colour Maximite 2: MMBasic 8.00.00RC8 (release candidate) release notes

*31 December 2026. Compared with 8.00.00RC7, the last version released, and its programs zip as last replaced on 27 December.*

This is the eighth release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum, or as an issue at https://github.com/UKTailwind/CMM2V1.5/issues.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC8 brings:

- **Printing on a network printer.** A BASIC program opens "LPT1:" as it opens a file, and what it writes there is printed when it closes it. The new printer.app in the programs zip does the printing, and also prints listings, text files and pictures by itself.
- **Eight more listings can be sent to a file or the printer** with #n: LIST OPTIONS, VARIABLES, COLLISIONS, PAGES, TYPE, COMMANDS and FUNCTIONS, and MEMORY, beside those that could be already.
- **TrueType fonts,** the .ttf files that a PC uses, for TEXT, FONT, PRINT and the GUI controls: any size from 6 to 250 pixels, with smooth edges.
- **LOAD CONTEXT and SAVE CONTEXT CLEAR work inside a loop.** With 8.00.00RC7 they could end the loop early, or never.
- **The picture no longer slips sideways** in 1280x720 and other large video modes of a Generation 2 or 3 while pages are being copied.
- **A ZX81 and ZX80 emulator, and a Game Boy and Game Boy Color emulator,** in the programs zip.
- **Right results when an argument is worked out with a function,** joined strings or a FUNCTION of the program's own. FORMAT$, INSTR, EVAL, ON ERROR SKIP and many others could go wrong. More than 30 faults of this kind are corrected: see Faults put right.
- **A WiFi network that is lost is joined again by itself.**

**On a Generation 2 or 3 the main memory is now read with a faster timing.** It is within what the memory chip is specified for and has been tested at length on a Generation 2 and a Generation 3, but on few boards: see Known problems.

## Before you update

**From 8.00.00RC7:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC7's, so the file loads as it is, and goes back to 8.00.00RC7 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC7 load: no command has been added, so no token has moved. The loadable programs' services are still version 27: the programs of 8.00.00RC7's zip run as they are.

**To print,** copy the printer folder of the new programs zip to the card as A:/printer. OPEN "LPT1:" needs it.

**To use TrueType fonts,** copy the ttf folder of the new programs zip to the card as A:/ttf.

**The USB Wi-Fi adapter's firmware is version 0.8.** With the earlier ones a web server on the Colour Maximite 2 could be out of reach for up to two minutes after a restart, and a network that vanishes was not always reported, so that it is joined again. 0.8 also ends one connection, and not the whole adapter, when it runs out of memory, and gives up a closed connection whose data nobody takes after 30 seconds: these two have not been made to happen in a test. An adapter with an earlier version goes on working. Load 0.8 on an adapter that you have already: hold down its BOOTSEL button while plugging it into a PC, and copy usbwifi_adapter_picow_v0.8.uf2 (a Pico W) or usbwifi_adapter_pico2w_v0.8.uf2 (a Pico 2 W) to the drive that appears.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00.md, the notes of every 8.00 version): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC8 too.

**Going back to 8.00.00RC7:** write it as you wrote this one, and OPTION DISK LOAD the options file. A context that 8.00.00RC8 saved with SAVE CONTEXT cannot be loaded by 8.00.00RC7 ("Invalid context file"). 8.00.00RC8 is made to load the ones that 8.00.00RC7 saved.

## What is new

### OPEN "LPT1:": printing from a BASIC program

```
OPEN "LPT1:" FOR OUTPUT AS #1
PRINT #1, "Temperature: "; t
LIST PINS #1
CLOSE #1
```

- **The printer** must be on your network, and the Colour Maximite 2 needs WiFi with its network set by OPTION WIFI. Which printers can be used is under printer.app, below.
- **Set the printer's address once,** with printer.app:

```
RUN "A:/printer/printer.app", "-a 192.168.1.20"
```

- **CLOSE prints it.** The program waits until the printer has everything, and then goes on. CLOSE stops any sound that is playing.
- **If it cannot be printed** the reason is shown and CLOSE gives an error. The text stays in A:/printer/printout.txt.
- **Nothing is printed without CLOSE,** if the program ends or stops with an error for example.
- **Options** go after the colon: OPEN "LPT1:-d" FOR OUTPUT AS #1 prints on both sides of the paper, if the printer can.
- **The page** has 62 lines of 80 characters on A4 paper, or 58 on US letter, in black. Its heading has the program's name, the date and time, and the page number. CHR$(12) starts a new page.
- **Only text** can be written to LPT1:. For a picture, or the screen, save it with SAVE IMAGE and give its name to printer.app.
- **One LPT1:** can be open at a time, and it cannot be used in a thread.

HELP OPEN shows the new form.

### TrueType fonts

```
LOAD FONT "DejaVuSans", 10, 24
TEXT 400, 100, "Hello", "CM", 10
TEXT 400, 200, "Hello", "CM", 10, 60, RGB(yellow), -1
```

- **LOAD FONT file$ [, [#]font [, pixels [, smooth]]]** loads a .ttf file as font 2 to 5 or 8 to 16. A .FNT file loads into font 8 as before.
- **TEXT and FONT** take the font's number, or its name in quotes. The size is 6 to 250 pixels, or 1 to 5 times the size it was loaded with. A background of -1 draws only the letters, with their edges mixed into the picture.
- **PRINT and the GUI controls** write with it after FONT. PRINT's commas still line up in columns.
- **FONT CLOSE** gives a font's memory back.
- **MM.INFO(TEXT WIDTH text$, font, size)** is how wide a text is, and **MM.INFO(TEXT FIT text$, pixels, font, size)** how many of its characters go into a width. Both work with the built-in fonts too.
- **Four free fonts** are in the zip's ttf folder: DejaVu Sans, Sans Bold, Serif and Sans Mono. You can add your own .ttf files. OpenType fonts in .otf files cannot be used.
- **The command prompt and the editor** stay in the built-in fonts, and so does what is typed to INPUT.

It works in every colour depth, and more colours give smoother edges. The User Manual has a section on it, TrueType Fonts, in the chapter Graphics Functions. RUN "A:/ttf/ttfdemo.bas" shows what it can do.

### Listings to a file or the printer

LIST OPTIONS, LIST VARIABLES, LIST COLLISIONS, LIST PAGES, LIST TYPE, LIST COMMANDS, LIST FUNCTIONS and MEMORY take a file number, as LIST PINS #n and OPTION LIST #n did already:

```
OPEN "A:/vars.txt" FOR OUTPUT AS #1
LIST VARIABLES #1
MEMORY #1
CLOSE #1
```

The number can be a file's, a serial port's or LPT1:'s. LIST COMMANDS and LIST FUNCTIONS are then in four columns, whatever the video mode.

### HELP

The help built into MMBasic is now made from the User Manual, so it has every command, function, option and read only variable, about 1,330 entries where there were 768. It was a list typed by hand, and many were never in it: CHAIN, LIBRARY, FLASH, RAM, TILEMAP, REDIM, TRIM$, BASE$, PLAY MIDI, and the CAN and GAMEPAD commands among them. ZMODEM could not be shown at all. For commands with a manual of their own (the GUI controls, DRAW3D, STEPPER, STRUCT and TILEMAP) it has the name, but not all of the parts.

HELP is typed as before. In the editor, F11 on a name that is a function as well as a command, such as SQL, now shows both.

Entries for things that the Colour Maximite 2 does not have, such as OPTION LCDPANEL, OPTION CONSOLE ECHO and TURTLE DRAW LINE, are gone from it. A help.txt of your own in A:/ is still used in its place.

## Faults put right

- **The picture slipping sideways in large video modes** (Generation 2 and 3). While pages were being copied (PAGE COPY, or the copies that a loadable program makes), the display could get its pixels late, and each line was drawn further to the right than the one above it. It was worst at 1280x720 in 16-bit colour. The display's reads of the memory no longer wait behind the copy's. 8.00.00RC7 and earlier versions have the fault. A Generation 1 has it too, and is not changed: see Known problems.
- **Many files sent by TFTP to a Colour Maximite 2 waiting at its prompt** used up its internal memory. Each file sent or fetched kept 768 bytes until the next command was typed, and after about 250 of them one failed with "Not enough internal memory". The memory is now given back at once. 8.00.00RC7 has the fault.
- **LOAD CONTEXT and SAVE CONTEXT CLEAR inside a FOR or DO loop.** The loop could end early or never, or another variable or an array could be spoilt. 8.00.00RC7 and every version 8 before it have the fault. Variables that are there as they were saved now stay where they are in memory. If a running FOR's counter is in an array or a structure, SAVE CONTEXT CLEAR ends that loop.
- **LOAD FONT with a .FNT file:** a font loaded at the prompt was lost at the next line typed, the memory of the font before it was not given back, an error in the file left the file open and the old font gone, and font 8 loaded while it was in use kept the old font's size for new lines.
- **The editor drew the screen shifted sideways** after End on a line wider than the screen, followed by some other keys (End again, F9, Page Up and Page Down from the edge of the screen). Reported by Frank N. Furter.
- **A mouse click in a terminal** (Tera Term's, for example) after End on such a line put the editor's cursor on the wrong character. The Colour Maximite 2's own mouse did not have the fault.
- **ON ERROR SKIP and a SUB or FUNCTION called with an argument that fails.** If another of its arguments had called a FUNCTION first, the SUB that the program was in returned twice. That cleared the program's variables, or stopped it with "Nothing to return to".
- **Wrong results when an argument is worked out with a function, with joined strings or with a FUNCTION of the program's own.** FORMAT$(LEN(STR$(12345)),"%g") gave 12345, not 5. 8.00.00RC7 and earlier versions have these faults. All of MMBasic was searched for more of the kind, and these are corrected:
  - **An empty or wrong string** from FORMAT$, BIN2STR$, DATETIME$, DAY$, JSON$, MM.INFO(PIN ...), MM.INFO(MODIFIED ...) and INPUT$ at the end of a file.
  - **A wrong number, or an error that was not one,** from ABS, EVAL, DISTANCE, RGB with a transparency, MM.INFO(EXISTS DIR ...), CALL( with its name made by a function, and ON n GOSUB with a LOCAL variable in a line number.
  - **An argument worked out twice** by INSTR, MATH(C_MOD ...) and MATH(C_PHASE ...): INSTR(INPUT$(10,#1),"x") read 20 characters. A FUNCTION in the index of a BYVAL argument ran twice too, so MySub a(Next()) got the wrong element.
  - **Text lost** when LONGSTRING LOAD's text came from the same array, when a FUNCTION in LONGSTRING APPEND's text appended to the same array, or a GUI caption's new text from its old: CTRLVAL(#1) = CTRLVAL(#1) + "!".
  - **LONGSTRING REPLACE, TRIM and MID** with a FUNCTION for a number that shortens the long string: memory past its end was moved or written.
  - **An array's element as an SQL value,** such as v(Next()): the FUNCTION ran twice and another element was stored.
  - **An array's index** that asks for another array's size, a(BOUND(b())), and a structure's member with an index, s(0).v(i).
  - **DIR$, POLYGON, PIXEL FILL, LOAD JPG, the I2C commands and the SQL commands** with a FUNCTION in an argument that uses the same command itself. PIXEL FILL could restart the computer.
  - **CONTROLLER ... OPEN** with the name of an interrupt that is not in the program: PAUSE never ended after it. CONTROLLER MOUSE OPEN on the third I2C port could do the same.
- **A FUNCTION in an argument was called more than once** by some statements. It matters only if the FUNCTION does something each time it is called, such as counting or reading a serial port. Here NextOne() adds 1 to a counter and returns it:

  ```
  READ a(NextOne())        ' filled a(2), and now fills a(1)
  ```

  Earlier versions have the fault. These are corrected, and each argument is now worked out once:
  - **An array's element** in READ, MID$(...) =, BYTE(...) =, and the graphics commands PIXEL, LINE, BOX, RBOX, CIRCLE, TRIANGLE and POLYGON; and as the one item of an I2C, SPI or ONEWIRE WRITE, the name for STAR and ASTRO, or the request of WEB TCP CLIENT STREAM.
  - **The sizes and the LENGTH** in DIM, LOCAL and STATIC.
  - **The value** of TIME$ =, MODE's colour depth, POLYGON's colours when it draws several, the pin of SETPIN pin, CIN, the second pin of BITSTREAM, and STEPPER GCODE's command.
  - **PAUSE, CPU SLEEP, THREAD WAIT and THREAD LOCK** called it again after every interrupt that came during the wait. Inside THREAD HOLD, THREAD WAIT also let the other threads run while a FUNCTION worked out its time limit.
- **A string that a FUNCTION changes in the same statement** gave its new text, where a number gives its old value. Here Change$() sets s$ to "new" and returns "-end":

  ```
  s$ = "old"
  PRINT s$ + Change$()     ' printed new-end, and now prints old-end
  ```

  Earlier versions have the fault. A string now keeps the text it had when the statement reached it: in joins, in comparisons such as s$ = Change$(), in INC s$, Change$(), in the ranges of CASE, and when a function such as LEFT$, RIGHT$, MID$, INSTR, LINSTR, FIELD$ or MATH(CRC16) has a FUNCTION in a later argument. A variable given to a SUB or FUNCTION without BYVAL is still the variable itself, so a change to it shows.
- **READ of a text that is longer than its string** wrote over what followed the string in memory before it gave the error. The next elements of an array were spoilt, and 70 characters read into a string of LENGTH 3 restarted the computer. It now gives "String too long" and changes nothing.
- **CIRCLE with a very small radius, a thick line and no fill** restarted the computer: CIRCLE 300, 200, 1, 100 did, and so did a circle that grows from a radius of 0 with a line 32 or more wide. A line more than 1 wide with a negative aspect ratio did the same at any radius. Earlier versions have the fault.
- **Text printed just before CHAIN, RUN or LOAD** was partly lost on the serial console, though the screen had all of it. Of 767 characters printed before a CHAIN, about 310 arrived at 115200 baud. Earlier versions have the fault.
- **READ with OPTION ESCAPE** read `"\&41"` as D, not A.
- **ERASE or REDIM of the variable or the array that a running FOR counts in:** NEXT went on counting in memory that had been given back. The loop now ends: its NEXT gives "Cannot find a matching FOR", and EXIT FOR leaves it as before.
- **ARRAY SET and ARRAY ADD of an element of the array being written:** ARRAY SET a$(1), a$() emptied the whole array, and ARRAY ADD a$(), a$(1), a$() added the changed text from element 2 on.
- **ARRAY SET of a string that is longer than the array's LENGTH** wrote over what followed the array in memory. It now gives "String too long" and changes nothing. Earlier versions have the fault.
- **MID$(s$, ...) = s$, a string put into itself,** read what it had just written. With "ABCDEFGH" in a$, MID$(a$, 2) = a$ made it "AAAAAAAA", and now makes it "AABCDEFG". Earlier versions have the fault.
- **STRUCT(FIND ...) with a pattern** used more memory for every element that it looked at, and stopped with "Not enough internal memory" after about 900 of them. Earlier versions have the fault.
- **SQL(SELECT ...) into an array of structures** did the same for every row, and stopped before the 80th. Other arrays were not affected. Earlier versions have the fault.
- **PAUSE between THEN and ELSE on one line,** as in IF a = 1 THEN PAUSE 300 ELSE PRINT "no", stopped the program with an error such as "Invalid character" if an interrupt came during the pause (SETTICK's, for example). THREAD WAIT, THREAD LOCK, CPU SLEEP and GUI CLICK in that place could go wrong in the same way. After ELSE, or in an IF without one, they were right. Earlier versions have the fault.
- **LONGSTRING COPY, BASE64 ENCODE and AES128 ENCRYPT (CBC and CTR) with the same array as source and destination:** COPY emptied it, and the others gave a wrong result. A COPY into an array that is too small now leaves that array as it was. BASE64 ENCODE also wrote one byte past an array that the result just fills.
- **A FOR loop that was left without its NEXT could run again,** or its NEXT could give "Cannot find a matching FOR". This happened when the program went back to the same FOR with GOTO and its counter was by then another element of an array, when two FORs share one NEXT and the counter was erased between them, and after a FOR whose limits gave an error that ON ERROR SKIP stepped over.
- **SAVE CONTEXT CLEAR without an SD card** deleted the variables though nothing had been saved. It needed OPTION FILE ERROR CONTINUE, and the USB drive C: as the current drive. They are now kept.
- **MATH(CRC8, CRC12, CRC16 and CRC32) of an empty string** gave "Not enough internal memory".
- **MID$(s$, ...) = with a FUNCTION that makes s$ shorter** wrote outside the string. It gives "Selection exceeds length of string".
- **ON ERROR SKIP or ON ERROR IGNORE inside a FUNCTION.** If the statement that called the FUNCTION then had an error itself, the computer restarted.
- **Threads: interrupts were lost** when the last thread ended while the main program waited for the start of a frame (PAGE COPY 0 TO 0, B or FRAMEBUFFER WAIT, for example), and when it ended during a WEB command of the main program, the next thread's WEB command could wait for ever. 8.00.00RC7 has both faults.
- **The sound of a Generation 3 through HDMI could buzz on** after a sound file that is not at 44.1kHz and does not end in silence, until the next sound. PLAY STOP did not end it. 8.00.00RC7 has the fault.
- **OPTION TELNET CONSOLE ON:** the first client to connect was sent the "WiFi connected" line of the start before anything else.
- **POLYGON with a comma after its last argument** drew nothing, and without its y coordinates it could draw a shape from whatever was in memory. That is an error now.
- **One member of a structure, such as s(3).x, given to a SUB that takes an array** was accepted, and the SUB could then write past it. It gives "Expected an array".
- **A web server's program stopped with "No response to request from connection no. n"** when it did not answer a request in time. See What behaves differently.
- **WEB TRANSMIT FILE of a file that is not there** kept the client waiting for 5 seconds before its 404.
- **Large answers through the USB Wi-Fi adapter were cut short** after about 3KB to 4KB.
- **After a restart, a web server through the USB Wi-Fi adapter could not be reached** for up to two minutes if it had served a page just before. This is mended in the adapter's own firmware, 0.8: see Before you update.

### The list of known faults

A list was kept of every fault that was known but not yet corrected, those found on the PicoMite among them. All of it is corrected in this version, and the faults that turned up during that work too. 8.00.00RC7 and earlier versions have nearly all of them.

**The language**

- **EXIT FOR, EXIT DO, CONTINUE FOR and CONTINUE DO in a SUB or FUNCTION** that has no such loop of its own ended, or went round, the loop of the program that had called it. See What behaves differently.
- **An array with the name of a command,** as in cc%(1) = 5, was taken as the command and gave "Syntax" or another error. So an older program could stop where a new command had taken its array's name. Such an array now works if it is used with its type letter. Without the letter, as in cc(1) = 5, it is still the command.
- **DIM s AS STRING LENGTH 10** ignored the LENGTH, and s held 255 characters.
- **DIM n AS INTEGER=5,** with no space before the =, gave an error.
- **DIM a("x")** was taken without an error.
- **EXIT DO: and END IF: with a colon straight after them** gave an error. With a space before the colon they were right.
- **FOR a(0) with a FOR a(1) inside it** gave "Cannot find a matching FOR".
- **READ of a DATA item that calls a FUNCTION** which itself uses READ or RESTORE went on from the wrong place.
- **An element given for a SUB's array parameter,** as in MySub a(3) for SUB MySub b(), kept the size of the whole array. BOUND was wrong, and the SUB could write past the array's end.
- **PRINT @(100, F()) "x"** lost its place on the screen if the FUNCTION F prints.
- **NEXT a( 0) for FOR a(0),** with a space more or less, is the same variable.
- **The order of arguments:** MATH(C_CPLX Next(), Next()), POKE, PEEK, PORT(, TURTLE and PLAY OPL WRITE could work out the second before the first.
- **Numbers:** PRINT 9999999999999.9 gave 10e+12 and now gives 1e+13. Numbers below 1E-308, such as 5E-324, printed as INF or lost their digits. STR$ of -2^63 as a float lost its digits.
- **DAY$ and EPOCH** took a date that does not exist, such as 31-02-2026.
- **MATH(BASE64 DECODE ...) and LONGSTRING BASE64 DECODE** took the ends of lines as data.
- **MATH SENSORFUSION MAHONY** gave 0 for ever after one value that was not a number.
- **LOAD CONTEXT of a structure** whose TYPE now has other members of the same size gave nonsense. It is an error.
- **INSTR and LINSTR with a pattern that has an error** left OPTION ESCAPE off.

**CONTINUE and the prompt**

- **CONTINUE did nothing** after LIST or FILES typed at the prompt, or after an error in a command typed there. With OPTION COMPILE ON it ran the statement in error again.
- **CONTINUE after CLEAR** went on with every variable gone, and in a program that had stopped inside a FUNCTION it ended without a word. See What behaves differently.
- **A very long line typed at the prompt in a small font** could write past its memory. Shift-F5, and a SUB MM.PROMPT that prints a number, could leave text in the command line.
- **CONTINUE in a program with a SUB MM.PROMPT** gave "Cannot continue", or lost the loop it was in, if the program had stopped inside a SUB.
- **The editor's F4 (mark)** on a line that had been scrolled sideways drew the other lines unscrolled.
- **The last text before a restart,** CPU RESTART's or an option's, was partly lost on the serial console.

**Variables that something still uses**

- **ERASE, REDIM and CLEAR of an array or variable that is still in use** by MATH PID, PLAY ARRAY, PLAY SAMPLE, PLAY LOAD SOUND, IR, ADC, DAC, WEB or a GUI LISTBOX: it went on in memory that had been given back. See What behaves differently.
- **A command whose own object is closed or replaced by a FUNCTION in its arguments,** such as SPRITE, IMAGE, BLIT, FILL, TILEMAP, GUI controls, RAY, PLAY, PWM, WEB UDP SEND and WEB MQTT: it could use memory that had been given back, or the wrong page, address or channel.

**A command that ends with an error, passed over by ON ERROR SKIP,** no longer leaves something changed:

- **SAVE IMAGE** with wrong arguments deleted the old picture first.
- **XMODEM** left Ctrl-C off, and its file open.
- **SETPIN ..., INTH** and the others with a SUB that does not exist left the pin armed.
- **ADC START** wrote at address 0 if an ADC with an interrupt was still running.
- **IMAGE ROTATE, WARP_H, WARP_V, RESIZE and BLIT, SPRITE SWAP, GUI PAGE, ADC TRIGGER, STEPPER, PWM and OPTION TCP SERVER PORT** left a page, a number or a setting changed.

**Graphics and the GUI**

- **BOX one pixel wide or high** drew nothing but its fill, and a BOX whose sides are thick enough to meet was painted over with its fill. RBOX one pixel wide or high, with a fill, painted outside itself.
- **CIRCLE with a thick line and no fill** was one pixel too wide at the right, lost most of a narrow ellipse, and with a radius over 92,681 could restart the computer.
- **CIRCLE with arrays** drew every radius one smaller than given.
- **GUI HIDE, DISABLE, DELETE and PAGE** of a control whose keypad, keyboard or list is open left it on the screen. A LED that goes out after a time was drawn over it.
- **NUMBERBOX CANCEL, TEXTBOX CANCEL and FORMATBOX CANCEL** with a list open worked on the wrong control.
- **The control with OPTION MAXCTRLS' own number,** such as #10 after OPTION MAXCTRLS 10, had no memory of its own.
- **TILEMAP CREATE and ATTR** with an error in their DATA could give the same memory back twice.

**Sound and devices**

- **PLAY TTS with an interrupt SUB** that waited for the end of the next text waited for ever. Each text now calls the SUB at its own end.
- **PLAY SOUND refused while a file plays** lost the file, and PLAY MODFILE of a file that is not there lost 16KB each time.
- **DAC STOP and CLEAR** cut off a sound that was playing, and the memory of an MP3 or FLAC file was lost until the next RUN.
- **WS2812 with one LED, GAMEPAD COLOUR, and COLOUR MAP with a map of its own** refused what RGB() gives, such as RGB(red).
- **STEPPER GCODE G92** set its offset the wrong way round: at 10mm, G92 with X at 5 made the position 15.
- **STEPPER GCODE G92 while moves were waiting or running** forgot where they would end, so the next moves went to the wrong place, on the axes that G92 did not name too. After G1 X10, G92 X0 and G1 X5, the axis ended at 15 and not at 5.
- **STEPPER GC G90, G91, G61 or G64 alone on its line** set the mode and then stopped with "Syntax". G90 X10, which is an error, no longer changes the mode.
- **STEPPER CLEAR** forgot where the axes were: at 10mm, CLEAR and then G1 X20 went to 30, and the soft limits did not stop it.
- **STEPPER POSITION while moves were waiting or running** sent the next move to the wrong place. The waiting moves now keep their length and end as much further on as the position was changed. It also rounds to the nearest step: 0.53 at 100 steps per mm became 0.52.
- **STEPPER AXIS given again for an axis** kept the old position for the next move: at 10mm, AXIS and then G1 X5 went to -5. Its own pins were refused with "Pin is in use", as they were for SPINDLE and HWLIMITS, and pins no longer used stayed reserved. An axis set up after STEPPER RUN never had its driver switched on, so it did not move.
- **STEPPER RESET** kept the waiting moves and the pins. It now drops the moves, frees the pins and disarms: give STEPPER RUN again.
- **A STEPPER move given just as a limit switch or the E-STOP tripped** could stay in the buffer, and was then made at the next STEPPER RUN.
- **STEPPER GC G28 X0**, and G28 with only the A axis, started to home every axis. Both are now errors, as G28, X, 0 is in STEPPER GCODE. **STEPPER GCODE G28, X** without a number did the same, and now homes X; **G92, X** without a number did nothing, and is now an error.
- **After STEPPER CLOSE**, a STEPPER command could still change the pins it had used, though they were in use for something else by then. Before the first STEPPER INIT it could change pin 8.
- **Short waits could end too early:** PAUSE under 1.5ms, PULSE under 3ms, and the waits inside the 1-Wire, HUMID, DISTANCE and LCD commands. About 1 PAUSE 1.4 in 35 was too short, some by more than half. A program saw it as a pulse of the wrong length or a sensor that failed now and then.
- **STEPPER G28 never came back** when it reached the limit switch, for the same reason: the Colour Maximite 2 had to be restarted. Homing now works, and was tried with a signal that stood in for the switch.
- **A STEPPER G28 that failed under ON ERROR SKIP** left the next move to start from the wrong place, and after it the limit switches no longer stopped a move. The position is now unknown after it, as after a limit switch: give it with STEPPER POSITION, or use G28 again.

**The network and threads**

- **TFTP** refused every new transfer for a time after a lost or doubled packet, and could say "TFTP transfer complete" after one that had failed. A lost block is now sent again, and each transfer ends with one message.
- **Two telnet clients one after the other** could leave the console with neither. A new one now closes the one before.
- **The rest of a web page** could go to the next client that was given the same connection number, if the first left in the middle of it.
- **An error inside a page's {expression}** left OPTION EXPLICIT off, and a page that sends another page in an expression was cut short.
- **WEB TCP CLIENT STREAM and REQUEST** sent their request about half a second late.
- **WEB TRANSMIT FILE** with a content type of more than 160 characters wrote past its memory.
- **An interrupt of a thread** that fell due while a module (USER) called a FUNCTION of the program could be lost for good.
- **A WEB command inside another WEB command's argument** let a second thread into the network beside the first.

## What behaves differently

- **EXIT FOR, EXIT DO, CONTINUE FOR and CONTINUE DO in a SUB or FUNCTION** work only on a loop in that same SUB or FUNCTION. If the loop is the caller's they are an error, where they used to end the caller's loop. A GOSUB can still leave the loop that it is in. If a SUB of yours does this, let it set a flag, and test that in the loop.
- **ERASE, REDIM, CLEAR and LOAD CONTEXT are refused for a variable that something still uses:** "A is in use by PID", for example, or PLAY, IR, ADC, DAC, WEB or GUI LISTBOX. Stop that first. CLEAR typed at the prompt stops them by itself, except a sound.
- **An element given for an array parameter** is the start of a smaller array. With MySub a(3), b(0) in the SUB is a(3), and BOUND(b()) counts what is left from there. Before, BOUND gave the whole array's size.
- **CONTINUE gives "Cannot continue"** after CLEAR, after a program that stopped in a FUNCTION, and in EXECUTE.
- **DIM s AS STRING LENGTH 10** gives a string of 10 characters. A longer text is then "String too long".
- **Dates that do not exist** give "Invalid date" in DAY$ and EPOCH.
- **Circles drawn from arrays** are one pixel larger in radius, which is now the radius given.
- **PLAY** works out all of its arguments before it says "Sound output in use".
- **STEPPER GCODE G92** now sets the position to the number given. If a program made up for the old sign, take that out. **STEPPER AXIS** is an error before STEPPER INIT, which would have forgotten the axis, and for an axis that has moves waiting or running. After **STEPPER RESET**, give STEPPER RUN again. **G28 X0 Y0** in a G-code file is an error: write G28 X Y, as an axis with the number 0 is left out.
- **A telnet client that connects while another is there** closes the older one.
- **ERASE and REDIM are errors inside a FUNCTION,** and in a SUB that a FUNCTION calls: "Invalid in a function". The statement that called the FUNCTION may still be using the array. With a(1) = Grow(), where Grow used REDIM on a(), the value went into memory that had been given back, and could spoil something else. In any other SUB they work as before, except on an array, or an element of one, that a SUB still running was given as an argument: "A is in use by a subroutine". An interrupt's SUB counts too: if it comes while a FUNCTION is running, its ERASE or REDIM is an error. If a FUNCTION of yours does this, move the ERASE or REDIM into a SUB and call that first. In an interrupt, set a flag and do it in the main program.
- **SAVE CONTEXT CLEAR and LOAD CONTEXT follow the same rule,** as they delete variables too: "Invalid in a function" in a FUNCTION, and in a SUB an error if they would delete a variable that a SUB still running was given as an argument. SAVE CONTEXT without CLEAR can be used anywhere.
- **With OPTION COMPILE ON, an IF block whose ELSEIF calls a FUNCTION of the program** is interpreted, not compiled, so that an error skipped inside that FUNCTION goes to the right place. One with only MMBasic's own functions in it is compiled as before.
- **A web request that the program does not answer in time** gives the warning "No response to request from connection no. n" and the connection is closed. It used to be an error, which ended the program.
- **A WiFi network that is lost is joined again by itself.** If the network of OPTION WIFI goes away for more than 10 seconds, as when a router restarts, the Colour Maximite 2 tries to join it again, at first every few seconds and then every 30, until it is back. The program and its web server run on. Before, it could stay without a network until WEB CONNECT or a restart.
- **PAGE COPY at 1280x720** in 16-bit colour takes about 7% longer on a Generation 2 or 3, as the display now comes first.
- **The main memory of a Generation 2 or 3** is read with one clock less of delay (a CAS latency of 2, where it was 3). By itself this took Quake from 56.5 to 58.0 frames a second. Giving the display its priority costs Quake about 1%, so expect little difference in speed overall.

## Structural changes

For those who build the firmware or study its source:

- **docs/Evaluator_Globals_Faults.md** describes the kind of fault behind the wrong results above, and how to write a command or function without it.
- **OPEN "LPT1:"** is Src/Lpt.c. It writes a file, and CLOSE runs A:/printer/printer.app on it with LoaderApp() (Src/Loader.c), which runs a loadable program for a command and gives its exit code.
- **TrueType fonts** are Src/TTF.c and a module, A:/ttf/ttf.mod, made from apps/ttf with FreeType 2.15.0. The first LOAD FONT of a .ttf file loads the module, so a program that does not use such a font loses no memory. Inc/ttfmod.h is the table between the two.
- **The keyboard tables** are in smaller types, which gives 3.6KB of bank 1 back.
- **The SDRAM** (RAMSETUP in Src/main.c): the CAS latency is 2 on a Generation 2 and 3, and the refresh counter is worked out for the clock in use, less the 20 clocks that the reference manual asks for: 917 at 120MHz and 761 at 100MHz. A Generation 1 keeps a latency of 3 and its own counter.
- **The FMC's bank 1,** which nothing uses, is turned off on every generation. It is on after a reset, and the processor may read ahead into it and hold up the SDRAM. The line that was meant to turn it off wrote the bank's timing register in place of its control register.
- **The FMC's port of the AXI interconnect** passes on one read at a time (0x51006008 = 1) on a Generation 2 and 3. The display's higher priority has no effect on reads that are already queued at the FMC.
- **Inc/ARMCFunctions.h,** for those who write CSUBs in C with it: ExtSet had no effect with the level given, DrawBuffer left out its last argument, MoveBufferFast jumped to a wrong address, and vartbl described a table that is no longer there (use slotrec[n]). Only the header is changed, so compile such a CSUB again. It then runs on older firmware too.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 27).

## The programs

CMM2_Programs_8.00.00RC8.zip is 8.00.00RC7's zip, as last replaced on 27 December, with:

- **printer** (new): printer.app 1.11, which prints text files, .BAS listings and pictures (JPG, PNG and BMP) on a printer on your network. It is what OPEN "LPT1:" uses. printer_guide.md in the folder is its manual.
- **ttf** (new): the TrueType fonts' module, four fonts and a demonstration. ttf_guide.md in the repository (apps/ttf) says more.
- **zx81** (new): the Sinclair ZX81 and ZX80 emulator picozx81. Its ROMs are not in the zip, as they are still copyright: roms.bas fetches them.
- **gameboy** (new): the Game Boy and Game Boy Color emulator pico-gameboy. It needs no boot ROM, and no game comes with it. It is the same program as the one in Game_Boy_Emulator.zip on the Back Shed forum.
- **roms.bas** also fetches the ROMs of the ZX81 and the ZX80, and the "Big Bang" ROM, a ZX81 whose BASIC is faster.
- **README.txt and GETTING_STARTED.txt** for this version.

8.00.00RC7's zip was replaced twice on 27 December. If yours is older than that, these are new to you as well:

- **atarist:** MMBasic's screen is no longer slow and corrupted after you leave the Atari ST emulator with F12.
- **quest:** ScummVM no longer scrambles Full Throttle's pictures after a video, and the riders in its motorcycle fights can be steered.

The other programs have not changed.

### printer.app

```
RUN "A:/printer/printer.app", "listing.bas"
RUN "A:/printer/printer.app", "photo.jpg"
```

Tell it once what your printer is, and it is kept:

- **An Epson inkjet that takes ESC/P-R:** "-a 192.168.1.20"
- **Any make with AirPrint or IPP Everywhere,** as most sold since about 2012 have: "-a ipp:192.168.1.20"
- **A laser printer that takes PCL 5e,** as most that say PCL 6 do: "-p pcl -a 192.168.1.20". It prints in black only.

It prints on A4 or US letter paper, and on both sides if the printer can turn the paper over. LPR, and older LaserJets, are in the guide. A printer that is connected only by USB, that takes only encrypted connections, or that works only with its maker's own Windows driver cannot be used.

### The ZX81 and ZX80

It runs at the ZX81's own speed, with 1 to 48KB of memory, high resolution graphics, the ZonX and QuickSilva sound boards, Chroma's colours, LOAD and SAVE to the SD card, and snapshots. F5 shows the ZX81's keyboard, F2 lists your programs, and F8 and then Enter leaves. If you have tried a test version from the forum: since the first one, F2's list moves one file for each press of an arrow.

### The Game Boy

It plays .gb, .gbc and .sgb files, or a .zip with one of them in it, at the Game Boy's own speed and with its sound. A Game Boy game can have the colours that a Game Boy Color gave it, or others. It has eight saved states for each game, fast forward and Game Genie codes, and keeps a cartridge's saved game in a .sav file. Copy your games to A:/gameboy, or try the free ones at https://hh.gbdev.io. Esc shows its menu, and F12 leaves.

## Tested

The last corrections to go in were those of the list of known faults (see Faults put right). The tests below that say "with this firmware" were run again after them, on a Generation 1, a Generation 2 and a Generation 3. GAMEPAD COLOUR was only read, as no PS4 controller was at hand.

**The list of known faults:** the corrections that could be tried on this bench were, with 146 small programs run on a Generation 3 with OPTION COMPILE OFF and ON, and with tests of the network on a Generation 1. All of them were also read by a second reader, who had not written them. The HDMI sound was read from the values sent to the display, not listened to.

**The arguments' corrections** were each run on at least one of the three, but for three that were only read: an I2C command with a FUNCTION that uses I2C itself, STAR, which needs a GPS receiver, and SAVE CONTEXT CLEAR with no SD card. For arguments worked out more than once, about 290 forms of statements and functions were run on a Generation 1, a Generation 2 and a Generation 3 in 1,399 variations, with a FUNCTION that counts its calls in each argument in turn. None was called more than once. (140 of the variations were not valid statements, and gave an error with or without the FUNCTION.) For strings, 659 statements with a FUNCTION that changes a string they use were run on all three, and each gave the same as with a copy of that string. A FUNCTION can still call itself as many levels deep as before, and calls are as fast.

**STEPPER** was tried on all three, with 46 small programs run with OPTION COMPILE OFF and ON, and the positions read back. No motors were connected. For homing, one of the processor's timers stood in for the limit switch.

**Short waits:** 12,000 PAUSEs of 0.2 to 1.4ms were timed on each of the three, and none was too short.

**The USB Wi-Fi adapter's firmware 0.8** was tried on a Generation 2 with a Pico W and with a Pico 2 W: answers of 6,000 to 40,000 bytes from a web server, to quick and slow clients, were all whole, and the server could be reached after each of 4 restarts that came straight after a page.

**Joining a lost WiFi network again** was tried with a home's WiFi switched off for some minutes, on a Generation 3 with its own module and on a Generation 2 with a Pico W as its USB Wi-Fi adapter. Both joined by themselves when it came back, with the same address and their web server's program still running. The way back after the network has refused a join was tried on the Generation 3, by putting its WiFi into that state.

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) has been run with this firmware on a Generation 1 (400MHz), a Generation 2 (480MHz) and a Generation 3 (480MHz), all with WiFi. It ran 105 modules, and no check failed on any of them. On the Generation 2 and the Generation 3, 2,610 checks passed and 5 were skipped. On the Generation 1 it was 2,608 and 7, as it has too little memory for two checks that need a block of 2MB. Fifteen of the modules are new, among them ones for arguments, CIRCLE and BOX, strings and threads, for the corrections above. The modules for the language and the hardware were run again with OPTION COMPILE ON, with the same result on each: 55 modules, 1,420 passed and none failed, 4 skipped. The network's modules (GIT, TFTP and the WEB client among them) were included. Four of the other skipped checks need wires that this bench does not have, and one is the neural network module, whose pictures were not on the SD card. The suite has no test of OPEN "LPT1:", which was tried by itself, below.

**TFTP to a waiting prompt:** 600 transfers in a row, files sent and fetched in turn, on a Generation 1, a Generation 2 and a Generation 3 with this firmware. Every one was right, and no memory was lost.

**The SDRAM's timing** was measured on a Generation 3 at 480MHz. There were no errors in 30 minutes at 1280x720, with 31GB copied meanwhile, nor in the same test on a Generation 2 with an earlier build of this version. On the Generation 3 the memory was right up to a clock of 132MHz and failed at 136MHz, just as with the slower timing. It is used at 120MHz. Another Generation 3 had a short test, 8MB filled, copied and compared for 50 seconds, without an error, besides the conformance suite.

**The slipping picture** was measured on the same Generation 3 at 1280x720 in 16-bit colour with a PAGE COPY running. Before the change 266 of the 270 lines looked at were out of place, and after it none of 1,977. With the processor copying as well, none of 1,961 were. MODE 1,32, MODE 9,16 and MODE 16,8 were also steady.

**OPEN "LPT1:"** passed the 18 checks of `apps/printer/test/lpt_test.bas` on a Generation 1, a Generation 2 and a Generation 3 with this firmware. They cover the listings, the options, the errors and a missing printer.app. On the Generation 3 an earlier build, which kept the text in a file of another name, was also tried at the prompt, with Ctrl-C, with an error while it was open, and with a printer that refused, broke off or was not there. On the Generation 1, CLOSE was also tried with a printer that broke the connection at the start and at the end of a job (a PC in the printer's place): it gives an error, and the text is kept.

**TrueType fonts** passed their own tests (`apps/ttf/test`) on a Generation 1 and a Generation 3, in every colour depth that each has, before the last changes were added. With this firmware the two main ones were run in 8-bit colour on those two and on a Generation 2, all 85 checks right on each. Four DejaVu fonts come with them. 12 of Windows' own fonts were also drawn on a PC by the same FreeType, at sizes 6 to 64, to look for errors in memory: there were none.

**LOAD CONTEXT in a loop** has a module of its own in the suite, `context`, which 8.00.00RC7's code fails.

**HELP** was tried on a Generation 3: each of its 1,236 different names was looked up, and gave the entry that the manual has.

**The editor:** 25 of the 26 scripts of `tests/editor` pass on a Generation 1, a Generation 2 and a Generation 3, worked from the serial console. The other needs a USB drive and was not run. A key sequence for each of the editor's faults above is among them.

**printer.app** has printed on paper from a Colour Maximite 2 only on an Epson Stylus Photo PX720WD. People on the Back Shed forum have printed with it on an Epson ET-7700, an Epson XP-3100, an HP Color LaserJet Pro M252n (by AirPrint and by PCL), an HP ENVY 6400, a Canon PIXMA TS8351a and a Lexmark C431adw: as far as they have said, from a PicoMite, whose printer.app is made from the same source. On a Generation 1, 11 jobs for AirPrint, PCL, LPR and Epson printers were the same as those made on a PC, but for the time in their headings. The end of an AirPrint job was tried on the Generation 1 with a PC in the printer's place, which ended its answers in eight different ways: every job arrived whole.

**The ZX81** was run on a Generation 3, worked from the serial console: BASIC, the menus, LOAD and SAVE, a snapshot, the ZX80, 1KB, 16KB and 48KB of memory, Chroma's colours and the ZonX's sound. It had about 75% of its time to spare. On a Generation 1 it ran a small BASIC program, loaded in several ways, and on a Generation 2 one typed in, both at full speed with 70% or more to spare.

**The Game Boy** was run on a Generation 1, a Generation 2 and a Generation 3, worked from the serial console: two Game Boy games and two Game Boy Color games, the menu, the sizes, saved games and saved states. Each game ran at full speed, 59.7 pictures a second, with every one shown and no gaps in the sound by the program's own count. A Generation 1 had 43% or more of its time to spare, and the other two more than half.

**The programs changed on 27 December:** the Atari ST's correction was tried on a Generation 3. ScummVM's was tried on a PicoMite, whose ScummVM is the same, and not on a Colour Maximite 2.

## Known problems

New with this version:

- **The new memory timing and the display's priority have been run on few boards,** and not on a Generation 3 whose processor runs at 400MHz. If yours restarts, stops, or shows wrong pixels where 8.00.00RC7 did not, please report it, with the start-up message, and go back to 8.00.00RC7.
- **The picture can still slip on a Generation 1** while pages are copied, in 1280x720 and 1024x768 in 16-bit colour and in 800x600 in 12-bit colour. The same cure was tried there. It works in the first two, but in the third copies fall to about a third of their speed and a line still slips now and then, so a Generation 1 is left as it was.
- **A printer that is switched off, or loses its network, at the very end of a job** on port 9100 (-a with a plain address) is not noticed: CLOSE and printer.app say nothing is wrong, though the last part, or the whole of a very short PCL job, may not have been printed. AirPrint and LPR jobs are answered by the printer.
- **A progressive JPEG,** as many pictures from the web are, has to be held whole, so a large one is refused with "there is not enough memory for it". Save it again as an ordinary JPEG.
- **An Epson that prints both sides on separate sheets** may need "-p escp2", which prints text only. The PX720WD does.
- **The ZX81 emulator** has had only a short trial on a Generation 1 and a Generation 2, and none with a USB keyboard or a gamepad on a Colour Maximite 2. A smooth scroll is slightly uneven, as the ZX81 makes 50 pictures a second and the display shows more.
- **The Game Boy emulator** has not been tried on a Colour Maximite 2 with a USB keyboard or a gamepad.

As in 8.00.00RC7:

- **A Generation 3 that does not find the module on its board** as it starts says "No module on this board: OPTION RADIO NONE" and saves that. If the module is there and only missed one start, OPTION RADIO WEB turns it on again, or OPTION WIFI with a network.
- **PLAY TTS on a Generation 1 needs OPTION COMPILE OFF,** which is the default. With it ON the compiler has 1MB of the memory, and PLAY TTS stops with "A:/tts/tts.mod needs 3072 KB of the heap". The SQL command's module does not fit beside it either way.
- **The USB Wi-Fi adapter** has been restarted by its own watchdog, but not pulled out and put back while in use. A static address (OPTION WIFI with an IP address) has not been tried with it, nor WEB TLS CA with a large bundle such as cacert.pem.
- **WEB TCP CLIENT STREAM** overwrites the oldest data that the program has not read when its buffer is full, and the network does not wait for the program. With the module of a Generation 3 at full speed, a 64KB buffer lost data on downloads of 2MB, and a 512KB buffer did not. This is as it has always been, and as on the PicoMite.
- **The USB Bluetooth dongle** has been tried only on a Generation 2 and a Generation 3, and only with the TP-Link UB500: not with a Classic keyboard, a mouse, a game controller or a serial device.
- **The Jupiter Ace, Dragon, MSX and Acorn Electron emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial, and they have not been run on a Generation 2. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **CIRCLE with a thick line and no fill** needs memory for the whole circle, about radius x radius / 2 bytes, even if little of it is on the screen. On a Generation 1 a radius of about 2,500 or more can give "Not enough memory".
- **After OPTION DISK LOAD's restart the WiFi sometimes did not join** with 8.00.00RC5. Since 8.00.00RC6 a join that fails is tried again by itself, but the cause was not found.
- **The WiFi can stop until a restart** (seen with earlier versions; whether joining again by itself, new in this one, cures it is not known). The network goes dead, though MM.INFO(IP ADDRESS) still gives the address, and a restart (CPU RESTART) brings it back. It happened twice with the plug-in module of one Generation 2 on 11 December, each time after the test bench's USB power had been tripped, and once on 26 December with a Generation 3 V1.2's own module, during the conformance suite. The cause was not found.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides. Some of the picture tore while a page loaded with 8.00.00RC7. The change to the display may have helped with that, but it has not been looked at again.
- **roms.bas and the Acorn Electron:** the site its ROMs come from (elkulator.acornelectron.co.uk) did not answer on 26 December 2026. If roms.bas cannot fetch them, try again another day.
- **Hexen** has been played only in its demo version.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms. Loading and saving pictures and copying files do not do this since 8.00.00RC7. SPRITE LOADBMP did a little with 8.00.00RC6, and has not been timed again.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

## The manuals

- **The User Manual:** OPEN "LPT1:" in the command listing, with a new section, Printing, in the chapter Program and Data Storage, and #nbr for the listings and MEMORY. LOAD FONT, FONT, FONT CLOSE, TEXT and MM.INFO(TEXT WIDTH) and (TEXT FIT) for TrueType fonts, with a new section in the chapter Graphics Functions. LOAD CONTEXT in a loop. A WiFi network that is lost and joined again. The lists of the programs that come with the firmware (the Introduction, Loadable Programs and Appendix O) have the ZX81 and Game Boy emulators and sql.app, and the Introduction has PLAY TTS, OPEN "LPT1:", NN and GIT. BLIT RESIZE, BLUETOOTH TEST and LS, which were missing, are in the command listing.
- **The App User Guide:** five new chapters: The Game Boy Emulator, The Sinclair ZX81 and ZX80 Emulator, Printing, TrueType Fonts, which says how to add fonts from your PC for your own use, and SQL Databases, with the program sql.app. Their licences are in Appendix A.
- **printer.app** also has a guide of its own, printer_guide.md, in its folder in the programs zip.
- **Colour Maximite 2 Loadable Programs and Colour Maximite 2 C Compiler:** the new version and the programs zip's new name only.
- **The Stepper reference** has what changed in STEPPER AXIS, POSITION, CLEAR and RESET, and in G90, G92 and G28.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and The Maximite Orchestra's manual** are unchanged.

## Licences

The firmware's own licence (LICENSE) is unchanged, and no third-party component has been added to the firmware. In the programs zip, picozx81 is under the GNU GPL version 2 or later. pico-gameboy, with Peanut-GB and minigb_apu in it, is under the MIT licence. printer.app uses the DejaVu fonts, libpng and zlib, each under its own free licence, and is based in part on the work of the Independent JPEG Group. ttf.mod uses FreeType, under the FreeType licence, and the ttf folder has four DejaVu fonts.
