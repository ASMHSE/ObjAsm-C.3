; ==================================================================================================
; Title:      PixelCanvas_AVX2.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Purpose:    PixelCanvas object, AVX2 code.
; Notes:      Version C.1.3, December 2026
;               - Transformed blits, radial gradients and arcs. The ideas come from the Pixelmap2
;                 object of Hector S. Enrique (HSE).
;             Version C.1.2, December 2026
;                 - Row procedures for the frequent combinations of flags, the end of a row is faster.
;             Version C.1.1, December 2026
;               - FillColor added, used by the filled smooth polygons. FillMix is faster.
;             Version C.1.0, December 2026
;               - Initial release.
;             Bitness independent code. Only ymm0-ymm5 are used.
;             A CPU and an operating system with AVX2 support are required. This is not checked.
;             See PixelCanvas.inc for the selection of the code.
; ==================================================================================================


if IMPLEMENT

PXM_DATA segment align(32) readonly 'CONST'            ;.const is aligned to 16 bytes only. A YMMWORD that
align 32                                                ;  crosses a cache line would be read slowly
PXC_y_w255    WORD      16 dup(255)                     ;Also the mask of the channels blue and red
PXC_y_w128    WORD      16 dup(128)
PXC_y_w257    WORD      16 dup(257)
PXC_y_dRGB    DWORD     8 dup(PXC_MASK_RGB)
PXC_y_dAlpha  DWORD     8 dup(PXC_MASK_ALPHA)
PXC_y_dZero   DWORD     8 dup(0)
PXC_y_bSign   BYTE      32 dup(80h)
PXC_y_wBias   WORD      16 dup(8000h)
PXC_y_dWeight DWORD     8 dup(00FF00FFh)                ;255 - x for the destination weights
PXC_y_AlphaLo BYTE      2 dup(0,0,0,0,0,0,80h,80h, 4,4,4,4,4,4,80h,80h)      ;Alpha DWORDs => weights
PXC_y_AlphaHi BYTE      2 dup(8,8,8,8,8,8,80h,80h, 12,12,12,12,12,12,80h,80h)
PXC_y_PixelLo BYTE      2 dup(3,3,3,3,3,3,80h,80h, 7,7,7,7,7,7,80h,80h)      ;Pixels => weights
PXC_y_PixelHi BYTE      2 dup(11,11,11,11,11,11,80h,80h, 15,15,15,15,15,15,80h,80h)
PXC_y_Half    REAL8     4 dup(0.5)
PXC_y_One     REAL8     4 dup(1.0)
PXC_y_Two     REAL8     2 dup(2.0)
PXC_y_Four    REAL8     4 dup(4.0)
PXC_y_Steps   REAL8     0.0, 1.0, 2.0, 3.0
align 32
PXC_y_dSteps  DWORD     0, 1, 2, 3, 4, 5, 6, 7
PXC_y_dEight  DWORD     8 dup(8)
PXC_y_dByte   DWORD     8 dup(255)
PXC_y_wAlpha  WORD      4 dup(0, 0, 0, 255)
PXC_y_ps255   REAL4     8 dup(255.0)
PXC_y_psOne   REAL4     8 dup(1.0)
PXC_y_psAbs   DWORD     8 dup(7FFFFFFFh)
PXC_y_TexelLo BYTE      2 dup(3,80h,3,80h,3,80h,80h,80h, 7,80h,7,80h,7,80h,80h,80h)  ;Texels => alpha
PXC_y_TexelHi BYTE      2 dup(11,80h,11,80h,11,80h,80h,80h, 15,80h,15,80h,15,80h,80h,80h)
PXC_y_Pairs   BYTE      2 dup(0,4,1,5,2,6,3,7, 8,12,9,13,10,14,11,15)        ;Left and right texel
PXC_y_Repeat  BYTE      2 dup(0,1,0,1,0,1,0,1, 8,9,8,9,8,9,8,9)              ;Their weights
PXM_DATA ends

.code

; --------------------------------------------------------------------------------------------------
; Macros:     PXC_AVX2_LoadPart, PXC_AVX2_StorePart
; Purpose:    Load or store 1 to 7 pixels of a row.
; Arguments:  Arg1: Source: 0 = none, 1 = pixels => ymm0, 2 = coverage BYTEs => ymm2 (DWORDs).
; Note:       xdi -> Destination pixels => ymm1, xsi -> source, ecx = pixel count.
;             4 to 7 pixels: the lower half are the first 4 pixels, the upper half are the last 4 ones.

PXC_AVX2_LoadPart macro Source:req
  local @@One, @@Two, @@Done
  cmp ecx, 4
  jb @@Two
  vmovdqu xmm1, XMMWORD ptr [xdi]
  vinserti128 ymm1, ymm1, XMMWORD ptr [xdi + 4*xcx - 16], 1
  if Source eq 1
    vmovdqu xmm0, XMMWORD ptr [xsi]
    vinserti128 ymm0, ymm0, XMMWORD ptr [xsi + 4*xcx - 16], 1
  elseif Source eq 2
    vmovd xmm2, DWORD ptr [xsi]
    vpinsrd xmm2, xmm2, DWORD ptr [xsi + xcx - 4], 1
    vpmovzxbd ymm2, xmm2
  endif
  jmp @@Done
@@Two:
  if Source eq 2
    vpmovzxbd ymm2, QWORD ptr [xsi]                     ;There are PXC_COVER_SLACK BYTEs behind a row
  endif
  test ecx, 2
  jz @@One
  vmovq xmm1, QWORD ptr [xdi]
  if Source eq 1
    vmovq xmm0, QWORD ptr [xsi]
  endif
  test ecx, 1
  jz @@Done
  vpinsrd xmm1, xmm1, DWORD ptr [xdi + 8], 2
  if Source eq 1
    vpinsrd xmm0, xmm0, DWORD ptr [xsi + 8], 2
  endif
  jmp @@Done
@@One:
  vmovd xmm1, DWORD ptr [xdi]
  if Source eq 1
    vmovd xmm0, DWORD ptr [xsi]
  endif
@@Done:
endm

PXC_AVX2_StorePart macro
  .if ecx >= 4
    vmovdqu XMMWORD ptr [xdi], xmm0
    vextracti128 XMMWORD ptr [xdi + 4*xcx - 16], ymm0, 1
  .elseif ecx & 2
    vmovq QWORD ptr [xdi], xmm0
    .if ecx & 1
      vpextrd DWORD ptr [xdi + 8], xmm0, 2
    .endif
  .else
    vmovd DWORD ptr [xdi], xmm0
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_AVX2_Loop
; Purpose:    Process a pixel row: groups of 8 pixels first, then the remaining 1 to 7 pixels together
;             with the same calculation.
; Arguments:  Arg1: Name of a macro that gets source pixels in ymm0, destination pixels in ymm1 and
;                   returns the result in ymm0. Only ymm0..ymm5 may be used (WIN64 calling
;                   convention). eax can be used, too.
;             Arg2: Source, see PXC_AVX2_LoadPart.
; Note:       xdi -> Destination pixels, xsi -> source, xbx -> PXC_ROW, ecx = pixel count.

