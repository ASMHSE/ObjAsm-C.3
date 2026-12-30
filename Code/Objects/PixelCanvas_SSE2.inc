; ==================================================================================================
; Title:      PixelCanvas_SSE2.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Purpose:    PixelCanvas object, SSE2 code.
; Notes:      Version C.1.3, December 2026
;               - Transformed blits, radial gradients and arcs. The ideas come from the Pixelmap2
;                 object of Hector S. Enrique (HSE).
;             Version C.1.2, December 2026
;                 - Row procedures for the frequent combinations of flags, the end of a row is faster.
;             Version C.1.1, December 2026
;               - FillColor added, used by the filled smooth polygons. FillMix is faster.
;             Version C.1.0, December 2026
;               - Initial release.
;             Bitness independent code. Only xmm0-xmm5 are used. A CPU with SSE2 is required.
;             See PixelCanvas.inc for the selection of the code.
; ==================================================================================================


if IMPLEMENT

.const
align 16
PXC_w255      WORD      8 dup(255)                      ;Also the mask of the channels blue and red
PXC_w128      WORD      8 dup(128)
PXC_w257      WORD      8 dup(257)
PXC_wFF00     WORD      8 dup(0FF00h)
PXC_dRGB      DWORD     4 dup(PXC_MASK_RGB)
PXC_dAlpha    DWORD     4 dup(PXC_MASK_ALPHA)
PXC_dHardAdd  DWORD     4 dup(01000000h)                ;Alpha values 0 and 255 become 1 and 0
PXC_dHardMask DWORD     4 dup(0FE000000h)
PXC_dLow      DWORD     4 dup(0000FFFFh)
PXC_dZero     DWORD     4 dup(0)

.code

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_RowLoop
; Purpose:    Process a pixel row: groups of 4 pixels first, then the remaining 1 to 3 pixels together
;             with the same calculation.
; Arguments:  Arg1: Name of a macro that gets source pixels in xmm0, destination pixels in xmm1 and
;                   returns the result in xmm0. Only xmm0..xmm5 may be used (WIN64 calling
;                   convention). eax can be used, too.
;             Arg2: Source: 0 = none, 1 = pixels => xmm0, 2 = coverage BYTEs => xmm2 (DWORDs).
; Note:       xdi -> Destination pixels, xsi -> source, xbx -> PXC_ROW, ecx = pixel count.

PXC_LoadCover macro
  movd xmm2, DWORD ptr [xsi]                            ;There are PXC_COVER_SLACK BYTEs behind a row
  pxor xmm0, xmm0
  punpcklbw xmm2, xmm0
  punpcklwd xmm2, xmm0
endm

PXC_LoadPart macro Source:req
  if Source eq 2
    PXC_LoadCover
  endif
  .if ecx & 2
    movq xmm1, QWORD ptr [xdi]
    if Source eq 1
      movq xmm0, QWORD ptr [xsi]
    endif
    .if ecx & 1
      if Source eq 1
        movd xmm3, DWORD ptr [xsi + 8]
        punpcklqdq xmm0, xmm3
        movd xmm3, DWORD ptr [xdi + 8]
        punpcklqdq xmm1, xmm3
      else
        movd xmm0, DWORD ptr [xdi + 8]                  ;xmm3 can contain a constant
        punpcklqdq xmm1, xmm0
      endif
    .endif
  .else
    movd xmm1, DWORD ptr [xdi]
    if Source eq 1
      movd xmm0, DWORD ptr [xsi]
    endif
  .endif
endm

PXC_RowLoop macro Body:req, Source:req
  local @@Next, @@Rest
  sub ecx, 4
  jc @@Rest
  align 16
@@Next:
  if Source eq 1
    movdqu xmm0, XMMWORD ptr [xsi]
    add xsi, 16
  elseif Source eq 2
    PXC_LoadCover
    add xsi, 4
  endif
  movdqu xmm1, XMMWORD ptr [xdi]
  Body
  movdqu XMMWORD ptr [xdi], xmm0
  add xdi, 16
  sub ecx, 4
  jnc @@Next
@@Rest:
  add ecx, 4
  .if !ZERO?
    PXC_LoadPart Source
    Body
    .if ecx & 2
      movq QWORD ptr [xdi], xmm0
      .if ecx & 1
        psrldq xmm0, 8
        movd DWORD ptr [xdi + 8], xmm0
      .endif
    .else
      movd DWORD ptr [xdi], xmm0
    .endif
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_Div255x2
; Purpose:    Calculate round(x/255) of 2*8 WORDs: (x + 128)*257/65536.

PXC_Div255x2 macro XReg1:req, XReg2:req
  paddw XReg1, XMMWORD ptr PXC_w128
  paddw XReg2, XMMWORD ptr PXC_w128
  pmulhuw XReg1, XMMWORD ptr PXC_w257
  pmulhuw XReg2, XMMWORD ptr PXC_w257
endm

; --------------------------------------------------------------------------------------------------
; Macros:     PXC_Weights, PXC_SrcWeights
; Purpose:    Get the weights of the channels from alpha DWORDs in xmm2 or from the source pixels.
; Return:     xmm3 = weights of blue and red, xmm2 = weights of green and alpha (0).
; Note:       Shuffles are used because many CPUs have only one unit for shifts and multiplications.

PXC_Weights macro
  pshuflw xmm3, xmm2, 0A0h
  pshufhw xmm3, xmm3, 0A0h
endm

PXC_SrcWeights macro
  movdqa xmm2, xmm0
  psrlw xmm2, 8
  pshuflw xmm3, xmm2, 0F5h
  pshufhw xmm3, xmm3, 0F5h
  movdqa xmm2, xmm3
  pand xmm2, XMMWORD ptr PXC_dLow
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_MixAlpha
; Purpose:    Return: xmm0 = (xmm0*alpha + xmm1*(255 - alpha))/255, alpha channels of xmm1.
; Arguments:  None. xmm2, xmm3 = weights, see PXC_Weights. The alpha channels of xmm0 are not used.
; Note:       The channels blue and red are processed in one register, green and alpha in another one:
;             dst*256 - dst + (src - dst)*alpha

PXC_MixAlpha macro
  movdqa xmm4, xmm1
  movdqa xmm5, xmm0
  pand xmm4, XMMWORD ptr PXC_w255
  pand xmm5, XMMWORD ptr PXC_w255
  psubw xmm5, xmm4
  pmullw xmm5, xmm3
  psubw xmm5, xmm4
  psllw xmm4, 8
  paddw xmm5, xmm4                                      ;Max. 255*255
  movdqa xmm4, xmm1
  psrlw xmm0, 8
  psrlw xmm4, 8
  psubw xmm0, xmm4
  pmullw xmm0, xmm2
  pand xmm1, XMMWORD ptr PXC_wFF00
  psubw xmm0, xmm4
  paddw xmm0, xmm1
  PXC_Div255x2 xmm5, xmm0
  psllw xmm0, 8
  por xmm0, xmm5
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_OverAlpha
; Purpose:    xmm2 = alpha DWORDs*overall alpha/255.

PXC_OverAlpha macro
  pmullw xmm2, XMMWORD ptr [xbx].PXC_ROW.Overall
  paddw xmm2, XMMWORD ptr PXC_w128
  pmulhuw xmm2, XMMWORD ptr PXC_w257
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SrcAlpha
; Purpose:    Get the alpha values of the source pixels. Pixels with the key color become 0.
; Arguments:  Arg1: TRUE = ignore the source alpha if this is selected.
; Return:     xmm0 = source pixels, xmm2 = alpha DWORDs*overall alpha.

