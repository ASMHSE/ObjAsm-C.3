/* =================================================================================================
   Title:   Maze3D_Pictures.c
   Purpose: Create the pictures of the walls, floors and doors of Maze3D.
   Build:   cl /O2 /fp:fast /openmp Maze3D_Pictures.c gdiplus.lib ole32.lib
   Usage:   Maze3D_Pictures [Name ...]     Without a name: all pictures.
   Notes:   Brick, Stone, Wood, Metal, Tiles, Slabs and Ceiling show 2 x 2 cells and repeat, all others
            show one cell. Shine is the surface of the robots, weapons and things, it repeats too.
            Each picture has a map of heights: slopes to the light are brighter, deep places are
            darker. The mean values are about 110 (Shine: 228), the light of the level is added later.
   ============================================================================================== */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float r, g, b; } COL;
static COL rgb(float r, float g, float b) { COL c; c.r = r; c.g = g; c.b = b; return c; }
static COL dim(COL c, float k) { return rgb(c.r*k, c.g*k, c.b*k); }
static float clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float mix(float a, float b, float t) { return a + (b - a)*t; }
static COL blend(COL a, COL b, float t) { return rgb(mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t)); }
static float smooth(float a, float b, float v) { v = clamp((v - a)/(b - a), 0, 1); return v*v*(3 - 2*v); }
static float low(float a, float b) { return a < b ? a : b; }
static const float PI = 3.14159265f;