PXC_AVX2_Loop macro Body:req, Source:req
  local @@Next, @@Rest
  sub ecx, 8
  jc @@Rest
  align 16
@@Next:
  if Source eq 1
    vmovdqu ymm0, YMMWORD ptr [xsi]
    add xsi, 32
  elseif Source eq 2
    vpmovzxbd ymm2, QWORD ptr [xsi]
    add xsi, 8
  endif
  vmovdqu ymm1, YMMWORD ptr [xdi]
  Body
  vmovdqu YMMWORD ptr [xdi], ymm0
  add xdi, 32
  sub ecx, 8
  jnc @@Next
@@Rest:
  add ecx, 8
  .if !ZERO?
    PXC_AVX2_LoadPart Source
    Body
    PXC_AVX2_StorePart
  .endif
  vzeroupper
endm

; --------------------------------------------------------------------------------------------------
; Macros:     PXC_AVX2_XXX
; Purpose:    Same calculations as in PixelCanvas_SSE2.inc.

PXC_AVX2_Div255x2 macro YReg1:req, YReg2:req
  vpaddw YReg1, YReg1, YMMWORD ptr PXC_y_w128
  vpaddw YReg2, YReg2, YMMWORD ptr PXC_y_w128
  vpmulhuw YReg1, YReg1, YMMWORD ptr PXC_y_w257
  vpmulhuw YReg2, YReg2, YMMWORD ptr PXC_y_w257
endm

;ymm0 = ymm3 (blue and red) | ymm0 (green and alpha)
PXC_AVX2_Join macro YReg:req
  vpsllw ymm0, ymm0, 8
  vpor ymm0, ymm0, YReg
endm

;ymm0 = (ymm0*alpha + ymm1*(255 - alpha))/255. The weight of the alpha channels of ymm0 is 0.
;Arguments: tables that expand the alpha values in ymm2 to weights.
;Both products are added by one instruction, which needs signed pixels: (x - 128) instead of x. The
;sum of the weights is always 255, so this is corrected by adding 128*255. 128 is added for rounding
PXC_AVX2_MixAlpha macro TableLo:req, TableHi:req
  vpxor ymm0, ymm0, YMMWORD ptr PXC_y_bSign
  vpxor ymm1, ymm1, YMMWORD ptr PXC_y_bSign
  PXC_AVX2_MixSigned TableLo, TableHi
endm

PXC_AVX2_MixSigned macro TableLo:req, TableHi:req
  vpshufb ymm4, ymm2, YMMWORD ptr TableLo
  vpshufb ymm5, ymm2, YMMWORD ptr TableHi
  vpunpcklbw ymm3, ymm1, ymm0                           ;Destination, source ..
  vpunpckhbw ymm0, ymm1, ymm0
  vpxor ymm4, ymm4, YMMWORD ptr PXC_y_dWeight           ;255 - alpha, alpha ..
  vpxor ymm5, ymm5, YMMWORD ptr PXC_y_dWeight
  vpmaddubsw ymm3, ymm4, ymm3
  vpmaddubsw ymm0, ymm5, ymm0
  PXC_AVX2_PackSigned
endm

PXC_AVX2_PackSigned macro
  vpaddw ymm3, ymm3, YMMWORD ptr PXC_y_wBias
  vpaddw ymm0, ymm0, YMMWORD ptr PXC_y_wBias
  vpmulhuw ymm3, ymm3, YMMWORD ptr PXC_y_w257
  vpmulhuw ymm0, ymm0, YMMWORD ptr PXC_y_w257
  vpackuswb ymm0, ymm3, ymm0
endm

PXC_AVX2_OverAlpha macro
  vpmullw ymm2, ymm2, YMMWORD ptr [xbx].PXC_ROW.Overall
  vpaddw ymm2, ymm2, YMMWORD ptr PXC_y_w128
  vpmulhuw ymm2, ymm2, YMMWORD ptr PXC_y_w257
endm

PXC_AVX2_SrcAlpha macro UseOr:req
  if UseOr
    vpor ymm0, ymm0, YMMWORD ptr [xbx].PXC_ROW.AlphaOr
  endif
  vpand ymm2, ymm0, YMMWORD ptr PXC_y_dRGB
  vpcmpeqd ymm2, ymm2, YMMWORD ptr [xbx].PXC_ROW.Key
  vpand ymm2, ymm2, YMMWORD ptr [xbx].PXC_ROW.KeyMask
  vpandn ymm0, ymm2, ymm0
  vpsrld ymm2, ymm0, 24
  PXC_AVX2_OverAlpha
endm

PXC_AVX2_MixVisible macro
  vptest ymm2, ymm2
  .if ZERO?
    vmovdqa ymm0, ymm1
  .else
    PXC_AVX2_MixAlpha PXC_y_AlphaLo, PXC_y_AlphaHi
  .endif
endm

PXC_AVX2_BodyBlend macro
  PXC_AVX2_SrcAlpha TRUE
  PXC_AVX2_MixAlpha PXC_y_AlphaLo, PXC_y_AlphaHi
endm

PXC_AVX2_BodyAlpha macro
  vmovdqa ymm2, ymm0
  PXC_AVX2_MixAlpha PXC_y_PixelLo, PXC_y_PixelHi
endm

PXC_AVX2_BodyConst macro                                ;ymm4 = weights, ymm5 = PXC_y_bSign
  vpxor ymm0, ymm0, ymm5
  vpxor ymm1, ymm1, ymm5
  vpunpcklbw ymm3, ymm1, ymm0
  vpunpckhbw ymm0, ymm1, ymm0
  vpmaddubsw ymm3, ymm4, ymm3
  vpmaddubsw ymm0, ymm4, ymm0
  PXC_AVX2_PackSigned
endm

PXC_AVX2_BodyKey macro                                  ;ymm4 = key, ymm5 = PXC_y_dAlpha
  vpand ymm2, ymm0, YMMWORD ptr PXC_y_dRGB
  vpcmpeqd ymm2, ymm2, ymm4
  vpor ymm2, ymm2, ymm5
  vpblendvb ymm0, ymm0, ymm1, ymm2
endm

PXC_AVX2_BodyCover macro
  PXC_AVX2_OverAlpha
  vmovdqa ymm0, YMMWORD ptr [xbx].PXC_ROW.Color
  PXC_AVX2_MixVisible
