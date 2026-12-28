; ==================================================================================================
; Title:      Maze3D_Crystal.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    Transparent crystals for ObjAsm Maze3D.
; Notes:      Version 1.0.0, December 2026
;               - First release.
;             - A crystal is a group of gems. The camera can not draw transparent things, so the gems are
;               mixed into the finished picture: for each pixel the ray of sight is cut with the 18
;               planes of the gem. The way through the gem gives the color, the two surfaces bend the
;               ray and reflect the lamps.
;             - The normal vectors are mixed near an edge. So the edges are smooth and barely seen.
;             - Must be included after SceneGlow.inc and Maze3D_Models.inc. Call CrystalAdd for each
;               crystal, then CrystalDraw once.
; ==================================================================================================


GEM_PLANES          equ   18                            ;3 x 6: lower point, sides, upper point
GEM_GROUPS          equ   5                             ;Groups of 4 planes, 2 planes are not used
GEM_MAX             equ   128                           ;Gems in one picture

CRYSTALGEM struc
  pGem          POINTER   ?                             ;-> MAZESHAPE
  Middle        D3Vector  {}                            ;Seen from the camera
  r4Turn        REAL4     ?
  bDrawn        DWORD     ?
  Shine         SCENESHINE {}
CRYSTALGEM ends

;Values of a gem for all threads
GEMWORK struc
  NX            REAL4     4*GEM_GROUPS dup(?)           ;Normal vectors of the planes, seen from the camera
  NY            REAL4     4*GEM_GROUPS dup(?)
  NZ            REAL4     4*GEM_GROUPS dup(?)
  Dist          REAL4     4*GEM_GROUPS dup(?)           ;Normal vector * place on the plane
  r4Focal       REAL4     ?                             ;Pixels per cell at the distance 1
  r4Pixel       REAL4     ?                             ;1/r4Focal
  r4MidX        REAL4     ?                             ;Middle of the picture
  r4MidY        REAL4     ?
  sdX0          SDWORD    ?                             ;Part of the picture with the gem
  sdY0          SDWORD    ?
  sdX1          SDWORD    ?
  sdY1          SDWORD    ?
  sdBX0         SDWORD    ?                             ;Copied part of the picture
  sdBY0         SDWORD    ?
  sdBX1         SDWORD    ?
  sdBY1         SDWORD    ?
  dCopyRow      DWORD     ?                             ;Bytes from row to row
  dRowBytes     DWORD     ?
  pPixels       POINTER   ?
  pDepths       POINTER   ?                             ;1/z
  Sun           D3Vector  {}                            ;Directions seen from the camera
  Up            D3Vector  {}
  Tone          SCENECOLOR {}
  Absorb        SCENECOLOR {}                           ;[1/cell]
  Glow          SCENECOLOR {}                           ;Light from the inside
  Lamp          SCENECOLOR {}
  Around        SCENECOLOR {}
GEMWORK ends

.const
;                          Part                X0        Y0        Z0        X1        Y1        Z1    Top   Color             Shape Flags  Edge    Tilt x, z
CrystalShapes   MAZESHAPE {PART_CRYSTAL,     -0.0620,  -0.1300,  -0.0620,   0.0620,   0.1400,   0.0620, 1.00, $RGB(255,176, 58), 0,    0,     0.0000,   0.0,   6.0}
                MAZESHAPE {PART_CRYSTAL,      0.0120,  -0.1350,  -0.0300,   0.0860,   0.0450,   0.0440, 1.00, $RGB(255,196, 88), 0,    0,     0.0000,   0.0, -26.0}
                MAZESHAPE {PART_CRYSTAL,     -0.0900,  -0.1300,  -0.0200,  -0.0220,   0.0200,   0.0480, 1.00, $RGB(250,158, 48), 0,    0,     0.0000,   0.0,  28.0}
                MAZESHAPE {PART_CRYSTAL,     -0.0260,  -0.1300,  -0.0860,   0.0360,   0.0100,  -0.0240, 1.00, $RGB(255,188, 76), 0,    0,     0.0000, -26.0,   0.0}
CrystalShapeCount   equ   ($ - offset CrystalShapes)/sizeof MAZESHAPE

;Planes of a gem with the half sizes 1: factor of x and z, y, distance
GemRings        REAL4     1.1547005, -2.0, 2.0          ;Point at y = -1, sides from y = -0.5. 1.1547 = 1/cos(30)
                REAL4     1.1547005, 0.0, 1.0           ;Sides
                REAL4     1.1547005, 1.6666667, 1.6666667 ;Sides until y = 0.4, point at y = 1
dGemSides       DWORD     3                             ;Half of the 6 sides, for the angle pi
Cr16One         REAL4     4 dup(1.0)
Cr16Far         REAL4     4 dup(1.0e6)
Cr16Near        REAL4     4 dup(0.06)                   ;Nearest visible place [cells]
Cr16Soft        REAL4     4 dup(150.0)                  ;1/width of the soft edges [1/cell]

