; ==================================================================================================
; Title:      Canyon3D_Effects.inc
; Author:     G. Friedrich
; Version:    See Canyon3D.asm
; Purpose:    Smoke, fire, light, rain, snow and lightning. They are mixed into the finished picture.
; Notes:      - The masks (128 x 128 BYTEs) are made by Res\Canyon3D_Textures.py, resource SPRITES.
;             - The depth of each pixel decides if the effect is hidden by the landscape.
;             - Large sprites are calculated in steps of 2 pixels.
; ==================================================================================================


CanyonEffectsID     equ   900023                        ;Used only in this application

SPRITE_SMOKE        equ   0                             ;3 kinds
SPRITE_GLOW         equ   3
SPRITE_RING         equ   4
SPRITE_FLASH        equ   5
SPRITE_BALL         equ   6
SPRITE_STREAK       equ   7

FX_COUNT            equ   900                           ;Puffs of smoke, fire and sparks at the same time
FX_DROPS            equ   520                           ;Rain or snow
FX_BOLT             equ   22                            ;Points of a lightning

EFFECT struc
  Pos           D3Vector  {}
  Vel           D3Vector  {}                            ;[m/s]
  r4Life        REAL4     ?                             ;[s], 0 = free
  r4Full        REAL4     ?                             ;Life at the start
  r4Radius      REAL4     ?                             ;[m]
  r4Grow        REAL4     ?                             ;[m/s]
  r4Alpha       REAL4     ?                             ;At the start, it decreases to 0
  r4Drag        REAL4     ?                             ;Decrease of the speed [1/s]
  dColor        DWORD     ?                             ;00RRGGBBh
  dImage        DWORD     ?                             ;SPRITE_xxx
  bLight        DWORD     ?                             ;TRUE: add the color, FALSE: cover the picture
  r4Depth       REAL4     ?                             ;In this picture
EFFECT ends

Object CanyonEffects, CanyonEffectsID, Primer
  VirtualMethod   Blast,            POINTER, REAL4, POINTER
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera)
  VirtualMethod   DrawWeather,      $ObjPtr(D3RasterCamera), DWORD, REAL4, POINTER
  RedefineMethod  Init,             POINTER
  VirtualMethod   Puff,             POINTER, POINTER, REAL4, REAL4, REAL4, REAL4, DWORD, DWORD, DWORD
  VirtualMethod   Reset
  VirtualMethod   Strike,           POINTER
  VirtualMethod   Update,           REAL4

  DefineVariable  pMasks,           POINTER,      NULL
  DefineVariable  dSeed,            DWORD,        4711
  DefineVariable  dNext,            DWORD,        0
  DefineVariable  dHaze,            DWORD,        0
  DefineVariable  r4HazeFrom,       REAL4,        0.0
  DefineVariable  r4HazeTo,         REAL4,        1.0
  DefineVariable  r4Bolt,           REAL4,        0.0     ;Brightness of the lightning
  DefineVariable  Bolt,             D3Vector,     FX_BOLT dup({})
  DefineVariable  Drops,            D3Vector,     FX_DROPS dup({})
  DefineVariable  pOrder,           POINTER,      FX_COUNT dup(NULL)
  DefineVariable  Items,            EFFECT,       FX_COUNT dup({})
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ScreenPoint
; Purpose:    Project a point.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3Vector.
;             Arg3: -> 4 x REAL4: x, y in pixels, z, pixels per meter.
; Return:     eax = TRUE if the point is in front of the camera.

