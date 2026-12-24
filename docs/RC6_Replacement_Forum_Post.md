# Colour Maximite 2: MMBasic 8.00.00RC6 replaced (24 December)

I have replaced the firmware file of 8.00.00RC6. If you downloaded it before 17:15 (UK time) today, please download it again. It still says 8.00.00RC6, so tell the files apart by the start of their SHA-256 checksums: the new one is **7739e81e**.

https://github.com/UKTailwind/CMM2V1.5/releases/tag/v8.00.00RC6

## What has changed

- **Music no longer stutters while a picture loads.** This was the problem reported with MOD files and a large PNG. LOAD PNG and LOAD BMP were affected, and so were programs that open files often.
- **LOAD GIF has a new decoder.** A damaged or cut short GIF could hang the Colour Maximite 2. Now you get as much of the picture as the file has, or "Invalid GIF file". It is about three times as fast on a 640x480 picture, and the older GIF87a files load too.
- **The file manager opens GIF files.** Press Enter on one to see it. An animated GIF plays until you press a key.
- **Pictures opened from the file manager stay on the screen** until you press a key. In the very first RC6 they closed again at once. This was already put right in the file from 13:13 today.

## What to watch for

- **An animated GIF is now held in memory while it plays:** the size of its file, and 4 bytes for each pixel (8 for some). LOAD GIF without a file name stops it and gives the memory back.
- **Very short GIF delays:** a delay of less than 20 ms between two pictures is taken as 100 ms, as web browsers do, so a few animations will run at a different speed.
- **Copying a large file still slows MOD music** while it copies.

## To update

Save your options first, as writing the firmware erases them:

```
OPTION DISK SAVE "A:/myoptions"
```

Then write the firmware, and load them again:

```
OPTION DISK LOAD "A:/myoptions"
```

The User Manual and the release notes have been replaced as well. The programs zip has not changed.

The new firmware passed the full conformance tests on a Generation 3. I have not run it on a Generation 1 or 2, so reports from those are especially welcome.
