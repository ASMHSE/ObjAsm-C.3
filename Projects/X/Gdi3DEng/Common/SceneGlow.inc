; ==================================================================================================
; Title:      SceneGlow.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Soft light around lamps and flames for the 3D games, mixed into the finished picture.
; Notes:      Version C.1.0, December 2026
;               - First release. Used by Hover3D and Maze3D.
;             - Must be included after SceneLight.inc. Call GlowMake once, then GlowLight after
;               SceneLight.Draw. The depth of each pixel decides if the light is hidden.
; ==================================================================================================


GLOW_SIZE           equ   128                           ;Mask of the light

.data?
GlowMask        BYTE      GLOW_SIZE*GLOW_SIZE dup(?)

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  GlowPoint
; Purpose:    Project a point.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3Vector.
;             Arg3: -> 4 x REAL4: x, y in pixels, z, pixels per meter.
; Return:     eax = TRUE if the point is in front of the camera.

GlowPoint proc uses xbx xdi, pCam:POINTER, pPoint:POINTER, pResult:POINTER
  local Diff:D3Vector

  mov xdi, pCam
  mov xbx, pPoint
  SlSub Diff, [xbx].D3Vector, [xdi].$Obj(D3RasterCamera).Displacement
  mov xbx, pResult
  SlDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
  movss REAL4 ptr [xbx + 8], xmm0
  comiss xmm0, $CReal4(0.25)
  .if CARRY?
    xor eax, eax
    ret
  .endif
  cvtsi2ss xmm3, [xdi].$Obj(D3RasterCamera).dSizeY
  mulss xmm3, r4SlHalf
  movss xmm4, xmm3
  divss xmm3, [xdi].$Obj(D3RasterCamera).r4ViewTan
  divss xmm3, xmm0
  movss REAL4 ptr [xbx + 12], xmm3                      ;Pixels per meter
  SlDot Diff, [xdi].$Obj(D3RasterCamera).VectronY.Vt
  mulss xmm0, xmm3
  subss xmm4, xmm0
  movss REAL4 ptr [xbx + 4], xmm4
  SlDot Diff, [xdi].$Obj(D3RasterCamera).VectronX.Vt
  mulss xmm0, xmm3
  cvtsi2ss xmm4, [xdi].$Obj(D3RasterCamera).dSizeX
  mulss xmm4, r4SlHalf
  addss xmm0, xmm4
  movss REAL4 ptr [xbx], xmm0
  mov eax, TRUE
  ret
GlowPoint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GlowDraw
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

GlowRow macro Pixels:req                              ;;One row in steps of 1 or 2 pixels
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

GlowDraw proc uses xbx xdi xsi, pCam:POINTER, pMask:POINTER, r4X:REAL4, r4Y:REAL4, r4HalfX:REAL4, r4HalfY:REAL4, r4Z:REAL4, \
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

  movss xmm5, r4SlOne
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
      GlowRow 1
    .else
      GlowRow 2
    .endif
    mov eax, dRowPixels
    add pPix, xax
    add pDepth, xax
    mov eax, dStepV
    add dV, eax
    inc sdY0
  .endw
  ret
GlowDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GlowLight
; Purpose:    Add a round light to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3Vector, middle.
;             Arg3: Radius [m].
;             Arg4: Color 00RRGGBBh.
;             Arg5: Strength, 0..256.
; Return:     Nothing.

GlowLight proc pCam:POINTER, pPoint:POINTER, r4Radius:REAL4, dColor:DWORD, dPower:DWORD
  local r4At[4]:REAL4, r4Half:REAL4, r4Z:REAL4

  invoke GlowPoint, pCam, pPoint, addr r4At
  .if eax != FALSE
    movss xmm0, r4Radius
    mulss xmm0, r4At[12]                                ;Pixels per meter
    movss r4Half, xmm0
    movss xmm0, r4At[8]
    movss xmm1, r4Radius
    mulss xmm1, r4SlHalf                                ;The lamp itself does not hide its light
    subss xmm0, xmm1
    maxss xmm0, $CReal4(0.1)
    movss r4Z, xmm0
    invoke GlowDraw, pCam, offset GlowMask, r4At[0], r4At[4], r4Half, r4Half, r4Z, dColor, dPower, TRUE
  .endif
  ret
GlowLight endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GlowMake
; Purpose:    Calculate the mask: (1 - distance)^3.
; Arguments:  None.
; Return:     Nothing.

GlowMake proc uses xbx xdi
  lea xdi, GlowMask
  xor ebx, ebx
  .while ebx < GLOW_SIZE*GLOW_SIZE
    mov eax, ebx
    and eax, GLOW_SIZE - 1
    lea eax, [2*eax - GLOW_SIZE + 1]                    ;-127..127
    cvtsi2ss xmm0, eax
    mov eax, ebx
    shr eax, 7                                          ;GLOW_SIZE = 128
    lea eax, [2*eax - GLOW_SIZE + 1]
    cvtsi2ss xmm1, eax
    mulss xmm0, xmm0
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    mulss xmm0, $CReal4(0.0078740)                      ;1/127
    movss xmm1, r4SlOne
    subss xmm1, xmm0
    xorps xmm0, xmm0
    maxss xmm1, xmm0
    movss xmm0, xmm1
    mulss xmm1, xmm0
    mulss xmm1, xmm0
    mulss xmm1, $CReal4(255.0)                          ;Largest BYTE
    cvttss2si eax, xmm1
    mov BYTE ptr [xdi + xbx], al
    inc ebx
  .endw
  ret
GlowMake endp
