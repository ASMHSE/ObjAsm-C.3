; ==================================================================================================
; Title:      Canyon3D_Models.inc
; Author:     G. Friedrich
; Version:    See Canyon3D.asm
; Purpose:    Shapes of the jets, enemies, buildings and plants.
; Notes:      - The shapes are made by Res\Canyon3D_Models.py. The resource MODELS contains them.
;             - Draw calculates place and light of all corners and gives them to the camera.
; ==================================================================================================


CanyonModelsID      equ   900022                        ;Used only in this application

MODELHEADER struc
  dVerts        DWORD     ?
  dTris         DWORD     ?
  dVertOffset   DWORD     ?
  dIndexOffset  DWORD     ?
  r4Radius      REAL4     ?
MODELHEADER ends

MODELVERTEX struc
  Pos           D3Vector  {}
  r4U           REAL4     ?
  Nrm           D3Vector  {}
  r4V           REAL4     ?
  r4Blue        REAL4     ?
  r4Green       REAL4     ?
  r4Red         REAL4     ?
  r4Glow        REAL4     ?
MODELVERTEX ends

;Place and direction of a model
MODELPOSE struc
  Pos           D3Vector  {}
  AxisX         D3Vector  {}                            ;To the right, length 1
  AxisY         D3Vector  {}                            ;Up
  AxisZ         D3Vector  {}                            ;Ahead
  Scale         D3Vector  {}                            ;Size factors along the axes
  r4Flash       REAL4     ?                             ;0..1: white after a hit
  r4TintB       REAL4     ?                             ;Color factors
  r4TintG       REAL4     ?
  r4TintR       REAL4     ?
MODELPOSE ends

Object CanyonModels, CanyonModelsID, Primer
  RedefineMethod  Done
  VirtualMethod   CastShadow,       $ObjPtr(SceneLight), DWORD, POINTER, REAL4
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), DWORD, POINTER
  VirtualMethod   HitLine,          DWORD, POINTER, POINTER, POINTER
  RedefineMethod  Init,             POINTER
  VirtualMethod   SetLight,         POINTER

  DefineVariable  pData,            POINTER,      NULL    ;Resource
  DefineVariable  pCorners,         POINTER,      NULL    ;Work memory, D3TEXVERTEX
  DefineVariable  pTexture,         POINTER,      NULL    ;Metal
  DefineVariable  pRock,            POINTER,      NULL    ;Stones and arches
  DefineVariable  Sun,              D3Vector,     {}
  DefineVariable  SunLight,         LANDCOLOR,    {}
  DefineVariable  Ambient,          LANDCOLOR,    {}
  DefineVariable  SkyColor,         LANDCOLOR,    {}      ;Reflected by paint and glass
  DefineVariable  LandColor,        LANDCOLOR,    {}
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  PoseAngles
; Purpose:    Set the axes of a pose.
; Arguments:  Arg1: -> MODELPOSE.
;             Arg2: Yaw, 0 = north, positive = to the right.
;             Arg3: Pitch, positive = nose up.
;             Arg4: Roll, positive = right wing down.
; Return:     Nothing.

