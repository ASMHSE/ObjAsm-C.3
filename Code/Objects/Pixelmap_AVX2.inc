; ==================================================================================================
; Title:      Pixelmap_AVX2.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Purpose:    Pixelmap object, AVX2 code.
; Notes:      Version C.1.3, December 2026
;               - FloodFill: AVX2 code.
;             Version C.1.2, December 2026
;               - BlurRect: AVX2 code.
;             Version C.1.1, December 2026
;                 - CopyPixelmap: AVX2 code.
;                 - All other methods are faster, same pixels. The constants are aligned to 32 bytes.
;             Version C.1.0, December 2026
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
  RedefineMethod  CopyPixelmap,         POINTER, PRECT, POINT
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
  RedefineMethod  BlurRowHor,           POINTER, POINTER
  RedefineMethod  BlurRowVer,           POINTER, POINTER
  RedefineMethod  ConvolveInner,        POINTER, POINTER, DWORD, DWORD, XWORD, XWORD, POINTER
  RedefineMethod  FloodMask,            POINTER, POINTER, DWORD, POINTER
  RedefineMethod  FloodRun,             POINTER, DWORD, DWORD
  PrivateEnd
ObjectEnd


; ==================================================================================================

if IMPLEMENT

PXM_DATA segment align(32) readonly 'CONST'            ;.const is aligned to 16 bytes only. A YMMWORD that
align 32                                                ;  crosses a cache line would be read slowly
PXM_V_w1          WORD    16 dup(1)
PXM_V_w255        WORD    16 dup(255)
PXM_V_wFF00       WORD    16 dup(0FF00h)
PXM_V_dGreen      DWORD   8 dup(0000FF00h)
PXM_V_Luma        SBYTE   8 dup(25, 94, 66, 35)         ;129 = 94 + 35: the factors are signed BYTEs
PXM_V_LumaAdd     DWORD   8 dup(16*256 + 128)
PXM_V_MaskRGB     DWORD   8 dup(PXM_MASK_REG_RGB)
PXM_V_MaskAlpha   DWORD   8 dup(PXM_MASK_REG_ALPHA)
PXM_V_MaskARGB    DWORD   8 dup(PXM_MASK_REG_ARGB)
PXM_V_Reverse     DWORD   7, 6, 5, 4, 3, 2, 1, 0        ;vpermd: reverse the order of 8 pixels
PXM_V_Diff        SBYTE   16 dup(1, -1)
PXM_V_AlphaLo     BYTE    2 dup(3,80h,3,80h,3,80h,3,80h, 7,80h,7,80h,7,80h,7,80h)
PXM_V_AlphaHi     BYTE    2 dup(11,80h,11,80h,11,80h,11,80h, 15,80h,15,80h,15,80h,15,80h)
PXM_V_High        BYTE    2 dup(1,80h,3,80h, 5,80h,7,80h, 9,80h,11,80h, 13,80h,15,80h)  ;WORD/256
PXM_V_Green2      BYTE    2 dup(0,1,2,1, 4,5,6,5, 8,9,10,9, 12,13,14,13)        ;Alpha = green
PXM_V_LumaToRGB   BYTE    2 dup(1,1,1,80h, 5,5,5,80h, 9,9,9,80h, 13,13,13,80h)
PXM_V_FloodOrder  DWORD   0, 4, 1, 5, 2, 6, 3, 7
PXM_DATA ends

.code

; --------------------------------------------------------------------------------------------------
; Macros:     PXM_AVX2_LoadPart, PXM_AVX2_StorePart
; Purpose:    Load or store 1 to 7 pixels. ebx = pixel count.
; Arguments:  Arg1: Register number, not 2.
;             Arg2: Register that points to the first pixel.
; Note:       4 to 7 pixels: the lower half are the first 4 pixels, the upper half are the last 4 ones.

PXM_AVX2_LoadPart macro Index:req, PtrReg:req
  .if ebx >= 4
    vmovdqu xmm&Index, XMMWORD ptr [PtrReg]
    vinserti128 ymm&Index, ymm&Index, XMMWORD ptr [PtrReg + RGBQUAD_SIZE*xbx - 4*RGBQUAD_SIZE], 1
  .elseif ebx & 2
    vmovq xmm&Index, QWORD ptr [PtrReg]
    .if ebx & 1
      vpinsrd xmm&Index, xmm&Index, DWORD ptr [PtrReg + 2*RGBQUAD_SIZE], 2
    .endif
  .else
    vmovd xmm&Index, DWORD ptr [PtrReg]
  .endif
endm

