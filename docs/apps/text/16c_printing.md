# Printing

printer.app prints text files, .BAS listings and pictures (JPG, PNG and BMP) on a printer that is on your network. Listings and the output of a BASIC program can also be sent to it with MMBasic's OPEN "LPT1:" command.

It prints on plain paper, A4 or US letter. Text is printed in black, with 80 columns and 62 lines on an A4 page or 58 on a letter one. Pictures are printed in colour, except on a laser printer that takes PCL.

It has been run on a Generation 1, a Generation 2 and a Generation 3.

## What You Need

- The Wi-Fi: the module, or a USB Wi-Fi adapter on a board without it, with your network set by OPTION WIFI.
- Firmware 8.00.00RC8 or later for OPEN "LPT1:". The program itself runs on earlier version 8 firmware too.
- The folder printer of the programs zip, copied to the root of the SD card so that the program is A:/printer/printer.app.
- A printer on the same network, of one of these kinds:

{widths: 30,22}
| Your printer | What to tell the program, once |
| An Epson inkjet that takes ESC/P-R, as most do | -a 192.168.1.20 |
| Any make that has AirPrint or IPP Everywhere (most sold since about 2012) | -a ipp:192.168.1.20 |
| A laser printer that takes PCL 5e, as most that say PCL 6 do: HP LaserJet 4 and later, and many others | -p pcl -a 192.168.1.20 |
| An older LaserJet, or one with little memory | -p pcl300 -a 192.168.1.20 |

These have printed with it so far, some of them from a PicoMite, whose copy is made from the same source:

{widths: 22,30}
| Printer | What it printed |
| Epson Stylus Photo PX720WD | Text and pictures, by LPR too. Text on both sides with -p escp2 |
| Epson ET-7700 | Text and pictures, by LPR and AirPrint too. Both sides |
| Epson Expression Home XP-3100 | Text and pictures |
| HP Color LaserJet Pro M252n | Text and pictures: in colour by AirPrint, in black by PCL |
| HP ENVY 6400 series | Text and pictures, by AirPrint |
| Canon PIXMA TS8351a | Text and pictures, by AirPrint. Both sides |
| Lexmark C431adw | Text and pictures in colour. Both sides |

## Setting the Printer

Give the printer's address once. It is kept in the file printer.cfg beside the program:

```
RUN "A:/printer/printer.app", "-a 192.168.1.20"
```

The address is in the printer's network settings menu, or in your router's list of devices. It is best to have the router always give the printer the same one.

With this program, put everything after the comma in one pair of quotes, as here.

**A printer that has AirPrint.** Put ipp: before the address:

```
RUN "A:/printer/printer.app", "-a ipp:192.168.1.20"
```

The program asks the printer what it takes before each job, and says the printer's name, the kind of page and the resolution it has chosen. A printer that takes only encrypted connections cannot be used, and the program says so. Look in the printer's own web page for a setting that allows others. On an Epson it is Allow Non-secure Communication, with the IPP settings, and it may be off until you turn it on. An Epson inkjet can usually be used without ipp: instead.

**A laser printer that takes PCL:**

```
RUN "A:/printer/printer.app", "-p pcl -a 192.168.1.20"
```

It prints in black only, at 600 dpi, and makes pictures of small dots as in a newspaper. Use -p pcl300 for a LaserJet older than the LaserJet 4, for a 4L, or if a page of pictures gives a memory error. That prints at 300 dpi and needs a quarter of the memory.

**A printer that takes LPR.** Put lpr: before the address. If the printer wants its queue named, put the name after the address, as in lpr:192.168.1.20/auto. Otherwise the queue is called lp.

**Letter paper.** The program prints on A4 unless you tell it that the printer has US letter paper (8.5 x 11 inches). This is kept too, and -s a4 puts it back:

```
RUN "A:/printer/printer.app", "-s letter"
```

## Printing a File

```
RUN "A:/printer/printer.app", "listing.bas"
RUN "A:/printer/printer.app", "photo.jpg"
RUN "A:/printer/printer.app", "-w 100 photo.jpg"
```

What a file holds decides how it is printed, not its name. Several files can be given, with spaces between them. They are printed as one job, each starting on a new page, and text and pictures can be mixed.

{widths: 12,40}
| Option | What it does |
| -a ADDRESS | The printer's address or name, kept for the next time. ipp:ADDRESS for AirPrint, lpr:ADDRESS for LPR |
| -s SIZE | The paper: a4 or letter. Kept for the next time |
| -d | Prints on both sides of the paper, turned over like a book |
| -ds | Prints on both sides, turned over at the short edge like a notepad |
| -p pcl | A laser printer that takes PCL, at 600 dpi (-p pcl300: at 300 dpi). Kept for the next time |
| -p escp2 | An Epson that turns the paper over only for ESC/P2: see below. Kept for the next time |
| -p escpr | Any other Epson, as at first |
| -w MM | Prints pictures this many millimetres wide (5 or more) |
| -l | Turns pictures a quarter, so that a wide one fills the page |
| -b | Prints pictures in black ink only |
| -o FILE | Writes the job to FILE and prints nothing |
| -t TITLE | Prints the files as text, whatever is in them, with TITLE in the heading instead of the file's name. TITLE is one word here, but can have spaces with LPT1: (below) |
| -q | Shows a message only if something is wrong |
| -h | Lists the options |