ScreenPoint proc uses xbx xdi, pCam:POINTER, pPoint:POINTER, pResult:POINTER
  local Diff:D3Vector

  mov xdi, pCam
  mov xbx, pPoint
  VSub Diff, [xbx].D3Vector, [xdi].$Obj(D3RasterCamera).Displacement
  mov xbx, pResult
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
  movss REAL4 ptr [xbx + 8], xmm0
  comiss xmm0, r4MtOne
  .if CARRY?
    xor eax, eax
    ret
  .endif
  cvtsi2ss xmm3, [xdi].$Obj(D3RasterCamera).dSizeY
  mulss xmm3, r4MtHalf
  movss xmm4, xmm3
  divss xmm3, [xdi].$Obj(D3RasterCamera).r4ViewTan
  divss xmm3, xmm0
  movss REAL4 ptr [xbx + 12], xmm3                      ;Pixels per meter
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronY.Vt
  mulss xmm0, xmm3
  subss xmm4, xmm0
  movss REAL4 ptr [xbx + 4], xmm4
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronX.Vt
  mulss xmm0, xmm3
  cvtsi2ss xmm4, [xdi].$Obj(D3RasterCamera).dSizeX
  mulss xmm4, r4MtHalf
  addss xmm0, xmm4
  movss REAL4 ptr [xbx], xmm0
  mov eax, TRUE
  ret
ScreenPoint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SpriteDraw
; Purpose:    Mix a mask into the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> Mask, 128 x 128 BYTEs.
;             Arg3: x of the middle [pixels].
;             Arg4: y.
;             Arg5: Half width [pixels].
;             Arg6: Half height.
;             Arg7: Depth (z). Pixels in front of it stay.
;             Arg8: Color 00RRGGBBh.
;             Arg9: Strength, 0..256.
;             Arg10: TRUE: add the color.
; Return:     Nothing.

SpriteRow macro Pixels:req                              ;;One row in steps of 1 or 2 pixels
  local Next, Skip
  align 16
Next:
  movss xmm0, REAL4 ptr [xsi]
  comiss xmm0, xmm5
  ja Skip
  mov eax, edx
  shr eax, 16
  movzx eax, BYTE ptr [xbx + xax]
  imul eax, sdPower
  shr eax, 8
  jz Skip
  movd xmm1, eax
  pshuflw xmm1, xmm1, 0
  if Pixels eq 2
    punpcklqdq xmm1, xmm1
    movq xmm0, QWORD ptr [xdi]
  else
    movd xmm0, DWORD ptr [xdi]
  endif
  punpcklbw xmm0, xmm7
  movdqa xmm2, xmm4                                     ;;256
  movdqa xmm3, xmm1
  pand xmm3, xmm6                                       ;;0 if the color is added
  psubw xmm2, xmm3
  pmullw xmm0, xmm2
  psrlw xmm0, 8
  pmullw xmm1, OWORD ptr [xcx]
  psrlw xmm1, 8
  paddw xmm0, xmm1
  packuswb xmm0, xmm0
  if Pixels eq 2
    movq QWORD ptr [xdi], xmm0
  else
    movd DWORD ptr [xdi], xmm0
  endif
Skip:
  add xdi, 4*Pixels
  add xsi, 4*Pixels
  add edx, dStepU
  dec dLeft
  jnz Next
endm