PXM_AVX2_StorePart macro PtrReg:req
  .if ebx >= 4
    vmovdqu XMMWORD ptr [PtrReg], xmm0
    vextracti128 XMMWORD ptr [PtrReg + RGBQUAD_SIZE*xbx - 4*RGBQUAD_SIZE], ymm0, 1
  .elseif ebx & 2
    vmovq QWORD ptr [PtrReg], xmm0
    .if ebx & 1
      vpextrd DWORD ptr [PtrReg + 2*RGBQUAD_SIZE], xmm0, 2
    .endif
  .else
    vmovd DWORD ptr [PtrReg], xmm0
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_Row
; Purpose:    Process a row of pixels in place, 8 pixels per step. The rest is done together.
; Arguments:  Arg1: Name of a macro that changes the pixels in ymm0.
; Uses:       ebx, xsi -> first pixel. Returns xsi -> behind the last pixel.

PXM_AVX2_Row macro Body:req
  local @@Next2, @@Rest, @@Single
  mov ebx, dWidth
  sub ebx, 16
  jc @@Single
  align 16
@@Next2:
  vmovdqu ymm0, YMMWORD ptr [xsi]
  Body
  vmovdqu YMMWORD ptr [xsi], ymm0
  vmovdqu ymm0, YMMWORD ptr [xsi + 8*RGBQUAD_SIZE]
  Body
  vmovdqu YMMWORD ptr [xsi + 8*RGBQUAD_SIZE], ymm0
  add xsi, 16*RGBQUAD_SIZE
  sub ebx, 16
  jnc @@Next2
@@Single:
  add ebx, 8
  jnc @@Rest
  vmovdqu ymm0, YMMWORD ptr [xsi]
  Body
  vmovdqu YMMWORD ptr [xsi], ymm0
  add xsi, 8*RGBQUAD_SIZE
  sub ebx, 8
@@Rest:
  add ebx, 8
  .if !ZERO?
    PXM_AVX2_LoadPart 0, xsi
    Body
    PXM_AVX2_StorePart xsi
    lea xsi, [xsi + RGBQUAD_SIZE*xbx]
  .endif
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
; Arguments:  Arg1: Name of a macro that gets source pixels in ymm0, destination pixels in ymm1 and
;                   returns the result in ymm0.
; Uses:       ebx, xsi, xdi

PXM_AVX2_Transfer macro Body:req
  local @@Next, @@Rest
  .repeat
    mov ebx, dWidth
    sub ebx, 8
    jc @@Rest
    align 16
  @@Next:
    vmovdqu ymm0, YMMWORD ptr [xsi]
    vmovdqu ymm1, YMMWORD ptr [xdi]
    Body
    vmovdqu YMMWORD ptr [xdi], ymm0
    add xsi, 8*RGBQUAD_SIZE
    add xdi, 8*RGBQUAD_SIZE
    sub ebx, 8
    jnc @@Next
  @@Rest:
    add ebx, 8
    .if !ZERO?
      PXM_AVX2_LoadPart 0, xsi
      PXM_AVX2_LoadPart 1, xdi
      Body
      PXM_AVX2_StorePart xdi
      lea xsi, [xsi + RGBQUAD_SIZE*xbx]
      lea xdi, [xdi + RGBQUAD_SIZE*xbx]
    .endif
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
; Uses:       ymm2 - ymm4. ymm5 = PXM_V_Diff
; Note:       = (Dst*256 + Src + (Src - Dst)*Alpha)/256. Unpacked pixels are WORDs Dst*256 + Src.
;             Few instructions are important here, because the CPU can then load more pixels at the same
;             time. A faster way for opaque and transparent pixels would cost more than it saves.

PXM_AVX2_BodyAlpha macro
  vpunpcklbw ymm2, ymm0, ymm1
  vpunpckhbw ymm1, ymm0, ymm1
  vpshufb ymm3, ymm0, YMMWORD ptr PXM_V_AlphaLo
  vpshufb ymm0, ymm0, YMMWORD ptr PXM_V_AlphaHi
  vpmaddubsw ymm4, ymm2, ymm5                           ;Src - Dst
  vpmullw ymm4, ymm4, ymm3
  vpaddw ymm2, ymm2, ymm4
  vpmaddubsw ymm4, ymm1, ymm5
  vpmullw ymm4, ymm4, ymm0
  vpaddw ymm1, ymm1, ymm4
  vpsrlw ymm2, ymm2, 8
  vpsrlw ymm1, ymm1, 8
  vpackuswb ymm0, ymm2, ymm1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_BodyMix
; Purpose:    Result = (Color + Dst*Density)/256
; Uses:       ymm1. ymm2 = PXM_V_w255, ymm3 = Density, ymm4 = Color*(its density) of blue and red, ymm5 = same of green
;             and alpha.

PXM_AVX2_BodyMix macro
  vpand ymm1, ymm0, ymm2
  vpshufb ymm0, ymm0, YMMWORD ptr PXM_V_High
  vpmullw ymm1, ymm1, ymm3
  vpmullw ymm0, ymm0, ymm3
  vpaddw ymm1, ymm1, ymm4
  vpaddw ymm0, ymm0, ymm5
  vpsrlw ymm1, ymm1, 8
  vpand ymm0, ymm0, YMMWORD ptr PXM_V_wFF00
  vpor ymm0, ymm0, ymm1
