# Colour Maximite 2: MMBasic 8.00 release notes

*The notes of every 8.00 beta and release candidate, newest first. 8.00.00b1's are compared with 7.00.00RC6, the last release of version 7; each later one's with the one released before it. Made by tools/v8notes.py from docs/Release_Notes_8.00.00*.md.*

## 8.00.00RC8 (31 December 2026)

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

### Before you update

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

### What is new

#### OPEN "LPT1:": printing from a BASIC program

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

#### TrueType fonts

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

#### Listings to a file or the printer

LIST OPTIONS, LIST VARIABLES, LIST COLLISIONS, LIST PAGES, LIST TYPE, LIST COMMANDS, LIST FUNCTIONS and MEMORY take a file number, as LIST PINS #n and OPTION LIST #n did already:

```
OPEN "A:/vars.txt" FOR OUTPUT AS #1
LIST VARIABLES #1
MEMORY #1
CLOSE #1
```

The number can be a file's, a serial port's or LPT1:'s. LIST COMMANDS and LIST FUNCTIONS are then in four columns, whatever the video mode.

#### HELP

The help built into MMBasic is now made from the User Manual, so it has every command, function, option and read only variable, about 1,330 entries where there were 768. It was a list typed by hand, and many were never in it: CHAIN, LIBRARY, FLASH, RAM, TILEMAP, REDIM, TRIM$, BASE$, PLAY MIDI, and the CAN and GAMEPAD commands among them. ZMODEM could not be shown at all. For commands with a manual of their own (the GUI controls, DRAW3D, STEPPER, STRUCT and TILEMAP) it has the name, but not all of the parts.

HELP is typed as before. In the editor, F11 on a name that is a function as well as a command, such as SQL, now shows both.

Entries for things that the Colour Maximite 2 does not have, such as OPTION LCDPANEL, OPTION CONSOLE ECHO and TURTLE DRAW LINE, are gone from it. A help.txt of your own in A:/ is still used in its place.

### Faults put right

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

#### The list of known faults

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

### What behaves differently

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

### Structural changes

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

### The programs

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

#### printer.app

```
RUN "A:/printer/printer.app", "listing.bas"
RUN "A:/printer/printer.app", "photo.jpg"
```

Tell it once what your printer is, and it is kept:

- **An Epson inkjet that takes ESC/P-R:** "-a 192.168.1.20"
- **Any make with AirPrint or IPP Everywhere,** as most sold since about 2012 have: "-a ipp:192.168.1.20"
- **A laser printer that takes PCL 5e,** as most that say PCL 6 do: "-p pcl -a 192.168.1.20". It prints in black only.

It prints on A4 or US letter paper, and on both sides if the printer can turn the paper over. LPR, and older LaserJets, are in the guide. A printer that is connected only by USB, that takes only encrypted connections, or that works only with its maker's own Windows driver cannot be used.

#### The ZX81 and ZX80

It runs at the ZX81's own speed, with 1 to 48KB of memory, high resolution graphics, the ZonX and QuickSilva sound boards, Chroma's colours, LOAD and SAVE to the SD card, and snapshots. F5 shows the ZX81's keyboard, F2 lists your programs, and F8 and then Enter leaves. If you have tried a test version from the forum: since the first one, F2's list moves one file for each press of an arrow.

#### The Game Boy

It plays .gb, .gbc and .sgb files, or a .zip with one of them in it, at the Game Boy's own speed and with its sound. A Game Boy game can have the colours that a Game Boy Color gave it, or others. It has eight saved states for each game, fast forward and Game Genie codes, and keeps a cartridge's saved game in a .sav file. Copy your games to A:/gameboy, or try the free ones at https://hh.gbdev.io. Esc shows its menu, and F12 leaves.

### Tested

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

### Known problems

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

### The manuals

- **The User Manual:** OPEN "LPT1:" in the command listing, with a new section, Printing, in the chapter Program and Data Storage, and #nbr for the listings and MEMORY. LOAD FONT, FONT, FONT CLOSE, TEXT and MM.INFO(TEXT WIDTH) and (TEXT FIT) for TrueType fonts, with a new section in the chapter Graphics Functions. LOAD CONTEXT in a loop. A WiFi network that is lost and joined again. The lists of the programs that come with the firmware (the Introduction, Loadable Programs and Appendix O) have the ZX81 and Game Boy emulators and sql.app, and the Introduction has PLAY TTS, OPEN "LPT1:", NN and GIT. BLIT RESIZE, BLUETOOTH TEST and LS, which were missing, are in the command listing.
- **The App User Guide:** five new chapters: The Game Boy Emulator, The Sinclair ZX81 and ZX80 Emulator, Printing, TrueType Fonts, which says how to add fonts from your PC for your own use, and SQL Databases, with the program sql.app. Their licences are in Appendix A.
- **printer.app** also has a guide of its own, printer_guide.md, in its folder in the programs zip.
- **Colour Maximite 2 Loadable Programs and Colour Maximite 2 C Compiler:** the new version and the programs zip's new name only.
- **The Stepper reference** has what changed in STEPPER AXIS, POSITION, CLEAR and RESET, and in G90, G92 and G28.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and The Maximite Orchestra's manual** are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged, and no third-party component has been added to the firmware. In the programs zip, picozx81 is under the GNU GPL version 2 or later. pico-gameboy, with Peanut-GB and minigb_apu in it, is under the MIT licence. printer.app uses the DejaVu fonts, libpng and zlib, each under its own free licence, and is based in part on the work of the Independent JPEG Group. ttf.mod uses FreeType, under the FreeType licence, and the ttf folder has four DejaVu fonts.

## 8.00.00RC7 (26 December 2026)

*26 December 2026. Compared with 8.00.00RC6, the last version released: its firmware as replaced on 24 December at 17:00 (UK time), and its programs zip as replaced on 26 December.*

This is the seventh release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum, or as an issue at https://github.com/UKTailwind/CMM2V1.5/issues.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

**The programs zip was replaced on 27 December** for the Atari ST emulator: when you left it with F12, MMBasic's screen was slow and corrupted as you typed, until you pressed RESET. If you have the zip of 26 December, copy atarist.app from the new one, or the whole atarist folder. **It was replaced again later that day** for ScummVM: Full Throttle's pictures could be scrambled after a video, and in its motorcycle fights the riders stayed at the left of the road. Copy quest/scummvm.app too. Nothing else in the zip has changed but its README, and the firmware has not changed. The SHA-256 checksum of the zip here now begins 36de6170.

8.00.00RC7 brings:

- **PLAY TTS speaks in natural voices**, six of them in five languages, while the program goes on. Without the new files on the SD card it is SAM's voice, as before.
- **More than thirty faults put right**, most of them reported on GitHub by TomSchimana, for this firmware and the PicoMite's. Nine could write over a program's variables, restart the Colour Maximite 2 or stop it: they are listed first under Faults put right.
- **GIT PULL no longer loses a file** when only the capitals of its name have changed, or when the connection breaks. Copy the new git folder of the programs zip to the card.
- **SAVE IMAGE while sound plays** is about 100 times faster, and neither it, SAVE PNG nor COPY disturbs music any more.
- **WEB SCAN before a network is set:** a Generation 3 with its WiFi module on the board can list the networks in range from its first start, and any other board after OPTION RADIO WEB. With Bluetooth on it gives the true signal strengths.
- **The firmware's messages** are no longer drawn over a loadable program's picture, and a PicoMite program on the SD card is refused with a message that says what it is.
- **An Atari ST emulator** in the programs zip. It was added to 8.00.00RC6's zip on 26 December.

**TURTLE's ARCLEFT and ARCRIGHT now turn the way they say.** A program that was written to look right with the old directions must be changed: see What behaves differently.

### Before you update

**From 8.00.00RC6:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC6's, so the file loads as it is, and goes back to 8.00.00RC6 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC6 load: no command has been added, so no token has moved. The loadable programs' services are still version 27: the programs of 8.00.00RC6's zip run as they are.

**OPTION RADIO NONE on a Generation 3 with its module on the board:** give it again after the update if no network is set and you want the WiFi off. 8.00.00RC6 did not save whether NONE was your choice or only the default, and the default is now WEB.

**GIT:** copy the git folder of the new programs zip to the card. The two faults of GIT PULL are in its module, git.mod, and not in the firmware.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00.md, the notes of every 8.00 version): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC7 too.

**Going back to 8.00.00RC6:** write it as you wrote this one, and OPTION DISK LOAD the options file.

### What is new

#### PLAY TTS: natural voices

PLAY TTS has been the voice of SAM, the robot of 1982. With the speech module and the voices on the SD card it now speaks with SVOX PicoTTS, the voices Android phones had until 2013: British and American English, German, French, Spanish and Italian.

```
PLAY TTS "The temperature is " + STR$(t) + " degrees."
PLAY TTS VOICE "fr"
PLAY TTS FILE "A:/histoire.txt", Done
```

- **The program goes on** while the text is said. A text given while another is being said waits its turn, and each can call an interrupt when it is over.
- **The text** can be a string, a LONGSTRING or a text file. Tags in it make a pause, spell a word out, or change the speed, pitch or volume of a part.
- **PLAY TTS VOICE** sets the voice, its speed and its pitch.
- **PLAY PAUSE, RESUME, STOP and VOLUME** work as for a WAV file.
- **To install it,** copy the folder tts of the programs zip to the card as A:/tts.
- **It takes about 3.2MB of the memory for variables** once it is used, until PLAY TTS CLOSE, RUN or NEW. On a Generation 1 that is most of it, and there is room only with OPTION COMPILE OFF, which is the default.
- **Without the file A:/tts/tts.mod** PLAY TTS is SAM's, with SAM's parameters. PLAY TTS PHONETIC is always SAM's.
- **HELP PLAY TTS** lists the new forms.

#### SAVE IMAGE and SAVE PNG while sound plays

With any sound playing, SAVE IMAGE and SAVE PNG waited for the card after every row: SAVE IMAGE of an 800x600 screen took about 30 seconds instead of a third of a second, and a MOD file played at a quarter of its speed meanwhile. They no longer wait.

A MOD file, PLAY ARRAY, PLAY SAMPLE, PLAY BBC SOUND and MIDI, which play from memory, also go on while the SD card is busy, whatever is using it. A MOD played at half its speed during COPY of a large file.

#### WEB SCAN before a network is set

WEB SCAN lists the WiFi networks in range, but it worked only when OPTION WIFI had already been given a network, so it could not be used to find one. It said "WiFi radio not running", even with OPTION RADIO WEB set. The PicoMite never needed a network for it.

- **A Generation 3 with its module on the board (V1.2)** now has OPTION RADIO WEB as its default, so WEB SCAN works from the first start. OPTION RADIO NONE turns the WiFi off, and it stays off.
- **On any other board** give OPTION RADIO WEB (or BOTH) once. OPTION WIFI with a network turns the WiFi on as well, as before.
- **WEB CONNECT** can be used in the same way, with no network set by OPTION WIFI.
- **With the WiFi off** a WEB command stops with "WiFi is off (OPTION RADIO)".

#### WEB SCAN with Bluetooth on

With the module's own Bluetooth on (OPTION RADIO BOTH), about half of the signal strengths in a scan were 0. The chip shares its radio between the WiFi and Bluetooth, and now gives all of it to the WiFi while a scan runs, as on the PicoMite. A Bluetooth keyboard or other device waits for that second or so.

#### A PicoMite program on the card

The PicoMite's loadable programs and modules have the same names as the Colour Maximite 2's, and an SD card is easily moved from one to the other. RUN now says "This program is for the PicoMite, not the CMM2", and USER LOAD says the same of a module. They said "Not a loadable program" and "is not a module this firmware can load". The next PicoMite release says the same of a Colour Maximite 2 program.

#### The firmware's messages and a loadable program's picture

A message from the firmware, such as a USB device being plugged in, was printed on the screen as well as the serial console, across whatever a loadable program was showing. The Orchestra had to run OPTION CONSOLE SERIAL to keep its picture clean. While a program keeps its own messages off the screen, as the emulators and games do, the firmware's now go to the serial console only. The console is as it was when the program ends. The next PicoMite release does the same.

### Faults put right

The number after each is its issue at https://github.com/UKTailwind/CMM2V1.5/issues.

#### Those that could spoil memory, or stop or restart the Colour Maximite 2

- **MID$(s$, n) = and LMID(a%(), n) = with no length** wrote the whole of a value too long for the rest of the string, into the variable after it. They stop at the end of the string. (27)
- **EVAL** of a text of more than 253 characters wrote past the end of its memory. It stops with "String too long". The text after a CHR$(0) was lost, and at the prompt the statements after an EVAL could go wrong (PRINT EVAL(a$) : PRINT "next"). (27)
- **MATH AES128 DECRYPT and LONGSTRING AES128 DECRYPT**, CBC and CTR, restarted the Colour Maximite 2 if the input was empty. They stop with an error. (27)
- **MATH V_PRINT and M_PRINT** could restart it with very large numbers. (27)
- **An expression given where a SUB or FUNCTION wants an array** could restart it. It stops with "Expected an array". (28)
- **PLAY TTS with the voice of SAM** (without the speech module, and always with PHONETIC): a long word, such as supercalifragilisticexpialidocious, stopped the Colour Maximite 2 until it was reset. (31)
- **PLAY TTS with SAM** wrote a text of more than 10 seconds over the variables of the program. Both are now spoken to the end. (31)
- **RUN after a program that left the turtle shown** freed memory that could be the new program's. (32)
- **A FUNCTION ... AS FLOAT as the index of an array**, or as the position in MID$ and the like, was not converted: a(two()) = 9 could write to a(0). FUNCTION two!() was right. (28)

#### Files and GIT

- **GIT PULL and a name that changed only its capitals** (Readme.txt renamed README.txt on GitHub): the file was fetched and then deleted. A file changed or made on the card was overwritten without a word if GitHub's name for it had other capitals. PULL now renames the file, and treats it as any other: changed on both sides, yours is kept and GitHub's is put beside it. (24)
- **GIT PULL and GIT CLONE when the connection breaks:** the file that was arriving was left empty or cut short, and the next GIT PUSH would have sent it. The old file now stays until the new one is complete and its hash is right. (24)

#### Drawing

- **TURTLE ARCLEFT** turned right, and ARCRIGHT went backwards and turned left. Each does what its name says, forwards, and so does ARC with a negative angle, which went backwards. (32)
- **A turtle that is shown** took away part of what was drawn under it. It no longer does. It may also leave the screen, where the program stopped with "Not enough memory for -39336 bytes", and POP turns it back as well as moving it. (32)
- **BOX and RBOX with arrays and no fill given** filled every box with black. They leave the inside alone, as one box does and as the manual says. RBOX with arrays and no radius given takes 10, and not 1. (33)
- **IMAGE ROTATE** left out the last row and column, even with an angle of 0. A quarter turn lost other edge pixels too, and changed a few colours by a level. The copy is now exact at 0, 90, 180 and 270 degrees. (25)
- **CTRLVAL of a caption with ~ in it** erased only the first line of the old text. It erases every line. (32)

#### Numbers, strings and arrays

- **With OPTION BASE 1,** SORT with a start position left out the last element, and with a count of 1 sorted two; the last bytes of a LONGSTRING were refused by LONGSTRING SETBYTE and LGETBYTE; and LINPUT refused to read 0 bytes and the last byte of a full array. With OPTION BASE 0 LONGSTRING SETBYTE refused the last byte too. (29)
- **MATH ADD, SCALE, POWER, SHIFT and INTERPOLATE** evaluated their number twice, so a FUNCTION given there ran twice. MATH ADD did it with strings too, and added the text of the second time. (30, 34)
- **MATH SENSORFUSION MAHONY** turned short: 89.0 degrees for 89.8 in steps of 100 ms. **MADGWICK** lost the turn altogether while the board was exactly level. (30)
- **STR$ with places after the point, and MATH V_PRINT and M_PRINT,** showed a wrong number from 2^63 (9.2E18) on: STR$(1E20, 1, 2) gave -1.00. It gives 1.00e+20. (30)

#### Input and sound

- **INPUT with an expression as its prompt** (INPUT "A" + "B", x$) printed the program's text between the first quote and the last. It prints the result, as LINE INPUT does. (25)
- **A PS/2 mouse** of which one byte was missed whole, as can happen while the Colour Maximite 2 is busy, went on out of step for the next few packets: the pointer jumped, and buttons were pressed that nobody had touched. Now only the packet with the missing byte is lost. (26)
- **PLAY OPL with a DRO file of version 0.1** took a recording made for an OPL3 as one for two OPL2 chips, and the other way round. (25)
- **PLAY MIDI, PLAY MIDIFILE and controller 121** (Reset All Controllers) sent with the pedal down: the notes the pedal was holding never ended. (25)

### What behaves differently

- **TURTLE ARCLEFT, ARCRIGHT, and ARC with a negative angle** draw another picture than before. A program that was written to look right with the old directions must be changed.
- **BOX and RBOX with arrays and no fill** no longer paint the inside black. A program that relied on that must give the fill, 0. RBOX's corners are rounder, as its default radius is 10.
- **PLAY TTS with A:/tts/tts.mod on the card** does not take SAM's speed, pitch, mouth and throat: a program that gives them stops with an error. Rename or delete tts.mod to run such a program with SAM's voice.
- **MID$(s$, n) = and LMID(a%(), n) = with no length** cut a value that is too long, where it ran over the end.
- **A Generation 3 with its module on the board and no network set** starts its WiFi. This takes 128KB of the memory for variables and makes the start about 0.8 seconds longer. OPTION RADIO NONE gives both back.
- **OPTION RADIO WEB or BOTH with no network set** now starts the WiFi on every board. It takes the 128KB, and on a Generation 1 or 2 with the plug-in module also pins 32, 33, 38 and 40 and SPI2.
- **OPTION WIFI "", ""** still turns the WiFi off, except on a Generation 3 with its module on the board. There it forgets the network and leaves the WiFi on.
- **OPTION LIST** on a Generation 3 with its module on the board shows OPTION RADIO NONE, and no longer shows OPTION RADIO WEB, as WEB is the default.
- **Loadable programs that use the network** find the WiFi on but not joined, on such a Generation 3 with no network set. curl waits 15 seconds before it says "Wi-Fi not joined".

### Structural changes

For those who build the firmware or study its source:

- **PLAY TTS** is Src/TTS.c, with a loader slot of its own (LOADER_MOD_TTS). Its module is apps/tts, whose functions are in Inc/ttsmod.h, and it is played as a loadable program's stream is (LoaderSound). apps/tts/make.py fetches PicoTTS and its voices, which are not in the repository.
- **AudioCardWait** (Src/Audio.c) is called by both SD card drivers as they wait, and refills the sounds that are made from memory.
- **The radio** starts whenever the WiFi half of OPTION RADIO is on, whether or not a network is set. RADIO_NONE_SET in Option.Radio says that NONE was given, and was not only the default.
- **HELP's newer texts** are in the network's part of the flash (.net.help), as bank 2's first part is full.
- **New golden tests** in tests/cmm2: boxarray, funindex, imgrotate, inputprompt, math30, mathadd, optbase1, pastend, samlong and turtlearc.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 27).

### The programs

CMM2_Programs_8.00.00RC7.zip is 8.00.00RC6's zip, as last replaced on 26 December, with:

- **tts** (new): the module and the six voices for PLAY TTS, and tts.app, a program that says what you type, reads a text file out, or writes the speech to a WAV file.
- **git:** a new git.mod, which GIT PULL's two corrections are in.
- **atarist:** a new atarist.app (27 December). The emulator left the memory of MMBasic's screen cached when it ended, so what was drawn at the prompt reached the display late and in pieces until a reset. The emulator in 8.00.00RC6's zip of 26 December has the same fault. It was found on a Generation 2 and a Generation 3 by a user, and the correction was tried on a Generation 3.
- **quest:** a new scummvm.app (27 December). Once Full Throttle had played a video, the scene after it could be scrambled, as the car park is at the end of the opening, and in the motorcycle fights both riders stayed at the left of the road, whichever way they were steered. 8.00.00RC6's zip and earlier ones have the same fault. It was found by a user on the PicoMite, whose ScummVM is the same, and the correction was tried there and not on a Colour Maximite 2.
- **README.txt and GETTING_STARTED.txt** for this version.

If your copy of 8.00.00RC6's zip is from before 26 December, these are new to you as well:

- **atarist:** an Atari ST with its sound, at its own speed, for the Generation 2 and the Generation 3. Its colour screen is 720 x 576 at 50 Hz, with the ST's border, so games made for 50 Hz move smoothly; -60 shows it in 640 x 480 at 60 Hz. It has 1 MB, or 512 KB, 2 MB or 4 MB. It reads .st, .msa, .stx, .dim and .img disks, and a folder of the SD card can be its hard disk. EmuTOS, a free operating system for the ST, comes with it. Atari's own TOS and the ST's software do not: the App User Guide says which TOS to use, and where to look for them.
- **amiga:** the sky in F17 Challenge is in its right place. It was 12 pixels to the left.

The other programs have not changed.

### Tested

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) has been run with this firmware on all three generations. The network's modules (curl, GIT, TFTP and the WEB client) were included each time.

- **Generation 1** (400MHz) with a USB Wi-Fi adapter: 87 modules, 2,169 checks passed and none failed, 7 skipped.
- **Generation 2** (480MHz) with a USB Wi-Fi adapter: 87 modules, 2,171 checks passed and none failed, 5 skipped.
- **Generation 3 V1.2** with its own WiFi module: 87 modules, 2,171 checks passed and none failed, 5 skipped.

Four of the skipped checks need wires that this bench does not have, and one is the neural network module, whose pictures were not on the SD card that all three used. The other two on the Generation 1 want blocks of 1MB and 2MB at once, and it had no room for both with OPTION COMPILE ON.

On the Generation 3 the suite was run three times, and the last two gave that result. In the first the WiFi stopped part of the way through, so the four network modules failed; the others passed. See Known problems.

What follows was tried on the same Generation 3, unless it says otherwise.

**The faults on GitHub** (issues 24 to 34) were each seen on that board before the change and were gone after it, but for two: the turtle's memory at RUN, which was found by reading and did no harm that could be seen, and the sound of the DRO files and controller 121, which was checked by reading the player's state and not by ear. The new tests in tests/cmm2 make about 200 checks between them, and all pass, on the Generation 1 and the Generation 2 as well.

**The regression:** 105 of the programs in tests/cmm2, all but the 24 that change the video mode. 100 gave the answers expected of them. Three differ only in what the board reports of itself (its version, its options and its video mode), and one needs a USB flash drive. The last, locals.bas, calls itself 20 deep and runs out of stack at 17, as it does with 8.00.00RC6. All but the two chess programs were run just before the version number was raised; those two, the new tests and six others were run with the release's own file. On the Generation 2 the first 26 of the 105 were run with it as well, before the board was disconnected from the PC, and all gave the expected answers. The regression was not run on the Generation 1.

**GIT PULL** was tried with `apps/git/test/pull.bas`, which reads GitHub's replies from the card and breaks off a transfer: 20 checks, all passed. It has not been tried with GitHub itself.

**The PS/2 mouse** was moved by hand for 70 seconds, with 1 byte in 40 lost on purpose by a test build, the old rule and the new one by turns. The old one gave 388 wrong packets of 1,416, 295 of them with wrong buttons, and the new one none of 1,540. Slower mice, whose bytes are up to 2.8 ms apart, were tried in a simulation on a PC only.

**PLAY TTS** passed the 28 checks of `apps/tts/test/playtts.bas`. They cover texts in turn in two voices, the interrupts, PLAY STOP, PAUSE and RESUME, a LONGSTRING, a file, wrong parameters, and SAM with and without the module. The six voices' test sentences gave the same files on the board as on a PC. While it spoke BASIC ran at 79% of its speed and was never held up for more than 2.5 ms. The speech had no gaps beside file reads and writes, COPY, SORT, an SQL query, drawing, SAVE IMAGE, SAVE PNG, PAUSE and two busy threads. The sound was measured and not judged by ear, and it has not been tried over HDMI or Bluetooth. On the Generation 1, with OPTION COMPILE OFF, it passed 26 checks: the other two use the SQL module, which does not fit beside it there. BASIC ran at 74% of its speed. On the Generation 2 it passed all 28, and BASIC ran at 78%.

**SAM** was also run on a PC with 3,017 texts: 924 hung it and 282 crashed it before the change, and none after. Those that were right before gave the same samples.

**SAVE IMAGE and SAVE PNG with sound** were run again and again while a WAV, MP3, FLAC and MOD file, a tone and PLAY TTS played. SAVE IMAGE was tried in 8 and 16-bit colour, SAVE PNG in 8-bit (and in 16-bit with PLAY TTS alone). The sounds kept their speed, and each picture was the same as one saved in silence. A MOD file kept its speed during COPY as well, and the copy was right. The board's card is on SPI. The same change for a card on SDIO has not been tried.

**WEB SCAN with no network set** was tried on a Generation 3 V1.2: from the first start, after a restart, into an array, with OPTION RADIO NONE, WEB, BLUETOOTH and BOTH, and after OPTION WIFI "", "". With the USB Wi-Fi adapter WEB SCAN has been tried only with a network set, on the Generation 1 and the Generation 2.

**WEB SCAN with Bluetooth on** was run eight times on that board before the change and eight times after: 12 of 22 signal strengths were 0 before, and none of 25 after. The radio went back to being shared after a scan, after Ctrl-C in the middle of one, and after one stopped by "Array too small". Not tried: a Bluetooth device in use during a scan, and a scan stopped by another thread of the program.

**The PicoMite's programs** orchestra.app and zip.app, and its module nn.mod, were refused with the new message.

**The firmware's messages during a loadable program** were tried on a PC, with every setting of OPTION CONSOLE, and not on a board.

### Known problems

- **A Generation 3 that does not find the module on its board** as it starts says "No module on this board: OPTION RADIO NONE" and saves that. If the module is there and only missed one start, OPTION RADIO WEB turns it on again, or OPTION WIFI with a network.
- **PLAY TTS on a Generation 1 needs OPTION COMPILE OFF,** which is the default. With it ON the compiler has 1MB of the memory, and PLAY TTS stops with "A:/tts/tts.mod needs 3072 KB of the heap". The SQL command's module does not fit beside it either way.
- **The USB Wi-Fi adapter** has been restarted by its own watchdog, but not pulled out and put back while in use. A static address (OPTION WIFI with an IP address) has not been tried with it, nor WEB TLS CA with a large bundle such as cacert.pem.
- **WEB TCP CLIENT STREAM** overwrites the oldest data that the program has not read when its buffer is full, and the network does not wait for the program. With the module of a Generation 3 at full speed, a 64KB buffer lost data on downloads of 2MB, and a 512KB buffer did not. This is as it has always been, and as on the PicoMite.
- **The USB Bluetooth dongle** has been tried only on a Generation 2 and a Generation 3, and only with the TP-Link UB500: not with a Classic keyboard, a mouse, a game controller or a serial device.
- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial, and they have not been run on a Generation 2. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes did not join** with 8.00.00RC5. Since 8.00.00RC6 a join that fails is tried again by itself, but the cause was not found.
- **The WiFi can stop until a restart.** The network goes dead, though MM.INFO(IP ADDRESS) still gives the address, and a restart (CPU RESTART) brings it back. It happened twice with the plug-in module of one Generation 2 on 11 December, each time after the test bench's USB power had been tripped, and programs ran more slowly too. It happened once on 26 December with a Generation 3 V1.2's own module, during the conformance suite: WEB SCAN then found no networks, and MM.INFO(TCPIP STATUS) still said 3. The cause was not found. It did not happen again in two more complete runs.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **roms.bas and the Acorn Electron:** the site its ROMs come from (elkulator.acornelectron.co.uk) did not answer on 26 December 2026. If roms.bas cannot fetch them, try again another day. The other sites it uses answered.
- **Hexen** has been played only in its demo version.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms. Loading and saving pictures and copying files no longer do this. SPRITE LOADBMP did a little with 8.00.00RC6, and has not been timed again.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual:** PLAY TTS in the command listing, and a section Speech in the chapter Sound Output. WEB SCAN before a network is set (Finding the WiFi Networks, in the chapter WiFi and Internet Functions), OPTION RADIO's default on a Generation 3, OPTION WIFI "", "", what the WiFi takes when it is on, and WEB SCAN with Bluetooth on. What GIT PULL does with a name whose capitals have changed. The lists of the programs that come with the firmware (the Introduction, Loadable Programs and Appendix O) have the Atari ST emulator and the speech program and module.
- **The App User Guide:** a new chapter, Text to Speech. The one on the Atari ST came with 8.00.00RC6's zip of 26 December.
- **The App User Guide and Colour Maximite 2 Loadable Programs:** the message for a PicoMite program or module, and in the second con_screen, which keeps the firmware's messages off the screen too.
- **Colour Maximite 2 C Compiler:** the programs zip's new name only.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide, the Stepper reference and The Maximite Orchestra's manual** are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged, and no third-party component has been added to the firmware. In the programs zip, PicoTTS and its voices are under the Apache License 2.0 (SVOX AG).

## 8.00.00RC6 (24 December 2026)

*24 December 2026. Compared with 8.00.00RC5, the last version released (its programs zip as replaced on 22 December).*

This is the sixth release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

**The firmware has been replaced twice, on 24 December,** and all three files say 8.00.00RC6. If you downloaded CMM2_MMBasic_8.00.00RC6.bin before 17:15 (UK time) on that day, download it again. The SHA-256 checksum of the file here now begins 7739e81e.

- **The second** (from 13:13, 313853cc) stopped a picture opened from the file manager closing again at once, as it did in the first (aa720b9d).
- **The third** (from 17:00, 7739e81e) keeps music playing while a picture loads, has a new LOAD GIF, and opens GIF files from the file manager. The User Manual was replaced with it.

**The programs zip and the App User Guide were replaced on 26 December.** The zip has a new program, an Atari ST emulator for the Generation 2 and the Generation 3, and a correction to the Amiga emulator (see The programs). **They were replaced again that afternoon:** the Atari ST is now shown at 50 Hz, and can have up to 4 MB, so if you took the zip that morning, download it again. The firmware has not changed since 24 December.

8.00.00RC6 brings:

- **A start-up that does not wait for the WiFi.** The command prompt, or the program that OPTION AUTORUN starts, is there at once, and the network is joined in the background for as long as it takes. If a program of yours restarts the Colour Maximite 2 when it has no address, read Before you update.
- **Secure connections that open several times faster** with the WiFi module: about half a second or less, where they took three seconds.
- **FIELD$ splits words:** a space can be a delimiter.
- **The file manager asks before it replaces a file,** and comes back to the file it was on.
- **Pictures:** music goes on while one loads. LOAD GIF has a new decoder, which a damaged file does not hang, and the file manager opens GIF files, animations included.
- **Fixes:** a crash with a USB Wi-Fi adapter, a Bluetooth dongle and OPTION RADIO BOTH; long lines that overran the memory when they were listed; WEB SCAN beside a Bluetooth dongle; INPUT$, PULSIN and SPRITE( with a function among their arguments.
- **The internet radio** starts with a station playing, joins a station again when it drops, and dims its screen.

### Before you update

**From 8.00.00RC5:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC5's, so the file loads as it is, and goes back to 8.00.00RC5 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC5 load: no command has been added, so no token has moved. The loadable programs' services are still version 27: the programs of 8.00.00RC5's zip run as they are.

**Take a CPU RESTART loop out of a program that starts by itself.** The User Manual used to suggest this for a program started by OPTION AUTORUN:

```
TIMER = 0
DO WHILE MM.INFO(IP ADDRESS) = "0.0.0.0"
  IF TIMER > 10000 THEN CPU RESTART
LOOP
```

Every restart now begins the joining again, so with a weak signal the network might never be joined. A program needs nothing in its place: see A start-up that does not wait for the WiFi.

**The USB Wi-Fi adapter's firmware is version 0.6.** With 0.5, a scan that a join had cut off stopped every later one, so WEB SCAN listed nothing until the adapter was unplugged. Load 0.6 on an adapter that you have already: hold down its BOOTSEL button while plugging it into a PC, and copy usbwifi_adapter_picow_v0.6.uf2 (a Pico W) or usbwifi_adapter_pico2w_v0.6.uf2 (a Pico 2 W) to the drive that appears.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00.md, the notes of every 8.00 version): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC6 too.

**Going back to 8.00.00RC5:** write it as you wrote this one, and OPTION DISK LOAD the options file.

### What is new

#### A start-up that does not wait for the WiFi

With OPTION WIFI set, the start-up used to wait for the network before it gave the prompt or started a program. Now it starts the joining and goes on.

- **At the prompt** "WiFi connected" and the address are printed when the network has been joined. After 30 seconds without it "WiFi not connected yet: still trying" is printed, and the joining goes on for as long as it takes. If the router refuses the password three times running, "WiFi not connected: wrong password" is printed and the joining stops until OPTION WIFI or WEB CONNECT.
- **A program started by OPTION AUTORUN** starts at once. Its first WEB command, or the first time it uses MM.INFO(IP ADDRESS), MM.INFO(WIFI STATUS) or MM.INFO(TCPIP STATUS), waits until the network has been joined or 30 seconds have passed since the start. Ctrl-C ends the wait. After that a WEB command that needs the network stops with "WIFI not connected" while the joining goes on. Nothing about the WiFi is printed into a program's output.
- **To wait for as long as it takes,** use DO WHILE MM.INFO(TCPIP STATUS) <> 3 : PAUSE 1000 : LOOP.
- **Loadable programs** (curl, the internet radio, the web browser) wait in the same way the first time they use the network.
- **The TCP, Telnet, TFTP and UDP servers** start when the network has been joined.
- **The clock,** with OPTION TIMEZONE set, is set by the time server when the network has been joined. A program started by OPTION AUTORUN is held for that only if the clock had lost its time.
- **WEB CONNECT** waits up to 30 seconds and says how it went. If there is no connection by then the joining goes on in the background.

#### FIELD$ splits words

A space can now be one of FIELD$'s delimiters. The fields are then words: a run of spaces is one delimiter, spaces at the start or end of the string are ignored, and spaces next to another delimiter are part of it. FIELD$("MOVE   3  4", 3, " ") is "4", and FIELD$("a, b c", 3, ", ") is "c". With no space among the delimiters the answers are as they were.

#### The file manager

- **Copy, Duplicate and Move to another drive** replaced a file of the same name without a word. They now ask: Y replaces it, N leaves it and goes on, A replaces it and the rest without asking again, and Esc stops.
- **New File (N)** emptied a file that had the name already. It now highlights the file instead, ready for F4.
- **After a program** FM comes back to the file it was on by its name, where it had gone by its place in the list: a program that added or deleted a file brought FM back with another file highlighted, and F4 after an error opened that one.
- **Pictures:** a .bmp, .jpg, .jpeg or .png file opened with Enter closed again as soon as it had loaded. It now stays until a key is pressed.
- **GIF files** open with Enter too. An animated one plays until a key is pressed.

#### LOAD GIF

LOAD GIF has a new decoder, libnsgif, which the web browser program uses too.

- **A damaged file, or one cut short,** could hang the Colour Maximite 2 until it was switched off. As much of the picture as the file has is now drawn, or LOAD GIF stops with "Invalid GIF file".
- **GIF87a files** load. Only GIF89a files did.
- **It is quicker:** a 640 by 480 picture took 105 ms, where it had taken 303.
- **An animation** is read into memory whole, so it does not keep a file open or read the SD card while it plays.

#### WEB SCAN

- **Each access point has its own line,** by its MAC address. A network with a repeater showed only whichever of the two answered first, and all the networks that hide their names showed as one.
- **It waits for the scan to finish,** for up to five seconds, where it listened for half a second. With a USB Bluetooth dongle beside a USB Wi-Fi adapter it often listed nothing.
- **It stops a sound playing through a Bluetooth speaker** first. The next sound starts the speaker's stream again.

#### Fixes

- **A crash with no WiFi module and Bluetooth on:** on a board with OPTION RADIO BOTH, a USB Wi-Fi adapter and a USB Bluetooth dongle, a program with a large array could write over Bluetooth's memory, and the Colour Maximite 2 crashed or lost Bluetooth until a restart. With OPTION RADIO's Bluetooth half on, its 64KB is now kept from the start whether a module is there or not. OPTION RADIO WEB gives it back when there is no dongle.
- **RUN with a Bluetooth speaker playing** stops the sound and the speaker's stream, as it stops everything else.
- **Music while pictures load:** the sound's buffers were not refilled while the SD card was read, so MOD music stuttered during LOAD PNG and LOAD BMP, and in a program that opened files often. On a Generation 3 a MOD file kept 79% of its speed during LOAD PNG, 29% during LOAD BMP and 3% while files were opened and closed; it now keeps 99% or more in all three.
- **Long lines:** a program line is held in a short form, and listing it writes ? as Print and adds spaces, so a line that fitted when it was typed could be more than 255 characters when it was listed, and was written past the end of its memory. LIST FLASH, FLASH LIST, RAM LIST, LIBRARY LIST, LIBRARY SAVE and OPTION PROFILING's listings were affected; plain LIST was not. Such a line is now listed in a short form, with ? for Print and without the spaces that are not needed, which is the same line.
- **INPUT$ and PULSIN** with a function among their arguments could stop with "Internal fault 3(sorry)", and **SPRITE(B** and **SPRITE(ST** then gave the wrong answer.
- **FIELD$** with an opening quote as the string's last character returned one character too many.
- **Bluetooth messages:** with OPTION RADIO's Bluetooth on but no radio running, BLUETOOTH and OPTION AUDIO BLUETOOTH say "Bluetooth not available", where they said that it was off.
- **BLUETOOTH FORGET** ends a connection to the speaker that is being made before it deletes the pairing.
- **A Bluetooth speaker through a USB dongle** lost up to three seconds of sound each time a secure connection was opened, and while a WEB command waited. It is now kept supplied.
- **After a restart, a USB Wi-Fi adapter's old connection** is not taken for the new one. It had said "Connected" at once, and then nothing answered for about three seconds.

### What behaves differently

- **The start-up's messages:** "WiFi connected" and the address, after the prompt, take the place of "Connected" and the address before it. A program on a PC that waits for the old line needs changing. WEB CONNECT still says "Connected".
- **A program that has started by itself** may be running before the network is joined, as above.
- **FIELD$ with a space among its delimiters** gives other answers than before wherever two delimiters are side by side. The manual had said that a space could not be used.
- **WEB SCAN** can list a network more than once.
- **FM** asks a question where it asked none.
- **LOAD GIF** needs memory for the whole file and 4 bytes for each pixel of the picture (8 for some animations). An animation keeps it until it is stopped.
- **A GIF's delay of less than 20 ms** between two pictures is taken as 100 ms, as web browsers do.
- **Secure connections with the module** support the curves that web servers use: P-256, P-384, P-521 and X25519. The 192 and 224 bit curves, secp256k1 and the Brainpool curves are no longer there. (The USB Wi-Fi adapter makes its own secure connections and has not changed.)

### Structural changes

For those who build the firmware or study its source:

- **The joining** is a state machine polled with the network (Src/net/picomite/WiFi.c), the PicoMite's. WifiJoinWait is the wait that the WEB commands, MM.INFO and the loadable programs' services share.
- **mbedTLS** is built with the NIST curves' own reduction and the big numbers' multiply in assembler (Inc/net/mbedtls_config.h).
- **NetYield,** the network commands' wait, polls Bluetooth too, once a millisecond at most. The acknowledgements sent through the USB Wi-Fi adapter no longer wait for it.
- **LOAD GIF** is Src/Gif.c, with libnsgif in Middlewares/Third_Party/libnsgif; gifdec.c is gone. tests/host/gif_host.c runs it on a PC.
- **routinechecks(0),** which the SD card's driver calls, leaves the rest of the checks due, where it had marked them all as done.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 27).

### The programs

CMM2_Programs_8.00.00RC6.zip is 8.00.00RC5's zip, as last replaced on 22 December, with:

- **atarist** (new on 26 December): an Atari ST with its sound, at its own speed, for the Generation 2 and the Generation 3. Its colour screen is 720 x 576 at 50 Hz, with the ST's border, so games made for 50 Hz move smoothly; -60 shows it in 640 x 480 at 60 Hz. It has 1 MB, or 512 KB, 2 MB or 4 MB. It reads .st, .msa, .stx, .dim and .img disks, and a folder of the SD card can be its hard disk. EmuTOS, a free operating system for the ST, comes with it. Atari's own TOS and the ST's software do not: the App User Guide says which TOS to use, and where to look for them.
- **amiga** (26 December): the sky in F17 Challenge is in its right place. It was 12 pixels to the left.
- **radio:** -play and a station's name after the program's name starts it with that station playing, so AUTORUN.BAS can make the Colour Maximite 2 a radio. A station that drops, or goes quiet, is joined again by itself, for as long as it takes. When nobody has touched the screen or pressed a key for a minute the picture goes dim, to spare the screen, and the next key or touch brings it back.
- **README.txt** for this version.

Posted with the firmware:

- **usbwifi_adapter_picow_v0.6.uf2** and **usbwifi_adapter_pico2w_v0.6.uf2:** the USB Wi-Fi adapter's firmware, for a Pico W and a Pico 2 W.
- **usbwifi_adapter_LICENCES.txt,** and Realtek's **rtl8761bu_fw.bin** and **rtl8761bu_config.bin** for a USB Bluetooth dongle with their licence, **LICENCE.rtlwifi-firmware.txt:** as with 8.00.00RC5.

### Tested

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) was run with this firmware on all three generations, the network's modules (curl, GIT, TFTP and the WEB client) passing through each one's WiFi:

- **Generation 1** (400MHz) with a USB Wi-Fi adapter: 87 modules, 2,192 checks passed and none failed. Six checks of pins, serial ports and services that need wiring this bench does not have were skipped.
- **Generation 2** with a USB Wi-Fi adapter: 87 modules, 2,194 checks passed and none failed, 4 skipped. The neural network test failed at first, as its module on the card was not one that this firmware could load; with the right file there it passed.
- **Generation 3 V1.2** with its own module: 87 modules, 2,198 checks passed and none failed, none skipped. Two runs before it were cut short by an SD card that was not making contact, and one by a fault of the test bench's own.

These three ran the first firmware. The second, whose one difference is FM's pictures, was run on a Generation 3 with a USB Wi-Fi adapter: 87 modules, 2,194 checks passed and none failed, 4 skipped. The test of the keyword list was run again by itself, as the WiFi's messages had been printed in the middle of the list. The third, the one here now, was run on the same Generation 3 with the same result: 87 modules, 2,194 checks passed and none failed, 4 skipped. The second and third have not been run on a Generation 1 or a Generation 2.

**Pictures in FM** were tried on that Generation 3 from the serial console: seven files in BMP, JPG and PNG, from 8x8 to 1024x1024, stayed until a key was pressed, also with Enter repeating while they loaded. Two animated GIFs played until a key was pressed, also with music playing. Not tried with a USB keyboard.

**LOAD GIF** was run on a PC with 3,000 GIF files made for it, every frame compared, and about 18,000 damaged or cut short: none hung it or wrote outside its memory. On the Generation 3 it was run 480 times in a row with music playing, one file in the round cut short, and left the memory as it was.

**Music while pictures load** was timed on the Generation 3 with a MOD file, over LOAD PNG, JPG, BMP and GIF, the two SPRITE loads and the two saves. A WAV file was tried too; MP3 and FLAC files were not.

**The background joining** was tried on a Generation 2 with the USB Wi-Fi adapter: joined 10 to 12 seconds after a restart, with the prompt or OPTION AUTORUN's program there before it; WEB PING and an address asked for before the adapter was found; Ctrl-C in those waits; the TCP, Telnet, UDP and TFTP servers reached from a PC with a program running; and the radio playing 11 seconds after a restart, started by AUTORUN.BAS. A Generation 1 with the adapter gave the prompt in under 3 seconds and had joined after 11. A Generation 3 V1.2 joined with its own module 7 seconds after a restart. Not tried: a weak signal.

**Secure connections** were timed on a Generation 3 V1.2 with its own module: 0.11 to 0.46 seconds to eight web sites, where one had taken 3.17. An HTTPS download with a tone playing through a Bluetooth speaker left a longest gap of 0.44 seconds in the sound, where it had been 3.3.

**WEB SCAN, RUN and the crash** were tried on a Generation 2 with a Pico W adapter, a TP-Link UB500 and a Bluetooth speaker: ten scans, each straight after a tone, listed 3 to 6 networks; and a program with a 64KB array, a tone, ten secure connections and a 1.4MB download ran twice with the speaker playing.

**The Atari ST emulator** was run on a Generation 3 with this firmware and Atari's TOS 1.04: eleven free programs and three other disks, one of them with its copy protection, for a minute or more each. They ran at full speed, and only the SD card being read or written could break the sound for a moment. Five of them have also been run on the 50 Hz screen, and two with 2 MB or 4 MB. With EmuTOS, as it comes in the zip, its desktop and one game were tried there. **The Amiga emulator's** correction was tried on the same Generation 3, with F17 Challenge driven for 80 seconds. Neither has been run on a Generation 2.

**FIELD$** gave the answers expected of it in 52 cases. **The file manager** passed 64 checks with the SD card on a Generation 2, opened as A: and as B:. It was not tried with a USB flash drive.

**Long lines:** every BASIC line in this repository and the PicoMite's, 57,776 of them, lists as it did, checked on a PC. On a Generation 2, five lines that would list as 264 to 402 characters were listed, run, and run from the library after two LIBRARY SAVEs. The profiling listings were not tried on the board.

### Known problems

- **The USB Wi-Fi adapter** has been restarted by its own watchdog, but not pulled out and put back while in use. A static address (OPTION WIFI with an IP address) has not been tried with it, nor WEB TLS CA with a large bundle such as cacert.pem.
- **WEB TCP CLIENT STREAM** overwrites the oldest data that the program has not read when its buffer is full, and the network does not wait for the program. With the module of a Generation 3 at full speed, a 64KB buffer lost data on downloads of 2MB, and a 512KB buffer did not. This is as it has always been, and as on the PicoMite.
- **The USB Bluetooth dongle** has been tried only on a Generation 2 and a Generation 3, and only with the TP-Link UB500: not with a Classic keyboard, a mouse, a game controller or a serial device.
- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial, and they have not been run on a Generation 2. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes did not join** with 8.00.00RC5. A join that fails is now tried again by itself, but the cause was not found.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, each time after the test bench's USB power had been tripped. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly. A restart (CPU RESTART) brings it back.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen** has been played only in its demo version.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms. LOAD and SAVE of pictures no longer do this. Copying a large file still does (the music runs at about half speed), and SPRITE LOADBMP does a little.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00RC6. In the chapter WiFi and Internet Functions: the background joining, its messages, what a program needs to do, and the CPU RESTART loop taken out. FIELD$'s spaces; WEB CONNECT, WEB SCAN, OPTION WIFI and the MM.INFOs of the network; LIST FLASH's short form; FM's questions and GIF files; LOAD GIF's memory and shortest delay; what RUN and WEB SCAN do to a Bluetooth speaker; and when a program waits for the clock.
- **The App User Guide:** a chapter on the Atari ST emulator (26 December); the radio's -play, its joining again and its dim screen; starting a program at switch-on; the zip's name.
- **Colour Maximite 2 Loadable Programs:** which network services wait after a start, under The Services.
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide, the Stepper reference and The Maximite Orchestra's manual** are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged. One third-party component has been added since 8.00.00RC5: libnsgif, NetSurf's GIF decoder, under the MIT licence (Middlewares/Third_Party/libnsgif/COPYING). It takes the place of gifdec. In the programs zip, the Atari ST emulator is under the MIT licence and EmuTOS under the GNU GPL version 2.

## 8.00.00RC5 (18 December 2026)

*18 December 2026. Compared with 8.00.00RC4, the last version released (its programs zip as replaced on 17 December).*

This is the fifth release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC5 brings:

- **WiFi for a board without the module: a USB Wi-Fi adapter,** on a Generation 1 or 2, or a Generation 3 made before V1.2. A Raspberry Pi Pico W or Pico 2 W, given the adapter's firmware that is posted with this release, plugged into the USB socket. The WEB commands, GIT, TFTP, Telnet and the loadable programs' networking (curl, the internet radio, the web browser) work as they do with the module.
- **Bluetooth through a USB Bluetooth dongle,** such as the TP-Link UB500. It is a second radio, so an internet radio station plays through a Bluetooth speaker with the WiFi on, and a Colour Maximite 2 without the module has Bluetooth too.
- **Bluetooth in loadable programs.** A Bluetooth keyboard types into them, and their sound plays through a Bluetooth speaker.
- **WEB TFTP GET and PUT,** a TFTP client, the PicoMite's.
- **Fixes:** FM's M moves the marked files; a Bluetooth speaker that has forgotten its pairing can be paired again; two faults in the USB host; a Generation 1 whose crystal does not start; the SD card on SDIO.

The PicoMite's source has the USB Wi-Fi adapter (its HDMIUSBWIFI build, for the Pico Computers), the USB Bluetooth dongle and the TFTP client too, for its next release: its 8.00.00RC6, of 16 December, does not have them.

### Before you update

**From 8.00.00RC4:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC4's, so the file loads as it is, and goes back to 8.00.00RC4 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC4 load: no command has been added, so no token has moved. The loadable programs' services are still version 27: the programs of 8.00.00RC4's zip run as they are.

**A paired Bluetooth speaker** that calls between the update and OPTION DISK LOAD finds the pairing gone and drops its own. The console then says "Bluetooth speaker has forgotten this pairing: use BLUETOOTH CONNECT", and BLUETOOTH CONNECT pairs it again without its pairing mode.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00.md, the notes of every 8.00 version): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC5 too.

**Going back to 8.00.00RC4:** write it as you wrote this one, and OPTION DISK LOAD the options file. There the USB Wi-Fi adapter and the USB Bluetooth dongle are not used, and WEB TFTP is an error.

CMM2_Programs_8.00.00RC5.zip holds 8.00.00RC4's programs, with the radio and the Amiga emulator updated: see The programs.

### What is new

#### The USB Wi-Fi adapter

A Generation 1 or 2 without the WiFi module, or a Generation 3 made before V1.2 (which has none on its board), can use a USB Wi-Fi adapter instead: a Raspberry Pi Pico W or Pico 2 W running the adapter's firmware. The adapter does the networking itself, the encryption of secure connections included, and the Colour Maximite 2 gives it its work over the USB. The WEB commands, options and functions are the same as with the module, and a program does not know which it has.

- **To make one,** hold down the Pico's BOOTSEL button while plugging it into a PC, and copy the adapter's firmware to the drive that appears: usbwifi_adapter_picow_v0.5.uf2 for a Pico W, usbwifi_adapter_pico2w_v0.5.uf2 for a Pico 2 W. Both are posted with this release. The same adapter works with the PicoMite's HDMIUSBWIFI build, from its next release.
- **Plug it in** to the USB socket, or to a hub with the keyboard. While it sends it can take a few hundred milliamps from the USB, so a hub with its own power supply is the safer choice. It uses none of the rear I/O connector's pins: pins 32, 33, 38 and 40 and SPI2 stay free.
- **OPTION WIFI** is set as for the module. At start-up the module is looked for first, and if one answers it is used and the adapter is left alone. Without a module the Colour Maximite 2 prints "WiFi module not found", then "WiFi on the USB adapter", and joins as usual. An adapter that is still starting is looked for again five seconds later, while the Colour Maximite 2 carries on to the prompt; if there is none then either it prints "WiFi not found". An adapter plugged in after that is used from the next start.
- **Speed:** downloads at about 450KB a second with or without encryption, on a Pico W or a Pico 2 W. A secure connection takes about half a second to open.
- **Secure connections** are made on the adapter: they, and the certificates that WEB TLS CA loads, take none of the Colour Maximite 2's memory.
- **If the adapter restarts** (it has a watchdog of its own), the Colour Maximite 2 joins the network again by itself, in about five seconds. Connections that were open are lost, and the program's next WEB command on them gives an error. The web server, Telnet and TFTP carry on. Certificates loaded by WEB TLS CA are lost too: the next secure connection stops with "Run WEB TLS CA again: the Wi-Fi adapter has started again".
- **No Bluetooth** comes from the adapter: Bluetooth needs the module or a USB Bluetooth dongle.

#### A USB Bluetooth dongle

- **The module's one radio** shares its time between the WiFi and Bluetooth, which is enough for a keyboard but not for an internet radio station played through a Bluetooth speaker. A USB Bluetooth dongle is a second radio: with one plugged in, all of the Bluetooth goes through it and the module is left to the WiFi. A Colour Maximite 2 without the module can use Bluetooth through a dongle too.
- **Plug it in** to the USB socket, or to a hub beside the keyboard: "USB Bluetooth dongle connected" is shown. No option is needed. OPTION RADIO WEB, which OPTION WIFI gives, is the best setting with one, as it leaves the module's own Bluetooth off.
- **The dongle tested** is the TP-Link UB500. It and others with Realtek's RTL8761B need two files in the folder btfw of the SD card, A:/btfw/rtl8761bu_fw.bin and A:/btfw/rtl8761bu_config.bin, which are loaded into the dongle each time it starts. They are Realtek's, from the Linux firmware collection (linux-firmware, folder rtl_bt), and are posted with this release. Without them the dongle is not used, and the message "USB Bluetooth dongle not used" names the file it needs. Other dongles that follow the Bluetooth standard need no files and should work, but have not been tried.
- **Which to buy:** one with Realtek's RTL8761B, the UB500's chip, also listed as RTL8761BU or RTL8761BUV. Other dongles with it, such as the ASUS USB-BT500 and the TP-Link TL-UB250, use the same two files and should work, but have not been tried. Leave the TP-Link UB500 Plus and Bluetooth 5.3 or 5.4 dongles alone until one has been tried: their chips are not known, and a Realtek chip of another family is not given its firmware.
- **With both:** if the module's Bluetooth is on, it is used while there is no dongle. Plugging a dongle in moves Bluetooth to it, and pulling it out moves it back. Each radio keeps its own pairings. The first line of BLUETOOTH STATUS says which is in use.
- **Memory:** Bluetooth's 64KB is taken from the memory for variables when a dongle is plugged in, if OPTION RADIO has not taken it at start-up, and kept until the next restart. If a program is using that memory then, the dongle starts when the program ends.

#### Bluetooth in loadable programs

Bluetooth now carries on while a loadable program (a .app file) runs, with the WiFi or without it. A Bluetooth keyboard types into the program, and its sound plays through the Bluetooth speaker, with OPTION AUDIO BLUETOOTH. With the module's own Bluetooth the sound goes to the speaker only while the WiFi is not connected, as the two would share one radio; with a dongle it always does. The messages that a device has connected or disconnected, and the saving of a new pairing, wait until the program ends.

#### WEB TFTP GET and PUT

```
WEB TFTP GET server$, remote$ [, local$] [, ASCII]
WEB TFTP PUT server$, local$ [, remote$] [, ASCII]
```

The Colour Maximite 2 can now be the client: it fetches a file from a TFTP server or sends one to it. server$ is an IP address or a name, on port 69. Left out, either file name is the last part of the other.

- **Binary** unless ASCII is given. With ASCII the server converts a text file's line ends: one from a Linux server arrives with CR LF and goes back with LF.
- **A GET** writes the file with ".part" added to its name and renames it only when all of it has come, so a GET that fails or is stopped leaves a file of the same name as it was.
- **A server that stops answering** is given up after about 12 seconds ("TFTP timeout"), and one that refuses says why ("TFTP server error: File not found"). Ctrl-C stops a transfer and tells the server.
- **The Colour Maximite 2's own TFTP server** is unchanged and works at the same time. OPTION TFTP OFF turns off only the server.

#### Fixes

- **FM's M** moved the file under the cursor whatever was marked; Y and DEL acted on the marked files. M now moves the marked ones too. A directory cannot go to another drive: if one is marked nothing is moved. It stops at the first file that cannot be moved and says why. The manual said that M never moves to another drive: files always could.
- **A Bluetooth speaker that had lost its pairing** with the Colour Maximite 2 (as after an update, which erases the options) could not connect again: each try timed out. The console now says so, and BLUETOOTH CONNECT pairs it again without its pairing mode.
- **The USB host:** a transfer that ended in a short packet could take the first packet of the next one with it, and the USB interrupt could meet a new transfer being set up. Both are put right. A USB serial adapter at high speed and the USB Wi-Fi adapter are what showed them.
- **A Generation 1 whose crystal does not start** (a fault of the board, not something that happens in normal use) hung at power-up with no console: the crystal's ready flag can be set by the video's edges alone. The clock is now trusted only once the PLL has locked to it. Otherwise the board starts on its internal clock and says "Warning: the 8 MHz crystal did not start, the clocks are from the HSI".
- **The SD card on SDIO:** the mount ended at the first reply lost while the card was getting ready. Four in a row are now allowed, and the mount is tried up to four times in a second.

### What behaves differently

- **A board with OPTION WIFI and no module** (a Generation 1 or 2, or a Generation 3 before V1.2) now looks for the USB Wi-Fi adapter: without one it prints "WiFi not found" about five seconds after "WiFi module not found". The network's 128KB is given back only then, where 8.00.00RC4 gave it back at once.
- **A USB Bluetooth dongle takes Bluetooth over** from the module's own while it is plugged in, and a device must be paired once with each.

### Structural changes

For those who build the firmware or study its source:

- **The USB Wi-Fi adapter:** Src/net/USBWiFi_cmm2.c is the PicoMite's net/USBWiFi.c, its stand-ins for lwIP's, mbedTLS's and the radio's calls named uw_... (Inc/net/usbwifi_names.h). Each of those calls is wrapped by the linker (62 -Wl,--wrap in CMakeLists.txt) and goes to the stand-in or the real one by WifiOnAdapter (Src/net/uw_dispatch.c), so lwIP and the network code are unchanged. WebStart (Src/net/WebMite_cmm2.c) looks for the module, then the adapter, then the adapter again from WebPoll five seconds later. The adapter's firmware is usbwifi/dongle in the PicoMite's repository (protocol 4: socket messages in CDC-NCM blocks, numbered and checked, with lwIP and mbedTLS on the adapter), with the design in usbwifi/README.md and the CMM2's port in usbwifi/CMM2_Plan.md.
- **Bluetooth:** BTController.c and USBBluetooth.c, shared with the PicoMite and copied by tools/port_bt.py, take the place of btstack_cyw43.c, btstack_hci_transport_cyw43.c and btstack_run_loop_cmm2.c. Bluetooth is polled while a loadable program runs, from its own polls and from the network's 5 ms pump (Src/net/LoaderNet.c), and a program's sound goes to the speaker through BtRing (Src/Loader.c).
- **The CYW43's firmware** is raw LZMA behind an ARM Thumb filter (tools/fwpack.py), unpacked by Src/net/unlzma.c in place of puff: 124,648 bytes, not 146,165.
- **TinyUSB's DWC2 host driver** (slave mode): a channel is armed again on RX_DATA only after a whole packet, hcd_edpt_xfer runs with the USB interrupt masked, and a bulk IN that waits is tried once a frame (hcd_dwc2_edpt_pace). Middlewares/Third_Party/tinyusb/README.md lists the changes.
- **WEB TFTP:** Src/net/picomite/MMtftpclient.c, the PicoMite's, taken by tools/port_net.py with one rule of the CMM2's own (a GET's ".part" file is named from the path with its drive, as the CMM2's drives are all FatFS).
- **The clock:** SystemClock_Config (Src/main.c) waits for PLL1 to lock to the HSE before it trusts it, and turns the PLL off if it does not.
- **Flash:** bank 1 has 1,464 bytes free (2,292 in 8.00.00RC4), bank 2's sectors 0 and 1 1,928 (2,296), .net 6,284 and .xip 18,816.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 27).

### The programs

CMM2_Programs_8.00.00RC5.zip is 8.00.00RC4's zip, as replaced on 17 December, with:

- **radio:** a podcast's episodes are listed up to the newest 100, not 20. With a USB Bluetooth dongle and OPTION AUDIO BLUETOOTH the radio plays through the Bluetooth speaker. A station with a long playlist, as the BBC's are (six hours of it), no longer holds the radio up between its frames: through a Bluetooth speaker it had played with gaps.
- **amiga:** the emulator reads .ipf disk images, the Software Preservation Society's format, which holds an original disk's own format and copy protection. They are used just as .adf files, by name or from the disk menu, once out of any .zip they came in, and are always write-protected. -slowdisk reads them at a real drive's speed, for a game that does not load otherwise. Two faults of the emulated 68000 that copy protections showed are put right.
- **wordgrinder** and **scim:** Shift with the arrow keys, pressed quickly while the screen was still being drawn, could be taken as an odd character, which WordGrinder typed over the selected text. It no longer is; nor are Shift with Delete and with F1 to F12. On a French keyboard the pound and micro keys type their characters in both programs.
- **quest:** ScummVM no longer stops at the start of Full Throttle's motorcycle race, with those copies of the game whose videos of it are not compressed. When memory is short, any of its SCUMM games now discards what it can load again and carries on, where a video or a sound that asked for memory ended it. When a game does end with an error, the error is shown on the screen for five seconds; it went only to the serial console. Later fixes of ScummVM's own are in it too, most of them for Full Throttle: scripts no longer start with stray values, the game cannot be saved while a video plays, skipping the video in which Ben starts his bike no longer skips the first fight, a mouse button no longer sticks in the rides, and the fights follow the original more closely. In Sam & Max, Day of the Tentacle and the older games, characters turn the way they did in the original.
- **README.txt** for this version.

**The zip was replaced on 22 December** with the Amiga emulator above, and three times more that day: with WordGrinder and sc-im, and then twice with ScummVM. Its other programs are the same files: if you have the zip of 18 December, only amiga, wordgrinder/wordgrinder.app, scim/scim.app and quest/scummvm.app need copying again.

Posted with the firmware:

- **usbwifi_adapter_picow_v0.5.uf2** and **usbwifi_adapter_pico2w_v0.5.uf2:** the USB Wi-Fi adapter's firmware, for a Pico W and a Pico 2 W.
- **usbwifi_adapter_LICENCES.txt:** the licences of what the adapter's firmware is built from.
- **rtl8761bu_fw.bin** and **rtl8761bu_config.bin:** Realtek's files for a USB Bluetooth dongle with an RTL8761B, such as the TP-Link UB500. Copy them to the folder btfw of the SD card (A:/btfw).
- **LICENCE.rtlwifi-firmware.txt:** Realtek's licence for those two files.

### Tested

**The released file** was written to a Generation 1, a Generation 2, a Generation 3 V1.2 and a Generation 3 V1.0 (which has no module on its board), the options kept. MM.VER gave 8.000055 on all four. The Generation 3 V1.2 joined its WiFi through its own module, the others through a USB Wi-Fi adapter: the Generation 1 and the Generation 2 a Pico W, the Generation 3 V1.0 a Pico 2 W, with its USB serial adapter, Bluetooth dongle and touch panel beside it on the same USB.

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) was then run on all four, the network's modules (curl, GIT, TFTP and the WEB client) passing through each one's WiFi:

- **Generation 1** (400MHz) with the Pico W adapter: 87 modules, 2,183 checks passed and none failed, in 11 minutes. Six checks of pins, serial ports and services that need wiring this bench does not have were skipped.
- **Generation 2** with the Pico W adapter and no module: 87 modules, 2,178 checks passed and none failed, 4 skipped, in 8.5 minutes. The saved variables' test failed the first time with "Saved VARS corrupt - memory cleared", as the board had just been updated from 7.00.00b1 and held 7.00's leftovers; run again, it passed.
- **Generation 3 V1.2** with its own module: 87 modules, 2,166 checks passed and none failed, in 12 minutes. The neural network test was skipped, as its files were not on the card.
- **Generation 3 V1.0** with the Pico 2 W adapter: 87 modules, 2,162 checks passed and none failed, 5 skipped, in 12 minutes. One check of the suite's own failed at first, as it took the board's default font to be font 1 where this board's 1024x600 default mode has another; with the test put right it passed.

**The USB Wi-Fi adapter** was tried on a Generation 1 with a Pico 2 W and on a Generation 2 with a Pico W and a Pico 2 W: HTTPS downloads at 360 to 475KB a second, every byte checked; curl.app 2,000,000 bytes exact; the internet radio on BBC Radio 3; GIT CLONE, with the certificate checked on the adapter, and a CA bundle that does not cover a site refused; the web server sending to a PC at 700 to 810KB a second; WEB SCAN, WEB NTP, WEB PING, Telnet and TFTP; the adapter restarted by its watchdog (back in five seconds); an adapter that comes after "WiFi not found"; and a module and an adapter together on a Generation 2, where the module was used.

**WEB TFTP** was tried on a Generation 1 through the adapter against a PC's server: files of 0 bytes, 512 bytes, 256KB and 1MB both ways, byte for byte; ASCII both ways; 15% of the packets lost; the errors; Ctrl-C; ON ERROR SKIP; the Colour Maximite 2's own server busy at the same time; and 40 transfers in a program with no memory lost. Between a Generation 2 (the adapter) and the Generation 3 (its module), each the other's server, every file arrived exact both ways.

**The USB Bluetooth dongle** was tried on a Generation 3 with a TP-Link UB500 on a hub and a Bluetooth speaker: BBC Radio 3 at 320kbit/s for three minutes, the radio's screen with searches and changes of station, a MOD, tones and speech, Doom for a minute, the dongle pulled out and put back, and a Bluetooth keyboard at the prompt and in a program.

**The programs zip's radio** played BBC Radio 3 (AAC at 322kbit/s) for a minute on the Generation 3 V1.0 through its Pico 2 W adapter, and quit cleanly. The zip's other programs, but for the Amiga emulator, WordGrinder, sc-im and ScummVM, are 8.00.00RC4's, unchanged, and run on the same services (version 27); they were not each started again on this firmware.

**The Amiga emulator's .ipf disks** were tried on a Generation 2 with this firmware: Arkanoid, Bubble Bobble, Lemmings (with its change of disk), Lotus Turbo Challenge 2, Test Drive and Turrican, each for a minute or more, at 50 frames a second. In all 207 frames compared, the picture was the same as the emulator's on a PC. The games were not played through. An .adf demo, Mental Hangover, showed the same picture as on a PC and ran no slower than before. Not tried: .ipf files made with the newer SPS encoder, and disks with weak bits.

**The USB host's fix** was tried on a Generation 3: a USB serial adapter looped back at 921,600 baud, 5MB both ways exact, with the Bluetooth dongle and the touch panel as before.

### Known problems

- **The USB Wi-Fi adapter** has been restarted by its own watchdog, but not pulled out and put back while in use. A static address (OPTION WIFI with an IP address) has not been tried with it, nor WEB TLS CA with a large bundle such as cacert.pem.
- **WEB TCP CLIENT STREAM** overwrites the oldest data that the program has not read when its buffer is full, and the network does not wait for the program. With the module of a Generation 3 at full speed, a 64KB buffer lost data on downloads of 2MB, and a 512KB buffer did not. This is as it has always been, and as on the PicoMite.
- **The USB Bluetooth dongle** has been tried only on a Generation 3, and only with the TP-Link UB500: not with a Classic keyboard, a mouse, a game controller or a serial device.
- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial, and they have not been run on a Generation 2. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes does not join** ("failed to connect"). WEB CONNECT, or the next restart, joins.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, each time after the test bench's USB power had been tripped. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly. A restart (CPU RESTART) brings it back.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen** has been played only in its demo version.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00RC5. New in it: The USB Wi-Fi Adapter, in the chapter WiFi and Internet Functions, and the other chapters that named only the module now name the adapter too; WEB TFTP GET and PUT, under File Transfer; A USB Bluetooth Dongle, and Bluetooth in loadable programs, in the chapter Bluetooth. In the reference, WITH THE WIFI ONLY (the WEB commands, GIT and the network's options and MM.INFOs: the module or the adapter) and WITH BLUETOOTH ONLY (the module or a dongle) take the place of WITH THE WIFI MODULE ONLY, which stays on OPTION RADIO (Appendix M).
- **The App User Guide:** the zip's name, and the radio's 100 episodes and its Bluetooth speaker through a dongle. It was replaced on 22 December (its title page says 22 December), with the Amiga emulator's .ipf disks.
- **Colour Maximite 2 Loadable Programs:** for firmware 8.00.00RC5, whose services are still version 27.
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide, the Stepper reference and The Maximite Orchestra's manual** are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged. Src/net/unlzma.c, which replaces puff, is the firmware's own code, written from the LZMA specification (Igor Pavlov, public domain). The USB Wi-Fi adapter's own code (usbwifi/dongle in the PicoMite's repository) is under MMBasic's licence, and its firmware is built with the Raspberry Pi Pico SDK (BSD 3-clause), TinyUSB (MIT), lwIP (BSD), Mbed TLS (Apache 2.0) and the CYW43 driver, whose licence lets it be used and given out with Raspberry Pi's own chips, as here; usbwifi_adapter_LICENCES.txt, posted with it, gives each licence in full. Realtek's two files for the dongle are posted as they are in the Linux firmware collection (linux-firmware), with Realtek's licence, LICENCE.rtlwifi-firmware.txt, which lets them be given out unchanged.

## 8.00.00RC4 (16 December 2026)

*16 December 2026. Compared with 8.00.00RC3, the last version released (its .bin as replaced on 13 December, and its programs zip as replaced on 15 December).*

*Updated 16 December 2026, after the release: the Acorn Atom has joined the programs zip (see The programs), with a chapter in the App User Guide. The zip, the App User Guide and these notes are replaced. The firmware and every other program are unchanged.*

*Updated 17 December 2026: The Maximite Orchestra, a band that plays your songs, has joined the programs zip, and so have a short Getting Started and roms.bas, which fetches the ROMs that some of the emulators need (see The programs). The zip, the User Manual, the App User Guide and these notes are replaced. The firmware and every other program are unchanged.*

*Updated again later on 17 December 2026: The Maximite Orchestra makes MOD files, for music in a game, and ScummVM no longer runs out of memory in Full Throttle (see The programs). The zip and these notes are replaced. The firmware and every other program are unchanged.*

This is the fourth release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC4 brings:

- **The GIT command.** It keeps a folder of the SD card in step with a repository on GitHub: clone it, see what you have changed, push your changes as a commit, and pull in changes made elsewhere. It needs the WiFi.
- **Listings to a file or a COM port.** LIST ALL, LIST PINS, FILES, OPTION LIST, LIBRARY LIST ALL and FLASH LIST take #n, as on the PicoMite.
- **Secure connections check a certificate's dates,** against the Colour Maximite 2's clock, so the clock must be right.
- **WEB TLS CA's certificates go when the memory is cleared,** and a connection is then refused until they are loaded again. It used to go on with memory that was no longer its own.
- **A WEB OPEN that fails** leaves the connection that was open as it was.
- **OPTION MILLISECONDS** is no longer saved with the options.
- **A new chapter in the User Manual, GitHub,** and one in the App User Guide.

The four emulators added to 8.00.00RC3's programs zip on 15 December, the Jupiter Ace, the Dragon 32 and 64, the MSX and the Acorn Electron, are in this release's zip too.

The PicoMite has the GIT command and the same changes to TLS too, from its V8.00.00RC6.

### Before you update

**From 8.00.00RC3:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC3's, so the file loads as it is, and goes back to 8.00.00RC3 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC3 load: GIT has been added at the end of the commands, so no token has moved. The loadable programs' services have grown to version 27: the programs of 8.00.00RC3's zip run as they are.

**A program that uses WEB TLS CA** must load the certificates itself, after RUN: see What behaves differently.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00RC4_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC4 too.

**Going back to 8.00.00RC3:** write it as you wrote this one, and OPTION DISK LOAD the options file. A program that uses GIT, or #n on one of the listings, stops with an error there.

CMM2_Programs_8.00.00RC4.zip holds 8.00.00RC3's programs, with the new git folder: see The programs.

### What is new

#### GIT: GitHub from MMBasic

```
GIT CLONE "owner/repo" [, branch$] [, folder$]
GIT STATUS
GIT PULL
GIT PUSH message$
GIT LOG [n]
GIT CLOSE
```

- **GIT CLONE** copies a repository into a new folder of the SD card. You then work in that folder as usual, with EDIT, RUN and SAVE.
- **GIT STATUS** lists the files that are new, changed or deleted since. It needs no network.
- **GIT PUSH** sends them to GitHub as one commit with your message. It is refused if the branch has moved on GitHub since: GIT PULL first.
- **GIT PULL** brings in what has changed on GitHub. A file changed in both places is kept as it is here, with GitHub's version beside it, its name ending .remote.
- **GIT LOG** lists the latest commits.
- **Line endings:** a file held with LF on GitHub is CR LF on the SD card and goes back with LF, so GitHub shows only the lines that really changed. Binary files are never altered.
- **In a program:** every GIT command works in one, and its errors are ordinary errors. MM.INFO(GIT STATUS) gives the number of files changed, and MM.INFO$(GIT BRANCH), MM.INFO$(GIT REPO) and MM.INFO$(GIT COMMIT) the branch, the repository and the commit.

To use it, copy the git folder of the programs zip to A:/git, connect to the WiFi and set the clock (WEB NTP). Anyone can clone a public repository. A private one, and GIT PUSH, need an access token from GitHub in the file A:/git/token. The User Manual's new chapter, GitHub, shows how to make one, step by step, and how to keep it safe.

GIT works with GitHub only, and with one branch in each folder. It takes 1MB of the memory for variables, from the first GIT command until GIT CLOSE, RUN, NEW or CHAIN.

#### Listings to a file or a COM port

```
LIST ALL [#nbr ,] [file$]
LIST PINS [#nbr]
FILES [#nbr ,] [fspec$] [, sort]
OPTION LIST [#nbr]
LIBRARY LIST ALL [#nbr]
FLASH LIST [#nbr ,] [n [, ALL]]
```

With #nbr each sends its listing to the file or the serial port open as that number, as PRINT #nbr does, with no pauses. LIST ALL #nbr gives each line as it is in the file, its tabs included, leaves the file open, and lets a program go on. As on the PicoMite.

#### TLS for loadable programs

Two new services, tls_ca and sock_tls (version 27), give a loadable program or a module a TLS connection by the firmware's own mbedTLS, with the server's certificate always checked. GIT uses them.

#### Fixes

- **RUN, NEW, CHAIN, EDIT and FM with certificates loaded by WEB TLS CA,** or with a TLS connection open, cleared the memory that they were still using, and the next WEB TLS CA gave it back a second time. The connection is now closed, and the certificates are let go, first.
- **MQTT on port 8883** could connect without encryption if the secure connection could not be set up for want of memory. It is now an error.
- **WEB OPEN TCP CLIENT and its three relations** closed the open connection before finding that the new one could not be made, and left a half-made client behind, so that WEB TLS CA then said "Close the TLS client connection first".
- **OPTION MILLISECONDS ON** was written to the flash by the next OPTION that saved the options, outlived a power cycle, and was never shown by OPTION LIST.

