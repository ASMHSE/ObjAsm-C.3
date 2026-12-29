; ==================================================================================================
; Title:      PixelCanvas_SSE2.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    PixelCanvas object, SSE2 code.
; Notes:      Version C.1.1, December 2026
;               - FillColor added, used by the filled smooth polygons. FillMix is faster.
;             Version C.1.0, December 2026
;               - Initial release.
;             Bitness independent code. Only xmm0-xmm5 are used. A CPU with SSE2 is required.
;             See PixelCanvas.inc for the selection of the code.
; ==================================================================================================


if IMPLEMENT

.const
align 16
PXC_wRGB      WORD      0FFFFh, 0FFFFh, 0FFFFh, 0, 0FFFFh, 0FFFFh, 0FFFFh, 0
PXC_w255      WORD      8 dup(255)
PXC_w128      WORD      8 dup(128)
PXC_w257      WORD      8 dup(257)
PXC_dRGB      DWORD     4 dup(000FFFFFFh)

.code

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_Div255
; Purpose:    Calculate round(x/255) of 8 WORDs. 128 must already be added to x.

PXC_Div255 macro XReg:req, XTmp:req
  movdqa XTmp, XReg
  psrlw XTmp, 8
  paddw XReg, XTmp
  psrlw XReg, 8
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_RowLoop
; Purpose:    Process a pixel row: groups of 4 pixels first, then the remaining ones one by one with
;             the same calculation.
; Arguments:  Arg1: Name of a macro that gets source pixels in xmm0, destination pixels in xmm1 and
;                   returns the result in xmm0. Only xmm0..xmm5 may be used (WIN64 calling
;                   convention).
; Note:       xdi -> Destination pixels, xsi -> source pixels, xbx -> PXC_ROW, ecx = pixel count.

PXC_RowLoop macro Body:req
  .while ecx >= 4
    movdqu xmm0, [xsi]
    movdqu xmm1, [xdi]
    Body
    movdqu [xdi], xmm0
    add xsi, 16
    add xdi, 16
    sub ecx, 4
  .endw
  .while ecx != 0
    movd xmm0, DWORD ptr [xsi]
    movd xmm1, DWORD ptr [xdi]
    Body
    movd DWORD ptr [xdi], xmm0
    add xsi, 4
    add xdi, 4
    dec ecx
  .endw
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_HalfAlpha
; Purpose:    Expand 2 source pixels and calculate their alpha.
; Arguments:  Arg1: punpcklbw or punpckhbw.
;             Arg2: Register that receives the source WORDs.
; Return:     xmm4 = source alpha*overall alpha, zero in the alpha channels.

PXC_HalfAlpha macro Unpack:req, XReg:req
  movdqa XReg, xmm0
  pxor xmm5, xmm5
  Unpack XReg, xmm5
  pshuflw xmm4, XReg, 0FFh
  pshufhw xmm4, xmm4, 0FFh
  pmullw xmm4, XMMWORD ptr [xbx].PXC_ROW.Overall
  paddw xmm4, XMMWORD ptr PXC_w128
  PXC_Div255 xmm4, xmm5
  pand xmm4, XMMWORD ptr PXC_wRGB
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_HalfMix
; Purpose:    XReg = (XReg*xmm4 + dst*(255 - xmm4))/255
; Arguments:  Arg1: punpcklbw or punpckhbw.
;             Arg2: Register with color WORDs.

PXC_HalfMix macro Unpack:req, XReg:req
  pmullw XReg, xmm4
  paddw XReg, XMMWORD ptr PXC_w128
  pxor xmm4, XMMWORD ptr PXC_w255                       ;255 - alpha
  pxor xmm5, xmm5
  Unpack xmm5, xmm1                                     ;dst*256
  psrlw xmm5, 8
  pmullw xmm5, xmm4
  paddw XReg, xmm5                                      ;Max. 255*255 + 128
  PXC_Div255 XReg, xmm5
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_KeySelect
; Purpose:    Keep the destination where the source pixel has the key color.
; Arguments:  None. xmm0 = source, xmm1 = destination, xmm2 = calculated pixels.
; Return:     xmm0 = result.

PXC_KeySelect macro
  pand xmm0, XMMWORD ptr PXC_dRGB
  pcmpeqd xmm0, XMMWORD ptr [xbx].PXC_ROW.Key
  pand xmm0, XMMWORD ptr [xbx].PXC_ROW.KeyMask
  movdqa xmm4, xmm0
  pand xmm0, xmm1
  pandn xmm4, xmm2
  por xmm0, xmm4
endm

; --------------------------------------------------------------------------------------------------
; Bodies for PXC_RowLoop

