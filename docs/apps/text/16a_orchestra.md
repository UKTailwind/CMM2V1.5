# The Maximite Orchestra

orchestra.app plays your songs with a band. You touch the chords, and a tune if you have one, choose a style such as a bossa nova, a waltz or a blues, and sampled drums, bass, guitar, piano, strings and others play it, with an introduction, fills and an ending. It needs no knowledge of music: the buttons offer the chords that fit the song's key.

This chapter gets you started. Everything else is in its own manual, *The Maximite Orchestra User Manual*, a PDF in its folder: the four screens, a way of working that gets the best out of it, and how to change its styles and write your own.

![](docs/orchestra/images/cover.png){width=13}

It is made for a USB touch screen and works as well with a mouse. It needs firmware 8.00.00RC2 or later, and has been run on a Generation 1 and a Generation 3.

## Installing It

The orchestra folder joined the programs zip of 8.00.00RC4 on 17 December 2026. Copy it to the root of the SD card, so that the card has A:/orchestra. It is also a download of its own, CMM2_Maximite_Orchestra.zip, about 25 MB, at https://github.com/UKTailwind/CMM2V1.5/releases/tag/orchestra. The instruments take most of its 27 MB: the folder inst is for a Generation 2 or 3 and inst_g1 for a Generation 1, and the program uses the right one by itself.

## Starting It

```
RUN "A:/orchestra/orchestra.app"
```

The screen changes to 1024 x 600. To see what it can do, touch **Song** at the top right and then **Demo**, which takes about three and a half minutes. Touch the screen, click or press a key to stop it. For a show, this plays the demonstration again and again until it is touched:

```
RUN "A:/orchestra/orchestra.app", -demo
```

## A Song in a Minute

1. Touch the song's title, at the top left, and then **New**.

2. Touch four of the large coloured buttons, such as C, Am, F and G. Each chord is heard and goes into a bar.

3. Touch **Play**.

4. While it plays, touch **Band** and then another style. The new band comes in at a bar line.

5. Touch **Song** and then **Save** to keep it, or **WAV file** to make a sound file of it, which is put in A:/orchestra/export.

## Leaving It

Touch **Quit**, which asks first if the song is not saved. Ctrl-C leaves at once, without asking.
