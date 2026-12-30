; ==================================================================================================
; Title:      Pixelmap_SSE2.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Purpose:    Pixelmap object, SSE2 code.
; Notes:      Version C.1.3, December 2026
;               - FloodFill: SSE2 code.
;             Version C.1.2, December 2026
;               - BlurRect: SSE2 code.
;             Version C.1.1, December 2026
;                 - CopyPixelmap, GetVirtualComponent, SetVirtualComponent: SSE2 code.
;                 - All other methods are faster, same pixels. DrawLine is inherited now.
;             Version C.1.0, December 2026
;               - Initial release.
;             Derived from Pixelmap_SCL. Only the methods with faster code are redefined, all other
;               methods are inherited. Methods, arguments and resulting pixels are the same, except
;               for rare rounding differences in Convolve3x3 and the methods for virtual pixels.
;             Bitness independent code. Only xmm0-xmm5 are used.
;             See Pixelmap.inc for the selection of the code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     Pixelmap_SSE2
; Purpose:    Implement a Pixelmap object that uses SSE2 instructions. A CPU with SSE2 is required.

Object Pixelmap_SSE2, Pixelmap_SSE2_ID, Pixelmap_SCL
  RedefineMethod  AlphaBlend,           POINTER, PRECT, POINT
  RedefineMethod  BlendVirtualPixel,    REAL4, REAL4, DWORD
  RedefineMethod  Brightness,           DWORD
  RedefineMethod  Clone
  RedefineMethod  CopyPixelmap,         POINTER, PRECT, POINT
  RedefineMethod  FillRect,             PRECT, DWORD
  RedefineMethod  FillRectChannel,      PRECT, DWORD, DWORD
  RedefineMethod  FillRectGradHor,      PRECT, DWORD, DWORD
  RedefineMethod  FillRectGradVer,      PRECT, DWORD, DWORD
  RedefineMethod  FlipRectHor,          PRECT
  RedefineMethod  FlipRectVer,          PRECT
  RedefineMethod  GetVirtualComponent,  REAL4, REAL4, DWORD
  RedefineMethod  GetVirtualPixel,      REAL4, REAL4
  RedefineMethod  Gray,                 PRECT
  RedefineMethod  Litho,                PRECT, DWORD
  RedefineMethod  Replace_ARGB_ARGB,    PRECT, DWORD, DWORD
  RedefineMethod  Replace_RGB_ARGB,     PRECT, DWORD, DWORD
  RedefineMethod  Replace_RGB_RGB,      PRECT, DWORD, DWORD
  RedefineMethod  SetAlphaMask,         POINTER, PRECT, POINT, DWORD
  RedefineMethod  SetVirtualComponent,  REAL4, REAL4, DWORD, DWORD
  RedefineMethod  SetVirtualPixel,      REAL4, REAL4, DWORD

  Private
  RedefineMethod  BlurRowHor,           POINTER, POINTER
  RedefineMethod  BlurRowVer,           POINTER, POINTER
  RedefineMethod  ConvolveInner,        POINTER, POINTER, DWORD, DWORD, XWORD, XWORD, POINTER
  RedefineMethod  FloodMask,            POINTER, POINTER, DWORD, POINTER
  RedefineMethod  FloodRun,             POINTER, DWORD, DWORD
  PrivateEnd
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.const
align 16
PXM_S_w255        WORD    8 dup(255)
PXM_S_wFF00       WORD    8 dup(0FF00h)
PXM_S_dGreen      DWORD   4 dup(0000FF00h)
PXM_S_LumaBR      WORD    4 dup(25, 66)                 ;Factors of blue and red
PXM_S_LumaG       WORD    4 dup(129*256, 0)             ;Factor of green, for pmulhuw
PXM_S_LumaAdd     DWORD   4 dup(16*256 + 128)
PXM_S_MaskRGB     DWORD   4 dup(PXM_MASK_REG_RGB)
PXM_S_MaskAlpha   DWORD   4 dup(PXM_MASK_REG_ALPHA)
PXM_S_MaskARGB    DWORD   4 dup(PXM_MASK_REG_ARGB)
PXM_S_r4One       REAL4   1.0
PXM_S_r4_255    REAL4   255.0

.code

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_Row
; Purpose:    Process a row of pixels in place, 4 pixels per step. The rest is done together.
; Arguments:  Arg1: Name of a macro that changes the pixels in xmm0.
; Uses:       ebx, xsi -> first pixel. Returns xsi -> behind the last pixel.

PXM_SSE2_Row macro Body:req
  local @@Next, @@Rest
  mov ebx, dWidth
  sub ebx, 4
  jc @@Rest
  align 16
@@Next:
  movdqu xmm0, [xsi]
  Body
  movdqu [xsi], xmm0
  add xsi, 4*RGBQUAD_SIZE
  sub ebx, 4
  jnc @@Next
@@Rest:
  add ebx, 4
  .if !ZERO?
    .if ebx & 2
      movq xmm0, QWORD ptr [xsi]
      .if ebx & 1
        movd xmm1, DWORD ptr [xsi + 2*RGBQUAD_SIZE]
        punpcklqdq xmm0, xmm1
      .endif
    .else
      movd xmm0, DWORD ptr [xsi]
    .endif
    Body
    PXM_SSE2_StorePart xsi
    lea xsi, [xsi + RGBQUAD_SIZE*xbx]
  .endif
endm

; Store 1 to 3 pixels of xmm0. ebx = pixel count
PXM_SSE2_StorePart macro PtrReg:req
  .if ebx & 2
    movq QWORD ptr [PtrReg], xmm0
    .if ebx & 1
      psrldq xmm0, 8
      movd DWORD ptr [PtrReg + 2*RGBQUAD_SIZE], xmm0
    .endif
  .else
    movd DWORD ptr [PtrReg], xmm0
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_Rect
; Purpose:    Process dHeight rows in place. Uses the local variables dWidth, dHeight and xSkipY.

PXM_SSE2_Rect macro Body:req
  .repeat
    PXM_SSE2_Row Body
    add xsi, xSkipY
    dec dHeight
  .until ZERO?
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_Transfer
; Purpose:    Process dHeight rows from a source (xsi) to a destination (xdi).
; Arguments:  Arg1: Name of a macro that gets source pixels in xmm0, destination pixels in xmm1 and
;                   returns the result in xmm0.
; Uses:       ebx, xsi, xdi

PXM_SSE2_Transfer macro Body:req
  local @@Next, @@Rest
  .repeat
    mov ebx, dWidth
    sub ebx, 4
    jc @@Rest
    align 16
  @@Next:
    movdqu xmm0, [xsi]
    movdqu xmm1, [xdi]
    Body
    movdqu [xdi], xmm0
    add xsi, 4*RGBQUAD_SIZE
    add xdi, 4*RGBQUAD_SIZE
    sub ebx, 4
    jnc @@Next
  @@Rest:
    add ebx, 4
    .if !ZERO?
      .if ebx & 2
        movq xmm0, QWORD ptr [xsi]
        movq xmm1, QWORD ptr [xdi]
        .if ebx & 1
          movd xmm2, DWORD ptr [xsi + 2*RGBQUAD_SIZE]
          punpcklqdq xmm0, xmm2
          movd xmm2, DWORD ptr [xdi + 2*RGBQUAD_SIZE]
          punpcklqdq xmm1, xmm2
        .endif
      .else
        movd xmm0, DWORD ptr [xsi]
        movd xmm1, DWORD ptr [xdi]
      .endif
      Body
      PXM_SSE2_StorePart xdi
      lea xsi, [xsi + RGBQUAD_SIZE*xbx]
      lea xdi, [xdi + RGBQUAD_SIZE*xbx]
    .endif
    add xsi, xSrcSkipY
    add xdi, xDstSkipY
    dec dHeight
  .until ZERO?
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_SplatW
; Purpose:    Copy the low word of a 32-bit register to all words of a xmm register.

PXM_SSE2_SplatW macro XReg:req, Reg32:req
  movd XReg, Reg32
  pshuflw XReg, XReg, 0
  punpcklqdq XReg, XReg
endm

PXM_SSE2_SplatD macro XReg:req, Reg32:req
  movd XReg, Reg32
  pshufd XReg, XReg, 0
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_BodyAlpha
; Purpose:    Result = (Src*(Alpha + 1) + Dst*(256 - Alpha))/256
; Uses:       xmm2 - xmm5
; Note:       = (Dst*256 + Src + (Src - Dst)*Alpha)/256. The channels blue and red are processed in
;             one register, green and alpha in another one.