SpriteDraw proc uses xbx xdi xsi, pCam:POINTER, pMask:POINTER, r4X:REAL4, r4Y:REAL4, r4HalfX:REAL4, r4HalfY:REAL4, r4Z:REAL4, \
                                  dColor:DWORD, sdPower:DWORD, bAdd:DWORD
  local bWork[31]:BYTE, sdX0:SDWORD, sdY0:SDWORD, sdX1:SDWORD, sdY1:SDWORD, dStepU:DWORD, dStepV:DWORD, dU:DWORD, dV:DWORD
  local dLeft:DWORD, dCount:DWORD, dRowPixels:DWORD, pPix:POINTER, pDepth:POINTER, bPairs:DWORD, r4Inv:REAL4

  mov xsi, pCam
  .if sdPower == 0 || SDWORD ptr sdPower < 0 || [xsi].$Obj(D3RasterCamera).pPixels == NULL
    ret
  .endif
  movss xmm0, r4HalfX
  comiss xmm0, $CReal4(0.6)
  .if CARRY?
    ret
  .endif
  ;Limits
  movss xmm0, r4X
  subss xmm0, r4HalfX
  cvtss2si eax, xmm0
  mov sdX0, eax
  movss xmm0, r4X
  addss xmm0, r4HalfX
  cvtss2si eax, xmm0
  mov sdX1, eax
  movss xmm0, r4Y
  subss xmm0, r4HalfY
  cvtss2si eax, xmm0
  mov sdY0, eax
  movss xmm0, r4Y
  addss xmm0, r4HalfY
  cvtss2si eax, xmm0
  mov sdY1, eax
  mov ecx, sdX1
  sub ecx, sdX0
  .if SDWORD ptr ecx < 1 || SDWORD ptr ecx > 8000       ;Too small or too near
    ret
  .endif
  mov eax, 127*65536                                    ;127 = last column of the mask, 16 bit fraction
  xor edx, edx
  div ecx
  mov dStepU, eax
  mov ecx, sdY1
  sub ecx, sdY0
  .if SDWORD ptr ecx < 1 || SDWORD ptr ecx > 8000       ;Too small or too near
    ret
  .endif
  mov eax, 127*65536                                    ;127 = last row of the mask
  xor edx, edx
  div ecx
  mov dStepV, eax
  mov dU, 8000h                                         ;Half a texel, 16 bit fraction
  mov dV, 8000h
  .if sdX0 < 0
    mov eax, sdX0
    neg eax
    imul eax, dStepU
    add dU, eax
    mov sdX0, 0
  .endif
  .if sdY0 < 0
    mov eax, sdY0
    neg eax
    imul eax, dStepV
    add dV, eax
    mov sdY0, 0
  .endif
  mov eax, [xsi].$Obj(D3RasterCamera).dSizeX
  .if SDWORD ptr eax < sdX1
    mov sdX1, eax
  .endif
  mov eax, [xsi].$Obj(D3RasterCamera).dSizeY
  .if SDWORD ptr eax < sdY1
    mov sdY1, eax
  .endif
  mov eax, sdX1
  sub eax, sdX0
  .if SDWORD ptr eax < 1
    ret
  .endif
  mov dCount, eax
  mov bPairs, FALSE
  .if eax > 90                                          ;Large sprites: calculate only every second pixel
    mov bPairs, TRUE
    shr eax, 1
    mov dCount, eax
    shl dStepU, 1
  .endif
  m2m dRowPixels, [xsi].$Obj(D3RasterCamera).dRowPixels, eax
  mov eax, sdY0
  imul eax, dRowPixels
  add eax, sdX0
  shl eax, 2
  mov xcx, [xsi].$Obj(D3RasterCamera).pPixels
  add xcx, xax
  mov pPix, xcx
  mov xcx, [xsi].$Obj(D3RasterCamera).pDepth
  add xcx, xax
  mov pDepth, xcx
  shl dRowPixels, 2

  movss xmm5, r4MtOne
  divss xmm5, r4Z
  pxor xmm7, xmm7
  mov eax, 01000100h                                    ;Two times 256
  movd xmm4, eax
  pshufd xmm4, xmm4, 0
  xor eax, eax
  .if bAdd == FALSE
    dec eax
  .endif
  movd xmm6, eax
  pshufd xmm6, xmm6, 0
  lea xcx, bWork
  add xcx, 15                                           ;Aligned to 16 bytes
  and xcx, -16
  mov eax, dColor
  movd xmm0, eax
  punpcklbw xmm0, xmm7
  punpcklqdq xmm0, xmm0
  movdqa OWORD ptr [xcx], xmm0                          ;Color of 2 pixels
  .while TRUE
    mov eax, sdY0
    .break .if SDWORD ptr eax >= sdY1
    mov xdi, pPix
    mov xsi, pDepth
    mov eax, dV
    shr eax, 16
    shl eax, 7                                          ;128 texels per row
    mov xbx, pMask
    add xbx, xax
    mov edx, dU
    m2m dLeft, dCount, eax
    .if bPairs == FALSE
      SpriteRow 1
    .else
      SpriteRow 2
    .endif
    mov eax, dRowPixels
    add pPix, xax
    add pDepth, xax
    mov eax, dStepV
    add dV, eax
    inc sdY0
  .endw
  ret
SpriteDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineDraw
; Purpose:    Add a line of light to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2-3: -> D3Vector, both ends.
;             Arg4: Color 00RRGGBBh.
;             Arg5: Width in pixels.
; Return:     Nothing.

