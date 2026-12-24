; ==================================================================================================
; Title:      Pixelmap_AVX2.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Pixelmap object, AVX2 code.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Derived from Pixelmap_SSE2. Only the methods with faster code are redefined, all other
;               methods are inherited. Methods, arguments and resulting pixels are the same.
;             Bitness independent code. Only ymm0-ymm5 are used. Each method that uses ymm registers
;               ends with vzeroupper, to avoid AVX/SSE transition penalties.
;             A CPU and an operating system with AVX2 support are required. This is not checked.
;             See Pixelmap.inc for the selection of the code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     Pixelmap_AVX2
; Purpose:    Implement a Pixelmap object that uses AVX2 instructions. A CPU with AVX2 is required.

Object Pixelmap_AVX2, Pixelmap_AVX2_ID, Pixelmap_SSE2
  RedefineMethod  AlphaBlend,           POINTER, PRECT, POINT
  RedefineMethod  Brightness,           DWORD
  RedefineMethod  Clone
  RedefineMethod  FillRect,             PRECT, DWORD
  RedefineMethod  FillRectChannel,      PRECT, DWORD, DWORD
  RedefineMethod  FillRectGradHor,      PRECT, DWORD, DWORD
  RedefineMethod  FillRectGradVer,      PRECT, DWORD, DWORD
  RedefineMethod  FlipRectHor,          PRECT
  RedefineMethod  FlipRectVer,          PRECT
  RedefineMethod  Gray,                 PRECT
  RedefineMethod  Litho,                PRECT, DWORD
  RedefineMethod  Replace_ARGB_ARGB,    PRECT, DWORD, DWORD
  RedefineMethod  Replace_RGB_ARGB,     PRECT, DWORD, DWORD
  RedefineMethod  Replace_RGB_RGB,      PRECT, DWORD, DWORD
  RedefineMethod  SetAlphaMask,         POINTER, PRECT, POINT, DWORD

  Private
  RedefineMethod  ConvolveInner,        POINTER, POINTER, DWORD, DWORD, XWORD, XWORD, POINTER
  PrivateEnd
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.const
align 16
PXM_V_w1          WORD    16 dup(1)
PXM_V_w257        WORD    16 dup(257)
PXM_V_Gray        WORD    4 dup(25, 129, 66, 0)
PXM_V_d128        DWORD   8 dup(128)
PXM_V_d16         DWORD   8 dup(16)
PXM_V_MaskRGB     DWORD   8 dup(PXM_MASK_REG_RGB)
PXM_V_MaskAlpha   DWORD   8 dup(PXM_MASK_REG_ALPHA)
PXM_V_MaskARGB    DWORD   8 dup(PXM_MASK_REG_ARGB)
PXM_V_Reverse     DWORD   7, 6, 5, 4, 3, 2, 1, 0        ;vpermd: reverse the order of 8 pixels
PXM_V_AlphaLo     BYTE    2 dup( 3,80h, 3,80h, 3,80h, 3,80h, 7,80h, 7,80h, 7,80h, 7,80h)
PXM_V_AlphaHi     BYTE    2 dup(11,80h,11,80h,11,80h,11,80h,15,80h,15,80h,15,80h,15,80h)
PXM_V_LumaToRGB   BYTE    2 dup(0,0,0,80h, 4,4,4,80h, 8,8,8,80h, 12,12,12,80h)

.code

; The Body macros have 2 arguments, to use the same code for 8 pixels and for the rest of a row:
;   R = xmm or ymm (register names), P = XMMWORD or YMMWORD (size of the memory operands).

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_Row
; Purpose:    Process a row of pixels in place, 8 pixels per step. The rest is done with a step of 4
;             pixels and then pixel by pixel.
; Arguments:  Arg1: Name of a macro that changes the pixels in ymm0/xmm0.
; Uses:       ebx, xsi -> first pixel. Returns xsi -> behind the last pixel.