PXM_SSE2_BodyAlpha macro
  movdqa xmm2, xmm0
  movdqa xmm4, xmm1
  psrlw xmm2, 8                                       ;Green and alpha
  psrlw xmm4, 8
  pshuflw xmm3, xmm2, 0F5h
  pshufhw xmm3, xmm3, 0F5h                            ;Alpha
  movdqa xmm5, xmm2
  psubw xmm5, xmm4
  movdqa xmm4, xmm1
  pmullw xmm5, xmm3
  pand xmm4, XMMWORD ptr PXM_S_wFF00                  ;Dst*256
  paddw xmm5, xmm2
  paddw xmm5, xmm4
  pand xmm5, XMMWORD ptr PXM_S_wFF00

  pand xmm0, XMMWORD ptr PXM_S_w255                   ;Blue and red
  pand xmm1, XMMWORD ptr PXM_S_w255
  movdqa xmm2, xmm0
  psubw xmm0, xmm1
  pmullw xmm0, xmm3
  psllw xmm1, 8
  paddw xmm0, xmm2
  paddw xmm0, xmm1
  psrlw xmm0, 8
  por xmm0, xmm5
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_BodyMix
; Purpose:    Result = (Color + Dst*Density)/256
; Uses:       xmm1. xmm3 = Density, xmm4 = Color*(its density), xmm5 = 0.

PXM_SSE2_BodyMix macro
  movdqa xmm1, xmm0
  punpcklbw xmm0, xmm5
  punpckhbw xmm1, xmm5
  pmullw xmm0, xmm3
  pmullw xmm1, xmm3
  paddw xmm0, xmm4
  paddw xmm1, xmm4
  psrlw xmm0, 8
  psrlw xmm1, 8
  packuswb xmm0, xmm1
endm

; Prepare xmm3, xmm4 and xmm5. RegColor = pixel color, RegDens1 = its density, RegDens2 = density of
; the destination. xmm0 is destroyed.
PXM_SSE2_InitMix macro RegColor:req, RegDens1:req, RegDens2:req
  pxor xmm5, xmm5
  movd xmm4, RegColor
  punpcklbw xmm4, xmm5
  punpcklqdq xmm4, xmm4
  PXM_SSE2_SplatW xmm0, RegDens1
  pmullw xmm4, xmm0
  PXM_SSE2_SplatW xmm3, RegDens2
endm

; Fill a row with the color in eax. xsi -> first pixel. Returns xsi -> behind the last pixel.
PXM_SSE2_FillRow macro
  mov ecx, dWidth
  .if ecx >= 512
    mov xdi, xsi
    rep stosd                                           ;Faster for long rows only
    mov xsi, xdi
  .elseif ecx >= 4
    PXM_SSE2_SplatD xmm0, eax
    lea xdx, [xsi + RGBQUAD_SIZE*xcx]                   ;-> Behind the last pixel
    movdqu [xsi], xmm0
    movdqu [xdx - 4*RGBQUAD_SIZE], xmm0
    add xsi, 4*RGBQUAD_SIZE
    and xsi, -16
    lea xcx, [xdx - 4*RGBQUAD_SIZE]
    .while xsi < xcx
      movdqa [xsi], xmm0
      add xsi, 4*RGBQUAD_SIZE
    .endw
    mov xsi, xdx
  .else
    .repeat
      mov [xsi], eax
      add xsi, RGBQUAD_SIZE
      dec ecx
    .until ZERO?
  .endif
endm

; Copy a row: ecx = pixel count (> 0), xsi -> source, xdi -> destination. Both move to the end.
; RepPixels = pixel count from which on rep movsd is faster. This is the case for shorter rows if the
; source is not in the L1 cache.
; Uses: xcx, xdx, xmm0 - xmm3
PXM_SSE2_CopyRow macro RepPixels:req
  .if ecx >= RepPixels
    rep movsd
  .elseif ecx >= 4
    movdqu xmm3, XMMWORD ptr [xsi + RGBQUAD_SIZE*xcx - 16]    ;Last pixels
    lea xdx, [xdi + RGBQUAD_SIZE*xcx - 16]
    sub xsi, xdi                                        ;Distance
    .if ecx >= 48
      movdqu xmm0, XMMWORD ptr [xsi + xdi]                ;Align the destination
      movdqu XMMWORD ptr [xdi], xmm0
      and xdi, -16
      add xdi, 16
      lea xcx, [xdx - 16]
      .while xdi < xcx
        movdqu xmm0, XMMWORD ptr [xsi + xdi]
        movdqu xmm1, XMMWORD ptr [xsi + xdi + 16]
        movdqa XMMWORD ptr [xdi], xmm0
        movdqa XMMWORD ptr [xdi + 16], xmm1
        add xdi, 32
      .endw
    .endif
    .while xdi < xdx
      movdqu xmm0, XMMWORD ptr [xsi + xdi]
      movdqu XMMWORD ptr [xdi], xmm0
      add xdi, 16
    .endw
    movdqu XMMWORD ptr [xdx], xmm3
    lea xdi, [xdx + 16]
    add xsi, xdi
  .else
    .repeat
      movd xmm0, DWORD ptr [xsi]
      movd DWORD ptr [xdi], xmm0
      add xsi, RGBQUAD_SIZE
      add xdi, RGBQUAD_SIZE
      dec ecx
    .until ZERO?
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Gray, Litho

;Return: xmm0 = 25*Blue + 129*Green + 66*Red
PXM_SSE2_Luma macro                                     ;xmm4, xmm5 = Factors
  movdqa xmm1, xmm0
  pand xmm0, XMMWORD ptr PXM_S_w255
  pand xmm1, XMMWORD ptr PXM_S_dGreen
  pmaddwd xmm0, xmm4
  pmulhuw xmm1, xmm5                                    ;Green*256*Factor*256/65536
  paddd xmm0, xmm1
endm

PXM_SSE2_BodyGray macro
  PXM_SSE2_Luma
  paddd xmm0, XMMWORD ptr PXM_S_LumaAdd
  pand xmm0, XMMWORD ptr PXM_S_dGreen                   ;Gray value*256
  movdqa xmm1, xmm0
  movdqa xmm2, xmm0
  psrld xmm1, 8
  pslld xmm2, 8
  por xmm0, xmm1
  por xmm0, xmm2
endm

PXM_SSE2_BodyLitho macro                                ;xmm2 = Inversion, xmm3 = Limit
  PXM_SSE2_Luma
  pcmpgtd xmm0, xmm3                                    ;-1 => white
  pxor xmm0, xmm2                                       ;Exchange black and white
  pand xmm0, XMMWORD ptr PXM_S_MaskRGB
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_LithoLimit
; Purpose:    Convert the threshhold in eax: (Luma + 128)/256 + 16 > eax is the same as Luma > limit.
; Return:     eax = limit.

PXM_LithoLimit macro
  .if SDWORD ptr eax < 0                                ;80000000h: everything is above
    mov eax, -1
  .elseif eax > 300                                     ;Nothing is above
    mov eax, 300
  .endif
  shl eax, 8
  add eax, 255 - (16*256 + 128)
endm

; --------------------------------------------------------------------------------------------------
; Brightness: x*Factor/128, factor < 128. The products of pmulhuw are x*Factor*512/65536. For green,
; x is multiplied by 256, so that the result is already at its place.

PXM_SSE2_BodyBright macro                               ;xmm3 = Factor*512, xmm4 = Inversion
  pxor xmm0, xmm4
  movdqa xmm1, xmm0
  movdqa xmm2, xmm0
  pand xmm0, XMMWORD ptr PXM_S_w255                     ;Blue and red
  pand xmm1, XMMWORD ptr PXM_S_dGreen
  pand xmm2, XMMWORD ptr PXM_S_MaskAlpha                ;Preserve alpha
  pmulhuw xmm0, xmm3
  pmulhuw xmm1, xmm3
  pand xmm1, XMMWORD ptr PXM_S_dGreen
  por xmm0, xmm2
  por xmm0, xmm1
  pxor xmm0, xmm4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_Replace
; Purpose:    Replace a color. eax = pixel color to replace, ecx = new pixel color.
; Arguments:  Arg1: Mask of the compared bits (PXM_S_MaskXXX).
;             Arg2: Mask of the replaced bits (PXM_S_MaskXXX).

PXM_SSE2_BodyReplace macro                              ;xmm3 = Old color, xmm4 = New color
  movdqa xmm1, xmm0
  ifdif $$PxmCmpMask, <PXM_S_MaskARGB>
    pand xmm1, xmm2                                     ;xmm2 = Compared bits
  endif
  pcmpeqd xmm1, xmm3
  ifdif $$PxmSetMask, <PXM_S_MaskARGB>
    pand xmm1, xmm5                                     ;xmm5 = Replaced bits
  endif
  pxor xmm0, xmm4
  pandn xmm1, xmm0
  pxor xmm1, xmm4
  movdqa xmm0, xmm1
endm

PXM_SSE2_Replace macro CmpMask:req, SetMask:req
  $$PxmCmpMask textequ <CmpMask>
  $$PxmSetMask textequ <SetMask>
  PXM_SSE2_SplatD xmm3, eax
  PXM_SSE2_SplatD xmm4, ecx
  movdqa xmm2, XMMWORD ptr CmpMask
  movdqa xmm5, XMMWORD ptr SetMask
  PXM_SSE2_Rect PXM_SSE2_BodyReplace
endm

; --------------------------------------------------------------------------------------------------
; Channels

PXM_SSE2_BodyChannel macro                              ;xmm4 = Channel mask, xmm5 = Value
  movdqa xmm1, xmm4
  pandn xmm1, xmm0
  movdqa xmm0, xmm1
  por xmm0, xmm5
