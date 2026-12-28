/* =================================================================================================
   Title:   Scene_Pictures.c
   Purpose: Create the pictures of Common\SceneLight.inc: skies, structures of ground and rock, waves
            and trees. The games Canyon3D, Hover3D and Maze3D use them.
   Build:   cl /O2 /fp:fast /openmp Scene_Pictures.c gdiplus.lib ole32.lib
   Usage:   Scene_Pictures Name ...     Names: noise, colors, tree or one of the skies, see SKIES.
            "Name/4" makes a sky with a quarter of the size, for a quick look.
   Notes:   Cliff.jpg, Soil.jpg
                         repeat: colors, mean value 161.
            Skies        half sphere, seen from below. A direction x y z (y = up) is at the place
                         x/(1 + y), z/(1 + y). The border is 6 degrees below the horizon.
            Relief.png   repeats: blue = soil with light from the left, green = shadows of clouds,
                         red = large spots.
            Rock.png     repeats: blue = cliff with ledges and cracks, green = rough stone,
                         both with light from above. red = cracked crust.
            Waves.png    repeats: slope of the water, blue = to the east, green = to the north.
            TreeForm.png 5 shapes (columns) from 16 heights (rows: 0, 5.5 .. 82.5 degrees), 128 x 128
                         each: blue = normal vector to the right, green = up, red = brightness.
            TreeMask.png the same, coverage.
            They are based on Flight3D_Pictures.c.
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
static V3 SUN;                                           /* Direction to the sun, see the themes of the games */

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


