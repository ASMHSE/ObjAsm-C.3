; ==================================================================================================
; Title:      PixelCanvas_AVX2.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    PixelCanvas object, AVX2 code.
; Notes:      Version C.1.1, December 2026
;               - FillColor added, used by the filled smooth polygons. FillMix is faster.
;             Version C.1.0, December 2026
;               - Initial release.
;             Bitness independent code. Only ymm0-ymm5 are used.
;             A CPU and an operating system with AVX2 support are required. This is not checked.
;             See PixelCanvas.inc for the selection of the code.
; ==================================================================================================


if IMPLEMENT

.const
align 32
PXC_y_wRGB    WORD      4 dup(0FFFFh, 0FFFFh, 0FFFFh, 0)
PXC_y_w255    WORD      16 dup(255)
PXC_y_w128    WORD      16 dup(128)
PXC_y_dRGB    DWORD     8 dup(000FFFFFFh)
PXC_y_Half    REAL8     4 dup(0.5)
PXC_y_One     REAL8     4 dup(1.0)
PXC_y_Two     REAL8     2 dup(2.0)
PXC_y_Four    REAL8     4 dup(4.0)
PXC_y_Steps   REAL8     0.0, 1.0, 2.0, 3.0

.code

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_UseYmm, PXC_UseXmm
; Purpose:    Registers used by the following macros: 8 pixels or up to 4 pixels.

PXC_UseYmm macro
  for Index, <0, 1, 2, 3, 4, 5>
    PxReg&Index textequ <ymm&Index>
  endm
  PxMem textequ <YMMWORD>
endm

PXC_UseXmm macro
  for Index, <0, 1, 2, 3, 4, 5>
    PxReg&Index textequ <xmm&Index>
  endm
  PxMem textequ <XMMWORD>
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_AVX2_Loop
; Purpose:    Process a pixel row: groups of 8 pixels, then 4, then the remaining ones one by one with
;             the same calculation.
; Arguments:  Arg1: Name of a macro that gets source pixels in PxReg0, destination pixels in PxReg1
;                   and returns the result in PxReg0.
;             Arg2: TRUE = there are source pixels.
; Note:       xdi -> Destination pixels, xsi -> source pixels, xbx -> PXC_ROW, ecx = pixel count.

PXC_AVX2_Loop macro Body:req, HasSource:req
  PXC_UseYmm
  .while ecx >= 8
    if HasSource
      vmovdqu ymm0, YMMWORD ptr [xsi]
      add xsi, 32
    endif
    vmovdqu ymm1, YMMWORD ptr [xdi]
    Body
    vmovdqu YMMWORD ptr [xdi], ymm0
    add xdi, 32
    sub ecx, 8
  .endw
  PXC_UseXmm
  .if ecx >= 4
    if HasSource
      vmovdqu xmm0, XMMWORD ptr [xsi]
      add xsi, 16
    endif
    vmovdqu xmm1, XMMWORD ptr [xdi]
    Body
    vmovdqu XMMWORD ptr [xdi], xmm0
    add xdi, 16
    sub ecx, 4
  .endif
  .while ecx != 0
    if HasSource
      vmovd xmm0, DWORD ptr [xsi]
      add xsi, 4
    endif
    vmovd xmm1, DWORD ptr [xdi]
    Body
    vmovd DWORD ptr [xdi], xmm0
    add xdi, 4
    dec ecx
  .endw
  vzeroupper
endm

; --------------------------------------------------------------------------------------------------
; Macros:     PXC_AVX2_XXX
; Purpose:    Same calculations as in PixelCanvas_SSE2.inc.

PXC_AVX2_Div255 macro XReg:req, XTmp:req
  vpsrlw XTmp, XReg, 8
  vpaddw XReg, XReg, XTmp
  vpsrlw XReg, XReg, 8
endm

;PxReg4 = source alpha*overall alpha, zero in the alpha channels. XReg = source WORDs
PXC_AVX2_HalfAlpha macro Unpack:req, XReg:req
  vpxor PxReg5, PxReg5, PxReg5
  Unpack XReg, PxReg0, PxReg5
  vpshuflw PxReg4, XReg, 0FFh
  vpshufhw PxReg4, PxReg4, 0FFh
  vpmullw PxReg4, PxReg4, PxMem ptr [xbx].PXC_ROW.Overall
  vpaddw PxReg4, PxReg4, PxMem ptr PXC_y_w128
  PXC_AVX2_Div255 PxReg4, PxReg5
  vpand PxReg4, PxReg4, PxMem ptr PXC_y_wRGB
