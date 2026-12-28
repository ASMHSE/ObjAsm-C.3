; ==================================================================================================
; Title:      Hover3D_Track.inc
; Author:     G. Friedrich
; Version:    See Hover3D.asm
; Purpose:    Track and landscape of the race.
; Notes:      - The track is read from a text file (see Track1.txt). A Catmull-Rom curve through its
;               points is divided into samples with the same distance, about 4 m. Each sample has a
;               position and 3 axes: T along the track, R to the right, U up.
;             - The ground is a grid of heights, made of noise. Near the track it follows the track,
;               further away it rises to the walls of a canyon.
;             - Everything is stored in small meshes at the start. Only those in the view are drawn.
;             - A theme (TrackThemes) defines the textures, the light, the ground and the grip.
;             - The light of the sun and of the street lamps is stored in the corners of the meshes.
;               Common\SceneLight.inc adds sky, haze, structure, reflections and the trees.
;             - Units: meters. x = east, y = up, z = north. Angles: 0 = north, positive to the right.
; ==================================================================================================


HoverTrackID        equ   900011                        ;Used only in this application

TRACK_MAX_POINTS    equ   64                            ;Points of the text file
TRACK_MAX_FIELDS    equ   32                            ;Boost and shield fields
TRACK_MAX_SAMPLES   equ   2048                          ;Places on the line, about 4 m apart
TRACK_FINE          equ   64                            ;Steps between two points of the text file
TRACK_CHUNK         equ   16                            ;Samples in a mesh
TRACK_MAX_MESHES    equ   2048
TRACK_MAX_RANGES    equ   16
TRACK_VERT_BYTES    equ   8*1024*1024                   ;8 MB
TRACK_INDEX_BYTES   equ   1024*1024                     ;1 MB

GROUND_CELLS        equ   144                           ;Cells per side
GROUND_CHUNK        equ   16                            ;Cells of a mesh per side
GROUND_ROW          equ   GROUND_CELLS + 1
PROP_COUNT          equ   260                           ;Plants and stones of the desert
PROP_COUNT_ICE      equ   90                            ;Stones of the ice world
TREE_MAX            equ   7000                          ;Trees and bushes
TREE_TRIES          equ   9000                          ;Places that are checked in the ice world
BUSH_TRIES          equ   5000                          ;In the desert
LAMP_MAX            equ   256
LAMP_STEP           equ   12                            ;A lamp every 12 samples, 48 m
ROAD_COLS           equ   5                             ;Points across the road
SHADE_STEPS         equ   6                             ;Cells of the shadow below a glider, per side

TEX_SAND            equ   0
TEX_ROCK            equ   1
TEX_ROAD            equ   2
TEX_BARRIER         equ   3
TEX_BOOST           equ   4
TEX_SHIELD          equ   5
TEX_ARROW           equ   6
TEX_CHECKER         equ   7
TEX_PLANT           equ   8
TEX_WALL            equ   9                             ;Houses
TEX_TUNNEL          equ   10
TEX_SLOTS           equ   11                            ;The meshes use only these numbers
TEX_METAL           equ   17                            ;Gliders
TEX_COUNT           equ   18

THEME_DESERT        equ   0
THEME_CITY          equ   1
THEME_ICE           equ   2
THEME_COUNT         equ   3

RANGE_GAP           equ   0
RANGE_TUNNEL        equ   1

FIELD_BOOST         equ   0
FIELD_SHIELD        equ   1

CITY_BLOCK          equ   40                            ;Distance of the houses [m]
CITY_BLOCKS         equ   31                            ;Per side

;Point of the text file
TRACKPOINT struc
  r4X           REAL4     ?
  r4Z           REAL4     ?
  r4Y           REAL4     ?
  r4Width       REAL4     ?
  r4Bank        REAL4     ?
TRACKPOINT ends

;Sample of the track, 16 x REAL4
TRACKSAMPLE struc
  Pos           D3Vector  {}
  r4Half        REAL4     ?                             ;Half width
  T             D3Vector  {}
  r4Curve       REAL4     ?                             ;1/radius, positive to the right
  R             D3Vector  {}
  r4At          REAL4     ?                             ;Distance from the start line
  U             D3Vector  {}
  r4Gap         REAL4     ?                             ;1 = no road here
TRACKSAMPLE ends

;Result of TrackFind
TRACKPLACE struc
  Sample        TRACKSAMPLE {}                          ;Center of the track next to the point
  r4Side        REAL4     ?                             ;Distance from the center, positive to the right
  r4Height      REAL4     ?                             ;Height of the surface at the point
TRACKPLACE ends

TRACKFIELD struc
  r4At          REAL4     ?                             ;Percent, later meters
  r4Side        REAL4     ?                             ;-1..1, later meters
  dKind         DWORD     ?                             ;FIELD_xxx
TRACKFIELD ends

TRACKRANGE struc
  r4From        REAL4     ?                             ;Percent, later meters
  r4To          REAL4     ?
  dKind         DWORD     ?                             ;RANGE_xxx
TRACKRANGE ends

TRACKTHEME struc
  dTextures     DWORD     TEX_SLOTS dup(?)              ;Texture of each slot
  Sun           D3Vector  {}                            ;Direction to the sun or to the moon
  r4Sun         REAL4     3 dup(?)                      ;Blue, green, red. 256 = color of the texture
  r4Ambient     REAL4     3 dup(?)
  r4Ground      REAL4     3 dup(?)                      ;Colors of the ground and of steep walls
  r4Stone       REAL4     3 dup(?)
  r4Sky         REAL4     3 dup(?)                      ;Reflected by the gliders: sky and ground
  r4Land        REAL4     3 dup(?)
  r4Glow        REAL4     ?                             ;Brightness of signs at night, 0 = day
  r4Grip        REAL4     ?                             ;Factor
TRACKTHEME ends

TRACKMESH struc
  pVerts        POINTER   ?
  pIndices      POINTER   ?
  dVerts        DWORD     ?
  dTris         DWORD     ?
  dTexture      DWORD     ?
  Middle        D3Vector  {}
  r4Radius      REAL4     ?
  r4Near        REAL4     ?                             ;Distance in this picture
TRACKMESH ends

;Strip along the track: from point A to point B of the cross section, left to right
TRACKSTRIP struc
  dTexture      DWORD     ?
  r4HalfA       REAL4     ?                             ;Factor of the half width
  r4SideA       REAL4     ?                             ;Additional distance to the right
  r4UpA         REAL4     ?
  r4HalfB       REAL4     ?
  r4SideB       REAL4     ?
  r4UpB         REAL4     ?
  r4UA          REAL4     ?                             ;Texture coordinates
  r4UB          REAL4     ?
  r4VStep       REAL4     ?                             ;Per sample
TRACKSTRIP ends

Object HoverTrack, HoverTrackID, Primer
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), $ObjPtr(SceneLight)
  VirtualMethod   DrawLamps,        $ObjPtr(D3RasterCamera)
  VirtualMethod   DrawShade,        $ObjPtr(D3RasterCamera), POINTER, DWORD, REAL4
  RedefineMethod  Init,             POINTER
  VirtualMethod   LoadText,         POINTER, DWORD
  StaticMethod    MakeGround
  StaticMethod    MakeGroundMesh,   DWORD, DWORD
  StaticMethod    MakeCity
  StaticMethod    MakeLamps
  StaticMethod    MakeProps
  StaticMethod    MakeSamples
  StaticMethod    MakeStart
  StaticMethod    MakeTrackMeshes
  StaticMethod    MakeTrees
  StaticMethod    MakeTunnels
  StaticMethod    MakeWater
  StaticMethod    SetTheme

  DefineVariable  pTextures,        POINTER,      TEX_COUNT dup(NULL)
  DefineVariable  pUsed,            POINTER,      TEX_SLOTS dup(NULL)  ;Textures of the theme
  DefineVariable  dTheme,           DWORD,        THEME_DESERT
  DefineVariable  r4Grip,           REAL4,        1.0
  DefineVariable  dRangeCount,      DWORD,        0
  DefineVariable  dPointCount,      DWORD,        0
  DefineVariable  dFieldCount,      DWORD,        0
  DefineVariable  dSampleCount,     DWORD,        0
  DefineVariable  dMeshCount,       DWORD,        0
  DefineVariable  dDrawn,           DWORD,        0       ;Meshes in the last picture
  DefineVariable  dCheck,           DWORD,        0       ;Checksum of the text
  DefineVariable  dSeed,            DWORD,        0
  DefineVariable  r4Length,         REAL4,        0.0     ;Length of a lap
  DefineVariable  r4Step,           REAL4,        0.0     ;Distance of the samples
  DefineVariable  pVisible,         POINTER,      TRACK_MAX_MESHES dup(NULL)  ;Meshes in the picture
  DefineVariable  pMemory,          POINTER,      NULL
  DefineVariable  pSamples,         POINTER,      NULL
  DefineVariable  pHeights,         POINTER,      NULL
  DefineVariable  pMeshes,          POINTER,      NULL
  DefineVariable  pVertMem,         POINTER,      NULL
  DefineVariable  pIndexMem,        POINTER,      NULL
  DefineVariable  pNextVert,        POINTER,      NULL
  DefineVariable  pNextIndex,       POINTER,      NULL
  DefineVariable  Points,           TRACKPOINT,   TRACK_MAX_POINTS dup({})
  DefineVariable  Fields,           TRACKFIELD,   TRACK_MAX_FIELDS dup({})
  DefineVariable  Ranges,           TRACKRANGE,   TRACK_MAX_RANGES dup({})
  DefineVariable  Probe,            TRACKSAMPLE,  {}
  DefineVariable  pRoadLight,       POINTER,      NULL    ;ROAD_COLS colors per sample
  DefineVariable  pTrees,           POINTER,      NULL    ;-> SCENETREE
  DefineVariable  dTreeCount,       DWORD,        0
  DefineVariable  dLampCount,       DWORD,        0
  DefineVariable  Lamps,            D3Vector,     LAMP_MAX dup({})
  DefineVariable  Shine,            SCENESHINE,   {}      ;Light for the gliders
  DefineVariable  ShadeVerts,       D3TEXVERTEX,  (SHADE_STEPS + 1)*(SHADE_STEPS + 1) dup({})
  DefineVariable  wShade,           WORD,         SHADE_STEPS*SHADE_STEPS*6 dup(0)
  DefineVariable  cName,            CHR,          64 dup(0)
ObjectEnd

.const
;                         Texture      HalfA  SideA  UpA    HalfB  SideB  UpB    UA    UB    VStep
TrackStrips     TRACKSTRIP {TEX_ROAD,    -1.0,  0.0,  0.0,  -0.5,  0.0,  0.0,   0.0,  0.25, 0.25}    ;ROAD_COLS - 1 strips
                TRACKSTRIP {TEX_ROAD,    -0.5,  0.0,  0.0,   0.0,  0.0,  0.0,   0.25, 0.5,  0.25}
                TRACKSTRIP {TEX_ROAD,     0.0,  0.0,  0.0,   0.5,  0.0,  0.0,   0.5,  0.75, 0.25}
                TRACKSTRIP {TEX_ROAD,     0.5,  0.0,  0.0,   1.0,  0.0,  0.0,   0.75, 1.0,  0.25}
                TRACKSTRIP {TEX_BARRIER, -1.0, -1.2, -4.0,  -1.0, -1.2,  1.3,   0.0,  0.7,  0.5}
                TRACKSTRIP {TEX_BARRIER, -1.0, -1.2,  1.3,  -1.0, -0.4,  1.3,   0.8,  0.95, 0.5}
                TRACKSTRIP {TEX_BARRIER, -1.0, -0.4,  1.3,  -1.0,  0.0,  0.0,   0.95, 0.1,  0.5}
                TRACKSTRIP {TEX_BARRIER,  1.0,  0.0,  0.0,   1.0,  0.4,  1.3,   0.1,  0.95, 0.5}
                TRACKSTRIP {TEX_BARRIER,  1.0,  0.4,  1.3,   1.0,  1.2,  1.3,   0.95, 0.8,  0.5}
                TRACKSTRIP {TEX_BARRIER,  1.0,  1.2,  1.3,   1.0,  1.2, -4.0,   0.7,  0.0,  0.5}
                TRACKSTRIP {TEX_TUNNEL,  -1.0, -1.2,  9.0,  -1.0, -1.2,  1.3,   0.0,  1.0,  0.125}   ;Left wall, inside
                TRACKSTRIP {TEX_TUNNEL,   1.0,  1.2,  9.0,  -1.0, -1.2,  9.0,   0.0,  3.0,  0.125}   ;Ceiling
                TRACKSTRIP {TEX_TUNNEL,   1.0,  1.2,  1.3,   1.0,  1.2,  9.0,   0.0,  1.0,  0.125}   ;Right wall
                TRACKSTRIP {TEX_ROCK,    -1.0, -2.6, -6.0,  -1.0, -2.6, 10.4,   0.0,  0.6,  0.15}    ;Outside
                TRACKSTRIP {TEX_ROCK,    -1.0, -2.6, 10.4,   1.0,  2.6, 10.4,   0.0,  1.2,  0.15}
                TRACKSTRIP {TEX_ROCK,     1.0,  2.6, 10.4,   1.0,  2.6, -6.0,   0.6,  0.0,  0.15}
TRACK_STRIPS        equ   ($ - offset TrackStrips)/sizeof TRACKSTRIP

TrackGroups     DWORD     TEX_ROAD, TEX_BARRIER, TEX_TUNNEL, TEX_ROCK

;Desert, city, ice
TrackThemes     TRACKTHEME {{0, 1, 2, 3, 4, 5, 6, 7, 8, 11, 10}, {0.560, 0.480, -0.675}, \
                            {215.0, 262.0, 300.0}, {134.0, 114.0, 104.0}, {108.0, 150.0, 200.0}, {78.0, 116.0, 188.0}, \
                            {236.0, 206.0, 176.0}, {84.0, 116.0, 150.0}, 0.0, 1.0}
                TRACKTHEME {{0, 1, 12, 13, 4, 5, 6, 7, 16, 11, 10}, {-0.480, 0.620, 0.621}, \
                            {70.0, 56.0, 50.0}, {104.0, 92.0, 88.0}, {84.0, 80.0, 78.0}, {90.0, 86.0, 84.0}, \
                            {104.0, 84.0, 86.0}, {60.0, 62.0, 70.0}, 256.0, 1.0}
                TRACKTHEME {{9, 1, 14, 15, 4, 5, 6, 7, 8, 11, 10}, {0.560, 0.640, 0.526}, \
                            {165.0, 172.0, 176.0}, {142.0, 128.0, 118.0}, {250.0, 244.0, 238.0}, {126.0, 118.0, 114.0}, \
                            {240.0, 206.0, 170.0}, {214.0, 200.0, 188.0}, 0.0, 0.75}

;Pictures of the second pass, see SCENELOOK in Common\SceneLight.inc
TrackLooks      SCENELOOK {offset szSkyDesert, {0.560, 0.480, -0.675}, 60.0, 560.0, \
                           4.6e-4, 1.6e-4, 0.0833333, 0.0101, 0.00143, 0.0100, 0.0790, \
                           0.70, 0.58, 0.34, 0.55, 0.66, 0.42, \
                           {66.0, 58.0, 22.0}, 0.080, 320.0, FALSE, 0.02, 0.26, TRUE}
                SCENELOOK {offset szSkyNight, {-0.480, 0.620, 0.621}, 34.0, 420.0, \
                           9.0e-4, 5.0e-4, 0.0833333, 0.0101, 0.00143, 0.0100, 0.0790, \
                           0.70, 0.50, 0.34, 0.55, 0.66, 0.0, \
                           {24.0, 18.0, 14.0}, 0.050, 120.0, FALSE, 0.14, 0.66, TRUE}
                SCENELOOK {offset szSkyAlpine, {0.560, 0.640, 0.526}, 52.0, 620.0, \
                           4.2e-4, 1.0e-4, 0.0833333, 0.0101, 0.00143, 0.0100, 0.0790, \
                           0.34, 0.34, 0.24, 0.62, 0.70, 0.42, \
                           {74.0, 62.0, 20.0}, 0.060, 320.0, FALSE, 0.09, 0.62, TRUE}
CStr szSkyDesert, "PIC_SKY_DESERT"
CStr szSkyNight, "PIC_SKY_NIGHT"
CStr szSkyAlpine, "PIC_SKY_ALPINE"

align 16
Tk16Abs         DWORD     4 dup(7FFFFFFFh)
r4TkHalf        REAL4     0.5
r4TkOne         REAL4     1.0
r4TkTwo         REAL4     2.0
r4TkThree       REAL4     3.0
r4TkTiny        REAL4     1.0e-6                        ;Protects from a division by zero
r4TkDegree      REAL4     0.01745329
r4TkSampleStep  REAL4     4.0
r4TkRandom      REAL4     1.52587890625e-5              ;1/65536
TkUp            D3Vector  {0.0, 1.0, 0.0}
r4FieldLength   REAL4     14.0                          ;Boost and shield fields
r4FieldBefore   REAL4     7.0                           ;Half of r4FieldLength
r4FieldHalf     REAL4     3.2
r4GrCell        REAL4     10.0                          ;Size of a cell of the ground [m]
r4GrFirst       REAL4     -720.0                        ;First corner of the ground [m]
r4GrBelow       REAL4     2.4                           ;The ground lies so far below the track
r4GrFlat        REAL4     16.0                          ;Flat ground beside the track
r4GrRise        REAL4     60.0                          ;Then it becomes natural here
r4GrSteep       REAL4     0.80                          ;Steeper: rock
r4FarEnd        REAL4     1300.0                        ;Farther meshes are not drawn [m]
r4TkGray        REAL4     0.0062112                     ;1/161: mean value of Soil.jpg and Cliff.jpg

.data
r4TkSunLight    REAL4     3 dup(0.0)                    ;Light of the theme, used while the meshes are made
r4TkAmbient     REAL4     3 dup(0.0)
r4TkGlow        REAL4     0.0
r4TkGround      REAL4     3 dup(0.0)
r4TkStone       REAL4     3 dup(0.0)
r4TkTint        REAL4     3 dup(1.0)                    ;Factors for the next vertices
r4TkMaterial    REAL4     128.0                         ;Their material, MAT_xxx
TkSun           D3Vector  {0.0, 1.0, 0.0}
pTkLamps        POINTER   NULL
dTkLamps        DWORD     0