endm

PXM_SSE2_BodyAlphaMask macro                            ;xmm4 = Source mask, xmm5 = Shift
  pand xmm0, xmm4
  pslld xmm0, xmm5
  pand xmm1, XMMWORD ptr PXM_S_MaskRGB
  por xmm0, xmm1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_ClipDst
; Purpose:    Order a RECT, clip it to the Pixelmap and calculate the transfer values.
;             The method ends here if nothing is visible.
; Arguments:  Arg1: -> RECT.
; Return:     dWidth, dHeight, xSkipY, xsi -> first pixel.
; Note:       Needs the local variables xSkipY, dWidth, dHeight, DstSpace, OutRct and DstRct.

PXM_SSE2_ClipDst macro pRct:req
  SetObject xsi
  cmp [xsi].hDIBSection, 0
  je @@EOM
  mov xcx, pRct
  CloneRect DstRct, RECT ptr [xcx], xax, xdx
  Pxm_FlipInvertedRect DstRct
  m2z DstSpace.left
  m2z DstSpace.top
  m2m DstSpace.right, [xsi].dWidth, eax
  m2m DstSpace.bottom, [xsi].dHeight, eax
  Pxm_ClipRect OutRct, DstRct, DstSpace
  sub eax, ecx                                          ;Bottom - top, always > 0
  mov dHeight, eax
  mov eax, OutRct.right
  sub eax, OutRct.left
  mov dWidth, eax
  mov xSkipY, $Pxm_Bytes2Skip(dWidth, xsi)
  mov xsi, $Pxm_PixelAddr(OutRct.left, OutRct.top, xsi)
  ReleaseObject
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_ClipXfer
; Purpose:    Order the source RECT and clip it to the source and to the destination Pixelmap.
;             The method ends here if nothing is visible.
; Arguments:  None, uses the method arguments pSrcPxm, pSrcRct and DstPnt.
; Return:     dWidth, dHeight, xSrcSkipY, xDstSkipY, xsi -> first source pixel,
;             xdi -> first destination pixel.
; Note:       Needs the local variables xDstSkipY, xSrcSkipY, dWidth, dHeight, SrcSpace, DstSpace,
;             OutRct and SrcRct.

PXM_SSE2_ClipXfer macro
  SetObject xdi
  SetObject xsi,, pSrcPxm
  cmp [xsi].hDIBSection, 0
  je @@EOM
  cmp [xdi].hDIBSection, 0
  je @@EOM
  mov xcx, pSrcRct
  CloneRect SrcRct, RECT ptr [xcx], xax, xdx
  Pxm_FlipInvertedRect SrcRct
  m2z SrcSpace.left
  m2z SrcSpace.top
  m2m SrcSpace.right, [xsi].dWidth, eax
  m2m SrcSpace.bottom, [xsi].dHeight, eax
  Pxm_ClipRect OutRct, SrcRct, SrcSpace
  mov eax, SrcRct.left
  sub eax, DstPnt.x
  mov DstSpace.left, eax
  add eax, [xdi].dWidth
  mov DstSpace.right, eax
  mov eax, SrcRct.top
  sub eax, DstPnt.y
  mov DstSpace.top, eax
  add eax, [xdi].dHeight
  mov DstSpace.bottom, eax
  Pxm_ClipRect OutRct, OutRct, DstSpace
  sub eax, ecx                                          ;Bottom - top, always > 0
  mov dHeight, eax
  mov eax, OutRct.right
  sub eax, OutRct.left
  mov dWidth, eax
  mov xDstSkipY, $Pxm_Bytes2Skip(dWidth, xdi)
  mov xSrcSkipY, $Pxm_Bytes2Skip(dWidth, xsi)
  mov xsi, $Pxm_PixelAddr(OutRct.left, OutRct.top, xsi)
  ReleaseObject
  mov eax, OutRct.top
  sub eax, SrcRct.top
  add eax, DstPnt.y
  mul [xdi].dWidth
  add eax, OutRct.left
  sub eax, SrcRct.left
  add eax, DstPnt.x
  shl xax, LOG2_RGBQUAD_SIZE
  add xax, [xdi].pPixels
  mov xdi, xax
  ReleaseObject
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_GradInit
; Purpose:    Load the color steps and the first color of a gradient in the FPU (8 registers).
; Arguments:  Arg1: First ARGB color (memory).
;             Arg2: Last ARGB color (memory).
;             Arg3: Number of steps (memory).
; Note:       Same calculation as in Pixelmap_SCL to get the same colors. No other FPU code or API
;             call is allowed until PXM_SSE2_GradDone.

PXM_SSE2_GradInit macro dColor1:req, dColor2:req, dSteps:req
  fild dSteps
  for Ofs, <0, 1, 2, 3>
    movzx eax, BYTE ptr dColor2[Ofs]
    mov dBuffer, eax
    fild dBuffer
    movzx eax, BYTE ptr dColor1[Ofs]
    mov dBuffer, eax
    fild dBuffer
    fsubp st(1), st(0)
    fdiv st(0), st(1)
    fxch st(1)
  endm
  fUnload 1
  for Ofs, <0, 1, 2, 3>
    movzx eax, BYTE ptr dColor1[Ofs]
    mov dBuffer, eax
    fild dBuffer
  endm
endm

; Return the next pixel color in eax
PXM_SSE2_GradNext macro
  fxch st(3)
  fadd st(0), st(7)
  fist dRed
  fxch st(3)
  fxch st(2)
  fadd st(0), st(6)
  fist dGreen
  fxch st(2)
  fxch st(1)
  fadd st(0), st(5)
  fist dBlue
  fxch st(1)
  fadd st(0), st(4)
  fist dAlpha
  mov ah, BYTE ptr dAlpha
  mov al, BYTE ptr dRed
  shl eax, 16
  mov ah, BYTE ptr dGreen
  mov al, BYTE ptr dBlue
endm

PXM_SSE2_GradDone macro
  fUnload 8
endm

; ==================================================================================================
; Areas
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.AlphaBlend
; Purpose:    Blend a source Pixelmap on this Pixelmap.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.AlphaBlend, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, DstPnt:POINT
  local xDstSkipY:XWORD, xSrcSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local SrcSpace:RECT, DstSpace:RECT, OutRct:RECT, SrcRct:RECT

  PXM_SSE2_ClipXfer
  PXM_SSE2_Transfer PXM_SSE2_BodyAlpha
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.CopyPixelmap
; Purpose:    Copy the pixels contained in a RECT of a source Pixelmap to the destination on this
;             Pixelmap.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.CopyPixelmap, uses xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, DstPnt:POINT
  local xDstSkipY:XWORD, xSrcSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local SrcSpace:RECT, DstSpace:RECT, OutRct:RECT, SrcRct:RECT

  mov xax, pSrcPxm
  .if xax == pSelf                                      ;Overlapping areas: copy pixel by pixel
    ACall pSelf::Pixelmap_SSE2.CopyPixelmap, pSrcPxm, pSrcRct, DstPnt
  .else
    PXM_SSE2_ClipXfer
    .repeat
      mov ecx, dWidth
      PXM_SSE2_CopyRow 128
      add xsi, xSrcSkipY
      add xdi, xDstSkipY
      dec dHeight
    .until ZERO?
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.SetAlphaMask
; Purpose:    Copy a channel of a source Pixelmap to the alpha channel.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.SetAlphaMask, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, DstPnt:POINT, \
                                                 dChannel:DWORD
  local xDstSkipY:XWORD, xSrcSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local SrcSpace:RECT, DstSpace:RECT, OutRct:RECT, SrcRct:RECT

  PXM_SSE2_ClipXfer
  mov edx, dChannel
  mov xax, offset PXM_CHANNEL_REG_MASK_TABLE
  PXM_SSE2_SplatD xmm4, <DWORD ptr [xax + sizeof(DWORD)*xdx]>
  mov xax, offset PXM_CHANNEL_OFFSET_TABLE
  movzx edx, BYTE ptr [xax + xdx]
  mov ecx, 24
  shl edx, 3                                            ;Channel offset in bits
  sub ecx, edx
  movd xmm5, ecx
  PXM_SSE2_Transfer PXM_SSE2_BodyAlphaMask
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.Brightness
; Purpose:    Adjust the brightness of the Pixelmap.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.Brightness, uses xbx xdi xsi, dLum:DWORD
  local dWidth:DWORD

  .if dLum > 255
    ACall pSelf::Pixelmap_SSE2.Brightness, dLum
    ExitMethod
  .elseif dLum == 128                                   ;No change
    ExitMethod
  .endif
  SetObject xsi
  .if [xsi].hDIBSection != 0
    mov eax, [xsi].BmpInfo.BITMAPINFO.bmiHeader.biSizeImage     ;In BYTEs
    shr eax, LOG2_RGBQUAD_SIZE                          ;In pixels
    mov dWidth, eax                                     ;All rows are processed as one row
    mov xsi, [xsi].pPixels
    ReleaseObject
    pxor xmm4, xmm4
    mov eax, dLum
    .if eax > 127
      pcmpeqd xmm4, xmm4                                ;Work with the inverted colors
      neg eax
      add eax, 256
    .endif
    shl eax, 9
    PXM_SSE2_SplatW xmm3, eax
    PXM_SSE2_Row PXM_SSE2_BodyBright
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.FillRect
; Purpose:    Fill a RECT with an ARGB value.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.FillRect, uses xbx xdi xsi, pDstRct:PRECT, dARGB:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov ecx, dARGB
  RGB2BGR ecx
  mov eax, dARGB
  shr eax, 24                                           ;Alpha
  .if eax == 255
    mov eax, ecx
    .repeat
      PXM_SSE2_FillRow
      add xsi, xSkipY
      dec dHeight
    .until ZERO?
  .elseif eax != 0
    mov edx, 255
    sub edx, eax
    PXM_SSE2_InitMix ecx, eax, edx
    PXM_SSE2_Rect PXM_SSE2_BodyMix
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.FillRectChannel
; Purpose:    Fill a color channel of a RECT with a value.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.FillRectChannel, uses xbx xsi, pDstRct:PRECT, dChannel:DWORD, dFillValue:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov ecx, dChannel
  mov xax, offset PXM_CHANNEL_OFFSET_TABLE
  movzx ecx, BYTE ptr [xax + xcx]
  shl ecx, 3                                            ;Channel offset in bits
  mov eax, 0FFh
  shl eax, cl
  movzx edx, BYTE ptr dFillValue
  shl edx, cl
  PXM_SSE2_SplatD xmm4, eax
  PXM_SSE2_SplatD xmm5, edx
  PXM_SSE2_Rect PXM_SSE2_BodyChannel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.FillRectGradHor