endm

;XReg = (XReg*PxReg4 + dst*(255 - PxReg4))/255
PXC_AVX2_HalfMix macro Unpack:req, XReg:req
  vpmullw XReg, XReg, PxReg4
  vpaddw XReg, XReg, PxMem ptr PXC_y_w128
  vpxor PxReg4, PxReg4, PxMem ptr PXC_y_w255            ;255 - alpha
  vpxor PxReg5, PxReg5, PxReg5
  Unpack PxReg5, PxReg1, PxReg5
  vpmullw PxReg5, PxReg5, PxReg4
  vpaddw XReg, XReg, PxReg5
  PXC_AVX2_Div255 XReg, PxReg5
endm

;PxReg0 = PxReg2, but the destination where the source pixel has the key color
PXC_AVX2_KeySelect macro
  vpand PxReg0, PxReg0, PxMem ptr PXC_y_dRGB
  vpcmpeqd PxReg0, PxReg0, PxMem ptr [xbx].PXC_ROW.Key
  vpand PxReg0, PxReg0, PxMem ptr [xbx].PXC_ROW.KeyMask
  vpblendvb PxReg0, PxReg2, PxReg1, PxReg0
endm

PXC_AVX2_BodyBlend macro
  vpor PxReg0, PxReg0, PxMem ptr [xbx].PXC_ROW.AlphaOr
  PXC_AVX2_HalfAlpha vpunpcklbw, PxReg2
  PXC_AVX2_HalfMix vpunpcklbw, PxReg2
  PXC_AVX2_HalfAlpha vpunpckhbw, PxReg3
  PXC_AVX2_HalfMix vpunpckhbw, PxReg3
  vpackuswb PxReg2, PxReg2, PxReg3
  PXC_AVX2_KeySelect
endm

PXC_AVX2_BodyTint macro
  PXC_AVX2_HalfAlpha vpunpcklbw, PxReg2
  vmovdqu PxReg2, PxMem ptr [xbx].PXC_ROW.ColorW
  PXC_AVX2_HalfMix vpunpcklbw, PxReg2
  PXC_AVX2_HalfAlpha vpunpckhbw, PxReg3
  vmovdqu PxReg3, PxMem ptr [xbx].PXC_ROW.ColorW
  PXC_AVX2_HalfMix vpunpckhbw, PxReg3
  vpackuswb PxReg0, PxReg2, PxReg3
endm

PXC_AVX2_HalfPremul macro Unpack:req, XReg:req
  PXC_AVX2_HalfAlpha Unpack, XReg
  vpmullw XReg, XReg, PxMem ptr [xbx].PXC_ROW.Overall
  vpaddw XReg, XReg, PxMem ptr PXC_y_w128
  PXC_AVX2_Div255 XReg, PxReg5
  vpand XReg, XReg, PxMem ptr PXC_y_wRGB
  vpxor PxReg4, PxReg4, PxMem ptr PXC_y_w255            ;255 - alpha
  vpxor PxReg5, PxReg5, PxReg5
  Unpack PxReg5, PxReg1, PxReg5
  vpmullw PxReg5, PxReg5, PxReg4
  vpaddw PxReg5, PxReg5, PxMem ptr PXC_y_w128
  PXC_AVX2_Div255 PxReg5, PxReg4
  vpaddw XReg, XReg, PxReg5                             ;vpackuswb saturates
endm

PXC_AVX2_BodyPremul macro
  PXC_AVX2_HalfPremul vpunpcklbw, PxReg2
  PXC_AVX2_HalfPremul vpunpckhbw, PxReg3
  vpackuswb PxReg2, PxReg2, PxReg3
  PXC_AVX2_KeySelect
endm

PXC_AVX2_HalfScale macro Unpack:req, XReg:req
  PXC_AVX2_HalfAlpha Unpack, XReg
  vpmullw XReg, XReg, PxReg4
  vpaddw XReg, XReg, PxMem ptr PXC_y_w128
  PXC_AVX2_Div255 XReg, PxReg5
endm

PXC_AVX2_BodySaturate macro Operation:req
  vpor PxReg0, PxReg0, PxMem ptr [xbx].PXC_ROW.AlphaOr
  PXC_AVX2_HalfScale vpunpcklbw, PxReg2
  PXC_AVX2_HalfScale vpunpckhbw, PxReg3
  vpackuswb PxReg2, PxReg2, PxReg3
  vpand PxReg0, PxReg0, PxMem ptr PXC_y_dRGB
  vpcmpeqd PxReg0, PxReg0, PxMem ptr [xbx].PXC_ROW.Key
  vpand PxReg0, PxReg0, PxMem ptr [xbx].PXC_ROW.KeyMask
  vpandn PxReg0, PxReg0, PxReg2                         ;Zero where the key color was found
  Operation PxReg0, PxReg1, PxReg0
