# Keys and Problems

## The Keyboard

None of this is needed: everything can be done by touch.

{widths: 18,34}
| On every screen | What it does |
| Tab | The next screen |
| Space | Plays and stops |
| Ctrl-Z, Ctrl-Y | Undo, Redo |
| Ctrl-S | Saves the song |
| Esc | Closes a window; lets go of what is picked; stops the music |
| Ctrl-P | Saves a picture of the screen as screen.bmp, in the current folder |
| Ctrl-C | Leaves at once, without asking about changes |

Chords are typed by their names:

{widths: 18,34}
| On the Chords screen | What it does |
| A chord's name and Enter | Puts it in: Dm7, Bb, F#m7b5, C/E, rest |
| Arrow keys | Move the yellow frame, by a chord or by a row |
| Backspace | Corrects what you type, or goes back a chord |

Notes are single letters:

{widths: 18,34}
| On the Melody screen | What it does |
| a to g | The nearest note of that name |
| Up and Down | Move the last note, or those picked, by a semitone |
| 1 to 5 | The length: whole, half, quarter, eighth, 16th |
| . and t | Dotted, Triplet |
| r and j | Rest, Join |
| Left and Right | Back and next |
| Delete or Backspace | Deletes the note |
| + and - | An octave up or down |

And the other two screens have these:

{widths: 18,34}
| On the other two | What it does |
| Up and Down, on the Band screen | The style before or after in the list |
| m, w and o, on the Song screen | Make a MIDI file, a WAV file or a MOD file. For a MOD file, Enter then makes it |

## If Something Goes Wrong

{widths: 22,30}
| What you see | What to do |
| Loadable programs need PSRAM | Enable the board's PSRAM with OPTION PSRAM PIN. Without PSRAM it cannot run |
| It needs a screen of 640 x 480 | Type OPTION RESOLUTION 640x480, and start it again |
| It needs OPTION AUDIO | Set it for your board's sound output: see the PicoMite User Manual |
| the sound is in use, or has no room | Something is playing. Type PLAY STOP and start it again |
| no memory, or Needs so many KB | Type NEW and start it from the command prompt, not from a BASIC program. If that does not help, restart the PicoMite |
| piano.ins is not on the card, or another name | The instrument's file is missing from B:/orchestra/inst_g1. Copy the folder again |
| No memory for choir, or another name | There is no room for that instrument as well. Give that player an instrument that is already in use, or choose a style that takes less |
| There is a mistake in a file | A style or a song has been edited wrongly. See Messages in Style File Reference |
| There is no style in 3/4 on the card | The file waltz.txt is missing from B:/orchestra/styles |
| The card is full | Delete some files from B:/orchestra/export |

**A touch presses the wrong button.** Use **Line up touch...** on the Song screen. If things are so far out that you cannot, use a mouse, or delete the file B:/orchestra/orchestra.ini and start again.

**There is a delay between a touch and its sound.** It should be very small. A television may add some of its own: look in its settings for a game mode.

**Words appear across the picture.** They are the firmware's own: a mouse has been plugged in, or a file is being copied by TFTP. They go by themselves in half a second.

**Recorded notes are in the wrong place.** Choose a finer **Snap**, play nearer the beat, or record with the speed turned down and turn it up afterwards: the tune moves with it.