endm

; Prepare ymm2 - ymm5. RegColor = pixel color, RegDens1 = its density, RegDens2 = density of
; the destination. ymm0 is destroyed.
PXM_AVX2_InitMix macro RegColor:req, RegDens1:req, RegDens2:req
  PXM_AVX2_SplatD 5, RegColor
  PXM_AVX2_SplatW 0, RegDens1
  vpand ymm4, ymm5, YMMWORD ptr PXM_V_w255
  vpsrlw ymm5, ymm5, 8
  vpmullw ymm4, ymm4, ymm0
  vpmullw ymm5, ymm5, ymm0
  PXM_AVX2_SplatW 3, RegDens2
  vmovdqa ymm2, YMMWORD ptr PXM_V_w255
endm

; Fill a row with the color in eax. xsi -> first pixel. Returns xsi -> behind the last pixel.
PXM_AVX2_FillRow macro
  mov ecx, dWidth
  .if ecx >= 512
    mov xdi, xsi
    rep stosd                                           ;Faster for long rows only
    mov xsi, xdi
  .elseif ecx >= 8
    PXM_AVX2_SplatD 0, eax
    lea xdx, [xsi + RGBQUAD_SIZE*xcx]                   ;-> Behind the last pixel
    vmovdqu YMMWORD ptr [xsi], ymm0
    vmovdqu YMMWORD ptr [xdx - 8*RGBQUAD_SIZE], ymm0
    add xsi, 8*RGBQUAD_SIZE
    and xsi, -32
    lea xcx, [xdx - 8*RGBQUAD_SIZE]
    .while xsi < xcx
      vmovdqa YMMWORD ptr [xsi], ymm0
      add xsi, 8*RGBQUAD_SIZE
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
; Uses: xcx, xdx, ymm0 - ymm3
PXM_AVX2_CopyRow macro RepPixels:req
  .if ecx >= RepPixels
    rep movsd
  .elseif ecx >= 8
    vmovdqu ymm3, YMMWORD ptr [xsi + RGBQUAD_SIZE*xcx - 32]    ;Last pixels
    lea xdx, [xdi + RGBQUAD_SIZE*xcx - 32]
    sub xsi, xdi                                        ;Distance
    .if ecx >= 48
      vmovdqu ymm0, YMMWORD ptr [xsi + xdi]                ;Align the destination
      vmovdqu YMMWORD ptr [xdi], ymm0
      and xdi, -32
      add xdi, 32
      lea xcx, [xdx - 32]
      .while xdi < xcx
        vmovdqu ymm0, YMMWORD ptr [xsi + xdi]
        vmovdqu ymm1, YMMWORD ptr [xsi + xdi + 32]
        vmovdqa YMMWORD ptr [xdi], ymm0
        vmovdqa YMMWORD ptr [xdi + 32], ymm1
        add xdi, 64
      .endw
    .endif
    .while xdi < xdx
      vmovdqu ymm0, YMMWORD ptr [xsi + xdi]
      vmovdqu YMMWORD ptr [xdi], ymm0
      add xdi, 32
    .endw
    vmovdqu YMMWORD ptr [xdx], ymm3
    lea xdi, [xdx + 32]
    add xsi, xdi
  .else
    .repeat
      vmovd xmm0, DWORD ptr [xsi]
      vmovd DWORD ptr [xdi], xmm0
      add xsi, RGBQUAD_SIZE
      add xdi, RGBQUAD_SIZE
      dec ecx
    .until ZERO?
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Gray, Litho

;Return: ymm0 = 25*Blue + 129*Green + 66*Red
PXM_AVX2_Luma macro                                     ;ymm4 = Factors, ymm5 = WORDs with value 1
  vpshufb ymm0, ymm0, YMMWORD ptr PXM_V_Green2
  vpmaddubsw ymm0, ymm0, ymm4                           ;25*Blue + 94*Green, 66*Red + 35*Green
  vpmaddwd ymm0, ymm0, ymm5
endm

PXM_AVX2_BodyGray macro                                 ;ymm3 = PXM_V_LumaToRGB
  PXM_AVX2_Luma
  vpaddd ymm0, ymm0, YMMWORD ptr PXM_V_LumaAdd
  vpshufb ymm0, ymm0, ymm3                              ;Value/256
endm

PXM_AVX2_BodyLitho macro                                ;ymm2 = Inversion, ymm3 = Limit
  PXM_AVX2_Luma
  vpcmpgtd ymm0, ymm0, ymm3                             ;-1 => white
  vpxor ymm0, ymm0, ymm2                                ;Exchange black and white
  vpand ymm0, ymm0, YMMWORD ptr PXM_V_MaskRGB
endm

; --------------------------------------------------------------------------------------------------
; Brightness, see PXM_SSE2_BodyBright

