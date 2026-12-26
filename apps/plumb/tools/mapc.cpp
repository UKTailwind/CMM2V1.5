// mapc.cpp: a room's text (leveltext.h) made into a Quake map (.bsp, version 29) with its light, and the game's own file (.lvl).
//     mapc TEXTURES IN.txt OUT.bsp OUT.lvl
// Everything is made of upright boxes, so the BSP needs no arithmetic beyond whole numbers: the room is a grid of unequal cells
// between the planes that any box lies on. GPL-2.0 (LICENSE)
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include "leveltext.h"

enum Mat { M_WALL, M_BRASS, M_LAMP, M_GLOW, M_FRAME, M_IRON, M_LETTER, M_GRASS, M_COUNT };
struct Box { int lo[3], hi[3]; int solid, mat; };
typedef std::array<int, 3> V3;
struct F3 { double v[3]; };

static Level L;
static std::vector<Box> ops;
static std::vector<int> X[3];                              // the planes along each axis
static int N[3];
static std::vector<uint8_t> solid, mat;
static inline size_t vox(int x, int y, int z) { return x + (size_t)N[0] * (y + (size_t)N[1] * z); }
static inline size_t vox(const int p[3]) { return vox(p[0], p[1], p[2]); }

// ---- the textures ----
struct Tex { char name[16]; uint32_t w, h; std::vector<uint8_t> data; };
static std::vector<Tex> alltex;
static std::vector<int> used;                              // alltex's numbers, in the order of the map's
static int usetex(const std::string &name) {
    for(size_t i = 0; i < used.size(); i++) if(name == alltex[used[i]].name) return (int)i;
    for(size_t i = 0; i < alltex.size(); i++) if(name == alltex[i].name) { used.push_back((int)i); return (int)used.size() - 1; }
    die("no texture " + name);
}

// ---- the shape ----
static void box(V3 lo, V3 hi, int s, int m) {
    Box b;
    for(int i = 0; i < 3; i++) { b.lo[i] = std::min(lo[i], hi[i]); b.hi[i] = std::max(lo[i], hi[i]); }
    b.solid = s; b.mat = m;
    ops.push_back(b);
}
// a box on the wall in direction d of cell c: across it from (a0, b0) to (a1, b1), and from depth e0 to e1 (into the room is +)
static void onwall(const V3 &org, int d, int a0, int b0, int a1, int b1, int e0, int e1, int s, int m) {
    int k = d >> 1, a = (k + 1) % 3, b = (k + 2) % 3, w = d & 1 ? org[k] : org[k] + CELL, sg = d & 1 ? 1 : -1;
    V3 lo, hi;
    lo[a] = org[a] + a0; hi[a] = org[a] + a1;
    lo[b] = org[b] + b0; hi[b] = org[b] + b1;
    lo[k] = w + sg * e0; hi[k] = w + sg * e1;
    box(lo, hi, s, m);
}
// a box by the way out: across (0 the middle), up from its floor, and out from the wall
static void atdoor(const V3 &org, int g, int w, int s0, int s1, int u0, int u1, int e0, int e1, int s, int m) {
    int side = 3 - (g >> 1) - (w >> 1);
    V3 lo, hi;
    auto put = [&](int d, int v0, int v1) {                // d: the wall measured from
        int k = d >> 1, o = d & 1 ? org[k] : org[k] + CELL, q = d & 1 ? 1 : -1;
        lo[k] = o + q * v0; hi[k] = o + q * v1;
    };
    put(g, u0, u1);
    put(w, e0, e1);
    lo[side] = org[side] + CELL / 2 + s0; hi[side] = org[side] + CELL / 2 + s1;
    box(lo, hi, s, m);
}

// ---- the lamps: on bare walls, each where it lights most of what is still dark ----
static bool clearline(const room &r, const double a[3], const double b[3]) {      // from a to b, in cells, with nothing solid between
    for(int i = 1; i < 40; i++) {
        int c[3];
        for(int k = 0; k < 3; k++) { double v = a[k] + (b[k] - a[k]) * i / 40; c[k] = std::clamp((int)floor(v), 0, r.n[k] - 1); }
        if(r.cell[c[0] + r.n[0] * (c[1] + r.n[1] * c[2])] & C_SOLID) return false;
    }
    return true;
}
static void place(room &r) {
    int cells = r.n[0] * r.n[1] * r.n[2], open = 0;
    std::vector<double> lit(cells, 0);
    auto mid = [&](int c, double p[3]) { p[0] = c % r.n[0] + 0.5; p[1] = c / r.n[0] % r.n[1] + 0.5; p[2] = c / (r.n[0] * r.n[1]) + 0.5; };
    for(int c = 0; c < cells; c++) open += !(r.cell[c] & C_SOLID);
    for(int n = 0; n < 3 + open / 16; n++) {
        double best = 0.35;
        int bc = -1, bd = 0;
        std::vector<double> gain, bestgain;
        for(int c = 0; c < cells; c++) for(int d = 0; d < 6; d++) {
            int q = rules_next(&r, c, d);
            double p[3], sum = 0;
            if(r.cell[c] || r.face[d][c] || (q >= 0 && !(r.cell[q] & C_SOLID)) || (c == r.exit && d == r.exit_g)) continue;
            mid(c, p);
            p[d >> 1] += d & 1 ? -0.45 : 0.45;
            gain.assign(cells, 0);
            for(int t = 0; t < cells; t++) {
                double m[3], s = 0;
                if(r.cell[t] & C_SOLID) continue;
                mid(t, m);
                for(int k = 0; k < 3; k++) s += (m[k] - p[k]) * (m[k] - p[k]);
                if(!clearline(r, p, m)) continue;
                gain[t] = 1 / (0.8 + s * 0.35);
                sum += std::min(1.0, lit[t] + gain[t]) - std::min(1.0, lit[t]);
            }
            sum *= d == ZN ? 0.75 : d == ZP ? 1.1 : 1;     // (rather above than under foot, to start with)
            if(sum > best) { best = sum; bc = c; bd = d; bestgain = gain; }
        }
        if(bc < 0) break;
        r.face[bd][bc] = F_LAMP;
        for(int t = 0; t < cells; t++) lit[t] += bestgain[t];
    }
}

