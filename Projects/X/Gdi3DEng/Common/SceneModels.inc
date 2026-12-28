; ==================================================================================================
; Title:      SceneModels.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Rounded shapes with paint, glass and lamps for the 3D games: gliders and robots.
; Notes:      Version C.1.0, December 2026
;               - First release. Used by Hover3D and Maze3D.
;             - Must be included after SceneLight.inc. The pixels get the material MAT_MODEL.
;             - A model comes from the resource MODELS (format: see Canyon3D_Models.py) or the program
;               fills Models and dCount itself, see ModelFinish in Maze3D_Models.inc.
;             - Draw calculates place and light of all corners and gives them to the camera. Glossy parts
;               reflect the colors of the sky and of the ground, and the sun.
; ==================================================================================================


SceneModelsID       equ   900061                        ;Used only by the games of Gdi3DEng

MODELS_MAX          equ   256

;Header in the resource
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
  r4Blue        REAL4     ?                             ;0..1
  r4Green       REAL4     ?
  r4Red         REAL4     ?                             ;Larger than 2: use the paint of the pose
  r4Glow        REAL4     ?                             ;0..1 = shines by itself, negative: gloss
MODELVERTEX ends

SCENEMODEL struc
  pVerts        POINTER   ?
  pIndices      POINTER   ?
  pMemory       POINTER   ?                             ;NULL = resource
  dVerts        DWORD     ?
  dTris         DWORD     ?
  r4Radius      REAL4     ?
  dUnused       DWORD     ?
SCENEMODEL ends

;Place and direction of a model
MODELPOSE struc
  Pos           D3Vector  {}
  AxisX         D3Vector  {}                            ;To the right, length 1
  AxisY         D3Vector  {}                            ;Up
  AxisZ         D3Vector  {}                            ;Ahead
  Scale         D3Vector  {}                            ;Size factors along the axes
  r4Flash       REAL4     ?                             ;0..1: white after a hit
  r4Bright      REAL4     ?                             ;Factor of all colors
  Paint         D3Vector  {}                            ;Blue, green, red of the painted parts
MODELPOSE ends

;Light at the place of a model
SCENESHINE struc
  Sun           D3Vector  {}                            ;Direction to the light, length 1
  SunLight      SCENECOLOR {}                           ;Factors
  Ambient       SCENECOLOR {}
  SkyColor      SCENECOLOR {}                           ;Reflected colors, 0..255
  LandColor     SCENECOLOR {}
SCENESHINE ends

Object SceneModels, SceneModelsID, Primer
  VirtualMethod   CastShadow,       $ObjPtr(SceneLight), DWORD, POINTER, REAL4
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), DWORD, POINTER, POINTER
  RedefineMethod  Init,             POINTER

  DefineVariable  pCorners,         POINTER,      NULL    ;Work memory, D3TEXVERTEX
  DefineVariable  pTexture,         POINTER,      NULL    ;Metal, the owner loads it
  DefineVariable  dCount,           DWORD,        0
  DefineVariable  Models,           SCENEMODEL,   MODELS_MAX dup({})
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ModelVisible
; Purpose:    Check if a sphere is in the view.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3Vector, middle.
;             Arg3: Radius.
; Return:     eax = TRUE if visible, xmm0 = distance (z).

ModelVisible proc uses xbx xdi, pCam:POINTER, pPoint:POINTER, r4Radius:REAL4
  local Diff:D3Vector, r4Depth:REAL4, r4Tan:REAL4

  mov xdi, pCam
  mov xbx, pPoint
  SlSub Diff, [xbx].D3Vector, [xdi].$Obj(D3RasterCamera).Displacement
  SlDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
  movss r4Depth, xmm0
  addss xmm0, r4Radius
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  jbe @@Hidden
  m2m r4Tan, [xdi].$Obj(D3RasterCamera).r4ViewTan, eax
  for Item, <Y, X>                                      ;;Outside: |x| - z*tan > radius*sqrt(1 + tan^2)
    SlDot Diff, [xdi].$Obj(D3RasterCamera).Vectron&Item&.Vt
    andps xmm0, OWORD ptr Sl16Abs
    movss xmm1, r4Tan
    movss xmm2, xmm1
    mulss xmm2, r4Depth
    subss xmm0, xmm2
    mulss xmm1, xmm1
    addss xmm1, r4SlOne
    sqrtss xmm1, xmm1
    mulss xmm1, r4Radius
    comiss xmm0, xmm1
    ja @@Hidden
    ifidn <Item>, <Y>
      cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
      cvtsi2ss xmm2, [xdi].$Obj(D3RasterCamera).dSizeY
      divss xmm1, xmm2
      mulss xmm1, r4Tan
      movss r4Tan, xmm1
    endif
  endm
  movss xmm0, r4Depth
  mov eax, TRUE
  ret