endm

PXC_AVX2_BodyTint macro
  vpsrld ymm2, ymm0, 24
  PXC_AVX2_OverAlpha
  vmovdqa ymm0, YMMWORD ptr [xbx].PXC_ROW.Color
  PXC_AVX2_MixAlpha PXC_y_AlphaLo, PXC_y_AlphaHi
endm

;ymm0 = ymm0 (without alpha) + ymm1*(255 - alpha)/255
PXC_AVX2_PremulMix macro TableLo:req, TableHi:req
  vmovdqu ymm3, YMMWORD ptr PXC_y_bSign                 ;Black
  vpxor ymm1, ymm1, ymm3
  vpshufb ymm4, ymm2, YMMWORD ptr TableLo
  vpshufb ymm5, ymm2, YMMWORD ptr TableHi
  vpunpcklbw ymm2, ymm1, ymm3
  vpunpckhbw ymm1, ymm1, ymm3
  vpxor ymm4, ymm4, YMMWORD ptr PXC_y_dWeight
  vpxor ymm5, ymm5, YMMWORD ptr PXC_y_dWeight
  vpmaddubsw ymm3, ymm4, ymm2
  vpmaddubsw ymm1, ymm5, ymm1
  vpand ymm2, ymm0, YMMWORD ptr PXC_y_dRGB
  vmovdqa ymm0, ymm1
  PXC_AVX2_PackSigned
  vpaddusb ymm0, ymm0, ymm2
endm

PXC_AVX2_BodyPremul1 macro
  vmovdqa ymm2, ymm0
  PXC_AVX2_PremulMix PXC_y_PixelLo, PXC_y_PixelHi
endm

PXC_AVX2_BodyPremul macro
  PXC_AVX2_SrcAlpha FALSE
  vpand ymm5, ymm0, YMMWORD ptr PXC_y_w255
  vpsrlw ymm0, ymm0, 8
  vpmullw ymm5, ymm5, YMMWORD ptr [xbx].PXC_ROW.Overall
  vpmullw ymm0, ymm0, YMMWORD ptr [xbx].PXC_ROW.Overall
  PXC_AVX2_Div255x2 ymm5, ymm0
  PXC_AVX2_Join ymm5
  PXC_AVX2_PremulMix PXC_y_AlphaLo, PXC_y_AlphaHi
endm

PXC_AVX2_BodyScale macro
  PXC_AVX2_SrcAlpha TRUE
  vpslld ymm3, ymm2, 16
  vpor ymm3, ymm3, ymm2
  vpand ymm5, ymm0, YMMWORD ptr PXC_y_w255
  vpsrlw ymm0, ymm0, 8
  vpmullw ymm5, ymm5, ymm3
  vpmullw ymm0, ymm0, ymm2
  PXC_AVX2_Div255x2 ymm5, ymm0
  PXC_AVX2_Join ymm5
endm

PXC_AVX2_BodyAdd macro
  PXC_AVX2_BodyScale
  vpaddusb ymm0, ymm1, ymm0
endm

PXC_AVX2_BodySub macro
  PXC_AVX2_BodyScale
  vpsubusb ymm0, ymm1, ymm0
endm

PXC_AVX2_BodyAdd1 macro                                 ;ymm5 = PXC_y_dRGB
  vpand ymm0, ymm0, ymm5
  vpaddusb ymm0, ymm1, ymm0
endm

PXC_AVX2_BodySub1 macro
  vpand ymm0, ymm0, ymm5
  vpsubusb ymm0, ymm1, ymm0
endm

PXC_AVX2_BodyMix macro                                  ;ymm4 = Weight, ymm5 = Bias, ymm3 = 257
  vpxor ymm2, ymm2, ymm2
  vpunpcklbw ymm0, ymm1, ymm2
  vpunpckhbw ymm2, ymm1, ymm2
  vpmullw ymm0, ymm0, ymm4
  vpmullw ymm2, ymm2, ymm4
  vpaddw ymm0, ymm0, ymm5
  vpaddw ymm2, ymm2, ymm5
  vpmulhuw ymm0, ymm0, ymm3                             ;x*257/65536 = (x + x/256)/256
  vpmulhuw ymm2, ymm2, ymm3
  vpackuswb ymm0, ymm0, ymm2
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_AVX2_RowCopy, Pxc_AVX2_RowBlend, Pxc_AVX2_RowPremul, Pxc_AVX2_RowAdd,
;             Pxc_AVX2_RowSub, Pxc_AVX2_RowTint, Pxc_AVX2_RowCover, Pxc_AVX2_RowConst,
;             Pxc_AVX2_RowAlpha, Pxc_AVX2_RowKey, Pxc_AVX2_RowPremul1, Pxc_AVX2_RowAdd1,
;             Pxc_AVX2_RowSub1, Pxc_AVX2_FillCopy, Pxc_AVX2_FillMix, Pxc_AVX2_FillAdd,
;             Pxc_AVX2_FillSub, Pxc_AVX2_FillAnd, Pxc_AVX2_FillOr, Pxc_AVX2_FillXor
; Purpose:    Row procedures, see PXC_KERNEL.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: -> Source pixels, coverage BYTEs (RowCover) or not used (FillXXX).
;             Arg3: Pixel count (> 0).
;             Arg4: -> PXC_ROW.
; Return:     Nothing.

align ALIGN_CODE
Pxc_AVX2_RowCopy proc uses xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xsi, pSrc
  mov ecx, dCount
  .if ecx >= 128
    rep movsd                                           ;Faster for long rows only
  .elseif ecx >= 8
    vmovdqu ymm1, YMMWORD ptr [xsi + 4*xcx - 32]        ;Last pixels
    lea xdx, [xdi + 4*xcx - 32]
    .while xdi < xdx
      vmovdqu ymm0, YMMWORD ptr [xsi]
      vmovdqu YMMWORD ptr [xdi], ymm0
      add xsi, 32
      add xdi, 32
    .endw
    vmovdqu YMMWORD ptr [xdx], ymm1
    vzeroupper
  .elseif ecx >= 4
    movdqu xmm0, XMMWORD ptr [xsi]
    movdqu xmm1, XMMWORD ptr [xsi + 4*xcx - 16]
    movdqu XMMWORD ptr [xdi], xmm0
    movdqu XMMWORD ptr [xdi + 4*xcx - 16], xmm1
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
Pxc_AVX2_RowCopy endp