static void shape() {
    const room &r = L.f.r;
    int cells = r.n[0] * r.n[1] * r.n[2];
    auto org = [&](int c) { return V3{ c % r.n[0] * CELL, c / r.n[0] % r.n[1] * CELL, c / (r.n[0] * r.n[1]) * CELL }; };
    box({ -32, -32, -32 }, { r.n[0] * CELL + 32, r.n[1] * CELL + 32, r.n[2] * CELL + 32 }, 1, M_WALL);
    for(int c = 0; c < cells; c++) {
        V3 o = org(c);
        if(!(r.cell[c] & C_SOLID)) box(o, { o[0] + CELL, o[1] + CELL, o[2] + CELL }, 0, 0);
    }
    for(int c = 0; c < cells; c++) {
        V3 o = org(c);
        if(r.cell[c] & C_SOLID) continue;
        for(int d = 0; d < 6; d++) {
            int f = r.face[d][c];
            if(f == F_BRASS) onwall(o, d, 8, 8, 88, 88, 0, 4, 1, M_BRASS);
            if(f == F_LAMP) { onwall(o, d, 24, 24, 72, 72, -16, 0, 1, M_LAMP); onwall(o, d, 24, 24, 72, 72, -6, 0, 0, 0); }
            if(f == F_EXIT) {
                atdoor(o, r.exit_g, d, -28, 28, 0, 72, -24, 0, 1, M_GLOW);
                atdoor(o, r.exit_g, d, -28, 28, 0, 72, -10, 0, 0, 0);
                atdoor(o, r.exit_g, d, -36, -28, 0, 80, 0, 8, 1, M_FRAME);
                atdoor(o, r.exit_g, d, 28, 36, 0, 80, 0, 8, 1, M_FRAME);
                atdoor(o, r.exit_g, d, -28, 28, 72, 80, 0, 8, 1, M_FRAME);
                atdoor(o, r.exit_g, d, -44, 44, 80, 86, 0, 12, 1, M_FRAME);
            }
        }
        if(r.cell[c] & C_COLLAR)
            for(int k = 0; k < 3; k++)
                for(int i = 0; i < 4; i++) {
                    int a = (k + 1) % 3, b = (k + 2) % 3;
                    V3 lo, hi;
                    lo[k] = o[k]; hi[k] = o[k] + CELL;
                    lo[a] = o[a] + (i & 1 ? CELL - 8 : 0); hi[a] = lo[a] + 8;
                    lo[b] = o[b] + (i & 2 ? CELL - 8 : 0); hi[b] = lo[b] + 8;
                    box(lo, hi, 1, M_IRON);
                }
    }
    for(const Extra &e : L.boxes) {
        static const char *names[] = { "wall", "brass", "lamp", "glow", "frame", "iron", "letter", "grass" };
        int m = -1;
        for(int i = 0; i < M_COUNT; i++) if(e.mat == names[i]) m = i;
        if(m < 0) die("no material " + e.mat);
        box({ e.lo[0], e.lo[1], e.lo[2] }, { e.hi[0], e.hi[1], e.hi[2] }, 1, m);
    }
    for(int k = 0; k < 3; k++) {
        std::set<int> s;
        for(const Box &b : ops) { s.insert(b.lo[k]); s.insert(b.hi[k]); }
        for(int v = 0; v <= r.n[k] * CELL; v += 32) s.insert(v);            // (finer, for the light)
        X[k].assign(s.begin(), s.end());
        N[k] = (int)X[k].size() - 1;
    }
    solid.assign((size_t)N[0] * N[1] * N[2], 1);
    mat.assign(solid.size(), 0);
    for(const Box &b : ops) {
        int i0[3], i1[3];
        for(int k = 0; k < 3; k++) {
            i0[k] = int(std::lower_bound(X[k].begin(), X[k].end(), b.lo[k]) - X[k].begin());
            i1[k] = int(std::lower_bound(X[k].begin(), X[k].end(), b.hi[k]) - X[k].begin());
        }
        for(int z = i0[2]; z < i1[2]; z++) for(int y = i0[1]; y < i1[1]; y++) for(int x = i0[0]; x < i1[0]; x++) {
            solid[vox(x, y, z)] = (uint8_t)b.solid;
            mat[vox(x, y, z)] = (uint8_t)b.mat;
        }
    }
}