PXM_AVX2_BodyBright macro                               ;ymm3 = Factor*512, ymm4 = Inversion
  vpxor ymm0, ymm0, ymm4
  vpand ymm1, ymm0, YMMWORD ptr PXM_V_dGreen
  vpand ymm2, ymm0, YMMWORD ptr PXM_V_MaskAlpha         ;Preserve alpha
  vpand ymm0, ymm0, YMMWORD ptr PXM_V_w255              ;Blue and red
  vpmulhuw ymm1, ymm1, ymm3
  vpmulhuw ymm0, ymm0, ymm3
  vpand ymm1, ymm1, YMMWORD ptr PXM_V_dGreen
  vpor ymm0, ymm0, ymm2
  vpor ymm0, ymm0, ymm1
  vpxor ymm0, ymm0, ymm4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_Replace
; Purpose:    Replace a color. eax = pixel color to replace, ecx = new pixel color.
; Arguments:  Arg1: Mask of the compared bits (PXM_V_MaskXXX).
;             Arg2: Mask of the replaced bits (PXM_V_MaskXXX).

PXM_AVX2_BodyReplace macro                              ;ymm3 = Old color, ymm4 = New color
  ifidn $$PxmCmpMask, <PXM_V_MaskARGB>                  ;ymm2 = Compared bits, ymm5 = Replaced bits
    vpcmpeqd ymm1, ymm0, ymm3
  else
    vpand ymm1, ymm0, ymm2
    vpcmpeqd ymm1, ymm1, ymm3
  endif
  ifdif $$PxmSetMask, <PXM_V_MaskARGB>
    vpand ymm1, ymm1, ymm5
  endif
  vpblendvb ymm0, ymm0, ymm4, ymm1
endm

PXM_AVX2_Replace macro CmpMask:req, SetMask:req
  $$PxmCmpMask textequ <CmpMask>
  $$PxmSetMask textequ <SetMask>
  PXM_AVX2_SplatD 3, eax
  PXM_AVX2_SplatD 4, ecx
  vmovdqa ymm2, YMMWORD ptr CmpMask
  vmovdqa ymm5, YMMWORD ptr SetMask
  PXM_AVX2_Rect PXM_AVX2_BodyReplace
endm

; --------------------------------------------------------------------------------------------------
; Channels

PXM_AVX2_BodyChannel macro                              ;ymm4 = Channel mask, ymm5 = Value
  vpandn ymm0, ymm4, ymm0
  vpor ymm0, ymm0, ymm5
endm