LineDraw proc uses xbx xdi xsi, pCam:POINTER, pFrom:POINTER, pTo:POINTER, dColor:DWORD, dThick:DWORD
  local PA_[4]:REAL4, PB_[4]:REAL4, dSteps:DWORD, r4StepX:REAL4, r4StepY:REAL4, r4Inv:REAL4, r4StepInv:REAL4

  invoke ScreenPoint, pCam, pFrom, addr PA_
  .if eax == FALSE
    ret
  .endif
  invoke ScreenPoint, pCam, pTo, addr PB_
  .if eax == FALSE
    ret
  .endif
  movss xmm0, PB_[0]
  subss xmm0, PA_[0]
  movss r4StepX, xmm0
  movss xmm1, PB_[4]
  subss xmm1, PA_[4]
  movss r4StepY, xmm1
  andps xmm0, OWORD ptr Mt16Abs
  andps xmm1, OWORD ptr Mt16Abs
  maxss xmm0, xmm1
  comiss xmm0, $CReal4(4000.0)                          ;Mostly far outside of the picture
  .if !CARRY?
    ret
  .endif
  cvttss2si eax, xmm0
  inc eax
  mov dSteps, eax
  cvtsi2ss xmm2, eax
  movss xmm0, r4MtOne
  divss xmm0, PA_[8]
  movss r4Inv, xmm0
  movss xmm1, r4MtOne
  divss xmm1, PB_[8]
  subss xmm1, xmm0
  divss xmm1, xmm2
  movss r4StepInv, xmm1
  for Item, <r4StepX, r4StepY>
    movss xmm0, Item
    divss xmm0, xmm2
    movss Item, xmm0
  endm
  mov xsi, pCam
  .while dSteps != 0
    cvttss2si eax, PA_[0]
    cvttss2si ecx, PA_[4]
    mov edx, eax
    add edx, dThick
    .if edx < [xsi].$Obj(D3RasterCamera).dSizeX && eax < [xsi].$Obj(D3RasterCamera).dSizeX && \
        ecx < [xsi].$Obj(D3RasterCamera).dSizeY
      imul ecx, [xsi].$Obj(D3RasterCamera).dRowPixels
      add ecx, eax
      shl ecx, 2
      mov xdi, [xsi].$Obj(D3RasterCamera).pDepth
      movss xmm0, r4Inv
      comiss xmm0, REAL4 ptr [xdi + xcx]
      .if !CARRY?
        mov xdi, [xsi].$Obj(D3RasterCamera).pPixels
        add xdi, xcx
        movd xmm1, dColor
        mov ecx, dThick
        .while ecx != 0
          movd xmm0, DWORD ptr [xdi]
          paddusb xmm0, xmm1
          movd DWORD ptr [xdi], xmm0
          add xdi, 4
          dec ecx
        .endw
      .endif
    .endif
    for Item, <0, 4>
      movss xmm0, PA_[Item]
      if Item eq 0
        addss xmm0, r4StepX
      else
        addss xmm0, r4StepY
      endif
      movss PA_[Item], xmm0
    endm
    movss xmm0, r4Inv
    addss xmm0, r4StepInv
    movss r4Inv, xmm0
    dec dSteps
  .endw
  ret
LineDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScaleColor
; Purpose:    Multiply a color.
; Arguments:  Arg1: Color 00RRGGBBh.
;             Arg2: Factor 0..1.
; Return:     eax = color.

ScaleColor proc dColor:DWORD, r4Factor:REAL4
  movss xmm1, r4Factor
  mulss xmm1, $CReal4(256.0)                            ;1.0 = 256
  cvttss2si eax, xmm1
  movd xmm1, eax
  pshuflw xmm1, xmm1, 0
  pxor xmm2, xmm2
  movd xmm0, dColor
  punpcklbw xmm0, xmm2
  pmullw xmm0, xmm1
  psrlw xmm0, 8
  packuswb xmm0, xmm0
  movd eax, xmm0
  ret
ScaleColor endp

; ==================================================================================================
;    CanyonEffects implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CanyonEffects.Blast
; Purpose:    Show an explosion.
; Arguments:  Arg1: -> D3Vector, place.
;             Arg2: Size [m].
;             Arg3: -> D3Vector, speed of the exploded thing.
; Return:     Nothing.