PoseAngles proc uses xbx, pPose:POINTER, r4Yaw:REAL4, r4Pitch:REAL4, r4Roll:REAL4
  local r4SinY:REAL4, r4CosY:REAL4, r4SinP:REAL4, r4CosP:REAL4, r4SinR:REAL4, r4CosR:REAL4, Side:D3Vector, Top:D3Vector

  mov xbx, pPose
  SinCos r4Yaw, r4SinY, r4CosY
  SinCos r4Pitch, r4SinP, r4CosP
  SinCos r4Roll, r4SinR, r4CosR
  movss xmm0, r4SinY
  mulss xmm0, r4CosP
  movss [xbx].MODELPOSE.AxisZ.r4X, xmm0
  m2m [xbx].MODELPOSE.AxisZ.r4Y, r4SinP, eax
  movss xmm0, r4CosY
  mulss xmm0, r4CosP
  movss [xbx].MODELPOSE.AxisZ.r4Z, xmm0
  m2m Side.r4X, r4CosY, eax
  m2z Side.r4Y
  movss xmm0, r4SinY
  xorps xmm0, OWORD ptr Mt16Sign
  movss Side.r4Z, xmm0
  VCross Top, [xbx].MODELPOSE.AxisZ, Side
  for Axis_, <r4X, r4Y, r4Z>
    movss xmm0, Side.Axis_
    mulss xmm0, r4CosR
    movss xmm1, Top.Axis_
    mulss xmm1, r4SinR
    subss xmm0, xmm1
    movss [xbx].MODELPOSE.AxisX.Axis_, xmm0
    movss xmm0, Top.Axis_
    mulss xmm0, r4CosR
    movss xmm1, Side.Axis_
    mulss xmm1, r4SinR
    addss xmm0, xmm1
    movss [xbx].MODELPOSE.AxisY.Axis_, xmm0
  endm
  ret
PoseAngles endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PoseInit
; Purpose:    Set the place, the size and the normal colors of a pose.
; Arguments:  Arg1: -> MODELPOSE.
;             Arg2: -> D3Vector, place.
;             Arg3: Size factor.
; Return:     Nothing.

PoseInit proc pPose:POINTER, pPlace:POINTER, r4Factor:REAL4
  ?mov ecx, pPose
  ?mov edx, pPlace
  VCopy [xcx].MODELPOSE.Pos, [xdx].D3Vector
  movss xmm0, r4Factor
  movss [xcx].MODELPOSE.Scale.r4X, xmm0
  movss [xcx].MODELPOSE.Scale.r4Y, xmm0
  movss [xcx].MODELPOSE.Scale.r4Z, xmm0
  m2z [xcx].MODELPOSE.r4Flash
  movss xmm0, r4MtOne
  movss [xcx].MODELPOSE.r4TintB, xmm0
  movss [xcx].MODELPOSE.r4TintG, xmm0
  movss [xcx].MODELPOSE.r4TintR, xmm0
  ret
PoseInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PosePoint
; Purpose:    Calculate the place of a point of a model.
; Arguments:  Arg1: -> D3Vector, result.
;             Arg2: -> MODELPOSE.
;             Arg3-5: Point in the model.
; Return:     Nothing.

PosePoint proc uses xbx xdi, pResult:POINTER, pPose:POINTER, r4X:REAL4, r4Y:REAL4, r4Z:REAL4
  mov xdi, pResult
  mov xbx, pPose
  for Item, <X, Y, Z>
    movss xmm0, r4&Item
    mulss xmm0, [xbx].MODELPOSE.Scale.r4&Item
    movss r4&Item, xmm0
  endm
  VMad [xdi].D3Vector, [xbx].MODELPOSE.Pos, [xbx].MODELPOSE.AxisX, r4X
  VMad [xdi].D3Vector, [xdi].D3Vector, [xbx].MODELPOSE.AxisY, r4Y
  VMad [xdi].D3Vector, [xdi].D3Vector, [xbx].MODELPOSE.AxisZ, r4Z
  ret
PosePoint endp

; ==================================================================================================
;    CanyonModels implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CanyonModels.CastShadow
; Purpose:    Calculate the shadow of a model. SceneLight.Prepare must be called before.
; Arguments:  Arg1: -> SceneLight.
;             Arg2: MODEL_xxx.
;             Arg3: -> MODELPOSE.
;             Arg4: Strength, 0..1.
; Return:     Nothing.

