/* Original block-world landscape renderer for the Home background.
 * Every texture is generated here from noise; no game assets are used.
 * Build: gcc -O3 -march=native -ffast-math -fopenmp scripts/home-background.c -o voxel -lm
 * Run:   ./voxel 2560 1333 3 out.ppm -.07 .95   (then convert to webp, quality 88) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NX 320
#define NY 100
#define NZ 360
#define WATER_Y 14
#define T 16
enum { AIR, GRASS, DIRT, STONE, SAND, PATH, LOG, LEAF, LEAF2, PLANK, WALL, ROOF, COBBLE, BEAM, LAMP, SNOW, PINE,
       SHOJI, SHOJI_LOW, NOREN, RIDGE, LANTERN, VERMILION, BAMBOO,
       WATER, F_WHITE, F_YELLOW, F_BLUE, TUFT, NB };
static unsigned char w[NX][NY][NZ];
static int hgt[NX][NZ];
static float petals[NX][NZ]; /* how much blossom hangs over or near each column */
static float tex[NB][3][T][T][4]; /* block, face kind (0 top, 1 side, 2 bottom) */
typedef struct { float x, y, z; } V;

static unsigned hash(int x, int y, int z) {
  unsigned h = x * 374761393u + y * 668265263u + z * 2147483647u + 1274126177u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h = (h ^ (h >> 15)) * 2246822519u;
  return h ^ (h >> 16);
}
static float rnd(int x, int y, int z) { return (hash(x, y, z) & 0xffffff) / 16777216.f; }
static float sm(float t) { return t * t * (3 - 2 * t); }
static float noise(float x, float y, int s) {
  int i = floorf(x), j = floorf(y);
  float u = sm(x - i), v = sm(y - j);
  return (rnd(i, j, s) * (1 - u) + rnd(i + 1, j, s) * u) * (1 - v) + (rnd(i, j + 1, s) * (1 - u) + rnd(i + 1, j + 1, s) * u) * v;
}
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float step01(float a, float b, float v) { return sm(clampf((v - a) / (b - a), 0, 1)); }
static int in(int x, int y, int z) { return x >= 0 && y >= 0 && z >= 0 && x < NX && y < NY && z < NZ; }
static void set(int x, int y, int z, int b) { if (in(x, y, z)) w[x][y][z] = b; }
static int get(int x, int y, int z) { return in(x, y, z) ? w[x][y][z] : AIR; }