### What behaves differently

- **The clock matters to a secure connection.** A certificate is valid between two dates, and these are now checked: an expired certificate is refused, and so is a good one if the clock is wrong. Set the clock first with WEB NTP, or set OPTION TIMEZONE, with which it is set at each start. This is for connections that check the certificate, those made after WEB TLS CA and GIT's.
- **WEB TLS CA lasts until RUN, LOAD, NEW, CHAIN, EDIT or FM.** After one of them a secure connection stops with "Run WEB TLS CA again". A program that uses TLS with certificates should run WEB TLS CA itself.
- **OPTION MILLISECONDS ON** lasts until OPTION MILLISECONDS OFF or a restart. A program that needs milliseconds in TIME$ should set it itself.
- **GIT is a command:** a program with a SUB of its own called GIT must give it another name. A variable called git still works (git = 1).

### Structural changes

For those who build the firmware or study its source:

- **GIT** (cmd_git, Src/User.c) loads A:/git/git.mod into a module slot of its own, LOADER_MOD_GIT (Inc/Loader.h), as NN does its engine. It is at the end of the command table. MM.INFO(GIT ...) is answered from WebInfo (Src/net/WebMite_cmm2.c).
- **git.mod** (apps/git: gitmod.c, make.py) uses GitHub's REST API over one TLS connection. gitmod.c is the same file in the PicoMite's repository. docs/Git_Plan.md has the design.
- **Services version 27** (Inc/cmm2img.h, Src/net/LoaderNet.c): tls_ca and sock_tls. LoaderModuleForget now closes a module's sockets.
- **mbedTLS** is built with MBEDTLS_HAVE_TIME_DATE. Its time is the clock's, in UTC.
- **HeapWipe** calls picomite_tls_heap_wipe (Src/net/picomite/WiFi.c), as mbedTLS's memory is in MMBasic's heap.
- **The listings** go through OutputRedirect and ConsoleRedirect (Src/main.c). printoptions has moved to flash bank 2.
- **Option.fulltime** stays in the options, unused, so that their layout is the same.
- **Flash:** bank 1 has 2,292 bytes free (340 before), and bank 2 2,296.
- **Unchanged:** the tokens (image format 7) and the options (layout 9).

### The programs

CMM2_Programs_8.00.00RC4.zip is 8.00.00RC3's zip, as replaced on 15 December, with:

- **git** (new): git.mod, the GIT command's module, cacert.pem, the certificates GitHub is checked against, and a README. Copy the folder to A:/git. It needs this firmware.
- **README.txt** for this version.

Added on 16 December 2026, after the release:

- **atom** (new): the Acorn Atom, Acorn's first home computer, of 1980. It is Atomulator by Tom Walker and David Banks, with tapes, AtomDOS disc images, the RAM and ROM board's BBC BASIC mode, and AtoMMC, the board that gives an Atom an SD card, which here is the folder A:/atom/mmc. The Atom Software Archive and its menu run from there. No Acorn ROM comes with it: it needs ramrom.rom, and dosrom.rom for discs, and its chapter in the App User Guide says where they can be found. It is built from apps/atom of the firmware's repository, the same folder as the PicoMite's.

Added on 17 December 2026, after the release:

- **orchestra** (new): The Maximite Orchestra, which plays your songs with a band. Touch some chords, choose one of eight styles and press Play: sampled drums, bass, guitar, piano, strings and others play them, with an introduction, fills and an ending. It is worked with a USB touch screen or a mouse, takes a tune as well, and makes WAV, MIDI and MOD files. Its own manual is in its folder, and it has a chapter in the App User Guide. It is also a release of its own, orchestra, with a version for the PicoMite.
- **roms.bas** (new): run it once the Wi-Fi is set up, and it fetches the files that some of the emulators need and that cannot be in the zip: the ROMs of the Dragon, the Acorn Atom, the Acorn Electron, the TRS-80, the MSX and the Atari, the TRS-80's free system disks, and the game data of Hexen's demo. It uses curl, unzip and tar from the same zip, takes the files from the places that the App User Guide names, and says which are there and which are not. The ROMs are still copyright: it asks first whether you may have them.
- **GETTING_STARTED.txt** (new): five steps from the zip to a running program.

Replaced later on 17 December 2026:

- **orchestra** makes MOD files. MOD file... on its Song screen writes the song for PLAY MODFILE, with 32 channels, or with 16 in about half the room. It can go round and round with no ending, for a game. Its manual says how.
- **quest**: ScummVM no longer runs out of memory in Full Throttle. Its long tunes are played from the SD card as they are needed, and not loaded whole. The games have about 770 KB more memory, and the engine keeps within what there is. If a game does run out, ScummVM usually says so and ends, where it could hang. It has been run with ScummVM's demo of Full Throttle, on a Generation 1, where the old one crashed after 25 seconds, and on a Generation 3. The full game has not been tried on a Colour Maximite 2.

Every other program is the file of 8.00.00RC3's zip: none has changed. The four emulators that joined it on 15 December, ace, dragon, msx and electron, are described in 8.00.00RC3's notes.

### Tested

**The released file** was written to a Generation 1 and a Generation 3 V1.2, each in one session (erase, write and verify). MM.VER gave 8.000054 on both, and with the options loaded back OPTION LIST was the same as before.

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) was then run on both. It now tests GIT, over its secure connection to GitHub, and the #n listings:

- **Generation 1** (400MHz): 2,166 checks passed and none failed, in 4.3 minutes. The neural network test was skipped, as its files were not on the card; run afterwards with them there, its 23 checks passed.
- **Generation 3 V1.2:** 2,189 checks passed, none failed and none skipped, in 3.5 minutes.

**On a Generation 2** the suite was run on 15 December with a build of the same code, which differs from the released file only in its date and time: 2,145 passed, 1 skipped and 1 failed, as api.github.com did not answer within 30 seconds and GIT's checks stopped at the first. Run again, all 21 of them passed. The released file itself was not run there: nothing in this release touches what sets a Generation 2 apart from a Generation 3, its VGA output.

**The update from 8.00.00RC3,** on the Generation 1, done as a user does it: 8.00.00RC3 as published, with a library, a .lib file, a program in a flash slot and a 16-bit default mode, then this release written over it. After OPTION DISK LOAD the options, the library, the .lib file and the flash slot's program were all as they had been.

**Every program in the zip** was started once on the Generation 1 and the Generation 3 with the released firmware, and left again. Quake, the Amiga and the web browser need a Generation 2 or 3 and say so on a Generation 1. On the Generation 3 the Amiga went no further than asking for its Kickstart, which the card does not have.

**The Acorn Atom** (16 December) was run on the released firmware on a Generation 1, where it has about 70% of the processor to spare: Klaus Dormann's 6502 test, every video mode compared pixel for pixel with a drawing made from the 6847's rules, the assembler, tapes, a disc written and read back, AtoMMC, and five games. It has not been run on a Generation 2 or 3, nor with a USB keyboard or a gamepad. The Atom Software Archive's menu was tried on a PicoCalc, with the same program built for it.

**The Maximite Orchestra** (17 December) was run on a Generation 1 and a Generation 3, with its demonstration, every style, and the changes of style while it plays; it has not been run on a Generation 2. **roms.bas** was run on a Generation 3, where it fetched and unpacked all 25 files, and was tried with addresses that do not answer.

**Tested by hand,** on a Generation 3 V1.2, as the changes were made:

- **GIT,** with private test repositories: clone, status, a push of seven changes as one commit, a pull with changes on both sides and the merge pushed, an empty repository's first push, each kind of line ending and a binary file exact on GitHub, the errors, and Ctrl-C.
- **The certificate's dates:** GIT connects with the clock right, is refused with the year 2000 or 2040, and connects again after WEB NTP.
- **WEB TLS CA** followed by NEW four times, a secure connection open across NEW and EDIT, MQTT on port 8883 across NEW, and failed opens.
- **The #n listings,** each to a file at the prompt and in a program.

**OPTION MILLISECONDS** was tried on all three generations.

### Known problems

- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial, and they have not been run on a Generation 2. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes does not join** ("failed to connect"). WEB CONNECT, or the next restart, joins.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, each time after the test bench's USB power had been tripped. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly. A restart (CPU RESTART) brings it back.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen** has been played only in its demo version.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms.
- **Bluetooth game controllers** have not been tried with a real controller yet. **A Bluetooth keyboard** does not type into a loadable program, and a Bluetooth speaker does not play its sound.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **An I2C or Bluetooth mouse** has been checked only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00RC4. New in it: the chapter GitHub (setting up an account, a repository and an access token, the first clone, day to day, and what to do when something goes wrong); GIT and MM.INFO(GIT STATUS) in the reference; #nbr in the six listings' entries; what clears WEB TLS CA; and OPTION MILLISECONDS.
- **The App User Guide:** the chapter GitHub, and the zip's name. Since 16 December, a chapter on the Acorn Atom too, and since 17 December one on The Maximite Orchestra and a section on roms.bas.
- **The lists of programs in the User Manual** have had the Acorn Atom, The Maximite Orchestra and the GIT command's module since 17 December.
- **Colour Maximite 2 Loadable Programs:** for firmware 8.00.00RC4, with the two services of version 27.
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and the Stepper reference** are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code. git.mod is under the MIT licence, and the Acorn Atom emulator under the GNU GPL version 2. Its cacert.pem is from Mozilla's list of certificate authorities, under the Mozilla Public License 2.0. The App User Guide's Appendix A and the zip's README.txt list them.

## 8.00.00RC3 (12 December 2026)

*12 December 2026. Compared with 8.00.00RC2, the last version released.*

*Updated 13 December 2026: the release's .bin is replaced by one with the PS/2 mouse fixed, and the cursor that follows the mouse in a 12-bit mode (see Fixes), and these notes with it. Nothing else in the firmware changed. The new .bin is built from v8-dev 5061d90; the tag v8.00.00RC3 stays at the first .bin's source (5bd4395).*

*Updated 15 December 2026: four more emulators in the programs zip, the Jupiter Ace, the Dragon 32 and 64, the MSX and the Acorn Electron (see The programs), with a chapter on each in the App User Guide. The zip, the App User Guide, the User Manual and these notes are replaced. The firmware is the same file as on 13 December, and no other program has changed.*

This is the third release candidate of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC3 brings:

- **Neural networks.** Six new MATH commands, SIGMOID, TANH, SOFTMAX, V_OUTER, CONV2D and POOL, with which a BASIC program can run a neural network, and train one, at the firmware's speed.
- **The NN command** runs networks trained on a PC, up to the size of Google's MobileNet, through an engine loaded from the SD card (TinyMaix, A:/nn/nn.mod). MobileNet names one of 1,000 kinds of object in a photograph in 106 ms on a Generation 2 or 3.
- **Four more home computers** (15 December): emulators of the Jupiter Ace, the Dragon 32 and 64, the MSX and MSX2, and the Acorn Electron, in the programs zip.
- **A new nn folder in the programs zip:** draw a digit and a network says which it is, watch a network learn, and four ready-trained networks for NN.
- **A new chapter in the User Manual, Neural Networks,** and one in the App User Guide.
- **MATH CLAMP** takes any limits with floating point arrays: MATH CLAMP a(), 0, 1E300, a() stopped with "Number too large".
- **The SD card on SDIO,** four bits wide at 50 MHz, for the Generation 3 board after the V1.2. The firmware finds such a card by itself; on every other board nothing changes.
- **COPY and INPUT$ from a file are faster.**
- **A board whose 8 MHz crystal does not start** now runs, from the processor's own oscillator, and says so. It used to start with no console.

The PicoMite gets the same six MATH commands, and the nn folder's programs with nn.mod as a USER module, in its 8.00.00RC5.

### Before you update

**From 8.00.00RC2:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are of the same form as 8.00.00RC2's, so the file loads as it is, and goes back to 8.00.00RC2 as it is. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options. .lib files and flash slots saved by 8.00.00RC2 load: NN has been added at the end of the commands, so no token has moved. The loadable programs' services are unchanged (version 26): the programs of 8.00.00RC2's zip run as they are.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00RC3_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC3 too.

**Going back to 8.00.00RC2:** write it as you wrote this one, and OPTION DISK LOAD the options file. A program that uses NN or one of the six new MATH commands stops with an error there.

CMM2_Programs_8.00.00RC3.zip holds 8.00.00RC2's programs, with the new nn folder: see The programs.

### What is new

#### Neural networks

A neural network is a program that has learned to do something from examples: to name a handwritten digit, say, or what is in a photograph. The User Manual's new chapter, Neural Networks, explains how they work and how to write one in MMBasic, and the App User Guide's chapter of the same name how to use the nn folder's programs.

**In BASIC, with MATH.** A layer of a network is MATH V_MULT (the inputs times the weights), MATH C_ADD (the biases) and an activation. The new commands are the activations and what training and image networks need:

```
MATH SIGMOID in(), out()
MATH TANH in(), out()
MATH SOFTMAX in(), out()
MATH V_OUTER a(), b(), out()
MATH CONV2D in(), kernel(), out() [, stride]
MATH POOL in(), size, out() [, AVERAGE | MAX]
```

- **SIGMOID, TANH and SOFTMAX** apply the activation to every element of a floating point array of any shape. 'out()' can be 'in()', and either can be a member of an array of structures. SOFTMAX's results add up to 1, and it takes the largest element off first so that nothing overflows. ReLU, the other common activation, is MATH CLAMP in(), 0, 1E300, out().
- **V_OUTER** is the outer product, out(i, j) = a(i) * b(j), in the shape MATH V_MULT takes a layer's weights in: in training, MATH V_OUTER inputs(), errors(), change() gives the change to a layer's weights.
- **CONV2D** is two-dimensional convolution as a convolutional network does it (the kernel not turned round, no padding), and **POOL** the largest or the average of each square of 'size' by 'size'.

A 784-64-10 network that names a handwritten digit takes 7 ms in BASIC on a Generation 3.

**Networks trained on a PC: the NN command.**

```
NN OPEN file$
NN RUN in(), out()
NN RUN SCREEN x, y, w, h, out()
NN RUN PICTURE file$, out()
NN INFO w, h, c, n
NN READ file$, array() [, FLOAT | DOUBLE | BYTE [, offset]]
NN TIME ms
NN STAT
NN CLOSE
```

- **NN OPEN** loads a model (a TinyMaix INT8 .tmdl file) and, the first time, the engine, A:/nn/nn.mod from the nn folder, with as much of the heap as the model needs. NN CLOSE gives it all back, and RUN, NEW and CHAIN close it too. One model is open at a time.
- **NN RUN** gives the model its input from a floating point array, from an area of the screen or from a JPEG or PNG file, which it scales to the model's size, and puts the model's outputs in 'out()'. MATH(MAX out(), i%) then gives the answer's index in i%. Ctrl-C stops it between two layers.
- **NN INFO** gives the size of the model's input and its number of outputs, **NN READ** loads a file's numbers into an array quickly (a picture's bytes or a network's weights), **NN TIME** the time the last NN RUN took and **NN STAT** prints the model's layers.
- **A program can have its own USER module, SQL and NN** at the same time: each has a module slot of its own.

The answers are the same, to the last bit, as the same network gives on a PC. The four networks in the nn folder, on a Generation 2 or 3:

| Network | What it does | Input | NN RUN |
|---|---|---|---|
| mnist | Names a handwritten digit | 28 x 28 grey | 0.3 ms |
| cifar10 | Names one of ten kinds of thing | 32 x 32 colour | 23 ms |
| vww96 | Says whether there is a person in the picture | 96 x 96 colour | 71 ms |
| mbnet128 | MobileNet v1 (0.25): names one of 1,000 kinds of object | 128 x 128 colour | 106 ms |

A Generation 1 takes about a third longer (138 ms for mbnet128). MobileNet takes 645KB of the heap. NN RUN PICTURE of a 224 x 224 JPEG takes 247 ms with MobileNet, the network 105 ms of it.

To run a network of your own, train it with Keras (TensorFlow 2.14 or earlier), convert it to an INT8 .tflite file, and that to a .tmdl file with TinyMaix's tflite2tmdl (github.com/sipeed/TinyMaix).

#### The SD card on SDIO

The Generation 3 board after the V1.2 will have its SD card on the processor's SDMMC1, four bits wide, in place of SPI. This firmware drives it:

- **At 50 MHz in High Speed mode,** about 21MB a second read and 11.6MB a second written through the file system, measured on a test rig with the card wired to SDMMC1.
- **The firmware finds the card by itself** as it starts, from the pull-ups an SDIO board has on two of the card's lines. On every other board the card is on SPI as before.
- **Card detect and write protect** work as on SPI: the board keeps the same full-size socket.
- **OPTION SD TIMING** is ignored for a card on SDIO.
- **Reads ahead:** a read of one sector that follows the one before brings the next eight with it.

#### Faster file reads

On every board:

- **COPY** finds where the source file lies on the card once, at the start, rather than at every cluster, and copies in 32KB pieces when the heap has room (4KB when not). With the card on SDIO a copy of 32MB took 4.7 seconds, where it took 17.9.
- **INPUT$ from a file** reads its characters at one go: INPUT$(255) over a 1.48MB file took 0.27 seconds on the SDIO rig, where it took 1.66.

The SPI card's times have not been measured.

#### Fixes

- **MATH CLAMP with floating point arrays** stopped with "Number too large" for a limit at or past about 9.2E18, as it turned both limits into integers whatever the arrays were: ReLU's MATH CLAMP y(), 0, 1E300, y(). The limits are now made integers only for integer arrays, where a limit past the integers' range is the range's end.
- **A board whose 8 MHz crystal does not start** came up with no console, and its screen stalled the processor. Its clocks now come from the processor's own oscillator, divided down to the same 8 MHz, so every clock is as it would have been, and it says "Warning: the 8 MHz crystal did not start, the clocks are from the HSI" as it starts.
- **A PS/2 mouse** (13 December) could print an "x" on the screen in place of moving the cursor, and end a program as if the right button had been pressed when it had not, the more often the faster the mouse moved. A test print left in the mouse's interrupt has gone. A byte that arrives damaged now drops its packet and the bytes after it until the next packet starts, so that no movement is read as a button. A short dip in the mouse's clock as it rises is no longer read as a bit. The mouse is asked for 100 reports a second (it was 200), which leaves a gap between packets for the decoder to start again in, and its interrupt has the highest priority an interrupt has.
- **GUI CURSOR LINK MOUSE in a 12-bit mode** (13 December): the cursor did not follow the mouse, whatever the kind of mouse, unless the program was writing page 1. It now follows whatever page the program writes.

### What behaves differently

- **MATH CLAMP** with floating point arrays accepts limits of any size.
- **At power up every board looks for an SDIO card,** driving two of the card's lines (PC9 and PC10) low for a moment. On a board with the card on SPI they are then left to SPI as before.
- **With the card on SDIO** OPTION SD TIMING is ignored.
- **A PS/2 mouse** sends 100 reports a second, PS/2's default (it was 200).
- **A cursor hidden by GUI CURSOR HIDE** stays hidden when the mouse it is linked to moves; it used to be shown again.

### Structural changes

For those who build the firmware or study its source:

- **The six MATH commands** are one routine, math_nn (Src/MATHS.c), which cmd_math calls first, so that the PicoMite's MATHS.c can take it as it is (tools/port_maths.py). It is in flash bank 2.
- **NN** (cmd_nn, Src/User.c beside USER) loads A:/nn/nn.mod into a third module slot, LOADER_MOD_NN, beside SQL's and USER's (Inc/Loader.h), with the heap the model's header asks for: no new service. LoaderModuleDrop calls a non-SQL module's forget() on the main stack. NN is appended to the end of the command table.
- **nn.mod** (apps/nn: nnmod.c, make.py) is TinyMaix built with the SDK at a pinned commit, its faster layers (TM_OPT1) and its ARM DSP loops written with compiler intrinsics (arch_arm_simd.h), and without fused multiply-adds, so that its outputs are the PC's to the bit (apps/nn/ref/nnref.c). nnmod.c is the same file in the PicoMite's repository, where PMIMG_API_VERSION leaves out RUN SCREEN and RUN PICTURE.
- **The SD card on SDMMC1** (Src/sdio_stm32.c) is the PicoMite's misc/SDIO.c with its PIO replaced by SDMMC1: PC8 to PC11 the data, PC12 the clock, PD2 the command. The processor moves the data through the FIFO with hardware flow control: no DMA and no cache maintenance. sdio_detect, just after the board's version is read, drives PC9 and PC10 low and lets them go: an SDIO board's pull-ups bring them back within 10 us. CMD is driven high between commands; the kernel clock, PLL1Q or PLL2R, is chosen at each mount for the faster card clock; the read-ahead buffer is 4KB in the DTCM. OPTION SDIO TEST is a development command, for the test rig.
- **The clocks** (SystemClock_Config, Src/main.c): the HSE is started on its own first; if it does not become ready every PLL takes the HSI divided by 8 (PllRefDiv), and ltdc.c's PLL3 divider follows.
- **COPY** (Src/FileIO.c) gives the source a cluster map (FatFs's fast seek, 256 entries); **INPUT$** (Src/SerialFileIO.c) takes its characters in one f_read.
- **The PS/2 mouse** (Src/mouse.c, 13 December): its interrupt (EXTI3) is at IRQ_PRI(0), as the timers' and the LTDC's (it was IRQ_PRI(2)). An edge of the clock counts only if the clock is still low 1-2 us later (PS2ClockLow), the pending flag then cleared. After a bad byte (PS2Bad: parity, stop bit or a byte left unfinished) nothing is stored until a gap of 3 ms or more (Timer5), where the packet starts again at byte 0. CursorFollowMouse (Src/MM_Misc.c) moves the cursor with hidecursor(1) and showcursor(1), as GUI CLICK x, y does.
- **Flash:** bank 1 has 340 bytes free (436 in the first .bin), bank 2 5,432 and the network's sectors 2,720.
- **Unchanged:** the tokens (image format 7), the options (layout 9) and the loadable programs' services (version 26).

### The programs

CMM2_Programs_8.00.00RC3.zip is 8.00.00RC2's zip with:

- **nn** (new): nn_digits.bas, which says which digit you have drawn, with its network's weights (nn_digits.bin, trained on MNIST) and 200 test digits (nn_dtest.bin and nn_dtest.txt: RUN "nn_digits", TEST); nn_xor.bas, a network that learns XOR while you watch, trained in BASIC; nn.mod, the NN command's engine; and models, the four networks above, with the names of the things cifar10 and mbnet128 recognise. Copy the folder to A:/nn. nn_xor.bas and NN need this firmware; nn_digits.bas runs on 8.00.00RC2 as well. Built from apps/nn of the firmware's repository (9a40cae).
- **licences:** TinyMaix's (Apache 2.0) and MNIST's notice (Creative Commons Attribution-Share Alike 3.0).
- **README.txt** for this version.

Added on 15 December 2026, each in a folder of its own, on every generation:

- **ace** (new): the Jupiter Ace, Jupiter Cantab's home computer of 1982, which runs Forth. It is pico-jupiter-ace by Blair Leduc, with tapes, snapshots and its own menu. The Ace's ROM is built in.
- **dragon** (new): the Dragon 32 and Dragon 64. It is XRoar 1.13.1 by Ciaran Anscomb, with tapes, DragonDOS disks, the Dragon's sound and a menu. No Dragon ROM comes with it: it needs d64rom1.rom and d64rom2.rom, or d32.rom, and ddos10.rom for disks, and its chapter in the App User Guide says where they can be found. blank.vdk is an empty disk.
- **msx** (new): the MSX and the MSX2. It is esp32msx by Robert Lucencic, with the PSG and SCC sound, two disk drives, a hard disk and cartridges. A free BIOS, C-BIOS 0.34, is built in, so cartridge games run with nothing else. MSX BASIC and nearly all disks need an MSX's own BIOS, which you provide: its chapter says where it can be found.
- **electron** (new): the Acorn Electron. It is esp32electron by Robert Lucencic, with tapes, the ADFS and DFS disc systems, and the Plus 1's cartridges and joystick. No Electron ROM comes with it: it needs os and basic.rom, and adfs.rom, dfs.rom and plus1.rom for discs and joysticks, and its chapter says where they can be found.
- **licences:** the Ace ROM's letter, esp32msx's, C-BIOS's and esp32electron's.

They are built from apps/ace, apps/dragon, apps/msx and apps/electron of the firmware's repository. The first two came from the PicoMite, whose 8.00.00RC5 programs zip has had them since 14 December.

Every other program is the file of 8.00.00RC2's zip: none has changed.

### Tested

**The conformance suite** (https://github.com/UKTailwind/mmbasic-conformance) was run on a Generation 1, a Generation 2 and a Generation 3 V1.2 with the firmware of 2ffdacc, this release's code but for its version string: the commits since change only the version, the manuals, the programs and a comment. Its 97 modules now include the new MATH commands (nnmath, and nnbase1 under OPTION BASE 1) and NN (nn):

- **Generation 1** (400MHz): 2,150 checks passed, 7 skipped, in 3.5 minutes.
- **Generation 2** (480MHz): 2,152 passed, 5 skipped, in 4.4 minutes.
- **Generation 3 V1.2:** 2,152 passed, 5 skipped, in 3.3 minutes.

On each, one check failed: the suite's own list of the firmware's commands, taken from the source before NN was added, did not have NN. The skipped checks are those of 8.00.00RC2: four need a wire between GP0 and GP1, and one is PIN(TEMP), which the Colour Maximite 2 does not have; on the Generation 1 also a loadable program's 2MB realloc.

**The released file** is the clean build of this release's commit. After the release was published it was written to five boards, two Generation 1s, a Generation 2 and two Generation 3s, each in one session (erase, write and verify), and MM.VER gave 8.000053 on each. Four had their options file loaded back, and OPTION LIST was the same as before but for the version; on one Generation 3 the file had been saved under 8.00.00b7. The fifth, a Generation 1 erased whole first, started with the default options. Its 8 MHz crystal does not start, and it runs on this release's fallback clocks, with the warning as it starts.

**Tested by hand,** on a Generation 3 V1.2, as the changes were made:

- **The MATH commands:** tests/cmm2/nnmath.bas 51 of 51, a 2-4-1 network trained on XOR for 1,000 rounds giving the outputs of the same network in Python to 1e-6; nnbase1.bas 7 of 7; math.bas 58 of 58 with CLAMP's eight new checks.
- **NN:** apps/nn/nn_check.bas 23 of 23 (an array, a PNG and JPEGs, the screen in 16-bit and 256 colours, errors, a USER module beside NN, and the heap given back); nn_models.bas, every output of the four networks for 14 pictures the PC's to the bit; twenty opens, reads and pictures with no heap lost; tests/user's three programs.
- **The nn folder:** nn_digits.bas TEST, 197 of 200 test digits right, every answer the PC's; digits drawn with the keys, each named right; nn_xor.bas's 1,500 rounds in 6.9 seconds.
- **NN on a Generation 1:** MobileNet in 138 ms.

**The SD card on SDIO** was run on the test rig (a CoreH743I with the card wired to SDMMC1, a microSD card): 20 times 4MB of random data written, read back and checked, COPY and INPUT$ checked byte for byte, and write protect and card detect; the merged firmware was run there again. The board it is for is not made yet.

**The replaced file** (13 December) is a build of 5061d90. It was written to a Generation 3 V1.2 in one session (erase, write and verify), and the board's options were loaded back. With it, Peter's program, a cursor linked to a PS/2 mouse in MODE 1,12, followed the mouse at every speed, and the right button ended it. A build of the same code with counters added took 841 packets with no damaged byte, and set 46 dips of the clock aside. The conformance suite on that board: 2,152 checks passed and 5 skipped, in 11 minutes as every file was sent to its card for the first time, with the one failure above, the suite's list without NN.

**The four emulators** (15 December) were run on the released firmware on a Generation 1, and before that on a Generation 1 and a Generation 3 with the development firmware that follows it. Each ran at its machine's own speed on both, with this much of the processor to spare:

| Emulator | Generation 1 | Generation 3 |
|---|---|---|
| Jupiter Ace | 90% | 92% |
| Dragon 64 | 9 to 25% | 24 to 37% |
| MSX, in a game | 43 to 75% | 46 to 79% |
| Acorn Electron | 73 to 76% | 77 to 79% |

They were worked from the serial console: BASIC or Forth, graphics, tapes and disks written and read back on the Dragon and the Electron, and two free cartridge games and a third of 1.2MB on the MSX. Each chapter in the App User Guide lists what has been tried on its program. On a Generation 2 they have not been run.

**Xbox controllers:** a user has tried the wired Xbox controller driver with a genuine controller, and it works.

### Known problems

- **The SD card on SDIO** has run only on a hand-wired test rig: the Generation 3 board it is for is not made yet.
- **After OPTION DISK LOAD's restart the WiFi sometimes does not join** ("failed to connect"), seen twice in five on a Generation 1 straight after the firmware was written. WEB CONNECT, or the next restart, joins.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, each time after the test bench's USB power had been tripped, while the Colour Maximite 2 ran on. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly, as the firmware goes on asking the chip. A restart (CPU RESTART) brings it back.
- **TFTP after a lost packet:** if the last packet of a file read from the Colour Maximite 2 goes astray, the next transfer can be refused with "Only one connection at a time is supported" for up to a minute.
- **TFTP with Bluetooth on** is slow on a Generation 1 (about 10KB a second), as the two share the radio.
- **The web browser is new.** Some tearing of the picture remains while a page loads, some pages put parts over each other, and dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen** has been played only in its demo version.
- **The four new emulators** have been worked mostly from the serial console: a USB keyboard, gamepads and commercial games have had little or no trial. The MSX has not been run with an MSX's own BIOS, so its BASIC and most disks are untried.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN, MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and WEB SCAN in a compiled program** do not work as in the interpreter (see 8.00.00RC2's notes).
- **Connecting STM32CubeProgrammer to a running Generation 3 with the module on its board** stops the module's bus; a connection made in the middle of a busy download can leave the network needing a restart.
- **Threads are new,** and do not reach loadable programs, the C compiler's programs or MicroPython. A statement that takes a long time holds every thread until it ends.
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms.
- **Bluetooth game controllers** have not been tried with a real controller yet. **A Bluetooth keyboard** does not type into a loadable program, and a Bluetooth speaker does not play its sound.
- **MicroPython on a Generation 1** has about 1.6MB for Python.
- **The WebMite's own example programs** have not all been tried yet.
- **The mouse changes** of 8.00.00RC1 were tried with a USB mouse; a PS/2 mouse only with a cursor linked to it (see Tested), and an I2C or Bluetooth mouse only by reading the code. **A COM port's character interrupt** was tried on COM1, COM2 and a USB serial device.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00RC3. New in it: the chapter Neural Networks (what a network is, a layer in MMBasic, loading weights from a file, training with MATH V_OUTER, convolution and pooling, and the NN command: the models, their times, the memory and training one's own); MATH SIGMOID, TANH, SOFTMAX, V_OUTER, CONV2D and POOL and NN in the reference, and CLAMP's ReLU; NN in Appendix N; and the apps' lists in Using MMBasic and Appendix O with every program of the zip.
- **The App User Guide:** the chapter Neural Networks, the nn folder in the Introduction and Appendix A's licences, and the zip's name. Since 15 December, chapters on the Jupiter Ace, the Dragon, the MSX and the Acorn Electron too.
- **Colour Maximite 2 Loadable Programs:** for firmware 8.00.00RC3 (services version 26, unchanged).
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and the Stepper reference** are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: Src/sdio_stm32.c comes from the PicoMite's misc/SDIO.c, written from the SD Physical Layer Simplified Specification with no other driver's code, under the firmware's licence. nn.mod, in the programs zip, has TinyMaix in it (Sipeed, Apache License 2.0), and the example networks come from TinyMaix's examples; nn_digits.bin is trained on the MNIST database by Yann LeCun, Corinna Cortes and Christopher J.C. Burges (Creative Commons Attribution-Share Alike 3.0). The Jupiter Ace and the Dragon emulators are under the GNU GPL version 3, the MSX's and the Electron's under the MIT licence, and C-BIOS under the BSD 2-Clause licence. The App User Guide's Appendix A and the zip's README.txt list them.

## 8.00.00RC2 (12 December 2026)

*12 December 2026. Compared with 8.00.00RC1, the last version released.*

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

### Before you update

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

### What is new

#### Time zones and daylight saving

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

#### The clock set by a time server and by a GPS receiver

- **WEB NTP** sets the clock to UTC, to within a few hundredths of a second (it was set to the whole second, up to a second slow). The time it prints, and TIME$ from then on, are local time by OPTION TIMEZONE.
- **At power up,** with a zone set and the WiFi joined, the clock is set from a time server by itself. The start does not wait for the answer: the clock is corrected a moment later, and nothing is said if no answer comes. Only when the clock had lost its time does the start wait for it, for up to five seconds.
- **A GPS receiver** (OPEN comspec$ AS GPS) sets the clock, with a zone set, when it finds it a tenth of a second or more out: when its fixes start to arrive, a quarter of an hour later, and then hourly. The second look is there because a receiver that has just started can be a second or two wrong at first. For an hour after a time server has set the clock a GPS receiver leaves it alone, as the time server is the more exact. A clock set by GPS is about a tenth of a second slow.
- **GPS(TIME) and GPS(DATE)** give local time by OPTION TIMEZONE, so they agree with TIME$ and DATE$ (UTC with the option OFF).
- **The fraction of the second is kept** by whatever sets the clock. DATE$ = and a change of zone leave it as it was; TIME$ = starts the second as the command runs.
- **OPTION DS3231 ON:** the DS3231 holds UTC too, once a zone is set. Its seconds and the processor's clock change within a few thousandths of a second of each other: it is written as a second starts, and read back by watching for its second to change, where its whole seconds were copied in at every RUN and every line typed. WEB NTP sets it. If it does not answer or has lost its time, TIME$ and DATE$ come from the processor's clock.
- **Secure connections (HTTPS)** check a certificate's dates against UTC, and follow the clock whenever it is set; they followed it only as it stood when the WiFi started.

#### A COM port's interrupt on a character