Method CanyonModels.CastShadow, uses xbx xdi xsi, pLight:$ObjPtr(SceneLight), dModel:DWORD, pPose:POINTER, r4Strength:REAL4
  local Axes[4]:D3Vector, pVerts:POINTER, pIndices:POINTER, r4Meters:REAL4, dTris:DWORD

  SetObject xsi
  mov xax, pPose
  VCopy Axes[0], [xax].MODELPOSE.Pos
  for Item, <X, Y, Z>
    ItemPos = 12*@InStr(1, <XYZ>, <Item>)               ;;sizeof D3Vector = 12
    for Part, <r4X, r4Y, r4Z>
      movss xmm0, [xax].MODELPOSE.Axis&Item.Part
      mulss xmm0, [xax].MODELPOSE.Scale.r4&Item
      movss Axes[ItemPos].Part, xmm0
    endm
  endm
  mov xbx, [xsi].pData
  imul eax, dModel, sizeof MODELHEADER
  lea xdi, [xbx + xax + 4]
  mov eax, [xdi].MODELHEADER.dIndexOffset
  add xax, xbx
  mov pIndices, xax
  mov eax, [xdi].MODELHEADER.dVertOffset
  add xax, xbx
  mov pVerts, xax
  m2m dTris, [xdi].MODELHEADER.dTris, eax
  movss xmm0, [xdi].MODELHEADER.r4Radius
  mulss xmm0, $CReal4(3.4)                              ;Low sun: the shadow is longer than the shape
  movss r4Meters, xmm0
  mov xdi, pLight
  OCall xdi::SceneLight.MakeShadow, pVerts, sizeof MODELVERTEX, pIndices, dTris, addr Axes, r4Strength, r4Meters
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonModels.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method CanyonModels.Done, uses xsi
  SetObject xsi
  .if [xsi].pCorners != NULL
    invoke VirtualFree, [xsi].pCorners, 0, MEM_RELEASE
    m2z [xsi].pCorners
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonModels.Draw
; Purpose:    Add a model to the picture if it is in the view.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: MODEL_xxx.
;             Arg3: -> MODELPOSE.
; Return:     Nothing.

LoadAxis macro Reg:req, Vec:req                         ;;Reg = x y z 0
  movss Reg, REAL4 ptr Vec[8]
  shufps Reg, Reg, 11001111b                            ;;0 0 z 0
  movlps Reg, QWORD ptr Vec
endm