PXM_AVX2_Row macro Body:req
  mov ebx, dWidth
  shr ebx, 3
  .while !ZERO?
    vmovdqu ymm0, YMMWORD ptr [xsi]
    Body ymm, YMMWORD
    vmovdqu YMMWORD ptr [xsi], ymm0
    add xsi, 8*RGBQUAD_SIZE
    dec ebx
  .endw
  test dWidth, 4
  .if !ZERO?
    vmovdqu xmm0, XMMWORD ptr [xsi]
    Body xmm, XMMWORD
    vmovdqu XMMWORD ptr [xsi], xmm0
    add xsi, 4*RGBQUAD_SIZE
  .endif
  mov ebx, dWidth
  and ebx, 3
  .while !ZERO?
    vmovd xmm0, DWORD ptr [xsi]
    Body xmm, XMMWORD
    vmovd DWORD ptr [xsi], xmm0
    add xsi, RGBQUAD_SIZE
    dec ebx
  .endw
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_Rect
; Purpose:    Process dHeight rows in place. Uses the local variables dWidth, dHeight and xSkipY.

PXM_AVX2_Rect macro Body:req
  .repeat
    PXM_AVX2_Row Body
    add xsi, xSkipY
    dec dHeight
  .until ZERO?
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_Transfer
; Purpose:    Process dHeight rows from a source (xsi) to a destination (xdi).
; Arguments:  Arg1: Name of a macro that gets source pixels in ymm0/xmm0, destination pixels in
;                   ymm1/xmm1 and returns the result in ymm0/xmm0.
; Uses:       ebx, xsi, xdi

PXM_AVX2_Transfer macro Body:req
  .repeat
    mov ebx, dWidth
    shr ebx, 3
    .while !ZERO?
      vmovdqu ymm0, YMMWORD ptr [xsi]
      vmovdqu ymm1, YMMWORD ptr [xdi]
      Body ymm, YMMWORD
      vmovdqu YMMWORD ptr [xdi], ymm0
      add xsi, 8*RGBQUAD_SIZE
      add xdi, 8*RGBQUAD_SIZE
      dec ebx
    .endw
    test dWidth, 4
    .if !ZERO?
      vmovdqu xmm0, XMMWORD ptr [xsi]
      vmovdqu xmm1, XMMWORD ptr [xdi]
      Body xmm, XMMWORD
      vmovdqu XMMWORD ptr [xdi], xmm0
      add xsi, 4*RGBQUAD_SIZE
      add xdi, 4*RGBQUAD_SIZE
    .endif
    mov ebx, dWidth
    and ebx, 3
    .while !ZERO?
      vmovd xmm0, DWORD ptr [xsi]
      vmovd xmm1, DWORD ptr [xdi]
      Body xmm, XMMWORD
      vmovd DWORD ptr [xdi], xmm0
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
; Copy the low word or the DWORD of a 32-bit register to the whole ymm register

PXM_AVX2_SplatW macro Index:req, Reg32:req
  vmovd xmm&Index, Reg32
  vpbroadcastw ymm&Index, xmm&Index
endm

PXM_AVX2_SplatD macro Index:req, Reg32:req
  vmovd xmm&Index, Reg32
  vpbroadcastd ymm&Index, xmm&Index
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_BodyAlpha
; Purpose:    Result = (Src*(Alpha + 1) + Dst*(256 - Alpha))/256
; Uses:       ymm2, ymm3, ymm4. ymm5 = 0.

PXM_AVX2_HalfAlpha macro R:req, P:req, Unpack:req, AlphaTab:req, Dst:req
  vpshufb R&4, R&0, P ptr AlphaTab                      ;Alpha. First, because Dst can be 0
  Unpack R&Dst, R&0, R&5
  Unpack R&3, R&1, R&5
  vpaddw R&4, R&4, P ptr PXM_V_w1
  vpmullw R&Dst, R&Dst, R&4
  vpsubw R&4, R&4, P ptr PXM_V_w257                     ;-(256 - Alpha)
  vpmullw R&3, R&3, R&4
  vpsubw R&Dst, R&Dst, R&3
  vpsrlw R&Dst, R&Dst, 8