PXC_SrcAlpha macro UseOr:req
  if UseOr
    por xmm0, XMMWORD ptr [xbx].PXC_ROW.AlphaOr
  endif
  movdqa xmm2, xmm0
  pand xmm2, XMMWORD ptr PXC_dRGB
  pcmpeqd xmm2, XMMWORD ptr [xbx].PXC_ROW.Key
  pand xmm2, XMMWORD ptr [xbx].PXC_ROW.KeyMask
  pandn xmm2, xmm0
  movdqa xmm0, xmm2
  psrld xmm2, 24
  PXC_OverAlpha
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_MixVisible
; Purpose:    PXC_MixAlpha, but faster if all pixels are transparent.

PXC_MixVisible macro
  movdqa xmm3, xmm2
  pcmpeqd xmm3, XMMWORD ptr PXC_dZero
  movmskps eax, xmm3
  .if eax == 15
    movdqa xmm0, xmm1
  .else
    PXC_Weights
    PXC_MixAlpha
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Bodies for PXC_RowLoop

PXC_BodyBlend macro                                     ;All options
  PXC_SrcAlpha TRUE
  PXC_Weights
  PXC_MixAlpha
endm

PXC_BodyAlpha macro                                     ;Source alpha only
  movdqa xmm2, xmm0
  paddd xmm2, XMMWORD ptr PXC_dHardAdd
  pand xmm2, XMMWORD ptr PXC_dHardMask
  pcmpeqd xmm2, XMMWORD ptr PXC_dZero
  movmskps eax, xmm2
  movdqa xmm2, xmm0
  .if eax == 15                                         ;Transparent and opaque pixels only
    psrad xmm2, 31
    psrld xmm2, 8                                       ;Keep the alpha channels
    pxor xmm0, xmm1
    pand xmm0, xmm2
    pxor xmm0, xmm1
  .else
    PXC_SrcWeights
    PXC_MixAlpha
  .endif
endm

PXC_BodyConst macro                                     ;Overall alpha only, xmm4 and xmm5 = weights
  movdqa xmm2, xmm0
  movdqa xmm3, xmm1
  punpcklbw xmm0, XMMWORD ptr PXC_dZero
  punpckhbw xmm2, XMMWORD ptr PXC_dZero
  punpcklbw xmm3, XMMWORD ptr PXC_dZero
  punpckhbw xmm1, XMMWORD ptr PXC_dZero
  pmullw xmm0, xmm4
  pmullw xmm2, xmm4
  pmullw xmm3, xmm5
  pmullw xmm1, xmm5
  paddw xmm0, xmm3
  paddw xmm2, xmm1
  PXC_Div255x2 xmm0, xmm2
  packuswb xmm0, xmm2
endm

PXC_BodyKey macro                                       ;Color key only, xmm4 = key, xmm5 = PXC_dAlpha
  movdqa xmm2, xmm0
  pand xmm2, XMMWORD ptr PXC_dRGB
  pcmpeqd xmm2, xmm4
  por xmm2, xmm5
  pand xmm1, xmm2
  pandn xmm2, xmm0
  por xmm2, xmm1
  movdqa xmm0, xmm2
endm

PXC_BodyTint macro
  movdqa xmm2, xmm0
  psrld xmm2, 24
  PXC_OverAlpha
  movdqa xmm0, XMMWORD ptr [xbx].PXC_ROW.Color
  PXC_Weights
  PXC_MixAlpha
endm

PXC_BodyCover macro
  PXC_OverAlpha
  movdqa xmm0, XMMWORD ptr [xbx].PXC_ROW.Color
  PXC_MixVisible
endm

;xmm0 = xmm0 (without alpha) + xmm1*(255 - alpha)/255, xmm2, xmm3 = weights
PXC_PremulMix macro
  pxor xmm3, XMMWORD ptr PXC_w255                       ;255 - alpha
  pxor xmm2, XMMWORD ptr PXC_w255
  movdqa xmm4, xmm1
  pand xmm4, XMMWORD ptr PXC_w255
  psrlw xmm1, 8
  pmullw xmm4, xmm3
  pmullw xmm1, xmm2
  PXC_Div255x2 xmm4, xmm1
  psllw xmm1, 8
  por xmm1, xmm4
  pand xmm0, XMMWORD ptr PXC_dRGB
  paddusb xmm0, xmm1
endm

PXC_BodyPremul1 macro                                   ;No overall alpha, no color key
  PXC_SrcWeights
  PXC_PremulMix
endm

PXC_BodyPremul macro
  PXC_SrcAlpha FALSE
  movdqa xmm5, xmm0
  pand xmm5, XMMWORD ptr PXC_w255
  psrlw xmm0, 8
  pmullw xmm5, XMMWORD ptr [xbx].PXC_ROW.Overall
  pmullw xmm0, XMMWORD ptr [xbx].PXC_ROW.Overall
  PXC_Div255x2 xmm5, xmm0
  psllw xmm0, 8
  por xmm0, xmm5
  PXC_Weights
  PXC_PremulMix
endm

PXC_BodyScale macro                                     ;xmm0 = source*alpha, zero in the alpha channels
  PXC_SrcAlpha TRUE
  PXC_Weights
  movdqa xmm5, xmm0
  pand xmm5, XMMWORD ptr PXC_w255
  psrlw xmm0, 8
  pmullw xmm5, xmm3
  pmullw xmm0, xmm2
  PXC_Div255x2 xmm5, xmm0
  psllw xmm0, 8
  por xmm0, xmm5
endm

PXC_BodyAdd macro
  PXC_BodyScale
  paddusb xmm0, xmm1
endm

PXC_BodySub macro
  PXC_BodyScale
  psubusb xmm1, xmm0
  movdqa xmm0, xmm1
endm

PXC_BodyAdd1 macro                                      ;No alpha, no color key, xmm5 = PXC_dRGB
  pand xmm0, xmm5
  paddusb xmm0, xmm1
endm

PXC_BodySub1 macro
  pand xmm0, xmm5
  psubusb xmm1, xmm0
  movdqa xmm0, xmm1
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_SSE2_RowCopy, Pxc_SSE2_RowBlend, Pxc_SSE2_RowPremul, Pxc_SSE2_RowAdd,
;             Pxc_SSE2_RowSub, Pxc_SSE2_RowTint, Pxc_SSE2_RowCover, Pxc_SSE2_RowConst,
;             Pxc_SSE2_RowAlpha, Pxc_SSE2_RowKey, Pxc_SSE2_RowPremul1, Pxc_SSE2_RowAdd1,
;             Pxc_SSE2_RowSub1
; Purpose:    Row procedures, see PXC_KERNEL.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: -> Source pixels or coverage BYTEs (RowCover).
;             Arg3: Pixel count.
;             Arg4: -> PXC_ROW.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SSE2_RowCopy proc uses xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xsi, pSrc
  mov ecx, dCount
  .if ecx >= 128
    rep movsd                                           ;Faster for long rows only
  .elseif ecx >= 4
    movdqu xmm1, XMMWORD ptr [xsi + 4*xcx - 16]         ;Last pixels
    lea xdx, [xdi + 4*xcx - 16]
    .while xdi < xdx
      movdqu xmm0, XMMWORD ptr [xsi]
      movdqu XMMWORD ptr [xdi], xmm0
      add xsi, 16
      add xdi, 16
    .endw
    movdqu XMMWORD ptr [xdx], xmm1
  .else
    .while ecx != 0
      mov eax, [xsi]
      mov [xdi], eax
      add xsi, 4
      add xdi, 4
      dec ecx
    .endw
  .endif
  ret