align ALIGN_CODE
Pxc_AVX2_FillCopy proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  mov eax, DWORD ptr [xdx].PXC_ROW.Value
  .if ecx >= 512
    rep stosd                                           ;Faster for long rows only
  .elseif ecx >= 8
    vmovdqa ymm0, YMMWORD ptr [xdx].PXC_ROW.Value
    lea xdx, [xdi + 4*xcx - 32]                         ;-> Last 8 pixels
    vmovdqu YMMWORD ptr [xdi], ymm0
    add xdi, 32
    and xdi, -32
    .while xdi < xdx
      vmovdqa YMMWORD ptr [xdi], ymm0
      add xdi, 32
    .endw
    vmovdqu YMMWORD ptr [xdx], ymm0
    vzeroupper
  .else
    .while ecx != 0
      mov [xdi], eax
      add xdi, 4
      dec ecx
    .endw
  .endif
  ret
Pxc_AVX2_FillCopy endp

PXC_AVX2_NoInit macro
endm

PXC_AVX2_InitConst macro
  vmovdqa ymm4, YMMWORD ptr [xbx].PXC_ROW.SrcWeight     ;Destination and source weights as BYTEs
  vpsllw ymm4, ymm4, 8
  vpor ymm4, ymm4, YMMWORD ptr [xbx].PXC_ROW.Weight
  vmovdqu ymm5, YMMWORD ptr PXC_y_bSign
endm

PXC_AVX2_InitKey macro
  vmovdqa ymm4, YMMWORD ptr [xbx].PXC_ROW.Key
  vmovdqu ymm5, YMMWORD ptr PXC_y_dAlpha
endm

PXC_AVX2_InitRGB macro
  vmovdqu ymm5, YMMWORD ptr PXC_y_dRGB
endm

PXC_AVX2_InitMix macro
  vmovdqa ymm4, YMMWORD ptr [xdx].PXC_ROW.Weight
  vmovdqa ymm5, YMMWORD ptr [xdx].PXC_ROW.Bias
  vmovdqu ymm3, YMMWORD ptr PXC_y_w257
endm

PXC_AVX2_InitValue macro
  vmovdqa ymm5, YMMWORD ptr [xdx].PXC_ROW.Value
endm

PXC_AVX2_RowProc macro ProcName:req, Body:req, Source:req, Init:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xsi, pSrc
    mov xbx, pRow
    mov ecx, dCount
    Init
    PXC_AVX2_Loop Body, Source
    ret
  ProcName endp
endm

PXC_AVX2_AreaRowProc macro ProcName:req, Body:req, Init:req
  align ALIGN_CODE
  ProcName proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xdx, pRow
    mov ecx, dCount
    Init
    PXC_AVX2_Loop Body, 0
    ret
  ProcName endp
endm

PXC_AVX2_RowProc Pxc_AVX2_RowBlend, PXC_AVX2_BodyBlend, 1, PXC_AVX2_NoInit
PXC_AVX2_RowProc Pxc_AVX2_RowPremul, PXC_AVX2_BodyPremul, 1, PXC_AVX2_NoInit
PXC_AVX2_RowProc Pxc_AVX2_RowAdd, PXC_AVX2_BodyAdd, 1, PXC_AVX2_NoInit
PXC_AVX2_RowProc Pxc_AVX2_RowSub, PXC_AVX2_BodySub, 1, PXC_AVX2_NoInit
PXC_AVX2_RowProc Pxc_AVX2_RowTint, PXC_AVX2_BodyTint, 1, PXC_AVX2_NoInit
PXC_AVX2_RowProc Pxc_AVX2_RowCover, PXC_AVX2_BodyCover, 2, PXC_AVX2_NoInit
PXC_AVX2_RowProc Pxc_AVX2_RowConst, PXC_AVX2_BodyConst, 1, PXC_AVX2_InitConst
PXC_AVX2_RowProc Pxc_AVX2_RowAlpha, PXC_AVX2_BodyAlpha, 1, PXC_AVX2_NoInit
PXC_AVX2_RowProc Pxc_AVX2_RowKey, PXC_AVX2_BodyKey, 1, PXC_AVX2_InitKey
PXC_AVX2_RowProc Pxc_AVX2_RowPremul1, PXC_AVX2_BodyPremul1, 1, PXC_AVX2_NoInit
PXC_AVX2_RowProc Pxc_AVX2_RowAdd1, PXC_AVX2_BodyAdd1, 1, PXC_AVX2_InitRGB
PXC_AVX2_RowProc Pxc_AVX2_RowSub1, PXC_AVX2_BodySub1, 1, PXC_AVX2_InitRGB

PXC_AVX2_BodyAddFill macro
  vpaddusb ymm0, ymm1, ymm5
endm

PXC_AVX2_BodySubFill macro
  vpsubusb ymm0, ymm1, ymm5
endm

PXC_AVX2_BodyAndFill macro
  vpand ymm0, ymm1, ymm5
endm

PXC_AVX2_BodyOrFill macro
  vpor ymm0, ymm1, ymm5
endm

PXC_AVX2_BodyXorFill macro
  vpxor ymm0, ymm1, ymm5
endm

PXC_AVX2_AreaRowProc Pxc_AVX2_FillMix, PXC_AVX2_BodyMix, PXC_AVX2_InitMix
PXC_AVX2_AreaRowProc Pxc_AVX2_FillAdd, PXC_AVX2_BodyAddFill, PXC_AVX2_InitValue
PXC_AVX2_AreaRowProc Pxc_AVX2_FillSub, PXC_AVX2_BodySubFill, PXC_AVX2_InitValue
PXC_AVX2_AreaRowProc Pxc_AVX2_FillAnd, PXC_AVX2_BodyAndFill, PXC_AVX2_InitValue
PXC_AVX2_AreaRowProc Pxc_AVX2_FillOr, PXC_AVX2_BodyOrFill, PXC_AVX2_InitValue
PXC_AVX2_AreaRowProc Pxc_AVX2_FillXor, PXC_AVX2_BodyXorFill, PXC_AVX2_InitValue

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_AVX2_FillColor
; Purpose:    Set the color channels of a pixel row, the alpha channels are not changed.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: Not used.
;             Arg3: Pixel count (> 0).
;             Arg4: -> PXC_ROW. Value = color channels.
; Return:     Nothing.