OPEN's interrupt trigger can be "=n", a character's code from 1 to 255: the interrupt subroutine is called when that character arrives, and again on its return while another is still waiting to be read. So with =13 (or =10) a subroutine that reads one line with LINE INPUT is called once for each line. It works on COM1 to COM3, the USB serial ports COM4 to COM7 and the Bluetooth port COM8 (the PicoMite's, from its 8.00.00RC2). Appendix A of the User Manual has an example.

#### WEB TCP CLIENT READ has what came before it

WEB TCP CLIENT READ now gives what the server has sent since the last WEB TCP CLIENT READ or REQUEST, and waits only if nothing has come. Anything that came before the READ was run used to be lost: a mail server's greeting, above all on a secure connection, or an answer that arrived while the program was doing something else. Up to about 10KB is kept, and anything more is lost, so a program that expects a long answer should read it straight away. WEB TCP CLIENT REQUEST discards what came before it, and has only its own answer.

#### A crash restarts the board

When a loadable program or a CSUB goes wrong badly enough to crash the processor, or the firmware itself does, the Colour Maximite 2 now restarts and says where, for example "Restarted after a crash in name.app at &HD1801234". It used to freeze until it was reset or switched off.

- **OPTION AUTORUN is turned off** by a crash, as on the PicoMite, so that a program that crashes each time it starts does not do so for ever.
- **With NORESET** (OPTION AUTORUN ON, NORESET or OPTION AUTORUN n, NORESET) it stays on, and the program is run again. NORESET was accepted before, and did nothing.
- **An error in a BASIC program** is not a crash, nor is a restart by the WATCHDOG timer: the option stays on after both.
- **MM.INFO$(RESET)** returns "Crash" after one.
- **A crash while the board starts,** before it has run a program or shown the prompt, three times in a row, leaves it stopped until it is reset or switched off, so that it does not restart for ever.

The App User Guide now tells how to have one of its programs start by itself when the Colour Maximite 2 is switched on.

#### USB serial devices

- **A device's data no longer stops** after a few seconds. A u-blox 7 USB GPS receiver sent sentences for 2 to 60 seconds after each OPEN and then nothing more until CLOSE and OPEN. Three faults in the USB host's handling of a transfer that fails were behind it; with them fixed the receiver ran for six minutes without a bad checksum.
- **OPEN of a USB serial device** failed about three times in 25 with "did not accept DTR/RTS" or "the baud rate". Its requests are now tried up to three times, and 30 OPENs in a row worked.

#### For loadable programs

Three versions of the services since 8.00.00RC1 (the guide Colour Maximite 2 Loadable Programs describes them):

- **24: clock_ntp,** the clock set from a time server, as WEB NTP does.
- **25: touch,** a USB touch screen's position and whether it is touched.
- **26: clock_utc, clock_zone and clock_to_utc.** A program built with this release's tools has time() in UTC and localtime() in the zone of OPTION TIMEZONE; a program built before runs as it did.

#### Fixes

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

### What behaves differently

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

### Structural changes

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

### The programs

CMM2_Programs_8.00.00RC2.zip is 8.00.00RC1's zip (as replaced on 8 December) with:

- **radio:** radio.app is worked from a USB touch screen as well as from the keys. With one plugged in it lays its screen out for a finger, with two rows of buttons for what the keys do, and brings up a keyboard on the screen for a search, an address or a time; -keys gives the keyboard's screen. Its top line has the time of day, and it says at its start when the clock has not been set. With OPTION TIMEZONE set it sets the clock from a time server as it starts. A search that fails gives the directory server's reason, an arrow key from a terminal is no longer taken as Esc, and a podcast no longer drops out while its episode downloads. The touch screen and the time server need this firmware; with 8.00.00RC1 or 8.00.00b7 it runs from the keys as before. Built from the PicoMite's repository (apps/radio at 569decc), where its source is.
- **README.txt** for this version.

Every other program is the file of 8.00.00RC1's zip: none has changed. They were built before the clock kept UTC, and read the time as they did: with a zone set, the local time. So curl and the web browser check a certificate's dates against local time, which matters only on a certificate's first or last day.

### Tested

**The released file** was written to a Generation 1, a Generation 2 and a Generation 3 V1.2, each in one session (full erase and write, then the flash read back and compared), its options loaded back, and the new conformance suite run on each. The suite is one set of self-checking tests for the Colour Maximite 2's and the PicoMite's MMBasic, in its own repository: https://github.com/UKTailwind/mmbasic-conformance. Every board came out green, with no check failed:

- **Generation 1** (400MHz, the plug-in WiFi module, OPTION RADIO BOTH, OPTION COMPILE ON): 2,061 checks passed, 7 skipped, in 3.9 minutes.
- **Generation 2** (480MHz, the plug-in WiFi module, OPTION RADIO BOTH): 2,061 passed, 5 skipped, in 3.5 minutes.
- **Generation 3 V1.2** (the WiFi module on its board): 2,063 passed, 5 skipped, in 3.7 minutes.

Its 82 modules cover the language (variables, arrays, structures, expressions, strings and long strings, maths, loops and decisions, subroutines and functions, errors, DATA, JSON$), the console's input, files and folders on the SD card, the clock's functions, the drawing commands (read back from a framebuffer), BLIT, sprites, the video modes and the screen, a short tone, the flash slots, the library and saved variables, the I/O pins (GP0 to GP9, GP14 to GP20 and GP26 to GP28 driven and read back; pin 40 and the WiFi module's pins are never touched), COM1, I2C2, SPI and PWM, threads, loadable programs and the firmware's services to them, CSUBs, a USER module, SQL, the zip's programs as shipped, the network (the WEB client commands, a loadable program's sockets and curl, and the board's own TFTP server), and each board's list of commands and functions against the source. 220 of the Colour Maximite 2's 314 keywords are tested by a module so far.

The skipped checks: four need a wire between GP0 and GP1 (pins 8 and 10), and one is PIN(TEMP), which the Colour Maximite 2 does not have; on the Generation 1 also a loadable program's 2MB realloc, as a loadable program's heap there is 2.5MB.

The earlier test suites (tests/cmm2, the PicoMite's tests, the thread tests in three modes, the mmb2c corpus, the test files and SP Tools), every program in the zip, the C compiler, curl's tests and the network's speed were also run, on the first build of 10 December and again on the released file (on the Generation 1 in part), and found nothing new. From this release on the conformance suite takes their place.

**Tested by hand,** where this release changed something the suite does not reach yet:

On a **Generation 1,** with the fixes as they were made:

- **INPUT's Enter, the damaged file's message, LIBRARY LIST ALL and WEB TCP CLIENT READ:** each tested before and after; the thread tests, the crash tests and the test files the same as the first build; and the conformance suite, written for this firmware and the PicoMite's, 1,594 passed and none failed.
- **Magenta, leave() in a USER module, EXECUTE "RUN" and FLASH LIST:** RGB(MAGENTA) gave &HFF00FF; a module's leave() gave its error, and the module carried on; EXECUTE "RUN" of a loadable program came back to the BASIC program, at the next statement, and of a .bas file ran it in place of the program; FLASH LIST n and LIST FLASH showed the program and no line before it.
- **A crash:** a loadable program's bus fault, read through a null pointer, undefined instruction, stack overflow and crash inside a firmware service, and a CSUB's crash, each restarted the board with its message and the right place, and MM.INFO$(RESET) gave "Crash". With OPTION AUTORUN ON, and with a program in a flash slot and OPTION AUTORUN 2, a program that crashes at once crashed once and OPTION AUTORUN was then OFF, and stayed off. With NORESET it was run again after each crash, seven times in 75 seconds, until Ctrl-C stopped it. A crash while the options were being saved was not repeated, and a crash at every start stopped the board after the third, where it waits to be reset.
- **Programs started at switch-on** by OPTION AUTORUN and an AUTORUN.BAS on the card: twenty of the zip's programs, each running half a minute after a reset; and one from a flash slot, with OPTION AUTORUN n. The App User Guide's steps were typed as written, and Ctrl-C on the console while the board started stopped the program.

On a **Generation 3,** with the new internet radio: podcasts during and after a download, jumps and a pause, and two stations, with no dropouts; a web request refused with "404 not found" and the sound unbroken, with the radio run from the prompt and from a BASIC program; and the radio left with Q and with Ctrl-C, and run again.

- **The update from 8.00.00RC1,** on a Generation 1, as a user does it: 8.00.00RC1 as published written fresh, this board's options loaded, a library (using EOF( LOF( INPUT$( ) loaded and saved to a .lib file, OPTION DEFAULT MODE 1,16,1 set, and the options saved; then 8.00.00RC2 written without a full erase. The library was back once the options file was loaded, and worked; the .lib file loaded and worked; the options came back with the default mode as 1,16 in font 1 and no time zone.
- **The clock and the time zones,** on all three boards, with the first build: WEB NTP with a value in the offset's place gave the error, four ways, and WEB NTP, WEB NTP , "pool.ntp.org" and with a timeout set the clock (within a second of the PC's); DATETIME$(UTC) in nine cases (no variable, a float and a declared integer called utc, then utc$, utc%, arrays and a declared string, where it stays the clock); OPEN ... AS GPS with an offset gave the error, and without one opened; OPTION TIMEZONE 1, EU then OPTION TIMEZONE 1 listed as 1, and OPTION TIMEZONE 2 moved TIME$ an hour on with the clock left alone; and with the clock put 90 seconds fast, a restart reached the prompt in 5 to 7 seconds with nothing said and the clock was right within a second of that. On the Generation 3, with OPTION DS3231 ON and OPTION TIMEZONE 1, EU, both clocks were within half a second of the PC after WEB NTP and after a restart, TIME$ an hour ahead of DATETIME$(UTC).
- **A GPS receiver,** on a Generation 3 with the first build, on USB (COM4), its fix valid, the clock measured against a time server's time. With OPTION TIMEZONE OFF, GPS(TIME) was UTC and the clock, put 4.6 seconds fast, was left alone. With OPTION TIMEZONE 1, EU the clock was set within a second of OPEN, to 0.09 seconds behind true time, and GPS(TIME) and GPS(DATE) were TIME$ and DATE$, an hour ahead of UTC. Then, with the clock put 0.2 seconds fast and the receiver sending a fix every second, the clock was left for a quarter of an hour and corrected at the second look, to 0.08 seconds behind. Over those minutes this board's clock gained about 0.3 seconds an hour.

**On a PC:** tests/host/clock_host.c, 129 checks, none failed: the four built-in rules and several written out against the Linux time zone database, every half hour from 2024 to 2040; the option's errors and listing; daylight saving by hand; and, with the clocks simulated, the time server's and a GPS receiver's time, the GPS receiver's three looks and the hour it leaves a time server's time alone.

**The internet radio by touch** was worked by hand, with a USB touch screen, by Peter Mather. No touch screen was connected for the runs above, where it started on all three boards with its keyboard's screen.

**Not tried on a board with this firmware file:** the hour for which a GPS receiver leaves a time server's time alone, and a receiver that has just started and is a second or two wrong (both run on the PC); the start that waits for the time server after the clock has lost its time; EXECUTE "RUN" of a compiled .bc or .c file (an .app was tried); and a COM port's character interrupt, which was run on a Generation 2 on 8 December (21 of 21).

### Known problems

- **After OPTION DISK LOAD's restart the WiFi sometimes does not join** ("failed to connect"), seen twice in five on a Generation 1 straight after the firmware was written. WEB CONNECT, or the next restart, joins.
- **The plug-in WiFi module's chip stopped answering** twice on one Generation 2 on 11 December, each time after the test bench's USB power had been tripped, while the Colour Maximite 2 ran on. The network then stops, though MM.INFO(IP ADDRESS) still gives the address, and programs run more slowly (a loop took 60% longer), as the firmware goes on asking the chip. A restart (CPU RESTART) brings it back. The firmware does not yet notice it by itself.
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

### The manuals

- **The User Manual** is for 8.00.00RC2. New in it: the chapter Time and Date (reading and setting the clock, time zones, daylight saving and how to change it by hand, the time server, a GPS receiver, how accurate the clock is, UTC in a program); OPTION TIMEZONE, MM.INFO(TIMEZONE), EPOCH and DATETIME$ with UTC, WEB NTP, OPEN ... AS GPS, GPS(TIME) and GPS(DATE), OPTION DS3231, TIME$ and DATE$ in the reference; the WiFi chapter's Getting the Time; WEB TCP CLIENT READ, WEB CLOSE TCP CLIENT and LIBRARY LIST ALL; what a web request gets while a loadable program runs; OPTION AUTORUN's NORESET and MM.INFO$(RESET)'s "Crash"; and OPEN's "=n" interrupt trigger, with an example in Appendix A.
- **Colour Maximite 2 Loadable Programs:** the services of versions 24, 25 and 26, the C library's time, the messages for a damaged file, and what the board says after a crash.
- **The App User Guide:** how to have a program start by itself when the Colour Maximite 2 is switched on (Starting a Program at Switch-On, in the Introduction); the internet radio with a touch screen and its clock; and the zip's name.
- **The C Compiler guide:** the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and the Stepper reference** are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: the changes to TinyUSB are listed in its README.md, under TinyUSB's own MIT licence. The programs' licences are as in 8.00.00RC1's notes, and the App User Guide's Appendix A lists them. The licences of the WiFi and Bluetooth code in the firmware are as in 8.00.00b5's notes.

## 8.00.00RC1 (7 December 2026)

*7 December 2026. Compared with 8.00.00b7, the last version released.*

*Updated 8 December 2026: the programs zip's cc.app is replaced: CC translates a BASIC program on a Generation 1 with Bluetooth on, where it stopped with "mmbc: out of memory". The firmware is unchanged.*

This is the first release candidate of MMBasic 8.00 for the Colour Maximite 2, after seven betas. It is a full release, and it takes over from 7.00.00RC6 as the latest. Please report problems on the Back Shed forum.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00RC1 brings:

- **The Generation 3 with the Wi-Fi module on its board.** The firmware finds the module on the board by itself, and talks to it at 30MHz: downloads from a PC on the network run at about 2.3MB a second. The rear connector's pins and SPI2 stay free for other uses.
- **A USB mouse's interrupts.** CONTROLLER MOUSE OPEN's left and right button interrupts, and MOUSE INTERRUPT ENABLE's, never ran with a USB or Bluetooth mouse. They do now, and a program written for a mouse on another channel runs with a USB mouse as it is.
- **OPTION DEFAULT MODE n, bits, font:** the default mode in a built-in font of your choice, for example mode 16 (1920 x 1080) in font 1 for 240 x 90 characters.
- **A library written in lower case.** A flash library's OPEN f$ For Input (and other words a command reads as text) was refused with "File access mode" unless it was typed in capitals.
- **The C compiler** brought up to the PicoMite computer's (PC3) again: MM.VER is the firmware's, DIM ... LENGTH with initial values, and programs with more than 1,024 names.
- **The internet radio** in the programs zip (radio.app): the first zip with it, though 8.00.00b7's notes announced it on 7 December.
- **Fixes:** the prompt's font and width after an option's restart, a loadable program's paths of more than 127 characters, a TLS connection's last part, and others below.

### Before you update

**From 8.00.00b7:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under 8.00.00b7 loads into 8.00.00RC1. The options now keep OPTION DEFAULT MODE's font as well, so they are of a newer form: keep the file saved under 8.00.00b7 for going back. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept, and comes back with the options: OPTION DISK LOAD gives it back. .lib files and flash slots saved by 8.00.00b7 load: no command or function has been added, so no token has moved. A library loaded from files written in lower case should be loaded again from its files (LIBRARY LOAD), so that it has the fix below; one saved before keeps its text as it was. The loadable programs' services are still version 23: every program that ran on 8.00.00b7 runs unchanged.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00RC1_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00RC1 too.

**Going back to 8.00.00b7:** write it as you wrote this one, and OPTION DISK LOAD the options file saved under 8.00.00b7.

CMM2_Programs_8.00.00RC1.zip holds 8.00.00b7's programs, with a new build of the C compiler and the internet radio (the radio folder), which the zip posted with 8.00.00b7 did not yet have: see The programs.

### What is new

#### The Generation 3 with the Wi-Fi module on its board

The Generation 3 now has the Wi-Fi and Bluetooth module on the board. The firmware tells it from a Generation 3 without it, and from the earlier boards, by a pin the board ties to ground, and needs no option for it.

- **The module's bus** is the processor's SPI6, at 15MHz while the module starts and 30MHz once it is running. Eight-megabyte downloads from a PC on the network came at about 2.3MB a second, against about 0.75MB a second at the 7.5MHz that 8.00.00b7 set. The plug-in module of a Generation 1 or 2 runs at 24MHz on SPI2 (20MHz on a Generation 1), as before.
- **None of the connector's pins:** pins 32, 33, 38 and 40 stay free with the Wi-Fi on, and SPI2 can be used with it.
- **Built without its module:** the first start that looks for it says "WiFi module not found" and "No module on this board: OPTION RADIO NONE", and the board carries on to the prompt without looking again.
- **Its clock started again.** STM32CubeProgrammer, connected to a running board through an ST-Link, stops the module's bus by turning off its clock (it rewrites a register the firmware set). The firmware now starts the clock again when it finds it stopped, so the network carries on, but see Known problems.

#### Mouse interrupts with a USB or Bluetooth mouse

- **CONTROLLER MOUSE OPEN's interrupts** (left button, right button and left button up) and **MOUSE INTERRUPT ENABLE's** never ran with a USB or Bluetooth mouse: the firmware looked at the mice's interrupts only while a PS/2 or I2C mouse was open. They run now.
- **Any channel means the USB or Bluetooth mouse** while one is connected: CONTROLLER MOUSE OPEN and CLOSE and MOUSE() on channel 0 or 3 act on it, where OPEN 0 or 3 was an error, so a program written for a PS/2 mouse on 0 or an I2C mouse on 3 runs as it is. The GUI controls and a Bluetooth mouse follow it too.
- **MOUSE() goes on** reading a USB or Bluetooth mouse the program has used after it is unplugged, until the program ends, instead of stopping with "Not open".
- **MOUSE INTERRUPT ENABLE's routine** runs on a button of a PS/2 or I2C mouse as well.
- **A program's mouse interrupts end with it:** END, Ctrl-C and the next RUN clear every channel's interrupts, and MOUSE INTERRUPT ENABLE's routine, which were left set.

#### OPTION DEFAULT MODE n, bits, font

OPTION DEFAULT MODE takes a font as its third value: `OPTION DEFAULT MODE 16,,1` makes the default mode 1920 x 1080 in font 1, 240 characters by 90, where the mode's own font 3 gives 120 by 45. The font is used wherever the firmware sets the default mode: at the start, at the prompt, for RUN, after END, after an error, after NEW, in EDIT and FM, and after OPTION PICOMITE NONE in a program. A program's own MODE gives the mode's own font, as always. The font is 1 to 9 (a # may come before it), and `bits` can be left empty. OPTION LIST shows `Default mode 16,8,1`.

The editor keeps its own font: OPTION EDIT FONT, which OPTION DEFAULT MODE sets for the mode. For small text in the editor too, type OPTION EDIT FONT after OPTION DEFAULT MODE.

#### The C compiler

CC's translator is brought up to the PicoMite computer's (PC3) again:

- **MM.VER and MM.INFO(VERSION)** in a compiled program are the firmware's (8.000051 for this one). They were 8.000003, the version the translator followed.
- **DIM a$(n) LENGTH m = (...)** with initial values is translated; it stopped CC with "expected ')'".
- **A program of more than 1,024 names** compiles; the compiler stopped with "narg".
- **WEB SCAN** is accepted, but see Known problems.
- **A Generation 1 with Bluetooth on** (cc.app of 8 December): CC translates a BASIC program there. The translator asked for 3MB in one block or stopped with "mmbc: out of memory", and with Bluetooth's 64KB taken from the heap a Generation 1 had a few hundred bytes too little. It now takes the most there is, from 3MB down to 1MB, and CC says so when a program is too big for that.

The headers in cc/include go with it: copy the whole cc folder.

#### The network

- **A TLS connection's last part.** A TLS connection of WEB's TCP client sends a record that the TLS layer still holds only when it is polled, and nothing polled it: each connection is now polled every second (PicoMite issue #168, as on the PicoMite). A write is held to one TLS record, which the build now checks.

#### Fixes

- **A library written in lower case.** The lines of a library loaded from its files (LIBRARY LOAD) were kept as written, while a program's and the prompt's are put in capitals but for their strings, so a word that a command reads as text was not recognised: OPEN f$ For Input As #1 in a library stopped with "File access mode". A library's lines are now put in capitals as a program's are. Load such a library again from its files.
- **The prompt after an option's restart.** After OPTION DEFAULT MODE, or any option that restarts the board, the prompt came up in the font of the prompt the command was typed at, not the default mode's, until a program had run. It now has the default mode's font at once.
- **The console's width after an option list.** After OPTION LIST, NEW or an error in another font than the saved one, LIST, HELP, EDIT and FM wrapped at the saved width. The width is worked out again with the height.
- **The first start after an update** kept OPTION DEFAULT MODE but not its colour depth, though the manual says the setting is kept: it keeps the depth and the font now.
- **OPTION LIST** had no Default mode line for mode 1, so OPTION DEFAULT MODE 1,16 did not show. It shows now, as 1,16, and with a font as n,d,f.
- **A loadable program's paths of more than 127 characters** were cut short without a word, so a program made, removed or renamed a file under a shorter name (tar's long names in a deep folder). They are refused now, with the error the program's C library gives as EINVAL, as BASIC refuses them.

### What behaves differently

- **CONTROLLER MOUSE OPEN 0 or 3, and MOUSE() on 0 or 3,** with a USB or Bluetooth mouse connected act on that mouse, where they were an error.
- **A program's mouse interrupts** are cleared when it ends; MOUSE INTERRUPT ENABLE's routine also runs for a PS/2 or I2C mouse.
- **OPTION DEFAULT MODE** sets all three values each time: one without a font clears the font.
- **A compiled program's MM.VER** is the firmware's (8.000051), not 8.000003.
- **A loadable program's path of more than 127 characters** is an error, where it was cut short.
- **A library's lines are in capitals** in LIBRARY LIST, as a program's are in LIST.

### Structural changes

For those who build the firmware or study its source:

- **The on-board Wi-Fi module's bus** (Src/net/cyw43_bus_cmm2.c): SPI6 from pclk4 (120MHz), divided to SPI6_NORMAL_HZ (15MHz) while the chip is in the gSPI's normal mode and SPI6_HS_HZ (30MHz) once it is in high-speed mode; write_reg_u32_swap switches either bus. spi6_clock_back: a transfer that fails with SPI6EN clear in RCC APB4ENR starts the clock again, resets SPI6, sets it up afresh (spi6_setup) and makes the transfer once more; the command a read keeps in its receive buffer is cleared only after the last try. SPI6's MASRX stops are counted as SPI2's are.
- **WEB's TCP client** (Src/net/picomite/MMTCPclient.c, the PicoMite's 7d8f707): altcp_poll(pcb, NULL, 2) at every connection; TCP_CLIENT_WRITE_MAX (1,024), checked against MBEDTLS_SSL_OUT_CONTENT_LEN when the firmware is built.
- **The default mode** (Src/ltdc.c): DefaultModeSet(first, force), in bank 2, is the one place the default mode is set; it asks setmode for the font through ModeReqFont, as PicoMode.c asks for the PicoMite's. setmode's same-mode shortcut gives the mode's own font (ownfnt) unless one is asked for.
- **The options record** is layout 7: ModeFont, OPTION DEFAULT MODE's font (in the CSUBs' copy of the record too, at its end). LoadOptions gives an older record 0 (the mode's own font), and OPTION DISK LOAD takes a layout 6 file. LoadOptions keeps the font in use (Option.DefaultFont) across a reload; OptionsFrom works out the console's width as well as its height.
- **The mouse** (Src/USBMouse.c, .extra): PointerMouse, MouseReadChannel, MouseButtons and MouseProgramEnd; IntScan's gate (Src/MM_Misc.c) takes a USB or Bluetooth mouse.
- **The library** (Src/Library.c): LibNextLine puts each line through ProgramLineUpper, as the program loader does.
- **The loader** (Src/Loader.c, bank 2): ld_path returns -FR_INVALID_NAME for a path over 127 characters.
- **The C compiler's runtime in the flash** (Src/MmbrunImage.c, made by apps/cc/make.py from the FUZIX fork's cmm2 branch, now bc771edc5) is 108,160 bytes (108,072 before). mm_ver() asks the firmware for MM.VER through the basic_eval service.
- **Unchanged:** the tokens (image format 7) and the loadable programs' services (version 23).

### The programs

CMM2_Programs_8.00.00RC1.zip is 8.00.00b7's zip with:

- **cc:** cc.app, and cc/include's mmb_net.h, mmb_runtime.h and mmb_webs.h, the translator brought up to the PC3's (see The C compiler); the runtime they need is in the firmware. Built from apps/cc: the FUZIX fork's branch cmm2 at bc771edc5, the PC3's branch merged in. **Replaced on 8 December:** cc.app alone, built from the fork's cmm2 at 41ff8dfad, for the translator's memory on a Generation 1 with Bluetooth on (see The C compiler); the headers are the same.
- **radio (new in the zip):** radio.app, with curl's cacert.pem beside it: internet radio stations and podcasts with the Wi-Fi module (8.00.00b7's notes describe it), and its licences: dr_mp3's and the Helix AAC decoder's. 8.00.00b7's notes said that zip had it from 7 December, but the zip posted with 8.00.00b7 was not replaced: this is the first to have it.
- **README.txt** for this version (and for cc.app of 8 December).

Every other program is the file of 8.00.00b7's zip: none has changed.

### Tested

**8.00.00RC1's firmware,** written to each board in one session (full erase, write, verify), its options saved first and loaded back after.

On a **Generation 3 with the Wi-Fi module on its board** (480MHz, the picture through HDMI; the console at 115200 baud). Its options came back unchanged. This is the first such board; it was compared with 8.00.00b7's runs on a Generation 3 with the plug-in module.

- **The test suites,** in OPTION DEFAULT MODE 1,8: the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 (117 programs) gave what 8.00.00b7 gave, apart from two that list the pins, where pins 32, 33, 38 and 40 are now free (the plug-in module reserved them), the board's own options, and the version; the PicoMite tests the same (the AFFINE and SPAN test picks its cases at random: no wrong pixel); the crash tests all passed. The corpus (248 programs, one new): 235 the same, the rest only in the times and speeds they print (within 1%), a Wi-Fi scan's signal strengths, and two that read files the other card had. The PicoMite's test files (61): 57 the same, three only in their times and the version, and FishFeeder, which now gets as far as BACKLIGHT, a PicoMite command the Colour Maximite 2 does not have, where it stopped before on a pin the plug-in module had reserved. SP Tools 686 of 727, as before.
- **The programs:** the whole zip fetched onto the card by its own curl.app from a PC on the network (354 files, 119MB, in 141 seconds), every file the right size. Each program started once from the prompt with no error, the web browser, Hexen, CP/M and the internet radio among them; the Amiga asked for the Kickstart a user supplies, as its chapter says.
- **The C compiler:** twelve test programs compiled; eleven gave the interpreter's output byte for byte, among them MM.VER (8.000051 both ways) and DIM ... LENGTH with initial values; the twelfth, with 1,100 names, compiled and gave the right answer, where the interpreter itself stops at its 1,025th with "Not enough Global variable memory". The guide's shapes.c compiled and ran.
- **curl's tests:** 41 of 41. **The network:** nine downloads of 8MB in a row at about 2.2MB a second, the board answering pings after each, and a 1MB file of random bytes sent by TFTP and read back identical. Before, on the build with the module's bus at 30MHz alone: 30 such downloads at 2.3MB a second with no error on the bus. **TLS:** WEB OPEN TLS CLIENT to example.com and WEB TCP CLIENT REQUEST brought the whole page.
- **Bluetooth** on the module on the board: BLUETOOTH SCAN found the two Bluetooth audio devices nearby.
- **A library** with `Open f$ For Input As #9` in lower case loaded and ran.
- **An ST-Link connection** (see the module's clock, above): one while the network was idle, and one every 1.5 seconds through a restart, each with the network carrying on.

On a **Generation 2** (480MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH, its sound to a Bluetooth speaker; the console at 460800 baud), written over 8.00.00b7. Its options came back unchanged.

- **The test suites,** in OPTION DEFAULT MODE 1,8, compared with 8.00.00b7's run on a Generation 2: the thread tests match (OFF, ON and SHADOW); tests/cmm2 115 of 117 the same (the other two print the version); the PicoMite tests the same (the AFFINE and SPAN test's random cases: no wrong pixel); the crash tests all passed; the corpus 236 of 247 the same, the rest only in their times (within 1.5%), a Wi-Fi scan's signal strengths and a file from the card; the test files 57 of 61 the same, the rest in their times and the version (RamImageSlotTest loaded its picture into RAM in 66ms, where it took 60); SP Tools 686 of 727.
- **The programs:** the zip fetched onto the card by curl.app (in 184 seconds), every file the right size. Each program started once from the prompt with no error, the web browser, Hexen, CP/M and the internet radio among them; the Amiga asked for the Kickstart a user supplies.
- **The C compiler:** as on the Generation 3, eleven of the twelve test programs gave the interpreter's output byte for byte, and the one with 1,100 names compiled and gave the right answer.
- **curl's tests:** 41 of 41. **The network,** with Bluetooth on: nine downloads of 8MB at about 0.5MB a second, the board answering pings after each; the 1MB file sent by TFTP and read back identical.

On a **Generation 1** (400MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH; OPTION COMPILE ON; the console at 115200 baud). Its options came back unchanged.

- **The update from 8.00.00b7,** as a user does it: 8.00.00b7 written fresh, this board's options file (saved under 8.00.00b2) loaded, a library (using EOF( LOF( INPUT$( ) loaded and saved to a .lib file, OPTION DEFAULT MODE 1,16 set, and the options saved; then 8.00.00RC1 written without a full erase. The library was back once the options file was loaded, and worked; the .lib file loaded and worked; the options came back with the default mode as 1,16 (8.00.00b7's colour depth in the new form). The library's function that opens a file, written in lower case, gave "File access mode" under 8.00.00b7 and from the library kept through the update, and worked once the library was loaded again from its file.
- **The test suites,** under the board's own options, compared with 8.00.00b7's run on a Generation 1 with Wi-Fi only: the thread tests match (OFF, ON and SHADOW); tests/cmm2 115 of 117 the same (the other two print the options and the version); the PicoMite tests the same; the crash tests all passed; the corpus 236 of 247 the same, the rest only in their times (within 2%), a Wi-Fi scan's signal strengths and a file from the card; the test files 55 of 61 the same, three differing only in the free memory that Bluetooth takes (64KB), the rest in their times; SP Tools 686 of 727.
- **The programs:** the zip fetched onto the card by curl.app (in 342 seconds), every file the right size. Each program started once with no error, zeptoforth with its Generation 1 file; Quake, the Amiga and the web browser refused with "Needs a G2", as they should. MicroPython, the first started after the card was filled, stopped with "Needs 3500 KB, 2674 KB free in one block", and started after a restart (the known problem below).
- **curl's tests:** 41 of 41. **The network,** with Bluetooth on: nine downloads of 8MB at about 0.46MB a second, the board answering pings after each; the 1MB file sent by TFTP and read back identical.
- **The C compiler:** with Bluetooth on, the cc.app first posted stopped a BASIC program with "mmbc: out of memory", 8.00.00b7's cc.app too. With Bluetooth off it compiled DIM ... LENGTH's test, and the program ran right.
- **cc.app of 8 December,** on this board: with Bluetooth on, a small program, which the cc.app first posted stopped, and one of 4,254 lines (106KB) compiled, and each gave the interpreter's output; with Bluetooth off (OPTION RADIO WEB) both compiled again, and the compiled programs gave the same output. CC as a statement in a program compiled the small one too.

### Known problems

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
- **The mouse changes** were tried with a USB mouse on a Generation 2; a PS/2, I2C or Bluetooth mouse only by reading the code.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00RC1. New in it: OPTION DEFAULT MODE's font (OPTION DEFAULT MODE, OPTION LIST and MODE), and CONTROLLER MOUSE, MOUSE INTERRUPT and MOUSE() with a USB or Bluetooth mouse on any channel (the commands, the functions, the chapter Keyboard, Mouse and Gamepad and the chapter Bluetooth).
- **The App User Guide:** the chapter Internet Radio, and the zip's name.
- **Colour Maximite 2 Loadable Programs** and **the C Compiler guide:** the version and the zip's name.
- **The MMBasic Threads User Manual, the 386 PC Emulator guide and the Stepper reference** are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: the TCP client's change is the PicoMite's. The programs' licences are as in 8.00.00b7's notes; the internet radio's (MIT), dr_mp3's (public domain or MIT No Attribution) and the Helix AAC decoder's (the RealNetworks Public Source License) are in the zip's licences folder, and the App User Guide's Appendix A lists them. The licences of the WiFi and Bluetooth code in the firmware are as in 8.00.00b5's notes: BTstack's and the cyw43-driver's copy allow use "solely for personal benefit and not for any commercial purpose".

## 8.00.00b7 (2 December 2026)

*2 December 2026. Compared with 8.00.00b5, the last version released (its .bin as replaced on 26 November). 8.00.00b6 was prepared but not released: what it brought is here, with what has come since.*

*Updated 4 December 2026: the programs zip adds zip, unzip, gzip and tar (the zip folder), and the App User Guide has their chapter. Doom, Heretic, Hexen and Quake are replaced: an arrow held down to walk no longer stops when Shift is pressed to run. Updated 5 December 2026: the programs zip adds CP/M 2.2 (the cpm folder), and the App User Guide has its chapter. Updated 7 December 2026: the programs zip adds the internet radio (the radio folder), and the App User Guide has its chapter. The firmware is unchanged.*

This is the seventh beta of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum. 7.00.00RC6 remains the last release of version 7.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00b7 brings:

- **A web browser.** browser.app shows web pages on the Colour Maximite 2's own screen, with their pictures and layout, and follows links with the mouse. It is NetSurf, a browser made for small computers, and needs a Generation 2 or 3 and the Wi-Fi module. It is in the programs zip, with its own chapter in the App User Guide.
- **curl.** curl.app is the curl of every other computer (8.23.0): it fetches files and pages over HTTP and HTTPS, and sends forms and data. It runs on every generation with the Wi-Fi module.
- **Hexen.** hexen.app plays Hexen: Beyond Heretic from your own hexen.wad, on every generation.
- **zip, unzip, gzip and tar** (added 4 December): .zip, .gz, .tar and .tar.gz archives made and unpacked at the prompt or from a program, on every generation.
- **CP/M 2.2** (added 5 December): cpm.app runs CP/M's programs, with CP/M's own tools, Microsoft BASIC and assemblers on its drive A, the drives being folders on the SD card.
- **Internet radio** (added 7 December): radio.app plays internet radio stations and podcasts through the Colour Maximite 2's own sound, with the Wi-Fi module: the BBC's stations at their best rate, and from up to six hours back, so a concert can be heard from its start.
- **The Wi-Fi under load.** A long download, or a page with many pictures, could stop the network until a restart. The cause, a timing fault on the module's bus, is fixed, and the network keeps going while a loadable program runs.
- **The network's fixes from the WebMite review:** MQTT with no connection, DNS answers that come late, the web server's large pages and split requests, telnet, WEB PING and WEB UDP.
- **Long file names and damaged files.** A path of more than 127 characters is refused with a message, where it could overwrite memory; a damaged PNG, MOD, WAV, FLAC or sprite file is refused instead of being read wrongly.
- **STEPPER arcs at their feed rate** (Generation 2 and 3): an arc went up to 41% faster than programmed, and now also runs up to the slowest axis's maximum speed, not 70% of it.
- **MicroPython's SQL:** a large sort or index no longer runs out of memory, and Ctrl-C stops a long statement.
- **The C compiler** translates more of MMBasic: DIM ... AS, FORMAT$, #DEFINE, PLAY MODSAMPLE's new forms, FRAMEBUFFER CREATE 2 and LAYER TOP, and BLIT RESIZE.
- **LOAD JPG reads progressive JPEG files,** the kind most web sites and many cameras now make.
- **OPTION DEFAULT MODE n, 16:** a default mode in 16-bit colour, for the prompt, EDIT, FM and RUN.
- **SORT is a merge sort:** 20,000 numbers in 80 milliseconds, where they took 38 seconds on a Generation 1, with the same result.
- **THREAD YIELD for CSUBs:** a CSUB can let the other threads run while it works, as on the PicoMite.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE):** how much stack is left, and how much memory a new thread can have.
- **Fixes:** ON KEY after an error, THREAD EXIT in an interrupt routine, a thread's turns when another thread's interrupts come often, LOAD JPG of a greyscale picture, OPTION SD TIMING FAST with a program in memory, the prompt drawn on the status line, the console's port as COM3, THREAD SIZE with its first argument left out, Heretic's saved games, and others below.

### Before you update

**From 8.00.00b5:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under 8.00.00b5 loads into 8.00.00b7. The options now keep the colour depth of OPTION DEFAULT MODE, so they are of a newer form: keep the file saved under 8.00.00b5 for going back. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept and works as before, and .lib files and flash slots saved by 8.00.00b5 load: no command or function has been added, so no token has moved. The loadable programs' services have grown to version 23 (pictures): every program that ran on 8.00.00b5 runs unchanged.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00b7_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00b7 too.

**Going back to 8.00.00b5:** write it as you wrote this one, and OPTION DISK LOAD the options file saved under 8.00.00b5. The web browser needs 8.00.00b7, and a CSUB that calls CSubYield needs it too.

CMM2_Programs_8.00.00b7.zip holds 8.00.00b5's programs, with new ones: the web browser (the browser folder), curl (the curl folder) and Hexen (the hexen folder); since 4 December, zip, unzip, gzip and tar (the zip folder); since 5 December, CP/M (the cpm folder); and since 7 December, the internet radio (the radio folder). It has new builds of vt100, Heretic, MicroPython and the C compiler too: see The programs.

### What is new

#### The web browser

browser.app shows web pages from the internet on the Colour Maximite 2's own screen. It is NetSurf, a browser written for small computers, with the Colour Maximite 2's screen, keyboard, mouse and network, and it needs a Generation 2 or 3, the Wi-Fi module and OPTION WIFI. Copy the browser folder from the zip to A:/browser, set a mode with 16-bit colour, and run it:

```
MODE 9,16
RUN "A:/browser/browser.app"
```

It opens with mather.host; RUN "A:/browser/browser.app", address goes straight to another page. Links are followed with the mouse, the wheel and the keys scroll, forms and search boxes work, and a link to a file saves it in A:/downloads. Ctrl-C, or the button at the right of its bar, ends it.

- **It draws** pages written in HTML and CSS, including the CSS that sites use today (CSS variables, flexible boxes, calc(), clamp(), min() and max()), and pictures in JPEG (progressive too), PNG, GIF, BMP and SVG. Its text is in the DejaVu fonts, read from the card into the display memory.
- **It has no JavaScript.** Pages built by JavaScript show little or nothing; Wikipedia, mather.host and many news and information sites work well.
- **It has about 20MB for a page.** A page that needs more is stopped with a page that says so, and the browser carries on.
- **It decodes JPEG and PNG pictures with the firmware's own decoders,** LOAD JPG's and LOAD PNG's, through the new services below.

The App User Guide's new chapter The Web Browser has the rest. mather.host, the browser's home page, has been made to look right in it.

#### curl

curl.app is curl 8.23.0, the command-line tool of almost every other computer, with the same options: `RUN "A:/curl/curl.app", -o page.html https://example.com/` saves a page; forms, uploads, headers, cookies, resumed downloads and option files (-K) work as elsewhere. HTTPS sites are checked against cacert.pem, beside it. It runs on every generation with the Wi-Fi module and firmware 8.00.00b2 or later. Its chapter in the App User Guide has examples, curl's error codes and what it leaves out (FTP and the other protocols, HTTP/2).

#### Hexen

hexen.app is Hexen: Beyond Heretic, from rh1tech's frank-idtech1 (Chocolate Doom's Hexen, made for small computers), on the same screen, keys and sound as Doom and Heretic. The game's data is not in the zip: copy your own hexen.wad (from the CD, or the GOG or Steam release) beside hexen.app, and:

```
CHDIR "A:/hexen"
RUN "hexen.app"
```

It takes about 9 seconds to load, then plays at the game's 35 frames a second on a Generation 2 (about 31 with its music on). It keeps its settings and saved games in an idtech1 folder beside it. The 4-level demo version of hexen.wad works too, but it may not be given out, so it is not in the zip. On a Generation 1 its timed demo, with the sound off, ran at 88 frames a second (110 on a Generation 2); only the demo's levels have been tried there.

#### The C compiler

CC translates more of MMBasic, the translator being brought up to the one on the PicoMite computer (PC3):