Pxc_SSE2_RowCopy endp

PXC_NoInit macro
endm

PXC_InitConst macro
  movdqa xmm4, XMMWORD ptr [xbx].PXC_ROW.SrcWeight
  movdqa xmm5, XMMWORD ptr [xbx].PXC_ROW.Weight
endm

PXC_InitKey macro
  movdqa xmm4, XMMWORD ptr [xbx].PXC_ROW.Key
  movdqa xmm5, XMMWORD ptr PXC_dAlpha
endm

PXC_InitRGB macro
  movdqa xmm5, XMMWORD ptr PXC_dRGB
endm

PXC_InitMix macro
  movdqa xmm4, XMMWORD ptr [xdx].PXC_ROW.Weight
  movdqa xmm5, XMMWORD ptr [xdx].PXC_ROW.Bias
  movdqa xmm3, XMMWORD ptr PXC_w257
endm

PXC_InitValue macro
  movdqa xmm5, XMMWORD ptr [xdx].PXC_ROW.Value
endm

PXC_BlitRowProc macro ProcName:req, Body:req, Source:req, Init:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xsi, pSrc
    mov xbx, pRow
    mov ecx, dCount
    Init
    PXC_RowLoop Body, Source
    ret
  ProcName endp
endm

PXC_AreaRowProc macro ProcName:req, Body:req, Init:req
  align ALIGN_CODE
  ProcName proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xdx, pRow
    mov ecx, dCount
    Init
    PXC_RowLoop Body, 0
    ret
  ProcName endp
endm

PXC_BlitRowProc Pxc_SSE2_RowBlend, PXC_BodyBlend, 1, PXC_NoInit
PXC_BlitRowProc Pxc_SSE2_RowPremul, PXC_BodyPremul, 1, PXC_NoInit
PXC_BlitRowProc Pxc_SSE2_RowAdd, PXC_BodyAdd, 1, PXC_NoInit
PXC_BlitRowProc Pxc_SSE2_RowSub, PXC_BodySub, 1, PXC_NoInit
PXC_BlitRowProc Pxc_SSE2_RowTint, PXC_BodyTint, 1, PXC_NoInit
PXC_BlitRowProc Pxc_SSE2_RowCover, PXC_BodyCover, 2, PXC_NoInit
PXC_BlitRowProc Pxc_SSE2_RowConst, PXC_BodyConst, 1, PXC_InitConst
PXC_BlitRowProc Pxc_SSE2_RowAlpha, PXC_BodyAlpha, 1, PXC_NoInit
PXC_BlitRowProc Pxc_SSE2_RowKey, PXC_BodyKey, 1, PXC_InitKey
PXC_BlitRowProc Pxc_SSE2_RowPremul1, PXC_BodyPremul1, 1, PXC_NoInit
PXC_BlitRowProc Pxc_SSE2_RowAdd1, PXC_BodyAdd1, 1, PXC_InitRGB
PXC_BlitRowProc Pxc_SSE2_RowSub1, PXC_BodySub1, 1, PXC_InitRGB

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_SSE2_FillCopy, Pxc_SSE2_FillMix, Pxc_SSE2_FillAdd, Pxc_SSE2_FillSub,
;             Pxc_SSE2_FillAnd, Pxc_SSE2_FillOr, Pxc_SSE2_FillXor
; Purpose:    Row procedures of FillArea.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: Not used.
;             Arg3: Pixel count.
;             Arg4: -> PXC_ROW.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SSE2_FillCopy proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  mov eax, DWORD ptr [xdx].PXC_ROW.Value
  .if ecx >= 512
    rep stosd                                           ;Faster for long rows only
  .elseif ecx >= 4
    movdqa xmm0, XMMWORD ptr [xdx].PXC_ROW.Value
    lea xdx, [xdi + 4*xcx - 16]                         ;-> Last 4 pixels
    movdqu XMMWORD ptr [xdx], xmm0
    .if ecx >= 48
      movdqu XMMWORD ptr [xdi], xmm0
      add xdi, 16
      and xdi, -16
      align 16
      .repeat                                           ;The last pixels can be written twice
        movdqa XMMWORD ptr [xdi], xmm0
        add xdi, 16
      .until xdi >= xdx
    .else
      sub ecx, 4
      .if !ZERO?
        align 16
        .repeat
          movdqu XMMWORD ptr [xdi], xmm0
          add xdi, 16
          sub ecx, 4
        .until CARRY? || ZERO?
      .endif
    .endif
  .else
    .while ecx != 0
      mov [xdi], eax
      add xdi, 4
      dec ecx
    .endw
  .endif
  ret
Pxc_SSE2_FillCopy endp

PXC_BodyMix macro                                       ;xmm4 = Weight, xmm5 = Bias, xmm3 = 257
  movdqa xmm0, xmm1
  pxor xmm2, xmm2
  punpcklbw xmm0, xmm2
  punpckhbw xmm1, xmm2
  pmullw xmm0, xmm4
  pmullw xmm1, xmm4
  paddw xmm0, xmm5
  paddw xmm1, xmm5
  pmulhuw xmm0, xmm3                                    ;x*257/65536 = (x + x/256)/256
  pmulhuw xmm1, xmm3
  packuswb xmm0, xmm1
endm

PXC_BodySubFill macro
  psubusb xmm1, xmm5
  movdqa xmm0, xmm1
endm

PXC_BodyAddFill macro
  movdqa xmm0, xmm5
  paddusb xmm0, xmm1
endm

PXC_BodyAndFill macro
  movdqa xmm0, xmm5
  pand xmm0, xmm1
endm

PXC_BodyOrFill macro
  movdqa xmm0, xmm5
  por xmm0, xmm1
endm

PXC_BodyXorFill macro
  movdqa xmm0, xmm5
  pxor xmm0, xmm1
endm

PXC_AreaRowProc Pxc_SSE2_FillMix, PXC_BodyMix, PXC_InitMix
PXC_AreaRowProc Pxc_SSE2_FillAdd, PXC_BodyAddFill, PXC_InitValue
PXC_AreaRowProc Pxc_SSE2_FillSub, PXC_BodySubFill, PXC_InitValue
PXC_AreaRowProc Pxc_SSE2_FillAnd, PXC_BodyAndFill, PXC_InitValue
PXC_AreaRowProc Pxc_SSE2_FillOr, PXC_BodyOrFill, PXC_InitValue
PXC_AreaRowProc Pxc_SSE2_FillXor, PXC_BodyXorFill, PXC_InitValue

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SSE2_FillColor
; Purpose:    Set the color channels of a pixel row, the alpha channels are not changed.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: Not used.
;             Arg3: Pixel count (> 0).
;             Arg4: -> PXC_ROW. Value = color channels.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SSE2_FillColor proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  .if ecx >= 4
    movdqa xmm3, XMMWORD ptr [xdx].PXC_ROW.Value
    pcmpeqd xmm2, xmm2
    pslld xmm2, 24                                      ;Alpha channels
    ;First and last pixels: unaligned, they can overlap the other ones. Written at the end, because
    ;reading pixels that were just written with another alignment is slow
    movdqu xmm0, XMMWORD ptr [xdi]
    lea xax, [xdi + 4*xcx - 16]
    mov xdx, xdi
    movdqu xmm1, XMMWORD ptr [xax]
    pand xmm0, xmm2
    por xmm0, xmm3
    pand xmm1, xmm2
    por xmm1, xmm3
    add xdi, 16
    and xdi, -16
    .while xdi < xax
      movdqa xmm4, XMMWORD ptr [xdi]
      pand xmm4, xmm2
      por xmm4, xmm3
      movdqa XMMWORD ptr [xdi], xmm4
      add xdi, 16
    .endw
    movdqu XMMWORD ptr [xdx], xmm0
    movdqu XMMWORD ptr [xax], xmm1
  .else
    mov edx, DWORD ptr [xdx].PXC_ROW.Value
    .repeat
      mov eax, [xdi]
      and eax, PXC_MASK_ALPHA
      or eax, edx
      mov [xdi], eax
      add xdi, 4
      dec ecx
    .until ZERO?
  .endif
  ret