/* ---- Pictures: GDI+ --------------------------------------------------------------------------- */
int __stdcall GdiplusStartup(ULONG_PTR*, void*, void*);
int __stdcall GdipCreateBitmapFromScan0(int, int, int, int, BYTE*, void**);
int __stdcall GdipSaveImageToFile(void*, const WCHAR*, const CLSID*, const void*);
int __stdcall GdipDisposeImage(void*);
static void save(const char *name, int n, BYTE *bgr, ULONG quality)
{
  static const CLSID jpg = {0x557cf401, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
  static const GUID qual = {0x1d5be4b5, 0xfa4a, 0x452d, {0x9c, 0xdd, 0x5d, 0xb3, 0x51, 0x05, 0xe7, 0xeb}};
  struct { UINT n; struct { GUID g; ULONG count, type; void *value; } p; } par;
  void *bmp; WCHAR file[80]; int i;
  par.n = 1; par.p.g = qual; par.p.count = 1; par.p.type = 4; par.p.value = &quality;
  swprintf(file, 80, L"%S.jpg", name);
  GdipCreateBitmapFromScan0(n, n, n*3, 0x21808, bgr, &bmp);         /* 24 bit per pixel */
  i = GdipSaveImageToFile(bmp, file, &jpg, &par);
  GdipDisposeImage(bmp); printf("%s %s\n", name, i ? "FAILED" : "");
}

/* ---- Noise that repeats. x, y = 0..1 ----------------------------------------------------------- */
static unsigned hash(int x, int y, int s)
{
  unsigned h = x*374761393u + y*668265263u + s*1274126177u;
  h = (h ^ (h >> 13))*1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
static float rnd(int x, int y, int s) { return (hash(x, y, s) & 0xffffff)*(1/16777216.0f); }
static int wrap(int i, int n) { return ((i % n) + n) % n; }
static float tile(float x, float y, int nx, int ny, int s)
{
  int i, j, k, l; float u, v; x *= nx; y *= ny; i = (int)floorf(x); j = (int)floorf(y); u = x - i; v = y - j;
  u = u*u*(3 - 2*u); v = v*v*(3 - 2*v); i = wrap(i, nx); j = wrap(j, ny); k = (i + 1) % nx; l = (j + 1) % ny;
  return mix(mix(rnd(i, j, s), rnd(k, j, s), u), mix(rnd(i, l, s), rnd(k, l, s), u), v);
}
static float cloud(float x, float y, int nx, int ny, int oct, int s)
{
  float a = 0.5f, r = 0, t = 0; while (oct--) { r += a*tile(x, y, nx, ny, s++); t += a; a *= 0.5f; nx *= 2; ny *= 2; } return r/t;
}
static float vein(float x, float y, int n, int s)        /* 0 on thin winding lines */
{
  float u = x + 0.10f*(cloud(x, y, n, n, 3, s + 20) - 0.5f), v = y + 0.10f*(cloud(x, y, n, n, 3, s + 30) - 0.5f);
  return fabsf(cloud(u, v, n, n, 5, s) - 0.5f)*2;
}
static float cells(float x, float y, int n, int s, float *kind)  /* Distance to the nearest point and its random value */
{
  int i = (int)floorf(x*n), j = (int)floorf(y*n), u, v; float a = 9;
  for (v = j - 1; v <= j + 1; v++) for (u = i - 1; u <= i + 1; u++) {
    float d = hypotf(x*n - u - rnd(wrap(u, n), wrap(v, n), s), y*n - v - rnd(wrap(u, n), wrap(v, n), s + 1));
    if (d < a) { a = d; *kind = rnd(wrap(u, n), wrap(v, n), s + 2); } }
  return a;
}
static float pits(float x, float y, int n, int s)        /* 1 in small holes of different sizes */
{
  float k, a = cells(x + 0.004f*tile(x, y, 97, 97, s + 4), y + 0.004f*tile(x, y, 97, 97, s + 5), n, s, &k); if (k < 0.90f) return 0;         /* Only every 10th point is a hole */
  k = 0.06f + 1.6f*(k - 0.90f); return 0.7f*smooth(k, 0.35f*k, a);
}
/* Rusty or dirty streaks that run down from y = 0 of a panel */
static float streak(float x, float down, int n, int s) { float w = tile(x, 0.5f, n, 1, s); return smooth(0.55f, 0.95f, w)*(1 - smooth(0.1f, 0.5f + 0.5f*w, down)); }

/* ---- Materials: color and height of a point ---------------------------------------------------- */
typedef struct { COL c; float h; } DOT;                  /* Height in 1/100 of a cell */

static DOT brick(float x, float y)
{
  DOT d; float wx = x + 0.0035f*(cloud(x, y, 24, 24, 3, 5) - 0.5f), wy = y + 0.0035f*(cloud(x, y, 24, 24, 3, 6) - 0.5f);
  int row = (int)floorf(wy*16), col, id; float px = wx*8 + (row & 1)*0.5f, u, v, e, t, n = cloud(x, y, 64, 64, 4, 8), big = cloud(x, y, 3, 3, 4, 12), a, b, f = cloud(x, y, 200, 200, 2, 15); COL c;
  col = (int)floorf(px); u = px - col; v = wy*16 - row; row = wrap(row, 16); col = wrap(col, 8); id = col*37 + row;
  px = low(u, 1 - u)*0.25f; v = low(v, 1 - v)*0.125f;     /* Distances to the border in cells */
  e = low(px, v); if (px < 0.02f && v < 0.02f) e = 0.02f - hypotf(0.02f - px, 0.02f - v);
  e -= 0.006f + 0.005f*(tile(x, y, 90, 90, 9) - 0.5f);
  t = smooth(0, 0.007f, e); a = rnd(id, 1, 3); b = rnd(id, 2, 3);
  c = blend(rgb(134, 74, 56), rgb(168, 106, 78), a); if (b > 0.80f) c = blend(c, rgb(84, 52, 50), 0.75f); if (b < 0.12f) c = blend(c, rgb(190, 132, 92), 0.6f);
  c = dim(c, (0.80f + 0.34f*rnd(id, 3, 3))*(0.62f + 0.5f*n + 0.28f*f));
  { float s = smooth(0.62f, 0.74f, cloud(x, y, 40, 40, 3, 60)); c = dim(c, 1 - 0.30f*s); d.h = 1.5f*t*(0.85f + 0.3f*rnd(id, 4, 3)) - 0.5f*s*t + 0.55f*n*t; }
  { COL m = dim(rgb(138, 130, 118), 0.62f + 0.36f*cloud(x, y, 120, 120, 3, 21) + 0.25f*f); c = blend(m, c, t); d.h += (1 - t)*0.5f*n; }
  c = blend(c, rgb(196, 190, 180), 0.34f*smooth(0.60f, 0.80f, big)*(0.4f + 0.6f*n));                       /* Salt */
  c = blend(c, rgb(46, 40, 36), 0.45f*smooth(0.54f, 0.30f, cloud(x, y, 2, 2, 5, 33))*(0.5f + 0.5f*n));      /* Dirt */
  d.c = c; return d;
}
static DOT stone(float x, float y)
{
  static const float CUT[4][4] = {{0, 0.27f, 0.50f, 0.79f}, {0.12f, 0.38f, 0.66f, 0.88f}, {0.02f, 0.22f, 0.55f, 0.76f}, {0.14f, 0.45f, 0.64f, 0.92f}};
  DOT d; float w = 0.010f, wx = x + w*(cloud(x, y, 10, 10, 4, 5) - 0.5f), wy = y + w*(cloud(x, y, 10, 10, 4, 6) - 0.5f), v, u, e, t, n, rough, m, s, a; int row, k, id; COL c;
  v = wy*8; row = (int)floorf(v); v -= row; row = wrap(row, 8); wx -= floorf(wx);
  { const float *q = CUT[(row*3 + 1) & 3]; for (k = 3; k >= 0 && wx < q[k]; k--) ; u = k < 0 ? wx + 1 - q[3] : wx - q[k]; a = k < 0 ? q[0] - wx : (k == 3 ? 1 + q[0] : q[k + 1]) - wx; if (k < 0) k = 3; id = row*11 + k; }
  u = low(u, a)*2; v = low(v, 1 - v)*0.25f; e = low(u, v); if (u < 0.035f && v < 0.035f) e = 0.035f - hypotf(0.035f - u, 0.035f - v);
  t = smooth(0.004f, 0.026f, e); n = cloud(x, y, 40, 40, 5, 11); rough = cloud(x + id*0.13f, y, 9, 9, 5, 41); m = cloud(x, y, 4, 4, 5, 17); s = cloud(x, y, 160, 160, 2, 19);
  c = blend(rgb(116, 116, 118), rgb(142, 130, 110), rnd(id, 1, 7)); c = dim(c, 0.78f + 0.34f*rnd(id, 2, 7));
  c = dim(c, 0.40f + 0.62f*rough + 0.36f*n + 0.24f*s); { float pit = pits(x, y, 46, 50); c = dim(c, 1 - 0.3f*pit); d.h = -0.8f*pit; }
  { float k2 = vein(x + 0.3f*rnd(id, 5, 7), y, 5, 70); k2 = smooth(0.018f, 0.004f, k2)*smooth(0.50f, 0.66f, cloud(x, y, 6, 6, 2, 72)); c = dim(c, 1 - 0.35f*k2); d.h -= 0.5f*k2; }
  d.h += t*(2.4f + 1.2f*rnd(id, 3, 7)) + 2.6f*rough*t + 0.9f*n;
  c = blend(dim(rgb(66, 62, 56), 0.6f + 0.7f*n), c, t);
  { float moss = smooth(0.50f, 0.68f, m + 0.16f*(1 - t) + 0.10f*(n - 0.5f)); c = blend(c, dim(rgb(74, 92, 50), 0.45f + 0.9f*s*n + 0.35f*n), 0.72f*moss); d.h += 0.5f*moss*s; }
  c = blend(c, rgb(42, 40, 38), 0.40f*smooth(0.50f, 0.26f, cloud(x, y, 3, 3, 4, 81)));
  d.c = c; return d;
}
static DOT wood(float x, float y)
{
  DOT d; int p = (int)(x*8), id; float u = x*8 - p, z = y*2, band, e, t, n = cloud(x, y, 90, 20, 3, 9), g, ring, kn, qy; COL c; id = p*5 + (z >= 1); z -= floorf(z);
  e = low(u, 1 - u)*0.25f; t = smooth(0.002f, 0.010f, e);
  { float cx = (p + 0.32f + 0.36f*rnd(p, 1, 5))/8, cy = rnd(p, 2, 5), dx = (x - cx)*8, dy = y - cy; dy -= floorf(dy + 0.5f); dy *= 5.0f; kn = rnd(p, 3, 5) < 0.7f ? expf(-(dx*dx + dy*dy)*22) : 0; }
  g = cloud(x + 0.19f*rnd(p, 4, 5), y + rnd(p, 5, 5), 16, 2, 4, 30 + p) + 0.9f*kn + 0.05f*sinf(2*PI*y*2);
  ring = 0.5f + 0.5f*sinf(g*58); ring = ring*ring*(3 - 2*ring); { float fib = cloud(x, y, 260, 8, 3, 55); 
  c = blend(rgb(128, 82, 50), rgb(206, 146, 90), 0.55f*ring + 0.45f*fib); c = dim(c, 0.74f + 0.40f*rnd(p, 6, 5)); c = blend(c, rgb(50, 30, 20), 0.85f*smooth(0.45f, 0.95f, kn));
  d.h = 1.6f*t + 0.35f*fib - 0.30f*ring + 0.5f*rnd(p, 7, 5); { float k = smooth(0.70f, 0.78f, tile(x, y, 300, 5, 66)); c = dim(c, 1 - 0.5f*k); d.h -= 0.7f*k; } }
  c = dim(c, 0.72f + 0.45f*n); c = dim(c, 0.18f + 0.82f*t);
  qy = low(fabsf(z - 0.155f), fabsf(z - 0.845f)); band = qy - 0.052f;                                       /* Iron bands */
  if (band < 0) { float r = hypotf((u - 0.5f)*0.25f, qy), q, h = cells(x, y, 60, 90, &q); 
    c = dim(rgb(84, 84, 88), 0.55f + 0.5f*n + 0.35f*h); c = blend(c, rgb(112, 66, 38), 0.65f*smooth(0.52f, 0.72f, cloud(x, y, 10, 10, 4, 91))); d.h = 3.2f*smooth(0, -0.008f, band) + 0.7f*h;
    if (r < 0.022f) { d.h += 2.4f*sqrtf(1 - r*r/(0.022f*0.022f)); c = dim(c, 1.15f); } else c = dim(c, 0.75f + 0.25f*smooth(0.022f, 0.032f, r)); }
  else { c = dim(c, 0.55f + 0.45f*smooth(0, 0.028f, band)); c = blend(c, rgb(60, 36, 24), 0.5f*streak(x, qy*1.6f, 60, 77)); }
  d.c = c; (void)id; return d;
}
static DOT metal(float x, float y)
{
  DOT d; int i = (int)(x*4), j = (int)(y*4), id = i + j*4, kind = hash(i, j, 21) % 4; float u = (x*4 - i)*0.5f, v = (y*4 - j)*0.5f, e = low(low(u, 0.5f - u), low(v, 0.5f - v)), t, n = cloud(x, y, 50, 50, 4, 7), s, r, f, rust, k; COL c;
  s = cloud(x, y, 300, 10, 2, 30)*0.5f + cloud(x, y, 10, 300, 2, 33)*0.5f; t = smooth(0.003f, 0.012f, e);
  c = blend(rgb(112, 120, 128), rgb(126, 126, 122), rnd(id, 1, 9)); c = dim(c, (0.88f + 0.20f*rnd(id, 2, 9))*(0.66f + 0.30f*n + 0.38f*s)); d.h = 2.0f*t + 0.15f*n;
  if (kind == 0 || kind == 3) { f = smooth(0.075f, 0.095f, e); d.h -= 1.5f*f; c = dim(c, 1 - 0.10f*f); }     /* Recessed field */
  if (kind == 1 && e > 0.09f) { f = v*18 - floorf(v*18); f = smooth(0.0f, 0.22f, f)*smooth(1.0f, 0.75f, f); k = smooth(0.09f, 0.10f, e); d.h -= 2.6f*(1 - f)*k; c = dim(c, 1 - 0.60f*(1 - f)*k); } /* Vent */
  if (kind == 2) { f = smooth(0.012f, 0.004f, fabsf(fabsf(u - v) - 0)) + smooth(0.012f, 0.004f, fabsf(u + v - 0.5f)); f *= smooth(0.03f, 0.05f, e); d.h += 1.1f*clamp(f, 0, 1); }           /* Pressed cross */
  { float a = low(u, 0.5f - u) - 0.045f, b = fabsf(low(v, 0.5f - v) - 0.045f), b2 = fabsf(v - 0.25f); r = hypotf(a, low(b, b2)); if (r < 0.017f) { d.h = 2.2f + 2.2f*sqrtf(1 - r*r/(0.017f*0.017f)); c = dim(c, 1.12f); } else c = dim(c, 0.62f + 0.38f*smooth(0.017f, 0.028f, r)); }
  rust = smooth(0.57f, 0.74f, cloud(x, y, 5, 5, 6, 60) + 0.13f*(1 - smooth(0, 0.05f, e)) + 0.05f*(n - 0.5f)); rust = clamp(rust + 0.55f*streak(x, v*2, 70, 63)*smooth(0.45f, 0.6f, cloud(x, y, 4, 4, 2, 64)), 0, 1);
  c = blend(c, dim(blend(rgb(92, 50, 28), rgb(154, 88, 44), cloud(x, y, 40, 40, 4, 66)), 0.7f + 0.5f*n), 0.80f*rust); d.h += 0.5f*rust*n;
  { float q = vein(x, y, 9, 80); c = dim(c, 1 + 0.35f*smooth(0.012f, 0.003f, q)*(1 - rust)*smooth(0.5f, 0.6f, cloud(x, y, 7, 7, 2, 85))); }                                              /* Scratches */
  c = dim(c, 0.30f + 0.70f*t); d.c = c; return d;
}
static DOT tiles(float x, float y)
{
  DOT d; int i = (int)(x*8), j = (int)(y*8), id = i*13 + j; float u = (x*8 - i)*0.25f, v = (y*8 - j)*0.25f, e = low(low(u, 0.25f - u), low(v, 0.25f - v)), t, ox = rnd(id, 1, 4), oy = rnd(id, 2, 4), a, b, n = cloud(x, y, 60, 60, 4, 5); COL c;
  a = vein(x + ox, y + oy, 6, 10); b = vein(x + oy, y + ox, 14, 15); t = smooth(0.0030f, 0.0075f, e);
  if ((i + j) & 1) { c = blend(rgb(188, 172, 146), rgb(158, 140, 116), cloud(x + ox, y + oy, 7, 7, 5, 22)); c = blend(c, rgb(110, 92, 76), 0.65f*smooth(0.060f, 0.0f, a)); c = blend(c, rgb(214, 202, 182), 0.5f*smooth(0.03f, 0, b)); }
  else { c = blend(rgb(58, 46, 42), rgb(94, 74, 64), cloud(x + ox, y + oy, 7, 7, 5, 25)); c = blend(c, rgb(170, 146, 124), 0.65f*smooth(0.036f, 0.0f, a)); c = blend(c, rgb(120, 96, 82), 0.5f*smooth(0.03f, 0, b)); }
  c = dim(c, (0.90f + 0.16f*rnd(id, 3, 4))*(0.88f + 0.18f*n)); c = blend(c, rgb(52, 46, 40), 0.38f*smooth(0.54f, 0.76f, cloud(x, y, 3, 3, 6, 40)));
  c = blend(dim(rgb(50, 46, 42), 0.7f + 0.6f*n), c, t); d.h = 0.9f*t + 0.12f*rnd(id, 4, 4); d.c = c; return d;
}
static DOT slabs(float x, float y)
{
  DOT d; int i = (int)(x*4), j = (int)(y*4), id = i*7 + j; float u = (x*4 - i)*0.5f, v = (y*4 - j)*0.5f, e, t, n = cloud(x, y, 60, 60, 4, 5), s = cloud(x, y, 260, 260, 2, 6), w = cloud(x, y, 6, 6, 6, 8), q, k; COL c;
  e = low(low(u, 0.5f - u), low(v, 0.5f - v)) + 0.010f*(tile(x, y, 50, 50, 12) - 0.5f)*smooth(0.5f, 0.7f, tile(x, y, 9, 9, 13)); t = smooth(0.004f, 0.014f, e);
  c = blend(rgb(112, 112, 114), rgb(130, 122, 110), rnd(id, 1, 4)); c = dim(c, (0.86f + 0.26f*rnd(id, 2, 4))*(0.34f + 0.60f*w + 0.36f*n + 0.32f*s)); d.h = 1.3f*t + 0.9f*w + 0.5f*n + 0.35f*s;
  q = vein(x + 0.4f*rnd(id, 3, 4), y + 0.4f*rnd(id, 5, 4), 5, 30); k = smooth(0.016f, 0.004f, q)*smooth(0.52f, 0.64f, cloud(x, y, 5, 5, 3, 36)); c = dim(c, 1 - 0.60f*k); d.h -= 0.8f*k;
  { float a = pits(x, y, 44, 55); c = dim(c, 1 - 0.3f*a); d.h -= 0.7f*a; }
  c = blend(c, rgb(48, 44, 40), 0.50f*smooth(0.54f, 0.78f, cloud(x, y, 3, 3, 6, 40))); c = dim(c, 0.34f + 0.66f*t); d.c = c; return d;
}
static DOT ceiling(float x, float y, int lamp)           /* x, y in 2 cells */
{
  DOT d; int i = (int)(x*2), j = (int)(y*2), id = i*3 + j; float u = x*2 - i, v = y*2 - j, e = low(low(u, 1 - u), low(v, 1 - v)), t, n = cloud(x, y, 60, 60, 4, 5), s = cloud(x, y, 240, 240, 2, 6), w = cloud(x, y, 5, 5, 6, 8), r; COL c;
  t = smooth(0.005f, 0.016f, e); c = dim(rgb(136, 132, 124), (0.94f + 0.12f*(lamp ? 0.5f : rnd(id, 2, 4)))*(0.52f + 0.42f*w + 0.24f*n + 0.20f*s)); d.h = 2.0f*t + 0.8f*w + 0.35f*n;
  { float p = fabsf(v*5 - floorf(v*5) - 0.5f)*0.2f; p = smooth(0.094f, 0.099f, p); c = dim(c, 1 - 0.14f*p); d.h -= 0.35f*p; }       /* Boards of the form */
  { float a = pits(x, y, 60, 55); c = dim(c, 1 - 0.4f*a); d.h -= 0.8f*a; }
  r = hypotf(low(u, 1 - u) - 0.16f, low(v, 1 - v) - 0.16f); if (r < 0.016f) { c = dim(c, 0.5f); d.h -= 2.5f; }                    /* Holes of the anchors */
  c = blend(c, rgb(70, 60, 48), 0.55f*smooth(0.56f, 0.76f, cloud(x, y, 3, 3, 5, 40))); c = dim(c, 0.34f + 0.66f*t);
  if (lamp) { float a = low(low(u - 0.215f, 0.785f - u), low(v - 0.215f, 0.785f - v)), g, z;
    if (a > -0.030f) c = dim(c, 0.55f + 0.45f*smooth(0, -0.030f, a));
    if (a > 0) { c = dim(rgb(118, 120, 124), 0.80f + 0.3f*n); d.h = 5*smooth(0, 0.010f, a) - 3.5f*smooth(0.026f, 0.034f, a); }
    if (a > 0.034f) { g = 0; for (z = 0.32f; z < 0.7f; z += 0.12f) g += expf(-(v - z)*(v - z)*900); c = blend(rgb(206, 200, 184), rgb(255, 254, 246), clamp(g, 0, 1)); d.h = 1.5f; c = dim(c, 0.86f + 0.14f*smooth(0.034f, 0.07f, a));
      if (fabsf(u*12 - floorf(u*12) - 0.5f) > 0.46f) c = dim(c, 0.86f); if (fabsf(u - 0.5f) < 0.006f) c = rgb(120, 118, 112); } }
  d.c = c; return d;
}
static DOT door(float x, float y, int locked)
{
  DOT d; float e = low(low(x, 1 - x), low(y, 1 - y)), n = cloud(x, y, 30, 30, 4, 5), s = cloud(x, y, 150, 6, 2, 7), w = cloud(x, y, 4, 4, 5, 9), t, p, q, r, k; COL c, sign = locked ? rgb(226, 58, 34) : rgb(40, 160, 214);
  t = smooth(0.004f, 0.020f, e); c = dim(rgb(92, 102, 112), 0.60f + 0.34f*n + 0.30f*s + 0.18f*w); d.h = 3*t;
  p = low(x - 0.085f, 0.915f - x); q = y < 0.5f ? low(y - 0.075f, 0.345f - y) : low(y - 0.60f, 0.915f - y); r = low(p, q); k = smooth(0, 0.020f, r); d.h -= 2.2f*k; c = dim(c, 1 - 0.12f*k);
  if (r > 0.05f) { q = y*26 - floorf(y*26); q = smooth(0, 0.3f, q)*smooth(1, 0.6f, q); k = smooth(0.05f, 0.056f, r); if (y > 0.5f) { d.h += 1.0f*q*k; c = dim(c, 1 - 0.25f*(1 - q)*k); } }
  k = low(y - 0.395f, 0.550f - y); if (k > -0.012f && k <= 0) c = dim(c, 0.65f);
  if (k > 0) { q = (x + y)*7.0f; q -= floorf(q); c = blend(rgb(34, 34, 36), rgb(212, 166, 36), smooth(0.47f, 0.50f, q)*smooth(1.0f, 0.97f, q)); c = dim(c, 0.72f + 0.34f*n); c = blend(c, rgb(110, 112, 114), 0.7f*smooth(0.60f, 0.70f, cloud(x, y, 14, 14, 4, 20))); d.h = 3 + 1.8f*smooth(0, 0.010f, k); }
  c = blend(c, dim(rgb(122, 70, 40), 0.7f + 0.5f*n), 0.6f*smooth(0.60f, 0.76f, cloud(x, y, 5, 5, 5, 25) + 0.12f*(1 - smooth(0, 0.07f, e))));
  r = hypotf(low(x, 1 - x) - 0.042f, low(low(y, 1 - y), fabsf(y - 0.375f) + 0.0f) - 0.042f); if (r < 0.016f) d.h += 2.4f*sqrtf(1 - r*r/(0.016f*0.016f)); else c = dim(c, 0.70f + 0.30f*smooth(0.016f, 0.026f, r));
  r = hypotf(x - 0.5f, y - 0.4725f); if (r < 0.130f) { c = dim(rgb(82, 86, 92), 0.8f + 0.35f*n); d.h = 7*smooth(0.130f, 0.110f, r); }
  if (r < 0.092f) { c = blend(rgb(24, 26, 28), dim(sign, 1.18f - 2.6f*r), smooth(0.092f, 0.080f, r)); c = blend(c, rgb(255, 255, 255), 0.45f*expf(-(powf(x - 0.475f, 2) + powf(y - 0.440f, 2))*1800)); d.h = 5; }
  if (locked && (hypotf(x - 0.5f, y - 0.452f) < 0.022f || (fabsf(x - 0.5f) < 0.011f && y > 0.452f && y < 0.520f))) c = rgb(26, 12, 10);
  c = dim(c, 0.30f + 0.70f*t); d.c = c; return d;
}
static DOT portal(float x, float y)                      /* Exit */
{
  DOT d; float u = fabsf(x - 0.5f), v = fabsf(y - 0.5f), e = u > v ? u : v, r = hypotf(u, v), n = cloud(x, y, 30, 30, 4, 5), g; COL c = dim(rgb(78, 86, 90), 0.62f + 0.6f*n); d.h = 3*smooth(0.5f, 0.485f, e);
  if (e > 0.39f && e < 0.44f) { c = dim(rgb(90, 255, 150), 0.75f + 0.25f*smooth(0.39f, 0.41f, e)*smooth(0.44f, 0.42f, e)); d.h = 3.8f; }
  if (r < 0.345f) { float a = atan2f(y - 0.5f, x - 0.5f); g = 0.5f + 0.5f*sinf(r*70 - a*3 + 5*cloud(x, y, 5, 5, 3, 9)); c = blend(rgb(10, 66, 42), rgb(130, 255, 176), clamp(g*g*(1.15f - 1.9f*r) + 0.9f*expf(-r*r*70), 0, 1)); d.h = 0.8f; }
  else if (r < 0.375f) { c = dim(rgb(118, 124, 128), 0.8f + 0.3f*n); d.h = 5; }
  d.c = c; return d;
}

static DOT shine(float x, float y)                       /* Robots, weapons and things: painted metal, a little worn. No lines, they would cross all shapes */
{
  DOT d; float wear = cloud(x, y, 5, 5, 4, 90), grain = cloud(x, y, 90, 90, 2, 91), spot = smooth(0.66f, 0.80f, cloud(x, y, 14, 14, 3, 92));
  d.c = dim(rgb(250, 250, 250), 0.88f + 0.18f*wear + 0.07f*grain - 0.10f*spot); d.h = 0.05f*grain - 0.05f*spot; return d;
}
/* ---- Light on the heights ---------------------------------------------------------------------- */
static const char *NAMES[] = {"Brick", "Stone", "Wood", "Metal", "Tiles", "Slabs", "Ceiling", "Lamp", "Door", "DoorLocked", "Exit", "Shine", NULL};
static DOT point(int k, float x, float y)
{
  switch (k) {
    case 0: return brick(x, y); case 1: return stone(x, y); case 2: return wood(x, y); case 3: return metal(x, y); case 4: return tiles(x, y); case 5: return slabs(x, y);
    case 6: return ceiling(x, y, 0); case 7: return ceiling(x/2, y/2, 1); case 8: return door(x, y, 0); case 9: return door(x, y, 1); case 11: return shine(x, y); default: return portal(x, y);
  }
}
static void make(int k)
{
  int n = k < 7 ? 1024 : 512, y; float px = k < 7 ? n/2.0f : n; DOT *m = malloc(n*n*sizeof(DOT)); BYTE *out = malloc(n*n*3);
  float side = k == 4 || k == 5 || k == 6 || k == 7 || k == 10 ? 0.6f : 0.35f; double sum = 0;           /* Walls get light from above, floors from the side too */
#pragma omp parallel for schedule(dynamic, 8)
  for (y = 0; y < n; y++) { int x; for (x = 0; x < n; x++) {   /* 4 points per pixel */
    DOT a = {0}; int i; for (i = 0; i < 4; i++) { DOT p = point(k, (x + 0.25f + 0.5f*(i & 1))/n, (y + 0.25f + 0.5f*(i >> 1))/n); a.c = rgb(a.c.r + p.c.r/4, a.c.g + p.c.g/4, a.c.b + p.c.b/4); a.h += p.h/4; } m[y*n + x] = a; } }
#define H(X, Y) m[((Y) & (n - 1))*n + ((X) & (n - 1))].h
#pragma omp parallel for schedule(dynamic, 8) reduction(+:sum)
  for (y = 0; y < n; y++) { int x; for (x = 0; x < n; x++) { DOT *p = &m[y*n + x]; float s, l, deep = 0, c[3]; int i, r;
    float sx = (H(x + 1, y) - H(x - 1, y))*px*0.005f, sy = (H(x, y + 1) - H(x, y - 1))*px*0.005f;          /* Slopes, heights are 1/100 of a cell */
    s = 1/sqrtf(1 + sx*sx + sy*sy); l = (0.62f + 0.62f*(side*sx*0.8f + sy*0.8f))*s + 0.38f;                 /* A side that falls to the top left is bright */
    for (r = 3; r <= 12; r *= 2) { float a = 0; for (i = 0; i < 8; i++) a += H(x + (int)(r*cosf(i*PI/4)*px/512), y + (int)(r*sinf(i*PI/4)*px/512)); deep += clamp((a/8 - p->h)*(2.2f/r), -0.10f, 0.45f); }
    l *= 1 - clamp(deep, -0.15f, 0.6f); l = clamp(l, 0.12f, 1.75f);
    c[0] = p->c.b; c[1] = p->c.g; c[2] = p->c.r;
    for (i = 0; i < 3; i++) { float q = c[i]*l; if (q > 200) q = 200 + (q - 200)*0.6f; q = clamp(q + rnd(x, y, i) - 0.5f, 0, 255); out[(y*n + x)*3 + i] = (BYTE)(q + 0.5f); sum += q; } } }
  printf("mean %.0f ", sum/n/n/3); save(NAMES[k], n, out, 90); free(m); free(out);
}
int main(int argc, char **argv)
{
  struct { UINT v; void *a; BOOL b, c; } in = {1}; ULONG_PTR token; int i, k; GdiplusStartup(&token, &in, NULL);
  for (k = 0; NAMES[k]; k++) { int on = argc < 2; for (i = 1; i < argc; i++) if (!strcmp(argv[i], NAMES[k])) on = 1; if (on) make(k); }
  return 0;
}