FxRandom macro Smallest:req, Largest:req
  invoke MtRandom, addr [xsi].dSeed, Smallest, Largest
endm

Method CanyonEffects.Blast, uses xbx xsi, pPlace:POINTER, r4Range:REAL4, pSpeed:POINTER
  local Pos:D3Vector, Vel:D3Vector, r4A:REAL4, r4B:REAL4, r4C:REAL4, r4D:REAL4, dImage:DWORD, dTone:DWORD, r4Minus:REAL4

  SetObject xsi
  movss xmm0, r4Range
  mulss xmm0, $CReal4(2.6)
  movss r4A, xmm0
  OCall xsi.Puff, pPlace, pSpeed, r4A, $CReal4(4.0), $CReal4(0.22), $CReal4(1.0), 00FFF0C8h, SPRITE_FLASH, TRUE
  movss xmm0, r4Range
  mulss xmm0, $CReal4(5.5)                              ;The ring grows to 5.5 times the size
  movss r4A, xmm0
  OCall xsi.Puff, pPlace, pSpeed, r4Range, r4A, $CReal4(0.55), $CReal4(0.55), 00FFC890h, SPRITE_RING, TRUE
  xor ebx, ebx
  .while ebx < 22                                       ;11 puffs of smoke, 11 of fire
    mov xax, pPlace
    mov xcx, pSpeed
    VCopy Pos, [xax].D3Vector
    VMad Vel, D3Vector ptr MtZero, [xcx].D3Vector, $CReal4(0.55)
    movss xmm0, r4Range
    xorps xmm0, OWORD ptr Mt16Sign
    movss r4Minus, xmm0
    for Item, <r4X, r4Y, r4Z>
      FxRandom r4Minus, r4Range
      movss r4A, xmm0
      mulss xmm0, $CReal4(0.6)
      addss xmm0, Pos.Item
      movss Pos.Item, xmm0
      movss xmm0, r4A
      mulss xmm0, $CReal4(1.7)
      addss xmm0, Vel.Item
      movss Vel.Item, xmm0
    endm
    movss xmm0, r4Range
    mulss xmm0, $CReal4(0.35)
    movss r4A, xmm0
    movss xmm0, r4Range
    mulss xmm0, $CReal4(0.85)
    movss r4B, xmm0
    FxRandom r4A, r4B
    movss r4C, xmm0
    .if ebx < 11                                        ;Smoke is behind the fire
      movss xmm0, Vel.r4Y
      addss xmm0, $CReal4(7.0)                          ;Hot smoke rises [m/s]
      movss Vel.r4Y, xmm0
      FxRandom $CReal4(1.1), $CReal4(2.4)
      movss r4D, xmm0
      mov eax, ebx
      xor edx, edx
      mov ecx, 3
      div ecx
      mov dImage, edx
      mov dTone, 00302C2Ch                              ;Dark smoke in two shades
      .if ebx & 1
        mov dTone, 00504640h
      .endif
      OCall xsi.Puff, addr Pos, addr Vel, r4C, r4C, r4D, $CReal4(0.72), dTone, dImage, FALSE
    .else
      FxRandom $CReal4(0.35), $CReal4(0.95)
      movss r4D, xmm0
      mov dTone, 00FF8428h                              ;Fire in two shades
      .if ebx & 1
        mov dTone, 00FFB858h
      .endif
      mov eax, ebx
      and eax, 1
      mov dImage, eax
      OCall xsi.Puff, addr Pos, addr Vel, r4C, r4C, r4D, $CReal4(0.95), dTone, dImage, TRUE
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonEffects.Draw
; Purpose:    Mix all effects into the picture, the farthest first.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method CanyonEffects.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local dUsed:DWORD, dLeft:DWORD, Pt[4]:REAL4, r4Part:REAL4, r4Half:REAL4, dPower:DWORD, dTone:DWORD, pImage:POINTER, r4Fog:REAL4
  local r4Largest:REAL4

  SetObject xsi
  mov xdi, pCam
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeY
  mulss xmm0, $CReal4(0.75)
  movss r4Largest, xmm0
  mov dUsed, 0
  lea xbx, [xsi].Items
  mov dLeft, FX_COUNT
  .while dLeft != 0
    .if [xbx].EFFECT.r4Life != 0
      invoke CameraSees, xdi, addr [xbx].EFFECT.Pos, [xbx].EFFECT.r4Radius
      .if eax != FALSE
        comiss xmm0, $CReal4(3.0)
        .if !CARRY?
          movss [xbx].EFFECT.r4Depth, xmm0
          mov ecx, dUsed
          .while ecx != 0
            mov xax, [xsi + sizeof(POINTER)*xcx - sizeof(POINTER)].$Obj(CanyonEffects).pOrder
            movss xmm1, [xax].EFFECT.r4Depth
            comiss xmm1, xmm0
            .break .if !CARRY?
            mov [xsi + sizeof(POINTER)*xcx].$Obj(CanyonEffects).pOrder, xax
            dec ecx
          .endw
          mov [xsi + sizeof(POINTER)*xcx].$Obj(CanyonEffects).pOrder, xbx
          inc dUsed
        .endif
      .endif
    .endif
    add xbx, sizeof EFFECT
    dec dLeft
  .endw

  mov dLeft, 0
  .while TRUE
    mov eax, dLeft
    .break .if eax >= dUsed
    mov xbx, [xsi + sizeof(POINTER)*xax].$Obj(CanyonEffects).pOrder
    .if $invoke(ScreenPoint, xdi, addr [xbx].EFFECT.Pos, addr Pt) != FALSE
      movss xmm0, Pt[12]                                ;Pixels per meter
      mulss xmm0, [xbx].EFFECT.r4Radius
      minss xmm0, r4Largest
      movss r4Half, xmm0
      ;Haze
      invoke MtSmooth, Pt[8], [xsi].r4HazeFrom, [xsi].r4HazeTo
      movss xmm1, r4MtOne
      subss xmm1, xmm0
      movss r4Fog, xmm1
      movss xmm0, [xbx].EFFECT.r4Life
      divss xmm0, [xbx].EFFECT.r4Full
      movss r4Part, xmm0
      mulss xmm0, [xbx].EFFECT.r4Alpha
      mulss xmm0, r4Fog
      ;Weak near the camera
      movss xmm1, Pt[8]
      mulss xmm1, $CReal4(0.045)
      minss xmm1, r4MtOne
      mulss xmm0, xmm1
      mulss xmm0, $CReal4(256.0)                        ;1.0 = 256
      cvttss2si eax, xmm0
      mov dPower, eax
      imul eax, [xbx].EFFECT.dImage, 128*128            ;128*128 = size of a mask
      add xax, [xsi].pMasks
      mov pImage, xax
      invoke SpriteDraw, xdi, pImage, Pt[0], Pt[4], r4Half, r4Half, Pt[8], [xbx].EFFECT.dColor, dPower, [xbx].EFFECT.bLight
    .endif
    inc dLeft
  .endw

  ;Lightning
  .if [xsi].r4Bolt != 0
    movss xmm0, [xsi].r4Bolt
    minss xmm0, r4MtOne
    movss r4Part, xmm0
    invoke ScaleColor, 00E8E0FFh, r4Part                ;Bluish white
    mov dTone, eax
    lea xbx, [xsi].Bolt
    mov dLeft, FX_BOLT - 1
    .while dLeft != 0
      mov dPower, 3
      .if dLeft < 7                                     ;A branch
        mov dPower, 1
      .endif
      .if dLeft != 7
        invoke LineDraw, xdi, xbx, addr [xbx + sizeof(D3Vector)], dTone, dPower
      .endif
      add xbx, sizeof D3Vector
      dec dLeft
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonEffects.DrawWeather
; Purpose:    Draw rain or snow around the camera.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Theme.
;             Arg3: Time step.
;             Arg4: -> D3Vector, speed of the camera.
; Return:     Nothing.