Pxc_SSE2_FillColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SSE2_BezierCount
; Purpose:    Calculate the number of line segments of a spline, error below 0.1 pixel.
; Arguments:  Arg1: -> 4 PXC_POINTs.
; Return:     eax = Number of segments, max. 1025.

align ALIGN_CODE
Pxc_SSE2_BezierCount proc uses xdi pPoints:POINTER
  ;n = sqrt(0.75*max(|P0 - 2*P1 + P2|, |P1 - 2*P2 + P3|)/tolerance)
  pxor xmm4, xmm4                                     ;Max. squared length
  mov xdi, pPoints
  mov ecx, 2
  .repeat
    cvtss2sd xmm0, [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.x
    cvtss2sd xmm1, [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.x
    cvtss2sd xmm2, [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.x
    subsd xmm0, xmm1
    subsd xmm2, xmm1
    addsd xmm0, xmm2
    mulsd xmm0, xmm0
    cvtss2sd xmm3, [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.y
    cvtss2sd xmm1, [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.y
    cvtss2sd xmm2, [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.y
    subsd xmm3, xmm1
    subsd xmm2, xmm1
    addsd xmm3, xmm2
    mulsd xmm3, xmm3
    addsd xmm0, xmm3
    maxsd xmm4, xmm0
    add xdi, sizeof(PXC_POINT)
    dec ecx
  .until ZERO?
  sqrtsd xmm4, xmm4
  mulsd xmm4, PXC_r8Flat
  sqrtsd xmm4, xmm4
  minsd xmm4, PXC_r8MaxSeg
  cvttsd2si eax, xmm4
  inc eax
  ret
Pxc_SSE2_BezierCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SSE2_BezierPoints
; Purpose:    Calculate the points of a spline.
; Arguments:  Arg1: -> PXC_POINTs, receives the result (dSegments + 1 points).
;             Arg2: -> 4 PXC_POINTs.
;             Arg3: Number of segments.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SSE2_BezierPoints proc uses xbx xdi pDst:POINTER, pPoints:POINTER, dSegments:DWORD
  local r8Step:REAL8, r8T:REAL8, r8S:REAL8, r8B0:REAL8, r8B1:REAL8, r8B2:REAL8, r8B3:REAL8
  local dIndex:DWORD

  mov xbx, pPoints
  mov xdi, pDst
  cvtsi2sd xmm0, dSegments
  movsd r8Step, xmm0
  mov dIndex, 0
  .repeat
    ;Weights of the 4 points
    cvtsi2sd xmm0, dIndex
    divsd xmm0, r8Step                                  ;t, exactly 1 at the end
    movsd xmm1, PXC_r8One
    subsd xmm1, xmm0                                    ;s = 1 - t
    movsd r8T, xmm0
    movsd r8S, xmm1
    movsd xmm2, xmm1
    mulsd xmm2, xmm1                                    ;s^2
    movsd xmm3, xmm0
    mulsd xmm3, xmm0                                    ;t^2
    movsd xmm4, xmm2
    mulsd xmm4, xmm1
    movsd r8B0, xmm4                                    ;s^3
    mulsd xmm2, xmm0
    mulsd xmm2, PXC_r8Three
    movsd r8B1, xmm2                                    ;3*s^2*t
    movsd xmm4, xmm3
    mulsd xmm4, xmm0
    movsd r8B3, xmm4                                    ;t^3
    mulsd xmm3, xmm1
    mulsd xmm3, PXC_r8Three
    movsd r8B2, xmm3                                    ;3*s*t^2

    xor ecx, ecx                                        ;x, then y
    .repeat
      cvtss2sd xmm0, REAL4 ptr [xbx + xcx + 0*sizeof(PXC_POINT)]
      mulsd xmm0, r8B0
      cvtss2sd xmm1, REAL4 ptr [xbx + xcx + 1*sizeof(PXC_POINT)]
      mulsd xmm1, r8B1
      addsd xmm0, xmm1
      cvtss2sd xmm1, REAL4 ptr [xbx + xcx + 2*sizeof(PXC_POINT)]
      mulsd xmm1, r8B2
      addsd xmm0, xmm1
      cvtss2sd xmm1, REAL4 ptr [xbx + xcx + 3*sizeof(PXC_POINT)]
      mulsd xmm1, r8B3
      addsd xmm0, xmm1
      cvtsd2ss xmm0, xmm0
      movss REAL4 ptr [xdi + xcx], xmm0
      add ecx, sizeof(REAL4)
    .until ecx == sizeof(PXC_POINT)
    add xdi, sizeof(PXC_POINT)
    inc dIndex
    mov eax, dIndex
  .until eax > dSegments
  ret
Pxc_SSE2_BezierPoints endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SSE2_LineInit
; Purpose:    Calculate the segments of a polyline and the rows to draw.
; Arguments:  Arg1: -> PXC_LINE. r4Width (> 0), dSegs, dStep, pSegments and Vis are set. sdMin and sdMax
;                      contain the origin.
;             Arg2: -> PXC_POINTs.
; Return:     eax = TRUE if there are rows to draw, otherwise FALSE.

align ALIGN_CODE
Pxc_SSE2_LineInit proc uses xbx xdi xsi pLine:POINTER, pPoints:POINTER
  local dSeg:DWORD

  mov xsi, pLine
  assume xsi:ptr PXC_LINE

  ;Lines thinner than 1 pixel are drawn with 1 pixel and less coverage
  cvtss2sd xmm0, [xsi].r4Width
  movsd xmm1, xmm0
  minsd xmm1, PXC_r8One
  mulsd xmm1, PXC_r8255
  movsd [xsi].Scale, xmm1
  maxsd xmm0, PXC_r8One
  mulsd xmm0, PXC_r8Half
  addsd xmm0, PXC_r8Half
  movsd [xsi].Radius, xmm0                              ;Coverage = 0 at this distance

  cvtsi2sd xmm0, [xsi].sdMin
  cvtsi2sd xmm1, [xsi].sdMax
  movsd [xsi].OrgX, xmm0
  movsd [xsi].OrgY, xmm1
  movsd xmm0, PXC_r8Huge
  movsd [xsi].YMin, xmm0
  pxor xmm1, xmm1
  subsd xmm1, xmm0
  movsd [xsi].YMax, xmm1

  ;Calculate the segments
  mov xbx, pPoints
  mov xdi, [xsi].pSegments
  assume xdi:ptr PXC_SEGMENT
  m2m dSeg, [xsi].dSegs, eax
  .repeat
    mov xcx, xbx                                        ;Next point or the same one (dot)
    .if [xsi].dStep != 0
      add xcx, sizeof(PXC_POINT)
    .endif

    cvtss2sd xmm0, [xbx].PXC_POINT.x
    cvtss2sd xmm1, [xcx].PXC_POINT.x
    movsd xmm2, xmm1
    subsd xmm2, xmm0
    movsd [xdi].DeltaX, xmm2
    addsd xmm0, [xsi].OrgX
    addsd xmm1, [xsi].OrgX
    movsd [xdi].X0, xmm0
    movsd xmm3, xmm0
    minsd xmm3, xmm1
    subsd xmm3, [xsi].Radius
    movsd [xdi].XMin, xmm3
    maxsd xmm0, xmm1
    addsd xmm0, [xsi].Radius
    movsd [xdi].XMax, xmm0

    cvtss2sd xmm0, [xbx].PXC_POINT.y
    cvtss2sd xmm1, [xcx].PXC_POINT.y
    movsd xmm2, xmm1
    subsd xmm2, xmm0
    movsd [xdi].DeltaY, xmm2
    addsd xmm0, [xsi].OrgY
    addsd xmm1, [xsi].OrgY
    movsd [xdi].Y0, xmm0
    movsd xmm3, xmm0
    minsd xmm3, xmm1
    subsd xmm3, [xsi].Radius
    movsd [xdi].YMin, xmm3
    minsd xmm3, [xsi].YMin
    movsd [xsi].YMin, xmm3
    maxsd xmm0, xmm1
    addsd xmm0, [xsi].Radius
    movsd [xdi].YMax, xmm0
    maxsd xmm0, [xsi].YMax
    movsd [xsi].YMax, xmm0

    movsd xmm0, [xdi].DeltaX
    mulsd xmm0, xmm0
    movsd xmm1, [xdi].DeltaY
    mulsd xmm1, xmm1
    addsd xmm0, xmm1                                    ;length^2
    pxor xmm2, xmm2
    movsd [xdi].InvLen2, xmm2
    movsd [xdi].Slope, xmm2
    movsd xmm3, PXC_r8Huge
    movsd [xdi].HalfRow, xmm3
    comisd xmm0, xmm2
    .if !ZERO?
      movsd xmm3, PXC_r8One
      divsd xmm3, xmm0
      movsd [xdi].InvLen2, xmm3
      comisd xmm1, xmm2
      .if !ZERO?
        movsd xmm3, [xdi].DeltaX
        divsd xmm3, [xdi].DeltaY
        movsd [xdi].Slope, xmm3
        divsd xmm0, xmm1
        sqrtsd xmm0, xmm0                               ;length/|DeltaY|
        mulsd xmm0, [xsi].Radius
        movsd [xdi].HalfRow, xmm0
      .endif
    .endif

    mov eax, [xsi].dStep
    add xbx, xax
    add xdi, sizeof(PXC_SEGMENT)
    dec dSeg
  .until ZERO?
  assume xdi:nothing

  ;Rows to draw. The visible area is never negative, so the conversion can't overflow
  cvtsi2sd xmm0, [xsi].Vis.left
  movsd [xsi].Left, xmm0
  mov eax, [xsi].Vis.right
  dec eax
  cvtsi2sd xmm0, eax
  movsd [xsi].Right, xmm0

  cvtsi2sd xmm0, [xsi].Vis.top
  maxsd xmm0, [xsi].YMin
  mov eax, [xsi].Vis.bottom
  dec eax
  cvtsi2sd xmm1, eax
  minsd xmm1, [xsi].YMax
  comisd xmm0, xmm1
  .if !CARRY? && !ZERO?
    xor eax, eax
    ret
  .endif
  cvttsd2si eax, xmm0
  mov [xsi].sdFirst, eax
  cvttsd2si eax, xmm1
  mov [xsi].sdLast, eax
  assume xsi:nothing
  mov eax, TRUE
  ret
Pxc_SSE2_LineInit endp

; --------------------------------------------------------------------------------------------------
; Structure:  PXC_LANES
; Purpose:    Constants of the row of a segment, the same value in all lanes.

PXC_LANES struct
  Radius    REAL8     4 dup(?)
  Scale     REAL8     4 dup(?)
  X0        REAL8     4 dup(?)
  DeltaX    REAL8     4 dup(?)
  DeltaY    REAL8     4 dup(?)
  InvLen2   REAL8     4 dup(?)
  PosY      REAL8     4 dup(?)                          ;py = Row - Y0
  PosYDY    REAL8     4 dup(?)                          ;py*DeltaY
PXC_LANES ends

.const
align 16
PXC_pdHalf    REAL8     0.5, 0.5
PXC_pdOne     REAL8     1.0, 1.0
PXC_pdTwo     REAL8     2.0, 2.0

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SSE2_LineRow
; Purpose:    Calculate the coverage of the pixels of a row.
; Arguments:  Arg1: -> PXC_LINE.
;             Arg2: Row.
; Return:     Nothing. The touched pixels are sdMin..sdMax.

align ALIGN_CODE
Pxc_SSE2_LineRow proc uses xbx xdi xsi pLine:POINTER, sdRow:SDWORD
  local bLanes[sizeof(PXC_LANES) + 32]:BYTE, pLanes:POINTER, dSeg:DWORD

  mov xsi, pLine
  assume xsi:ptr PXC_LINE
  PXC_AlignRow xax, bLanes
  mov pLanes, xax
  mov xbx, [xsi].pSegments
  assume xbx:ptr PXC_SEGMENT
  m2m dSeg, [xsi].dSegs, eax
@@NextSegment:
  cvtsi2sd xmm0, sdRow
  comisd xmm0, [xbx].YMin
  jb @@SegmentDone
  comisd xmm0, [xbx].YMax
  ja @@SegmentDone
  subsd xmm0, [xbx].Y0
  movsd xmm4, xmm0                                      ;py

  ;Pixels of this row that the segment can touch. maxsd/minsd return the memory operand for a NaN
  mulsd xmm0, [xbx].Slope
  addsd xmm0, [xbx].X0
  movsd xmm1, xmm0
  subsd xmm0, [xbx].HalfRow
  maxsd xmm0, [xbx].XMin
  maxsd xmm0, [xsi].Left
  addsd xmm1, [xbx].HalfRow
  minsd xmm1, [xbx].XMax
  minsd xmm1, [xsi].Right
  comisd xmm0, xmm1
  ja @@SegmentDone
  cvttsd2si ecx, xmm0                                   ;First pixel, rounded up
  cvtsi2sd xmm2, ecx
  comisd xmm2, xmm0
  jae @F
  inc ecx
@@:
  cvttsd2si edx, xmm1                                   ;Last pixel
  cmp ecx, edx
  jg @@SegmentDone
  .if SDWORD ptr ecx < [xsi].sdMin
    mov [xsi].sdMin, ecx
  .endif
  .if SDWORD ptr edx > [xsi].sdMax
    mov [xsi].sdMax, edx
  .endif

  mov eax, ecx
  sub eax, [xsi].Vis.left
  mov xdi, [xsi].pCover
  add xdi, xax                                          ;xdi -> Coverage
  sub edx, ecx
  inc edx                                               ;edx = Pixel count

  ;Constants
  mov xax, pLanes
  assume xax:ptr PXC_LANES
  for Field, <DeltaX, DeltaY, InvLen2, X0>
    movsd xmm0, [xbx].Field
    unpcklpd xmm0, xmm0
    movapd XMMWORD ptr [xax].Field, xmm0
  endm
  movsd xmm0, [xsi].Radius
  unpcklpd xmm0, xmm0
  movapd XMMWORD ptr [xax].Radius, xmm0
  movsd xmm0, [xsi].Scale
  unpcklpd xmm0, xmm0
  movapd XMMWORD ptr [xax].Scale, xmm0
  unpcklpd xmm4, xmm4
  movapd XMMWORD ptr [xax].PosY, xmm4
  mulpd xmm4, XMMWORD ptr [xax].DeltaY
  movapd XMMWORD ptr [xax].PosYDY, xmm4

  cvtsi2sd xmm5, ecx                                    ;xmm5 = Pixel positions x, x + 1
  movsd xmm4, xmm5
  addsd xmm4, PXC_r8One
  unpcklpd xmm5, xmm4

@@NextPixel:
  movapd xmm0, xmm5
  subpd xmm0, XMMWORD ptr [xax].X0                      ;px
  movapd xmm2, xmm0                                     ;t = (p*Delta)/length^2, limited to 0..1
  mulpd xmm2, XMMWORD ptr [xax].DeltaX
  addpd xmm2, XMMWORD ptr [xax].PosYDY
  mulpd xmm2, XMMWORD ptr [xax].InvLen2
  xorpd xmm4, xmm4
  maxpd xmm2, xmm4
  minpd xmm2, XMMWORD ptr PXC_pdOne
  movapd xmm3, xmm2                                     ;Distance to the nearest point
  mulpd xmm2, XMMWORD ptr [xax].DeltaX
  mulpd xmm3, XMMWORD ptr [xax].DeltaY
  subpd xmm0, xmm2
  movapd xmm1, XMMWORD ptr [xax].PosY
  subpd xmm1, xmm3
  mulpd xmm0, xmm0
  mulpd xmm1, xmm1
  addpd xmm0, xmm1
  sqrtpd xmm0, xmm0
  movapd xmm1, XMMWORD ptr [xax].Radius
  subpd xmm1, xmm0
  maxpd xmm1, xmm4
  minpd xmm1, XMMWORD ptr PXC_pdOne
  mulpd xmm1, XMMWORD ptr [xax].Scale
  addpd xmm1, XMMWORD ptr PXC_pdHalf
  cvttpd2dq xmm1, xmm1                                  ;Coverage of 2 pixels
  movd ecx, xmm1
  .if cl > BYTE ptr [xdi]
    mov BYTE ptr [xdi], cl
  .endif
  dec edx
  jz @@SegmentDone
  pshufd xmm1, xmm1, 1
  movd ecx, xmm1
  .if cl > BYTE ptr [xdi + 1]
    mov BYTE ptr [xdi + 1], cl
  .endif
  addpd xmm5, XMMWORD ptr PXC_pdTwo
  add xdi, 2
  dec edx
  jnz @@NextPixel
  assume xax:nothing

@@SegmentDone:
  add xbx, sizeof(PXC_SEGMENT)
  dec dSeg
  jnz @@NextSegment
  assume xbx:nothing
  assume xsi:nothing
  ret
Pxc_SSE2_LineRow endp

.const
align 16
PXC_dByte     DWORD     4 dup(255)
PXC_dHigh     DWORD     4 dup(0FFFF0000h)
PXC_wAlpha    WORD      2 dup(0, 0, 0, 255)
PXC_bFull     BYTE      16 dup(255)
PXC_ps255     REAL4     4 dup(255.0)
PXC_psOne     REAL4     4 dup(1.0)
PXC_psAbs     DWORD     4 dup(7FFFFFFFh)
PXC_dSteps    DWORD     0, 1, 2, 3
PXC_dFour     DWORD     4 dup(4)

.code

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SSE2_SampleLoop
; Purpose:    Process groups of 4 pixels. The last group can overlap the previous one, so no position
;             is outside of the source. 1 to 3 pixels are done by the scalar procedure.
; Arguments:  Arg1: Name of the macro that calculates 4 pixels.
;             Arg2: Scalar procedure.
; Note:       xbx -> PXC_SAMPLER, xsi -> source pixels, xdi -> result, ecx = remaining pixels - 4.

PXC_SSE2_SampleLoop macro Body:req, Scalar:req
  local @@Next, @@Done
  mov xbx, pSmp
  assume xbx:ptr PXC_SAMPLER
  mov xdi, pDst
  mov ecx, dCount
  sub ecx, 4
  .if CARRY?
    invoke Scalar, xdi, xbx, dCount
    ret
  .endif
  mov xsi, [xbx].pPixels
  for Axis, <U, V>
    mov eax, [xbx].sd&Axis
    mov edx, [xbx].sdStep&Axis
    mov [xbx].Lane&Axis, eax
    add eax, edx
    mov [xbx].Lane&Axis[4], eax
    add eax, edx
    mov [xbx].Lane&Axis[8], eax
    add eax, edx
    mov [xbx].Lane&Axis[12], eax
    movd xmm0, edx
    pslld xmm0, 2
    pshufd xmm0, xmm0, 0
    movdqu XMMWORD ptr [xbx].LaneStep&Axis, xmm0
  endm
  mov eax, [xbx].dPitch
  shl eax, 16
  or eax, 1
  movd xmm0, eax
  pshufd xmm0, xmm0, 0
  movdqu XMMWORD ptr [xbx].LanePitch, xmm0
  align 16
@@Next:
  Body
  test ecx, ecx
  jz @@Done
  .if ecx < 4                                           ;Last group: smaller step
    movd xmm0, [xbx].sdStepU
    movd xmm1, [xbx].sdStepV
    movdqa xmm2, xmm0
    movdqa xmm3, xmm1
    .if ecx > 1
      paddd xmm0, xmm2
      paddd xmm1, xmm3
      .if ecx > 2
        paddd xmm0, xmm2
        paddd xmm1, xmm3
      .endif
    .endif
    pshufd xmm0, xmm0, 0
    pshufd xmm1, xmm1, 0
    lea xdi, [xdi + 4*xcx]
    xor ecx, ecx
  .else
    movdqu xmm0, XMMWORD ptr [xbx].LaneStepU
    movdqu xmm1, XMMWORD ptr [xbx].LaneStepV
    add xdi, 16
    sub ecx, 4
  .endif
  movdqu xmm2, XMMWORD ptr [xbx].LaneU
  movdqu xmm3, XMMWORD ptr [xbx].LaneV
  paddd xmm0, xmm2
  paddd xmm1, xmm3
  movdqu XMMWORD ptr [xbx].LaneU, xmm0
  movdqu XMMWORD ptr [xbx].LaneV, xmm1
  jmp @@Next
@@Done:
  assume xbx:nothing
endm

;Index = row*pitch + column. xmm0 = U, xmm1 = V
PXC_SSE2_Index macro
  movdqu xmm0, XMMWORD ptr [xbx].LaneU
  movdqu xmm1, XMMWORD ptr [xbx].LaneV
  movdqu xmm4, XMMWORD ptr [xbx].LanePitch
  movdqa xmm2, xmm0
  movdqa xmm3, xmm1
  psrld xmm2, 16
  pand xmm3, XMMWORD ptr PXC_dHigh
  por xmm2, xmm3
  pmaddwd xmm2, xmm4
  movdqu XMMWORD ptr [xbx].Index, xmm2
endm

PXC_SSE2_Near4 macro
  PXC_SSE2_Index
  for Pixel, <0, 4, 8, 12>
    mov eax, [xbx].Index[Pixel]
    mov eax, [xsi + 4*xax]
    mov [xdi + Pixel], eax
  endm
endm

;Multiply 2 texels (WORDs) with their alpha values
PXC_SSE2_PremulTexels macro XReg:req, XTmp:req
  pshuflw XTmp, XReg, 0FFh
  pshufhw XTmp, XTmp, 0FFh
  por XTmp, XMMWORD ptr PXC_wAlpha                      ;The alpha channel is not changed
  pmullw XReg, XTmp
  paddw XReg, XMMWORD ptr PXC_w128
  pmulhuw XReg, XMMWORD ptr PXC_w257
endm

;Weighted sum of the texels: XReg = left + right part. xdx -> next source row
PXC_SSE2_LinPixel macro Pixel:req, XReg:req, Premul:req
  mov eax, [xbx].Index[Pixel]
  movq XReg, QWORD ptr [xsi + 4*xax]
  movq xmm2, QWORD ptr [xdx + 4*xax]
  if Premul
    movdqa xmm3, XReg
    pand xmm3, xmm2
    pcmpeqb xmm3, XMMWORD ptr PXC_bFull
    pmovmskb eax, xmm3
    and eax, 88h
  endif
  punpcklbw XReg, XMMWORD ptr PXC_dZero
  punpcklbw xmm2, XMMWORD ptr PXC_dZero
  if Premul
    .if eax != 88h                                      ;There are alpha values below 255
      PXC_SSE2_PremulTexels XReg, xmm3
      PXC_SSE2_PremulTexels xmm2, xmm3
    .endif
  endif
  movd xmm3, [xbx].WeightA[Pixel]
  movd xmm4, [xbx].WeightB[Pixel]
  punpcklwd xmm3, xmm3
  punpcklwd xmm4, xmm4
  punpckldq xmm3, xmm3
  punpckldq xmm4, xmm4
  pmullw XReg, xmm3
  pmullw xmm2, xmm4
  paddw XReg, xmm2
endm

;XReg0 = 2 pixels, WORDs
PXC_SSE2_LinPair macro XReg0:req, XReg1:req
  movdqa xmm2, XReg0
  punpcklqdq XReg0, XReg1
  punpckhqdq xmm2, XReg1
  paddw XReg0, xmm2
endm

PXC_SSE2_LinSum macro Premul:req
  PXC_SSE2_LinPixel 0, xmm5, Premul
  PXC_SSE2_LinPixel 4, xmm1, Premul
  PXC_SSE2_LinPair xmm5, xmm1
  PXC_SSE2_LinPixel 8, xmm0, Premul
  PXC_SSE2_LinPixel 12, xmm1, Premul
  PXC_SSE2_LinPair xmm0, xmm1
endm

PXC_SSE2_LinWeights macro
  PXC_SSE2_Index
  pslld xmm0, 16
  pslld xmm1, 16
  psrld xmm0, 24                                        ;Parts of a pixel
  psrld xmm1, 24
  movdqa xmm2, xmm0
  pmullw xmm2, xmm1
  paddw xmm2, XMMWORD ptr PXC_w128
  pmulhuw xmm2, XMMWORD ptr PXC_w257                    ;Right and below
  psubd xmm0, xmm2                                      ;Right
  psubd xmm1, xmm2                                      ;Below
  movdqa xmm3, xmm0
  paddd xmm3, xmm1
  paddd xmm3, xmm2
  pxor xmm3, XMMWORD ptr PXC_dByte                      ;255 - sum
  pslld xmm0, 16
  por xmm0, xmm3
  pslld xmm2, 16
  por xmm1, xmm2
  movdqu XMMWORD ptr [xbx].WeightA, xmm0
  movdqu XMMWORD ptr [xbx].WeightB, xmm1
endm

PXC_SSE2_LinPack macro
  PXC_Div255x2 xmm5, xmm0
  packuswb xmm5, xmm0
  movdqu XMMWORD ptr [xdi], xmm5
endm

PXC_SSE2_Lin4 macro
  PXC_SSE2_LinWeights
  mov edx, [xbx].dPitch
  lea xdx, [xsi + 4*xdx]
  PXC_SSE2_LinSum 0
  PXC_SSE2_LinPack
endm

PXC_SSE2_LinA4 macro
  PXC_SSE2_LinWeights
  mov edx, [xbx].dPitch
  lea xdx, [xsi + 4*xdx]
  PXC_SSE2_LinSum 1
  PXC_SSE2_LinPack
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_SSE2_SampleNear, Pxc_SSE2_SampleLin, Pxc_SSE2_SampleLinA
; Purpose:    See Pxc_SCL_SampleNear.
; Arguments:  Arg1: -> Pixels, receives the result.
;             Arg2: -> PXC_SAMPLER.
;             Arg3: Pixel count (> 0).
; Return:     Nothing.

PXC_SSE2_SampleProc macro ProcName:req, Body:req, Scalar:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSmp:POINTER, dCount:DWORD
    PXC_SSE2_SampleLoop Body, Scalar
    ret
  ProcName endp
endm

PXC_SSE2_SampleProc Pxc_SSE2_SampleNear, PXC_SSE2_Near4, Pxc_SCL_SampleNear
PXC_SSE2_SampleProc Pxc_SSE2_SampleLin, PXC_SSE2_Lin4, Pxc_SCL_SampleLin
PXC_SSE2_SampleProc Pxc_SSE2_SampleLinA, PXC_SSE2_LinA4, Pxc_SCL_SampleLinA

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SSE2_RadialRow
; Purpose:    Calculate the pixels of a radial gradient. Up to 3 more pixels can be written.
; Arguments:  Arg1: -> Pixels, receives the result.
;             Arg2: -> PXC_RADIAL.
;             Arg3: First column.
;             Arg4: Pixel count (> 0).
; Return:     Nothing.

align ALIGN_CODE
Pxc_SSE2_RadialRow proc uses xbx xdi xsi pDst:POINTER, pRadial:POINTER, sdX:SDWORD, dCount:DWORD
  local dIndex[4]:DWORD

  mov xbx, pRadial
  assume xbx:ptr PXC_RADIAL
  mov xdi, pDst
  mov xsi, [xbx].pTable
  mov ecx, dCount
  movd xmm5, sdX                                        ;Columns
  pshufd xmm5, xmm5, 0
  paddd xmm5, XMMWORD ptr PXC_dSteps
  align 16
  .repeat
    cvtdq2ps xmm0, xmm5
    subps xmm0, XMMWORD ptr [xbx].CenterX
    mulps xmm0, xmm0
    addps xmm0, XMMWORD ptr [xbx].PosY2
    sqrtps xmm0, xmm0                                   ;Distance
    movaps xmm1, XMMWORD ptr [xbx].Edge
    subps xmm1, xmm0
    mulps xmm0, XMMWORD ptr [xbx].Scale
    minps xmm0, XMMWORD ptr PXC_ps255
    cvtps2dq xmm0, xmm0
    movdqu XMMWORD ptr dIndex, xmm0
    movaps xmm2, xmm1
    cmpltps xmm2, XMMWORD ptr PXC_psOne
    movmskps edx, xmm2
    for Pixel, <0, 4, 8, 12>
      mov eax, dIndex[Pixel]
      mov eax, [xsi + 4*xax]
      mov [xdi + Pixel], eax
    endm
    .if edx != 0                                        ;There are partly covered pixels
      pxor xmm2, xmm2
      maxps xmm1, xmm2
      minps xmm1, XMMWORD ptr PXC_psOne
      mulps xmm1, XMMWORD ptr PXC_ps255
      cvtps2dq xmm1, xmm1
      movdqu xmm0, XMMWORD ptr [xdi]
      movdqa xmm2, xmm0
      psrld xmm2, 24
      pmullw xmm2, xmm1                                 ;Alpha*coverage
      paddw xmm2, XMMWORD ptr PXC_w128
      pmulhuw xmm2, XMMWORD ptr PXC_w257
      pslld xmm2, 24
      pand xmm0, XMMWORD ptr PXC_dRGB
      por xmm0, xmm2
      movdqu XMMWORD ptr [xdi], xmm0
    .endif
    paddd xmm5, XMMWORD ptr PXC_dFour
    add xdi, 16
    sub ecx, 4
  .until CARRY? || ZERO?
  assume xbx:nothing
  ret
Pxc_SSE2_RadialRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SSE2_ArcRow
; Purpose:    Calculate the coverage of the pixels of an arc. Up to 3 more BYTEs can be written.
; Arguments:  Arg1: -> Coverage BYTEs, receives the result.
;             Arg2: -> PXC_ARC.
;             Arg3: First column.
;             Arg4: Pixel count (> 0).
; Return:     Nothing.

;Coverage of the ring. xmm0 = x => xmm1 = distance
PXC_SSE2_Ring macro
  movaps xmm1, xmm0
  mulps xmm1, xmm1
  addps xmm1, XMMWORD ptr [xbx].PosY2
  sqrtps xmm1, xmm1
  subps xmm1, XMMWORD ptr [xbx].Radius
  andps xmm1, XMMWORD ptr PXC_psAbs
endm

PXC_SSE2_ArcStore macro
  movaps xmm0, XMMWORD ptr [xbx].Limit
  subps xmm0, xmm1
  pxor xmm2, xmm2
  maxps xmm0, xmm2
  minps xmm0, XMMWORD ptr PXC_psOne
  mulps xmm0, XMMWORD ptr [xbx].Scale
  cvtps2dq xmm0, xmm0
  packssdw xmm0, xmm0
  packuswb xmm0, xmm0
  movd DWORD ptr [xdi], xmm0
  paddd xmm5, XMMWORD ptr PXC_dFour
  add xdi, 4
endm

align ALIGN_CODE
Pxc_SSE2_ArcRow proc uses xbx xdi pDst:POINTER, pArc:POINTER, sdX:SDWORD, dCount:DWORD
  mov xbx, pArc
  assume xbx:ptr PXC_ARC
  mov xdi, pDst
  mov ecx, dCount
  movd xmm5, sdX                                        ;Columns
  pshufd xmm5, xmm5, 0
  paddd xmm5, XMMWORD ptr PXC_dSteps
  .if [xbx].dMode == PXC_ARC_FULL
    align 16
    .repeat
      cvtdq2ps xmm0, xmm5
      subps xmm0, XMMWORD ptr [xbx].CenterX
      PXC_SSE2_Ring
      PXC_SSE2_ArcStore
      sub ecx, 4
    .until CARRY? || ZERO?
  .else
    align 16
    .repeat
      cvtdq2ps xmm0, xmm5
      subps xmm0, XMMWORD ptr [xbx].CenterX             ;x
      movaps xmm1, XMMWORD ptr [xbx].DirSY
      movaps xmm2, XMMWORD ptr [xbx].DirEY
      mulps xmm1, xmm0
      mulps xmm2, xmm0
      movaps xmm3, XMMWORD ptr [xbx].CrossS
      movaps xmm4, XMMWORD ptr [xbx].CrossE
      subps xmm3, xmm1
      subps xmm4, xmm2
      pxor xmm1, xmm1
      movaps xmm2, xmm1
      cmpleps xmm2, xmm3                                ;Behind the start
      cmpltps xmm4, xmm1                                ;Before the end
      .if [xbx].dMode == PXC_ARC_AND
        andps xmm4, xmm2
      .else
        orps xmm4, xmm2
      .endif
      movmskps eax, xmm4
      .if eax == 15                                     ;Only the ring is visible
        PXC_SSE2_Ring
      .else
        movaps xmm2, xmm0                               ;Distance from the end points
        subps xmm2, XMMWORD ptr [xbx].StartX
        mulps xmm2, xmm2
        addps xmm2, XMMWORD ptr [xbx].StartY2
        movaps xmm3, xmm0
        subps xmm3, XMMWORD ptr [xbx].EndX
        mulps xmm3, xmm3
        addps xmm3, XMMWORD ptr [xbx].EndY2
        minps xmm2, xmm3
        sqrtps xmm2, xmm2
        .if eax == 0
          movaps xmm1, xmm2
        .else
          PXC_SSE2_Ring
          andps xmm1, xmm4
          andnps xmm4, xmm2
          orps xmm1, xmm4
        .endif
      .endif
      PXC_SSE2_ArcStore
      sub ecx, 4
    .until CARRY? || ZERO?
  .endif
  assume xbx:nothing
  ret
Pxc_SSE2_ArcRow endp

.const
align ALIGN_DATA
PXC_SSE2_Kernel PXC_KERNEL {\
  offset Pxc_SSE2_RowCopy, offset Pxc_SSE2_RowBlend, offset Pxc_SSE2_RowPremul, \
  offset Pxc_SSE2_RowAdd, offset Pxc_SSE2_RowSub, offset Pxc_SSE2_RowTint, \
  offset Pxc_SSE2_RowCover, offset Pxc_SSE2_FillCopy, offset Pxc_SSE2_FillMix, \
  offset Pxc_SSE2_FillAdd, offset Pxc_SSE2_FillSub, offset Pxc_SSE2_FillAnd, \
  offset Pxc_SSE2_FillOr, offset Pxc_SSE2_FillXor, offset Pxc_SSE2_BezierCount, \
  offset Pxc_SSE2_BezierPoints, offset Pxc_SSE2_LineInit, offset Pxc_SSE2_LineRow, \
  offset Pxc_SSE2_FillColor, offset Pxc_SSE2_RowConst, offset Pxc_SSE2_RowAlpha, \
  offset Pxc_SSE2_RowKey, offset Pxc_SSE2_RowPremul1, offset Pxc_SSE2_RowAdd1, \
  offset Pxc_SSE2_RowSub1, offset Pxc_SSE2_SampleNear, offset Pxc_SSE2_SampleLin, \
  offset Pxc_SSE2_SampleLinA, offset Pxc_SSE2_RadialRow, offset Pxc_SSE2_ArcRow }

.code

endif


; ==================================================================================================
;    Object
; ==================================================================================================

PXC_THIS      textequ <PixelCanvas_SSE2>
PXC_ANCESTOR  textequ <Pixelmap_SSE2>

PXC_GetKernel macro Reg:req
  lea Reg, PXC_SSE2_Kernel
endm

%include &ObjPath&PixelCanvas_Common.inc
