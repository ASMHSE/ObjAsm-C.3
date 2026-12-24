; ==================================================================================================
; Title:      Pixelmap_SSE2.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Pixelmap object, SSE2 code.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Derived from Pixelmap_SCL. Only the methods with faster code are redefined, all other
;               methods are inherited. Methods, arguments and resulting pixels are the same, except
;               for rare rounding differences in Convolve3x3, GetVirtualPixel and SetVirtualPixel.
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
  RedefineMethod  DrawLine,             SDWORD, SDWORD, SDWORD, SDWORD, DWORD
  RedefineMethod  FillRect,             PRECT, DWORD
  RedefineMethod  FillRectChannel,      PRECT, DWORD, DWORD
  RedefineMethod  FillRectGradHor,      PRECT, DWORD, DWORD
  RedefineMethod  FillRectGradVer,      PRECT, DWORD, DWORD
  RedefineMethod  FlipRectHor,          PRECT
  RedefineMethod  FlipRectVer,          PRECT
  RedefineMethod  GetVirtualPixel,      REAL4, REAL4
  RedefineMethod  Gray,                 PRECT
  RedefineMethod  Litho,                PRECT, DWORD
  RedefineMethod  Replace_ARGB_ARGB,    PRECT, DWORD, DWORD
  RedefineMethod  Replace_RGB_ARGB,     PRECT, DWORD, DWORD
  RedefineMethod  Replace_RGB_RGB,      PRECT, DWORD, DWORD
  RedefineMethod  SetAlphaMask,         POINTER, PRECT, POINT, DWORD
  RedefineMethod  SetVirtualPixel,      REAL4, REAL4, DWORD

  Private
  RedefineMethod  ConvolveInner,        POINTER, POINTER, DWORD, DWORD, XWORD, XWORD, POINTER
  PrivateEnd
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.const
align 16
PXM_S_w1          WORD    8 dup(1)
PXM_S_w256        WORD    8 dup(256)
PXM_S_Gray        WORD    25, 129, 66, 0, 25, 129, 66, 0
PXM_S_d128        DWORD   4 dup(128)
PXM_S_d16         DWORD   4 dup(16)
PXM_S_MaskRGB     DWORD   4 dup(PXM_MASK_REG_RGB)
PXM_S_MaskAlpha   DWORD   4 dup(PXM_MASK_REG_ALPHA)
PXM_S_MaskARGB    DWORD   4 dup(PXM_MASK_REG_ARGB)
PXM_S_r4One       REAL4   1.0
PXM_S_r4_255    REAL4   255.0

.code

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_Row
; Purpose:    Process a row of pixels in place, 4 pixels per step. The rest is done pixel by pixel.
; Arguments:  Arg1: Name of a macro that changes the pixels in xmm0.
; Uses:       ebx, xsi -> first pixel. Returns xsi -> behind the last pixel.

PXM_SSE2_Row macro Body:req
  mov ebx, dWidth
  shr ebx, 2
  .while !ZERO?
    movdqu xmm0, [xsi]
    Body
    movdqu [xsi], xmm0
    add xsi, 4*RGBQUAD_SIZE
    dec ebx
  .endw
  mov ebx, dWidth
  and ebx, 3
  .while !ZERO?
    movd xmm0, DWORD ptr [xsi]
    Body
    movd DWORD ptr [xsi], xmm0
    add xsi, RGBQUAD_SIZE
    dec ebx
  .endw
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
  .repeat
    mov ebx, dWidth
    shr ebx, 2
    .while !ZERO?
      movdqu xmm0, [xsi]
      movdqu xmm1, [xdi]
      Body
      movdqu [xdi], xmm0
      add xsi, 4*RGBQUAD_SIZE
      add xdi, 4*RGBQUAD_SIZE
      dec ebx
    .endw
    mov ebx, dWidth
    and ebx, 3
    .while !ZERO?
      movd xmm0, DWORD ptr [xsi]
      movd xmm1, DWORD ptr [xdi]
      Body
      movd DWORD ptr [xdi], xmm0
      add xsi, RGBQUAD_SIZE
      add xdi, RGBQUAD_SIZE
      dec ebx
    .endw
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
; Uses:       xmm2, xmm3, xmm4. xmm5 = 0.