/* ---------- textures ---------- */
static void px(int b, int f, int u, int v, int hex, float m, float a) {
  tex[b][f][v][u][0] = clampf(((hex >> 16) & 255) / 255.f * m, 0, 1);
  tex[b][f][v][u][1] = clampf(((hex >> 8) & 255) / 255.f * m, 0, 1);
  tex[b][f][v][u][2] = clampf((hex & 255) / 255.f * m, 0, 1);
  tex[b][f][v][u][3] = a;
}
static int pick(const int *c, int n, float r) { int i = r * n; return c[i >= n ? n - 1 : i]; }
static void speckle(int b, const int *c, int n, int clump) {
  for (int f = 0; f < 3; f++) for (int v = 0; v < T; v++) for (int u = 0; u < T; u++) {
    float r = rnd(u / clump, v, b * 7 + f) * .6f + rnd(u, v / clump, b * 13 + f) * .4f;
    px(b, f, u, v, pick(c, n, clampf((r - .15f) / .7f, 0, .999f)), 1, 1);
  }
}
static void textures(void) {
  int grass[] = {0x649c45, 0x6fa84d, 0x79b355, 0x85be60}, dirt[] = {0x7d5637, 0x8b6241, 0x976d4a, 0xa67a55};
  int stone[] = {0x82878c, 0x8d9297, 0x979ca0, 0xa2a7ab}, sand[] = {0xe3d3a0, 0xeadbab, 0xf0e3b8};
  int path[] = {0xb59a69, 0xc0a674, 0xcab180, 0xd4bd8e}, leaf[] = {0xe88fb4, 0xf0a3c2, 0xf6b6cf, 0xfccbdd};
  int leaf2[] = {0xf3b3cb, 0xf8c5d8, 0xfcd6e4, 0xffe7ef}, pine[] = {0x3f8a4c, 0x4a9955, 0x57a760, 0x68b66d};
  int snow[] = {0xeaf3f8, 0xf4f9fc, 0xffffff}, cob[] = {0x7d8186, 0x92969a, 0xa6aaad};
  speckle(GRASS, grass, 4, 2); speckle(DIRT, dirt, 4, 2); speckle(STONE, stone, 4, 4); speckle(SAND, sand, 3, 2);
  speckle(PATH, path, 4, 3); speckle(LEAF, leaf, 4, 2); speckle(LEAF2, leaf2, 4, 2); speckle(PINE, pine, 4, 2);
  speckle(SNOW, snow, 3, 3); speckle(COBBLE, cob, 3, 4);
  for (int f = 0; f < 3; f++) for (int v = 0; v < T; v++) for (int u = 0; u < T; u++) {
    float r = rnd(u, v, 91 + f);
    if (f == 1) { /* grass and snow lips over dirt / stone */
      int lip = 3 + (rnd(u, 5, 77) * 3.2f);
      if (v >= lip) px(GRASS, f, u, v, pick(dirt, 4, r), 1, 1);
      else if (v == lip - 1) px(GRASS, f, u, v, grass[0], .86f, 1);
      if (v >= lip) px(SNOW, f, u, v, pick(stone, 4, r), 1, 1);
      if (v >= 2) px(PATH, f, u, v, pick(dirt, 4, r), 1, 1);
    }
    if (f == 2) px(GRASS, f, u, v, pick(dirt, 4, r), 1, 1);
    for (int b = LEAF; b <= PINE; b++) if (b == LEAF || b == LEAF2 || b == PINE) if (rnd(u / 2, v / 2, 300 + f + b) < (b == PINE ? .13f : .07f)) tex[b][f][v][u][3] = 0;
    /* log: bark stripes, ringed ends */
    float ring = fmaxf(fabsf(u - 7.5f), fabsf(v - 7.5f));
    if (f == 1) px(LOG, f, u, v, (u * 5 + (int)(rnd(u, v / 5, 5) * 2)) % 4 == 0 ? 0x4a2f36 : 0x5f3f45, .94f + .14f * r, 1);
    else px(LOG, f, u, v, ring > 6.6f ? 0x5b4027 : ((int)ring % 2 ? 0xb58f5c : 0xc9a570), 1, 1);
    px(BEAM, f, u, v, u % 5 == 0 ? 0x4e3520 : 0x68482b, .95f + .12f * r, 1);
    /* boards: rows of 4 px */
    int seam = v % 4 == 3 || (u == (v / 4 * 7 + 3) % 16);
    px(PLANK, f, u, v, seam ? 0x96703f : 0xbd9257, .95f + .1f * rnd(u / 4, v, 8), 1);
    /* fired-clay roof tiles: rounded columns with a lip every few texels */
    px(ROOF, f, u, v, v % 8 == 7 ? 0x4b5379 : u % 4 == 0 ? 0x565f88 : u % 4 == 2 ? 0x8089b4 : 0x6b749f, .97f + .06f * rnd(u / 4, v / 8, 9), 1);
    px(RIDGE, f, u, v, v < 3 || v > 12 ? 0x4b5379 : (u + 2) % 8 < 2 ? 0xe9d9e6 : 0x7a83ae, 1, 1);
    /* paper screens: warm light behind a dark lattice */
    int lat = u < 2 || u > 13 || u == 7 || u == 8;
    px(SHOJI, f, u, v, lat || v < 2 || v == 8 ? 0x6b4638 : 0xfff3cf, 1, 1);
    px(SHOJI_LOW, f, u, v, lat || v == 0 || v > 14 || v == 9 ? 0x6b4638 : v > 9 ? 0xb07a58 : 0xffecbb, 1, 1);
    /* split curtain over the doorway, pink with a white blossom */
    int cu = abs(u - 8), cv = abs(v - 5);
    px(NOREN, f, u, v, v > 10 ? 0x4a2f36 : u == 4 || u == 12 ? 0xd9668f : (cu + cv <= 3 && cu != cv) || cu + cv == 0 ? 0xffffff : 0xee86a6, 1, 1);
    /* round paper lantern: corners cut away */
    float lx = fabsf(u - 7.5f), ly = fabsf(v - 7.5f);
    int round = lx * lx + ly * ly * .8f < 50;
    px(LANTERN, f, u, v, v < 2 || v > 13 ? 0x4a2f36 : v % 3 == 0 ? 0xe0506a : lx < 3 && ly < 3 ? 0xffe9a8 : 0xf4758c, 1, f != 1 || round || (v < 2 && lx < 4) ? 1 : 0);
    px(VERMILION, f, u, v, u % 5 == 0 ? 0xcf4a45 : 0xe35d52, .97f + .06f * r, 1);
    px(BAMBOO, f, u, v, v == 4 || v == 11 ? 0x8a6b3c : v % 6 == 0 ? 0x9db35a : 0xc3d27c, 1, f == 1 && (u % 4 != 3 || v == 4 || v == 11) && v > 1 + (u / 4 % 2) * 2 ? 1 : 0);
    px(WALL, f, u, v, 0xf1e6cd, .95f + .06f * rnd(u / 2, v / 2, 10), 1);
    int frame = u < 2 || v < 2 || u > 13 || v > 13;
    px(LAMP, f, u, v, frame ? 0x68482b : 0xffe08a, 1, 1);
    px(WATER, f, u, v, rnd(u / 5, v, 12) < .16f ? 0x8fd0f2 : 0x4a9fe0, .97f + .06f * r, 1);
  }
  /* plants: 16x16 sprites with see-through backgrounds */
  int petal[3] = {0xffffff, 0xf58fb8, 0xffc4da};
  for (int v = 0; v < T; v++) for (int u = 0; u < T; u++) {
    for (int k = 0; k < 3; k++) {
      int b = F_WHITE + k, dx = abs(u - 8), dy = abs(v - 6);
      if (dx + dy <= 3 && !(dx == 0 && dy == 3)) px(b, 0, u, v, (dx + dy <= 1) ? 0xffcf3f : petal[k], v > 6 ? .92f : 1, 1);
      else if (u == 8 && v > 8) px(b, 0, u, v, 0x3f8f35, 1, 1);
      else if (v > 11 && (u == 6 + (v == 12) || u == 10 - (v == 12))) px(b, 0, u, v, 0x55aa42, 1, 1);
    }
    int top = 5 + rnd(u, 3, 55) * 8;
    if (v >= top && u % 3 != 0) px(TUFT, 0, u, v, v < top + 2 ? 0x8bd45f : 0x5fae40, 1, 1);
  }
}