Method CanyonEffects.DrawWeather, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dTheme:DWORD, r4Time:REAL4, pSpeed:POINTER
  local dLeft:DWORD, Fall:D3Vector, Rel:D3Vector, Tail:D3Vector, dTone:DWORD, Pt[4]:REAL4, r4Half:REAL4, pImage:POINTER, r4Long:REAL4

  SetObject xsi
  .if dTheme == THEME_CANYON
    ExitMethod
  .endif
  m2z Fall.r4X
  m2z Fall.r4Z
  .if dTheme == THEME_STORM
    m2m Fall.r4Y, $CReal4(-42.0), eax                   ;Rain: fast [m/s], with wind
    m2m Fall.r4X, $CReal4(9.0), eax
    m2m r4Long, $CReal4(-0.016), eax                    ;Length of a drop: way of 16 ms
  .else
    m2m Fall.r4Y, $CReal4(-5.0), eax                    ;Snow: slow [m/s]
    m2m Fall.r4X, $CReal4(3.0), eax
    m2m r4Long, $CReal4(-0.004), eax                    ;Short
  .endif
  mov xax, pSpeed
  VSub Rel, Fall, [xax].D3Vector                        ;Seen from the camera
  mov xdi, pCam
  lea xbx, [xsi].Drops
  mov eax, 3*128*128*2
  add xax, [xsi].pMasks
  mov pImage, xax
  mov dLeft, FX_DROPS
  .while dLeft != 0
    VMad [xbx].D3Vector, [xbx].D3Vector, Fall, r4Time
    for Item, <r4X, r4Y, r4Z>                           ;Keep it in a box of 80 m around the camera
      movss xmm0, [xbx].D3Vector.Item
      subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.Item
      divss xmm0, $CReal4(80.0)                         ;The drops fill a cube of 80 m that moves with the camera
      cvtss2si eax, xmm0
      cvtsi2ss xmm1, eax
      mulss xmm1, $CReal4(80.0)                         ;The same
      movss xmm0, [xbx].D3Vector.Item
      subss xmm0, xmm1
      movss [xbx].D3Vector.Item, xmm0
    endm
    VMad Tail, [xbx].D3Vector, Rel, r4Long
    .if dTheme == THEME_STORM
      invoke LineDraw, xdi, xbx, addr Tail, 0024262Eh, 1
    .else
      invoke LineDraw, xdi, xbx, addr Tail, 00606468h, 2
    .endif
    add xbx, sizeof D3Vector
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonEffects.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. pMasks = NULL if it failed.

