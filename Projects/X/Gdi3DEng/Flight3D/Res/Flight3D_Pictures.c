/* =================================================================================================
   Title:   Flight3D_Pictures.c
   Purpose: Create the sky, the fields, the trees and the noise of Flight3D and the places of the
            trees (Trees.bin) in the current folder.
   Build:   cl /O2 /fp:fast /openmp Flight3D_Pictures.c gdiplus.lib ole32.lib
   Usage:   Flight3D_Pictures [sky] [field] [tree] [noise]      without a word: everything
   Notes:   Sky.jpg      half sphere, seen from below. A direction x y z (y = up) is at the place
                         x/(1 + y), z/(1 + y). The border is 6 degrees below the horizon.
            Field0..5.jpg  1280 x 1280 m each. Their borders are the same, so that each one fits beside
                         each other. Column = east, row = north.
            Trees.bin    the trees for each square of 320 x 320 m, 16 squares per field: BYTE count,
                         2 BYTEs unused, 255 x BYTE x, z (1/256 of the square), kind (0 = tree,
                         1 = group of leaf trees, 2 = group of fir trees, 3 = bush).
            TreeForm.png  8 shapes (columns) from 16 heights (rows: 0, 5.5 .. 82.5 degrees), 128 x 128
                         each: blue = normal vector to the right, green = up, red = brightness.
            TreeMask.png  the same, coverage.
            Detail.png   repeats: blue = fine structure, green = shadows of clouds, red = large spots.
            Waves.png    repeats: slope of the water, blue = to the east, green = to the north.
   ============================================================================================== */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float x, y, z; } V3;