- **DIM, LOCAL and STATIC ... AS INTEGER a, b** (AS before the type), which was not translated, and under OPTION DEFAULT FLOAT gave a wrong answer.
- **FORMAT$** exactly as the firmware's.
- **#DEFINE,** with #INCLUDE, as the loader has them (an #INCLUDE may name a drive).
- **PLAY MODSAMPLE**'s rate and pan, LOOP, and PLAY MODSAMPLE CHANGE and STOP, run by the firmware as written. LOOP, CHANGE and STOP were taken as variables, so `PLAY MODSAMPLE 10, 1, LOOP` played without looping.
- **FRAMEBUFFER CREATE 2, LAYER TOP, COPY and MERGE** act as in the interpreter: a compiled program's layer is shown over the screen, and MERGE puts framebuffer 2 over F.
- **BLIT RESIZE** is run by the firmware. It was translated wrongly ("BLIT 00,0,...").
- **Print Screen** under OPTION PRINTSCREEN ON saves the screen, as the interpreter does.

#### The network

- **The network no longer stops under load.** A long download (curl, or the web browser's pictures) could stop the network until a restart, after anything from 400KB to tens of megabytes. When the processor selected the module, it started the bus's clock while the module's chip was still driving the data line, and now and then the chip took a command wrongly and its firmware stopped. The firmware now waits a microsecond before the clock starts, and the module's bus runs at 24MHz (20MHz on a Generation 1). On a Generation 3, eight downloads of 8MB in a row from a PC on the network, and the web browser loading six sites three times over, ran without a fault, and so did eight such downloads on a Generation 1 and on a Generation 2, and the browser on a Generation 2 (see Tested).
- **The network keeps going while a loadable program runs.** The firmware looks after it every 5 milliseconds while the program computes, so a program that uses the network (the browser, curl) does not lose what arrives while it is busy, and the connection stays up under any program. A BASIC program's WEB interrupts still wait until the program ends.
- **Downloads are faster:** about 1.5MB a second from a PC on the network into a program on a Generation 3, 1.3MB a second on a Generation 1. A Generation 2 with Bluetooth on as well (OPTION RADIO BOTH, its sound on a Bluetooth speaker) managed 0.35 to 0.75MB a second; it was not tried with Bluetooth off.
- **The WebMite review's fixes** (Gerad's review of the PicoMite WebMite 7.00.00, made there first):
  - **MQTT:** PUBLISH, SUBSCRIBE and UNSUBSCRIBE with no connection say "MQTT not connected" (they could stop the firmware); a topic or message too long is refused; a refused subscription is an error; a long message comes whole, with one interrupt.
  - **DNS:** an answer that comes after its lookup has given up is ignored; it could write into memory already freed.
  - **The web server:** a request that comes in several pieces is read whole; WEB TRANSMIT PAGE stops with "Page too large for its buffer" where it overran, and a file it could not open gives a 404; a file left open by an error in a page's {expression} is closed.
  - **Telnet:** its commands are skipped wherever they come, also when a packet is in pieces.
  - **WEB PING** stops at Ctrl-C; **WEB UDP SEND** reads its port before it sends.
  - **OPTION WIFI** refuses an address, mask or gateway too long for its field.