; Purpose:    Fill a RECT with a horizontal gradient.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.FillRectGradHor, uses xbx xdi xsi, pDstRct:PRECT, dLftColor:DWORD, dRgtColor:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT
  local dRed:DWORD, dGreen:DWORD, dBlue:DWORD, dAlpha:DWORD, dBuffer:DWORD
  local pRow:POINTER, xSrcSkipY:XWORD, xDstSkipY:XWORD

  PXM_SSE2_ClipDst pDstRct

  ;Opaque colors are calculated in the first row, transparent colors in a buffer
  mov xdi, xsi
  mov pRow, NULL
  mov eax, dLftColor
  and eax, dRgtColor
  .if eax < PXM_MASK_REG_ALPHA
    mov eax, dWidth
    shl eax, LOG2_RGBQUAD_SIZE
    MemAlloc eax
    .if xax == NULL
      SetObject xsi
      OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
      jmp @@EOM
    .endif
    mov pRow, xax
    mov xdi, xax
  .endif

  PXM_SSE2_GradInit dLftColor, dRgtColor, dWidth
  mov eax, dLftColor
  RGB2BGR eax
  mov ebx, dWidth
  .repeat
    mov [xdi], eax
    add xdi, RGBQUAD_SIZE
    PXM_SSE2_GradNext
    dec ebx
  .until ZERO?
  PXM_SSE2_GradDone

  .if pRow == NULL                                      ;Copy the first row to the other rows
    mov ebx, dHeight
    .while ebx > 1
      add xdi, xSkipY
      mov xax, xdi
      mov ecx, dWidth
      PXM_SSE2_CopyRow 512                              ;xsi -> previous row
      mov xsi, xax
      dec ebx
    .endw
  .else                                                 ;Blend the buffer on each row
    m2m xDstSkipY, xSkipY, xax
    mov eax, dWidth
    shl xax, LOG2_RGBQUAD_SIZE
    neg xax
    mov xSrcSkipY, xax                                  ;Back to the first color
    mov xdi, xsi
    mov xsi, pRow
    PXM_SSE2_Transfer PXM_SSE2_BodyAlpha
    MemFree pRow
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.FillRectGradVer
; Purpose:    Fill a RECT with a vertical gradient.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.FillRectGradVer, uses xbx xdi xsi, pDstRct:PRECT, dTopColor:DWORD, dBtmColor:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT
  local dRed:DWORD, dGreen:DWORD, dBlue:DWORD, dAlpha:DWORD, dBuffer:DWORD

  PXM_SSE2_ClipDst pDstRct
  PXM_SSE2_GradInit dTopColor, dBtmColor, dHeight
  mov eax, dTopColor
  RGB2BGR eax
  mov ecx, dTopColor
  and ecx, dBtmColor
  .if ecx >= PXM_MASK_REG_ALPHA                         ;Opaque
    .repeat
      PXM_SSE2_FillRow
      PXM_SSE2_GradNext
      add xsi, xSkipY
      dec dHeight
    .until ZERO?
  .else                                                 ;Transparent
    .repeat
      mov ecx, eax
      shr ecx, 24
      inc ecx                                           ;Density of the color
      mov edx, 257
      sub edx, ecx                                      ;Density of the background
      PXM_SSE2_InitMix eax, ecx, edx
      PXM_SSE2_Row PXM_SSE2_BodyMix
      PXM_SSE2_GradNext
      add xsi, xSkipY
      dec dHeight
    .until ZERO?
  .endif
  PXM_SSE2_GradDone
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.FlipRectHor
; Purpose:    Flip a RECT horizontally.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.FlipRectHor, uses xbx xdi xsi, pDstRct:PRECT
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov eax, dWidth
  mov ecx, eax
  shr ecx, 1
  sub eax, ecx
  shl xax, LOG2_RGBQUAD_SIZE
  add xSkipY, xax                                       ;xsi moves only to the middle of the row
  mov ebx, dHeight
  .repeat
    mov edi, dWidth
    lea xdx, [xsi + RGBQUAD_SIZE*xdi - RGBQUAD_SIZE]    ;-> Last pixel of the row
    shr edi, 1                                          ;Number of pixel pairs
    .while edi >= 8                                     ;Exchange 8 pixels of both ends
      movdqu xmm0, [xsi]
      movdqu xmm1, [xsi + 4*RGBQUAD_SIZE]
      movdqu xmm2, [xdx - 3*RGBQUAD_SIZE]
      movdqu xmm3, [xdx - 7*RGBQUAD_SIZE]
      pshufd xmm0, xmm0, 01Bh
      pshufd xmm1, xmm1, 01Bh
      pshufd xmm2, xmm2, 01Bh
      pshufd xmm3, xmm3, 01Bh
      movdqu [xsi], xmm2
      movdqu [xsi + 4*RGBQUAD_SIZE], xmm3
      movdqu [xdx - 3*RGBQUAD_SIZE], xmm0
      movdqu [xdx - 7*RGBQUAD_SIZE], xmm1
      add xsi, 8*RGBQUAD_SIZE
      sub xdx, 8*RGBQUAD_SIZE
      sub edi, 8
    .endw
    .if edi >= 4                                        ;Exchange 4 pixels of both ends
      movdqu xmm0, [xsi]
      movdqu xmm1, [xdx - 3*RGBQUAD_SIZE]
      pshufd xmm0, xmm0, 01Bh
      pshufd xmm1, xmm1, 01Bh
      movdqu [xsi], xmm1
      movdqu [xdx - 3*RGBQUAD_SIZE], xmm0
      add xsi, 4*RGBQUAD_SIZE
      sub xdx, 4*RGBQUAD_SIZE
      sub edi, 4
    .endif
    .while edi != 0
      mov eax, [xsi]
      mov ecx, [xdx]
      mov [xsi], ecx
      mov [xdx], eax
      add xsi, RGBQUAD_SIZE
      sub xdx, RGBQUAD_SIZE
      dec edi
    .endw
    add xsi, xSkipY
    dec ebx
  .until ZERO?
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.FlipRectVer
; Purpose:    Flip a RECT vertically.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.FlipRectVer, uses xbx xdi xsi, pDstRct:PRECT
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov eax, dWidth
  shl xax, LOG2_RGBQUAD_SIZE
  mov xdi, xax                                          ;Bytes per row of the RECT
  add xax, xSkipY                                       ;Bytes per scanline
  add xdi, xax                                          ;From the end of a row to the previous row
  mov ebx, dHeight
  lea ecx, [xbx - 1]
  mul xcx
  lea xdx, [xsi + xax]                                  ;-> First pixel of the last row
  shr ebx, 1
  .while ebx != 0
    mov ecx, dWidth
    .while ecx >= 8                                     ;Exchange 8 pixels of both rows
      movdqu xmm0, [xsi]
      movdqu xmm1, [xsi + 4*RGBQUAD_SIZE]
      movdqu xmm2, [xdx]
      movdqu xmm3, [xdx + 4*RGBQUAD_SIZE]
      movdqu [xsi], xmm2
      movdqu [xsi + 4*RGBQUAD_SIZE], xmm3
      movdqu [xdx], xmm0
      movdqu [xdx + 4*RGBQUAD_SIZE], xmm1
      add xsi, 8*RGBQUAD_SIZE
      add xdx, 8*RGBQUAD_SIZE
      sub ecx, 8
    .endw
    .if ecx >= 4                                        ;Exchange 4 pixels of both rows
      movdqu xmm0, [xsi]
      movdqu xmm1, [xdx]
      movdqu [xsi], xmm1
      movdqu [xdx], xmm0
      add xsi, 4*RGBQUAD_SIZE
      add xdx, 4*RGBQUAD_SIZE
      sub ecx, 4
    .endif
    .while ecx != 0
      movd xmm0, DWORD ptr [xsi]
      movd xmm1, DWORD ptr [xdx]
      movd DWORD ptr [xsi], xmm1
      movd DWORD ptr [xdx], xmm0
      add xsi, RGBQUAD_SIZE
      add xdx, RGBQUAD_SIZE
      dec ecx
    .endw
    add xsi, xSkipY
    sub xdx, xdi
    dec ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.Gray