endm

PXC_AVX2_BodyAdd macro
  PXC_AVX2_BodySaturate vpaddusb
endm

PXC_AVX2_BodySub macro
  PXC_AVX2_BodySaturate vpsubusb
endm

PXC_AVX2_BodyMix macro                                  ;PxReg4 = Weight, PxReg5 = Bias, PxReg3 = 257
  vpxor PxReg2, PxReg2, PxReg2
  vpunpcklbw PxReg0, PxReg1, PxReg2
  vpunpckhbw PxReg2, PxReg1, PxReg2
  vpmullw PxReg0, PxReg0, PxReg4
  vpmullw PxReg2, PxReg2, PxReg4
  vpaddw PxReg0, PxReg0, PxReg5
  vpaddw PxReg2, PxReg2, PxReg5
  vpmulhuw PxReg0, PxReg0, PxReg3                       ;x*257/65536 = (x + x/256)/256
  vpmulhuw PxReg2, PxReg2, PxReg3
  vpackuswb PxReg0, PxReg0, PxReg2
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_AVX2_RowCopy, Pxc_AVX2_RowBlend, Pxc_AVX2_RowPremul, Pxc_AVX2_RowAdd,
;             Pxc_AVX2_RowSub, Pxc_AVX2_RowTint, Pxc_AVX2_RowCover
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
  .if ecx >= 512
    rep movsd                                           ;Faster for long rows only
  .else
    .while ecx >= 8
      vmovdqu ymm0, YMMWORD ptr [xsi]
      vmovdqu YMMWORD ptr [xdi], ymm0
      add xsi, 32
      add xdi, 32
      sub ecx, 8
    .endw
    .if ecx >= 4
      vmovdqu xmm0, XMMWORD ptr [xsi]
      vmovdqu XMMWORD ptr [xdi], xmm0
      add xsi, 16
      add xdi, 16
      sub ecx, 4
    .endif
    .while ecx != 0
      mov eax, [xsi]
      mov [xdi], eax
      add xsi, 4
      add xdi, 4
      dec ecx
    .endw
    vzeroupper
  .endif
  ret
Pxc_AVX2_RowCopy endp

PXC_AVX2_RowProc macro ProcName:req, Body:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xsi, pSrc
    mov xbx, pRow
    mov ecx, dCount
    PXC_AVX2_Loop Body, TRUE
    ret
  ProcName endp
endm

PXC_AVX2_RowProc Pxc_AVX2_RowBlend, PXC_AVX2_BodyBlend
PXC_AVX2_RowProc Pxc_AVX2_RowPremul, PXC_AVX2_BodyPremul
PXC_AVX2_RowProc Pxc_AVX2_RowAdd, PXC_AVX2_BodyAdd
PXC_AVX2_RowProc Pxc_AVX2_RowSub, PXC_AVX2_BodySub
PXC_AVX2_RowProc Pxc_AVX2_RowTint, PXC_AVX2_BodyTint

align ALIGN_CODE
Pxc_AVX2_RowCover proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xsi, pSrc
  mov xbx, pRow
  mov ecx, dCount
  PXC_UseYmm
  .while ecx >= 8
    vpmovzxbd ymm0, QWORD ptr [xsi]
    vpslld ymm0, ymm0, 24                               ;Coverage in the alpha channel
    vmovdqu ymm1, YMMWORD ptr [xdi]
    PXC_AVX2_BodyTint
    vmovdqu YMMWORD ptr [xdi], ymm0
    add xsi, 8
    add xdi, 32
    sub ecx, 8
  .endw
  PXC_UseXmm
  .if ecx >= 4
    vpmovzxbd xmm0, DWORD ptr [xsi]
    vpslld xmm0, xmm0, 24
    vmovdqu xmm1, XMMWORD ptr [xdi]
    PXC_AVX2_BodyTint
    vmovdqu XMMWORD ptr [xdi], xmm0
    add xsi, 4
    add xdi, 16
    sub ecx, 4
  .endif
  .while ecx != 0
    movzx eax, BYTE ptr [xsi]
    shl eax, 24
    vmovd xmm0, eax
    vmovd xmm1, DWORD ptr [xdi]
    PXC_AVX2_BodyTint
    vmovd DWORD ptr [xdi], xmm0
    inc xsi
    add xdi, 4
    dec ecx
  .endw
  vzeroupper
  ret