/* ---------- world ---------- */
#define CX 160
static float road(float z) { return CX + 9 * sinf((z - 30) * .035f) * step01(40, 110, z); }
static void tree(int x, int z, int kind) {
  int y = hgt[x][z] + 1, h = 4 + hash(x, 1, z) % 3;
  int lf = kind == 1 ? LEAF2 : LEAF;
  if (kind == 2) {
    h = 8 + hash(x, 2, z) % 4;
    for (int i = 0; i < h; i++) set(x, y + i, z, LOG);
    for (int i = 2; i <= h + 1; i++) {
      int r = i > h - 1 ? (i > h ? 0 : 1) : 1 + ((h - i) % 3 != 0) + (i < h / 2 && (h - i) % 3 == 1);
      for (int a = -r; a <= r; a++) for (int c = -r; c <= r; c++)
        if (abs(a) + abs(c) <= r + (r > 2) && get(x + a, y + i, z + c) == AIR) set(x + a, y + i, z + c, PINE);
    }
    return;
  }
  /* cherry: a wide rounded crown with blossom trailing off its rim */
  int big = rnd(x, 60, z) < .6f, R = big ? 4 : 3;
  h += big;
  for (int i = 0; i < h; i++) set(x, y + i, z, LOG);
  for (int a = -R; a <= R; a++) for (int c = -R; c <= R; c++) {
    float d = sqrtf(a * a + c * c) + .5f * rnd(x + a, 61, z + c);
    if (d > R + .45f) continue;
    int up = d < R * .45f ? 3 : d < R * .8f ? 2 : 1, down = d > R - 1 ? (int)(rnd(x + a, 62, z + c) * 3.2f) : 0;
    for (int i = -down; i < up; i++) if (get(x + a, y + h - 1 + i, z + c) == AIR) set(x + a, y + h - 1 + i, z + c, lf);
  }
}
static void fallen_petals(void) {
  static unsigned char over[NX][NZ];
  for (int x = 0; x < NX; x++) for (int z = 0; z < NZ; z++)
    for (int y = hgt[x][z] + 2; y < hgt[x][z] + 14 && y < NY; y++) if (w[x][y][z] == LEAF || w[x][y][z] == LEAF2) over[x][z] = 1;
  for (int x = 0; x < NX; x++) for (int z = 0; z < NZ; z++) {
    float best = 0;
    for (int a = -5; a <= 5; a++) for (int c = -5; c <= 5; c++)
      if (x + a >= 0 && x + a < NX && z + c >= 0 && z + c < NZ && over[x + a][z + c]) best = fmaxf(best, 1 - sqrtf(a * a + c * c) / 6);
    petals[x][z] = best;
  }
}
/* Sweeping tile roof over the box x0..x1, z0..z1: wide eaves, upturned corners, a ridge along the longer side.
 * Returns the first free height above it; skirt stops after two courses so another storey can sit on top. */
