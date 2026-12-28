/* =================================================================================================
   Title:   Flight3D_Cockpit.c
   Purpose: Calculate the pictures of the cockpit of Flight3D in the current folder. The eye of the
            pilot does not move, only the head turns. So the cockpit can be calculated once, with the
            real way of the light, for all directions.
   Build:   cl /O2 /fp:fast /openmp Flight3D_Cockpit.c gdiplus.lib ole32.lib gdi32.lib user32.lib
   Usage:   Flight3D_Cockpit [quick | color] [side]
            quick: a small number of rays, to look at the shapes. color: without the light of the sun
            side:  0..5, only this one (not with the light of the sun)
   Notes:   The pictures are the 6 sides of a cube around the eye: ahead, right, behind, left, up, down.
            Cockpit0..5.jpg  colors in the light of the sky
            CockpitA0..5.png coverage: 0 = window, 255 = cockpit
            CockpitS.jpg     light of the sun: color = color*(1 + value/127.5). 3 heights of the sun
                             (10, 40, 70 degrees, below each other), 12 directions each (columns, steps
                             of 30 degrees from ahead to the right). Each part is 512 x 832 and contains
                             the 6 sides with 1/4 (ahead) or 1/8 of the size, see PLACE.
            Units: meters. x = right, y = up, z = ahead, as in Flight3D_Models.py.
            The places of the instruments are those of Flight3D_Panel.inc.
            Shapes are distance functions, rays go forward by the distance to the next surface.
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
static V3 mul(V3 a, V3 b) { return v3(a.x*b.x, a.y*b.y, a.z*b.z); }
static V3 scale(V3 a, float k) { return v3(a.x*k, a.y*k, a.z*k); }
static V3 cross(V3 a, V3 b) { return v3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x); }
static float dot(V3 a, V3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static V3 unit(V3 a) { float l = 1/sqrtf(dot(a, a) + 1e-20f); return scale(a, l); }
static float clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float mix(float a, float b, float t) { return a + (b - a)*t; }
static V3 mix3(V3 a, V3 b, float t) { return add(scale(a, 1 - t), b, t); }
static float smooth(float a, float b, float v) { v = clamp((v - a)/(b - a), 0, 1); return v*v*(3 - 2*v); }
static float maxf(float a, float b) { return a > b ? a : b; }
static float minf(float a, float b) { return a < b ? a : b; }
static const float PI = 3.14159265f;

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
  void *bmp; WCHAR file[260]; int i, stride = (w*3 + 3) & ~3; BYTE *b = malloc((size_t)stride*h); ULONG q = quality;
  for (i = 0; i < h; i++) memcpy(b + (size_t)i*stride, bgr + (size_t)i*w*3, w*3);
  par.n = 1; par.p.g = qual; par.p.count = 1; par.p.type = 4; par.p.value = &q;
  MultiByteToWideChar(CP_ACP, 0, name, -1, file, 260);
  GdipCreateBitmapFromScan0(w, h, stride, 0x21808, b, &bmp);        /* 24 bit per pixel */
  i = GdipSaveImageToFile(bmp, file, quality ? &jpg : &png, quality ? &par : NULL);
  GdipDisposeImage(bmp); free(b); printf("%s %s\n", name, i ? "FAILED" : ""); fflush(stdout);
}