PXM_AVX2_BodyAlphaMask macro                            ;ymm4 = Source mask, xmm5 = Shift
  vpand ymm0, ymm0, ymm4
  vpslld ymm0, ymm0, xmm5
  vpand ymm1, ymm1, YMMWORD ptr PXM_V_MaskRGB
  vpor ymm0, ymm0, ymm1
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
  vmovdqa ymm5, YMMWORD ptr PXM_V_Diff
  PXM_AVX2_Transfer PXM_AVX2_BodyAlpha
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.CopyPixelmap
; Purpose:    Copy the pixels contained in a RECT of a source Pixelmap to the destination on this
;             Pixelmap.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.CopyPixelmap, uses xdi xsi, pSrcPxm:POINTER, pSrcRct:PRECT, DstPnt:POINT
  local xDstSkipY:XWORD, xSrcSkipY:XWORD, dWidth:DWORD, dHeight:DWORD
  local SrcSpace:RECT, DstSpace:RECT, OutRct:RECT, SrcRct:RECT

  mov xax, pSrcPxm
  .if xax == pSelf                                      ;Overlapping areas: copy pixel by pixel
    ACall pSelf::Pixelmap_AVX2.CopyPixelmap, pSrcPxm, pSrcRct, DstPnt
  .else
    PXM_SSE2_ClipXfer
    .repeat
      mov ecx, dWidth
      PXM_AVX2_CopyRow 128
      add xsi, xSrcSkipY
      add xdi, xDstSkipY
      dec dHeight
    .until ZERO?
    vzeroupper
  .endif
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

  .if dLum > 255
    ACall pSelf::Pixelmap_AVX2.Brightness, dLum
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
    vpxor ymm4, ymm4, ymm4
    mov eax, dLum
    .if eax > 127
      vpcmpeqd ymm4, ymm4, ymm4                         ;Work with the inverted colors
      neg eax
      add eax, 256
    .endif
    shl eax, 9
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
      PXM_AVX2_FillRow
      add xsi, xSkipY
      dec dHeight
    .until ZERO?
    vzeroupper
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
      PXM_AVX2_CopyRow 512                              ;xsi -> previous row
      mov xsi, xax
      dec ebx
    .endw
    vzeroupper
  .else                                                 ;Blend the buffer on each row
    m2m xDstSkipY, xSkipY, xax
    mov eax, dWidth
    shl xax, LOG2_RGBQUAD_SIZE
    neg xax
    mov xSrcSkipY, xax                                  ;Back to the first color
    mov xdi, xsi
    mov xsi, pRow
    vmovdqa ymm5, YMMWORD ptr PXM_V_Diff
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
      PXM_AVX2_FillRow
      PXM_SSE2_GradNext
      add xsi, xSkipY
      dec dHeight
    .until ZERO?
    vzeroupper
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
    .while edi >= 16                                    ;Exchange 16 pixels of both ends
      vpermd ymm0, ymm2, YMMWORD ptr [xsi]
      vpermd ymm1, ymm2, YMMWORD ptr [xsi + 8*RGBQUAD_SIZE]
      vpermd ymm3, ymm2, YMMWORD ptr [xdx - 7*RGBQUAD_SIZE]
      vpermd ymm4, ymm2, YMMWORD ptr [xdx - 15*RGBQUAD_SIZE]
      vmovdqu YMMWORD ptr [xsi], ymm3
      vmovdqu YMMWORD ptr [xsi + 8*RGBQUAD_SIZE], ymm4
      vmovdqu YMMWORD ptr [xdx - 7*RGBQUAD_SIZE], ymm0
      vmovdqu YMMWORD ptr [xdx - 15*RGBQUAD_SIZE], ymm1
      add xsi, 16*RGBQUAD_SIZE
      sub xdx, 16*RGBQUAD_SIZE
      sub edi, 16
    .endw
    .if edi >= 8                                        ;Exchange 8 pixels of both ends
      vpermd ymm0, ymm2, YMMWORD ptr [xsi]
      vpermd ymm1, ymm2, YMMWORD ptr [xdx - 7*RGBQUAD_SIZE]
      vmovdqu YMMWORD ptr [xsi], ymm1
      vmovdqu YMMWORD ptr [xdx - 7*RGBQUAD_SIZE], ymm0
      add xsi, 8*RGBQUAD_SIZE
      sub xdx, 8*RGBQUAD_SIZE
      sub edi, 8
    .endif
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
    .while ecx >= 16                                    ;Exchange 16 pixels of both rows
      vmovdqu ymm0, YMMWORD ptr [xsi]
      vmovdqu ymm1, YMMWORD ptr [xsi + 8*RGBQUAD_SIZE]
      vmovdqu ymm2, YMMWORD ptr [xdx]
      vmovdqu ymm3, YMMWORD ptr [xdx + 8*RGBQUAD_SIZE]
      vmovdqu YMMWORD ptr [xsi], ymm2
      vmovdqu YMMWORD ptr [xsi + 8*RGBQUAD_SIZE], ymm3
      vmovdqu YMMWORD ptr [xdx], ymm0
      vmovdqu YMMWORD ptr [xdx + 8*RGBQUAD_SIZE], ymm1
      add xsi, 16*RGBQUAD_SIZE
      add xdx, 16*RGBQUAD_SIZE
      sub ecx, 16
    .endw
    .if ecx >= 8                                        ;Exchange 8 pixels of both rows
      vmovdqu ymm0, YMMWORD ptr [xsi]
      vmovdqu ymm1, YMMWORD ptr [xdx]
      vmovdqu YMMWORD ptr [xsi], ymm1
      vmovdqu YMMWORD ptr [xdx], ymm0
      add xsi, 8*RGBQUAD_SIZE
      add xdx, 8*RGBQUAD_SIZE
      sub ecx, 8
    .endif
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
  vmovdqu ymm3, YMMWORD ptr PXM_V_LumaToRGB
  vmovdqu ymm4, YMMWORD ptr PXM_V_Luma
  vmovdqu ymm5, YMMWORD ptr PXM_V_w1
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
  PXM_SSE2_ClipDst pDstRct
  vpxor ymm2, ymm2, ymm2
  mov eax, dThreshhold
  test eax, eax
  .if SIGN?                                             ;Negative => exchange black and white
    vpcmpeqd ymm2, ymm2, ymm2
    neg eax
  .endif
  PXM_LithoLimit
  PXM_AVX2_SplatD 3, eax
  vmovdqu ymm4, YMMWORD ptr PXM_V_Luma
  vmovdqu ymm5, YMMWORD ptr PXM_V_w1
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

; Convert dCols + 2 pixels. xsi -> pixels, xax -> REAL4 values. Changes xax, ecx, xdx
PXM_AVX2_ConvLoad macro
  mov xdx, xsi
  mov ecx, dCols
  add ecx, 2
  .while ecx >= 2
    vpmovzxbd ymm0, QWORD ptr [xsi]
    vcvtdq2ps ymm0, ymm0
    vmovups YMMWORD ptr [xax], ymm0
    add xsi, 2*RGBQUAD_SIZE
    add xax, 32
    sub ecx, 2
  .endw
  .if ecx != 0
    vpmovzxbd xmm0, DWORD ptr [xsi]
    vcvtdq2ps xmm0, xmm0
    vmovups XMMWORD ptr [xax], xmm0
  .endif
  mov xsi, xdx
endm