.code
; --------------------------------------------------------------------------------------------------
; Macros:     VMad, VSub, VCopy, VDot, VCross, VNormal
; Purpose:    Calculate with D3Vectors in memory. The result must not be one of the operands of VCross.
; Note:       They change xmm0, xmm1 and xmm2 only. VDot returns the result in xmm0.

VMad macro Dst:req, VecA:req, VecB:req, Scale:req       ;;Dst = A + B*Scale
  movss xmm2, Scale
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, VecB.Axis
    mulss xmm0, xmm2
    addss xmm0, VecA.Axis
    movss Dst.Axis, xmm0
  endm
endm

VSub macro Dst:req, VecA:req, VecB:req                  ;;Dst = A - B
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, VecA.Axis
    subss xmm0, VecB.Axis
    movss Dst.Axis, xmm0
  endm
endm

VCopy macro Dst:req, Src:req
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, Src.Axis
    movss Dst.Axis, xmm0
  endm
endm

VDot macro VecA:req, VecB:req
  movss xmm0, VecA.r4X
  mulss xmm0, VecB.r4X
  movss xmm1, VecA.r4Y
  mulss xmm1, VecB.r4Y
  addss xmm0, xmm1
  movss xmm1, VecA.r4Z
  mulss xmm1, VecB.r4Z
  addss xmm0, xmm1
endm

VCrossPart macro Dst:req, A1:req, B1:req, A2:req, B2:req
  movss xmm0, A1
  mulss xmm0, B1
  movss xmm1, A2
  mulss xmm1, B2
  subss xmm0, xmm1
  movss Dst, xmm0
endm

VCross macro Dst:req, VecA:req, VecB:req                ;;y x z = x, z x x = y, x x y = z
  VCrossPart Dst.r4X, VecA.r4Y, VecB.r4Z, VecA.r4Z, VecB.r4Y
  VCrossPart Dst.r4Y, VecA.r4Z, VecB.r4X, VecA.r4X, VecB.r4Z
  VCrossPart Dst.r4Z, VecA.r4X, VecB.r4Y, VecA.r4Y, VecB.r4X
endm

VNormal macro Vec:req
  VDot Vec, Vec
  sqrtss xmm0, xmm0
  maxss xmm0, r4TkTiny
  movss xmm1, r4TkOne
  divss xmm1, xmm0
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, Vec.Axis
    mulss xmm0, xmm1
    movss Vec.Axis, xmm0
  endm
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackSmooth
; Purpose:    Smooth step between two limits.
; Arguments:  Arg1: Value.
;             Arg2: Lower limit, result 0.
;             Arg3: Upper limit, result 1.
; Return:     xmm0 = 0..1.

TrackSmooth proc r4Value:REAL4, r4Low:REAL4, r4High:REAL4
  movss xmm0, r4Value
  subss xmm0, r4Low
  movss xmm1, r4High
  subss xmm1, r4Low
  divss xmm0, xmm1
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  minss xmm0, r4TkOne
  movss xmm1, xmm0
  addss xmm1, xmm1
  movss xmm2, r4TkThree
  subss xmm2, xmm1
  mulss xmm2, xmm0
  mulss xmm0, xmm2
  ret
TrackSmooth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackNoise
; Purpose:    Smooth random value of a place.
; Arguments:  Arg1: x.
;             Arg2: z.
;             Arg3: Cells per meter.
;             Arg4: Number of the noise.
; Return:     xmm0 = 0..1.

TrackNoise proc uses xbx, r4X:REAL4, r4Z:REAL4, r4Rate:REAL4, dNumber:DWORD
  local sdX:SDWORD, sdZ:SDWORD, r4FX:REAL4, r4FZ:REAL4, r4Corner[4]:REAL4

  for Item, <X, Z>
    movss xmm0, r4&Item
    mulss xmm0, r4Rate
    addss xmm0, $CReal4(1000.0)                         ;Positive: truncation = floor
    cvttss2si eax, xmm0
    mov sd&Item, eax
    cvtsi2ss xmm1, eax
    subss xmm0, xmm1
    movss xmm1, xmm0
    addss xmm1, xmm1
    movss xmm2, r4TkThree
    subss xmm2, xmm1
    mulss xmm2, xmm0
    mulss xmm0, xmm2
    movss r4F&Item, xmm0
  endm
  xor ebx, ebx
  .while ebx < 4
    mov eax, ebx
    and eax, 1
    add eax, sdX
    mov ecx, ebx
    shr ecx, 1
    add ecx, sdZ
    imul eax, eax, 374761393                            ;Hash of the place: large prime numbers mix the bits
    imul ecx, ecx, 668265263
    add eax, ecx
    imul ecx, dNumber, 1274126177
    add eax, ecx
    mov ecx, eax
    shr ecx, 13
    xor eax, ecx
    imul eax, eax, 1274126177
    mov ecx, eax
    shr ecx, 16
    cvtsi2ss xmm0, ecx
    mulss xmm0, r4TkRandom
    movss r4Corner[4*xbx], xmm0
    inc ebx
  .endw
  movss xmm0, r4Corner[4]
  subss xmm0, r4Corner[0]
  mulss xmm0, r4FX
  addss xmm0, r4Corner[0]
  movss xmm1, r4Corner[12]
  subss xmm1, r4Corner[8]
  mulss xmm1, r4FX
  addss xmm1, r4Corner[8]
  subss xmm1, xmm0
  mulss xmm1, r4FZ
  addss xmm0, xmm1
  ret
TrackNoise endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackRandom
; Purpose:    Random value, the same ones at each start.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: Smallest value.
;             Arg3: Largest value.
; Return:     xmm0 = value.

TrackRandom proc pTrack:POINTER, r4Low:REAL4, r4High:REAL4
  mov xcx, pTrack
  imul eax, [xcx].$Obj(HoverTrack).dSeed, 214013        ;Linear congruential generator, constants of the C runtime library
  add eax, 2531011
  mov [xcx].$Obj(HoverTrack).dSeed, eax
  shr eax, 16
  cvtsi2ss xmm0, eax
  mulss xmm0, r4TkRandom
  movss xmm1, r4High
  subss xmm1, r4Low
  mulss xmm0, xmm1
  addss xmm0, r4Low
  ret
TrackRandom endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackBlend
; Purpose:    Calculate the track between two samples.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: Index of the first sample.
;             Arg3: Position between them, 0..1.
;             Arg4: -> TRACKSAMPLE, result.
; Return:     Nothing.

TrackBlend proc uses xbx xdi xsi, pTrack:POINTER, dIndex:DWORD, r4Part:REAL4, pResult:POINTER
  mov xbx, pTrack
  mov eax, dIndex
  mov xsi, [xbx].$Obj(HoverTrack).pSamples
  lea ecx, [xax + 1]
  .if ecx == [xbx].$Obj(HoverTrack).dSampleCount
    xor ecx, ecx
  .endif
  shl eax, 6                                            ;sizeof TRACKSAMPLE = 64
  shl ecx, 6
  lea xdx, [xsi + xcx]
  add xsi, xax
  mov xdi, pResult
  movss xmm2, r4Part
  xor ecx, ecx
  .while ecx < sizeof(TRACKSAMPLE)
    movss xmm0, REAL4 ptr [xdx + xcx]
    subss xmm0, REAL4 ptr [xsi + xcx]
    mulss xmm0, xmm2
    addss xmm0, REAL4 ptr [xsi + xcx]
    movss REAL4 ptr [xdi + xcx], xmm0
    add ecx, 4
  .endw
  movss xmm0, [xbx].$Obj(HoverTrack).r4Step             ;Not 0 behind the last sample
  mulss xmm0, xmm2
  addss xmm0, [xsi].TRACKSAMPLE.r4At
  movss [xdi].TRACKSAMPLE.r4At, xmm0
  ret
TrackBlend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackAt
; Purpose:    Calculate the track at a distance from the start line.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: Distance, -1 to 2 laps.
;             Arg3: -> TRACKSAMPLE, result.
; Return:     Nothing.

TrackAt proc uses xbx, pTrack:POINTER, r4Distance:REAL4, pResult:POINTER
  local r4Part:REAL4, dIndex:DWORD

  mov xbx, pTrack
  movss xmm0, r4Distance
  movss xmm1, [xbx].$Obj(HoverTrack).r4Length
  xorps xmm2, xmm2
  comiss xmm0, xmm2
  .if CARRY?
    addss xmm0, xmm1
  .endif
  comiss xmm0, xmm1
  .if !CARRY?
    subss xmm0, xmm1
  .endif
  maxss xmm0, xmm2
  divss xmm0, [xbx].$Obj(HoverTrack).r4Step
  cvttss2si eax, xmm0
  mov ecx, [xbx].$Obj(HoverTrack).dSampleCount
  dec ecx
  .if eax > ecx
    mov eax, ecx
  .endif
  mov dIndex, eax
  cvtsi2ss xmm1, eax
  subss xmm0, xmm1
  minss xmm0, r4TkOne
  movss r4Part, xmm0
  invoke TrackBlend, xbx, dIndex, r4Part, pResult
  ret
TrackAt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackInRange
; Purpose:    Check if a place of the track lies in a gap or in a tunnel.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: Place [m].
;             Arg3: RANGE_xxx.
; Return:     eax = TRUE or FALSE.

TrackInRange proc pTrack:POINTER, r4Place:REAL4, dKind:DWORD
  mov xcx, pTrack
  mov edx, [xcx].$Obj(HoverTrack).dRangeCount
  lea xcx, [xcx].$Obj(HoverTrack).Ranges
  movss xmm0, r4Place
  .while edx != 0
    mov eax, dKind
    .if eax == [xcx].TRACKRANGE.dKind
      comiss xmm0, [xcx].TRACKRANGE.r4From
      .if !CARRY?
        comiss xmm0, [xcx].TRACKRANGE.r4To
        .if CARRY?
          mov eax, TRUE
          ret
        .endif
      .endif
    .endif
    add xcx, sizeof TRACKRANGE
    dec edx
  .endw
  xor eax, eax
  ret
TrackInRange endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackFind
; Purpose:    Find the place on the track next to a point.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: -> D3Vector, point. y is not used.
;             Arg3: -> DWORD, sample of the last search. It gets the new one.
;             Arg4: -> TRACKPLACE, result.
; Return:     Nothing.

TrackFind proc uses xbx xdi xsi, pTrack:POINTER, pPoint:POINTER, pIndex:POINTER, pResult:POINTER
  local dTries:DWORD, r4Along:REAL4, r4Part:REAL4, dIndex:DWORD

  mov xbx, pTrack
  mov xdi, pPoint
  mov xcx, pIndex
  m2m dIndex, DWORD ptr [xcx], eax
  mov dTries, 24                                        ;It never moves by more samples in one step
  .while dTries != 0
    mov eax, dIndex
    shl eax, 6
    mov xsi, [xbx].$Obj(HoverTrack).pSamples
    add xsi, xax
    ;Distance along the horizontal direction of the track, in samples
    movss xmm0, [xdi].D3Vector.r4X
    subss xmm0, [xsi].TRACKSAMPLE.Pos.r4X
    mulss xmm0, [xsi].TRACKSAMPLE.T.r4X
    movss xmm1, [xdi].D3Vector.r4Z
    subss xmm1, [xsi].TRACKSAMPLE.Pos.r4Z
    mulss xmm1, [xsi].TRACKSAMPLE.T.r4Z
    addss xmm0, xmm1
    movss xmm1, [xsi].TRACKSAMPLE.T.r4X
    mulss xmm1, xmm1
    movss xmm2, [xsi].TRACKSAMPLE.T.r4Z
    mulss xmm2, xmm2
    addss xmm1, xmm2
    sqrtss xmm1, xmm1
    mulss xmm1, [xbx].$Obj(HoverTrack).r4Step
    divss xmm0, xmm1
    movss r4Along, xmm0
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if CARRY?                                          ;Behind this sample
      .break .if dTries < 8 && dIndex != 0              ;Between two sectors
      .if dIndex == 0
        m2m dIndex, [xbx].$Obj(HoverTrack).dSampleCount, eax
      .endif
      dec dIndex
    .else
      comiss xmm0, r4TkOne
      .break .if CARRY?
      inc dIndex
      mov eax, dIndex
      .if eax == [xbx].$Obj(HoverTrack).dSampleCount
        mov dIndex, 0
      .endif
    .endif
    dec dTries
  .endw
  movss xmm0, r4Along
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  minss xmm0, r4TkOne
  movss r4Part, xmm0
  mov xcx, pIndex
  mov eax, dIndex
  mov DWORD ptr [xcx], eax
  invoke TrackBlend, xbx, dIndex, r4Part, pResult

  ;Side = distance along the horizontal part of R, divided by its length: distance on the surface
  mov xsi, pResult
  movss xmm0, [xdi].D3Vector.r4X
  subss xmm0, [xsi].TRACKPLACE.Sample.Pos.r4X
  mulss xmm0, [xsi].TRACKPLACE.Sample.R.r4X
  movss xmm1, [xdi].D3Vector.r4Z
  subss xmm1, [xsi].TRACKPLACE.Sample.Pos.r4Z
  mulss xmm1, [xsi].TRACKPLACE.Sample.R.r4Z
  addss xmm0, xmm1
  movss xmm1, [xsi].TRACKPLACE.Sample.R.r4X
  mulss xmm1, xmm1
  movss xmm2, [xsi].TRACKPLACE.Sample.R.r4Z
  mulss xmm2, xmm2
  addss xmm1, xmm2
  divss xmm0, xmm1
  movss [xsi].TRACKPLACE.r4Side, xmm0
  mulss xmm0, [xsi].TRACKPLACE.Sample.R.r4Y
  addss xmm0, [xsi].TRACKPLACE.Sample.Pos.r4Y
  movss [xsi].TRACKPLACE.r4Height, xmm0
  ret
TrackFind endp

; ==================================================================================================
;    Meshes
; ==================================================================================================

TrackTint           proto :REAL4
TrackLampLight      proto :POINTER, :POINTER, :POINTER

TkLampPart macro Place:req, Value:req                   ;;Color of the lamps, xmm0 = brightness
  movss xmm1, $CReal4(Value)
  mulss xmm1, xmm0
  addss xmm1, REAL4 ptr [xax + Place]
  movss REAL4 ptr [xax + Place], xmm1
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshBegin
; Purpose:    Start a new mesh.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: Texture, TEX_xxx.
; Return:     xax -> TRACKMESH.
; Note:       A mesh without triangles is not kept, see MeshEnd.

MeshBegin proc pTrack:POINTER, dTexture:DWORD
  mov xcx, pTrack
  mov eax, [xcx].$Obj(HoverTrack).dMeshCount
  imul eax, eax, sizeof TRACKMESH
  add xax, [xcx].$Obj(HoverTrack).pMeshes
  m2m [xax].TRACKMESH.pVerts, [xcx].$Obj(HoverTrack).pNextVert, xdx
  m2m [xax].TRACKMESH.pIndices, [xcx].$Obj(HoverTrack).pNextIndex, xdx
  mov [xax].TRACKMESH.dVerts, 0
  mov [xax].TRACKMESH.dTris, 0
  m2m [xax].TRACKMESH.dTexture, dTexture, edx
  m2m r4TkMaterial, $CReal4(128.0), ecx                 ;MAT_MODEL
  for Item, <0, 1, 2>
    m2m r4TkTint[4*Item], r4TkOne, ecx
  endm
  .if edx == TEX_ROAD
    m2m r4TkMaterial, $CReal4(180.0), ecx               ;MAT_GLOSS
  .elseif edx == TEX_ROCK
    invoke TrackTint, r4TkOne
  .endif
  ret
MeshBegin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackTint
; Purpose:    Set color and material of the ground for the next vertices.
; Arguments:  Arg1: 0 = flat, 1 = steep.
; Return:     Nothing. xax is not changed.

TrackTint proc r4Steep:REAL4
  for Item, <0, 1, 2>
    movss xmm0, r4TkStone[4*Item]
    subss xmm0, r4TkGround[4*Item]
    mulss xmm0, r4Steep
    addss xmm0, r4TkGround[4*Item]
    mulss xmm0, r4TkGray
    movss r4TkTint[4*Item], xmm0
  endm
  movss xmm0, r4Steep
  mulss xmm0, $CReal4(56.0)                             ;MAT_ROCK - MAT_GROUND
  addss xmm0, $CReal4(36.0)                             ;MAT_GROUND
  movss r4TkMaterial, xmm0
  ret
TrackTint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackLampLight
; Purpose:    Add the light of the street lamps.
; Arguments:  Arg1: -> D3Vector, position.
;             Arg2: -> D3Vector, normal vector.
;             Arg3: -> 3 x REAL4: blue, green, red. 256 = color of the texture.
; Return:     Nothing.

TrackLampLight proc uses xbx xdi xsi, pPosition:POINTER, pNormal:POINTER, pColor:POINTER
  local Diff:D3Vector, dLeft:DWORD, r4Square:REAL4

  mov xbx, pPosition
  mov xdi, pNormal
  mov xsi, pTkLamps
  m2m dLeft, dTkLamps, eax
  .while dLeft != 0
    SlSub Diff, [xsi].D3Vector, [xbx].D3Vector
    SlDot Diff, Diff
    maxss xmm0, $CReal4(20.0)                           ;Not brighter directly at the lamp [m^2]
    movss r4Square, xmm0
    comiss xmm0, $CReal4(2500.0)                        ;Too far away: 50 m
    .if CARRY?
      SlDot Diff, [xdi].D3Vector
      xorps xmm1, xmm1
      comiss xmm0, xmm1
      .if !CARRY?
        mulss xmm0, $CReal4(170.0)                      ;Almost 3.0 below them: the street is dark
        movss xmm1, r4Square
        divss xmm0, xmm1
        sqrtss xmm1, xmm1
        divss xmm0, xmm1
        mov xax, pColor
        TkLampPart 0, 118.0                             ;Warm white
        TkLampPart 4, 184.0
        TkLampPart 8, 236.0
      .endif
    .endif
    add xsi, sizeof D3Vector
    dec dLeft
  .endw
  ret
TrackLampLight endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshVertex
; Purpose:    Add a vertex to a mesh and light it.
; Arguments:  Arg1: -> TRACKMESH.
;             Arg2: -> D3Vector, position.
;             Arg3: -> D3Vector, normal vector.
;             Arg4-5: Texture coordinates.
; Return:     Nothing.

