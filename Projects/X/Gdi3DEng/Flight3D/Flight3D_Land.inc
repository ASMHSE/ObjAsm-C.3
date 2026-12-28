; ==================================================================================================
; Title:      Flight3D_Land.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    Endless landscape: ground, water, trees, houses, airfield and sky.
; Notes:      - A formula made of noise gives the height of each place (LandHeight). So the landscape
;               has no end in any direction and no file.
;             - The ground consists of two classes of chunks: near ones of 320 x 320 m and far ones of
;               1280 x 1280 m, up to 10 km away. The near ones replace the 9 far ones around the
;               camera. New chunks are calculated while the plane flies, a few per picture.
;             - Each chunk has 3 levels of detail. Before a coarser level is used, the corners move
;               slowly to its shape. Vertical skirts hide the gaps between different levels.
;             - A picture of fields or woods covers a far chunk. All pictures fit beside each other.
;               Trees.bin contains the places of the trees in these pictures.
;             - Units: meters. x = east, y = up, z = north. Angles: 0 = north, positive to the right.
;             - Each airfield is in the middle of a far chunk. It has its own system: side = to the right
;               and along = ahead, seen from the beginning of the runway. Airfield 0 is at 0, 0 and its
;               runway goes from south to north.
; ==================================================================================================


FlightLandID        equ   900041                        ;Used only in this application

LAND_NEAR           equ   0                             ;Classes of chunks
LAND_FAR            equ   1
NEAR_RING           equ   12                            ;Near chunks per side
FAR_RING            equ   17
NEAR_CHUNKS         equ   NEAR_RING*NEAR_RING
FAR_CHUNKS          equ   FAR_RING*FAR_RING
LAND_CHUNKS         equ   NEAR_CHUNKS + FAR_CHUNKS
LAND_EMPTY          equ   -1000000
LAND_CELLS          equ   16                            ;Per side, finest level
LAND_LINE           equ   LAND_CELLS + 1
LAND_LEVELS         equ   3

LEVEL0_VERTS        equ   17*17 + 4*17                  ;Grid and 4 skirts, they hide the gaps between the levels
LEVEL1_VERTS        equ   9*9 + 4*9
LEVEL2_VERTS        equ   5*5 + 4*5
LEVEL0_TRIS         equ   2*16*16 + 8*16
LEVEL1_TRIS         equ   2*8*8 + 8*8
LEVEL2_TRIS         equ   2*4*4 + 8*4
LAND_CHUNK_VERTS    equ   LEVEL0_VERTS + LEVEL1_VERTS + LEVEL2_VERTS
LAND_ALL_TRIS       equ   LEVEL0_TRIS + LEVEL1_TRIS + LEVEL2_TRIS

TREE_COUNT          equ   255                           ;Trees per near chunk, see Trees.bin
TREE_BYTES          equ   (TREE_COUNT + 1)*3
FAR_PROPS           equ   7                             ;Buildings per far chunk

WATER_SIDES         equ   40                            ;The water is a disc around the camera
WATER_RINGS         equ   14
ROAD_VERTS          equ   3072                          ;Corners of all paved ground

TEX_FIELD           equ   0                             ;6 pictures of fields and woods
TEX_GRASS           equ   6
TEX_ASPHALT         equ   7
TEX_RUNWAY          equ   8
TEX_RUN36           equ   9
TEX_RUN18           equ   10
TEX_RUN05           equ   11
TEX_RUN23           equ   12
TEX_RUN09           equ   13
TEX_RUN27           equ   14
TEX_HULL            equ   15
TEX_COUNT           equ   16

;Materials: upper byte of a pixel. The camera interpolates it like a color, Flight3D_Light.inc uses it
MAT_NONE            equ   0                             ;Cockpit: the pixel is ready
MAT_GROUND          equ   64
MAT_MODEL           equ   128                           ;Without the structure of the ground
MAT_WATER           equ   192

;Shapes, see Flight3D_Models.inc
MODEL_PLANE         equ   0                             ;The same order as in Flight3D_Models.py
MODEL_PROP          equ   1
MODEL_COWL          equ   2                             ;Outside, seen from the cockpit
MODEL_HANGAR        equ   3
MODEL_TOWER         equ   4
MODEL_SOCK          equ   5
MODEL_HOUSE         equ   6
MODEL_BARN          equ   7
MODEL_CHURCH        equ   8
MODEL_LAMP          equ   9
MODEL_LIGHT         equ   10
MODEL_TRUCK         equ   11
MODEL_COUNT         equ   12

;Color, the order of the light values
LANDCOLOR struc
  r4Blue        REAL4     ?
  r4Green       REAL4     ?
  r4Red         REAL4     ?
LANDCOLOR ends

AIRFIELD struc
  Pos           D3Vector  {}                            ;Middle of the runway
  r4Yaw         REAL4     ?                             ;Direction of the runway [rad]
  r4Sine        REAL4     ?
  r4Cosine      REAL4     ?
  r4Half        REAL4     ?                             ;Half of the length and of the width [m]
  r4Wide        REAL4     ?
  r4Lamps       REAL4     ?                             ;Distance of the 4 lamps from the middle
  dRoadCount    DWORD     ?                             ;Its lines in RoadPlans
  bLarge        DWORD     ?                             ;FALSE: grass, without tower and hangars
AIRFIELD ends

LANDTHEME struc
  Sun           D3Vector  {}                            ;Direction to the sun
  SunLight      LANDCOLOR {}                            ;Factors
  Ambient       LANDCOLOR {}
  Deep          LANDCOLOR {}                            ;Color of the water, seen from above
LANDTHEME ends

LANDTREE struc
  Pos           D3Vector  {}                            ;Foot
  r4Size        REAL4     ?                             ;Half of the height and of the largest width [m]
  dShape        DWORD     ?                             ;Column in TreeForm.png
  r4Blue        REAL4     ?                             ;Color, 256 = unchanged
  r4Green       REAL4     ?
  r4Red         REAL4     ?
LANDTREE ends

LANDPROP struc
  Pos           D3Vector  {}
  r4Yaw         REAL4     ?
  dModel        DWORD     ?
LANDPROP ends

LANDCHUNK struc
  sdCol         SDWORD    ?                             ;LAND_EMPTY = nothing stored
  sdRow         SDWORD    ?
  dClass        DWORD     ?
  dTexture      DWORD     ?                             ;TEX_xxx
  pVerts        POINTER   ?                             ;-> LAND_CHUNK_VERTS x D3TEXVERTEX
  pTrees        POINTER   ?                             ;-> TREE_COUNT x LANDTREE
  dTrees        DWORD     ?
  dPropCount    DWORD     ?
  Props         LANDPROP  FAR_PROPS dup({})
  Middle        D3Vector  {}
  r4Radius      REAL4     ?
  r4Lowest      REAL4     ?
  r4Morph       REAL4     LAND_LEVELS dup(?)
  r4Near        REAL4     ?                             ;Distance in this picture
LANDCHUNK ends

;Constant data of a class and of a level
LANDCLASS struc
  r4Cell        REAL4     ?                             ;Smallest distance of two points [m]
  r4Size        REAL4     ?                             ;Length of a chunk [m]
  dRing         DWORD     ?
  dFirst        DWORD     ?                             ;First chunk
  dShift        DWORD     ?                             ;Chunks per far chunk, as a power of 2
LANDCLASS ends

LANDLEVEL struc
  dCells        DWORD     ?
  dStride       DWORD     ?
  dVerts        DWORD     ?
  dFirstVert    DWORD     ?                             ;In the chunk
  dFirstTri     DWORD     ?
  dTris         DWORD     ?
  r4Skirt       REAL4     2 dup(?)                      ;For each class
  r4MorphFrom   REAL4     2 dup(?)                      ;Distances
  r4MorphTo     REAL4     2 dup(?)                      ;The next level is used from here
LANDLEVEL ends

ROADPART struc
  dTexture      DWORD     ?
  dFirstVert    DWORD     ?
  dCells        DWORD     ?
  pField        POINTER   ?                             ;-> AIRFIELD
ROADPART ends

LANDWORK struc
  Grid          D3TEXVERTEX LAND_LINE*LAND_LINE dup({})
  r4Heights     REAL4     (LAND_LINE + 2)*(LAND_LINE + 2) dup(?)
  wLand         WORD      LAND_ALL_TRIS*3 dup(?)
  Water         D3TEXVERTEX (WATER_SIDES + 1)*(WATER_RINGS + 1) dup({})
  wWater        WORD      WATER_SIDES*WATER_RINGS*6 dup(?)
  Road          D3TEXVERTEX ROAD_VERTS dup({})
  wRoad         WORD      ROAD_VERTS*6/4 dup(?)
LANDWORK ends

Object FlightLand, FlightLandID, Primer
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera)
  StaticMethod    DrawChunk,        $ObjPtr(D3RasterCamera), POINTER
  StaticMethod    DrawWater,        $ObjPtr(D3RasterCamera)
  RedefineMethod  Init,             POINTER
  StaticMethod    MakeChunk,        SDWORD, SDWORD, DWORD
  StaticMethod    MakeGrids
  StaticMethod    MakeProps,        POINTER
  StaticMethod    MakeRoads
  StaticMethod    MakeTrees,        POINTER
  VirtualMethod   Prepare,          REAL4, REAL4, DWORD

  DefineVariable  pTextures,        POINTER,      TEX_COUNT dup(NULL)
  DefineVariable  pTreeData,        POINTER,      NULL    ;Resource Trees.bin
  DefineVariable  r4Clock,          REAL4,        0.0     ;[s], waves
  DefineVariable  dDrawn,           DWORD,        0       ;Chunks in the last picture
  DefineVariable  dMissing,         DWORD,        0       ;TRUE if chunks were missing in the last Prepare
  DefineVariable  pMemory,          POINTER,      NULL
  DefineVariable  pWork,            POINTER,      NULL    ;-> LANDWORK
  DefineVariable  dRoadVerts,       DWORD,        0
  DefineVariable  dRoadParts,       DWORD,        0
  DefineVariable  RoadParts,        ROADPART,     32 dup({})
  DefineVariable  pVisible,         POINTER,      LAND_CHUNKS dup(NULL)
  DefineVariable  Chunks,           LANDCHUNK,    LAND_CHUNKS dup({})