PXM_AVX2_ConvSum macro R:req, P:req
  local Index
  vmovups R&0, P ptr [xbx]
  vmulps R&0, R&0, P ptr [xax]
  for Index, <1, 2>
    vmovups R&1, P ptr [xbx + 32*Index]
    vmulps R&1, R&1, P ptr [xax + 16*Index]
    vaddps R&0, R&0, R&1
  endm
  for Index, <0, 1, 2>
    vmovups R&1, P ptr [xbx + 32*(Index + 3)]
    vmulps R&1, R&1, P ptr [xcx + 16*Index]
    vaddps R&0, R&0, R&1
  endm
  for Index, <0, 1, 2>
    vmovups R&1, P ptr [xbx + 32*(Index + 6)]
    vmulps R&1, R&1, P ptr [xdx + 16*Index]
    vaddps R&0, R&0, R&1
  endm
  vcvtps2dq R&0, R&0
endm

Method Pixelmap_AVX2.ConvolveInner, uses xbx xdi xsi, pDst:POINTER, pSrc:POINTER, dWidth:DWORD, \
                                                dHeight:DWORD, xDstBytes:XWORD, xSrcBytes:XWORD, \
                                                pFilterData:POINTER
  local r4Filter[80]:REAL4                              ;9*8 values + alignment
  local pMem:POINTER, pBuffer:POINTER, xPitch:XWORD, dStrip:DWORD
  local bRows[3*16*(PXM_CONV_COLS + 2) + 32]:BYTE, pRow0:POINTER, pRow1:POINTER, pRow2:POINTER
  local dCols:DWORD, dRows:DWORD, xDstSkip:XWORD, pSrcRow:POINTER

  cmp dWidth, 0
  jle @@EOM
  cmp dHeight, 0
  jle @@EOM

  PXM_ConvBuffer 32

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
    PXM_AVX2_ConvLoad
    add xsi, xSrcBytes
    mov xax, pRow1
    PXM_AVX2_ConvLoad
    .repeat
      add xsi, xSrcBytes
      mov pSrcRow, xsi
      mov xax, pRow2
      PXM_AVX2_ConvLoad
      mov xax, pRow0
      mov xcx, pRow1
      mov xdx, pRow2
      mov pRow0, xcx                                    ;For the next row
      mov pRow1, xdx
      mov pRow2, xax
      mov esi, dCols
      sub esi, 2
      .while !CARRY?
        PXM_AVX2_ConvSum ymm, YMMWORD
        vextracti128 xmm1, ymm0, 1
        vpackssdw xmm0, xmm0, xmm1
        vpackuswb xmm0, xmm0, xmm0                      ;Limit to 0..255
        vpor xmm0, xmm0, xmm4                           ;Set Alpha = 255
        vmovq QWORD ptr [xdi], xmm0
        add xax, 32
        add xcx, 32
        add xdx, 32
        add xdi, 2*RGBQUAD_SIZE
        sub esi, 2
      .endw
      .if esi == -1
        PXM_AVX2_ConvSum xmm, XMMWORD
        vpackssdw xmm0, xmm0, xmm0
        vpackuswb xmm0, xmm0, xmm0
        vpor xmm0, xmm0, xmm4
        vmovd DWORD ptr [xdi], xmm0
        add xdi, RGBQUAD_SIZE
      .endif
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
  vzeroupper
  .if pMem != NULL
    MemFree pMem
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      PXM_AVX2_BlurTaps
; Purpose:    Calculate p0 - 2*p1 + p2 for each channel of a pixel row, 8 pixels per step.
; Arguments:  Arg1: Index of the first POINTER in pTaps. xax -> PXM_BLUR, ecx = number of pixels.
;             Arg2: TRUE = subtract the result from the values in pDiff.

PXM_AVX2_BlurTaps macro Index:req, Subtract:req
  mov xsi, [xax].PXM_BLUR.pTaps[(Index + 0)*sizeof(POINTER)]
  mov xbx, [xax].PXM_BLUR.pTaps[(Index + 1)*sizeof(POINTER)]
  mov xdx, [xax].PXM_BLUR.pTaps[(Index + 2)*sizeof(POINTER)]
  mov xdi, [xax].PXM_BLUR.pDiff
  align 16
  .repeat
    for Part, <0, 1>
      vpmovzxbw ymm0, XMMWORD ptr [xsi + 16*Part]
      vpmovzxbw ymm1, XMMWORD ptr [xbx + 16*Part]
      vpmovzxbw ymm2, XMMWORD ptr [xdx + 16*Part]
      vpaddw ymm1, ymm1, ymm1
      vpaddw ymm0, ymm0, ymm2
      if Subtract
        vpsubw ymm1, ymm1, ymm0
        vpaddw ymm0, ymm1, YMMWORD ptr [xdi + 32*Part]
      else
        vpsubw ymm0, ymm0, ymm1
      endif
      vmovdqa YMMWORD ptr [xdi + 32*Part], ymm0
    endm
    add xsi, 8*RGBQUAD_SIZE
    add xbx, 8*RGBQUAD_SIZE
    add xdx, 8*RGBQUAD_SIZE
    add xdi, 64
    sub ecx, 8
  .until CARRY? || ZERO?
