// leveltext.h: a room as text (levels/*.txt), read and written. GPL-2.0 (LICENSE)
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "../src/level.h"

static const char DIRS[] = "ewnsud";                       // +x -x +y -y +z -z
struct Extra { int lo[3], hi[3]; std::string mat; };       // a box of its own, in units
struct Level {
    levelfile f;
    std::vector<Extra> boxes;
    int title = 0, lamps = 0;                              // lamps: for the map compiler to place
    Level() { memset(&f, 0, sizeof f); f.magic = LEVEL_MAGIC; f.par = -1; memset(f.r.slide, 4, sizeof f.r.slide); }
};

[[noreturn]] static void die(const std::string &s) { fprintf(stderr, "%s\n", s.c_str()); exit(1); }
static int dirof(const std::string &s) {
    const char *p = s.size() == 1 ? strchr(DIRS, s[0]) : nullptr;
    if(!p) die("bad direction " + s);
    return int(p - DIRS);
}

static Level readlevel(const std::string &name) {
    std::ifstream in(name);
    Level L;
    room &r = L.f.r;
    std::string line;
    int layer = -1, row = 0, texts = 0, no = 0;
    if(!in) die("no " + name);
    auto fail = [&](const char *w) { die(name + ":" + std::to_string(no) + ": " + w); };
    while(std::getline(in, line)) {
        no++;
        while(!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if(line.empty() || line[0] == ';') continue;
        std::istringstream s(line);
        std::string w;
        s >> w;
        auto cell = [&]() {
            int x, y, z;
            if(!(s >> x >> y >> z) || x < 0 || y < 0 || z < 0 || x >= r.n[0] || y >= r.n[1] || z >= r.n[2]) fail("bad cell");
            return x + r.n[0] * (y + r.n[1] * z);
        };
        auto dir = [&]() { std::string d; s >> d; return dirof(d); };
        auto letter = [&]() { std::string d; s >> d; if(d.size() != 1 || d[0] < 'a' || d[0] > 'd') fail("bad letter"); return d[0] - 'a'; };
        if(w == "title") { std::getline(s >> std::ws, w); strncpy(L.f.title, w.c_str(), sizeof L.f.title - 1); }
        else if(w == "text") { std::getline(s >> std::ws, w); if(texts < 4) strncpy(L.f.text[texts++], w.c_str(), 39); }
        else if(w == "size") {
            int a, b, c;
            s >> a >> b >> c;
            if(a < 1 || b < 1 || c < 1 || a > MAXSIDE || b > MAXSIDE || c > MAXSIDE || a * b * c > MAXCELLS) fail("bad size");
            r.n[0] = a; r.n[1] = b; r.n[2] = c;
        }
        else if(w == "layer") { s >> layer; row = 0; }                          // rows from the north (+y) down
        else if(w[0] == '#' || w[0] == '.') {
            if(layer < 0 || layer >= r.n[2] || row >= r.n[1] || (int)w.size() != r.n[0]) fail("bad row");
            for(int x = 0; x < r.n[0]; x++) if(w[x] == '#') r.cell[x + r.n[0] * (r.n[1] - 1 - row + r.n[1] * layer)] = C_SOLID;
            row++;
        }
        else if(w == "start") { r.start = cell(); r.start_dir = dir(); std::string d; r.start_g = (s >> d) ? dirof(d) : ZN; }
        else if(w == "exit") { r.exit = cell(); r.exit_g = dir(); r.exit_dir = dir(); r.face[r.exit_dir][r.exit] = F_EXIT; }
        else if(w == "stone" || w == "cork") {
            if(r.nblock >= MAXBLOCK) fail("too many blocks");
            r.kind[r.nblock] = w == "stone" ? B_STONE : B_CORK;
            r.block[r.nblock++] = cell();
        }
        else if(w == "brass" || w == "sky" || w == "lamp") {
            int c = cell(), d = dir();
            r.face[d][c] = w == "brass" ? F_BRASS : w == "sky" ? F_SKY : F_LAMP;
        }
        else if(w == "skyside") {                                               // a whole side of the room, open to the sky
            int d = dir();
            for(int c = 0; c < r.n[0] * r.n[1] * r.n[2]; c++) if(!(r.cell[c] & C_SOLID) && rules_next(&r, c, d) < 0) r.face[d][c] = F_SKY;
        }
        else if(w == "pad") { int l = letter(), c = cell(), d = dir(); r.face[d][c] = F_PADA + l; }
        else if(w == "gate") { int l = letter(), c = cell(); r.cell[c] = C_GATE | l << 4; r.slide[c] = dir(); }
        else if(w == "collar") r.cell[cell()] = C_COLLAR;
        else if(w == "box") { Extra e; for(int i = 0; i < 3; i++) s >> e.lo[i]; for(int i = 0; i < 3; i++) s >> e.hi[i]; s >> e.mat; L.boxes.push_back(e); }
        else if(w == "titlepage") L.title = 1;
        else if(w == "lamps") L.lamps = 1;
        else fail(("what is " + w + "?").c_str());
    }
    return L;
}

static void writelevel(FILE *o, const Level &L) {
    const room &r = L.f.r;
    int nx = r.n[0], ny = r.n[1], cells = nx * ny * r.n[2];
    auto at = [&](int c) { static char b[4][24]; static int k; k = (k + 1) & 3; snprintf(b[k], 24, "%d %d %d", c % nx, c / nx % ny, c / (nx * ny)); return b[k]; };
    fprintf(o, "title %s\n", L.f.title);
    for(int i = 0; i < 4; i++) if(L.f.text[i][0]) fprintf(o, "text %s\n", L.f.text[i]);
    fprintf(o, "size %d %d %d\n", nx, ny, r.n[2]);
    for(int z = 0; z < r.n[2]; z++) {
        fprintf(o, "layer %d\n", z);
        for(int y = ny - 1; y >= 0; y--) { for(int x = 0; x < nx; x++) fputc(r.cell[x + nx * (y + ny * z)] & C_SOLID ? '#' : '.', o); fputc('\n', o); }
    }
    if(L.lamps) fprintf(o, "lamps\n");
    fprintf(o, "start %s %c %c\n", at(r.start), DIRS[r.start_dir], DIRS[r.start_g]);
    fprintf(o, "exit %s %c %c\n", at(r.exit), DIRS[r.exit_g], DIRS[r.exit_dir]);
    for(int i = 0; i < r.nblock; i++) fprintf(o, "%s %s\n", r.kind[i] == B_STONE ? "stone" : "cork", at(r.block[i]));
    for(int c = 0; c < cells; c++) {
        if(r.cell[c] & C_GATE) fprintf(o, "gate %c %s %c\n", 'a' + C_LETTER(r.cell[c]), at(c), DIRS[r.slide[c]]);
        if(r.cell[c] & C_COLLAR) fprintf(o, "collar %s\n", at(c));
    }
    for(int d = 0; d < 6; d++)
        for(int c = 0; c < cells; c++) {
            int f = r.face[d][c];
            if(f == F_BRASS || f == F_SKY || f == F_LAMP) fprintf(o, "%s %s %c\n", f == F_BRASS ? "brass" : f == F_SKY ? "sky" : "lamp", at(c), DIRS[d]);
            if(F_ISPAD(f)) fprintf(o, "pad %c %s %c\n", 'a' + f - F_PADA, at(c), DIRS[d]);
        }
}