; Purpose:    Transform a RECT into gray scale.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.Gray, uses xbx xsi, pDstRct:PRECT
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  movdqa xmm4, XMMWORD ptr PXM_S_LumaBR
  movdqa xmm5, XMMWORD ptr PXM_S_LumaG
  PXM_SSE2_Rect PXM_SSE2_BodyGray
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.Litho
; Purpose:    Transform a RECT into a lithographic image.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.Litho, uses xbx xsi, pDstRct:PRECT, dThreshhold:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT
  PXM_SSE2_ClipDst pDstRct
  pxor xmm2, xmm2
  mov eax, dThreshhold
  test eax, eax
  .if SIGN?                                             ;Negative => exchange black and white
    pcmpeqd xmm2, xmm2
    neg eax
  .endif
  PXM_LithoLimit
  PXM_SSE2_SplatD xmm3, eax
  movdqa xmm4, XMMWORD ptr PXM_S_LumaBR
  movdqa xmm5, XMMWORD ptr PXM_S_LumaG
  PXM_SSE2_Rect PXM_SSE2_BodyLitho
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.Replace_ARGB_ARGB
; Purpose:    Replace a color with another.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.Replace_ARGB_ARGB, uses xbx xsi, pDstRct:PRECT, dDstARGB:DWORD, dSrcARGB:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov eax, dSrcARGB
  RGB2BGR eax
  mov ecx, dDstARGB
  RGB2BGR ecx
  PXM_SSE2_Replace PXM_S_MaskARGB, PXM_S_MaskARGB
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.Replace_RGB_ARGB
; Purpose:    Replace a color with another.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.Replace_RGB_ARGB, uses xbx xsi, pDstRct:PRECT, dDstARGB:DWORD, dSrcRGB:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov eax, dSrcRGB
  RGB2BGR eax
  and eax, PXM_MASK_REG_RGB
  mov ecx, dDstARGB
  RGB2BGR ecx
  PXM_SSE2_Replace PXM_S_MaskRGB, PXM_S_MaskARGB
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.Replace_RGB_RGB
; Purpose:    Replace a color with another.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.Replace_RGB_RGB, uses xbx xsi, pDstRct:PRECT, dDstRGB:DWORD, dSrcRGB:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov eax, dSrcRGB
  RGB2BGR eax
  and eax, PXM_MASK_REG_RGB
  mov ecx, dDstRGB
  RGB2BGR ecx
  PXM_SSE2_Replace PXM_S_MaskRGB, PXM_S_MaskRGB
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.ConvolveInner
; Purpose:    Inner RECT of Convolve3x3, one pixel (4 channels) per step.
;             The area is processed in strips. The source rows of a strip are converted to REAL4
;             values only once and used for 3 rows of the destination.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

PXM_CONV_COLS     equ   64                              ;Width of a strip, buffer on the stack
PXM_CONV_BIG      equ   256                             ;Width of a strip, allocated buffer
;The stack buffer must be smaller than a memory page, otherwise the stack would have to be checked

; Get the buffer for 3 converted rows. Wide areas are processed faster in wide strips, because fewer
; memory pages are touched in turn.
PXM_ConvBuffer macro Alignment:req
  mov pMem, NULL
  mov dStrip, PXM_CONV_COLS
  lea xax, bRows
  .if dWidth > PXM_CONV_COLS
    mov eax, dWidth
    .if eax > PXM_CONV_BIG
      mov eax, PXM_CONV_BIG
    .endif
    mov dStrip, eax
    add eax, 2
    imul eax, eax, 3*16
    add eax, Alignment
    mov pMem, $MemAlloc(eax)
    .if xax == NULL                                     ;Use the small buffer
      mov dStrip, PXM_CONV_COLS
      lea xax, bRows
    .endif
  .endif
  add xax, Alignment - 1
  and xax, -Alignment
  mov pBuffer, xax
  mov eax, dStrip
  add eax, 2
  shl xax, 4
  mov xPitch, xax
endm

; Convert dCols + 2 pixels. xsi -> pixels, xax -> REAL4 values. Changes xax, ecx, xdx
PXM_SSE2_ConvLoad macro
  mov xdx, xsi
  mov ecx, dCols
  add ecx, 2
  .while ecx >= 2
    movq xmm0, QWORD ptr [xsi]
    punpcklbw xmm0, xmm5
    movdqa xmm1, xmm0
    punpcklwd xmm0, xmm5
    punpckhwd xmm1, xmm5
    cvtdq2ps xmm0, xmm0
    cvtdq2ps xmm1, xmm1
    movaps XMMWORD ptr [xax], xmm0
    movaps XMMWORD ptr [xax + 16], xmm1
    add xsi, 2*RGBQUAD_SIZE
    add xax, 32
    sub ecx, 2
  .endw
  .if ecx != 0
    movd xmm0, DWORD ptr [xsi]
    punpcklbw xmm0, xmm5
    punpcklwd xmm0, xmm5
    cvtdq2ps xmm0, xmm0
    movaps XMMWORD ptr [xax], xmm0
  .endif
  mov xsi, xdx
endm

PXM_SSE2_ConvAdd macro Index:req, Reg:req
  movaps xmm1, XMMWORD ptr [Reg + 16*(Index mod 3)]
  mulps xmm1, XMMWORD ptr [xbx + 16*Index]
  addps xmm0, xmm1
endm

Method Pixelmap_SSE2.ConvolveInner, uses xbx xdi xsi, pDst:POINTER, pSrc:POINTER, dWidth:DWORD, \
                                                dHeight:DWORD, xDstBytes:XWORD, xSrcBytes:XWORD, \
                                                pFilterData:POINTER
  local r4Filter[40]:REAL4                              ;9*4 values + alignment
  local pMem:POINTER, pBuffer:POINTER, xPitch:XWORD, dStrip:DWORD
  local bRows[3*16*(PXM_CONV_COLS + 2) + 16]:BYTE, pRow0:POINTER, pRow1:POINTER, pRow2:POINTER
  local dCols:DWORD, dRows:DWORD, xDstSkip:XWORD, pSrcRow:POINTER

  cmp dWidth, 0
  jle @@EOM
  cmp dHeight, 0
  jle @@EOM

  PXM_ConvBuffer 16

  ;Copy each filter value to 4 channels, aligned to 16 bytes
  lea xbx, r4Filter
  add xbx, 15
  and xbx, -16
  mov xax, pFilterData
  xor ecx, ecx
  .repeat
    movss xmm0, REAL4 ptr [xax]
    shufps xmm0, xmm0, 0
    movaps XMMWORD ptr [xbx + xcx], xmm0
    add xax, REAL4_SIZE
    add ecx, 16
  .until ecx == 9*16

  pxor xmm5, xmm5
  movdqa xmm4, XMMWORD ptr PXM_S_MaskAlpha
  .repeat
    mov eax, dWidth                                     ;Next strip
    .if eax > dStrip
      mov eax, dStrip
    .endif
    mov dCols, eax
    shl xax, LOG2_RGBQUAD_SIZE
    mov xcx, xDstBytes
    sub xcx, xax
    mov xDstSkip, xcx
    m2m dRows, dHeight, eax
    mov xdi, pDst
    mov xsi, pSrc
    mov xax, pBuffer
    mov pRow0, xax
    mov xcx, xax
    add xcx, xPitch
    mov pRow1, xcx
    add xcx, xPitch
    mov pRow2, xcx
    PXM_SSE2_ConvLoad
    add xsi, xSrcBytes
    mov xax, pRow1
    PXM_SSE2_ConvLoad
    .repeat
      add xsi, xSrcBytes
      mov pSrcRow, xsi
      mov xax, pRow2
      PXM_SSE2_ConvLoad
      mov xax, pRow0
      mov xcx, pRow1
      mov xdx, pRow2
      mov pRow0, xcx                                    ;For the next row
      mov pRow1, xdx
      mov pRow2, xax
      mov esi, dCols
      .repeat
        movaps xmm0, XMMWORD ptr [xax]
        mulps xmm0, XMMWORD ptr [xbx]
        PXM_SSE2_ConvAdd 1, xax
        PXM_SSE2_ConvAdd 2, xax
        PXM_SSE2_ConvAdd 3, xcx
        PXM_SSE2_ConvAdd 4, xcx
        PXM_SSE2_ConvAdd 5, xcx
        PXM_SSE2_ConvAdd 6, xdx
        PXM_SSE2_ConvAdd 7, xdx
        PXM_SSE2_ConvAdd 8, xdx
        cvtps2dq xmm0, xmm0
        packssdw xmm0, xmm0
        packuswb xmm0, xmm0                             ;Limit to 0..255
        por xmm0, xmm4                                  ;Set Alpha = 255
        movd DWORD ptr [xdi], xmm0
        add xax, 16
        add xcx, 16
        add xdx, 16
        add xdi, RGBQUAD_SIZE
        dec esi
      .until ZERO?
      mov xsi, pSrcRow
      add xdi, xDstSkip
      dec dRows
    .until ZERO?
    mov eax, dStrip
    mov ecx, eax
    shl xax, LOG2_RGBQUAD_SIZE
    add pSrc, xax
    add pDst, xax
    sub dWidth, ecx
  .until CARRY? || ZERO?
  .if pMem != NULL
    MemFree pMem
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_BlurTaps
; Purpose:    Calculate p0 - 2*p1 + p2 for each channel of a pixel row, 4 pixels per step.
; Arguments:  Arg1: Index of the first POINTER in pTaps. xax -> PXM_BLUR, ecx = number of pixels.
;             Arg2: TRUE = subtract the result from the values in pDiff.