endm

PXM_AVX2_BodyAlpha macro R:req, P:req
  PXM_AVX2_HalfAlpha R, P, vpunpcklbw, PXM_V_AlphaLo, 2
  PXM_AVX2_HalfAlpha R, P, vpunpckhbw, PXM_V_AlphaHi, 0
  vpackuswb R&0, R&2, R&0
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_BodyMix
; Purpose:    Result = (Color + Dst*Density)/256
; Uses:       ymm1. ymm3 = Density, ymm4 = Color*(its density), ymm5 = 0.

PXM_AVX2_BodyMix macro R:req, P:req
  vpunpckhbw R&1, R&0, R&5
  vpunpcklbw R&0, R&0, R&5
  vpmullw R&1, R&1, R&3
  vpmullw R&0, R&0, R&3
  vpaddw R&1, R&1, R&4
  vpaddw R&0, R&0, R&4
  vpsrlw R&1, R&1, 8
  vpsrlw R&0, R&0, 8
  vpackuswb R&0, R&0, R&1
endm

; Prepare ymm3, ymm4 and ymm5. RegColor = pixel color, RegDens1 = its density, RegDens2 = density of
; the destination. ymm0 is destroyed.
PXM_AVX2_InitMix macro RegColor:req, RegDens1:req, RegDens2:req
  vpxor ymm5, ymm5, ymm5
  vmovd xmm4, RegColor
  vpunpcklbw xmm4, xmm4, xmm5
  vpbroadcastq ymm4, xmm4
  PXM_AVX2_SplatW 0, RegDens1
  vpmullw ymm4, ymm4, ymm0
  PXM_AVX2_SplatW 3, RegDens2
endm

; --------------------------------------------------------------------------------------------------
; Gray, Litho

PXM_AVX2_Luma macro R:req, P:req                        ;ymm4 = Factors, ymm5 = 0
  vpunpckhbw R&1, R&0, R&5
  vpunpcklbw R&0, R&0, R&5
  vpmaddwd R&1, R&1, R&4                                ;25*Blue + 129*Green, 66*Red
  vpmaddwd R&0, R&0, R&4
  vphaddd R&0, R&0, R&1
  vpaddd R&0, R&0, P ptr PXM_V_d128
  vpsrld R&0, R&0, 8
  vpaddd R&0, R&0, P ptr PXM_V_d16
endm

PXM_AVX2_BodyGray macro R:req, P:req
  PXM_AVX2_Luma R, P
  vpshufb R&0, R&0, P ptr PXM_V_LumaToRGB
endm

PXM_AVX2_BodyLitho macro R:req, P:req                   ;ymm3 = Threshhold
  PXM_AVX2_Luma R, P
  vpcmpgtd R&0, R&0, R&3                                ;-1 => white
  vpbroadcastd R&1, dBlack
  vpxor R&0, R&0, R&1                                   ;Exchange black and white
  vpand R&0, R&0, P ptr PXM_V_MaskRGB
endm

; --------------------------------------------------------------------------------------------------
; Brightness

PXM_AVX2_BodyBright macro R:req, P:req                  ;ymm3 = Factor, ymm4 = Inversion, ymm5 = 0
  vpxor R&0, R&0, R&4
  vpand R&2, R&0, P ptr PXM_V_MaskAlpha                 ;Preserve alpha
  vpunpckhbw R&1, R&0, R&5
  vpunpcklbw R&0, R&0, R&5
  vpmullw R&1, R&1, R&3
  vpmullw R&0, R&0, R&3
  vpsrlw R&1, R&1, 7
  vpsrlw R&0, R&0, 7
  vpackuswb R&0, R&0, R&1
  vpand R&0, R&0, P ptr PXM_V_MaskRGB
  vpor R&0, R&0, R&2
  vpxor R&0, R&0, R&4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_Replace