@@Hidden:
  xor eax, eax
  ret
ModelVisible endp

; ==================================================================================================
;    SceneModels implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     SceneModels.CastShadow
; Purpose:    Calculate the shadow of a model. SceneLight.Prepare must be called before.
; Arguments:  Arg1: -> SceneLight.
;             Arg2: Number of the model.
;             Arg3: -> MODELPOSE.
;             Arg4: Strength, 0..1.
; Return:     Nothing.

Method SceneModels.CastShadow, uses xbx xdi xsi, pLight:$ObjPtr(SceneLight), dModel:DWORD, pPose:POINTER, r4Strength:REAL4
  local Axes[4]:D3Vector, pVerts:POINTER, pIndices:POINTER, r4Meters:REAL4, dTris:DWORD

  SetObject xsi
  mov xax, pPose
  SlCopy Axes[0], [xax].MODELPOSE.Pos
  for Item, <X, Y, Z>
    ItemPos = 12*@InStr(1, <XYZ>, <Item>)               ;;sizeof D3Vector = 12
    for Part, <r4X, r4Y, r4Z>
      movss xmm0, [xax].MODELPOSE.Axis&Item.Part
      mulss xmm0, [xax].MODELPOSE.Scale.r4&Item
      movss Axes[ItemPos].Part, xmm0
    endm
  endm
  imul eax, dModel, sizeof SCENEMODEL
  lea xdi, [xsi + xax].$Obj(SceneModels).Models
  m2m pIndices, [xdi].SCENEMODEL.pIndices, xax
  m2m pVerts, [xdi].SCENEMODEL.pVerts, xax
  m2m dTris, [xdi].SCENEMODEL.dTris, eax
  movss xmm0, [xdi].SCENEMODEL.r4Radius
  mulss xmm0, $CReal4(3.4)                              ;Low sun: the shadow is longer than the shape
  movss r4Meters, xmm0
  mov xdi, pLight
  OCall xdi::SceneLight.MakeShadow, pVerts, sizeof MODELVERTEX, pIndices, dTris, addr Axes, r4Strength, r4Meters
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SceneModels.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method SceneModels.Done, uses xbx xsi
  local dLeft:DWORD

  SetObject xsi
  lea xbx, [xsi].Models
  m2m dLeft, [xsi].dCount, eax
  .while dLeft != 0
    .if [xbx].SCENEMODEL.pMemory != NULL
      invoke VirtualFree, [xbx].SCENEMODEL.pMemory, 0, MEM_RELEASE
    .endif
    add xbx, sizeof SCENEMODEL
    dec dLeft
  .endw
  mov [xsi].dCount, 0
  .if [xsi].pCorners != NULL
    invoke VirtualFree, [xsi].pCorners, 0, MEM_RELEASE
    m2z [xsi].pCorners
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SceneModels.Draw
; Purpose:    Add a model to the picture if it is in the view.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Number of the model.
;             Arg3: -> MODELPOSE.
;             Arg4: -> SCENESHINE, light.
; Return:     Nothing.

LoadAxis macro Reg:req, Vec:req                         ;;Reg = x y z 0
  movss Reg, REAL4 ptr Vec[8]
  shufps Reg, Reg, 11001111b                            ;;0 0 z 0
  movlps Reg, QWORD ptr Vec
