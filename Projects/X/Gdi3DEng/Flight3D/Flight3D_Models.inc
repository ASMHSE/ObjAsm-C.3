; ==================================================================================================
; Title:      Flight3D_Models.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    Shapes of the plane and the buildings.
; Notes:      - The shapes are made by Res\Flight3D_Models.py. The resource MODELS contains them.
;             - Draw calculates place and light of all corners and gives them to the camera.
; ==================================================================================================


FlightModelsID      equ   900042                        ;Used only in this application

;Eye of the pilot in the system of the plane [m], the same as in Flight3D_Cockpit.c
EYE_Y               equ   0.52
EYE_Z               equ   -0.05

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
  r4Glow        REAL4     ?                             ;> 0: shines, < 0: reflects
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

Object FlightModels, FlightModelsID, Primer
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), DWORD, POINTER
  RedefineMethod  Init,             POINTER
  VirtualMethod   SetLight,         POINTER

  DefineVariable  pData,            POINTER,      NULL    ;Resource
  DefineVariable  pCorners,         POINTER,      NULL    ;Work memory, D3TEXVERTEX
  DefineVariable  pTexture,         POINTER,      NULL
  DefineVariable  Sun,              D3Vector,     {}
  DefineVariable  SunLight,         LANDCOLOR,    {}
  DefineVariable  Ambient,          LANDCOLOR,    {}
  DefineVariable  r4Material,       REAL4,        128.0   ;MAT_xxx
ObjectEnd

.const
align 16
MoSky           REAL4     262.0, 242.0, 222.0, 0.0      ;Reflected colors: blue, green, red
MoGround        REAL4     62.0, 92.0, 82.0, 0.0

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
;    FlightModels implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightModels.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method FlightModels.Done, uses xsi
  SetObject xsi
  .if [xsi].pCorners != NULL
    invoke VirtualFree, [xsi].pCorners, 0, MEM_RELEASE
    m2z [xsi].pCorners
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightModels.Draw
; Purpose:    Add a model to the picture if it is in the view.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: MODEL_xxx.
;             Arg3: -> MODELPOSE.
; Return:     Nothing.

LoadAxis macro Reg:req, Vec:req                         ;;Reg = x y z 0
  movss Reg, Vec.r4Z
  shufps Reg, Reg, 11001111b                            ;;0 0 z 0
  movlps Reg, QWORD ptr Vec.r4X
endm

Method FlightModels.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dModel:DWORD, pPose:POINTER
  local r4Range:REAL4, dVerts:DWORD, dTris:DWORD, pIndices:POINTER, r4Bright:REAL4
  local PX:XMMWORD, PY:XMMWORD, PZ:XMMWORD, PP:XMMWORD, LX:XMMWORD, LS:XMMWORD, LA:XMMWORD, r4Lit:XMMWORD, r4Color:XMMWORD
  local Eye:D3Vector, Diff:D3Vector, View:D3Vector, Half_:D3Vector, Up:D3Vector, r4NV:REAL4, r4NU:REAL4, r4Gloss:REAL4, r4Mirror:REAL4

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
      movaps xmm2, OWORD ptr MoSky
      subps xmm2, OWORD ptr MoGround
      mulps xmm1, xmm2
      addps xmm1, OWORD ptr MoGround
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
    SetMaterial xdi, [xsi].r4Material
    add xbx, sizeof MODELVERTEX
    add xdi, sizeof D3TEXVERTEX
    dec ecx
  .endw
  mov xdi, pCam
  OCall xdi::D3RasterCamera.DrawMesh, [xsi].pCorners, dVerts, pIndices, dTris, [xsi].pTexture
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightModels.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. pData = NULL if it failed.

Method FlightModels.Init, uses xsi, pOwner:POINTER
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
; Method:     FlightModels.SetLight
; Purpose:    Use the light of a landscape.
; Arguments:  Arg1: -> LANDTHEME.
; Return:     Nothing.

Method FlightModels.SetLight, uses xsi, pTheme:POINTER
  SetObject xsi
  mov xcx, pTheme
  VCopy [xsi].Sun, [xcx].LANDTHEME.Sun
  for Item, <r4Blue, r4Green, r4Red>
    m2m [xsi].SunLight.Item, [xcx].LANDTHEME.SunLight.Item, eax
    m2m [xsi].Ambient.Item, [xcx].LANDTHEME.Ambient.Item, eax
  endm
MethodEnd