; Purpose:    Replace a color. eax = pixel color to replace, ecx = new pixel color.
; Arguments:  Arg1: Mask of the compared bits (PXM_V_MaskXXX).
;             Arg2: Mask of the replaced bits (PXM_V_MaskXXX).

PXM_AVX2_BodyReplace macro R:req, P:req                 ;ymm3 = Old color, ymm4 = New color
  vpand R&1, R&0, P ptr $$PxmCmpMask
  vpcmpeqd R&1, R&1, R&3
  vpand R&1, R&1, P ptr $$PxmSetMask
  vpblendvb R&0, R&0, R&4, R&1
endm

PXM_AVX2_Replace macro CmpMask:req, SetMask:req
  $$PxmCmpMask textequ <CmpMask>
  $$PxmSetMask textequ <SetMask>
  PXM_AVX2_SplatD 3, eax
  PXM_AVX2_SplatD 4, ecx
  PXM_AVX2_Rect PXM_AVX2_BodyReplace
endm

; --------------------------------------------------------------------------------------------------
; Channels

PXM_AVX2_BodyChannel macro R:req, P:req                 ;ymm4 = Channel mask, ymm5 = Value
  vpandn R&0, R&4, R&0
  vpor R&0, R&0, R&5
endm

PXM_AVX2_BodyAlphaMask macro R:req, P:req               ;ymm4 = Source mask, xmm5 = Shift
  vpand R&0, R&0, R&4
  vpslld R&0, R&0, xmm5
  vpand R&1, R&1, P ptr PXM_V_MaskRGB
  vpor R&0, R&0, R&1
endm