Pxc_AVX2_RowCover endp

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_AVX2_FillCopy, Pxc_AVX2_FillMix, Pxc_AVX2_FillAdd, Pxc_AVX2_FillSub,
;             Pxc_AVX2_FillAnd, Pxc_AVX2_FillOr, Pxc_AVX2_FillXor
; Purpose:    Row procedures, see PXC_KERNEL.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: -> Source pixels, coverage BYTEs (RowCover) or not used (FillXXX).
;             Arg3: Pixel count (> 0).
;             Arg4: -> PXC_ROW.
; Return:     Nothing.

align ALIGN_CODE
Pxc_AVX2_FillCopy proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  mov eax, DWORD ptr [xdx].PXC_ROW.Value
  .if ecx >= 512
    rep stosd                                           ;Faster for long rows only
  .else
    vmovdqu ymm0, YMMWORD ptr [xdx].PXC_ROW.Value
    .while ecx >= 8
      vmovdqu YMMWORD ptr [xdi], ymm0
      add xdi, 32
      sub ecx, 8
    .endw
    .if ecx >= 4
      vmovdqu XMMWORD ptr [xdi], xmm0
      add xdi, 16
      sub ecx, 4
    .endif
    .while ecx != 0
      mov [xdi], eax
      add xdi, 4
      dec ecx
    .endw
    vzeroupper
  .endif
  ret
Pxc_AVX2_FillCopy endp

align ALIGN_CODE
Pxc_AVX2_FillMix proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  vmovdqu ymm4, YMMWORD ptr [xdx].PXC_ROW.Weight
  vmovdqu ymm5, YMMWORD ptr [xdx].PXC_ROW.Bias
  mov eax, 257 or (257 shl 16)
  vmovd xmm3, eax
  vpbroadcastd ymm3, xmm3
  PXC_AVX2_Loop PXC_AVX2_BodyMix, FALSE
  ret
Pxc_AVX2_FillMix endp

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

PXC_AVX2_FillProc macro ProcName:req, Operation:req
  align ALIGN_CODE
  ProcName proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xdx, pRow
    mov ecx, dCount
    vmovdqu ymm1, YMMWORD ptr [xdx].PXC_ROW.Value
    .while ecx >= 8
      vmovdqu ymm0, YMMWORD ptr [xdi]
      Operation ymm0, ymm0, ymm1
      vmovdqu YMMWORD ptr [xdi], ymm0
      add xdi, 32
      sub ecx, 8
    .endw
    .if ecx >= 4
      vmovdqu xmm0, XMMWORD ptr [xdi]
      Operation xmm0, xmm0, xmm1
      vmovdqu XMMWORD ptr [xdi], xmm0
      add xdi, 16
      sub ecx, 4
    .endif
    .while ecx != 0
      vmovd xmm0, DWORD ptr [xdi]
      Operation xmm0, xmm0, xmm1
      vmovd DWORD ptr [xdi], xmm0
      add xdi, 4
      dec ecx
    .endw
    vzeroupper
    ret
  ProcName endp
endm

PXC_AVX2_FillProc Pxc_AVX2_FillAdd, vpaddusb
PXC_AVX2_FillProc Pxc_AVX2_FillSub, vpsubusb
PXC_AVX2_FillProc Pxc_AVX2_FillAnd, vpand
PXC_AVX2_FillProc Pxc_AVX2_FillOr, vpor
PXC_AVX2_FillProc Pxc_AVX2_FillXor, vpxor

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

.const
align ALIGN_DATA
PXC_AVX2_Kernel PXC_KERNEL {\
  offset Pxc_AVX2_RowCopy, offset Pxc_AVX2_RowBlend, offset Pxc_AVX2_RowPremul, \
  offset Pxc_AVX2_RowAdd, offset Pxc_AVX2_RowSub, offset Pxc_AVX2_RowTint, \
  offset Pxc_AVX2_RowCover, offset Pxc_AVX2_FillCopy, offset Pxc_AVX2_FillMix, \
  offset Pxc_AVX2_FillAdd, offset Pxc_AVX2_FillSub, offset Pxc_AVX2_FillAnd, \
  offset Pxc_AVX2_FillOr, offset Pxc_AVX2_FillXor, offset Pxc_SSE2_BezierCount, \
  offset Pxc_SSE2_BezierPoints, offset Pxc_SSE2_LineInit, offset Pxc_AVX2_LineRow, \
  offset Pxc_AVX2_FillColor }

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