// what covers the solid voxel q where it faces the open voxel p, the way n (from q to p)
static int cellof(const int p[3]) {
    const room &r = L.f.r;
    int c[3];
    for(int k = 0; k < 3; k++) {
        int m = (X[k][p[k]] + X[k][p[k] + 1]) / 2;
        if(m < 0 || m >= r.n[k] * CELL) return -1;
        c[k] = m / CELL;
    }
    return c[0] + r.n[0] * (c[1] + r.n[1] * c[2]);
}
static std::string cover(const int p[3], const int q[3], int n) {
    const room &r = L.f.r;
    switch(mat[vox(q)]) {
        case M_BRASS: { int c = cellof(p), i = cellof(q); return c == i && r.face[n ^ 1][c] != F_BRASS ? "brassedge" : c != i || c < 0 ? "brass" : "brass"; }
        case M_LAMP: return "lamp";
        case M_GLOW: return "glow";
        case M_FRAME: return "frame";
        case M_IRON: return "iron";
        case M_LETTER: return n == ZP ? "lettertop" : "letter";
        case M_GRASS: return "grass";
    }
    int c = cellof(p);
    if(c >= 0 && r.face[n ^ 1][c] == F_SKY && cellof(q) < 0) return "sky1";
    std::string s = cellof(q) < 0 ? "w" : "p";             // the room's own walls, or something standing in it
    s += char('0' + n);
    return s;
}

// ---- the light: rays through the grid ----
struct Patch { double e, lit, next, albedo; double area; F3 mid; int n; bool lamp; };
static std::vector<int> patchof[6];                        // by the open voxel and the way from it to the wall
static std::vector<Patch> patches;

static void unit(int d, double v[3]) { v[0] = v[1] = v[2] = 0; v[d >> 1] = d & 1 ? -1 : 1; }

static int trace(const double o[3], const double d[3], double *where = nullptr) {  // the patch met, or -1
    int p[3], st[3];
    double t[3], now = 0;
    for(int k = 0; k < 3; k++) {
        p[k] = int(std::upper_bound(X[k].begin(), X[k].end(), o[k]) - X[k].begin()) - 1;
        if(p[k] < 0 || p[k] >= N[k]) return -1;
        st[k] = d[k] > 0 ? 1 : -1;
        t[k] = fabs(d[k]) < 1e-12 ? 1e30 : (X[k][p[k] + (d[k] > 0)] - o[k]) / d[k];
    }
    if(solid[vox(p)]) return -1;
    for(;;) {
        int k = t[0] < t[1] ? (t[0] < t[2] ? 0 : 2) : (t[1] < t[2] ? 1 : 2);
        int q[3] = { p[0], p[1], p[2] };
        now = t[k];
        q[k] += st[k];
        if(q[k] < 0 || q[k] >= N[k]) return -1;
        if(solid[vox(q)]) { if(where) *where = now; return patchof[k * 2 + (st[k] < 0)][vox(p)]; }
        p[k] = q[k];
        t[k] = (X[k][p[k] + (d[k] > 0)] - o[k]) / d[k];
    }
}

static std::vector<F3> dirs;                               // a cosine-weighted spread about +z
static double gather(const double o[3], int n, int count) {        // the light come from other walls and the sky
    int k = n >> 1, a = (k + 1) % 3, b = (k + 2) % 3;
    double sum = 0;
    for(int i = 0; i < count; i++) {
        const F3 &w = dirs[i * (dirs.size() / count)];
        double d[3];
        d[k] = n & 1 ? -w.v[2] : w.v[2];
        d[a] = w.v[0];
        d[b] = w.v[1];
        int h = trace(o, d);
        if(h >= 0) sum += patches[h].lit * patches[h].albedo + (patches[h].lamp ? 0 : patches[h].e);
    }
    return sum / count;
}
static double direct(const double o[3], int n) {                   // the light straight from the lamps
    double nn[3], sum = 0;
    static std::vector<int> lamps;
    if(lamps.empty()) for(size_t i = 0; i < patches.size(); i++) if(patches[i].lamp) lamps.push_back((int)i);
    unit(n, nn);
    for(int i : lamps) {
        const Patch &p = patches[i];
        double side = sqrt(p.area), pn[3];
        int k = p.n >> 1, a = (k + 1) % 3, b = (k + 2) % 3;
        unit(p.n, pn);
        for(int j = 0; j < 9; j++) {
            double t[3] = { p.mid.v[0], p.mid.v[1], p.mid.v[2] }, d[3], len = 0, c1 = 0, c2 = 0;
            t[a] += side * ((j % 3) - 1) / 3.2;
            t[b] += side * ((j / 3) - 1) / 3.2;
            for(int m = 0; m < 3; m++) { d[m] = t[m] - o[m]; len += d[m] * d[m]; }
            if(len < 1) continue;                                   // (a lamp does not light itself)
            len = sqrt(len);
            for(int m = 0; m < 3; m++) { d[m] /= len; c1 += d[m] * nn[m]; c2 -= d[m] * pn[m]; }
            if(c1 <= 0 || c2 <= 0) continue;
            double seen;
            if(trace(o, d, &seen) < 0 || seen < len - 2) continue;
            sum += p.e * c1 * c2 * p.area / 9 / (3.14159265 * (len * len + 200));
        }
    }
    return sum;
}