PXM_SSE2_HalfAlpha macro Unpack:req, XSrc:req
  movdqa xmm3, xmm1
  Unpack XSrc, xmm5
  Unpack xmm3, xmm5
  pshuflw xmm4, XSrc, 0FFh
  pshufhw xmm4, xmm4, 0FFh                              ;Alpha
  paddw xmm4, XMMWORD ptr PXM_S_w1
  pmullw XSrc, xmm4
  psubw xmm4, XMMWORD ptr PXM_S_w1
  psubw xmm4, XMMWORD ptr PXM_S_w256                    ;-(256 - Alpha)
  pmullw xmm3, xmm4
  psubw XSrc, xmm3
  psrlw XSrc, 8
endm

PXM_SSE2_BodyAlpha macro
  movdqa xmm2, xmm0
  PXM_SSE2_HalfAlpha punpcklbw, xmm0
  PXM_SSE2_HalfAlpha punpckhbw, xmm2
  packuswb xmm0, xmm2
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
  .if ecx >= 16
    mov xdi, xsi
    rep stosd
    mov xsi, xdi
  .else
    .repeat                                             ;rep stosd starts too slowly for some pixels
      mov [xsi], eax
      add xsi, RGBQUAD_SIZE
      dec ecx
    .until ZERO?
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Gray, Litho

PXM_SSE2_Luma macro                                     ;xmm4 = Factors, xmm5 = 0
  movdqa xmm1, xmm0
  punpcklbw xmm0, xmm5
  punpckhbw xmm1, xmm5
  pmaddwd xmm0, xmm4                                    ;25*Blue + 129*Green, 66*Red
  pmaddwd xmm1, xmm4
  movdqa xmm2, xmm0
  shufps xmm0, xmm1, 088h
  shufps xmm2, xmm1, 0DDh
  paddd xmm0, xmm2
  paddd xmm0, XMMWORD ptr PXM_S_d128
  psrld xmm0, 8
  paddd xmm0, XMMWORD ptr PXM_S_d16
endm

PXM_SSE2_BodyGray macro
  PXM_SSE2_Luma
  movdqa xmm1, xmm0
  pslld xmm1, 8
  por xmm0, xmm1
  pslld xmm1, 8
  por xmm0, xmm1
endm

PXM_SSE2_BodyLitho macro                                ;xmm3 = Threshhold
  PXM_SSE2_Luma
  pcmpgtd xmm0, xmm3                                    ;-1 => white
  movd xmm1, dBlack
  pshufd xmm1, xmm1, 0
  pxor xmm0, xmm1                                       ;Exchange black and white
  pand xmm0, XMMWORD ptr PXM_S_MaskRGB
endm

; --------------------------------------------------------------------------------------------------
; Brightness

PXM_SSE2_BodyBright macro                               ;xmm3 = Factor, xmm4 = Inversion, xmm5 = 0
  pxor xmm0, xmm4
  movdqa xmm1, xmm0
  movdqa xmm2, xmm0
  punpcklbw xmm0, xmm5
  punpckhbw xmm1, xmm5
  pmullw xmm0, xmm3
  pmullw xmm1, xmm3
  psrlw xmm0, 7
  psrlw xmm1, 7
  packuswb xmm0, xmm1
  pand xmm0, XMMWORD ptr PXM_S_MaskRGB
  pand xmm2, XMMWORD ptr PXM_S_MaskAlpha                ;Preserve alpha
  por xmm0, xmm2
  pxor xmm0, xmm4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_SSE2_Replace
; Purpose:    Replace a color. eax = pixel color to replace, ecx = new pixel color.
; Arguments:  Arg1: Mask of the compared bits (PXM_S_MaskXXX).
;             Arg2: Mask of the replaced bits (PXM_S_MaskXXX).

PXM_SSE2_BodyReplace macro                              ;xmm3 = Old color, xmm4 = New color
  movdqa xmm1, xmm0
  pand xmm1, XMMWORD ptr $$PxmCmpMask
  pcmpeqd xmm1, xmm3
  pand xmm1, XMMWORD ptr $$PxmSetMask
  movdqa xmm2, xmm1
  pandn xmm1, xmm0
  pand xmm2, xmm4
  por xmm1, xmm2
  movdqa xmm0, xmm1
