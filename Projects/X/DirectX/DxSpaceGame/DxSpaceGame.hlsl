// ==================================================================================================
// Title:      DxSpaceGame.hlsl
// Author:     G. Friedrich
// Version:    See DxSpaceGame.asm
// Purpose:    Shaders of the Direct3D 11 demo 21: the space shooter "Kestrel".
//             vs_quad / ps_sky      nebula, distant planet and sun, computed per pixel.
//             vs_star / ps_glow     3000 stars, generated from the instance number.
//             vs_mesh / ps_mesh     ships and asteroids, flat shaded with the normal of each
//                                   triangle taken from the screen space derivatives.
//             vs_part / ps_glow     particles: glow, ring and spark sprites.
//             vs_beam / ps_beam     laser bolts, torpedo heads and the streaks of space dust.
//             vs_dust               dust around the camera, generated from the instance number.
//             vs_hud  / ps_hud      head-up display shapes in pixel coordinates.
//             ps_bright, ps_blurh, ps_blurv, ps_final: bloom, tone mapping, vignette, hit flash.
//             Compiled at runtime with row major matrix packing (mul(v, M), like D3DX).
// ==================================================================================================

cbuffer Frame : register(b0)
{
  float4x4 ViewProj;
  float4x4 InvViewProj;
  float4   EyePos;                                      // xyz = camera position, w = time
  float4   CamRight;                                    // xyz = camera right, w = screen width
  float4   CamUp;                                       // xyz = camera up, w = screen height
  float4   SunDir;                                      // xyz = direction to the sun
  float4   Velocity;                                    // xyz = velocity of the player ship
};

cbuffer Object : register(b1)
{
  float4x4 World;
  float4   Tint;                                        // rgb = added color, a = rock seed (0: ship)
  float4   Params;                                      // x = engine glow
};

cbuffer Post : register(b2)
{
  float4 Texel;                                         // xy = step between blur taps in uv
  float4 PostParams;                                    // x = exposure, y = bloom, z = hit flash,
};                                                      // w = bright pass threshold

Texture2D    Source  : register(t0);
Texture2D    Bloom   : register(t1);
SamplerState Linear  : register(s0);

static const float3 SunColor  = float3(1.6, 1.45, 1.25);
static const float3 PlanetDir = float3(-0.55, -0.22, 0.81); // Normalized in the shaders
static const float  PlanetSin = 0.24;                       // Sine of the angular radius


// Noise -------------------------------------------------------------------------------------------

float Hash31(float3 p)
{
  p = frac(p * 0.1031);
  p += dot(p, p.yzx + 33.33);
  return frac((p.x + p.y) * p.z);
}

float Hash11(float n)
{
  return frac(sin(n * 12.9898) * 43758.5453);
}

float Noise3(float3 p)
{
  float3 i = floor(p);
  float3 f = frac(p);
  f = f * f * (3.0 - 2.0 * f);
  float a = Hash31(i);
  float b = Hash31(i + float3(1, 0, 0));
  float c = Hash31(i + float3(0, 1, 0));
  float d = Hash31(i + float3(1, 1, 0));
  float e = Hash31(i + float3(0, 0, 1));
  float g = Hash31(i + float3(1, 0, 1));
  float h = Hash31(i + float3(0, 1, 1));
  float k = Hash31(i + float3(1, 1, 1));
  return lerp(lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y),
              lerp(lerp(e, g, f.x), lerp(h, k, f.x), f.y), f.z);
}

float Fbm(float3 p)
{
  float s = 0.0;
  float a = 0.5;
  [unroll] for (int i = 0; i < 5; i++)
  {
    s += a * Noise3(p);
    p = p * 2.03 + 11.7;
    a *= 0.5;
  }
  return s;
}


// Sky ---------------------------------------------------------------------------------------------

struct QUAD_OUT
{
  float4 Pos : SV_POSITION;
  float2 Tex : TEXCOORD0;
};

