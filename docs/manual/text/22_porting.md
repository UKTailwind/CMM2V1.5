# Porting Programs

This chapter covers some of the considerations involved in porting programs to the Colour Maximite 2: first from the PicoMite, whose version of MMBasic the Colour Maximite 2 now shares, and then from the original Colour Maximite.

## Running PicoMite Programs

The language of MMBasic version 7 is the same on the PicoMite and the Colour Maximite 2, so most PicoMite programs run with few or no changes. The differences come from the hardware:

- **The display.** The PicoMite's MODE numbers mean other resolutions on the Colour Maximite 2 (MODE 1 here is 800 x 600). OPTION PICOMITE VGA or HDMI makes MODE the PicoMite's, so that the program needs no change (see Running PicoMite Programs in the chapter Video Modes and Pages). Without it, change a program's MODE statements as the table in that chapter shows: the PicoMite's MODE 2 is MODE 7,4 here and its MODE 3 is MODE 8,4, with the same 16 colours, framebuffers and layers (FRAMEBUFFER) and the same screen memory for PEEK and POKE. Its MODE 1 is MODE 8,1, with the same tiles (TILE), framebuffers and screen memory. TILEMAP, SPRITE and BLIT work on these modes as on the PicoMite.
- **Image slots.** FLASH LOAD IMAGE loads images into the slots 1 to 8, as on the PicoMite. Slots 4 to 8 are held in RAM; slots 1 to 3, the PicoMite's flash slots, are kept on the SD card (see Image Slots in the chapter Video Modes and Pages).
- **Drives.** On the PicoMite A: is its internal flash filesystem and B: its SD card. On the Colour Maximite 2 both A: and B: are the SD card, and a USB flash drive is C: on both. A program that uses B: works unchanged; one that uses A: uses the SD card.
- **I/O pins.** The PicoMite's pin names (GP0, GP1 and so on) stand for the pins of the rear connector with the same functions, in every mode, and the PicoMite's SETPIN commands that give COM ports, I2C, SPI, PWM and IR their pins are accepted (see PicoMite Pin Names in the chapter Using the I/O Pins). A pin number is the Colour Maximite 2's (see the chapter Hardware Features). With OPTION PICOMITE, PWM and SERVO take the PicoMite's arguments, on PWM channels 1 and 2.
- **WiFi and Bluetooth** need the WiFi module: on the board of a Generation 3, on the rear I/O connector of a Generation 1 or 2. On a board without the module a USB Wi-Fi adapter can give the WiFi instead, and on any a USB Bluetooth dongle can give Bluetooth. With them, the WEB and BLUETOOTH commands are the PicoMite's, and a WebMite program runs apart from the few things listed in Differences from the WebMite in the chapter WiFi and Internet Functions (and, for Bluetooth, Differences from the PicoMite in the chapter Bluetooth).
- **Hardware the Colour Maximite 2 does not have:** PIO, LCD display panels and touch, cameras, the LCD and KEYPAD commands and the PicoMite's flash filesystem. Programs that use these cannot run without changes. (With OPTION PICOMITE the RTC command works: see below.)
- **CSUBs.** A CSUB built for the PicoMite runs unaltered if it uses only MMBasic's call table and none of the PicoMite's hardware (the Colour Maximite 2 provides the PicoMite's call table as well as its own). A CSUB can also be built for the Colour Maximite 2 with mmb2csub using --target cmm2.
- **MM.DEVICE$** returns "Colour Maximite 2", "Colour Maximite 2 G2" or "Colour Maximite 2 G3" so a program can tell which computer it is running on. With OPTION PICOMITE it returns the name of the PicoMite that the option gives, so that a program that configures itself by it does so as on that PicoMite.

### What OPTION PICOMITE Changes

Besides the display, OPTION PICOMITE makes these commands and functions behave as they do on the PicoMite. Without it they are the Colour Maximite 2's.

- **Colours.** RGB() gives a 24-bit number, so PIXEL(x, y) = RGB(RED) can be true, and RGB(BROWN), RGB(GRAY) and RGB(LIGHTGRAY) are the PicoMite's colours. PIXEL() in MODES 4 and 5 gives the PicoMite's values. MAP MAXIMITE sets the PicoMite's 16 colours in MODES 2, 3 and 5, and OPTION LEGACY ON works in any mode and takes the colours 0 to 15.
- **Drawing.** PIXEL x, y, -1 sets the position that the next PRINT writes at, and LINE x1, y1 and LINE x1, y1, x2 are accepted. BLIT READ, WRITE, CLOSE, LOAD and LOADBMP have buffers of their own, separate from SPRITE's. BLIT MEMORY332 draws a picture of 8-bit pixels in MODE 5. SAVE IMAGE and SAVE PNG save the picture with the layer over it.
- **Programs.** LOAD file$ [, R] [, C] and SAVE file$ load and save the program in memory, and AUTOSAVE, XMODEM SEND and XMODEM RECEIVE need no file name. If the program has no name, SAVE, AUTOSAVE and XMODEM use the file A:/untitled.bas. In RUN file$, text$ the text is a string expression, whose value is MM.CMDLINE$. Words that are not a string expression (RUN "zip.app", -r a.zip b) are taken as they stand. EDIT FILE file$ edits a file and leaves the program in memory alone.
- **Files.** FILES and NEW can be used in a program. MM.INFO(EXISTS FILE f$) is -1 for a folder, and MM.INFO(FILESIZE f$) is 0 for a folder and for a file that does not exist. LOAD DATA and SAVE DATA use the file name and the address exactly as they are given. After DRIVE "B:", MM.INFO(DRIVE) is B:, though A: and B: are the same SD card.
- **Serial ports.** The USB serial devices are COM3 to COM6 and the Bluetooth serial device is COM7.
- **Clock.** DATE$ can be set with the year first (DATE$ = "2026-12-31"). RTC GETTIME and RTC SETTIME read and set the Colour Maximite 2's clock.
- **Threads.** THREAD SIZE and THREAD START ... SIZE accept 6 to 512.
- **MM.INFO.** The PicoMite's items that the Colour Maximite 2 does not have are accepted, with the value that it can give for each.
- **Options.** The OPTION commands that describe a PicoMite's hardware (OPTION SYSTEM I2C, SDCARD, AUDIO I2S and the like) are accepted and do nothing.
- **I/O.** PIN(TEMP) and PIN(BOOTSEL) are accepted without quotes, and the frequency of PWM can have a fraction.
- **MEMORY COPY** accepts steps for the source and the destination.
- **Messages.** "Syntax" is "Invalid syntax", and a few other messages have the PicoMite's words, for a program that tests MM.ERRMSG$.

## Porting from the Original Colour Maximite

There is a high degree of backwards compatibility in the Colour Maximite 2 and most programs written for the original Colour Maximite will run with little effort, however, as can be expected, there are some differences that need to be addressed.

Most of these differences involve the more specialised functions such as graphics, input/output and some functions like the random number generator. Note that not all differences are listed here, just the more important ones that are likely to cause problems when porting programs.

## Variables

In the original Colour Maximite it was possible to define variables with the same name but using a different type. For example, it was possible to use the following: v=3.4512 and v$="abcdefg" in the same program (ie, the variable was defined as both a float and a string). This is not allowed in the Colour Maximite 2, variables must be unique regardless of their type.

## Floating Point

In the Colour Maximite 2 floating point is double precision. This means that if a number is printed without formatting it will contain more significant digits than the same number on the original Colour Maximite. Generally, this will not cause an issue but it might mess up numbers that need to be printed in neat columns.

## Graphic Commands

The syntax of the graphic commands PIXEL, LINE, BOX and CIRCLE have completely changed. However, using the command OPTION LEGACY ON you can change these commands back to the same syntax as used in the original Colour Maximite. This option is not saved so it needs to be placed in the program before any graphic commands are used.

This option will also cause the drawing commands to accept colours in the range of 0 to 7. However, the colour shortcuts (red, blue, etc) are not defined as they were on the original Colour Maximite so, if these are required, they will need to be defined in the program as follows:

```
CONST Black = 0
CONST Blue = 1
CONST Green = 2
CONST Cyan = 3
CONST Red = 4
CONST Purple = 5
CONST Yellow = 6
CONST White = 7
```

You can also use OPTION LEGACY OFF to switch back to the Colour Maximite 2 syntax, so it is possible to mix both forms of the graphics commands in the one program.

The VGA display mode is not changed with this option so it should be specifically set to MODE 4, 8 for emulating the 480x432 resolution of the original Colour Maximite or MODE 5, 8 for emulating its 240x216 resolution.

The syntax of the MODE command has changed. The Scan Line Colour Override function is not supported in the Colour Maximite 2.

## Fonts

The FONT command has a completely different purpose and syntax in the Colour Maximite 2. The Colour Maximite 2 has the ability to load fonts using the LOAD FONT command and you can convert the original Colour Maximite's font files to this format using the program FontTweak included in the Colour Maximite 2 download zip.

The BLIT command is compatible with the exception that it does not implement the optional parameter specifying which colour planes to copy.

## Sprites

As with the original Colour Maximite sprites can be loaded from a Maximite sprite file using the command:

```
SPRITE LOAD filename$ [,start_sprite_number]
```

This is compatible with the original Colour Maximite however the Colour Maximite 2 has a few improvements:

- An optional third parameter is available in the first line of the sprite file in which case the first parameter becomes the width and the third parameter the height. Both width and height can be set to any size.
- If only two parameters are specified the first parameter sets both the width and height and can be a number other than 16.
- Multiple sprite files can be loaded by specifying the optional 'start_sprite_number' to ensure that the sprites from different files do not overlap. This parameter defaults to 1 if not specified.

The following example shows a red mouse pointer. The first line of the file holds the parameters for the sprite (ie, the width, the number of sprites in the file, and the height in that order).

```
13,1,19
4
44
4 4
4  4
4   4
4    4
4     4
4      4
4       4
4        4
4         4
4          4
4      444444
4   4  4
4  44  4
4 4  4  4
44   4  4
      4  4
      4444
```

The above sprite can be saved as "mouse.spr". Then the following commands will load and show it:

```
SPRITE LOAD "mouse.spr", 5
SPRITE SHOW 5, 100, 100, 1
```

Note that a space character is interpreted as BLACK in 8 and 16-bit colour modes and transparent BLACK in 12-bit colour. A "0" is interpreted as NOTBLACK in 8 and 16-bit colour modes and solid BLACK in 12-bit colour.

## SOUND and TONE

The SOUND command has a different purpose and syntax in the Colour Maximite 2 and should be replaced with the PWM command. The TONE command has been replaced by PLAY TONE.

## SD Card and File Related Commands

The SD card is drive A: (also called B:). The commands PLAYMOD, LOADBMP and SAVEBMP have changed names: see PLAY MODFILE, LOAD BMP and SAVE IMAGE. CHAIN, the LIBRARY commands and DRIVE are available, as described in this manual.

## Special Devices

LCD displays, Real Time Clocks (RTC) and keypads are not supported in the Colour Maximite 2. These can all be implemented in BASIC.

## CONFIG Commands

Relevant CONFIG commands in the original Colour Maximite have been converted to OPTION commands.

## Error Handling

Error handling using the OPTION ERROR commands has changed (see ON ERROR).

## Random Number Generator

The Colour Maximite 2 has an advanced random number generator based on an analog circuit that generates a sequence of true random numbers which will never repeat. For this reason RND cannot be seeded to give a repeatable sequence (RANDOMIZE is accepted, for programs written for the PicoMite, but it does not change the numbers that RND returns).

The original Colour Maximite generated a pseudo random number sequence that always repeated with the same seed and in some rare cases this is what the programmer requires. If you need this behaviour you can use the following to generate a repeatable set of random numbers:

```
FUNCTION pseudo() AS FLOAT
  STATIC seed% = 7
  STATIC a% = 1103515245, c% = 12345, m% = 2^31
  seed% = (a% * seed% + c%) MOD m%
  pseudo = seed% / m%
END FUNCTION
```

Change the assignment to seed% to change the seeding number.