endm

PXM_SSE2_Replace macro CmpMask:req, SetMask:req
  $$PxmCmpMask textequ <CmpMask>
  $$PxmSetMask textequ <SetMask>
  PXM_SSE2_SplatD xmm3, eax
  PXM_SSE2_SplatD xmm4, ecx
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
  pxor xmm5, xmm5
  PXM_SSE2_Transfer PXM_SSE2_BodyAlpha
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

  SetObject xsi
  .if [xsi].hDIBSection != 0
    mov eax, [xsi].BmpInfo.BITMAPINFO.bmiHeader.biSizeImage     ;In BYTEs
    shr eax, LOG2_RGBQUAD_SIZE                          ;In pixels
    mov dWidth, eax                                     ;All rows are processed as one row
    mov xsi, [xsi].pPixels
    ReleaseObject
    pxor xmm5, xmm5
    pxor xmm4, xmm4
    mov eax, dLum
    .if eax > 127
      pcmpeqd xmm4, xmm4                                ;Work with the inverted colors
      neg eax
      add eax, 256
    .endif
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
      rep movsd                                         ;xsi -> previous row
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
    pxor xmm5, xmm5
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
    .while edi >= 4                                     ;Exchange 4 pixels of both ends
      movdqu xmm0, [xsi]
      movdqu xmm1, [xdx - 3*RGBQUAD_SIZE]
      pshufd xmm0, xmm0, 01Bh
      pshufd xmm1, xmm1, 01Bh
      movdqu [xsi], xmm1
      movdqu [xdx - 3*RGBQUAD_SIZE], xmm0
      add xsi, 4*RGBQUAD_SIZE
      sub xdx, 4*RGBQUAD_SIZE
      sub edi, 4
    .endw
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
    .while ecx >= 4                                     ;Exchange 4 pixels of both rows
      movdqu xmm0, [xsi]
      movdqu xmm1, [xdx]
      movdqu [xsi], xmm1
      movdqu [xdx], xmm0
      add xsi, 4*RGBQUAD_SIZE
      add xdx, 4*RGBQUAD_SIZE
      sub ecx, 4
    .endw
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
  pxor xmm5, xmm5
  movdqa xmm4, XMMWORD ptr PXM_S_Gray
  PXM_SSE2_Rect PXM_SSE2_BodyGray
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.Litho
; Purpose:    Transform a RECT into a lithographic image.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_SSE2.Litho, uses xbx xsi, pDstRct:PRECT, dThreshhold:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT
  local dBlack:DWORD

  PXM_SSE2_ClipDst pDstRct
  mov dBlack, 0
  mov eax, dThreshhold
  test eax, eax
  .if SIGN?                                             ;Negative => exchange black and white
    mov dBlack, 0FFFFFFFFh
    neg eax
  .endif
  PXM_SSE2_SplatD xmm3, eax
  pxor xmm5, xmm5
  movdqa xmm4, XMMWORD ptr PXM_S_Gray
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
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

PXM_SSE2_ConvAdd macro Index:req, Addr:req
  movd xmm1, DWORD ptr [Addr + RGBQUAD_SIZE*(Index mod 3)]
  punpcklbw xmm1, xmm5
  punpcklwd xmm1, xmm5
  cvtdq2ps xmm1, xmm1
  mulps xmm1, XMMWORD ptr [xbx + 16*Index]
  if Index eq 0
    movaps xmm0, xmm1
  else
    addps xmm0, xmm1
  endif
endm