ObjectEnd

.const
LandClasses     LANDCLASS {20.0, 320.0, NEAR_RING, 0, 2}
                LANDCLASS {80.0, 1280.0, FAR_RING, NEAR_CHUNKS, 0}

LandLevels      LANDLEVEL {16, 1, LEVEL0_VERTS, 0, 0, LEVEL0_TRIS, {10.0, 30.0}, {420.0, 3000.0}, {640.0, 4200.0}}
                LANDLEVEL {8, 2, LEVEL1_VERTS, LEVEL0_VERTS, LEVEL0_TRIS, LEVEL1_TRIS, {18.0, 55.0}, {1050.0, 5800.0}, {1450.0, 7400.0}}
                LANDLEVEL {4, 4, LEVEL2_VERTS, LEVEL0_VERTS + LEVEL1_VERTS, LEVEL0_TRIS + LEVEL1_TRIS, LEVEL2_TRIS, \
                           {30.0, 90.0}, {1.0e9, 1.0e9}, {1.0e9, 1.0e9}}

;The sines belong to 0, 50, 90 and 150 degrees
Airfields       AIRFIELD  {{0.0, 24.0, 0.0}, 0.0, 0.0, 1.0, 600.0, 15.0, 430.0, 8, TRUE}
                AIRFIELD  {{3840.0, 200.0, 5120.0}, 0.8726646, 0.7660444, 0.6427876, 600.0, 15.0, 430.0, 8, TRUE}
                AIRFIELD  {{-6400.0, 74.0, 0.0}, 1.5707963, 1.0, 0.0, 600.0, 15.0, 430.0, 8, TRUE}
                AIRFIELD  {{1280.0, 32.0, -6400.0}, 2.6179939, 0.5, -0.8660254, 270.0, 14.0, 180.0, 3, FALSE}
AIRFIELD_COUNT  equ       4

LandTheme       LANDTHEME {{0.560, 0.640, 0.526}, {0.90, 1.06, 1.16}, {0.44, 0.39, 0.36}, {66.0, 58.0, 30.0}}
r4LdHalf        REAL4     640.0                         ;Half of a far chunk: the airfield is in the middle of a chunk [m]
r4LdFull        REAL4     256.0                         ;Brightness 1.0
r4LdFarthest    REAL4     11500.0                       ;[m]
r4LdMaterial    REAL4     1.0e6                         ;The camera multiplies the light layer 2 by 1.0e-6
;Color of the 8 shapes of trees: blue, green, red
TreeTints       REAL4     58.0, 112.0, 92.0
                REAL4     62.0, 118.0, 102.0
                REAL4     54.0, 104.0, 84.0
                REAL4     56.0, 84.0, 62.0
                REAL4     60.0, 110.0, 94.0
                REAL4     54.0, 104.0, 84.0
                REAL4     56.0, 108.0, 92.0
                REAL4     54.0, 80.0, 58.0

.code
; --------------------------------------------------------------------------------------------------
; Macro:      SetMaterial
; Purpose:    Store the material of a corner. The camera calculates v + Unused*r4Layer2 as the fourth
;             color. It becomes the upper byte of the pixels.
; Arguments:  Arg1: Register -> D3TEXVERTEX. r4V must be set before.
;             Arg2: Material as REAL4.
; Note:       Changes xmm0.

SetMaterial macro Corner:req, Material:req
  movss xmm0, Material
  subss xmm0, [Corner].D3TEXVERTEX.r4V
  mulss xmm0, r4LdMaterial
  movss [Corner].D3TEXVERTEX.r4Unused, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Macro:      LandFloor
; Purpose:    Largest integer that is not above xmm0.
; Return:     eax = integer. xmm1 is changed.

LandFloor macro
  cvttss2si eax, xmm0
  cvtsi2ss xmm1, eax
  comiss xmm0, xmm1
  .if CARRY?
    dec eax
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  LandHash
; Purpose:    Random number of a chunk, always the same.
; Arguments:  Arg1: Column.
;             Arg2: Row.
; Return:     eax = number.

LandHash proc sdCol:SDWORD, sdRow:SDWORD
  imul eax, sdCol, 374761393                            ;Large prime numbers mix the bits
  imul ecx, sdRow, 668265263
  add eax, ecx
  mov ecx, eax
  shr ecx, 13
  xor eax, ecx
  imul eax, eax, 1274126177
  mov ecx, eax
  shr ecx, 16
  xor eax, ecx
  ret
LandHash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FieldNear
; Purpose:    Find the nearest airfield.
; Arguments:  Arg1-2: Place.
; Return:     xax -> AIRFIELD, xmm0 = square of the distance.

FieldNear proc r4X:REAL4, r4Z:REAL4
  lea xcx, Airfields
  mov xax, xcx
  movss xmm0, $CReal4(1.0e30)
  mov edx, AIRFIELD_COUNT
  .while edx != 0
    movss xmm1, r4X
    subss xmm1, [xcx].AIRFIELD.Pos.r4X
    mulss xmm1, xmm1
    movss xmm2, r4Z
    subss xmm2, [xcx].AIRFIELD.Pos.r4Z
    mulss xmm2, xmm2
    addss xmm1, xmm2
    comiss xmm1, xmm0
    .if CARRY?
      movss xmm0, xmm1
      mov xax, xcx
    .endif
    add xcx, sizeof AIRFIELD
    dec edx
  .endw
  ret
FieldNear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FieldLocal
; Purpose:    Calculate a place in the system of an airfield.
; Arguments:  Arg1: -> AIRFIELD.
;             Arg2-3: Place.
; Return:     xmm0 = side, xmm1 = along.

FieldLocal proc pField:POINTER, r4X:REAL4, r4Z:REAL4
  ?mov xcx, pField
  movss xmm2, r4X
  subss xmm2, [xcx].AIRFIELD.Pos.r4X
  movss xmm3, r4Z
  subss xmm3, [xcx].AIRFIELD.Pos.r4Z
  movss xmm0, xmm2                                      ;side = x*cos - z*sin
  mulss xmm0, [xcx].AIRFIELD.r4Cosine
  movss xmm1, xmm3
  mulss xmm1, [xcx].AIRFIELD.r4Sine
  subss xmm0, xmm1
  mulss xmm2, [xcx].AIRFIELD.r4Sine                     ;along = x*sin + z*cos
  mulss xmm3, [xcx].AIRFIELD.r4Cosine
  movss xmm1, xmm2
  addss xmm1, xmm3
  ret
FieldLocal endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FieldPlace
; Purpose:    Calculate the place in the world for a place of an airfield.
; Arguments:  Arg1: -> AIRFIELD.
;             Arg2: Side.
;             Arg3: Along.
; Return:     xmm0 = x, xmm1 = z.

FieldPlace proc pField:POINTER, r4Side:REAL4, r4Along:REAL4
  ?mov xcx, pField
  movss xmm0, r4Side
  mulss xmm0, [xcx].AIRFIELD.r4Cosine
  movss xmm2, r4Along
  mulss xmm2, [xcx].AIRFIELD.r4Sine
  addss xmm0, xmm2
  addss xmm0, [xcx].AIRFIELD.Pos.r4X
  movss xmm1, r4Along
  mulss xmm1, [xcx].AIRFIELD.r4Cosine
  movss xmm2, r4Side
  mulss xmm2, [xcx].AIRFIELD.r4Sine
  subss xmm1, xmm2
  addss xmm1, [xcx].AIRFIELD.Pos.r4Z
  ret
FieldPlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LandHeight
; Purpose:    Calculate the height of a place.
; Arguments:  Arg1: x.
;             Arg2: z.
; Return:     xmm0 = y. The water is at y = 0.

