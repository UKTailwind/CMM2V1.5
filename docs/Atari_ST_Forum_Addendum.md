# Atari ST emulator: now at 50 Hz, and with up to 4 MB

There is a newer copy of the Atari ST emulator in the programs zip. If you have already downloaded it, please download it again:

https://github.com/UKTailwind/CMM2V1.5/releases/tag/v8.00.00RC6

## What has changed

- **The colour screen is now 720 x 576 at 50 Hz.** Most European games run the ST at 50 frames a second, and each of those is now one frame of the monitor. The slight judder in smooth scrolling that I mentioned in the first post has gone.
- **The ST's border is shown on all four sides**, with whatever a program draws in it.
- **The ST can have 2 MB or 4 MB of memory**, for programs that ask for more than 1 MB. Randominer recommends 2 MB, for example:

```
RUN "atarist.app", randominer.st -ram 2048
```

It still has 1 MB unless you say otherwise.

## If your monitor does not take 50 Hz

It is the same screen as the Amiga and BBC Micro emulators use, so if those work on your monitor, this should too. If the picture is off to one side, try the monitor's auto-adjust button. The 60 Hz screen is still there:

```
RUN "atarist.app", -60
```

Use that as well for a program that runs the ST at 60 Hz, as on the 50 Hz screen it misses one frame in six.

## To update

Download **CMM2_Programs_8.00.00RC6.zip** and copy **atarist.app** from its **atarist** folder over the one on your SD card. Your tos.img and your disks stay as they are. Nothing else in the zip has changed but its README, and the firmware has not changed. The App User Guide on the same page has been brought up to date too.

It has been tested on a Generation 3, with games running at full speed on the new screen. I have still not run it on a Generation 2, so reports from those are welcome.