/* ---- Skies ------------------------------------------------------------------------------------ */
typedef struct {
  const char *name; V3 sun;                              /* Direction to the sun, not normalized */
  float bright, hole, from, to, base, top, thick;              /* Light of the air, 0 = use the colors below. Clouds: 1 = none
                                                            straight above, limits of the noise, heights [m], density per meter */
  float light[3], shade[3];                              /* Color of the clouds, blue, green, red: sun and sky */
  float thin, hills;                                     /* High thin clouds, mountains at the horizon, 0..1 */
  float zenith[3], middle[3], horizon[3], halo[3];       /* Colors from top to bottom and light around the sun */
  float stars, glow[3];                                  /* Light at the horizon */
} SKYKIND;
static const SKYKIND SKIES[] = {
  {"SkySunset", {-0.700f, 0.360f, 0.617f}, 0, 1, 0.50f, 0.74f, 1900, 3300, 0.020f, {0.20f, 0.46f, 1.10f}, {0.44f, 0.27f, 0.40f}, 1.0f, 0.0f,
   {0.21f, 0.105f, 0.080f}, {0.34f, 0.25f, 0.42f}, {0.17f, 0.36f, 1.00f}, {0.10f, 0.32f, 0.75f}, 0, {0}},
  {"SkyAlpine", {0.560f, 0.640f, 0.526f}, 1.0f, 1, 0.50f, 0.70f, 1900, 3700, 0.030f, {0.90f, 0.97f, 1.0f}, {1.16f, 1.0f, 0.90f}, 0.8f, 1.0f, {0}, {0}, {0}, {0}, 0, {0}},
  {"SkyStorm", {0.420f, 0.720f, -0.552f}, 0, 0, 0.30f, 0.62f, 900, 2700, 0.016f, {0.125f, 0.105f, 0.110f}, {0.085f, 0.068f, 0.070f}, 0, 0,
   {0.040f, 0.032f, 0.032f}, {0.055f, 0.043f, 0.045f}, {0.070f, 0.055f, 0.058f}, {0}, 0, {0.010f, 0.050f, 0.20f}},
  {"SkyDesert", {0.560f, 0.480f, -0.675f}, 1.0f, 0, 0.55f, 0.76f, 2300, 3900, 0.024f, {0.86f, 0.95f, 1.03f}, {1.02f, 0.96f, 0.94f}, 1.0f, 0.55f, {0}, {0}, {0}, {0}, 0, {-0.09f, 0.02f, 0.13f}},
  {"SkyNight", {-0.480f, 0.620f, 0.621f}, 0, 1, 0.50f, 0.78f, 1500, 2500, 0.012f, {0.022f, 0.017f, 0.015f}, {0.013f, 0.009f, 0.008f}, 0.03f, 0,
   {0.0070f, 0.0030f, 0.0018f}, {0.012f, 0.006f, 0.0045f}, {0.024f, 0.014f, 0.013f}, {0.010f, 0.008f, 0.006f}, 1.6f, {0.020f, 0.031f, 0.052f}},
  {NULL}
};
static const SKYKIND *K;
static float cover(float x, float z)
{
  float c = cloudy3(v3(x/2700.0f + 31, 3, z/2700.0f + 7), 3, 11);
  return smooth(K->from, K->to, c)*(K->hole > 0 ? smooth(600, 2800, hypotf(x, z)) : 1);
}
static float density(V3 p, int oct)
{
  float c = cover(p.x, p.z), h = (p.y - K->base)/(K->top - K->base), n, d, top;
  if (c <= 0.01f || h < 0 || h > 1) return 0;
  top = 0.22f + 0.78f*c;                                 /* Wide clouds are higher */
  d = c*1.25f*smooth(0, 0.05f, h)*(1 - smooth(0.35f*top, top, h));
  n = cloudy3(v3(p.x/480.0f, p.y/420.0f, p.z/480.0f), oct, 40);
  n = 1 - fabsf(2*n - 1)*0.25f - (1 - n)*1.25f;          /* Round at the outside */
  d = d + (n - 0.62f)*1.25f - 0.12f;
  return clamp(d, 0, 1)*K->thick;                        /* Per meter */
}
static void air(V3 d, float *c)                          /* Single scattering: Rayleigh and Mie */
{
  static const float R[3] = {33.1e-6f, 13.5e-6f, 5.8e-6f}; const float M = 6.0e-6f, Re = 6360e3f, Ra = 6420e3f;
  float mu = dot(d, SUN), pr = 0.0597f*(1 + mu*mu), g = 0.76f, pm = 0.1194f*((1 - g*g)*(1 + mu*mu))/((2 + g*g)*powf(1 + g*g - 2*g*mu, 1.5f));
  V3 o = v3(0, Re + 300, 0); float b = o.y*d.y, t = -b + sqrtf(b*b - o.y*o.y + Ra*Ra), hr = 0, hm = 0, sum[3] = {0}, sm[3] = {0}; int i, j, k, N = 40;
  static const float T[3] = {1.10f, 0.94f, 0.96f};
  if (K->bright == 0) {
    float y = clamp(d.y, 0, 1), a = smooth(0.0f, 0.34f, y), e = smooth(0.20f, 0.85f, y), h = clamp(mu, 0, 1);
    for (k = 0; k < 3; k++) c[k] = mix(mix(K->horizon[k], K->middle[k], a), K->zenith[k], e) + K->halo[k]*(0.45f*powf(h, 6) + 0.55f*powf(h, 40));
    return;
  }
  for (i = 0; i < N; i++) {
    float u0 = (float)i/N, u1 = (float)(i + 1)/N, s0 = t*u0*u0, s1 = t*u1*u1, ds = s1 - s0, h, er, em, lr = 0, lm = 0, tl; V3 p = add(o, d, (s0 + s1)/2);
    h = sqrtf(dot(p, p)) - Re; if (h < 0) h = 0; er = expf(-h/8000)*ds; em = expf(-h/1200)*ds; hr += er; hm += em;
    b = dot(p, SUN); tl = -b + sqrtf(b*b - dot(p, p) + Ra*Ra);
    for (j = 0; j < 8; j++) { V3 q = add(p, SUN, tl*(j + 0.5f)/8); float e = sqrtf(dot(q, q)) - Re; if (e < 0) e = 0; lr += expf(-e/8000)*tl/8; lm += expf(-e/1200)*tl/8; }
    for (k = 0; k < 3; k++) { float a = expf(-(R[k]*(hr + lr) + 1.1f*M*(hm + lm))); sum[k] += a*er; sm[k] += a*em; }
  }
  for (k = 0; k < 3; k++) c[k] = K->bright*(T[k]*20*(sum[k]*R[k]*pr + sm[k]*M*pm*0.55f) + 0.012f);
}
static void sky(const SKYKIND *kind, int SKY)
{
  BYTE *pix = malloc(SKY*SKY*3); int y; char file[80];
  K = kind; SUN = unit(kind->sun);
#pragma omp parallel for schedule(dynamic, 8)
  for (y = 0; y < SKY; y++) { int x; for (x = 0; x < SKY; x++) {
    float u = ((x + 0.5f)/SKY*2 - 1)*1.11f, v = ((y + 0.5f)/SKY*2 - 1)*1.11f, r2 = u*u + v*v, c[3], tr = 1, lit[3] = {0}, e, k1; int k;
    V3 d = v3(2*u/(1 + r2), (1 - r2)/(1 + r2), 2*v/(1 + r2)), q = d; float mu;
    if (q.y < 0.012f) { q.y = 0.012f; } q = unit(q); air(q, c); mu = clamp(dot(d, SUN), 0, 1);
    if (K->stars > 0 && d.y > 0.02f) {                   /* Stars */
      V3 p = v3(d.x*140, d.y*140, d.z*140); int i = (int)floorf(p.x), j = (int)floorf(p.y), m = (int)floorf(p.z); unsigned h = hash(i, j, m, 77);
      if (h % 11 == 0) { V3 o = v3(i + 0.3f + 0.4f*rnd(i, j, m, 78), j + 0.3f + 0.4f*rnd(i, j, m, 79), m + 0.3f + 0.4f*rnd(i, j, m, 80)); float l = hypotf(hypotf(p.x - o.x, p.y - o.y), p.z - o.z);
        l = (1 - smooth(0.05f, 0.20f, l))*powf(rnd(i, j, m, 81), 3)*K->stars*smooth(0.02f, 0.3f, d.y); c[0] += l; c[1] += l*0.94f; c[2] += l*0.88f; } }
    /* Thin high clouds */
    if (d.y > 0.03f && K->thin > 0) {
      float t = 8500/(d.y + 0.03f), a = d.x*t/9000, b = d.z*t/9000, w = cloudy3(v3(a*0.7f, 1, b*0.7f), 3, 70), s;
      s = cloudy3(v3(a*0.8f + b*0.5f + w*1.6f, 7, (b*0.8f - a*0.5f)*3.6f + w*2.2f), 6, 80);
      s = smooth(0.47f, 0.86f, s)*smooth(0.42f, 0.66f, w)*0.62f*smooth(0.03f, 0.2f, d.y)*K->thin;
      for (k = 0; k < 3; k++) c[k] = mix(c[k], (0.78f + 0.25f*powf(mu, 8))*K->light[k], s);
    }
    /* Clouds: light from the sun through the cloud, and from the sky */
    if (d.y > 0.018f) {
      float t0 = (K->base - 250)/d.y, t1 = (K->top - 250)/d.y, t, ds; int n, N; if (t1 > 75000) t1 = 75000;
      if (t0 < 70000) {
        ds = 45 + t0*0.0035f; N = (int)((t1 - t0)/ds) + 1; if (N > 260) { N = 260; ds = (t1 - t0)/N; }
        t = t0 + ds*rnd(x, y, 0, 5);
        for (n = 0; n < N && tr > 0.01f; n++, t += ds) {
          V3 p = add(v3(0, 250, 0), d, t); float s = density(p, t < 25000 ? 5 : 4), od = 0, a, pw, l, h, st = 60; int j; V3 q2 = p;
          if (s <= 0) continue;
          for (j = 0; j < 6; j++) { q2 = add(q2, SUN, st); od += density(q2, 3)*st; st *= 1.6f; }
          a = expf(-s*ds); h = clamp((p.y - K->base)/(K->top - K->base), 0, 1);
          pw = 1 - 0.55f*expf(-s*140);
          l = 0.72f*expf(-od*0.55f)*pw + 0.36f*expf(-od*0.10f); l *= 1.15f + 0.9f*powf(mu, 6);
          { float amb = 0.26f + 0.34f*h, low = (1 - h)*(1 - h), fog = 1 - expf(-t/34000);
            for (k = 0; k < 3; k++) lit[k] += tr*(1 - a)*mix((l*K->light[k] + amb*K->shade[k])*1.45f + K->glow[k]*low*0.55f*smooth(4000, 16000, t), c[k]*1.04f, fog); }
          tr *= a;
        }
      }
    }
    for (k = 0; k < 3; k++) c[k] = c[k]*tr + lit[k];
    e = asinf(d.y)*57.3f; k1 = atan2f(d.x, d.z);
    for (k = 0; k < 3; k++) c[k] += K->glow[k]*expf(-fabsf(e)*0.16f)*(0.55f + 0.75f*noise3(cosf(k1)*2.2f + 9, sinf(k1)*2.2f + 9, 1, 95));
    /* Mountains far behind the land */
    if (K->hills > 0) { int m; static const float D[3] = {0.90f, 0.82f, 0.72f}, H[3] = {4.2f, 2.8f, 1.2f};
      for (m = 0; m < 3; m++) { float f = 0, a = 1, s = 5.0f + 3*m; int o; float w = 0; V3 p = v3(cosf(k1), sinf(k1), (float)m*9);
        for (o = 0; o < 7; o++) { V3 pp = v3(p.x*s, p.y*s, p.z); float nn = noise3(pp.x + 50, pp.y + 50, pp.z, 90 + o); f += a*(o < 1 ? nn : 1 - fabsf(2*nn - 1)); w += a; a *= 0.52f; s *= 2.1f; }
        f = (f/w - 0.36f)*H[m]*2.1f*K->hills; f *= smooth(-0.4f, 0.5f, cosf(k1*1 + 0.6f + m*0.5f))*0.8f + 0.2f;
        { float cov = clamp((f - e)*16 + 0.5f, 0, 1), snow = smooth(0.9f, 2.2f, e + 1.1f*noise3(k1*160, e*16, 3, 97))*0.16f; float hz[3]; V3 dd = d; dd.y = 0.02f; air(unit(dd), hz);
          { static const float B[3] = {0.40f, 0.27f, 0.20f}; for (k = 0; k < 3; k++) c[k] = mix(c[k], mix(B[k], hz[k], D[m] - 0.10f*smooth(0, 2, e)) + snow, cov); } } } }
    for (k = 0; k < 3; k++) { float z = 1 - expf(-1.55f*c[k]); z = powf(z, 1/2.2f)*255 + rnd(x, y, k, 6) - 0.5f; pix[(y*SKY + x)*3 + k] = (BYTE)clamp(z, 0, 255); }
  } }
  sprintf(file, "%s.jpg", kind->name); save(file, SKY, SKY, pix, 90); free(pix);
}