Method CanyonEffects.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke FindResource, 0, $OfsCStr("SPRITES"), RT_RCDATA
  .if xax != 0
    invoke LoadResource, 0, xax
    invoke LockResource, xax
    mov [xsi].pMasks, xax
  .endif
  lea xbx, [xsi].Drops
  mov edi, FX_DROPS
  .while edi != 0
    for Item, <r4X, r4Y, r4Z>
      FxRandom $CReal4(-40.0), $CReal4(40.0)            ;Half of the cube
      movss [xbx].D3Vector.Item, xmm0
    endm
    add xbx, sizeof D3Vector
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonEffects.Puff
; Purpose:    Add a sprite. The oldest one is replaced if there are too many.
; Arguments:  Arg1: -> D3Vector, place.
;             Arg2: -> D3Vector, speed.
;             Arg3: Radius [m].
;             Arg4: Growth [m/s].
;             Arg5: Life [s].
;             Arg6: Strength, 0..1.
;             Arg7: Color 00RRGGBBh.
;             Arg8: SPRITE_xxx.
;             Arg9: TRUE: light, FALSE: smoke.
; Return:     Nothing.

Method CanyonEffects.Puff, uses xbx xsi, pPlace:POINTER, pSpeed:POINTER, r4Radius:REAL4, r4Grow:REAL4, r4Life:REAL4, r4Alpha:REAL4, \
                                         dColor:DWORD, dImage:DWORD, bLight:DWORD
  SetObject xsi
  imul eax, [xsi].dNext, sizeof EFFECT
  lea xbx, [xsi + xax].$Obj(CanyonEffects).Items
  inc [xsi].dNext
  .if [xsi].dNext == FX_COUNT
    mov [xsi].dNext, 0
  .endif
  mov xax, pPlace
  VCopy [xbx].EFFECT.Pos, [xax].D3Vector
  mov xax, pSpeed
  VCopy [xbx].EFFECT.Vel, [xax].D3Vector
  m2m [xbx].EFFECT.r4Life, r4Life, eax
  m2m [xbx].EFFECT.r4Full, r4Life, eax
  m2m [xbx].EFFECT.r4Radius, r4Radius, eax
  m2m [xbx].EFFECT.r4Grow, r4Grow, eax
  m2m [xbx].EFFECT.r4Alpha, r4Alpha, eax
  m2m [xbx].EFFECT.r4Drag, $CReal4(0.9), eax
  m2m [xbx].EFFECT.dColor, dColor, eax
  m2m [xbx].EFFECT.dImage, dImage, eax
  m2m [xbx].EFFECT.bLight, bLight, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonEffects.Reset
