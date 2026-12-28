; ==================================================================================================
; Title:      Flight3D_Sprites.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    Project points and mix masks into the picture: smoke and the turning propeller. Lights.
; Notes:      - The code comes from Canyon3D_Effects.inc.
; ==================================================================================================


MASK_SMOKE          equ   0                             ;Masks in Sprites.bin, 128 x 128 BYTEs each
MASK_PROP           equ   1
MASK_BYTES          equ   128*128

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
; Procedure:  LightDraw
; Purpose:    Draw a small round light. Its place and size are exact to a part of a pixel, so that it does
;             not change from picture to picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: x of the middle [pixels].
;             Arg3: y.
;             Arg4: Radius.
;             Arg5: Depth (z). Pixels in front of it stay.
;             Arg6: Color 00RRGGBBh.
;             Arg7: Strength, 0..1.
; Return:     Nothing.

LightDraw proc uses xbx xdi xsi, pCam:POINTER, r4X:REAL4, r4Y:REAL4, r4Radius:REAL4, r4Z:REAL4, dColor:DWORD, r4Strong:REAL4
  local sdX0:SDWORD, sdY0:SDWORD, sdX1:SDWORD, sdY1:SDWORD, r4Inv:REAL4, r4Edge:REAL4, r4DY2:REAL4

  mov xsi, pCam
  .if [xsi].$Obj(D3RasterCamera).pPixels == NULL
    ret
  .endif
  movss xmm0, r4MtOne
  divss xmm0, r4Z
  movss r4Inv, xmm0
  movss xmm2, r4Radius
  minss xmm2, $CReal4(40.0)
  addss xmm2, r4MtHalf                                  ;The edge is one pixel wide
  movss r4Edge, xmm2
  ;Limits. The middle of a pixel is at 0.5
  for Item, <X, Y>
    movss xmm0, r4&Item
    maxss xmm0, $CReal4(-1000.0)
    minss xmm0, $CReal4(20000.0)
    subss xmm0, r4MtHalf
    movss r4&Item, xmm0
    subss xmm0, xmm2
    cvtss2si eax, xmm0
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov sd&Item&0, eax
    movss xmm0, r4&Item
    addss xmm0, xmm2
    cvtss2si eax, xmm0
    mov ecx, [xsi].$Obj(D3RasterCamera).dSize&Item
    dec ecx
    .if SDWORD ptr eax > ecx
      mov eax, ecx
    .endif
    mov sd&Item&1, eax
  endm
  pxor xmm7, xmm7
  movd xmm6, dColor
  punpcklbw xmm6, xmm7
  punpcklwd xmm6, xmm7
  cvtdq2ps xmm6, xmm6
  .while TRUE
    mov eax, sdY0
    .break .if SDWORD ptr eax > sdY1
    cvtsi2ss xmm0, eax
    subss xmm0, r4Y
    mulss xmm0, xmm0
    movss r4DY2, xmm0
    imul eax, [xsi].$Obj(D3RasterCamera).dRowPixels
    add eax, sdX0
    shl eax, 2
    mov xdi, [xsi].$Obj(D3RasterCamera).pPixels
    add xdi, xax
    mov xbx, [xsi].$Obj(D3RasterCamera).pDepth
    add xbx, xax
    mov ecx, sdX0
    .while SDWORD ptr ecx <= sdX1
      movss xmm0, REAL4 ptr [xbx]
      comiss xmm0, r4Inv
      .if CARRY?                                        ;Nothing in front of it
        cvtsi2ss xmm0, ecx
        subss xmm0, r4X
        mulss xmm0, xmm0
        addss xmm0, r4DY2
        sqrtss xmm0, xmm0
        movss xmm1, r4Edge
        subss xmm1, xmm0
        comiss xmm1, xmm7
        .if !CARRY?
          minss xmm1, r4MtOne
          mulss xmm1, r4Strong
          shufps xmm1, xmm1, 0
          movd xmm2, DWORD ptr [xdi]
          punpcklbw xmm2, xmm7
          punpcklwd xmm2, xmm7
          cvtdq2ps xmm2, xmm2
          movaps xmm3, xmm6
          subps xmm3, xmm2
          mulps xmm3, xmm1
          addps xmm2, xmm3
          cvtps2dq xmm2, xmm2
          packssdw xmm2, xmm2
          packuswb xmm2, xmm2
          movd DWORD ptr [xdi], xmm2
        .endif
      .endif
      add xdi, 4
      add xbx, 4
      inc ecx
    .endw
    inc sdY0
  .endw
  ret
LightDraw endp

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