; ==================================================================================================
; Areas
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.AlphaBlend
; Purpose:    Blend a source Pixelmap on this Pixelmap.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.AlphaBlend, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, DstPnt:POINT
  local xDstSkipY:XWORD, xSrcSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local SrcSpace:RECT, DstSpace:RECT, OutRct:RECT, SrcRct:RECT

  PXM_SSE2_ClipXfer
  vpxor ymm5, ymm5, ymm5
  PXM_AVX2_Transfer PXM_AVX2_BodyAlpha
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.SetAlphaMask
; Purpose:    Copy a channel of a source Pixelmap to the alpha channel.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.SetAlphaMask, uses xbx xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, DstPnt:POINT, \
                                                 dChannel:DWORD
  local xDstSkipY:XWORD, xSrcSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local SrcSpace:RECT, DstSpace:RECT, OutRct:RECT, SrcRct:RECT

  PXM_SSE2_ClipXfer
  mov edx, dChannel
  mov xax, offset PXM_CHANNEL_REG_MASK_TABLE
  PXM_AVX2_SplatD 4, <DWORD ptr [xax + sizeof(DWORD)*xdx]>
  mov xax, offset PXM_CHANNEL_OFFSET_TABLE
  movzx edx, BYTE ptr [xax + xdx]
  mov ecx, 24
  shl edx, 3                                            ;Channel offset in bits
  sub ecx, edx
  vmovd xmm5, ecx
  PXM_AVX2_Transfer PXM_AVX2_BodyAlphaMask
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.Brightness
; Purpose:    Adjust the brightness of the Pixelmap.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.Brightness, uses xbx xdi xsi, dLum:DWORD
  local dWidth:DWORD

  SetObject xsi
  .if [xsi].hDIBSection != 0
    mov eax, [xsi].BmpInfo.BITMAPINFO.bmiHeader.biSizeImage     ;In BYTEs
    shr eax, LOG2_RGBQUAD_SIZE                          ;In pixels
    mov dWidth, eax                                     ;All rows are processed as one row
    mov xsi, [xsi].pPixels
    ReleaseObject
    vpxor ymm5, ymm5, ymm5
    vpxor ymm4, ymm4, ymm4
    mov eax, dLum
    .if eax > 127
      vpcmpeqd ymm4, ymm4, ymm4                          ;Work with the inverted colors
      neg eax
      add eax, 256
    .endif
    PXM_AVX2_SplatW 3, eax
    PXM_AVX2_Row PXM_AVX2_BodyBright
    vzeroupper
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.FillRect
; Purpose:    Fill a RECT with an ARGB value.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.FillRect, uses xbx xdi xsi, pDstRct:PRECT, dARGB:DWORD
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
    PXM_AVX2_InitMix ecx, eax, edx
    PXM_AVX2_Rect PXM_AVX2_BodyMix
    vzeroupper
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.FillRectChannel
; Purpose:    Fill a color channel of a RECT with a value.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.FillRectChannel, uses xbx xsi, pDstRct:PRECT, dChannel:DWORD, dFillValue:DWORD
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
  PXM_AVX2_SplatD 4, eax
  PXM_AVX2_SplatD 5, edx
  PXM_AVX2_Rect PXM_AVX2_BodyChannel
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.FillRectGradHor
; Purpose:    Fill a RECT with a horizontal gradient.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.FillRectGradHor, uses xbx xdi xsi, pDstRct:PRECT, dLftColor:DWORD, \
                                                 dRgtColor:DWORD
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
    vpxor ymm5, ymm5, ymm5
    PXM_AVX2_Transfer PXM_AVX2_BodyAlpha
    vzeroupper
    MemFree pRow
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.FillRectGradVer
; Purpose:    Fill a RECT with a vertical gradient.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.FillRectGradVer, uses xbx xdi xsi, pDstRct:PRECT, dTopColor:DWORD, \
                                                 dBtmColor:DWORD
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
      PXM_AVX2_InitMix eax, ecx, edx
      PXM_AVX2_Row PXM_AVX2_BodyMix
      PXM_SSE2_GradNext
      add xsi, xSkipY
      dec dHeight
    .until ZERO?
    vzeroupper
  .endif
  PXM_SSE2_GradDone
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.FlipRectHor
; Purpose:    Flip a RECT horizontally.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.FlipRectHor, uses xbx xdi xsi, pDstRct:PRECT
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
  vmovdqu ymm2, YMMWORD ptr PXM_V_Reverse
  .repeat
    mov edi, dWidth
    lea xdx, [xsi + RGBQUAD_SIZE*xdi - RGBQUAD_SIZE]    ;-> Last pixel of the row
    shr edi, 1                                          ;Number of pixel pairs
    .while edi >= 8                                     ;Exchange 8 pixels of both ends
      vpermd ymm0, ymm2, YMMWORD ptr [xsi]
      vpermd ymm1, ymm2, YMMWORD ptr [xdx - 7*RGBQUAD_SIZE]
      vmovdqu YMMWORD ptr [xsi], ymm1
      vmovdqu YMMWORD ptr [xdx - 7*RGBQUAD_SIZE], ymm0
      add xsi, 8*RGBQUAD_SIZE
      sub xdx, 8*RGBQUAD_SIZE
      sub edi, 8
    .endw
    .if edi >= 4                                        ;Exchange 4 pixels of both ends
      vpshufd xmm0, XMMWORD ptr [xsi], 01Bh
      vpshufd xmm1, XMMWORD ptr [xdx - 3*RGBQUAD_SIZE], 01Bh
      vmovdqu XMMWORD ptr [xsi], xmm1
      vmovdqu XMMWORD ptr [xdx - 3*RGBQUAD_SIZE], xmm0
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
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.FlipRectVer
; Purpose:    Flip a RECT vertically.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.FlipRectVer, uses xbx xdi xsi, pDstRct:PRECT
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
      vmovdqu ymm0, YMMWORD ptr [xsi]
      vmovdqu ymm1, YMMWORD ptr [xdx]
      vmovdqu YMMWORD ptr [xsi], ymm1
      vmovdqu YMMWORD ptr [xdx], ymm0
      add xsi, 8*RGBQUAD_SIZE
      add xdx, 8*RGBQUAD_SIZE
      sub ecx, 8
    .endw
    .while ecx != 0
      vmovd xmm0, DWORD ptr [xsi]
      vmovd xmm1, DWORD ptr [xdx]
      vmovd DWORD ptr [xsi], xmm1
      vmovd DWORD ptr [xdx], xmm0
      add xsi, RGBQUAD_SIZE
      add xdx, RGBQUAD_SIZE
      dec ecx
    .endw
    add xsi, xSkipY
    sub xdx, xdi
    dec ebx
  .endw
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.Gray
; Purpose:    Transform a RECT into gray scale.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.Gray, uses xbx xsi, pDstRct:PRECT
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  vpxor ymm5, ymm5, ymm5
  vmovdqu ymm4, YMMWORD ptr PXM_V_Gray
  PXM_AVX2_Rect PXM_AVX2_BodyGray
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.Litho
; Purpose:    Transform a RECT into a lithographic image.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.Litho, uses xbx xsi, pDstRct:PRECT, dThreshhold:DWORD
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
  PXM_AVX2_SplatD 3, eax
  vpxor ymm5, ymm5, ymm5
  vmovdqu ymm4, YMMWORD ptr PXM_V_Gray
  PXM_AVX2_Rect PXM_AVX2_BodyLitho
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.Replace_ARGB_ARGB
; Purpose:    Replace a color with another.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.Replace_ARGB_ARGB, uses xbx xsi, pDstRct:PRECT, dDstARGB:DWORD, dSrcARGB:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov eax, dSrcARGB
  RGB2BGR eax
  mov ecx, dDstARGB
  RGB2BGR ecx
  PXM_AVX2_Replace PXM_V_MaskARGB, PXM_V_MaskARGB
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.Replace_RGB_ARGB
; Purpose:    Replace a color with another.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.Replace_RGB_ARGB, uses xbx xsi, pDstRct:PRECT, dDstARGB:DWORD, dSrcRGB:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov eax, dSrcRGB
  RGB2BGR eax
  and eax, PXM_MASK_REG_RGB
  mov ecx, dDstARGB
  RGB2BGR ecx
  PXM_AVX2_Replace PXM_V_MaskRGB, PXM_V_MaskARGB
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.Replace_RGB_RGB
; Purpose:    Replace a color with another.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.Replace_RGB_RGB, uses xbx xsi, pDstRct:PRECT, dDstRGB:DWORD, dSrcRGB:DWORD
  local xSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local DstSpace:RECT, OutRct:RECT, DstRct:RECT

  PXM_SSE2_ClipDst pDstRct
  mov eax, dSrcRGB
  RGB2BGR eax
  and eax, PXM_MASK_REG_RGB
  mov ecx, dDstRGB
  RGB2BGR ecx
  PXM_AVX2_Replace PXM_V_MaskRGB, PXM_V_MaskRGB
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.ConvolveInner
; Purpose:    Inner RECT of Convolve3x3, 2 pixels (8 channels) per step.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