Method Pixelmap_SSE2.ConvolveInner, uses xbx xdi xsi, pDst:POINTER, pSrc:POINTER, dWidth:DWORD, \
                                                dHeight:DWORD, xDstBytes:XWORD, xSrcBytes:XWORD, \
                                                pFilterData:POINTER
  local r4Filter[40]:REAL4                              ;9*4 values + alignment

  cmp dWidth, 0
  jle @@EOM
  cmp dHeight, 0
  jle @@EOM
  mov xsi, pSrc
  mov xdi, pDst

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
  mov xdx, xSrcBytes
  .repeat
    mov ecx, dWidth
    .repeat
      PXM_SSE2_ConvAdd 0, xsi
      PXM_SSE2_ConvAdd 1, xsi
      PXM_SSE2_ConvAdd 2, xsi
      PXM_SSE2_ConvAdd 3, xsi + xdx
      PXM_SSE2_ConvAdd 4, xsi + xdx
      PXM_SSE2_ConvAdd 5, xsi + xdx
      PXM_SSE2_ConvAdd 6, xsi + 2*xdx
      PXM_SSE2_ConvAdd 7, xsi + 2*xdx
      PXM_SSE2_ConvAdd 8, xsi + 2*xdx
      cvtps2dq xmm0, xmm0
      packssdw xmm0, xmm0
      packuswb xmm0, xmm0                               ;Limit to 0..255
      por xmm0, xmm4                                    ;Set Alpha = 255
      movd DWORD ptr [xdi], xmm0
      add xsi, RGBQUAD_SIZE
      add xdi, RGBQUAD_SIZE
      dec ecx
    .until ZERO?
    mov eax, dWidth
    shl xax, LOG2_RGBQUAD_SIZE
    sub xsi, xax
    sub xdi, xax
    add xsi, xdx
    add xdi, xDstBytes
    dec dHeight
  .until ZERO?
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

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_SSE2.DrawLine
; Purpose:    Draw a line on the Pixelmap.
; Notes:      - Arguments and return value: see Pixelmap_SCL.inc
;             - A line that is completely inside of the Pixelmap is drawn with a moving pointer, which
;               needs no SSE2 instructions. In all other cases, and if a derived object has its own
;               SetPixel, the ancestor method draws the line.

Method Pixelmap_SSE2.DrawLine, uses xbx xdi xsi, x0:SDWORD, y0:SDWORD, x1:SDWORD, y1:SDWORD, \
                                            dColor:DWORD
  local xMajor:XWORD, xMinor:XWORD, dDelta1:DWORD, dDelta2:DWORD

  SetObject xsi
  cmp [xsi].hDIBSection, 0
  je @@EOM
  mov eax, [xsi].dWidth
  mov ecx, [xsi].dHeight
  cmp x0, eax                                           ;Negative values are big unsigned values
  jae @@Ancestor
  cmp x1, eax
  jae @@Ancestor
  cmp y0, ecx
  jae @@Ancestor
  cmp y1, ecx
  jae @@Ancestor
  mov xdi, offset $Method(Pixelmap_SCL.SetPixel)
  mov xcx, $MethodAddr(xsi::Pixelmap_SSE2.SetPixel)
  cmp xcx, xdi
  jne @@Ancestor

  mov eax, [xsi].dWidth
  shl xax, LOG2_RGBQUAD_SIZE
  mov xMinor, xax                                       ;Step in y direction
  mov xMajor, RGBQUAD_SIZE                              ;Step in x direction
  mov edi, x1
  sub edi, x0
  .if SIGN?
    neg edi
    neg xMajor
  .endif
  mov ebx, y1
  sub ebx, y0
  .if SIGN?
    neg ebx
    neg xMinor
  .endif
  mov xsi, $Pxm_PixelAddr(x0, y0, xsi)
  ReleaseObject

  .if edi <= ebx                                        ;y is the main direction
    xchg edi, ebx
    mov xax, xMajor
    mov xcx, xMinor
    mov xMajor, xcx
    mov xMinor, xax
  .endif
  lea eax, [2*xdi]
  mov dDelta1, eax
  lea eax, [2*xbx]
  mov dDelta2, eax
  mov ebx, eax
  sub ebx, edi                                          ;ebx = fraction, edi = number of steps
  mov eax, dColor
  RGB2BGR eax
  mov [xsi], eax
  .while edi != 0
    .if SDWORD ptr ebx >= 0
      add xsi, xMinor
      sub ebx, dDelta1
    .endif
    add xsi, xMajor
    add ebx, dDelta2
    mov [xsi], eax
    dec edi
  .endw
  jmp @@EOM

@@Ancestor:
  ACall pSelf::Pixelmap_SSE2.DrawLine, x0, y0, x1, y1, dColor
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

endif