/* ---- Trees ------------------------------------------------------------------------------------ */
#define TS 128
#define BIG 512
#define SHAPES 5
static const int FORM[SHAPES] = {0, 1, 3, 4, 7};          /* Wide tree, slim tree, fir, bush, group of firs */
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
  BYTE *form = calloc(TS*SHAPES*TS*VIEWS*3, 1), *mask = calloc(TS*SHAPES*TS*VIEWS*3, 1); float *z = malloc(BIG*BIG*4), *n = malloc(BIG*BIG*16); int k, e, i, x, y;
  for (k = 0; k < SHAPES; k++) { shape(FORM[k]); for (e = 0; e < VIEWS; e++) { float a = e*5.5f/57.29578f, ca = cosf(a), sa = sinf(a);
      for (i = 0; i < BIG*BIG; i++) z[i] = -1e9f; memset(n, 0, BIG*BIG*16); memset(done, 0, sizeof done);
      for (i = 0; i < leaves; i++) { LEAF *l = &leaf[i]; V3 p = l->p; float sx = p.x, py = p.y - 1, sy = py*ca + p.z*sa, sz = -(p.z*ca - py*sa), r = l->s*BIG/2, cx = (sx*0.97f + 1)*BIG/2, cy = (1 - sy*0.97f)*BIG/2; /* Camera at -z, above */
        for (y = (int)(cy - r); y <= cy + r; y++) for (x = (int)(cx - r); x <= cx + r; x++) if (x >= 0 && y >= 0 && x < BIG && y < BIG && hypotf(x - cx, y - cy) <= r) { int q = y*BIG + x; if (sz > z[q]) { z[q] = sz; n[q*4] = l->n.x; n[q*4 + 1] = l->n.y*ca + l->n.z*sa; n[q*4 + 2] = l->l; n[q*4 + 3] = 1; } } }
      for (y = 0; y < TS; y++) for (x = 0; x < TS; x++) { float s[4] = {0}; int u, v, o = ((e*TS + y)*TS*SHAPES + k*TS + x)*3; for (v = 0; v < 4; v++) for (u = 0; u < 4; u++) { float *q = &n[((y*4 + v)*BIG + x*4 + u)*4]; int m; for (m = 0; m < 3; m++) s[m] += q[m]*q[3]; s[3] += q[3]; }
        if (s[3] > 0) { form[o] = (BYTE)clamp(128 + 120*s[0]/s[3], 0, 255); form[o + 1] = (BYTE)clamp(128 + 120*s[1]/s[3], 0, 255); form[o + 2] = (BYTE)clamp(170*s[2]/s[3], 0, 255); done[y][x] = 1; mask[o] = mask[o + 1] = mask[o + 2] = (BYTE)clamp(s[3]*16, 0, 255); }
        else { form[o] = 128; form[o + 1] = 128; form[o + 2] = 90; } }
      for (i = 0; i < 40; i++) {                         /* The shape goes on outside of the leaves: no wrong colors when two texels or two heights are mixed */
        BYTE *f = form + (e*TS*TS*SHAPES + k*TS)*3; memcpy(go, done, sizeof done);
        for (y = 0; y < TS; y++) for (x = 0; x < TS; x++) if (!done[y][x]) { int u, v, m, w = 0, c[3] = {0}; for (v = y - 1; v <= y + 1; v++) for (u = x - 1; u <= x + 1; u++) if (u >= 0 && v >= 0 && u < TS && v < TS && done[v][u]) { w++; for (m = 0; m < 3; m++) c[m] += f[(v*TS*SHAPES + u)*3 + m]; }
          if (w) { go[y][x] = 1; for (m = 0; m < 3; m++) f[(y*TS*SHAPES + x)*3 + m] = (BYTE)(c[m]/w); } }
        memcpy(done, go, sizeof done);
      } } printf("shape %d: %d leaves\n", k, leaves); }
  save("TreeForm.png", TS*SHAPES, TS*VIEWS, form, 0); save("TreeMask.png", TS*SHAPES, TS*VIEWS, mask, 0);
}


