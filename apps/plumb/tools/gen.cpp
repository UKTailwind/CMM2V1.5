// gen.cpp: looks for good rooms: made at random, changed a little at a time, and kept when the solver likes them better.
//     gen OUT.txt SEED SECONDS NX NY NZ TURNS [name=value ...]
// boxes, brass, stones, corks, pads (how many letters), twice (pads of the first letter), collars, sky (a side: 0-5, or -1).
// A room is liked for needing TURNS turns, for there being a good many ways to go wrong, and for having nothing in it that makes no
// difference. GPL-2.0 (LICENSE)
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <map>
#include <random>
#include "leveltext.h"

static std::mt19937 rng;
static int rnd(int n) { return int(rng() % unsigned(n)); }
struct Face { int c, d; };
struct Gene {
    std::vector<std::array<int, 6>> boxes;
    std::vector<Face> brass;
    std::vector<int> stones, corks, collars, gates;        // cells
    std::vector<std::pair<int, Face>> pads;
    int start, startdir, exit, exitg, exitd;
};
static int n[3], turns;
static std::map<std::string, int> P = { { "boxes", 4 }, { "brass", 6 }, { "stones", 0 }, { "corks", 0 }, { "pads", 0 }, { "twice", 0 }, { "collars", 0 }, { "sky", -1 } };
static int cells;

static bool make(const Gene &g, room &r) {                 // false: it cannot be built
    memset(&r, 0, sizeof r);
    memset(r.slide, ZP, sizeof r.slide);
    for(int k = 0; k < 3; k++) r.n[k] = (uint8_t)n[k];
    for(auto &b : g.boxes) for(int z = b[2]; z < b[5]; z++) for(int y = b[1]; y < b[4]; y++) for(int x = b[0]; x < b[3]; x++) r.cell[x + n[0] * (y + n[1] * z)] = C_SOLID;
    int open = 0;
    for(int c = 0; c < cells; c++) open += !r.cell[c];
    if(open * 100 < cells * 45) return false;
    auto wall = [&](int c, int d) { int q = rules_next(&r, c, d); return q < 0 ? d != P["sky"] : (r.cell[q] & C_SOLID) != 0; };
    if(P["sky"] >= 0) for(int c = 0; c < cells; c++) if(!r.cell[c] && rules_next(&r, c, P["sky"]) < 0) r.face[P["sky"]][c] = F_SKY;
    for(int c : g.collars) { if(r.cell[c]) return false; r.cell[c] = C_COLLAR; }
    for(size_t i = 0; i < g.gates.size(); i++) {
        int c = g.gates[i], slide = -1, across = 0;
        if(r.cell[c]) return false;
        for(int d = 0; d < 6; d++) if(wall(c, d)) slide = d;
        for(int k = 0; k < 3; k++) across += wall(c, k * 2) && wall(c, k * 2 + 1);
        if(slide < 0 || !across) return false;             // (a gate stands in a gap)
        r.cell[c] = (uint8_t)(C_GATE | i << 4);
        r.slide[c] = (uint8_t)slide;
    }
    auto put = [&](const Face &f, int what) {
        if(r.cell[f.c] || !wall(f.c, f.d) || r.face[f.d][f.c]) return false;
        int q = rules_next(&r, f.c, f.d);
        if(q >= 0 && !(r.cell[q] & C_SOLID)) return false;
        r.face[f.d][f.c] = (uint8_t)what;
        return true;
    };
    if(!put({ g.exit, g.exitd }, F_EXIT) || g.exitd >> 1 == g.exitg >> 1 || !wall(g.exit, g.exitg)) return false;
    r.exit = (uint16_t)g.exit; r.exit_g = (uint8_t)g.exitg; r.exit_dir = (uint8_t)g.exitd;
    if(r.face[g.exitg][g.exit]) return false;
    r.face[g.exitg][g.exit] = F_LAMP;                      // (kept clear: nothing in front of the door)
    for(auto &f : g.brass) if(!put(f, F_BRASS)) return false;
    for(auto &p : g.pads) if(!put(p.second, F_PADA + p.first)) return false;
    r.face[g.exitg][g.exit] = F_PLAIN;
    if(r.cell[g.start] || g.start == g.exit || !wall(g.start, ZN)) return false;
    r.start = (uint16_t)g.start; r.start_g = ZN; r.start_dir = (uint8_t)g.startdir;
    for(int c : g.stones) { r.kind[r.nblock] = B_STONE; r.block[r.nblock++] = (uint16_t)c; }
    for(int c : g.corks) { r.kind[r.nblock] = B_CORK; r.block[r.nblock++] = (uint16_t)c; }
    for(int i = 0; i < r.nblock; i++) {
        if(r.cell[r.block[i]] || r.block[i] == r.start) return false;
        for(int j = 0; j < i; j++) if(r.block[i] == r.block[j]) return false;
    }
    state s;
    rules_start(&r, &s);
    for(int i = 0, k; (k = rules_tick(&r, &s)) != 0; i++) if(k < 0 || i > 40) return false;
    for(int i = 0; i < r.nblock; i++) if((r.block[i] = s.block[i]) == NOWHERE) return false;
    return rules_stands(&r, &s, r.start) && !rules_won(&r, &s);
}

