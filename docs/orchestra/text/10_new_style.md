# Writing a New Style

This chapter builds a reggae in five steps. Each step is a complete style that plays, so you can hear what each line does. Reggae is a good first choice as everyone in it does one simple thing.

Type the first step with `EDIT "A:/orchestra/styles/reggae.txt"`. For each later step, add the new lines to the same file. Try it with Summer Rain, which has an A and a B part, and choose Reggae on the Band screen.

## Step 1: The Drums

```
style   Reggae
meter   4/4
tempo   66-100 usual 80
grid    8

part drums  drums  kit standard  volume 84
  A
    hat     | xoxo xoxo |
    kick    | ..x. ..x. |
    rim     | ..x. ..x. |
```

The first four lines are about the style: its name, its time, its speeds, and how many steps there are in a bar. `grid 8` in 4/4 makes each step an eighth note.

Then comes one player, called drums, whose kind is drums, playing the standard kit. It has one pattern, for section A. In a drum pattern each row is a drum: `x` is a stroke, `o` a soft one, `X` a loud one and `.` nothing. Here is the bar as you would count it, with the bass and guitar of the next two steps below it:

![](docs/orchestra/images/reading.png){width=16}

The spaces inside a bar mean nothing. Use them to keep the beats apart.

The kick drum and the rim fall on two and four, and nothing marks the one. That is what makes it reggae, and you can hear it with the drums alone.

## Step 2: The Bass

Add these lines at the end:

```
part bass   line   play finger-bass  range E1-A2  volume 94
  A
    notes   | 1-.1 3-5- | 5-3- 1-.. |
```

The kind is now line: one note at a time. Its row is always called notes. The numbers are degrees of the chord that is being played at that moment: 1 its root, 3 its third, 5 its fifth.

The pattern is two bars long. That is worth doing even in a simple style: a bass line that takes two bars to come round is far less tiring than one that takes one.

A - holds the note before it on for another step, and a . is silence. So `1-.1` is the root for two steps, a gap, and the root again. In reggae the gaps are the point: change some of the dots to - and hear it lose its bounce.

## Step 3: The Guitar

```
part guitar chords play clean-guitar  range E4-E5  voices 3  volume 66  pan -40
  A
    hits    | .x.x .x.x |
```

The kind is chords: the whole chord at once. Its row is called hits, and it uses `x`, `o` and `X` as the drums do. You never write the notes of a chord. The player finds them inside the range E4-E5, and moves as little as possible from one chord to the next, as a guitarist's hand does.

Each chord lasts for its own step only. That short chop between the beats is the sound of the style. For a guitar whose chords should ring, as in a ballad, put the word `hold` on its line: each chord then lasts until the next one, whatever is between them.

## Step 4: The Organ, for the B Part

```
part organ  chords play organ  range G3-G5  voices 3  volume 46  legato  pan 40
  B
    hits    | o--- ---- |
```

This player has a pattern for B and none for A, and so is silent in A. That is how a band grows. The others have nothing for B, and so they play their A there.

`legato` joins each chord to the next, and a note that two chords share is not struck again. Use it for organs and strings.

## Step 5: Making It Live

The style now plays in tune and in time, and sounds like a machine. This is the finished file, in two pieces. First the head and the drums:

```
' Reggae: the style built in the manual of The Maximite Orchestra.

style   Reggae
meter   4/4
tempo   66-100 usual 80
grid    8                             ' cells in a bar: eighths
swing   54                            ' the second of each pair a little late
build   14                            ' the last time through is this much louder

part drums  drums  kit standard  volume 84  loose 4  vary 4
  A weight 2
    hat     | xoxo xoxo |
    kick    | ..x. ..x. |
    rim     | ..x. ..x. |
  A
    hat     | xoxo xoxx | xoxo xo.. |
    open    | .... .... | .... ...o |
    kick    | ..x. ..x. | ..x. ..x. |
    rim     | ..x. ..x. | ..x. .xx. |
  B first
    crash   | x... .... |
    hat     | .oxo xoxo |
    kick    | x.x. x.x. |
    snare   | ..x. ..x. |
  B
    hat     | xoxo xoxo |
    kick    | x.x. x.x. |
    snare   | ..x. ..x. |
  fill
    kick    | ..x. .... |
    snare   | ..x. xxxX |
  fill
    kick    | ..x. .... |
    hightom | .... xx.. |
    lowtom  | .... ..xX |
  ending
    crash   | X... .... |
    kick    | X... .... |
```

The others follow in the same file:

```
part bass   line   play finger-bass  range E1-A2  volume 94  loose 4  vary 2
  A weight 2
    notes   | 1-.1 3-5- | 5-3- 1-.. |
  A
    notes   | 1-.. .135 | 1-.. ..5> |
  B
    notes   | 1-1- 5-5- | 1-1- 5-3> |
  fill
    notes   | 1-3- 5-.> |
  ending
    notes   | 1--- ---- |

part guitar chords play clean-guitar range E4-E5 voices 3 volume 66 loose 3 pan -40
  A
    hits    | .x.x .x.x |
  A chorus 2+
    hits    | .x.x .x.x | .x.x .xox |
  ending
    hits    | X--- .... |

part organ chords play organ range G3-G5 voices 3 volume 46 loose 2 legato pan 40
  A chorus last
    hits    | o--- ---- |
  B
    hits    | o--- ---- |
  ending
    hits    | o--- ---- |
```

What was added, and why:

{widths: 18,34}
| Added | What it does |
| Second patterns for A | The player chooses between them. `weight 2` makes the plain one twice as likely as the other |
| `fill` | Played in the last bar before the song changes part |
| `ending` | Played in one last bar on the home chord |
| `B first` | Played only as the B part begins: a crash after the fill |
| `B` for the drums and bass | The kick moves to the one and the three and the snare comes in, so that B lifts |
| `loose` and `vary` | Small unevennesses, and small changes of the player's own |
| `chorus 2+`, `chorus last` | The guitar adds a stroke from the second time through, and the organ plays in A too the last time |
| `swing 54` | Moves the second of each pair of eighths a very little later |
| `build 14` | The last time through is played 14 hundredths louder than the first |

## Advice from the Styles Already Written

The bossa nova was the first. The verdict on its first version was that it was sparse, too staccato, and the same each time round. What was learnt from putting that right:

- **Let chords ring.** Give guitars and pianos `hold`, and strings `legato`, unless the style wants them short.
- **Write three patterns** for each player's A, if you can, and two for B. Give the plainest the most weight.
- **Bring the players in one by one,** with B, with `chorus 2+` and with `chorus last`.
- **Give everyone a little** `loose` (3 to 5) and `vary` (2 to 6). Keep both low for the bass.
- **Leave room.** Two players should not be busy at the same moment. Where the guitar plays on the beat, let the piano answer after it.
- **Keep to their own places.** The bass below A2, chords between E3 and C6, and a solo instrument above the chords. Use `pan` to spread them from left to right.
- **Balance by the drums and the bass.** Most first attempts have them too low.
- **Some songs are all A.** A twelve-bar blues is. In a style for those, only `chorus 2+` and `chorus last` can make it grow.
- **Use few instruments.** Six or seven players are plenty. Two parts can share an instrument at no cost in memory.
