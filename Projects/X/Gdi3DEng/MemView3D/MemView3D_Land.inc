; ==================================================================================================
; Title:      MemView3D_Land.inc
; Author:     G. Friedrich
; Version:    See MemView3D.asm
; Purpose:    The landscape: drawing and picking.
; Notes:      - Every lane of MemScan is a ridge. Its front end is the present, the past is behind it.
;               The height is the committed size, so a leak is a ridge that climbs toward the viewer.
;             - Two heights can be shown. Size: grows with the square root of the size, otherwise small
;               lanes would disappear beside large ones. Growth: the difference to the mark, linear. A
;               lane without a change is a flat ridge there, one that has become smaller is lower.
;             - Everything moves smoothly to its new place after a sample.
; ==================================================================================================


MemLandID           equ   900042                        ;Used only in this application

LAND_QUADS          equ   1000                          ;Per call of DrawMesh
LAND_STEPS          equ   11                            ;Distances between the time lines

TEX_PLAIN           equ   0
TEX_COUNT           equ   1

LANDCOLOR struc
  r4Blue        REAL4     ?
  r4Green       REAL4     ?
  r4Red         REAL4     ?
LANDCOLOR ends

LANDCORNER struc                                        ;Corner of a surface
  Pos           D3Vector  {}
  r4U           REAL4     ?
  r4V           REAL4     ?
  r4Light       REAL4     ?
LANDCORNER ends

LANDBATCH struc                                         ;Quads that are collected for a call of DrawMesh
  pCorners      POINTER   ?
  dQuads        DWORD     ?
  dTexture      DWORD     ?
LANDBATCH ends

Object MemLand, MemLandID, Primer
  StaticMethod    AddCorners,       $ObjPtr(D3RasterCamera), DWORD, POINTER, POINTER, POINTER, POINTER
  StaticMethod    AddQuad,          $ObjPtr(D3RasterCamera), DWORD, REAL4, REAL4
  StaticMethod    AgeToZ,           REAL4
  RedefineMethod  Done
  StaticMethod    Draw,             $ObjPtr(D3RasterCamera)
  StaticMethod    DrawGround,       $ObjPtr(D3RasterCamera)
  StaticMethod    DrawLane,         $ObjPtr(D3RasterCamera), DWORD
  StaticMethod    DrawSky,          $ObjPtr(D3RasterCamera)
  StaticMethod    Flush,            $ObjPtr(D3RasterCamera), DWORD
  RedefineMethod  Init,             POINTER, $ObjPtr(MemScan)
  StaticMethod    Move,             REAL4
  StaticMethod    Pick,             $ObjPtr(D3RasterCamera), SDWORD, SDWORD
  StaticMethod    Place
  StaticMethod    TimeStep
  StaticMethod    Update,           DWORD

  DefineVariable  pScan,            $ObjPtr(MemScan),   NULL
  DefineVariable  r4Width,          REAL4,        1200.0
  DefineVariable  r4Depth,          REAL4,        840.0
  DefineVariable  r4Slide,          REAL4,        0.0     ;Rest of the last step of the time [ms]
  DefineVariable  r4SlideAll,       REAL4,        1.0     ;The whole step [ms]
  DefineVariable  dLastTick,        DWORD,        0
  DefineVariable  r4Span,           REAL4,        30000.0 ;Time from the front to the back [ms]
  DefineVariable  r4GoalSpan,       REAL4,        30000.0
  DefineVariable  r4Size,           REAL4,        1.0     ;Scale of the size [m/sqrt(byte)]
  DefineVariable  r4GoalSize,       REAL4,        1.0
  DefineVariable  r4Grow,           REAL4,        1.0     ;Scale of the growth [m/byte]
  DefineVariable  r4GoalGrow,       REAL4,        1.0
  DefineVariable  r4Mode,           REAL4,        0.0     ;0 = size, 1 = growth
  DefineVariable  r4GoalMode,       REAL4,        0.0
  DefineVariable  bMoving,          DWORD,        FALSE
  DefineVariable  bContrast,        DWORD,        FALSE   ;High contrast: strong colors on black, no sky
  DefineVariable  dHover,           DWORD,        -1      ;Lane below the mouse
  DefineVariable  dHoverRow,        DWORD,        0       ;  and row of the history
  DefineVariable  dChosen,          DWORD,        -1      ;Lane of the list
  DefineVariable  r4MarkZ,          REAL4,        0.0
  DefineVariable  dDrawn,           DWORD,        0       ;Quads of the last picture
  DefineVariable  pTextures,        POINTER,      TEX_COUNT dup(NULL)
  DefineVariable  Batches,          LANDBATCH,    TEX_COUNT dup({})
  DefineVariable  pIndices,         POINTER,      NULL
  DefineVariable  bHit,             DWORD,        FALSE   ;Result of Pick: Hit is valid
  DefineVariable  Hit,              D3Vector,     {}
  DefineVariable  dHitRow,          DWORD,        0
  DefineVariable  r4HitWay,         REAL4,        0.0     ;Distance to it
  DefineVariable  Quad,             D3TEXVERTEX,  4 dup({})
  DefineVariable  r4RowZ,           REAL4,        MEM_ROWS dup(0.0)  ;Places of the rows
  DefineVariable  r4Front,          REAL4,        LANE_COUNT dup(0.0)  ;Present size, one sample ago
  DefineVariable  r4Last,           REAL4,        LANE_COUNT dup(0.0)  ;Present size
  DefineVariable  r4Peak,           REAL4,        LANE_COUNT dup(0.0)  ;Highest point
  DefineVariable  r4High,           REAL4,        LANE_COUNT*MEM_ROWS dup(0.0)  ;Heights
ObjectEnd

.const
r4LdBig         REAL4     1.0e9                         ;Larger than everything that is compared with it
r4LdCut         REAL4     1.0                           ;Surfaces are cut there [m]
r4LdSmall       REAL4     1.0e-12                       ;The scale of the growth is a small number too
r4LdSlide       REAL4     0.35                          ;Duration of a step of the time [s]
r4LdPlain       REAL4     30.0                          ;Growth: height of a lane without a change [m]
r4LdTop         REAL4     170.0                         ;Height of the largest lane [m]

;blue, green, red
KindColors      LANDCOLOR {1.00, 0.62, 0.30}            ;Heaps
                LANDCOLOR {0.96, 0.46, 0.68}            ;Private blocks
                LANDCOLOR {0.46, 0.80, 0.32}            ;Stacks
                LANDCOLOR {0.82, 0.86, 0.36}            ;Shared memory
                LANDCOLOR {0.48, 0.76, 0.84}            ;Mapped files
                LANDCOLOR {0.66, 0.62, 0.58}            ;Programs and DLLs