endm

Method SceneModels.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dModel:DWORD, pPose:POINTER, pShine:POINTER
  local r4Range:REAL4, dVerts:DWORD, dTris:DWORD, pIndices:POINTER, r4Bright:REAL4
  local r4Color:XMMWORD, SkyTone:XMMWORD, LandTone:XMMWORD, Paint:XMMWORD, Diff:D3Vector, Eye:D3Vector, Up:D3Vector, View:D3Vector, Half_:D3Vector
  local r4Kind:REAL4, pSurface:POINTER, r4NU:REAL4, r4NV:REAL4, r4Gloss:REAL4, r4Mirror:REAL4
  local PX:XMMWORD, PY:XMMWORD, PZ:XMMWORD, PP:XMMWORD, LX:XMMWORD, LS:XMMWORD, LA:XMMWORD, r4Lit:XMMWORD

  SetObject xsi
  mov eax, dModel
  .if eax >= [xsi].dCount
    ExitMethod
  .endif
  imul eax, eax, sizeof SCENEMODEL
  lea xdi, [xsi + xax].$Obj(SceneModels).Models
  mov xax, pPose
  movss xmm0, [xax].MODELPOSE.Scale.r4X
  maxss xmm0, [xax].MODELPOSE.Scale.r4Y
  maxss xmm0, [xax].MODELPOSE.Scale.r4Z
  mulss xmm0, [xdi].SCENEMODEL.r4Radius
  movss r4Range, xmm0
  invoke ModelVisible, pCam, pPose, r4Range
  .if eax == FALSE
    ExitMethod
  .endif
  m2m dVerts, [xdi].SCENEMODEL.dVerts, eax
  m2m dTris, [xdi].SCENEMODEL.dTris, eax
  m2m pIndices, [xdi].SCENEMODEL.pIndices, xax
  mov xbx, [xdi].SCENEMODEL.pVerts                      ;xbx -> MODELVERTEX
  mov xdi, pShine

  mov xax, pPose
  ;Direction of the sun in the model
  SlDot [xdi].SCENESHINE.Sun, [xax].MODELPOSE.AxisX
  movss REAL4 ptr LX[0], xmm0
  SlDot [xdi].SCENESHINE.Sun, [xax].MODELPOSE.AxisY
  movss REAL4 ptr LX[4], xmm0
  SlDot [xdi].SCENESHINE.Sun, [xax].MODELPOSE.AxisZ
  movss REAL4 ptr LX[8], xmm0
  m2z DWORD ptr LX[12]                                  ;Not used by the 4 value registers
  ;Camera and vertical direction in the model
  mov xcx, pCam
  SlSub Diff, [xcx].$Obj(D3RasterCamera).Displacement, [xax].MODELPOSE.Pos
  for Item, <X, Y, Z>
    SlDot Diff, [xax].MODELPOSE.Axis&Item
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
    movss xmm0, [xdi].SCENESHINE.SunLight.r4&Item
    mulss xmm0, $CReal4(286.0)
    movss REAL4 ptr LS[ItemPos], xmm0
    movss xmm0, [xdi].SCENESHINE.Ambient.r4&Item
    mulss xmm0, $CReal4(286.0)
    movss REAL4 ptr LA[ItemPos], xmm0
  endm
  m2m pSurface, [xsi].pTexture, xcx
  m2m r4Kind, $CReal4(128.0), ecx                       ;MAT_MODEL
  LoadAxis xmm0, [xdi].SCENESHINE.SkyColor
  movups SkyTone, xmm0
  LoadAxis xmm0, [xdi].SCENESHINE.LandColor
  movups LandTone, xmm0
  LoadAxis xmm0, [xax].MODELPOSE.Paint
  movups Paint, xmm0
  m2z DWORD ptr LS[12]
  m2z DWORD ptr LA[12]
  m2m DWORD ptr r4Lit[0], [xax].MODELPOSE.r4Bright, ecx
  m2m DWORD ptr r4Lit[4], [xax].MODELPOSE.r4Bright, ecx
  m2m DWORD ptr r4Lit[8], [xax].MODELPOSE.r4Bright, ecx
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
    SlDot [xbx].MODELVERTEX.Nrm, Up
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
    movss xmm2, [xbx].MODELVERTEX.r4Red
    comiss xmm2, $CReal4(2.0)                           ;Larger than any color: painted parts
    .if !CARRY?
      movups xmm3, Paint
    .endif
    mulps xmm1, xmm3

    ;Reflections of the surroundings and of the sun
    movss xmm0, [xbx].MODELVERTEX.r4Glow
    xorps xmm3, xmm3
    comiss xmm0, xmm3
    .if CARRY?
      xorps xmm0, OWORD ptr Sl16Sign
      movss r4Gloss, xmm0
      movups r4Color, xmm1
      SlSub View, Eye, [xbx].MODELVERTEX.Pos
      SlDot View, View
      addss xmm0, r4SlTiny
      rsqrtss xmm1, xmm0
      for Item, <X, Y, Z>
        movss xmm0, View.r4&Item
        mulss xmm0, xmm1
        movss View.r4&Item, xmm0
        addss xmm0, REAL4 ptr LX[(@InStr(1, <X Y Z>, <Item>) - 1)*2]
        movss Half_.r4&Item, xmm0
      endm
      SlDot [xbx].MODELVERTEX.Nrm, View
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      minss xmm0, r4SlOne
      movss r4NV, xmm0
      movss xmm1, r4SlOne                               ;More at a flat angle
      subss xmm1, xmm0
      mulss xmm1, xmm1
      mulss xmm1, xmm1
      mulss xmm1, $CReal4(0.75)
      addss xmm1, $CReal4(0.10)
      mulss xmm1, r4Gloss
      movss r4Mirror, xmm1
      ;Height of the reflected direction: ground or sky
      SlDot View, Up
      movss xmm1, r4NV
      addss xmm1, xmm1
      mulss xmm1, r4NU
      subss xmm1, xmm0
      mulss xmm1, $CReal4(3.0)
      addss xmm1, r4SlHalf
      xorps xmm2, xmm2
      maxss xmm1, xmm2
      minss xmm1, r4SlOne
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
      SlDot Half_, Half_
      addss xmm0, r4SlTiny
      rsqrtss xmm0, xmm0
      movss r4NV, xmm0
      SlDot [xbx].MODELVERTEX.Nrm, Half_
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
; Method:     SceneModels.Init
; Purpose:    Initialize the object and find the models of the resource MODELS, if it exists.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. pCorners = NULL if it failed.