LandHeight proc r4X:REAL4, r4Z:REAL4
  local r4Far:REAL4, r4High:REAL4, r4Temp:REAL4, r4Part:REAL4, r4H:REAL4, r4Lake:REAL4, pField:POINTER
  local r4Side:REAL4, r4Along:REAL4



  ;Three sizes of hills. They are higher far away from the airfield
  ;r4Far = sqrt(r4X*r4X + r4Z*r4Z)
  movss xmm0, r4X
  mulss xmm0, r4X
  movss xmm1, r4Z
  mulss xmm1, r4Z
  addss xmm0, xmm1
  sqrtss xmm0, xmm0
  movss r4Far, xmm0
  ;r4High = noise(r4X, r4Z, 0.00019, 1)
  invoke MtNoise, r4X, r4Z, $CReal4(0.00019), 1
  movss r4High, xmm0
  ;r4Temp = smooth(r4Far, 1500, 7000)
  invoke MtSmooth, r4Far, $CReal4(1500.0), $CReal4(7000.0)
  movss r4Temp, xmm0
  ;r4High = r4High*r4High*r4Temp
  movss xmm0, r4High
  mulss xmm0, r4High
  mulss xmm0, r4Temp
  movss r4High, xmm0
  ;r4Part = noise(r4X, r4Z, 0.00052, 2)
  invoke MtNoise, r4X, r4Z, $CReal4(0.00052), 2
  movss r4Part, xmm0
  ;r4H = 13.0 + r4Part*(22.0 + 420*r4High)
  movss xmm0, $CReal4(420.0)
  mulss xmm0, r4High
  addss xmm0, $CReal4(22.0)
  mulss xmm0, r4Part
  addss xmm0, $CReal4(13.0)
  movss r4H, xmm0
  ;r4Part = noise(r4X, r4Z, 0.0014, 3)
  invoke MtNoise, r4X, r4Z, $CReal4(0.0014), 3
  movss r4Part, xmm0
  ;r4H = r4H + r4Part*(10.0 + 150*r4High)
  movss xmm0, $CReal4(150.0)
  mulss xmm0, r4High
  addss xmm0, $CReal4(10.0)
  mulss xmm0, r4Part
  addss xmm0, r4H
  movss r4H, xmm0
  ;r4Part = noise(r4X, r4Z, 0.0045, 4)
  invoke MtNoise, r4X, r4Z, $CReal4(0.0045), 4
  movss r4Part, xmm0
  ;r4H = r4H + r4Part*(4.0 + 26*r4High)
  movss xmm0, $CReal4(26.0)
  mulss xmm0, r4High
  addss xmm0, $CReal4(4.0)
  mulss xmm0, r4Part
  addss xmm0, r4H
  movss r4H, xmm0

  ;The lake near the airfield and more lakes far away
  ;r4Part = noise(r4X, r4Z, 0.0011, 5)
  invoke MtNoise, r4X, r4Z, $CReal4(0.0011), 5
  movss r4Part, xmm0
  ;r4Temp = (r4X + 2600)*(r4X + 2600) + (r4Z - 3400)*(r4Z - 3400)
  movss xmm0, r4X
  addss xmm0, $CReal4(2600.0)
  movss xmm1, r4X
  addss xmm1, $CReal4(2600.0)
  mulss xmm0, xmm1
  movss xmm1, r4Z
  subss xmm1, $CReal4(3400.0)
  movss xmm2, r4Z
  subss xmm2, $CReal4(3400.0)
  mulss xmm1, xmm2
  addss xmm0, xmm1
  movss r4Temp, xmm0
  ;r4Temp = sqrt(r4Temp) + 900*r4Part
  movss xmm0, r4Temp
  sqrtss xmm0, xmm0
  movss xmm1, $CReal4(900.0)
  mulss xmm1, r4Part
  addss xmm0, xmm1
  movss r4Temp, xmm0
  ;r4Lake = smooth(r4Temp, 1300, 2100)
  invoke MtSmooth, r4Temp, $CReal4(1300.0), $CReal4(2100.0)
  movss r4Lake, xmm0
  ;r4Part = noise(r4X, r4Z, 0.00013, 6)
  invoke MtNoise, r4X, r4Z, $CReal4(0.00013), 6
  movss r4Part, xmm0
  ;r4Part = smooth(r4Part, 0.16, 0.25)
  invoke MtSmooth, r4Part, $CReal4(0.16), $CReal4(0.25)
  movss r4Part, xmm0
  ;r4Temp = smooth(r4Far, 7000, 9000)
  invoke MtSmooth, r4Far, $CReal4(7000.0), $CReal4(9000.0)
  movss r4Temp, xmm0
  ;r4Part = 1.0 - (1.0 - r4Part)*r4Temp
  movss xmm0, r4MtOne
  movss xmm1, r4MtOne
  subss xmm1, r4Part
  mulss xmm1, r4Temp
  subss xmm0, xmm1
  movss r4Part, xmm0
  ;r4Lake = min(r4Lake, r4Part)
  movss xmm0, r4Lake
  minss xmm0, r4Part
  movss r4Lake, xmm0
  ;r4H = r4H*r4Lake - 14*(1.0 - r4Lake)
  movss xmm0, r4H
  mulss xmm0, r4Lake
  movss xmm1, r4MtOne
  subss xmm1, r4Lake
  mulss xmm1, $CReal4(14.0)
  subss xmm0, xmm1
  movss r4H, xmm0

  ;Flat at the airfields
  mov pField, $invoke(FieldNear, r4X, r4Z)
  comiss xmm0, $CReal4(4.0e6)                           ;2 km: too far away
  .if CARRY?
    invoke FieldLocal, pField, r4X, r4Z
    mov xcx, pField
    andps xmm0, OWORD ptr Mt16Abs
    andps xmm1, OWORD ptr Mt16Abs
    subss xmm0, $CReal4(330.0)                          ;Flat part to the side and behind the end of the runway [m]
    subss xmm1, [xcx].AIRFIELD.r4Half
    subss xmm1, $CReal4(200.0)
    xorps xmm2, xmm2
    maxss xmm0, xmm2
    maxss xmm1, xmm2
    mulss xmm0, xmm0
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Side, xmm0
    invoke MtSmooth, r4Side, $CReal4(0.0), $CReal4(900.0)
    mov xcx, pField
    movss xmm1, r4H
    subss xmm1, [xcx].AIRFIELD.Pos.r4Y
    mulss xmm0, xmm1
    addss xmm0, [xcx].AIRFIELD.Pos.r4Y
    movss r4H, xmm0
  .endif
  movss xmm0, r4H
  ret
LandHeight endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LandChunkAt
; Purpose:    Find the memory of a chunk.
; Arguments:  Arg1: -> FlightLand.
;             Arg2: Column.
;             Arg3: Row.
;             Arg4: LAND_xxx, class.
; Return:     xax -> LANDCHUNK. It may still contain another chunk or nothing.

LandChunkAt proc uses xbx, pLand:POINTER, sdCol:SDWORD, sdRow:SDWORD, dClass:DWORD
  imul eax, dClass, sizeof LANDCLASS
  lea xbx, LandClasses
  add xbx, xax
  mov ecx, [xbx].LANDCLASS.dRing
  imul ecx, ecx, 65536                                  ;No negative number for the division
  mov eax, sdRow
  add eax, ecx
  xor edx, edx
  div [xbx].LANDCLASS.dRing
  imul edx, [xbx].LANDCLASS.dRing
  mov sdRow, edx
  mov eax, sdCol
  add eax, ecx
  xor edx, edx
  div [xbx].LANDCLASS.dRing
  add edx, sdRow
  add edx, [xbx].LANDCLASS.dFirst
  imul eax, edx, sizeof LANDCHUNK
  mov xcx, pLand
  lea xax, [xcx + xax].$Obj(FlightLand).Chunks
  ret
LandChunkAt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LandGround
; Purpose:    Get the height of the drawn ground. It consists of triangles.
; Arguments:  Arg1: -> FlightLand.
;             Arg2-3: Place.
; Return:     xmm0 = y.