PXM_SSE2_BlurTaps macro Index:req, Subtract:req
  mov xsi, [xax].PXM_BLUR.pTaps[(Index + 0)*sizeof(POINTER)]
  mov xbx, [xax].PXM_BLUR.pTaps[(Index + 1)*sizeof(POINTER)]
  mov xdx, [xax].PXM_BLUR.pTaps[(Index + 2)*sizeof(POINTER)]
  mov xdi, [xax].PXM_BLUR.pDiff
  pxor xmm5, xmm5
  align 16
  .repeat
    movdqu xmm0, [xsi]
    movdqu xmm2, [xbx]
    movdqa xmm1, xmm0
    movdqa xmm3, xmm2
    punpcklbw xmm0, xmm5
    punpckhbw xmm1, xmm5
    punpcklbw xmm2, xmm5
    punpckhbw xmm3, xmm5
    psllw xmm2, 1
    psllw xmm3, 1
    psubw xmm0, xmm2
    psubw xmm1, xmm3
    movdqu xmm2, [xdx]
    movdqa xmm3, xmm2
    punpcklbw xmm2, xmm5
    punpckhbw xmm3, xmm5
    paddw xmm0, xmm2
    paddw xmm1, xmm3
    if Subtract
      movdqa xmm2, [xdi]
      movdqa xmm3, [xdi + 16]
      psubw xmm2, xmm0
      psubw xmm3, xmm1
      movdqa [xdi], xmm2
      movdqa [xdi + 16], xmm3
    else
      movdqa [xdi], xmm0
      movdqa [xdi + 16], xmm1
    endif
    add xsi, 4*RGBQUAD_SIZE
    add xbx, 4*RGBQUAD_SIZE
    add xdx, 4*RGBQUAD_SIZE
    add xdi, 32
    sub ecx, 4
  .until CARRY? || ZERO?
endm

; Divide the sums of a pixel in Reg and store it. xbx -> PXM_BLUR. Changes xmm4, xmm5
PXM_SSE2_BlurDivide macro Reg:req, Dst:req
  movdqa xmm4, Reg
  movdqa xmm5, Reg
  psrlq xmm5, 32
  pmuludq xmm4, XMMWORD ptr [xbx].PXM_BLUR.dMul
  pmuludq xmm5, XMMWORD ptr [xbx].PXM_BLUR.dMul
  psrlq xmm4, XMMWORD ptr [xbx].PXM_BLUR.dShifts
  psrlq xmm5, XMMWORD ptr [xbx].PXM_BLUR.dShifts
  psllq xmm5, 32
  por xmm4, xmm5
  packssdw xmm4, xmm4
  packuswb xmm4, xmm4
  movd DWORD ptr Dst, xmm4
endm

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.BlurRowHor
; Purpose:    Blur a pixel row in horizontal direction, one pixel (4 channels) per step.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.BlurRowHor, uses xbx xdi xsi, pDst:POINTER, pBlur:POINTER
  mov xax, pBlur
  mov ecx, [xax].PXM_BLUR.dLag
  add ecx, [xax].PXM_BLUR.dSkip
  add ecx, [xax].PXM_BLUR.dCount
  PXM_SSE2_BlurTaps 0, FALSE

  mov xbx, pBlur
  mov xdi, pDst
  mov xsi, [xbx].PXM_BLUR.pDiff                         ;-> e[n-c]
  mov edx, [xbx].PXM_BLUR.dLag
  shl edx, 3                                            ;Distance to e[n]
  pxor xmm0, xmm0                                       ;A
  pxor xmm1, xmm1                                       ;B
  movdqa xmm2, XMMWORD ptr [xbx].PXM_BLUR.dStart        ;Sum
  mov ecx, [xbx].PXM_BLUR.dSkip
  .if ecx != 0
    align 16
    .repeat
      movq xmm3, QWORD ptr [xsi + xdx]
      movq xmm4, QWORD ptr [xsi]
      psubw xmm3, xmm4
      punpcklwd xmm3, xmm3
      psrad xmm3, 16
      paddd xmm0, xmm3
      paddd xmm1, xmm0
      paddd xmm2, xmm1
      add xsi, 8
      dec ecx
    .until ZERO?
  .endif
  mov ecx, [xbx].PXM_BLUR.dCount
  align 16
  .repeat
    movdqu xmm3, [xsi + xdx]
    movdqu xmm4, [xsi]
    psubw xmm3, xmm4
    movdqa xmm4, xmm3
    punpcklwd xmm4, xmm4
    psrad xmm4, 16
    paddd xmm0, xmm4
    paddd xmm1, xmm0
    paddd xmm2, xmm1
    PXM_SSE2_BlurDivide xmm2, [xdi]
    punpckhwd xmm3, xmm3
    psrad xmm3, 16
    paddd xmm0, xmm3
    paddd xmm1, xmm0
    paddd xmm2, xmm1
    PXM_SSE2_BlurDivide xmm2, [xdi + RGBQUAD_SIZE]
    add xsi, 16
    add xdi, 2*RGBQUAD_SIZE
    sub ecx, 2
  .until CARRY? || ZERO?
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.BlurRowVer
; Purpose:    Go to the next row of the vertical direction, one pixel (4 channels) per step.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

PXM_SSE2_BlurSums macro
  movq xmm0, QWORD ptr [xsi]
  punpcklwd xmm0, xmm0
  psrad xmm0, 16
  paddd xmm0, [xax]
  movdqa [xax], xmm0                                    ;A
  paddd xmm0, [xax + xdx]
  movdqa [xax + xdx], xmm0                              ;B
  paddd xmm0, [xax + 2*xdx]
  movdqa [xax + 2*xdx], xmm0                            ;Sum
endm

Method Pixelmap_SSE2.BlurRowVer, uses xbx xdi xsi, pDst:POINTER, pBlur:POINTER
  mov xax, pBlur
  mov ecx, [xax].PXM_BLUR.dCount
  PXM_SSE2_BlurTaps 0, FALSE
  mov ecx, [xax].PXM_BLUR.dCount
  PXM_SSE2_BlurTaps 3, TRUE

  mov xbx, xax
  mov xdi, pDst
  mov xsi, [xbx].PXM_BLUR.pDiff
  mov xax, [xbx].PXM_BLUR.pState
  mov xdx, [xbx].PXM_BLUR.xStatePitch
  mov ecx, [xbx].PXM_BLUR.dCount
  .if xdi != NULL
    align 16
    .repeat
      PXM_SSE2_BlurSums
      PXM_SSE2_BlurDivide xmm0, [xdi]
      add xsi, 8
      add xax, 16
      add xdi, RGBQUAD_SIZE
      dec ecx
    .until ZERO?
  .else
    align 16
    .repeat
      PXM_SSE2_BlurSums
      add xsi, 8
      add xax, 16
      dec ecx
    .until ZERO?
  .endif
MethodEnd

; ==================================================================================================
; Flood fill
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macros:     PXM_SSE2_FloodCompare, PXM_SSE2_FloodBits
; Purpose:    Compare 4 or 16 pixels. xbx -> PXM_FLOOD, xsi -> pixels.
; Return:     Reg = -1 for each similar pixel. eax = bits of 16 pixels.

PXM_SSE2_FloodCompare macro Reg:req, Offset:req
  movdqu Reg, XMMWORD ptr [xsi + Offset]
  movdqa xmm4, XMMWORD ptr [xbx].PXM_FLOOD.dRef
  movdqa xmm5, xmm4
  psubusb xmm4, Reg                                     ;One of the differences is 0
  psubusb Reg, xmm5
  por Reg, xmm4
  psubusb Reg, XMMWORD ptr [xbx].PXM_FLOOD.dLimit
  pand Reg, XMMWORD ptr [xbx].PXM_FLOOD.dMask
  pxor xmm5, xmm5
  pcmpeqd Reg, xmm5
