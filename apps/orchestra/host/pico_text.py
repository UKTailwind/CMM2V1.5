"""pico_text.py: the text of The Maximite Orchestra's manual for the PicoMite (docs/orchestra/pico/text), made from the Colour Maximite 2's
(docs/orchestra/text): the two differ only in what is listed here, and each thing listed must be there to be changed. Then
manual_shots.py pico, for the pictures, and guide.py orchestra-pico. MIT License, as cmm2img.h."""
import glob, os, re, sys

DOCS = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'docs', 'orchestra')
OUT = os.path.join(DOCS, 'pico', 'text')
CHANGES = {
'01_introduction.md': [
    ('It runs on the Colour Maximite 2 by itself', 'It runs on the PicoMite by itself'),
    ('- A Colour Maximite 2 with firmware 8.00.00RC2 or later. It has been run on a Generation 1 and a Generation 3.\n',
     '- An RP2350 PicoMite with HDMI and PSRAM, and firmware V8.00.00RC6 or later. It has been run on a Pico Computer 3, with the PicoMitePC3 firmware. The same firmware is for the Pico Computer 2 and the Olimex RP2350pc, and the PicoMiteHDMIUSB firmware should do on a board with PSRAM, but it has not been tried on those yet. It does not run on a PicoCalc or with an LCD panel.\n'
     '- `OPTION RESOLUTION 640x480`. It has been tried with the processor at 378 MHz, `OPTION RESOLUTION 640,378000`, where a band takes about a fifth of its time.\n'
     '- `OPTION AUDIO` set for your sound output. It has been tried with I2S.\n'),
    ('- A monitor or television with sound, or an amplifier on the sound output.\n', '- Headphones, speakers or an amplifier on the sound output.\n'),
    ('- About 30 MB of the SD card.', '- About 8 MB of the SD card, and 10 MB for each minute of the WAV files that you make.')],
'02_getting_started.md': [
    ('as the instruments are about 27 MB.', 'or copy the files by TFTP. XMODEM is no use for the program itself: it makes the file a little longer, and RUN then refuses it.'),
    ('| inst | The instruments, for a Generation 2 or a Generation 3 |\n| inst_g1 | Smaller instruments, for a Generation 1 |\n', '| inst_g1 | The instruments |\n'),
    ('The program uses the instruments that suit the machine. On a Generation 1 it uses inst_g1, so the same card works in either. If the card will only ever be used in a Generation 1 you can leave out the folder inst, and if it never will be you can leave out inst_g1.',
     'Keep it on B:, the SD card, and not on A:. A: is in the flash memory, and the sound stops while that is written to. Songs and styles are the same files as on a Colour Maximite 2, so yours can go from one machine to the other.'),
    ('| The_Maximite_Orchestra_User_Manual.pdf |', '| The_Maximite_Orchestra_PicoMite_User_Manual.pdf |'),
    ('which takes from two to six seconds', 'which takes about a second'),
    ('put its name after a comma, without quotes:', 'put its name after a comma, in quotes:'),
    ('orchestra.app", summer', 'orchestra.app", "summer"'),
    ('The screen changes to 1024 x 600, so your monitor may take a moment to lock on.', 'The screen is in MODE 3, 640 x 480 in 16 colours. Your own mode is put back when you leave.'),
    ('orchestra.app", -demo', 'orchestra.app", "-demo"'),
    ('the last 60, or 16 on a Generation 1', 'the last 16')],
'04_workflow.md': [('**End a part on the orange button**', '**End a part on the red button**')],
'07_band.md': [
    ('On a Generation 1 the largest instruments, the choir and the strings, take room that other players may need. If the message', 'If the message')],
'08_song.md': [
    ('a song of a minute takes about 20 seconds on a Generation 3', 'a song of a minute takes about half a minute'),
    ('Music programs read it, and so does MMBasic, on its own FM synthesiser:\n\n```\nPLAY MIDIFILE "A:/orchestra/export/summer.mid"\n```\n\nThat will sound much thinner than the WAV file:',
     'Music programs on a PC read it, and a Colour Maximite 2 plays it with PLAY MIDIFILE. The PicoMite\'s MMBasic has no player for these files. It will not sound like the WAV file:'),
    ('Playing it takes 20 to 25% of the processor', 'Playing it takes about 15% of the processor'),
    ('It takes a few seconds to make.', 'It takes about 15 seconds to make.')],
'09_changing_styles.md': [
    ('\nEDIT "A:/', '\nEDIT FILE "A:/'),
    ('Press F1 to save it and leave the editor (not F2, which would try to run it as a BASIC program).', 'Press F1 to save it and leave the editor.')],
'10_new_style.md': [('`EDIT "A:/', '`EDIT FILE "A:/')],
'12_other_files.md': [('orchestra.app", chance', 'orchestra.app", "chance"')],
'13_keys_problems.md': [
    ('Saves a picture of the screen as A:/orchestra/screen.png', 'Saves a picture of the screen as screen.bmp, in the current folder'),
    ('| It needs firmware 8.00.00RC2 or later | Update the firmware |\n| the sound is in use | Something is playing. Type PLAY STOP and start it again |\n| no memory | Restart the Colour Maximite 2, and start it from the command prompt and not from a BASIC program |\n',
     '| Loadable programs need PSRAM | Enable the board\'s PSRAM with OPTION PSRAM PIN. Without PSRAM it cannot run |\n'
     '| It needs a screen of 640 x 480 | Type OPTION RESOLUTION 640x480, and start it again |\n'
     '| It needs OPTION AUDIO | Set it for your board\'s sound output: see the PicoMite User Manual |\n'
     '| the sound is in use, or has no room | Something is playing. Type PLAY STOP and start it again |\n'
     '| no memory, or Needs so many KB | Type NEW and start it from the command prompt, not from a BASIC program. If that does not help, restart the PicoMite |\n'),
    ('missing from A:/orchestra/inst, or inst_g1 on a Generation 1. Copy', 'missing from A:/orchestra/inst_g1. Copy'),
    ('**The screen is black or rolls.** The monitor does not accept 1024 x 600. Try another input or another monitor. Press Ctrl-C to go back to the command prompt.',
     '**Words appear across the picture.** They are the firmware\'s own: a mouse has been plugged in, or a file is being copied by TFTP. They go by themselves in half a second.')],
'20_appendix_a_styles.md': [
    ('A Generation 3 has about 6,000 KB for a band and a Generation 1 about 2,200.', 'There are about 4,000 KB for a band, or for two while the style changes.')],
'22_appendix_c_licences.md': [
    ('\n\nThe source of the program, with the tools that made the instruments, is in the folder apps/orchestra of the firmware\'s repository, https://github.com/UKTailwind/CMM2V1.5.', '')],
}
WIDE = {'17': '13.5', '13': '10.5', '12': '10', '11': '9'}     # (the same height: the screen is 4:3, not 1024 x 600)