/* ---- Structures ------------------------------------------------------------------------------- */
#define NS 512
static float cracks(float x, float y, int nx, int ny, int s)   /* Distance to the border of the cells, 0..1, repeats */
{
  float a = 9, b = 9; int i, j, u, v; x *= nx; y *= ny; i = (int)floorf(x); j = (int)floorf(y);
  for (v = j - 1; v <= j + 1; v++) for (u = i - 1; u <= i + 1; u++) { int p = ((u % nx) + nx) % nx, q = ((v % ny) + ny) % ny; float d = hypotf(u + rnd(p, q, 1, s) - x, v + rnd(p, q, 2, s) - y); if (d < a) { b = a; a = d; } else if (d < b) b = d; }
  return b - a;
}
static float H1[NS][NS], H2[NS][NS];
static float at(float (*h)[NS], int y, int x) { return h[y & (NS - 1)][x & (NS - 1)]; }
static float around(float (*h)[NS], int y, int x, int r) { float s = 0; int i; for (i = 0; i < 16; i++) s += at(h, y + (int)(r*sinf(i*PI/8)), x + (int)(r*cosf(i*PI/8))); return s/16; }
/* Light of a relief: direction x (right), y (down in the picture) and the depth of the place */
static float relief(float (*h)[NS], int y, int x, float k, float lx, float ly, float deep)
{
  float dx = (at(h, y, x + 1) - at(h, y, x - 1))*k, dy = (at(h, y + 1, x) - at(h, y - 1, x))*k, l = 1/sqrtf(1 + dx*dx + dy*dy), n = (1 - dx*lx - dy*ly)*l/sqrtf(1 + lx*lx + ly*ly);
  float c = at(h, y, x), o = (c - around(h, y, x, 3)) + (c - around(h, y, x, 8)) + (c - around(h, y, x, 20));
  return clamp(n, 0, 1)*0.95f + clamp(o*deep, -0.42f, 0.22f);
}
static void noises(void)
{
  BYTE *p = malloc(NS*NS*3), *r = malloc(NS*NS*3), *q = malloc(256*256*3); int x, y; static float h[256][256];
  for (y = 0; y < NS; y++) for (x = 0; x < NS; x++) { float u = (x + 0.5f)/NS, v = (y + 0.5f)/NS, st, w;
    /* Soil: bumps and stones */
    w = 0; for (st = 0; st < 3; st++) { int n = 26 << (int)st; float d = cracks(u + 0.01f*tile2(u, v, 16, 8), v + 0.01f*tile2(u, v, 16, 9), n, n, 60 + (int)st); if (rnd((int)(u*n), (int)(v*n), 7, 3) > -1) w += smooth(0.06f, 0.5f, d)*smooth(0.50f, 0.72f, tile2(u, v, 13 + 9*(int)st, 90 + (int)st))*(0.34f/(st + 1)); }
    H1[y][x] = 0.9f*cloudy2(u, v, 8, 7, 11) + w;
    /* Cliff: hard layers stand out, they are broken by cracks from top to bottom */
    { float wx = (cloudy2(u, v, 4, 4, 31) - 0.5f), l = v + 0.10f*(cloudy2(u, v, 3, 4, 35) - 0.5f), f, g, c1, c2, z = 0, a = 1; int o, n = 9;
      for (o = 0; o < 4; o++) { f = l*n; g = f - floorf(f); { int i = ((int)floorf(f) % n + n) % n; float e = rnd(i, o, 0, 41), e2 = rnd((i + 1) % n, o, 0, 41); z += a*mix(e, e2, smooth(0.55f, 0.98f, g)) - a*0.25f*g*rnd(i, o, 1, 42); } a *= 0.52f; n *= 2; }
      c1 = fabsf(2*cloudy2(u + 0.05f*wx, v*1.0f + 0.02f*wx, 7, 1, 50) - 1); (void)c1;
      { float cx = 0; for (o = 0; o < 3; o++) { int nx = 9 << o, ny = 2 << o; float uu = u + 0.045f*(tile2(u, v, 9, 53 + o) - 0.5f); cx += (0.40f/(o + 1))*(1 - smooth(0, 0.30f - 0.05f*o, cracks(uu, v + 0.03f*wx, nx, ny, 55 + o)))*smooth(0.35f, 0.6f, tile2(u, v, 6 + 3*o, 58 + o)); } c2 = cx; }
      H2[y][x] = 0.62f*z + 1.0f*cloudy2(u, v, 5, 7, 33) - c2; }
  }
  for (y = 0; y < NS; y++) for (x = 0; x < NS; x++) { float u = (x + 0.5f)/NS, v = (y + 0.5f)/NS, b, c, a; BYTE *o = p + (y*NS + x)*3, *t = r + (y*NS + x)*3;
    b = cloudy2(u, v, 5, 6, 20); b = smooth(0.50f, 0.66f, b); c = 0.5f + (cloudy2(u, v, 6, 6, 30) - 0.5f)*2.2f;
    a = relief(H1, y, x, 11, -0.75f, -0.35f, 1.5f); o[0] = (BYTE)clamp(128 + (a - 0.66f)*230, 0, 255); o[1] = (BYTE)(b*255); o[2] = (BYTE)clamp(c*255, 0, 255);
    a = relief(H2, y, x, 5.5f, -0.45f, -0.85f, 0.85f); t[0] = (BYTE)clamp(128 + (a - 0.60f)*215, 0, 255);
    a = relief(H1, (int)(y*1), (int)(x*1), 14, -0.35f, -0.9f, 1.5f); t[1] = (BYTE)clamp(128 + (a - 0.62f)*230, 0, 255);
    { float w1 = 0.03f*(cloudy2(u, v, 9, 4, 71) - 0.5f), k1 = cracks(u + w1, v + w1, 7, 7, 72), k2 = cracks(u + w1, v - w1, 19, 19, 73); a = smooth(0, 0.10f, k1)*0.62f + 0.38f*smooth(0, 0.16f, k2); a = a*(0.75f + 0.5f*(cloudy2(u, v, 12, 5, 74) - 0.5f)); t[2] = (BYTE)clamp(a*300, 0, 255); }
  }
  save("Relief.png", NS, NS, p, 0); save("Rock.png", NS, NS, r, 0);
  for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) { float u = x/256.0f, v = y/256.0f, s = 0; int i; for (i = 0; i < 60; i++) { int kx = (int)(rnd(i, 1, 0, 50)*38 - 19), ky = (int)(3 + rnd(i, 2, 0, 50)*22); float k = sqrtf((float)(kx*kx + ky*ky)); float f = sinf(2*PI*(kx*u + ky*v) + rnd(i, 3, 0, 50)*6.28f); s += f/powf(k, 1.15f); } h[y][x] = s; }
  for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) { BYTE *o = q + (y*256 + x)*3; float a = h[y][(x + 1) & 255] - h[y][(x - 1) & 255], b = h[(y + 1) & 255][x] - h[(y - 1) & 255][x]; o[0] = (BYTE)clamp(128 + a*170, 0, 255); o[1] = (BYTE)clamp(128 + b*170, 0, 255); o[2] = 0; }
  save("Waves.png", 256, 256, q, 0);
}