endm

PXM_SSE2_FloodBits macro
  PXM_SSE2_FloodCompare xmm0, 0
  PXM_SSE2_FloodCompare xmm1, 16
  PXM_SSE2_FloodCompare xmm2, 32
  PXM_SSE2_FloodCompare xmm3, 48
  packssdw xmm0, xmm1
  packssdw xmm2, xmm3
  packsswb xmm0, xmm2
  pmovmskb eax, xmm0
  xor eax, [xbx].PXM_FLOOD.dInvert
endm

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.FloodMask
; Purpose:    Compare the pixels of a row for FloodFill.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.FloodMask, uses xbx xdi xsi, pBits:POINTER, pPixels:POINTER, dCount:DWORD, pFlood:POINTER
  local bBuffer[16*RGBQUAD_SIZE]:BYTE

  mov xbx, pFlood
  mov xsi, pPixels
  mov xdi, pBits
  mov edx, dCount
  sub edx, 16
  .if !CARRY?
    align 16
    .repeat
      PXM_SSE2_FloodBits
      mov WORD ptr [xdi], ax
      add xsi, 16*RGBQUAD_SIZE
      add xdi, sizeof(WORD)
      sub edx, 16
    .until CARRY?
  .endif
  add edx, 16
  .if !ZERO?                                            ;Last 1 to 15 pixels
    mov dCount, edx
    mov xax, xdi
    lea xdi, bBuffer
    mov ecx, edx
    mov xdx, xax
    rep movsd
    mov xdi, xdx
    lea xsi, bBuffer
    PXM_SSE2_FloodBits
    mov ecx, dCount
    mov edx, 1
    shl edx, cl
    dec edx
    and eax, edx
    mov WORD ptr [xdi], ax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.FloodRun
; Purpose:    Store a color in some consecutive pixels.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.FloodRun,, pPixels:POINTER, dCount:DWORD, dPixel:DWORD
  movd xmm0, dPixel
  pshufd xmm0, xmm0, 0
  mov xax, pPixels
  mov ecx, dCount
  lea xdx, [xax + 4*xcx - 16]                           ;Last 4 pixels
  movdqu XMMWORD ptr [xax], xmm0
  add xax, 16
  and xax, -16
  align 16
  .while xax < xdx
    movdqa XMMWORD ptr [xax], xmm0
    add xax, 16
  .endw
  movdqu XMMWORD ptr [xdx], xmm0
MethodEnd

; ==================================================================================================
; Other methods
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.Clone
; Purpose:    Duplicate the Pixelmap object.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.Clone, uses xbx xsi
  SetObject xsi
  New Pixelmap_SSE2
  .if xax != NULL
    mov xbx, xax
    OCall xbx::Pixelmap_SSE2.Init, [xsi].pOwner, [xsi].dWidth, [xsi].dHeight
    .if [xbx].$Obj(Pixelmap_SSE2).dErrorCode == OBJ_OK
      invoke MemClone, [xbx].$Obj(Pixelmap_SSE2).pPixels, [xsi].pPixels, \
                       [xbx].$Obj(Pixelmap_SSE2).BmpInfo.BITMAPINFO.bmiHeader.biSizeImage
      mov xax, xbx                                      ;Return value
    .else
      Destroy xbx
      xor eax, eax
    .endif
  .else
    OCall xsi.ErrorReport, NULL, PXM_OUT_OF_MEMORY
    xor eax, eax
  .endif
MethodEnd

; ==================================================================================================
; Virtual pixels
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_Locate
; Purpose:    Check the coordinates and calculate the weights of the 4 pixels.
; Arguments:  Arg1: Label for a wrong y coordinate.
;             Arg2: Label for a wrong x coordinate.
; Return:     xsi -> pixel 00, r4W = weights 00, 10, 01, 11, xStepX and xStepY = distance to the
;             next pixel or 0, xbx -> Gam2Lin table, xdi -> Lin2Gam table.

PXM_SSE2_LocateAxis macro XCoor:req, Reg32:req, Limit:req, StepVar:req, StepVal:req, ErrLabel:req
  local @@Whole

  xorps xmm5, xmm5
  comiss XCoor, xmm5
  jb ErrLabel                                           ;Negative or NaN
  cvttss2si Reg32, XCoor
  cmp Reg32, Limit
  jae ErrLabel
  cvtsi2ss xmm3, Reg32
  subss XCoor, xmm3                                     ;Fraction
  mov StepVar, 0
  comiss XCoor, xmm5
  je @@Whole
  mov edx, Reg32
  inc edx
  cmp edx, Limit
  jae ErrLabel
  mov xdx, StepVal
  mov StepVar, xdx
@@Whole:
endm

PXM_SSE2_Locate macro ErrY:req, ErrX:req
  movss xmm1, r4CoorY
  movss xmm0, r4CoorX
  mov edi, [xsi].dWidth
  shl xdi, LOG2_RGBQUAD_SIZE
  PXM_SSE2_LocateAxis xmm1, eax, [xsi].dHeight, xStepY, xdi, ErrY             ;B = y - y0
  PXM_SSE2_LocateAxis xmm0, ecx, [xsi].dWidth, xStepX, RGBQUAD_SIZE, ErrX     ;A = x - x0

  movss xmm2, xmm0
  mulss xmm2, xmm1                                      ;f11 = AxB
  movss r4W[3*REAL4_SIZE], xmm2
  movss xmm3, PXM_S_r4One
  subss xmm3, xmm0
  subss xmm3, xmm1
  addss xmm3, xmm2                                      ;f00 = 1 - A - B + AxB
  movss r4W[0*REAL4_SIZE], xmm3
  subss xmm0, xmm2                                      ;f10 = A - AxB
  movss r4W[1*REAL4_SIZE], xmm0
  subss xmm1, xmm2                                      ;f01 = B - AxB
  movss r4W[2*REAL4_SIZE], xmm1

  mul [xsi].dWidth
  add eax, ecx
  mov xbx, [xsi].pGam2LinTable
  mov xdi, [xsi].pLin2GamTable
  mov xsi, [xsi].pPixels
  lea xsi, [xsi + RGBQUAD_SIZE*xax]
  ReleaseObject
endm

; Load the pixel at [xsi] as 4 linear REAL4 values: blue, green, red, alpha
PXM_SSE2_LoadLinear macro XReg:req, Pixel:req
  mov eax, Pixel
  movzx ecx, al
  movzx ecx, BYTE ptr [xbx + xcx]
  movd XReg, ecx
  movzx ecx, ah
  movzx ecx, BYTE ptr [xbx + xcx]
  pinsrw XReg, ecx, 2
  shr eax, 16
  movzx ecx, al
  movzx ecx, BYTE ptr [xbx + xcx]
  pinsrw XReg, ecx, 4
  movzx ecx, ah                                         ;Alpha is linear per definition
  pinsrw XReg, ecx, 6
  cvtdq2ps XReg, XReg
endm

; Mix the color in xmm0 with the pixel at [xsi]
PXM_SSE2_MixPixel macro Index:req, SetAlpha:req
  PXM_SSE2_LoadLinear xmm2, <DWORD ptr [xsi]>
  movss xmm3, r4W[Index*REAL4_SIZE]
  movss xmm4, PXM_S_r4One
  subss xmm4, xmm3
  shufps xmm3, xmm3, 0
  shufps xmm4, xmm4, 0
  mulps xmm3, xmm0
  mulps xmm2, xmm4
  addps xmm2, xmm3
  cvtps2dq xmm2, xmm2
  for Channel, <PXM_CHANNEL_OFFSET_BLUE, PXM_CHANNEL_OFFSET_GREEN, PXM_CHANNEL_OFFSET_RED>
    pextrw ecx, xmm2, 2*Channel
    movzx eax, BYTE ptr [xdi + xcx]
    mov BYTE ptr [xsi + Channel], al
  endm
  if SetAlpha
    pextrw ecx, xmm2, 2*PXM_CHANNEL_OFFSET_ALPHA
    mov BYTE ptr [xsi + PXM_CHANNEL_OFFSET_ALPHA], cl
  endif
endm

; Mix the color dARGB with up to 4 pixels
PXM_SSE2_MixPixels macro SetAlpha:req
  mov edx, dARGB
  RGB2BGR edx
  PXM_SSE2_LoadLinear xmm0, edx
  PXM_SSE2_MixPixel 0, SetAlpha
  .if xStepX != 0
    add xsi, xStepX
    PXM_SSE2_MixPixel 1, SetAlpha
    sub xsi, xStepX
  .endif
  .if xStepY != 0
    add xsi, xStepY
    PXM_SSE2_MixPixel 2, SetAlpha
    .if xStepX != 0
      add xsi, xStepX
      PXM_SSE2_MixPixel 3, SetAlpha
    .endif
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.BlendVirtualPixel
; Purpose:    See Pixelmap_SCL.inc