MeshVertex proc uses xbx xdi xsi, pMesh:POINTER, pPosition:POINTER, pNormal:POINTER, r4U:REAL4, r4V:REAL4
  mov xsi, pMesh
  mov xbx, pPosition
  mov xdi, [xsi].TRACKMESH.pVerts
  mov eax, [xsi].TRACKMESH.dVerts
  inc [xsi].TRACKMESH.dVerts
  imul eax, eax, sizeof D3TEXVERTEX
  add xdi, xax
  VCopy [xdi].D3TEXVERTEX, [xbx].D3Vector
  m2m [xdi].D3TEXVERTEX.r4U, r4U, eax
  m2m [xdi].D3TEXVERTEX.r4V, r4V, eax
  mov xbx, pNormal
  VDot [xbx].D3Vector, TkSun
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  for Item, <0, 1, 2>
    movss xmm1, r4TkSunLight[4*Item]
    mulss xmm1, xmm0
    addss xmm1, r4TkAmbient[4*Item]
    movss [xdi + 4*Item].D3TEXVERTEX.r4B1, xmm1
  endm
  .if dTkLamps != 0
    invoke TrackLampLight, pPosition, pNormal, addr [xdi].D3TEXVERTEX.r4B1
  .endif
  for Item, <0, 1, 2>
    movss xmm1, [xdi + 4*Item].D3TEXVERTEX.r4B1
    mulss xmm1, r4TkTint[4*Item]
    movss [xdi + 4*Item].D3TEXVERTEX.r4B1, xmm1
  endm
  SetMaterial xdi, r4TkMaterial
  ret
MeshVertex endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshGlow
; Purpose:    Set the brightness of the last vertices of a mesh.
; Arguments:  Arg1: -> TRACKMESH.
;             Arg2: First vertex.
;             Arg3: Brightness, 256 = color of the texture.
; Return:     Nothing.

MeshGlow proc pMesh:POINTER, dFirst:DWORD, r4Bright:REAL4
  mov xcx, pMesh
  mov edx, [xcx].TRACKMESH.dVerts
  sub edx, dFirst
  imul eax, dFirst, sizeof D3TEXVERTEX
  add xax, [xcx].TRACKMESH.pVerts
  movss xmm0, r4Bright
  .while edx != 0
    movss [xax].D3TEXVERTEX.r4B1, xmm0
    movss [xax].D3TEXVERTEX.r4G1, xmm0
    movss [xax].D3TEXVERTEX.r4R1, xmm0
    add xax, sizeof D3TEXVERTEX
    dec edx
  .endw
  ret
MeshGlow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshTri
; Purpose:    Add a triangle to a mesh. The corners are clockwise, seen from the front.
; Arguments:  Arg1: -> TRACKMESH.
;             Arg2-4: Numbers of the vertices.
; Return:     Nothing.

MeshTri proc pMesh:POINTER, dCornerA:DWORD, dCornerB:DWORD, dCornerC:DWORD
  ?mov ecx, pMesh
  mov eax, [xcx].TRACKMESH.dTris
  inc [xcx].TRACKMESH.dTris
  imul eax, eax, 6                                      ;6 = 3 indices of 2 bytes
  add xax, [xcx].TRACKMESH.pIndices
  mov ecx, dCornerA
  mov WORD ptr [xax], cx
  mov ecx, dCornerB
  mov WORD ptr [xax + 2], cx
  mov ecx, dCornerC
  mov WORD ptr [xax + 4], cx
  ret
MeshTri endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshEnd
; Purpose:    Finish a mesh: calculate the sphere around it and keep its memory.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: -> TRACKMESH.
; Return:     Nothing.

MeshEnd proc uses xbx xdi xsi, pTrack:POINTER, pMesh:POINTER
  local Lowest:D3Vector, Highest:D3Vector, Diff:D3Vector, r4Max:REAL4

  mov xbx, pTrack
  mov xsi, pMesh
  .if [xsi].TRACKMESH.dTris != 0
    mov xdi, [xsi].TRACKMESH.pVerts
    VCopy Lowest, [xdi].D3TEXVERTEX
    VCopy Highest, [xdi].D3TEXVERTEX
    mov ecx, [xsi].TRACKMESH.dVerts
    .while ecx != 0
      for Axis, <r4X, r4Y, r4Z>
        movss xmm0, [xdi].D3TEXVERTEX.Axis
        movss xmm1, xmm0
        minss xmm0, Lowest.Axis
        maxss xmm1, Highest.Axis
        movss Lowest.Axis, xmm0
        movss Highest.Axis, xmm1
      endm
      add xdi, sizeof D3TEXVERTEX
      dec ecx
    .endw
    VMad Diff, Highest, Lowest, r4TkOne
    for Axis, <r4X, r4Y, r4Z>
      movss xmm0, Diff.Axis
      mulss xmm0, r4TkHalf
      movss [xsi].TRACKMESH.Middle.Axis, xmm0
    endm
    VSub Diff, Highest, [xsi].TRACKMESH.Middle
    VDot Diff, Diff
    sqrtss xmm0, xmm0
    movss [xsi].TRACKMESH.r4Radius, xmm0

    imul eax, [xsi].TRACKMESH.dVerts, sizeof D3TEXVERTEX
    add xax, [xsi].TRACKMESH.pVerts
    mov [xbx].$Obj(HoverTrack).pNextVert, xax
    sub xax, [xbx].$Obj(HoverTrack).pVertMem
    imul ecx, [xsi].TRACKMESH.dTris, 6                  ;6 = 3 indices of 2 bytes
    add xcx, [xsi].TRACKMESH.pIndices
    mov [xbx].$Obj(HoverTrack).pNextIndex, xcx
    sub xcx, [xbx].$Obj(HoverTrack).pIndexMem
    ;The next mesh has at most 4096 vertices. Without space the last mesh is used again
    .if [xbx].$Obj(HoverTrack).dMeshCount < TRACK_MAX_MESHES - 2 && \
        eax < TRACK_VERT_BYTES - 4096*sizeof(D3TEXVERTEX) && ecx < TRACK_INDEX_BYTES - 65536
      inc [xbx].$Obj(HoverTrack).dMeshCount
    .else
      m2m [xbx].$Obj(HoverTrack).pNextVert, [xsi].TRACKMESH.pVerts, xax
      m2m [xbx].$Obj(HoverTrack).pNextIndex, [xsi].TRACKMESH.pIndices, xax
    .endif
  .endif
  ret
MeshEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshPoint
; Purpose:    Calculate a point in the system of a sample.
; Arguments:  Arg1: -> D3Vector, result.
;             Arg2: -> TRACKSAMPLE.
;             Arg3: Distance to the right.
;             Arg4: Distance up.
;             Arg5: Distance along the track.
; Return:     Nothing.

MeshPoint proc uses xbx xdi, pResult:POINTER, pSample:POINTER, r4Side:REAL4, r4Up:REAL4, r4Ahead:REAL4
  mov xbx, pSample
  mov xdi, pResult
  VMad [xdi].D3Vector, [xbx].TRACKSAMPLE.Pos, [xbx].TRACKSAMPLE.R, r4Side
  VMad [xdi].D3Vector, [xdi].D3Vector, [xbx].TRACKSAMPLE.U, r4Up
  VMad [xdi].D3Vector, [xdi].D3Vector, [xbx].TRACKSAMPLE.T, r4Ahead
  ret
MeshPoint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshBox
; Purpose:    Add a box to a mesh.
; Arguments:  Arg1: -> TRACKMESH.
;             Arg2: -> TRACKSAMPLE, system of the box.
;             Arg3: -> 6 x REAL4: Side0, Up0, Ahead0, Side1, Up1, Ahead1.
;             Arg4: Texture repetitions per meter.
; Return:     Nothing.

.const
BoxCorners      BYTE      0, 2, 3, 1,  5, 7, 6, 4,  4, 6, 2, 0,  1, 3, 7, 5,  2, 6, 7, 3,  4, 0, 1, 5
.code

MeshBox proc uses xbx xdi xsi, pMesh:POINTER, pSample:POINTER, pSize:POINTER, r4Rate:REAL4
  local Corners[8]:D3Vector, Edge1:D3Vector, Edge2:D3Vector, Normal:D3Vector
  local dFirst:DWORD, dFace:DWORD, r4U:REAL4, r4V:REAL4, r4LenU:REAL4, r4LenV:REAL4
  local r4Side:REAL4, r4Up:REAL4, r4Ahead:REAL4, dSecond:DWORD, dThird:DWORD, dFourth:DWORD, pPoint:POINTER

  mov xsi, pSize
  xor ebx, ebx
  lea xdi, Corners
  .while ebx < 8                                        ;Bit 0: side, bit 1: up, bit 2: ahead
    xor eax, eax
    test ebx, 1
    .if !ZERO?
      mov eax, 12                                       ;12 = 3 REAL4: the second corner of the box
    .endif
    m2m r4Side, REAL4 ptr [xsi + xax], ecx
    xor eax, eax
    test ebx, 2
    .if !ZERO?
      mov eax, 12
    .endif
    m2m r4Up, REAL4 ptr [xsi + xax + 4], ecx
    xor eax, eax
    test ebx, 4
    .if !ZERO?
      mov eax, 12
    .endif
    m2m r4Ahead, REAL4 ptr [xsi + xax + 8], ecx
    invoke MeshPoint, xdi, pSample, r4Side, r4Up, r4Ahead
    add xdi, sizeof D3Vector
    inc ebx
  .endw

  mov dFace, 0
  .while dFace < 6                                      ;6 sides of the box
    mov eax, dFace
    lea xsi, BoxCorners
    lea xsi, [xsi + 4*xax]
    lea xbx, Corners
    movzx eax, BYTE ptr [xsi]
    imul eax, eax, sizeof D3Vector
    movzx ecx, BYTE ptr [xsi + 1]
    imul ecx, ecx, sizeof D3Vector
    movzx edx, BYTE ptr [xsi + 3]
    imul edx, edx, sizeof D3Vector
    lea xdi, [xbx + xax]
    add xcx, xbx
    add xdx, xbx
    VSub Edge1, [xcx].D3Vector, [xdi].D3Vector
    VSub Edge2, [xdx].D3Vector, [xdi].D3Vector
    VCross Normal, Edge1, Edge2
    VNormal Normal
    VDot Edge1, Edge1
    sqrtss xmm0, xmm0
    mulss xmm0, r4Rate
    movss r4LenV, xmm0
    VDot Edge2, Edge2
    sqrtss xmm0, xmm0
    mulss xmm0, r4Rate
    movss r4LenU, xmm0
    mov xcx, pMesh
    m2m dFirst, [xcx].TRACKMESH.dVerts, eax
    xor ebx, ebx
    .while ebx < 4
      movzx eax, BYTE ptr [xsi + xbx]
      imul eax, eax, sizeof D3Vector
      lea xcx, Corners
      add xcx, xax
      mov pPoint, xcx
      mov r4U, 0
      mov r4V, 0
      .if ebx == 1 || ebx == 2
        m2m r4V, r4LenV, eax
      .endif
      .if ebx >= 2
        m2m r4U, r4LenU, eax
      .endif
      invoke MeshVertex, pMesh, pPoint, addr Normal, r4U, r4V
      inc ebx
    .endw
    mov eax, dFirst
    inc eax
    mov dSecond, eax
    inc eax
    mov dThird, eax
    inc eax
    mov dFourth, eax
    invoke MeshTri, pMesh, dFirst, dSecond, dThird
    invoke MeshTri, pMesh, dFirst, dThird, dFourth
    inc dFace
  .endw
  ret
MeshBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshColumn
; Purpose:    Add a column with 12 sides to a mesh: part of a rock or of a cactus.
; Arguments:  Arg1: -> TRACKMESH.
;             Arg2: -> D3Vector, middle of the bottom.
;             Arg3-4: Radius at the bottom and at the top.
;             Arg5: Height.
;             Arg6: Turn [rad].
;             Arg7: Texture repetitions per meter of height.
; Return:     Nothing.

COLUMN_SIDES        equ   12                            ;Used as REAL4 below too

MeshColumn proc uses xbx xdi xsi, pMesh:POINTER, pBase:POINTER, r4Low:REAL4, r4High:REAL4, r4Tall:REAL4, \
                                  r4Turn:REAL4, r4Rate:REAL4
  local Point:D3Vector, Normal:D3Vector, r4Sin:REAL4, r4Cos:REAL4, dSide:DWORD, dFirst:DWORD, r4U:REAL4, r4V:REAL4
  local dCornerA:DWORD, dCornerB:DWORD, dCornerC:DWORD

  mov xsi, pBase
  mov xdi, pMesh
  m2m dFirst, [xdi].TRACKMESH.dVerts, eax
  mov dSide, 0
  .while dSide <= COLUMN_SIDES
    fldpi
    fadd st(0), st(0)
    fimul dSide
    fdiv $CReal4(12.0)                                  ;COLUMN_SIDES
    fadd r4Turn
    fsincos
    fstp r4Cos
    fstp r4Sin
    cvtsi2ss xmm0, dSide
    mulss xmm0, $CReal4(0.1666667)
    movss r4U, xmm0
    m2m Normal.r4X, r4Sin, eax
    m2m Normal.r4Z, r4Cos, eax
    m2m Normal.r4Y, $CReal4(0.2), eax
    for Item, <Low, High>
      movss xmm0, r4Sin
      mulss xmm0, r4&Item
      addss xmm0, [xsi].D3Vector.r4X
      movss Point.r4X, xmm0
      movss xmm0, r4Cos
      mulss xmm0, r4&Item
      addss xmm0, [xsi].D3Vector.r4Z
      movss Point.r4Z, xmm0
      movss xmm0, [xsi].D3Vector.r4Y
      mov r4V, 0
      ifidn <Item>, <High>
        addss xmm0, r4Tall
        movss xmm1, r4Tall
        mulss xmm1, r4Rate
        movss r4V, xmm1
      endif
      movss Point.r4Y, xmm0
      invoke MeshVertex, xdi, addr Point, addr Normal, r4U, r4V
    endm
    inc dSide
  .endw
  ;Top
  mov dSide, 0
  .while dSide < COLUMN_SIDES
    imul eax, dSide, 2
    inc eax
    add eax, dFirst
    imul eax, eax, sizeof D3TEXVERTEX
    add xax, [xdi].TRACKMESH.pVerts
    mov xbx, xax
    VCopy Point, [xbx].D3TEXVERTEX
    m2m r4U, [xbx].D3TEXVERTEX.r4U, eax
    invoke MeshVertex, xdi, addr Point, offset TkUp, r4U, r4V
    inc dSide
  .endw
  mov dSide, 0
  .while dSide < COLUMN_SIDES
    mov eax, dSide
    add eax, eax
    add eax, dFirst
    mov dCornerA, eax
    inc eax
    mov dCornerB, eax
    inc eax
    mov dCornerC, eax
    invoke MeshTri, xdi, dCornerA, dCornerC, dCornerB
    inc dCornerA
    inc dCornerC
    mov eax, dCornerC
    dec eax
    mov dCornerB, eax
    invoke MeshTri, xdi, dCornerA, dCornerB, dCornerC
    .if dSide >= 2
      mov eax, dFirst
      add eax, 2*COLUMN_SIDES + 2
      mov dCornerA, eax
      add eax, dSide
      mov dCornerC, eax
      dec eax
      mov dCornerB, eax
      invoke MeshTri, xdi, dCornerA, dCornerB, dCornerC
    .endif
    inc dSide
  .endw
  ret
MeshColumn endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshRock
; Purpose:    Add a boulder to a mesh: a ball with an irregular surface.
; Arguments:  Arg1: -> TRACKMESH.
;             Arg2: -> D3Vector, middle.
;             Arg3: Radius.
; Return:     Nothing.

ROCK_COLS           equ   14
ROCK_ROWS           equ   8

MeshRock proc uses xbx xdi, pMesh:POINTER, pMiddle:POINTER, r4Radius:REAL4
  local Dir:D3Vector, Point:D3Vector, dCol:DWORD, dRow:DWORD, r4Out:REAL4, r4X:REAL4, r4Z:REAL4, r4U:REAL4, r4V:REAL4, r4Far:REAL4
  local dCornerA:DWORD, dCornerB:DWORD, dCornerC:DWORD, dCornerD:DWORD

  mov xbx, pMiddle
  mov xdi, pMesh
  mov dRow, 0
  .while dRow <= ROCK_ROWS
    mov dCol, 0
    .while dCol <= ROCK_COLS
      fldpi
      fimul dRow
      fmul $CReal4(0.125)                               ;1/ROCK_ROWS
      fsincos
      fchs
      fstp Dir.r4Y                                      ;Row 0: lowest point
      fstp r4Out
      fldpi
      fadd st(0), st(0)
      mov eax, dCol
      .if eax == ROCK_COLS                              ;The same corner as in column 0
        xor eax, eax
      .endif
      mov dCornerA, eax
      fimul dCornerA
      fdiv $CReal4(14.0)                                ;ROCK_COLS
      fsincos
      fmul r4Out
      fstp Dir.r4Z
      fmul r4Out
      fstp Dir.r4X
      movss xmm0, Dir.r4X                               ;The noise depends on the direction
      mulss xmm0, $CReal4(1.3)
      addss xmm0, Dir.r4Y
      addss xmm0, [xbx].D3Vector.r4X
      movss r4X, xmm0
      movss xmm0, Dir.r4Z
      mulss xmm0, $CReal4(1.3)
      subss xmm0, Dir.r4Y
      addss xmm0, [xbx].D3Vector.r4Z
      movss r4Z, xmm0
      invoke TrackNoise, r4X, r4Z, r4TkOne, 11          ;11 = number of the noise
      mulss xmm0, $CReal4(0.70)
      addss xmm0, $CReal4(0.62)
      mulss xmm0, r4Radius
      movss r4Far, xmm0
      VMad Point, [xbx].D3Vector, Dir, r4Far
      cvtsi2ss xmm0, dCol
      mulss xmm0, $CReal4(0.0357143)                    ;Half a texture around the boulder
      movss r4U, xmm0
      cvtsi2ss xmm0, dRow
      mulss xmm0, $CReal4(-0.03)
      movss r4V, xmm0
      invoke MeshVertex, xdi, addr Point, addr Dir, r4U, r4V
      .if dCol != 0 && dRow != 0
        mov eax, [xdi].TRACKMESH.dVerts
        dec eax
        mov dCornerC, eax
        dec eax
        mov dCornerB, eax
        sub eax, ROCK_COLS + 1
        mov dCornerA, eax
        inc eax
        mov dCornerD, eax
        invoke MeshTri, xdi, dCornerA, dCornerC, dCornerB
        invoke MeshTri, xdi, dCornerA, dCornerD, dCornerC
      .endif
      inc dCol
    .endw
    inc dRow
  .endw
  ret