endm

; Divide the sums of 2 pixels in ymm4, result in xmm4 (2 pixels). xbx -> PXM_BLUR. Changes ymm5
PXM_AVX2_BlurDivide macro
  vpsrlq ymm5, ymm4, 32
  vpmuludq ymm4, ymm4, YMMWORD ptr [xbx].PXM_BLUR.dMul
  vpmuludq ymm5, ymm5, YMMWORD ptr [xbx].PXM_BLUR.dMul
  vpsrlq ymm4, ymm4, XMMWORD ptr [xbx].PXM_BLUR.dShifts
  vpsrlq ymm5, ymm5, XMMWORD ptr [xbx].PXM_BLUR.dShifts
  vpsllq ymm5, ymm5, 32
  vpor ymm4, ymm4, ymm5
  vextracti128 xmm5, ymm4, 1
  vpackssdw xmm4, xmm4, xmm5
  vpackuswb xmm4, xmm4, xmm4
endm

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.BlurRowHor
; Purpose:    Blur a pixel row in horizontal direction. 2 pixels are divided per step.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.BlurRowHor, uses xbx xdi xsi, pDst:POINTER, pBlur:POINTER
  mov xax, pBlur
  mov ecx, [xax].PXM_BLUR.dLag
  add ecx, [xax].PXM_BLUR.dSkip
  add ecx, [xax].PXM_BLUR.dCount
  PXM_AVX2_BlurTaps 0, FALSE

  mov xbx, pBlur
  mov xdi, pDst
  mov xsi, [xbx].PXM_BLUR.pDiff                         ;-> e[n-c]
  mov edx, [xbx].PXM_BLUR.dLag
  shl edx, 3                                            ;Distance to e[n]
  vpxor xmm0, xmm0, xmm0                                ;A
  vpxor xmm1, xmm1, xmm1                                ;B
  vmovdqa xmm2, XMMWORD ptr [xbx].PXM_BLUR.dStart       ;Sum
  mov ecx, [xbx].PXM_BLUR.dSkip
  .if ecx != 0
    align 16
    .repeat
      vmovq xmm3, QWORD ptr [xsi + xdx]
      vmovq xmm4, QWORD ptr [xsi]
      vpsubw xmm3, xmm3, xmm4
      vpmovsxwd xmm3, xmm3
      vpaddd xmm0, xmm0, xmm3
      vpaddd xmm1, xmm1, xmm0
      vpaddd xmm2, xmm2, xmm1
      add xsi, 8
      dec ecx
    .until ZERO?
  .endif
  mov ecx, [xbx].PXM_BLUR.dCount
  align 16
  .repeat
    vmovdqu xmm3, XMMWORD ptr [xsi + xdx]
    vpsubw xmm3, xmm3, XMMWORD ptr [xsi]
    vpmovsxwd ymm3, xmm3
    vpaddd xmm0, xmm0, xmm3
    vpaddd xmm1, xmm1, xmm0
    vpaddd xmm4, xmm2, xmm1                             ;First pixel
    vextracti128 xmm3, ymm3, 1
    vpaddd xmm0, xmm0, xmm3
    vpaddd xmm1, xmm1, xmm0
    vpaddd xmm2, xmm4, xmm1                             ;Second pixel
    vinserti128 ymm4, ymm4, xmm2, 1
    PXM_AVX2_BlurDivide
    vmovq QWORD ptr [xdi], xmm4
    add xsi, 16
    add xdi, 2*RGBQUAD_SIZE
    sub ecx, 2
  .until CARRY? || ZERO?
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.BlurRowVer
; Purpose:    Go to the next row of the vertical direction, 2 pixels per step.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

PXM_AVX2_BlurSums macro
  vpmovsxwd ymm4, XMMWORD ptr [xsi]
  vpaddd ymm4, ymm4, YMMWORD ptr [xax]
  vmovdqa YMMWORD ptr [xax], ymm4                       ;A
  vpaddd ymm4, ymm4, YMMWORD ptr [xax + xdx]
  vmovdqa YMMWORD ptr [xax + xdx], ymm4                 ;B
  vpaddd ymm4, ymm4, YMMWORD ptr [xax + 2*xdx]
  vmovdqa YMMWORD ptr [xax + 2*xdx], ymm4               ;Sum
endm