QUAD_OUT vs_quad(uint Id : SV_VertexID)
{
  QUAD_OUT Out;
  Out.Tex = float2((Id << 1) & 2, Id & 2);              // (0,0), (2,0), (0,2)
  Out.Pos = float4(Out.Tex * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
  return Out;
}

float4 ps_sky(QUAD_OUT In) : SV_TARGET
{
  float4 h = mul(float4(In.Tex.x * 2.0 - 1.0, 1.0 - In.Tex.y * 2.0, 1.0, 1.0), InvViewProj);
  float3 Dir = normalize(h.xyz / h.w - EyePos.xyz);
  float3 Sun = normalize(SunDir.xyz);

  // Nebula: two layers of noise, violet and teal, with dark lanes
  float  n1 = Fbm(Dir * 2.2);
  float  n2 = Fbm(Dir * 4.5 + 7.0);
  float  Band = saturate(1.0 - abs(Dir.y + 0.35 * sin(Dir.x * 2.0 + Dir.z)) * 1.6);
  float3 c = float3(0.004, 0.004, 0.010);
  c += float3(0.060, 0.020, 0.090) * pow(saturate(n1 * 1.4 - 0.25), 2.0) * (0.4 + Band);
  c += float3(0.010, 0.055, 0.065) * pow(saturate(n2 * 1.5 - 0.45), 2.0) * Band;
  c *= saturate(0.35 + Fbm(Dir * 9.0 + 3.0));

  // Sun: disk and two halos
  float s = saturate(dot(Dir, Sun));
  c += SunColor * (smoothstep(0.99955, 0.9998, s) * 30.0 + pow(s, 600.0) * 2.0 + pow(s, 12.0) * 0.05);

  // Planet: a sphere at distance 1 with radius PlanetSin
  float3 Pd = normalize(PlanetDir);
  float  t  = dot(Dir, Pd);
  float  d2 = 1.0 - t * t;
  float  r2 = PlanetSin * PlanetSin;
  if (t > 0.0 && d2 < r2)
  {
    float3 p  = Dir * (t - sqrt(r2 - d2));
    float3 N  = normalize(p - Pd);
    float  Lit = saturate(dot(N, Sun) * 1.1 + 0.05);
    float3 q  = mul(N, float3x3(0.8, 0.0, -0.6, 0.0, 1.0, 0.0, 0.6, 0.0, 0.8));
    float  Bands = Fbm(float3(q.y * 9.0, q.y * 2.0 + Fbm(q * 3.0) * 1.5, 0.5));
    float3 Albedo = lerp(float3(0.55, 0.32, 0.20), float3(0.85, 0.72, 0.55), Bands);
    Albedo = lerp(Albedo, float3(0.35, 0.20, 0.15), smoothstep(0.55, 0.7, Noise3(q * 6.0)) * 0.6);
    float  Rim = pow(1.0 - saturate(dot(N, -Dir)), 3.0);
    c = Albedo * Lit * 0.9 + float3(0.25, 0.45, 0.9) * Rim * (0.15 + Lit);
  }
  else
  {
    // Thin atmosphere around the limb
    float Limb = sqrt(d2) - PlanetSin;
    if (t > 0.0)
      c += float3(0.2, 0.4, 0.9) * exp(-Limb * 120.0) * 0.35 * saturate(dot(Pd, Sun) + 0.6);
  }
  return float4(c, 1.0);
}


// Sprites -----------------------------------------------------------------------------------------
// One instance layout for particles, beams and the HUD: three float4 values A, B, C.

struct SPRITE_IN
{
  uint   Id : SV_VertexID;
  float4 A  : TEXCOORD0;
  float4 B  : TEXCOORD1;
  float4 C  : TEXCOORD2;
};

struct SPRITE_OUT
{
  float4 Pos   : SV_POSITION;
  float2 Uv    : TEXCOORD0;                             // -1 .. +1
  nointerpolation float4 Color : COLOR;
  nointerpolation float4 Shape : TEXCOORD1;             // x = shape, y = thickness, zw = half size
};

float2 Corner(uint Id)
{
  return float2(Id & 1, Id >> 1) * 2.0 - 1.0;           // Triangle strip of 4 vertices
}

// A point sprite of a fixed size in pixels
float4 PixelSprite(float3 Center, float2 c, float Size)
{
  float4 p = mul(float4(Center, 1.0), ViewProj);
  p.xy += c * Size * 2.0 / float2(CamRight.w, CamUp.w) * p.w;
  return p;
}

// A quad from a to b that faces the camera, w wide, longer by w at both ends
float4 BeamCorner(float3 a, float3 b, float w, uint Id, out float2 Uv)
{
  float3 d  = b - a;
  float  dl = length(d);
  float3 Dn = dl > 1e-4 ? d / dl : CamUp.xyz;
  float3 Side = cross(Dn, EyePos.xyz - (a + b) * 0.5);
  float  sl = length(Side);
  Side = sl > 1e-4 ? Side / sl : CamRight.xyz;
  float2 c = Corner(Id);
  float3 p = (c.x < 0.0 ? a - Dn * w : b + Dn * w) + Side * w * c.y;
  Uv = float2(c.x, c.y);
  return mul(float4(p, 1.0), ViewProj);
}

SPRITE_OUT vs_star(uint Id : SV_VertexID, uint Inst : SV_InstanceID)
{
  SPRITE_OUT Out;
  float  n = (float)Inst;
  float  z = Hash11(n + 0.13) * 2.0 - 1.0;
  float  a = Hash11(n + 7.71) * 6.2831853;
  float  r = sqrt(1.0 - z * z);
  float3 Dir = float3(r * cos(a), z, r * sin(a));
  float  b = Hash11(n + 3.37);
  float  Bright = 0.15 + 2.5 * pow(b, 12.0);
  float  Temp = Hash11(n + 5.19);
  float3 Col = Temp < 0.3 ? float3(1.0, 0.75, 0.55) : (Temp < 0.7 ? float3(1.0, 0.95, 0.9)
                                                                  : float3(0.65, 0.8, 1.0));
  Bright *= 0.85 + 0.15 * sin(EyePos.w * (2.0 + b * 3.0) + n);
  float2 c = Corner(Id);
  Out.Pos = PixelSprite(EyePos.xyz + Dir * 2500.0, c, 1.3 + 1.6 * b * b);
  if (dot(Dir, normalize(PlanetDir)) > sqrt(1.0 - PlanetSin * PlanetSin))
    Out.Pos = 0.0;                                      // Behind the planet
  Out.Pos.z = Out.Pos.w * 0.9999;                       // Far away, but inside the far plane
  Out.Uv    = c;
  Out.Color = float4(Col * Bright, 1.0);
  Out.Shape = float4(0.0, 0.0, 0.0, 0.0);
  return Out;
}

// Particles: A = position, size; B.x = shape (0 glow, 1 ring, 2 spark); C = color
SPRITE_OUT vs_part(SPRITE_IN In)
{
  SPRITE_OUT Out;
  float2 c = Corner(In.Id);
  float3 p = In.A.xyz + (CamRight.xyz * c.x + CamUp.xyz * c.y) * In.A.w;
  Out.Pos   = mul(float4(p, 1.0), ViewProj);
  Out.Uv    = c;
  Out.Color = In.C;
  Out.Shape = In.B;
  return Out;
}

float4 ps_glow(SPRITE_OUT In) : SV_TARGET
{
  float r2 = dot(In.Uv, In.Uv);
  float i;
  if (In.Shape.x < 0.5)
    i = saturate(1.0 - r2) * exp(-r2 * 3.0);            // Soft glow
  else if (In.Shape.x < 1.5)
  {
    float r = sqrt(r2);                                 // Shock wave ring
    i = exp(-(r - 0.8) * (r - 0.8) * 60.0) * saturate(1.0 - r2);
  }
  else
    i = pow(saturate(1.0 - r2), 6.0) * 2.0;             // Hot spark
  return float4(In.Color.rgb * i, 1.0);
}

// Beams: A = start, width; B = end; C = color
SPRITE_OUT vs_beam(SPRITE_IN In)
{
  SPRITE_OUT Out;
  float2 Uv;
  Out.Pos   = BeamCorner(In.A.xyz, In.B.xyz, In.A.w, In.Id, Uv);
  Out.Uv    = Uv;
  Out.Color = In.C;
  Out.Shape = 0.0;
  return Out;
}

SPRITE_OUT vs_dust(uint Id : SV_VertexID, uint Inst : SV_InstanceID)
{
  SPRITE_OUT Out;
  const float Box = 160.0;
  float  n = (float)Inst;
  float3 Seed = float3(Hash11(n + 1.1), Hash11(n + 2.3), Hash11(n + 4.7)) * Box;
  float3 Rel = frac((Seed - EyePos.xyz) / Box) * Box - Box * 0.5;
  float3 p = EyePos.xyz + Rel;
  float3 Tail = Velocity.xyz * 0.045 + CamUp.xyz * 0.02;
  float2 Uv;
  Out.Pos   = BeamCorner(p, p - Tail, 0.05, Id, Uv);
  Out.Uv    = Uv;
  float Fade = saturate(1.0 - length(Rel) / (Box * 0.5)) * saturate((length(Rel) - 3.0) / 12.0);
  Out.Color = float4(float3(0.55, 0.6, 0.7) * Fade * Fade, 1.0);
  Out.Shape = 0.0;
  return Out;
}

float4 ps_beam(SPRITE_OUT In) : SV_TARGET
{
  float Across = 1.0 - In.Uv.y * In.Uv.y;
  float Ends   = saturate((1.0 - abs(In.Uv.x)) * 4.0);
  float i = Across * Across * Ends;
  float Core = pow(i, 6.0);
  return float4(In.Color.rgb * i + Core * 0.6 * In.Color.rgb / max(max(In.Color.r, In.Color.g),
                max(In.Color.b, 0.01)), 1.0);
}


// Meshes ------------------------------------------------------------------------------------------

struct MESH_IN
{
  float3 Pos : POSITION;
  float4 Col : COLOR;                                   // rgb = albedo, a = gloss (< 2),
                                                        // emissive (2..10), engine (>= 10)
  float3 Nrm : NORMAL;                                  // Smoothed normal (stream 1)
};

struct MESH_OUT
{
  float4 Pos  : SV_POSITION;
  float3 WPos : POSITION;
  float3 LPos : TEXCOORD0;                              // Position in the object space
  float4 Col  : COLOR;
  float3 WNrm : TEXCOORD1;                              // Smoothed normal in the world space
};

MESH_OUT vs_mesh(MESH_IN In)
{
  MESH_OUT Out;
  float3 p = In.Pos;
  float4 Col = In.Col;
  if (Tint.a > 0.0)                                     // Asteroid: a displaced unit sphere
  {
    float3 n = normalize(p);
    float  d = Fbm(n * 1.8 + Tint.a * 17.0);
    p = n * (0.55 + 0.75 * d);
    Col.rgb *= 0.6 + 0.8 * Noise3(n * 5.0 + Tint.a * 3.0);
  }
  float4 w = mul(float4(p, 1.0), World);
  Out.Pos  = mul(w, ViewProj);
  Out.WPos = w.xyz;
  Out.LPos = p;
  Out.Col  = Col;
  Out.WNrm = mul(float4(In.Nrm, 0.0), World).xyz;
  return Out;
}

// Color of the sky in a direction, cheap version of ps_sky for reflections
float3 SkyTint(float3 R)
{
  float3 c = lerp(float3(0.020, 0.012, 0.035), float3(0.030, 0.050, 0.080), R.y * 0.5 + 0.5);
  c += float3(0.05, 0.02, 0.07) * saturate(1.0 - abs(R.y + 0.35 * sin(R.x * 2.0 + R.z)) * 1.6);
  c += SunColor * pow(saturate(dot(R, normalize(SunDir.xyz))), 40.0) * 0.6;
  c += float3(0.9, 0.55, 0.35) * 0.05 * saturate(dot(R, normalize(PlanetDir)));
  return c;
}

// Panel lines of the hull: a grid in the object space, about 1.1 units across and 0.8 along
float PanelLines(float3 p)
{
  float3 q  = p * float3(0.9, 1.1, 1.25);
  float3 fw = max(fwidth(q), 1e-4);
  float3 g  = abs(frac(q + float3(0.5, 0.25, 0.37)) - 0.5) / fw;
  float  l  = 1.0 - saturate(min(g.x, g.z) - 0.5);
  return l * saturate(1.5 - max(fw.x, fw.z) * 6.0);    // Fade out when the lines get too dense
}

// Asteroid surface: the unit sphere direction n displaced like in vs_mesh
float3 RockPoint(float3 n)
{
  n = normalize(n);
  return n * (0.55 + 0.75 * Fbm(n * 1.8 + Tint.a * 17.0));
}

// Smooth normal of an asteroid from the displacement function itself (object space), so the
// triangles of the mesh don't show; the small scale bumps of the noise give the rock detail
float3 RockNormal(float3 LPos)
{
  float3 n  = normalize(LPos);
  float3 t1 = normalize(cross(n, abs(n.y) < 0.9 ? float3(0.0, 1.0, 0.0) : float3(1.0, 0.0, 0.0)));
  float3 t2 = cross(n, t1);
  float3 p0 = RockPoint(n);
  float3 No = normalize(cross(RockPoint(n + t1 * 0.02) - p0, RockPoint(n + t2 * 0.02) - p0));
  if (dot(No, n) < 0.0)
    No = -No;
  return normalize(mul(float4(No, 0.0), World).xyz);
}

float4 ps_mesh(MESH_OUT In) : SV_TARGET
{
  if (In.Col.a >= 10.0)                                 // Engine exhaust: glows with the throttle
  {
    float Hot = 1.0 + 0.15 * sin(EyePos.w * 40.0 + In.LPos.x * 7.0);
    return float4(In.Col.rgb * (In.Col.a - 10.0) * Params.x * Hot, 1.0);
  }
  if (In.Col.a >= 2.0)                                  // Lights
    return float4(In.Col.rgb * In.Col.a * (0.85 + 0.15 * sin(EyePos.w * 6.0)), 1.0);

  // The normal of the triangle from the derivatives of the position, turned to the viewer
  float3 V = normalize(EyePos.xyz - In.WPos);
  float3 N = normalize(cross(ddy(In.WPos), ddx(In.WPos)));
  if (dot(N, V) < 0.0)
    N = -N;
  if (Tint.a > 0.0)                                     // Asteroids: smooth
    N = RockNormal(In.LPos);
  else                                                  // Ships: smoothed vertex normal, on the
  {                                                     //   visible side of the triangle
    float3 S = normalize(In.WNrm);
    N = dot(S, N) < 0.0 ? -S : S;
  }
  float3 Albedo = In.Col.rgb;
  float  Gloss  = In.Col.a;
  if (Tint.a == 0.0)                                    // Ships: panels, grime, reflections
  {
    float Grime = Noise3(In.LPos * 3.1) * 0.6 + Noise3(In.LPos * 11.0) * 0.4;
    Albedo *= 0.82 + 0.3 * Grime;
    float Line = PanelLines(In.LPos);
    Albedo *= 1.0 - 0.45 * Line;
    Gloss  *= 1.0 - 0.6 * Line;
  }
  float3 L = normalize(SunDir.xyz);
  float  NdV  = saturate(dot(N, V));
  float  Diff = saturate(dot(N, L));
  float3 H = normalize(L + V);
  float  Spec = Diff > 0.0 ? pow(saturate(dot(N, H)), 16.0 + 80.0 * Gloss) * (0.08 + Gloss) : 0.0;
  float3 Amb = lerp(float3(0.035, 0.02, 0.05), float3(0.02, 0.06, 0.08), N.y * 0.5 + 0.5);
  float3 Planet = float3(0.9, 0.55, 0.35) * 0.08 * saturate(dot(N, normalize(PlanetDir)));
  float  Rim = pow(1.0 - NdV, 4.0);
  float3 c = Albedo * (Amb + Planet + Diff * SunColor) + Spec * SunColor
           + Rim * float3(0.08, 0.12, 0.2) + Tint.rgb;
  if (Tint.a == 0.0)
  {
    float Fresnel = 0.04 + 0.96 * pow(1.0 - NdV, 5.0);
    c += SkyTint(reflect(-V, N)) * Fresnel * saturate(Gloss) * 2.5;
  }
  return float4(c, 1.0);
}


// Head-up display ---------------------------------------------------------------------------------
// A = center x, y and half size w, h in pixels; B = shape, thickness, angle; C = color (alpha)

SPRITE_OUT vs_hud(SPRITE_IN In)
{
  SPRITE_OUT Out;
  float2 c = Corner(In.Id);
  float  s, k;
  sincos(In.B.z, s, k);
  float2 o = c * In.A.zw;
  float2 p = In.A.xy + float2(o.x * k - o.y * s, o.x * s + o.y * k);
  Out.Pos   = float4(p.x / CamRight.w * 2.0 - 1.0, 1.0 - p.y / CamUp.w * 2.0, 0.0, 1.0);
  Out.Uv    = c;
  Out.Color = In.C;
  Out.Shape = float4(In.B.xy, In.A.zw);
  return Out;
}

float4 ps_hud(SPRITE_OUT In) : SV_TARGET
{
  float2 Half = In.Shape.zw;                            // Half size in pixels
  float2 p = In.Uv * Half;                              // Pixels from the center
  float  t = In.Shape.y;                                // Line thickness in pixels
  float  a = 1.0;
  float  Shape = In.Shape.x;
  if (Shape < 0.5)                                      // 0: filled rectangle
    a = 1.0;
  else if (Shape < 1.5)                                 // 1: rectangle outline
  {
    float2 e = Half - abs(p);
    a = min(e.x, e.y) < t ? 1.0 : 0.0;
  }
  else if (Shape < 2.5)                                 // 2: disc
    a = saturate(Half.x - length(p) + 0.5);
  else if (Shape < 3.5)                                 // 3: ring
    a = saturate(t * 0.5 - abs(length(p) - (Half.x - t * 0.5)) + 0.5);
  else if (Shape < 4.5)                                 // 4: corner brackets
  {
    float2 e = Half - abs(p);
    float2 Arm = Half * 0.35;
    a = (min(e.x, e.y) < t && (e.x < Arm.x || e.x < t) && (e.y < Arm.y || e.y < t)
         && (abs(p.x) > Half.x - Arm.x && abs(p.y) > Half.y - Arm.y)) ? 1.0 : 0.0;
  }
  else if (Shape < 5.5)                                 // 5: arrow pointing to +x
    a = (abs(In.Uv.y) < (1.0 - In.Uv.x) * 0.5) ? 1.0 : 0.0;
  else                                                  // 6: diamond outline
  {
    float d = (abs(In.Uv.x) + abs(In.Uv.y)) * Half.x;
    a = saturate(t * 0.5 - abs(d - (Half.x - t)) + 0.5);
  }
  if (a <= 0.0)
    discard;
  return float4(In.Color.rgb, In.Color.a * a);
}


// Post effects ------------------------------------------------------------------------------------

float Luminance(float3 c)
{
  return dot(c, float3(0.2126, 0.7152, 0.0722));
}

float4 ps_bright(QUAD_OUT In) : SV_TARGET
{
  float3 c = Source.Sample(Linear, In.Tex).rgb;
  float  Lum = Luminance(c);
  float  Keep = max(Lum - PostParams.w, 0.0) / max(Lum, 1e-4);
  return float4(c * Keep, 1.0);
}

static const float Weights[5] = { 0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216 };

float4 Blur(float2 uv, float2 Step)
{
  float3 c = Source.Sample(Linear, uv).rgb * Weights[0];
  [unroll] for (int i = 1; i < 5; i++)
  {
    c += Source.Sample(Linear, uv + Step * i).rgb * Weights[i];
    c += Source.Sample(Linear, uv - Step * i).rgb * Weights[i];
  }
  return float4(c, 1.0);
}

float4 ps_blurh(QUAD_OUT In) : SV_TARGET
{
  return Blur(In.Tex, float2(Texel.x, 0.0));
}

float4 ps_blurv(QUAD_OUT In) : SV_TARGET
{
  return Blur(In.Tex, float2(0.0, Texel.y));
}

float3 Aces(float3 x)                                   // Fit by K. Narkowicz
{
  return saturate((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14));
}

float4 ps_final(QUAD_OUT In) : SV_TARGET
{
  float3 c = Source.Sample(Linear, In.Tex).rgb + Bloom.Sample(Linear, In.Tex).rgb * PostParams.y;
  c = Aces(c * PostParams.x);
  float2 v = In.Tex - 0.5;
  float  Edge = dot(v, v);
  c *= 1.0 - Edge * 0.7;                                // Vignette
  c = lerp(c, float3(0.9, 0.08, 0.04), saturate(PostParams.z * (0.08 + Edge * 2.0)));
  return float4(pow(saturate(c), 1.0 / 2.2), 1.0);
}