static int tiled_roof(int x0, int x1, int z0, int z1, int y, int skirt) {
  for (int lvl = 0;; lvl++) {
    int out = 2 - lvl, a = x0 - out, b = x1 + out, c = z0 - out, d = z1 + out;
    for (int x = a; x <= b; x++) for (int z = c; z <= d; z++) set(x, y + lvl, z, ROOF);
    if (lvl == 0) /* flick the four corners up */
      for (int q = 0; q < 4; q++) set(q & 1 ? b : a, y + 1, q & 2 ? d : c, RIDGE);
    if (skirt && lvl == 1) return y + 2;
    if (b - a < 2 || d - c < 2) {
      int top = y + lvl + 1, along = b - a >= d - c, xm = (a + b) / 2, zm = (c + d) / 2;
      if (along) for (int x = a; x <= b; x++) set(x, top, zm, RIDGE);
      else for (int z = c; z <= d; z++) set(xm, top, z, RIDGE);
      return top + 1;
    }
  }
}
/* One storey: dark timber posts, white plaster, paper screens. */
static void storey(int x0, int x1, int z0, int z1, int y, int h, int door) {
  for (int k = 0; k < h; k++) for (int x = x0; x <= x1; x++) for (int z = z0; z <= z1; z++) {
    int ex = x == x0 || x == x1, ez = z == z0 || z == z1;
    if (!ex && !ez) { set(x, y + k, z, AIR); continue; }
    int i = ez ? abs(x - (x0 + x1) / 2) : abs(z - (z0 + z1) / 2), b = WALL;
    if ((ex && ez) || k == h - 1) b = BEAM;
    else if ((i <= 1 || i == 3) && k < 2) b = k == 0 ? SHOJI_LOW : SHOJI;
    if (door && z == z0 && i == 0 && k == 2) b = NOREN;
    set(x, y + k, z, b);
  }
}
/* Japanese-style house on a stone base, with a porch, hanging lanterns and a bamboo fence. */
static void house(int x0, int z0, int wx, int wz, int two) {
  int y0 = 0, x1 = x0 + wx - 1, z1 = z0 + wz - 1, mid = (x0 + x1) / 2;
  for (int x = x0; x <= x1; x++) for (int z = z0; z <= z1; z++) if (hgt[x][z] > y0) y0 = hgt[x][z];
  for (int x = x0 - 3; x <= x1 + 3; x++) for (int z = z0 - 4; z <= z1 + 3; z++) {
    for (int y = hgt[x][z] + 1; y < NY; y++) set(x, y, z, AIR);
    if (x >= x0 - 1 && x <= x1 + 1 && z >= z0 - 2 && z <= z1 + 1) for (int y = hgt[x][z]; y <= y0; y++) set(x, y, z, y == y0 ? PLANK : COBBLE);
  }
  storey(x0, x1, z0, z1, y0 + 1, 4, 1);
  for (int k = 1; k <= 4; k++) { set(x0 - 1, y0 + k, z0 - 2, BEAM); set(x1 + 1, y0 + k, z0 - 2, BEAM); }
  set(x0 + 1, y0 + 4, z0 - 2, LANTERN); set(x1 - 1, y0 + 4, z0 - 2, LANTERN);
  int y = tiled_roof(x0, x1, z0, z1, y0 + 5, two);
  if (two) { storey(x0 + 2, x1 - 2, z0 + 2, z1 - 2, y, 3, 0); tiled_roof(x0 + 2, x1 - 2, z0 + 2, z1 - 2, y + 3, 0); }
  for (int x = x0 - 2; x <= x1 + 2; x++) if (abs(x - mid) > 1) set(x, hgt[x][z0 - 5] + 1, z0 - 5, BAMBOO);
  for (int z = z0 - 6; z < z0 - 2; z++) { set(mid, hgt[mid][z] + 1, z, AIR); set(mid, hgt[mid][z], z, PATH); }
}
/* Slim red pagoda: the same storey and roof, smaller toward the top. */
static void pagoda(int x, int z) {
  int y0 = 0;
  for (int a = -5; a <= 5; a++) for (int c = -5; c <= 5; c++) if (hgt[x + a][z + c] > y0) y0 = hgt[x + a][z + c];
  for (int a = -6; a <= 6; a++) for (int c = -6; c <= 6; c++) for (int y = hgt[x + a][z + c] + 1; y < NY; y++) set(x + a, y, z + c, abs(a) < 6 && abs(c) < 6 && y <= y0 ? COBBLE : AIR);
  int y = y0 + 1;
  for (int k = 0; k < 5; k++) {
    int r = 4 - k / 2;
    storey(x - r, x + r, z - r, z + r, y, 3, 0);
    for (int h = 0; h < 3; h++) for (int q = 0; q < 4; q++) set(x + (q & 1 ? r : -r), y + h, z + (q & 2 ? r : -r), VERMILION);
    for (int e = -r; e <= r; e++) { set(x + e, y + 2, z - r, VERMILION); set(x - r, y + 2, z + e, VERMILION); set(x + r, y + 2, z + e, VERMILION); }
    y = tiled_roof(x - r, x + r, z - r, z + r, y + 3, k < 4);
  }
  for (int h = 0; h < 4; h++) set(x, y + h, z, h == 3 ? LAMP : VERMILION);
}
static void world(void) {
  for (int x = 0; x < NX; x++) for (int z = 0; z < NZ; z++) {
    float side = fabsf(x - road(z)), zz = z;
    float valley = step01(8, 95 + zz * .12f, side);
    float h = 17 + 2.2f * noise(x * .06f, z * .06f, 1);
    h += valley * (13 + 10 * noise(x * .028f, z * .028f, 2));
    h += step01(170, 330, zz) * (20 + 50 * powf(noise(x * .02f, z * .02f, 3), 1.2f)) * (.25f + .75f * step01(4, 110, fabsf(x - CX - 6)));
    h += 2.5f * noise(x * .11f, z * .11f, 4) * valley;
    /* lake in the middle distance */
    float lx = (x - 168) / 46.f, lz = (z - 112) / 25.f, l = lx * lx + lz * lz + .35f * (noise(x * .09f, z * .09f, 6) - .5f);
    if (l < 1.7f) h = h * step01(.9f, 1.7f, l) + (WATER_Y - 3) * (1 - step01(.9f, 1.7f, l));
    int H = clampf(h, 3, NY - 14);
    hgt[x][z] = H;
    for (int y = 0; y <= H; y++) {
      int b = y < H - 3 ? STONE : DIRT;
      if (y == H) b = H <= WATER_Y + 1 && l < 1.8f ? SAND : GRASS;
      if (H > 58 && y > H - 5) b = y == H && H > 64 ? SNOW : STONE;
      w[x][y][z] = b;
    }
    for (int y = H + 1; y <= WATER_Y; y++) w[x][y][z] = WATER;
  }
  /* path from the viewer to the lake shore */
  for (int z = 0; z < 92; z++) for (int x = 0; x < NX; x++) {
    float d = fabsf(x - road(z));
    if (d < 2.6f + .8f * rnd(x, 9, z) && w[x][hgt[x][z]][z] == GRASS) w[x][hgt[x][z]][z] = PATH;
  }
  int hs[][5] = {{114, 60, 11, 9, 1}, {131, 84, 9, 7, 0}, {195, 68, 11, 9, 1}, {181, 156, 11, 8, 0}, {96, 98, 11, 8, 0}, {222, 102, 11, 8, 0}, {146, 156, 9, 7, 0}};
  int nh = sizeof hs / sizeof *hs;
  for (int x = 4; x < NX - 4; x++) for (int z = 14; z < NZ - 4; z++) {
    int H = hgt[x][z], b = w[x][H][z];
    if (b != GRASS) continue;
    float side = fabsf(x - road(z));
    int skip = abs(x - 212) < 9 && z > 118 && z < 151;
    for (int i = 0; i < nh; i++) if (x > hs[i][0] - 5 && x < hs[i][0] + hs[i][2] + 4 && z > hs[i][1] - 16 && z < hs[i][1] + hs[i][3] + 4) skip = 1;
    float dens = .004f + .022f * step01(.45f, .8f, noise(x * .05f, z * .05f, 20)) * step01(8, 40, side);
    if (z > 170) dens = H > 56 ? .003f : .013f;
    if (z < 40 && side < 24) dens = 0;
    if (!skip && side > 6 && rnd(x, 40, z) < dens) { tree(x, z, z > 150 && rnd(x, 41, z) < .45f ? 2 : rnd(x, 42, z) < .4f); continue; }
    if (w[x][H + 1][z] != AIR || z > 150) continue;
    float f = rnd(x, 50, z), patch = noise(x * .15f, z * .15f, 51);
    if (f < .05f + .2f * (patch > .6f)) w[x][H + 1][z] = f < .02f || patch > .6f ? F_WHITE + (int)(noise(x * .08f, z * .08f, 52) * 2.99f) : TUFT;
    else if (f < .15f) w[x][H + 1][z] = TUFT;
  }
  for (int i = 0; i < nh; i++) house(hs[i][0], hs[i][1], hs[i][2], hs[i][3], hs[i][4]);
  pagoda(212, 142);
  /* framing trees up close */
  tree(133, 32, 0); tree(188, 38, 1); tree(196, 47, 0);
  for (int z = 41; z < 90; z += 15) { /* stone lanterns beside the path */
    int x = road(z) + (z % 2 ? 5 : -5), H = hgt[x][z];
    set(x, H + 1, z, COBBLE); set(x, H + 2, z, LAMP); set(x, H + 3, z, RIDGE);
  }
}

