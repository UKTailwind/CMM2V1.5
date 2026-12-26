/* rules.c: Plumb's puzzle (rules.h). GPL-2.0 (LICENSE) */
#include <stdlib.h>
#include <string.h>
#include "rules.h"

static const int8_t step[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };

int rules_next(const room *r, int c, int d) {
    int x = c % r->n[0], y = c / r->n[0] % r->n[1], z = c / (r->n[0] * r->n[1]);
    x += step[d][0]; y += step[d][1]; z += step[d][2];
    if(x < 0 || y < 0 || z < 0 || x >= r->n[0] || y >= r->n[1] || z >= r->n[2]) return -1;
    return x + r->n[0] * (y + r->n[1] * z);
}

void rules_start(const room *r, state *s) {
    memset(s, 0, sizeof *s);
    s->at = r->start;
    s->g = r->start_g;
    for(int i = 0; i < MAXBLOCK; i++) s->block[i] = i < r->nblock ? r->block[i] : NOWHERE;
}

static int blockat(const room *r, const state *s, int c) {
    for(int i = 0; i < r->nblock; i++) if(s->block[i] == c) return i;
    return -1;
}

/* a pad is held by a block that presses on it: a stone it is under, or a cork it is over */
int rules_padheld(const room *r, const state *s, int letter) {
    int cells = r->n[0] * r->n[1] * r->n[2], any = 0;
    for(int d = 0; d < 6; d++)
        for(int c = 0; c < cells; c++) {
            int b;
            if(r->face[d][c] != F_PADA + letter) continue;
            any = 1;
            b = blockat(r, s, c);
            if(b < 0 || d != (r->kind[b] == B_STONE ? s->g : (s->g ^ 1))) return 0;
        }
    return any;
}

int rules_gateopen(const room *r, const state *s, int c) {          /* (a block in it holds it open) */
    return blockat(r, s, c) >= 0 || rules_padheld(r, s, C_LETTER(r->cell[c]));
}

int rules_enter(const room *r, const state *s, int c) {
    if(c < 0 || (r->cell[c] & C_SOLID) || blockat(r, s, c) >= 0) return 0;
    return !(r->cell[c] & C_GATE) || rules_padheld(r, s, C_LETTER(r->cell[c]));
}

int rules_stands(const room *r, const state *s, int c) {
    if(r->face[s->g][c] == F_SKY) return 0;
    return !rules_enter(r, s, rules_next(r, c, s->g));
}

int rules_fall(const room *r, const state *s, int c) {
    while(!rules_stands(r, s, c)) {
        if(r->face[s->g][c] == F_SKY) return -1;
        c = rules_next(r, c, s->g);
    }
    return c;
}

static int along(const room *r, int c, int d) {                     /* how far along direction d a cell is */
    int v = d < 2 ? c % r->n[0] : d < 4 ? c / r->n[0] % r->n[1] : c / (r->n[0] * r->n[1]);
    return d & 1 ? -v : v;
}

int rules_tick(const room *r, state *s) {
    int open[4], moved = 0;
    for(int i = 0; i < 4; i++) open[i] = rules_padheld(r, s, i);
    for(int kind = B_STONE; kind <= B_CORK; kind++) {               /* stones first; the one furthest along first */
        int d = kind == B_STONE ? s->g : s->g ^ 1, done = 0;
        for(;;) {
            int b = -1, c, n;
            for(int i = 0; i < r->nblock; i++)
                if(r->kind[i] == kind && s->block[i] != NOWHERE && !(done >> i & 1) &&
                   (b < 0 || along(r, s->block[i], d) > along(r, s->block[b], d))) b = i;
            if(b < 0) break;
            done |= 1 << b;
            c = s->block[b];
            if(r->face[d][c] == F_SKY) { s->block[b] = NOWHERE; moved = 1; continue; }
            n = rules_next(r, c, d);
            if(n < 0 || (r->cell[n] & (C_SOLID | C_COLLAR)) || blockat(r, s, n) >= 0) continue;
            if((r->cell[n] & C_GATE) && !open[C_LETTER(r->cell[n])]) continue;
            if(n == s->at) return -1;
            s->block[b] = n;
            moved = 1;
        }
    }
    return moved;
}

int rules_turn(const room *r, state *s, int d) {
    state t = *s;
    int k;
    if((d >> 1) == (s->g >> 1) || r->face[d][s->at] != F_BRASS || !rules_stands(r, s, s->at)) return 0;
    t.g = d;
    for(int n = 0; (k = rules_tick(r, &t)) != 0; n++) if(k < 0 || n > 60) return 0;
    *s = t;
    return 1;
}

int rules_won(const room *r, const state *s) {
    return s->at == r->exit && s->g == r->exit_g && rules_stands(r, s, s->at);
}