RiseColor       LANDCOLOR {0.12, 0.34, 1.00}            ;Becomes larger there
FallColor       LANDCOLOR {0.62, 0.28, 0.12}            ;Becomes smaller there
KindContrast    LANDCOLOR {1.00, 1.00, 0.00}            ;The same for high contrast
                LANDCOLOR {1.00, 0.35, 1.00}
                LANDCOLOR {0.15, 0.90, 0.10}
                LANDCOLOR {1.00, 0.55, 0.45}
                LANDCOLOR {0.00, 1.00, 1.00}
                LANDCOLOR {0.70, 0.70, 0.70}
RiseContrast    LANDCOLOR {0.10, 0.20, 1.00}
FallContrast    LANDCOLOR {0.35, 0.35, 0.35}
TimeSteps       DWORD     5, 10, 30, 60, 120, 300, 600, 1800, 3600, 10800, 43200   ;[s]

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  LandPower
; Purpose:    Calculate x^y.
; Arguments:  Arg1: x > 0.
;             Arg2: y.
; Return:     xmm0 = result.

LandPower proc r4X:REAL4, r4Y:REAL4
  local r4Value:REAL4

  fld r4Y
  fld r4X
  fyl2x
  fld st(0)
  frndint
  fsub st(1), st(0)
  fxch st(1)
  f2xm1
  fld1
  faddp st(1), st(0)
  fscale
  fstp st(1)
  fstp r4Value
  movss xmm0, r4Value
  ret
LandPower endp

; ==================================================================================================
;    MemLand implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.AddCorners
; Purpose:    Add four corners to the list of a texture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: TEX_xxx.
;             Arg3-6: -> LANDCORNER.
; Return:     Nothing.

