# Archives: zip, unzip, gzip and tar

Four programs for archives and compressed files, named after the tools they copy and taking the commonest of those tools' options: zip and unzip for .zip files, gzip for .gz, and tar for .tar and .tar.gz (or .tgz). With them you can unpack a .zip or .tar.gz you have downloaded (with curl, say), put a folder of programs, or the whole card, into one file as a backup, or squeeze a big log file.

They are the PicoMite's programs, built from the same source for the Colour Maximite 2. They run on every generation, with firmware 7.00.00RC2 or later.

## Installing Them

Copy the zip folder to the root of the SD card, so that the programs are in A:/zip: zip.app, unzip.app, gzip.app and tar.app.

## Starting Them

As with curl, the options and the names come after the program's name, as you would type them on a PC:

```
RUN "A:/zip/unzip.app", -l A:/games.zip
```

A name may have * and ? in its last part, as FILES takes them: `A:/progs/*.bas`. A name with a space in it goes in double quotes. The programs work in the current folder, as MMBasic's own commands do: CHDIR first, or give whole names. `-h` lists a program's options.

## zip

```
RUN "A:/zip/zip.app", -r A:/backup.zip A:/progs
```

makes A:/backup.zip of the folder A:/progs and everything in it. If the archive is there already, the files are added to it, and any with the same name replaced.

{widths: 12,40}
| Option | What it does |
| -r | Goes into folders, and everything in them |
| -j | Keeps only the files' names, not their folders |
| -0 | Stores the files without compressing them |
| -1 to -9 | Compresses faster, or smaller (-6 if none is given) |
| -u | Updates: only files that are new, or newer than the archive's copies |
| -d | Deletes the names given (with * and ?) from the archive |
| -x | Leaves out the files that match the names after it |
| -D | Makes no entries for folders |
| -q | Quiet |

The names are kept without their drive: A:/progs/x.bas is progs/x.bas in the archive, with the file's own date and time. The new archive is written as backup.zip.tmp and put in place of the old one only when it is complete, so an error or Ctrl-C leaves the old one as it was. A small file that compressing would make bigger, such as a short BASIC program, is stored as it is.

## unzip

```
RUN "A:/zip/unzip.app", A:/games.zip -d A:/games
```

extracts everything in A:/games.zip into A:/games, making the folders it needs.

{widths: 12,40}
| Option | What it does |
| -l | Lists the archive |
| -v | Lists it in detail: each file's method, compressed size and CRC |
| -t | Tests it: checks every file's CRC |
| -p | Shows the files on the screen, writing nothing: for a text file |
| -d folder | Extracts into that folder |
| -o | Overwrites files without asking |
| -n | Never overwrites a file |
| -j | Puts every file in the one folder, without the archive's folders |
| -x | Leaves out the names after it |
| -q | Quiet |

Names after the archive's choose what is extracted, or listed: `RUN "A:/zip/unzip.app", games.zip *.bas`. Here * matches across folders, as in unzip elsewhere, so *.bas is every .bas file in the archive.

Before it overwrites a file unzip asks: y (yes), n (no), A (all of them) or N (none of them). A name in the archive that would go outside the folder, such as ../x or /x, is skipped, as a protection against a harmful archive. Encrypted archives, and files compressed other than by deflate (bzip2, LZMA and the like) are not supported: those files are skipped, with a message.

## gzip

```
RUN "A:/zip/gzip.app", A:/log.txt
RUN "A:/zip/gzip.app", -d A:/log.txt.gz
```

The first makes A:/log.txt.gz, the second A:/log.txt again. As gzip does elsewhere, it deletes the file it has compressed or decompressed, unless -k is given, and it asks before it writes over a file that is there. A .tgz becomes a .tar.

{widths: 12,40}
| Option | What it does |
| -d | Decompresses |
| -k | Keeps the files given |
| -c | Decompresses to the screen (with -d), keeping the file |
| -f | Overwrites without asking, and compresses a .gz again |
| -t | Tests each file's CRC |
| -l | Lists each .gz's sizes and how much it saves |
| -1 to -9 | Compresses faster, or smaller (-6) |
| -v | Says how much each file saves |
| -q | Quiet |

## tar

```
RUN "A:/zip/tar.app", -xzvf A:/project.tar.gz -C A:/project
RUN "A:/zip/tar.app", -czf A:/progs.tgz -C A:/ progs
```

The first extracts a .tar.gz into A:/project; the second puts the folder A:/progs, and everything in it, into A:/progs.tgz. The letters may also be given without the dash, as `czvf`.

{widths: 12,40}
| Option | What it does |
| -c | Creates an archive from the names given: folders and everything in them |
| -t | Lists an archive |
| -x | Extracts an archive |
| -f archive | The archive: always needed |
| -z | Compresses what -c writes with gzip. A name ending .tgz or .gz is compressed anyway, and -t and -x find out for themselves |
| -C folder | -c: the names are in that folder, and are kept without it. -x: extracts into it |
| -v | Each name as it goes; with -t, in detail |
| -k | Keeps the files that are there already, when extracting |

With -t and -x, names after the archive's choose the members, and a folder's name chooses all in it. tar writes the POSIX ustar format, with GNU's record for a long name, as GNU tar does, and reads those and the pax format of GitHub's downloads. Symbolic links and devices in an archive are skipped, as FAT has neither; a hard link is extracted as a copy of its file.

## What They Do Not Do

- **Dates.** Extracted files have the date and time they were written, not the archive's: the firmware cannot yet set a file's date. Files put into an archive keep their own.
- **Long paths.** A file's whole path, with its drive and folders, can have at most 127 characters, as everywhere in MMBasic. A name in an archive that would make a longer path is cut short by firmware 8.00.00b7 and earlier, so extract an archive with long names into a folder near the root of the card.
- No passwords or encryption; no bzip2, xz, LZMA or zstd; no .7z or .rar.
- A name with a character FAT cannot hold (such as : * ? " < > |) cannot be extracted.

## When They End

Each ends by itself. Ctrl-C stops it, and nothing half written is left: zip leaves the old archive as it was, and unzip, gzip and tar remove the file they were writing. A code other than 0 is reported by MMBasic, as `A:/zip/unzip.app ended with code 1`:

{widths: 10,42}
| Code | What it means |
| 0 | All was done |
| 1 | Done, with warnings: a name that matched nothing, a file skipped |
| 2 | An error: what was asked for was not done |
| 130 | Ctrl-C was pressed |

## Speed

On a Generation 3, 1.3MB of files of all kinds took 2.3 seconds to zip and 1.9 to unzip, 2.4 to put into a .tar.gz and 2.0 to take out. gzip -9 compresses a 1MB text file in 1.7 seconds, and tests it in half a second.