int rules_corners = 1;
void rules_reach(const room *r, const state *s, uint16_t from[MAXCELLS]) {
    static uint16_t queue[MAXCELLS];
    int head = 0, tail = 0, side[4], n = 0, at = rules_fall(r, s, s->at);
    memset(from, 0xFF, MAXCELLS * sizeof *from);
    for(int d = 0; d < 6; d++) if((d >> 1) != (s->g >> 1)) side[n++] = d;
    if(at < 0) return;
    from[at] = at;
    queue[tail++] = at;
    while(head < tail) {
        int c = queue[head++];
        for(int i = 0; i < (rules_corners ? 8 : 4); i++) {          /* 4 ways straight, 4 across a corner */
            int to;
            if(i < 4) to = rules_next(r, c, side[i]);
            else {
                int a = side[i >> 1 & 1], b = side[2 + (i & 1)], p = rules_next(r, c, a), q = rules_next(r, c, b);
                if(!rules_enter(r, s, p) || !rules_enter(r, s, q)) continue;
                to = rules_next(r, p, b);
            }
            if(!rules_enter(r, s, to)) continue;
            to = rules_fall(r, s, to);
            if(to < 0 || from[to] != NOWHERE) continue;
            from[to] = c;
            queue[tail++] = to;
        }
    }
}

/* ---- the solver: breadth first over what each turn leaves ---- */
#define MAXSTATES 60000
#define HASH      131072
typedef struct { state s; int from, dist; uint16_t turn; uint8_t won, alive; } node;

static uint32_t hash(const state *s) {
    const uint8_t *p = (const uint8_t *)s;
    uint32_t h = 2166136261u;
    for(unsigned i = 0; i < sizeof *s; i++) h = (h ^ p[i]) * 16777619u;
    return h ^ h >> 15;
}

int rules_solve(const room *r, const state *start, uint16_t *way, int maxway, int *states, int *alive) {
    static uint16_t from[MAXCELLS];
    int limit = states || alive ? MAXSTATES : MAXSTATES / 4;
    int n = 1, cells = r->n[0] * r->n[1] * r->n[2], best = -1, nedge = 0, maxedge = limit * 6;
    node *q = malloc(limit * sizeof *q);
    int *table = malloc(HASH * sizeof *table);
    int (*edge)[2] = alive ? malloc(maxedge * sizeof *edge) : NULL;
    if(q == NULL || table == NULL || (alive && edge == NULL)) { free(q); free(table); free(edge); return -1; }
    memset(table, 0xFF, HASH * sizeof *table);
    memset(q, 0, sizeof *q);
    q[0].s = *start;
    q[0].from = -1;
    table[hash(start) % HASH] = 0;
    for(int i = 0; i < n; i++) {
        state t = q[i].s;
        rules_reach(r, &t, from);
        if(t.g == r->exit_g && from[r->exit] != NOWHERE) {
            q[i].won = 1;
            if(best < 0) { best = i; if(!states && !alive) break; }
            continue;
        }
        for(int d = 0; d < 6; d++) {
            if((d >> 1) == (t.g >> 1)) continue;
            for(int c = 0; c < cells; c++) {
                state u;
                uint32_t h;
                if(r->face[d][c] != F_BRASS || from[c] == NOWHERE) continue;
                u = t;
                u.at = c;
                if(!rules_turn(r, &u, d)) continue;
                for(h = hash(&u) % HASH; table[h] >= 0 && memcmp(&q[table[h]].s, &u, sizeof u); h = (h + 1) % HASH) {}
                if(table[h] < 0) {
                    if(n >= limit) continue;
                    memset(&q[n], 0, sizeof *q);
                    q[n].s = u;
                    q[n].from = i;
                    q[n].dist = q[i].dist + 1;
                    q[n].turn = c * 8 + d;
                    table[h] = n++;
                }
                if(alive && nedge < maxedge) { edge[nedge][0] = i; edge[nedge++][1] = table[h]; }
            }
        }
    }
    if(states) *states = n;
    if(alive) {                                                     /* those from which the way out can be reached */
        int more = 1, k = 0;
        for(int i = 0; i < n; i++) q[i].alive = q[i].won;
        while(more) {
            more = 0;
            for(int i = nedge - 1; i >= 0; i--)
                if(q[edge[i][1]].alive && !q[edge[i][0]].alive) q[edge[i][0]].alive = more = 1;
        }
        for(int i = 0; i < n; i++) k += q[i].alive;
        *alive = k;
    }
    if(best >= 0) {
        int len = q[best].dist;
        for(int i = best; q[i].from >= 0; i = q[i].from) if(way && q[i].dist <= maxway) way[q[i].dist - 1] = q[i].turn;
        best = len;
    }
    free(q);
    free(table);
    free(edge);
    return best;
}