static double exposure = 1;
static void lights() {
    for(int i = 0; i < 1024; i++) {                                 // (a spiral: even over the disc, raised to the half ball)
        double rr = sqrt((i + 0.5) / 1024), an = i * 2.399963229728653;
        dirs.push_back({ { rr * cos(an), rr * sin(an), sqrt(1 - rr * rr) } });
    }
    std::vector<F3> spread(dirs);                                   // (each 4th, 8th... of them is still spread over the disc)
    for(size_t i = 0; i < dirs.size(); i++) dirs[i] = spread[(i * 619) % 1024];
    for(int d = 0; d < 6; d++) patchof[d].assign(solid.size(), -1);
    for(int z = 0; z < N[2]; z++) for(int y = 0; y < N[1]; y++) for(int x = 0; x < N[0]; x++) {
        int p[3] = { x, y, z };
        if(solid[vox(p)]) continue;
        for(int d = 0; d < 6; d++) {
            int q[3] = { x, y, z }, k = d >> 1, a = (k + 1) % 3, b = (k + 2) % 3;
            q[k] += d & 1 ? -1 : 1;
            if(q[k] < 0 || q[k] >= N[k] || !solid[vox(q)]) continue;
            Patch t;
            std::string s = cover(p, q, d ^ 1);
            memset(&t, 0, sizeof t);
            t.n = d ^ 1;
            t.area = double(X[a][p[a] + 1] - X[a][p[a]]) * (X[b][p[b] + 1] - X[b][p[b]]);
            for(int m = 0; m < 3; m++) t.mid.v[m] = (X[m][p[m]] + X[m][p[m] + 1]) / 2.0;
            t.mid.v[k] = X[k][p[k] + !(d & 1)] + (d & 1 ? 0.5 : -0.5);
            t.lamp = s == "lamp" || s == "glow";
            t.e = s == "lamp" ? 60 : s == "glow" ? 14 : s == "sky1" ? (L.title ? 2.2 : 0.8) : 0;
            t.albedo = s == "sky1" ? 0 : s == "iron" ? 0.2 : 0.55;
            patchof[d][vox(p)] = (int)patches.size();
            patches.push_back(t);
        }
    }
    std::vector<double> first(patches.size());
    for(size_t i = 0; i < patches.size(); i++) patches[i].lit = first[i] = direct(patches[i].mid.v, patches[i].n);
    for(int bounce = 0; bounce < 3; bounce++) {
        for(Patch &p : patches) p.next = gather(p.mid.v, p.n, 128);
        for(size_t i = 0; i < patches.size(); i++) patches[i].lit = first[i] + patches[i].next;
    }
    std::vector<std::pair<double, double>> all;                     // the exposure: seven tenths of the walls at or under it
    double area = 0, sum = 0;
    for(const Patch &p : patches) if(!p.lamp && p.albedo > 0) { all.push_back({ p.lit, p.area }); area += p.area; }
    std::sort(all.begin(), all.end());
    for(auto &a : all) { sum += a.second; if(sum >= area * 0.7) { exposure = 1 / std::max(a.first, 1e-6); break; } }
}
static int luxel(const double o[3], int n) {
    double e = 0.05 + (direct(o, n) + gather(o, n, 512)) * exposure;   // 1: as bright as most walls are
    double v = 235 * (1 - exp(-1.05 * pow(e, 0.85)));
    return std::clamp(int(v + 0.5), 0, 255);
}

// ---- the BSP ----
#pragma pack(push, 1)
struct DPlane { float n[3], dist; int32_t type; };
struct DNode { int32_t plane; int16_t kid[2], lo[3], hi[3]; uint16_t face, faces; };
struct DClip { int32_t plane; int16_t kid[2]; };
struct DInfo { float v[2][4]; int32_t tex, flags; };
struct DEdge { uint16_t v[2]; };
struct DFace { int16_t plane, side; int32_t edge; int16_t edges, info; uint8_t style[4]; int32_t light; };
struct DLeaf { int32_t contents, vis; int16_t lo[3], hi[3]; uint16_t mark, marks; uint8_t amb[4]; };
struct DModel { float lo[3], hi[3], org[3]; int32_t head[4], leafs, face, faces; };
#pragma pack(pop)
struct Face { int node, plane, side, n; int lo[3], hi[3]; int tex; int model, style; bool lit; };   // its rectangle, in units

static std::vector<DPlane> planes;
static std::vector<DNode> nodes;
static std::vector<DLeaf> leafs;
static std::vector<Face> faces;
static std::vector<DInfo> infos;
static std::map<std::pair<int, int>, int> planeno;
static int plane(int k, int dist) {
    auto it = planeno.find({ k, dist });
    if(it != planeno.end()) return it->second;
    DPlane p = { { 0, 0, 0 }, (float)dist, k };
    p.n[k] = 1;
    planes.push_back(p);
    return planeno[{ k, dist }] = (int)planes.size() - 1;
}

