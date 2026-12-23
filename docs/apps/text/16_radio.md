# Internet Radio

radio.app plays internet radio stations and podcasts through the Colour Maximite 2's own sound. It finds stations in the radio-browser directory and podcasts in Apple's, keeps your favourites, and plays a podcast's episode while it downloads it to the card.

It needs the Wi-Fi module, OPTION WIFI set so that the Colour Maximite 2 has joined your network (MM.INFO(IP ADDRESS) shows whether it has), and firmware 8.00.00b7 or later. It has been run on a Generation 2 and a Generation 3.

It is worked from the keyboard, or from a USB touch screen: with one plugged in, and firmware 8.00.00RC2 or later, it shows buttons to touch and a keyboard on the screen when something has to be typed, so it needs no keyboard at all (see With a Touch Screen below).

## Installing It

Copy the radio folder from the programs zip to the root of the SD card, so that the card has A:/radio. It holds radio.app and cacert.pem, the list of the certificate authorities that HTTPS stations are checked against. The radio keeps its lists in the same folder, and the episodes it downloads in a folder pod inside it.

## Starting It

```
RUN "A:/radio/radio.app"
```

shows its screen. Run it from any folder.

A station's address after a comma plays that station at once, without the screen: what it is doing is printed at the console, and the keys in The Keys below that deal with playing still work.

```
RUN "A:/radio/radio.app", http://stream.example.com/live.mp3
```

From the release after 8.00.00RC5, -play and a station's name opens the screen with that station playing:

```
RUN "A:/radio/radio.app", "-play BBC Radio 4"
```

A favourite of that name is taken first. Capitals do not matter, nor does anything in brackets after the favourite's name, so "BBC Radio 3" plays a favourite called BBC Radio 3 (128k), and "BBC Radio 4" never plays BBC Radio 4 Extra. If none of your favourites fits, the directory is searched, and the station of that name is played, or else the first one it gives, the most listened to. An address can be given in place of a name. If the Wi-Fi has not joined your network yet, the radio waits for it and then plays, so this is the way to have a station playing at switch-on (see Starting a Program at Switch-On in the Introduction). A favourite is the surer choice there, as it does not need the directory to answer.

## The Screen

The radio uses MODE 7, 320x240, so the monitor shows it large, and it has 53 characters to a line. It is worked from the keyboard, from a terminal on the serial console, or by touching it (see With a Touch Screen below).

- **The top line** has Stations and Podcasts, with the one you are in picked out. Tab changes between them. After it comes where you are: what a search was for, or the podcast whose episodes are listed. The time of day is at its right, or --:-- if the clock has not been set.
- **The list** is the favourite stations, the stations a search found, the podcasts you follow or a search found, or a podcast's episodes. The arrows move the bar, and Enter plays the line or opens the podcast.
- **What is playing** is below the list: Playing, Buffering, Opening, Rejoining, No network or Paused, then its name; the title the station sends, or how far through an episode you are; its format; and two bars, for the sound in hand and the volume.
- **A line for messages**, which is also where you type a search.
- **The keys** that do something where you are.

What is playing goes on playing while you look through the lists, search, or read a podcast's episodes.

From the release after 8.00.00RC5, the screen goes dim when nobody has touched it or pressed a key for a minute, to spare it: the same picture in darker colours, with the sound as it was. The next key or touch brings the colours back. A key also does what it always does. A touch only brings the colours back, so that a finger put anywhere to wake the screen does not stop the radio.

## Stations

Press S, type some words of a station's name and press Enter. The radio lists up to 20 stations from the directory, the most listened to first, each with its kind, its bit rate and its country. Enter plays the one on the bar. F keeps it as a favourite, and Esc goes back to your favourites.

A plays an address that you type: a station's stream, a .m3u or .pls playlist that leads to one, or an MP3 or AAC file on a web server or on the card. F then keeps it.

D drops the favourite on the bar. The favourites are in stations.txt in the radio's folder, a line each of the name, a | and the address: you can edit it.

## Podcasts

Tab goes to the podcasts you follow. S searches Apple's podcast directory; on a podcast it has found, F follows it and Enter lists its episodes. D drops one you follow.

Enter on a podcast lists its newest 100 episodes, with their dates and lengths, and Enter on an episode plays it. The episode is downloaded to the card and played as it arrives, so it starts within a few seconds. Space pauses it, and the comma and full stop keys go back and on 30 seconds within what has arrived.

If you stop an episode before its end, the radio remembers the place: the next time you play it, it goes on from there, and the download carries on from where it stopped. The episodes are kept in A:/radio/pod, about 1 MB for each minute, and the radio does not delete them: delete them from there when the card fills.

## The Keys