static double score(const Gene &g, room &r) {
    uint16_t way[MAXWAY];
    int states, alive, t;
    state s;
    if(!make(g, r)) return -1e9;
    rules_start(&r, &s);
    t = rules_solve(&r, &s, way, MAXWAY, &states, &alive);
    if(t < 0) return -500 + std::min(states, 60);
    rules_corners = 0;                                     // (it must not hang on stepping across a corner over a drop)
    int straight = rules_solve(&r, &s, way, MAXWAY, nullptr, nullptr);
    rules_corners = 1;
    double v = -12.0 * std::abs(t - turns) + 3 * log(1.0 + states) + (t >= turns ? 6 : 0);
    if(t > MAXWAY || straight > MAXWAY) return -1e9;
    if(straight != t) v -= 25;
    if(t < 1) return -300;
    v += 6.0 * std::min(1.0, 2.0 * (states - alive) / states);        // somewhere to get stuck, but not everywhere
    if(alive * 5 < states) v -= 5;
    if(t * 2 >= turns) {                                   // nothing idle
        auto without = [&](const room &q) { state u; rules_start(&q, &u); return rules_solve(&q, &u, nullptr, 0, nullptr, nullptr); };
        for(int i = 0; i < r.nblock; i++) {
            room q = r;
            q.nblock--;
            for(int j = i; j < q.nblock; j++) { q.block[j] = q.block[j + 1]; q.kind[j] = q.kind[j + 1]; }
            int w = without(q);
            if(w == t) v -= 14; else if(w < 0) v += 3;
        }
        for(int c = 0; c < cells; c++) if(r.cell[c] & (C_GATE | C_COLLAR)) {
            room q = r;
            q.cell[c] = 0;
            int w = without(q);
            if(w == t) v -= 12;
            if((r.cell[c] & C_GATE) && w > 0 && t - w >= 2) v += 3;     // (the gate is worth opening)
        }
        for(auto &b : g.boxes) {                           // a box that could go
            Gene h = g;
            h.boxes.erase(h.boxes.begin() + (&b - &g.boxes[0]));
            room q;
            if(make(h, q) && without(q) == t) v -= 3;
        }
        int used = 0;
        for(auto &f : g.brass) { for(int i = 0; i < t; i++) if(way[i] == f.c * 8 + f.d) { used++; break; } }
        v += 1.5 * used - 1.0 * std::max(0, (int)g.brass.size() - used - 4);
        for(int i = 1; i < t; i++) if((way[i] & 7) == ((way[i - 1] & 7))) v -= 1;
    }
    return v;
}

