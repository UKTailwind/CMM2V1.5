/* sampler.h: The Maximite Orchestra's mixer: sampled instruments, their envelopes, a small reverb, 16-bit stereo out.
   Plain C with no calls but memcpy, memset and (at the start only) powf, so that it runs on the CMM2, in the sound
   stream's interrupt, and on a PC, for the tests. docs/Orchestra_Plan.md. MIT License, as cmm2img.h. */
#ifndef SAMPLER_H
#define SAMPLER_H
#include <stdint.h>

/* ---- an instrument file (.ins, made by tools/mkinst.py), used where it lies in memory: 4-byte aligned ---- */
#define INS_MAGIC    0x534E494Fu                        /* "OINS" */
#define INS_VERSION  1

typedef struct {
    uint8_t  key_lo, key_hi, vel_lo, vel_hi;            /* the notes and loudnesses it plays */
    int32_t  root;                                      /* the pitch of the sample, in cents: 6000 is C4 */
    uint32_t rate;                                      /* samples a second */
    uint32_t start, end;                                /* in the file's samples: the first, and the one after the last */
    uint32_t loop;                                      /* where the loop starts (it ends at end), or 0xFFFFFFFF: none */
    uint16_t attack, hold;                              /* ms */
    uint16_t decay, release;                            /* ms to fall by 100 dB */
    uint16_t sustain;                                   /* 1/100 dB below the peak, where the decay stops */
    int16_t  gain;                                      /* 1/100 dB */
    int8_t   pan;                                       /* -64 left to 63 right, added to the channel's */
    uint8_t  choke;                                     /* not 0: a note of the same number stops it (an open hat) */
    uint16_t bright;                                    /* harmonics heard at a medium loudness; 0: no filter */
} ins_zone;                                             /* 40 bytes. After end are 2 samples more, for the interpolation */

typedef struct {
    uint32_t magic;
    uint16_t version, zones;
    uint32_t samples;                                   /* 16-bit samples after the zones */
    char     name[20];
    ins_zone zone[];
} ins_file;                                             /* 32 bytes and the zones */

/* ---- the mixer ---- */
#define SMP_CHANNELS 32
#define SMP_MAXVOICE 64                                 /* (and eight more that are fading out) */
#define SMP_BLOCK    64                                 /* the most frames smp_mix makes at once */

void smp_init(uint32_t rate, int voices, int reverb);   /* voices up to SMP_MAXVOICE; reverb 0 or 1 */
int  smp_instrument(int ch, const void *file, uint32_t size);   /* a channel's instrument (NULL: none): 0, or
                                                           -1 not an .ins file */
void smp_pieces(int ch, const ins_file *head, const int16_t *const *piece);   /* the same, from its header and zones, and each
                                                           zone's samples wherever they are: its start, end and loop count from there */
void smp_channel(int ch, int volume, int pan, int wet); /* volume 0-127, pan 0-127 (64 the middle), wet 0 dry or 1 */
void smp_kit(int ch, int on);                           /* 1: a drum kit: its notes play to their ends, let go or not */
void smp_note_on(int ch, int note, int vel);
void smp_note_off(int ch, int note);
void smp_quiet(void);                                   /* every note let go at once */
void smp_let(int ch);                                   /* a channel's notes let go (its player is silenced) */
void smp_forget(const void *file);                      /* an instrument about to be freed: no channel or voice uses it after */
void smp_mix(int16_t *out, int frames);                 /* frames of stereo, a multiple of 8, up to SMP_BLOCK */
void smp_volume(float gain);                            /* the whole band's, 1 at the start */

typedef struct {
    int      playing, most;                             /* voices now, and the most since smp_init */
    uint32_t notes, stolen;                             /* notes started, and notes cut short for want of a voice */
    int32_t  peak;                                      /* the loudest sample before the soft limit; 32768 is full */
} smp_stats;
extern smp_stats smp_stat;
#endif