LandGround proc uses xbx xdi, pLand:POINTER, r4X:REAL4, r4Z:REAL4
  local sdCol:SDWORD, sdRow:SDWORD, r4FX:REAL4, r4FZ:REAL4

  movss xmm0, r4X
  addss xmm0, r4LdHalf
  mulss xmm0, $CReal4(0.003125)                         ;1/320: near chunks
  LandFloor
  mov sdCol, eax
  cvtsi2ss xmm1, eax
  subss xmm0, xmm1
  mulss xmm0, $CReal4(16.0)                             ;LAND_CELLS
  movss r4FX, xmm0
  movss xmm0, r4Z
  addss xmm0, r4LdHalf
  mulss xmm0, $CReal4(0.003125)
  LandFloor
  mov sdRow, eax
  cvtsi2ss xmm1, eax
  subss xmm0, xmm1
  mulss xmm0, $CReal4(16.0)
  movss r4FZ, xmm0
  mov xdi, $invoke(LandChunkAt, pLand, sdCol, sdRow, LAND_NEAR)
  mov eax, sdCol
  mov ecx, sdRow
  .if eax != [xdi].LANDCHUNK.sdCol || ecx != [xdi].LANDCHUNK.sdRow
    invoke LandHeight, r4X, r4Z                         ;Not calculated yet
    ret
  .endif
  cvttss2si eax, r4FX
  .if eax > LAND_CELLS - 1
    mov eax, LAND_CELLS - 1
  .endif
  cvttss2si ecx, r4FZ
  .if ecx > LAND_CELLS - 1
    mov ecx, LAND_CELLS - 1
  .endif
  cvtsi2ss xmm3, eax
  cvtsi2ss xmm4, ecx
  movss xmm0, r4FX
  subss xmm0, xmm3                                      ;Part of the cell
  movss xmm1, r4FZ
  subss xmm1, xmm4
  imul ecx, ecx, LAND_LINE
  add ecx, eax
  imul ecx, ecx, sizeof D3TEXVERTEX
  mov xbx, [xdi].LANDCHUNK.pVerts
  add xbx, xcx                                          ;xbx -> corner A
  movss xmm2, [xbx].D3TEXVERTEX.r4B2
  movss xmm3, [xbx + (LAND_LINE + 1)*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B2    ;C
  comiss xmm1, xmm0
  .if !CARRY?                                           ;Triangle A B C
    movss xmm4, [xbx + LAND_LINE*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B2
    subss xmm3, xmm4
    subss xmm4, xmm2
    mulss xmm4, xmm1
    mulss xmm3, xmm0
  .else                                                 ;Triangle A C D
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
LandGround endp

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
;    FlightLand implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method FlightLand.Done, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  .while ebx < TEX_COUNT
    .if [xsi + sizeof(POINTER)*xbx].$Obj(FlightLand).pTextures != NULL
      invoke VirtualFree, [xsi + sizeof(POINTER)*xbx].$Obj(FlightLand).pTextures, 0, MEM_RELEASE
      m2z [xsi + sizeof(POINTER)*xbx].$Obj(FlightLand).pTextures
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
; Macros:     NearPart, SeeChunk
; Purpose:    Helpers of Draw.
; Note:       NearPart finds the near chunk dPart (0..15) of the far chunk xbx: xdx -> LANDCHUNK,
;             eax = column, ecx = row that it should have.
;             SeeChunk adds a chunk to the sorted list if it is in the view.

NearPart macro
  mov eax, [xbx].LANDCHUNK.sdCol
  shl eax, 2                                            ;;4 near chunks per far chunk
  mov ecx, dPart
  and ecx, 3
  add eax, ecx
  mov sdCol, eax
  mov eax, [xbx].LANDCHUNK.sdRow
  shl eax, 2
  mov ecx, dPart
  shr ecx, 2
  add eax, ecx
  mov sdRow, eax
  mov xdx, $invoke(LandChunkAt, xsi, sdCol, sdRow, LAND_NEAR)
  mov eax, sdCol
  mov ecx, sdRow
endm

SeeChunk macro Chunk:req
  mov xcx, Chunk
  mov pChunk, xcx
  m2m r4Size, [xcx].LANDCHUNK.r4Radius, eax
  lea xax, [xcx].LANDCHUNK.Middle
  invoke CameraSees, xdi, xax, r4Size
  .if eax != FALSE
    subss xmm0, r4Size
    comiss xmm0, r4LdFarthest
    .if CARRY?
      mov xdx, pChunk
      movss [xdx].LANDCHUNK.r4Near, xmm0
      mov ecx, [xsi].dDrawn
      .while ecx != 0
        mov xax, [xsi + sizeof(POINTER)*xcx - sizeof(POINTER)].$Obj(FlightLand).pVisible
        comiss xmm0, [xax].LANDCHUNK.r4Near
        .break .if !CARRY?
        mov [xsi + sizeof(POINTER)*xcx].$Obj(FlightLand).pVisible, xax
        dec ecx
      .endw
      mov [xsi + sizeof(POINTER)*xcx].$Obj(FlightLand).pVisible, xdx
      inc [xsi].dDrawn
    .endif
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.Draw
; Purpose:    Add the landscape to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method FlightLand.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local dLeft:DWORD, Diff:D3Vector, sdCol:SDWORD, sdRow:SDWORD, sdX:SDWORD, sdZ:SDWORD, dReady:DWORD, bWater:DWORD, dPart:DWORD
  local pChunk:POINTER, pWords:POINTER, r4Size:REAL4

  SetObject xsi
  mov xdi, pCam

  ;Far chunk of the camera
  for Item, <X, Z>
    movss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4&Item
    addss xmm0, r4LdHalf
    mulss xmm0, $CReal4(0.00078125)                     ;1/1280
    LandFloor
    mov sd&Item, eax
  endm

  ;Visible chunks, the nearest first
  mov [xsi].dDrawn, 0
  lea xbx, [xsi].Chunks[NEAR_CHUNKS*sizeof(LANDCHUNK)]
  mov dLeft, FAR_CHUNKS
  .while dLeft != 0
    .if [xbx].LANDCHUNK.sdCol != LAND_EMPTY
      mov dReady, 0
      mov eax, [xbx].LANDCHUNK.sdCol
      sub eax, sdX
      inc eax
      mov ecx, [xbx].LANDCHUNK.sdRow
      sub ecx, sdZ
      inc ecx
      .if eax <= 2 && ecx <= 2                          ;-1..1: one of the 9 chunks around the camera
        mov dPart, 0
        .while dPart < 16                               ;4 x 4 near chunks
          NearPart
          .break .if eax != [xdx].LANDCHUNK.sdCol || ecx != [xdx].LANDCHUNK.sdRow
          inc dPart
        .endw
        .if dPart == 16
          mov dReady, 1
        .endif
      .endif
      .if dReady == 0
        SeeChunk xbx
      .else
        mov dPart, 0
        .while dPart < 16
          NearPart
          SeeChunk xdx
          inc dPart
        .endw
      .endif
    .endif
    add xbx, sizeof LANDCHUNK
    dec dLeft
  .endw

  mov bWater, FALSE
  mov dLeft, 0
  .while TRUE
    mov eax, dLeft
    .break .if eax >= [xsi].dDrawn
    mov xbx, [xsi + sizeof(POINTER)*xax].$Obj(FlightLand).pVisible
    movss xmm0, [xbx].LANDCHUNK.r4Lowest
    comiss xmm0, $CReal4(0.5)
    .if CARRY?
      mov bWater, TRUE
    .endif
    OCall xsi.DrawChunk, xdi, xbx
    inc dLeft
  .endw

  ;Runway, taxiways
  mov xbx, [xsi].pWork
  lea xax, [xbx].LANDWORK.wRoad
  mov pWords, xax
  mov dPart, 0
  .while TRUE
    mov eax, dPart
    .break .if eax >= [xsi].dRoadParts
    imul eax, eax, sizeof ROADPART
    lea xbx, [xsi + xax].$Obj(FlightLand).RoadParts
    inc dPart
    mov xcx, [xbx].ROADPART.pField
    movss xmm0, [xcx].AIRFIELD.Pos.r4X
    subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
    mulss xmm0, xmm0
    movss xmm1, [xcx].AIRFIELD.Pos.r4Z
    subss xmm1, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
    mulss xmm1, xmm1
    addss xmm0, xmm1
    comiss xmm0, $CReal4(1.0e8)                         ;10 km
    .continue .if !CARRY?
    mov eax, [xbx].ROADPART.dCells
    mov ecx, eax
    add eax, eax
    mov sdCol, eax                                      ;Triangles
    shl ecx, 2
    mov sdRow, ecx                                      ;Corners
    mov ecx, [xbx].ROADPART.dTexture
    m2m pChunk, [xsi + sizeof(POINTER)*xcx].$Obj(FlightLand).pTextures, xax
    imul eax, [xbx].ROADPART.dFirstVert, sizeof D3TEXVERTEX
    mov xcx, [xsi].pWork
    lea xbx, [xcx + xax].LANDWORK.Road
    OCall xdi::D3RasterCamera.DrawMesh, xbx, sdRow, pWords, sdCol, pChunk
  .endw

  .if bWater != FALSE
    OCall xsi.DrawWater, xdi
  .endif

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.DrawChunk
; Purpose:    Add the ground of a chunk to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> LANDCHUNK.
; Return:     Nothing.

Method FlightLand.DrawChunk, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pChunk:POINTER
  local dLevel:DWORD, pLevel:POINTER, pVertices:POINTER, pCorners:POINTER, r4Part:REAL4, r4Dist:REAL4, r4From:REAL4, r4To:REAL4
  local dVerts:DWORD, dTris:DWORD, pTex:POINTER

  SetObject xsi
  mov xdi, pCam
  mov xbx, pChunk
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
  mov edx, [xbx].LANDCHUNK.dClass
  lea xax, LandLevels
  xor ecx, ecx
  .while TRUE
    comiss xmm0, [xax + 4*xdx].LANDLEVEL.r4MorphTo
    .break .if CARRY?
    add xax, sizeof LANDLEVEL
    inc ecx
  .endw
  mov dLevel, ecx
  mov pLevel, xax
  m2m r4From, [xax + 4*xdx].LANDLEVEL.r4MorphFrom, ecx
  m2m r4To, [xax + 4*xdx].LANDLEVEL.r4MorphTo, ecx
  m2m dVerts, [xax].LANDLEVEL.dVerts, ecx
  m2m dTris, [xax].LANDLEVEL.dTris, ecx
  imul ecx, [xax].LANDLEVEL.dFirstTri, 6                ;6 = 3 indices of 2 bytes
  mov xdx, [xsi].pWork
  lea xcx, [xdx + xcx].LANDWORK.wLand
  mov pCorners, xcx
  imul ecx, [xax].LANDLEVEL.dFirstVert, sizeof D3TEXVERTEX
  add xcx, [xbx].LANDCHUNK.pVerts
  mov pVertices, xcx

  ;Move the corners slowly to the next level
  .if dLevel < LAND_LEVELS - 1
    invoke MtSmooth, r4Dist, r4From, r4To
    movss r4Part, xmm0
    mov ecx, dLevel
    subss xmm0, [xbx + 4*xcx].LANDCHUNK.r4Morph
    andps xmm0, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(0.012)
    .if !CARRY?
      m2m [xbx + 4*xcx].LANDCHUNK.r4Morph, r4Part, eax
      mov ecx, dVerts
      mov xax, pVertices
      movss xmm2, r4Part
      .while ecx != 0
        movss xmm0, [xax].D3TEXVERTEX.r4G2
        subss xmm0, [xax].D3TEXVERTEX.r4B2
        mulss xmm0, xmm2
        addss xmm0, [xax].D3TEXVERTEX.r4B2
        movss [xax].D3TEXVERTEX.r4Y, xmm0
        add xax, sizeof D3TEXVERTEX
        dec ecx
      .endw
    .endif
  .endif
  mov ecx, [xbx].LANDCHUNK.dTexture
  m2m pTex, [xsi + sizeof(POINTER)*xcx].$Obj(FlightLand).pTextures, xax
  OCall xdi::D3RasterCamera.DrawMesh, pVertices, dVerts, pCorners, dTris, pTex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.DrawWater
; Purpose:    Add the water: a disc that moves with the camera. Flight3D_Light.inc calculates its colors.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method FlightLand.DrawWater, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local Eye:D3Vector, r4Ring:REAL4, r4Sine:REAL4, r4Cosine:REAL4, dRow:DWORD, dCol:DWORD, r4Angle:REAL4

  SetObject xsi
  mov xdi, pCam
  VCopy Eye, [xdi].$Obj(D3RasterCamera).Displacement
  mov xbx, [xsi].pWork
  lea xbx, [xbx].LANDWORK.Water
  mov dRow, 0
  .while dRow <= WATER_RINGS
    fild dRow
    fdiv $CReal4(14.0)                                  ;Number of rings
    fld st(0)
    fmul st(0), st(0)
    fmulp st(1), st(0)
    fmul $CReal4(9800.0)                                ;The rings become wider in the distance, up to 9800 m
    fstp r4Ring
    mov dCol, 0
    .while dCol <= WATER_SIDES
      fild dCol
      fmul $CReal4(0.15707963)                          ;2*pi/40 sides
      fstp r4Angle
      SinCos r4Angle, r4Sine, r4Cosine
      movss xmm0, r4Ring
      mulss xmm0, r4Sine
      addss xmm0, Eye.r4X
      movss [xbx].D3TEXVERTEX.r4X, xmm0
      m2z [xbx].D3TEXVERTEX.r4Y
      movss xmm0, r4Ring
      mulss xmm0, r4Cosine
      addss xmm0, Eye.r4Z
      movss [xbx].D3TEXVERTEX.r4Z, xmm0
      SetMaterial xbx, $CReal4(192.0)                   ;MAT_WATER. The colors and u, v stay 0
      add xbx, sizeof D3TEXVERTEX
      inc dCol
    .endw
    inc dRow
  .endw
  mov xdi, pCam
  mov xbx, [xsi].pWork
  OCall xdi::D3RasterCamera.DrawMesh, addr [xbx].LANDWORK.Water, (WATER_SIDES + 1)*(WATER_RINGS + 1), \
                                      addr [xbx].LANDWORK.wWater, WATER_SIDES*WATER_RINGS*2, \
                                      [xsi].pTextures[TEX_GRASS*sizeof(POINTER)]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. pMemory = NULL or pTreeData = NULL if it failed.

LAND_VERT_BYTES     equ   LAND_CHUNK_VERTS*sizeof(D3TEXVERTEX)
LAND_TREE_BYTES     equ   (TREE_COUNT + 1)*sizeof(LANDTREE)

Method FlightLand.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke FindResource, 0, $OfsCStr("TREES"), RT_RCDATA
  .if xax != 0
    invoke LoadResource, 0, xax
    invoke LockResource, xax
    mov [xsi].pTreeData, xax
  .endif
  invoke VirtualAlloc, NULL, LAND_CHUNKS*LAND_VERT_BYTES + NEAR_CHUNKS*LAND_TREE_BYTES + sizeof(LANDWORK), \
                       MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pMemory, xax
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, OBJ_OUT_OF_MEMORY
    ExitMethod
  .endif
  mov xdi, xax
  lea xbx, [xsi].Chunks
  xor ecx, ecx
  .while ecx < LAND_CHUNKS
    mov [xbx].LANDCHUNK.sdCol, LAND_EMPTY
    mov [xbx].LANDCHUNK.dClass, LAND_FAR
    mov [xbx].LANDCHUNK.pVerts, xdi
    add xdi, LAND_VERT_BYTES
    .if ecx < NEAR_CHUNKS
      mov [xbx].LANDCHUNK.dClass, LAND_NEAR
      mov [xbx].LANDCHUNK.pTrees, xdi
      add xdi, LAND_TREE_BYTES
    .endif
    add xbx, sizeof LANDCHUNK
    inc ecx
  .endw
  mov [xsi].pWork, xdi
  OCall xsi.MakeGrids
  OCall xsi.MakeRoads
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.MakeChunk
; Purpose:    Calculate a chunk.
; Arguments:  Arg1: Column.
;             Arg2: Row.
;             Arg3: LAND_xxx, class.
; Return:     Nothing.

CopyCorner macro Source:req, Target:req                 ;;D3TEXVERTEX = 3 x 16 bytes
  for Item, <0, 16, 32>
    movups xmm0, OWORD ptr [Source + Item]
    movups OWORD ptr [Target + Item], xmm0
  endm
endm

BorderPlace macro Axis_:req, Index:req                  ;;Point of the grid with a border of 20 m
  mov eax, Index
  dec eax
  cvtsi2ss xmm0, eax
  mulss xmm0, $CReal4(20.0)
  addss xmm0, r4&Axis_&0
  movss r4&Axis_, xmm0
endm

Method FlightLand.MakeChunk, uses xbx xdi xsi, sdCol:SDWORD, sdRow:SDWORD, dClass:DWORD
  local pChunk:POINTER, pClass:POINTER, r4X0:REAL4, r4Z0:REAL4, r4X:REAL4, r4Z:REAL4, r4Y:REAL4, dIdx:DWORD, dJ:DWORD
  local Normal:D3Vector, r4Side:REAL4, r4Value:REAL4, r4Lowest:REAL4, r4Highest:REAL4, r4TileX:REAL4, r4TileZ:REAL4, r4Tile:REAL4
  local dLevel:DWORD, pLevel:POINTER, dCells:DWORD, dStride:DWORD, pFirst:POINTER, dPass:DWORD, r4Skirt:REAL4, sdTileX:SDWORD, sdTileZ:SDWORD

  SetObject xsi
  mov xbx, $invoke(LandChunkAt, xsi, sdCol, sdRow, dClass)
  mov pChunk, xax
  m2m [xbx].LANDCHUNK.sdCol, sdCol, eax
  m2m [xbx].LANDCHUNK.sdRow, sdRow, eax
  imul eax, dClass, sizeof LANDCLASS
  lea xdi, LandClasses
  add xdi, xax
  mov pClass, xdi
  for Item, <X, Z>
    if @InStr(1, <Item>, <X>)
      mov eax, sdCol
    else
      mov eax, sdRow
    endif
    cvtsi2ss xmm0, eax
    mulss xmm0, [xdi].LANDCLASS.r4Size
    subss xmm0, r4LdHalf
    movss r4&Item&0, xmm0
    mov ecx, [xdi].LANDCLASS.dShift                     ;Far chunk that contains it
    sar eax, cl
    mov sdTile&Item, eax
    cvtsi2ss xmm0, eax
    mulss xmm0, $CReal4(1280.0)
    subss xmm0, r4LdHalf
    movss r4Tile&Item, xmm0
  endm

  ;Picture: the airfield, woods in the hills and at some other places, fields
  movss xmm0, r4TileX
  addss xmm0, r4LdHalf
  movss r4X, xmm0
  movss xmm0, r4TileZ
  addss xmm0, r4LdHalf
  movss r4Z, xmm0
  invoke FieldNear, r4X, r4Z
  comiss xmm0, r4MtOne
  .if CARRY?                                            ;An airfield is in the middle of this chunk
    mov [xbx].LANDCHUNK.dTexture, TEX_GRASS
    m2m r4Tile, $CReal4(0.05), eax                      ;Repeated every 20 m
  .else
    invoke LandHash, sdTileX, sdTileZ
    shr eax, 8
    xor edx, edx
    mov ecx, 4                                          ;4 pictures of fields
    div ecx
    mov [xbx].LANDCHUNK.dTexture, edx
    invoke MtNoise, r4TileX, r4TileZ, $CReal4(0.00031), 11
    movss r4Value, xmm0
    invoke LandHeight, r4X, r4Z
    mulss xmm0, $CReal4(0.0045)                         ;More woods on the hills
    addss xmm0, r4Value
    comiss xmm0, $CReal4(0.92)
    .if !CARRY?
      mov [xbx].LANDCHUNK.dTexture, TEX_FIELD + 5
    .else
      comiss xmm0, $CReal4(0.76)
      .if !CARRY?
        mov [xbx].LANDCHUNK.dTexture, TEX_FIELD + 4
      .endif
    .endif
    m2m r4Tile, $CReal4(0.00078125), eax                ;1/1280
  .endif

  ;Heights of a near chunk, with a border for the normal vectors
  .if dClass == LAND_NEAR
    mov xdi, [xsi].pWork
    lea xdi, [xdi].LANDWORK.r4Heights
    mov dJ, 0
    .while dJ < LAND_LINE + 2
      mov dIdx, 0
      .while dIdx < LAND_LINE + 2
        BorderPlace X, dIdx
        BorderPlace Z, dJ
        invoke LandHeight, r4X, r4Z
        movss REAL4 ptr [xdi], xmm0
        add xdi, 4
        inc dIdx
      .endw
      inc dJ
    .endw
  .endif

  ;Corners of the finest level
  m2m r4Lowest, $CReal4(1.0e9), eax
  m2m r4Highest, $CReal4(-1.0e9), eax
  mov xdi, [xsi].pWork
  lea xdi, [xdi].LANDWORK.Grid
  mov dJ, 0
  .while dJ < LAND_LINE
    mov dIdx, 0
    .while dIdx < LAND_LINE
      mov xcx, pClass
      cvtsi2ss xmm0, dIdx
      mulss xmm0, [xcx].LANDCLASS.r4Cell
      addss xmm0, r4X0
      movss r4X, xmm0
      movss [xdi].D3TEXVERTEX.r4X, xmm0
      subss xmm0, r4TileX
      mulss xmm0, r4Tile
      movss [xdi].D3TEXVERTEX.r4U, xmm0
      cvtsi2ss xmm0, dJ
      mulss xmm0, [xcx].LANDCLASS.r4Cell
      addss xmm0, r4Z0
      movss r4Z, xmm0
      movss [xdi].D3TEXVERTEX.r4Z, xmm0
      subss xmm0, r4TileZ
      mulss xmm0, r4Tile
      movss [xdi].D3TEXVERTEX.r4V, xmm0

      ;Normal vector: always from points in a distance of 20 m. So both classes have the same light
      m2m Normal.r4Y, $CReal4(40.0), eax                ;2*20 m
      .if dClass == LAND_NEAR
        mov eax, dJ
        inc eax
        imul eax, eax, LAND_LINE + 2
        add eax, dIdx
        inc eax
        mov xbx, [xsi].pWork
        lea xbx, [xbx + 4*xax].LANDWORK.r4Heights
        m2m r4Y, REAL4 ptr [xbx], eax
        movss xmm0, REAL4 ptr [xbx - 4]
        subss xmm0, REAL4 ptr [xbx + 4]
        movss Normal.r4X, xmm0
        movss xmm0, REAL4 ptr [xbx - 4*(LAND_LINE + 2)]
        subss xmm0, REAL4 ptr [xbx + 4*(LAND_LINE + 2)]
        movss Normal.r4Z, xmm0
      .else
        invoke LandHeight, r4X, r4Z
        movss r4Y, xmm0
        for Item, <X, Z>
          movss xmm0, r4&Item
          subss xmm0, $CReal4(20.0)
          movss r4Side, xmm0
          if @InStr(1, <Item>, <X>)
            invoke LandHeight, r4Side, r4Z
          else
            invoke LandHeight, r4X, r4Side
          endif
          movss Normal.r4&Item, xmm0
          movss xmm0, r4&Item
          addss xmm0, $CReal4(20.0)
          movss r4Side, xmm0
          if @InStr(1, <Item>, <X>)
            invoke LandHeight, r4Side, r4Z
          else
            invoke LandHeight, r4X, r4Side
          endif
          movss xmm1, Normal.r4&Item
          subss xmm1, xmm0
          movss Normal.r4&Item, xmm1
        endm
      .endif
      VNormal Normal
      movss xmm0, r4Y
      movss xmm1, xmm0
      minss xmm0, r4Lowest
      maxss xmm1, r4Highest
      movss r4Lowest, xmm0
      movss r4Highest, xmm1
      m2m [xdi].D3TEXVERTEX.r4Y, r4Y, eax
      m2m [xdi].D3TEXVERTEX.r4B2, r4Y, eax              ;Exact height. The light layer 2 is not used
      m2m [xdi].D3TEXVERTEX.r4G2, r4Y, eax              ;Height for the next level
      m2z [xdi].D3TEXVERTEX.r4R2
      SetMaterial xdi, $CReal4(64.0)                    ;MAT_GROUND

      ;Light. Some places are a little darker
      invoke MtNoise, r4X, r4Z, $CReal4(0.0021), 12
      mulss xmm0, $CReal4(0.22)
      addss xmm0, $CReal4(0.88)
      mulss xmm0, r4LdFull
      movss r4Value, xmm0
      lea xbx, LandTheme
      VDot Normal, [xbx].LANDTHEME.Sun
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      movss xmm2, xmm0
      for Item, <r4Blue, r4Green, r4Red>
        movss xmm0, [xbx].LANDTHEME.SunLight.Item
        mulss xmm0, xmm2
        addss xmm0, [xbx].LANDTHEME.Ambient.Item
        mulss xmm0, r4Value
        movss [xdi + D3TEXVERTEX.r4B1 + LANDCOLOR.Item], xmm0
      endm
      add xdi, sizeof D3TEXVERTEX
      inc dIdx
    .endw
    inc dJ
  .endw

  ;Levels
  mov xdi, pChunk
  mov xdi, [xdi].LANDCHUNK.pVerts
  mov dLevel, 0
  .while dLevel < LAND_LEVELS
    mov eax, dLevel
    mov xcx, pChunk
    m2z [xcx + 4*xax].LANDCHUNK.r4Morph
    imul eax, eax, sizeof LANDLEVEL
    lea xcx, LandLevels
    add xax, xcx
    mov pLevel, xax
    mov pFirst, xdi
    m2m dCells, [xax].LANDLEVEL.dCells, ecx
    m2m dStride, [xax].LANDLEVEL.dStride, ecx
    mov ecx, dClass
    m2m r4Skirt, [xax + 4*xcx].LANDLEVEL.r4Skirt, edx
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
        imul eax, eax, sizeof D3TEXVERTEX
        mov xbx, [xsi].pWork
        lea xbx, [xbx + xax].LANDWORK.Grid
        CopyCorner xbx, xdi
        ;Height in the next level: middle of an edge. The diagonal goes from A to C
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
            imul ecx, ecx, sizeof D3TEXVERTEX
            movss xmm0, [xbx + xcx].D3TEXVERTEX.r4B2
            neg xcx
            addss xmm0, [xbx + xcx].D3TEXVERTEX.r4B2
            mulss xmm0, r4MtHalf
            movss [xdi].D3TEXVERTEX.r4G2, xmm0
          .endif
        .endif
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
        mov ecx, dCells
        inc ecx                                         ;Corners of a line
        .if dPass == 1
          imul eax, ecx
          add eax, dCells
        .elseif dPass == 2
          imul ecx, dCells
          add eax, ecx
        .elseif dPass == 3
          imul eax, ecx
        .endif
        imul eax, eax, sizeof D3TEXVERTEX
        mov xbx, pFirst
        add xbx, xax
        CopyCorner xbx, xdi
        for Item, <r4Y, r4B2, r4G2>
          movss xmm0, [xdi].D3TEXVERTEX.Item
          subss xmm0, r4Skirt
          movss [xdi].D3TEXVERTEX.Item, xmm0
        endm
        add xdi, sizeof D3TEXVERTEX
        inc dIdx
      .endw
      inc dPass
    .endw
    inc dLevel
  .endw

  ;Sphere
  mov xbx, pChunk
  mov xcx, pClass
  movss xmm2, [xcx].LANDCLASS.r4Size
  mulss xmm2, r4MtHalf
  movss xmm0, r4X0
  addss xmm0, xmm2
  movss [xbx].LANDCHUNK.Middle.r4X, xmm0
  movss xmm0, r4Z0
  addss xmm0, xmm2
  movss [xbx].LANDCHUNK.Middle.r4Z, xmm0
  movss xmm0, r4Lowest
  movss [xbx].LANDCHUNK.r4Lowest, xmm0
  addss xmm0, r4Highest
  mulss xmm0, r4MtHalf
  movss [xbx].LANDCHUNK.Middle.r4Y, xmm0
  movss xmm1, r4Highest
  subss xmm1, xmm0
  addss xmm1, $CReal4(15.0)                             ;Trees and houses are higher than the ground [m]
  mulss xmm1, xmm1
  mulss xmm2, xmm2
  addss xmm2, xmm2
  addss xmm1, xmm2
  sqrtss xmm1, xmm1
  movss [xbx].LANDCHUNK.r4Radius, xmm1

  .if dClass == LAND_FAR
    OCall xsi.MakeProps, xbx
  .else
    OCall xsi.MakeTrees, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.MakeGrids
; Purpose:    Create the triangles of the ground and the water.
; Arguments:  None.
; Return:     Nothing.

GridCells macro Cols:req, Rows:req                      ;;xdi -> WORDs. A B C, A C D: clockwise from above
  mov dRow, 0
  .while TRUE
    mov eax, dRow
    .break .if eax >= Rows
    mov dCol, 0
    .while TRUE
      mov eax, dCol
      .break .if eax >= Cols
      mov ecx, Cols
      inc ecx
      imul ecx, dRow
      add eax, ecx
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

PutCorner macro Corner:req                              ;;xdi -> WORDs
  mov eax, Corner
  mov WORD ptr [xdi], ax
  add xdi, 2
endm

Method FlightLand.MakeGrids, uses xbx xdi xsi
  local dRow:DWORD, dCol:DWORD, dCells:DWORD, dPass:DWORD, dA:DWORD, dBb:DWORD, dCc:DWORD, dDd:DWORD
  local dLine:DWORD, dBase:DWORD

  SetObject xsi
  mov xbx, [xsi].pWork
  lea xdi, [xbx].LANDWORK.wLand
  mov dCells, LAND_CELLS
  .while dCells >= LAND_CELLS/4                         ;3 levels
    GridCells dCells, dCells
    ;Skirts, seen from outside
    mov eax, dCells
    inc eax
    mov dLine, eax
    mov dPass, 0
    .while dPass < 4
      mov dCol, 0
      .while TRUE
        mov eax, dCol
        .break .if eax >= dCells
        mov ecx, dPass
        .if ecx == 0
          mov edx, 1
        .elseif ecx == 1
          imul eax, dLine
          add eax, dCells
          mov edx, dLine
        .elseif ecx == 2
          mov edx, dCells
          imul edx, dLine
          add eax, edx
          mov edx, 1
        .else
          imul eax, dLine
          mov edx, dLine
        .endif
        mov dA, eax                                     ;Upper corners
        add eax, edx
        mov dBb, eax
        mov eax, dLine
        imul eax, dLine
        imul ecx, dLine
        add eax, ecx
        add eax, dCol
        mov dCc, eax                                    ;Lower corners
        inc eax
        mov dDd, eax
        .if dPass < 2
          for Item, <dA, dBb, dDd, dA, dDd, dCc>
            PutCorner Item
          endm
        .else
          for Item, <dBb, dA, dCc, dBb, dCc, dDd>
            PutCorner Item
          endm
        .endif
        inc dCol
      .endw
      inc dPass
    .endw
    shr dCells, 1
  .endw

  ;Water: columns to the right, rows to the outside
  lea xdi, [xbx].LANDWORK.wWater
  GridCells WATER_SIDES, WATER_RINGS

  ;Paved ground: 4 corners per cell
  lea xdi, [xbx].LANDWORK.wRoad
  mov dBase, 0
  .while dBase < ROAD_VERTS
    for Item, <0, 1, 2, 0, 2, 3>
      mov eax, dBase
      add eax, Item
      mov WORD ptr [xdi], ax
      add xdi, 2
    endm
    add dBase, 4
  .endw

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.MakeProps
; Purpose:    Place the buildings of a far chunk: a farm or a village.
; Arguments:  Arg1: -> LANDCHUNK.
; Return:     Nothing.

.const
;dx, dz [m], direction [rad], MODEL_xxx
VillagePlan     REAL4     0.0, 0.0, 0.3
                DWORD     MODEL_CHURCH
                REAL4     -46.0, 18.0, 1.7
                DWORD     MODEL_HOUSE
                REAL4     40.0, 26.0, 1.2
                DWORD     MODEL_HOUSE
                REAL4     -30.0, -44.0, 0.2
                DWORD     MODEL_HOUSE
                REAL4     28.0, -38.0, 2.9
                DWORD     MODEL_HOUSE
                REAL4     66.0, -14.0, 1.5
                DWORD     MODEL_HOUSE
                REAL4     -8.0, 62.0, 0.1
                DWORD     MODEL_HOUSE
FarmPlan        REAL4     0.0, 0.0, 0.5
                DWORD     MODEL_BARN
                REAL4     -22.0, 24.0, 2.1
                DWORD     MODEL_HOUSE

.code
Method FlightLand.MakeProps, uses xbx xdi xsi, pChunk:POINTER
  local dSeed:DWORD, r4X:REAL4, r4Z:REAL4, r4Turn:REAL4, dCount:DWORD, r4Sine:REAL4, r4Cosine:REAL4, r4Half:REAL4

  mov xbx, pChunk                                       ;xsi -> LANDPROP, the object is not needed
  mov [xbx].LANDCHUNK.dPropCount, 0
  .if [xbx].LANDCHUNK.dTexture > TEX_FIELD + 4          ;Not in the woods and not on the airfield
    ExitMethod
  .endif
  mov dSeed, $32($invoke(LandHash, [xbx].LANDCHUNK.sdCol, [xbx].LANDCHUNK.sdRow))
  invoke MtRandom, addr dSeed, $CReal4(-300.0), $CReal4(300.0) ;Near the middle of the chunk [m]
  addss xmm0, [xbx].LANDCHUNK.Middle.r4X
  movss r4X, xmm0
  invoke MtRandom, addr dSeed, $CReal4(-300.0), $CReal4(300.0)
  addss xmm0, [xbx].LANDCHUNK.Middle.r4Z
  movss r4Z, xmm0
  invoke MtRandom, addr dSeed, $CReal4(0.0), $CReal4(6.28) ;Any direction, 2*pi
  movss r4Turn, xmm0
  SinCos r4Turn, r4Sine, r4Cosine
  invoke MtRandom, addr dSeed, $CReal4(0.0), $CReal4(3.0)
  comiss xmm0, r4MtOne
  .if CARRY?                                            ;Every third one is a village
    mov dCount, 7
    lea xdi, VillagePlan
  .else
    mov dCount, 2
    lea xdi, FarmPlan
  .endif
  .while dCount != 0
    imul eax, [xbx].LANDCHUNK.dPropCount, sizeof LANDPROP
    lea xsi, [xbx + xax].LANDCHUNK.Props
    movss xmm0, REAL4 ptr [xdi]                         ;Turned around the middle
    mulss xmm0, r4Cosine
    movss xmm1, REAL4 ptr [xdi + 4]
    mulss xmm1, r4Sine
    addss xmm0, xmm1
    addss xmm0, r4X
    movss [xsi].LANDPROP.Pos.r4X, xmm0
    movss xmm0, REAL4 ptr [xdi + 4]
    mulss xmm0, r4Cosine
    movss xmm1, REAL4 ptr [xdi]
    mulss xmm1, r4Sine
    subss xmm0, xmm1
    addss xmm0, r4Z
    movss [xsi].LANDPROP.Pos.r4Z, xmm0
    invoke FieldNear, [xsi].LANDPROP.Pos.r4X, [xsi].LANDPROP.Pos.r4Z
    movss r4Half, xmm0
    invoke FieldLocal, xax, [xsi].LANDPROP.Pos.r4X, [xsi].LANDPROP.Pos.r4Z
    andps xmm0, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(120.0)                         ;[m]
    .if CARRY?
      movss xmm0, r4Half
      comiss xmm0, $CReal4(4.0e6)                       ;2 km from the middle
      .if CARRY?
        mov dCount, 0                                   ;Planes land here: no houses
        .break
      .endif
    .endif
    invoke LandHeight, [xsi].LANDPROP.Pos.r4X, [xsi].LANDPROP.Pos.r4Z
    comiss xmm0, $CReal4(3.0)                           ;Not in the water [m]
    .if !CARRY?
      subss xmm0, $CReal4(0.4)                          ;No gap below the house on a slope
      movss [xsi].LANDPROP.Pos.r4Y, xmm0
      movss xmm0, REAL4 ptr [xdi + 8]
      addss xmm0, r4Turn
      movss [xsi].LANDPROP.r4Yaw, xmm0
      m2m [xsi].LANDPROP.dModel, DWORD ptr [xdi + 12], eax
      inc [xbx].LANDCHUNK.dPropCount
    .endif
    add xdi, 16                                         ;Size of a line of the plan
    dec dCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.MakeRoads
; Purpose:    Create runway, taxiways and apron.
; Arguments:  None.
; Return:     Nothing.

.const
;First x, z, last x, z [m], cells in x and z, texture, repetitions per meter in x and z,
;brightness (256 = unchanged). x = side, z = along of the airfield
ROADPLAN struc
  r4X0          REAL4     ?
  r4Z0          REAL4     ?
  r4X1          REAL4     ?
  r4Z1          REAL4     ?
  dCellsX       DWORD     ?
  dCellsZ       DWORD     ?
  dTexture      DWORD     ?
  r4PerX        REAL4     ?
  r4PerZ        REAL4     ?
  r4Light       REAL4     ?
ROADPLAN ends

RoadPlans       ROADPLAN  {-15.0, -600.0, 15.0, -540.0, 1, 4, TEX_RUN36, 0.0333333, 0.0166667, 286.0}
                ROADPLAN  {-15.0, -540.0, 15.0, 540.0, 1, 54, TEX_RUNWAY, 0.0333333, 0.0166667, 286.0}
                ROADPLAN  {-15.0, 540.0, 15.0, 600.0, 1, 4, TEX_RUN18, -0.0333333, -0.0166667, 286.0}
                ROADPLAN  {90.0, -600.0, 102.0, 600.0, 1, 60, TEX_ASPHALT, 0.0625, 0.0625, 286.0}      ;Taxiway
                ROADPLAN  {15.0, -600.0, 90.0, -588.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {15.0, -6.0, 90.0, 6.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {15.0, 588.0, 90.0, 600.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {102.0, -90.0, 182.0, 110.0, 4, 10, TEX_ASPHALT, 0.0625, 0.0625, 286.0}      ;Apron
                ROADPLAN  {-15.0, -600.0, 15.0, -540.0, 1, 4, TEX_RUN05, 0.0333333, 0.0166667, 286.0}
                ROADPLAN  {-15.0, -540.0, 15.0, 540.0, 1, 54, TEX_RUNWAY, 0.0333333, 0.0166667, 286.0}
                ROADPLAN  {-15.0, 540.0, 15.0, 600.0, 1, 4, TEX_RUN23, -0.0333333, -0.0166667, 286.0}
                ROADPLAN  {90.0, -600.0, 102.0, 600.0, 1, 60, TEX_ASPHALT, 0.0625, 0.0625, 286.0}      ;Taxiway
                ROADPLAN  {15.0, -600.0, 90.0, -588.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {15.0, -6.0, 90.0, 6.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {15.0, 588.0, 90.0, 600.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {102.0, -90.0, 182.0, 110.0, 4, 10, TEX_ASPHALT, 0.0625, 0.0625, 286.0}      ;Apron
                ROADPLAN  {-15.0, -600.0, 15.0, -540.0, 1, 4, TEX_RUN09, 0.0333333, 0.0166667, 286.0}
                ROADPLAN  {-15.0, -540.0, 15.0, 540.0, 1, 54, TEX_RUNWAY, 0.0333333, 0.0166667, 286.0}
                ROADPLAN  {-15.0, 540.0, 15.0, 600.0, 1, 4, TEX_RUN27, -0.0333333, -0.0166667, 286.0}
                ROADPLAN  {90.0, -600.0, 102.0, 600.0, 1, 60, TEX_ASPHALT, 0.0625, 0.0625, 286.0}      ;Taxiway
                ROADPLAN  {15.0, -600.0, 90.0, -588.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {15.0, -6.0, 90.0, 6.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {15.0, 588.0, 90.0, 600.0, 5, 1, TEX_ASPHALT, 0.0625, 0.0625, 286.0}
                ROADPLAN  {102.0, -90.0, 182.0, 110.0, 4, 10, TEX_ASPHALT, 0.0625, 0.0625, 286.0}      ;Apron
                ROADPLAN  {-14.0, -270.0, 14.0, 270.0, 2, 27, TEX_GRASS, 0.09, 0.09, 372.0}    ;Short grass
                ROADPLAN  {-14.0, -271.5, 14.0, -270.0, 7, 1, TEX_ASPHALT, 0.0625, 0.0625, 640.0}      ;White lines at both ends
                ROADPLAN  {-14.0, 270.0, 14.0, 271.5, 7, 1, TEX_ASPHALT, 0.0625, 0.0625, 640.0}

.code
RoadCorner macro Column:req, Row:req                    ;;xdi -> D3TEXVERTEX, xbx -> ROADPLAN
  for Item, <X, Z>
    ifidn <Item>, <X>
      cvtsi2ss xmm0, dCol
      if Column
        addss xmm0, r4MtOne
      endif
      mulss xmm0, r4StepX
    else
      cvtsi2ss xmm0, dRow
      if Row
        addss xmm0, r4MtOne
      endif
      mulss xmm0, r4StepZ
    endif
    movss xmm1, xmm0
    addss xmm0, [xbx].ROADPLAN.r4&Item&0
    movss [xdi].D3TEXVERTEX.r4&Item, xmm0
    mulss xmm1, [xbx].ROADPLAN.r4Per&Item
    ifidn <Item>, <X>
      movss [xdi].D3TEXVERTEX.r4U, xmm1
    else
      xorps xmm1, OWORD ptr Mt16Sign                    ;;The first row of the picture is the far end
      movss [xdi].D3TEXVERTEX.r4V, xmm1
    endif
  endm
  for Item, <r4B1, r4G1, r4R1>
    m2m [xdi].D3TEXVERTEX.Item, [xbx].ROADPLAN.r4Light, eax
  endm
  invoke FieldPlace, pField, [xdi].D3TEXVERTEX.r4X, [xdi].D3TEXVERTEX.r4Z
  movss [xdi].D3TEXVERTEX.r4X, xmm0
  movss [xdi].D3TEXVERTEX.r4Z, xmm1
  mov xcx, pField
  movss xmm0, [xcx].AIRFIELD.Pos.r4Y
  addss xmm0, $CReal4(0.05)                             ;;Above the grass
  movss [xdi].D3TEXVERTEX.r4Y, xmm0
  SetMaterial xdi, $CReal4(64.0)                        ;;MAT_GROUND
  add xdi, sizeof D3TEXVERTEX
endm

Method FlightLand.MakeRoads, uses xbx xdi xsi
  local dRow:DWORD, dCol:DWORD, r4StepX:REAL4, r4StepZ:REAL4, dLeft:DWORD, pField:POINTER, dField:DWORD

  SetObject xsi
  mov xdi, [xsi].pWork
  lea xdi, [xdi].LANDWORK.Road
  lea xbx, RoadPlans
  lea xax, Airfields
  mov pField, xax
  mov dField, AIRFIELD_COUNT
  .while dField != 0
    mov xax, pField
    m2m dLeft, [xax].AIRFIELD.dRoadCount, edx
    .while dLeft != 0
      imul eax, [xsi].dRoadParts, sizeof ROADPART
      lea xcx, [xsi + xax].$Obj(FlightLand).RoadParts
      inc [xsi].dRoadParts
      m2m [xcx].ROADPART.dTexture, [xbx].ROADPLAN.dTexture, eax
      m2m [xcx].ROADPART.pField, pField, xax
      m2m [xcx].ROADPART.dFirstVert, [xsi].dRoadVerts, eax
      mov eax, [xbx].ROADPLAN.dCellsX
      imul eax, [xbx].ROADPLAN.dCellsZ
      mov [xcx].ROADPART.dCells, eax
      shl eax, 2
      add [xsi].dRoadVerts, eax
      for Item, <X, Z>
        movss xmm0, [xbx].ROADPLAN.r4&Item&1
        subss xmm0, [xbx].ROADPLAN.r4&Item&0
        cvtsi2ss xmm1, [xbx].ROADPLAN.dCells&Item
        divss xmm0, xmm1
        movss r4Step&Item, xmm0
      endm
      mov dRow, 0
      .while TRUE
        mov eax, dRow
        .break .if eax >= [xbx].ROADPLAN.dCellsZ
        mov dCol, 0
        .while TRUE
          mov eax, dCol
          .break .if eax >= [xbx].ROADPLAN.dCellsX
          RoadCorner 0, 0
          RoadCorner 0, 1
          RoadCorner 1, 1
          RoadCorner 1, 0
          inc dCol
        .endw
        inc dRow
      .endw
      add xbx, sizeof ROADPLAN
      dec dLeft
    .endw
    add pField, sizeof AIRFIELD
    dec dField
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.MakeTrees
; Purpose:    Place the trees of a near chunk. The far chunk around it must exist.
; Arguments:  Arg1: -> LANDCHUNK.
; Return:     Nothing.

Method FlightLand.MakeTrees, uses xbx xdi xsi, pChunk:POINTER
  local pPlace:POINTER, dLeft:DWORD, r4X:REAL4, r4Y:REAL4, r4Z:REAL4, dSeed:DWORD
  local pFar:POINTER, pTint:POINTER, r4Value:REAL4, sdTileX:SDWORD, sdTileZ:SDWORD

  SetObject xsi
  mov xbx, pChunk
  mov [xbx].LANDCHUNK.dTrees, 0
  .if [xbx].LANDCHUNK.dTexture >= TEX_GRASS
    ExitMethod
  .endif
  mov dSeed, $32($invoke(LandHash, [xbx].LANDCHUNK.sdCol, [xbx].LANDCHUNK.sdRow))
  mov eax, [xbx].LANDCHUNK.sdCol
  mov ecx, [xbx].LANDCHUNK.sdRow
  sar eax, 2                                            ;4 near chunks per far chunk
  sar ecx, 2
  mov sdTileX, eax
  mov sdTileZ, ecx
  mov pFar, $invoke(LandChunkAt, xsi, sdTileX, sdTileZ, LAND_FAR)
  mov eax, [xbx].LANDCHUNK.sdRow
  and eax, 3
  shl eax, 2
  mov ecx, [xbx].LANDCHUNK.sdCol
  and ecx, 3
  add eax, ecx
  mov ecx, [xbx].LANDCHUNK.dTexture
  shl ecx, 4                                            ;16 squares per picture
  add eax, ecx
  imul eax, eax, TREE_BYTES
  add xax, [xsi].pTreeData
  mov pPlace, xax
  movzx ecx, BYTE ptr [xax]
  mov dLeft, ecx
  mov xdi, [xbx].LANDCHUNK.pTrees
  .while dLeft != 0
    add pPlace, 3
    mov xcx, pPlace
    movzx eax, BYTE ptr [xcx]
    cvtsi2ss xmm0, eax
    mulss xmm0, $CReal4(1.25)                           ;320/256 m
    movzx eax, BYTE ptr [xcx + 1]
    cvtsi2ss xmm1, eax
    mulss xmm1, $CReal4(1.25)
    addss xmm0, [xbx].LANDCHUNK.Middle.r4X
    subss xmm0, $CReal4(160.0)                          ;Half of a near chunk
    movss r4X, xmm0
    addss xmm1, [xbx].LANDCHUNK.Middle.r4Z
    subss xmm1, $CReal4(160.0)
    movss r4Z, xmm1
    invoke LandGround, xsi, r4X, r4Z
    movss r4Y, xmm0

    ;Not where planes land, not in the water and not in a house
    invoke FieldNear, r4X, r4Z
    movss r4Value, xmm0                                 ;Square of the distance
    invoke FieldLocal, xax, r4X, r4Z
    andps xmm0, OWORD ptr Mt16Abs
    xor ecx, ecx
    comiss xmm0, $CReal4(50.0)                          ;[m]
    .if CARRY?
      movss xmm0, r4Value
      comiss xmm0, $CReal4(1.44e6)                      ;1.2 km from the middle
      .if CARRY?
        inc ecx
      .endif
    .endif
    xor ecx, 1
    movss xmm0, r4Y
    comiss xmm0, r4MtOne
    .if CARRY?
      xor ecx, ecx
    .endif
    .if ecx != 0
      mov xdx, pFar
      mov eax, [xdx].LANDCHUNK.dPropCount
      lea xdx, [xdx].LANDCHUNK.Props
      .while eax != 0
        movss xmm0, [xdx].LANDPROP.Pos.r4X
        subss xmm0, r4X
        mulss xmm0, xmm0
        movss xmm1, [xdx].LANDPROP.Pos.r4Z
        subss xmm1, r4Z
        mulss xmm1, xmm1
        addss xmm0, xmm1
        comiss xmm0, $CReal4(420.0)                     ;20 m
        .if CARRY?
          xor ecx, ecx
        .endif
        add xdx, sizeof LANDPROP
        dec eax
      .endw
    .endif
    .if ecx != 0
      m2m [xdi].LANDTREE.Pos.r4X, r4X, eax
      m2m [xdi].LANDTREE.Pos.r4Z, r4Z, eax
      invoke MtRandom, addr dSeed, r4MtMinusOne, r4MtOne
      mov xcx, pPlace
      movzx edx, BYTE ptr [xcx + 2]
      .if edx == 0                                      ;Single tree
        mulss xmm0, $CReal4(1.4)
        addss xmm0, $CReal4(5.6)
        movss xmm1, $CReal4(0.3)                        ;Foot in the ground, slopes [m]
        mov eax, dSeed
        shr eax, 16
        xor edx, edx
        mov ecx, 3                                      ;3 shapes
        div ecx
      .elseif edx == 3                                  ;Bush
        mulss xmm0, $CReal4(0.5)
        addss xmm0, $CReal4(2.4)
        movss xmm1, $CReal4(0.5)
        mov edx, 4
      .else                                             ;Group of trees in the woods
        mulss xmm0, $CReal4(1.6)
        addss xmm0, $CReal4(10.4)
        movss xmm1, $CReal4(2.0)
        .if edx == 1
          mov edx, dSeed
          shr edx, 16
          and edx, 1
          add edx, 5                                    ;Leaf trees: 5 or 6
        .else
          mov edx, 7                                    ;Fir trees
        .endif
      .endif
      movss [xdi].LANDTREE.r4Size, xmm0
      mov [xdi].LANDTREE.dShape, edx
      movss xmm0, r4Y
      subss xmm0, xmm1
      movss [xdi].LANDTREE.Pos.r4Y, xmm0
      ;Color: each tree is a little different
      imul edx, edx, 12                                 ;3 x REAL4
      lea xcx, TreeTints
      add xcx, xdx
      mov pTint, xcx
      invoke MtRandom, addr dSeed, $CReal4(0.84), $CReal4(1.16)
      movss r4Value, xmm0
      invoke MtRandom, addr dSeed, $CReal4(-9.0), $CReal4(12.0) ;More yellow
      mov xcx, pTint
      addss xmm0, REAL4 ptr [xcx + 8]
      mulss xmm0, r4Value
      movss [xdi].LANDTREE.r4Red, xmm0
      movss xmm0, REAL4 ptr [xcx + 4]
      mulss xmm0, r4Value
      movss [xdi].LANDTREE.r4Green, xmm0
      movss xmm0, REAL4 ptr [xcx]
      mulss xmm0, r4Value
      movss [xdi].LANDTREE.r4Blue, xmm0
      add xdi, sizeof LANDTREE
      inc [xbx].LANDCHUNK.dTrees
    .endif
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLand.Prepare
; Purpose:    Calculate missing chunks around the camera.
; Arguments:  Arg1: x of the camera.
;             Arg2: z.
;             Arg3: Largest number of chunks for this picture.
; Return:     Nothing. dMissing = TRUE if there are more.

Method FlightLand.Prepare, uses xbx xdi xsi, r4X:REAL4, r4Z:REAL4, dCount:DWORD
  local sdX:SDWORD, sdZ:SDWORD, dClass:DWORD, sdFirstX:SDWORD, sdFirstZ:SDWORD, dRing:DWORD, dLeftX:DWORD, dLeftZ:DWORD, sdCol:SDWORD, sdRow:SDWORD

  SetObject xsi
  mov [xsi].dMissing, FALSE
  for Item, <X, Z>
    movss xmm0, r4&Item
    addss xmm0, r4LdHalf
    mulss xmm0, $CReal4(0.00078125)                     ;1/1280
    LandFloor
    mov sd&Item, eax
  endm
  mov dClass, LAND_FAR                                  ;The trees of the near chunks need the far ones
  .while TRUE
    for Item, <X, Z>
      mov eax, sd&Item
      .if dClass == LAND_FAR
        sub eax, FAR_RING/2
      .else
        dec eax
        shl eax, 2                                      ;4 near chunks per far chunk
      .endif
      mov sdFirst&Item, eax
    endm
    mov dRing, FAR_RING
    .if dClass == LAND_NEAR
      mov dRing, NEAR_RING
    .endif
    m2m sdRow, sdFirstZ, eax
    m2m dLeftZ, dRing, eax
    .while dLeftZ != 0
      m2m sdCol, sdFirstX, eax
      m2m dLeftX, dRing, eax
      .while dLeftX != 0
        invoke LandChunkAt, xsi, sdCol, sdRow, dClass
        mov ecx, sdCol
        mov edx, sdRow
        .if ecx != [xax].LANDCHUNK.sdCol || edx != [xax].LANDCHUNK.sdRow
          .if dCount == 0
            mov [xsi].dMissing, TRUE
            ExitMethod
          .endif
          OCall xsi.MakeChunk, sdCol, sdRow, dClass
          dec dCount
        .endif
        inc sdCol
        dec dLeftX
      .endw
      inc sdRow
      dec dLeftZ
    .endw
    .break .if dClass == LAND_NEAR
    mov dClass, LAND_NEAR
  .endw
MethodEnd