static void box(std::array<int, 6> &b) {
    for(int k = 0; k < 3; k++) { int w = 1 + (rnd(3) == 0) + (rnd(5) == 0); w = std::min(w, n[k]); b[k] = rnd(n[k] - w + 1); b[k + 3] = b[k] + w; }
}
static room plain;                                          // the boxes alone, to place things by
static bool isopen(int c) { return !plain.cell[c]; }
static bool iswall(int c, int d) { int q = rules_next(&plain, c, d); return q < 0 ? d != P["sky"] : !isopen(q); }
static void lay(const Gene &g) {
    memset(&plain, 0, sizeof plain);
    for(int k = 0; k < 3; k++) plain.n[k] = (uint8_t)n[k];
    for(auto &b : g.boxes) for(int z = b[2]; z < b[5]; z++) for(int y = b[1]; y < b[4]; y++) for(int x = b[0]; x < b[3]; x++) plain.cell[x + n[0] * (y + n[1] * z)] = C_SOLID;
}
static int opencell() { int c = 0; for(int i = 0; i < 50 && !isopen(c = rnd(cells)); i++) {} return c; }
static Face wallface() { Face f = { 0, 0 }; for(int i = 0; i < 80; i++) { f = { opencell(), rnd(6) }; if(iswall(f.c, f.d)) break; } return f; }
static int gap() {                                         // a cell with a wall on two sides that face
    int c = 0;
    for(int i = 0; i < 120; i++) { c = opencell(); int k = rnd(3), j = (k + 1) % 3; if(iswall(c, k * 2) && iswall(c, k * 2 + 1) && (i > 60 || iswall(c, j * 2) || iswall(c, j * 2 + 1))) break; }
    return c;
}
static Gene random() {
    Gene g;
    g.boxes.resize(P["boxes"]);
    for(auto &b : g.boxes) box(b);
    lay(g);
    for(int i = 0; i < P["brass"]; i++) g.brass.push_back(wallface());
    for(int i = 0; i < P["stones"]; i++) g.stones.push_back(opencell());
    for(int i = 0; i < P["corks"]; i++) g.corks.push_back(opencell());
    for(int i = 0; i < P["collars"]; i++) g.collars.push_back(gap());
    for(int i = 0; i < P["pads"]; i++) { g.gates.push_back(gap()); g.pads.push_back({ i, wallface() }); }
    for(int i = 0; i < P["twice"]; i++) g.pads.push_back({ 0, wallface() });
    do g.start = opencell(); while(!iswall(g.start, ZN) && rnd(50));
    g.startdir = rnd(4);
    Face f = wallface();
    g.exit = f.c; g.exitd = f.d;
    for(int i = 0; i < 20; i++) { g.exitg = rnd(6); if(g.exitg >> 1 != g.exitd >> 1 && iswall(g.exit, g.exitg)) break; }
    return g;
}
static void change(Gene &g) {
    lay(g);
    auto cell = [&]() { return opencell(); };
    auto near = [&](int c) { room t; for(int k = 0; k < 3; k++) t.n[k] = (uint8_t)n[k]; int q = rules_next(&t, c, rnd(6)); return q < 0 ? c : q; };
    auto move = [&](int c) { return rnd(3) ? near(c) : cell(); };
    switch(rnd(13)) {
        case 0: case 1: if(!g.boxes.empty()) box(g.boxes[rnd((int)g.boxes.size())]); break;
        case 2: case 3: if(!g.boxes.empty()) { auto &b = g.boxes[rnd((int)g.boxes.size())]; int k = rnd(3), e = rnd(2), v = b[k + e * 3] + (rnd(2) ? 1 : -1); if(e ? v > b[k] && v <= n[k] : v >= 0 && v < b[k + 3]) b[k + e * 3] = v; } break;
        case 4: case 5: case 6: if(!g.brass.empty()) { auto &f = g.brass[rnd((int)g.brass.size())]; if(rnd(2)) f = wallface(); else if(rnd(2)) f.c = near(f.c); else f.d = rnd(6); } break;
        case 7: if(!g.stones.empty()) { int &c = g.stones[rnd((int)g.stones.size())]; c = move(c); } if(!g.corks.empty() && rnd(2)) { int &c = g.corks[rnd((int)g.corks.size())]; c = move(c); } break;
        case 8: if(!g.pads.empty()) { auto &p = g.pads[rnd((int)g.pads.size())]; if(rnd(2)) p.second = wallface(); else p.second = { move(p.second.c), rnd(2) ? p.second.d : rnd(6) }; } break;
        case 9: if(!g.gates.empty()) { int &c = g.gates[rnd((int)g.gates.size())]; c = rnd(2) ? gap() : near(c); } break;
        case 10: if(!g.collars.empty()) { int &c = g.collars[rnd((int)g.collars.size())]; c = rnd(2) ? gap() : near(c); } break;
        case 11: g.start = move(g.start); break;
        case 12: if(rnd(2)) g.exit = move(g.exit); else { Face f = wallface(); g.exit = f.c; g.exitd = f.d; g.exitg = rnd(6); } break;
    }
}

int main(int argc, char **argv) {
    if(argc < 8) die("gen OUT.txt SEED SECONDS NX NY NZ TURNS [name=value ...]");
    rng.seed(atoi(argv[2]));
    double secs = atof(argv[3]);
    for(int k = 0; k < 3; k++) n[k] = atoi(argv[4 + k]);
    cells = n[0] * n[1] * n[2];
    turns = atoi(argv[7]);
    for(int i = 8; i < argc; i++) { std::string s = argv[i]; auto e = s.find('='); if(e == s.npos || !P.count(s.substr(0, e))) die("what is " + s); P[s.substr(0, e)] = atoi(s.c_str() + e + 1); }
    Gene best;
    room r, bestroom;
    double top = -1e18;
    long tried = 0;
    auto t0 = std::chrono::steady_clock::now();
    auto gone = [&]() { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    while(gone() < secs) {                                 // from a new start each time, by annealing
        Gene g;
        double v = -1e18, from = gone(), span = std::min(secs / 4, 9.0);
        for(int i = 0; i < 60000 && v < -400; i++) { Gene h = random(); double w = score(h, r); if(w > v) { v = w; g = h; } }
        while(gone() - from < span && gone() < secs) {
            Gene h = g;
            double heat = 5.0 * (1 - (gone() - from) / span) + 0.2, w;
            for(int k = 1 + rnd(3); k > 0; k--) change(h);
            w = score(h, r);
            tried++;
            if(w >= v || exp((w - v) / heat) * 65536 > rnd(65536)) { v = w; g = h; if(v > top) { top = v; best = g; bestroom = r; } }
        }
    }
    if(top < -100) die("nothing found");
    Level L;
    state s;
    int states, alive;
    L.f.r = bestroom;
    L.lamps = 1;
    rules_start(&bestroom, &s);
    int par = rules_solve(&bestroom, &s, nullptr, 0, &states, &alive);
    strcpy(L.f.title, "Untitled");
    FILE *f = fopen(argv[1], "w");
    if(!f) die("cannot write");
    fprintf(f, "; found by gen: %d turns, %d states, %d of them with a way out, liked %.1f\n", par, states, alive, top);
    writelevel(f, L);
    fclose(f);
    printf("%s: %d turns, %d states, %d alive, score %.1f, %ld tried\n", argv[1], par, states, alive, top, tried);
    return 0;
}
