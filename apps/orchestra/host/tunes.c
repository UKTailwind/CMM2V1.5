/* tunes.c: the key and the chords the program finds for each song given, and its file written and read again.
   MIT License, as cmm2img.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/music.h"
int main(int argc, char **argv) {
    static song_t s, t;
    char error[100], *out = malloc(100000), k[8], n[16];
    for(int f = 1; f < argc; f++) {
        FILE *h = fopen(argv[f], "rb");
        char *p = calloc(1, 60000);
        int key[2], minor[2];
        if(!h || !fread(p, 1, 59999, h)) return 1;
        fclose(h);
        if(song_read(&s, p, error)) { printf("%s: %s\n", argv[f], error); return 1; }
        tune_key(&s, key, minor);
        int right = key[0] == s.key && minor[0] == s.minor;
        find_chords(&s, 0, s.nbars, 1);
        song_write(&s, out, 100000);
        if(song_read(&t, out, error) || memcmp(&s, &t, sizeof(s))) { printf("%s: not the same after writing: %s\n", argv[f], error); return 1; }
        printf("%s (key %s%s: sounds like %s%s, %s)\n", s.title, note_name(s.key, 1, k), s.minor ? "m" : "", note_name(key[0], 1, n), minor[0] ? "m" : "", right ? "right" : "WRONG");
        for(int b = 0; b < s.nbars; b++) {
            char one[16], two[16] = "";
            chord_write(&s.bar[b].beat[0], song_flats(&s), one);
            if(s.bar[b].beat[2].what) chord_write(&s.bar[b].beat[2], song_flats(&s), two);
            printf(" | %s%s%s%s", one, two[0] ? " " : "", two, b % 8 == 7 ? " |\n" : "");
        }
        printf("\n");
    }
    return 0;
}