PXM_AVX2_ConvAdd macro R:req, M:req, P:req, Index:req, Addr:req
  vpmovzxbd R&1, M ptr [Addr + RGBQUAD_SIZE*(Index mod 3)]
  vcvtdq2ps R&1, R&1
  vmulps R&1, R&1, P ptr [xbx + 32*Index]
  if Index eq 0
    vmovaps R&0, R&1
  else
    vaddps R&0, R&0, R&1
  endif
endm

PXM_AVX2_ConvSum macro R:req, M:req, P:req
  PXM_AVX2_ConvAdd R, M, P, 0, xsi
  PXM_AVX2_ConvAdd R, M, P, 1, xsi
  PXM_AVX2_ConvAdd R, M, P, 2, xsi
  PXM_AVX2_ConvAdd R, M, P, 3, xsi + xdx
  PXM_AVX2_ConvAdd R, M, P, 4, xsi + xdx
  PXM_AVX2_ConvAdd R, M, P, 5, xsi + xdx
  PXM_AVX2_ConvAdd R, M, P, 6, xsi + 2*xdx
  PXM_AVX2_ConvAdd R, M, P, 7, xsi + 2*xdx
  PXM_AVX2_ConvAdd R, M, P, 8, xsi + 2*xdx
  vcvtps2dq R&0, R&0