Ctrl-C stops it. The page being printed ends where it is and is let out. An AirPrint printer may give up the whole job.

## Printing from a BASIC Program

Open the printer as you would a file. Everything written to it is printed when it is closed:

```
OPEN "LPT1:" FOR OUTPUT AS #1
PRINT #1, "Temperature: "; t
LIST PINS #1
CLOSE #1
```

- Options go after the colon: OPEN "LPT1:-d" FOR OUTPUT AS #1 prints on both sides of the paper.
- The heading of each page has the program's name, or MMBasic if this is done at the prompt. In firmware later than 8.00.00RC8 a job with LIST ALL in it is headed with the name of the file listed, or of the program in memory if no file is given (the first, if there are several). For another heading give it after -t: OPEN "LPT1:-t My results" FOR OUTPUT AS #1. All the words up to the next option are the title, and its first 38 characters are printed. CHR$(12) starts a new page.
- In firmware later than 8.00.00RC8 the comma in PRINT #1, a, b goes to the next column of OPTION TAB, as it does on the screen. The serial console does the same. Before that every tab went to a fourth column on the paper, whatever the option was.
- CLOSE waits until the printer has everything, and stops any sound that is playing. The program then goes on.
- If it cannot be printed the reason is shown, CLOSE gives an error, and the text stays in A:/printer/printout.txt.
- Nothing is printed if the program ends without CLOSE.

The listings that can be sent to it are LIST ALL, PINS, OPTIONS, VARIABLES, TYPE, COMMANDS, FUNCTIONS, COLLISIONS and PAGES, MEMORY, OPTION LIST, FLASH LIST, LIBRARY LIST ALL, BLUETOOTH STATUS and, at the prompt only, FILES. Each takes the file number after its name. FILES #1 ends the line it is on, so type CLOSE #1 on the next one.

LPT1: takes only text. For a picture, run the program with the picture's name: yours goes on afterwards with its variables kept. This prints the screen, and -q keeps the program's messages off it:

```
SAVE IMAGE "A:/screen.bmp"
RUN "A:/printer/printer.app", "-q -w 150 A:/screen.bmp"
```

## Both Sides of the Paper

The options -d and -ds need a printer that can turn the paper over by itself. Each file starts on the next side, and a job of one page is printed as usual.

Some Epsons turn the paper over only for ESC/P2, the language that Epson's own Windows driver uses. The Stylus Photo PX720WD is one, and the only printer this has been tried on. If -d gives you separate sheets, tell the program once with -p escp2. After that, -d and -ds print text only, in black. Pictures are still printed in colour without them, and -p escpr puts it back.

## Pictures

- Each picture has a page to itself, in the middle, with no heading. It is as big as fits with its shape kept, unless -w says how wide it is to be.
- A photo that the camera marked as taken sideways or upside down is turned the right way up.
- Any size of picture can be printed. A small one is made bigger by repeating its dots, so a screen shot keeps its sharp edges.
- Parts of a PNG that are see-through are printed as white paper.
- A page takes about 3 to 20 seconds to prepare. The printer then takes its own time.
- An interlaced PNG or a compressed BMP that is very large may be refused for want of memory. Saving it again without interlacing or compression cures that.

## How a Page of Text Is Laid Out

- Each page has a heading: the file's name, the date and time (if the clock is set), and the page number.
- A line longer than 80 characters goes on to the next line. It is broken at a space where there is one in its second half.
- Tabs in a file go to every fourth column (on LPT1: it is OPTION TAB that says: see above). A form feed (character 12) starts a new page. Blank pages at the end are left out.
- Accented letters are printed from files in Latin-1 or UTF-8. A character the font does not have is printed as a question mark.
- A file that is neither text nor a picture it knows is refused before anything is printed.

## If It Does Not Print

{widths: 22,30}
| Message | What to do |
| No Wi-Fi network is joined | Set the network with OPTION WIFI |
| No answer, or nothing there | The printer is off, asleep, or has another address. Try once more, then switch the printer off and on: some lose the Wi-Fi in their sleep. If its address has changed, use -a again |
| It is this computer's own address | Give the printer's address, not the one that the computer says is its own when it joins the Wi-Fi |
| Refused | That address is not a printer that takes jobs that way, or it is busy. Try ipp: or lpr: before the address |
| It takes only encrypted connections | See A printer that has AirPrint, above |
| It did not answer as an AirPrint printer does | Leave out ipp:, or try lpr: |
| Will not take a job for a queue called lp | The printer's queue has another name: -a lpr:ADDRESS/NAME |
| The printer has taken nothing for a minute | Look at the printer: paper, ink or a jam. It goes on when that is put right |
| It took the job, but did not finish its answer | Most likely everything is printed: look whether the last page is there |
| It took the job, but broke the connection | The last part may be missing: look at the paper, and print it again if so |
| The printer broke the connection at the end of the job | The last part may be missing, or all of a short job: look at the paper, and print it again if so |

With a plain address the printer does not say that it has the job. If it is switched off, or loses its network, just as the last part is sent, the program cannot tell, and says that the job was sent. With ipp: or lpr: the printer answers for it.