MeshRock endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MeshPad
; Purpose:    Add a mesh that lies on the road.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: Texture, TEX_xxx.
;             Arg3: First place on the track.
;             Arg4: Length.
;             Arg5: Middle, distance from the center of the track.
;             Arg6: Half width.
;             Arg7: Texture repetitions along the track.
; Return:     Nothing.

PAD_STEPS           equ   4

MeshPad proc uses xbx xdi, pTrack:POINTER, dTexture:DWORD, r4At:REAL4, r4Long:REAL4, r4Side:REAL4, r4Half:REAL4, r4Repeat:REAL4
  local Sample:TRACKSAMPLE, Point:D3Vector, r4Place:REAL4, r4V:REAL4, r4Pos:REAL4, dStep:DWORD, dCornerA:DWORD, dCornerB:DWORD, dCornerC:DWORD, dCornerD:DWORD

  mov xdi, $invoke(MeshBegin, pTrack, dTexture)
  mov dStep, 0
  .while dStep <= PAD_STEPS
    cvtsi2ss xmm0, dStep
    mulss xmm0, $CReal4(0.25)
    movss xmm1, xmm0
    mulss xmm1, r4Repeat
    movss r4V, xmm1
    mulss xmm0, r4Long
    addss xmm0, r4At
    movss r4Place, xmm0
    invoke TrackAt, pTrack, r4Place, addr Sample
    movss xmm0, r4Side
    subss xmm0, r4Half
    movss r4Pos, xmm0
    invoke MeshPoint, addr Point, addr Sample, r4Pos, $CReal4(0.07), $CReal4(0.0)
    invoke MeshVertex, xdi, addr Point, addr Sample.U, $CReal4(0.0), r4V
    movss xmm0, r4Side
    addss xmm0, r4Half
    movss r4Pos, xmm0
    invoke MeshPoint, addr Point, addr Sample, r4Pos, $CReal4(0.07), $CReal4(0.0)
    invoke MeshVertex, xdi, addr Point, addr Sample.U, $CReal4(1.0), r4V
    .if dStep != 0
      mov eax, dStep
      add eax, eax
      mov dCornerB, eax
      inc eax
      mov dCornerC, eax
      sub eax, 3
      mov dCornerA, eax
      inc eax
      mov dCornerD, eax
      invoke MeshTri, xdi, dCornerA, dCornerB, dCornerC
      invoke MeshTri, xdi, dCornerA, dCornerC, dCornerD
    .endif
    inc dStep
  .endw
  .if r4TkGlow != 0
    invoke MeshGlow, xdi, 0, r4TkGlow
  .endif
  invoke MeshEnd, pTrack, xdi
  ret
MeshPad endp

; ==================================================================================================
;    HoverTrack implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.Done, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  .while ebx < TEX_COUNT
    .if [xsi + sizeof(POINTER)*xbx].$Obj(HoverTrack).pTextures != NULL
      invoke VirtualFree, [xsi + sizeof(POINTER)*xbx].$Obj(HoverTrack).pTextures, 0, MEM_RELEASE
      m2z [xsi + sizeof(POINTER)*xbx].$Obj(HoverTrack).pTextures
    .endif
    inc ebx
  .endw
  .if [xsi].pMemory != NULL
    invoke VirtualFree, [xsi].pMemory, 0, MEM_RELEASE
    m2z [xsi].pMemory
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.Draw
; Purpose:    Draw all meshes in the view of the camera and the trees.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> SceneLight.
; Return:     Nothing.

Method HoverTrack.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pLight:$ObjPtr(SceneLight)
  local Diff:D3Vector, r4TanX:REAL4, r4TanY:REAL4, r4LenX:REAL4, r4LenY:REAL4, r4Depth:REAL4, dLeft:DWORD
  local pTexture:POINTER

  SetObject xsi
  mov xdi, pCam
  mov [xsi].dDrawn, 0

  ;A sphere is outside if |x| - z*tan > radius*sqrt(1 + tan^2)
  movss xmm0, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4TanY, xmm0
  cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
  cvtsi2ss xmm2, [xdi].$Obj(D3RasterCamera).dSizeY
  divss xmm1, xmm2
  mulss xmm0, xmm1
  movss r4TanX, xmm0
  for Item, <X, Y>
    movss xmm0, r4Tan&Item
    mulss xmm0, xmm0
    addss xmm0, r4TkOne
    sqrtss xmm0, xmm0
    movss r4Len&Item, xmm0
  endm

  mov xbx, [xsi].pMeshes
  m2m dLeft, [xsi].dMeshCount, eax
  .while dLeft != 0
    VSub Diff, [xbx].TRACKMESH.Middle, [xdi].$Obj(D3RasterCamera).Displacement
    VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
    movss r4Depth, xmm0
    addss xmm0, [xbx].TRACKMESH.r4Radius
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    jbe @@Next
    movss xmm0, r4Depth
    subss xmm0, [xbx].TRACKMESH.r4Radius
    comiss xmm0, r4FarEnd
    ja @@Next
    for Item, <X, Y>
      VDot Diff, [xdi].$Obj(D3RasterCamera).Vectron&Item&.Vt
      andps xmm0, OWORD ptr Tk16Abs
      movss xmm1, r4Depth
      mulss xmm1, r4Tan&Item
      subss xmm0, xmm1
      movss xmm1, [xbx].TRACKMESH.r4Radius
      mulss xmm1, r4Len&Item
      comiss xmm0, xmm1
      ja @@Next
    endm
    ;Insert it into the list, sorted by the distance: hidden pixels are not calculated then. The
    ;ground comes last, because it lies below the track
    movss xmm0, r4Depth
    .if [xbx].TRACKMESH.dTexture <= TEX_ROCK
      addss xmm0, r4FarEnd
      addss xmm0, r4FarEnd
    .endif
    movss [xbx].TRACKMESH.r4Near, xmm0
    mov ecx, [xsi].dDrawn
    .while ecx != 0
      mov xax, [xsi + sizeof(POINTER)*xcx - sizeof(POINTER)].$Obj(HoverTrack).pVisible
      comiss xmm0, [xax].TRACKMESH.r4Near
      .break .if !CARRY?
      mov [xsi + sizeof(POINTER)*xcx].$Obj(HoverTrack).pVisible, xax
      dec ecx
    .endw
    mov [xsi + sizeof(POINTER)*xcx].$Obj(HoverTrack).pVisible, xbx
    inc [xsi].dDrawn
@@Next:
    add xbx, sizeof TRACKMESH
    dec dLeft
  .endw
  mov dLeft, 0
  .while TRUE
    mov eax, dLeft
    .break .if eax >= [xsi].dDrawn
    mov xbx, [xsi + sizeof(POINTER)*xax].$Obj(HoverTrack).pVisible
    mov eax, [xbx].TRACKMESH.dTexture
    m2m pTexture, [xsi + sizeof(POINTER)*xax].$Obj(HoverTrack).pUsed, xcx
    OCall xdi::D3RasterCamera.DrawMesh, [xbx].TRACKMESH.pVerts, [xbx].TRACKMESH.dVerts, \
                                        [xbx].TRACKMESH.pIndices, [xbx].TRACKMESH.dTris, pTexture
    inc dLeft
  .endw

  .if [xsi].dTreeCount != 0
    mov xdi, pLight
    OCall xdi::SceneLight.AddTrees, pCam, [xsi].pTrees, [xsi].dTreeCount
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.DrawLamps
; Purpose:    Add the light around the street lamps to the finished picture.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method HoverTrack.DrawLamps, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  SetObject xsi
  lea xdi, [xsi].Lamps
  xor ebx, ebx
  .while ebx < [xsi].dLampCount
    invoke GlowLight, pCam, xdi, $CReal4(5.5), 00FFDCA8h, 240 ;Warm white
    add xdi, sizeof D3Vector
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.DrawShade
; Purpose:    Draw the soft shadow directly below a glider: a part of the road with darker corners.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> TRACKSAMPLE, position and axes of the glider.
;             Arg3: Sample of the track next to it.
;             Arg4: Strength, 0..1.
; Return:     Nothing.

Method HoverTrack.DrawShade, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pAxes:POINTER, dIndex:DWORD, r4Strength:REAL4
  local Diff:D3Vector, r4Along:REAL4, r4Side:REAL4, dCol:DWORD, dRow:DWORD, r4At:REAL4, r4Part:REAL4, r4U:REAL4, sdStep:SDWORD
  local pFirst:POINTER, pSecond:POINTER, Point:D3Vector, Other:D3Vector, r4Across:REAL4, r4Shade:REAL4, dStrip:DWORD, r4Mix:REAL4
  local pLight1:POINTER, pLight2:POINTER

  SetObject xsi
  mov xbx, pAxes
  mov eax, dIndex
  shl eax, 6                                            ;sizeof TRACKSAMPLE = 64
  add xax, [xsi].pSamples
  mov xdi, xax
  VSub Diff, [xbx].TRACKSAMPLE.Pos, [xdi].TRACKSAMPLE.Pos
  VDot Diff, [xdi].TRACKSAMPLE.T
  divss xmm0, [xsi].r4Step
  movss r4Along, xmm0
  VDot Diff, [xdi].TRACKSAMPLE.R
  movss r4Side, xmm0

  lea xdi, [xsi].ShadeVerts
  mov dRow, 0
  .while dRow <= SHADE_STEPS
    mov dCol, 0
    .while dCol <= SHADE_STEPS
      ;Place on the road: samples before and behind it
      cvtsi2ss xmm0, dRow
      subss xmm0, r4TkThree                             ;SHADE_STEPS/2
      mulss xmm0, $CReal4(1.35)                         ;Size of a cell [m]
      divss xmm0, [xsi].r4Step
      addss xmm0, r4Along
      movss r4At, xmm0
      cvttss2si eax, xmm0
      cvtsi2ss xmm1, eax
      comiss xmm0, xmm1
      .if CARRY?                                        ;Round down
        dec eax
        cvtsi2ss xmm1, eax
      .endif
      subss xmm0, xmm1
      movss r4Part, xmm0
      add eax, dIndex
      .if SDWORD ptr eax < 0
        add eax, [xsi].dSampleCount
      .elseif eax >= [xsi].dSampleCount
        sub eax, [xsi].dSampleCount
      .endif
      mov ecx, eax
      inc ecx
      .if ecx >= [xsi].dSampleCount
        xor ecx, ecx
      .endif
      imul edx, eax, ROAD_COLS*sizeof(D3Vector)
      add xdx, [xsi].pRoadLight
      mov pLight1, xdx
      imul edx, ecx, ROAD_COLS*sizeof(D3Vector)
      add xdx, [xsi].pRoadLight
      mov pLight2, xdx
      shl eax, 6                                        ;sizeof TRACKSAMPLE = 64
      add xax, [xsi].pSamples
      mov pFirst, xax
      shl ecx, 6
      add xcx, [xsi].pSamples
      mov pSecond, xcx
      movss xmm1, [xcx].TRACKSAMPLE.r4Gap
      addss xmm1, [xax].TRACKSAMPLE.r4Gap
      xorps xmm0, xmm0
      comiss xmm1, xmm0
      .if !ZERO?                                        ;No road here
        ExitMethod
      .endif
      cvtsi2ss xmm0, dCol
      subss xmm0, r4TkThree                             ;SHADE_STEPS/2
      mulss xmm0, $CReal4(1.35)
      addss xmm0, r4Side
      movss xmm1, [xax].TRACKSAMPLE.r4Half
      divss xmm0, xmm1
      maxss xmm0, $CReal4(-1.0)
      minss xmm0, r4TkOne
      movss r4Across, xmm0
      ;Straight lines between the samples like the road
      mulss xmm0, xmm1
      movss r4U, xmm0
      VMad Point, [xax].TRACKSAMPLE.Pos, [xax].TRACKSAMPLE.R, r4U
      VMad Point, Point, [xax].TRACKSAMPLE.U, $CReal4(0.04) ;[m]
      movss xmm0, r4Across
      mulss xmm0, [xcx].TRACKSAMPLE.r4Half
      movss r4U, xmm0
      VMad Other, [xcx].TRACKSAMPLE.Pos, [xcx].TRACKSAMPLE.R, r4U
      VMad Other, Other, [xcx].TRACKSAMPLE.U, $CReal4(0.04)
      VSub Diff, Other, Point
      VMad [xdi].D3TEXVERTEX, Point, Diff, r4Part
      movss xmm0, r4Across
      addss xmm0, r4TkOne
      mulss xmm0, r4TkHalf
      movss [xdi].D3TEXVERTEX.r4U, xmm0
      mulss xmm0, $CReal4(4.0)                          ;ROAD_COLS - 1
      cvttss2si eax, xmm0
      .if eax > ROAD_COLS - 2
        mov eax, ROAD_COLS - 2
      .endif
      cvtsi2ss xmm1, eax
      subss xmm0, xmm1
      movss r4Mix, xmm0
      imul eax, eax, sizeof D3Vector
      mov dStrip, eax
      mov eax, dIndex
      and eax, 15                                       ;The texture is repeated every 4 samples
      cvtsi2ss xmm0, eax
      addss xmm0, r4At
      mulss xmm0, $CReal4(0.25)
      movss [xdi].D3TEXVERTEX.r4V, xmm0
      SetMaterial xdi, $CReal4(180.0)                   ;MAT_GLOSS
      ;Shadow: an ellipse in the direction of the glider
      VSub Diff, [xdi].D3TEXVERTEX, [xbx].TRACKSAMPLE.Pos
      VDot Diff, [xbx].TRACKSAMPLE.R
      mulss xmm0, $CReal4(0.385)                        ;1/2.6 m
      mulss xmm0, xmm0
      movss r4Shade, xmm0
      VDot Diff, [xbx].TRACKSAMPLE.T
      mulss xmm0, $CReal4(0.2632)                       ;1/3.8 m
      mulss xmm0, xmm0
      addss xmm0, r4Shade
      movss xmm1, r4TkOne
      subss xmm1, xmm0
      xorps xmm0, xmm0
      maxss xmm1, xmm0
      mulss xmm1, r4Strength
      movss xmm0, r4TkOne
      subss xmm0, xmm1
      movss r4Shade, xmm0
      mov xax, pLight1
      mov ecx, dStrip
      add xax, xcx
      mov xdx, pLight2
      add xdx, xcx
      for Item, <0, 4, 8>                               ;;Light of the road between 4 points
        movss xmm0, REAL4 ptr [xax + Item + sizeof(D3Vector)]
        subss xmm0, REAL4 ptr [xax + Item]
        mulss xmm0, r4Mix
        addss xmm0, REAL4 ptr [xax + Item]
        movss xmm1, REAL4 ptr [xdx + Item + sizeof(D3Vector)]
        subss xmm1, REAL4 ptr [xdx + Item]
        mulss xmm1, r4Mix
        addss xmm1, REAL4 ptr [xdx + Item]
        subss xmm1, xmm0
        mulss xmm1, r4Part
        addss xmm0, xmm1
        mulss xmm0, r4Shade
        movss [xdi + Item].D3TEXVERTEX.r4B1, xmm0
      endm
      add xdi, sizeof D3TEXVERTEX
      inc dCol
    .endw
    inc dRow
  .endw
  mov xdi, pCam
  OCall xdi::D3RasterCamera.DrawMesh, addr [xsi].ShadeVerts, (SHADE_STEPS + 1)*(SHADE_STEPS + 1), \
                                      addr [xsi].wShade, 2*SHADE_STEPS*SHADE_STEPS, [xsi].pUsed[TEX_ROAD*sizeof(POINTER)]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method HoverTrack.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke VirtualAlloc, NULL, TRACK_MAX_SAMPLES*sizeof(TRACKSAMPLE) + GROUND_ROW*GROUND_ROW*sizeof(REAL4) + \
                             TRACK_MAX_MESHES*sizeof(TRACKMESH) + TRACK_VERT_BYTES + TRACK_INDEX_BYTES + 64 + \
                             TRACK_MAX_SAMPLES*ROAD_COLS*sizeof(D3Vector) + TREE_MAX*sizeof(SCENETREE), \
                       MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pMemory, xax
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, OBJ_OUT_OF_MEMORY
    ExitMethod
  .endif
  mov [xsi].pSamples, xax
  add xax, TRACK_MAX_SAMPLES*sizeof(TRACKSAMPLE)
  mov [xsi].pVertMem, xax
  add xax, TRACK_VERT_BYTES
  mov [xsi].pMeshes, xax
  add xax, TRACK_MAX_MESHES*sizeof(TRACKMESH)
  mov [xsi].pHeights, xax
  add xax, GROUND_ROW*GROUND_ROW*sizeof(REAL4)
  mov [xsi].pIndexMem, xax
  add xax, TRACK_INDEX_BYTES
  mov [xsi].pRoadLight, xax
  add xax, TRACK_MAX_SAMPLES*ROAD_COLS*sizeof(D3Vector)
  mov [xsi].pTrees, xax

  ;Triangles of the shadow, see DrawShade
  lea xdi, [xsi].wShade
  xor ebx, ebx
  .while ebx < SHADE_STEPS*SHADE_STEPS
    mov eax, ebx
    xor edx, edx
    mov ecx, SHADE_STEPS
    div ecx
    add eax, ebx                                        ;Each row has a corner more than cells
    mov WORD ptr [xdi], ax                              ;Left, behind
    mov WORD ptr [xdi + 6], ax
    add eax, SHADE_STEPS + 1
    mov WORD ptr [xdi + 2], ax                          ;Left, ahead
    inc eax
    mov WORD ptr [xdi + 4], ax                          ;Right, ahead
    mov WORD ptr [xdi + 8], ax
    sub eax, SHADE_STEPS + 1
    mov WORD ptr [xdi + 10], ax                         ;Right, behind
    add xdi, 12                                         ;6 indices
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackReadNumber
; Purpose:    Read a decimal number.
; Arguments:  Arg1: -> Text.
;             Arg2: -> End of the text.
;             Arg3: -> REAL4, result.
; Return:     xax -> Character behind the number or NULL if there is no number in this line.