/* ---- Noise ------------------------------------------------------------------------------------ */
static unsigned hash(int x, int y, int z, int s)
{
  unsigned h = x*374761393u + y*668265263u + z*2147483647u*3u + s*1274126177u;
  h = (h ^ (h >> 13))*1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
static float rnd(int x, int y, int z, int s) { return (hash(x, y, z, s) & 0xffffff)*(1/16777216.0f); }
static float noise(V3 p, float k, int s)
{
  float x = p.x*k, y = p.y*k, z = p.z*k; int i = (int)floorf(x), j = (int)floorf(y), l = (int)floorf(z), n; float u = x - i, v = y - j, w = z - l, a[2];
  u = u*u*(3 - 2*u); v = v*v*(3 - 2*v); w = w*w*(3 - 2*w);
  for (n = 0; n < 2; n++)
    a[n] = mix(mix(rnd(i, j, l + n, s), rnd(i + 1, j, l + n, s), u), mix(rnd(i, j + 1, l + n, s), rnd(i + 1, j + 1, l + n, s), u), v);
  return mix(a[0], a[1], w);
}
static float cells(V3 p, float k)                        /* Leather: 0 in the folds, about 1 in the middle of a grain */
{
  float x = p.x*k, y = p.y*k, z = p.z*k, a = 9, b = 9; int i = (int)floorf(x), j = (int)floorf(y), l = (int)floorf(z), m, n, o;
  for (m = i - 1; m <= i + 1; m++) for (n = j - 1; n <= j + 1; n++) for (o = l - 1; o <= l + 1; o++) {
    float dx = m + rnd(m, n, o, 1) - x, dy = n + rnd(m, n, o, 2) - y, dz = o + rnd(m, n, o, 3) - z, d = dx*dx + dy*dy + dz*dz;
    if (d < a) { b = a; a = d; } else if (d < b) b = d;
  }
  return clamp((sqrtf(b) - sqrtf(a))*2.2f, 0, 1);
}
typedef struct { unsigned s; } Rng;
static float next(Rng *r) { r->s ^= r->s << 13; r->s ^= r->s >> 17; r->s ^= r->s << 5; return (r->s >> 8)*(1/16777216.0f); }

/* ---- Materials -------------------------------------------------------------------------------- */
enum { NONE, PANEL, PLATE, BLACK, RUBBER, LEATHER, SHIELD, VINYL, TRIM, CLOTH, CARPET, STEEL, CHROME, REDKNOB, GLASS, WHITE, FRAME, WING, COWL, SEAT, STITCH, YELLOW, GRILLE, MATERIALS };
static const struct { V3 color; float shine, rough; } MAT[MATERIALS] = {
  {{0, 0, 0}, 0, 1}, {{.235f, .235f, .232f}, .035f, .35f}, {{.120f, .121f, .123f}, .04f, .30f}, {{.018f, .018f, .020f}, .045f, .18f}, {{.016f, .016f, .017f}, .02f, .5f},
  {{.250f, .150f, .082f}, .035f, .38f}, {{.024f, .023f, .022f}, .004f, .60f}, {{.085f, .080f, .076f}, .035f, .40f}, {{.47f, .445f, .40f}, .035f, .32f}, {{.60f, .57f, .51f}, .0f, 1},
  {{.075f, .070f, .066f}, .0f, 1}, {{.40f, .41f, .43f}, .45f, .22f}, {{.30f, .30f, .31f}, .65f, .06f}, {{.40f, .022f, .014f}, .05f, .15f}, {{.004f, .005f, .006f}, .05f, .02f},
  {{.62f, .61f, .58f}, .04f, .3f}, {{.36f, .355f, .34f}, .04f, .28f}, {{.62f, .63f, .65f}, 0, 1}, {{.62f, .63f, .65f}, 0, 1}, {{.215f, .130f, .072f}, .035f, .40f},
  {{.50f, .46f, .40f}, .0f, 1}, {{.62f, .42f, .03f}, .04f, .2f}, {{.020f, .020f, .022f}, .02f, .5f}};

/* ---- Shapes ----------------------------------------------------------------------------------- */
#define EYE v3(0, .52f, -.05f)
static float CT, ST;                                     /* The normal view is 5 degrees down */
static V3 toview(V3 p) { float y = p.y - .52f, z = p.z + .05f; return v3(p.x, y*CT + z*ST, z*CT - y*ST); }
enum { BOX, CYL, RING, ROD, COVER, WALL, SEAL, LIP };
typedef struct { int kind, mat, view, unseen; V3 c, a[3], h; float r; } Shape;
static Shape S[900]; static int N;
static float len2(float a, float b) { return sqrtf(a*a + b*b); }
static float box3(V3 q, V3 h, float r)
{
  float x = fabsf(q.x) - h.x + r, y = fabsf(q.y) - h.y + r, z = fabsf(q.z) - h.z + r, a = maxf(x, 0), b = maxf(y, 0), c = maxf(z, 0);
  return sqrtf(a*a + b*b + c*c) + minf(maxf(x, maxf(y, z)), 0) - r;
}
static float poly(float x, float y, const float (*p)[2], int n)            /* Distance to a polygon, negative inside */
{
  float d = 1e9f, s = 1; int i, j;
  for (i = 0, j = n - 1; i < n; j = i++) {
    float ex = p[j][0] - p[i][0], ey = p[j][1] - p[i][1], wx = x - p[i][0], wy = y - p[i][1], t = clamp((wx*ex + wy*ey)/(ex*ex + ey*ey), 0, 1), bx = wx - ex*t, by = wy - ey*t; int a = y >= p[i][1], b = y < p[j][1], c = ex*wy > ey*wx;
    d = minf(d, bx*bx + by*by); if ((a && b && c) || (!a && !b && !c)) s = -s;
  }
  return s*sqrtf(d);
}
#define ROUND .055f                                      /* Corners of the windows */
static float window(float z, float y)
{
  static const float A[4][2] = {{.765f, .385f}, {.37f, .825f}, {-.44f, .825f}, {-.44f, .325f}}, B[4][2] = {{-.68f, .345f}, {-.68f, .805f}, {-.98f, .76f}, {-1.08f, .40f}};
  return minf(poly(z, y, A, 4), poly(z, y, B, 4)) - ROUND;
}
static float coverz(float x) { return .712f + .055f*(x/.55f)*(x/.55f)*(x/.55f)*(x/.55f) + .02f*(x/.55f)*(x/.55f); }        /* Edge of the cover above the panel */
static float covery(float x) { return -.103f - .012f*(x/.55f)*(x/.55f); }
static float dist(const Shape *s, V3 p)
{
  V3 q; float d, e, f;
  if (s->view) p = toview(p);
  q = v3(p.x - s->c.x, p.y - s->c.y, p.z - s->c.z);
  if (s->view < 2 && s->kind < COVER) q = v3(dot(q, s->a[0]), dot(q, s->a[1]), dot(q, s->a[2]));
  switch (s->kind) {
    case BOX: return box3(q, s->h, s->r);
    case CYL: d = len2(q.x, q.y) - s->h.x + s->r; e = fabsf(q.z) - s->h.z + s->r;                                          /* Axis = z */
      return minf(maxf(d, e), 0) + len2(maxf(d, 0), maxf(e, 0)) - s->r;
    case RING: return len2(len2(q.x, q.y) - s->h.x, q.z) - s->r;
    case ROD: f = clamp(q.z, -s->h.z, s->h.z); return sqrtf(q.x*q.x + q.y*q.y + (q.z - f)*(q.z - f)) - s->r;
    case COVER:                                          /* Soft cover: thick edge, thin behind it */
      f = coverz(p.x); d = p.z - f; e = p.y - covery(p.x);
      { float a = fabsf(p.x) - .53f, t = len2(minf(d - .017f, 0), e + .004f) - .017f, u = maxf(fabsf(e - .002f*0) - .012f, maxf(.012f - d, p.z - 1.02f)); d = maxf(minf(t, u), a); return d*.85f; }
    case LIP:                                            /* Seam */
      return maxf(len2(p.z - coverz(p.x) - .030f, p.y - covery(p.x) - .0115f) - .0022f, fabsf(p.x) - .52f)*.85f;
    case WALL:
      d = fabsf(fabsf(p.x) - .545f) - .022f; e = -window(p.z, p.y); f = maxf(maxf(-.62f - p.y, p.y - .97f), maxf(-1.35f - p.z, p.z - 1.06f - 0*p.y));
      { float over = (p.y - .33f)*.653f + (p.z - .955f)*.757f; if (over > f) f = over; }                                       /* The wind shield begins here */
      e = maxf(e, f) + .012f; d += .012f; return minf(maxf(d, e), 0) + len2(maxf(d, 0), maxf(e, 0)) - .012f;
    case SEAL: return len2(window(p.z, p.y), fabsf(p.x) - .526f) - .0085f;
  }
  return 1e9f;
}
static Shape *put(int kind, int mat, int view, V3 c, V3 h, float r)
{
  Shape *s = S + N++; memset(s, 0, sizeof *s); s->kind = kind; s->mat = mat; s->view = view; s->c = c; s->h = h; s->r = r;
  s->a[0] = v3(1, 0, 0); s->a[1] = v3(0, 1, 0); s->a[2] = v3(0, 0, 1); return s;
}
static void axis(Shape *s, V3 d) { V3 z = unit(d), x = unit(cross(fabsf(z.y) < .9f ? v3(0, 1, 0) : v3(1, 0, 0), z)); s->a[2] = z; s->a[0] = x; s->a[1] = cross(z, x); }
static void turn(Shape *s, float ax, float ay, float az)   /* Degrees around x, y, z */
{
  int i; float k = PI/180;
  for (i = 0; i < 3; i++) {
    V3 v = s->a[i]; float c, n, t;
    c = cosf(ax*k); n = sinf(ax*k); t = v.y*c - v.z*n; v.z = v.y*n + v.z*c; v.y = t;
    c = cosf(ay*k); n = sinf(ay*k); t = v.x*c + v.z*n; v.z = -v.x*n + v.z*c; v.x = t;
    c = cosf(az*k); n = sinf(az*k); t = v.x*c - v.y*n; v.y = v.x*n + v.y*c; v.x = t; s->a[i] = v;
  }
}
static Shape *box(int mat, int view, float x, float y, float z, float hx, float hy, float hz, float r) { return put(BOX, mat, view, v3(x, y, z), v3(hx, hy, hz), r); }
static Shape *cyl(int mat, int view, float x, float y, float z, float r, float h, float e) { return put(CYL, mat, view, v3(x, y, z), v3(r, r, h), e); }
static Shape *rod(int mat, int view, V3 a, V3 b, float r) { V3 d = add(b, a, -1); Shape *s = put(ROD, mat, view, scale(add(a, b, 1), .5f), v3(0, 0, sqrtf(dot(d, d))/2), r); axis(s, d); return s; }
static void screw(float x, float y, float z) { cyl(STEEL, 1, x, y, z, .0048f, .0016f, .0010f); }
static void knob(int mat, float x, float y, float z, float r, float h)   /* On the panel, with ribs */
{
  int i; cyl(BLACK, 1, x, y, z - .002f, r*1.22f, .003f, .001f); cyl(mat, 1, x, y, z - h/2 - .004f, r, h/2, .0022f);
  for (i = 0; i < 12; i++) rod(mat, 1, v3(x + r*cosf(i*PI/6), y + r*sinf(i*PI/6), z - .006f), v3(x + r*cosf(i*PI/6), y + r*sinf(i*PI/6), z - h), .0011f);
}
static void build(void)
{
  int i, j, k; float s;
  /* Panel, z = distance in the normal view. The instruments are 0.797 m away */
  box(PANEL, 1, 0, -.385f, .820f, .545f, .285f, .020f, .003f);
  box(PLATE, 1, 0, -.280f, .800f, .3475f, .1800f, .0035f, .0025f);           /* Instruments */
  for (j = 0; j < 2; j++) for (i = 0; i < 4; i++) { put(RING, BLACK, 1, v3((i - 1.5f)*.173f, j ? -.367f : -.193f, .7965f), v3(.0815f, 0, 0), .0032f); }
  for (j = 0; j < 3; j++) for (i = 0; i < 5; i++) screw((i - 2)*.173f*(i == 0 || i == 4 ? .9785f : 1), -.1065f - j*.1735f, .7960f);
  /* Right side: radios, fuses */
  for (j = 0; j < 3; j++) {
    float y = -.158f - j*.074f; box(BLACK, 1, .433f, y, .800f, .0805f, .0345f, .012f, .004f);
    box(GLASS, 1, .433f, y + .008f, .7885f, .0480f, .0150f, .0015f, .001f); knob(BLACK, .365f, y - .002f, .788f, .0085f, .018f); knob(BLACK, .501f, y - .002f, .788f, .0085f, .018f);
    for (i = 0; i < 5; i++) box(VINYL, 1, .397f + i*.018f, y - .0215f, .7870f, .0068f, .0042f, .0030f, .0012f);
  }
  box(PLATE, 1, .433f, -.413f, .800f, .0805f, .050f, .003f, .002f);
  for (j = 0; j < 2; j++) for (i = 0; i < 5; i++) { cyl(STEEL, 1, .373f + i*.030f, -.392f - j*.040f, .7965f, .0075f, .0020f, .0008f); cyl(BLACK, 1, .373f + i*.030f, -.392f - j*.040f, .7920f, .0052f, .0050f, .0012f); }
  for (i = 0; i < 2; i++) for (j = 0; j < 2; j++) { screw(.3565f + i*.153f, -.3685f - j*.089f, .7965f); screw(-.3565f - i*.153f, -.2715f - j*.089f, .7965f); screw(-.3565f - i*.153f, -.3825f - j*.075f, .7965f); }
  /* Left side: air, switches, starter */
  put(RING, BLACK, 1, v3(-.433f, -.195f, .7955f), v3(.0450f, 0, 0), .0085f); cyl(RUBBER, 1, -.433f, -.195f, .800f, .044f, .002f, .001f);
  for (i = -3; i <= 3; i++) { s = sqrtf(.041f*.041f - i*i*.0115f*.0115f); box(BLACK, 1, -.433f, -.195f + i*.0115f, .7925f, s, .0045f, .0010f, .0008f)->r = .0008f; turn(S + N - 1, 28, 0, 0); }
  box(CHROME, 1, -.433f, -.195f, .7865f, .0035f, .0125f, .0040f, .0015f);
  box(PLATE, 1, -.433f, -.316f, .800f, .0805f, .050f, .003f, .002f);
  for (i = 0; i < 5; i++) {                              /* Toggle switches */
    float x = -.493f + i*.030f, up = i == 3 ? -1.0f : 1.0f; cyl(STEEL, 1, x, -.316f, .7950f, .0072f, .0025f, .0008f); cyl(STEEL, 1, x, -.316f, .7915f, .0045f, .0025f, .0006f);
    rod(CHROME, 1, v3(x, -.316f, .790f), v3(x, -.316f + up*.0105f, .772f), .0027f); rod(CHROME, 1, v3(x, -.316f + up*.0095f, .7735f), v3(x, -.316f + up*.0108f, .7712f), .0038f);
  }
  box(PLATE, 1, -.433f, -.420f, .800f, .0805f, .0425f, .003f, .002f);
  cyl(STEEL, 1, -.475f, -.420f, .7950f, .0175f, .0035f, .0012f); cyl(BLACK, 1, -.475f, -.420f, .7920f, .0135f, .0030f, .001f);  /* Starter with key */
  box(CHROME, 1, -.475f, -.420f, .7780f, .0016f, .0100f, .0150f, .001f); turn(S + N - 1, 0, 0, -25); put(RING, CHROME, 1, v3(-.4765f, -.4335f, .7640f), v3(.0095f, 0, 0), .0011f);
  for (i = 0; i < 2; i++) { box(BLACK, 1, -.417f + i*.036f, -.420f, .7965f, .0130f, .0215f, .0030f, .0015f); box(i ? WHITE : REDKNOB, 1, -.417f + i*.036f, -.420f, .7925f, .0095f, .0170f, .0035f, .002f); turn(S + N - 1, 9, 0, 0); }
  /* Levers in the lower part */
  box(PLATE, 1, 0, -.565f, .799f, .200f, .055f, .003f, .002f);
  for (i = 0; i < 3; i++) {
    float x = -.10f + i*.10f; cyl(STEEL, 1, x, -.560f, .790f, .011f, .008f, .002f); rod(CHROME, 1, v3(x, -.560f, .79f), v3(x, -.560f, .72f - .02f*(i == 1)), .0042f);
    cyl(i == 2 ? REDKNOB : BLACK, 1, x, -.560f, .705f - .02f*(i == 1), i == 1 ? .0235f : .0185f, .012f, .006f);
  }
  put(COVER, SHIELD, 1, v3(0, 0, 0), v3(0, 0, 0), 0); put(LIP, SHIELD, 1, v3(0, 0, 0), v3(0, 0, 0), 0);
  for (i = -1; i <= 1; i += 2) for (j = 0; j < 3; j++) box(RUBBER, 1, i*.24f, -.0905f, .90f + j*.022f, .11f, .0025f, .005f, .002f);     /* Air for the wind shield */
  /* Walls, posts, roof */
  put(WALL, TRIM, 0, v3(0, 0, 0), v3(0, 0, 0), 0); put(SEAL, RUBBER, 0, v3(0, 0, 0), v3(0, 0, 0), 0);
  box(TRIM, 0, 0, .965f, -.46f, .56f, .022f, .88f, .012f);
  for (i = -1; i <= 1; i += 2) {
    rod(FRAME, 0, v3(i*.538f, .33f, .955f), v3(i*.530f, .945f, .425f), .021f); rod(RUBBER, 0, v3(i*.519f, .33f, .970f), v3(i*.511f, .945f, .440f), .0075f);
    for (k = 0; k < 6; k++) { s = (k + .5f)/6; cyl(STEEL, 0, i*(.5175f - .008f*s), .33f + .615f*s, .950f - .53f*s, .0052f, .0016f, .001f); axis(S + N - 1, v3(-1, 0, 0)); }
    /* Door: soft part, arm rest, handle, pocket, loudspeaker */
    box(LEATHER, 0, i*.522f, .115f, .08f, .014f, .135f, .57f, .013f); box(VINYL, 0, i*.522f, -.255f, .08f, .012f, .215f, .57f, .011f);
    box(VINYL, 0, i*.487f, .010f, -.10f, .036f, .022f, .20f, .018f); rod(CHROME, 0, v3(i*.488f, .165f, .28f), v3(i*.484f, .175f, .18f), .0065f); cyl(BLACK, 0, i*.505f, .165f, .28f, .019f, .012f, .004f); axis(S + N - 1, v3(1, 0, 0));
    box(VINYL, 0, i*.500f, -.27f, .02f, .014f, .11f, .24f, .012f); put(RING, BLACK, 0, v3(i*.509f, -.10f, .36f), v3(.062f, 0, 0), .006f); axis(S + N - 1, v3(1, 0, 0));
    cyl(GRILLE, 0, i*.509f, -.10f, .36f, .060f, .004f, .002f); axis(S + N - 1, v3(1, 0, 0));
    for (k = 0; k < 5; k++) for (j = 0; j < 2; j++) { cyl(STEEL, 0, i*.5230f, j ? .905f : .270f, -.42f + k*.19f, .0048f, .0016f, .001f); axis(S + N - 1, v3(-1, 0, 0)); }
    /* Sun visors */
    s = i*.255f; box(VINYL, 0, s, .885f, .300f, .165f, .055f, .006f, .005f); turn(S + N - 1, -52, 0, 0); rod(CHROME, 0, v3(s - .15f, .935f, .345f), v3(s + .15f, .935f, .345f), .005f);
    /* Pedals */
    box(STEEL, 0, i*.13f, -.36f, .80f, .050f, .075f, .006f, .004f); turn(S + N - 1, -25, 0, 0); for (k = 0; k < 5; k++) { box(RUBBER, 0, i*.13f, -.405f + k*.022f, .776f + k*.0100f, .046f, .004f, .004f, .002f); }
    rod(STEEL, 0, v3(i*.13f, -.38f, .82f), v3(i*.13f, -.56f, .90f), .012f);
  }
  rod(FRAME, 0, v3(-.53f, .945f, .425f), v3(.53f, .945f, .425f), .021f); rod(RUBBER, 0, v3(-.51f, .945f, .443f), v3(.51f, .945f, .443f), .0075f);
  box(BLACK, 0, 0, .935f, .02f, .085f, .010f, .12f, .006f); cyl(WHITE, 0, 0, .925f, .02f, .035f, .003f, .002f); axis(S + N - 1, v3(0, 1, 0));   /* Lamp */
  for (i = -1; i <= 1; i += 2) { cyl(BLACK, 0, i*.055f, .925f, .09f, .012f, .010f, .002f); axis(S + N - 1, v3(0, 1, 0)); }
  /* Floor, middle part, stick, seat */
  box(CARPET, 0, 0, -.60f, 0, .56f, .05f, 1.40f, .01f); box(RUBBER, 0, 0, -.35f, 1.12f, .56f, .30f, .02f, .01f);
  box(VINYL, 0, 0, -.50f, .55f, .075f, .085f, .26f, .025f); put(RING, BLACK, 0, v3(0, -.415f, .52f), v3(.045f, 0, 0), .010f); axis(S + N - 1, v3(1, 0, 0));
  rod(CHROME, 0, v3(0, -.52f, .27f), v3(0, -.14f, .30f), .010f); rod(RUBBER, 0, v3(0, -.52f, .27f), v3(0, -.44f, .277f), .032f); rod(BLACK, 0, v3(0, -.14f, .30f), v3(0, -.05f, .29f), .0185f); cyl(REDKNOB, 0, 0, -.035f, .275f, .007f, .006f, .002f); axis(S + N - 1, v3(0, .5f, -1));
  box(SEAT, 0, 0, -.33f, -.14f, .235f, .075f, .235f, .045f); for (i = -1; i <= 1; i += 2) box(SEAT, 0, i*.205f, -.30f, -.14f, .045f, .085f, .235f, .040f);
  box(SEAT, 0, 0, .02f, -.44f, .235f, .33f, .055f, .045f); turn(S + N - 1, 9, 0, 0); box(SEAT, 0, 0, .455f, -.52f, .125f, .075f, .045f, .040f);
  for (i = -1; i <= 1; i += 2) { rod(CHROME, 0, v3(i*.06f, .30f, -.50f), v3(i*.06f, .42f, -.52f), .006f); box(YELLOW, 0, i*.19f, -.235f, .02f, .020f, .004f, .10f, .003f)->mat = CARPET; }
  box(LEATHER, 0, 0, .15f, -1.33f, .56f, .85f, .03f, .012f); box(SEAT, 0, 0, -.30f, -1.02f, .46f, .10f, .24f, .05f); box(SEAT, 0, 0, .05f, -1.24f, .46f, .30f, .06f, .05f);
  /* Outside: they take away light, the simulator draws them */
  for (i = -1; i <= 1; i += 2) box(WING, 0, i*3.0f, 1.08f, -.25f, 2.45f, .08f, .74f, .05f)->unseen = 1;
  box(COWL, 0, 0, -.12f, 1.65f, .50f, .40f, .55f, .2f)->unseen = 1;
}

/* ---- Space, divided into cells: only the shapes that can be the next ones --------------------- */
#define CELL .025f
#define NX 52
#define NY 68
#define NZ 104
static const V3 LOW = {-.65f, -.68f, -1.42f}; static unsigned short *Cell[NX*NY*NZ]; static unsigned short CellN[NX*NY*NZ];
static void divide(void)
{
  int c;
#pragma omp parallel for schedule(dynamic, 64)
  for (c = 0; c < NX*NY*NZ; c++) {
    V3 p = v3(LOW.x + (c % NX + .5f)*CELL, LOW.y + (c/NX % NY + .5f)*CELL, LOW.z + (c/(NX*NY) + .5f)*CELL); float d[900], best = 1e9f; int i, n = 0; unsigned short l[900];
    for (i = 0; i < N; i++) { d[i] = dist(S + i, p); if (d[i] < best) best = d[i]; }
    for (i = 0; i < N; i++) if (d[i] <= maxf(best, -.02f) + CELL*1.7321f + .004f) l[n++] = (unsigned short)i;
    Cell[c] = malloc(n*2 + 2); memcpy(Cell[c], l, n*2); CellN[c] = (unsigned short)n;
  }
}
static float field(V3 p, int seen, int *who)
{
  float best = 1e9f, x = (p.x - LOW.x)/CELL, y = (p.y - LOW.y)/CELL, z = (p.z - LOW.z)/CELL; int i, n, k; unsigned short *l;
  if (x < 0 || y < 0 || z < 0 || x >= NX || y >= NY || z >= NZ) {
    for (i = N - 3; i < N; i++) { float d = dist(S + i, p); if (!seen && d < best) { best = d; *who = i; } }
    { float a = maxf(maxf(LOW.x - p.x, p.x - LOW.x - NX*CELL), maxf(maxf(LOW.y - p.y, p.y - LOW.y - NY*CELL), maxf(LOW.z - p.z, p.z - LOW.z - NZ*CELL))) + .01f; if (a < best) best = a; }
    return best;
  }
  k = (int)x + NX*((int)y + NY*(int)z); l = Cell[k]; n = CellN[k];
  for (i = 0; i < n; i++) { const Shape *s = S + l[i]; float d; if (seen && s->unseen) continue; d = dist(s, p); if (d < best) { best = d; *who = l[i]; } }
  return best < 1e8f ? best : CELL;
}
static int march(V3 o, V3 d, float far_, int seen, float *t, int *who)
{
  float s = .0f; int i;
  for (i = 0; i < 220; i++) {
    V3 p = add(o, d, s); float h = field(p, seen, who);
    if (h < .00025f + s*.0001f) { *t = s; return 1; }
    s += h; if (s > far_) return 0;
    if (p.y > 1.3f || p.z > 2.3f || p.y < -.7f || fabsf(p.x) > 6) return 0;
  }
  *t = s; return 1;
}
static V3 normal(V3 p, const Shape *s)
{
  const float e = .0004f; return unit(v3(dist(s, v3(p.x + e, p.y, p.z)) - dist(s, v3(p.x - e, p.y, p.z)), dist(s, v3(p.x, p.y + e, p.z)) - dist(s, v3(p.x, p.y - e, p.z)), dist(s, v3(p.x, p.y, p.z + e)) - dist(s, v3(p.x, p.y, p.z - e))));
}

/* ---- Printed texts ----------------------------------------------------------------------------- */
#define DW 4480                                          /* 4000 points per meter */
#define DH 2400
static BYTE *Print; static HDC Hdc;
static int px(float x) { return (int)((x + .56f)*4000); }
static int py(float y) { return (int)((-.08f - y)*4000); }
static void text(float x, float y, float h, const char *t, int wide)
{
  HFONT f = CreateFontA((int)(-h*4000*1.38f), 0, 0, 0, wide ? 700 : 600, 0, 0, 0, 0, 0, 0, ANTIALIASED_QUALITY, 0, "Arial"), o = SelectObject(Hdc, f);
  SetTextAlign(Hdc, TA_CENTER | TA_BASELINE); TextOutA(Hdc, px(x), py(y - h/2), t, (int)strlen(t)); SelectObject(Hdc, o); DeleteObject(f);
}
static void bar(float x0, float y0, float x1, float y1) { RECT r; r.left = px(x0); r.right = px(x1); r.top = py(y1); r.bottom = py(y0); FillRect(Hdc, &r, GetStockObject(WHITE_BRUSH)); }
static void digits(const char *s, float x, float y, float h)  /* Seven segments */
{
  static const char *G[10] = {"abcdef", "bc", "abged", "abgcd", "fgbc", "afgcd", "afgedc", "abc", "abcdefg", "abcdfg"}; float w = h*.52f, t = h*.13f, g = h*.03f; const char *c;
  for (; *s; s++) {
    if (*s == '.') { bar(x - t*.6f, y, x + t*.5f, y + t); x += t*.9f; continue; }
    for (c = G[*s - '0']; *c; c++) switch (*c) {
      case 'a': bar(x + t, y + h - t, x + w - t, y + h); break; case 'd': bar(x + t, y, x + w - t, y + t); break; case 'g': bar(x + t, y + h/2 - t/2, x + w - t, y + h/2 + t/2); break;
      case 'b': bar(x + w - t, y + h/2 + g, x + w, y + h - t*.6f); break; case 'c': bar(x + w - t, y + t*.6f, x + w, y + h/2 - g); break;
      case 'e': bar(x, y + t*.6f, x + t, y + h/2 - g); break; case 'f': bar(x, y + h/2 + g, x + t, y + h - t*.6f); break;
    }
    x += h*.66f;
  }
}
static void print(void)
{
  static const char *SW[5] = {"PUMP", "BCN", "LDG", "PITOT", "NAV"}, *FU[10] = {"ALT", "FLAP", "TURN", "INST", "RAD 1", "RAD 2", "XPDR", "PUMP", "LDG", "NAV"};
  BITMAPINFO b; HBITMAP m; int i; memset(&b, 0, sizeof b); b.bmiHeader.biSize = sizeof b.bmiHeader; b.bmiHeader.biWidth = DW; b.bmiHeader.biHeight = -DH; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32;
  Hdc = CreateCompatibleDC(0); m = CreateDIBSection(0, &b, 0, (void**)&Print, 0, 0); SelectObject(Hdc, m); SetBkMode(Hdc, TRANSPARENT); SetTextColor(Hdc, 0xffffff);
  for (i = 0; i < 5; i++) { text(-.493f + i*.030f, -.2905f, .0062f, SW[i], 0); text(-.493f + i*.030f, -.3395f, .0054f, "OFF", 0); text(.373f + i*.030f, -.3775f, .0050f, FU[i], 0); text(.373f + i*.030f, -.4175f, .0050f, FU[i + 5], 0); }
  text(-.433f, -.2755f, .0062f, "SWITCHES", 1); text(-.475f, -.3925f, .0058f, "START", 0); text(-.399f, -.3885f, .0058f, "MASTER", 0); text(-.417f, -.4525f, .0052f, "ALT", 0); text(-.381f, -.4525f, .0052f, "BAT", 0); text(-.433f, -.1330f, .0062f, "AIR", 0);
  digits("118.30", .3895f, -.1560f, .0120f); digits("121.50", .4365f, -.1560f, .0120f); digits("113.10", .3895f, -.2300f, .0120f); digits("108.70", .4365f, -.2300f, .0120f); digits("7000", .4160f, -.3040f, .0120f);
  text(.433f, -.1282f, .0048f, "COM", 0); text(.433f, -.2022f, .0048f, "NAV", 0); text(.433f, -.2762f, .0048f, "TRANSPONDER", 0);
  text(-.10f, -.525f, .0075f, "CARB HEAT", 0); text(0, -.525f, .0075f, "THROTTLE", 0); text(.10f, -.525f, .0075f, "MIXTURE", 0); text(-.10f, -.600f, .0060f, "PULL HOT", 0); text(0, -.600f, .0060f, "PUSH OPEN", 0); text(.10f, -.600f, .0060f, "PULL LEAN", 0);
  text(0, -.482f, .0070f, "NO SMOKING      FASTEN SEAT BELTS", 0); GdiFlush();
}
static float printed(V3 q)
{
  float x = (q.x + .56f)*4000 - .5f, y = (-.08f - q.y)*4000 - .5f; int i = (int)x, j = (int)y; BYTE *p; if (x < 0 || y < 0 || i >= DW - 1 || j >= DH - 1) return 0; x -= i; y -= j;
  p = Print + (j*DW + i)*4; return mix(mix(p[0], p[4], x), mix(p[DW*4], p[DW*4 + 4], x), y)/255;
}

/* ---- Light ------------------------------------------------------------------------------------- */
static V3 around(V3 d)                                   /* Sky with bright clouds near the horizon, ground */
{
  float c;
  if (d.y < 0) return mix3(v3(.50f, .54f, .52f), v3(.190f, .200f, .140f), smooth(0, .25f, -d.y));
  c = smooth(.45f, .62f, noise(v3(d.x*2.2f, d.y*4, d.z*2.2f), 1, 5)*.65f + noise(v3(d.x*5, d.y*9, d.z*5), 1, 6)*.35f)*smooth(.75f, .1f, d.y);
  return mix3(mix3(v3(.98f, 1.05f, 1.12f), v3(.50f, .64f, .90f), smooth(0, .6f, d.y)), v3(1.35f, 1.36f, 1.38f), c);
}
static V3 surface(V3 p, V3 *n, int who, float *shine, float *rough, V3 *glow, int fine)   /* Color, structure */
{
  const Shape *s = S + who; int m = s->mat; V3 c = MAT[m].color, g, q; float a, b, e = .0011f, bump = 0; *shine = MAT[m].shine; *rough = MAT[m].rough; *glow = v3(0, 0, 0);
  if (m == TRIM && p.y > .94f && fabsf(p.x) < .53f) { m = CLOTH; c = MAT[CLOTH].color; *shine = 0; }
  if (!fine) return c;
#define BUMP(F) { float f0 = F(p), fx, fy, fz; V3 r; r = p; p = add(r, v3(e, 0, 0), 1); fx = F(p) - f0; p = add(r, v3(0, e, 0), 1); fy = F(p) - f0; p = add(r, v3(0, 0, e), 1); fz = F(p) - f0; p = r; g = v3(fx, fy, fz); }
#define GRAIN(P) cells(P, 330)
#define SMALL(P) noise(P, 900, 3)
#define TUFT(P) noise(P, 420, 8)
  g = v3(0, 0, 0);
  switch (m) {
    case LEATHER: case SHIELD: case VINYL: case SEAT: a = cells(p, 330); BUMP(GRAIN) bump = m == SHIELD ? .16f : .13f; c = scale(c, .84f + .22f*a); b = noise(p, 14, 4); c = scale(c, .93f + .14f*b); *rough *= .85f + .3f*a; break;
    case PANEL: case PLATE: case TRIM: case FRAME: BUMP(SMALL) bump = .035f; c = scale(c, .965f + .07f*noise(p, 700, 9)); c = scale(c, .97f + .06f*noise(p, 9, 2)); break;
    case CLOTH: BUMP(SMALL) bump = .05f; c = scale(c, .93f + .14f*noise(p, 600, 8)); break;
    case CARPET: BUMP(TUFT) bump = .5f; c = scale(c, .6f + .8f*noise(p, 420, 8)); break;
    case GRILLE: a = p.y*200; b = p.z*200; a -= floorf(a); b -= floorf(b); if (len2(a - .5f, b - .5f) < .33f) c = scale(c, .15f); else c = v3(.05f, .05f, .053f); break;
    case STEEL: if (s->kind == CYL && s->h.x < .006f) { V3 o = s->view ? toview(p) : p, w; float u, v, k = rnd(who, 1, 2, 3)*PI; o = add(o, s->c, -1); w = v3(dot(o, s->a[0]), dot(o, s->a[1]), 0); u = w.x*cosf(k) + w.y*sinf(k); v = w.y*cosf(k) - w.x*sinf(k); if ((fabsf(u) < .0006f && fabsf(v) < .0030f) || (fabsf(v) < .0006f && fabsf(u) < .0030f)) { c = scale(c, .08f); *shine = 0; } } break;
  }
  bump *= clamp(-dot(unit(add(p, EYE, -1)), *n)*4, 0, 1);  /* Hardly visible at a flat angle */
  a = dot(g, *n); g = add(g, *n, -a); if (bump > 0) *n = unit(add(*n, g, -bump/ .28f));
  if (m == LEATHER || (m == SEAT && s->h.x > .1f)) {     /* Seams along the edge */
    V3 o = add(p, s->c, -1); float u = s->mat == LEATHER ? o.z : o.x, w = s->mat == LEATHER ? s->h.z : s->h.x, k = minf(w - fabsf(u), s->h.y - fabsf(o.y)), l = (w - fabsf(u) < s->h.y - fabsf(o.y) ? o.y : u)*135;
    if (m == LEATHER) { l -= floorf(l); if (fabsf(k - .020f) < .0011f && l < .62f) { c = MAT[STITCH].color; *shine = 0; } else if (fabsf(k - .020f) < .0032f) c = scale(c, .62f); }
  }
  if (s->kind == LIP || s->kind == COVER) { float k; q = toview(p); k = q.z - coverz(q.x); if (q.y > covery(q.x) && fabsf(k - .022f) < .0014f) { a = q.x*125; a -= floorf(a); if (a < .60f) { c = v3(.20f, .19f, .18f); *shine = 0; } } }
  if (s->kind == WALL && fabsf(p.x) < .53f) {            /* Gap of the door */
    static const float D[5][2] = {{.70f, .24f}, {.33f, .885f}, {-.50f, .885f}, {-.50f, -.44f}, {.70f, -.44f}}; a = fabsf(poly(p.z, p.y, D, 5) - .03f); if (a < .0024f) { c = scale(c, .06f); *shine = 0; }
  }
  if (s->view && s->mat != SHIELD) {
    q = toview(p); a = s->mat == PANEL || s->mat == PLATE || s->mat == BLACK || s->mat == GLASS ? printed(q) : 0;
    if (a > 0 && normal(p, s).z < -.8f) { if (s->mat == GLASS) *glow = scale(v3(1.15f, .46f, .07f), a); else if (q.z < .8f) c = mix3(c, v3(.62f, .62f, .60f), a); }
  }
  return c;
}
static V3 hemi(V3 n, Rng *r)
{
  float a = next(r)*2*PI, u = next(r), s = sqrtf(u); V3 x = unit(cross(fabsf(n.y) < .9f ? v3(0, 1, 0) : v3(1, 0, 0), n)), y = cross(n, x); return unit(add(add(scale(n, sqrtf(1 - u)), x, s*cosf(a)), y, s*sinf(a)));
}
static V3 path(V3 o, V3 n, Rng *r)                       /* One way of the light, back to the sky */
{
  V3 c = v3(1, 1, 1), g; int i, who; float t, a, b;
  for (i = 0; i < 5; i++) {
    V3 d = hemi(n, r); o = add(o, n, .0012f);
    if (!march(o, d, 12, 0, &t, &who)) return mul(c, around(d));
    o = add(o, d, t); n = normal(o, S + who); c = mul(c, surface(o, &n, who, &a, &b, &g, 0));
  }
  return v3(0, 0, 0);
}

/* ---- Sides of the cube -------------------------------------------------------------------------- */
static int SIDE[6] = {2048, 1536, 1024, 1536, 1024, 1024};
static V3 direction(int f, float u, float v)              /* u, v = -1..1, v goes down */
{
  switch (f) { case 0: return v3(u, -v, 1); case 1: return v3(1, -v, -u); case 2: return v3(-u, -v, -1); case 3: return v3(-1, -v, u); case 4: return v3(u, 1, v); } return v3(u, -1, -v);
}
typedef struct { V3 p, n, e; int who; } Spot;
static int near_(const Spot *a, const Spot *b, float d) { V3 k; if (a->who < 0 || b->who < 0) return 0; k = add(a->p, b->p, -1); return dot(a->n, b->n) > .85f && fabsf(dot(k, a->n)) < d && dot(k, k) < .0025f; }
static BYTE tone(float v) { v = v*1.0f; v = v < .6f ? v : .6f + .4f*(1 - expf(-(v - .6f)/.4f)); return (BYTE)clamp(powf(maxf(v, 0), 1/2.2f)*255 + .5f, 0, 255); }

#define AA 2                                             /* Rays per point of the picture: AA x AA */
#define DIRS 12
#define HIGHS 3
#define PW 512                                           /* One part of CockpitS.jpg */
#define PH 832
static const int PLACE[6][2] = {{0, 0}, {0, 512}, {384, 512}, {192, 512}, {0, 704}, {128, 704}};
static void soften(BYTE *L)                               /* Less grain in the light of the sun */
{
  int a, f, x, y, u, v, pass, w = PW*DIRS; BYTE *o = malloc((size_t)w*PH*HIGHS*3);
  for (pass = 0; pass < 2; pass++) {
    memcpy(o, L, (size_t)w*PH*HIGHS*3);
    for (a = 0; a < DIRS*HIGHS; a++) for (f = 0; f < 6; f++) { int q = f ? SIDE[f]/8 : SIDE[f]/4, at = (a/DIRS*PH + PLACE[f][1])*w + a % DIRS*PW + PLACE[f][0];
      for (y = 0; y < q; y++) for (x = 0; x < q; x++) { int t = 0, k = 0; for (v = y - 1; v <= y + 1; v++) for (u = x - 1; u <= x + 1; u++) if (u >= 0 && v >= 0 && u < q && v < q) { t += o[(at + v*w + u)*3]; k++; } memset(L + (at + y*w + x)*3, t/k, 3); } }
  }
  free(o);
}
static float EXPOSE = 2.7f;
int main(int argc, char **argv)
{
  struct { UINT v; void *d; BOOL a, b; } in = {1}; ULONG_PTR token; int f, quick = argc > 1 && !strcmp(argv[1], "quick"), color = quick || argc > 1 && !strcmp(argv[1], "color"), only = argc > 2 ? atoi(argv[2]) : -1, rays = quick ? 24 : 96; BYTE *L;
  SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); GdiplusStartup(&token, &in, NULL); CT = cosf(5*PI/180); ST = sinf(5*PI/180); build(); divide(); print(); printf("%d shapes\n", N); if (quick) for (f = 0; f < 6; f++) SIDE[f] /= 2;
  L = calloc((size_t)PW*DIRS*PH*HIGHS, 3);
  for (f = 0; f < 6; f++) {
    BYTE *old = NULL; int n = SIDE[f], h = n/2, step = f ? 8 : 4, q = n/step, y, pass; Spot *s = malloc(sizeof(Spot)*h*h), *b = malloc(sizeof(Spot)*h*h); BYTE *c = malloc((size_t)n*n*3), *mask = malloc((size_t)n*n), *A = malloc((size_t)n*n*3); if (only >= 0 && only != f) continue;
#pragma omp parallel for schedule(dynamic, 4)
    for (y = 0; y < h; y++) {                            /* Light of the sky on the surfaces, half size */
      int x, i; for (x = 0; x < h; x++) {
        Spot *z = s + y*h + x; V3 d = unit(direction(f, (x + .5f)/h*2 - 1, (y + .5f)/h*2 - 1)); float t; Rng r; r.s = hash(x, y, f, 77) | 1; z->e = v3(0, 0, 0); z->who = -1;
        if (!march(EYE, d, 5, 1, &t, &z->who)) { z->who = -1; continue; }
        z->p = add(EYE, d, t); z->n = normal(z->p, S + z->who); if (dot(z->n, d) > 0) z->n = scale(z->n, -1);
        for (i = 0; i < rays; i++) z->e = add(z->e, path(z->p, z->n, &r), 1.0f/rays);
      }
    }
    for (pass = 0; pass < 2; pass++) {                   /* Less noise */
      int k = pass ? 2 : 1;
#pragma omp parallel for schedule(dynamic, 4)
      for (y = 0; y < h; y++) { int x, i, j; for (x = 0; x < h; x++) {
        Spot *z = s + y*h + x; V3 e = v3(0, 0, 0); float w = 0; b[y*h + x] = *z; if (z->who < 0) continue;
        for (j = -2; j <= 2; j++) for (i = -2; i <= 2; i++) { int u = x + i*k, v = y + j*k; Spot *o; if (u < 0 || v < 0 || u >= h || v >= h) continue; o = s + v*h + u; if (near_(z, o, .0025f)) { float g = expf(-(i*i + j*j)*.25f); e = add(e, o->e, g); w += g; } }
        b[y*h + x].e = scale(e, 1/w);
      } }
      { Spot *t = s; s = b; b = t; }
    }
#pragma omp parallel for schedule(dynamic, 4)
    for (y = 0; y < n; y++) {                            /* The picture, AA x AA rays per point */
      int x, i, j, k; for (x = 0; x < n; x++) {
        V3 sum = v3(0, 0, 0); int hit = 0; Rng r; r.s = hash(x, y, f, 5) | 1;
        for (k = 0; k < AA*AA; k++) {
          float fx = x + (k % AA + .5f)/AA, fy = y + (k/AA + .5f)/AA, t, shine, rough, w = 0; V3 d = unit(direction(f, fx/n*2 - 1, fy/n*2 - 1)), glow, col, e = v3(0, 0, 0), g; Spot z; int u0, v0;
          if (!march(EYE, d, 5, 1, &t, &z.who)) continue;
          hit++; z.p = add(EYE, d, t); z.n = normal(z.p, S + z.who); if (dot(z.n, d) > 0) z.n = scale(z.n, -1);
          u0 = (int)floorf(fx/2 - .5f); v0 = (int)floorf(fy/2 - .5f);
          for (i = 1; i <= 3 && w < .02f; i++) { int p, q; w = 0; e = v3(0, 0, 0); for (q = 1 - i; q <= i; q++) for (p = 1 - i; p <= i; p++) { int u = u0 + p, v = v0 + q; Spot *o; float m; if (u < 0 || v < 0 || u >= h || v >= h) continue; o = s + v*h + u; if (!near_(&z, o, .004f)) continue; m = expf(-((u + .5f - fx/2)*(u + .5f - fx/2) + (v + .5f - fy/2)*(v + .5f - fy/2))*1.5f) + .0001f; e = add(e, o->e, m); w += m; } }
          if (w < .001f) { Rng a = r; for (j = 0; j < 6; j++) e = add(e, path(z.p, z.n, &a), 1/6.0f); } else e = scale(e, 1/w);
          g = z.n; col = surface(z.p, &z.n, z.who, &shine, &rough, &glow, 1);
          { V3 m = v3(0, .75f, .66f); float a = 1 + 1.1f*(dot(z.n, m) - dot(g, m)); col = scale(mul(col, e), clamp(a, .3f, 1.8f)); }
          if (shine > 0) {
            V3 l = v3(0, 0, 0); float a = 1 - clamp(-dot(z.n, d), 0, 1), fr; int m, tries = rough > .1f ? 3 : 1; fr = shine + (1 - shine)*a*a*a*a*a*(1 - rough)*.7f;
            for (m = 0; m < tries; m++) {
              V3 o, nn = unit(add(z.n, v3(next(&r) - .5f, next(&r) - .5f, next(&r) - .5f), rough*1.1f)); int who; float t2; o = add(d, nn, -2*dot(d, nn)); if (dot(o, g) <= 0) o = add(o, g, -2*dot(o, g));
              if (march(add(z.p, g, .0015f), o, 12, 0, &t2, &who)) l = add(l, mul(MAT[S[who].mat].color, mix3(e, v3(.30f, .31f, .32f), .5f)), 1.0f/tries); else l = add(l, around(o), 1.0f/tries);
            }
            l = v3(minf(l.x, 2), minf(l.y, 2), minf(l.z, 2)); col = add(scale(col, 1 - fr), l, fr);
          }
          { float a = .3f*e.x + .59f*e.y + .11f*e.z; col = scale(col, EXPOSE*powf(.42f/maxf(a, .03f), .30f)); }      /* The eye gets used to dark corners */
           col = add(col, glow, 1); sum = v3(sum.x + powf(minf(col.x, 1.6f), .6f), sum.y + powf(minf(col.y, 1.6f), .6f), sum.z + powf(minf(col.z, 1.6f), .6f));
        }
        { BYTE *p = c + ((size_t)y*n + x)*3; mask[(size_t)y*n + x] = (BYTE)(hit*255/(AA*AA)); if (hit) { p[2] = tone(powf(sum.x/hit, 1/.6f)); p[1] = tone(powf(sum.y/hit, 1/.6f)); p[0] = tone(powf(sum.z/hit, 1/.6f)); } else p[0] = p[1] = p[2] = 0; }
      }
    }
    for (pass = 0; pass < 12; pass++) {                  /* The colors go on a little into the windows: no strange edges in the JPG */
      BYTE *m2 = malloc((size_t)n*n); memcpy(m2, mask, (size_t)n*n); if (!pass) for (y = 0; y < n; y++) { int x; for (x = 0; x < n; x++) memset(A + ((size_t)y*n + x)*3, mask[(size_t)y*n + x], 3); }
      for (y = 1; y < n - 1; y++) { int x, k; for (x = 1; x < n - 1; x++) if (!mask[(size_t)y*n + x]) { int w = 0, v[3] = {0}; static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
        for (k = 0; k < 8; k++) { size_t o = (size_t)(y + DY[k])*n + x + DX[k]; if (mask[o]) { w++; v[0] += c[o*3]; v[1] += c[o*3 + 1]; v[2] += c[o*3 + 2]; } } if (w) { size_t o = (size_t)y*n + x; c[o*3] = v[0]/w; c[o*3 + 1] = v[1]/w; c[o*3 + 2] = v[2]/w; m2[o] = 1; } } }
      free(mask); mask = m2;
    }
    { char name[32]; sprintf(name, "Cockpit%d.jpg", f); save(name, n, n, c, 91); sprintf(name, "CockpitA%d.png", f); save(name, n, n, A, 0); free(A); }
    /* Sun: 6 degrees wide, so that the shadows are soft between two directions */
#pragma omp parallel for schedule(dynamic, 2)
    for (y = 0; y < q; y++) { int x, a, k, m = 20; if (color) continue; for (x = 0; x < q; x++) {
      const Spot *z = NULL; float light; Rng r; r.s = hash(x, y, f, 9) | 1; for (k = 0; k < 4; k++) { const Spot *o = s + (y*step/2 + step/4 - 1 + k/2)*h + x*step/2 + step/4 - 1 + (k & 1); if (o->who >= 0) { z = o; break; } }
      if (!z) continue; light = .3f*z->e.x + .59f*z->e.y + .11f*z->e.z;
      for (a = 0; a < DIRS*HIGHS; a++) {
        float az = a % DIRS*PI/6, el = (10 + a/DIRS*30)*PI/180, sum = 0; V3 d = v3(cosf(el)*sinf(az), sinf(el), cosf(el)*cosf(az));
        if (dot(d, z->n) > -.15f) for (k = 0; k < m; k++) { V3 e = unit(add(d, v3(next(&r) - .5f, next(&r) - .5f, next(&r) - .5f), .22f)); float t, l = dot(e, z->n); int who; if (l > 0 && !march(add(z->p, z->n, .002f), e, 12, 0, &t, &who)) sum += l/m; }
        k = (int)clamp((powf(1 + sum*2.0f/maxf(light, .05f), 1/2.2f) - 1)*127.5f + .5f, 0, 255); memset(L + ((size_t)(a/DIRS*PH + PLACE[f][1] + y)*PW*DIRS + (a % DIRS)*PW + PLACE[f][0] + x)*3, k, 3);
      }
    } }
    if (!color) for (pass = 0; pass < 3; pass++) {       /* The light goes on a little into the windows too */
      BYTE *m = malloc((size_t)q*q); int x, k, a; for (y = 0; y < q; y++) for (x = 0; x < q; x++) { m[y*q + x] = 0; for (k = 0; k < 4; k++) if (s[(y*step/2 + step/4 - 1 + k/2)*h + x*step/2 + step/4 - 1 + (k & 1)].who >= 0) m[y*q + x] = 1; }
      if (!pass) old = m; else free(m);
      { BYTE *go = calloc((size_t)q*q, 1); for (y = 0; y < q; y++) for (x = 0; x < q; x++) if (!old[y*q + x]) {
          int w = 0, u, v; for (v = y - 1; v <= y + 1; v++) for (u = x - 1; u <= x + 1; u++) if (u >= 0 && v >= 0 && u < q && v < q && old[v*q + u] == 1) w++;
          if (w) { go[y*q + x] = 1; for (a = 0; a < DIRS*HIGHS; a++) { BYTE *o = L + ((size_t)(a/DIRS*PH + PLACE[f][1] + y)*PW*DIRS + (a % DIRS)*PW + PLACE[f][0] + x)*3; int t = 0; for (v = y - 1; v <= y + 1; v++) for (u = x - 1; u <= x + 1; u++) if (u >= 0 && v >= 0 && u < q && v < q && old[v*q + u] == 1) t += o[((v - y)*PW*DIRS + u - x)*3]; memset(o, t/w, 3); } } }
        for (y = 0; y < q*q; y++) if (go[y]) old[y] = 1; free(go); }
    }
    free(s); free(b); free(c); free(mask);
  }
  if (!color) soften(L);
  if (!color) save("CockpitS.jpg", PW*DIRS, PH*HIGHS, L, 88);
  return 0;
}