static int build(const int lo[3], const int hi[3]) {               // the voxels lo to hi: a node, or -(leaf + 1)
    int first = solid[vox(lo)], bk = -1, bp = 0;
    double best = -1e30;
    bool same = true;
    for(int z = lo[2]; z < hi[2] && same; z++) for(int y = lo[1]; y < hi[1] && same; y++) for(int x = lo[0]; x < hi[0]; x++)
        if(solid[vox(x, y, z)] != first) { same = false; break; }
    if(same) {
        if(first) return -1;
        DLeaf l;
        memset(&l, 0, sizeof l);
        l.contents = -1;
        l.vis = -1;
        for(int k = 0; k < 3; k++) { l.lo[k] = (int16_t)X[k][lo[k]]; l.hi[k] = (int16_t)X[k][hi[k]]; }
        leafs.push_back(l);
        return -(int)leafs.size();
    }
    for(int k = 0; k < 3; k++) {
        int a = (k + 1) % 3, b = (k + 2) % 3;
        for(int p = lo[k] + 1; p < hi[k]; p++) {                    // for each plane: the wall on it, less what it would cut
            double on = 0, cut = 0;
            int i[3], j[3];
            i[k] = p - 1; j[k] = p;
            for(int u = lo[a]; u < hi[a]; u++) for(int v = lo[b]; v < hi[b]; v++) {
                i[a] = j[a] = u; i[b] = j[b] = v;
                int s0 = solid[vox(i)], s1 = solid[vox(j)];
                if(s0 != s1) on += double(X[a][u + 1] - X[a][u]) * (X[b][v + 1] - X[b][v]);
                if(u + 1 < hi[a]) {
                    int i2[3] = { i[0], i[1], i[2] }, j2[3] = { j[0], j[1], j[2] };
                    i2[a]++; j2[a]++;
                    if(solid[vox(i2)] != s0 && solid[vox(j2)] != s1 && s0 == s1) cut += X[b][v + 1] - X[b][v];
                }
                if(v + 1 < hi[b]) {
                    int i2[3] = { i[0], i[1], i[2] }, j2[3] = { j[0], j[1], j[2] };
                    i2[b]++; j2[b]++;
                    if(solid[vox(i2)] != s0 && solid[vox(j2)] != s1 && s0 == s1) cut += X[a][u + 1] - X[a][u];
                }
            }
            if(on == 0) continue;
            double mid = fabs(X[k][p] - (X[k][lo[k]] + X[k][hi[k]]) / 2.0), score = on / 40 - cut * 1.5 - mid * 0.2;
            if(score > best) { best = score; bk = k; bp = p; }
        }
    }
    int me = (int)nodes.size(), k = bk, a = (k + 1) % 3, b = (k + 2) % 3, dist = X[k][bp], na = hi[a] - lo[a], nb = hi[b] - lo[b];
    DNode n;
    memset(&n, 0, sizeof n);
    n.plane = plane(k, dist);
    for(int m = 0; m < 3; m++) { n.lo[m] = (int16_t)X[m][lo[m]]; n.hi[m] = (int16_t)X[m][hi[m]]; }
    nodes.push_back(n);
    for(int side = 0; side < 2; side++) {                           // side 0: the wall faces +, side 1: it faces -
        std::vector<int> t(na * nb, -1);
        for(int u = 0; u < na; u++) for(int v = 0; v < nb; v++) {
            int p[3], q[3];
            p[a] = q[a] = lo[a] + u;
            p[b] = q[b] = lo[b] + v;
            p[k] = side ? bp - 1 : bp;
            q[k] = side ? bp : bp - 1;
            if(!solid[vox(p)] && solid[vox(q)]) t[u + v * na] = usetex(cover(p, q, k * 2 + side));
        }
        for(int v = 0; v < nb; v++) for(int u = 0; u < na; u++) {   // joined into rectangles, two cells across at most
            int tx = t[u + v * na], u1 = u, v1 = v;
            if(tx < 0) continue;
            auto fits = [&](int kk, int from, int to) { return X[kk][to] - X[kk][from] <= CELL * 2; };
            while(u1 < na && t[u1 + v * na] == tx && fits(a, lo[a] + u, lo[a] + u1 + 1)) u1++;
            for(v1 = v + 1; v1 < nb && fits(b, lo[b] + v, lo[b] + v1 + 1); v1++) {
                bool all = true;
                for(int i = u; i < u1; i++) if(t[i + v1 * na] != tx) all = false;
                if(!all) break;
            }
            for(int j = v; j < v1; j++) for(int i = u; i < u1; i++) t[i + j * na] = -1;
            Face f;
            f.node = me; f.plane = n.plane; f.side = side; f.n = k * 2 + side; f.tex = tx; f.model = 0; f.style = 0; f.lit = true;
            f.lo[k] = f.hi[k] = dist;
            f.lo[a] = X[a][lo[a] + u]; f.hi[a] = X[a][lo[a] + u1];
            f.lo[b] = X[b][lo[b] + v]; f.hi[b] = X[b][lo[b] + v1];
            faces.push_back(f);
        }
    }
    int m[3] = { hi[0], hi[1], hi[2] }, w[3] = { lo[0], lo[1], lo[2] };
    m[k] = bp; w[k] = bp;
    int front = build(w, hi), back = build(lo, m);
    nodes[me].kid[0] = (int16_t)front;
    nodes[me].kid[1] = (int16_t)back;
    return me;
}

// a box that moves: its own model, its middle at 0
static std::vector<DModel> models;
static int spareleaf;
static int mover(int half, int depth, int axis, const char *tex, int style, bool lit) {
    DModel m;
    int no = (int)models.size(), head = (int)nodes.size(), h[3] = { half, half, half };
    memset(&m, 0, sizeof m);
    if(axis >= 0) h[axis] = depth;
    for(int k = 0; k < 3; k++) { m.lo[k] = (float)-h[k]; m.hi[k] = (float)h[k]; }
    m.head[0] = head;
    for(int d = 0; d < 6; d++) {
        DNode n;
        int k = d >> 1, dist = d & 1 ? -h[k] : h[k], me = (int)nodes.size();
        memset(&n, 0, sizeof n);
        n.plane = plane(k, dist);
        for(int i = 0; i < 3; i++) { n.lo[i] = (int16_t)-h[i]; n.hi[i] = (int16_t)h[i]; }
        n.kid[d & 1] = (int16_t)-(spareleaf + 1);
        n.kid[!(d & 1)] = (int16_t)(d < 5 ? me + 1 : -1);
        nodes.push_back(n);
        Face f;
        f.node = me; f.plane = n.plane; f.side = d & 1; f.n = d; f.tex = usetex(tex); f.model = no; f.style = style + (style ? d : 0); f.lit = lit;
        for(int i = 0; i < 3; i++) { f.lo[i] = -h[i]; f.hi[i] = h[i]; }
        f.lo[k] = f.hi[k] = dist;
        faces.push_back(f);
    }
    models.push_back(m);
    return no;
}