.data?
CrystalGems     CRYSTALGEM GEM_MAX dup({})
dCrystalGems    DWORD     ?
pCrystalCopy    POINTER   ?                             ;Copy of the picture behind the gem
dCrystalSize    DWORD     ?                             ;Its size [bytes]

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  CrystalDone
; Purpose:    Release the memory.
; Arguments:  None.
; Return:     Nothing.

CrystalDone proc
  .if pCrystalCopy != NULL
    invoke VirtualFree, pCrystalCopy, 0, MEM_RELEASE
    mov pCrystalCopy, NULL
    mov dCrystalSize, 0
  .endif
  ret
CrystalDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CrystalAdd
; Purpose:    Store the gems of a crystal for CrystalDraw.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3Vector, middle of the crystal.
;             Arg3: Angle around the vertical axis.
;             Arg4: -> SCENESHINE, light at this place.
; Return:     Nothing.

CrystalAdd proc uses xbx xdi xsi, pCam:POINTER, pPlace:POINTER, r4Turn:REAL4, pShine:POINTER
  local r4Sin:REAL4, r4Cos:REAL4, Middle:D3Vector, Point:D3Vector, dLeft:DWORD

  fld r4Turn
  fsincos
  fstp r4Cos
  fstp r4Sin
  lea xsi, CrystalShapes
  mov dLeft, CrystalShapeCount
  .while dLeft != 0 && dCrystalGems < GEM_MAX
    for Item, <X, Y, Z>
      movss xmm0, [xsi].MAZESHAPE.r4&Item&0
      addss xmm0, [xsi].MAZESHAPE.r4&Item&1
      mulss xmm0, r4SlHalf
      movss Middle.r4&Item, xmm0
    endm
    ;Turn around y and move
    mov xbx, pPlace
    movss xmm0, Middle.r4X
    mulss xmm0, r4Cos
    movss xmm1, Middle.r4Z
    mulss xmm1, r4Sin
    addss xmm0, xmm1
    addss xmm0, [xbx].D3Vector.r4X
    movss Point.r4X, xmm0
    movss xmm0, Middle.r4Y
    addss xmm0, [xbx].D3Vector.r4Y
    movss Point.r4Y, xmm0
    movss xmm0, Middle.r4Z
    mulss xmm0, r4Cos
    movss xmm1, Middle.r4X
    mulss xmm1, r4Sin
    subss xmm0, xmm1
    addss xmm0, [xbx].D3Vector.r4Z
    movss Point.r4Z, xmm0
    mov xbx, pCam
    SlSub Middle, Point, [xbx].$Obj(D3RasterCamera).Displacement
    imul eax, dCrystalGems, sizeof CRYSTALGEM
    lea xdi, CrystalGems
    add xdi, xax
    for Item, <X, Y, Z>
      SlDot Middle, [xbx].$Obj(D3RasterCamera).Vectron&Item.Vt
      movss [xdi].CRYSTALGEM.Middle.r4&Item, xmm0
    endm
    movss xmm0, [xdi].CRYSTALGEM.Middle.r4Z
    comiss xmm0, $CReal4(0.12)                          ;Not too near [cells]
    .if !CARRY?
      mov [xdi].CRYSTALGEM.pGem, xsi
      m2m [xdi].CRYSTALGEM.r4Turn, r4Turn, eax
      mov [xdi].CRYSTALGEM.bDrawn, FALSE
      invoke MemClone, addr [xdi].CRYSTALGEM.Shine, pShine, sizeof SCENESHINE
      inc dCrystalGems
    .endif
    add xsi, sizeof MAZESHAPE
    dec dLeft
  .endw
  ret
CrystalAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GemRows
; Purpose:    Mix rows of a gem into the picture. Each thread calls it for a few rows.
; Arguments:  Arg1: -> GEMWORK.
;             Arg2: First row, 0 = top of the gem.
;             Arg3: Row behind the last one.
; Return:     Nothing.
; Note:       All vectors are seen from the camera: x right, y up, z ahead. The ray of a pixel is
;             (RayX, RayY, 1), so a distance on the ray is a depth z.

GemSum macro Reg:req                                    ;;Sum of the 4 values, changes xmm7
  movaps xmm7, Reg
  movhlps xmm7, Reg
  addps Reg, xmm7
  movaps xmm7, Reg
  shufps xmm7, xmm7, 1
  addss Reg, xmm7
endm

GemUnit macro Vec:req                                   ;;Length = 1
  SlDot Vec, Vec
  addss xmm0, r4SlTiny
  rsqrtss xmm1, xmm0
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, Vec.Axis
    mulss xmm0, xmm1
    movss Vec.Axis, xmm0
  endm
endm

GemPower macro Count:req                                ;;xmm0 = max(xmm0, 0)^(2^Count)
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  repeat Count
    mulss xmm0, xmm0
  endm
endm