align ALIGN_CODE
Pxc_AVX2_FillColor proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  .if ecx >= 8
    vmovdqu ymm3, YMMWORD ptr [xdx].PXC_ROW.Value
    vpcmpeqd ymm2, ymm2, ymm2
    vpslld ymm2, ymm2, 24                               ;Alpha channels
    ;First and last pixels: unaligned, they can overlap the other ones. Written at the end, because
    ;reading pixels that were just written with another alignment is slow
    vmovdqu ymm0, YMMWORD ptr [xdi]
    lea xax, [xdi + 4*xcx - 32]
    mov xdx, xdi
    vmovdqu ymm1, YMMWORD ptr [xax]
    vpand ymm0, ymm0, ymm2
    vpor ymm0, ymm0, ymm3
    vpand ymm1, ymm1, ymm2
    vpor ymm1, ymm1, ymm3
    add xdi, 32
    and xdi, -32
    .while xdi < xax
      vmovdqa ymm4, YMMWORD ptr [xdi]
      vpand ymm4, ymm4, ymm2
      vpor ymm4, ymm4, ymm3
      vmovdqa YMMWORD ptr [xdi], ymm4
      add xdi, 32
    .endw
    vmovdqu YMMWORD ptr [xdx], ymm0
    vmovdqu YMMWORD ptr [xax], ymm1
    vzeroupper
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
Pxc_AVX2_FillColor endp

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_LinePixels
; Purpose:    Calculate the coverage of 2 or 4 pixels: 255*limit(Radius - distance, 0..1) + 0.5.
; Arguments:  Arg1: xmm or ymm.
;             Arg2: XMMWORD or YMMWORD.
; Uses:       xax -> PXC_LANES, R5 = pixel positions, R4 = 0. Returns R1. Changes R0, R2 and R3.

PXC_LinePixels macro R:req, P:req
  vsubpd R&0, R&5, P ptr [xax].X0                       ;px
  vmulpd R&2, R&0, P ptr [xax].DeltaX                   ;t = (p*Delta)/length^2, limited to 0..1
  vaddpd R&2, R&2, P ptr [xax].PosYDY
  vmulpd R&2, R&2, P ptr [xax].InvLen2
  vmaxpd R&2, R&2, R&4
  vminpd R&2, R&2, P ptr PXC_y_One
  vmulpd R&3, R&2, P ptr [xax].DeltaY                   ;Distance to the nearest point
  vmulpd R&2, R&2, P ptr [xax].DeltaX
  vsubpd R&0, R&0, R&2
  vmovupd R&1, P ptr [xax].PosY
  vsubpd R&1, R&1, R&3
  vmulpd R&0, R&0, R&0
  vmulpd R&1, R&1, R&1
  vaddpd R&0, R&0, R&1
  vsqrtpd R&0, R&0
  vmovupd R&1, P ptr [xax].Radius
  vsubpd R&1, R&1, R&0
  vmaxpd R&1, R&1, R&4
  vminpd R&1, R&1, P ptr PXC_y_One
  vmulpd R&1, R&1, P ptr [xax].Scale
  vaddpd R&1, R&1, P ptr PXC_y_Half
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_AVX2_LineRow
; Purpose:    Calculate the coverage of the pixels of a row.
; Arguments:  Arg1: -> PXC_LINE.
;             Arg2: Row.
; Return:     Nothing. The touched pixels are sdMin..sdMax.

align ALIGN_CODE
Pxc_AVX2_LineRow proc uses xbx xdi xsi pLine:POINTER, sdRow:SDWORD
  local bLanes[sizeof(PXC_LANES) + 32]:BYTE, pLanes:POINTER, dSeg:DWORD

  mov xsi, pLine
  assume xsi:ptr PXC_LINE
  PXC_AlignRow xax, bLanes
  mov pLanes, xax
  mov xbx, [xsi].pSegments
  assume xbx:ptr PXC_SEGMENT
  m2m dSeg, [xsi].dSegs, eax
@@NextSegment:
  vcvtsi2sd xmm0, xmm0, sdRow
  vcomisd xmm0, [xbx].YMin
  jb @@SegmentDone
  vcomisd xmm0, [xbx].YMax
  ja @@SegmentDone
  vsubsd xmm0, xmm0, [xbx].Y0
  vmovapd xmm4, xmm0                                      ;py

  ;Pixels of this row that the segment can touch. maxsd/minsd return the memory operand for a NaN
  vmulsd xmm0, xmm0, [xbx].Slope
  vaddsd xmm0, xmm0, [xbx].X0
  vmovapd xmm1, xmm0
  vsubsd xmm0, xmm0, [xbx].HalfRow
  vmaxsd xmm0, xmm0, [xbx].XMin
  vmaxsd xmm0, xmm0, [xsi].Left
  vaddsd xmm1, xmm1, [xbx].HalfRow
  vminsd xmm1, xmm1, [xbx].XMax
  vminsd xmm1, xmm1, [xsi].Right
  vcomisd xmm0, xmm1
  ja @@SegmentDone
  vcvttsd2si ecx, xmm0                                   ;First pixel, rounded up
  vcvtsi2sd xmm2, xmm2, ecx
  vcomisd xmm2, xmm0
  jae @F
  inc ecx
@@:
  vcvttsd2si edx, xmm1                                   ;Last pixel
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
    vbroadcastsd ymm0, [xbx].Field
    vmovupd YMMWORD ptr [xax].Field, ymm0
  endm
  vbroadcastsd ymm0, [xsi].Radius
  vmovupd YMMWORD ptr [xax].Radius, ymm0
  vbroadcastsd ymm0, [xsi].Scale
  vmovupd YMMWORD ptr [xax].Scale, ymm0
  vbroadcastsd ymm4, xmm4
  vmovupd YMMWORD ptr [xax].PosY, ymm4
  vmulpd ymm4, ymm4, YMMWORD ptr [xax].DeltaY
  vmovupd YMMWORD ptr [xax].PosYDY, ymm4

  vcvtsi2sd xmm5, xmm5, ecx                             ;ymm5 = Pixel positions x .. x + 3
  vbroadcastsd ymm5, xmm5
  vaddpd ymm5, ymm5, YMMWORD ptr PXC_y_Steps
  vxorpd xmm4, xmm4, xmm4                               ;ymm4 = 0

  .while edx >= 4
    PXC_LinePixels ymm, YMMWORD                         ;ymm1 = Value of 4 pixels
    vcvttpd2dq xmm1, ymm1
    vpackssdw xmm1, xmm1, xmm1
    vpackuswb xmm1, xmm1, xmm1
    vmovd xmm0, DWORD ptr [xdi]
    vpmaxub xmm1, xmm1, xmm0
    vmovd DWORD ptr [xdi], xmm1
    vaddpd ymm5, ymm5, YMMWORD ptr PXC_y_Four
    add xdi, 4
    sub edx, 4
  .endw
  .while edx != 0                                       ;Faster than 4 pixels with unused lanes
    PXC_LinePixels xmm, XMMWORD
    vcvttpd2dq xmm1, xmm1
    vmovd ecx, xmm1
    .if cl > BYTE ptr [xdi]
      mov BYTE ptr [xdi], cl
    .endif
    dec edx
    .break .if ZERO?
    vpextrd ecx, xmm1, 1
    .if cl > BYTE ptr [xdi + 1]
      mov BYTE ptr [xdi + 1], cl
    .endif
    vaddpd xmm5, xmm5, XMMWORD ptr PXC_y_Two
    add xdi, 2
    dec edx
  .endw
  assume xax:nothing