def main():
    os.makedirs(OUT, exist_ok=True)
    for f in sorted(glob.glob(os.path.join(DOCS, 'text', '*.md'))):
        name, t = os.path.basename(f), open(f, encoding='utf-8').read()
        for a, b in CHANGES.get(name, []):
            if t.count(a) != 1:
                sys.exit('%s: %d of: %s' % (name, t.count(a), a[:90]))
            t = t.replace(a, b)
        if name.startswith('20_'):                      # the two tables of sizes: the smaller instruments only
            t, n = re.subn(r'(?m)^(\| .* \| .* )\| \S+ (\| [\d]+ \|)$', r'\1\2', t)
            t = t.replace('{widths: 16,16,10,10}', '{widths: 18,20,14}').replace('{widths: 16,26,10,10}', '{widths: 16,26,10}').replace('| Size | On a Generation 1 |', '| Size |')
            if n != 28:
                sys.exit('%d rows of sizes' % n)
        t = t.replace('A:/orchestra', 'B:/orchestra')
        t = re.sub(r'docs/orchestra/images/(?!reading|swing)(\S+)\{width=(\d+)\}', lambda m: 'docs/orchestra/pico/images/%s{width=%s}' % (m[1], WIDE[m[2]]), t)
        left = [l for l in t.splitlines() if re.search(r'Generation \d|A:/|\bG[123]\b(?!\W*[a-z]*\d)|1024|MIDIFILE "|the Colour Maximite 2 (?!plays)', l) and 'range' not in l]
        for l in left:
            print('  look at', name, ':', l[:170])
        open(os.path.join(OUT, name), 'w', encoding='utf-8', newline='\n').write(t)
    print('the text is in', os.path.normpath(OUT))


if __name__ == '__main__':
    main()