/* ---------- ray casting ---------- */
typedef struct { float t, u, v; int b, f, x, y, z, nx, ny, nz; float c[3]; } Hit;
static int plant(V o, V d, int x, int y, int z, int b, float *best, float c[3]) {
  int ok = 0;
  for (int k = 0; k < 2; k++) {
    float n = k ? d.x + d.z : d.x - d.z;
    if (fabsf(n) < 1e-6f) continue;
    float t = k ? (x + z + 1 - o.x - o.z) / n : (x - z - o.x + o.z) / n;
    float px_ = o.x + d.x * t - x, py = o.y + d.y * t - y, pz = o.z + d.z * t - z;
    if (t < 0 || t > *best || px_ < 0 || px_ >= 1 || py < 0 || py >= 1 || pz < 0 || pz >= 1) continue;
    float *q = tex[b][0][15 - (int)(py * T)][(int)(px_ * T)];
    if (q[3] < .5f) continue;
    *best = t; memcpy(c, q, 12); ok = 1;
  }
  return ok;
}
static int trace(V o, V d, float tmax, Hit *h, int water) {
  float dd[3] = {d.x, d.y, d.z}, oo[3] = {o.x, o.y, o.z}, tm[3], td[3], t = 0;
  int p[3], s[3], ax = 1;
  /* jump to the world box */
  float lo = 0, hi = tmax, size[3] = {NX, NY, NZ};
  for (int i = 0; i < 3; i++) {
    float a = (0 - oo[i]) / dd[i], b = (size[i] - oo[i]) / dd[i];
    if (a > b) { float q = a; a = b; b = q; }
    if (a > lo) { lo = a; ax = i; }
    if (b < hi) hi = b;
  }
  if (lo >= hi) return 0;
  t = lo;
  for (int i = 0; i < 3; i++) {
    p[i] = clampf(floorf(oo[i] + dd[i] * (lo + 1e-4f)), 0, size[i] - 1);
    s[i] = dd[i] > 0 ? 1 : -1;
    td[i] = fabsf(1 / dd[i]);
    tm[i] = (p[i] + (dd[i] > 0) - oo[i]) / dd[i];
  }
  while (t < hi) {
    if (p[0] < 0 || p[1] < 0 || p[2] < 0 || p[0] >= NX || p[1] >= NY || p[2] >= NZ) return 0;
    int b = w[p[0]][p[1]][p[2]];
    if (b && !(b == WATER && !water)) {
      if (b >= F_WHITE) {
        float best = 1e9f;
        if (plant(o, d, p[0], p[1], p[2], b, &best, h->c)) {
          h->t = best; h->b = b; h->f = 0; h->x = p[0]; h->y = p[1]; h->z = p[2]; h->nx = h->nz = 0; h->ny = 1;
          return 1;
        }
      } else {
        float q[3] = {o.x + d.x * t - p[0], o.y + d.y * t - p[1], o.z + d.z * t - p[2]}, u, v;
        int f = ax == 1 ? (s[1] < 0 ? 0 : 2) : 1;
        if (ax == 1) { u = q[0]; v = q[2]; } else { u = ax == 0 ? q[2] : q[0]; v = 1 - q[1]; }
        float *c = tex[b][f][(int)clampf(v * T, 0, 15)][(int)clampf(u * T, 0, 15)];
        if (c[3] > .5f) {
          h->t = t; h->u = u; h->v = v; h->b = b; h->f = f; h->x = p[0]; h->y = p[1]; h->z = p[2];
          h->nx = ax == 0 ? -s[0] : 0; h->ny = ax == 1 ? -s[1] : 0; h->nz = ax == 2 ? -s[2] : 0;
          memcpy(h->c, c, 12);
          return 1;
        }
      }
    }
    ax = tm[0] < tm[1] ? (tm[0] < tm[2] ? 0 : 2) : (tm[1] < tm[2] ? 1 : 2);
    t = tm[ax]; tm[ax] += td[ax]; p[ax] += s[ax];
  }
  return 0;
}
static int solid(int x, int y, int z) { int b = get(x, y, z); return b && b < WATER; }
static float ao(Hit *h) { /* smooth corner darkening */
  if (h->b >= WATER) return 1;
  int n[3] = {h->nx, h->ny, h->nz}, a[3] = {0}, b[3] = {0};
  if (h->ny) { a[0] = 1; b[2] = 1; } else if (h->nx) { a[2] = 1; b[1] = -1; } else { a[0] = 1; b[1] = -1; }
  float s = 0;
  for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
    int A = i ? 1 : -1, B = j ? 1 : -1, bx = h->x + n[0], by = h->y + n[1], bz = h->z + n[2];
    int e = solid(bx + a[0] * A, by + a[1] * A, bz + a[2] * A), f = solid(bx + b[0] * B, by + b[1] * B, bz + b[2] * B);
    int c = solid(bx + a[0] * A + b[0] * B, by + a[1] * A + b[1] * B, bz + a[2] * A + b[2] * B);
    float k = 1 - .15f * (e && f ? 3 : e + f + c);
    s += k * (i ? h->u : 1 - h->u) * (j ? h->v : 1 - h->v);
  }
  return s;
}
static const V SUN = {-.46f, .74f, -.49f};
#define CLOUD_Y 124
#define CELL 13
static int cloudy(int i, int k) {
  float n = noise(i * .3f + 40, k * .42f, 70) * .7f + noise(i * .8f, k * .8f, 71) * .3f;
  return n > .605f;
}
static void sky(V d, float c[3]) {
  float k = powf(clampf(d.y * 1.75f, 0, 1), .62f);
  float hor[3] = {.80f, .925f, .995f}, zen[3] = {.27f, .60f, .93f};
  for (int i = 0; i < 3; i++) c[i] = hor[i] * (1 - k) + zen[i] * k;
}
static void clouds(V o, V d, float c[3]) { /* flat slabs of big square cells */
  if (d.y < .012f) return;
  float t0 = (CLOUD_Y - o.y) / d.y, t1 = (CLOUD_Y + 5 - o.y) / d.y;
  float x = o.x + d.x * t0, z = o.z + d.z * t0;
  float fade = clampf(1 - (t0 - 500) / 900, 0, 1);
  if (fade <= 0) return;
  int i = floorf(x / CELL), k = floorf(z / CELL), hit = cloudy(i, k);
  float shade = .945f;
  if (!hit) {
    for (int s = 1; s <= 24 && !hit; s++) {
      float t = t0 + (t1 - t0) * s / 24;
      int a = floorf((o.x + d.x * t) / CELL), b = floorf((o.z + d.z * t) / CELL);
      if (cloudy(a, b)) { hit = 1; shade = 1; }
    }
  }
  if (!hit) return;
  float col[3] = {shade, shade + .012f, 1};
  for (int q = 0; q < 3; q++) c[q] = c[q] * (1 - .93f * fade) + clampf(col[q], 0, 1) * .93f * fade;
}
static void shade(V o, V d, float c[3], int depth) {
  Hit h;
  float s[3];
  sky(d, s);
  if (!trace(o, d, 2000, &h, 1)) { clouds(o, d, s); memcpy(c, s, 12); return; }
  V p = {o.x + d.x * h.t + h.nx * .002f, o.y + d.y * h.t + h.ny * .002f, o.z + d.z * h.t + h.nz * .002f};
  float face = h.b >= F_WHITE ? .96f : h.ny > 0 ? 1 : h.ny < 0 ? .5f : h.nx ? .80f : .70f;
  Hit q;
  int lit = h.nx * SUN.x + h.ny * SUN.y + h.nz * SUN.z > 0 && !trace(p, SUN, 160, &q, 0);
  float l = face * ao(&h), day = lit ? 1.06f : .70f;
  float r[3] = {h.c[0] * l * (lit ? day * 1.02f : day * .92f), h.c[1] * l * day, h.c[2] * l * (lit ? day * .96f : day * 1.1f)};
  if (h.b == LEAF || h.b == LEAF2) { /* light glows through blossom, so its shade stays pink */
    float g = .42f + .58f * l * (lit ? 1.08f : .80f);
    r[0] = h.c[0] * fminf(g * 1.05f, 1.06f); r[1] = h.c[1] * g; r[2] = h.c[2] * g * 1.01f;
  }
  /* a little natural variation so big fields are not flat */
  if (h.b == GRASS && h.f == 0) { float n = .93f + .14f * noise(h.x * .12f, h.z * .12f, 80); for (int i = 0; i < 3; i++) r[i] *= n; }
  if ((h.b == GRASS || h.b == PATH) && h.f == 0) { /* fallen petals: thick under the trees, drifting in patches elsewhere */
    float wx = h.x + h.u, wz = h.z + h.v;
    float den = .20f + .55f * step01(.36f, .64f, noise(wx * .16f, wz * .16f, 95)) + .85f * petals[h.x][h.z];
    if (h.b == PATH) den *= .55f;
    /* each petal is a small L or bar of texels inside a 4x4-texel cell */
    int tu = h.x * T + (int)(h.u * T), tv = h.z * T + (int)(h.v * T), cu = tu >> 2, cv = tv >> 2, a = tu & 3, b = tv & 3;
    unsigned q = hash(cu, 96, cv);
    int fu = q & 1, fv = (q >> 1) & 1;
    if (fu) a = 3 - a;
    if (fv) b = 3 - b;
    int on = (q >> 2) % 3 == 0 ? (a < 3 && b < 2) : (q >> 2) % 3 == 1 ? (a < 2 && b < 3) : (a < 3 && b < 3 && !(a == 2 && b == 2));
    if (on && rnd(cu, 97, cv) < den) {
      static const float P[3][3] = {{.96f, .52f, .70f}, {.99f, .63f, .78f}, {1, .77f, .87f}};
      const float *p3 = P[(q >> 6) % 3];
      float k = (lit ? 1.f : .74f) * (a == 0 && b == 0 ? .93f : 1);
      for (int m = 0; m < 3; m++) r[m] = p3[m] * k;
    }
  }
  if ((h.b == GRASS || h.b == PATH) && h.f == 0) { /* whole fallen blossoms, in drifts */
    float wx = h.x + h.u, wz = h.z + h.v;
    float den = .04f + .62f * step01(.50f, .70f, noise(wx * .2f + 30, wz * .2f, 98)) + .45f * petals[h.x][h.z];
    if (h.b == PATH) den *= .4f;
    int tu = h.x * T + (int)(h.u * T), tv = h.z * T + (int)(h.v * T), cu = tu >> 3, cv = tv >> 3;
    unsigned q = hash(cu, 99, cv);
    int a = (tu & 7) - (q & 1), b = (tv & 7) - ((q >> 1) & 1);
    if (a >= 0 && b >= 0 && a < 7 && b < 7 && rnd(cu, 100, cv) < den) {
      int da = abs(a - 3), db = abs(b - 3), mid = da + db == 0;
      if (mid || (da + db <= 4 && da != db && da < 4 && db < 4) || (da == 1 && db == 1)) {
        static const float P[3][3] = {{.97f, .55f, .73f}, {.99f, .66f, .80f}, {1, .79f, .88f}};
        const float *p3 = P[(q >> 4) % 3];
        float k = (lit ? 1.f : .76f) * (da + db >= 3 ? 1.f : .94f);
        for (int m = 0; m < 3; m++) r[m] = mid ? (m == 2 ? .55f : m ? .88f : 1) * k : p3[m] * k;
      }
    }
  }
  if (h.b == WALL || h.b == ROOF || h.b == COBBLE || (h.b >= SHOJI && h.b <= BAMBOO)) { /* keep the houses bright, even in shade */
    float g = .50f + .50f * l * (lit ? 1.08f : .82f);
    for (int i = 0; i < 3; i++) r[i] = fminf(h.c[i] * g * (i == 0 ? 1.03f : 1.f), 1);
  }
  if (h.b == LAMP) memcpy(r, h.c, 12);
  if (h.b == WATER && depth < 1) {
    V rd = {d.x, fabsf(d.y), d.z};
    float m[3], f = .25f + .55f * powf(1 - fabsf(d.y), 4);
    shade(p, rd, m, depth + 1);
    for (int i = 0; i < 3; i++) r[i] = r[i] * (1 - f) + m[i] * f;
  }
  float hz[3] = {.74f, .89f, .97f}, fog = .62f * step01(90, 420, h.t);
  for (int i = 0; i < 3; i++) c[i] = clampf(r[i] * (1 - fog) + hz[i] * fog, 0, 1);
}