TrackReadNumber proc uses xbx xdi xsi, pText:POINTER, pEnd:POINTER, pResult:POINTER
  local dDigits:DWORD, dSign:DWORD

  mov xsi, pText
  mov dDigits, 0
  mov dSign, 0
  .while xsi < pEnd && (BYTE ptr [xsi] == " " || BYTE ptr [xsi] == 9) ;9 = tabulator
    inc xsi
  .endw
  .if xsi < pEnd && BYTE ptr [xsi] == "-"
    mov dSign, 80000000h                                ;Sign bit of a REAL4
    inc xsi
  .endif
  xorps xmm0, xmm0
  movss xmm2, r4TkOne                                   ;Value of a digit behind the point
  xor ebx, ebx
  .while xsi < pEnd
    movzx eax, BYTE ptr [xsi]
    .if eax == "." && ebx == 0
      inc ebx
    .else
      sub eax, "0"
      .break .if eax > 9
      cvtsi2ss xmm1, eax
      .if ebx == 0
        mulss xmm0, $CReal4(10.0)
      .else
        divss xmm2, $CReal4(10.0)
        mulss xmm1, xmm2
      .endif
      addss xmm0, xmm1
      inc dDigits
    .endif
    inc xsi
  .endw
  xor eax, eax
  .if dDigits != 0
    mov xcx, pResult
    movd eax, xmm0
    xor eax, dSign
    mov DWORD ptr [xcx], eax
    mov xax, xsi
  .endif
  ret
TrackReadNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackWord
; Purpose:    Compare the start of a line with a word.
; Arguments:  Arg1: -> Line.
;             Arg2: -> End of the text.
;             Arg3: -> Word, BYTEs with a zero at the end.
; Return:     xax -> Character behind the word or NULL if the line starts with another one.

.const
szWordName      BYTE      "name", 0
szWordPoint     BYTE      "point", 0
szWordBoost     BYTE      "boost", 0
szWordShield    BYTE      "shield", 0
szWordTheme     BYTE      "theme", 0
szWordCity      BYTE      "city", 0
szWordIce       BYTE      "ice", 0
szWordGap       BYTE      "gap", 0
szWordTunnel    BYTE      "tunnel", 0
.code

TrackWord proc pLine:POINTER, pEnd:POINTER, pWord:POINTER
  mov xax, pLine
  mov xdx, pWord
  .while BYTE ptr [xdx] != 0
    .if xax >= pEnd
      xor eax, eax
      ret
    .endif
    mov cl, BYTE ptr [xax]
    or cl, 20h                                          ;Lower case
    .if cl != BYTE ptr [xdx]
      xor eax, eax
      ret
    .endif
    inc xax
    inc xdx
  .endw
  ret
TrackWord endp

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.LoadText
; Purpose:    Read a track and build the landscape.
; Arguments:  Arg1: -> Text, BYTEs.
;             Arg2: Size of the text.
; Return:     eax = TRUE if succeeded.

Method HoverTrack.LoadText, uses xbx xdi xsi, pText:POINTER, dSize:DWORD
  local pEnd:POINTER, pNext:POINTER, dCount:DWORD, bWrong:DWORD

  SetObject xsi
  .if [xsi].pMemory == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov [xsi].dPointCount, 0
  mov [xsi].dFieldCount, 0
  mov [xsi].dRangeCount, 0
  mov [xsi].dTheme, THEME_DESERT
  mov [xsi].dSampleCount, 0
  mov [xsi].dMeshCount, 0
  mov [xsi].dSeed, 4711                                 ;Every start creates the same landscape
  mov bWrong, FALSE
  m2m [xsi].pNextVert, [xsi].pVertMem, xax
  m2m [xsi].pNextIndex, [xsi].pIndexMem, xax
  mov xbx, pText
  mov eax, dSize
  add xax, xbx
  mov pEnd, xax

  ;Checksum: the best times belong to this text
  mov eax, 2166136261                                   ;FNV-1a hash: start value
  mov xcx, xbx
  .while xcx < pEnd
    movzx edx, BYTE ptr [xcx]
    xor eax, edx
    imul eax, eax, 16777619                             ;FNV-1a hash: prime number
    inc xcx
  .endw
  mov [xsi].dCheck, eax

  .while xbx < pEnd
    mov pNext, $invoke(TrackWord, xbx, pEnd, offset szWordPoint)
    .if xax != NULL
      .if [xsi].dPointCount == TRACK_MAX_POINTS
        mov bWrong, TRUE
        .break
      .endif
      imul eax, [xsi].dPointCount, sizeof TRACKPOINT
      lea xdi, [xsi + xax].$Obj(HoverTrack).Points
      inc [xsi].dPointCount
      mov dCount, 5                                     ;Five numbers in a line
      .while dCount != 0
        mov pNext, $invoke(TrackReadNumber, pNext, pEnd, xdi)
        .if xax == NULL
          mov bWrong, TRUE
          .break
        .endif
        add xdi, sizeof REAL4
        dec dCount
      .endw
      .break .if bWrong != FALSE
      sub xdi, sizeof TRACKPOINT
      ;Order in the file: x, z, height, width, bank. Check the range
      movss xmm0, [xdi].TRACKPOINT.r4X
      movss xmm1, [xdi].TRACKPOINT.r4Z
      andps xmm0, OWORD ptr Tk16Abs
      andps xmm1, OWORD ptr Tk16Abs
      maxss xmm0, xmm1
      comiss xmm0, $CReal4(500.5)                       ;+-500 m and a reserve for the rounding
      ja @@Wrong
      movss xmm0, [xdi].TRACKPOINT.r4Width
      comiss xmm0, $CReal4(9.9)                         ;Half of 0.1 m reserve too: 10 to 40 m
      jb @@Wrong
      comiss xmm0, $CReal4(40.1)
      ja @@Wrong
      jmp @@NextLine
@@Wrong:
      mov bWrong, TRUE
      .break
    .endif
    mov dCount, FIELD_BOOST
    mov pNext, $invoke(TrackWord, xbx, pEnd, offset szWordBoost)
    .if xax == NULL
      mov dCount, FIELD_SHIELD
      mov pNext, $invoke(TrackWord, xbx, pEnd, offset szWordShield)
    .endif
    .if xax != NULL && [xsi].dFieldCount < TRACK_MAX_FIELDS
      imul eax, [xsi].dFieldCount, sizeof TRACKFIELD
      lea xdi, [xsi + xax].$Obj(HoverTrack).Fields
      m2m [xdi].TRACKFIELD.dKind, dCount, eax
      mov pNext, $invoke(TrackReadNumber, pNext, pEnd, addr [xdi].TRACKFIELD.r4At)
      .if xax != NULL
        invoke TrackReadNumber, pNext, pEnd, addr [xdi].TRACKFIELD.r4Side
        .if xax != NULL
          inc [xsi].dFieldCount
        .endif
      .endif
    .endif
    mov dCount, RANGE_GAP
    mov pNext, $invoke(TrackWord, xbx, pEnd, offset szWordGap)
    .if xax == NULL
      mov dCount, RANGE_TUNNEL
      mov pNext, $invoke(TrackWord, xbx, pEnd, offset szWordTunnel)
    .endif
    .if xax != NULL && [xsi].dRangeCount < TRACK_MAX_RANGES
      imul eax, [xsi].dRangeCount, sizeof TRACKRANGE
      lea xdi, [xsi + xax].$Obj(HoverTrack).Ranges
      m2m [xdi].TRACKRANGE.dKind, dCount, eax
      mov pNext, $invoke(TrackReadNumber, pNext, pEnd, addr [xdi].TRACKRANGE.r4From)
      .if xax != NULL
        invoke TrackReadNumber, pNext, pEnd, addr [xdi].TRACKRANGE.r4To
        .if xax != NULL
          inc [xsi].dRangeCount
        .endif
      .endif
    .endif
    mov pNext, $invoke(TrackWord, xbx, pEnd, offset szWordTheme)
    .if xax != NULL
      mov xdi, xax
      .while xdi < pEnd && (BYTE ptr [xdi] == " " || BYTE ptr [xdi] == 9) ;9 = tabulator
        inc xdi
      .endw
      invoke TrackWord, xdi, pEnd, offset szWordCity
      .if xax != NULL
        mov [xsi].dTheme, THEME_CITY
      .endif
      invoke TrackWord, xdi, pEnd, offset szWordIce
      .if xax != NULL
        mov [xsi].dTheme, THEME_ICE
      .endif
    .endif
    invoke TrackWord, xbx, pEnd, offset szWordName
    .if xax != NULL
      lea xdi, [xsi].cName
      mov ecx, 63                                       ;Longest name
      .while ecx != 0 && xax < pEnd && BYTE ptr [xax] >= 32
        movzx edx, BYTE ptr [xax]
        .if edx != 32 || ecx != 63                      ;No space at the start
          mov CHR ptr [xdi], $SubReg(xdx, sizeof(CHR))
          add xdi, sizeof CHR
          dec ecx
        .endif
        inc xax
      .endw
      mov CHR ptr [xdi], 0
    .endif

@@NextLine:
    .while xbx < pEnd && BYTE ptr [xbx] != 10           ;10 = end of the line
      inc xbx
    .endw
    inc xbx
  .endw

  xor eax, eax
  .if bWrong == FALSE && [xsi].dPointCount >= 4
    OCall xsi.MakeSamples
    .if eax != FALSE
      OCall xsi.SetTheme
      OCall xsi.MakeLamps
      OCall xsi.MakeTrackMeshes
      OCall xsi.MakeTunnels
      OCall xsi.MakeStart
      OCall xsi.MakeGround
      .if [xsi].dTheme == THEME_CITY
        OCall xsi.MakeCity
      .else
        OCall xsi.MakeProps
        OCall xsi.MakeWater
      .endif
      OCall xsi.MakeTrees
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackCurve
; Purpose:    Calculate a point of the curve through the points of the text file.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: Step, 0..dPointCount*TRACK_FINE.
;             Arg3: -> TRACKPOINT, result.
; Return:     Nothing.

TrackCurve proc uses xbx xdi xsi, pTrack:POINTER, dStep:DWORD, pResult:POINTER
  local pP[4]:POINTER, r4T:REAL4, dIndex:DWORD, dValue:DWORD

  mov xsi, pTrack
  mov eax, dStep
  xor edx, edx
  mov ecx, TRACK_FINE
  div ecx
  cvtsi2ss xmm0, edx
  mulss xmm0, $CReal4(0.015625)                         ;1/TRACK_FINE
  movss r4T, xmm0
  add eax, [xsi].$Obj(HoverTrack).dPointCount
  dec eax
  mov dIndex, eax
  xor ebx, ebx
  .while ebx < 4
    mov eax, dIndex
    add eax, ebx
    xor edx, edx
    div [xsi].$Obj(HoverTrack).dPointCount
    imul eax, edx, sizeof TRACKPOINT
    lea xcx, [xsi + xax].$Obj(HoverTrack).Points
    lea xdx, pP
    mov [xdx + sizeof(POINTER)*xbx], xcx
    inc ebx
  .endw
  ;b + t/2*((c - a) + t*((2a - 5b + 4c - d) + t*(3(b - c) + d - a)))
  mov xdi, pResult
  mov dValue, 5                                         ;5 = number of values of a TRACKPOINT
  .while dValue != 0
    mov xax, pP[0*sizeof(POINTER)]
    mov xbx, pP[1*sizeof(POINTER)]
    mov xcx, pP[2*sizeof(POINTER)]
    mov xdx, pP[3*sizeof(POINTER)]
    movss xmm0, REAL4 ptr [xbx]
    subss xmm0, REAL4 ptr [xcx]
    mulss xmm0, r4TkThree
    addss xmm0, REAL4 ptr [xdx]
    subss xmm0, REAL4 ptr [xax]
    mulss xmm0, r4T
    movss xmm1, REAL4 ptr [xax]
    addss xmm1, xmm1
    addss xmm0, xmm1
    movss xmm1, REAL4 ptr [xbx]
    mulss xmm1, $CReal4(5.0)
    subss xmm0, xmm1
    movss xmm1, REAL4 ptr [xcx]
    mulss xmm1, $CReal4(4.0)
    addss xmm0, xmm1
    subss xmm0, REAL4 ptr [xdx]
    mulss xmm0, r4T
    addss xmm0, REAL4 ptr [xcx]
    subss xmm0, REAL4 ptr [xax]
    mulss xmm0, r4T
    mulss xmm0, r4TkHalf
    addss xmm0, REAL4 ptr [xbx]
    movss REAL4 ptr [xdi], xmm0
    for Item, <0, 1, 2, 3>
      add pP[Item*sizeof(POINTER)], sizeof REAL4
    endm
    add xdi, sizeof REAL4
    dec dValue
  .endw
  ret
TrackCurve endp

; --------------------------------------------------------------------------------------------------
; Macro:      TkBlend
; Purpose:    Calculate a value between PointA and PointB.
; Arguments:  Arg1: Member of TRACKPOINT.
;             Arg2: Member of TRACKSAMPLE, xdi -> result.

TkBlend macro Source:req, Target:req
  movss xmm0, PointB.Source
  subss xmm0, PointA.Source
  mulss xmm0, r4Part
  addss xmm0, PointA.Source
  movss [xdi].TRACKSAMPLE.Target, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeSamples
; Purpose:    Divide the track into samples with the same distance.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