Method CanyonModels.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dModel:DWORD, pPose:POINTER
  local r4Range:REAL4, dVerts:DWORD, dTris:DWORD, pIndices:POINTER, r4Bright:REAL4
  local r4Color:XMMWORD, SkyTone:XMMWORD, LandTone:XMMWORD, Diff:D3Vector, Eye:D3Vector, Up:D3Vector, View:D3Vector, Half_:D3Vector
  local r4Kind:REAL4, pSurface:POINTER, r4NU:REAL4, r4NV:REAL4, r4Gloss:REAL4, r4Mirror:REAL4
  local PX:XMMWORD, PY:XMMWORD, PZ:XMMWORD, PP:XMMWORD, LX:XMMWORD, LS:XMMWORD, LA:XMMWORD, r4Lit:XMMWORD

  SetObject xsi
  mov xbx, [xsi].pData
  imul eax, dModel, sizeof MODELHEADER
  lea xdi, [xbx + xax + 4]
  mov xax, pPose
  movss xmm0, [xax].MODELPOSE.Scale.r4X
  maxss xmm0, [xax].MODELPOSE.Scale.r4Y
  maxss xmm0, [xax].MODELPOSE.Scale.r4Z
  mulss xmm0, [xdi].MODELHEADER.r4Radius
  movss r4Range, xmm0
  invoke CameraSees, pCam, pPose, r4Range
  .if eax == FALSE
    ExitMethod
  .endif
  m2m dVerts, [xdi].MODELHEADER.dVerts, eax
  m2m dTris, [xdi].MODELHEADER.dTris, eax
  mov eax, [xdi].MODELHEADER.dIndexOffset
  add xax, xbx
  mov pIndices, xax
  mov eax, [xdi].MODELHEADER.dVertOffset
  add xbx, xax                                          ;xbx -> MODELVERTEX

  mov xax, pPose
  ;Direction of the sun in the model
  VDot [xsi].Sun, [xax].MODELPOSE.AxisX
  movss REAL4 ptr LX[0], xmm0
  VDot [xsi].Sun, [xax].MODELPOSE.AxisY
  movss REAL4 ptr LX[4], xmm0
  VDot [xsi].Sun, [xax].MODELPOSE.AxisZ
  movss REAL4 ptr LX[8], xmm0
  m2z DWORD ptr LX[12]                                  ;Not used by the 4 value registers
  ;Camera and vertical direction in the model
  mov xcx, pCam
  VSub Diff, [xcx].$Obj(D3RasterCamera).Displacement, [xax].MODELPOSE.Pos
  for Item, <X, Y, Z>
    VDot Diff, [xax].MODELPOSE.Axis&Item
    movss Eye.r4&Item, xmm0
    m2m Up.r4&Item, [xax].MODELPOSE.Axis&Item.r4Y, ecx
  endm
  for Item, <X, Y, Z>
    LoadAxis xmm0, [xax].MODELPOSE.Axis&Item
    movss xmm1, [xax].MODELPOSE.Scale.r4&Item
    shufps xmm1, xmm1, 0
    mulps xmm0, xmm1
    movups P&Item, xmm0
  endm
  LoadAxis xmm0, [xax].MODELPOSE.Pos
  movups PP, xmm0
  ;Light: factor 1.12*256 for the mean brightness of the texture
  for Item, <Blue, Green, Red>
    ItemPos = (@InStr(1, <Blue Green Red>, <Item>) + 1)/6*4
    movss xmm0, [xsi].SunLight.r4&Item
    mulss xmm0, $CReal4(286.0)
    movss REAL4 ptr LS[ItemPos], xmm0
    movss xmm0, [xsi].Ambient.r4&Item
    mulss xmm0, $CReal4(286.0)
    movss REAL4 ptr LA[ItemPos], xmm0
  endm
  m2m pSurface, [xsi].pTexture, xcx
  m2m r4Kind, $CReal4(128.0), ecx                       ;MAT_MODEL
  .if dModel == MODEL_ARCH || dModel == MODEL_SPIRES || dModel == MODEL_BOULDER
    m2m pSurface, [xsi].pRock, xcx
    m2m r4Kind, $CReal4(92.0), ecx                      ;MAT_ROCK
  .endif
  LoadAxis xmm0, [xsi].SkyColor
  movups SkyTone, xmm0
  LoadAxis xmm0, [xsi].LandColor
  movups LandTone, xmm0
  m2z DWORD ptr LS[12]
  m2z DWORD ptr LA[12]
  m2m DWORD ptr r4Lit[0], [xax].MODELPOSE.r4TintB, ecx
  m2m DWORD ptr r4Lit[4], [xax].MODELPOSE.r4TintG, ecx
  m2m DWORD ptr r4Lit[8], [xax].MODELPOSE.r4TintR, ecx
  m2z DWORD ptr r4Lit[12]
  movss xmm0, [xax].MODELPOSE.r4Flash
  mulss xmm0, $CReal4(330.0)                            ;A hit unit shines white
  movss r4Bright, xmm0

  mov xdi, [xsi].pCorners
  mov ecx, dVerts
  .while ecx != 0
    movss xmm0, [xbx].MODELVERTEX.Pos.r4X
    shufps xmm0, xmm0, 0
    movups xmm4, PX
    mulps xmm0, xmm4
    movss xmm1, [xbx].MODELVERTEX.Pos.r4Y
    shufps xmm1, xmm1, 0
    movups xmm4, PY
    mulps xmm1, xmm4
    addps xmm0, xmm1
    movss xmm1, [xbx].MODELVERTEX.Pos.r4Z
    shufps xmm1, xmm1, 0
    movups xmm4, PZ
    mulps xmm1, xmm4
    addps xmm0, xmm1
    movups xmm4, PP
    addps xmm0, xmm4
    movups OWORD ptr [xdi].D3TEXVERTEX.r4X, xmm0        ;r4U is written below

    movss xmm1, [xbx].MODELVERTEX.Nrm.r4X
    mulss xmm1, REAL4 ptr LX[0]
    movss xmm2, [xbx].MODELVERTEX.Nrm.r4Y
    mulss xmm2, REAL4 ptr LX[4]
    addss xmm1, xmm2
    movss xmm2, [xbx].MODELVERTEX.Nrm.r4Z
    mulss xmm2, REAL4 ptr LX[8]
    addss xmm1, xmm2
    xorps xmm2, xmm2
    maxss xmm1, xmm2
    shufps xmm1, xmm1, 0
    movups xmm3, LS
    mulps xmm1, xmm3
    movups r4Color, xmm1
    VDot [xbx].MODELVERTEX.Nrm, Up
    movss r4NU, xmm0
    movups xmm1, r4Color
    mulss xmm0, $CReal4(0.26)                           ;More light from the sky than from the ground
    addss xmm0, $CReal4(0.80)
    shufps xmm0, xmm0, 0
    movups xmm3, LA
    mulps xmm3, xmm0
    addps xmm1, xmm3                                    ;Light
    movss xmm2, [xbx].MODELVERTEX.r4Glow
    xorps xmm3, xmm3
    maxss xmm2, xmm3
    shufps xmm2, xmm2, 0
    movss xmm3, $CReal4(300.0)                          ;Windows and lamps shine by themselves
    shufps xmm3, xmm3, 0
    subps xmm3, xmm1
    mulps xmm3, xmm2
    addps xmm1, xmm3                                    ;Glowing parts do not depend on it
    movups xmm3, OWORD ptr [xbx].MODELVERTEX.r4Blue
    mulps xmm1, xmm3

    ;Reflections of the surroundings and of the sun
    movss xmm0, [xbx].MODELVERTEX.r4Glow
    xorps xmm3, xmm3
    comiss xmm0, xmm3
    .if CARRY?
      xorps xmm0, OWORD ptr Mt16Sign
      movss r4Gloss, xmm0
      movups r4Color, xmm1
      VSub View, Eye, [xbx].MODELVERTEX.Pos
      VDot View, View
      addss xmm0, r4MtTiny
      rsqrtss xmm1, xmm0
      for Item, <X, Y, Z>
        movss xmm0, View.r4&Item
        mulss xmm0, xmm1
        movss View.r4&Item, xmm0
        addss xmm0, REAL4 ptr LX[(@InStr(1, <X Y Z>, <Item>) - 1)*2]
        movss Half_.r4&Item, xmm0
      endm
      VDot [xbx].MODELVERTEX.Nrm, View
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      minss xmm0, r4MtOne
      movss r4NV, xmm0
      movss xmm1, r4MtOne                               ;More at a flat angle
      subss xmm1, xmm0
      mulss xmm1, xmm1
      mulss xmm1, xmm1
      mulss xmm1, $CReal4(0.75)
      addss xmm1, $CReal4(0.10)
      mulss xmm1, r4Gloss
      movss r4Mirror, xmm1
      ;Height of the reflected direction: ground or sky
      VDot View, Up
      movss xmm1, r4NV
      addss xmm1, xmm1
      mulss xmm1, r4NU
      subss xmm1, xmm0
      mulss xmm1, $CReal4(3.0)
      addss xmm1, r4MtHalf
      xorps xmm2, xmm2
      maxss xmm1, xmm2
      minss xmm1, r4MtOne
      shufps xmm1, xmm1, 0
      movups xmm2, SkyTone
      movups xmm3, LandTone
      subps xmm2, xmm3
      mulps xmm1, xmm2
      addps xmm1, xmm3
      movups xmm2, r4Color
      subps xmm1, xmm2
      movss xmm3, r4Mirror
      shufps xmm3, xmm3, 0
      mulps xmm1, xmm3
      addps xmm1, xmm2
      movups r4Color, xmm1
      ;Sun
      VDot Half_, Half_
      addss xmm0, r4MtTiny
      rsqrtss xmm0, xmm0
      movss r4NV, xmm0
      VDot [xbx].MODELVERTEX.Nrm, Half_
      mulss xmm0, r4NV
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      mulss xmm0, xmm0
      mulss xmm0, xmm0
      mulss xmm0, xmm0
      mulss xmm0, xmm0
      mulss xmm0, xmm0
      mulss xmm0, xmm0                                  ;Power of 64
      mulss xmm0, r4Gloss
      mulss xmm0, $CReal4(1.6)
      shufps xmm0, xmm0, 0
      movups xmm1, LS
      mulps xmm0, xmm1
      movups xmm1, r4Color
      addps xmm1, xmm0
    .endif
    movups xmm3, r4Lit
    mulps xmm1, xmm3
    movss xmm3, r4Bright
    shufps xmm3, xmm3, 0
    addps xmm1, xmm3
    movups OWORD ptr [xdi].D3TEXVERTEX.r4B1, xmm1       ;r4V is written below
    m2m [xdi].D3TEXVERTEX.r4U, [xbx].MODELVERTEX.r4U, eax
    m2m [xdi].D3TEXVERTEX.r4V, [xbx].MODELVERTEX.r4V, eax
    SetMaterial xdi, r4Kind
    add xbx, sizeof MODELVERTEX
    add xdi, sizeof D3TEXVERTEX
    dec ecx
  .endw
  mov xdi, pCam
  OCall xdi::D3RasterCamera.DrawMesh, [xsi].pCorners, dVerts, pIndices, dTris, pSurface
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonModels.HitLine
; Purpose:    Check if a line meets the surface of a model. It uses the same triangles as Draw.
; Arguments:  Arg1: MODEL_xxx.
;             Arg2: -> MODELPOSE.
;             Arg3: -> D3Vector, first point.
;             Arg4: -> D3Vector, second point.
; Return:     eax = TRUE if it does, xmm0 = place of the nearest hit on the line, 0..1.