/* ---- Colors of cliff and soil for the camera, mean value 161 ------------------------------------- */
#define CS 1024
static float C1[CS][CS];
static float cat(int y, int x) { return C1[y & (CS - 1)][x & (CS - 1)]; }
static float cround(int y, int x, int r) { float s = 0; int i; for (i = 0; i < 16; i++) s += cat(y + (int)(r*sinf(i*PI/8)), x + (int)(r*cosf(i*PI/8))); return s/16; }
static float clight(int y, int x, float k, float lx, float ly, float deep)
{
  float dx = (cat(y, x + 1) - cat(y, x - 1))*k, dy = (cat(y + 1, x) - cat(y - 1, x))*k, l = 1/sqrtf(1 + dx*dx + dy*dy), n = (1 - dx*lx - dy*ly)*l/sqrtf(1 + lx*lx + ly*ly);
  float c = cat(y, x), o = (c - cround(y, x, 4)) + (c - cround(y, x, 12)) + (c - cround(y, x, 34));
  return clamp(n, 0, 1)*0.95f + clamp(o*deep, -0.42f, 0.20f);
}
static void colors(void)
{
  BYTE *p = malloc(CS*CS*3); int x, y, k, pass; static float tone[CS][CS][3]; double sum; float f;
  for (pass = 0; pass < 2; pass++) {
#pragma omp parallel for private(x)
    for (y = 0; y < CS; y++) for (x = 0; x < CS; x++) {
      float u = (x + 0.5f)/CS, v = (y + 0.5f)/CS, *t = tone[y][x], z = 0, a = 1, q; int o, n = 7;
      if (pass == 0) {                                   /* Cliff: layers with their own hardness and color, blocks, cracks */
        float l = v + 0.055f*(cloudy2(u, v, 3, 5, 135) - 0.5f), cr = 0, warm = 0;
        for (o = 0; o < 5; o++) { float g = l*n, d; int i; d = g - floorf(g); i = ((int)floorf(g) % n + n) % n; q = mix(rnd(i, o, 0, 141), rnd((i + 1) % n, o, 0, 141), smooth(0.60f, 0.97f, d)); z += a*q; warm += a*(mix(rnd(i, o, 3, 141), rnd((i + 1) % n, o, 3, 141), smooth(0.8f, 1, d)) - 0.5f); a *= 0.55f; n = n*2 + 1; }
        for (o = 0; o < 4; o++) { int nx = 7 << o, ny = 3 << o; cr += (0.17f/(o + 1))*(1 - smooth(0, 0.30f, cracks(u + 0.035f*(tile2(u, v, 9, 153 + o) - 0.5f), v + 0.02f*(tile2(u, v, 7, 163 + o) - 0.5f), nx, ny, 155 + o)))*smooth(0.42f, 0.70f, tile2(u, v, 5 + 3*o, 158 + o)); }
        C1[y][x] = 0.50f*z + 1.10f*cloudy2(u, v, 5, 9, 133) + 0.55f*cloudy2(u*2, v, 9, 7, 137) - cr;
        t[0] = 1 - 0.13f*warm; t[1] = 1 + 0.02f*warm; t[2] = 1 + 0.09f*warm;
      } else {                                           /* Soil: stones of different sizes, dust between them */
        float w = 0, st = 0;
        for (o = 0; o < 4; o++) { int m = 14 << o; float d = cracks(u + 0.01f*tile2(u, v, 32, 108 + o), v + 0.01f*tile2(u, v, 32, 118 + o), m, m, 160 + o), c = smooth(0.60f, 0.80f, tile2(u, v, 9 + 7*o, 190 + o)); d = smooth(0.08f, 0.5f, d)*c; w += d*(0.17f/(o + 1)); st += d; }
        C1[y][x] = 0.80f*cloudy2(u, v, 8, 8, 111) + 0.30f*cloudy2(u, v, 64, 4, 113) + w; q = cloudy2(u, v, 7, 6, 171) - 0.5f;
        t[0] = 1 - 0.35f*q + 0.04f*st; t[1] = 1 + 0.02f*q; t[2] = 1 + 0.25f*q;
      }
    }
    sum = 0;
    for (y = 0; y < CS; y++) for (x = 0; x < CS; x++) sum += pass == 0 ? clight(y, x, 9, -0.45f, -0.85f, 0.55f) : clight(y, x, 11, -0.55f, -0.45f, 0.9f);
    f = (float)(161/(sum/CS/CS));
    for (y = 0; y < CS; y++) for (x = 0; x < CS; x++) { float a = pass == 0 ? clight(y, x, 9, -0.45f, -0.85f, 0.55f) : clight(y, x, 11, -0.55f, -0.45f, 0.9f); for (k = 0; k < 3; k++) p[(y*CS + x)*3 + k] = (BYTE)clamp(a*f*tone[y][x][k], 0, 255); }
    save(pass == 0 ? "Cliff.jpg" : "Soil.jpg", CS, CS, p, 88);
  }
  free(p);
}

int main(int argc, char **argv)
{
  struct { UINT v; void *d; BOOL a, b; } in = {1}; ULONG_PTR token; int i; const SKYKIND *k;
  GdiplusStartup(&token, &in, NULL); SUN = unit(v3(0.560f, 0.640f, 0.526f));
  for (i = 1; i < argc; i++) {
    char name[80]; int size = 2048, n; strncpy(name, argv[i], 79); name[79] = 0; n = (int)strlen(name);
    if (n > 2 && name[n - 2] == '/') { size /= name[n - 1] - '0'; name[n - 2] = 0; }
    if (!strcmp(name, "noise")) noises(); else if (!strcmp(name, "colors")) colors(); else if (!strcmp(name, "tree")) treepics();
    else for (k = SKIES; k->name; k++) if (!strcmp(name, k->name)) sky(k, size);
  }
  return 0;
}