GemRows proc uses xbx xdi xsi, pWork:POINTER, sdFrom:SDWORD, sdTo:SDWORD
  local Wk:GEMWORK, Row[4*GEM_GROUPS]:REAL4, Way[4*GEM_GROUPS]:REAL4, Inside[4*GEM_GROUPS]:DWORD
  local sdX:SDWORD, sdY:SDWORD, sdLast:SDWORD, pPix:POINTER, pDepth:POINTER
  local r4RayX:REAL4, r4RayY:REAL4, r4In:REAL4, r4Out:REAL4, r4Scene:REAL4, r4Thick:REAL4, r4Fade:REAL4, r4Bend:REAL4
  local InN:D3Vector, OutN:D3Vector, Ray:D3Vector, View:D3Vector, r4Long:REAL4, r4CosIn:REAL4, r4Mirror:REAL4
  local r4Body:REAL4, r4Spark:REAL4, r4Gleam:REAL4, r4Deep:REAL4, r4Env:REAL4, r4PartX:REAL4, r4PartY:REAL4
  local SumInX:OWORD, SumInY:OWORD, SumInZ:OWORD, SumOutX:OWORD, SumOutY:OWORD, SumOutZ:OWORD, Behind:OWORD

  invoke MemClone, addr Wk, pWork, sizeof GEMWORK
  mov eax, Wk.sdY0
  add eax, sdTo
  mov sdLast, eax
  mov eax, Wk.sdY0
  add eax, sdFrom
  mov sdY, eax
  imul eax, Wk.dRowBytes
  mov ecx, Wk.sdX0
  lea ecx, [eax + 4*ecx]
  mov xax, Wk.pPixels
  add xax, xcx
  mov pPix, xax
  mov xax, Wk.pDepths
  add xax, xcx
  mov pDepth, xax

  .while TRUE
    mov eax, sdY
    .break .if SDWORD ptr eax >= sdLast
    ;Normal vector * ray without the part of x
    cvtsi2ss xmm1, sdY
    addss xmm1, r4SlHalf
    movss xmm0, Wk.r4MidY
    subss xmm0, xmm1
    mulss xmm0, Wk.r4Pixel
    movss r4RayY, xmm0
    shufps xmm0, xmm0, 0
    xor ecx, ecx
    .while ecx < 16*GEM_GROUPS
      movups xmm1, OWORD ptr Wk.NY[xcx]
      mulps xmm1, xmm0
      movups xmm2, OWORD ptr Wk.NZ[xcx]
      addps xmm1, xmm2
      movups OWORD ptr Row[xcx], xmm1
      add ecx, 16
    .endw
    mov xdi, pPix
    mov xsi, pDepth
    m2m sdX, Wk.sdX0, eax
    .while TRUE
      mov eax, sdX
      .break .if SDWORD ptr eax >= Wk.sdX1
      cvtsi2ss xmm0, sdX
      addss xmm0, r4SlHalf
      subss xmm0, Wk.r4MidX
      mulss xmm0, Wk.r4Pixel
      movss r4RayX, xmm0
      shufps xmm0, xmm0, 0
      movups xmm4, Cr16Near                             ;Entry: the farthest of the planes seen from the front
      movups xmm5, Cr16Far                              ;Exit: the nearest of the others
      xor ecx, ecx
      .while ecx < 16*GEM_GROUPS
        movups xmm1, OWORD ptr Wk.NX[xcx]
        mulps xmm1, xmm0
        movups xmm2, OWORD ptr Row[xcx]
        addps xmm1, xmm2
        movups xmm2, OWORD ptr Wk.Dist[xcx]
        divps xmm2, xmm1
        movups OWORD ptr Way[xcx], xmm2
        xorps xmm3, xmm3
        cmpltps xmm1, xmm3                              ;The ray comes from outside
        movups OWORD ptr Inside[xcx], xmm1
        movaps xmm3, xmm1
        andps xmm3, xmm2
        maxps xmm4, xmm3
        movups xmm3, Cr16Far
        andps xmm3, xmm1
        andnps xmm1, xmm2
        orps xmm1, xmm3
        minps xmm5, xmm1
        add ecx, 16
      .endw
      movhlps xmm1, xmm4
      maxps xmm4, xmm1
      movaps xmm1, xmm4
      shufps xmm1, xmm1, 1
      maxss xmm4, xmm1
      movhlps xmm1, xmm5
      minps xmm5, xmm1
      movaps xmm1, xmm5
      shufps xmm1, xmm1, 1
      minss xmm5, xmm1
      comiss xmm4, xmm5
      jae @@Next
      movss xmm1, REAL4 ptr [xsi]                       ;1/z of the picture
      movss xmm2, xmm1
      mulss xmm2, xmm4
      comiss xmm2, r4SlOne
      jae @@Next                                        ;Hidden
      movss r4In, xmm4
      movss r4Out, xmm5
      maxss xmm1, $CReal4(0.01)
      movss xmm2, r4SlOne
      divss xmm2, xmm1
      movss r4Scene, xmm2

      ;Mean normal vectors of the planes near the entry and near the exit
      shufps xmm4, xmm4, 0
      shufps xmm5, xmm5, 0
      for Item, <InX, InY, InZ, OutX, OutY, OutZ>
        xorps xmm1, xmm1
        movups Sum&Item, xmm1
      endm
      xor ecx, ecx
      .while ecx < 16*GEM_GROUPS
        movups xmm0, OWORD ptr Way[xcx]
        movups xmm3, OWORD ptr Inside[xcx]
        movaps xmm1, xmm4
        subps xmm1, xmm0                                ;Way behind the last entry
        subps xmm0, xmm5
        movaps xmm2, xmm3
        andps xmm1, xmm2
        andnps xmm2, xmm0
        orps xmm1, xmm2
        movups xmm2, Cr16Soft
        mulps xmm1, xmm2
        movups xmm0, Cr16One
        subps xmm0, xmm1
        xorps xmm1, xmm1
        maxps xmm0, xmm1
        mulps xmm0, xmm0                                ;Weights
        movaps xmm2, xmm3
        andps xmm2, xmm0                                ;Entry
        andnps xmm3, xmm0                               ;Exit
        for Item, <X, Y, Z>
          movups xmm0, OWORD ptr Wk.N&Item[xcx]
          movaps xmm1, xmm0
          mulps xmm0, xmm2
          mulps xmm1, xmm3
          movups xmm6, SumIn&Item
          addps xmm6, xmm0
          movups SumIn&Item, xmm6
          movups xmm6, SumOut&Item
          addps xmm6, xmm1
          movups SumOut&Item, xmm6
        endm
        add ecx, 16
      .endw
      for Item, <X, Y, Z>
        movups xmm0, SumIn&Item
        GemSum xmm0
        movss InN.r4&Item, xmm0
        movups xmm0, SumOut&Item
        GemSum xmm0
        movss OutN.r4&Item, xmm0
      endm
      GemUnit InN
      GemUnit OutN
      m2m Ray.r4X, r4RayX, eax
      m2m Ray.r4Y, r4RayY, eax
      m2m Ray.r4Z, r4SlOne, eax
      SlDot Ray, Ray
      sqrtss xmm1, xmm0
      movss r4Long, xmm1
      GemUnit Ray

      ;Way through the gem
      movss xmm0, r4Out
      minss xmm0, r4Scene
      subss xmm0, r4In
      mulss xmm0, r4Long
      movss r4Thick, xmm0
      mulss xmm0, $CReal4(36.0)                         ;Soft border: thinner than 1/36 cell
      minss xmm0, r4SlOne
      movss r4Fade, xmm0

      ;The two surfaces bend the ray like a prism
      movss xmm0, r4Scene
      subss xmm0, r4In
      divss xmm0, r4Scene
      mulss xmm0, $CReal4(0.15)                         ;Refraction
      mulss xmm0, Wk.r4Focal
      movss xmm1, r4Thick                               ;Thin places bend less: soft outline
      mulss xmm1, $CReal4(8.0)
      minss xmm1, r4SlOne
      mulss xmm0, xmm1
      movss r4Bend, xmm0
      movss xmm1, InN.r4X
      addss xmm1, OutN.r4X
      mulss xmm1, xmm0
      cvtsi2ss xmm0, sdX
      subss xmm0, xmm1
      cvtsi2ss xmm1, Wk.sdBX0
      subss xmm0, xmm1
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      mov eax, Wk.sdBX1
      sub eax, Wk.sdBX0
      sub eax, 2                                        ;The right neighbour is read too
      cvtsi2ss xmm1, eax
      minss xmm0, xmm1
      cvttss2si ebx, xmm0
      cvtsi2ss xmm1, ebx
      subss xmm0, xmm1
      movss r4PartX, xmm0
      movss xmm1, InN.r4Y
      addss xmm1, OutN.r4Y
      mulss xmm1, r4Bend
      cvtsi2ss xmm0, sdY
      addss xmm0, xmm1
      cvtsi2ss xmm1, Wk.sdBY0
      subss xmm0, xmm1
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      mov eax, Wk.sdBY1
      sub eax, Wk.sdBY0
      sub eax, 2                                        ;The row below is read too
      cvtsi2ss xmm1, eax
      minss xmm0, xmm1
      cvttss2si ecx, xmm0
      cvtsi2ss xmm1, ecx
      subss xmm0, xmm1
      movss r4PartY, xmm0
      imul ecx, Wk.dCopyRow
      lea ebx, [ecx + 4*ebx]
      add xbx, pCrystalCopy                             ;xbx -> pixel behind the gem
      ;Mix the 4 pixels around the place
      pxor xmm7, xmm7
      mov ecx, Wk.dCopyRow
      for Item, <xmm0, xmm1>
        movq Item, QWORD ptr [xbx]
        punpcklbw Item, xmm7
        add xbx, xcx
      endm
      movdqa xmm2, xmm0
      punpckhwd xmm2, xmm7
      punpcklwd xmm0, xmm7
      movdqa xmm3, xmm1
      punpckhwd xmm3, xmm7
      punpcklwd xmm1, xmm7
      for Item, <xmm0, xmm1, xmm2, xmm3>
        cvtdq2ps Item, Item
      endm
      movss xmm4, r4PartX
      shufps xmm4, xmm4, 0
      movss xmm5, r4PartY
      shufps xmm5, xmm5, 0
      subps xmm2, xmm0
      mulps xmm2, xmm4
      addps xmm0, xmm2
      subps xmm3, xmm1
      mulps xmm3, xmm4
      addps xmm1, xmm3
      subps xmm1, xmm0
      mulps xmm1, xmm5
      addps xmm0, xmm1
      movups Behind, xmm0

      ;Reflection of the front: more at a flat angle
      SlDot InN, Ray
      xorps xmm0, OWORD ptr Sl16Sign
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      minss xmm0, r4SlOne
      movss r4CosIn, xmm0
      movss xmm1, r4SlOne
      subss xmm1, xmm0
      movss xmm2, xmm1
      mulss xmm1, xmm1
      mulss xmm1, xmm1
      mulss xmm1, xmm2
      mulss xmm1, $CReal4(0.55)
      addss xmm1, $CReal4(0.09)
      mulss xmm1, r4Fade
      movss r4Mirror, xmm1
      movss xmm2, r4CosIn
      addss xmm2, xmm2
      for Item, <r4X, r4Y, r4Z>
        movss xmm0, InN.Item
        mulss xmm0, xmm2
        addss xmm0, Ray.Item
        movss View.Item, xmm0
      endm
      SlDot View, Wk.Up
      mulss xmm0, r4SlHalf
      addss xmm0, $CReal4(0.75)                         ;Ceiling brighter than floor
      movss r4Env, xmm0
      SlDot View, Wk.Sun
      GemPower 5
      mulss xmm0, r4Fade
      mulss xmm0, $CReal4(0.55)
      movss r4Spark, xmm0
      SlDot View, Wk.Up                                    ;Bright ceiling
      GemPower 3
      mulss xmm0, r4Fade
      mulss xmm0, $CReal4(0.30)
      movss r4Gleam, xmm0
      ;Lamp seen through the gem in its back side
      SlDot OutN, Ray
      addss xmm0, xmm0
      movss xmm2, xmm0
      for Item, <r4X, r4Y, r4Z>
        movss xmm0, OutN.Item
        mulss xmm0, xmm2
        movss xmm1, Ray.Item
        subss xmm1, xmm0
        movss View.Item, xmm1
      endm
      SlDot View, Wk.Sun
      GemPower 2
      mulss xmm0, $CReal4(0.40)
      movss r4Deep, xmm0
      SlDot View, Wk.Up                                    ;Brighter toward the ceiling
      mulss xmm0, $CReal4(0.22)
      addss xmm0, r4Deep
      addss xmm0, $CReal4(0.90)
      movss r4Deep, xmm0
      SlDot InN, Wk.Up                                     ;The upper sides get more light
      movss xmm1, InN.r4X                               ;and the left ones, so the sides differ a little
      mulss xmm1, r4SlHalf
      subss xmm0, xmm1
      mulss xmm0, $CReal4(0.24)
      addss xmm0, r4Deep
      movss r4Deep, xmm0

      ;Part of the light that comes from the inside: 1 - 1/(1 + 8*way)
      movss xmm0, r4Thick
      mulss xmm0, $CReal4(8.0)
      movss xmm1, xmm0
      addss xmm1, r4SlOne
      divss xmm0, xmm1
      movss r4Body, xmm0

      for Item, <Blue, Green, Red>
        movss xmm0, REAL4 ptr Behind[4*(@InStr(1, <Blue GreenRed>, <Item>)/5)]
        ;1/(1 + a + a^2/2) instead of exp(-a)
        movss xmm1, Wk.Absorb.r4&Item
        mulss xmm1, r4Thick
        movss xmm2, xmm1
        mulss xmm2, r4SlHalf
        addss xmm2, r4SlOne
        mulss xmm2, xmm1
        addss xmm2, r4SlOne
        divss xmm0, xmm2
        movss xmm1, r4SlOne
        subss xmm1, r4Body
        mulss xmm0, xmm1
        movss xmm1, Wk.Glow.r4&Item
        mulss xmm1, r4Deep
        mulss xmm1, r4Body
        addss xmm0, xmm1
        ;Never darker than a part of the picture behind it: edges stay light
        movss xmm1, REAL4 ptr Behind[4*(@InStr(1, <Blue GreenRed>, <Item>)/5)]
        mulss xmm1, Wk.Tone.r4&Item
        mulss xmm1, $CReal4(0.8)
        maxss xmm0, xmm1
        ;Reflections
        movss xmm1, Wk.Around.r4&Item
        mulss xmm1, r4Env
        subss xmm1, xmm0
        mulss xmm1, r4Mirror
        addss xmm0, xmm1
        movss xmm1, Wk.Lamp.r4&Item
        mulss xmm1, r4Spark
        addss xmm0, xmm1
        movss xmm1, Wk.Around.r4&Item
        addss xmm1, $CReal4(60.0)                       ;Seen in dark places too
        mulss xmm1, r4Gleam
        addss xmm0, xmm1
        cvtss2si eax, xmm0
        .if eax > 255
          mov eax, 255
        .endif
        mov BYTE ptr [xdi + @InStr(1, <Blue GreenRed>, <Item>)/5], al
      endm