Method CanyonModels.HitLine, uses xbx xdi xsi, dModel:DWORD, pPose:POINTER, pFrom:POINTER, pTo:POINTER
  local First:D3Vector, Dir:D3Vector, Diff:D3Vector, EdgeA:D3Vector, EdgeB:D3Vector, Cross:D3Vector, Side:D3Vector
  local r4Best:REAL4, r4Inv:REAL4, r4U:REAL4, dTris:DWORD, pVerts:POINTER, pA:POINTER

  SetObject xsi
  mov xbx, [xsi].pData
  imul eax, dModel, sizeof MODELHEADER
  lea xdi, [xbx + xax + 4]
  mov eax, [xdi].MODELHEADER.dVertOffset
  add xax, xbx
  mov pVerts, xax
  m2m dTris, [xdi].MODELHEADER.dTris, eax
  mov eax, [xdi].MODELHEADER.dIndexOffset
  add xbx, xax                                          ;xbx -> indices

  ;The line in the system of the model
  mov xax, pPose
  mov xcx, pFrom
  VSub Diff, [xcx].D3Vector, [xax].MODELPOSE.Pos
  mov xdx, pTo
  VSub Side, [xdx].D3Vector, [xcx].D3Vector
  for Item, <X, Y, Z>
    VDot Diff, [xax].MODELPOSE.Axis&Item
    divss xmm0, [xax].MODELPOSE.Scale.r4&Item
    movss First.r4&Item, xmm0
    VDot Side, [xax].MODELPOSE.Axis&Item
    divss xmm0, [xax].MODELPOSE.Scale.r4&Item
    movss Dir.r4&Item, xmm0
  endm
  ;Too far away: |First| > Radius + |Dir|
  VDot Dir, Dir
  sqrtss xmm0, xmm0
  addss xmm0, [xdi].MODELHEADER.r4Radius
  movss r4Best, xmm0
  VDot First, First
  sqrtss xmm0, xmm0
  comiss xmm0, r4Best
  .if !CARRY?
    xor eax, eax
    ExitMethod
  .endif

  m2m r4Best, r4MtTwo, eax                              ;Nothing found
  .while dTris != 0
    movzx eax, WORD ptr [xbx]
    imul eax, eax, sizeof MODELVERTEX
    add xax, pVerts
    mov pA, xax
    movzx ecx, WORD ptr [xbx + 2]
    imul ecx, ecx, sizeof MODELVERTEX
    add xcx, pVerts
    movzx edx, WORD ptr [xbx + 4]
    imul edx, edx, sizeof MODELVERTEX
    add xdx, pVerts
    VSub EdgeA, [xcx].MODELVERTEX.Pos, [xax].MODELVERTEX.Pos
    VSub EdgeB, [xdx].MODELVERTEX.Pos, [xax].MODELVERTEX.Pos
    VCross Cross, Dir, EdgeB
    VDot EdgeA, Cross
    movss xmm1, xmm0
    andps xmm1, OWORD ptr Mt16Abs
    comiss xmm1, $CReal4(1.0e-12)                       ;Parallel to the triangle
    jb @@Next
    movss xmm1, r4MtOne
    divss xmm1, xmm0
    movss r4Inv, xmm1
    mov xax, pA
    VSub Diff, First, [xax].MODELVERTEX.Pos
    VDot Diff, Cross
    mulss xmm0, r4Inv
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    jb @@Next
    comiss xmm0, r4MtOne
    ja @@Next
    movss r4U, xmm0
    VCross Side, Diff, EdgeA
    VDot Dir, Side
    mulss xmm0, r4Inv
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    jb @@Next
    addss xmm0, r4U
    comiss xmm0, r4MtOne
    ja @@Next
    VDot EdgeB, Side
    mulss xmm0, r4Inv
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    jb @@Next
    comiss xmm0, r4Best
    ja @@Next
    movss r4Best, xmm0