PXC_BodyBlend macro
  por xmm0, XMMWORD ptr [xbx].PXC_ROW.AlphaOr
  PXC_HalfAlpha punpcklbw, xmm2
  PXC_HalfMix punpcklbw, xmm2
  PXC_HalfAlpha punpckhbw, xmm3
  PXC_HalfMix punpckhbw, xmm3
  packuswb xmm2, xmm3
  PXC_KeySelect
endm

PXC_BodyTint macro
  PXC_HalfAlpha punpcklbw, xmm2
  movdqa xmm2, XMMWORD ptr [xbx].PXC_ROW.ColorW
  PXC_HalfMix punpcklbw, xmm2
  PXC_HalfAlpha punpckhbw, xmm3
  movdqa xmm3, XMMWORD ptr [xbx].PXC_ROW.ColorW
  PXC_HalfMix punpckhbw, xmm3
  packuswb xmm2, xmm3
  movdqa xmm0, xmm2
endm

PXC_HalfPremul macro Unpack:req, XReg:req
  PXC_HalfAlpha Unpack, XReg
  pmullw XReg, XMMWORD ptr [xbx].PXC_ROW.Overall
  paddw XReg, XMMWORD ptr PXC_w128
  PXC_Div255 XReg, xmm5
  pand XReg, XMMWORD ptr PXC_wRGB
  pxor xmm4, XMMWORD ptr PXC_w255                       ;255 - alpha
  pxor xmm5, xmm5
  Unpack xmm5, xmm1
  psrlw xmm5, 8
  pmullw xmm5, xmm4
  paddw xmm5, XMMWORD ptr PXC_w128
  PXC_Div255 xmm5, xmm4
  paddw XReg, xmm5                                      ;packuswb saturates
endm

PXC_BodyPremul macro
  PXC_HalfPremul punpcklbw, xmm2
  PXC_HalfPremul punpckhbw, xmm3
  packuswb xmm2, xmm3
  PXC_KeySelect
endm

PXC_HalfScale macro Unpack:req, XReg:req
  PXC_HalfAlpha Unpack, XReg
  pmullw XReg, xmm4
  paddw XReg, XMMWORD ptr PXC_w128
  PXC_Div255 XReg, xmm5
endm

PXC_BodySaturate macro Operation:req
  por xmm0, XMMWORD ptr [xbx].PXC_ROW.AlphaOr
  PXC_HalfScale punpcklbw, xmm2
  PXC_HalfScale punpckhbw, xmm3
  packuswb xmm2, xmm3
  pand xmm0, XMMWORD ptr PXC_dRGB
  pcmpeqd xmm0, XMMWORD ptr [xbx].PXC_ROW.Key
  pand xmm0, XMMWORD ptr [xbx].PXC_ROW.KeyMask
  pandn xmm0, xmm2                                      ;Zero where the key color was found
  Operation xmm1, xmm0
  movdqa xmm0, xmm1
endm

PXC_BodyAdd macro
  PXC_BodySaturate paddusb
endm

PXC_BodySub macro
  PXC_BodySaturate psubusb
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_SSE2_RowCopy, Pxc_SSE2_RowBlend, Pxc_SSE2_RowPremul, Pxc_SSE2_RowTint, Pxc_SSE2_RowAdd, Pxc_SSE2_RowSub
; Purpose:    Row procedures of the blits.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: -> Source pixels.
;             Arg3: Pixel count.
;             Arg4: -> PXC_ROW.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SSE2_RowCopy proc uses xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xsi, pSrc
  mov ecx, dCount
  .if ecx >= 256
    rep movsd                                           ;Faster for long rows only
  .else
    .while ecx >= 4
      movdqu xmm0, [xsi]
      movdqu [xdi], xmm0
      add xsi, 16
      add xdi, 16
      sub ecx, 4
    .endw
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

PXC_BlitRowProc macro ProcName:req, Body:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xsi, pSrc
    mov xbx, pRow
    mov ecx, dCount
    PXC_RowLoop Body
    ret
  ProcName endp
endm

PXC_BlitRowProc Pxc_SSE2_RowBlend, PXC_BodyBlend
PXC_BlitRowProc Pxc_SSE2_RowPremul, PXC_BodyPremul
PXC_BlitRowProc Pxc_SSE2_RowTint, PXC_BodyTint
PXC_BlitRowProc Pxc_SSE2_RowAdd, PXC_BodyAdd
PXC_BlitRowProc Pxc_SSE2_RowSub, PXC_BodySub

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SSE2_RowCover
; Purpose:    Blend a color, weighted with coverage values, on a pixel row.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: -> Coverage BYTEs.
;             Arg3: Pixel count.
;             Arg4: -> PXC_ROW.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SSE2_RowCover proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xsi, pSrc
  mov xbx, pRow
  mov ecx, dCount
  .while ecx >= 4
    movd xmm0, DWORD ptr [xsi]
    punpcklbw xmm0, xmm0
    punpcklwd xmm0, xmm0                                ;Coverage in all channels
    movdqu xmm1, [xdi]
    PXC_BodyTint
    movdqu [xdi], xmm0
    add xsi, 4
    add xdi, 16
    sub ecx, 4
  .endw
  .while ecx != 0
    movzx eax, BYTE ptr [xsi]
    shl eax, 24
    movd xmm0, eax
    movd xmm1, DWORD ptr [xdi]
    PXC_BodyTint
    movd DWORD ptr [xdi], xmm0
    inc xsi
    add xdi, 4
    dec ecx
  .endw
  ret