static int info(int n, int tex, int model) {
    DInfo t;
    int k = n >> 1, flags = !strncmp(alltex[used[tex]].name, "sky", 3);
    memset(&t, 0, sizeof t);
    if(k == 2) { t.v[0][0] = 1; t.v[1][1] = -1; }
    else { t.v[0][k == 0 ? 1 : 0] = 1; t.v[1][2] = -1; }
    if(model) t.v[0][3] = t.v[1][3] = CELL / 2;
    t.tex = tex;
    t.flags = flags;
    for(size_t i = 0; i < infos.size(); i++) if(!memcmp(&infos[i], &t, sizeof t)) return (int)i;
    infos.push_back(t);
    return (int)infos.size() - 1;
}

template<class T> static void lump(std::vector<uint8_t> &out, int no, const std::vector<T> &v) {
    int32_t h[2] = { (int32_t)out.size(), (int32_t)(v.size() * sizeof(T)) };
    memcpy(&out[4 + no * 8], h, 8);
    const uint8_t *p = (const uint8_t *)v.data();
    out.insert(out.end(), p, p + h[1]);
    while(out.size() & 3) out.push_back(0);
}

int main(int argc, char **argv) {
    if(argc != 5) die("mapc TEXTURES IN.txt OUT.bsp OUT.lvl");
    if(FILE *f = fopen(argv[1], "rb")) {
        uint32_t n = 0;
        if(fread(&n, 4, 1, f) != 1) die("bad textures");
        for(uint32_t i = 0; i < n; i++) {
            Tex t;
            if(fread(t.name, 24, 1, f) != 1) die("bad textures");
            t.data.resize(t.w * t.h / 64 * 85);
            if(fread(t.data.data(), t.data.size(), 1, f) != 1) die("bad textures");
            alltex.push_back(t);
        }
        fclose(f);
    } else die("no textures");
    L = readlevel(argv[2]);
    room &r = L.f.r;
    if(!L.title) {                                                  // the room is as it will be found: the blocks at rest
        state s;
        rules_start(&r, &s);
        for(int i = 0; i < 60 && rules_tick(&r, &s) > 0; i++) {}
        for(int i = 0; i < r.nblock; i++) if((r.block[i] = s.block[i]) == NOWHERE) die(std::string(argv[2]) + ": a block starts in the sky");
        if(rules_enter(&r, &s, r.start) == 0 || !rules_stands(&r, &s, r.start)) die(std::string(argv[2]) + ": the start is not a place to stand");
        int across = rules_solve(&r, &s, nullptr, 0, nullptr, nullptr);
        rules_corners = 0;                                          // (the way kept needs no step across a corner)
        L.f.par = (int16_t)rules_solve(&r, &s, L.f.way, MAXWAY, nullptr, nullptr);
        if(across != L.f.par) die(std::string(argv[2]) + ": " + std::to_string(across) + " turns across a corner, " + std::to_string(L.f.par) + " without");
        if(L.f.par < 0 || L.f.par > MAXWAY) die(std::string(argv[2]) + ": no way out");
    }
    if(L.lamps) place(r);
    if(!L.title) {                                                  // the first sight of the room is down its longest way
        int best = 0, dir = r.start_dir;
        for(int i = 0; i < 6; i++) {
            int d = i == 0 ? r.start_dir : i - 1, run = 0;
            if(d >> 1 == r.start_g >> 1) continue;
            for(int c = r.start; (c = rules_next(&r, c, d)) >= 0 && !(r.cell[c] & (C_SOLID | C_GATE)) && std::find(r.block, r.block + r.nblock, c) == r.block + r.nblock; run++) {}
            if(run > best) { best = run; dir = d; }
        }
        r.start_dir = (uint8_t)dir;
    }
    shape();
    lights();
    leafs.push_back(DLeaf{ -2, -1 });
    int lo[3] = { 0, 0, 0 };
    models.push_back(DModel());
    memset(&models[0], 0, sizeof(DModel));
    build(lo, N);
    int worldleafs = (int)leafs.size() - 1;
    for(int k = 0; k < 3; k++) { models[0].lo[k] = (float)X[k][0]; models[0].hi[k] = (float)X[k][N[k]]; }
    models[0].leafs = worldleafs;
    // what moves
    DLeaf spare;
    memset(&spare, 0, sizeof spare);
    spare.contents = -1; spare.vis = -1;
    spareleaf = (int)leafs.size();
    leafs.push_back(spare);
    auto put = [&](int type, int index, int dir, int letter, int cell, int model) {
        if(L.f.nthing >= MAXTHING) die("too many things");
        thing &t = L.f.things[L.f.nthing++];
        t.type = (uint8_t)type; t.index = (uint8_t)index; t.dir = (uint8_t)dir; t.letter = (uint8_t)letter; t.cell = (uint16_t)cell; t.model = (uint16_t)model;
    };
    for(int i = 0; i < r.nblock; i++)
        put(T_BLOCK, i, 0, 0, r.block[i], mover(47, 0, -1, r.kind[i] == B_STONE ? "stone" : "cork", 1 + i * 6, true));
    int cells = r.n[0] * r.n[1] * r.n[2];
    for(int c = 0; c < cells; c++) {
        if(r.cell[c] & C_GATE) {
            char t[16];
            snprintf(t, sizeof t, "+0gate%c", 'a' + C_LETTER(r.cell[c]));
            put(T_GATE, 0, r.slide[c], C_LETTER(r.cell[c]), c, mover(47, 0, -1, t, 0, true));
            t[1] = 'a';
            usetex(t);
        }
        for(int d = 0; d < 6; d++)
            if(F_ISPAD(r.face[d][c])) {
                char t[16];
                snprintf(t, sizeof t, "+0pad%c", 'a' + r.face[d][c] - F_PADA);
                put(T_PAD, 0, d, r.face[d][c] - F_PADA, c, mover(34, 6, d >> 1, t, 0, true));
                t[1] = 'a';
                usetex(t);
            }
    }
    // the light on a block in each cell
    if(!L.title)
        for(int c = 0; c < cells; c++) {
            if(r.cell[c] & C_SOLID) continue;
            for(int d = 0; d < 6; d++) {
                double o[3] = { (c % r.n[0] + 0.5) * CELL, (c / r.n[0] % r.n[1] + 0.5) * CELL, (c / (r.n[0] * r.n[1]) + 0.5) * CELL };
                o[d >> 1] += d & 1 ? -44 : 44;
                o[((d >> 1) + 1) % 3] += 0.37;                       // (off the grid's own planes)
                o[((d >> 1) + 2) % 3] += 0.41;
                L.f.light[c][d] = (uint8_t)luxel(o, d);
            }
        }

    // the faces by node, each node's together, each model's together
    std::stable_sort(faces.begin(), faces.end(), [](const Face &x, const Face &y) { return x.node < y.node; });
    for(size_t i = 0; i < faces.size(); i++) {
        DNode &n = nodes[faces[i].node];
        DModel &m = models[faces[i].model];
        if(n.faces++ == 0) n.face = (uint16_t)i;
        if(m.faces++ == 0) m.face = (int32_t)i;
    }
    // the corners, with those of other faces that lie along an edge (or the edges would not meet to the pixel)
    std::map<std::array<int, 4>, std::set<int>> lines;              // model, axis, and the other two places: what is along it
    auto linekey = [](int model, int axis, const V3 &p) { return std::array<int, 4>{ model * 3 + axis, p[(axis + 1) % 3], p[(axis + 2) % 3], 0 }; };
    auto corners = [](const Face &f) {
        int k = f.n >> 1, a = (k + 1) % 3, b = (k + 2) % 3;
        std::vector<V3> v(4);
        for(int i = 0; i < 4; i++) {                                // clockwise, seen from the front
            int hiA = i == 1 || i == 2, hiB = i >= 2, j = f.n & 1 ? i : 3 - i;
            v[j][k] = f.lo[k];
            v[j][a] = hiA ? f.hi[a] : f.lo[a];
            v[j][b] = hiB ? f.hi[b] : f.lo[b];
        }
        return v;
    };
    for(const Face &f : faces) for(const V3 &p : corners(f)) for(int k = 0; k < 3; k++) lines[linekey(f.model, k, p)].insert(p[k]);
    std::vector<std::array<float, 3>> verts;
    std::map<std::array<int, 4>, int> vertno;
    std::vector<DEdge> edges(1);
    std::map<std::pair<int, int>, int> edgeno;
    std::vector<int32_t> surfedges;
    std::vector<uint8_t> light;
    std::vector<DFace> dfaces;
    auto vert = [&](int model, const V3 &p) {
        std::array<int, 4> key = { model, p[0], p[1], p[2] };
        auto it = vertno.find(key);
        if(it != vertno.end()) return it->second;
        verts.push_back({ (float)p[0], (float)p[1], (float)p[2] });
        return vertno[key] = (int)verts.size() - 1;
    };
    edges[0] = { { 0, 0 } };
    for(const Face &f : faces) {
        DFace d;
        std::vector<V3> v = corners(f), all;
        memset(&d, 0, sizeof d);
        d.plane = (int16_t)f.plane;
        d.side = (int16_t)f.side;
        d.edge = (int32_t)surfedges.size();
        for(int i = 0; i < 4; i++) {
            V3 p = v[i], q = v[(i + 1) & 3];
            int k = p[0] != q[0] ? 0 : p[1] != q[1] ? 1 : 2;
            std::vector<int> mid;
            for(int x : lines[linekey(f.model, k, p)]) if(x > std::min(p[k], q[k]) && x < std::max(p[k], q[k])) mid.push_back(x);
            if(p[k] > q[k]) std::reverse(mid.begin(), mid.end());
            all.push_back(p);
            for(int x : mid) { V3 t = p; t[k] = x; all.push_back(t); }
        }
        for(size_t i = 0; i < all.size(); i++) {
            int a = vert(f.model, all[i]), b = vert(f.model, all[(i + 1) % all.size()]);
            auto it = edgeno.find({ b, a });
            if(it != edgeno.end() && it->second > 0) { surfedges.push_back(-it->second); it->second = 0; }  // (each edge twice at most)
            else { edges.push_back({ { (uint16_t)a, (uint16_t)b } }); edgeno[{ a, b }] = (int)edges.size() - 1; surfedges.push_back((int)edges.size() - 1); }
        }
        d.edges = (int16_t)all.size();
        d.info = (int16_t)info(f.n, f.tex, f.model);
        d.style[0] = (uint8_t)f.style;
        d.style[1] = d.style[2] = d.style[3] = 255;
        d.light = -1;
        if(infos[d.info].flags) d.style[0] = 255;
        else {
            const DInfo &t = infos[d.info];
            int mn[2], n[2], ax[2];
            for(int j = 0; j < 2; j++) {
                double lo = 1e9, hi = -1e9;
                for(int k = 0; k < 3; k++) if(t.v[j][k] != 0) ax[j] = k;
                for(const V3 &p : v) { double s = p[ax[j]] * t.v[j][ax[j]] + t.v[j][3]; lo = std::min(lo, s); hi = std::max(hi, s); }
                mn[j] = (int)floor(lo / 16);
                n[j] = (int)ceil(hi / 16) - mn[j] + 1;
                if((n[j] - 1) * 16 > 256) die("a face is too big");
            }
            d.light = (int32_t)light.size();
            for(int y = 0; y < n[1]; y++) for(int x = 0; x < n[0]; x++) {
                double o[3];
                int k = f.n >> 1, st[2] = { x, y }, val;
                o[k] = f.lo[k] + (f.n & 1 ? -1 : 1);
                for(int j = 0; j < 2; j++) {
                    double s = ((mn[j] + st[j]) * 16 - t.v[j][3]) / t.v[j][ax[j]];
                    o[ax[j]] = std::clamp(s, f.lo[ax[j]] + 1.03, f.hi[ax[j]] - 1.03);
                }
                if(f.model == 0) val = luxel(o, f.n);
                else {                                              // what moves: darker to its edges; a block's light is its style's
                    double ex = std::min({ x, y, n[0] - 1 - x, n[1] - 1 - y }) == 0 ? 0.72 : 1;
                    const thing *th = nullptr;
                    for(int i = 0; i < L.f.nthing; i++) if(L.f.things[i].model == f.model) th = &L.f.things[i];
                    val = th->type == T_BLOCK ? int(255 * ex) : int(std::max<int>(L.f.light[th->cell][f.n], 40) * ex);
                }
                light.push_back((uint8_t)val);
            }
            while(light.size() & 3) light.push_back(0);
        }
        dfaces.push_back(d);
    }
    // what each leaf touches
    std::vector<uint16_t> marks;
    for(int i = 1; i <= worldleafs; i++) {
        DLeaf &l = leafs[i];
        l.mark = (uint16_t)marks.size();
        for(size_t j = 0; j < faces.size(); j++) {
            const Face &f = faces[j];
            int k = f.n >> 1, a = (k + 1) % 3, b = (k + 2) % 3;
            if(f.model || (f.n & 1 ? l.hi[k] : l.lo[k]) != f.lo[k]) continue;
            if(f.hi[a] <= l.lo[a] || f.lo[a] >= l.hi[a] || f.hi[b] <= l.lo[b] || f.lo[b] >= l.hi[b]) continue;
            marks.push_back((uint16_t)j);
        }
        l.marks = (uint16_t)(marks.size() - l.mark);
    }
    if(verts.size() > 65000 || marks.size() > 65000 || nodes.size() > 32000) die("too big a map");
    // the file
    std::vector<uint8_t> out(4 + 15 * 8), texlump;
    int32_t version = 29, ntex = (int32_t)used.size();
    memcpy(&out[0], &version, 4);
    texlump.resize(4 + used.size() * 4);
    memcpy(&texlump[0], &ntex, 4);
    for(size_t i = 0; i < used.size(); i++) {
        const Tex &t = alltex[used[i]];
        int32_t at = (int32_t)texlump.size();
        uint32_t h[6] = { t.w, t.h, 40, 40 + t.w * t.h, 40 + t.w * t.h * 5 / 4, 40 + t.w * t.h * 21 / 16 };
        memcpy(&texlump[4 + i * 4], &at, 4);
        texlump.insert(texlump.end(), t.name, t.name + 16);
        texlump.insert(texlump.end(), (uint8_t *)h, (uint8_t *)(h + 6));
        texlump.insert(texlump.end(), t.data.begin(), t.data.end());
        while(texlump.size() & 3) texlump.push_back(0);
    }
    std::vector<char> ents = { '{', '}', '\n', 0 };
    std::vector<uint8_t> vis;
    std::vector<DClip> clips(1);
    clips[0].plane = 0; clips[0].kid[0] = -1; clips[0].kid[1] = -2;
    lump(out, 0, ents); lump(out, 1, planes); lump(out, 2, texlump); lump(out, 3, verts); lump(out, 4, vis); lump(out, 5, nodes);
    lump(out, 6, infos); lump(out, 7, dfaces); lump(out, 8, light); lump(out, 9, clips); lump(out, 10, leafs); lump(out, 11, marks);
    lump(out, 12, edges); lump(out, 13, surfedges); lump(out, 14, models);
    FILE *f = fopen(argv[3], "wb"), *g = fopen(argv[4], "wb");
    if(!f || !g || fwrite(out.data(), out.size(), 1, f) != 1 || fwrite(&L.f, sizeof L.f, 1, g) != 1) die("cannot write");
    fclose(f);
    fclose(g);
    printf("%-26s %2d turns, %4d faces, %4d leaves, %3d KB\n", L.f.title, L.f.par, (int)faces.size(), worldleafs, (int)out.size() / 1024);
    return 0;
}