; Purpose:    Remove all effects.
; Arguments:  None.
; Return:     Nothing.

Method CanyonEffects.Reset, uses xsi
  SetObject xsi
  invoke MemZero, addr [xsi].Items, FX_COUNT*sizeof(EFFECT)
  m2z [xsi].r4Bolt
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonEffects.Strike
; Purpose:    Show a lightning.
; Arguments:  Arg1: -> D3Vector, upper end.
; Return:     Nothing.

Method CanyonEffects.Strike, uses xbx xdi xsi, pPlace:POINTER
  local Pos:D3Vector

  SetObject xsi
  mov xax, pPlace
  VCopy Pos, [xax].D3Vector
  m2m [xsi].r4Bolt, $CReal4(1.6), eax
  lea xbx, [xsi].Bolt
  xor edi, edi
  .while edi < FX_BOLT
    .if edi == FX_BOLT - 7                              ;The branch begins in the middle
      VCopy Pos, [xsi].Bolt[7*sizeof(D3Vector)]         ;7 = number of points of the branch
    .endif
    VCopy [xbx].D3Vector, Pos
    FxRandom $CReal4(-75.0), $CReal4(75.0)              ;Zigzag [m]
    .if edi >= FX_BOLT - 7
      addss xmm0, $CReal4(55.0)                         ;The branch leads aside
    .endif
    addss xmm0, Pos.r4X
    movss Pos.r4X, xmm0
    FxRandom $CReal4(-110.0), $CReal4(-50.0)            ;Down to the ground step by step [m]
    addss xmm0, Pos.r4Y
    movss Pos.r4Y, xmm0
    add xbx, sizeof D3Vector
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonEffects.Update
; Purpose:    Move the effects.
; Arguments:  Arg1: Time step [s].
; Return:     Nothing.

Method CanyonEffects.Update, uses xbx xsi, r4Time:REAL4
  local dLeft:DWORD, r4Keep:REAL4

  SetObject xsi
  lea xbx, [xsi].Items
  mov dLeft, FX_COUNT
  .while dLeft != 0
    .if [xbx].EFFECT.r4Life != 0
      CountDown [xbx].EFFECT.r4Life, r4Time
      VMad [xbx].EFFECT.Pos, [xbx].EFFECT.Pos, [xbx].EFFECT.Vel, r4Time
      movss xmm0, [xbx].EFFECT.r4Grow
      mulss xmm0, r4Time
      addss xmm0, [xbx].EFFECT.r4Radius
      movss [xbx].EFFECT.r4Radius, xmm0
      movss xmm1, r4Time
      mulss xmm1, [xbx].EFFECT.r4Drag
      movss xmm0, r4MtOne
      subss xmm0, xmm1
      movss r4Keep, xmm0
      for Item, <r4X, r4Y, r4Z>
        movss xmm0, [xbx].EFFECT.Vel.Item
        mulss xmm0, r4Keep
        movss [xbx].EFFECT.Vel.Item, xmm0
      endm
    .endif
    add xbx, sizeof EFFECT
    dec dLeft
  .endw
  movss xmm2, r4Time
  mulss xmm2, $CReal4(3.4)
  movss r4Keep, xmm2
  CountDown [xsi].r4Bolt, r4Keep
MethodEnd