Method MemLand.AddCorners, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dTex:DWORD, pC0:POINTER, pC1:POINTER, pC2:POINTER, pC3:POINTER
  SetObject xsi
  imul eax, dTex, sizeof LANDBATCH
  lea xbx, [xsi].Batches
  add xbx, xax
  .if [xbx].LANDBATCH.dQuads == LAND_QUADS
    OCall xsi.Flush, pCam, dTex
  .endif
  imul eax, [xbx].LANDBATCH.dQuads, 4*sizeof(D3TEXVERTEX)
  mov xdi, [xbx].LANDBATCH.pCorners
  add xdi, xax
  inc [xbx].LANDBATCH.dQuads
  inc [xsi].dDrawn
  movups xmm3, OWORD ptr [xsi].Quad.r4B1                ;Blue, green, red of the first corner
  for Corner, <0, 1, 2, 3>
    mov xcx, pC&Corner
    movups xmm0, OWORD ptr [xcx].LANDCORNER.Pos
    movups OWORD ptr [xdi + Corner*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4X, xmm0
    movss xmm1, [xcx].LANDCORNER.r4Light
    shufps xmm1, xmm1, 0
    mulps xmm1, xmm3
    movups OWORD ptr [xdi + Corner*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B1, xmm1
    m2m [xdi + Corner*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4V, [xcx].LANDCORNER.r4V, eax
  endm
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.AddQuad
; Purpose:    Add the four corners in Quad to the picture, clockwise.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: TEX_xxx.
;             Arg3-4: Brightness of the corners 0, 3 and 1, 2. The color is in r4B1 .. r4R1 of Quad[0].
; Return:     Nothing.
; Note:       D3RasterCamera cuts 5 cm in front of the camera. Large surfaces become so big there that
;             the accuracy of REAL4 is not enough. So they are cut here at r4LdCut.

Method MemLand.AddQuad, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dTex:DWORD, r4Lower:REAL4, r4Upper:REAL4
  local Corners[5]:LANDCORNER, Cut[8]:LANDCORNER, r4Zv[5]:REAL4, Diff:D3Vector, dInside:DWORD, dCut:DWORD, dNext:DWORD

  SetObject xsi
  mov xdi, pCam
  mov dInside, 0
  xor ebx, ebx
  .while ebx < 4
    imul eax, ebx, sizeof D3TEXVERTEX
    lea xcx, [xsi].Quad
    add xcx, xax
    imul eax, ebx, sizeof LANDCORNER
    lea xdx, Corners
    add xdx, xax
    movups xmm0, OWORD ptr [xcx].D3TEXVERTEX.r4X        ;Position and u
    movups OWORD ptr [xdx].LANDCORNER.Pos, xmm0
    m2m [xdx].LANDCORNER.r4V, [xcx].D3TEXVERTEX.r4V, eax
    m2m [xdx].LANDCORNER.r4Light, r4Lower, eax
    .if ebx == 1 || ebx == 2
      m2m [xdx].LANDCORNER.r4Light, r4Upper, eax
    .endif
    VSub Diff, [xdx].LANDCORNER.Pos, [xdi].$Obj(D3RasterCamera).Displacement
    VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
    subss xmm0, r4LdCut
    movss r4Zv[4*xbx], xmm0
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !CARRY?
      inc dInside
    .endif
    inc ebx
  .endw
  .if dInside == 4
    OCall xsi.AddCorners, xdi, dTex, addr Corners[0], addr Corners[sizeof LANDCORNER], \
                          addr Corners[2*sizeof LANDCORNER], addr Corners[3*sizeof LANDCORNER]
  .elseif dInside != 0
    mov dCut, 0
    xor ebx, ebx
    .while ebx < 4
      lea eax, [xbx + 1]
      and eax, 3
      mov dNext, eax
      imul eax, dCut, sizeof LANDCORNER
      lea xdx, Cut
      add xdx, xax
      imul eax, ebx, sizeof LANDCORNER
      lea xcx, Corners
      add xcx, xax
      .if !(DWORD ptr r4Zv[4*xbx] & 80000000h)          ;In front of the camera
        movups xmm0, OWORD ptr [xcx].LANDCORNER.Pos
        movups OWORD ptr [xdx].LANDCORNER.Pos, xmm0
        m2m [xdx].LANDCORNER.r4V, [xcx].LANDCORNER.r4V, eax
        m2m [xdx].LANDCORNER.r4Light, [xcx].LANDCORNER.r4Light, eax
        inc dCut
        add xdx, sizeof LANDCORNER
      .endif
      mov eax, dNext
      movss xmm3, r4Zv[4*xbx]
      movss xmm4, r4Zv[4*xax]
      mov eax, DWORD ptr r4Zv[4*xax]
      xor eax, DWORD ptr r4Zv[4*xbx]
      .if eax & 80000000h                               ;The edge crosses the plane
        movss xmm0, xmm3
        subss xmm0, xmm4
        divss xmm3, xmm0                                ;Part of the edge
        shufps xmm3, xmm3, 0
        movups xmm0, OWORD ptr [xcx].LANDCORNER.Pos
        movss xmm1, [xcx].LANDCORNER.r4V
        movss xmm2, [xcx].LANDCORNER.r4Light
        imul eax, dNext, sizeof LANDCORNER
        lea xcx, Corners
        add xcx, xax
        movups xmm4, OWORD ptr [xcx].LANDCORNER.Pos
        subps xmm4, xmm0
        mulps xmm4, xmm3
        addps xmm0, xmm4
        movups OWORD ptr [xdx].LANDCORNER.Pos, xmm0
        movss xmm4, [xcx].LANDCORNER.r4V
        subss xmm4, xmm1
        mulss xmm4, xmm3
        addss xmm1, xmm4
        movss [xdx].LANDCORNER.r4V, xmm1
        movss xmm4, [xcx].LANDCORNER.r4Light
        subss xmm4, xmm2
        mulss xmm4, xmm3
        addss xmm2, xmm4
        movss [xdx].LANDCORNER.r4Light, xmm2
        inc dCut
      .endif
      inc ebx
    .endw
    .if dCut >= 3
      lea xax, Cut[2*sizeof LANDCORNER]
      .if dCut > 3
        lea xax, Cut[3*sizeof LANDCORNER]
      .endif
      mov xbx, xax
      OCall xsi.AddCorners, xdi, dTex, addr Cut[0], addr Cut[sizeof LANDCORNER], addr Cut[2*sizeof LANDCORNER], xbx
      .if dCut > 4
        OCall xsi.AddCorners, xdi, dTex, addr Cut[0], addr Cut[3*sizeof LANDCORNER], \
                              addr Cut[4*sizeof LANDCORNER], addr Cut[4*sizeof LANDCORNER]
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.AgeToZ
; Purpose:    Place of a time.
; Arguments:  Arg1: Age [ms].
; Return:     xmm0 = z.

Method MemLand.AgeToZ, uses xsi, r4Age:REAL4
  SetObject xsi
  movss xmm0, r4Age
  subss xmm0, [xsi].r4Slide
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  mulss xmm0, [xsi].r4Depth
  divss xmm0, [xsi].r4Span
  minss xmm0, [xsi].r4Depth
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method MemLand.Done, uses xsi
  SetObject xsi
  for Item, <pIndices, pTextures[0]>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.Draw
; Purpose:    Add the landscape to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method MemLand.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  SetObject xsi
  mov [xsi].dDrawn, 0
  .if [xsi].bContrast == FALSE
    OCall xsi.DrawSky, pCam
  .endif
  mov xdi, [xsi].pScan
  .if [xdi].$Obj(MemScan).dRows != 0
    OCall xsi.Place
    OCall xsi.DrawGround, pCam
    lea xdi, [xdi].$Obj(MemScan).Lanes
    xor ebx, ebx
    .while ebx < LANE_COUNT
      .if [xdi].MEMLANE.bUsed != FALSE
        OCall xsi.DrawLane, pCam, ebx
      .endif
      add xdi, sizeof MEMLANE
      inc ebx
    .endw
  .endif
  OCall xsi.Flush, pCam, TEX_PLAIN
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.DrawGround
; Purpose:    Draw the ground with the lines of the time.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

SetFlat macro X0_:req, X1_:req, Z0_:req, Z1_:req, Y_:req  ;;Corners of a horizontal surface
  for Pair, <<0, X0_, Z0_>, <1, X0_, Z1_>, <2, X1_, Z1_>, <3, X1_, Z0_>>
    SetPoint Pair, Y_
  endm
endm

SetPoint macro Number:req, X_:req, Z_:req, Y_:req
  m2m [xsi + Number*sizeof(D3TEXVERTEX)].$Obj(MemLand).Quad.r4X, X_, eax
  m2m [xsi + Number*sizeof(D3TEXVERTEX)].$Obj(MemLand).Quad.r4Y, Y_, eax
  m2m [xsi + Number*sizeof(D3TEXVERTEX)].$Obj(MemLand).Quad.r4Z, Z_, eax
endm

GroundColor macro Red:req, Green:req, Blue:req, Contrast:req
  .if [xsi].bContrast == FALSE
    m2m [xsi].Quad.r4B1, $CReal4(Blue), eax
    m2m [xsi].Quad.r4G1, $CReal4(Green), eax
    m2m [xsi].Quad.r4R1, $CReal4(Red), eax
  .else
    m2m [xsi].Quad.r4B1, $CReal4(Contrast), eax
    mov [xsi].Quad.r4G1, eax
    mov [xsi].Quad.r4R1, eax
  .endif
endm

Method MemLand.DrawGround, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local r4Zero:REAL4, r4Edge:REAL4, r4Z0:REAL4, r4Z1:REAL4, r4High_:REAL4, dStep:DWORD, r4Age:REAL4

  SetObject xsi
  m2z r4Zero
  m2m r4Edge, $CReal4(-6.0), eax                        ;Thickness of the ground [m]
  GroundColor 0.17, 0.22, 0.30, 0.06
  SetFlat r4Zero, [xsi].r4Width, r4Zero, [xsi].r4Depth, r4Zero
  OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(290.0), $CReal4(240.0)
  SetPoint 0, r4Zero, r4Zero, r4Edge                    ;Front edge
  SetPoint 1, r4Zero, r4Zero, r4Zero
  SetPoint 2, [xsi].r4Width, r4Zero, r4Zero
  SetPoint 3, [xsi].r4Width, r4Zero, r4Edge
  OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(120.0), $CReal4(200.0)

  ;Lines of the time
  GroundColor 0.30, 0.38, 0.50, 0.28
  OCall xsi.TimeStep
  mov dStep, eax
  mov ebx, eax
  m2m r4High_, $CReal4(0.4), eax                        ;A little above the ground [m]
  .while TRUE
    cvtsi2ss xmm0, ebx
    movss r4Age, xmm0
    comiss xmm0, [xsi].r4GoalSpan
    .break .if !CARRY?
    OCall xsi.AgeToZ, r4Age
    movss r4Z0, xmm0
    addss xmm0, $CReal4(2.5)                            ;Width of a line [m]
    movss r4Z1, xmm0
    SetFlat r4Zero, [xsi].r4Width, r4Z0, r4Z1, r4High_
    OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(256.0), $CReal4(256.0)
    add ebx, dStep
  .endw
  ;Mark
  m2m [xsi].Quad.r4B1, $CReal4(0.25), eax               ;Yellow
  m2m [xsi].Quad.r4G1, $CReal4(0.85), eax
  m2m [xsi].Quad.r4R1, $CReal4(1.00), eax
  m2m r4High_, $CReal4(0.8), eax
  m2m r4Z0, [xsi].r4MarkZ, eax
  movss xmm0, r4Z0
  addss xmm0, $CReal4(4.0)                              ;Width of the line [m]
  movss r4Z1, xmm0
  SetFlat r4Zero, [xsi].r4Width, r4Z0, r4Z1, r4High_
  OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(256.0), $CReal4(256.0)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.DrawLane
; Purpose:    Draw the ridge of a lane.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Lane.
; Return:     Nothing.

TintColor macro Item:req, Target:req                    ;;xdx -> color of the kind, pTint -> color of the change
  mov xcx, pTint
  movss xmm1, [xdx].LANDCOLOR.Item
  movss xmm0, [xcx].LANDCOLOR.Item
  subss xmm0, xmm1
  mulss xmm0, r4Tint
  addss xmm0, xmm1
  mulss xmm0, r4Bright
  movss [xsi].Quad.Target, xmm0
endm

Method MemLand.DrawLane, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dLane:DWORD
  local r4X0:REAL4, r4X1:REAL4, r4Y0:REAL4, r4Y1:REAL4, r4Z0:REAL4, r4Z1:REAL4, r4Zero:REAL4, pTint:POINTER
  local r4Tint:REAL4, dRow:DWORD, bLeft:DWORD, bRight:DWORD, r4CamX:REAL4, r4CamZ:REAL4, r4Bright:REAL4, pBase:POINTER, dLast:DWORD
  local r4Mark0:REAL4, r4Mark1:REAL4

  SetObject xsi
  m2z r4Zero
  mov xcx, pCam
  m2m r4CamX, [xcx].$Obj(D3RasterCamera).Displacement.r4X, eax
  m2m r4CamZ, [xcx].$Obj(D3RasterCamera).Displacement.r4Z, eax
  mov xcx, [xsi].pScan
  mov eax, [xcx].$Obj(MemScan).dRows
  dec eax
  mov dLast, eax
  imul eax, dLane, sizeof MEMLANE
  lea xbx, [xcx].$Obj(MemScan).Lanes
  add xbx, xax
  imul eax, dLane, MEM_ROWS*sizeof(REAL4)
  lea xdi, [xsi].r4High                                 ;-> heights of this lane
  add xdi, xax

  ;Sides. A quarter of the lane is free
  movss xmm1, [xbx].MEMLANE.r4Wide
  mulss xmm1, $CReal4(0.375)                            ;Half of 3/4
  movss xmm0, [xbx].MEMLANE.r4X
  movss xmm2, xmm0
  subss xmm0, xmm1
  addss xmm2, xmm1
  movss r4X0, xmm0
  movss r4X1, xmm2
  mov bLeft, FALSE
  mov bRight, FALSE
  movss xmm1, r4CamX
  comiss xmm1, xmm0
  .if CARRY?
    mov bLeft, TRUE
  .endif
  comiss xmm1, xmm2
  .if !CARRY?
    mov bRight, TRUE
  .endif

  mov eax, [xbx].MEMLANE.dKind
  imul eax, eax, sizeof LANDCOLOR
  lea xcx, KindColors
  .if [xsi].bContrast != FALSE
    lea xcx, KindContrast
  .endif
  add xcx, xax
  mov pBase, xcx
  m2m r4Bright, r4MtOne, eax
  mov eax, dLane
  .if eax == [xsi].dHover
    m2m r4Bright, $CReal4(1.3), eax                     ;Below the pointer: brighter
    .if [xsi].bContrast != FALSE
      m2m r4Bright, $CReal4(0.6), eax                   ;These colors can only become darker
    .endif
  .endif

  mov dRow, 0
  .while TRUE
    mov eax, dRow
    .break .if eax >= dLast
    m2m r4Y0, [xdi + 4*xax], ecx
    m2m r4Y1, [xdi + 4*xax + 4], ecx
    m2m r4Z0, [xsi + 4*xax].$Obj(MemLand).r4RowZ, ecx
    m2m r4Z1, [xsi + 4*xax + 4].$Obj(MemLand).r4RowZ, ecx
    movss xmm0, r4Z1
    subss xmm0, r4Z0
    comiss xmm0, $CReal4(0.01)                          ;Still without a length
    jb @@Next
    mov eax, r4Y0
    or eax, r4Y1
    jz @@Next                                           ;Empty at this time

    ;Color: the more it rises, the more orange
    lea xcx, RiseColor
    .if [xsi].bContrast != FALSE
      lea xcx, RiseContrast
    .endif
    movss xmm0, r4Y0
    subss xmm0, r4Y1
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if CARRY?
      lea xcx, FallColor
      .if [xsi].bContrast != FALSE
        lea xcx, FallContrast
      .endif
    .endif
    mov pTint, xcx
    andps xmm0, OWORD ptr Mt16Abs
    mulss xmm0, $CReal4(0.6)                            ;Full color at 1.6 m per step
    subss xmm0, $CReal4(0.03)                           ;Nothing below 5 cm
    maxss xmm0, xmm1
    minss xmm0, $CReal4(0.95)
    movss r4Tint, xmm0
    mov xdx, pBase
    for Pair, <<r4Blue, r4B1>, <r4Green, r4G1>, <r4Red, r4R1>>
      TintColor Pair
    endm

    ;Top
    SetPoint 0, r4X0, r4Z0, r4Y0
    SetPoint 1, r4X0, r4Z1, r4Y1
    SetPoint 2, r4X1, r4Z1, r4Y1
    SetPoint 3, r4X1, r4Z0, r4Y0
    OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(305.0), $CReal4(290.0)
    .if bLeft != FALSE
      SetPoint 0, r4X0, r4Z1, r4Zero
      SetPoint 1, r4X0, r4Z1, r4Y1
      SetPoint 2, r4X0, r4Z0, r4Y0
      SetPoint 3, r4X0, r4Z0, r4Zero
      OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(120.0), $CReal4(225.0)
    .elseif bRight != FALSE
      SetPoint 0, r4X1, r4Z0, r4Zero
      SetPoint 1, r4X1, r4Z0, r4Y0
      SetPoint 2, r4X1, r4Z1, r4Y1
      SetPoint 3, r4X1, r4Z1, r4Zero
      OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(90.0), $CReal4(170.0) ;In the shadow
    .endif
  @@Next:
    inc dRow
  .endw

  ;Front and back end
  mov xdx, pBase
  m2z r4Tint
  mov pTint, xdx
  for Pair, <<r4Blue, r4B1>, <r4Green, r4G1>, <r4Red, r4R1>>
    TintColor Pair
  endm
  m2m r4Y0, [xdi], eax
  m2m r4Z0, [xsi].r4RowZ, eax
  movss xmm0, r4CamZ
  comiss xmm0, r4Z0
  .if CARRY? && r4Y0 != 0
    SetPoint 0, r4X0, r4Z0, r4Zero
    SetPoint 1, r4X0, r4Z0, r4Y0
    SetPoint 2, r4X1, r4Z0, r4Y0
    SetPoint 3, r4X1, r4Z0, r4Zero
    OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(130.0), $CReal4(250.0)
  .endif
  mov eax, dLast
  m2m r4Y1, [xdi + 4*xax], ecx
  m2m r4Z1, [xsi + 4*xax].$Obj(MemLand).r4RowZ, ecx
  movss xmm0, r4CamZ
  comiss xmm0, r4Z1
  .if !CARRY? && r4Y1 != 0
    SetPoint 0, r4X1, r4Z1, r4Zero
    SetPoint 1, r4X1, r4Z1, r4Y1
    SetPoint 2, r4X0, r4Z1, r4Y1
    SetPoint 3, r4X0, r4Z1, r4Zero
    OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(100.0), $CReal4(180.0)
  .endif

  ;Mark: a line across the ridge
  mov xcx, [xsi].pScan
  mov eax, [xcx].$Obj(MemScan).dMarkRow
  .if eax < dLast
    movss xmm0, [xdi + 4*xax]
    maxss xmm0, [xdi + 4*xax + 4]
    addss xmm0, r4MtOne                                 ;Above the ridge and above the line on the ground [m]
    movss r4Mark0, xmm0
    m2m [xsi].Quad.r4B1, $CReal4(0.25), eax             ;Yellow like the line on the ground
    m2m [xsi].Quad.r4G1, $CReal4(0.85), eax
    m2m [xsi].Quad.r4R1, $CReal4(1.00), eax
    movss xmm0, [xsi].r4MarkZ
    addss xmm0, $CReal4(4.0)                            ;The same width [m]
    movss r4Mark1, xmm0
    SetFlat r4X0, r4X1, [xsi].r4MarkZ, r4Mark1, r4Mark0
    OCall xsi.AddQuad, pCam, TEX_PLAIN, $CReal4(256.0), $CReal4(256.0)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.DrawSky
; Purpose:    Draw the evening sky, a ring around the landscape.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

SKY_SIDES           equ   20
LAND_SIDES          equ   30

SkyColor macro Red:req, Green:req, Blue:req             ;;0..255
  m2m [xsi].Quad.r4B1, $CReal4(Blue), eax
  m2m [xsi].Quad.r4G1, $CReal4(Green), eax
  m2m [xsi].Quad.r4R1, $CReal4(Red), eax
endm

Method MemLand.DrawSky, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local dSide:DWORD, dRing:DWORD, r4Angle:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Y0:REAL4, r4Y1:REAL4, r4Lower:REAL4, r4Upper:REAL4

  SetObject xsi
  mov xdi, pCam
  mov dRing, 0
  .while dRing < 2
    .if dRing == 0
      m2m r4Y0, $CReal4(-3000.0), eax                   ;Horizon
      m2m r4Y1, $CReal4(3400.0), eax                    ;Ring at the horizon: up to this height [m]
      m2m r4Lower, $CReal4(1.0), eax
      m2m r4Upper, $CReal4(0.40), eax
    .else
      m2m r4Y0, $CReal4(3400.0), eax                    ;Second ring, above it
      m2m r4Y1, $CReal4(14000.0), eax
      m2m r4Lower, $CReal4(0.40), eax
      m2m r4Upper, $CReal4(0.16), eax
    .endif
    SkyColor 92.0, 112.0, 164.0                         ;92, 112, 164 = horizon, see dHazeColor
    mov dSide, 0
    .while dSide < SKY_SIDES
      xor ebx, ebx
      .while ebx < 4
        mov eax, dSide
        .if ebx >= 2
          inc eax
        .endif
        cvtsi2ss xmm0, eax
        mulss xmm0, $CReal4(0.314159265)                ;2*pi/SKY_SIDES
        movss r4Angle, xmm0
        SinCos r4Angle, r4Sin, r4Cos
        imul eax, ebx, sizeof D3TEXVERTEX
        lea xcx, [xsi].Quad
        add xcx, xax
        movss xmm0, r4Sin
        mulss xmm0, $CReal4(14000.0)                    ;Distance of the sky [m]
        addss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
        movss [xcx].D3TEXVERTEX.r4X, xmm0
        movss xmm0, r4Cos
        mulss xmm0, $CReal4(14000.0)                    ;The same
        addss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
        movss [xcx].D3TEXVERTEX.r4Z, xmm0
        m2m [xcx].D3TEXVERTEX.r4Y, r4Y0, eax
        .if ebx == 1 || ebx == 2
          m2m [xcx].D3TEXVERTEX.r4Y, r4Y1, eax
        .endif
        inc ebx
      .endw
      OCall xsi.AddQuad, xdi, TEX_PLAIN, r4Lower, r4Upper
      inc dSide
    .endw
    inc dRing
  .endw

  ;Dark land around the landscape
  SkyColor 0.10, 0.12, 0.16
  xor ebx, ebx
  .while ebx < LAND_SIDES*LAND_SIDES
    mov eax, ebx
    xor edx, edx
    mov ecx, LAND_SIDES
    div ecx
    mov dSide, eax
    mov dRing, edx
    for Corner, <0, 1, 2, 3>
      mov eax, dRing
      mov ecx, dSide
      if Corner ge 2
        inc eax
      endif
      if (Corner eq 1) or (Corner eq 2)
        inc ecx
      endif
      sub eax, LAND_SIDES/2
      sub ecx, LAND_SIDES/2
      cvtsi2ss xmm0, eax
      mulss xmm0, $CReal4(500.0)                        ;Size of a piece of the land [m]
      addss xmm0, $CReal4(600.0)                        ;600, 420 = middle of the landscape
      movss [xsi + Corner*sizeof(D3TEXVERTEX)].$Obj(MemLand).Quad.r4X, xmm0
      cvtsi2ss xmm0, ecx
      mulss xmm0, $CReal4(500.0)
      addss xmm0, $CReal4(420.0)
      movss [xsi + Corner*sizeof(D3TEXVERTEX)].$Obj(MemLand).Quad.r4Z, xmm0
      m2m [xsi + Corner*sizeof(D3TEXVERTEX)].$Obj(MemLand).Quad.r4Y, $CReal4(-6.0), eax ;Below the landscape
    endm
    OCall xsi.AddQuad, xdi, TEX_PLAIN, $CReal4(256.0), $CReal4(256.0)
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.Flush
; Purpose:    Give the collected quads to the camera.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: TEX_xxx.
; Return:     Nothing.

Method MemLand.Flush, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dTex:DWORD
  local dVerts:DWORD, dTris:DWORD, pTexture:POINTER

  SetObject xsi
  mov eax, dTex
  m2m pTexture, [xsi + sizeof(POINTER)*xax].$Obj(MemLand).pTextures, xcx
  imul eax, dTex, sizeof LANDBATCH
  lea xbx, [xsi].Batches
  add xbx, xax
  mov eax, [xbx].LANDBATCH.dQuads
  .if eax != 0
    add eax, eax
    mov dTris, eax
    add eax, eax
    mov dVerts, eax
    mov xdi, pCam
    OCall xdi::D3RasterCamera.DrawMesh, [xbx].LANDBATCH.pCorners, dVerts, [xsi].pIndices, dTris, pTexture
    mov [xbx].LANDBATCH.dQuads, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> MemScan.
; Return:     Nothing. pIndices = NULL if it failed.

Method MemLand.Init, uses xbx xdi xsi, pOwner:POINTER, pMemScan:$ObjPtr(MemScan)
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pScan, pMemScan, xax
  mov [xsi].pIndices, $invoke(VirtualAlloc, NULL, LAND_QUADS*(6*2 + TEX_COUNT*4*sizeof(D3TEXVERTEX)) + 64, \
                                            MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
  .if xax == NULL
    ExitMethod
  .endif
  mov xdi, xax
  lea xcx, [xax + LAND_QUADS*6*2]                       ;Divisible by 16
  lea xbx, [xsi].Batches
  mov [xbx].LANDBATCH.pCorners, xcx
  mov [xbx].LANDBATCH.dQuads, 0
  xor ecx, ecx
  .while ecx < 4*LAND_QUADS
    for Item, <0, 1, 2, 0, 2, 3>
      lea eax, [xcx + Item]
      mov WORD ptr [xdi], ax
      add xdi, 2
    endm
    add ecx, 4
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.Move
; Purpose:    Move everything toward its place.
; Arguments:  Arg1: Time step [s].
; Return:     Nothing. bMoving = FALSE when all places are reached.

MoveTo macro Value:req, Goal_:req                       ;;The movement ends when 0.2 % of the goal are left
  local @@Far, @@Ready
  movss xmm0, Goal_
  movss xmm3, xmm0
  andps xmm3, OWORD ptr Mt16Abs
  mulss xmm3, $CReal4(0.005)
  maxss xmm3, r4LdSmall
  subss xmm0, Value
  movss xmm2, xmm0
  andps xmm2, OWORD ptr Mt16Abs
  comiss xmm2, xmm3
  ja @@Far
  m2m Value, Goal_, eax
  jmp @@Ready
@@Far:
  mulss xmm0, r4Part
  addss xmm0, Value
  movss Value, xmm0
  mov [xsi].bMoving, TRUE
@@Ready:
endm

Method MemLand.Move, uses xbx xsi, r4Time:REAL4
  local r4Part:REAL4

  SetObject xsi
  mov [xsi].bMoving, FALSE
  .if [xsi].r4Slide != 0
    movss xmm1, r4Time
    mulss xmm1, [xsi].r4SlideAll
    divss xmm1, r4LdSlide
    movss xmm0, [xsi].r4Slide
    subss xmm0, xmm1
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    movss [xsi].r4Slide, xmm0
    mov [xsi].bMoving, TRUE
  .endif
  movss xmm0, r4Time
  mulss xmm0, $CReal4(12.0)                             ;Speed [1/s]
  minss xmm0, r4MtOne
  maxss xmm0, r4MtTiny
  movss r4Part, xmm0
  MoveTo [xsi].r4Span, [xsi].r4GoalSpan
  MoveTo [xsi].r4Size, [xsi].r4GoalSize
  MoveTo [xsi].r4Grow, [xsi].r4GoalGrow
  MoveTo [xsi].r4Mode, [xsi].r4GoalMode
  mov xcx, [xsi].pScan
  lea xcx, [xcx].$Obj(MemScan).Lanes
  mov ebx, LANE_COUNT
  .while ebx != 0
    .if [xcx].MEMLANE.bUsed != FALSE
      MoveTo [xcx].MEMLANE.r4X, [xcx].MEMLANE.r4GoalX
      MoveTo [xcx].MEMLANE.r4Wide, [xcx].MEMLANE.r4GoalWide
    .endif
    add xcx, sizeof MEMLANE
    dec ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.Pick
; Purpose:    Find the ridge below a point of the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: x.
;             Arg3: y.
; Return:     eax = lane, -1 = none. bHit = TRUE: Hit is the point on the ridge or on the ground.
; Note:       Each piece of a ridge is treated as a box with its average height.

PickPart macro AxisName:req, From_:req, To_:req         ;;xmm4 = entry, xmm5 = exit
  movss xmm0, From_
  subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.AxisName
  mulss xmm0, Inverse.AxisName
  movss xmm1, To_
  subss xmm1, [xdi].$Obj(D3RasterCamera).Displacement.AxisName
  mulss xmm1, Inverse.AxisName
  movss xmm2, xmm0
  minss xmm2, xmm1
  maxss xmm0, xmm1
  maxss xmm4, xmm2
  minss xmm5, xmm0
endm

Method MemLand.Pick, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), sdX:SDWORD, sdY:SDWORD
  local Ray:D3Vector, Inverse:D3Vector, r4Across:REAL4, r4Up:REAL4, r4Nearest:REAL4, dBest:DWORD, dLane:DWORD, dRow:DWORD, dLast:DWORD
  local r4X0:REAL4, r4X1:REAL4, r4Y1:REAL4, r4Zero:REAL4, r4Enter:REAL4, r4Leave:REAL4

  SetObject xsi
  mov xdi, pCam
  cvtsi2ss xmm0, sdX
  addss xmm0, xmm0
  cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
  subss xmm0, xmm1
  cvtsi2ss xmm2, [xdi].$Obj(D3RasterCamera).dSizeY
  divss xmm0, xmm2
  mulss xmm0, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Across, xmm0
  cvtsi2ss xmm0, sdY
  addss xmm0, xmm0
  subss xmm2, xmm0
  cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeY
  divss xmm2, xmm1
  mulss xmm2, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Up, xmm2
  VMad Ray, [xdi].$Obj(D3RasterCamera).VectronZ.Vt, [xdi].$Obj(D3RasterCamera).VectronX.Vt, r4Across
  VMad Ray, Ray, [xdi].$Obj(D3RasterCamera).VectronY.Vt, r4Up
  VNormal Ray
  for Item, <r4X, r4Y, r4Z>
    movss xmm0, Ray.Item
    movss xmm1, xmm0
    andps xmm1, OWORD ptr Mt16Abs
    comiss xmm1, r4MtTiny
    .if CARRY?
      movss xmm0, r4MtTiny
    .endif
    movss xmm1, r4MtOne
    divss xmm1, xmm0
    movss Inverse.Item, xmm1
  endm
  mov [xsi].bHit, FALSE
  mov dBest, -1
  m2z r4Zero
  m2m r4Nearest, $CReal4(5000.0), eax                   ;Longest way [m], more than the farthest view
  ;Ground
  movss xmm0, Ray.r4Y
  comiss xmm0, $CReal4(-0.0001)
  .if CARRY?
    xorps xmm1, xmm1
    subss xmm1, [xdi].$Obj(D3RasterCamera).Displacement.r4Y
    divss xmm1, xmm0
    comiss xmm1, r4Nearest
    .if CARRY?
      movss r4Nearest, xmm1
      mov [xsi].bHit, TRUE
    .endif
  .endif

  mov xcx, [xsi].pScan
  mov eax, [xcx].$Obj(MemScan).dRows
  .if eax != 0
    dec eax
  .endif
  mov dLast, eax
  lea xbx, [xcx].$Obj(MemScan).Lanes
  mov dLane, 0
  .while dLane < LANE_COUNT
    .if [xbx].MEMLANE.bUsed != FALSE
      movss xmm1, [xbx].MEMLANE.r4Wide
      mulss xmm1, $CReal4(0.375)                        ;See DrawLane
      movss xmm0, [xbx].MEMLANE.r4X
      movss xmm2, xmm0
      subss xmm0, xmm1
      addss xmm2, xmm1
      movss r4X0, xmm0
      movss r4X1, xmm2
      ;Box around the whole ridge
      xorps xmm4, xmm4
      movss xmm5, r4LdBig
      PickPart r4X, r4X0, r4X1
      movss r4Enter, xmm4
      movss r4Leave, xmm5
      mov eax, dLane
      m2m r4Y1, [xsi + 4*xax].$Obj(MemLand).r4Peak, ecx
      PickPart r4Y, r4Zero, r4Y1
      PickPart r4Z, r4Zero, [xsi].r4Depth
      comiss xmm5, xmm4
      .if !CARRY?
        imul eax, dLane, MEM_ROWS*sizeof(REAL4)
        lea xdx, [xsi].r4High
        add xdx, xax
        mov dRow, 0
        .while TRUE
          mov ecx, dRow
          .break .if ecx >= dLast
          movss xmm0, REAL4 ptr [xdx + 4*xcx]
          addss xmm0, REAL4 ptr [xdx + 4*xcx + 4]
          mulss xmm0, r4MtHalf
          movss r4Y1, xmm0
          movss xmm4, r4Enter
          movss xmm5, r4Leave
          PickPart r4Y, r4Zero, r4Y1
          PickPart r4Z, [xsi + 4*xcx].$Obj(MemLand).r4RowZ, [xsi + 4*xcx + 4].$Obj(MemLand).r4RowZ
          comiss xmm5, xmm4
          .if !CARRY?
            comiss xmm4, r4Nearest
            .if CARRY?
              movss r4Nearest, xmm4
              m2m dBest, dLane, eax
              m2m [xsi].dHitRow, dRow, eax
              mov [xsi].bHit, TRUE
            .endif
          .endif
          inc dRow
        .endw
      .endif
    .endif
    add xbx, sizeof MEMLANE
    inc dLane
  .endw
  m2m [xsi].r4HitWay, r4Nearest, eax
  VMad [xsi].Hit, [xdi].$Obj(D3RasterCamera).Displacement, Ray, r4Nearest
  ;The nearer one of the two rows
  .if dBest != -1
    mov ecx, [xsi].dHitRow
    movss xmm0, [xsi + 4*xcx].$Obj(MemLand).r4RowZ
    addss xmm0, [xsi + 4*xcx + 4].$Obj(MemLand).r4RowZ
    mulss xmm0, r4MtHalf
    comiss xmm0, [xsi].Hit.r4Z
    .if CARRY?
      inc [xsi].dHitRow
    .endif
  .endif
  mov eax, dBest
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.Place
; Purpose:    Calculate the places and heights of all rows.
; Arguments:  None.
; Return:     Nothing.

Method MemLand.Place, uses xbx xdi xsi
  local dLane:DWORD, dRow:DWORD, r4Age:REAL4, r4Bytes:REAL4, r4Part:REAL4, r4Top:REAL4

  SetObject xsi
  mov xdi, [xsi].pScan
  xor ebx, ebx
  .while ebx < [xdi].$Obj(MemScan).dRows
    mov eax, [xdi].$Obj(MemScan).dTicks[0]
    sub eax, [xdi + 4*xbx].$Obj(MemScan).dTicks
    cvtsi2ss xmm0, eax
    movss r4Age, xmm0
    OCall xsi.AgeToZ, r4Age
    movss [xsi + 4*xbx].$Obj(MemLand).r4RowZ, xmm0
    inc ebx
  .endw
  mov eax, [xdi].$Obj(MemScan).dTicks[0]
  sub eax, [xdi].$Obj(MemScan).dMarkTick
  cvtsi2ss xmm0, eax
  movss r4Age, xmm0
  OCall xsi.AgeToZ, r4Age
  movss [xsi].r4MarkZ, xmm0

  movss xmm0, r4MtOne                                   ;The front end moves to its new height
  movss xmm1, [xsi].r4Slide
  divss xmm1, [xsi].r4SlideAll
  subss xmm0, xmm1
  movss r4Part, xmm0
  lea xbx, [xdi].$Obj(MemScan).Lanes
  lea xdi, [xsi].r4High
  mov dLane, 0
  .while dLane < LANE_COUNT
    m2z r4Top
    .if [xbx].MEMLANE.bUsed != FALSE
      mov dRow, 0
      .while TRUE
        mov ecx, dRow
        mov xax, [xsi].pScan
        .break .if ecx >= [xax].$Obj(MemScan).dRows
        movss xmm0, [xbx + 4*xcx].MEMLANE.r4Bytes
        .if ecx == 0
          mov eax, dLane
          movss xmm1, [xsi + 4*xax].$Obj(MemLand).r4Front
          subss xmm0, xmm1
          mulss xmm0, r4Part
          addss xmm0, xmm1
        .endif
        movss r4Bytes, xmm0
        ;Size
        sqrtss xmm1, xmm0
        mulss xmm1, [xsi].r4Size
        ;Growth
        subss xmm0, [xbx].MEMLANE.r4Mark
        mulss xmm0, [xsi].r4Grow
        addss xmm0, r4LdPlain
        maxss xmm0, r4MtOne
        minss xmm0, $CReal4(400.0)                      ;Only during a movement [m]
        ;Between both
        subss xmm0, xmm1
        mulss xmm0, [xsi].r4Mode
        addss xmm0, xmm1
        .if r4Bytes == 0
          xorps xmm0, xmm0
        .else
          maxss xmm0, r4MtHalf                          ;A small one can be seen too [m]
        .endif
        movss REAL4 ptr [xdi + 4*xcx], xmm0
        maxss xmm0, r4Top
        movss r4Top, xmm0
        inc dRow
      .endw
    .endif
    mov eax, dLane
    m2m [xsi + 4*xax].$Obj(MemLand).r4Peak, r4Top, ecx
    add xdi, MEM_ROWS*sizeof(REAL4)
    add xbx, sizeof MEMLANE
    inc dLane
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.TimeStep
; Purpose:    Choose the distance between the time lines: not more than 8 of them.
; Arguments:  None.
; Return:     eax = distance [ms].

Method MemLand.TimeStep, uses xsi
  local dSpan:DWORD

  SetObject xsi
  cvttss2si eax, [xsi].r4GoalSpan
  mov dSpan, eax
  xor ecx, ecx
  lea xdx, TimeSteps
  .while ecx < LAND_STEPS - 1
    imul eax, DWORD ptr [xdx + 4*xcx], 8*1000
    .break .if eax >= dSpan
    inc ecx
  .endw
  imul eax, DWORD ptr [xdx + 4*xcx], 1000
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemLand.Update
; Purpose:    There is a new sample or a new mark: set the goals of the movement.
; Arguments:  Arg1: TRUE: no movement, another program is shown.
; Return:     Nothing.

Method MemLand.Update, uses xbx xdi xsi, bNow:DWORD
  local dUsed:DWORD, r4Wide:REAL4, r4At:REAL4, r4Most:REAL4, r4Grown:REAL4

  SetObject xsi
  mov xdi, [xsi].pScan
  mov eax, [xdi].$Obj(MemScan).dTicks[0]
  mov ecx, eax
  sub ecx, [xsi].dLastTick
  mov [xsi].dLastTick, eax
  .if bNow == FALSE && ecx != 0
    cvtsi2ss xmm0, ecx
    movss [xsi].r4SlideAll, xmm0
    movss [xsi].r4Slide, xmm0
  .elseif bNow != FALSE
    m2z [xsi].r4Slide
    m2m [xsi].r4SlideAll, r4MtOne, eax
  .endif

  ;Size, growth and number of the lanes
  mov dUsed, 0
  m2m r4Most, r4MtOne, eax
  m2m r4Grown, $CReal4(1048576.0), eax                  ;Small changes stay small: at least 1 MB
  lea xbx, [xdi].$Obj(MemScan).Lanes
  xor ecx, ecx
  .while ecx < LANE_COUNT
    m2m [xsi + 4*xcx].$Obj(MemLand).r4Front, [xsi + 4*xcx].$Obj(MemLand).r4Last, eax
    m2m [xsi + 4*xcx].$Obj(MemLand).r4Last, [xbx].MEMLANE.r4Bytes, eax
    .if bNow != FALSE
      mov [xsi + 4*xcx].$Obj(MemLand).r4Front, eax
    .endif
    .if [xbx].MEMLANE.bUsed != FALSE
      inc dUsed
      xor edx, edx
      .while edx < [xdi].$Obj(MemScan).dRows
        movss xmm0, [xbx + 4*xdx].MEMLANE.r4Bytes
        movss xmm1, xmm0
        maxss xmm1, r4Most
        movss r4Most, xmm1
        subss xmm0, [xbx].MEMLANE.r4Mark
        maxss xmm0, r4Grown
        movss r4Grown, xmm0
        inc edx
      .endw
    .else
      m2z [xbx].MEMLANE.r4Wide                          ;Begins as a line
    .endif
    add xbx, sizeof MEMLANE
    inc ecx
  .endw
  movss xmm0, r4LdTop
  sqrtss xmm1, r4Most
  divss xmm0, xmm1
  movss [xsi].r4GoalSize, xmm0
  movss xmm0, r4LdTop
  subss xmm0, r4LdPlain
  divss xmm0, r4Grown
  movss [xsi].r4GoalGrow, xmm0

  ;Time: at least 30 seconds
  mov eax, [xdi].$Obj(MemScan).dRows
  .if eax != 0
    dec eax
  .endif
  mov ecx, [xdi].$Obj(MemScan).dTicks[0]
  sub ecx, [xdi + 4*xax].$Obj(MemScan).dTicks
  cvtsi2ss xmm0, ecx
  maxss xmm0, $CReal4(30000.0)
  movss [xsi].r4GoalSpan, xmm0

  ;Places of the lanes, in the middle of the ground
  .if dUsed != 0
    cvtsi2ss xmm1, dUsed
    movss xmm0, [xsi].r4Width
    subss xmm0, $CReal4(20.0)                           ;Margin at both sides [m]
    divss xmm0, xmm1
    minss xmm0, $CReal4(95.0)                           ;Widest lane [m]
    movss r4Wide, xmm0
    mulss xmm0, xmm1
    movss xmm1, [xsi].r4Width
    subss xmm1, xmm0
    addss xmm1, r4Wide
    mulss xmm1, r4MtHalf
    movss r4At, xmm1
    lea xbx, [xdi].$Obj(MemScan).Lanes
    mov ecx, LANE_COUNT
    .while ecx != 0
      .if [xbx].MEMLANE.bUsed != FALSE
        m2m [xbx].MEMLANE.r4GoalX, r4At, eax
        m2m [xbx].MEMLANE.r4GoalWide, r4Wide, eax
        .if bNow != FALSE || [xbx].MEMLANE.r4Wide == 0
          m2m [xbx].MEMLANE.r4X, r4At, eax
        .endif
        .if bNow != FALSE
          m2m [xbx].MEMLANE.r4Wide, r4Wide, eax
        .endif
        movss xmm0, r4At
        addss xmm0, r4Wide
        movss r4At, xmm0
      .endif
      add xbx, sizeof MEMLANE
      dec ecx
    .endw
  .endif
  .if bNow != FALSE
    for Item, <Span, Size, Grow, Mode>
      m2m [xsi].r4&Item, [xsi].r4Goal&Item, eax
    endm
  .endif
  mov [xsi].bMoving, TRUE
MethodEnd
