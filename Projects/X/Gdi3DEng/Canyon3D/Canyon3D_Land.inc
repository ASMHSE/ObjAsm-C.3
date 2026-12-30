; ==================================================================================================
; Title:      Canyon3D_Land.inc
; Author:     G. Friedrich
; Version:    See Canyon3D.asm
; Purpose:    Endless landscape with a canyon: ground, water, plants and sky.
; Notes:      - A formula made of noise gives the height of each place (LandHeight). The canyon follows
;               a curved line to the north (LandLine). So the landscape has no end and no file.
;             - The ground consists of chunks of 320 x 320 m. 13 rows of 15 chunks are in memory, new
;               rows are calculated ahead of the camera, a few chunks per picture.
;             - Each chunk has 3 levels of detail: cells of 20, 40 and 80 m. Before a coarser level is
;               used, the corners move slowly to its shape and color. Each corner does it by its own
;               distance to the camera, so neighbouring chunks always have the same edge and nothing
;               changes at the moment when the level is switched, see LANDLEVEL. Vertical skirts hide
;               the last tiny gaps between different levels.
;             - Colors and light are stored in the corners, including the shadows of the hills. The
;               textures are gray.
;             - A theme (LandThemes) defines shape, colors, sun and haze.
;             - Units: meters. x = east, y = up, z = north. Angles: 0 = north, positive to the right.
; ==================================================================================================


CanyonLandID        equ   900021                        ;Used only in this application

;Shapes, see Canyon3D_Models.inc
MODEL_JET           equ   0                             ;The same order as in Canyon3D_Models.py
MODEL_FIGHTER       equ   1
MODEL_HELI          equ   2
MODEL_ROTOR         equ   3
MODEL_SAM           equ   4
MODEL_BUNKER        equ   5
MODEL_TURRET        equ   6
MODEL_BOMBER        equ   7
MODEL_MISSILE       equ   8
MODEL_TRACER        equ   9
MODEL_FORT          equ   10
MODEL_ENGINE        equ   11
MODEL_CORE          equ   12
MODEL_RING          equ   13
MODEL_ARCH          equ   14
MODEL_VIADUCT       equ   15
MODEL_SPIRES        equ   16
MODEL_CACTUS        equ   17
MODEL_PINE          equ   18
MODEL_BOULDER       equ   19
MODEL_CRYSTAL       equ   20
MODEL_DEPOT         equ   21
MODEL_DEBRIS        equ   22
MODEL_COUNT         equ   23
PLANT_FIR           equ   100                           ;Pictures of trees, see Common\SceneLight.inc
PLANT_FIRS          equ   101                           ;Group of firs
PLANT_BUSH          equ   102

LAND_ROWS           equ   13                            ;Rows of chunks ahead, 4160 m
LAND_COLS           equ   15                            ;Columns of chunks, 4800 m
LAND_CHUNKS         equ   LAND_ROWS*LAND_COLS
LAND_CELLS          equ   16                            ;Per side, finest level
LAND_SIZE           equ   320                           ;Size of a chunk [m]
LAND_LINE           equ   LAND_CELLS + 1
LAND_GRID           equ   LAND_CELLS + 3                ;With a border of one cell
LAND_LEVELS         equ   3
LAND_REACH          equ   4                             ;Cells of the finest level in a cell of the coarsest one
LAND_PROPS          equ   48                            ;Plants and stones per chunk

LEVEL0_VERTS        equ   17*17 + 4*17                  ;Grid and 4 skirts, they hide the gaps between the levels
LEVEL1_VERTS        equ   9*9 + 4*9
LEVEL2_VERTS        equ   5*5 + 4*5
LEVEL0_TRIS         equ   2*16*16 + 8*16
LEVEL1_TRIS         equ   2*8*8 + 8*8
LEVEL2_TRIS         equ   2*4*4 + 8*4
LAND_CHUNK_VERTS    equ   2*(LEVEL0_VERTS + LEVEL1_VERTS + LEVEL2_VERTS)   ;Ground and cliff
LAND_CHUNK_TRIS     equ   LEVEL0_TRIS + LEVEL1_TRIS + LEVEL2_TRIS

WATER_COLS          equ   24                            ;Grid of the water around the camera
WATER_ROWS          equ   22
TEX_GROUND          equ   0
TEX_CLIFF           equ   1
TEX_HULL            equ   2
TEX_PLAIN           equ   3
TEX_COUNT           equ   4

THEME_CANYON        equ   0
THEME_ALPINE        equ   1
THEME_STORM         equ   2
THEME_COUNT         equ   3

;Color, the order of the light values
LANDCOLOR struc
  r4Blue        REAL4     ?
  r4Green       REAL4     ?
  r4Red         REAL4     ?
LANDCOLOR ends

LANDTHEME struc
  dHaze         DWORD     ?                             ;Color for smoke and fire
  r4HazeFrom    REAL4     ?
  r4HazeTo      REAL4     ?
  Sun           D3Vector  {}                            ;Direction to the sun
  SunLight      LANDCOLOR {}                            ;Factors
  Ambient       LANDCOLOR {}
  r4Curve1      REAL4     ?                             ;Line of the canyon: size [m] and rate [rad/m] of 2 waves
  r4Rate1       REAL4     ?
  r4Curve2      REAL4     ?
  r4Rate2       REAL4     ?
  r4Half        REAL4     ?                             ;Half width of the floor
  r4Wall        REAL4     ?                             ;Width of the wall
  r4Tall        REAL4     ?                             ;Height of the land beside the canyon
  r4Terrace     REAL4     ?                             ;0..1: steps in the walls
  r4Ridge       REAL4     ?                             ;Additional height of sharp mountains
  r4RidgeRun    REAL4     ?                             ;They reach their height in this distance
  r4Rough2      REAL4     ?                             ;Height of the hills on the floor
  r4Rough3      REAL4     ?                             ;Height of small bumps
  r4River       REAL4     ?                             ;Depth
  r4RiverHalf   REAL4     ?                             ;Half width
  r4Lake        REAL4     ?                             ;Depth of the lakes
  r4Water       REAL4     ?                             ;Height of the water
  Lower         LANDCOLOR {}                            ;Color of flat ground
  Upper         LANDCOLOR {}                            ;Color of flat ground above r4UpperFrom..r4UpperTo
  r4UpperFrom   REAL4     ?
  r4UpperTo     REAL4     ?
  RockA         LANDCOLOR {}                            ;Layers of the cliffs
  RockB         LANDCOLOR {}
  r4Layers      REAL4     ?                             ;[rad/m]
  Shore         LANDCOLOR {}
  Deep          LANDCOLOR {}                            ;Color of the water, seen from above
  Mirror        LANDCOLOR {}                            ;and at a flat angle
  dLava         DWORD     ?                             ;TRUE: the water is lava
  dProps        DWORD     4 dup(?)                      ;MODEL_xxx, PLANT_xxx
  dPropCount    DWORD     ?
LANDTHEME ends

;Values that depend only on z
LANDPLACE struc
  r4Center      REAL4     ?                             ;x of the canyon
  r4Half        REAL4     ?
  r4Lake        REAL4     ?                             ;0..1
  r4Slope       REAL4     ?                             ;dx/dz of the line
LANDPLACE ends

LANDPROP struc
  Pos           D3Vector  {}
  r4Yaw         REAL4     ?
  r4Size        REAL4     ?
  dModel        DWORD     ?
LANDPROP ends

;Colors and material of a corner: Exact + Change*(0..1)
LANDSHAPE struc
  Exact         LANDCOLOR {}
  r4Material    REAL4     ?
  Change        LANDCOLOR {}                            ;Difference to the next level
  r4MatChange   REAL4     ?
LANDSHAPE ends

LANDCHUNK struc
  sdRow         SDWORD    ?                             ;-1000000 = empty
  dCol          DWORD     ?
  pVerts        POINTER   ?                             ;-> LAND_CHUNK_VERTS x D3TEXVERTEX
  pIndices      POINTER   ?
  pShapes       POINTER   ?                             ;-> LAND_CHUNK_VERTS x LANDSHAPE
  Middle        D3Vector  {}
  r4Radius      REAL4     ?
  dTris         DWORD     2*LAND_LEVELS dup(?)          ;Ground and cliff of each level
  dMorphed      DWORD     LAND_LEVELS dup(?)            ;FALSE: all corners have their exact values
  r4Near        REAL4     ?                             ;Distance in this picture
  dPropCount    DWORD     ?
  Props         LANDPROP  LAND_PROPS dup({})
LANDCHUNK ends

;Constant data of a level
LANDLEVEL struc
  dCells        DWORD     ?
  dStride       DWORD     ?
  dVerts        DWORD     ?
  dFirstVert    DWORD     ?                             ;In the chunk. The cliff follows the ground
  dFirstTri     DWORD     ?
  r4Switch      REAL4     ?                             ;Distance of a chunk where the next level is used
  r4MorphFrom   REAL4     ?                             ;Distances of a corner. r4LdHalf before r4Switch all
  r4MorphTo     REAL4     ?                             ;corners must be ready, and the ones of the next level
LANDLEVEL ends                                          ;must not begin earlier than r4LdHalf behind it

LANDWORK struc
  Lines         LANDPLACE LAND_GRID dup({})
  r4Heights     REAL4     LAND_GRID*LAND_GRID dup(?)
  Ground        D3TEXVERTEX LAND_LINE*LAND_LINE dup({})
  Cliff         D3TEXVERTEX LAND_LINE*LAND_LINE dup({})
  Water         D3TEXVERTEX (WATER_COLS + 1)*(WATER_ROWS + 1) dup({})
  wWater        WORD      WATER_COLS*WATER_ROWS*6 dup(?)
LANDWORK ends