@@SegmentDone:
  add xbx, sizeof(PXC_SEGMENT)
  dec dSeg
  jnz @@NextSegment
  assume xbx:nothing
  assume xsi:nothing
  vzeroupper
  ret
Pxc_AVX2_LineRow endp

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_AVX2_SampleLoop
; Purpose:    Process groups of 8 pixels. The last group can overlap the previous one, so no position
;             is outside of the source. 1 to 7 pixels are done by the SSE2 procedure.
; Arguments:  Arg1: Name of the macro that calculates 8 pixels.
;             Arg2: SSE2 procedure.
; Note:       xbx -> PXC_SAMPLER, xsi -> source pixels, xdi -> result, ecx = remaining pixels - 8.
;             The gather instructions are not used, they are slow on many CPUs.

PXC_AVX2_SampleLoop macro Body:req, Small:req
  local @@Next, @@Done
  mov xbx, pSmp
  assume xbx:ptr PXC_SAMPLER
  mov xdi, pDst
  mov ecx, dCount
  sub ecx, 8
  .if CARRY?
    invoke Small, xdi, xbx, dCount
    ret
  .endif
  mov xsi, [xbx].pPixels
  for Axis, <U, V>
    vpbroadcastd ymm0, [xbx].sdStep&Axis
    vpbroadcastd ymm1, [xbx].sd&Axis
    vpmulld ymm2, ymm0, YMMWORD ptr PXC_y_dSteps
    vpslld ymm0, ymm0, 3
    vpaddd ymm1, ymm1, ymm2
    vmovdqa YMMWORD ptr [xbx].LaneStep&Axis, ymm0
    vmovdqa YMMWORD ptr [xbx].Lane&Axis, ymm1
  endm
  mov eax, [xbx].dPitch
  shl eax, 16
  or eax, 1
  vmovd xmm0, eax
  vpbroadcastd ymm0, xmm0
  vmovdqa YMMWORD ptr [xbx].LanePitch, ymm0
  align 16
@@Next:
  Body
  test ecx, ecx
  jz @@Done
  .if ecx < 8                                           ;Last group: smaller step
    vmovd xmm2, ecx
    vpbroadcastd ymm2, xmm2
    vpbroadcastd ymm0, [xbx].sdStepU
    vpbroadcastd ymm1, [xbx].sdStepV
    vpmulld ymm0, ymm0, ymm2
    vpmulld ymm1, ymm1, ymm2
    lea xdi, [xdi + 4*xcx]
    xor ecx, ecx
  .else
    vmovdqa ymm0, YMMWORD ptr [xbx].LaneStepU
    vmovdqa ymm1, YMMWORD ptr [xbx].LaneStepV
    add xdi, 32
    sub ecx, 8
  .endif
  vpaddd ymm0, ymm0, YMMWORD ptr [xbx].LaneU
  vpaddd ymm1, ymm1, YMMWORD ptr [xbx].LaneV
  vmovdqa YMMWORD ptr [xbx].LaneU, ymm0
  vmovdqa YMMWORD ptr [xbx].LaneV, ymm1
  jmp @@Next
@@Done:
  assume xbx:nothing
  vzeroupper
endm

;Index = row*pitch + column. ymm0 = U, ymm1 = V
PXC_AVX2_Index macro
  vmovdqa ymm0, YMMWORD ptr [xbx].LaneU
  vmovdqa ymm1, YMMWORD ptr [xbx].LaneV
  vpsrld ymm2, ymm0, 16
  vpblendw ymm2, ymm2, ymm1, 0AAh
  vpmaddwd ymm2, ymm2, YMMWORD ptr [xbx].LanePitch
  vmovdqa YMMWORD ptr [xbx].Index, ymm2
endm

PXC_AVX2_Near8 macro
  PXC_AVX2_Index
  for Pixel, <0, 4, 8, 12, 16, 20, 24, 28>
    mov eax, [xbx].Index[Pixel]
    mov eax, [xsi + 4*xax]
    mov [xdi + Pixel], eax
  endm
endm

;4*2 texels of the row Base
PXC_AVX2_LoadTexels macro Number:req, Base:req, First:req
  mov eax, [xbx].Index[First]
  vmovq xmm&Number, QWORD ptr [Base + 4*xax]
  mov eax, [xbx].Index[First + 4]
  vmovhps xmm&Number, xmm&Number, QWORD ptr [Base + 4*xax]
  mov eax, [xbx].Index[First + 8]
  vmovq xmm2, QWORD ptr [Base + 4*xax]
  mov eax, [xbx].Index[First + 12]
  vmovhps xmm2, xmm2, QWORD ptr [Base + 4*xax]
  vinserti128 ymm&Number, ymm&Number, xmm2, 1
endm

;Multiply 8 texels with their alpha values. The alpha channels are not changed
PXC_AVX2_PremulTexels macro YReg:req
  vpshufb ymm3, YReg, YMMWORD ptr PXC_y_TexelLo
  vpunpcklbw ymm2, YReg, YMMWORD ptr PXC_y_dZero
  vpor ymm3, ymm3, YMMWORD ptr PXC_y_wAlpha
  vpmullw ymm2, ymm2, ymm3
  vpshufb ymm3, YReg, YMMWORD ptr PXC_y_TexelHi
  vpunpckhbw YReg, YReg, YMMWORD ptr PXC_y_dZero
  vpor ymm3, ymm3, YMMWORD ptr PXC_y_wAlpha
  vpmullw YReg, YReg, ymm3
  PXC_AVX2_Div255x2 ymm2, YReg
  vpackuswb YReg, ymm2, YReg
endm

;Return: ymm0 = weighted sums of 4 pixels, signed WORDs. xdx -> next source row
PXC_AVX2_LinSum macro First:req, Premul:req
  local @@Opaque
  PXC_AVX2_LoadTexels 0, xsi, First
  PXC_AVX2_LoadTexels 1, xdx, First
  if Premul
    vpand ymm2, ymm0, ymm1
    vptest ymm2, YMMWORD ptr PXC_y_dAlpha
    jc @@Opaque                                         ;All alpha values are 255
    PXC_AVX2_PremulTexels ymm0
    PXC_AVX2_PremulTexels ymm1