Method SceneModels.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].dCount, 0
  invoke VirtualAlloc, NULL, 4096*sizeof(D3TEXVERTEX), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;4096 = largest mesh
  mov [xsi].pCorners, xax
  invoke FindResource, 0, $OfsCStr("MODELS"), RT_RCDATA
  .if xax != 0
    invoke LoadResource, 0, xax
    invoke LockResource, xax
    mov xbx, xax
    m2m [xsi].dCount, DWORD ptr [xbx], ecx
    lea xdx, [xbx + 4]                                  ;-> MODELHEADER
    lea xdi, [xsi].Models
    mov ecx, [xsi].dCount
    .while ecx != 0
      m2m [xdi].SCENEMODEL.dVerts, [xdx].MODELHEADER.dVerts, eax
      m2m [xdi].SCENEMODEL.dTris, [xdx].MODELHEADER.dTris, eax
      m2m [xdi].SCENEMODEL.r4Radius, [xdx].MODELHEADER.r4Radius, eax
      mov eax, [xdx].MODELHEADER.dVertOffset
      add xax, xbx
      mov [xdi].SCENEMODEL.pVerts, xax
      mov eax, [xdx].MODELHEADER.dIndexOffset
      add xax, xbx
      mov [xdi].SCENEMODEL.pIndices, xax
      m2z [xdi].SCENEMODEL.pMemory
      add xdx, sizeof MODELHEADER
      add xdi, sizeof SCENEMODEL
      dec ecx
    .endw
  .endif
MethodEnd