Method Pixelmap_SSE2.BlendVirtualPixel, uses xbx xdi xsi, r4CoorX:REAL4, r4CoorY:REAL4, dARGB:DWORD
  local r4W[4]:REAL4, xStepX:XWORD, xStepY:XWORD

  SetObject xsi
  PXM_SSE2_Locate @@ErrY, @@ErrX

  movzx eax, BYTE ptr dARGB[PXM_CHANNEL_OFFSET_ALPHA]   ;Scale the weights with alpha
  cvtsi2ss xmm1, eax
  divss xmm1, PXM_S_r4_255
  shufps xmm1, xmm1, 0
  movups xmm0, XMMWORD ptr r4W
  mulps xmm0, xmm1
  movups XMMWORD ptr r4W, xmm0

  PXM_SSE2_MixPixels FALSE
  jmp @@EOM
@@ErrX:
  DbgWarning "X coordinate out of range in BlendVirtualPixel"
  jmp @@EOM
@@ErrY:
  DbgWarning "Y coordinate out of range in BlendVirtualPixel"
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.SetVirtualPixel
; Purpose:    See Pixelmap_SCL.inc

Method Pixelmap_SSE2.SetVirtualPixel, uses xbx xdi xsi, r4CoorX:REAL4, r4CoorY:REAL4, dARGB:DWORD
  local r4W[4]:REAL4, xStepX:XWORD, xStepY:XWORD

  SetObject xsi
  PXM_SSE2_Locate @@ErrY, @@ErrX
  PXM_SSE2_MixPixels TRUE
  jmp @@EOM
@@ErrX:
  DbgWarning "X coordinate out of range in SetVirtualPixel"
  jmp @@EOM
@@ErrY:
  DbgWarning "Y coordinate out of range in SetVirtualPixel"
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.GetVirtualPixel
; Purpose:    See Pixelmap_SCL.inc

PXM_SSE2_AddPixel macro Index:req
  PXM_SSE2_LoadLinear xmm2, <DWORD ptr [xsi]>
  movss xmm3, r4W[Index*REAL4_SIZE]
  shufps xmm3, xmm3, 0
  mulps xmm2, xmm3
  addps xmm0, xmm2
endm

Method Pixelmap_SSE2.GetVirtualPixel, uses xbx xdi xsi, r4CoorX:REAL4, r4CoorY:REAL4
  local r4W[4]:REAL4, xStepX:XWORD, xStepY:XWORD

  SetObject xsi
  PXM_SSE2_Locate @@ErrY, @@ErrX
  xorps xmm0, xmm0
  PXM_SSE2_AddPixel 0
  add xsi, xStepX
  PXM_SSE2_AddPixel 1
  add xsi, xStepY
  PXM_SSE2_AddPixel 3
  sub xsi, xStepX
  PXM_SSE2_AddPixel 2
  cvtps2dq xmm0, xmm0

  pextrw ecx, xmm0, 2*PXM_CHANNEL_OFFSET_ALPHA          ;Compose the color
  mov eax, ecx
  shl eax, 8
  pextrw ecx, xmm0, 2*PXM_CHANNEL_OFFSET_BLUE
  mov al, BYTE ptr [xdi + xcx]
  shl eax, 8
  pextrw ecx, xmm0, 2*PXM_CHANNEL_OFFSET_GREEN
  mov al, BYTE ptr [xdi + xcx]
  shl eax, 8
  pextrw ecx, xmm0, 2*PXM_CHANNEL_OFFSET_RED
  mov al, BYTE ptr [xdi + xcx]
  jmp @@EOM
@@ErrX:
  DbgWarning "X coordinate out of range in GetVirtualPixel"
  SetObject xsi
  OCall xsi.ErrorReport, NULL, PXM_OUT_OF_X_RANGE
  xor eax, eax
  jmp @@EOM
@@ErrY:
  DbgWarning "Y coordinate out of range in GetVirtualPixel"
  SetObject xsi
  OCall xsi.ErrorReport, NULL, PXM_OUT_OF_Y_RANGE
  xor eax, eax
MethodEnd
; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.GetVirtualComponent
; Purpose:    See Pixelmap_SCL.inc

; Return the offset of the channel dChannel in xax
PXM_SSE2_ChannelOffset macro
  mov edx, dChannel
  mov xax, offset PXM_CHANNEL_OFFSET_TABLE
  movzx eax, BYTE ptr [xax + xdx]
endm

; xmm0 += weight*component. xsi -> component of the pixel
PXM_SSE2_AddComponent macro Index:req, IsAlpha:req
  movzx ecx, BYTE ptr [xsi]
  ife IsAlpha
    movzx ecx, BYTE ptr [xbx + xcx]
  endif
  cvtsi2ss xmm2, ecx
  mulss xmm2, r4W[Index*REAL4_SIZE]
  addss xmm0, xmm2
endm

PXM_SSE2_AddComponents macro IsAlpha:req
  PXM_SSE2_AddComponent 0, IsAlpha
  add xsi, xStepX
  PXM_SSE2_AddComponent 1, IsAlpha
  add xsi, xStepY
  PXM_SSE2_AddComponent 3, IsAlpha
  sub xsi, xStepX
  PXM_SSE2_AddComponent 2, IsAlpha
  cvtss2si eax, xmm0
endm

Method Pixelmap_SSE2.GetVirtualComponent, uses xbx xdi xsi, r4CoorX:REAL4, r4CoorY:REAL4, dChannel:DWORD
  local r4W[4]:REAL4, xStepX:XWORD, xStepY:XWORD

  SetObject xsi
  PXM_SSE2_Locate @@ErrY, @@ErrX
  PXM_SSE2_ChannelOffset
  add xsi, xax                                          ;xsi -> component
  xorps xmm0, xmm0
  .if eax == PXM_CHANNEL_OFFSET_ALPHA
    PXM_SSE2_AddComponents TRUE
  .else
    PXM_SSE2_AddComponents FALSE
    movzx eax, BYTE ptr [xdi + xax]                     ;Linear to Gamma space
  .endif
  jmp @@EOM
@@ErrX:
  DbgWarning "X coordinate out of range in GetVirtualComponent"
  SetObject xsi
  OCall xsi.ErrorReport, NULL, PXM_OUT_OF_X_RANGE
  xor eax, eax
  jmp @@EOM
@@ErrY:
  DbgWarning "Y coordinate out of range in GetVirtualComponent"
  SetObject xsi
  OCall xsi.ErrorReport, NULL, PXM_OUT_OF_Y_RANGE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.SetVirtualComponent
; Purpose:    See Pixelmap_SCL.inc

; Mix the component in xmm0 with the component at [xsi]
PXM_SSE2_MixComponent macro Index:req, IsAlpha:req
  movzx ecx, BYTE ptr [xsi]
  ife IsAlpha
    movzx ecx, BYTE ptr [xbx + xcx]
  endif
  cvtsi2ss xmm2, ecx
  movss xmm3, r4W[Index*REAL4_SIZE]
  movss xmm4, PXM_S_r4One
  subss xmm4, xmm3
  mulss xmm3, xmm0
  mulss xmm2, xmm4
  addss xmm2, xmm3
  cvtss2si ecx, xmm2
  ife IsAlpha
    movzx ecx, BYTE ptr [xdi + xcx]
  endif
  mov BYTE ptr [xsi], cl
endm

PXM_SSE2_MixComponents macro IsAlpha:req
  cvtsi2ss xmm0, ecx
  PXM_SSE2_MixComponent 0, IsAlpha
  .if xStepX != 0
    add xsi, xStepX
    PXM_SSE2_MixComponent 1, IsAlpha
    sub xsi, xStepX
  .endif
  .if xStepY != 0
    add xsi, xStepY
    PXM_SSE2_MixComponent 2, IsAlpha
    .if xStepX != 0
      add xsi, xStepX
      PXM_SSE2_MixComponent 3, IsAlpha
    .endif
  .endif
endm

Method Pixelmap_SSE2.SetVirtualComponent, uses xbx xdi xsi, r4CoorX:REAL4, r4CoorY:REAL4, \
                                                dChannel:DWORD, dComponent:DWORD
  local r4W[4]:REAL4, xStepX:XWORD, xStepY:XWORD

  .if dComponent > 255
    ACall pSelf::Pixelmap_SSE2.SetVirtualComponent, r4CoorX, r4CoorY, dChannel, dComponent
    ExitMethod
  .endif
  SetObject xsi
  PXM_SSE2_Locate @@ErrY, @@ErrX
  PXM_SSE2_ChannelOffset
  add xsi, xax                                          ;xsi -> component
  mov ecx, dComponent
  .if eax == PXM_CHANNEL_OFFSET_ALPHA
    PXM_SSE2_MixComponents TRUE
  .else
    movzx ecx, BYTE ptr [xbx + xcx]                     ;Gamma to linear color space
    PXM_SSE2_MixComponents FALSE
  .endif
  jmp @@EOM
@@ErrX:
  DbgWarning "X coordinate out of range in SetVirtualComponent"
  jmp @@EOM
@@ErrY:
  DbgWarning "Y coordinate out of range in SetVirtualComponent"
MethodEnd

endif