endm

Method Pixelmap_AVX2.ConvolveInner, uses xbx xdi xsi, pDst:POINTER, pSrc:POINTER, dWidth:DWORD, \
                                                dHeight:DWORD, xDstBytes:XWORD, xSrcBytes:XWORD, \
                                                pFilterData:POINTER
  local r4Filter[80]:REAL4                              ;9*8 values + alignment

  cmp dWidth, 0
  jle @@EOM
  cmp dHeight, 0
  jle @@EOM
  mov xsi, pSrc
  mov xdi, pDst

  ;Copy each filter value to 8 channels, aligned to 32 bytes
  lea xbx, r4Filter
  add xbx, 31
  and xbx, -32
  mov xax, pFilterData
  xor ecx, ecx
  .repeat
    vbroadcastss ymm0, REAL4 ptr [xax]
    vmovaps YMMWORD ptr [xbx + xcx], ymm0
    add xax, REAL4_SIZE
    add ecx, 32
  .until ecx == 9*32

  vmovdqu xmm4, XMMWORD ptr PXM_V_MaskAlpha
  mov xdx, xSrcBytes
  .repeat
    mov ecx, dWidth
    shr ecx, 1
    .while !ZERO?
      PXM_AVX2_ConvSum ymm, QWORD, YMMWORD
      vextracti128 xmm1, ymm0, 1
      vpackssdw xmm0, xmm0, xmm1
      vpackuswb xmm0, xmm0, xmm0                        ;Limit to 0..255
      vpor xmm0, xmm0, xmm4                             ;Set Alpha = 255
      vmovq QWORD ptr [xdi], xmm0
      add xsi, 2*RGBQUAD_SIZE
      add xdi, 2*RGBQUAD_SIZE
      dec ecx
    .endw
    test dWidth, 1
    .if !ZERO?
      PXM_AVX2_ConvSum xmm, DWORD, XMMWORD
      vpackssdw xmm0, xmm0, xmm0
      vpackuswb xmm0, xmm0, xmm0                        ;Limit to 0..255
      vpor xmm0, xmm0, xmm4                             ;Set Alpha = 255
      vmovd DWORD ptr [xdi], xmm0
      add xsi, RGBQUAD_SIZE
      add xdi, RGBQUAD_SIZE
    .endif
    mov eax, dWidth
    shl xax, LOG2_RGBQUAD_SIZE
    sub xsi, xax
    sub xdi, xax
    add xsi, xdx
    add xdi, xDstBytes
    dec dHeight
  .until ZERO?
  vzeroupper
MethodEnd

; ==================================================================================================
; Other methods
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.Clone
; Purpose:    Duplicate the Pixelmap object.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.Clone, uses xbx xsi
  SetObject xsi
  New Pixelmap_AVX2
  .if xax != NULL
    mov xbx, xax
    OCall xbx::Pixelmap_AVX2.Init, [xsi].pOwner, [xsi].dWidth, [xsi].dHeight
    .if [xbx].$Obj(Pixelmap_AVX2).dErrorCode == OBJ_OK
      invoke MemClone, [xbx].$Obj(Pixelmap_AVX2).pPixels, [xsi].pPixels, \
                       [xbx].$Obj(Pixelmap_AVX2).BmpInfo.BITMAPINFO.bmiHeader.biSizeImage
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

endif
