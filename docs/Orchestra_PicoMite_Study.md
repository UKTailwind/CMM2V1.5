# The Maximite Orchestra on the PicoMite

*17 December 2026. Peter: "the next task is to see if it can be ported to the PicoMite. This doesn't have the built in midi player so it would
have to be included as part of the app."*

**It can, and it runs: on a Pico Computer 3 at 378 MHz (firmware 8.00.00RC6, 640 x 480, I2S sound), from the same source as the Colour Maximite
2's.** Songs, styles, instruments and the demonstration are the same files. `PicoMite_Maximite_Orchestra.zip`, in the repository's root, is what a user unzips to B:, with a PicoMite edition of the
manual (`docs/orchestra/pico`).

![Chords, Melody and Band on the PC3](orchestra/pico_screens.png)

## No MIDI player is needed

The program has never used the CMM2's. It has its own sampler, mixer and arranger, and a MIDI file is only something it can write.

## Speed

`apps/orchestra/test/portbench.c` plays a minute of each song into nothing with the program's own mixer, 32 voices and the G1's instruments
(`inst_g1`). The share of the processor the mixing takes, and the longest buffer, of 23.2 ms:

| Song | G3, 480 MHz | PC3, all in PSRAM | PC3, mixer's code in SRAM | PC3, its working memory too |
|---|---|---|---|---|
| Summer Rain, bossa nova | 8.9%, 2.8 ms | 28.6%, 9.2 ms | 25.0%, 7.9 ms | **18.2%, 5.7 ms** |
| The Maximite Rag, ragtime | 8.6%, 2.7 ms | 26.8%, 8.5 ms | 23.3%, 7.3 ms | **17.0%, 5.3 ms** |
| Ode to Joy, pop | 9.1%, 2.9 ms | 28.7%, 8.9 ms | 25.1%, 7.6 ms | **18.4%, 5.9 ms** |
| Amazing Grace, waltz | 7.0%, 2.6 ms | 23.3%, 8.6 ms | 20.3%, 7.5 ms | **14.5%, 5.4 ms** |

64 voices cost 1% more than 32 and cut no note short, so the PicoMite has 64. In the program itself, the demonstration takes 13 to 22%, its
longest buffer 6.3 ms, and the buffers are 23.2 ms apart throughout: while the styles change, while it writes to B:, and while a file is fetched
by TFTP.

## What was done

- `src/plat_pico.c`: MODE 3, 640 x 480 in 16 colours. The drawing is as on the CMM2, 8 bits a pixel in PSRAM, some 200 colours; each is
  shown as the nearest of sixteen, chosen from a count of the colours on 13 screens and then adjusted by hand, so that a button always shows on a
  window. The firmware writes its own messages on the screen (a USB device coming, a TFTP transfer) and no service stops it, so eight lines of the
  picture are copied again each time round: a message is gone in half a second.
- `src/plat_both.c`: what the two machines share (touch, mouse, files), out of `plat_cmm2.c`.
- `src/fontdata_vga.c`: the same type at 9, 12 and 19 (`tools/mkfont.py ... -vga`).
- `src/sampler.c`: 27 KB of working memory and 5 KB of code in SRAM (the PSRAM has a 16 KB cache, shared with everything).
- `make.py pico` makes `out/pico/orchestra.app`. `make.py` makes both.
- The manual: `host/pico_text.py` makes its text from the CMM2's and lists every difference, `host/manual_shots.py pico` its pictures, then
  `tools/manual/guide.py orchestra-pico` and `word.ps1`. The zip: `tools/make_zip.py pico`.

## Memory

The program has 4.8 MB. The demonstration uses 1.9 to 2.2 MB, and 3.4 MB while two bands are there during a change of style. The full instruments
(2.8 to 5.6 MB a style) would not leave room for that, so it uses the G1's.

## Checked

- On the PC3: the demonstration, with both its changes of style on the bar; The Maximite Rag and Summer Rain played; Twinkle changed and saved; a MIDI file identical to the PC's; a WAV
  file 81 dB closer to the PC's than the music is loud (17 s compared), made in 51 s for a song of 98 s.
- The zip: unzipped on the PC3 by `unzip.app`, a first start, the demonstration from that copy, and the manual's BASIC program, `COPY` and `EDIT FILE`.
- On the PC at 640 x 480, with the memory checked: 20 runs of up to 1,500 random presses each, no fault.
- On the G3, the CMM2's program after the change: the demonstration, as before.
- **Not checked:** how touch and the mouse feel on the PC3 (a person has to), sound by PWM, other boards (the HDMIUSB build), and OPTION RESOLUTIONs
  other than 640x480, which it refuses with a message.

## Differences for its user

- `RUN "B:/orchestra/orchestra.app"`, and options in quotes, unlike the CMM2's: `RUN "B:/orchestra/orchestra.app", "-demo"`.
- It should be on B:. A: is flash, whose writes stop the interrupts: saving a song there would break up the sound (not tried).
- It needs `inst_g1`, `songs`, `styles` and `demo.txt` beside it: 7.3 MB.

**Not the PicoCalc** as it stands: 320 x 320 and no touch. The screens would have to be designed again for its keyboard.