@@Opaque:
  endif
  vpshufb ymm0, ymm0, YMMWORD ptr PXC_y_Pairs           ;Left, right ..
  vpshufb ymm1, ymm1, YMMWORD ptr PXC_y_Pairs
  vpmovzxdq ymm2, XMMWORD ptr [xbx].WeightA[First]
  vpmovzxdq ymm3, XMMWORD ptr [xbx].WeightB[First]
  vpxor ymm0, ymm0, YMMWORD ptr PXC_y_bSign             ;See PXC_AVX2_MixAlpha
  vpxor ymm1, ymm1, YMMWORD ptr PXC_y_bSign
  vpshufb ymm2, ymm2, YMMWORD ptr PXC_y_Repeat
  vpshufb ymm3, ymm3, YMMWORD ptr PXC_y_Repeat
  vpmaddubsw ymm0, ymm2, ymm0
  vpmaddubsw ymm1, ymm3, ymm1
  vpaddw ymm0, ymm0, ymm1
endm

PXC_AVX2_LinGroup macro Premul:req
  PXC_AVX2_Index
  vpslld ymm0, ymm0, 16
  vpslld ymm1, ymm1, 16
  vpsrld ymm0, ymm0, 24                                 ;Parts of a pixel
  vpsrld ymm1, ymm1, 24
  vpmullw ymm2, ymm0, ymm1
  vpaddw ymm2, ymm2, YMMWORD ptr PXC_y_w128
  vpmulhuw ymm2, ymm2, YMMWORD ptr PXC_y_w257           ;Right and below
  vpsubd ymm0, ymm0, ymm2                               ;Right
  vpsubd ymm1, ymm1, ymm2                               ;Below
  vpaddd ymm3, ymm0, ymm1
  vpaddd ymm3, ymm3, ymm2
  vpxor ymm3, ymm3, YMMWORD ptr PXC_y_dByte             ;255 - sum
  vpslld ymm0, ymm0, 8
  vpslld ymm2, ymm2, 8
  vpor ymm0, ymm0, ymm3
  vpor ymm1, ymm1, ymm2
  vmovdqa YMMWORD ptr [xbx].WeightA, ymm0
  vmovdqa YMMWORD ptr [xbx].WeightB, ymm1
  mov edx, [xbx].dPitch
  lea xdx, [xsi + 4*xdx]
  PXC_AVX2_LinSum 0, Premul
  vmovdqa ymm4, ymm0
  PXC_AVX2_LinSum 16, Premul
  vmovdqa ymm3, ymm4
  PXC_AVX2_PackSigned
  vpermq ymm0, ymm0, 0D8h                               ;Pixels 0 1 4 5 2 3 6 7 => 0 .. 7
  vmovdqu YMMWORD ptr [xdi], ymm0
endm

PXC_AVX2_Lin8 macro
  PXC_AVX2_LinGroup 0
endm

PXC_AVX2_LinA8 macro
  PXC_AVX2_LinGroup 1
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_AVX2_SampleNear, Pxc_AVX2_SampleLin, Pxc_AVX2_SampleLinA
; Purpose:    See Pxc_SCL_SampleNear.
; Arguments:  Arg1: -> Pixels, receives the result.
;             Arg2: -> PXC_SAMPLER.
;             Arg3: Pixel count (> 0).
; Return:     Nothing.

PXC_AVX2_SampleProc macro ProcName:req, Body:req, Small:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSmp:POINTER, dCount:DWORD
    PXC_AVX2_SampleLoop Body, Small
    ret
  ProcName endp
endm

PXC_AVX2_SampleProc Pxc_AVX2_SampleNear, PXC_AVX2_Near8, Pxc_SSE2_SampleNear
PXC_AVX2_SampleProc Pxc_AVX2_SampleLin, PXC_AVX2_Lin8, Pxc_SSE2_SampleLin
PXC_AVX2_SampleProc Pxc_AVX2_SampleLinA, PXC_AVX2_LinA8, Pxc_SSE2_SampleLinA

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_AVX2_RadialRow
; Purpose:    Calculate the pixels of a radial gradient. Up to 7 more pixels can be written.
; Arguments:  Arg1: -> Pixels, receives the result.
;             Arg2: -> PXC_RADIAL.
;             Arg3: First column.
;             Arg4: Pixel count (> 0).
; Return:     Nothing.

align ALIGN_CODE
Pxc_AVX2_RadialRow proc uses xbx xdi xsi pDst:POINTER, pRadial:POINTER, sdX:SDWORD, dCount:DWORD
  local dIndex[8]:DWORD

  mov xbx, pRadial
  assume xbx:ptr PXC_RADIAL
  mov xdi, pDst
  mov xsi, [xbx].pTable
  mov ecx, dCount
  vpbroadcastd ymm5, sdX                                ;Columns
  vpaddd ymm5, ymm5, YMMWORD ptr PXC_y_dSteps
  align 16
  .repeat
    vcvtdq2ps ymm0, ymm5
    vsubps ymm0, ymm0, YMMWORD ptr [xbx].CenterX
    vmulps ymm0, ymm0, ymm0
    vaddps ymm0, ymm0, YMMWORD ptr [xbx].PosY2
    vsqrtps ymm0, ymm0                                  ;Distance
    vmovaps ymm1, YMMWORD ptr [xbx].Edge
    vsubps ymm1, ymm1, ymm0
    vmulps ymm0, ymm0, YMMWORD ptr [xbx].Scale
    vminps ymm0, ymm0, YMMWORD ptr PXC_y_ps255
    vcvtps2dq ymm0, ymm0
    vmovdqu YMMWORD ptr dIndex, ymm0
    vcmpps ymm2, ymm1, YMMWORD ptr PXC_y_psOne, 1       ;Less than 1
    vmovmskps edx, ymm2
    for Pixel, <0, 4, 8, 12, 16, 20, 24, 28>
      mov eax, dIndex[Pixel]
      mov eax, [xsi + 4*xax]
      mov [xdi + Pixel], eax
    endm
    .if edx != 0                                        ;There are partly covered pixels
      vxorps ymm2, ymm2, ymm2
      vmaxps ymm1, ymm1, ymm2
      vminps ymm1, ymm1, YMMWORD ptr PXC_y_psOne
      vmulps ymm1, ymm1, YMMWORD ptr PXC_y_ps255
      vcvtps2dq ymm1, ymm1
      vmovdqu ymm0, YMMWORD ptr [xdi]
      vpsrld ymm2, ymm0, 24
      vpmullw ymm2, ymm2, ymm1                          ;Alpha*coverage
      vpaddw ymm2, ymm2, YMMWORD ptr PXC_y_w128
      vpmulhuw ymm2, ymm2, YMMWORD ptr PXC_y_w257
      vpslld ymm2, ymm2, 24
      vpand ymm0, ymm0, YMMWORD ptr PXC_y_dRGB
      vpor ymm0, ymm0, ymm2
      vmovdqu YMMWORD ptr [xdi], ymm0
    .endif
    vpaddd ymm5, ymm5, YMMWORD ptr PXC_y_dEight
    add xdi, 32
    sub ecx, 8
  .until CARRY? || ZERO?
  assume xbx:nothing
  vzeroupper
  ret