Object CanyonLand, CanyonLandID, Primer
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera)
  RedefineMethod  Init,             POINTER
  StaticMethod    MakeChunk,        SDWORD, DWORD
  StaticMethod    MakeGrids
  VirtualMethod   Prepare,          REAL4, DWORD
  VirtualMethod   SetTheme,         DWORD

  DefineVariable  pTextures,        POINTER,      TEX_COUNT dup(NULL)
  DefineVariable  dTheme,           DWORD,        THEME_CANYON
  DefineVariable  pTheme,           POINTER,      NULL    ;-> LANDTHEME
  DefineVariable  r4Clock,          REAL4,        0.0     ;[s], waves
  DefineVariable  dDrawn,           DWORD,        0       ;Chunks in the last picture
  DefineVariable  pMemory,          POINTER,      NULL
  DefineVariable  pWork,            POINTER,      NULL    ;-> LANDWORK
  DefineVariable  pVisible,         POINTER,      LAND_CHUNKS dup(NULL)
  DefineVariable  Chunks,           LANDCHUNK,    LAND_CHUNKS dup({})
ObjectEnd

.const
LandLevels      LANDLEVEL {16, 1, LEVEL0_VERTS, 0, 0, 900.0, 400.0, 670.0}
                LANDLEVEL {8, 2, LEVEL1_VERTS, 2*LEVEL0_VERTS, LEVEL0_TRIS, 1600.0, 1130.0, 1370.0}
                LANDLEVEL {4, 4, LEVEL2_VERTS, 2*(LEVEL0_VERTS + LEVEL1_VERTS), LEVEL0_TRIS + LEVEL1_TRIS, 1.0e9, 1.0e9, 2.0e9}