@@Next:
    add xbx, 6                                          ;3 indices
    dec dTris
  .endw
  xor eax, eax
  movss xmm0, r4Best
  comiss xmm0, r4MtOne
  .if CARRY?
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonModels.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. pData = NULL if it failed.

Method CanyonModels.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke FindResource, 0, $OfsCStr("MODELS"), RT_RCDATA
  .if xax != 0
    invoke LoadResource, 0, xax
    invoke LockResource, xax
    mov [xsi].pData, xax
  .endif
  invoke VirtualAlloc, NULL, 4096*sizeof(D3TEXVERTEX), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;Filled with 0
  mov [xsi].pCorners, xax
  .if xax == NULL
    m2z [xsi].pData
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonModels.SetLight
; Purpose:    Use the light of a landscape.
; Arguments:  Arg1: -> LANDTHEME.
; Return:     Nothing.

Method CanyonModels.SetLight, uses xsi, pTheme:POINTER
  SetObject xsi
  mov xcx, pTheme
  VCopy [xsi].Sun, [xcx].LANDTHEME.Sun
  for Item, <r4Blue, r4Green, r4Red>
    m2m [xsi].SunLight.Item, [xcx].LANDTHEME.SunLight.Item, eax
    m2m [xsi].Ambient.Item, [xcx].LANDTHEME.Ambient.Item, eax
    movss xmm0, [xcx].LANDTHEME.Mirror.Item
    movss [xsi].SkyColor.Item, xmm0
    movss xmm0, [xcx].LANDTHEME.RockA.Item
    addss xmm0, [xcx].LANDTHEME.RockB.Item
    mulss xmm0, $CReal4(0.32)                           ;Rocks, partly in the shadow
    movss [xsi].LandColor.Item, xmm0
  endm
MethodEnd