Method HoverTrack.MakeSamples, uses xbx xdi xsi
  local dSteps:DWORD, dStep:DWORD, dNext:DWORD, PointA:TRACKPOINT, PointB:TRACKPOINT, r4Sum:REAL4, r4Next:REAL4, r4Want:REAL4
  local r4Part:REAL4, dSample:DWORD, r4Sin:REAL4, r4Cos:REAL4, Across:D3Vector, pPrev:POINTER, pFollow:POINTER

  SetObject xsi
  TkDistance macro                                      ;;xmm0 = distance of PointA and PointB
    xorps xmm0, xmm0
    for Axis, <r4X, r4Y, r4Z>
      movss xmm1, PointB.Axis
      subss xmm1, PointA.Axis
      mulss xmm1, xmm1
      addss xmm0, xmm1
    endm
    sqrtss xmm0, xmm0
  endm
  imul eax, [xsi].dPointCount, TRACK_FINE
  mov dSteps, eax

  ;Length
  m2z r4Sum
  mov dStep, 0
  invoke TrackCurve, xsi, 0, addr PointA
  .while TRUE
    inc dStep
    invoke TrackCurve, xsi, dStep, addr PointB
    TkDistance
    addss xmm0, r4Sum
    movss r4Sum, xmm0
    s2s PointA, PointB, xmm0, xmm1, xax, xcx
    mov eax, dStep
    .break .if eax == dSteps
  .endw
  m2m [xsi].r4Length, r4Sum, eax
  movss xmm0, r4Sum
  divss xmm0, r4TkSampleStep
  cvttss2si eax, xmm0
  and eax, not (TRACK_CHUNK - 1)                        ;Only complete meshes
  mov [xsi].dSampleCount, eax
  .if eax < 4*TRACK_CHUNK || eax > TRACK_MAX_SAMPLES
    xor eax, eax
    ExitMethod
  .endif
  cvtsi2ss xmm0, eax
  movss xmm1, r4Sum
  divss xmm1, xmm0
  movss [xsi].r4Step, xmm1

  ;Positions. U.r4X keeps the bank angle for a moment
  mov xdi, [xsi].pSamples
  mov dStep, 0
  mov dSample, 0
  m2z r4Sum
  invoke TrackCurve, xsi, 0, addr PointA
  invoke TrackCurve, xsi, 1, addr PointB
  TkDistance
  movss r4Next, xmm0
  .while TRUE
    mov eax, dSample
    .break .if eax >= [xsi].dSampleCount
    cvtsi2ss xmm0, eax
    mulss xmm0, [xsi].r4Step
    movss r4Want, xmm0
    .while TRUE
      movss xmm0, r4Next
      comiss xmm0, r4Want
      .break .if !CARRY?
      mov eax, dStep
      inc eax
      .break .if eax >= dSteps
      mov dStep, eax
      m2m r4Sum, r4Next, eax
      s2s PointA, PointB, xmm0, xmm1, xax, xcx
      mov ecx, dStep
      inc ecx
      mov dNext, ecx
      invoke TrackCurve, xsi, dNext, addr PointB
      TkDistance
      addss xmm0, r4Sum
      movss r4Next, xmm0
    .endw
    movss xmm0, r4Want
    subss xmm0, r4Sum
    movss xmm1, r4Next
    subss xmm1, r4Sum
    maxss xmm1, r4TkTiny
    divss xmm0, xmm1
    minss xmm0, r4TkOne
    movss r4Part, xmm0
    TkBlend r4X, Pos.r4X
    TkBlend r4Y, Pos.r4Y
    TkBlend r4Z, Pos.r4Z
    TkBlend r4Width, r4Half
    TkBlend r4Bank, U.r4X
    movss xmm0, [xdi].TRACKSAMPLE.r4Half
    mulss xmm0, r4TkHalf
    movss [xdi].TRACKSAMPLE.r4Half, xmm0
    m2m [xdi].TRACKSAMPLE.r4At, r4Want, eax
    add xdi, sizeof TRACKSAMPLE
    inc dSample
  .endw

  ;Axes
  mov dSample, 0
  .while TRUE
    mov eax, dSample
    .break .if eax >= [xsi].dSampleCount
    mov ecx, eax
    mov xbx, [xsi].pSamples
    shl eax, 6                                          ;sizeof TRACKSAMPLE = 64
    lea xdi, [xbx + xax]
    .if ecx == 0
      mov ecx, [xsi].dSampleCount
    .endif
    dec ecx
    shl ecx, 6
    add xcx, xbx
    mov pPrev, xcx
    mov ecx, dSample
    inc ecx
    .if ecx == [xsi].dSampleCount
      xor ecx, ecx
    .endif
    shl ecx, 6
    add xcx, xbx
    mov pFollow, xcx
    mov xax, pPrev
    VSub [xdi].TRACKSAMPLE.T, [xcx].TRACKSAMPLE.Pos, [xax].TRACKSAMPLE.Pos
    VNormal [xdi].TRACKSAMPLE.T
    m2m Across.r4X, [xdi].TRACKSAMPLE.T.r4Z, eax          ;Horizontal, to the right
    m2z Across.r4Y
    movss xmm0, [xdi].TRACKSAMPLE.T.r4X
    xorps xmm1, xmm1
    subss xmm1, xmm0
    movss Across.r4Z, xmm1
    VNormal Across
    fld [xdi].TRACKSAMPLE.U.r4X
    fmul r4TkDegree
    fsincos
    fstp r4Cos
    fchs
    fstp r4Sin
    VCross [xdi].TRACKSAMPLE.U, [xdi].TRACKSAMPLE.T, Across
    ;R = Flat*cos - Up*sin, U = T x R
    for Axis, <r4X, r4Y, r4Z>
      movss xmm0, Across.Axis
      mulss xmm0, r4Cos
      movss xmm1, [xdi].TRACKSAMPLE.U.Axis
      mulss xmm1, r4Sin
      addss xmm0, xmm1
      movss [xdi].TRACKSAMPLE.R.Axis, xmm0
    endm
    VCross [xdi].TRACKSAMPLE.U, [xdi].TRACKSAMPLE.T, [xdi].TRACKSAMPLE.R
    inc dSample
  .endw

  ;Curvature: change of the direction to the right per meter
  mov dSample, 0
  .while TRUE
    mov eax, dSample
    .break .if eax >= [xsi].dSampleCount
    mov xbx, [xsi].pSamples
    mov ecx, eax
    shl eax, 6                                          ;sizeof TRACKSAMPLE = 64
    lea xdi, [xbx + xax]
    .if ecx == 0
      mov ecx, [xsi].dSampleCount
    .endif
    dec ecx
    shl ecx, 6
    add xcx, xbx
    mov eax, dSample
    inc eax
    .if eax == [xsi].dSampleCount
      xor eax, eax
    .endif
    shl eax, 6
    add xax, xbx
    VSub Across, [xax].TRACKSAMPLE.T, [xcx].TRACKSAMPLE.T
    movss xmm0, Across.r4X                                ;Horizontal right = (Tz, -Tx)
    mulss xmm0, [xdi].TRACKSAMPLE.T.r4Z
    movss xmm1, Across.r4Z
    mulss xmm1, [xdi].TRACKSAMPLE.T.r4X
    subss xmm0, xmm1
    mulss xmm0, r4TkHalf
    divss xmm0, [xsi].r4Step
    movss [xdi].TRACKSAMPLE.r4Curve, xmm0
    inc dSample
  .endw

  ;Fields: percent -> meters
  xor ebx, ebx
  .while ebx < [xsi].dFieldCount
    imul eax, ebx, sizeof TRACKFIELD
    lea xdi, [xsi + xax].$Obj(HoverTrack).Fields
    movss xmm0, [xdi].TRACKFIELD.r4At
    mulss xmm0, $CReal4(0.01)
    mulss xmm0, [xsi].r4Length
    movss [xdi].TRACKFIELD.r4At, xmm0
    movss r4Want, xmm0
    invoke TrackAt, xsi, r4Want, addr [xsi].Probe
    movss xmm0, [xsi].Probe.r4Half
    subss xmm0, $CReal4(4.5)
    mulss xmm0, [xdi].TRACKFIELD.r4Side
    movss [xdi].TRACKFIELD.r4Side, xmm0
    inc ebx
  .endw
  xor ebx, ebx
  .while ebx < [xsi].dRangeCount
    imul eax, ebx, sizeof TRACKRANGE
    lea xdi, [xsi + xax].$Obj(HoverTrack).Ranges
    for Item, <r4From, r4To>
      movss xmm0, [xdi].TRACKRANGE.Item
      mulss xmm0, $CReal4(0.01)
      mulss xmm0, [xsi].r4Length
      movss [xdi].TRACKRANGE.Item, xmm0
    endm
    inc ebx
  .endw
  mov xdi, [xsi].pSamples
  xor ebx, ebx
  .while ebx < [xsi].dSampleCount
    m2z [xdi].TRACKSAMPLE.r4Gap
    .if $invoke(TrackInRange, xsi, [xdi].TRACKSAMPLE.r4At, RANGE_GAP) != FALSE
      m2m [xdi].TRACKSAMPLE.r4Gap, r4TkOne, eax
    .endif
    add xdi, sizeof TRACKSAMPLE
    inc ebx
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.SetTheme
; Purpose:    Select textures and light.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.SetTheme, uses xbx xdi xsi
  SetObject xsi
  imul eax, [xsi].dTheme, sizeof TRACKTHEME
  lea xdi, TrackThemes
  add xdi, xax
  xor ebx, ebx
  .while ebx < TEX_SLOTS
    mov eax, [xdi + 4*xbx].TRACKTHEME.dTextures
    mov xcx, [xsi + sizeof(POINTER)*xax].$Obj(HoverTrack).pTextures
    mov [xsi + sizeof(POINTER)*xbx].$Obj(HoverTrack).pUsed, xcx
    inc ebx
  .endw
  m2m [xsi].r4Grip, [xdi].TRACKTHEME.r4Grip, eax
  m2m r4TkGlow, [xdi].TRACKTHEME.r4Glow, eax
  for Item, <0, 1, 2>
    m2m r4TkSunLight[4*Item], [xdi].TRACKTHEME.r4Sun[4*Item], eax
    m2m r4TkAmbient[4*Item], [xdi].TRACKTHEME.r4Ambient[4*Item], eax
    m2m r4TkGround[4*Item], [xdi].TRACKTHEME.r4Ground[4*Item], eax
    m2m r4TkStone[4*Item], [xdi].TRACKTHEME.r4Stone[4*Item], eax
    movss xmm0, r4TkSunLight[4*Item]                    ;;The gliders need factors
    mulss xmm0, $CReal4(0.00390625)                     ;;1/256
    movss [xsi + 4*Item].$Obj(HoverTrack).Shine.SunLight.r4Blue, xmm0
    movss xmm0, r4TkAmbient[4*Item]
    mulss xmm0, $CReal4(0.00390625)
    movss [xsi + 4*Item].$Obj(HoverTrack).Shine.Ambient.r4Blue, xmm0
    m2m [xsi + 4*Item].$Obj(HoverTrack).Shine.SkyColor.r4Blue, [xdi].TRACKTHEME.r4Sky[4*Item], eax
    m2m [xsi + 4*Item].$Obj(HoverTrack).Shine.LandColor.r4Blue, [xdi].TRACKTHEME.r4Land[4*Item], eax
  endm
  VCopy TkSun, [xdi].TRACKTHEME.Sun
  VCopy [xsi].Shine.Sun, [xdi].TRACKTHEME.Sun
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeTrackMeshes
; Purpose:    Create the meshes of the road and of the barriers.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.MakeTrackMeshes, uses xbx xdi xsi
  local dChunk:DWORD, dStrip:DWORD, dRow:DWORD, dGroup:DWORD, dBase:DWORD, pMesh:POINTER, Sample:TRACKSAMPLE
  local PointA:D3Vector, PointB:D3Vector, Edge:D3Vector, Normal:D3Vector, r4Side:REAL4, r4V:REAL4, dSample:DWORD
  local dList:DWORD, dExists:DWORD, dBefore:DWORD, dTunnel:DWORD
  local dCornerA:DWORD, dCornerB:DWORD, dCornerC:DWORD, dCornerD:DWORD

  SetObject xsi
  mov dChunk, 0
  .while TRUE
    mov eax, dChunk
    .break .if eax >= [xsi].dSampleCount
    mov dList, 0
    .while dList < 4
      mov eax, dList
      lea xcx, TrackGroups
      m2m dGroup, DWORD ptr [xcx + 4*xax], edx
      mov pMesh, $invoke(MeshBegin, xsi, dGroup)
      mov dStrip, 0
      lea xdi, TrackStrips
      .while dStrip < TRACK_STRIPS
        mov eax, dGroup
        .if eax == [xdi].TRACKSTRIP.dTexture
          mov xcx, pMesh
          m2m dBase, [xcx].TRACKMESH.dVerts, eax
          mov dRow, 0
          .while dRow <= TRACK_CHUNK
            mov eax, dChunk
            add eax, dRow
            .if eax == [xsi].dSampleCount
              xor eax, eax
            .endif
            mov dSample, eax
            shl eax, 6                                  ;sizeof TRACKSAMPLE = 64
            add xax, [xsi].pSamples
            mov xbx, xax
            ;No road in a gap, a roof only in a tunnel
            m2m dBefore, dExists, eax
            mov dExists, TRUE
            invoke TrackInRange, xsi, [xbx].TRACKSAMPLE.r4At, RANGE_TUNNEL
            mov dTunnel, eax
            .if dGroup == TEX_ROAD
              .if [xbx].TRACKSAMPLE.r4Gap != 0
                mov dExists, FALSE
              .endif
            .elseif dGroup != TEX_BARRIER
              mov dExists, eax
            .endif
            for Item, <A, B>
              movss xmm0, [xdi].TRACKSTRIP.r4Half&Item
              mulss xmm0, [xbx].TRACKSAMPLE.r4Half
              addss xmm0, [xdi].TRACKSTRIP.r4Side&Item
              movss r4Side, xmm0
              invoke MeshPoint, addr Point&Item, xbx, r4Side, [xdi].TRACKSTRIP.r4Up&Item, $CReal4(0.0)
            endm
            VSub Edge, PointB, PointA
            VCross Normal, [xbx].TRACKSAMPLE.T, Edge
            VNormal Normal
            cvtsi2ss xmm0, dRow
            mulss xmm0, [xdi].TRACKSTRIP.r4VStep
            movss r4V, xmm0
            invoke MeshVertex, pMesh, addr PointA, addr Normal, [xdi].TRACKSTRIP.r4UA, r4V
            invoke MeshVertex, pMesh, addr PointB, addr Normal, [xdi].TRACKSTRIP.r4UB, r4V
            .if dTunnel != FALSE && dGroup != TEX_ROCK    ;A lamp every 4 samples
              m2m r4Side, $CReal4(118.0), eax           ;Weak light in the tunnel
              test dSample, 3
              .if ZERO?
                m2m r4Side, $CReal4(256.0), eax         ;Below a lamp
              .endif
              mov xcx, pMesh
              mov eax, [xcx].TRACKMESH.dVerts
              sub eax, 2
              mov dCornerA, eax
              invoke MeshGlow, pMesh, dCornerA, r4Side
            .endif
            .if dGroup == TEX_ROAD                      ;Keep the light for DrawShade
              mov xcx, pMesh
              imul eax, [xcx].TRACKMESH.dVerts, sizeof D3TEXVERTEX
              add xax, [xcx].TRACKMESH.pVerts
              imul ecx, dSample, ROAD_COLS
              add ecx, dStrip                           ;The first strips are the road
              imul ecx, ecx, sizeof D3Vector
              add xcx, [xsi].pRoadLight
              for Item, <0, 4, 8>
                m2m DWORD ptr [xcx + Item], DWORD ptr [xax + Item - 2*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B1, edx
                m2m DWORD ptr [xcx + Item + sizeof(D3Vector)], DWORD ptr [xax + Item - sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B1, edx
              endm
            .endif
            .if dRow != 0 && dExists != FALSE && dBefore != FALSE
              mov eax, dRow
              add eax, eax
              add eax, dBase
              mov dCornerB, eax
              inc eax
              mov dCornerC, eax
              sub eax, 3
              mov dCornerA, eax
              inc eax
              mov dCornerD, eax
              invoke MeshTri, pMesh, dCornerA, dCornerB, dCornerC
              invoke MeshTri, pMesh, dCornerA, dCornerC, dCornerD
            .endif
            inc dRow
          .endw
        .endif
        add xdi, sizeof TRACKSTRIP
        inc dStrip
      .endw
      invoke MeshEnd, xsi, pMesh
      inc dList
    .endw
    add dChunk, TRACK_CHUNK
  .endw

  ;Fields
  xor ebx, ebx
  .while ebx < [xsi].dFieldCount
    imul eax, ebx, sizeof TRACKFIELD
    lea xdi, [xsi + xax].$Obj(HoverTrack).Fields
    mov eax, TEX_BOOST
    .if [xdi].TRACKFIELD.dKind == FIELD_SHIELD
      mov eax, TEX_SHIELD
    .endif
    mov dGroup, eax
    m2m r4V, r4TkOne, eax
    .if [xdi].TRACKFIELD.dKind == FIELD_SHIELD
      m2m r4V, r4TkTwo, eax
    .endif
    fld [xdi].TRACKFIELD.r4At
    fsub r4FieldBefore
    fstp r4Side
    invoke MeshPad, xsi, dGroup, r4Side, r4FieldLength, [xdi].TRACKFIELD.r4Side, r4FieldHalf, r4V
    inc ebx
  .endw

  ;Arrows outside of the sharp curves
  mov dSample, 0
  .while TRUE
    mov eax, dSample
    .break .if eax >= [xsi].dSampleCount
    shl eax, 6                                          ;sizeof TRACKSAMPLE = 64
    add xax, [xsi].pSamples
    mov xbx, xax
    movss xmm0, [xbx].TRACKSAMPLE.r4Curve
    andps xmm0, OWORD ptr Tk16Abs
    comiss xmm0, $CReal4(0.0062)
    .if !CARRY? && $invoke(TrackInRange, xsi, [xbx].TRACKSAMPLE.r4At, RANGE_TUNNEL) == FALSE
      mov xdi, $invoke(MeshBegin, xsi, TEX_ARROW)
      mov r4V, 0                                        ;Texture: left end
      movss xmm0, [xbx].TRACKSAMPLE.r4Half
      addss xmm0, $CReal4(0.8)
      movss xmm1, [xbx].TRACKSAMPLE.r4Curve
      xorps xmm2, xmm2
      comiss xmm1, xmm2
      .if !CARRY?                                       ;Right curve: the arrows are on the left side
        subss xmm2, xmm0
        movss xmm0, xmm2
      .else
        m2m r4V, r4TkOne, eax
      .endif
      movss r4Side, xmm0
      movss xmm0, r4Side
      subss xmm0, $CReal4(1.7)
      movss r4Side, xmm0
      invoke MeshPoint, addr PointA, xbx, r4Side, $CReal4(1.3), $CReal4(0.0)
      invoke MeshVertex, xdi, addr PointA, offset TkUp, r4V, $CReal4(0.98)
      invoke MeshPoint, addr PointA, xbx, r4Side, $CReal4(4.0), $CReal4(0.0)
      invoke MeshVertex, xdi, addr PointA, offset TkUp, r4V, $CReal4(0.02)
      movss xmm0, r4Side
      addss xmm0, $CReal4(3.4)
      movss r4Side, xmm0
      movss xmm0, r4TkOne
      subss xmm0, r4V
      movss r4V, xmm0
      invoke MeshPoint, addr PointA, xbx, r4Side, $CReal4(4.0), $CReal4(0.0)
      invoke MeshVertex, xdi, addr PointA, offset TkUp, r4V, $CReal4(0.02)
      invoke MeshPoint, addr PointA, xbx, r4Side, $CReal4(1.3), $CReal4(0.0)
      invoke MeshVertex, xdi, addr PointA, offset TkUp, r4V, $CReal4(0.98)
      invoke MeshTri, xdi, 0, 1, 2
      invoke MeshTri, xdi, 0, 2, 3
      .if r4TkGlow != 0
        invoke MeshGlow, xdi, 0, r4TkGlow
      .endif
      invoke MeshEnd, xsi, xdi
    .endif
    add dSample, 6                                      ;An arrow every 6 samples
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeStart
; Purpose:    Create the start line and the gate above it.
; Arguments:  None.
; Return:     Nothing.

TrackNearest        proto :POINTER, :REAL4, :REAL4
TrackHeight         proto :POINTER, :SDWORD, :SDWORD

Method HoverTrack.MakeStart, uses xbx xdi xsi
  local Box[6]:REAL4, r4Half:REAL4

  SetObject xsi
  mov xbx, [xsi].pSamples
  m2m r4Half, [xbx].TRACKSAMPLE.r4Half, eax
  invoke MeshPad, xsi, TEX_CHECKER, $CReal4(-1.5), $CReal4(3.0), $CReal4(0.0), r4Half, $CReal4(0.25)

  mov xdi, $invoke(MeshBegin, xsi, TEX_BARRIER)
  movss xmm0, r4Half                                    ;Right post
  addss xmm0, $CReal4(1.4)
  movss Box[0], xmm0
  addss xmm0, $CReal4(1.4)
  movss Box[12], xmm0                                   ;Side, height, ahead: Box[0], [4], [8] and [12], [16], [20]
  m2m Box[4], $CReal4(-5.0), eax                        ;The posts begin below the ground
  m2m Box[16], $CReal4(11.0), eax
  m2m Box[8], $CReal4(-0.7), eax
  m2m Box[20], $CReal4(0.7), eax
  invoke MeshBox, xdi, xbx, addr Box, $CReal4(0.2)
  for Item, <0, 12>                                     ;Left post
    xorps xmm0, xmm0
    subss xmm0, Box[Item]
    movss Box[Item], xmm0
  endm
  mov eax, Box[0]
  xchg eax, Box[12]                                     ;The left side has to be the smaller one
  mov Box[0], eax
  invoke MeshBox, xdi, xbx, addr Box, $CReal4(0.2)
  invoke MeshEnd, xsi, xdi

  mov xdi, $invoke(MeshBegin, xsi, TEX_CHECKER)
  xorps xmm0, xmm0
  subss xmm0, Box[0]
  movss Box[12], xmm0
  m2m Box[4], $CReal4(8.0), eax
  m2m Box[8], $CReal4(-0.9), eax
  m2m Box[20], $CReal4(0.9), eax
  invoke MeshBox, xdi, xbx, addr Box, $CReal4(0.1666667)
  invoke MeshEnd, xsi, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeTunnels
; Purpose:    Create the gates at the ends of the tunnels. The walls are strips along the track.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.MakeTunnels, uses xbx xdi xsi
  local Box[6]:REAL4, dRange:DWORD, dSide:DWORD, r4Place:REAL4, r4Half:REAL4

  SetObject xsi
  mov dRange, 0
  .while TRUE
    mov eax, dRange
    .break .if eax >= [xsi].dRangeCount
    imul eax, eax, sizeof TRACKRANGE
    lea xbx, [xsi + xax].$Obj(HoverTrack).Ranges
    .if [xbx].TRACKRANGE.dKind == RANGE_TUNNEL
      mov dSide, 0
      .while dSide < 2
        movss xmm0, [xbx].TRACKRANGE.r4From
        addss xmm0, r4TkThree
        .if dSide != 0
          movss xmm0, [xbx].TRACKRANGE.r4To
          subss xmm0, r4TkThree
        .endif
        movss r4Place, xmm0
        invoke TrackAt, xsi, r4Place, addr [xsi].Probe
        m2m r4Half, [xsi].Probe.r4Half, eax
        mov xdi, $invoke(MeshBegin, xsi, TEX_BARRIER)
        movss xmm0, r4Half                              ;Right post
        addss xmm0, $CReal4(1.1)
        movss Box[0], xmm0
        addss xmm0, $CReal4(2.4)
        movss Box[12], xmm0                             ;The same order as in MakeStart
        m2m Box[4], $CReal4(-6.0), eax
        m2m Box[16], $CReal4(11.6), eax
        m2m Box[8], $CReal4(-3.5), eax
        m2m Box[20], $CReal4(3.5), eax
        invoke MeshBox, xdi, addr [xsi].Probe, addr Box, $CReal4(0.12)
        for Item, <0, 12>                               ;Left post
          xorps xmm0, xmm0
          subss xmm0, Box[Item]
          movss Box[Item], xmm0
        endm
        mov eax, Box[0]
        xchg eax, Box[12]                               ;The left side has to be the smaller one
        mov Box[0], eax
        invoke MeshBox, xdi, addr [xsi].Probe, addr Box, $CReal4(0.12)
        m2m Box[0], Box[12], eax                        ;Beam
        xorps xmm0, xmm0
        subss xmm0, Box[0]
        movss Box[12], xmm0
        m2m Box[4], $CReal4(8.8), eax
        invoke MeshBox, xdi, addr [xsi].Probe, addr Box, $CReal4(0.12)
        invoke MeshEnd, xsi, xdi
        inc dSide
      .endw
    .endif
    inc dRange
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeCity
; Purpose:    Place houses and street lamps.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.MakeCity, uses xbx xdi xsi
  local dCol:DWORD, dRow:DWORD, dSample:DWORD, Box[6]:REAL4, r4Side:REAL4, r4ShiftU:REAL4, r4ShiftV:REAL4, r4Bright:REAL4, dFirst:DWORD
  local dGridX:DWORD, dGridZ:DWORD, r4Up:REAL4

  SetObject xsi
  ;Houses: streets from north to south and from east to west
  invoke MemZero, addr [xsi].Probe, sizeof TRACKSAMPLE
  m2m [xsi].Probe.R.r4X, r4TkOne, eax
  m2m [xsi].Probe.U.r4Y, r4TkOne, eax
  m2m [xsi].Probe.T.r4Z, r4TkOne, eax
  mov dRow, 0
  .while dRow < CITY_BLOCKS
    mov dCol, 0
    .while dCol < CITY_BLOCKS
      mov eax, dCol
      imul eax, eax, CITY_BLOCK
      sub eax, CITY_BLOCK*(CITY_BLOCKS - 1)/2
      cvtsi2ss xmm0, eax
      movss [xsi].Probe.Pos.r4X, xmm0
      mov eax, dRow
      imul eax, eax, CITY_BLOCK
      sub eax, CITY_BLOCK*(CITY_BLOCKS - 1)/2
      cvtsi2ss xmm0, eax
      movss [xsi].Probe.Pos.r4Z, xmm0
      invoke TrackNearest, xsi, [xsi].Probe.Pos.r4X, [xsi].Probe.Pos.r4Z
      subss xmm0, [xax].TRACKSAMPLE.r4Half
      movss r4Side, xmm0
      comiss xmm0, $CReal4(25.0)                        ;Not on the track ...
      jb @@Next
      comiss xmm0, $CReal4(210.0)                       ;... and not too far away from it [m]
      ja @@Next
      invoke TrackRandom, xsi, $CReal4(0.0), r4TkOne
      comiss xmm0, $CReal4(0.1)                         ;An empty place
      jb @@Next
      ;Height of the ground
      movss xmm0, [xsi].Probe.Pos.r4X
      subss xmm0, r4GrFirst
      divss xmm0, r4GrCell
      cvttss2si eax, xmm0
      mov dGridX, eax
      movss xmm0, [xsi].Probe.Pos.r4Z
      subss xmm0, r4GrFirst
      divss xmm0, r4GrCell
      cvttss2si eax, xmm0
      mov dGridZ, eax
      invoke TrackHeight, xsi, dGridX, dGridZ
      movss [xsi].Probe.Pos.r4Y, xmm0

      invoke TrackRandom, xsi, $CReal4(11.0), $CReal4(16.0) ;Half of the width of the house [m]
      movss Box[12], xmm0
      invoke TrackRandom, xsi, $CReal4(11.0), $CReal4(16.0)
      movss Box[20], xmm0
      xorps xmm1, xmm1
      subss xmm1, xmm0
      movss Box[8], xmm1
      xorps xmm1, xmm1
      subss xmm1, Box[12]
      movss Box[0], xmm1
      m2m Box[4], $CReal4(-12.0), eax                   ;Begins below the ground
      invoke TrackRandom, xsi, $CReal4(0.0), r4TkOne
      mulss xmm0, xmm0
      mulss xmm0, $CReal4(84.0)                         ;Many low houses, few high ones: 17 to 101 m
      addss xmm0, $CReal4(17.5)
      movss Box[16], xmm0
      mov xdi, $invoke(MeshBegin, xsi, TEX_WALL)
      invoke MeshBox, xdi, addr [xsi].Probe, addr Box, $CReal4(0.0178571)   ;16 windows per 56 m
      invoke TrackRandom, xsi, $CReal4(170.0), $CReal4(300.0) ;Not all houses are equally bright
      movss r4Bright, xmm0
      invoke MeshGlow, xdi, 0, r4Bright
      ;Other windows are bright in each house
      for Item, <U, V>
        invoke TrackRandom, xsi, $CReal4(0.0), $CReal4(15.99) ;;0 to 15: whole windows
        cvttss2si eax, xmm0
        cvtsi2ss xmm0, eax
        mulss xmm0, $CReal4(0.0625)
        movss r4Shift&Item, xmm0
      endm
      mov xbx, [xdi].TRACKMESH.pVerts
      mov dFirst, 0
      .while dFirst < 24                                ;Corners of the box
        movss xmm0, [xbx].D3TEXVERTEX.r4U
        addss xmm0, r4ShiftU
        movss xmm1, [xbx].D3TEXVERTEX.r4V
        addss xmm1, r4ShiftV
        .if dFirst >= 16 && dFirst < 20                 ;The roof is dark
          movss xmm0, $CReal4(0.01)
          movss xmm1, xmm0
        .endif
        movss [xbx].D3TEXVERTEX.r4U, xmm0
        movss [xbx].D3TEXVERTEX.r4V, xmm1
        SetMaterial xbx, $CReal4(128.0)                 ;MAT_MODEL. It depends on r4V
        add xbx, sizeof D3TEXVERTEX
        inc dFirst
      .endw
      invoke MeshEnd, xsi, xdi
@@Next:
      inc dCol
    .endw
    inc dRow
  .endw

  ;Street lamps, on the left and on the right side
  mov dSample, LAMP_STEP/2                              ;The same places as in MakeLamps
  .while TRUE
    mov eax, dSample
    .break .if eax >= [xsi].dSampleCount
    shl eax, 6
    add xax, [xsi].pSamples
    mov xbx, xax
    .if $invoke(TrackInRange, xsi, [xbx].TRACKSAMPLE.r4At, RANGE_TUNNEL) == FALSE
      movss xmm0, [xbx].TRACKSAMPLE.r4Half
      addss xmm0, $CReal4(1.7)
      mov eax, dSample
      xor edx, edx
      mov ecx, 24                                       ;24 = 2 lamps: one on each side
      div ecx
      .if edx >= 12
        xorps xmm1, xmm1
        subss xmm1, xmm0
        movss xmm0, xmm1
      .endif
      movss r4Side, xmm0
      ;Post
      mov xdi, $invoke(MeshBegin, xsi, TEX_BARRIER)
      movss xmm0, r4Side
      subss xmm0, $CReal4(0.15)
      movss Box[0], xmm0
      addss xmm0, $CReal4(0.3)
      movss Box[12], xmm0
      m2m Box[4], $CReal4(-5.0), eax                    ;Begins below the ground
      m2m Box[16], $CReal4(8.0), eax
      m2m Box[8], $CReal4(-0.15), eax
      m2m Box[20], $CReal4(0.15), eax
      invoke MeshBox, xdi, xbx, addr Box, $CReal4(0.02)
      invoke MeshEnd, xsi, xdi
      ;Lamp, above the border of the road
      mov xdi, $invoke(MeshBegin, xsi, TEX_PLANT)
      movss xmm0, r4Side
      xorps xmm1, xmm1
      movss xmm2, $CReal4(-2.6)
      comiss xmm0, xmm1
      .if CARRY?
        movss xmm2, $CReal4(0.0)
      .endif
      addss xmm0, xmm2
      movss Box[0], xmm0
      addss xmm0, $CReal4(2.6)
      movss Box[12], xmm0
      m2m Box[4], $CReal4(7.8), eax                     ;Arm with the lamp above the track
      m2m Box[16], $CReal4(8.15), eax
      m2m Box[8], $CReal4(-0.4), eax
      m2m Box[20], $CReal4(0.4), eax
      invoke MeshBox, xdi, xbx, addr Box, $CReal4(0.1)
      invoke MeshGlow, xdi, 0, $CReal4(290.0)           ;The lamp shines by itself
      invoke MeshEnd, xsi, xdi
    .endif
    add dSample, LAMP_STEP
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackNearest
; Purpose:    Find the sample next to a point in the landscape.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: x.
;             Arg3: z.
; Return:     xax -> TRACKSAMPLE.
;             xmm0 = distance from the center of the track.

TrackNearest proc pTrack:POINTER, r4X:REAL4, r4Z:REAL4
  mov xcx, pTrack
  mov edx, [xcx].$Obj(HoverTrack).dSampleCount
  mov xcx, [xcx].$Obj(HoverTrack).pSamples
  mov xax, xcx
  movss xmm2, $CReal4(1.0e12)
  movss xmm3, r4X
  movss xmm4, r4Z
  .while edx != 0
    movss xmm0, [xcx].TRACKSAMPLE.Pos.r4X
    movss xmm1, [xcx].TRACKSAMPLE.Pos.r4Z
    subss xmm0, xmm3
    subss xmm1, xmm4
    mulss xmm0, xmm0
    mulss xmm1, xmm1
    addss xmm0, xmm1
    comiss xmm0, xmm2
    .if CARRY?
      movss xmm2, xmm0
      mov xax, xcx
    .endif
    add xcx, 2*sizeof TRACKSAMPLE
    sub edx, 2
  .endw
  sqrtss xmm0, xmm2
  ret
TrackNearest endp

; --------------------------------------------------------------------------------------------------
; Macros:     TkAddNoise, TkFace
; Purpose:    Parts of MakeGround and MakeGroundMesh.

TkAddNoise macro Rate:req, Size:req, Number:req         ;;Add a noise to r4Natural
  invoke TrackNoise, r4X, r4Z, $CReal4(Rate), Number
  mulss xmm0, $CReal4(Size)
  addss xmm0, r4Natural
  movss r4Natural, xmm0
endm

TkFace macro Vertex1:req, Vertex2:req, Vertex3:req      ;;Add a triangle, if it belongs to this texture
  imul eax, Vertex1, sizeof D3TEXVERTEX                 ;;Steepness: largest difference of the heights
  add xax, [xdi].TRACKMESH.pVerts
  movss xmm0, [xax].D3TEXVERTEX.r4Y
  movss xmm1, xmm0
  for Item, <Vertex2, Vertex3>
    imul eax, Item, sizeof D3TEXVERTEX
    add xax, [xdi].TRACKMESH.pVerts
    minss xmm0, [xax].D3TEXVERTEX.r4Y
    maxss xmm1, [xax].D3TEXVERTEX.r4Y
  endm
  subss xmm1, xmm0
  divss xmm1, r4GrCell
  mov ecx, TEX_SAND
  comiss xmm1, r4GrSteep
  .if !CARRY?
    mov ecx, TEX_ROCK
  .endif
  .if ecx == dTexture
    invoke MeshTri, xdi, Vertex1, Vertex2, Vertex3
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeGround
; Purpose:    Calculate the heights of the landscape and create its meshes.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.MakeGround, uses xbx xdi xsi
  local dCol:DWORD, dRow:DWORD, r4X:REAL4, r4Z:REAL4, r4Natural:REAL4, r4Near:REAL4, r4Level:REAL4, r4Low:REAL4, r4High:REAL4

  SetObject xsi
  mov xdi, [xsi].pHeights
  mov dRow, 0
  .while dRow < GROUND_ROW
    cvtsi2ss xmm0, dRow
    mulss xmm0, r4GrCell
    addss xmm0, r4GrFirst
    movss r4Z, xmm0
    mov dCol, 0
    .while dCol < GROUND_ROW
      cvtsi2ss xmm0, dCol
      mulss xmm0, r4GrCell
      addss xmm0, r4GrFirst
      movss r4X, xmm0

      ;Hills
      m2m r4Natural, $CReal4(4.0), eax
      TkAddNoise 0.0062, 34.0, 1
      TkAddNoise 0.0125, 20.0, 2
      TkAddNoise 0.027, 11.0, 3
      TkAddNoise 0.06, 6.0, 4
      ;Table mountains
      invoke TrackNoise, r4X, r4Z, $CReal4(0.0085), 5   ;Large areas for the mountains
      movss r4Level, xmm0
      invoke TrackSmooth, r4Level, $CReal4(0.56), $CReal4(0.62)
      mulss xmm0, $CReal4(42.0)                         ;Height of the table mountains [m]
      addss xmm0, r4Natural
      movss r4Natural, xmm0
      ;Mountains at the border
      movss xmm0, r4X
      movss xmm1, r4Z
      andps xmm0, OWORD ptr Tk16Abs
      andps xmm1, OWORD ptr Tk16Abs
      maxss xmm0, xmm1
      movss r4Level, xmm0
      invoke TrackSmooth, r4Level, $CReal4(545.0), $CReal4(625.0) ;Ring of mountains around the track
      movss r4High, xmm0
      invoke TrackSmooth, r4Level, $CReal4(640.0), $CReal4(720.0)   ;The end of the ground is behind them
      mulss xmm0, $CReal4(-2.2)                         ;Behind the ring the ground falls down
      addss xmm0, r4High
      mulss xmm0, $CReal4(70.0)                         ;Height of the ring [m]
      addss xmm0, r4Natural
      movss r4Natural, xmm0

      .if [xsi].dTheme == THEME_CITY                    ;Nearly flat
        m2m r4Natural, r4TkTwo, eax
        TkAddNoise 0.0062, 7.0, 1
      .endif

      ;The track, lower edge of the road
      invoke TrackNearest, xsi, r4X, r4Z
      movss r4Near, xmm0
      mov xbx, xax
      movss xmm1, [xbx].TRACKSAMPLE.R.r4Y
      andps xmm1, OWORD ptr Tk16Abs
      mulss xmm1, [xbx].TRACKSAMPLE.r4Half
      movss xmm2, [xbx].TRACKSAMPLE.Pos.r4Y
      subss xmm2, xmm1
      subss xmm2, r4GrBelow
      .if [xbx].TRACKSAMPLE.r4Gap != 0                  ;A trench below the gap
        subss xmm2, $CReal4(16.0)
      .endif
      movss r4Level, xmm2
      movss xmm0, [xbx].TRACKSAMPLE.r4Half
      addss xmm0, r4GrFlat
      movss r4Low, xmm0
      addss xmm0, r4GrRise
      movss r4High, xmm0
      movss xmm0, r4Near
      subss xmm0, r4Low
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      mulss xmm0, $CReal4(0.10)                         ;The bottom of the canyon rises a little
      addss xmm0, r4Level
      movss r4Level, xmm0
      invoke TrackSmooth, r4Near, r4Low, r4High
      movss xmm1, r4Natural
      maxss xmm1, r4Level                               ;The track never lies on a dam
      subss xmm1, r4Level
      mulss xmm0, xmm1
      addss xmm0, r4Level
      movss REAL4 ptr [xdi], xmm0
      add xdi, sizeof REAL4
      inc dCol
    .endw
    inc dRow
  .endw

  mov dRow, 0
  .while dRow < GROUND_CELLS
    mov dCol, 0
    .while dCol < GROUND_CELLS
      OCall xsi.MakeGroundMesh, dCol, dRow
      add dCol, GROUND_CHUNK
    .endw
    add dRow, GROUND_CHUNK
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  TrackHeight
; Purpose:    Get the height of a grid point. Points outside of the grid have the height of its border.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: Column.
;             Arg3: Row.
; Return:     xmm0 = height.

TrackHeight proc pTrack:POINTER, sdCol:SDWORD, sdRow:SDWORD
  for Item, <sdCol, sdRow>
    mov eax, Item
    .if SDWORD ptr eax < 0
      xor eax, eax
    .elseif eax > GROUND_CELLS
      mov eax, GROUND_CELLS
    .endif
    mov Item, eax
  endm
  mov xcx, pTrack
  mov xcx, [xcx].$Obj(HoverTrack).pHeights
  imul eax, sdRow, GROUND_ROW
  add eax, sdCol
  movss xmm0, REAL4 ptr [xcx + 4*xax]
  ret
TrackHeight endp

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeGroundMesh
; Purpose:    Create two meshes for a part of the ground: sand for the flat triangles, rock for the others.
; Arguments:  Arg1: First column.
;             Arg2: First row.
; Return:     Nothing.

Method HoverTrack.MakeGroundMesh, uses xbx xdi xsi, dFirstCol:DWORD, dFirstRow:DWORD
  local dTexture:DWORD, dCol:DWORD, dRow:DWORD, dGridX:DWORD, dGridZ:DWORD, Point:D3Vector, Normal:D3Vector, r4U:REAL4, r4V:REAL4
  local dCornerA:DWORD, dCornerB:DWORD, dCornerC:DWORD, dCornerD:DWORD

  SetObject xsi
  mov dTexture, TEX_SAND
  .while dTexture <= TEX_ROCK
    mov xdi, $invoke(MeshBegin, xsi, dTexture)
    mov dRow, 0
    .while dRow <= GROUND_CHUNK
      mov dCol, 0
      .while dCol <= GROUND_CHUNK
        mov eax, dFirstCol
        add eax, dCol
        mov dGridX, eax
        mov ecx, dFirstRow
        add ecx, dRow
        mov dGridZ, ecx
        cvtsi2ss xmm0, dGridX
        cvtsi2ss xmm1, dGridZ
        mulss xmm0, r4GrCell
        mulss xmm1, r4GrCell
        addss xmm0, r4GrFirst
        addss xmm1, r4GrFirst
        movss Point.r4X, xmm0
        movss Point.r4Z, xmm1
        invoke TrackHeight, xsi, dGridX, dGridZ
        movss Point.r4Y, xmm0
        ;Normal = (left - right, 2*cell, front - back)
        dec dGridX
        invoke TrackHeight, xsi, dGridX, dGridZ
        movss Normal.r4X, xmm0
        add dGridX, 2
        invoke TrackHeight, xsi, dGridX, dGridZ
        movss xmm1, Normal.r4X
        subss xmm1, xmm0
        movss Normal.r4X, xmm1
        dec dGridX
        dec dGridZ
        invoke TrackHeight, xsi, dGridX, dGridZ
        movss Normal.r4Z, xmm0
        add dGridZ, 2
        invoke TrackHeight, xsi, dGridX, dGridZ
        movss xmm1, Normal.r4Z
        subss xmm1, xmm0
        movss Normal.r4Z, xmm1
        m2m Normal.r4Y, $CReal4(20.0), eax              ;Distance of the two neighbours, 2*10 m
        VNormal Normal
        movss xmm0, $CReal4(0.93)                       ;Color and structure change with the slope
        subss xmm0, Normal.r4Y
        mulss xmm0, $CReal4(4.8)
        xorps xmm1, xmm1
        maxss xmm0, xmm1
        minss xmm0, r4TkOne
        movss r4U, xmm0
        invoke TrackTint, r4U
        cvtsi2ss xmm0, dCol
        cvtsi2ss xmm1, dRow
        .if dTexture == TEX_ROCK                        ;Layers: the texture follows the height
          addss xmm0, xmm1
          mulss xmm0, $CReal4(0.1)
          movss xmm1, Point.r4Y
          mulss xmm1, $CReal4(-0.02)
        .else
          mulss xmm0, $CReal4(0.25)                     ;40 m
          mulss xmm1, $CReal4(0.25)
        .endif
        movss r4U, xmm0
        movss r4V, xmm1
        invoke MeshVertex, xdi, addr Point, addr Normal, r4U, r4V
        inc dCol
      .endw
      inc dRow
    .endw

    mov dRow, 0
    .while dRow < GROUND_CHUNK
      mov dCol, 0
      .while dCol < GROUND_CHUNK
        mov eax, dRow
        imul eax, eax, GROUND_CHUNK + 1
        add eax, dCol
        mov dCornerA, eax                                     ;South west
        inc eax
        mov dCornerD, eax                                     ;South east
        add eax, GROUND_CHUNK
        mov dCornerB, eax                                     ;North west
        inc eax
        mov dCornerC, eax                                     ;North east
        TkFace dCornerA, dCornerB, dCornerC
        TkFace dCornerA, dCornerC, dCornerD
        inc dCol
      .endw
      inc dRow
    .endw
    invoke MeshEnd, xsi, xdi
    inc dTexture
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      TkScaled
; Purpose:    Multiply a constant with the size of the prop.

TkScaled macro Target:req, Value:req
  movss xmm0, r4Size
  mulss xmm0, $CReal4(Value)
  movss Target, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeProps
; Purpose:    Place cactuses and boulders beside the track.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.MakeProps, uses xbx xdi xsi
  local dLeft:DWORD, r4X:REAL4, r4Z:REAL4, r4Turn:REAL4, r4Size:REAL4, Base:D3Vector, dCol:DWORD, dRow:DWORD
  local r4A:REAL4, r4B:REAL4, r4C:REAL4, r4Next:REAL4, r4Side:REAL4

  SetObject xsi
  mov dLeft, PROP_COUNT
  .if [xsi].dTheme == THEME_ICE
    mov dLeft, PROP_COUNT_ICE
  .endif
  .while dLeft != 0
    invoke TrackRandom, xsi, $CReal4(-560.0), $CReal4(560.0) ;Somewhere in the landscape [m]
    movss r4X, xmm0
    invoke TrackRandom, xsi, $CReal4(-560.0), $CReal4(560.0)
    movss r4Z, xmm0
    invoke TrackNearest, xsi, r4X, r4Z
    subss xmm0, [xax].TRACKSAMPLE.r4Half
    comiss xmm0, $CReal4(7.0)                           ;Not too near to the track ...
    jb @@Next
    comiss xmm0, $CReal4(70.0)                          ;... and not too far away from it [m]
    ja @@Next

    ;Lowest corner of the cell
    movss xmm0, r4X
    subss xmm0, r4GrFirst
    divss xmm0, r4GrCell
    cvttss2si eax, xmm0
    mov dCol, eax
    movss xmm0, r4Z
    subss xmm0, r4GrFirst
    divss xmm0, r4GrCell
    cvttss2si eax, xmm0
    mov dRow, eax
    invoke TrackHeight, xsi, dCol, dRow
    movss Base.r4Y, xmm0
    for Item, <<inc dCol>, <inc dRow>, <dec dCol>>
      Item
      invoke TrackHeight, xsi, dCol, dRow
      minss xmm0, Base.r4Y
      movss Base.r4Y, xmm0
    endm
    movss xmm0, Base.r4Y
    subss xmm0, $CReal4(0.3)
    movss Base.r4Y, xmm0
    m2m Base.r4X, r4X, eax
    m2m Base.r4Z, r4Z, eax
    invoke TrackRandom, xsi, $CReal4(0.0), $CReal4(6.0) ;Any direction, about 2*pi
    movss r4Turn, xmm0
    invoke TrackRandom, xsi, $CReal4(0.7), $CReal4(1.4)
    movss r4Size, xmm0

    mov eax, dLeft
    and eax, 3
    .if eax != 0 && [xsi].dTheme != THEME_ICE
      ;Cactus with 2 arms
      mov xdi, $invoke(MeshBegin, xsi, TEX_PLANT)
      TkScaled r4A, 0.55
      TkScaled r4B, 0.42
      TkScaled r4C, 6.2
      invoke MeshColumn, xdi, addr Base, r4A, r4B, r4C, r4Turn, $CReal4(0.3)
      fld r4Turn
      fsincos
      fmul r4Size
      fmul $CReal4(1.15)
      fstp r4A
      fmul r4Size
      fmul $CReal4(1.15)
      fstp r4B
      for Item, <addss, subss>
        movss xmm0, r4X
        Item xmm0, r4A
        movss Base.r4X, xmm0
        movss xmm0, r4Z
        Item xmm0, r4B
        movss Base.r4Z, xmm0
        movss xmm0, r4Size
        mulss xmm0, $CReal4(2.2)
        addss xmm0, Base.r4Y
        movss Base.r4Y, xmm0
        TkScaled r4C, 0.48
        TkScaled r4Next, 0.30
        TkScaled r4Side, 2.0
        invoke MeshColumn, xdi, addr Base, r4C, r4Next, r4Side, r4Turn, $CReal4(0.3)
        movss xmm0, Base.r4Y
        movss xmm1, r4Size
        mulss xmm1, $CReal4(1.4)
        subss xmm0, xmm1
        movss Base.r4Y, xmm0
      endm
    .else
      ;Boulder
      mov xdi, $invoke(MeshBegin, xsi, TEX_ROCK)
      TkScaled r4A, 3.2
      movss xmm0, Base.r4Y
      addss xmm0, r4Size
      movss Base.r4Y, xmm0
      invoke MeshRock, xdi, addr Base, r4A
    .endif
    invoke MeshEnd, xsi, xdi
@@Next:
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeLamps
; Purpose:    Calculate the places of the street lamps. MeshVertex uses them.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.MakeLamps, uses xbx xdi xsi
  local dSample:DWORD, r4Side:REAL4

  SetObject xsi
  mov [xsi].dLampCount, 0
  .if [xsi].dTheme == THEME_CITY
    lea xdi, [xsi].Lamps
    mov dSample, LAMP_STEP/2
    .while TRUE
      mov eax, dSample
      .break .if eax >= [xsi].dSampleCount
      .break .if [xsi].dLampCount == LAMP_MAX
      shl eax, 6                                        ;sizeof TRACKSAMPLE = 64
      add xax, [xsi].pSamples
      mov xbx, xax
      .if $invoke(TrackInRange, xsi, [xbx].TRACKSAMPLE.r4At, RANGE_TUNNEL) == FALSE
        movss xmm0, [xbx].TRACKSAMPLE.r4Half
        addss xmm0, $CReal4(0.2)                        ;Middle of the arm
        mov eax, dSample
        xor edx, edx
        mov ecx, 2*LAMP_STEP
        div ecx
        .if edx >= LAMP_STEP                            ;On the left side
          xorps xmm0, OWORD ptr Sl16Sign
        .endif
        movss r4Side, xmm0
        invoke MeshPoint, xdi, xbx, r4Side, $CReal4(7.7), $CReal4(0.0)
        add xdi, sizeof D3Vector
        inc [xsi].dLampCount
      .endif
      add dSample, LAMP_STEP
    .endw
  .endif
  lea xax, [xsi].Lamps
  mov pTkLamps, xax
  m2m dTkLamps, [xsi].dLampCount, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeTrees
; Purpose:    Place firs, bushes or the trees of the city. SceneLight draws them.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.MakeTrees, uses xbx xdi xsi
  local dLeft:DWORD, dCol:DWORD, dRow:DWORD, r4X:REAL4, r4Z:REAL4, r4Low:REAL4, r4High:REAL4, r4Side:REAL4, dSample:DWORD

  SetObject xsi
  mov [xsi].dTreeCount, 0
  mov xdi, [xsi].pTrees
  .if [xsi].dTheme == THEME_CITY
    mov dSample, 0
    .while TRUE
      mov eax, dSample
      .break .if eax >= [xsi].dSampleCount
      shl eax, 6                                        ;sizeof TRACKSAMPLE = 64
      add xax, [xsi].pSamples
      mov xbx, xax
      .if $invoke(TrackInRange, xsi, [xbx].TRACKSAMPLE.r4At, RANGE_TUNNEL) == FALSE
        invoke TrackRandom, xsi, $CReal4(5.4), $CReal4(6.6) ;Distance from the road
        addss xmm0, [xbx].TRACKSAMPLE.r4Half
        mov eax, dSample
        and eax, 8                                      ;8 = distance of the trees in samples
        .if ZERO?
          xorps xmm0, OWORD ptr Sl16Sign
        .endif
        movss r4Side, xmm0
        invoke MeshPoint, xdi, xbx, r4Side, $CReal4(-2.6), $CReal4(0.0)
        invoke TrackRandom, xsi, $CReal4(3.0), $CReal4(4.2)
        movss [xdi].SCENETREE.r4Size, xmm0
        mov [xdi].SCENETREE.dShape, 0                   ;Wide tree
        m2m [xdi].SCENETREE.Tint.r4Blue, $CReal4(26.0), eax ;Dark at night
        m2m [xdi].SCENETREE.Tint.r4Green, $CReal4(46.0), eax
        m2m [xdi].SCENETREE.Tint.r4Red, $CReal4(38.0), eax
        add xdi, sizeof SCENETREE
        inc [xsi].dTreeCount
      .endif
      add dSample, 8
    .endw
    ExitMethod
  .endif

  mov dLeft, BUSH_TRIES
  .if [xsi].dTheme == THEME_ICE
    mov dLeft, TREE_TRIES
  .endif
  .while dLeft != 0
    dec dLeft
    .break .if [xsi].dTreeCount == TREE_MAX
    invoke TrackRandom, xsi, $CReal4(-640.0), $CReal4(640.0) ;Somewhere in the landscape [m]
    movss r4X, xmm0
    invoke TrackRandom, xsi, $CReal4(-640.0), $CReal4(640.0)
    movss r4Z, xmm0
    invoke TrackNearest, xsi, r4X, r4Z
    subss xmm0, [xax].TRACKSAMPLE.r4Half
    comiss xmm0, $CReal4(8.0)                           ;Not on the track
    .continue .if CARRY?
    .if [xsi].dTheme == THEME_ICE
      invoke TrackNoise, r4X, r4Z, $CReal4(0.012), 9    ;Woods and clearings
      movss r4Low, xmm0
      invoke TrackRandom, xsi, $CReal4(-0.10), $CReal4(0.10)
      addss xmm0, r4Low
      comiss xmm0, $CReal4(0.46)
      .continue .if CARRY?
    .endif
    ;Lowest and highest corner of the cell
    movss xmm0, r4X
    subss xmm0, r4GrFirst
    divss xmm0, r4GrCell
    cvttss2si eax, xmm0
    mov dCol, eax
    movss xmm0, r4Z
    subss xmm0, r4GrFirst
    divss xmm0, r4GrCell
    cvttss2si eax, xmm0
    mov dRow, eax
    invoke TrackHeight, xsi, dCol, dRow
    movss r4Low, xmm0
    movss r4High, xmm0
    for Item, <<inc dCol>, <inc dRow>, <dec dCol>>
      Item
      invoke TrackHeight, xsi, dCol, dRow
      movss xmm1, xmm0
      minss xmm0, r4Low
      movss r4Low, xmm0
      maxss xmm1, r4High
      movss r4High, xmm1
    endm
    movss xmm0, r4High
    subss xmm0, r4Low
    comiss xmm0, $CReal4(8.0)                           ;Too steep
    .continue .if !CARRY?
    mulss xmm0, $CReal4(0.4)                            ;Nearly the middle
    addss xmm0, r4Low
    movss [xdi].SCENETREE.Pos.r4Y, xmm0
    m2m [xdi].SCENETREE.Pos.r4X, r4X, eax
    m2m [xdi].SCENETREE.Pos.r4Z, r4Z, eax
    .if [xsi].dTheme == THEME_ICE
      mov [xdi].SCENETREE.dShape, 2                     ;Fir
      test dLeft, 3
      .if ZERO?
        mov [xdi].SCENETREE.dShape, 4                   ;Group of firs
      .endif
      invoke TrackRandom, xsi, $CReal4(3.0), $CReal4(6.4)
      movss [xdi].SCENETREE.r4Size, xmm0
      invoke TrackRandom, xsi, $CReal4(84.0), $CReal4(115.0)
      movss [xdi].SCENETREE.Tint.r4Green, xmm0
      movss xmm1, xmm0
      mulss xmm1, $CReal4(0.62)
      mulss xmm0, $CReal4(0.74)
    .else
      mov [xdi].SCENETREE.dShape, 3                     ;Bush
      invoke TrackRandom, xsi, $CReal4(0.5), $CReal4(1.3)
      movss [xdi].SCENETREE.r4Size, xmm0
      invoke TrackRandom, xsi, $CReal4(120.0), $CReal4(160.0)
      movss [xdi].SCENETREE.Tint.r4Green, xmm0
      movss xmm1, xmm0
      mulss xmm1, $CReal4(0.60)
    .endif
    movss [xdi].SCENETREE.Tint.r4Blue, xmm1
    movss [xdi].SCENETREE.Tint.r4Red, xmm0
    add xdi, sizeof SCENETREE
    inc [xsi].dTreeCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverTrack.MakeWater
; Purpose:    Fill the trenches below the gaps of the road with water.
; Arguments:  None.
; Return:     Nothing.

Method HoverTrack.MakeWater, uses xbx xdi xsi
  local dRange:DWORD, Point:D3Vector, r4Long:REAL4, r4Place:REAL4, r4Along:REAL4, dCorner:DWORD

  SetObject xsi
  mov dRange, 0
  .while TRUE
    mov eax, dRange
    .break .if eax >= [xsi].dRangeCount
    imul eax, eax, sizeof TRACKRANGE
    lea xbx, [xsi + xax].$Obj(HoverTrack).Ranges
    .if [xbx].TRACKRANGE.dKind == RANGE_GAP
      movss xmm0, [xbx].TRACKRANGE.r4From
      addss xmm0, [xbx].TRACKRANGE.r4To
      mulss xmm0, r4TkHalf
      movss r4Place, xmm0
      movss xmm0, [xbx].TRACKRANGE.r4To
      subss xmm0, [xbx].TRACKRANGE.r4From
      mulss xmm0, r4TkHalf
      addss xmm0, $CReal4(16.0)                         ;The banks hide the rest [m]
      movss r4Long, xmm0
      invoke TrackAt, xsi, r4Place, addr [xsi].Probe
      m2z [xsi].Probe.T.r4Y                             ;Horizontal
      m2z [xsi].Probe.R.r4Y
      mov xdi, $invoke(MeshBegin, xsi, TEX_ROAD)
      m2m r4TkMaterial, $CReal4(240.0), eax             ;MAT_WATER
      mov dCorner, 0
      .while dCorner < 4                                ;Left behind, left ahead, right ahead, right behind
        movss xmm0, r4Long
        mov eax, dCorner
        .if eax == 0 || eax == 3
          xorps xmm0, OWORD ptr Sl16Sign
        .endif
        movss r4Along, xmm0
        movss xmm0, $CReal4(90.0)                       ;Half width [m]
        .if dCorner < 2
          xorps xmm0, OWORD ptr Sl16Sign
        .endif
        movss r4Place, xmm0
        invoke MeshPoint, addr Point, addr [xsi].Probe, r4Place, $CReal4(-13.5), r4Along ;5 m deep
        invoke MeshVertex, xdi, addr Point, offset TkUp, $CReal4(0.0), $CReal4(0.0)
        inc dCorner
      .endw
      invoke MeshGlow, xdi, 0, $CReal4(0.0)             ;SceneLight calculates the color
      invoke MeshTri, xdi, 0, 1, 2
      invoke MeshTri, xdi, 0, 2, 3
      invoke MeshEnd, xsi, xdi
    .endif
    inc dRange
  .endw
MethodEnd