- **A TLS write of more than 2,048 bytes** sent its first part twice. Nothing in the firmware writes that much at once over TLS, so nothing was seen; it was found from the same fault on the PicoMite computer (PicoMite issue #168).

#### Files

- **Paths of more than 127 characters,** the length the manual gives, are refused with "Filename > 127 characters" (or "Filename/Pathname > 127 characters" when a folder and a name together are too long). A longer name, from a PC or a deep folder, was copied into buffers without a check, and could overwrite memory or stop the board; CHDIR ".." at a drive's root wrote below its buffer. DIR$, FILES, CHDIR, COPY, KILL, RUN, #INCLUDE, MM.INFO's file functions, the web server and TFTP are checked. With file errors not stopping the program (TFTP, the file manager), a name too long is a file error.
- **Damaged files** are refused: a PNG wider than 16384 pixels, a sprite file taller than 32767 rows, a MOD file whose song is empty, longer than 128 or names a pattern of 128 or more, and a WAV or FLAC file with no channels or a rate of 0. PLAY EFFECT checks its WAV file as PLAY WAV does. BLIT MEMORY's long rows no longer use 16KB of the stack.

#### STEPPER

**Arcs (G2, G3) run at their feed rate.** The firmware held the speed of the faster-moving axis to the feed rate, not the speed along the arc, so wherever an arc was not moving along an axis it went faster than programmed: up to 1.41 times the feed at 45° and about 1.11 times on average round a circle (8.00.00b5's notes have it as a known problem; PicoMite issue #161). Each piece of an arc is now timed by its length along the path. A semicircle of radius 50mm at F3000 (50mm/s) now takes 3.40 seconds, about 51mm/s along the arc, where it took 3.10 seconds at up to 70mm/s. No axis goes over its STEPPER AXIS maximum speed, as before.

**An arc is no longer held to 70% of its axes' speed.** It was also held to 70% of the lowest of its axes' maximum speeds, a margin for the uneven steps the fix above has made even; it now goes up to that speed itself (the PicoMite's 067ac2816). With both axes at 6000mm/min and 1000mm/s^2, a semicircle of radius 50mm at F6000 or F9000 takes 1.68 seconds at 100mm/s, where it took 2.33 seconds at 70mm/s. An arc is still held to 70% of sqrt(a x r), so that the axes can turn it: at 200mm/s^2 the same semicircle runs at 70mm/s, as before.

#### Pictures

- **LOAD JPG reads progressive JPEGs.** A progressive picture is read into memory whole before it is drawn: about 3 bytes for each pixel of a colour picture, so a 1920 x 1080 photograph needs about 6MB of free memory ("Not enough memory for this progressive JPEG" if it is not there). Baseline JPEGs load as before.
- **Loadable programs can decode JPEG and PNG pictures** with the firmware's own decoders (services version 23: picture_info and picture_decode), a row at a time, scaled down 2, 4 or 8 times for a JPEG. The Loadable Programs guide describes them.

#### OPTION DEFAULT MODE n, 16

OPTION DEFAULT MODE now takes the colour depth as well: `OPTION DEFAULT MODE 9,16` makes the default mode 1024x768 in 16-bit colour. The prompt, EDIT, the file manager, RUN and the start-up then use it, so a program that draws in 16-bit colour (the web browser) needs no MODE of its own, and the monitor is not switched twice for every run. OPTION LIST shows `Default mode 9,16`. The depth is 8, as before, when it is left out; modes 15 and 16 take 8 only.

The display is now given the memory bus first, ahead of the processor and the DMA2D, so a loadable program running from the SDRAM tears the picture much less in the 16-bit modes.

#### SORT

SORT is now a stable merge sort. 20,000 numbers take about 80 milliseconds (20,000 floats took 38 seconds on a Generation 1), strings about the same, and 100,000 numbers less than half a second. The result is the same as before, element for element, and the index array the same. It takes 8 bytes an element from the free memory while it works; without that, it sorts as before.

#### Threads

- **THREAD YIELD for CSUBs.** A CSUB is one statement, so the other threads waited until it returned. A CSUB can now call CSubYield (at 0x08000384 in the Colour Maximite 2's table, 0x1C0 in the PicoMite's layout) to let them run, as on the PicoMite. It does nothing when there are no threads, inside THREAD HOLD or in an interrupt routine.
- **MM.INFO(STACK FREE)** is the stack left before "Stack overflow", in bytes, in the main program or in the thread that asks: about 19KB at the main program's top level, about 13.5KB at the start of a default thread, and about 1.1KB less for each level of a FUNCTION that calls itself. Near the limit it can read a little below 0, as the check is made as each expression starts.
- **MM.INFO(THREAD FREE)** is the largest block of memory a thread can be given, in bytes: a thread's record always comes from the SDRAM, and its stack too when the processor's own memory has too little to spare, so THREAD START fails with "Not enough memory for a thread" only when this is smaller than what it needs. MM.INFO(HEAP) adds up every free piece of both memories, so it is not the figure to test. (The PicoMite has both too, from its 8.00.00b6, where a thread's memory comes from its SRAM alone.)
- **The MMBasic Threads User Manual** (the new name of the Threads User Manual) covers the PicoMite's threads as well, with the differences marked.

#### Fixes

- **ON KEY k** stayed armed after a program stopped with an error, so the key typed at the prompt went missing, and a later program with no ON KEY of its own stopped at that key with "Invalid character" (issue #8). It now ends with the program, however it ends, and RUN starts without it.
- **THREAD EXIT in an interrupt routine,** or THREAD STOP of the routine's own thread, left the interrupt unfinished: no other thread ran and no interrupt came for the rest of the run (issue #14). Both are now "Invalid in an interrupt routine"; a routine ends its thread by setting a flag that the thread's loop tests. THREAD STOP of another thread from a routine works as before.
- **A thread whose interrupts came often** (SETTICK 1 or 2) could take the others' turns, and the main program's PAUSE never ended (issue #15). The turns now go round in order, whatever is run out of turn, and an interrupt's routine gives the thread it interrupted the rest of its turn.
- **A program stopped inside an interrupt routine handed to a thread** could leave the threads' records in use for the next RUN.
- **LOAD JPG of a greyscale picture** came out garbled and could write past its memory. It now matches other decoders.
- **LOAD PNG** uses 5.6KB less of the stack (its tables are in its memory block), and small files load 10-14% faster.
- **OPTION SD TIMING FAST** typed with a program in memory, or OPTION DISK LOAD of options with it on a board set to NORMAL, hung the board at the restart (in every version since 8.00.00b1). The restart writes the program in memory to the card, and the new timing reached the card at once, through a port not yet set up for it. The program was lost, and a reset brought the board back with the option set. The card now keeps its timing until the restart, and the program is there after it.
- **SPI OPEN and SPI2 OPEN** chose the clock from a table made for another clock, and often gave half the speed asked for (12MHz asked gave 6MHz). They now give the fastest of the port's speeds that is not faster than the speed asked (see What behaves differently).
- **The prompt on the status line.** With the status line on (OPTION STATUS ON, as it is unless turned off), a program that ended on the row above the status line left the prompt, and the cursor, on the status line itself, until the next command. The prompt now always starts above it.
- **Heretic's saved games** could not be saved: the game's saves folder (heretic/saves, beside the game) was never made. It is made at the start (see The programs).
- **The console's port as COM3:** after OPTION CONSOLE SCREEN, a program's OPEN "COM3:..." still said "Serial Console must be disabled", as an old check also tested the saved option, so only OPTION CONSOLE SAVE freed the port. The manual's way now works: OPTION CONSOLE SCREEN in the program, then COM3 at any speed, and the console comes back when the program ends, at its own speed, however it ends.
- **THREAD SIZE , 48** (the stack left out, the locals given) was "Syntax": the argument list makes no empty argument before a leading comma. It is put back, as the PicoMite does, so the first argument may be left out.
- **A sound stopped while it was heard** ended with a click: a "tut" before each note of a tune played by PLAY SAMPLE, whose next note stops the last one in its release, and the same at PLAY STOP, at a new sound started over one playing, and at a program's end. The firmware held the DACs' last value and took it to the midpoint over 2ms; a Generation 3's HDMI sound never had even that ramp, and stepped from the last value, or went straight on into the next sound, so the click was loudest there. The sound itself now fades out over 5ms, on the DACs, HDMI and Bluetooth alike.

### What behaves differently

- **SPI OPEN and SPI2 OPEN's speeds:** the clock is now the fastest the port can make that is not above the speed asked for: on a Generation 2 or 3 24MHz, 12MHz, 6MHz and so on (the 48MHz clock divided by 2 to 256), on a Generation 1 20MHz, 10MHz and so on. 8.00.00b5 often gave half of what was asked (6MHz for 12MHz, 750KHz for 1.5MHz). A device that worked only because its clock was slower than asked may need a lower speed in SPI OPEN. Appendix D lists the speeds.
- **STEPPER arcs** take longer than in 8.00.00b5 wherever they were too fast, and less time where the 70% limit held them back (see STEPPER): a program timed to the old arcs, or a feed rate chosen to make up for them, may need changing.
- **Heretic keeps its settings beside the game** (heretic.cfg in the folder it is started from), not at the card's root: an A:/heretic.cfg from before can be moved into A:/heretic.
- **A path of more than 127 characters** is an error (see Files), where it went on and could overwrite memory.
- **Damaged media files** (see Files) are errors where they were read wrongly.
- **MQTT commands with no connection** say "MQTT not connected"; **WEB TRANSMIT PAGE** of a page too large for its buffer says "Page too large for its buffer"; **OPTION WIFI** with a field too long is refused.
- **A compiled program's FRAMEBUFFER LAYER** is shown over the screen and MERGE puts framebuffer 2 over F, as in the interpreter (see The C compiler); it was merged only by MERGE.
- **JSON$()** reads at most 64 levels of nesting (it was 100). Web services' data nest 3 to 8 levels.
- **A recursive FUNCTION can go deeper again:** the stack check keeps 4.5KB free (it was 6KB in 8.00.00b5), so about 22 levels in the main program with OPTION COMPILE OFF, and 15 in a thread of the default size.
- **THREAD EXIT, and THREAD STOP of its own thread, in an interrupt routine** are errors (see Fixes).
- **The network keeps going while a loadable program runs** (see The network).

### Structural changes

For those who build the firmware or study its source:

- **The Wi-Fi module's bus** (Src/net/cyw43_bus_cmm2.c): chip select held low 1 microsecond before the clock starts (CS_SETUP_NS); every transfer polled, the receive phase paused by the hardware (MASRX) when the processor is late; the chip in its high-speed mode at 24MHz (SPI2_HS_HZ), 12MHz while it starts. SPI1-3's kernel clock stays PLL1Q: 48MHz, 40MHz on a Generation 1 (it was the HSI's 64MHz in development, which put OPTION SD TIMING FAST's SPI3 at 32MHz). A Generation 3 V1.2's on-board module is on SPI6, at 7.5MHz, not yet tried with a module fitted.
- **cyw43-driver** (Middlewares/Third_Party/cyw43-driver, CMM2_SOURCE.md): a read that comes back empty is tried again at the next poll, and the frame dropped after eight; a header mismatch ends the frame. The radio's log (cyw43_log, a 4KB ring read through the debugger) records the driver's warnings with the polls' timing.
- **The network pump for loadable programs** (Src/net/LoaderNet.c, Loader.c, Timers.c): every 5 milliseconds the 1 millisecond tick raises SWPMI1's interrupt, the lowest of all; when the program is in its own code it is sent on through the pump in thread mode, as if it had called net_poll there. The interrupt itself does no network work, and the radio is never polled from an interrupt. Long file reads and writes go in 16KB pieces with the pump between them, and a program's load pumps as it reads.
- **The WebMite's files** (Src/net/picomite): the PicoMite's fixes of the review (its ee2a448) merged in, the Colour Maximite 2's own changes kept (WEB TRANSMIT FILE's streaming, among others).
- **TLS** (Src/net/altcp_tls_mbedtls.c, lwIP's): a write of more than one record goes a record at a time, when TCP has room for all of it; otherwise ERR_MEM with nothing written.
- **Paths** (Src/FileIO.c): FF_MAX_LFN is 128, so the path buffers hold 127 characters and their zero. SplitPath, JoinPath and JoinName check before they copy, in place of eight copies of the split and join; PathResolve serves fullpath, CHDIR and MM.INFO(EXISTS DIR); PathTooLong is a file error.
- **STEPPER** (Src/stepper.c): an arc's pieces are counted in virtual steps, their number from each piece's programmed length, and each axis's steps spread over them; v_axis_cap is the slowest axis's maximum speed, not 70% of it.
- **The prompt loop** (Src/main.c): its top keeps the cursor above the status line.
- **COM3** (Src/Serial.c): ConsoleHandOver alone decides whether the console's port may be opened; the baseline's check of the saved option is gone.
- **THREAD SIZE** (Src/Thread.c): LeadingEmpty, the PicoMite's, puts back the empty first argument.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE)** (Src/MM_Misc.c): __get_MSP() less StackFloor, and LargestFreeOnHeap(). LargestFreeOnHeap (Src/Memory.c) now stops at SbrkFloor, as GetMemoryNull does: below it newlib's arena showed as free pages, so a Generation 1's loadable program, whose room it measures, could be offered more than GetMemoryNull would give. It was not the cause of the known problem with large programs on a Generation 1 below, which a Generation 1 showed again after its test suites.
- **The loader's services, version 23:** picture_info and picture_decode (Inc/cmm2img.h), on LOAD JPG's picojpeg and LOAD PNG's upng. picojpeg has progressive decoding (decodeNextMCUProgressive, its coefficients in a store from the pjpeg_alloc hook); upng decodes from memory (upng_new_from_bytes) with its memory from the caller (upng_alloc, upng_release), and its Huffman tables are in its block, not on the stack.
- **The C compiler's runtime in the flash** (Src/MmbrunImage.c, made by apps/cc/make.py from the FUZIX fork's cmm2 branch, now 07b4c5a) is 108,072 bytes (94,752 before); its flash sector has 18.9KB left.
- **The options record** is layout 6: ModeDepth, OPTION DEFAULT MODE's depth (DefaultDepth() wherever the default mode is set). LoadOptions gives an older record 8, and OPTION DISK LOAD takes a layout 5 file.
- **The display's priority:** the LTDC's read QoS in the AXI interconnect is 15 from the start-up.
- **SORT:** MergeSort in Src/MM_Misc.c (bank 2), the bubble sorts' own comparisons, then the elements moved along the permutation's cycles; tests/cmm2/sortmix.bas checks it against the bubble sort's results.
- **CSubYield** is in the CSUBs' call table at 0x08000384 (ARMCFunctions.h), and at 0x1C0 in the PicoMite's layout (CallTable.h).
- **The stack guards** STACK_GUARD and THREAD_GUARD are 4.5KB; CJSON_NESTING_LIMIT is 64.
- **SPI.c** works out SPI OPEN's divider from the kernel clock (SpiPrescaler).
- **The SD card's timing** (Src/mmc_stm32.c, main.c): SDspeedRun, OPTION SD TIMING as the start found it, in place of Option.SDspeed wherever the driver chooses SPI3 or the bit-banged path.
- **Unchanged:** the tokens (image format 7).

### The programs

CMM2_Programs_8.00.00b7.zip is 8.00.00b5's zip with:

- **browser (new):** browser.app, cacert.pem, res (NetSurf's pages, style sheets and settings) and fonts (eight DejaVu faces). Copy it to A:/browser. It needs a Generation 2 or 3, the Wi-Fi module and 8.00.00b7. Built from apps/browser: NetSurf and its libraries at pinned commits, with the patches in apps/browser/patches.
- **curl (new):** curl.app and cacert.pem (Mozilla's list of certificate authorities, from curl.se). Copy it to A:/curl.
- **hexen (new):** hexen.app. Copy it to A:/hexen with your hexen.wad. Built from apps/hexen: frank-idtech1 at a pinned commit, its Hexen alone, with the patches in apps/hexen/patches.
- **heretic/heretic.app:** the saved games' folder is made (a patch to the game's M_MakeDirectory, which left it to the board it was written for), and the settings are kept beside the game. Loading a saved game could also fault in the drawing of the floors: two of the game's tables were taken from memory as it was found, where the original game has them cleared. They are cleared now, in Heretic and in Hexen (found on the PicoMite, its 04972cd).
- **micropython.app:** SQLite's memory (usqlite, from its own repository, as the firmware's SQL has it): the page cache in slots of its own, so a page no longer takes twice its size; the sorter's least memory a sixteenth of the pool, not 1MB, and its runs at most 256KB, so a large ORDER BY, GROUP BY or CREATE INDEX no longer runs out of memory; Ctrl-C stops a long statement with KeyboardInterrupt; ANALYZE is an error, where it seemed to work and did nothing.
- **cc:** cc.app and its include folder, the translator brought up to the PC3's (see The C compiler); the runtime they need is in the firmware.
- **vt100/vt100.app:** a character left on the row above after a scroll (issue #12), and a double-width line's right half drawn single-width over its text (issue #13), are fixed.
- **zip (new, 4 December):** zip.app, unzip.app, gzip.app and tar.app, for .zip, .gz, .tar and .tar.gz archives. Copy it to A:/zip. They are the PicoMite's programs, built from the same source, and need 7.00.00RC2 or later. They were tested on a Generation 3 with 8.00.00b7: archives made on a PC unpacked, and archives made on the board checked byte for byte on a PC. A path can have at most 127 characters, so extract an archive with very long names into a folder near the root. Built from apps/zip, with miniz 3.1.2 as released.
- **Doom, Heretic, Hexen and Quake (replaced 4 December):** Shift changes the code a held arrow gives, and the games took that for the arrow being let go, so an arrow held down to walk stopped when Shift was pressed to run; and an arrow, Del or F key pressed with Shift already held never reached the game. Each key is now the game's key whatever Shift and Ctrl do, and in Doom the strafe keys , and . go on strafing with Shift held. Found on the PicoMite from a user's report; this is its fix. doom.app and quake.app are now built with this version's SDK, as heretic.app and hexen.app already were. Tested: the key handling on a PC, the keyboard's reports replayed through the old and the new code of all four; on a Generation 3, each game started, and Quake, Heretic and Hexen saved their settings as they ended.
- **cpm (new, 5 December):** cpm.app, CP/M 2.2 on RunCPM, with RunCPM's drive A in cpm/A/0: CP/M 2.2's own programs (STAT, PIP, ED, ASM, DDT, SUBMIT and others), Microsoft BASIC-85, Z80 assemblers, the TE editor, and the ZEXDOC and ZEXALL tests. Copy it to A:/cpm. The screen is an 80 x 24 VT100 terminal, apps/vt100's, or an ADM-3A or a VT52; the arrow keys send WordStar's control keys, and F12 opens a menu to leave or to stop a program. It needs 7.00.00RC6 or later. Tested on a Generation 2: ZEXDOC's 67 tests pass, and DIR, STAT, PIP, SUBMIT, MBASIC with a random file, TE and the three terminals work; and on its USB keyboard the arrows and editing keys, Ctrl-C, the F keys and F12's menu all reach CP/M as they should. Not yet tried on a Generation 1. Microsoft BASIC's LPRINT prints nothing, as RunCPM leaves the BIOS's printer routine empty; PIP LST: prints to a file. Built from apps/cpm: RunCPM at a pinned commit, its files unchanged. A user asked for it.
- **radio (new, 7 December):** radio.app, with curl's cacert.pem beside it: internet radio stations and podcasts through the Colour Maximite 2's own sound, with the Wi-Fi module and OPTION WIFI. Copy it to A:/radio. It finds stations in the radio-browser directory and podcasts in Apple's, keeps your favourites and the volume in stations.txt, and plays a podcast's episode while it downloads it to A:/radio/pod, going on the next time from where you stopped. It plays MP3 and AAC (AAC-LC and HE-AAC; HE-AAC v2 in mono), sent as a plain stream over HTTP or HTTPS or as HLS, at the best rate a station offers: BBC Radio 3 at 320 kbit/s in stereo. On a station that keeps what it has sent, as the BBC's do for about six hours, B goes back by minutes or to a time of day. The screen is in MODE 7, worked from the keyboard or from a terminal on the serial console; an address after the comma plays that station with no screen. It needs 8.00.00b7 or later. Tested on a Generation 2 and a Generation 3, with the sound from the audio socket and through HDMI: a run of 30 minutes on the Generation 3 lost no sound and had no decoding error, and about nine in ten of the directory's stations play. The screen was worked from a terminal on the serial console: it is not yet tried from a keyboard on the machine, or on a Generation 1. It does not play to a Bluetooth speaker. Built from apps/radio of the PicoMite's repository, the same source as the PicoMite's radio.
- **licences:** the browser's, curl's and Hexen's licences are added, miniz's (4 December), RunCPM's (5 December), and dr_mp3's and the Helix AAC decoder's (7 December).
- **README.txt** for this version.

Every other program is the file of 8.00.00b5's zip: none has changed, but for doom.app and quake.app (4 December, above). zeptoforth's console shares the terminal's code, but zeptoforth.app is still 8.00.00b5's: its saved images would have to be made again with a new one, so the terminal's two fixes reach it in a later release. micropython.app is the same build but for usqlite (above).

### Tested

**8.00.00b7's release file** (CMM2_MMBasic_8.00.00b7.bin), written to each board in one session (full erase, write, verify), its options saved first and loaded back after. The Generation 2 and the Generation 1 ran the file as first built, which differs from this one only in how a sound that is stopped fades out (see Fixes); the Generation 3 ran this one:

On a **Generation 2** (480MHz, with the plug-in Wi-Fi module and Bluetooth on; the console at 460800 baud). Its options came back unchanged.

- **The test suites,** in OPTION DEFAULT MODE 1,8: the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 (117 programs) gave what this board gave that afternoon, apart from the two that print the version; the PicoMite tests the same (the AFFINE and SPAN test picks its cases at random: no wrong pixel); the crash tests all passed. The corpus (247 programs) and the PicoMite's test files (61) gave what the Generation 1 gave under 8.00.00b6, apart from what differs between the boards (their names, free memory, speeds and the size of the SDRAM) and thread8, which now runs to its end (THREAD SIZE's empty first argument, see Fixes); SP Tools 686 of 727, as before.
- **The programs:** the files of the zip that are new or changed since 8.00.00b6's were fetched onto the card by curl.app, and every file of the zip then had its right size. Each program started once from the prompt with no error, Hexen and the web browser among them; the Amiga asked for the Kickstart a user supplies, as its chapter says.
- **curl's tests:** 41 of 41. A first run lost the three that fetch https://example.com to the board's clock: two of the corpus's programs set the date back to early 2026, before the site's certificate, and curl's own clock test puts it right. **The network under load:** eight downloads of 8MB in a row, each in 11.5 to 23.9 seconds, with Bluetooth on.
- **RAM FILE LOAD** from inside a running program, once from a GOSUB in a FOR in a DO and once from a SUB with LOCALs called by a FUNCTION: the program went on as it was, with its loops, its returns, its next DATA item, ON ERROR IGNORE, four OPTIONs, SETTICK, ON KEY, an open file, a sprite and the framebuffer. These are the four open items of a review of the WebMite 7.00.00 (C14 to C17), which the Colour Maximite 2 never had: its RAM FILE LOAD clears nothing.
- **A CSUB with THREAD YIELD,** made by mmb2csub: a counting thread ran 326,328 times during it, and 220 times during the same CSUB without the yield; both totals right.
- **STEPPER:** the Stepper reference's example of a circle of 36 arcs, and of 36 chords, measured again (see The manuals).

On a **Generation 1** (400MHz, with the plug-in Wi-Fi module; the console at 115200 baud), written over 8.00.00b6. Its options came back unchanged.

- **The test suites,** under the board's own options and compared byte for byte with 8.00.00b6's run on it: the thread tests match (OFF, ON and SHADOW); tests/cmm2 112 of 117 the same, the PicoMite tests 4 of 6, the corpus 235 of 245 and the test files 54 of 61; the crash tests all passed; SP Tools 686 of 727. 8.00.00b6's run had other options (DEFAULT MODE 8, MAXCTRLS 20, SD TIMING FAST): under those, every test that differed gave what it gave then, apart from the version, the keyboard's option line, the AFFINE and SPAN test's random cases, the benchmarks' times (all within 3%) and thread8 (as above).
- **The programs:** each started once: Doom, ScummVM, the 386 PC, the C compiler and a program compiled with it, the NES, Heretic, Hexen, the Spectrum, CPC, C64, Atari, Apple //e, TRS-80 and BBC Micro, vt100, zeptoforth (its Generation 1 file), WordGrinder, sc-im, the SQL sample and curl; Quake, the Amiga and the web browser refused with "Needs a G2", as they should. Hexen's timed demo, with the sound off, ran at 88 frames a second. MicroPython, the first program started after the test suites, stopped with "Needs 3500 KB, 2744 KB free in one block"; it started after a restart (the known problem below).
- **curl's tests:** 41 of 41 (a first run lost the same three as on the Generation 2, to the same date). **The network under load:** eight downloads of 8MB in a row, each in 4.6 to 4.7 seconds (about 1.7MB a second).
- **RAM FILE LOAD and the THREAD YIELD CSUB:** as on the Generation 2 (the counting thread 262,283 times with the yield, 330 without).

On a **Generation 3** (480MHz, with the plug-in Wi-Fi module, OPTION SD TIMING FAST, and the picture and sound through HDMI; the console at 115200 baud). Its options came back unchanged.

- **The fade:** the Twinkle, Twinkle of PLAY SAMPLE's example, heard through HDMI, where the click was loudest: much better than under the file as first built.
- **The test suites,** in OPTION DEFAULT MODE 1,8: the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 (117 programs), the PicoMite tests, the corpus (247 programs) and the PicoMite's test files (61) gave exactly what this board gave that morning under the file as first built, apart from the times and speeds that programs print (all within 3%), the AFFINE and SPAN test's random cases and a Wi-Fi scan's signal strengths; the crash tests all passed; SP Tools 686 of 727, as before.
- **The programs:** the zip's files were written on a PC to a freshly formatted card, and the board found every one the right size. Each program started once from the prompt with no error, Hexen and the web browser among them; the Amiga asked for the Kickstart a user supplies, as its chapter says.
- **curl's tests:** 41 of 41. The check that the list of certificate authorities curl fetches from curl.se is at least 200KB was out of date: curl.se's list became 189KB that morning. **The network under load:** eight downloads of 8MB in a row, each in 3.9 to 4.0 seconds (about 2MB a second).
- **RAM FILE LOAD and the THREAD YIELD CSUB:** as on the Generation 2 (the counting thread 340,753 times with the yield, 379 without).

**8.00.00b6's release file,** which has everything in 8.00.00b7 but the changes since (the network's review fixes, files, STEPPER, TLS, the prompt and the programs' new builds):

On a **Generation 1** (400MHz, with the plug-in Wi-Fi module and OPTION WIFI set: it joined at start-up), written fresh. The options file saved under 8.00.00b5 loaded back unchanged.

- **The test suites,** run under the options 8.00.00b5's run on this board had (OPTION SD TIMING FAST, DEFAULT MODE 8, MAXCTRLS 20) and compared with that run byte for byte:
  - tests/cmm2 (117 programs, one new: the SORT test, which passed). 112 of the other 116 gave exactly what they gave under 8.00.00b5. The other four differ as intended: JSON$() stops at 64 levels where it went to 100, the recursion test goes 20 levels deep where it went 18 (the smaller stack guard), and two print the version.
  - the PicoMite tests (6 programs): the same, apart from the AFFINE and SPAN test, which picks its cases at random (no wrong pixel in either run).
  - the crash tests: all passed.
  - the corpus (212 programs that 8.00.00b5 ran): 202 the same; nine differ only in the times or speeds they print, all within 3%; one is a test that has itself changed since. Of the 33 programs added to the corpus since then (most of them thread tests from the C translator's side), 25 match; three use what the Colour Maximite 2 does not have (the PicoMite's framebuffer 2, a PC's serial ports, FORMAT$'s C formats), three are refused with other words (an error in a thread is reported with its line numbers here), one waits for a second line of input the test runner cannot see is wanted, and one uses `THREAD SIZE , 48`, with the stack left out, which is "Syntax" here.
  - the PicoMite's test files (61 programs): 56 the same, five differing only in times, the version and the free memory (which the thread tests' OPTION COMPILE ON reduces by 1MB until the next restart, as before).
  - SP Tools: 686 of 727, the same results as under 8.00.00b5 (the rest need a USB flash drive).
- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW.
- **OPTION SD TIMING** with a program in memory: FAST, NORMAL, and OPTION DISK LOAD of options with FAST in them each restart to the prompt with the option set and the program still there.
- **The update from 8.00.00b5,** as a user does it: 8.00.00b5 written fresh, a library (using EOF( LOF( INPUT$( ) loaded and saved to a .lib file, two options set (OPTION COLOURCODE OFF, OPTION DEFAULT MODE 8) and saved with OPTION DISK SAVE; then 8.00.00b6 written without a full erase, and the options loaded. The library was kept and worked, the .lib file loaded and worked, and the options came back (the default mode as 8 with 8-bit colour).
- **curl's tests** (every example of the App User Guide's curl chapter, against a test server on a PC and public sites, its error codes, Ctrl-C and a wrong clock): 41 of 41 passed.
- **The network under load:** eight downloads of 8MB in a row from a PC on the network, through curl.app's bench, each in 5.8 to 6.3 seconds (about 1.3MB a second), the board answering pings after each.
- **The programs,** each started once from the prompt: Doom (with Freedoom), the Apple //e, the CPC, the C64, vt100 and zeptoforth for the G1 started with no error; curl.app printed its version; Quake and the web browser refused with "Needs a G2", as they should.

On a **Generation 3** (V1.1, 480MHz, with the plug-in Wi-Fi module), written fresh. Its options came back unchanged.

- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW (in OPTION DEFAULT MODE 1,8, as they are written for).
- **tests/cmm2** (117 programs): 108 of the 116 that 8.00.00b5 ran gave exactly what they gave then; JSON$()'s 64 levels, the recursion test's 20 and the version differ as on the Generation 1; the JPEG test now loads the progressive picture that 8.00.00b5 refused; the GPIO names test passes where 8.00.00b5's run had an old copy of it; and the four that check the default mode's size gave 8.00.00b5's output in its DEFAULT MODE 8.
- **The PicoMite tests and the crash tests:** as under 8.00.00b5.
- **curl's tests:** 41 of 41 passed.
- **The network under load:** eight downloads of 8MB in a row, each in 5.0 to 5.4 seconds (about 1.5MB a second).
- **The web browser** (in DEFAULT MODE 18,16): mather.host, its Colour Maximite 2 page, Wikipedia's article on the Maximite, text.npr.org, lite.cnn.com and gnu.org, each loaded in full and the network up after each, in 7.0, 8.7, 11.1, 5.7, 6.0 and 23.3 seconds.

On a **Generation 2** (480MHz, with the plug-in Wi-Fi module and Bluetooth on: OPTION RADIO BOTH; the console at 460800 baud), written over 8.00.00b2. The options file saved under 8.00.00b2 loaded back unchanged.

- **Threads:** the 39 thread tests match with OPTION COMPILE OFF, ON and SHADOW.
- **tests/cmm2, the PicoMite tests and the crash tests:** as on the Generation 3, apart from its full colour levels and the board's own name and options.
- **The programs:** the whole zip, fetched onto the card by curl.app from a PC on the network; each started once from the prompt with no error, or asked for the ROMs a user supplies, as its chapter says.
- **curl's tests:** 41 of 41 passed. **The network under load:** eight downloads of 8MB, each in 10.5 to 22.4 seconds (0.35 to 0.75MB a second, with Bluetooth on). **The web browser** (MODE 9,16): the same six sites, in 8.1, 6.2, 16.8, 4.1, 3.8 and 6.3 seconds.

**The changes since, on a Generation 2,** each on its own build:

- **The network's review fixes:** MQTT with no connection; four runs of a lookup given 1ms, their late answers ignored, no restart; WEB NTP; WEB UDP SEND to a missing name, a bad port, then a good one; Ctrl-C in WEB PING; OPTION WIFI's long fields refused; the PicoMite's MQTT test against its broker (a 203-character message whole with one interrupt, a refused subscription, 8 messages at QoS 1, an oversize one refused); its web server test (a POST in two pieces read whole, a page grown by 776 bytes sent whole, a buffer of 0 refused, an {expression} error then three good pages); telnet commands at the start, in the middle and in a subnegotiation.
- **Files:** ordinary paths as before, 127 characters working and 128 refused, long names and deep folders refused at the prompt, in FILES, KILL, DIR$, MM.INFO, RUN, COPY and KILL of a pattern, #INCLUDE from a sub-folder and CHDIR ".." at the root; TFTP with a long name in a deep folder refused and the board still up; crafted WAV, FLAC, MOD, PNG and sprite files refused, and BLIT MEMORY of a 32767-pixel row. Then threads (39 tests, three ways), tests/cmm2 (117, the same as that morning's run), the PicoMite tests, the crash tests and SP Tools (686 of 727) as before.
- **STEPPER:** the semicircle above, 3.40 seconds at F3000; at F6000 an arc reaches 71mm/s, the planner's limit of 70% for arcs.
- **The C compiler:** ten programs that test the new translations (DIM ... AS, structures, #INCLUDE with #DEFINE, single-line IF blocks, PLAY MODSAMPLE, the framebuffers) and the 3,213-line eclipse program each gave the same output compiled as interpreted, byte for byte (the eclipse program 0.93 seconds compiled, 6.24 interpreted); a C example compiled and ran. The PC3's own tests of the translator, 223 of them, passed.
- **Hexen,** with the 4-level demo WAD: loading in 9 seconds, play at 35 frames a second, its timed demo at 110, its settings and saves folder made.
- **Heretic:** its saves folder made at the start.
- **TLS:** a test build that let WEB TCP CLIENT WRITE write 6,000 bytes at a time sent 20,000 bytes to a server on a PC: without the fix 20,861 bytes arrived, wrong from byte 8,192; with it all of them, right.
- **The prompt:** the cursor read through the debugger after each command, over the run of programs that had put it on the status line: always above it.
- **STEPPER's arc limit:** the arc tests at 1000mm/s^2 (above), and the rest as before.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE):** in the main program 19,640 at the top, 13,840 five FUNCTION levels down and 9,480 ten down; in a default thread 13,672, and 7,872 five down; THREAD FREE 15,530,240 (HEAP 15,719,168). A FUNCTION that calls itself until "Stack overflow": the last STACK FREE read before it -272 in the main program (at level 24) and -136 in a thread (at level 17).
- **THREAD SIZE:** `, 48`, `, , 6`, `,48` and `20, , 6` accepted; the thread suite (98 programs with OPTION COMPILE OFF, ON and SHADOW) gave what it gave that morning, and the crash tests all passed.
- **COM3:** with OPTION CONSOLE SCREEN, text both ways on COM3 at the console's speed and at 115200, the console back at 460800 after each program, after an error with COM3 open too; without it, still "Serial Console must be disabled".
- **MicroPython's SQL:** 100,000 rows made on the card; ORDER BY over all of them, which 8.00.00b5's micropython.app failed with "out of memory", in 5.0 seconds; CREATE INDEX in 7.6 seconds; the pool's most in use 330KB of its 2MB; ANALYZE an error; Ctrl-C 3 seconds into a statement that would run for many minutes, caught as KeyboardInterrupt 0.16 seconds later, the database still answering.
- **Heretic:** its settings written in its folder.

### Known problems

- **The web browser is new.** It has been used on a Generation 2 and a Generation 3 with the plug-in Wi-Fi module. Some tearing of the picture remains while a page loads. Some pages put parts over each other: gnu.org's fundraising banner of December 2026 draws its two buttons over its last lines of text. Dashed and dotted borders are drawn in the wrong colour on three of their sides.
- **Hexen is new,** and has been played only in its demo version, on a Generation 2 and a Generation 1: saving, loading and the hubs' travel between maps have not yet been tried with a full hexen.wad.
- **FRAMEBUFFER WARPH, WARPV, AFFINE and SPAN in a compiled program** stop it with "not available on this machine": the firmware's commands read BASIC arrays, which a compiled program does not have. The interpreter runs them as before.
- **MM.INFO(STACK FREE) and MM.INFO(THREAD FREE) in a compiled program:** CC refuses STACK FREE, and takes THREAD FREE as MM.INFO(THREAD n) with FREE a variable, so it gives a wrong answer without an error (a compiled program has no threads). The translator's next update has both.
- **MM.VER and MM.INFO(VERSION) in a compiled program** are 8.000003, the PicoMite version the translator follows, not the firmware's (8.000007 in the interpreter): the runtime that CC's programs use gives its own. It is to give the firmware's in the next beta.
- **Threads are new.** They have run their tests on all three generations, but few programs have been written for them yet.
- **Loadable programs, the C compiler's programs and MicroPython do not use threads.**
- **A statement that takes a long time holds every thread** until it ends: a COPY of a big file, LOAD PNG, the SD card's and USB drive's transfers.
- **No Generation 3 with the module on its board has been made yet.** Its path has run only in a test build that took a Generation 3 without the module for one with it.
- **Opening the console's own port as COM1 or COM2 under OPTION CONSOLE PORT** in a program has not been tried on a board since 8.00.00b3's OPTION CONSOLE change (COM3, the usual one, has: see Fixes).
- **A large loadable program on a Generation 1 after many BASIC programs** can stop with "Needs n KB, n KB free in one block"; it starts at once after a restart.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms without letting the MOD player in.
- **FRAMEBUFFER WARPV a column at a time over a whole 800 x 600 page** is slow, and so is AFFINE of a large page in the 12 and 16-bit depths on a Generation 1.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **A Bluetooth keyboard does not type into a loadable program,** and a Bluetooth speaker does not play its sound.
- **The Bluetooth serial device:** a Bluetooth LE module passes on only part of a long burst at 115200 baud (the module's limit): send in pieces or more slowly.
- **MicroPython on a Generation 1** has about 1.6MB for Python; two of the book's games can run out of memory after the examples before them in one long session (each runs after Ctrl-D).
- **The WebMite's own example programs** have not all been tried yet.
- **A Generation 3 can reset when its HDMI cable is unplugged.** The next board has a fix.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00b7. New in it: OPTION DEFAULT MODE's depth; LOAD JPG's progressive pictures; SORT's stability, speed and memory; JSON$'s limit of 64 levels; the stack's figures (Subroutines and Functions, Appendix R); THREAD EXIT and THREAD STOP in an interrupt routine; MM.INFO(STACK FREE) and MM.INFO(THREAD FREE), and where THREAD START's memory comes from; the network while a loadable program runs, and the web browser and curl (the WiFi chapter, the introduction and Appendix O); Hexen (Loadable Programs, in Using MMBasic, and Appendix O); and SPI OPEN's speeds (Appendix D).
- **The MMBasic Threads User Manual** (before, the Colour Maximite 2 Threads User Manual) covers the PicoMite too, and has THREAD YIELD for CSUBs, THREAD EXIT in an interrupt routine, the new stack figures, and MM.INFO(STACK FREE) and MM.INFO(THREAD FREE) (How much is left, in Memory and Limits).
- **The App User Guide:** Hexen, in the chapter now called Doom, Heretic and Hexen (with its keys, and Heretic's look and fly keys); the new chapter The Web Browser; and curl's chapter brought up to date (Ctrl-C while it prints, option files written by PRINT #, file: addresses, more error codes). Since 4 December: the new chapter Archives: zip, unzip, gzip and tar; since 5 December, the new chapter CP/M; since 7 December, the new chapter Internet Radio.
- **Colour Maximite 2 Loadable Programs:** the services' version 23 (Pictures, in The Screen) and the network while a program runs.
- **The C Compiler guide:** #DEFINE, the four raster commands that a compiled program cannot run, and the zip's name. The 386 PC Emulator guide is unchanged.
- **The Stepper reference:** its example of corner blending measured again, now that arcs keep to their feed rate: a circle of 36 G2 arcs, or of 36 G1 chords, runs at the full feed from the third segment to the last (it said 73 to 98% of the feed for the arcs, 80 to 97% for the chords).

### Licences

The firmware's own licence (LICENSE) is unchanged, and it adds no third-party code: the changes to picojpeg, upng, lwIP's TLS layer and the cyw43-driver are noted beside them. The new programs bring their own: the web browser NetSurf (GNU GPL version 2) with its libraries (MIT), FreeType (the FreeType licence), the DejaVu fonts (their own free licence) and nanosvg (the zlib licence); curl (the curl licence), Mbed TLS (Apache 2.0), zlib, and Mozilla's certificate list (MPL 2.0); Hexen, frank-idtech1 and the Chocolate Doom code it is made from (GNU GPL version 2); zip, unzip, gzip and tar (MIT), with miniz (MIT); CP/M: RunCPM (MIT), CP/M 2.2 free to pass on by permission of DRDOS, Inc., and the other programs on its drive A their authors', named in its 1STREAD.ME; and the internet radio (MIT), with dr_mp3 (public domain or MIT No Attribution), RealNetworks' Helix AAC decoder (the RealNetworks Public Source License), the Spleen font (BSD 2-Clause) and curl's libraries. Each is in the zip's licences folder, and the App User Guide's Appendix A lists them. The source of each is named in its folder's make.py in the firmware's repository; the radio's is apps/radio and apps/codecbench of the PicoMite's repository (github.com/UKTailwind/PicoMite). The licences of the WiFi and Bluetooth code in the firmware are as in 8.00.00b5's notes: BTstack's and the cyw43-driver's copy allow use "solely for personal benefit and not for any commercial purpose".

## 8.00.00b5 (26 November 2026)

*26 November 2026. Compared with 8.00.00b4, the last version released.*

*Later on 26 November the release's .bin was replaced by one in which THREAD WAIT inside THREAD HOLD lets go of the hold while it waits, a Back Shed user's request (see Threads below), and the User Manual, the Threads User Manual and these notes with it. Nothing else in the firmware changed. The new .bin is built from v8-dev a2db2ec; the tag v8.00.00b5 stays at the first .bin's source (311624c).*

This is the fifth beta of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum. 7.00.00RC6 remains the last release of version 7.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00b5 brings:

- **Threads.** A SUB can run alongside the main program, for as long as it likes, with its own loops, LOCAL variables and PAUSEs. THREAD START starts one; up to sixteen run at once, sharing the processor a millisecond at a time. A program can sit in INPUT while threads keep the screen moving, play a tune, read a sensor or wait on the network. There is a new manual for them, the Colour Maximite 2 Threads User Manual.
- **FRAMEBUFFER AFFINE and SPAN** (and PAGE AFFINE and SPAN): a picture turned and zoomed, a floor drawn in perspective, and each row copied between two columns, in one command each. They are the PicoMite's two new commands, so a program that uses them runs on both.
- **A faster web server.** WEB TRANSMIT FILE sends a large file at about 680 KB a second, where it took half a second for each 1.4 KB.
- **The DS3231 clock and the processor's clock set each other** at the start-up, and WEB NTP sets the DS3231.
- **The sound's left and right are the right way round.** Since the first boards the left channel has come out of the right speaker.
- **Fixes:** a board that stopped at RUN after a TLS connection, a band of wrong pixels after MAP SET in the 4-bit modes, errors that were skipped after a web request, BLIT RESIZE a pixel out, the time going to the year 2074 after TIME$ =, and others below.

### Before you update

**From 8.00.00b4:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are kept in the same form as in 8.00.00b4, so a file saved under 8.00.00b4 loads into 8.00.00b5, and one saved under 8.00.00b5 loads into 8.00.00b4. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept and works as before, and .lib files and flash slots saved by 8.00.00b4 load: THREAD is a new command, but it was added at the end of the table, so no other token has moved. The loadable programs' services are unchanged (version 22).

**A program with a SUB or a label named `thread`** must give it another name: THREAD is now a command. Variables, arrays and FUNCTIONs of that name are not affected.

**If your speakers are wired to suit the old firmware,** with left and right swapped at the plug or in a cable to make them come out right, undo that: 8.00.00b5 puts the left channel on the socket's tip, as a standard stereo plug expects.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00b5_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00b5 too.

**Going back to 8.00.00b4:** write it as you wrote this one, and OPTION DISK LOAD the same options file. A library or flash slot saved under 8.00.00b5 from a program that uses THREAD does not run under 8.00.00b4, which has no such command.

CMM2_Programs_8.00.00b5.zip holds the same programs as 8.00.00b4's zip. Only the SQL sample is new (sql/computers.bas and computers.db: see The programs) and README.txt.

### What is new

#### Threads

A thread is an ordinary SUB that runs alongside the main program. The firmware shares the processor between the main program and its threads, a millisecond at a time, and the switch from one to the next always comes between two statements.

```
Dim Integer beats

Sub Heart
  Do
    Inc beats
    Pause 500                     ' the rest of the program runs meanwhile
  Loop
End Sub

Thread Start 1, Heart
Do
  Text 0, 0, "Beats: " + Str$(beats) + "  "
  Pause 100
Loop Until Inkey$ <> ""
End                               ' the threads stop with the program
```

Threads suit work that goes on by itself: a clock in the corner of the screen, a tune played note by note, a sensor read every second, a game's aliens each moving on its own, a long calculation while the screen stays alive, a network request while the user types. Interrupts remain the tool for a quick answer to an event.

| Command | What it does |
|---|---|
| THREAD START n [SIZE kb] [LOCALS m] [NEST d] [PRIORITY p], sub [, argument ...] | Starts thread n (1 to 16) running the SUB, with its arguments by value |
| THREAD EXIT, THREAD STOP n | Ends the thread that runs it, or thread n |
| THREAD YIELD | Gives up the rest of the time slice |
| THREAD PAUSE n, THREAD RESUME n | Holds thread n, and lets it go on |
| THREAD SLICE ms | The time slice, 1 to 100 ms (1 at RUN) |
| THREAD PRIORITY n, p | Thread n's priority: the time slices in its turn, 1 to 10 |
| THREAD SIZE kb [, locals [, nest]] | The stack, local variables and depth of loops and calls of later threads |
| THREAD LOCK k [, timeout], THREAD UNLOCK k | One thread at a time between them (16 locks): the mutex of other systems |
| THREAD HOLD, THREAD RELEASE | No other thread runs between them |
| THREAD WAIT n [, timeout], THREAD WAIT FLAG f [, timeout] | Waits until thread n has ended, or until FLAG(f) is 1 |
| THREAD LIST | Each thread's line, state and stack |
| MM.INFO(THREAD), MM.INFO(THREAD n), MM.INFO(THREAD LOCK k) | The running thread's number, thread n's state, and the thread that holds lock k |

How they behave:

- **A statement is never split.** INC total in two threads never loses a count, a PRINT prints all its items together, and a LINE or BOX is drawn whole. Two statements that must go together need a lock (THREAD LOCK) or a hold (THREAD HOLD).
- **THREAD WAIT inside THREAD HOLD lets go of the hold while it waits,** and takes it again when the wait ends, as a condition variable's wait does in other languages. A thread can test a shared queue, clear its flag and wait as one step, with no other thread coming in between; the Threads User Manual's queue between threads is written this way. (In the .bin first posted it was an error.)
- **A thread that waits uses no processor time.** PAUSE, INPUT and LINE INPUT, the waits for a frame (FRAMEBUFFER WAIT, PAGE COPY ...,B, MAP SET and the others), SYNC, TEMPR(), the WEB and BLUETOOTH commands, THREAD LOCK and THREAD WAIT all let the other threads run meanwhile.
- **Each thread has its own** LOCAL variables, FOR and DO loops, SUB and FUNCTION calls, ON ERROR setting, place in the DATA, print position, colours, font and write page. Global variables, the screen, files, the keyboard and everything else belong to the whole program.
- **An interrupt routine runs in the thread that set it up** (SETTICK, SETPIN, ON KEY and the rest), with that thread's colours and print position.
- **The network and Bluetooth each belong to one thread.** The main program may use them first to set up; the first other thread that uses one has it until that thread ends.
- **An error in any thread ends the program** and says where it was ("Error in thread 3, line 40"). After an error or Ctrl-C each thread's line and state is listed.
- **A program without threads runs as before,** and as fast. A switch between threads takes about 5 microseconds.
- **OPTION COMPILE ON and SHADOW** work with threads.
- **Memory:** a thread takes about 26 KB at the default sizes (a 20 KB stack, 48 local variables, loops and calls 20 deep), and THREAD START n SIZE 12 LOCALS 8 NEST 4 makes one of about 14 KB for a simple job.

The **Colour Maximite 2 Threads User Manual** (28 pages, posted with this release) describes them in detail: starting and ending threads, how they take turns, sharing data safely (with the lock as a mutex, how to try one without waiting, a queue of messages between threads, and a table of the names other systems use), interrupts, the network, errors and debugging, memory and limits, and five complete programs. The User Manual has the commands in its reference, an overview in the new Appendix R, and THREAD in HELP.

Threads are new and touch the centre of the interpreter. Reports of programs that behave differently, with or without threads, are especially welcome for this beta.

#### FRAMEBUFFER AFFINE and SPAN

```
FRAMEBUFFER AFFINE from, to, u%(), v%(), du%(), dv%() [, step] [, first] [, left] [, width] [, edge] [, transparent]
FRAMEBUFFER SPAN from, to, left%(), right%() [, step] [, first] [, fill] [, transparent] [, outside]
PAGE AFFINE from TO to, ...
PAGE SPAN from TO to, ...
```

The PicoMite's two new raster commands, beside FRAMEBUFFER WARPH and WARPV.

- **AFFINE** reads each row of the destination along a straight line of the source, in 16.16 fixed point. One set of values turns and zooms a whole picture; a set for each row draws a floor in perspective (the "Mode 7" of the games consoles); `left` and `width` make a window that turns a sprite. `edge` and `transparent` are as WARPH's.
- **SPAN** copies, on each row, the columns from `left` to `right` (or, with `outside`, the others), and leaves or fills the rest: a picture seen through a circle, a wipe from one screen to another, a shape cut out.
- **The buffers** are WARPH's: the PicoMite's letters N, L, F, 2 and T in the 4-bit colour depth, N (page 0) and F (the framebuffer) in 8, 12, 16 and 32 bits, and page numbers in the PAGE form. They are refused in the 1-bit depth.
- **More than the PicoMite's:** the source and the destination may be of different sizes, so a framebuffer larger than the screen is a larger map; and the 12, 16 and 32-bit depths.
- **Speed** on a Generation 1: a 320 x 240 screen through AFFINE takes 4.4 ms in 8 bits and 4.9 ms in 4 bits at any angle, a floor 3.0 to 3.3 ms, and SPAN 0.2 to 1.9 ms. An 800 x 600 page takes 17 ms in 8 bits read in order, 100 ms when it is shrunk, and far longer in 12 and 16 bits.

The User Manual has them under FRAMEBUFFER and PAGE, each with an example, and in the chapters Video Modes and Game Features. The PicoMite's warp_demo.bas, with eight scenes now, runs unchanged under OPTION PICOMITE VGA at 59.6 to 59.9 frames a second on a Generation 1.

#### The network

- **WEB TRANSMIT FILE is far quicker.** The web server's data was never pushed out after it was written, so each piece waited half a second for a timer: a 40,000-byte file took 13.75 seconds. Large files were also sent one piece for each acknowledgement, which a client holds back. A file of 1,000,000 bytes now takes 1.41 seconds, about 680 KB a second, and arrives identical. A client that takes it slowly gets it all, and one that hangs up is let go after 5 seconds without progress.
- **A large file no longer arrives cut short.** The wait for an acknowledgement gave up after a fraction of a second, so one that was delayed ended the transfer: a 40,000-byte file arrived as 1,556 to 4,380 bytes, and the program then stopped with "The file/directory object is invalid". The wait is now 5 seconds without progress, and a transfer that times out returns to the program.
- **A waiting packet is taken within 1 ms** while a program runs, where it waited for OPTION USB POLLING's tick (2 ms by default). Nothing is added to a statement's time.
- **WEB NTP sets the DS3231** as well as the processor's clock (see the clock, below).
- **WEB TCP INTERRUPT 0** switches the web server's interrupt off, as WEB UDP INTERRUPT 0 does. It was the error "Line number".
- **A Generation 3 V1.2 built without its WiFi module** says "No module on this board: OPTION RADIO NONE" once, sets that option, and starts without looking for the module again. OPTION WIFI or OPTION RADIO turn the search on again.

#### The clock

With OPTION DS3231 ON, a board whose processor's clock had lost the time asked for the time and date at every start-up, even when the DS3231 held them, and the answer did not reach the DS3231.

- **At the start-up** a sensible time in the DS3231 goes into the processor's clock, and if only the processor's clock kept the time it goes into the DS3231. The question comes only when neither has a sensible time, and the answer sets both.
- **The question comes before MM.STARTUP and AUTORUN.** It came after them, so not until an AUTORUN program had ended.
- **A DS3231 that lost its power or does not answer** is no longer copied into the processor's clock (it gave 01/01/00, or a time such as 45:85:85).
- **WEB NTP sets the DS3231 too.** Before, the DS3231's old time came back at the next prompt, RUN or hour.

#### Fixes

- **A board that stopped at RUN after a TLS connection.** When a server closed a TLS connection before it had sent any data, the firmware kept a pointer to a connection that had been freed, and still showed it as connected. The next WEB CLOSE TCP CLIENT, WEB OPEN or RUN closed freed memory, and if that memory had been used again the board stopped until it was reset. Many servers close an idle connection after about 10 seconds. A WEB TCP CLIENT REQUEST on such a connection now says "No connection".
- **MAP SET in the 4-bit modes** (and the 8-bit modes whose rows are shown four times) showed a band of wrong pixels a few lines high near the top of the screen each time, visible in a program that sets its colours for every frame. The colours are now loaded while the frame is blanked.
- **Errors skipped after a web request.** A request to the web server while a program ran left the program's errors skipped without a message, for the rest of the run, unless the program had used ON ERROR SKIP itself.
- **BLIT RESIZE** in the 4-bit modes showed the edges of blocks a pixel late at scales that are not a power of two.
- **TIME$ = "hh:mm:ss"** after DATE$ = (with OPTION DS3231 ON) set the year to 2074 until the clocks were next copied, and DATE$ = put the time of day back to when the clock was last read (20 seconds back after a PAUSE 20000).
- **WEB TLS CA and WEB TLS NOVERIFY with a TLS connection open** changed the certificates under a connection that was using them. They are now refused ("Close the TLS client connection first", or "Close the MQTT connection first").
- **WEB UDP followed by a word that is neither INTERRUPT nor SEND** did nothing, without a message, so a typing mistake sent nothing. It is now "Invalid syntax".
- **SQL( with a string + in an argument** returned a string, or failed with "Expected a number".
- **LIBRARY LOAD in a program started by CHAIN, FLASH CHAIN or RAM CHAIN** wiped the variables that CHAIN had kept. It is now the error "Invalid in a chained program".
- **MKDIR of a directory that exists** said "Access denied due to prohibited access". It now says "The file or directory already exists", and so does RENAME to a name in use.
- **JSON$() with very deep nesting** could take more stack than the firmware keeps free. It reads 100 levels at most (it was 128); deeper data is "Invalid JSON data".
- **MM.VER** is 8.000005.

### What behaves differently

- **Sound: left and right have changed places,** on every generation and for every kind of sound (PLAY TONE, SOUND, WAV, FLAC, MP3, MOD files and their effects, speech, DAC 1 and DAC 2, DAC START, and the loadable programs' sound). The left channel now comes out of the left speaker. "DAC 1 is the left channel", as the manual has always said, is now true. A Generation 3's HDMI sound was already right and is unchanged.
- **THREAD is a command,** so a SUB or a label named `thread` no longer works, as with any command's name: give it another name. A variable, an array or a FUNCTION named `thread` still works.
- **A recursive FUNCTION can go one or two levels less deep** before "Stack overflow" (of about forty with OPTION COMPILE OFF), and a program that comes within 6 KB of the stack's end, where it was 4 KB, is told so at the prompt. LOAD PNG was found to use more than the 4 KB that was kept free.
- **JSON$()** reads at most 100 levels of nesting (it was 128).
- **LIBRARY LOAD** in a chained program is an error.
- **WEB TCP INTERRUPT 0, WEB TLS CA and NOVERIFY with a connection open, and WEB UDP with an unknown word** each behave as Fixes says. A program with a line such as `WEB UDP SERVER PORT 47999`, which is not a command (the port is set by OPTION UDP SERVER PORT) and did nothing, now stops there with "Invalid syntax".
- **MKDIR and RENAME** onto a name that exists give a different message.
- **With OPTION DS3231 ON** the start-up asks for the time only when both clocks have lost it, and before MM.STARTUP and AUTORUN.
- **A Generation 3 V1.2 without its module** sets OPTION RADIO NONE by itself.
- **The SQL sample's column cpu is named processor** (sql/computers.bas and computers.db), as on the PicoMite, where a line in a TYPE block that begins with a command's name is read as that command.

### Structural changes

For those who build the firmware or study its source:

- **Threads** are Src/Thread.c (in flash bank 2) with hooks in the interpreter: 14.6 KB of flash and 1.4 KB of RAM in all. docs/Threads_Plan.md has the design, what was built at each stage and what was measured.
  - A thread runs on a C stack of its own in the heap. ThreadSwap moves the main stack pointer and the registers a C function must keep. The switch is made only at the statement's tail, when the 1 ms tick has flagged the end of a slice (IntReady.tick) or the thread waits.
  - The interpreter's FOR, DO, GOSUB, SUB, error and DATA stacks, the temporary-string list and the local variables' list are now pointers (forstack, dostack, gosubstack and the rest, each with its `_main` array), re-pointed at a switch. Each thread has its own range of local-variable slots (LocalBase, LocalLimit).
  - The compiler's bind caches get a new event at every switch (BindsStale), so that a compiled statement never uses another thread's variables.
  - PAUSE waits on the microsecond clock; the frame waits are one function (ThreadFrameWait); the network's and Bluetooth's waits yield (NetYield, made by tools/net_yield.py from the PicoMite's files).
  - An interrupt's routine is recorded with the thread that set it up (ThreadIntOwn), and the scan takes a source only if its owner can take it now (IntMay).
  - The stack check reads the running thread's own floor. STACK_GUARD is 6 KB (it was 4 KB).
  - tests/threads has 34 programs with their expected output, and tools/threadcheck.py runs the quick check.
- **AFFINE and SPAN** are in Src/Warp.c beside WARPH and WARPV, entered through the same call (WarpCommand), and share their handling of the buffers, the edge, the transparent value and the GUI cursor. tests/host/affine_host.c compiles the core on a PC against a pixel model.
- **MAP SET** asks the merge's interrupt for the load (Rgb121ClutPending, Rgb121ClutLoad in Src/Rgb121.c). Without a merge MAP SET loads the table itself, as before.
- **The sound's channels** have one definition in Inc/Audio.h (DAC_LEFT is DAC channel 2, DAC_RIGHT channel 1), used by every place that writes the DACs.
- **The web server** (Src/net/picomite/MMtcpserver.c): tcp_output after each write, and tcp_server_stream for large files. The TCP client's tcp_client_err clears its reference for every error, ERR_ABRT included. These two are the Colour Maximite 2's own; the PicoMite has been told of both (its issues #165 and #166).
- **The clock's start-up** is ClockStart, ClockSensible and DS3231_PutClock in Src/MM_Misc.c.
- **The flash:** bank 1 was full. PLAY MODSAMPLE's parser and the table of HELP's topics moved to bank 2, which leaves 5.7 KB free in bank 1, 23 KB in bank 2 and 7 KB in the network's area.
- **Unchanged:** the options record (layout 5), the tokens (image format 7: THREAD is the last command of the table) and the loadable programs' services (version 22).

### The programs

CMM2_Programs_8.00.00b5.zip is 8.00.00b4's zip with the SQL sample of this release and README.txt for this version. No program (.app or .mod) in it has changed since 8.00.00b4, and each runs on 8.00.00b5 as on 8.00.00b4.

- **sql/computers.bas and sql/computers.db:** the column and TYPE member cpu are named processor. A copy of the old computers.bas does not work with the new computers.db, or the other way round: copy both.
- **sql.mod and sql.app** are the files of 8.00.00b4's zip. The only change to their folder of the source since then is the sample.
- **micropython.app** is the same build: its source has had no change since 18 November.

### Tested

**The replacement .bin (THREAD WAIT inside THREAD HOLD), on a Generation 3** (V1.1, 480MHz, with WiFi): the 36 thread tests, among them a new one for the wait inside a hold (19 checks: the queue in that form, the other threads running during the wait and not after it, nested holds, a time limit, a flag already set, an interrupt routine during the wait, and the waits a hold still refuses), match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2, the PicoMite tests and the crash tests gave what the first .bin gave on that board. In flash bank 1 the two files differ only in the places of code in bank 2 that their calls and pointers name, so the first .bin's other tests below (the Generation 1's suites, its timings, the update from 8.00.00b4 and the programs) stand for it. The Generation 1 was not connected for it.

The first .bin:

**The release file on a Generation 1** (400MHz, with the plug-in WiFi module and OPTION WIFI set: it joined at start-up). The options file saved under the build before it loaded unchanged.

The test suites, the timings and the update from 8.00.00b4 ran on the build just before the release file. The release file adds one fix to threads (an interrupt routine handed to a thread could wait a whole round of time slices, found by the PicoMite's threads port), whose code is in flash bank 2 and runs only while a program has threads. In bank 1 nothing moved; only the offsets of its calls into bank 2 changed. The release file then ran the thread tests and the programs again.

- **The test suites, compared with 8.00.00b4's run on the same board** (24 November):
  - tests/cmm2 (116 programs, two of them new: the AFFINE and SPAN test and a JSON$() nesting test, both passed). 110 gave exactly what they gave under 8.00.00b4. The other four differ as intended: a DAC test now reads the left channel's value from DAC channel 2 (the sound's channels changed places); the recursion test goes 18 levels deep where it went 20 (the larger stack guard); and two print the version or the board's keyboard setting.
  - the PicoMite tests (6 programs, two new: AFFINE and SPAN under OPTION PICOMITE VGA with no wrong pixel, and BLIT RESIZE's steps, which passed). The other four gave the same as before.
  - the crash tests: all passed;
  - the corpus (212 programs): 201 the same. Nine differ only in the times or speeds they print; one found its picture this time (8.00.00b4's run was on a new card); and one has a line `WEB UDP SERVER PORT 47999`, which is not a command and is now "Invalid syntax" (see What behaves differently).
  - the test files (66 programs): 59 the same, seven differing only in the version or times printed;
  - SP Tools: 686 of 727, the same results as under 8.00.00b4 (the rest need a USB flash drive).
- **Threads:** the 35 thread tests (tests/threads, each with its expected output) match with OPTION COMPILE OFF, ON and SHADOW. ttick, which times SETTICK's routine while threads are busy, matched in 12 runs in a row. They cover each command and function, time slices and priorities, PAUSE, INPUT and the frame waits, MAP SET with threads, locks used as the manual's mutex, the queue of the Threads User Manual, interrupts in their own thread, each thread's screen state, the network's owner, errors, END, Ctrl-C and the limits. The queue example of the Threads User Manual, taken from its text, prints its 100 messages in order. Programs that use `thread` as a variable, an array and a FUNCTION ran; a SUB of that name is refused (see What behaves differently).
- **The full regression before threads were merged:** on the threads branch (25 and 26 November), tests/cmm2 and the PicoMite tests with OPTION COMPILE OFF gave the same output as the build before threads were begun, byte for byte, apart from the recursion test and the keyboard setting; ON and SHADOW gave the same as OFF; and the 413 Route B programs gave the same results.
- **Timings,** against 8.00.00b4's on the same board, a statement of each kind with OPTION COMPILE OFF: within 2% (an array assignment 1.8% slower, a FUNCTION call 1.4%, BLIT 1.1%, the rest within 0.7%).
- **The update from 8.00.00b4,** as a user does it: 8.00.00b4 written fresh, a library (using EOF( LOF( INPUT$() loaded and saved to a .lib file, two options set and saved with OPTION DISK SAVE; then 8.00.00b5 written without a full erase, and the options loaded. The library was kept and worked, the .lib file loaded and worked, and the options came back.
- **HELP** finds the THREAD topics and MM.INFO(THREAD LOCK.
- **The programs:** six of the zip's programs, copied to that board's card for 8.00.00b4, each started once from the prompt with no error: Doom (with Freedoom), the Apple //e, the CPC, the C64 and zeptoforth for the G1, which was left by `bye` back to the prompt. Quake refused with "Needs a G2", as it should. The other programs in the zip were not started on 8.00.00b5; they are the files 8.00.00b4's zip had, and the loader and its services have not changed apart from the sound's channels.

**FRAMEBUFFER AFFINE and SPAN** were tested on a PC against a pixel model as well (300,000 random cases, and faults planted in a copy of the code all caught), and the PicoMite's warp_demo.bas ran unchanged at 59.6 to 59.9 frames a second.

**Threads on a Generation 3** (25 and 26 November, builds before the version number changed): the thread tests matched with OPTION COMPILE OFF, and the network's fixes were tested there with WiFi: WEB TCP INTERRUPT 0, WEB TLS CA and NOVERIFY with a TLS client and with MQTT over TLS, WEB UDP, and the TLS connection closed by its server, read through the debugger before and after the fix.

**The release file on a Generation 3** (V1.1, 480MHz, with WiFi), the same file as the Generation 1's: the 35 thread tests match with OPTION COMPILE OFF, ON and SHADOW; tests/cmm2 (116 programs) gave the Generation 3's results, with the 32-bit colour depth's tests passing too; the PicoMite tests and the crash tests passed. Three programs print what this board shows differently, as under 8.00.00b2 and 8.00.00b3 (its full colour levels: a picture's checksum and a red of FF0000 where the others show E00000). The options file saved under 8.00.00b4 loaded unchanged.

The Generation 2 has not run 8.00.00b5: it was not connected.

### Known problems

- **Threads are new.** They have run their 35 tests on a Generation 1 and a Generation 3, and the full regression on a Generation 1, but few programs have been written for them yet. A Generation 2 has not run them.
- **Loadable programs, the C compiler's programs and MicroPython do not use threads,** and a CSUB runs whole, with no switch inside it.
- **A statement that takes a long time holds every thread** until it ends: a SORT of a large array, a COPY of a big file, LOAD PNG, the SD card's and USB drive's transfers.
- **No Generation 3 with the module on its board has been made yet.** Its path has run only in a test build that took a Generation 3 without the module for one with it: the firmware found no chip, said "WiFi module not found" and carried on with every pin free. The same 16-bit transfer code has carried the plug-in module's traffic without an error. If the first boards misread at 30MHz, the bus can be slowed to 15MHz in the next beta.
- **Opening the console's own port as COM3** (or COM1 or COM2 under OPTION CONSOLE PORT) in a program has not been tried on a board since 8.00.00b3's OPTION CONSOLE change. COM3 still opens only when the saved option is OPTION CONSOLE SCREEN or NONE, as before.
- **A large loadable program on a Generation 1 after many BASIC programs.** After a long session the 386 PC and the NES emulator stopped with "Needs n KB, n KB free in one block". In 8.00.00b3's testing that came after about 400 test programs. Each started at once after a restart (CPU RESTART or the reset button). Something those programs used is held until a restart and keeps the loader from joining the display memory to the heap. Which statement does this is not yet known.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms without letting the MOD player in.
- **FRAMEBUFFER WARPV a column at a time over a whole 800 x 600 page** is slow, and so is AFFINE of a large page in the 12 and 16-bit depths on a Generation 1 (see What is new).
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **Why the radio chip once gave a wrong Bluetooth buffer position** is not known; the firmware refuses it, so it costs at most a packet.
- **Bluetooth and the network wait while a loadable program runs:** a Bluetooth keyboard does not type into it and a speaker plays nothing (MicroPython's network is the exception: it services the network itself).
- **The Bluetooth serial device:** a Bluetooth LE module passes on only part of a long burst at 115200 baud (the module's limit): send in pieces or more slowly.
- **MicroPython on a Generation 1** has about 1.6MB for Python. In one long session two of the book's games (ch19/05 and ch25/02) still run out of memory after the examples before them; each runs after Ctrl-D (a soft reset).
- **The WebMite's own example programs** have not all been tried yet.
- **A Generation 3 can reset when its HDMI cable is unplugged** (the cable's shield meeting the monitor's ground on the reset line). The next board has a fix.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00b5. New in it: THREAD and MM.INFO(THREAD) in the reference, and Appendix R, an overview of threads; FRAMEBUFFER and PAGE AFFINE and SPAN, each with an example, and in the chapters Video Modes and Game Features; MEMORY and TRACE with threads; WEB TCP INTERRUPT 0, WEB TLS CA and NOVERIFY with a connection open, and WEB NTP with the DS3231; how the two clocks are set at the start-up (DATE$, Appendix K and the Generation 2's clock); a Generation 3 V1.2 without its module; the SQL chapter's example with its column processor; and the Threads User Manual in Appendix O. It was built again from every chapter and reference section, and every difference from 8.00.00b4's is one of these.
- **Colour Maximite 2 Threads User Manual** is new: 28 pages, for firmware 8.00.00b5 and later.
- **Colour Maximite 2 Loadable Programs:** its title page (firmware 8.00.00b5), and 8.00.00b5 in the list of services versions (still 22).
- **The App User Guide and the C Compiler guide** are unchanged apart from the zip's name. The 386 PC Emulator guide and the Stepper reference are unchanged.

### Licences

Unchanged since 8.00.00b4. The firmware's own licence (LICENSE) is unchanged, and threads add no third-party code. For the WiFi and Bluetooth the firmware includes lwIP, Mbed TLS, the cyw43-driver, BTstack, puff and the CYW43439's firmware. **BTstack**'s licence allows redistribution and use "solely for personal benefit and not for any commercial purpose or for monetary gain" (Raspberry Pi's licence for BTstack covers only its own chips): free for the free firmware, but anyone who sells boards with it needs a commercial licence from BlueKitchen. cyw43-driver's copy carries the same condition. Each licence is beside its code in Middlewares/Third_Party, and in the licences folder of the zip.

## 8.00.00b4 (24 November 2026)

*24 November 2026. Compared with 8.00.00b3, the last version released.*

*Later on 24 November the release's .bin was replaced by one with PLAY MODSAMPLE's pan, and the User Manual and these notes with it. The new .bin is built from v8-dev 0e75330; the tag v8.00.00b4 stays at the first .bin's source (fbf8bb3), and the next release's tag will hold the pan's code.*

This is the fourth beta of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum. 7.00.00RC6 remains the last release of version 7.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00b4 brings:

- **EDIT opens a file where you left it.** After F2 runs the program, or after F1 or Esc, EDIT opens the program at the line and column the cursor was on, as the file manager comes back to the program it ran. If the program stops with an error, EDIT still opens at the error's line. This works for EDIT, EDIT "file" and E in the file manager.
- **PLAY MODSAMPLE LOOP, CHANGE, STOP and pan:** a MOD file's samples as continuous sound effects over its music (an engine whose note follows its revs, wind, a tyre's squeal), placed between the speakers, changed while they play (a car crossing from one speaker to the other as it goes by) and stopped when they should stop. Effects are heard sooner after the command.
- **Fixes:** a board switched on with OPTION SD TIMING FAST could say "SD Card not found" until the timing was set to NORMAL and back, and PLAY MODSAMPLE accepted a sample number of 32, which a MOD file does not have.

### Before you update

**From 8.00.00b3:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are kept in the same form as in 8.00.00b3, so a file saved under 8.00.00b3 loads into 8.00.00b4, and one saved under 8.00.00b4 loads into 8.00.00b3. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept and works as before, and .lib files and flash slots saved by 8.00.00b3 load, as no tokens have moved. The loadable programs' services are unchanged (version 22).

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00b4_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00b4 too.

**Going back to 8.00.00b3:** write it as you wrote this one, and OPTION DISK LOAD the same options file.

CMM2_Programs_8.00.00b4.zip holds the same programs as 8.00.00b3's zip, unchanged: only its README.txt is new. If your card has 8.00.00b3's programs (with the scummvm.app of 23 November), there is nothing to copy.

### What is new

#### EDIT opens a file where you left it

A Back Shed user's request: change a line, press F2 to run the program, and EDIT again should open at that line, not at the top, as the file manager comes back to the program it ran.

- **On leaving the editor,** by F1, F2 or Esc, it remembers the file, the line and the column. Until now only a save did, and only EDIT with no file name used it.
- **EDIT, EDIT "file" and E in the file manager** open that file at that place. A file named without its drive, or in other capitals, is the same file.
- **An error still wins:** if the program stops with an error after that, EDIT opens at the line of the error, as before. Whichever came last decides. The file manager's own return to an error's line is unchanged.
- **Only the last file is remembered:** any other file opens at its top. So after RUN "other", EDIT now opens that program at its top, where it used to open at the line remembered from the first one.

The PicoMite keeps the place in its own way, as its editor works on the program in its flash: this is the Colour Maximite 2's. The User Manual says so in EDIT and in the chapter Full Screen Editor.

#### PLAY MODSAMPLE LOOP, CHANGE, STOP and pan

```
PLAY MODSAMPLE sampleno, channel [, volume] [, samplerate] [, pan] [, LOOP]
PLAY MODSAMPLE CHANGE channel [, volume] [, samplerate] [, pan]
PLAY MODSAMPLE STOP [channel]
```

A Back Shed user's racing game needs sounds that run on over the MOD music (an engine whose revs change, a tyre's squeal, gravel) and effects heard close to the frame that asks for them. Until now an effect played once from its start each time, could not be stopped, and changing its rate started it again.

- **LOOP** plays the sample until it is stopped: to the end of the loop the sample has in the MOD file and back to the loop's start, as the MOD player plays it, or, if it has no loop, the whole sample over and over. LOOP can end the list after any argument from the channel on: PLAY MODSAMPLE 5, 1, LOOP plays sample 5 on channel 1 at the full volume and 16000.
- **CHANGE** changes the volume, the rate or the pan of the sample playing on a channel, or any of them, where it is, without starting it again, so that an engine's sound can follow its revs. An empty or missing argument is left as it is, and a channel that is not playing is left alone.
- **pan** places the sample between the speakers: -100 is the left speaker only, 100 the right only, and 0 (the default) both at the full volume. Between, the far speaker is turned down in proportion: at -50 the sample plays at its full volume on the left and at half on the right. With CHANGE a car can cross from one speaker to the other as it goes by.
- **STOP** stops one channel at once, or all four if no channel is given. It is not an error when no MOD file is playing.
- **Sooner:** a MOD file's sound is now made 512 samples at a time, not 2048, so an effect starts, changes or stops 12 to 23 ms after the command at 44100 samples a second (it was 46 to 93 ms). See What behaves differently for what this costs.
- **The sample's number** is 1 to 31, the samples a MOD file has (see Fixes).

The User Manual has them in PLAY MODSAMPLE, and PLAY MODFILE's entry says how the music is made. The PicoMite's 8.00.00b2 has the same, the pan included, so a program that uses them runs on both.

#### Fixes

- **OPTION SD TIMING FAST at power up.** A board switched on with OPTION SD TIMING FAST could say "SD Card not found" until the timing was set to NORMAL and back to FAST. It was seen with 8.00.00b3 on a Generation 3 and on a Generation 1. At FAST the card's data line from the card had no pull-up, and a card that has just been powered does not drive it until it is told to change to SPI, so the firmware waited for a card that looked busy and never sent it the first command. NORMAL pulls the line up, which is why it worked. At FAST the card's start is now made as NORMAL makes it, at the slow speed, and the SPI hardware takes over at the full speed once the card is ready. The first command is also tried again, up to 10 times in 2 seconds, with any transfer a reset left running stopped in between.
- **PLAY MODSAMPLE 32** was accepted, and played whatever lay after the MOD player's 31 samples: its length and data came from other memory. It is now refused ("32 is invalid (valid is 1 to 31)"), and the manual says 1 to 31.
- **MM.VER** is 8.000004.

### What behaves differently

- **EDIT "file" and E in the file manager** open the file where it was left, if it is the last file edited or stopped by an error, not always at the top. Any other file opens at its top, as before.
- **A MOD file's music** is made in pieces of 512 samples (12 ms at 44100), between the program's statements. A single statement that runs for longer than that without letting the MOD player in can make the music repeat a short piece: on a Generation 1, CLS of an 800 x 600 page in the 12-bit colour depth (37 ms) or a SORT of a large array. Most long commands (BLIT, PAGE COPY, PAUSE, file access) let it in as they run. The pieces were 2048 samples (46 ms), which hid this. Peter chose the shorter pieces for the effects' sake.
- **PLAY MODSAMPLE** with a sample number of 32 is an error.
- **PLAY MODSAMPLE's effects are mixed after the MOD music's stereo spread,** so that a pan is exact (mixed before it, a sample panned to one side was heard at half its level in the other speaker). A centred effect is now as loud in both speakers: 1.5 times its sample, as the left speaker had it, where the right speaker had 1.75 times (about 1.3 dB more).

### Structural changes

For those who build the firmware or study its source:

- **The editor's place** (Src/Editor.c): EdNoteStart records the file (its full path, with the drive: DrivePath), the line and the column in StartEditFile, StartEditLine and StartEditCharacter. The editor calls it on every way out, and error() (Src/MMBasic.c) calls it for an error in the program's own lines in place of setting the line itself. EdStartFor gives edit() the place for a file if it is that file (strcasecmp of the full paths), otherwise the top; the file manager's pending error seek is checked first.
- **PLAY MODSAMPLE** (Src/Audio.c, Src/hxcmod.c): ModSampleCommand and the MOD player's start, change and stop of an effect. The effect's step is worked out when it starts and at CHANGE, not divided out for each sample made. The pan gives each effect a volume for each speaker (lvol and rvol, set by hxcmod_seffectbalance); hxcmod_fillbuffer sums the effects in el and er, passes them through the MOD player's filter with their own history (last_el_sample and last_er_sample in the modcontext), and adds them after the music's stereo separation, made 1.5 times as loud there. MOD_FRAMES (512) is the size of each of a MOD file's two buffers.
- **The SD card's start at FAST** (Src/mmc_stm32.c): sd_start_bitbang and sd_end_bitbang make SPI3's pins plain I/O with MISO pulled up for the start and give them back to SPI3, as they were, at FCLK_FAST; sd_go_idle tries CMD0 up to 10 times, with sd_stop_transfer (CMD12, the Stop Tran token and 80 clocks) between.
- **The code's place:** the new code is in the .extra section, called from the commands, so the code run for every statement moved by a few bytes. Against 8.00.00b3 on a Generation 1 the statements' timings are within 3%, PIXEL within 0.5% and BOX within 1.5% in six modes. BLIT WRITE is 1 to 5.5% slower (0.1 to 0.4 us), though none of its code changed: the code after PLAY's moved, as PLAY's own code is now smaller.
- **Unchanged:** the options record (layout 5), the tokens (image format 7) and the loadable programs' services (version 22). LOOP, CHANGE and STOP are words of PLAY MODSAMPLE, not new tokens.

### The programs

CMM2_Programs_8.00.00b4.zip is 8.00.00b3's zip with README.txt for this version. When it was published no program in it had changed since 8.00.00b3 (tools/zip_apps_check.py: none to review; micropython.app is the same build), and each runs on 8.00.00b4 as on 8.00.00b3. It has the new quest/scummvm.app of 23 November (see 8.00.00b3's notes).

### Tested

**The release file on a Generation 1** (400MHz, with the plug-in WiFi module and OPTION WIFI set: it joined at start-up). The options file saved under the build before it loaded unchanged.

The first .bin (without the pan) ran the test suites, EDIT's checks and the programs. The .bin with the pan, which replaced it, ran PLAY MODSAMPLE's tests, the pan's own, tests/cmm2 and the timings; nothing else changed between them.

- **The test suites, compared with 8.00.00b3's run on the same board** (22 November, before WARPH and WARPV were added). These are:
  - tests/cmm2 (114 programs);
  - the PicoMite tests (4 programs);
  - the crash tests: all passed;
  - the corpus (212 programs);
  - the test files (66 programs);
  - SP Tools: 686 of 727, the same results as under 8.00.00b3 (the rest need a USB flash drive).

  Every program gave what it gave under 8.00.00b3, apart from five, each explained:
  - the two WARPH and WARPV tests, new since that run, matched;
  - two tests that differed under 8.00.00b3 now match: they expect the 640 x 480 default mode the board has now, and 8.00.00b3's run was made in MODE 1 (800 x 600);
  - one corpus program could not find the picture that a later program in the run writes: this card is not the one 8.00.00b3 was tested with, so the picture was not on it yet. Run again once the picture was there, it gave no error.

  With the pan, tests/cmm2 gave the same output as with the first .bin, byte for byte, for all 114 programs.
- **EDIT:** 10 checks by a script at the console, each reading where the editor's cursor opened:
  - a file opens at its top the first time;
  - after F1, after F2 (the program ran to its end) and after Esc, EDIT opens it where the cursor was;
  - EDIT "file" with the name written without its drive and in other capitals opens at the same place;
  - after an error, EDIT opens at the error's line, and so does EDIT "name" (relative, without .bas) after RUN stops at the error again;
  - after another program runs with no error, EDIT opens that program at its top, and the first file, opened again, opens at its top.
- **PLAY MODSAMPLE,** quietly, over a MOD file: a sample played once; with LOOP it was still playing after three times its length; STOP 1 stopped it at once and left channel 2 playing; CHANGE to twice the rate halfway through made the rest take half as long, without starting again; CHANGE of the volume alone kept the rate; each form's errors were as the manual says. Sample 32 is refused. With the pan, one form with too many arguments (PLAY MODSAMPLE 1, 1, 64, 16000, LOOP, 1) now says "Argument count" where it said "Syntax"; the rest is the same.
- **The pan:**
  - its forms and errors, 20 of them at the start and in CHANGE: -101 and 101 refused, an empty pan kept, LOOP only at the end;
  - the doppler demo's engine (its MOD's music blanked) measured in the MOD player's output at pans -100, -50, 0, 50, 100, -30 and 75: the far speaker exactly silent at -100 and 100, both the same at 0, the far side at 0.49 of the near at 50 and -50, and as the balance gives it at the others; a CHANGE of the volume or the rate alone kept the pan;
  - the effects go through the MOD player's filter, as before: at 16000, 31 to 32% of the output's samples equal the one before, where unfiltered steps give about 64%;
  - DAC1's two outputs read through the ST-Link while the engine played full left and full right, at the start and by CHANGE: the far channel stayed at silence for each whole 4 seconds;
  - the doppler demo (an engine and a horn passing at 20, 40 and 60 m/s) ran to its end.
- **Timings,** against 8.00.00b3's on the same board: see The code's place in Structural changes.
- **The programs:** that board's card held none of the zip's programs, so six were copied to it from the zip and each started once from the prompt, with no error: Doom (with Freedoom), the Apple //e, the CPC, the C64 and zeptoforth for the G1, which was left by `bye` back to the prompt. Quake refused with "Needs a G2", as it should. The other programs in the zip were not started on 8.00.00b4. They are the same files that 8.00.00b3 started on a Generation 1, and the loader and its services have not changed since.

**The SD card's start at FAST,** in builds of the same code before the version number changed:
- **A Generation 1** that said "SD Card not found" when switched on at FAST under 8.00.00b3 found its card when switched on with the card in. 10 resets during 2MB reads each recovered, and SPI3's pins were back as they were after the start.
- **A Generation 3** (V1.1) found its card when switched on with the card in, and when a card was put in while it was on. 10 resets during reads each recovered.

**PLAY MODSAMPLE on a Generation 3** (23 November, a build before the editor change and the SD fix): the same test gave the same results through the HDMI sound.

The editor change ran only on the Generation 1. The Generation 2 and the Generation 3 have not run the release file itself: only the Generation 1 was connected.

### Known problems

- **No Generation 3 with the module on its board has been made yet.** Its path has run only in a test build that took a Generation 3 without the module for one with it: the firmware found no chip, said "WiFi module not found" and carried on with every pin free. The same 16-bit transfer code has carried the plug-in module's traffic without an error. If the first boards misread at 30MHz, the bus can be slowed to 15MHz in the next beta.
- **Opening the console's own port as COM3** (or COM1 or COM2 under OPTION CONSOLE PORT) in a program has not been tried on a board since 8.00.00b3's OPTION CONSOLE change. COM3 still opens only when the saved option is OPTION CONSOLE SCREEN or NONE, as before.
- **A large loadable program on a Generation 1 after many BASIC programs.** After a long session the 386 PC and the NES emulator stopped with "Needs n KB, n KB free in one block". In 8.00.00b3's testing that came after about 400 test programs. Each started at once after a restart (CPU RESTART or the reset button). Something those programs used is held until a restart and keeps the loader from joining the display memory to the heap. Which statement does this is not yet known.
- **A MOD file's music can repeat a short piece** during a single statement that runs for longer than 12 ms without letting the MOD player in (see What behaves differently).
- **FRAMEBUFFER WARPV a column at a time over a whole 800 x 600 page** is slow. With offsets that differ from column to column it took 108 ms in the 8-bit colour depth, 253 ms in 16 bits and 594 ms in 12 bits on a Generation 1. Bands of four columns (`step` 4) took 20, 39 and 70 ms, and WARPH over the same page 4, 26 and 53 ms.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **Why the radio chip once gave a wrong Bluetooth buffer position** is not known; the firmware refuses it, so it costs at most a packet.
- **Bluetooth and the network wait while a loadable program runs:** a Bluetooth keyboard does not type into it and a speaker plays nothing (MicroPython's network is the exception: it services the network itself).
- **The Bluetooth serial device:** a Bluetooth LE module passes on only part of a long burst at 115200 baud (the module's limit): send in pieces or more slowly.
- **MicroPython on a Generation 1** has about 1.6MB for Python. In one long session two of the book's games (ch19/05 and ch25/02) still run out of memory after the examples before them; each runs after Ctrl-D (a soft reset).
- **The WebMite's own example programs** have not all been tried yet.
- **A Generation 3 can reset when its HDMI cable is unplugged** (the cable's shield meeting the monitor's ground on the reset line). The next board has a fix.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00b4: EDIT and the chapter Full Screen Editor (where the editor opens a file), PLAY MODSAMPLE (LOOP, CHANGE, STOP, the pan and the samples 1 to 31), PLAY MODFILE (the music made 512 samples at a time) and the chapter Sound (PLAY MODSAMPLE in its list). It was built again from every chapter and reference section, and nothing else in it changed.
- **Colour Maximite 2 Loadable Programs:** its title page (firmware 8.00.00b4), and 8.00.00b4 in the list of services versions (still 22).
- **The App User Guide and the C Compiler guide** are unchanged apart from the zip's name. The 386 PC Emulator guide and the Stepper reference are unchanged.

### Licences

Unchanged since 8.00.00b3. The firmware's own licence (LICENSE) is unchanged. For the WiFi and Bluetooth it includes lwIP, Mbed TLS, the cyw43-driver, BTstack, puff and the CYW43439's firmware. **BTstack**'s licence allows redistribution and use "solely for personal benefit and not for any commercial purpose or for monetary gain" (Raspberry Pi's licence for BTstack covers only its own chips): free for the free firmware, but anyone who sells boards with it needs a commercial licence from BlueKitchen. cyw43-driver's copy carries the same condition. Each licence is beside its code in Middlewares/Third_Party, and in the licences folder of the zip.

## 8.00.00b3 (22 November 2026)

*22 November 2026. Updated on 23 November with FRAMEBUFFER WARPH and WARPV. Compared with 8.00.00b2, the last version released.*

This is the third beta of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum. 7.00.00RC6 remains the last release of version 7.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00b3 brings:

- **The Generation 3's WiFi and Bluetooth module on the board.** The Generation 3 carries the module on its board, on a bus of its own, so nothing is plugged into the rear I/O connector: with the WiFi and Bluetooth on, pins 32, 33, 38 and 40 and SPI2 stay free for other uses. The firmware finds the module by itself. On a Generation 1 or 2 the plug-in module works as before.
- **SQL(TYPE n)**, which says what SQLite holds in a column of the row: an integer, a floating point number, text, a BLOB or no value.
- **FRAMEBUFFER WARPH and WARPV** (added on 23 November): each row or column of one buffer is copied to another, moved by its own offset from an integer array. One command makes racing roads, parallax, water that wobbles and screen melts, what the arcade hardware called row scroll and column scroll. PAGE WARPH and WARPV do the same with page numbers. FRAMEBUFFER WAIT now works in every colour depth. The PicoMite's 8.00.00b1 has the same commands.
- **Fixes:** text arriving on the serial console was lost or garbled while a program switched OPTION CONSOLE; a key typed under OPTION CONSOLE NONE was stored in the wrong memory; the prompt's history recall drew and edited each recalled line a column to the left on a serial terminal exactly as wide as the screen; and under OPTION STATUS ON the file manager's prompts were hidden on the screen and the status line said "Check Disk" for a program that was on the card.

### Before you update

**From 8.00.00b2:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

The options are kept in the same form as in 8.00.00b2, so a file saved under 8.00.00b2 loads into 8.00.00b3, and one saved under 8.00.00b3 loads into 8.00.00b2. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept and works as before, and .lib files and flash slots saved by 8.00.00b2 load, as no tokens have moved. The loadable programs' services are unchanged (version 22).

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00b3_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00b3 too.

**Going back to 8.00.00b2:** write it as you wrote this one, and OPTION DISK LOAD the same options file.

CMM2_Programs_8.00.00b3.zip holds the same programs as 8.00.00b2's zip, unchanged: only its README.txt is new. If your card has 8.00.00b2's programs, there is nothing to copy.

**A Generation 3 with the module on its board** needs 8.00.00b3 or later for the WiFi and Bluetooth. 8.00.00b2 and earlier run it as a Generation 3 without them: they look for the plug-in module on the rear connector, and with OPTION WIFI set they print "WiFi module not found".

### What is new

#### The Generation 3's WiFi and Bluetooth module on the board

The Generation 3 has the WiFi and Bluetooth module, a Raspberry Pi RM2, on its board. It is joined to the processor by a bus of its own (the processor's SPI6), not by the rear I/O connector:

- **Nothing is plugged in**, and the module uses none of the connector's pins. With OPTION WIFI or OPTION RADIO set, pins 32, 33, 38 and 40 (and GP10 and GP11, their PicoMite names) stay free for SETPIN, and SPI2 can be opened alongside the WiFi.
- **Everything else is as with the plug-in module**: OPTION WIFI, OPTION RADIO, the WEB and BLUETOOTH commands, the 128KB the network keeps and the 64KB Bluetooth keeps, and MM.DEVICE$ ("Colour Maximite 2 G3").
- **The link to the chip** runs at up to 30MHz (the plug-in module's at 24MHz on a Generation 2 and 20MHz on a Generation 1).
- **The firmware tells the boards apart** at power up by a pin the Generation 3 connects to ground, so the same file serves every board: a Generation 1 or 2, with or without the plug-in module, works exactly as before.

The User Manual says so in Hardware Features, WiFi and Internet Functions (The WiFi Module), Bluetooth, Porting Programs, Appendix D (SPI) and Appendix M, and in the entries for OPTION WIFI and SPI2.

#### SQL(TYPE n)

SQL(TYPE n), beside SQL(ISNULL n), returns what SQLite holds in column n of the current row: 1 an integer, 2 a floating point number, 3 text, 4 a BLOB, 5 no value (SQLite's own numbers, from sqlite3_column_type()). SQL(n) gives a BLOB as a string, as it gives text, and a column read into a float cannot tell 2.0 from 2, so a program that writes the data out again, as a dump does, can now keep each value's type (Matthias's wish, for mmsql). It uses what sql.mod already gives the firmware, so the zip's sql.mod is unchanged.

#### FRAMEBUFFER WARPH and WARPV (added on 23 November)

```
FRAMEBUFFER WARPH from, to, xoff%() [, step] [, first] [, phase] [, edge] [, transparent] [, rows%()]
FRAMEBUFFER WARPV from, to, yoff%() [, step] [, first] [, phase] [, edge] [, transparent]
```

Each row (WARPH) or column (WARPV) of the buffer `from` is copied to the buffer `to`, moved by its own offset from an integer array: a positive offset moves a row to the right, or a column up, as PAGE SCROLL does. The old games made these effects by changing the scroll position on chosen lines (the arcade hardware's *row scroll*, or *line scroll*, and *column scroll*): the curves and hills of a racing road, parallax layers that move at different speeds, water that wobbles and a screen that melts away. An array operation such as MATH SCALE makes a frame's offsets, so there is no BASIC loop over the lines. They are Peter's design for the PicoMite, whose 8.00.00b1 has the same commands, and a program that uses them runs on both.

- **Bands:** each element of the array moves a band of `step` rows or columns (default 1), from the row or column `first` (default 0). Rows or columns outside the bands are left as they are, so a score line can stay still.
- **phase** rotates the element each band takes ((band + phase) MOD the number of elements), so a table holding a wave is animated by counting `phase` up.
- **edge:** if it is omitted the source wraps round, so any offset can be given (a camera position that keeps growing, for example). -1 leaves the destination's pixel as it is, and a colour fills it.
- **transparent** is a pixel that is not copied, so layers moved by different offsets can be stacked in one buffer. In the 12-bit colour depth the pixels with an alpha of 0 are not copied, whatever colour is given (give 0).
- **rows%()** (WARPH only) picks the source row shown on each band: a hill, or the colour of a road's kerbs, for each line.
- **The buffers:** in the 8, 12, 16 and 32-bit colour depths `from` and `to` are N (the display, page 0) and F (the framebuffer of FRAMEBUFFER CREATE). They can be of different sizes: the offsets wrap at the source's size, so WARPH from a framebuffer wider than the screen is a FRAMEBUFFER WINDOW for each line. In the 4-bit depth (the PicoMite's VGA and HDMI) they take the PicoMite's letters N, L, F, 2 and T.
- **PAGE WARPH and PAGE WARPV** do the same with page numbers (`PAGE WARPH 1 TO 0, off%()`), in every colour depth but 1 bit. The 1-bit depth does not have WARPH and WARPV ("Invalid for this screen mode").
- **FRAMEBUFFER WAIT,** which waits for the next frame blanking, now works in the 8, 12, 16 and 32-bit colour depths, as it did in the 4 and 1-bit ones. Use it before writing to the display, so that the picture is whole when it is shown.

The User Manual has them in the FRAMEBUFFER and PAGE entries, with an example, and in the chapters Video Modes and Pages and Game Playing Features. The PicoMite's warp_demo.bas runs unchanged under OPTION PICOMITE VGA at 59.5 to 59.9 frames a second on a Generation 1.

#### Fixes

- **OPTION CONSOLE in a program.** OPTION CONSOLE SCREEN stopped the serial console's port, and BOTH or SERIAL set it up again, so text arriving while a program switched between them was lost or came in garbled (Matthias: mmsql switches while reading pasted text). The original Colour Maximite 2 firmware did this to free the port for OPEN "COM3:". OPTION CONSOLE now only chooses where the output goes, as on the PicoMite: the port keeps running, and nothing that arrives is lost however often a program switches. A program can still open the console's port as COM3 (or COM1 or COM2 under OPTION CONSOLE PORT) as before: the console gives the port up while it is open.
- **OPTION CONSOLE NONE:** a key typed on the serial console was stored through COM3's receive buffer, which does not exist unless COM3 is open, so it was written to the wrong memory. It now reaches the program, as under the other settings.
- **The prompt's history recall** (the Up and Down keys): on a serial terminal exactly as wide as the screen (Tera Term at 100 columns for MODE 1, for example) each recalled line, from the second on, was drawn over the space after the prompt (">option list") and edits landed one place to the left (Matthias). The VGA screen was right. In the Colour Maximite 2's firmware from the start: a terminal one column wider, which EDIT, FM and Shift-F6 ask for, hid it. Also, insert mode could push a line past the screen's right edge.
- **The file manager's prompts under OPTION STATUS ON:** while FM waited for a name (to rename, duplicate, go to a path, filter, or make a new file or directory), the screen's bottom row showed the prompt's status line (the program's name and the time) in place of the question, redrawn every second. The serial terminal was right. In the firmware since 7.00.00b4 (Peter).
- **The status line under OPTION STATUS ON** said "Wrong Disk" and then "Check Disk" after a program was loaded, although its file was on the card: the check looked for the name with a stray character in front of it. Since 7.00.00b4, when a program's name began to keep its drive.
- **MM.VER** is 8.000003.

### What behaves differently

- **OPTION CONSOLE SCREEN** no longer stops the serial console's input: keys typed on the serial console reach a program under OPTION CONSOLE SCREEN, CTRL-C included, as on the PicoMite. "Console port in use" is now the error of OPTION CONSOLE BOTH or SERIAL while the console's port is open as a COM port (COM1, COM2 or COM3).
- **On a Generation 3** the WiFi's and Bluetooth's pins and SPI2 are free (above).

### Structural changes

For those who build the firmware or study its source:

- **Which board:** getVersion (Src/main.c) reads PF6 as well as PF9 at power up. PF9 to ground is a Generation 2 or 3 (as before); PF6 to ground as well is a Generation 3 with the module on the board (RM2OnBoard). It now leaves both pins as analog inputs with no pull; it had set port E there by mistake, so PF9 kept its pull-up.
- **The module's bus on a Generation 3** (Src/net/cyw43_bus_cmm2.c): SPI6, with the clock on PG13 and the data, in both directions and with the chip's interrupt, on PG14 (both alternate function 5), chip select PF7 and power on PF8, all on the board. SPI6 is in the D3 domain, clocked from its bus clock (120MHz at 480MHz) divided by 4. It is a limited SPI (16-bit frames at most, an 8-byte FIFO), so each 32-bit word of the chip's protocol goes as two 16-bit frames, and a long transfer in parts of at most 511 words. The plug-in module's path (SPI2, 32-bit frames) is unchanged.
- **The pins:** cyw43_driver_cmm2.c has the board's pins beside the plug-in module's; Src/net/WebMite_cmm2.c reserves the connector's four pins and SPI2 only for the plug-in module.
- **The console's port** (Src/Serial.c): ConsoleUartUp says whether the console has its UART; a program's OPEN of that port hands it over (ConsoleHandOver) and ConsolePortOpen gives "Console port in use". The interrupt handlers of USART1, USART2 and UART4 (Src/stm32h7xx_it.c) give a byte to whoever has the port: the console, else the COM port if it is open, else it is read and dropped.
- **WARPH and WARPV** (Src/Warp.c): the PicoMite's core (its graphics/Warp.c), with the Colour Maximite 2's additions: 32-bit pixels, the 12-bit depth's alpha, pages that hold each row twice, a source and destination of different sizes, and the routine checks every 16 rows. It is all in the .extra section, entered through one call, WarpCommand, from cmd_framebuffer (Src/Draw.c), Rgb121Framebuffer (Src/Rgb121.c) and cmd_page, so the code run for every statement moved by 64 bytes and the statements' timings are as before. The tests are tests/cmm2/warpn.bas and tests/picomite/warp.bas.
- **Unchanged:** the options record (layout 5), the tokens (image format 7) and the loadable programs' services (version 22). WARPH and WARPV are words of the FRAMEBUFFER and PAGE commands, not new tokens.
- docs/G3_V1.2_Header_Plan.md records the board's connections, the antenna's keep-out and the firmware for the module on the board.

### The programs

CMM2_Programs_8.00.00b3.zip is 8.00.00b2's zip with README.txt for this version. When it was published no program in it had changed since 8.00.00b2 (tools/zip_apps_check.py: none to review; micropython.app is the same build), and each runs on 8.00.00b3 as on 8.00.00b2.

**quest/scummvm.app was replaced on 23 November.** In the games that speak, the first one read each line of speech from the SD card as it played, in the interrupt that makes the sound: Day of the Tentacle, Sam & Max Hit the Road, Indiana Jones and the Fate of Atlantis on CD, Full Throttle, and the CD versions of The Legend of Kyrandia 1 and 2. A line that played while the game loaded a room or saved could have read the wrong data, or damaged a file on the card; no one is known to have seen it happen. The new one reads each line into memory before it plays it: on a Generation 1 Day of the Tentacle played for two minutes with it, each line read in 111 ms at most. Copy the new A:/quest/scummvm.app from the zip if you downloaded it before then. 7.00.00RC6's zip has the same new file.

### Tested

**The release file on a Generation 1** (400MHz, with the plug-in WiFi module and OPTION WIFI set). The options file saved under 8.00.00b2 loaded unchanged.

- **The test suites, compared with 8.00.00b2's run on the same board.** These are:
  - tests/cmm2 (113 programs);
  - the PicoMite tests;
  - the crash tests: all passed;
  - the corpus (212 programs);
  - the test files (66 programs);
  - SP Tools: 686 of 727, as under 8.00.00b2 (the rest need a USB flash drive).

  Every program gave what it gave under 8.00.00b2, apart from four, each explained:
  - one test now shows pins 32, 33, 38 and 40 reserved, and two network tests now run: the WiFi module was plugged in after 8.00.00b2's run;
  - one test that switches OPTION CONSOLE now matches: under 8.00.00b2 it lost a character to the switching ("loop 1" came out as "loopð1"), the fault fixed here.
- **The WiFi:** it joined at start-up. 100 pings of 1400 bytes from a PC came back with 4 lost (WiFi). A 1MB file sent by TFTP and read back was identical. While the WiFi has them, pins 32, 33, 38 and 40 are reserved and SPI2 OPEN is refused. The network tests gave the same output, byte for byte, as on 22 November with the same code before the version number changed.
- **The fixes:**
  - **OPTION CONSOLE:** 200 characters pasted while a program switched between OPTION CONSOLE SCREEN and BOTH about 7,450 times arrived identical.
  - **OPTION CONSOLE NONE:** 200 characters typed arrived identical.
  - **History recall:** recalled lines were drawn in the right place with the cursor where MMBasic expects it, on a terminal 100 columns wide (the screen's width) and 101.
- **SQL(TYPE n):** it gave 3, 4, 1, 2, 3, 1 for text, a BLOB, 2, 2.0, '12' and 12, matching SQLite's typeof().
- **The programs:** each program in the zip that runs on a Generation 1 started from the prompt with no error, and the prompt came back when it was left. These are MicroPython, Doom, ScummVM, the 386 PC, the NES, Heretic, the Spectrum, the CPC, the C64, the Atari 800, the TRS-80, the BBC Micro, the VT100 terminal, zeptoforth for the G1, WordGrinder, sc-im and SQL's example. The Generation 2 programs (zeptoforth, Quake and the Amiga) refused with "Needs a G2", as they should. The Apple //e and the C compiler were not on that board's card.

**The same changes on a Generation 3** (V1.1, with the plug-in WiFi module), in builds of the same code before the version number changed:
- **21 November:** the OPTION CONSOLE paste test (200 characters over about 8,700 switches, twice), OPTION CONSOLE NONE, the history recall at 100 and 101 columns, and SQL(TYPE n).
- **22 November:**
  - The new 16-bit transfer code carried the plug-in module's traffic in short parts. It joined, 100 of 100 pings came back, a 1MB TFTP round trip was identical, and there were no bus errors.
  - A build that treated this board as one with the module on the board found no chip, said "WiFi module not found" within 2.2 seconds, and left every pin and SPI2 free.
  - The final code ran the plug-in module as before.

The Generation 2 and the Generation 3 have not run the release file itself: only one board could be connected.

**The release file was replaced on 22 November** with the two OPTION STATUS fixes above, an hour after it was first published. They change two lines, and no other code moved. The tests above ran on the first file. The new file runs on the same Generation 1 with its options loaded back unchanged. Under OPTION STATUS ON, FM's rename prompt there reads "Rename occom3.bas to: occom3.bas", and after RUN the status line shows "A:/T21/sqltype2.bas" with no "Check Disk".

**The release file was replaced again on 23 November,** before 8.00.00b3 was announced, with FRAMEBUFFER WARPH and WARPV. Nothing else changed in the firmware. The release file runs on the same Generation 1, with its options loaded back unchanged:
- **tests/cmm2** (114 programs, now with warpn.bas: WARPH and WARPV in the Colour Maximite 2's own colour depths, in 13 configurations, and 18 error tests) and **the PicoMite tests** (now with warp.bas, the PicoMite's own WARP test under OPTION PICOMITE VGA in MODE 2 and 3): warpn.bas and warp.bas give their expected output. Every other program gave what it gave under the first 8.00.00b3 file, byte for byte, but for one line: a test that lists the options now also shows OPTION STATUS OFF, which was set on this board for the OPTION STATUS tests. The crash tests, the corpus, the test files and SP Tools were not run again. The statements' timings, measured with the same code before the release build, are as before.
- **The manual's example** for FRAMEBUFFER WARPH, as printed, ran in MODE 7 at 75 frames a second: every frame of that mode's 75Hz display.
- **The PicoMite's warp_demo.bas** ran unchanged under OPTION PICOMITE VGA at 59.5 to 59.9 frames a second, with the same code before the release build.
- **The programs:** after a restart, each program in the zip that runs on a Generation 1 started from the prompt with no error, the 386 PC and the NES included, and the prompt came back when it was left. The Generation 2 programs refused with "Needs a G2", as before.
- **The timings** over a whole 800 x 600 page are under Known problems.

### Known problems

- **No Generation 3 with the module on its board has been made yet.** Its path has run only in a test build that took a Generation 3 without the module for one with it: the firmware found no chip, said "WiFi module not found" and carried on with every pin free. The same 16-bit transfer code has carried the plug-in module's traffic without an error (see Tested). If the first boards misread at 30MHz, the bus can be slowed to 15MHz in the next beta.
- **Opening the console's own port as COM3** (or COM1 or COM2 under OPTION CONSOLE PORT) in a program has not been tried on a board since the OPTION CONSOLE change. COM3 still opens only when the saved option is OPTION CONSOLE SCREEN or NONE, as before.
- **A large loadable program on a Generation 1 after many BASIC programs.** After a long session the 386 PC and the NES emulator stopped with "Needs n KB, n KB free in one block". In this testing that came after about 400 test programs. Each started at once after a restart (CPU RESTART or the reset button). Something those programs used is held until a restart and keeps the loader from joining the display memory to the heap. 8.00.00b2 has the same code. Which statement does this is not yet known.
- **FRAMEBUFFER WARPV a column at a time over a whole 800 x 600 page** is slow. With offsets that differ from column to column it took 108 ms in the 8-bit colour depth, 253 ms in 16 bits and 594 ms in 12 bits on a Generation 1. Bands of four columns (`step` 4) took 20, 39 and 70 ms, and WARPH over the same page 4, 26 and 53 ms.
- **Bluetooth game controllers** have not been tried with a real controller yet.
- **Why the radio chip once gave a wrong Bluetooth buffer position** is not known; the firmware refuses it, so it costs at most a packet.
- **Bluetooth and the network wait while a loadable program runs:** a Bluetooth keyboard does not type into it and a speaker plays nothing (MicroPython's network is the exception: it services the network itself).
- **The Bluetooth serial device:** a Bluetooth LE module passes on only part of a long burst at 115200 baud (the module's limit): send in pieces or more slowly.
- **MicroPython on a Generation 1** has about 1.6MB for Python. In one long session two of the book's games (ch19/05 and ch25/02) still run out of memory after the examples before them; each runs after Ctrl-D (a soft reset).
- **The WebMite's own example programs** have not all been tried yet.
- **A Generation 3 can reset when its HDMI cable is unplugged** (the cable's shield meeting the monitor's ground on the reset line). The next board has a fix.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00b3: the Generation 3's module on the board (Hardware Features, WiFi and Internet Functions, Bluetooth, Porting Programs, Appendices D and M, OPTION WIFI and SPI2), SQL(TYPE n) (in SQL( and the chapter SQL Databases), and OPTION CONSOLE.
- **The User Manual was replaced on 23 November** (its title page says 23 November). It adds FRAMEBUFFER WARPH, WARPV and WAIT, and PAGE WARPH and WARPV, in the Commands and in the chapters Video Modes and Pages and Game Playing Features. It also carries changes made to the manual's text for 8.00.00b1 and later that the manuals of 8.00.00b1 to 8.00.00b3 had missed:
  - **Using MMBasic:** the program is held in RAM, not in the flash, and is lost at a reset or power off (MMBasic keeps it over the restart of an option change); AUTORUN.BAS for a program to run at power up; the library has 128KB of flash of its own; a loadable program on a Generation 1 borrows about 3.75MB.
  - **MMBasic Characteristics:** the memory map of version 8 (the flash and the SDRAM of each generation).
  - **Appendix K:** what a firmware upgrade keeps and clears in version 8.
  - **Video Modes and Pages:** MODE 19 is 720 x 400 (the PicoMite's), and its pages; the PicoMite's 640x480 at 75Hz (OPTION RESOLUTION 640x480, 315000); on VGA, MODE 18 and the PicoMite's 1024x600 are shown in a 1024 x 768 frame.
- **Colour Maximite 2 Loadable Programs:** its title page (firmware 8.00.00b3), and 8.00.00b3 in the list of services versions (still 22).
- **The App User Guide and the C Compiler guide** are unchanged apart from the zip's name. The 386 PC Emulator guide and the Stepper reference are unchanged.

### Licences

Unchanged since 8.00.00b2. The firmware's own licence (LICENSE) is unchanged. For the WiFi and Bluetooth it includes lwIP, Mbed TLS, the cyw43-driver, BTstack, puff and the CYW43439's firmware. **BTstack**'s licence allows redistribution and use "solely for personal benefit and not for any commercial purpose or for monetary gain" (Raspberry Pi's licence for BTstack covers only its own chips): free for the free firmware, but anyone who sells boards with it needs a commercial licence from BlueKitchen. cyw43-driver's copy carries the same condition. Each licence is beside its code in Middlewares/Third_Party, and in the licences folder of the zip.

## 8.00.00b2 (18 November 2026)

*18 November 2026. Compared with 8.00.00b1, the last version released.*

This is the second beta of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum. 7.00.00RC6 remains the last release of version 7.

The same firmware file runs on the Generation 1, the Generation 2 and the Generation 3.

8.00.00b2 brings:

- **Bluetooth.** The WiFi module's chip is a Bluetooth radio too. Bluetooth keyboards, mice (and a keyboard's touchpad) and game controllers; the sound through a Bluetooth speaker or headphones; and a Bluetooth serial device as COM8. It is the PicoMite's Bluetooth, with its BLUETOOTH command, and the WiFi and Bluetooth can be used at the same time.
- **MicroPython** runs every example program of the book *Programming the Pico Computer 3*, with the clock and its alarm, asyncio, native code, the I/O pins as on a Pico Computer 3 and, with the WiFi module, the network: sockets, HTTPS, MQTT.
- **Loadable programs** can use the network, the clock's alarm and the LED (services versions 21 and 22).
- **zeptoforth 1.17.2.1**, with fixes to code it writes as it runs (closures, CREATE and DOES>, DEFER) and to DEFER! on the Colour Maximite 2's memory; and zeptoforth_g1.app starts on a Generation 1 again.
- **Fixes:** a program that left GUI controls behind could, at the next RUN, damage the WiFi's and Bluetooth's memory (since 8.00.00b1); WEB TCP CLIENT with a 64KB receive array; a memory fault that could give a program memory already in use; LGETSTR$ of 255 characters, which could spoil an open file (an SQL COMMIT failed with "disk I/O error"); and WEB CONNECT, which did not join the WiFi again once it was down.

### Before you update

**From 8.00.00b1:** save the options first and load them again afterwards, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved under 8.00.00b1 loads into 8.00.00b2: OPTION RADIO is set from OPTION WIFI, so the WiFi carries on as before and Bluetooth stays off. The console runs at 115200 baud until the options are loaded. Save the program in memory to the SD card first: version 8 does not keep it over a reset.

The flash library is kept and works as before, and .lib files and flash slots saved by 8.00.00b1 load, as no tokens have moved.

**From 7.00:** read "Before you update" in 8.00.00b1's notes first (they are in Release_Notes_8.00.00b2_full.md): the program held in the flash is lost, and the library and flash slots must be saved again. Everything there applies to 8.00.00b2 too.

**Going back to 8.00.00b1:** write it with "Full chip erase" ticked in STM32CubeProgrammer, then OPTION DISK LOAD an options file saved under 8.00.00b1, and LIBRARY LOAD the library's files again. 8.00.00b1 refuses a file saved by 8.00.00b2 ("File size incorrect"), as that holds the Bluetooth options and pairings too.

Copy CMM2_Programs_8.00.00b2.zip to the card as well if you use the programs in it: its micropython.app is new, and needs 8.00.00b2.

### What is new

#### Bluetooth

The Bluetooth is the PicoMite's: the code of its Bluetooth versions (PicoMiteRP2350BTH, PicoMiteHDMIBTH and PicoMitePC3), unchanged, with the same BLUETOOTH command, options and functions. The User Manual has a new chapter, Bluetooth.

- **Turning it on.** It needs the WiFi module. OPTION RADIO BOTH (WiFi and Bluetooth), WEB, BLUETOOTH or NONE, the PicoMitePC3's option. NONE is the default, and OPTION WIFI turns the WiFi's half on, so nothing changes until OPTION RADIO is set.
- **Keyboards, mice and game controllers.** Bluetooth LE devices pair by themselves when put into pairing mode nearby; a Bluetooth Classic keyboard is found with BLUETOOTH SCAN and connected with BLUETOOTH CONNECT "name". A keyboard works as a USB keyboard does, at the prompt, in the editor and in programs, with its lock lights. A mouse, or a keyboard's touchpad, is the mouse on channel 2 (DEVICE(MOUSE 2, ...), MM.MOUSE, the GUI cursor). A Bluetooth LE game controller is DEVICE(GAMEPAD 3, ...), with GAMEPAD INTERRUPT 3.
- **Speakers and headphones.** OPTION AUDIO BLUETOOTH, then BLUETOOTH CONNECT "name": everything PLAY makes is played through the speaker, and through the audio socket as well. The speaker is remembered and connects again by itself. The stream is suspended after 60 seconds of silence (OPTION AUDIO BLUETOOTH n sets the time; 0 keeps it running).
- **Serial devices as COM8.** A Bluetooth Classic serial device (SPP: a GPS receiver, an HC-05) or a Bluetooth LE serial module (the Nordic UART Service, HM-10, Microchip's Transparent UART), connected with BLUETOOTH CONNECT and opened with OPEN "COM8:", with a receive buffer, an interrupt and AS GPS.
- **Pairings** are stored with the options, so paired devices reconnect after a power cycle. BLUETOOTH FORGET deletes them; OPTION DISK SAVE and LOAD keep them.
- **BLUETOOTH STATUS** lists the connections; MM.INFO$(BLUETOOTH KEYBOARD | SPEAKER | SERIAL) gives a device's address.
- **Memory:** Bluetooth keeps 64KB of the memory for variables while it is on (MM.INFO(HEAP) is 64KB less).
- **Differences from the PicoMite:** the serial device is COM8, not COM7; OPTION AUDIO DAC, not OPTION AUDIO DISABLE, ends the sound to Bluetooth; there is no console over Bluetooth; and Bluetooth is not serviced while a loadable program runs.

#### MicroPython

The CMM2's MicroPython (micropython.app in the zip) now runs every one of the 162 example programs of *Programming the Pico Computer 3*, Peter Mather's course in Python for the Pico Computer 3. The book's new Appendix K, Running this book on a Colour Maximite 2, gives the few differences: how to start it, where the files are, and which connector pin is which. The book is in github.com/UKTailwind/micropython, branch pico-computer-3.

New in the app:

- **The I/O pins as on a Pico Computer 3:** the same GP numbers, GP40 to GP46 and ADC(n) as on the RP2350B, Pin("LED") the SD card's activity light, I2C on any pins (a software I2C), and a pin's owner changes as on a PC3.
- **The clock:** gettime(), settime(), machine.RTC and a daily alarm, on the DS3231 with OPTION DS3231 ON or on the processor's own clock.
- **machine.WDT** (the watchdog), **asyncio**, and **@micropython.native, viper and asm_thumb**.
- **The network**, with the WiFi module and OPTION WIFI: wifi() and ntpsync() at the prompt, socket, network.WLAN, TLS (HTTPS), requests, MQTT (umqtt), ntptime and mip.
- **Fixes:** SQLite's memory is set aside at start-up (after a long session connect() could fail with memory free); `import ulab.numpy`; files that a program dropped without closing them are closed when the limit of open files is reached; pins are given back at a soft reset (Ctrl-D), and a pin another part has says "GPn is in use"; and a program's end now lets go of its off-screen buffer (hdmi.create()) and its sprites and collects the memory, so that the book's games run one after another on a Generation 1, which has less memory.

It needs 8.00.00b2, as it uses the new services below.

#### zeptoforth

The zip's zeptoforth is version 1.17.2.1: Bezier curves (bezier.fs, in the zeptoforth folder, with an example in WORDS.md under Drawing), 0x before a hexadecimal number, and zeptoed leaving the cursor where it belongs when it ends. Fixed:

- **Code written as it runs** reached the processor's instruction cache only by chance in three places: closures (bind and the words built on it), CREATE, <BUILDS and DOES>, and DEFER. A closure bound in a loop could run its first binding again, and a word made and used on one line could run what was there before. Each now makes the caches agree.
- **DEFER!** (and IS) on a word deferred at the prompt said "attempted to write past flash end" and left zeptoforth compiling to flash: it took the Colour Maximite 2's memory for flash.
- **zeptoforth_g1.app** did not start on a Generation 1 under version 8 ("the memory it is linked for is not free"): it is now linked where version 8 leaves room, so it needs version 8 (7.00's zip keeps the one for 7.00). zeptoforth.app is unchanged in that.

The two saved systems, zeptoforth.img and zeptoforth_g1.img, are made again for the new kernel. A zeptoforth.img you saved yourself with an earlier zeptoforth does not load into this one: keep your source files, include them again and save-image.

#### Loadable programs: services 21 and 22

- **Version 21:** rtc_alarm, the clock's daily alarm; and the network: net_poll, net_join, net_leave, net_ifconfig and net_dns, and eight TCP or UDP handles (sock_open to sock_close) over the firmware's own network. While a program runs the firmware does not service the network itself: net_poll does.
- **Version 22:** led (the SD card's activity LED as the program's own), gp_pin (a GP's connector pin) and pin_setup's pull for an open drain output.

The Loadable Programs guide describes them (The Services: The Clock and The Network; The I/O Pins: The LED).

#### GP40 to GP46

GP40 to GP46, the analog inputs of an RP2350B (and of the Pico Computer 3), are second names for the Colour Maximite 2's analog pins: GP40, GP41 and GP42 are pins 26, 29 and 37 (GP26 to GP28, so ADC channel n is GP40+n on both chips), and GP43 to GP46 are pins 7, 13, 15 and 24 (GP6 to GP9). A program that uses a second name must not use the pin's first name as well. MM.INFO(PINNO GP40) is 26. GP47 still has no pin. MM.INFO(MAX GP) is 46 (it was 37); under OPTION PICOMITE it is still the PicoMite's.

#### Fixes

- **RUN after a program that used GUI controls** (OPTION MAXCTRLS) could damage the network's memory, and with Bluetooth on Bluetooth's: RUN, NEW and loading a program freed the old program's controls (and its serial ports' buffers) after the memory they were in had already been cleared, and each such free went on to free the memory kept above it for the WiFi and Bluetooth. Programs then printed lwIP errors ("mem_free: illegal memory") or the Colour Maximite 2 stopped. In 8.00.00b1 too, on any board with OPTION MAXCTRLS and OPTION WIFI. The old program's I/O is now closed first, as on the PicoMite, and a second free of the same memory does nothing.
- **Bluetooth:** a wrong position read from the radio chip's Bluetooth buffer (once, on a Generation 2 with a speaker connected) made the firmware overwrite 56KB of its memory and stop. Such a position is now refused, and the read tried again at the next poll.
- **WEB TCP CLIENT REQUEST** into a 64KB array (DIM b%(8192)) received nothing ("No response from server"), and into a larger one lost part of each packet. The PicoMite had the same fault, now fixed there too.
- **Memory:** MMBasic's memory for variables could be given space that the C library's own allocator had already handed out (used by the audio decoders, JSON, the file system and now Bluetooth), when a program filled the memory. They are now kept apart.
- **LGETSTR$** of exactly 255 characters wrote a zero one byte past its result, into whatever came next in memory: an open file's record (a reader's SQL script then failed at COMMIT with "SQL: disk I/O error"), a string or an array. In 7.00 and the PicoMite too, where it shows less often.
- **WEB CONNECT** with no parameters joined OPTION WIFI's network again only after a failed connection, not when the WiFi was simply down (after a loadable program's join to another network, for example), so only CPU RESTART brought it back. It now joins whenever it is not connected, as the manual says. The PicoMite has the same fault.
- **MM.VER** is 8.000002.

### What behaves differently

- **New keyword:** BLUETOOTH. A program that uses it for its own variable must rename it.
- **With Bluetooth on** (OPTION RADIO BOTH or BLUETOOTH) the WiFi's four pins (32, 33, 38 and 40) belong to the radio, as with OPTION WIFI, and MM.INFO(HEAP) is 64KB less.
- **OPTION LIST** shows OPTION RADIO when it is not what OPTION WIFI alone gives, and OPTION AUDIO BLUETOOTH when it is set.

### Structural changes

For those who build the firmware or study its source:

- **BTstack** (BlueKitchen, at the commit of pico-sdk 2.3.1) is in Middlewares/Third_Party/btstack, unchanged (tools/port_btstack.py). The PicoMite's Bluetooth files are copied into Src/net/bt/picomite by tools/port_bt.py with four mechanical changes; the Colour Maximite 2's side is Src/net/bt/BTMite_cmm2.c, with pico-sdk's HCI transport for the CYW43439.
- **The flash:** the CYW43439's firmware is now kept compressed (141KB in place of 225KB), and unpacked by Mark Adler's puff (Middlewares/Third_Party/puff, zlib licence) when it is loaded into the chip. That made room for Bluetooth in the network's .net section (bank 2's sectors 3 to 6).
- **RAM:** the radio's data (the driver, lwIP, Mbed TLS, BTstack and Src/net) moved to the top 32KB of the D2 RAM. Bluetooth has its own 64KB heap, taken from MMBasic's SDRAM heap and kept across RUN and NEW, as the network's block is.
- **The options record** is layout 5: OPTION RADIO, OPTION AUDIO BLUETOOTH and 2KB of Bluetooth pairings (3,260 bytes). OPTION DISK LOAD also takes 8.00.00b1's layout 4 and 7.00's files.
- **Tokens:** BLUETOOTH is a new command token at the end of the command table, so no other token moved; the image format is still 7.
- **The loadable programs' services** are version 22 (Inc/cmm2img.h; the network's side is Src/net/LoaderNet.c).

### The programs

CMM2_Programs_8.00.00b2.zip is 8.00.00b1's zip with micropython.app replaced (it needs 8.00.00b2), the zeptoforth folder replaced (1.17.2.1, with bezier.fs) and README.txt for this version. The licences folder adds BTstack's licence (for the firmware's Bluetooth) and micropython-lib's (for MicroPython's network modules). The other programs are unchanged and run on 8.00.00b2 as on 8.00.00b1.

### Tested

On a Generation 2 with the WiFi module, Bluetooth on and a speaker connected, and a Generation 3 with the WiFi module, with the firmware of 17 November (this release but for the three fixes of 18 November: LGETSTR$, WEB CONNECT and MM.INFO(MAX GP)); and on a Generation 1 with the WiFi module:

- **The regression** on both: the test programs, the PicoMite tests, the crash tests, the program corpus, the PicoMite's Testfiles and SP Tools (686 of 727, as before). No change from the last runs but what the WiFi module's pins, its memory and the network bring, and the expected output of the GP pin test (GP40 to GP46).
- **The RUN and Bluetooth faults fixed above** were found by this regression on the Generation 2: with the fixes, the programs that failed ran clean six times over.
- **The update from 8.00.00b1** on the Generation 2, as a user does it: 8.00.00b1 written fresh, a library and its .lib file and the options saved; 8.00.00b2 written without a full erase; the options loaded, the library kept and working, the .lib file loaded.
- **MicroPython** (the zip's micropython.app) on both: its new modules, the pins and the LED, the clock, SQLite and an HTTPS fetch; on the Generation 3 also the book's Appendix K example and a short sound through HDMI. Every one of the book's 162 example programs ran on the Generation 2 with this release's services (on a build before the RUN and Bluetooth fixes, which do not touch loadable programs).
- **Bluetooth** on the Generation 3 with the WiFi: turned on, a scan finding a speaker, the 64KB set aside, COM8's message with no device. On 16 November, with this release's Bluetooth code: a Bluetooth Classic keyboard and its touchpad, a speaker and an HM-10 serial module on COM8 (both ways) on a Generation 2, and the regression on all three generations.
- **Generation 1**, on 18 November: the regression, with the LGETSTR$ fix, the same as on 15 November but for one test now right (SP Tools 686 of 727); then this release's file: MM.INFO(MAX GP), the program corpus's WiFi programs and TFTP as on 15 November, WEB CONNECT after a failed join, SQL, and MicroPython: 159 of the book's 162 example programs in one session, the network's included (two run out of memory there: below; the last restarts the board, as it is meant to, and was run on its own). The LGETSTR$ fix also on the Generation 2: the reporter's programs and the SQL tests.
- **zeptoforth** (the zip's), on the Generation 1 and a Generation 3, each with the saved system made on it: float64 108 of 108, the Black-Scholes and solar eclipse programs (the eclipse identical to MMBasic's output), the words tests for the documentation, the graphics and tasks under stress, and the fixes above (closures bound in a loop, DEFER and IS, CREATE and DOES> on one line). The stress test's count of a task's card reads now asks only that it ran: an old 4GB card reads at a fifth of the speed.

### Known problems

- **Bluetooth game controllers** have not been tried with a real controller yet.
- **Why the radio chip once gave a wrong Bluetooth buffer position** is not known; the firmware now refuses it (above), so it costs at most a packet.
- **Bluetooth and the network wait while a loadable program runs:** a Bluetooth keyboard does not type into it and a speaker plays nothing (MicroPython's network is the exception: it services the network itself).
- **The Bluetooth serial device:** a Bluetooth LE module passes on only part of a long burst at 115200 baud (the module's limit): send in pieces or more slowly.
- **MicroPython on a Generation 1** has about 1.6MB for Python. In one long session two of the book's games (ch19/05 and ch25/02) still run out of memory after the examples before them; each runs after Ctrl-D (a soft reset).
- **The WebMite's own example programs** have not all been tried yet.
- **A Generation 3 can reset when its HDMI cable is unplugged** (the cable's shield meeting the monitor's ground on the reset line). The next board has a fix.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults fixed in 8.00.00b1.

### The manuals

- **The User Manual** is for 8.00.00b2: the new chapter Bluetooth, with the BLUETOOTH command, OPTION RADIO, OPTION AUDIO BLUETOOTH, COM8 and MM.INFO$(BLUETOOTH ...) in the references; GP40 to GP46 in Using the I/O Pins; WiFi and Bluetooth in Porting Programs.
- **Colour Maximite 2 Loadable Programs** adds services 21 and 22: the clock's alarm, the network, the LED and gp_pin.
- **The App User Guide**: the MicroPython chapter (what it has now, and the book), and the zip's name.
- **The C Compiler guide** is unchanged apart from the zip's name. The 386 PC Emulator guide and the Stepper reference are unchanged.

### Licences

The firmware's own licence (LICENSE) is unchanged. Bluetooth brings **BTstack**, whose licence allows redistribution and use "solely for personal benefit and not for any commercial purpose or for monetary gain" (Raspberry Pi's licence for BTstack covers only its own chips): free for the free firmware, but anyone who sells boards with it needs a commercial licence from BlueKitchen. cyw43-driver's copy carries the same condition, as in 8.00.00b1. puff (zlib licence) unpacks the chip's firmware. Each licence is beside its code in Middlewares/Third_Party, and in the licences folder of the zip.

## 8.00.00b1 (16 November 2026)

*16 November 2026. Compared with 7.00.00RC6, the last version released.*

This is the first beta of MMBasic 8.00 for the Colour Maximite 2. Please report problems on the Back Shed forum.

**7.00.00RC6 is the last release of version 7.** It is highly functional and well tested, and can be used as it is, but there will be no full 7.00.00 release: version 8 is needed for the new Generation 3 and for WiFi, and all further work goes into it.

The same firmware file runs on the Generation 1, the Generation 2 and the new Generation 3.

Version 8 brings:

- **WiFi and the Internet.** With a WiFi module on the rear I/O connector the Colour Maximite 2 runs the WebMite's networking: a web server, web and TLS clients, UDP, MQTT, time from the Internet, a Telnet console and TFTP file transfer, with the WebMite's WEB commands.
- **The Generation 3.** A Generation 2 with an HDMI output in place of VGA, with the sound sent to the HDMI monitor as well as to the audio socket.
- **Programs always run from RAM.** The BASIC program is never written to the flash, so loading is quicker and editing and running programs no longer wear it. The flash it used now holds the networking.
- **USER modules.** Commands and functions of your own, written in C, which a BASIC program calls like the built-in ones.
- **SQL fixes**, with text values of any length, and more of the PicoMite's commands for programs written for it.

### Before you update

Read this section first: going from 7.00 to 8.00 changes where the program and the library are kept.

**Save your program to the SD card.** Version 7 kept the program in the flash; version 8 puts its own code in that part of the flash, so the program held there is lost when the new firmware is written.

**Save the options first, and load them again afterwards**, as with every update. Writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and:

```
OPTION DISK LOAD "A:/myoptions"
```

A file saved by OPTION DISK SAVE under 7.00 loads into 8.00 (its WiFi options start off). The console runs at 115200 baud until the options are loaded. The variables saved with VAR SAVE and the files on the SD card are kept.

**The library has to be loaded again.** The flash library survives the update, but version 8 numbers some of its functions differently (below), so a library saved by 7.00 would call the wrong ones. When the options are loaded, MMBasic says "The library was saved by another firmware version and has been discarded: LIBRARY LOAD its files again". Load it from its source files with LIBRARY LOAD. A .lib file saved by LIBRARY DISK SAVE under 7.00 is refused for the same reason.

**The flash slots** (FLASH SAVE n) are files on the SD card and are kept, but a program saved in one by 7.00 is refused ("Flash slot n holds ... from another firmware version: load it and save it again"). Load the program from its .bas file and FLASH SAVE it again.

**A program that runs at power up** must now be the file AUTORUN.BAS in the root of the SD card, with OPTION AUTORUN ON (see Programs in RAM below).

**Going back to 7.00** is possible: write 7.00.00RC6 with "Full chip erase" ticked in STM32CubeProgrammer, then OPTION DISK LOAD an options file saved by 7.00 (7.00 cannot read one saved by 8.00), and LIBRARY LOAD the library's files again.

Copy CMM2_Programs_8.00.00b1.zip to the card as well if you use the programs in it. The programs are the same as in the RC6 zip; only its README and the licences of the firmware's network code are new.

### What is new

#### WiFi and the Internet

The networking is the PicoMite's: the WebMite firmware's code, unchanged, with the same WEB commands, options and functions, so a WebMite program runs as it is, apart from the I/O pins it uses. The User Manual has a new chapter, WiFi and Internet Functions.

- **The module.** A Raspberry Pi RM2 (the WiFi chip of the Pico W, an Infineon CYW43439) on the rear I/O connector, using four pins: 40 (clock), 38 (data), 33 (chip select) and 32 (power). On a Generation 1 the connector is turned through 180 degrees, so the module plugs on the other way round: its pin 1 always goes to the connector's pin 1.
- **Turning it on.** OPTION WIFI ssid$, password$ [, name$] [, country$], or with a fixed IP address. Without OPTION WIFI the module is switched off and the four pins are free. If no module answers at start-up the Colour Maximite 2 says "WiFi module not found" and carries on without the network.
- **What works:** WEB CONNECT, SCAN, PING and NTP; the web server (OPTION TCP SERVER PORT, WEB TCP INTERRUPT, WEB TRANSMIT PAGE and FILE, several clients at once); TCP clients, encrypted with TLS too (WEB OPEN TLS CLIENT, with WEB TLS CA to check the server's certificate); UDP (OPTION UDP SERVER PORT, WEB UDP SEND, MM.ADDRESS$, MM.MESSAGE$); MQTT (WEB MQTT CONNECT, PUBLISH, SUBSCRIBE, MM.TOPIC$); the Telnet console (OPTION TELNET CONSOLE ON, or ONLY to leave the serial port out); TFTP file transfer to and from a PC (OPTION TFTP ON); MM.INFO(IP ADDRESS), (WIFI STATUS), (TCPIP STATUS), (TCP REQUEST n), (MAX CONNECTIONS), (TELNET) and the rest.
- **Memory.** The network keeps 128KB for itself while OPTION WIFI is set. On a Generation 2 or 3 it comes from BASIC's memory for variables (MM.INFO(HEAP) is 128KB less). On a Generation 1 it is the top of the video memory, so some modes and colour depths have one page fewer (the chapter lists them) and the memory for variables and loadable programs is unchanged.
- **Loadable programs.** The network waits while a loadable program (.app) runs. On a Generation 1 a program built to use the video memory (Doom, the emulators) is lent the network's memory as well, so afterwards the network starts again from the beginning and joins the WiFi network again, in about seven seconds.
- **Differences from the WebMite:** the pins; no heartbeat LED; no PLAY STREAM (it needs a VS1053); and WEB TCP INTERRUPT 0, which the WebMite's manual gives for turning the interrupt off, is an error, on the WebMite too.

#### The Generation 3 (HDMI)

The Generation 3 is a Generation 2 whose video goes through a MacroSilicon MS7210, which turns it into HDMI. The firmware recognises it at start-up; MM.DEVICE$ returns "Colour Maximite 2 G3".

- **Every mode** shows, from power up, including OPTION PICOMITE's resolutions. Modes whose pixels are wider than a standard mode's are sent at a standard rate with each pixel repeated, so that monitors accept them: mode 7 reaches the monitor as 640 x 480 at 75Hz, 12 as 1920 x 1080 at 60Hz, 13 as 800 x 600, and 4, 5, 6 and 17 as 640 x 480. Mode 18 is sent as 1024 x 600, the resolution of many small HDMI displays.
- **Full colour levels:** white is full white. OPTION VGA OUTPUT and OPTION HORIZONTAL OFFSET are kept but not used on a Generation 3.
- **Sound through HDMI** as well as the audio socket: everything MMBasic and the loadable programs play reaches the HDMI monitor's speakers too, sixteen bits unchanged.
- **OPTION DVI ON** sends DVI instead, without sound, for a monitor (or an HDMI to DVI adapter) that does not accept the full HDMI signal. It gives "Needs a G3" on a Generation 1 or 2.
- **UPDATE FIRMWARE** works on a Generation 3: the HDMI chip is reset first, so that it stays quiet while the processor's bootloader runs.

#### Programs always run from RAM

- The program is held in 512KB of the SDRAM, as OPTION RAM did in 7.00, on every generation. It is never written to the flash, so loading is quicker and editing and running programs do not wear the flash. LIBRARY SAVE and the options are the only writes to the flash that remain.
- OPTION FLASH and OPTION RAM are gone; typing either gives the ordinary error for an unknown option. An options file saved by 7.00 with either set loads without error.
- **The program is lost** when the power is removed, or on a reset (the reset button or the watchdog).
- **The program is kept over an option's restart:** when a command restarts MMBasic (an OPTION that needs a restart, OPTION RESET and the like), MMBasic first saves the program to a temporary file on the SD card and loads it back after the restart, so LIST, RUN and EDIT carry on. Without an SD card the program is lost, as with OPTION RAM.
- **OPTION AUTORUN ON** runs A:/AUTORUN.BAS at power up or after the watchdog. Without a card it goes to the prompt.
- **The library** has a 128KB sector of the flash to itself, so it no longer takes space from programs.

#### USER modules

USER LOAD "file" loads a module of your own, written in C with the loadable programs' tools; then USER name [arguments] runs one of its commands and USER(name [arguments]) one of its functions, which read their keywords and arguments with the interpreter's own routines, as built-in commands do. USER CLOSE unloads it. RUN, NEW and CHAIN unload it with the rest of the program's memory, and the next USER or USER( loads it again from the same file; loading it again also picks up a rebuilt module without a restart.

The companion manual, Colour Maximite 2 Loadable Programs, has a new chapter, USER Modules, and the tools have a module to start from (tools/sdk/examples/user/proforma.c), built with build.py --user. The SQL command works the same way, with SQLite as its module, and a USER module can be loaded at the same time as the SQL module.

#### SQL

The three faults homa found in RC6 are fixed:

- **Ctrl-C** in a long statement gives the error "SQL: stopped by Ctrl-C", which ON ERROR SKIP catches like any other error; before, it ended the program.
- **Long text:** SQL(LONGSTRING n, a%()) reads a column of any length into a LONGSTRING and returns its length. A LONGSTRING among a statement's values gives its text to a ? parameter, and a statement itself can be a LONGSTRING, for one longer than 255 characters. A string too long for SQL(n) is still an error, but the query stays on its row, so a program can read the column again with SQL(LONGSTRING.
- **SQL INSERT of an array of structures** that stops part way (an error or Ctrl-C) now undoes its rows and closes its transaction; before, every later change was lost at SQL CLOSE.
- UTF-16 databases made on a PC open (also in the RC6 zip's sql.mod since 16 November).

#### For PicoMite programs

- **WATCHDOG HW timeout** and **WATCHDOG HW OFF**, under OPTION PICOMITE, work the ordinary watchdog (timeout 1 to 8331 ms, the PicoMite's limit), so a PicoMite program that uses the hardware watchdog runs unchanged.
- **MM.INFO(BOOT COUNT):** the number of starts, kept in the clock's battery-backed memory.
- **OPTION COUNT** under OPTION PICOMITE: accepted when it names the Colour Maximite 2's own four counting pins (7, 13, 15 and 24, which are GP6 to GP9), in any order; any other pin is an error that says which pins count here.
- **MODE 19** is now 720 x 400 at 70Hz, the PicoMite's 720x400, which OPTION PICOMITE's 720x400 now uses at full screen (it was shown in a corner of 848 x 480).
- **640x480 at 75Hz:** OPTION RESOLUTION 640x480, 315000 (and RESOLUTION or OPTION PICOMITE with that speed) gives 75Hz, as on the PicoMite; MM.INFO(MODE) then returns 20.
- Geoff Graham's Retic, the WebMite irrigation controller, runs under OPTION PICOMITE with only its pins changed.

#### Other changes and fixes

- **OPTION COMPILE** compiles plain BLIT, BLIT WRITE (drawn directly: fire.bas 61.5 to 24.4 ms a frame), SPRITE SHOW, HIDE and NEXT, IMAGE RESIZE_FAST and RGB colour constants.
- **TURTLE ARC LEFT and ARC RIGHT** gave "Expression syntax"; they work now.
- **PIXEL(** in an 8-bit colour mode returns the colour the palette holds, on every board.
- **MODE 18** and OPTION PICOMITE's 1024x600 on VGA are sent as 1024 x 768 at 60Hz with the 600 lines in the middle, as many VGA monitors refuse 1024 x 600. A Generation 3 sends 1024 x 600 itself.
- **The first start's time:** the tens of hours accepted any key, so an Enter was taken as a digit.
- **The first start's font:** after a firmware update with the options erased, every program's END could fail with "Invalid font number #16".
- **TIMER = n** no longer resets the clock underneath: TIMER is now an offset from it, as on the PicoMite, so timeouts (and the network's clock) never go backwards.
- **MM.VER** is 8.000001.

### What behaves differently

- The program is lost at power off and reset, and OPTION FLASH and OPTION RAM are gone (above).
- **The memory for variables is smaller:** about 4MB on a Generation 1 (it was 5MB, 4.5MB with OPTION RAM) and 15MB on a Generation 2 or 3 (15.5MB), because the program and the CSUBs' code now each have their own 512KB. A loadable program on a Generation 1 borrows about 3.75MB at the command prompt (it was 4MB); all the programs in the zip still fit.
- **MODE 19** is 720 x 400; in 7.00.00RC5 and RC6 it was 640 x 512, an experiment.
- **EOF(, LOC( and LOF(** are now one token internally (LIST shows them as before). This moved the function tokens after them, which is why a library, a .lib file or a flash slot saved by 7.00 is refused.
- **New keywords:** WEB, USER, USER(, MM.MESSAGE$, MM.ADDRESS$ and MM.TOPIC$. A program that uses one of these names for its own variable or array must rename it.
- **With OPTION WIFI set** pins 32, 33, 38 and 40 and SPI2 belong to the network: SETPIN refuses them and the SPI2 command cannot open SPI2.

### Structural changes

For those who build the firmware or study its source:

- **Branches:** main stays 7.00. Version 8 is on the branch v8-dev (v8-wifi is the same commit at this release).
- **The flash:** bank 2's sectors 3 to 6 (512KB), the program's until 7.00, are now firmware: the network stack is there, in a .net section of about 430KB. Sector 7 is the library's alone and sector 2 still holds the options. The firmware file grew from 1.41MB to 1.87MB. TURTLE and DRAW3D moved from bank 1 to bank 2, leaving about 18KB of bank 1 free.
- **The SDRAM:** the program's 512KB is at the very top (Generation 1 0xD0780000, Generation 2 0xD1780000), with the 512KB executable window for CSUB code below it (together one 1MB executable MPU region), the heap below that, and the compiler's stream directly after the video memory. The Generation 2's 8MB for loadable programs is unchanged. The User Manual's memory map (Special Functions and Characteristics) has the details.
- **Third-party code** in Middlewares/Third_Party, each with its licence: lwIP 2.2.1, Mbed TLS 3.6.6 and George Robotics' cyw43-driver with Infineon's CYW43439 firmware, at the commits the PicoMite's pico-sdk 2.3.1 has, unchanged.
- **The PicoMite's network code** (MMtcpserver.c, MMTCPclient.c, MMudp.c, MMMqtt.c, MMntp.c, MMping.c, MMtelnet.c, MMtftp.c, WiFi.c, mqtt.c, tftp.c) is copied unchanged into Src/net/picomite by tools/port_net.py; the Colour Maximite 2's side is Src/net/WebMite_cmm2.c, with the radio's bus on SPI2 in half-duplex at 24MHz (20MHz on a Generation 1 at 400MHz) in Src/net/cyw43_bus_cmm2.c. The network's .data and .bss are grouped by the linker script, so that a Generation 1 can start the network again after lending its memory.
- **The Generation 3:** Src/MS7210.c (the HDMI chip: reset on PG3, set up over its own I2C, the clock on PG7 doubled for the wide-pixel modes) and Src/HdmiAudio.c (SAI2 as I2S at 44,117.6Hz to the MS7210).
- **USER modules:** Src/User.c and Inc/cmm2user.h; the loadable programs' services are version 20 (no new services: the start block gains a table of the interpreter's routines for a module).
- **The options record** is layout 4, 1,212 bytes (the WEB options and OPTION DVI added); OPTION DISK LOAD also takes 7.00's 992-byte files.
- **Tokens:** EOF( LOC( LOF( are one function token, EOFLOCLOF(, as BIT( BYTE( FLAG( are; SQL( is 0xFC, USER( 0xFD, and 0xFE is free. The image format is 7, and the flash library is now checked for it at start-up and by LIBRARY DISK LOAD.
- **TIMER** is an offset on the microsecond count (GetuSec), not a rewrite of the hardware timer.

### The programs

CMM2_Programs_8.00.00b1.zip has the same programs as the RC6 zip as it has been since 16 November (with the UTF-16 sql.mod), and they run on 8.00.00b1 unchanged, on the Generation 3 as well. README.txt is new, for this version, and the licences folder has the licences of the firmware's network code.

### Tested

- **Generation 3:** every mode on two HDMI monitors, OPTION PICOMITE's resolutions and modes, the emulators and Doom; the sound through HDMI checked bit for bit (65,536 frames identical to the file); OPTION DVI; the regression tests as on a Generation 2.
- **Generation 1 and Generation 2:** the full regression (the test programs, the PicoMite tests, the crash tests, the program corpus and SP Tools) with the same results as before, every video mode and the sound.
- **WiFi** on all three generations: joining, scanning, ping, the time, the web server (several clients at once), HTTP and HTTPS clients (with the certificates checked by WEB TLS CA), UDP, MQTT, TFTP and the Telnet console; the firmware with OPTION WIFI set and no module, and without the option; the regression run again with the network up, with no change but the network tests. Retic ran on a Generation 3 with its web pages in use from a PC.
- **USER modules** on a Generation 1 and a Generation 3.
- **The update from 7.00.00RC6** on a Generation 2, as a user does it: RC6 with a library using EOF(, LOF( and INPUT$(, its options saved; 8.00.00b1 written without a full erase; the options loaded, the library discarded with the message above, its .lib file refused, and the library loaded again from its source and working.

### Known problems

- **Bluetooth:** the RM2 module also has Bluetooth, which is not used yet.
- **The WebMite's own example programs** have not all been tried yet; the chapter's examples and Retic have.
- **A Generation 3 can reset when its HDMI cable is unplugged** (the cable's shield meeting the monitor's ground on the reset line). Switching the monitor off and on is fine. The next board has a fix.
- The network waits while a loadable program runs.
- The known problems of 7.00.00RC6 remain, apart from the three SQL faults, now fixed.

### The manuals

- **The User Manual** is for 8.00.00b1: the new chapter WiFi and Internet Functions, with every WEB command, option and function in its references; Running Programs (programs in RAM, kept over an option's restart, AUTORUN.BAS); the Generation 3's HDMI in Hardware Features; the new memory map; OPTION DVI, WATCHDOG HW, MM.INFO(BOOT COUNT), OPTION COUNT, USER and USER(, SQL(LONGSTRING, MODE 19; OPTION FLASH and OPTION RAM removed.
- **Colour Maximite 2 Loadable Programs** adds the chapter USER Modules, build.py --user and services version 20.
- The App User Guide, the C Compiler guide and the 386 PC Emulator guide are unchanged apart from the zip's name.

### Licences

The firmware's own licence (LICENSE) is unchanged. The network code brings lwIP (BSD-3-Clause), Mbed TLS (Apache-2.0) and George Robotics' cyw43-driver, each with its licence beside it in Middlewares/Third_Party, and Infineon's firmware for the CYW43439, which the driver loads into the chip. Their licence texts are also in the licences folder of the zip.