{widths: 18,34}
| Key | What it does |
| Up, Down, Page Up, Page Down, Home, End | Move the bar in the list |
| Enter | Plays the station or the episode; opens the podcast |
| Tab, Left, Right | Stations or Podcasts |
| Esc | Back from a search's results, or from a podcast's episodes |
| S | Searches, for stations or for podcasts |
| A | Plays an address that you type |
| F | Keeps the station as a favourite; follows the podcast |
| D | Drops the favourite, or the podcast, on the bar |
| X | Stops what is playing |
| + and - | The volume, up and down |
| M | Mute |
| Space | Pauses an episode or a file |
| , and . | Back and on 30 seconds in an episode, or in a station that keeps what it has sent |
| B, [ and ], L | Go back in such a station (see Going Back below) |
| F12, or Ctrl-P | Saves the screen as a picture, shotNN.bmp in the radio's folder |
| Q, or Ctrl-C | Leaves the radio |

The volume is remembered from one run to the next. It is 50 the first time.

## With a Touch Screen

From firmware 8.00.00RC2 MMBasic tells a program where a USB touch screen is touched (see What the Programs Use in the Introduction), and the radio uses it. The touch screen is the one MMBasic itself uses: a touch monitor, or a touch panel with a USB controller, plugged into the Colour Maximite 2 or its hub, with no option to set. The radio's picture fills the monitor, so what you touch is what you see.

The radio looks for the touch screen as it starts, and if one is plugged in it lays its screen out for a finger: the list's lines are taller (7 of them, where a keyboard has 11), and two rows of buttons take the place of the two lines of keys. Everything can then be done by touch, and the keys still work as well. A touch screen plugged in after the radio has started is found too.

{widths: 18,34}
| Touch | What it does |
| Stations or Podcasts, in the top line | Changes to it |
| A line of the list | Chooses it. Touching the chosen line plays it, or opens the podcast |
| A finger drawn up or down the list | Moves the list. A mark at the right shows where you are in a long one |
| The volume's bar | Sets the volume there; a finger drawn along it follows |
| A button | Does what its key does |

The top row of buttons changes with the list on the screen, and the bottom row is always the same. A button that would do nothing now is dim. The volume's buttons, Up and Down repeat while they are held.

{widths: 18,34}
| List | Top row |
| Favourite stations | Play, Search, Address, Keep, Drop, Up, Down |
| Stations found | Play, Keep, Search, Close, Up, Down |
| Podcasts followed | Open, Search, Drop, Up, Down |
| Podcasts found | Open, Follow, Search, Close, Up, Down |
| A podcast's episodes | Play, Pause, -30 s, +30 s, Close, Up, Down |

The bottom row is Stop, Vol -, Vol +, Mute, Rewind, Live and Quit. Rewind is the B key and Live the L key (see Going Back); Close is Esc; Keep is F and Drop is D.

Search, Address and Rewind ask for something to be typed, and a keyboard then comes up on the screen in place of what is playing and the buttons, with what you type in a line above it. It has the letters; **123** changes it to the figures and signs, and **abc** back; **Sh** gives one capital, or the other sign on a key. **Bsp** deletes a character, and goes on deleting while it is held; **Clr** clears the line. **Ent** finishes, and **Cancel** gives up. A key acts as your finger leaves it, and not at all if your finger has slid off it first. Rewind's keyboard starts on its figures, for a time such as 19:00.

If you press S, A or B on a real keyboard instead, the keyboard on the screen stays away and you type in the line for messages, as without a touch screen. Touching the screen while you type brings it up.

-keys (see Options) gives the keyboard's screen, with its longer list, even though there is a touch screen.

To use the radio with no keyboard at all, start it with MMBasic's own on-screen keyboard (OPTION SCREEN KEYBOARD: see On-Screen Keyboard in the User Manual), or have the Colour Maximite 2 start it at switch-on (see Starting a Program at Switch-On in the Introduction). With firmware before 8.00.00RC2 the radio does not see the touch screen, and shows the keyboard's screen.

## What It Plays

- **Stations** in MP3 and AAC (AAC-LC and HE-AAC), sent as a plain stream over HTTP or HTTPS, with or without titles, or as HLS, which the BBC and many others use.
- **Podcasts** whose episodes are MP3, as nearly all are.
- **Not** Ogg, Opus or FLAC, HLS in fragmented MP4, encrypted HLS, or anything behind a sign-in. A station in HE-AAC v2, which a few low bit rate stations use, plays in mono.

About nine in ten of the directory's stations play. Most of the rest have gone, or refuse the request: the radio says which, with the web server's answer, such as "the server answered 404".

**The best sound a station has.** A station on HLS often offers several bit rates. The radio takes the highest of them, and if your link proves too slow for it (the sound runs dry twice in a minute and a half) it takes the next one down, and says so. The BBC's stations are always opened this way, whichever of their entries in the directory you choose, so BBC Radio 3 plays at its best rate, 320 kbit/s in stereo, where your link allows.

**When a station drops.** Many stations end a listener's connection after some hours, often after a day, and a network can fail for a while. The radio then joins the station again by itself, from the address you chose it by, so a station that gave out an address for one listen gives a new one. It tries after 1 second, then after 2, 4, 8, 15 and 30 seconds, and then every 30 seconds for as long as it takes. It says *Lost it (and why): trying again in 8 s*, and *Joined again* once it has. It does the same when a station goes quiet without dropping: nothing has come for 10 seconds, or there has been no sound for 15. While the Wi-Fi is down it shows *No network*, and tries again when the network is back. A station that has never played is given up after eight tries. If the Wi-Fi does not come back by itself, leave the radio (Q) and type `WEB CONNECT`.