Pxc_AVX2_RadialRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_AVX2_ArcRow
; Purpose:    Calculate the coverage of the pixels of an arc. Up to 7 more BYTEs can be written.
; Arguments:  Arg1: -> Coverage BYTEs, receives the result.
;             Arg2: -> PXC_ARC.
;             Arg3: First column.
;             Arg4: Pixel count (> 0).
; Return:     Nothing.

;Coverage of the ring. ymm0 = x => ymm1 = distance
PXC_AVX2_Ring macro
  vmulps ymm1, ymm0, ymm0
  vaddps ymm1, ymm1, YMMWORD ptr [xbx].PosY2
  vsqrtps ymm1, ymm1
  vsubps ymm1, ymm1, YMMWORD ptr [xbx].Radius
  vandps ymm1, ymm1, YMMWORD ptr PXC_y_psAbs
endm

PXC_AVX2_ArcStore macro
  vmovaps ymm0, YMMWORD ptr [xbx].Limit
  vsubps ymm0, ymm0, ymm1
  vxorps ymm2, ymm2, ymm2
  vmaxps ymm0, ymm0, ymm2
  vminps ymm0, ymm0, YMMWORD ptr PXC_y_psOne
  vmulps ymm0, ymm0, YMMWORD ptr [xbx].Scale
  vcvtps2dq ymm0, ymm0
  vextracti128 xmm1, ymm0, 1
  vpackssdw xmm0, xmm0, xmm1
  vpackuswb xmm0, xmm0, xmm0
  vmovq QWORD ptr [xdi], xmm0
  vpaddd ymm5, ymm5, YMMWORD ptr PXC_y_dEight
  add xdi, 8
endm

align ALIGN_CODE
Pxc_AVX2_ArcRow proc uses xbx xdi pDst:POINTER, pArc:POINTER, sdX:SDWORD, dCount:DWORD
  mov xbx, pArc
  assume xbx:ptr PXC_ARC
  mov xdi, pDst
  mov ecx, dCount
  vpbroadcastd ymm5, sdX                                ;Columns
  vpaddd ymm5, ymm5, YMMWORD ptr PXC_y_dSteps
  .if [xbx].dMode == PXC_ARC_FULL
    align 16
    .repeat
      vcvtdq2ps ymm0, ymm5
      vsubps ymm0, ymm0, YMMWORD ptr [xbx].CenterX
      PXC_AVX2_Ring
      PXC_AVX2_ArcStore
      sub ecx, 8
    .until CARRY? || ZERO?
  .else
    align 16
    .repeat
      vcvtdq2ps ymm0, ymm5
      vsubps ymm0, ymm0, YMMWORD ptr [xbx].CenterX      ;x
      vmulps ymm1, ymm0, YMMWORD ptr [xbx].DirSY
      vmulps ymm2, ymm0, YMMWORD ptr [xbx].DirEY
      vmovaps ymm3, YMMWORD ptr [xbx].CrossS
      vmovaps ymm4, YMMWORD ptr [xbx].CrossE
      vsubps ymm3, ymm3, ymm1
      vsubps ymm4, ymm4, ymm2
      vxorps ymm1, ymm1, ymm1
      vcmpps ymm3, ymm1, ymm3, 2                        ;0 <= value: behind the start
      vcmpps ymm4, ymm4, ymm1, 1                        ;Value < 0: before the end
      .if [xbx].dMode == PXC_ARC_AND
        vandps ymm4, ymm4, ymm3
      .else
        vorps ymm4, ymm4, ymm3
      .endif
      vmovmskps eax, ymm4
      .if eax == 255                                    ;Only the ring is visible
        PXC_AVX2_Ring
      .else
        vsubps ymm2, ymm0, YMMWORD ptr [xbx].StartX     ;Distance from the end points
        vmulps ymm2, ymm2, ymm2
        vaddps ymm2, ymm2, YMMWORD ptr [xbx].StartY2
        vsubps ymm3, ymm0, YMMWORD ptr [xbx].EndX
        vmulps ymm3, ymm3, ymm3
        vaddps ymm3, ymm3, YMMWORD ptr [xbx].EndY2
        vminps ymm2, ymm2, ymm3
        vsqrtps ymm2, ymm2
        .if eax == 0
          vmovaps ymm1, ymm2
        .else
          PXC_AVX2_Ring
          vblendvps ymm1, ymm2, ymm1, ymm4
        .endif
      .endif
      PXC_AVX2_ArcStore
      sub ecx, 8
    .until CARRY? || ZERO?
  .endif
  assume xbx:nothing
  vzeroupper
  ret
Pxc_AVX2_ArcRow endp

.const
align ALIGN_DATA
PXC_AVX2_Kernel PXC_KERNEL {\
  offset Pxc_AVX2_RowCopy, offset Pxc_AVX2_RowBlend, offset Pxc_AVX2_RowPremul, \
  offset Pxc_AVX2_RowAdd, offset Pxc_AVX2_RowSub, offset Pxc_AVX2_RowTint, \
  offset Pxc_AVX2_RowCover, offset Pxc_AVX2_FillCopy, offset Pxc_AVX2_FillMix, \
  offset Pxc_AVX2_FillAdd, offset Pxc_AVX2_FillSub, offset Pxc_AVX2_FillAnd, \
  offset Pxc_AVX2_FillOr, offset Pxc_AVX2_FillXor, offset Pxc_SSE2_BezierCount, \
  offset Pxc_SSE2_BezierPoints, offset Pxc_SSE2_LineInit, offset Pxc_AVX2_LineRow, \
  offset Pxc_AVX2_FillColor, offset Pxc_AVX2_RowConst, offset Pxc_AVX2_RowAlpha, \
  offset Pxc_AVX2_RowKey, offset Pxc_AVX2_RowPremul1, offset Pxc_AVX2_RowAdd1, \
  offset Pxc_AVX2_RowSub1, offset Pxc_AVX2_SampleNear, offset Pxc_AVX2_SampleLin, \
  offset Pxc_AVX2_SampleLinA, offset Pxc_AVX2_RadialRow, offset Pxc_AVX2_ArcRow }

.code


endif


; ==================================================================================================
;    Object
; ==================================================================================================

PXC_THIS      textequ <PixelCanvas_AVX2>
PXC_ANCESTOR  textequ <Pixelmap_AVX2>

PXC_GetKernel macro Reg:req
  lea Reg, PXC_AVX2_Kernel
endm

%include &ObjPath&PixelCanvas_Common.inc