LandThemes      LANDTHEME {00E89668h, 350.0, 3500.0, {-0.700, 0.360, 0.617}, \
                           {0.62, 0.90, 1.22}, {0.66, 0.56, 0.54}, \
                           250.0, 0.00125, 85.0, 0.0041, \
                           92.0, 78.0, 215.0, 0.85, 90.0, 900.0, 26.0, 7.0, 15.0, 34.0, 12.0, -3.0, \
                           {92.0, 132.0, 186.0}, {96.0, 142.0, 204.0}, 90.0, 190.0, \
                           {58.0, 88.0, 176.0}, {112.0, 152.0, 214.0}, 0.155, {74.0, 112.0, 126.0}, \
                           {74.0, 62.0, 34.0}, {130.0, 170.0, 240.0}, FALSE, \
                           {MODEL_CACTUS, PLANT_BUSH, PLANT_BUSH, MODEL_BOULDER}, 26}
                LANDTHEME {00BED6ECh, 600.0, 3700.0, {0.560, 0.640, 0.526}, \
                           {0.78, 0.86, 0.92}, {0.52, 0.42, 0.36}, \
                           230.0, 0.00105, 70.0, 0.0034, \
                           150.0, 260.0, 190.0, 0.0, 430.0, 1200.0, 34.0, 9.0, 10.0, 46.0, 34.0, -2.0, \
                           {74.0, 134.0, 98.0}, {250.0, 246.0, 240.0}, 120.0, 230.0, \
                           {120.0, 114.0, 112.0}, {164.0, 154.0, 148.0}, 0.05, {122.0, 160.0, 170.0}, \
                           {118.0, 82.0, 22.0}, {250.0, 222.0, 190.0}, FALSE, \
                           {PLANT_FIR, PLANT_FIR, PLANT_FIRS, MODEL_BOULDER}, 48}
                LANDTHEME {003A3848h, 250.0, 2900.0, {0.420, 0.720, -0.552}, \
                           {0.62, 0.52, 0.50}, {0.62, 0.52, 0.52}, \
                           270.0, 0.00140, 95.0, 0.0044, \
                           74.0, 70.0, 230.0, 0.25, 170.0, 500.0, 30.0, 12.0, 14.0, 30.0, 10.0, -4.0, \
                           {84.0, 76.0, 78.0}, {104.0, 96.0, 98.0}, 120.0, 220.0, \
                           {70.0, 62.0, 66.0}, {116.0, 102.0, 104.0}, 0.09, {30.0, 60.0, 150.0}, \
                           {0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, TRUE, \
                           {MODEL_CRYSTAL, MODEL_BOULDER, MODEL_BOULDER, MODEL_BOULDER}, 14}
r4LdCell        REAL4     20.0                          ;Smallest distance of two points [m]
r4LdSize        REAL4     320.0                         ;Length of a chunk = 16 cells [m]
r4LdHalf        REAL4     227.0                         ;Half diagonal of a chunk [m]
r4LdLeft        REAL4     -2400.0                       ;Left edge of the first column [m]
r4LdTile        REAL4     0.025                         ;Size of the texture of the ground: 40 m
r4LdCliff       REAL4     0.0125                        ;Size of the texture of the cliffs: 80 m
r4LdGray        REAL4     0.0062                        ;1/mean gray value of the textures
r4LdFull        REAL4     256.0                         ;Brightness 1.0
r4LdSteep       REAL4     0.85                          ;Square of the slope
r4LdRate1       REAL4     0.0023
r4LdRate2       REAL4     0.0091
r4LdRate3       REAL4     0.0277
r4LdRate4       REAL4     0.0036
LandShade       REAL4     24.0, 60.0, 115.0, 190.0, 300.0, 460.0   ;Distances of the shadow test [m]
LAND_SHADES     equ       6

align @WordSize
;Pictures of the second pass, see SCENELOOK in Common\SceneLight.inc
LandLooks       SCENELOOK {offset szSkySunset, {-0.700, 0.360, 0.617}, 70.0, 0.0, \
                           4.0e-4, 1.1e-4, 0.0833333, 0.0061, 0.00043, 0.0043, 0.0590, \
                           0.62, 0.55, 0.40, 0.55, 0.62, 0.36, \
                           {52.0, 46.0, 30.0}, 0.075, 420.0, FALSE, 0.0, 0.0, FALSE}
                SCENELOOK {offset szSkyAlpine, {0.560, 0.640, 0.526}, 52.0, 620.0, \
                           3.6e-4, 5.0e-5, 0.0833333, 0.0061, 0.00043, 0.0043, 0.0590, \
                           0.75, 0.60, 0.42, 0.62, 0.70, 0.42, \
                           {66.0, 58.0, 22.0}, 0.080, 320.0, FALSE, 0.0, 0.0, FALSE}
                SCENELOOK {offset szSkyStorm, {0.420, 0.720, -0.552}, 0.0, 0.0, \
                           4.9e-4, 2.0e-4, 0.0833333, 0.0061, 0.00043, 0.0043, 0.0590, \
                           0.80, 0.62, 0.45, 0.65, 0.75, 0.20, \
                           {20.0, 20.0, 20.0}, 0.080, 0.0, TRUE, 0.0, 0.0, FALSE}
CStr szSkySunset, "PIC_SKY_SUNSET"
CStr szSkyAlpine, "PIC_SKY_ALPINE"
CStr szSkyStorm, "PIC_SKY_STORM"

.data
r4LandArena     REAL4     1.0e9                         ;z of the last fight

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  LandLine
; Purpose:    Calculate the line of the canyon. Behind r4LandArena it becomes very wide.
; Arguments:  Arg1: -> LANDTHEME.
;             Arg2: z.
;             Arg3: -> LANDPLACE, result.
; Return:     Nothing.

LandLine proc uses xbx xdi, pTheme:POINTER, r4Z:REAL4, pResult:POINTER
  local r4Value:REAL4

  mov xbx, pTheme
  mov xdi, pResult
  fld r4Z
  fmul [xbx].LANDTHEME.r4Rate1
  fsincos                                               ;st(0) = cos, st(1) = sin
  fmul [xbx].LANDTHEME.r4Curve1
  fmul [xbx].LANDTHEME.r4Rate1
  fstp [xdi].LANDPLACE.r4Slope
  fmul [xbx].LANDTHEME.r4Curve1
  fstp [xdi].LANDPLACE.r4Center
  fld r4Z
  fmul [xbx].LANDTHEME.r4Rate2
  fsincos
  fmul [xbx].LANDTHEME.r4Curve2
  fmul [xbx].LANDTHEME.r4Rate2
  fadd [xdi].LANDPLACE.r4Slope
  fstp [xdi].LANDPLACE.r4Slope
  fmul [xbx].LANDTHEME.r4Curve2
  fadd [xdi].LANDPLACE.r4Center
  fstp [xdi].LANDPLACE.r4Center

  invoke MtNoise, r4Z, r4Z, $CReal4(0.0011), 11
  mulss xmm0, $CReal4(0.7)
  addss xmm0, $CReal4(0.72)
  mulss xmm0, [xbx].LANDTHEME.r4Half
  movss [xdi].LANDPLACE.r4Half, xmm0
  movss xmm0, r4LandArena
  addss xmm0, $CReal4(900.0)                            ;Length of the transition into the arena [m]
  movss r4Value, xmm0
  invoke MtSmooth, r4Z, r4LandArena, r4Value
  mulss xmm0, $CReal4(190.0)                            ;The arena is so much wider [m]
  addss xmm0, [xdi].LANDPLACE.r4Half
  movss [xdi].LANDPLACE.r4Half, xmm0
  invoke MtNoise, r4Z, r4Z, $CReal4(0.00052), 12
  movss r4Value, xmm0
  invoke MtSmooth, r4Value, $CReal4(0.46), $CReal4(0.62)
  movss [xdi].LANDPLACE.r4Lake, xmm0
  ret
LandLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LandHeight
; Purpose:    Calculate the height of the ground.
; Arguments:  Arg1: -> LANDTHEME.
;             Arg2: -> LANDPLACE of z.
;             Arg3-4: Place.
; Return:     xmm0 = y.

LandHeight proc uses xbx xdi, pTheme:POINTER, pPlace:POINTER, r4X:REAL4, r4Z:REAL4
  local r4Aside:REAL4, r4N1:REAL4, r4N2:REAL4, r4N3:REAL4, r4N4:REAL4, r4Limit:REAL4, r4Edge:REAL4, r4Wall:REAL4, r4Out:REAL4

  mov xbx, pTheme
  mov xdi, pPlace
  invoke MtNoise, r4X, r4Z, r4LdRate1, 1
  movss r4N1, xmm0
  invoke MtNoise, r4X, r4Z, r4LdRate2, 2
  subss xmm0, r4MtHalf
  movss r4N2, xmm0
  invoke MtNoise, r4X, r4Z, r4LdRate3, 3
  subss xmm0, r4MtHalf
  movss r4N3, xmm0
  invoke MtNoise, r4X, r4Z, r4LdRate4, 4                ;Sharp ridges where the noise is 0.5
  subss xmm0, r4MtHalf
  addss xmm0, xmm0
  andps xmm0, OWORD ptr Mt16Abs
  movss xmm1, r4MtOne
  subss xmm1, xmm0
  mulss xmm1, xmm1
  movss r4N4, xmm1

  movss xmm0, r4X
  subss xmm0, [xdi].LANDPLACE.r4Center
  andps xmm0, OWORD ptr Mt16Abs
  movss r4Aside, xmm0
  movss xmm1, r4N2                                      ;The walls are not straight
  mulss xmm1, $CReal4(58.0)                             ;Up to 29 m to each side
  addss xmm0, xmm1
  movss xmm1, r4N3
  mulss xmm1, $CReal4(16.0)
  addss xmm0, xmm1
  movss r4Edge, xmm0
  movss xmm0, [xdi].LANDPLACE.r4Half
  addss xmm0, [xbx].LANDTHEME.r4Wall
  movss r4Limit, xmm0
  invoke MtSmooth, r4Edge, [xdi].LANDPLACE.r4Half, r4Limit
  movss r4Wall, xmm0
  .if [xbx].LANDTHEME.r4Terrace != 0
    mulss xmm0, r4MtThree
    cvttss2si eax, xmm0
    cvtsi2ss xmm1, eax
    movss r4Out, xmm1
    subss xmm0, xmm1
    movss r4Limit, xmm0
    invoke MtSmooth, r4Limit, $CReal4(0.35), $CReal4(0.80)
    addss xmm0, r4Out
    divss xmm0, r4MtThree
    subss xmm0, r4Wall
    mulss xmm0, [xbx].LANDTHEME.r4Terrace
    addss xmm0, r4Wall
    movss r4Wall, xmm0
  .endif

  ;Land beside the canyon
  movss xmm0, [xdi].LANDPLACE.r4Half
  addss xmm0, [xbx].LANDTHEME.r4RidgeRun
  movss r4Limit, xmm0
  invoke MtSmooth, r4Edge, [xdi].LANDPLACE.r4Half, r4Limit
  mulss xmm0, [xbx].LANDTHEME.r4Ridge
  mulss xmm0, r4N4
  movss xmm1, r4N1
  mulss xmm1, $CReal4(0.9)
  addss xmm1, $CReal4(0.5)
  mulss xmm1, [xbx].LANDTHEME.r4Tall
  addss xmm0, xmm1
  mulss xmm0, r4Wall
  movss xmm1, r4N2
  mulss xmm1, [xbx].LANDTHEME.r4Rough2
  addss xmm0, xmm1
  movss xmm1, r4N3
  mulss xmm1, [xbx].LANDTHEME.r4Rough3
  addss xmm0, xmm1
  movss r4Out, xmm0

  ;River and lakes
  movss xmm0, [xbx].LANDTHEME.r4RiverHalf
  mulss xmm0, $CReal4(0.45)
  movss r4Limit, xmm0
  invoke MtSmooth, r4Aside, r4Limit, [xbx].LANDTHEME.r4RiverHalf
  movss xmm1, r4MtOne
  subss xmm1, xmm0
  mulss xmm1, [xbx].LANDTHEME.r4River
  movss xmm2, r4MtOne
  subss xmm2, r4Wall
  mulss xmm2, [xdi].LANDPLACE.r4Lake
  mulss xmm2, [xbx].LANDTHEME.r4Lake
  movss xmm0, r4Out
  addss xmm0, $CReal4(4.0)
  subss xmm0, xmm1
  subss xmm0, xmm2
  ret
LandHeight endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LandSlowHeight
; Purpose:    Calculate the height of the ground of any place.
; Arguments:  Arg1: -> LANDTHEME.
;             Arg2-3: Place.
; Return:     xmm0 = y.

LandSlowHeight proc pTheme:POINTER, r4X:REAL4, r4Z:REAL4
  local Place:LANDPLACE

  invoke LandLine, pTheme, r4Z, addr Place
  invoke LandHeight, pTheme, addr Place, r4X, r4Z
  ret
LandSlowHeight endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LandGround
; Purpose:    Get the height of the drawn ground.
; Arguments:  Arg1: -> CanyonLand.
;             Arg2-3: Place.
; Return:     xmm0 = y.

LandGround proc uses xbx xdi xsi, pLand:POINTER, r4X:REAL4, r4Z:REAL4
  local r4FX:REAL4, r4FZ:REAL4, sdRow:SDWORD, dCol:DWORD

  mov xsi, pLand
  movss xmm0, r4X
  subss xmm0, r4LdLeft
  divss xmm0, r4LdSize
  cvttss2si eax, xmm0
  mov dCol, eax
  cvtsi2ss xmm1, eax
  subss xmm0, xmm1
  mulss xmm0, $CReal4(16.0)
  movss r4FX, xmm0
  movss xmm0, r4Z
  divss xmm0, r4LdSize
  addss xmm0, $CReal4(1000.0)                           ;Positive: truncation = floor
  cvttss2si eax, xmm0
  cvtsi2ss xmm1, eax
  sub eax, 1000                                         ;Rounds down, for negative numbers too
  mov sdRow, eax
  subss xmm0, xmm1
  mulss xmm0, $CReal4(16.0)
  movss r4FZ, xmm0
  .if dCol < LAND_COLS
    mov eax, sdRow
    add eax, LAND_ROWS*1000                             ;No negative number for the division
    xor edx, edx
    mov ecx, LAND_ROWS
    div ecx
    imul edx, edx, LAND_COLS
    add edx, dCol
    imul edx, edx, sizeof LANDCHUNK
    lea xdi, [xsi + xdx].$Obj(CanyonLand).Chunks
    mov eax, sdRow
    .if eax == [xdi].LANDCHUNK.sdRow
      cvttss2si eax, r4FX
      .if eax > 15                                      ;Last cell of the chunk
        mov eax, 15
      .endif
      cvttss2si ecx, r4FZ
      .if ecx > 15                                      ;Last cell of the chunk
        mov ecx, 15
      .endif
      cvtsi2ss xmm3, eax
      cvtsi2ss xmm4, ecx
      movss xmm0, r4FX
      subss xmm0, xmm3                                  ;Part of the cell
      movss xmm1, r4FZ
      subss xmm1, xmm4
      imul ecx, ecx, LAND_LINE
      add ecx, eax
      imul ecx, ecx, sizeof D3TEXVERTEX
      mov xbx, [xdi].LANDCHUNK.pVerts
      add xbx, xcx                                      ;xbx -> corner A
      movss xmm2, [xbx].D3TEXVERTEX.r4B2
      movss xmm3, [xbx + (LAND_LINE + 1)*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B2    ;C
      comiss xmm1, xmm0
      .if !CARRY?                                       ;Triangle A B C
        movss xmm4, [xbx + LAND_LINE*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B2
        subss xmm3, xmm4
        subss xmm4, xmm2
        mulss xmm4, xmm1
        mulss xmm3, xmm0
      .else                                             ;Triangle A C D
        movss xmm4, [xbx + sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B2
        subss xmm3, xmm4
        subss xmm4, xmm2
        mulss xmm4, xmm0
        mulss xmm3, xmm1
      .endif
      movss xmm0, xmm2
      addss xmm0, xmm3
      addss xmm0, xmm4
      ret
    .endif
  .endif
  invoke LandSlowHeight, [xsi].$Obj(CanyonLand).pTheme, r4X, r4Z
  ret
LandGround endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LandSurface
; Purpose:    Get the height of the ground or of the water.
; Arguments:  Arg1: -> CanyonLand.
;             Arg2-3: Place.
; Return:     xmm0 = y, eax = TRUE if it is water.

LandSurface proc pLand:POINTER, r4X:REAL4, r4Z:REAL4
  invoke LandGround, pLand, r4X, r4Z
  mov xcx, pLand
  mov xcx, [xcx].$Obj(CanyonLand).pTheme
  xor eax, eax
  comiss xmm0, [xcx].LANDTHEME.r4Water
  .if CARRY?
    movss xmm0, [xcx].LANDTHEME.r4Water
    inc eax
  .endif
  ret
LandSurface endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CameraSees
; Purpose:    Check if a sphere is in the view of the camera.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3Vector, middle.
;             Arg3: Radius.
; Return:     eax = TRUE if visible, xmm0 = distance (z).

SeesOutside macro                                       ;;|x| - z*tan > radius*sqrt(1 + tan^2): above
  movss xmm2, xmm1
  mulss xmm2, r4Depth
  subss xmm0, xmm2
  mulss xmm1, xmm1
  addss xmm1, r4MtOne
  sqrtss xmm1, xmm1
  mulss xmm1, r4Radius
  comiss xmm0, xmm1
endm

CameraSees proc uses xbx xdi, pCam:POINTER, pPoint:POINTER, r4Radius:REAL4
  local Diff:D3Vector, r4Depth:REAL4, r4Tan:REAL4

  mov xdi, pCam
  mov xbx, pPoint
  VSub Diff, [xbx].D3Vector, [xdi].$Obj(D3RasterCamera).Displacement
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
  movss r4Depth, xmm0
  addss xmm0, r4Radius
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  jbe @@Hidden
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronY.Vt
  andps xmm0, OWORD ptr Mt16Abs
  movss xmm1, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Tan, xmm1
  SeesOutside
  ja @@Hidden
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronX.Vt
  andps xmm0, OWORD ptr Mt16Abs
  cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
  cvtsi2ss xmm2, [xdi].$Obj(D3RasterCamera).dSizeY
  divss xmm1, xmm2
  mulss xmm1, r4Tan
  SeesOutside
  ja @@Hidden
  movss xmm0, r4Depth
  mov eax, TRUE
  ret
@@Hidden:
  xor eax, eax
  ret
CameraSees endp

; ==================================================================================================
;    CanyonLand implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  LandMorph
; Purpose:    Move the corners of a level to the shape and the colors of the next level.
; Arguments:  Arg1: -> D3TEXVERTEX, first corner. r4B2 = exact height, r4G2 = height in the next level.
;             Arg2: -> LANDSHAPE of this corner.
;             Arg3: Number of corners.
;             Arg4: -> LANDLEVEL.
;             Arg5: -> D3Vector, place of the camera.
;             Arg6: TRUE = cliff. Its texture stays at its height, otherwise it would glide.
; Return:     Nothing.

LandMorph proc uses xbx xdi, pVerts:POINTER, pShapes:POINTER, dCount:DWORD, pLevel:POINTER, pEye:POINTER, dCliff:DWORD
  local r4EyeX:REAL4, r4EyeZ:REAL4, r4From:REAL4, r4Rate:REAL4

  mov xbx, pEye
  m2m r4EyeX, [xbx].D3Vector.r4X, eax
  m2m r4EyeZ, [xbx].D3Vector.r4Z, eax
  mov xbx, pLevel
  m2m r4From, [xbx].LANDLEVEL.r4MorphFrom, eax
  movss xmm1, [xbx].LANDLEVEL.r4MorphTo
  subss xmm1, r4From
  movss xmm0, r4MtOne
  divss xmm0, xmm1
  movss r4Rate, xmm0
  mov xbx, pVerts
  mov xdi, pShapes
  mov ecx, dCount
  mov edx, dCliff
  .while ecx != 0
    ;Part = smooth step of the horizontal distance
    movss xmm0, [xbx].D3TEXVERTEX.r4X
    subss xmm0, r4EyeX
    mulss xmm0, xmm0
    movss xmm1, [xbx].D3TEXVERTEX.r4Z
    subss xmm1, r4EyeZ
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    subss xmm0, r4From
    mulss xmm0, r4Rate
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    minss xmm0, r4MtOne
    movss xmm1, r4MtThree
    subss xmm1, xmm0
    subss xmm1, xmm0
    mulss xmm1, xmm0
    mulss xmm0, xmm1                                    ;p*p*(3 - 2*p)
    movss xmm1, [xbx].D3TEXVERTEX.r4G2
    subss xmm1, [xbx].D3TEXVERTEX.r4B2
    mulss xmm1, xmm0
    addss xmm1, [xbx].D3TEXVERTEX.r4B2
    movss [xbx].D3TEXVERTEX.r4Y, xmm1
    shufps xmm0, xmm0, 0
    mulps xmm0, OWORD ptr [xdi].LANDSHAPE.Change
    addps xmm0, OWORD ptr [xdi].LANDSHAPE.Exact         ;Blue, green, red, material
    .if edx != FALSE
      mulss xmm1, r4LdCliff
      xorps xmm1, OWORD ptr Mt16Sign
      movss [xbx].D3TEXVERTEX.r4V, xmm1
    .else
      movss xmm1, [xbx].D3TEXVERTEX.r4V
    .endif
    movaps xmm2, xmm0
    movss [xbx].D3TEXVERTEX.r4B1, xmm2
    shufps xmm2, xmm2, 00111001b                        ;The next value
    movss [xbx].D3TEXVERTEX.r4G1, xmm2
    shufps xmm2, xmm2, 00111001b
    movss [xbx].D3TEXVERTEX.r4R1, xmm2
    shufps xmm2, xmm2, 00111001b
    subss xmm2, xmm1                                    ;The stored material depends on v, see SetMaterial
    mulss xmm2, r4LtMaterial
    movss [xbx].D3TEXVERTEX.r4Unused, xmm2
    add xbx, sizeof D3TEXVERTEX
    add xdi, sizeof LANDSHAPE
    dec ecx
  .endw
  ret
LandMorph endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LandSort
; Purpose:    Create the triangles of a level from the current heights: first the flat ones, then the
;             steep ones. They have different textures.
; Arguments:  Arg1: -> D3TEXVERTEX, first corner.
;             Arg2: -> WORDs, 3 for each triangle.
;             Arg3: -> LANDLEVEL.
; Return:     eax = number of flat triangles.

LandPut macro Reg:req, CornerA:req, CornerB:req, CornerC:req    ;;Add a triangle, corners relative to edx
  for Item, <CornerA, CornerB, CornerC>
    mov eax, Item
    add eax, edx
    mov WORD ptr [Reg], ax
    add Reg, 2
  endm
endm

LandGroup macro CornerA:req, CornerB:req, CornerC:req   ;;xmm0 = slope: store it in its group
  comiss xmm0, r4Steep
  .if CARRY?
    LandPut xdi, CornerA, CornerB, CornerC
    inc dFlat
  .else
    sub xsi, 6                                          ;;6 = 3 indices of 2 bytes, they fill the end
    LandPut xsi, CornerA, CornerB, CornerC
    sub xsi, 6
  .endif
endm

LandSort proc uses xbx xdi xsi, pVerts:POINTER, pIndices:POINTER, pLevel:POINTER
  local dLeft:DWORD, dCells:DWORD, dLine:DWORD, dNextLine:DWORD, dLineBytes:DWORD, dFlat:DWORD, r4Steep:REAL4

  mov xcx, pLevel
  mov eax, [xcx].LANDLEVEL.dCells
  mov dCells, eax
  mov dLeft, eax
  inc eax
  mov dLine, eax                                        ;Corners of a line
  inc eax
  mov dNextLine, eax                                    ;From corner A to corner C
  imul eax, dLine, sizeof D3TEXVERTEX
  mov dLineBytes, eax
  cvtsi2ss xmm0, [xcx].LANDLEVEL.dStride
  mulss xmm0, r4LdCell
  mulss xmm0, xmm0
  mulss xmm0, r4LdSteep
  movss r4Steep, xmm0                                   ;For the squares of the differences in height
  mov dFlat, 0
  mov xbx, pVerts
  mov xdi, pIndices
  mov eax, dCells
  imul eax, eax
  imul eax, eax, 12                                     ;2 triangles of 3 indices of 2 bytes
  lea xsi, [xdi + xax]
  xor edx, edx                                          ;Number of corner A
  .while dLeft != 0
    mov ecx, dCells
    .while ecx != 0
      mov eax, dLineBytes
      movss xmm2, [xbx].D3TEXVERTEX.r4Y                 ;A
      movss xmm3, [xbx + xax].D3TEXVERTEX.r4Y           ;B
      movss xmm4, [xbx + xax + sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4Y    ;C
      movss xmm5, [xbx + sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4Y          ;D
      movss xmm0, xmm3
      subss xmm0, xmm2
      movss xmm1, xmm4
      subss xmm1, xmm3
      mulss xmm0, xmm0
      mulss xmm1, xmm1
      addss xmm0, xmm1
      LandGroup 0, dLine, dNextLine                     ;A B C
      movss xmm0, xmm5
      subss xmm0, xmm2
      movss xmm1, xmm4
      subss xmm1, xmm5
      mulss xmm0, xmm0
      mulss xmm1, xmm1
      addss xmm0, xmm1
      LandGroup 0, dNextLine, 1                         ;A C D
      add xbx, sizeof D3TEXVERTEX
      inc edx
      dec ecx
    .endw
    add xbx, sizeof D3TEXVERTEX                         ;The last corner of a line begins no cell
    inc edx
    dec dLeft
  .endw
  mov eax, dFlat
  ret
LandSort endp

; --------------------------------------------------------------------------------------------------
; Method:     CanyonLand.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method CanyonLand.Done, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  .while ebx < TEX_COUNT
    .if [xsi + sizeof(POINTER)*xbx].$Obj(CanyonLand).pTextures != NULL
      invoke VirtualFree, [xsi + sizeof(POINTER)*xbx].$Obj(CanyonLand).pTextures, 0, MEM_RELEASE
      m2z [xsi + sizeof(POINTER)*xbx].$Obj(CanyonLand).pTextures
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
; Method:     CanyonLand.Draw
; Purpose:    Add the landscape to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method CanyonLand.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local dLeft:DWORD, dLevel:DWORD, pVertices:POINTER, pCorners:POINTER, dGround:DWORD, dCliff:DWORD, r4Dist:REAL4
  local pLevel:POINTER, Eye:D3Vector, dRow:DWORD, dCol:DWORD, r4Ahead:REAL4, pShapes:POINTER, pCliff:POINTER

  SetObject xsi
  mov xdi, pCam
  mov xbx, [xsi].pTheme
  ;Visible chunks, the nearest first
  mov [xsi].dDrawn, 0
  lea xbx, [xsi].Chunks
  mov dLeft, LAND_CHUNKS
  .while dLeft != 0
    .if [xbx].LANDCHUNK.sdRow != -1000000               ;No chunk is stored here
      invoke CameraSees, xdi, addr [xbx].LANDCHUNK.Middle, [xbx].LANDCHUNK.r4Radius
      .if eax != FALSE
        movss xmm1, [xbx].LANDCHUNK.r4Radius
        subss xmm0, xmm1
        mov xax, [xsi].pTheme
        comiss xmm0, [xax].LANDTHEME.r4HazeTo
        .if CARRY?
          movss [xbx].LANDCHUNK.r4Near, xmm0
          mov ecx, [xsi].dDrawn
          .while ecx != 0
            mov xax, [xsi + sizeof(POINTER)*xcx - sizeof(POINTER)].$Obj(CanyonLand).pVisible
            comiss xmm0, [xax].LANDCHUNK.r4Near
            .break .if !CARRY?
            mov [xsi + sizeof(POINTER)*xcx].$Obj(CanyonLand).pVisible, xax
            dec ecx
          .endw
          mov [xsi + sizeof(POINTER)*xcx].$Obj(CanyonLand).pVisible, xbx
          inc [xsi].dDrawn
        .endif
      .endif
    .endif
    add xbx, sizeof LANDCHUNK
    dec dLeft
  .endw

  mov dLeft, 0
  .while TRUE
    mov eax, dLeft
    .break .if eax >= [xsi].dDrawn
    mov xbx, [xsi + sizeof(POINTER)*xax].$Obj(CanyonLand).pVisible
    ;Level by the horizontal distance
    movss xmm0, [xbx].LANDCHUNK.Middle.r4X
    subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
    mulss xmm0, xmm0
    movss xmm1, [xbx].LANDCHUNK.Middle.r4Z
    subss xmm1, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Dist, xmm0
    lea xdx, LandLevels
    xor ecx, ecx
    .while TRUE
      comiss xmm0, [xdx].LANDLEVEL.r4Switch
      .break .if CARRY?
      add xdx, sizeof LANDLEVEL
      inc ecx
    .endw
    mov dLevel, ecx
    mov pLevel, xdx
    imul eax, [xdx].LANDLEVEL.dFirstVert, sizeof D3TEXVERTEX
    add xax, [xbx].LANDCHUNK.pVerts
    mov pVertices, xax
    imul eax, [xdx].LANDLEVEL.dFirstTri, 6              ;6 = 3 indices of 2 bytes
    add xax, [xbx].LANDCHUNK.pIndices
    mov pCorners, xax
    ;Move the corners slowly to the next level
    .if ecx < LAND_LEVELS - 1
      movss xmm0, [xdx].LANDLEVEL.r4MorphFrom
      subss xmm0, r4LdHalf
      xor eax, eax                                      ;FALSE: all corners are nearer
      comiss xmm0, r4Dist
      .if CARRY?
        inc eax
      .endif
      mov edx, [xbx + 4*xcx].LANDCHUNK.dMorphed
      mov [xbx + 4*xcx].LANDCHUNK.dMorphed, eax
      or edx, eax                                       ;Once more after the last change
      .if edx != FALSE
        mov xdx, pLevel
        imul eax, [xdx].LANDLEVEL.dFirstVert, sizeof LANDSHAPE
        add xax, [xbx].LANDCHUNK.pShapes
        mov pShapes, xax
        m2m dRow, [xdx].LANDLEVEL.dVerts, eax
        invoke LandMorph, pVertices, pShapes, dRow, pLevel, addr [xdi].$Obj(D3RasterCamera).Displacement, FALSE
        imul eax, dRow, sizeof D3TEXVERTEX              ;The cliff follows the ground
        add xax, pVertices
        mov pCliff, xax
        imul eax, dRow, sizeof LANDSHAPE
        add pShapes, xax
        invoke LandMorph, pCliff, pShapes, dRow, pLevel, addr [xdi].$Obj(D3RasterCamera).Displacement, TRUE
        invoke LandSort, pVertices, pCorners, pLevel
        mov ecx, dLevel
        mov edx, [xbx + 8*xcx].LANDCHUNK.dTris
        mov [xbx + 8*xcx].LANDCHUNK.dTris, eax
        sub edx, eax
        add [xbx + 8*xcx + 4].LANDCHUNK.dTris, edx      ;The sum remains
      .endif
    .endif

    mov ecx, dLevel
    m2m dGround, [xbx + 8*xcx].LANDCHUNK.dTris, eax
    m2m dCliff, [xbx + 8*xcx + 4].LANDCHUNK.dTris, eax
    mov xdx, pLevel
    m2m dRow, [xdx].LANDLEVEL.dVerts, eax
    .if dGround != 0
      OCall xdi::D3RasterCamera.DrawMesh, pVertices, dRow, pCorners, dGround, [xsi].pTextures[TEX_GROUND*sizeof(POINTER)]
    .endif
    .if dCliff != 0
      imul eax, dRow, sizeof D3TEXVERTEX
      add pVertices, xax
      imul eax, dGround, 6                              ;6 = 3 indices of 2 bytes
      add pCorners, xax
      OCall xdi::D3RasterCamera.DrawMesh, pVertices, dRow, pCorners, dCliff, [xsi].pTextures[TEX_CLIFF*sizeof(POINTER)]
    .endif
    inc dLeft
  .endw

  ;Water: a grid that moves with the camera. Its color is calculated later, see SceneLight
  VCopy Eye, [xdi].$Obj(D3RasterCamera).Displacement
  mov xbx, [xsi].pWork
  lea xbx, [xbx].LANDWORK.Water
  mov xdi, [xsi].pTheme
  mov dRow, 0
  .while dRow <= WATER_ROWS
    cvtsi2ss xmm0, dRow
    divss xmm0, $CReal4(22.0)                           ;Number of rows
    mulss xmm0, xmm0
    mulss xmm0, $CReal4(3900.0)                         ;The rows become wider in the distance, up to 3900 m
    subss xmm0, $CReal4(220.0)                          ;Begins behind the camera [m]
    addss xmm0, Eye.r4Z
    movss r4Ahead, xmm0
    mov dCol, 0
    .while dCol <= WATER_COLS
      mov eax, dCol
      sub eax, WATER_COLS/2
      cvtsi2ss xmm0, eax
      divss xmm0, $CReal4(12.0)                         ;Half of the columns
      movss xmm1, xmm0
      andps xmm1, OWORD ptr Mt16Abs
      mulss xmm0, xmm1
      mulss xmm0, $CReal4(3600.0)                       ;Up to 3600 m to each side
      addss xmm0, Eye.r4X
      movss [xbx].D3TEXVERTEX.r4X, xmm0
      m2m [xbx].D3TEXVERTEX.r4Y, [xdi].LANDTHEME.r4Water, eax
      m2m [xbx].D3TEXVERTEX.r4Z, r4Ahead, eax
      SetMaterial xbx, $CReal4(240.0)                   ;MAT_WATER. The colors and u, v stay 0
      add xbx, sizeof D3TEXVERTEX
      inc dCol
    .endw
    inc dRow
  .endw
  mov xdi, pCam
  mov xbx, [xsi].pWork
  OCall xdi::D3RasterCamera.DrawMesh, addr [xbx].LANDWORK.Water, (WATER_COLS + 1)*(WATER_ROWS + 1), \
                                      addr [xbx].LANDWORK.wWater, WATER_COLS*WATER_ROWS*2, [xsi].pTextures[TEX_GROUND*sizeof(POINTER)]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonLand.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

LAND_CHUNK_BYTES    equ   LAND_CHUNK_VERTS*(sizeof(D3TEXVERTEX) + sizeof(LANDSHAPE)) + ((LAND_CHUNK_TRIS*6 + 15) and not 15)

Method CanyonLand.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke VirtualAlloc, NULL, LAND_CHUNKS*LAND_CHUNK_BYTES + sizeof(LANDWORK), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pMemory, xax
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, OBJ_OUT_OF_MEMORY
    ExitMethod
  .endif
  mov xdi, xax
  lea xbx, [xsi].Chunks
  mov ecx, LAND_CHUNKS
  .while ecx != 0
    mov [xbx].LANDCHUNK.sdRow, -1000000                 ;Nothing stored yet
    mov [xbx].LANDCHUNK.pVerts, xdi
    lea xax, [xdi + LAND_CHUNK_VERTS*sizeof(D3TEXVERTEX)]
    mov [xbx].LANDCHUNK.pShapes, xax
    add xax, LAND_CHUNK_VERTS*sizeof(LANDSHAPE)
    mov [xbx].LANDCHUNK.pIndices, xax
    add xdi, LAND_CHUNK_BYTES
    add xbx, sizeof LANDCHUNK
    dec ecx
  .endw
  mov [xsi].pWork, xdi
  c2m [xsi].pTheme, offset LandThemes, xax
  OCall xsi.MakeGrids
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonLand.MakeChunk
; Purpose:    Calculate a chunk.
; Arguments:  Arg1: Row, z = row*320 m.
;             Arg2: Column.
; Return:     Nothing.

LandMix macro Target:req, ColorA:req, ColorB:req, Part:req  ;;Target = A + (B - A)*Part
  for Item, <r4Blue, r4Green, r4Red>
    movss xmm0, ColorB.Item
    subss xmm0, ColorA.Item
    mulss xmm0, Part
    addss xmm0, ColorA.Item
    movss Target.Item, xmm0
  endm
endm

LandMaterial macro Reg:req, Corner:req                  ;;Material of a corner, the reverse of SetMaterial
  movss Reg, [Corner].D3TEXVERTEX.r4Unused
  mulss Reg, r4MtTiny                                   ;;1/r4LtMaterial
  addss Reg, [Corner].D3TEXVERTEX.r4V
endm

LandCorner macro Corner:req                             ;;Add a corner of a triangle, xdi -> WORDs
  mov eax, Corner
  mov WORD ptr [xdi], ax
  add xdi, 2
endm

Method CanyonLand.MakeChunk, uses xbx xdi xsi, sdRow:SDWORD, dCol:DWORD
  local pChunk:POINTER, r4X0:REAL4, r4Z0:REAL4, r4X:REAL4, r4Z:REAL4, dIdx:DWORD, dJ:DWORD, r4Y:REAL4, Normal:D3Vector
  local r4Shadow:REAL4, r4Sun:REAL4, r4Value:REAL4, r4Part:REAL4, r4Ao:REAL4, Color:LANDCOLOR, Rock:LANDCOLOR, Bright:LANDCOLOR
  local Ray:D3Vector, dStep:DWORD, dLevel:DWORD, pLevel:POINTER, dCells:DWORD, dStride:DWORD, dLineVerts:DWORD, pFirst:POINTER
  local r4Lowest:REAL4, r4Highest:REAL4, dSide:DWORD, dPass:DWORD, dA:DWORD, dBb:DWORD, dCc:DWORD, dDd:DWORD, dSeed:DWORD
  local dGroundTris:DWORD, dCliffTris:DWORD, Place:LANDPLACE, r4Rocky:REAL4, pShape:POINTER, pFirstShape:POINTER

  SetObject xsi
  mov eax, sdRow
  add eax, LAND_ROWS*1000                               ;No negative number for the division
  xor edx, edx
  mov ecx, LAND_ROWS
  div ecx
  imul edx, edx, LAND_COLS
  add edx, dCol
  imul edx, edx, sizeof LANDCHUNK
  lea xax, [xsi + xdx].$Obj(CanyonLand).Chunks
  mov pChunk, xax
  m2m [xax].LANDCHUNK.sdRow, sdRow, ecx
  m2m [xax].LANDCHUNK.dCol, dCol, ecx
  cvtsi2ss xmm0, dCol
  mulss xmm0, r4LdSize
  addss xmm0, r4LdLeft
  movss r4X0, xmm0
  cvtsi2ss xmm0, sdRow
  mulss xmm0, r4LdSize
  movss r4Z0, xmm0

  ;Heights, with a border for the normal vectors
  mov xdi, [xsi].pWork
  lea xbx, [xdi].LANDWORK.r4Heights
  mov dJ, 0
  .while dJ < LAND_GRID
    mov eax, dJ
    dec eax
    cvtsi2ss xmm0, eax
    mulss xmm0, r4LdCell
    addss xmm0, r4Z0
    movss r4Z, xmm0
    invoke LandLine, [xsi].pTheme, r4Z, addr Place
    mov dIdx, 0
    .while dIdx < LAND_GRID
      mov eax, dIdx
      dec eax
      cvtsi2ss xmm0, eax
      mulss xmm0, r4LdCell
      addss xmm0, r4X0
      movss r4X, xmm0
      invoke LandHeight, [xsi].pTheme, addr Place, r4X, r4Z
      movss REAL4 ptr [xbx], xmm0
      add xbx, 4
      inc dIdx
    .endw
    inc dJ
  .endw

  ;Corners of the finest level
  m2m r4Lowest, $CReal4(1.0e9), eax
  m2m r4Highest, $CReal4(-1.0e9), eax
  mov dJ, 0
  .while dJ < LAND_LINE
    mov dIdx, 0
    .while dIdx < LAND_LINE
      mov xdi, [xsi].pWork
      mov eax, dJ
      inc eax
      imul eax, eax, LAND_GRID
      add eax, dIdx
      inc eax
      lea xbx, [xdi + 4*xax].LANDWORK.r4Heights
      mov eax, dJ
      imul eax, eax, LAND_LINE
      add eax, dIdx
      imul eax, eax, sizeof D3TEXVERTEX
      lea xdi, [xdi + xax].LANDWORK.Ground
      m2m r4Y, REAL4 ptr [xbx], eax
      movss xmm0, r4Y
      movss xmm1, xmm0
      minss xmm0, r4Lowest
      maxss xmm1, r4Highest
      movss r4Lowest, xmm0
      movss r4Highest, xmm1
      movss xmm0, REAL4 ptr [xbx - 4]
      subss xmm0, REAL4 ptr [xbx + 4]
      movss Normal.r4X, xmm0
      movss xmm0, REAL4 ptr [xbx - 4*LAND_GRID]
      subss xmm0, REAL4 ptr [xbx + 4*LAND_GRID]
      movss Normal.r4Z, xmm0
      m2m Normal.r4Y, $CReal4(40.0), eax                ;Distance of the two neighbours, 2*20 m
      VNormal Normal

      cvtsi2ss xmm0, dIdx
      mulss xmm0, r4LdCell
      movss xmm1, xmm0
      mulss xmm1, r4LdTile
      movss [xdi].D3TEXVERTEX.r4U, xmm1
      movss xmm2, xmm1
      addss xmm0, r4X0
      movss [xdi].D3TEXVERTEX.r4X, xmm0
      cvtsi2ss xmm0, dJ
      mulss xmm0, r4LdCell
      movss xmm1, xmm0
      mulss xmm1, r4LdTile
      movss [xdi].D3TEXVERTEX.r4V, xmm1
      addss xmm2, xmm1
      movss [xdi + (LAND_LINE*LAND_LINE)*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4U, xmm2
      addss xmm0, r4Z0
      movss [xdi].D3TEXVERTEX.r4Z, xmm0
      m2m [xdi].D3TEXVERTEX.r4Y, r4Y, eax
      m2m [xdi].D3TEXVERTEX.r4B2, r4Y, eax              ;Exact height. The light layer 2 is not used
      m2m [xdi].D3TEXVERTEX.r4G2, r4Y, eax              ;Height for the next level
      m2z [xdi].D3TEXVERTEX.r4R2
      movss xmm0, $CReal4(0.90)                         ;Steepness: from 26 to 53 degrees
      subss xmm0, Normal.r4Y
      mulss xmm0, $CReal4(3.33)                         ;1/(0.90 - 0.60)
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      minss xmm0, r4MtOne
      mulss xmm0, $CReal4(56.0)                         ;MAT_ROCK - MAT_GROUND
      addss xmm0, $CReal4(36.0)                         ;MAT_GROUND
      movss r4Rocky, xmm0
      SetMaterial xdi, r4Rocky

      ;Sun and shadow of the hills
      mov xbx, [xsi].pTheme
      VDot Normal, [xbx].LANDTHEME.Sun
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      movss r4Sun, xmm0
      m2m r4Shadow, r4MtOne, eax
      .if r4Sun != 0
        mov dStep, 0
        .while dStep < LAND_SHADES
          mov eax, dStep
          lea xcx, LandShade
          m2m r4Part, REAL4 ptr [xcx + 4*xax], edx
          VMad Ray, [xdi].D3TEXVERTEX, [xbx].LANDTHEME.Sun, r4Part
          invoke LandSlowHeight, xbx, Ray.r4X, Ray.r4Z
          movss xmm1, Ray.r4Y
          subss xmm1, xmm0
          movss xmm2, r4Part                            ;Softer in the distance
          mulss xmm2, $CReal4(0.09)
          addss xmm2, $CReal4(5.0)
          divss xmm1, xmm2
          addss xmm1, r4MtHalf
          minss xmm1, r4Shadow
          xorps xmm2, xmm2
          maxss xmm1, xmm2
          movss r4Shadow, xmm1
          .break .if r4Shadow == 0
          inc dStep
        .endw
      .endif
      movss xmm0, r4Sun
      mulss xmm0, r4Shadow
      movss r4Sun, xmm0

      ;Darker at the bottom of the canyon
      movss xmm0, [xbx].LANDTHEME.r4Tall
      mulss xmm0, $CReal4(0.75)
      movss r4Value, xmm0
      invoke MtSmooth, r4Y, $CReal4(-10.0), r4Value     ;The deeper in the canyon, the darker
      mulss xmm0, $CReal4(0.38)
      addss xmm0, $CReal4(0.62)
      movss r4Ao, xmm0
      for Item, <r4Blue, r4Green, r4Red>
        movss xmm0, [xbx].LANDTHEME.SunLight.Item
        mulss xmm0, r4Sun
        movss xmm1, [xbx].LANDTHEME.Ambient.Item
        mulss xmm1, r4Ao
        addss xmm0, xmm1
        mulss xmm0, r4LdGray
        mulss xmm0, r4LdFull
        movss Bright.Item, xmm0
      endm

      ;Rock: layers
      invoke MtNoise, [xdi].D3TEXVERTEX.r4X, [xdi].D3TEXVERTEX.r4Z, $CReal4(0.006), 21
      movss r4Value, xmm0
      fld r4Value
      fmul $CReal4(7.0)                                 ;Bends the layers up and down
      fld r4Y
      fmul [xbx].LANDTHEME.r4Layers
      faddp st(1), st(0)
      fsin
      fmul r4MtHalf
      fadd r4MtHalf
      fstp r4Part
      LandMix Rock, [xbx].LANDTHEME.RockA, [xbx].LANDTHEME.RockB, r4Part
      ;Flat ground: by the height, then the shore
      invoke MtNoise, [xdi].D3TEXVERTEX.r4X, [xdi].D3TEXVERTEX.r4Z, $CReal4(0.019), 22
      movss r4Value, xmm0
      subss xmm0, r4MtHalf
      mulss xmm0, $CReal4(90.0)                         ;The borders of the colors are not straight [m]
      addss xmm0, r4Y
      movss r4Part, xmm0
      invoke MtSmooth, r4Part, [xbx].LANDTHEME.r4UpperFrom, [xbx].LANDTHEME.r4UpperTo
      movss r4Part, xmm0
      LandMix Color, [xbx].LANDTHEME.Lower, [xbx].LANDTHEME.Upper, r4Part
      movss xmm0, r4Y
      subss xmm0, [xbx].LANDTHEME.r4Water
      movss r4Part, xmm0
      invoke MtSmooth, r4Part, $CReal4(1.0), $CReal4(9.0) ;Shore: 1 to 9 m above the water
      movss r4Part, xmm0
      LandMix Color, [xbx].LANDTHEME.Shore, Color, r4Part
      ;Steep ground gets the color of the rock
      invoke MtSmooth, Normal.r4Y, $CReal4(0.60), $CReal4(0.84)
      movss r4Part, xmm0
      LandMix Color, Rock, Color, r4Part
      movss xmm0, r4Value
      mulss xmm0, $CReal4(0.36)
      addss xmm0, $CReal4(0.82)
      movss r4Value, xmm0

      ;Light of the lava
      m2z r4Part
      .if [xbx].LANDTHEME.dLava != FALSE
        movss xmm0, r4Y
        subss xmm0, [xbx].LANDTHEME.r4Water
        movss r4Part, xmm0
        invoke MtSmooth, r4Part, $CReal4(0.0), $CReal4(75.0) ;Glow of the lava up to 75 m above it
        movss xmm1, r4MtOne
        subss xmm1, xmm0
        mulss xmm1, xmm1
        movss r4Part, xmm1
      .endif
      for Item, <r4Blue, r4Green, r4Red>
        movss xmm0, Bright.Item
        mulss xmm0, r4Value
        mulss xmm0, Color.Item
        movss [xdi + D3TEXVERTEX.r4B1 + LANDCOLOR.Item], xmm0
      endm
      movss xmm0, r4Part
      mulss xmm0, $CReal4(170.0)                        ;Red, then a little green: orange
      addss xmm0, [xdi].D3TEXVERTEX.r4R1
      movss [xdi].D3TEXVERTEX.r4R1, xmm0
      movss xmm0, r4Part
      mulss xmm0, $CReal4(52.0)
      addss xmm0, [xdi].D3TEXVERTEX.r4G1
      movss [xdi].D3TEXVERTEX.r4G1, xmm0

      ;The same corner with the texture of the cliff
      for Item, <r4X, r4Y, r4Z, r4B1, r4G1, r4R1, r4B2, r4G2, r4R2, r4Unused>
        m2m [xdi + (LAND_LINE*LAND_LINE)*sizeof(D3TEXVERTEX)].D3TEXVERTEX.Item, [xdi].D3TEXVERTEX.Item, eax
      endm
      movss xmm0, r4Y
      mulss xmm0, r4LdCliff
      xorps xmm0, OWORD ptr Mt16Sign
      lea xcx, [xdi + (LAND_LINE*LAND_LINE)*sizeof(D3TEXVERTEX)]
      movss [xcx].D3TEXVERTEX.r4V, xmm0
      movss xmm0, [xcx].D3TEXVERTEX.r4U
      mulss xmm0, r4MtHalf                              ;r4LdCliff/r4LdTile
      movss [xcx].D3TEXVERTEX.r4U, xmm0
      SetMaterial xcx, r4Rocky
      inc dIdx
    .endw
    inc dJ
  .endw

  ;Levels
  mov dLevel, 0
  .while dLevel < LAND_LEVELS
    mov eax, dLevel
    imul eax, eax, sizeof LANDLEVEL
    lea xcx, LandLevels
    add xax, xcx
    mov pLevel, xax
    m2m dCells, [xax].LANDLEVEL.dCells, ecx
    m2m dStride, [xax].LANDLEVEL.dStride, ecx
    mov ecx, dCells
    inc ecx
    mov dLineVerts, ecx
    mov xdx, pChunk
    mov ecx, [xax].LANDLEVEL.dFirstVert
    imul ecx, ecx, sizeof D3TEXVERTEX
    add xcx, [xdx].LANDCHUNK.pVerts
    mov pFirst, xcx
    imul ecx, [xax].LANDLEVEL.dFirstVert, sizeof LANDSHAPE
    add xcx, [xdx].LANDCHUNK.pShapes
    mov pFirstShape, xcx
    mov pShape, xcx                                     ;Moves with xdi

    mov dSide, 0                                        ;0 = ground, 1 = cliff
    .while dSide < 2
      mov eax, dSide
      mov xcx, pLevel
      imul eax, [xcx].LANDLEVEL.dVerts
      imul eax, eax, sizeof D3TEXVERTEX
      add xax, pFirst
      mov xdi, xax
      mov dJ, 0
      .while TRUE
        mov eax, dJ
        .break .if eax > dCells
        mov dIdx, 0
        .while TRUE
          mov eax, dIdx
          .break .if eax > dCells
          mov eax, dJ
          imul eax, dStride
          imul eax, eax, LAND_LINE
          mov ecx, dIdx
          imul ecx, dStride
          add eax, ecx
          .if dSide != 0
            add eax, LAND_LINE*LAND_LINE
          .endif
          imul eax, eax, sizeof D3TEXVERTEX
          mov xbx, [xsi].pWork
          lea xbx, [xbx + xax].LANDWORK.Ground
          for Item, <r4X, r4Y, r4Z, r4U, r4V, r4B1, r4G1, r4R1, r4B2, r4G2, r4R2, r4Unused>
            m2m [xdi].D3TEXVERTEX.Item, [xbx].D3TEXVERTEX.Item, eax
          endm
          mov xdx, pShape
          for Item, <r4Blue, r4Green, r4Red>
            m2m [xdx].LANDSHAPE.Exact.Item, [xbx + D3TEXVERTEX.r4B1 + LANDCOLOR.Item], eax
            m2z [xdx].LANDSHAPE.Change.Item
          endm
          LandMaterial xmm0, xbx
          movss [xdx].LANDSHAPE.r4Material, xmm0
          m2z [xdx].LANDSHAPE.r4MatChange
          ;The next level has only each second corner: the others are in the middle of an edge there.
          ;The diagonal goes from A to C
          .if dLevel < LAND_LEVELS - 1
            xor ecx, ecx
            test dIdx, 1
            .if !ZERO?
              mov ecx, dStride
            .endif
            test dJ, 1
            .if !ZERO?
              imul eax, dStride, LAND_LINE
              add ecx, eax
            .endif
            .if ecx != 0
              imul ecx, ecx, sizeof D3TEXVERTEX         ;To both ends of the edge
              mov eax, ecx
              neg xax
              movss xmm0, [xbx + xcx].D3TEXVERTEX.r4B2
              addss xmm0, [xbx + xax].D3TEXVERTEX.r4B2
              mulss xmm0, r4MtHalf
              movss [xdi].D3TEXVERTEX.r4G2, xmm0
              for Item, <r4Blue, r4Green, r4Red>
                movss xmm0, [xbx + xcx + D3TEXVERTEX.r4B1 + LANDCOLOR.Item]
                addss xmm0, [xbx + xax + D3TEXVERTEX.r4B1 + LANDCOLOR.Item]
                mulss xmm0, r4MtHalf
                subss xmm0, [xdx].LANDSHAPE.Exact.Item
                movss [xdx].LANDSHAPE.Change.Item, xmm0
              endm
              LandMaterial xmm0, xbx + xcx
              LandMaterial xmm1, xbx + xax
              addss xmm0, xmm1
              mulss xmm0, r4MtHalf
              subss xmm0, [xdx].LANDSHAPE.r4Material
              movss [xdx].LANDSHAPE.r4MatChange, xmm0
            .endif
          .endif
          add pShape, sizeof LANDSHAPE
          add xdi, sizeof D3TEXVERTEX
          inc dIdx
        .endw
        inc dJ
      .endw
      ;Skirts: south, east, north, west
      mov dPass, 0
      .while dPass < 4
        mov dIdx, 0
        .while TRUE
          mov eax, dIdx
          .break .if eax > dCells
          .if dPass == 0
            mov eax, dIdx
          .elseif dPass == 1
            mov eax, dIdx
            imul eax, dLineVerts
            add eax, dCells
          .elseif dPass == 2
            mov eax, dCells
            imul eax, dLineVerts
            add eax, dIdx
          .else
            mov eax, dIdx
            imul eax, dLineVerts
          .endif
          mov xcx, pLevel
          mov ecx, [xcx].LANDLEVEL.dVerts
          imul ecx, dSide
          add eax, ecx
          mov dBb, eax                                  ;Upper corner
          imul eax, eax, sizeof D3TEXVERTEX
          mov xbx, pFirst
          add xbx, xax
          for Item, <r4X, r4Y, r4Z, r4U, r4V, r4B1, r4G1, r4R1, r4B2, r4G2, r4R2, r4Unused>
            m2m [xdi].D3TEXVERTEX.Item, [xbx].D3TEXVERTEX.Item, eax
          endm
          imul ecx, dBb, sizeof LANDSHAPE               ;The same colors
          add xcx, pFirstShape
          mov xdx, pShape
          movaps xmm0, OWORD ptr [xcx].LANDSHAPE.Exact
          movaps OWORD ptr [xdx].LANDSHAPE.Exact, xmm0
          movaps xmm0, OWORD ptr [xcx].LANDSHAPE.Change
          movaps OWORD ptr [xdx].LANDSHAPE.Change, xmm0
          add pShape, sizeof LANDSHAPE
          ;Lower end: below the edges of all levels here. They use heights up to LAND_REACH cells away
          mov edx, sizeof D3TEXVERTEX                   ;Next corner of the finest level along this side
          .if dPass & 1
            mov edx, LAND_LINE*sizeof(D3TEXVERTEX)
          .endif
          xor eax, eax                                  ;First corner of this side
          .if dPass == 1
            mov eax, LAND_CELLS*sizeof(D3TEXVERTEX)
          .elseif dPass == 2
            mov eax, LAND_CELLS*LAND_LINE*sizeof(D3TEXVERTEX)
          .endif
          mov xcx, [xsi].pWork
          lea xcx, [xcx + xax].LANDWORK.Ground
          mov eax, dIdx
          imul eax, dStride
          .if eax > LAND_REACH
            sub eax, LAND_REACH
            mov dA, eax
            imul eax, edx
            add xcx, xax
          .else
            mov dA, 0
          .endif
          mov eax, dIdx
          imul eax, dStride
          add eax, LAND_REACH
          .if eax > LAND_CELLS
            mov eax, LAND_CELLS
          .endif
          sub eax, dA
          inc eax                                       ;Number of corners
          movss xmm1, [xcx].D3TEXVERTEX.r4B2
          .while eax != 0
            minss xmm1, [xcx].D3TEXVERTEX.r4B2
            add xcx, xdx
            dec eax
          .endw
          subss xmm1, $CReal4(4.0)                      ;Always a little below the ground [m]
          movss xmm2, [xdi].D3TEXVERTEX.r4B2
          subss xmm2, xmm1
          mulss xmm2, r4LdCliff                         ;Change of v
          for Item, <r4Y, r4B2, r4G2>
            movss [xdi].D3TEXVERTEX.Item, xmm1
          endm
          movss xmm0, [xdi].D3TEXVERTEX.r4V
          addss xmm0, xmm2
          movss [xdi].D3TEXVERTEX.r4V, xmm0
          mulss xmm2, r4LtMaterial                      ;The stored material depends on v, see SetMaterial
          movss xmm0, [xdi].D3TEXVERTEX.r4Unused
          subss xmm0, xmm2
          movss [xdi].D3TEXVERTEX.r4Unused, xmm0
          add xdi, sizeof D3TEXVERTEX
          inc dIdx
        .endw
        inc dPass
      .endw
      inc dSide
    .endw

    ;Triangles: first the flat ones, then the steep ones and the skirts
    mov xcx, pLevel
    imul eax, [xcx].LANDLEVEL.dFirstTri, 6              ;6 = 3 indices of 2 bytes
    mov xdx, pChunk
    add xax, [xdx].LANDCHUNK.pIndices
    mov xdi, xax
    invoke LandSort, pFirst, xdi, pLevel
    mov dGroundTris, eax
    mov ecx, dCells
    imul ecx, ecx
    add ecx, ecx                                        ;2 triangles per cell
    mov edx, ecx
    sub edx, eax
    mov dCliffTris, edx
    imul ecx, ecx, 6                                    ;6 = 3 indices of 2 bytes
    add xdi, xcx

    ;Skirts, seen from outside
    mov dPass, 0
    .while dPass < 4
      mov dIdx, 0
      .while TRUE
        mov eax, dIdx
        .break .if eax >= dCells
        mov ecx, dPass
        .if ecx == 0
          mov edx, 1
        .elseif ecx == 1
          imul eax, dLineVerts
          add eax, dCells
          mov edx, dLineVerts
        .elseif ecx == 2
          mov edx, dCells
          imul edx, dLineVerts
          add eax, edx
          mov edx, 1
        .else
          imul eax, dLineVerts
          mov edx, dLineVerts
        .endif
        mov dA, eax                                     ;Upper corners
        add eax, edx
        mov dBb, eax
        mov eax, dLineVerts
        imul eax, dLineVerts
        imul ecx, dLineVerts
        add eax, ecx
        add eax, dIdx
        mov dCc, eax                                    ;Lower corners
        inc eax
        mov dDd, eax
        .if dPass < 2
          LandCorner dA
          LandCorner dBb
          LandCorner dDd
          LandCorner dA
          LandCorner dDd
          LandCorner dCc
        .else
          LandCorner dBb
          LandCorner dA
          LandCorner dCc
          LandCorner dBb
          LandCorner dCc
          LandCorner dDd
        .endif
        add dCliffTris, 2
        inc dIdx
      .endw
      inc dPass
    .endw
    mov xdx, pChunk
    mov ecx, dLevel
    m2m [xdx + 8*xcx].LANDCHUNK.dTris, dGroundTris, eax
    m2m [xdx + 8*xcx + 4].LANDCHUNK.dTris, dCliffTris, eax
    mov [xdx + 4*xcx].LANDCHUNK.dMorphed, FALSE
    inc dLevel
  .endw

  ;Sphere
  mov xbx, pChunk
  movss xmm0, r4X0
  addss xmm0, $CReal4(160.0)                            ;Half of a chunk [m]
  movss [xbx].LANDCHUNK.Middle.r4X, xmm0
  movss xmm0, r4Z0
  addss xmm0, $CReal4(160.0)                            ;Half of a chunk [m]
  movss [xbx].LANDCHUNK.Middle.r4Z, xmm0
  movss xmm0, r4Lowest
  addss xmm0, r4Highest
  mulss xmm0, r4MtHalf
  movss [xbx].LANDCHUNK.Middle.r4Y, xmm0
  movss xmm1, r4Highest
  subss xmm1, xmm0
  mulss xmm1, xmm1
  addss xmm1, $CReal4(51200.0)                          ;2*160^2
  sqrtss xmm1, xmm1
  movss [xbx].LANDCHUNK.r4Radius, xmm1

  ;Plants and stones, always at the same places
  mov [xbx].LANDCHUNK.dPropCount, 0
  imul eax, sdRow, 7919                                 ;Two prime numbers: another start for every chunk
  imul ecx, dCol, 104729
  add eax, ecx
  add eax, [xsi].dTheme
  mov dSeed, eax
  invoke MtRandom, addr dSeed, r4MtOne, r4MtTwo
  mov xax, [xsi].pTheme
  m2m dStep, [xax].LANDTHEME.dPropCount, ecx
  .while dStep != 0
    invoke MtRandom, addr dSeed, $CReal4(4.0), $CReal4(316.0) ;Not at the edge of the chunk [m]
    addss xmm0, r4X0
    movss r4X, xmm0
    invoke MtRandom, addr dSeed, $CReal4(4.0), $CReal4(316.0)
    addss xmm0, r4Z0
    movss r4Z, xmm0
    invoke LandGround, xsi, r4X, r4Z
    movss r4Y, xmm0
    movss xmm0, r4X
    addss xmm0, $CReal4(7.0)                            ;Is the ground still flat 7 m beside it?
    movss r4Value, xmm0
    movss xmm0, r4Z
    addss xmm0, $CReal4(7.0)
    movss r4Part, xmm0
    invoke LandGround, xsi, r4Value, r4Part
    subss xmm0, r4Y
    andps xmm0, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(6.0)                           ;Difference of the height [m]
    .if CARRY?                                          ;Not steep
      mov xcx, [xsi].pTheme
      movss xmm0, r4Y
      subss xmm0, [xcx].LANDTHEME.r4Water
      comiss xmm0, $CReal4(2.0)
      .if !CARRY?                                       ;Dry
        mov xbx, pChunk
        imul eax, [xbx].LANDCHUNK.dPropCount, sizeof LANDPROP
        lea xdi, [xbx + xax].LANDCHUNK.Props
        inc [xbx].LANDCHUNK.dPropCount
        m2m [xdi].LANDPROP.Pos.r4X, r4X, eax
        m2m [xdi].LANDPROP.Pos.r4Y, r4Y, eax
        m2m [xdi].LANDPROP.Pos.r4Z, r4Z, eax
        invoke MtRandom, addr dSeed, $CReal4(0.0), $CReal4(6.28) ;Any direction, 2*pi
        movss [xdi].LANDPROP.r4Yaw, xmm0
        invoke MtRandom, addr dSeed, $CReal4(0.9), $CReal4(2.2)
        movss [xdi].LANDPROP.r4Size, xmm0
        invoke MtRandom, addr dSeed, $CReal4(0.0), $CReal4(3.99)
        cvttss2si eax, xmm0
        mov xcx, [xsi].pTheme
        m2m [xdi].LANDPROP.dModel, [xcx + 4*xax].LANDTHEME.dProps, edx
      .endif
    .endif
    dec dStep
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonLand.MakeGrids
; Purpose:    Create the triangles of the water.
; Arguments:  None.
; Return:     Nothing.

GridCells macro Cols:req, Rows:req                      ;;xdi -> WORDs. A B C, A C D: clockwise from above
  mov dRow, 0
  .while dRow < Rows
    mov dCol, 0
    .while dCol < Cols
      imul eax, dRow, Cols + 1
      add eax, dCol
      mov WORD ptr [xdi], ax                            ;A
      mov WORD ptr [xdi + 6], ax
      inc eax
      mov WORD ptr [xdi + 10], ax                       ;D
      add eax, Cols
      mov WORD ptr [xdi + 2], ax                        ;B
      inc eax
      mov WORD ptr [xdi + 4], ax                        ;C
      mov WORD ptr [xdi + 8], ax
      add xdi, 12                                       ;;6 indices
      inc dCol
    .endw
    inc dRow
  .endw
endm

Method CanyonLand.MakeGrids, uses xbx xdi xsi
  local dRow:DWORD, dCol:DWORD

  SetObject xsi
  mov xbx, [xsi].pWork
  lea xdi, [xbx].LANDWORK.wWater
  GridCells WATER_COLS, WATER_ROWS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonLand.Prepare
; Purpose:    Calculate the missing chunks ahead of the camera.
; Arguments:  Arg1: z of the camera.
;             Arg2: Largest number of chunks for this picture.
; Return:     Nothing.

Method CanyonLand.Prepare, uses xbx xdi xsi, r4Z:REAL4, dCount:DWORD
  local dCol:DWORD, sdLast:SDWORD

  SetObject xsi
  movss xmm0, r4Z
  divss xmm0, r4LdSize
  addss xmm0, $CReal4(999.0)                            ;One row behind the camera
  cvttss2si ebx, xmm0
  sub ebx, 1000                                         ;Rounds down, for negative numbers too
  mov eax, ebx
  add eax, LAND_ROWS
  mov sdLast, eax
  .while SDWORD ptr ebx < sdLast
    mov eax, ebx
    add eax, LAND_ROWS*1000                             ;No negative number for the division
    xor edx, edx
    mov ecx, LAND_ROWS
    div ecx
    imul edx, edx, LAND_COLS*sizeof(LANDCHUNK)
    lea xdi, [xsi + xdx].$Obj(CanyonLand).Chunks
    mov dCol, 0
    .while dCol < LAND_COLS
      .if [xdi].LANDCHUNK.sdRow != ebx
        .if dCount == 0
          ExitMethod
        .endif
        OCall xsi.MakeChunk, ebx, dCol
        dec dCount
      .endif
      add xdi, sizeof LANDCHUNK
      inc dCol
    .endw
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonLand.SetTheme
; Purpose:    Choose another landscape.
; Arguments:  Arg1: THEME_xxx.
; Return:     Nothing.

Method CanyonLand.SetTheme, uses xsi, dNumber:DWORD
  SetObject xsi
  mov eax, dNumber
  mov [xsi].dTheme, eax
  imul eax, eax, sizeof LANDTHEME
  lea xcx, LandThemes
  add xax, xcx
  mov [xsi].pTheme, xax
  lea xax, [xsi].Chunks
  mov ecx, LAND_CHUNKS
  .while ecx != 0
    mov [xax].LANDCHUNK.sdRow, -1000000                 ;Nothing stored
    add xax, sizeof LANDCHUNK
    dec ecx
  .endw
MethodEnd