Method Pixelmap_AVX2.BlurRowVer, uses xbx xdi xsi, pDst:POINTER, pBlur:POINTER
  mov xax, pBlur
  mov ecx, [xax].PXM_BLUR.dCount
  PXM_AVX2_BlurTaps 0, FALSE
  mov ecx, [xax].PXM_BLUR.dCount
  PXM_AVX2_BlurTaps 3, TRUE

  mov xbx, xax
  mov xdi, pDst
  mov xsi, [xbx].PXM_BLUR.pDiff
  mov xax, [xbx].PXM_BLUR.pState
  mov xdx, [xbx].PXM_BLUR.xStatePitch
  mov ecx, [xbx].PXM_BLUR.dCount
  .if xdi != NULL
    sub ecx, 2
    .if !CARRY?
      align 16
      .repeat
        PXM_AVX2_BlurSums
        PXM_AVX2_BlurDivide
        vmovq QWORD ptr [xdi], xmm4
        add xsi, 16
        add xax, 32
        add xdi, 2*RGBQUAD_SIZE
        sub ecx, 2
      .until CARRY?
    .endif
    .if ecx == -1                                       ;Last pixel
      PXM_AVX2_BlurSums
      PXM_AVX2_BlurDivide
      vmovd DWORD ptr [xdi], xmm4
    .endif
  .else
    align 16
    .repeat
      PXM_AVX2_BlurSums
      add xsi, 16
      add xax, 32
      sub ecx, 2
    .until CARRY? || ZERO?
  .endif
  vzeroupper
MethodEnd

; ==================================================================================================
; Flood fill
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macros:     PXM_AVX2_FloodCompare, PXM_AVX2_FloodBits
; Purpose:    Compare 8 or 32 pixels. xbx -> PXM_FLOOD, xsi -> pixels.
; Return:     Reg = -1 for each similar pixel. eax = bits of 32 pixels.

PXM_AVX2_FloodCompare macro Reg:req, Offset:req
  vmovdqu Reg, YMMWORD ptr [xsi + Offset]
  vmovdqa ymm4, YMMWORD ptr [xbx].PXM_FLOOD.dRef
  vpsubusb ymm5, Reg, ymm4                              ;One of the differences is 0
  vpsubusb Reg, ymm4, Reg
  vpor Reg, Reg, ymm5
  vpsubusb Reg, Reg, YMMWORD ptr [xbx].PXM_FLOOD.dLimit
  vpand Reg, Reg, YMMWORD ptr [xbx].PXM_FLOOD.dMask
  vpxor ymm5, ymm5, ymm5
  vpcmpeqd Reg, Reg, ymm5
endm

PXM_AVX2_FloodBits macro
  PXM_AVX2_FloodCompare ymm0, 0
  PXM_AVX2_FloodCompare ymm1, 32
  PXM_AVX2_FloodCompare ymm2, 64
  PXM_AVX2_FloodCompare ymm3, 96
  vpackssdw ymm0, ymm0, ymm1
  vpackssdw ymm2, ymm2, ymm3
  vpacksswb ymm0, ymm0, ymm2
  vmovdqa ymm1, YMMWORD ptr PXM_V_FloodOrder
  vpermd ymm0, ymm1, ymm0                               ;The lanes were packed separately
  vpmovmskb eax, ymm0
  xor eax, [xbx].PXM_FLOOD.dInvert
endm

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.FloodMask
; Purpose:    Compare the pixels of a row for FloodFill.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.FloodMask, uses xbx xdi xsi, pBits:POINTER, pPixels:POINTER, dCount:DWORD, pFlood:POINTER
  local bBuffer[32*RGBQUAD_SIZE]:BYTE

  mov xbx, pFlood
  mov xsi, pPixels
  mov xdi, pBits
  mov edx, dCount
  sub edx, 32
  .if !CARRY?
    align 16
    .repeat
      PXM_AVX2_FloodBits
      mov DWORD ptr [xdi], eax
      add xsi, 32*RGBQUAD_SIZE
      add xdi, sizeof(DWORD)
      sub edx, 32
    .until CARRY?
  .endif
  add edx, 32
  .if !ZERO?                                            ;Last 1 to 31 pixels
    mov dCount, edx
    mov xax, xdi
    lea xdi, bBuffer
    mov ecx, edx
    mov xdx, xax
    rep movsd
    mov xdi, xdx
    lea xsi, bBuffer
    PXM_AVX2_FloodBits
    mov ecx, dCount
    mov edx, 1
    shl edx, cl
    dec edx
    and eax, edx
    mov DWORD ptr [xdi], eax
  .endif
  vzeroupper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Pixelmap_AVX2.FloodRun
; Purpose:    Store a color in some consecutive pixels.
; Notes:      Arguments and return value: see Pixelmap_SCL.inc

Method Pixelmap_AVX2.FloodRun,, pPixels:POINTER, dCount:DWORD, dPixel:DWORD
  vpbroadcastd ymm0, dPixel
  mov xax, pPixels
  mov ecx, dCount
  lea xdx, [xax + 4*xcx - 32]                           ;Last 8 pixels
  vmovdqu YMMWORD ptr [xax], ymm0
  add xax, 32
  and xax, -32
  align 16
  .while xax < xdx
    vmovdqa YMMWORD ptr [xax], ymm0
    add xax, 32
  .endw
  vmovdqu YMMWORD ptr [xdx], ymm0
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