Pxc_SSE2_RowCover endp

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_SSE2_FillCopy, Pxc_SSE2_FillMix, Pxc_SSE2_FillAdd, Pxc_SSE2_FillSub, Pxc_SSE2_FillAnd, Pxc_SSE2_FillOr,
;             Pxc_SSE2_FillXor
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
  .if ecx >= 256
    rep stosd                                           ;Faster for long rows only
  .else
    movdqa xmm0, XMMWORD ptr [xdx].PXC_ROW.Value
    .while ecx >= 4
      movdqu [xdi], xmm0
      add xdi, 16
      sub ecx, 4
    .endw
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

align ALIGN_CODE
Pxc_SSE2_FillMix proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  movdqa xmm4, XMMWORD ptr [xdx].PXC_ROW.Weight
  movdqa xmm5, XMMWORD ptr [xdx].PXC_ROW.Bias
  movdqa xmm3, XMMWORD ptr PXC_w257
  .while ecx >= 4
    movdqu xmm1, [xdi]
    PXC_BodyMix
    movdqu [xdi], xmm0
    add xdi, 16
    sub ecx, 4
  .endw
  .while ecx != 0
    movd xmm1, DWORD ptr [xdi]
    PXC_BodyMix
    movd DWORD ptr [xdi], xmm0
    add xdi, 4
    dec ecx
  .endw
  ret
Pxc_SSE2_FillMix endp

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

PXC_FillRowProc macro ProcName:req, Operation:req
  align ALIGN_CODE
  ProcName proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xdx, pRow
    mov ecx, dCount
    movdqa xmm1, XMMWORD ptr [xdx].PXC_ROW.Value
    .while ecx >= 4
      movdqu xmm0, [xdi]
      Operation xmm0, xmm1
      movdqu [xdi], xmm0
      add xdi, 16
      sub ecx, 4
    .endw
    .while ecx != 0
      movd xmm0, DWORD ptr [xdi]
      Operation xmm0, xmm1
      movd DWORD ptr [xdi], xmm0
      add xdi, 4
      dec ecx
    .endw
    ret
  ProcName endp
endm

PXC_FillRowProc Pxc_SSE2_FillAdd, paddusb
PXC_FillRowProc Pxc_SSE2_FillSub, psubusb
PXC_FillRowProc Pxc_SSE2_FillAnd, pand
PXC_FillRowProc Pxc_SSE2_FillOr, por
PXC_FillRowProc Pxc_SSE2_FillXor, pxor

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
; Arguments:  Arg1: -> PXC_LINE. r4Width (> 0), dSegs, pSegments and Vis are set. sdMin and sdMax
;                      contain the origin.
;             Arg2: -> PXC_POINTs.
;             Arg3: Number of points.
; Return:     eax = TRUE if there are rows to draw, otherwise FALSE.

align ALIGN_CODE
Pxc_SSE2_LineInit proc uses xbx xdi xsi pLine:POINTER, pPoints:POINTER, dCount:DWORD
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
    .if dCount > 1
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

    add xbx, sizeof(PXC_POINT)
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
align ALIGN_DATA
PXC_SSE2_Kernel PXC_KERNEL {\
  offset Pxc_SSE2_RowCopy, offset Pxc_SSE2_RowBlend, offset Pxc_SSE2_RowPremul, \
  offset Pxc_SSE2_RowAdd, offset Pxc_SSE2_RowSub, offset Pxc_SSE2_RowTint, \
  offset Pxc_SSE2_RowCover, offset Pxc_SSE2_FillCopy, offset Pxc_SSE2_FillMix, \
  offset Pxc_SSE2_FillAdd, offset Pxc_SSE2_FillSub, offset Pxc_SSE2_FillAnd, \
  offset Pxc_SSE2_FillOr, offset Pxc_SSE2_FillXor, offset Pxc_SSE2_BezierCount, \
  offset Pxc_SSE2_BezierPoints, offset Pxc_SSE2_LineInit, offset Pxc_SSE2_LineRow, \
  offset Pxc_SSE2_FillColor }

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