## Going Back: a Concert from Its Start

Some stations keep what they have sent for a while, and the radio can play any of it. The BBC's stations keep about six hours. So if a concert on BBC Radio 3 began at 19:00 and you sit down at 19:30, you can hear it from its start, at the same quality as the live broadcast, whether or not the radio was on at 19:00.

While the station plays, press **B** and type how far back to go: a number of minutes, such as 30, or a time of day, such as 19:00, which the radio works out from the Colour Maximite 2's clock. The line under the station's name then shows how far behind the live broadcast you are, and how much the station keeps. The station goes on from there, staying that far behind.

{widths: 12,40}
| Key | What it does |
| B | Asks how far back to go: minutes, or a time of day |
| , and . | Back and on 30 seconds |
| [ and ] | Back and on five minutes |
| L | The live broadcast again |

Most other stations keep less than a minute, and plain streams keep nothing: there B says so, or goes back as far as there is. Of the directory's 76 most listened-to HLS stations, the ten that kept an hour or more were all the BBC's.

To start a station already behind, give -back and the minutes after its address:

```
RUN "A:/radio/radio.app", http://stream.example.com/station.m3u8 -back 30
```

## Sound

The sound comes from the audio socket, and on a Generation 3 through HDMI as well.

With OPTION AUDIO BLUETOOTH set and a USB Bluetooth dongle plugged in, it is played through the Bluetooth speaker as well (see A USB Bluetooth Dongle in the chapter Bluetooth of the User Manual). Without a dongle it is not: the Wi-Fi module cannot carry a station and the speaker's sound at once, so the radio plays from the audio socket only. And without a dongle a Bluetooth speaker that is set up but switched off costs the radio its Wi-Fi for several seconds in each minute, while the Colour Maximite 2 looks for the speaker: the radio goes quiet and then catches up. OPTION AUDIO DAC stops that.

## Certificates and the Clock

Stations over HTTPS are checked as curl checks a web site (see the curl chapter): cacert.pem must be beside radio.app, or in A:/ or A:/curl, and the Colour Maximite 2's clock must be right. With no cacert.pem to be found the radio plays without checking, and says so on the console.

So from firmware 8.00.00RC2 the radio can set the clock from a time server as it starts. It does once you have given the time zone with OPTION TIMEZONE at the command prompt: its hours from UTC, and its daylight saving rule if it has one. OPTION TIMEZONE 0, EU is the United Kingdom, OPTION TIMEZONE 1, EU Central Europe and OPTION TIMEZONE -5, US New York, for example (see OPTION TIMEZONE in the User Manual). The clock itself is set to UTC, which is what a certificate's dates are checked against, and the time shown is the zone's. Until then (OPTION TIMEZONE OFF, the default) it leaves the clock alone. It sets the clock even though the Colour Maximite 2 keeps its time when it is off, as that clock can be wrong; with OPTION DS3231 ON it sets the DS3231 too. A time of day for B is read from the same clock. If the time server cannot be reached the console says why, and the radio goes on. With 8.00.00RC1 or older the clock is left as it is.

## If It Will Not Play

{widths: 20,32}
| What happens | What to do |
| Buffering, again and again | The link is too slow for the station, or the Wi-Fi is weak. Try a station with a lower bit rate, and see Sound above if a Bluetooth speaker is set up |
| Cannot play it: the server answered 403 (or 401, 404) | The station refuses, or has gone. Search for it again: the directory often has another address for it |
| Sound is already playing | Stop MMBasic's own sound first, with PLAY STOP |
| Clock not set, so HTTPS will fail, and --:-- for the time | The clock has never been set. Set it with DATE$ and TIME$, or give a time zone with OPTION TIMEZONE so that the radio sets it by NTP (see Certificates and the Clock) |
| The search failed: mbedTLS: The certificate validity starts in the future | The same: the clock is wrong |
| The search failed: the server answered 502 (or 503) | The directory of stations is not answering. Try again in a minute: your favourites still play |

## Options

After the address, or in place of it, there can be:

{widths: 12,40}
| Option | What it does |
| -play name | The screen, with the station of that name playing (see Starting It). The name is every word up to the next option |
| -vol n | The volume, 0 to 100 |
| -bw n | The highest bit rate, in bits a second, taken from an HLS station that offers several. It is 400000 unless you give it |
| -back n | Starts a station n minutes behind its live broadcast, if it keeps that much (see Going Back) |
| -text | Questions and answers at the console in place of the screen |
| -keys | The screen as it is for a keyboard, though there is a touch screen |
| -k | HTTPS stations are not checked against cacert.pem |

```
RUN "A:/radio/radio.app", "-play BBC Radio 4 -vol 30"
```

## Speed

On a Generation 2 at 480 MHz an MP3 station takes about 7% of the processor, AAC about 9%, and HE-AAC about 15%.