int main(int argc, char **argv) {
  int W = atoi(argv[1]), H = atoi(argv[2]), S = atoi(argv[3]);
  textures(); world(); fallen_petals();
  int cx = CX, cz = 8;
  V o = {cx + .5f, hgt[cx][cz] + 17.5f, cz + .5f};
  float pitch = -.035f, f = 1.0f; /* focal length relative to half the width */
  if (argc > 5) pitch = atof(argv[5]);
  if (argc > 6) f = atof(argv[6]);
  unsigned char *im = malloc(W * H * 3);
#pragma omp parallel for schedule(dynamic, 8)
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    float acc[3] = {0};
    for (int s = 0; s < S * S; s++) {
      float a = ((x + (s % S + .5f) / S) / W * 2 - 1), b = (1 - (y + (s / S + .5f) / S) / H * 2) * H / W;
      V d = {a + 1e-6f, b * cosf(pitch) + f * sinf(pitch) + 1e-6f, f * cosf(pitch) - b * sinf(pitch)};
      float n = 1 / sqrtf(d.x * d.x + d.y * d.y + d.z * d.z), c[3];
      d.x *= n; d.y *= n; d.z *= n;
      shade(o, d, c, 0);
      for (int i = 0; i < 3; i++) acc[i] += c[i];
    }
    for (int i = 0; i < 3; i++) im[(y * W + x) * 3 + i] = acc[i] / (S * S) * 255 + .5f;
  }
  FILE *fp = fopen(argv[4], "wb");
  fprintf(fp, "P6 %d %d 255\n", W, H);
  fwrite(im, 1, W * H * 3, fp);
  fclose(fp);
  return 0;
}