@@Next:
      add xdi, 4
      add xsi, 4
      inc sdX
    .endw
    mov eax, Wk.dRowBytes
    add pPix, xax
    add pDepth, xax
    inc sdY
  .endw
  ret
GemRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GemDraw
; Purpose:    Mix a gem into the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> CRYSTALGEM.
;             Arg3: -> SceneLight, its threads help.
; Return:     Nothing.

GemDraw proc uses xbx xdi xsi, pCam:POINTER, pEntry:POINTER, pSceneLight:POINTER
  local Wk:GEMWORK, sdX:SDWORD, sdY:SDWORD, pPix:POINTER, dPlane:DWORD, r4Radius:REAL4, r4Long:REAL4
  local r4SinX:REAL4, r4CosX:REAL4, r4SinZ:REAL4, r4CosZ:REAL4, r4SinY:REAL4, r4CosY:REAL4
  local Half_:D3Vector, Nrm:D3Vector, World:D3Vector, View:D3Vector

  mov xsi, pEntry
  mov xbx, pCam
  .if [xbx].$Obj(D3RasterCamera).pPixels == NULL
    ret
  .endif

  ;Place in the picture
  cvtsi2ss xmm0, [xbx].$Obj(D3RasterCamera).dSizeY
  mulss xmm0, r4SlHalf
  movss Wk.r4MidY, xmm0
  divss xmm0, [xbx].$Obj(D3RasterCamera).r4ViewTan
  movss Wk.r4Focal, xmm0                                   ;Pixels per cell at the distance 1
  movss xmm1, r4SlOne
  divss xmm1, xmm0
  movss Wk.r4Pixel, xmm1
  cvtsi2ss xmm0, [xbx].$Obj(D3RasterCamera).dSizeX
  mulss xmm0, r4SlHalf
  movss Wk.r4MidX, xmm0
  mov xdi, [xsi].CRYSTALGEM.pGem
  for Item, <X, Y, Z>
    movss xmm0, [xdi].MAZESHAPE.r4&Item&1
    subss xmm0, [xdi].MAZESHAPE.r4&Item&0
    mulss xmm0, r4SlHalf
    movss Half_.r4&Item, xmm0
  endm
  movss xmm0, Half_.r4Y                                 ;The points are the farthest places
  maxss xmm0, Half_.r4X
  maxss xmm0, Half_.r4Z
  mulss xmm0, $CReal4(1.1)
  movss xmm1, [xsi].CRYSTALGEM.Middle.r4Z
  movss xmm2, xmm1
  subss xmm2, xmm0
  maxss xmm2, $CReal4(0.05)
  mulss xmm0, Wk.r4Focal
  divss xmm0, xmm2                                      ;Size of the nearest side [pixel]
  movss r4Radius, xmm0
  movss xmm3, Wk.r4Focal
  divss xmm3, xmm1
  movss xmm1, [xsi].CRYSTALGEM.Middle.r4X
  mulss xmm1, xmm3
  addss xmm1, Wk.r4MidX
  movss xmm2, xmm1
  subss xmm1, xmm0
  addss xmm2, xmm0
  cvtss2si eax, xmm1
  mov Wk.sdX0, eax
  cvtss2si eax, xmm2
  inc eax
  mov Wk.sdX1, eax
  movss xmm2, [xsi].CRYSTALGEM.Middle.r4Y
  mulss xmm2, xmm3
  movss xmm1, Wk.r4MidY
  subss xmm1, xmm2
  movss xmm2, xmm1
  subss xmm1, xmm0
  addss xmm2, xmm0
  cvtss2si eax, xmm1
  mov Wk.sdY0, eax
  cvtss2si eax, xmm2
  inc eax
  mov Wk.sdY1, eax
  ;The copy is larger, because the rays are bent
  cvtss2si ecx, r4Radius
  inc ecx
  mov eax, Wk.sdX0
  sub eax, ecx
  mov Wk.sdBX0, eax
  mov eax, Wk.sdX1
  add eax, ecx
  mov Wk.sdBX1, eax
  mov eax, Wk.sdY0
  sub eax, ecx
  mov Wk.sdBY0, eax
  mov eax, Wk.sdY1
  add eax, ecx
  mov Wk.sdBY1, eax
  xor eax, eax
  for Item, <Wk.sdX0, Wk.sdY0, Wk.sdBX0, Wk.sdBY0>
    .if Item < 0
      mov Item, eax
    .endif
  endm
  mov eax, [xbx].$Obj(D3RasterCamera).dSizeX
  for Item, <Wk.sdX1, Wk.sdBX1>
    .if Item > SDWORD ptr eax
      mov Item, eax
    .endif
  endm
  mov eax, [xbx].$Obj(D3RasterCamera).dSizeY
  for Item, <Wk.sdY1, Wk.sdBY1>
    .if Item > SDWORD ptr eax
      mov Item, eax
    .endif
  endm
  mov eax, Wk.sdX0
  .if SDWORD ptr eax >= Wk.sdX1
    ret
  .endif
  mov eax, Wk.sdY0
  .if SDWORD ptr eax >= Wk.sdY1
    ret
  .endif

  ;Copy of the picture
  mov eax, Wk.sdBX1
  sub eax, Wk.sdBX0
  shl eax, 2
  mov Wk.dCopyRow, eax
  mov ecx, Wk.sdBY1
  sub ecx, Wk.sdBY0
  imul eax, ecx
  .if eax > dCrystalSize
    mov sdX, eax
    invoke CrystalDone
    invoke VirtualAlloc, NULL, sdX, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
    .if xax == NULL
      ret
    .endif
    mov pCrystalCopy, xax
    m2m dCrystalSize, sdX, eax
  .endif
  mov eax, [xbx].$Obj(D3RasterCamera).dRowPixels
  shl eax, 2
  mov Wk.dRowBytes, eax
  imul eax, Wk.sdBY0
  mov ecx, Wk.sdBX0
  lea ecx, [eax + 4*ecx]
  mov xax, [xbx].$Obj(D3RasterCamera).pPixels
  add xax, xcx
  mov pPix, xax
  mov xdi, pCrystalCopy
  m2m sdY, Wk.sdBY0, eax
  .while TRUE
    mov eax, sdY
    .break .if SDWORD ptr eax >= Wk.sdBY1
    invoke MemClone, xdi, pPix, Wk.dCopyRow
    ;A little blurred, a crystal is not clear like glass. This row is mixed into 2 rows above
    for Item, <2, 6>
      mov eax, sdY
      sub eax, Wk.sdBY0
      .if eax >= Item
        mov edx, Wk.dCopyRow
        imul eax, edx, Item
        mov xcx, xdi
        sub xcx, xax
        mov xax, xcx
        xor ecx, ecx
        sub edx, 16 + 4*Item                            ;16 bytes at once and the pixels to the right
        .while SDWORD ptr ecx <= SDWORD ptr edx
          movdqu xmm0, OWORD ptr [xdi + xcx]
          movdqu xmm1, OWORD ptr [xdi + xcx + 4*Item]
          pavgb xmm0, xmm1
          movdqu xmm1, OWORD ptr [xax + xcx]
          movdqu xmm2, OWORD ptr [xax + xcx + 4*Item]
          pavgb xmm1, xmm2
          pavgb xmm0, xmm1
          movdqu OWORD ptr [xax + xcx], xmm0
          add ecx, 16
        .endw
      .endif
    endm
    mov eax, Wk.dRowBytes
    add pPix, xax
    mov eax, Wk.dCopyRow
    add xdi, xax
    inc sdY
  .endw

  ;Planes: normal vectors and distances, seen from the camera
  mov xdi, [xsi].CRYSTALGEM.pGem
  for Item, <X, Z>
    fld [xdi].MAZESHAPE.r4Tilt&Item
    fmul r4ShDegree
    fsincos
    fstp r4Cos&Item
    fstp r4Sin&Item
  endm
  fld [xsi].CRYSTALGEM.r4Turn
  fsincos
  fstp r4CosY
  fstp r4SinY
  mov dPlane, 0
  .while dPlane < 4*GEM_GROUPS
    mov ebx, dPlane
    .if ebx >= GEM_PLANES                               ;Not used: far behind the gem
      m2z Wk.NX[4*xbx]
      m2z Wk.NY[4*xbx]
      m2m Wk.NZ[4*xbx], r4SlOne, eax
      m2m Wk.Dist[4*xbx], $CReal4(1.0e5), eax
    .else
      mov eax, ebx
      xor edx, edx
      mov ecx, 6
      div ecx
      imul eax, eax, 12                                 ;3 REAL4 per ring
      lea xdi, GemRings
      add xdi, xax
      mov dPlane, edx
      fldpi
      fimul dPlane
      fidiv dGemSides                                   ;60 degrees per side
      fsincos
      fmul REAL4 ptr [xdi]
      fdiv Half_.r4X
      fstp Nrm.r4X
      fmul REAL4 ptr [xdi]
      fdiv Half_.r4Z
      fstp Nrm.r4Z
      fld REAL4 ptr [xdi + 4]
      fdiv Half_.r4Y
      fstp Nrm.r4Y
      mov dPlane, ebx
      ;Tilt around x, then around z, like GameAddShape
      movss xmm0, Nrm.r4Y
      mulss xmm0, r4CosX
      movss xmm1, Nrm.r4Z
      mulss xmm1, r4SinX
      subss xmm0, xmm1                                  ;y
      movss xmm2, Nrm.r4Y
      mulss xmm2, r4SinX
      movss xmm1, Nrm.r4Z
      mulss xmm1, r4CosX
      addss xmm2, xmm1                                  ;z
      movss xmm1, Nrm.r4X
      mulss xmm1, r4CosZ
      movss xmm3, xmm0
      mulss xmm3, r4SinZ
      subss xmm1, xmm3                                  ;x
      movss xmm3, Nrm.r4X
      mulss xmm3, r4SinZ
      mulss xmm0, r4CosZ
      addss xmm0, xmm3
      movss World.r4Y, xmm0
      ;Turn around y
      movss xmm0, xmm1
      mulss xmm0, r4CosY
      movss xmm3, xmm2
      mulss xmm3, r4SinY
      addss xmm0, xmm3
      movss World.r4X, xmm0
      mulss xmm2, r4CosY
      mulss xmm1, r4SinY
      subss xmm2, xmm1
      movss World.r4Z, xmm2
      SlDot World, World
      sqrtss xmm0, xmm0
      movss r4Long, xmm0
      mov xcx, pCam
      for Item, <X, Y, Z>
        SlDot World, [xcx].$Obj(D3RasterCamera).Vectron&Item.Vt
        divss xmm0, r4Long
        movss View.r4&Item, xmm0
        movss Wk.N&Item[4*xbx], xmm0
      endm
      SlDot View, [xsi].CRYSTALGEM.Middle
      movss xmm1, REAL4 ptr [xdi + 8]
      divss xmm1, r4Long
      addss xmm0, xmm1
      movss Wk.Dist[4*xbx], xmm0
    .endif
    inc dPlane
  .endw

  ;Light
  mov xcx, pCam
  for Item, <X, Y, Z>
    SlDot [xsi].CRYSTALGEM.Shine.Sun, [xcx].$Obj(D3RasterCamera).Vectron&Item.Vt
    movss Wk.Sun.r4&Item, xmm0
    m2m Wk.Up.r4&Item, [xcx].$Obj(D3RasterCamera).Vectron&Item.Vt.r4Y, eax
  endm
  mov xdi, [xsi].CRYSTALGEM.pGem
  for Item, <Red, Green, Blue>
    movzx eax, BYTE ptr [xdi].MAZESHAPE.dColor[@InStr(1, <Red  GreenBlue>, <Item>)/5] ;COLORREF: red is the lowest BYTE
    cvtsi2ss xmm0, eax
    mulss xmm0, $CReal4(0.0039215686)                   ;1/255
    movss Wk.Tone.r4&Item, xmm0
    movss xmm1, $CReal4(1.04)
    subss xmm1, xmm0
    mulss xmm1, $CReal4(9.0)                            ;Absorbed light [1/cell]
    movss Wk.Absorb.r4&Item, xmm1
    movss xmm1, [xsi].CRYSTALGEM.Shine.SunLight.r4&Item
    mulss xmm1, $CReal4(255.0)
    movss Wk.Lamp.r4&Item, xmm1
    movss xmm1, [xsi].CRYSTALGEM.Shine.Ambient.r4&Item
    mulss xmm1, $CReal4(255.0)
    movss Wk.Around.r4&Item, xmm1
    mulss xmm1, $CReal4(0.55)
    movss xmm2, Wk.Lamp.r4&Item
    mulss xmm2, $CReal4(0.35)
    addss xmm1, xmm2
    addss xmm1, $CReal4(150.0)                          ;It shines a little by itself
    mulss xmm1, xmm0
    movss Wk.Glow.r4&Item, xmm1
  endm

  mov xbx, pCam
  m2m Wk.pPixels, [xbx].$Obj(D3RasterCamera).pPixels, xax
  m2m Wk.pDepths, [xbx].$Obj(D3RasterCamera).pDepth, xax
  mov eax, Wk.sdY1
  sub eax, Wk.sdY0
  mov sdY, eax
  OCall pSceneLight::SceneLight.RunRows, offset GemRows, addr Wk, sdY
  ret
GemDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CrystalDraw
; Purpose:    Draw all stored gems, the farthest first.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> SceneLight, its threads help.
; Return:     Nothing.

CrystalDraw proc uses xbx xdi, pCam:POINTER, pSceneLight:POINTER
  local r4Best:REAL4, dLeft:DWORD, dCount:DWORD

  m2m dCount, dCrystalGems, eax
  .while dCount != 0
    m2z r4Best
    xor ebx, ebx
    lea xdi, CrystalGems
    m2m dLeft, dCrystalGems, eax
    .while dLeft != 0
      .if [xdi].CRYSTALGEM.bDrawn == FALSE
        movss xmm0, [xdi].CRYSTALGEM.Middle.r4Z
        comiss xmm0, r4Best
        .if !CARRY?
          movss r4Best, xmm0
          mov xbx, xdi
        .endif
      .endif
      add xdi, sizeof CRYSTALGEM
      dec dLeft
    .endw
    .break .if xbx == NULL
    mov [xbx].CRYSTALGEM.bDrawn, TRUE
    invoke GemDraw, pCam, xbx, pSceneLight
    dec dCount
  .endw
  mov dCrystalGems, 0
  ret
CrystalDraw endp