static V3 v3(float x, float y, float z) { V3 r; r.x = x; r.y = y; r.z = z; return r; }
static V3 add(V3 a, V3 b, float k) { return v3(a.x + b.x*k, a.y + b.y*k, a.z + b.z*k); }
static float dot(V3 a, V3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static V3 unit(V3 a) { float l = 1/sqrtf(dot(a, a) + 1e-20f); return v3(a.x*l, a.y*l, a.z*l); }
static float clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float mix(float a, float b, float t) { return a + (b - a)*t; }
static float smooth(float a, float b, float v) { v = clamp((v - a)/(b - a), 0, 1); return v*v*(3 - 2*v); }
static const float PI = 3.14159265f;
static V3 SUN;                                           /* The same as in Flight3D_Land.inc */

/* ---- Pictures: GDI+ --------------------------------------------------------------------------- */
int __stdcall GdiplusStartup(ULONG_PTR*, void*, void*);
int __stdcall GdipCreateBitmapFromScan0(int, int, int, int, BYTE*, void**);
int __stdcall GdipSaveImageToFile(void*, const WCHAR*, const CLSID*, const void*);
int __stdcall GdipDisposeImage(void*);
static void save(const char *name, int w, int h, BYTE *bgr, int quality)
{
  static const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
  static const CLSID jpg = {0x557cf401, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
  static const GUID qual = {0x1d5be4b5, 0xfa4a, 0x452d, {0x9c, 0xdd, 0x5d, 0xb3, 0x51, 0x05, 0xe7, 0xeb}};
  struct { UINT n; struct { GUID g; ULONG count, type; void *value; } p; } par;
  void *bmp; WCHAR file[260]; int i, stride = (w*3 + 3) & ~3; BYTE *b = malloc(stride*h); ULONG q = quality;
  for (i = 0; i < h; i++) memcpy(b + i*stride, bgr + i*w*3, w*3);
  par.n = 1; par.p.g = qual; par.p.count = 1; par.p.type = 4; par.p.value = &q;
  MultiByteToWideChar(CP_ACP, 0, name, -1, file, 260);
  GdipCreateBitmapFromScan0(w, h, stride, 0x21808, b, &bmp);        /* 24 bit per pixel */
  i = GdipSaveImageToFile(bmp, file, quality ? &jpg : &png, quality ? &par : NULL);
  GdipDisposeImage(bmp); free(b); printf("%s %s\n", name, i ? "FAILED" : "");
}

/* ---- Noise ------------------------------------------------------------------------------------ */
static unsigned hash(int x, int y, int z, int s)
{
  unsigned h = x*374761393u + y*668265263u + z*2147483647u*3u + s*1274126177u;
  h = (h ^ (h >> 13))*1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
static float rnd(int x, int y, int z, int s) { return (hash(x, y, z, s) & 0xffffff)*(1/16777216.0f); }
static float noise3(float x, float y, float z, int s)
{
  int i = (int)floorf(x), j = (int)floorf(y), k = (int)floorf(z); float u = x - i, v = y - j, w = z - k, a[2]; int n;
  u = u*u*(3 - 2*u); v = v*v*(3 - 2*v); w = w*w*(3 - 2*w);
  for (n = 0; n < 2; n++)
    a[n] = mix(mix(rnd(i, j, k + n, s), rnd(i + 1, j, k + n, s), u), mix(rnd(i, j + 1, k + n, s), rnd(i + 1, j + 1, k + n, s), u), v);
  return mix(a[0], a[1], w);
}
static float tile2(float x, float y, int n, int s)       /* x, y = 0..1, n cells, repeats */
{
  int i, j, k, l; float u, v; x *= n; y *= n; i = (int)floorf(x); j = (int)floorf(y); u = x - i; v = y - j;
  u = u*u*(3 - 2*u); v = v*v*(3 - 2*v); i = ((i % n) + n) % n; j = ((j % n) + n) % n; k = (i + 1) % n; l = (j + 1) % n;
  return mix(mix(rnd(i, j, n, s), rnd(k, j, n, s), u), mix(rnd(i, l, n, s), rnd(k, l, n, s), u), v);
}
static float cloudy2(float x, float y, int n, int oct, int s)
{
  float a = 0.5f, r = 0, t = 0; while (oct--) { r += a*tile2(x, y, n, s++); t += a; a *= 0.5f; n *= 2; } return r/t;
}
static float cloudy3(V3 p, int oct, int s)
{
  float a = 0.5f, r = 0, t = 0;
  while (oct--) { r += a*noise3(p.x, p.y, p.z, s++); t += a; a *= 0.5f; p.x = p.x*2.03f + 17; p.y = p.y*2.03f + 5; p.z = p.z*2.03f + 9; } return r/t;
}

/* ---- Sky -------------------------------------------------------------------------------------- */
#define SKY 2048
#define BASE 1500.0f
#define TOP 3300.0f
static float cover(float x, float z)
{
  float c = cloudy3(v3(x/2700.0f + 31, 3, z/2700.0f + 7), 3, 11);
  return smooth(0.53f, 0.74f, c)*smooth(900, 3200, hypotf(x, z));
}
static float density(V3 p, int oct)
{
  float c = cover(p.x, p.z), h = (p.y - BASE)/(TOP - BASE), n, d, top;
  if (c <= 0.01f || h < 0 || h > 1) return 0;
  top = 0.22f + 0.78f*c;                                 /* Wide clouds are higher */
  d = c*1.25f*smooth(0, 0.05f, h)*(1 - smooth(0.35f*top, top, h));
  n = cloudy3(v3(p.x/480.0f, p.y/420.0f, p.z/480.0f), oct, 40);
  n = 1 - fabsf(2*n - 1)*0.25f - (1 - n)*1.25f;          /* Round at the outside */
  d = d + (n - 0.62f)*1.25f - 0.12f;
  return clamp(d, 0, 1)*0.030f;                          /* Per meter */
}
static void air(V3 d, float *c)                          /* Single scattering: Rayleigh and Mie */
{
  static const float R[3] = {33.1e-6f, 13.5e-6f, 5.8e-6f}; const float M = 6.0e-6f, Re = 6360e3f, Ra = 6420e3f;
  float mu = dot(d, SUN), pr = 0.0597f*(1 + mu*mu), g = 0.76f, pm = 0.1194f*((1 - g*g)*(1 + mu*mu))/((2 + g*g)*powf(1 + g*g - 2*g*mu, 1.5f));
  V3 o = v3(0, Re + 300, 0); float b = o.y*d.y, t = -b + sqrtf(b*b - o.y*o.y + Ra*Ra), hr = 0, hm = 0, sum[3] = {0}, sm[3] = {0}, R0[3]; int i, j, k, N = 40;
  for (i = 0; i < N; i++) {
    float u0 = (float)i/N, u1 = (float)(i + 1)/N, s0 = t*u0*u0, s1 = t*u1*u1, ds = s1 - s0, h, er, em, lr = 0, lm = 0, tl; V3 p = add(o, d, (s0 + s1)/2);
    h = sqrtf(dot(p, p)) - Re; if (h < 0) h = 0; er = expf(-h/8000)*ds; em = expf(-h/1200)*ds; hr += er; hm += em;
    b = dot(p, SUN); tl = -b + sqrtf(b*b - dot(p, p) + Ra*Ra);
    for (j = 0; j < 8; j++) { V3 q = add(p, SUN, tl*(j + 0.5f)/8); float e = sqrtf(dot(q, q)) - Re; lr += expf(-e/8000)*tl/8; lm += expf(-e/1200)*tl/8; }
    for (k = 0; k < 3; k++) { float a = expf(-(R[k]*(hr + lr) + 1.1f*M*(hm + lm))); sum[k] += a*er; sm[k] += a*em; }
  }
  { static const float T[3] = {1.10f, 0.94f, 0.96f}; for (k = 0; k < 3; k++) R0[k] = T[k]; }
  for (k = 0; k < 3; k++) c[k] = R0[k]*20*(sum[k]*R[k]*pr + sm[k]*M*pm*0.55f) + 0.012f;
}
static void sky(void)
{
  BYTE *pix = malloc(SKY*SKY*3); int y;
#pragma omp parallel for schedule(dynamic, 8)
  for (y = 0; y < SKY; y++) { int x; for (x = 0; x < SKY; x++) {
    float u = ((x + 0.5f)/SKY*2 - 1)*1.11f, v = ((y + 0.5f)/SKY*2 - 1)*1.11f, r2 = u*u + v*v, c[3], tr = 1, lit[3] = {0}, e, k1, far_ = 0; int k;
    V3 d = v3(2*u/(1 + r2), (1 - r2)/(1 + r2), 2*v/(1 + r2)), q = d; float mu;
    if (q.y < 0.012f) { q.y = 0.012f; } q = unit(q); air(q, c); mu = dot(d, SUN);
    /* Thin high clouds */
    if (d.y > 0.03f) {
      float t = 8500/(d.y + 0.03f), a = d.x*t/9000, b = d.z*t/9000, w = cloudy3(v3(a*0.7f, 1, b*0.7f), 3, 70), s;
      s = cloudy3(v3(a*0.8f + b*0.5f + w*1.6f, 7, (b*0.8f - a*0.5f)*3.6f + w*2.2f), 6, 80);
      s = smooth(0.47f, 0.86f, s)*smooth(0.42f, 0.66f, w)*0.62f*smooth(0.03f, 0.2f, d.y);
      for (k = 0; k < 3; k++) c[k] = mix(c[k], 0.78f + 0.25f*powf(clamp(mu, 0, 1), 8), s);
    }
    /* Clouds: light from the sun through the cloud, and from the sky */
    if (d.y > 0.018f) {
      float t0 = (BASE - 250)/d.y, t1 = (TOP - 250)/d.y, t, ds; int n, N; if (t1 > 75000) t1 = 75000;
      if (t0 < 70000) {
        ds = 45 + t0*0.0035f; N = (int)((t1 - t0)/ds) + 1; if (N > 260) { N = 260; ds = (t1 - t0)/N; }
        t = t0 + ds*rnd(x, y, 0, 5);
        for (n = 0; n < N && tr > 0.01f; n++, t += ds) {
          V3 p = add(v3(0, 250, 0), d, t); float s = density(p, t < 25000 ? 5 : 4), od = 0, a, pw, l, h, st = 60; int j; V3 q2 = p;
          if (s <= 0) continue;
          for (j = 0; j < 6; j++) { q2 = add(q2, SUN, st); od += density(q2, 3)*st; st *= 1.6f; }
          a = expf(-s*ds); h = clamp((p.y - BASE)/(TOP - BASE), 0, 1);
          pw = 1 - 0.55f*expf(-s*140);
          l = 0.72f*expf(-od*0.55f)*pw + 0.36f*expf(-od*0.10f); l *= 1.15f + 0.9f*powf(clamp(mu, 0, 1), 6);
          { float amb = 0.26f + 0.34f*h; float cc[3] = {l*0.90f + amb*1.16f, l*0.97f + amb*1.0f, l*1.0f + amb*0.90f};
            float fog = 1 - expf(-t/34000); for (k = 0; k < 3; k++) lit[k] += tr*(1 - a)*mix(cc[k]*1.45f, c[k]*1.04f, fog); }
          tr *= a;
        }
      }
    }
    for (k = 0; k < 3; k++) c[k] = c[k]*tr + lit[k];
    /* Mountains far behind the land, pale blue */
    e = asinf(d.y)*57.3f; k1 = atan2f(d.x, d.z);
    { int m; static const float D[3] = {0.90f, 0.82f, 0.72f}, H[3] = {2.3f, 1.55f, 0.75f};
      for (m = 0; m < 3; m++) { float f = 0, a = 1, s = 5.0f + 3*m; int o; float w = 0; V3 p = v3(cosf(k1), sinf(k1), (float)m*9);
        for (o = 0; o < 7; o++) { V3 pp = v3(p.x*s, p.y*s, p.z); float nn = noise3(pp.x + 50, pp.y + 50, pp.z, 90 + o); f += a*(o < 1 ? nn : 1 - fabsf(2*nn - 1)); w += a; a *= 0.52f; s *= 2.1f; }
        f = (f/w - 0.36f)*H[m]*2.1f; f *= smooth(-0.4f, 0.5f, cosf(k1*1 + 0.6f + m*0.5f))*0.8f + 0.2f;
        { float cov = clamp((f - e)*16 + 0.5f, 0, 1), snow = smooth(0.95f, 1.7f, e + 0.35f*noise3(k1*160, e*16, 3, 97))*(m == 0)*0.10f; float hz[3]; V3 dd = d; dd.y = 0.02f; air(unit(dd), hz);
          float B[3] = {0.40f, 0.27f, 0.20f}; for (k = 0; k < 3; k++) c[k] = mix(c[k], mix(B[k], hz[k], D[m] - 0.10f*smooth(0, 2, e)) + snow, cov); } } }
    (void)far_;
    for (k = 0; k < 3; k++) { float z = 1 - expf(-1.55f*c[k]); z = powf(z, 1/2.2f)*255 + rnd(x, y, k, 6) - 0.5f; pix[(y*SKY + x)*3 + k] = (BYTE)clamp(z, 0, 255); }
  } }
  save("Sky.jpg", SKY, SKY, pix, 90); free(pix);
}

/* ---- Fields ----------------------------------------------------------------------------------- */
enum { WHEAT, STUBBLE, MEADOW, PASTURE, CROP, EARTH, LIGHT, RAPE, WOOD, KINDS };
static const float COL[KINDS][3] = {{186, 164, 112}, {170, 152, 112}, {98, 116, 60}, {110, 121, 68}, {84, 103, 54}, {124, 103, 80}, {122, 133, 74}, {168, 158, 74}, {50, 58, 34}};
typedef struct { float x, y, angle, width, wood; int id; } CELL;
#define FS 1024
#define SUB 3
#define MPT 1.25f                                        /* Meters per texel */
static int kindof(CELL *c, int strip)
{
  static const int T[16] = {WHEAT, MEADOW, CROP, STUBBLE, LIGHT, PASTURE, WHEAT, MEADOW, EARTH, CROP, PASTURE, WHEAT, STUBBLE, LIGHT, MEADOW, CROP}; unsigned h;
  if (c->wood > 0.5f) return WOOD;
  h = hash(c->id, strip, 3, 200); if (h % 41 == 0) return RAPE; return T[(h >> 8) & 15];
}
static float gx(int id, int i, int s) { return rnd(id, i, 0, 300 + s); }
typedef struct { float x, y, r; int kind; } TREE;
static void field(int number, float woods, FILE *bin)
{
  CELL cell[80], all[720]; int n = 0, na = 0, i, j, k, y, tries = 0; float *rgb = calloc(FS*FS*3, 4), *shade = malloc(FS*FS*4); BYTE *pix = malloc(FS*FS*3);
  BYTE *kindmap = calloc(FS*FS, 1); float *edgemap = malloc(FS*FS*4); static TREE tree[60000]; int trees = 0;
  for (i = 0; i < 4; i++) for (k = 0; k < 4; k++) {       /* Along the borders: the same everywhere */
    int id = i*4 + k; float a = (i + 0.5f)/4 + (gx(id, 1, 0) - 0.5f)*0.10f, b = 0.05f + 0.07f*gx(id, 2, 0); CELL *c = &cell[n++];
    c->x = k == 0 || k == 1 ? a : k == 2 ? b : 1 - b; c->y = k == 0 ? b : k == 1 ? 1 - b : a; c->id = id; c->wood = gx(id, 5, 0) < 0.10f;
    c->angle = gx(id, 3, 0)*PI; c->width = 0.030f + 0.055f*gx(id, 4, 0);
  }
  while (n < 16 + 8 && tries < 4000) {
    CELL c; int ok = 1; tries++; c.id = 1000*(number + 1) + n; c.x = 0.22f + 0.56f*gx(c.id, tries, 1); c.y = 0.22f + 0.56f*gx(c.id, tries, 2);
    for (i = 0; i < n; i++) if (hypotf(c.x - cell[i].x, c.y - cell[i].y) < 0.15f) ok = 0;
    if (!ok) continue; c.wood = gx(c.id, 5, 0) < woods; c.angle = gx(c.id, 3, 0)*PI; c.width = 0.030f + 0.06f*gx(c.id, 4, 0); cell[n++] = c;
  }
  for (i = 0; i < n; i++) for (j = -1; j < 2; j++) for (k = -1; k < 2; k++) { all[na] = cell[i]; all[na].x += j; all[na].y += k; na++; }
#pragma omp parallel for schedule(dynamic, 8)
  for (y = 0; y < FS; y++) { int x; for (x = 0; x < FS; x++) { float s[3] = {0}, emin = 9; int sx, sy, q, main = 0;
    for (sy = 0; sy < SUB; sy++) for (sx = 0; sx < SUB; sx++) {
      float fx = (x + (sx + 0.5f)/SUB)/FS, fy = (y + (sy + 0.5f)/SUB)/FS, px, py, a = 9, b = 9, e, u, v, w, f, se; int ia = 0, ib = 0, kind, st, m; const float *c; float col[3]; CELL *C;
      px = fx + (cloudy2(fx, fy, 4, 3, 60) - 0.5f)*0.05f; py = fy + (cloudy2(fx, fy, 4, 3, 64) - 0.5f)*0.05f;
      for (m = 0; m < na; m++) { float d = (all[m].x - px)*(all[m].x - px) + (all[m].y - py)*(all[m].y - py); if (d < a) { b = a; ib = ia; a = d; ia = m; } else if (d < b) { b = d; ib = m; } }
      C = &all[ia]; e = (b - a)/(2*hypotf(C->x - all[ib].x, C->y - all[ib].y) + 1e-4f)*1280;        /* Meters to the border */
      u = (px - C->x)*cosf(C->angle) + (py - C->y)*sinf(C->angle); v = (py - C->y)*cosf(C->angle) - (px - C->x)*sinf(C->angle);
      w = u/C->width + 100; st = (int)floorf(w); se = (w - st)*C->width*1280; se = se < C->width*640 ? se : C->width*1280 - se;
      if (hash(C->id, 0, 9, 205) % 3 == 0) { float l = v/0.13f + 100 + 0.37f*(st & 1); st += 100*(int)floorf(l); }           /* Short fields */
      kind = kindof(C, st); c = COL[kind];
      f = 1 + (cloudy2(fx, fy, 6, 5, 61) - 0.5f)*0.50f + (rnd(C->id, st, 1, 206) - 0.5f)*0.20f;
      if (kind == WOOD) f *= 0.75f + 0.5f*tile2(fx, fy, 128, 62);
      else {
        float row = u*1280, t;
        f += (tile2(fx, fy, 256, 63) - 0.5f)*0.16f;
        if (kind != MEADOW && kind != PASTURE) { f += 0.05f*sinf(row*2.1f); t = fmodf(row + 3000, 18); if (t < 2.4f && t > 0) f -= 0.10f; if (se < 9) f -= 0.05f; }
        else f += (cloudy2(fx, fy, 24, 3, 67) - 0.5f)*0.30f;
      }
      for (q = 0; q < 3; q++) col[q] = c[q]*f;
      { float g = (cloudy2(fx, fy, 9, 4, 68) - 0.5f)*0.45f; col[0] *= 1 + g*0.6f; col[2] *= 1 - g*0.7f; }                  /* Dry and wet places */
      if (kind != WOOD && se < 1.1f) for (q = 0; q < 3; q++) col[q] = mix(col[q], COL[PASTURE][q]*0.85f, 0.75f);
      { int A = C->id < all[ib].id ? C->id : all[ib].id, B = C->id ^ all[ib].id, both = hash(A, B, 0, 207) % 10;
        if (both < 4) { if (e < 2.6f) { float r = 1 + 0.2f*(tile2(fx, fy, 200, 69) - 0.5f); col[0] = 134*r; col[1] = 130*r; col[2] = 120*r; } else if (e < 5) for (q = 0; q < 3; q++) col[q] = mix(COL[PASTURE][q], col[q], 0.3f); }
        else if (e < 4) for (q = 0; q < 3; q++) col[q] = mix(COL[MEADOW][q]*0.7f, col[q], 0.25f);
        if (sx == 1 && sy == 1) { main = kind + 1; if (kind != WOOD) { if (both >= 4 && both < 8 && e < 4.5f) main = 100; else if (both < 4 && e > 5 && e < 8 && hash(A, B, 1, 208) % 2) main = 101; } } }
      if (e < emin) emin = e; for (q = 0; q < 3; q++) s[q] += col[q];
    }
    for (q = 0; q < 3; q++) rgb[(y*FS + x)*3 + q] = s[q]/(SUB*SUB); kindmap[y*FS + x] = (BYTE)main; edgemap[y*FS + x] = emin; shade[y*FS + x] = 1; } }
  /* Trees: hedges, avenues, single trees, woods */
  for (i = 0; i < 3; i++) { int t; for (t = 0; t < 400000 && trees < 59000; t++) {
    float x = rnd(t, i, number, 400)*FS, z = rnd(t, i, number, 401)*FS, r, room; int m = kindmap[(int)z*FS + (int)x], kind, ok = 1; unsigned h = hash(t, i, 5, 402);
    int border = x < 120 || z < 120 || x > FS - 120 || z > FS - 120; if (border) { x = rnd(t, i, 0, 403)*FS; z = rnd(t, i, 0, 404)*FS; m = kindmap[(int)z*FS + (int)x]; }
    if (m == WOOD + 1) { if (i != 0) continue; kind = tile2(x/FS, z/FS, 7, 71) > 0.55f ? 2 : 1; r = 10.5f; room = 13.0f; }
    else if (m == 100) { if (i == 0) continue; kind = i == 1 ? 0 : 3; r = i == 1 ? 4.5f : 2.6f; room = i == 1 ? 10 : 6; if (tile2(x/FS, z/FS, 24, 72) < 0.36f) continue; }
    else if (m == 101) { if (i != 1) continue; kind = 0; r = 4.5f; room = 17; }
    else { if (i != 1 || h % 1500) continue; kind = 0; r = 5; room = 24; }
    for (j = trees - 1; j >= 0 && ok; j--) { float dx = fabsf(tree[j].x - x), dz = fabsf(tree[j].y - z); if (dx < 18 && dz < 18 && hypotf(dx, dz)*MPT < (tree[j].kind == 1 || tree[j].kind == 2 ? 13.0f : room)) ok = 0; }
    if (ok) { tree[trees].x = x; tree[trees].y = z; tree[trees].r = r; tree[trees++].kind = kind; } } }
  /* Trees and their shadows, seen from above */
  for (k = 0; k < 2; k++) for (i = 0; i < trees; i++) { TREE *t = &tree[i]; int big = t->kind == 1 || t->kind == 2, parts = big ? 7 : 1, p;
    for (p = 0; p < parts; p++) { float cx = t->x, cz = t->y, r = (big ? 4.6f : t->r)/MPT, b = 0.85f + 0.4f*rnd(i, p, 0, 410), hh = big ? 11.0f : t->r*2.0f; int X, Z;
      if (big) { cx += (rnd(i, p, 1, 411) - 0.5f)*11.2f; cz += (rnd(i, p, 2, 411) - 0.5f)*11.2f; }
      if (k == 0) { float sx = -SUN.x/SUN.y*hh/MPT, sz = -SUN.z/SUN.y*hh/MPT; for (Z = (int)(cz - 18); Z < cz + 18; Z++) for (X = (int)(cx - 18); X < cx + 18; X++) {
          float px = X + 0.5f - cx, pz = Z + 0.5f - cz, l = clamp((px*sx + pz*sz)/(sx*sx + sz*sz), 0, 0.9f), d = hypotf(px - l*sx, pz - l*sz); float *s = &shade[(Z & (FS - 1))*FS + (X & (FS - 1))]; float w = 1 - 0.58f*(1 - smooth(r*0.6f, r*1.25f, d)); if (w < *s) *s = w; } }
      else for (Z = (int)(cz - r - 1); Z < cz + r + 1; Z++) for (X = (int)(cx - r - 1); X < cx + r + 1; X++) {
          float px = (X + 0.5f - cx)/r, pz = (Z + 0.5f - cz)/r, d = hypotf(px, pz), a = 1 - smooth(0.75f, 1.15f, d), l, *c = &rgb[((Z & (FS - 1))*FS + (X & (FS - 1)))*3]; int q; static const float L[2][3] = {{78, 90, 48}, {56, 70, 42}};
          l = b*(0.42f + 0.75f*clamp(0.5f + 0.75f*(px*SUN.x + pz*SUN.z), 0, 1.1f)); if (a > 0) { float *s = &shade[(Z & (FS - 1))*FS + (X & (FS - 1))]; *s = mix(*s, 1, a); for (q = 0; q < 3; q++) c[q] = mix(c[q], L[t->kind == 2][q]*l, a); } } } }
  for (i = 0; i < FS*FS; i++) for (k = 0; k < 3; k++) { float s = shade[i], v = rgb[i*3 + 2 - k]*(k == 0 ? mix(1, s, 0.85f) : s); pix[i*3 + k] = (BYTE)clamp(v, 0, 255); }
  { char name[32]; sprintf(name, "Field%d.jpg", number); save(name, FS, FS, pix, 84); }
  for (k = 0; k < 16; k++) { BYTE out[768] = {0}; int c = 0, pass; for (pass = 0; pass < 2; pass++) for (i = 0; i < trees && c < 255; i++) { TREE *t = &tree[(int)(((__int64)i*7919) % trees)]; int big = t->kind != 3;
      if (big != (pass == 0) || ((int)t->y >> 8)*4 + ((int)t->x >> 8) != k) continue; c++; out[c*3] = (BYTE)(fmodf(t->x, 256)); out[c*3 + 1] = (BYTE)(fmodf(t->y, 256)); out[c*3 + 2] = (BYTE)t->kind; }
    out[0] = (BYTE)c; fwrite(out, 1, 768, bin); printf("%d ", c); } printf(" trees %d\n", trees);
  free(rgb); free(shade); free(pix); free(kindmap); free(edgemap);
}

/* ---- Trees ------------------------------------------------------------------------------------ */
#define TS 128
#define BIG 512
typedef struct { V3 p, n; float s, l; } LEAF;
static LEAF leaf[400000]; static int leaves; static unsigned seed;
static float rr(void) { seed = seed*214013 + 2531011; return ((seed >> 8) & 0xffff)/65536.0f; }
static V3 ball(void) { V3 p; do p = v3(rr()*2 - 1, rr()*2 - 1, rr()*2 - 1); while (dot(p, p) > 1); return p; }
static void put(V3 p, V3 n, float s, float l) { if (leaves < 400000) { leaf[leaves].p = p; leaf[leaves].n = unit(n); leaf[leaves].s = s; leaf[leaves++].l = l; } }
static void stem(V3 p, float h, float r) { int i; for (i = 0; i < 260; i++) { float t = rr(), a = rr()*2*PI; put(v3(p.x + r*(1 - t*0.6f)*cosf(a), p.y + t*h, p.z + r*(1 - t*0.6f)*sinf(a)), v3(cosf(a), 0, sinf(a)), r*0.6f, 0.45f); } }
/* Shapes in a cube: x, z = -1..1, y = 0..2 */
static void crown(V3 c, V3 size, int clumps, int count, float leafsize)
{
  int i, j; for (i = 0; i < clumps; i++) { V3 q = unit(ball()), o; float f = 0.45f + 0.42f*rr(), r = 0.17f + 0.20f*rr(), b = 0.86f + 0.28f*rr(); if (q.y < -0.5f) q.y *= 0.5f;
    o = v3(c.x + q.x*size.x*f, c.y + q.y*size.y*f, c.z + q.z*size.z*f);
    for (j = 0; j < count; j++) { V3 d = unit(ball()), n, w; float k = 0.72f + 0.34f*rr(); w = v3(d.x*r*size.x*1.05f, d.y*r*size.y*0.85f, d.z*r*size.z*1.05f);
      n = add(d, unit(v3((o.x + w.x - c.x)/size.x, (o.y + w.y - c.y)/size.y, (o.z + w.z - c.z)/size.z)), 1.0f); n = add(n, ball(), 0.55f);
      { float in = sqrtf(dot(v3((o.x + w.x - c.x)/size.x, (o.y + w.y - c.y)/size.y, (o.z + w.z - c.z)/size.z), v3((o.x + w.x - c.x)/size.x, (o.y + w.y - c.y)/size.y, (o.z + w.z - c.z)/size.z)));
        put(add(o, w, k), n, leafsize*(0.7f + 0.6f*rr()), b*(0.50f + 0.50f*smooth(0.35f, 1.0f, in))*(0.80f + 0.4f*rr())*(0.72f + 0.28f*smooth(-0.9f, 0.4f, d.y))); } } }
}
static void fir(V3 c, float h, float w, int rows)
{
  int i, j, k; stem(c, h*0.5f, 0.03f*h/2); for (i = 0; i < rows; i++) { float t = (i + 0.3f*rr())/rows, y = c.y + h*(0.10f + 0.90f*t), r = w*powf(1 - t, 0.85f)*(0.85f + 0.3f*rr()) + 0.01f; int arms = 9 + (int)(10*(1 - t)); float a0 = rr()*7;
    for (j = 0; j < arms; j++) { float a = a0 + 2*PI*(j + 0.6f*rr())/arms, b = 0.8f + 0.4f*rr(), l = r*(0.75f + 0.4f*rr()); for (k = 0; k < 34; k++) { float s = sqrtf(rr()), q = (rr() - 0.5f)*0.55f*(1.15f - s)*l + (rr() - 0.5f)*0.02f;
        V3 p = v3(c.x + cosf(a)*s*l - sinf(a)*q, y - s*l*0.38f - rr()*0.03f*h/2, c.z + sinf(a)*s*l + cosf(a)*q); put(p, add(v3(cosf(a)*0.8f, 0.55f, sinf(a)*0.8f), ball(), 0.45f), 0.013f*h/2 + 0.004f, b*(0.38f + 0.62f*s)*(0.8f + 0.4f*rr())); } } }
}
static void shape(int k)
{
  int i; leaves = 0; seed = 100 + k*77;
  if (k == 0) { stem(v3(0, 0, 0), 0.9f, 0.055f); crown(v3(0, 1.06f, 0), v3(0.93f, 0.90f, 0.93f), 90, 420, 0.019f); }
  if (k == 1) { stem(v3(0, 0, 0), 0.9f, 0.045f); crown(v3(0, 1.03f, 0), v3(0.66f, 0.95f, 0.66f), 80, 420, 0.018f); }
  if (k == 2) { stem(v3(0.05f, 0, 0), 0.8f, 0.06f); crown(v3(-0.22f, 0.85f, 0), v3(0.74f, 0.70f, 0.75f), 50, 420, 0.019f); crown(v3(0.28f, 1.22f, 0.1f), v3(0.66f, 0.74f, 0.62f), 45, 420, 0.019f); }
  if (k == 3) fir(v3(0, 0, 0), 1.98f, 0.52f, 30);
  if (k == 4) { crown(v3(-0.30f, 0.62f, 0), v3(0.66f, 0.62f, 0.6f), 22, 500, 0.026f); crown(v3(0.36f, 0.50f, 0.1f), v3(0.60f, 0.50f, 0.6f), 20, 500, 0.026f); }
  if (k == 5 || k == 6) for (i = 0; i < 8; i++) { float a = 2*PI*i/7, r = i == 7 ? 0 : 0.60f + 0.1f*rr(), h = 1.10f + 0.30f*rr(); V3 p = v3(r*cosf(a), 0, r*sinf(a)); if (k == 5) crown(v3(p.x, h - 0.62f, p.z), v3(0.40f, 0.66f, 0.40f), 34, 240, 0.017f); else crown(v3(p.x, h - 0.66f, p.z), v3(0.37f, 0.70f, 0.37f), 34, 240, 0.017f); }
  if (k == 7) for (i = 0; i < 9; i++) { float a = 2*PI*i/8, r = i == 8 ? 0 : 0.62f + 0.12f*rr(); fir(v3(r*cosf(a), 0, r*sinf(a)), 1.20f + 0.45f*rr(), 0.27f, 20); }
}
#define VIEWS 16                                         /* Heights of the camera: 0, 5.5, 11 .. 82.5 degrees */
static BYTE done[TS][TS], go[TS][TS];
static void treepics(void)
{
  BYTE *form = calloc(TS*8*TS*VIEWS*3, 1), *mask = calloc(TS*8*TS*VIEWS*3, 1); float *z = malloc(BIG*BIG*4), *n = malloc(BIG*BIG*16); int k, e, i, x, y;
  for (k = 0; k < 8; k++) { shape(k); for (e = 0; e < VIEWS; e++) { float a = e*5.5f/57.29578f, ca = cosf(a), sa = sinf(a);
      for (i = 0; i < BIG*BIG; i++) z[i] = -1e9f; memset(n, 0, BIG*BIG*16); memset(done, 0, sizeof done);
      for (i = 0; i < leaves; i++) { LEAF *l = &leaf[i]; V3 p = l->p; float sx = p.x, py = p.y - 1, sy = py*ca + p.z*sa, sz = -(p.z*ca - py*sa), r = l->s*BIG/2, cx = (sx*0.97f + 1)*BIG/2, cy = (1 - sy*0.97f)*BIG/2; /* Camera at -z, above */
        for (y = (int)(cy - r); y <= cy + r; y++) for (x = (int)(cx - r); x <= cx + r; x++) if (x >= 0 && y >= 0 && x < BIG && y < BIG && hypotf(x - cx, y - cy) <= r) { int q = y*BIG + x; if (sz > z[q]) { z[q] = sz; n[q*4] = l->n.x; n[q*4 + 1] = l->n.y*ca + l->n.z*sa; n[q*4 + 2] = l->l; n[q*4 + 3] = 1; } } }
      for (y = 0; y < TS; y++) for (x = 0; x < TS; x++) { float s[4] = {0}; int u, v, o = ((e*TS + y)*TS*8 + k*TS + x)*3; for (v = 0; v < 4; v++) for (u = 0; u < 4; u++) { float *q = &n[((y*4 + v)*BIG + x*4 + u)*4]; int m; for (m = 0; m < 3; m++) s[m] += q[m]*q[3]; s[3] += q[3]; }
        if (s[3] > 0) { form[o] = (BYTE)clamp(128 + 120*s[0]/s[3], 0, 255); form[o + 1] = (BYTE)clamp(128 + 120*s[1]/s[3], 0, 255); form[o + 2] = (BYTE)clamp(170*s[2]/s[3], 0, 255); done[y][x] = 1; mask[o] = mask[o + 1] = mask[o + 2] = (BYTE)clamp(s[3]*16, 0, 255); }
        else { form[o] = 128; form[o + 1] = 128; form[o + 2] = 90; } }
      for (i = 0; i < 40; i++) {                         /* The shape goes on outside of the leaves: no wrong colors when two texels or two heights are mixed */
        BYTE *f = form + (e*TS*TS*8 + k*TS)*3; memcpy(go, done, sizeof done);
        for (y = 0; y < TS; y++) for (x = 0; x < TS; x++) if (!done[y][x]) { int u, v, m, w = 0, c[3] = {0}; for (v = y - 1; v <= y + 1; v++) for (u = x - 1; u <= x + 1; u++) if (u >= 0 && v >= 0 && u < TS && v < TS && done[v][u]) { w++; for (m = 0; m < 3; m++) c[m] += f[(v*TS*8 + u)*3 + m]; }
          if (w) { go[y][x] = 1; for (m = 0; m < 3; m++) f[(y*TS*8 + x)*3 + m] = (BYTE)(c[m]/w); } }
        memcpy(done, go, sizeof done);
      } } printf("shape %d: %d leaves\n", k, leaves); }
  save("TreeForm.png", TS*8, TS*VIEWS, form, 0); save("TreeMask.png", TS*8, TS*VIEWS, mask, 0);
}

/* ---- Noise pictures --------------------------------------------------------------------------- */
static void noises(void)
{
  BYTE *p = malloc(512*512*3), *q = malloc(256*256*3); int x, y; static float h[256][256];
  for (y = 0; y < 512; y++) for (x = 0; x < 512; x++) { float u = (x + 0.5f)/512, v = (y + 0.5f)/512, a, b, c; BYTE *o = p + (y*512 + x)*3;
    a = 0.30f*tile2(u, v, 256, 1) + 0.28f*tile2(u, v, 128, 2) + 0.2f*tile2(u, v, 57, 3) + 0.14f*tile2(u, v, 23, 4) + 0.08f*tile2(u, v, 9, 5) ; a = 0.5f + (a - 0.5f)*2.0f;
    b = cloudy2(u, v, 5, 6, 20); b = smooth(0.53f, 0.66f, b); c = 0.5f + (cloudy2(u, v, 6, 6, 30) - 0.5f)*2.2f;
    o[0] = (BYTE)clamp(a*255, 0, 255); o[1] = (BYTE)(b*255); o[2] = (BYTE)clamp(c*255, 0, 255); }
  save("Detail.png", 512, 512, p, 0);
  for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) { float u = x/256.0f, v = y/256.0f, s = 0; int i; for (i = 0; i < 60; i++) { int kx = (int)(rnd(i, 1, 0, 50)*38 - 19), ky = (int)(3 + rnd(i, 2, 0, 50)*22); float k = sqrtf((float)(kx*kx + ky*ky)); float f = sinf(2*PI*(kx*u + ky*v) + rnd(i, 3, 0, 50)*6.28f); s += f/powf(k, 1.15f); } h[y][x] = s; }
  for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) { BYTE *o = q + (y*256 + x)*3; float a = h[y][(x + 1) & 255] - h[y][(x - 1) & 255], b = h[(y + 1) & 255][x] - h[(y - 1) & 255][x]; o[0] = (BYTE)clamp(128 + a*170, 0, 255); o[1] = (BYTE)clamp(128 + b*170, 0, 255); o[2] = 0; }
  save("Waves.png", 256, 256, q, 0);
}

int main(int argc, char **argv)
{
  struct { UINT v; void *d; BOOL a, b; } in = {1}; ULONG_PTR token; int i, all = argc < 2, s = all, f = all, t = all, n = all; static const float W[6] = {0.05f, 0.12f, 0.20f, 0.08f, 0.75f, 0.96f};
  GdiplusStartup(&token, &in, NULL); SUN = unit(v3(0.560f, 0.640f, 0.526f));
  for (i = 1; i < argc; i++) { if (!strcmp(argv[i], "sky")) s = 1; if (!strcmp(argv[i], "field")) f = 1; if (!strcmp(argv[i], "tree")) t = 1; if (!strcmp(argv[i], "noise")) n = 1; }
  if (n) noises(); if (t) treepics();
  if (f) { FILE *b = fopen("Trees.bin", "wb"); for (i = 0; i < 6; i++) field(i, W[i], b); fclose(b); }
  if (s) sky();
  return 0;
}
