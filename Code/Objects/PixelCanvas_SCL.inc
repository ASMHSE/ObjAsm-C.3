; ==================================================================================================
; Title:      PixelCanvas_SCL.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Purpose:    PixelCanvas object, scalar code (no SIMD instructions).
; Notes:      Version C.1.3, December 2026
;               - Transformed blits, radial gradients and arcs. The ideas come from the Pixelmap2
;                 object of Hector S. Enrique (HSE).
;               - The FPU macros and PXC_SCL_Div255 moved to PixelCanvas.inc.
;             Version C.1.2, December 2026
;                 - New entries of the kernel table, aligned loops.
;             Version C.1.1, December 2026
;               - FillColor added, used by the filled smooth polygons.
;             Version C.1.0, December 2026
;               - Initial release.
;             The smooth lines use the FPU with a precision of 53 bits. This gives the same results as the
;               REAL8 calculations of the other versions.
;             See PixelCanvas.inc for the selection of the code.
; ==================================================================================================


if IMPLEMENT

.code

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SCL_Mix
; Purpose:    Return: eax = (color*alpha + dst*(255 - alpha))/255, alpha channel of the destination.
; Arguments:  eax = Color, ecx = alpha, xdi -> destination pixel.
; Uses:       ebx, ecx, edx

PXC_SCL_Mix macro
  mov edx, eax
  and edx, 00FF00FFh                                    ;Red and blue
  imul edx, ecx
  shr eax, 8
  and eax, 0FFh                                         ;Green
  imul eax, ecx
  xor ecx, 255                                          ;255 - alpha
  mov ebx, [xdi]
  and ebx, 00FF00FFh
  imul ebx, ecx
  lea edx, [edx + ebx + 00800080h]
  movzx ebx, BYTE ptr [xdi + 1]
  imul ebx, ecx
  lea eax, [eax + ebx + 128]
  PXC_SCL_Div255 edx, ebx
  mov ebx, eax
  shr ebx, 8
  add eax, ebx
  and eax, 0FF00h
  or eax, edx
  mov ebx, [xdi]
  and ebx, PXC_MASK_ALPHA
  or eax, ebx
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SCL_Alpha
; Purpose:    Return: ecx = alpha of the source pixel in eax*overall alpha. Uses edx.

PXC_SCL_Alpha macro
  mov ecx, eax
  or ecx, dAlphaOr
  shr ecx, 24
  imul ecx, dOverall
  PXC_Scale255 ecx, edx
endm

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SCL_AddRB, PXC_SCL_SubRB
; Purpose:    Saturated Reg = Reg +/- Operand for 2 channels, 00XX00XXh. Uses Tmp.

PXC_SCL_AddRB macro Reg:req, Operand:req, Tmp:req
  add Reg, Operand
  mov Tmp, Reg
  shr Tmp, 8
  and Tmp, 00010001h                                    ;Overflow bits
  imul Tmp, Tmp, 255
  or Reg, Tmp
  and Reg, 00FF00FFh
endm

PXC_SCL_SubRB macro Reg:req, Operand:req, Tmp:req
  or Reg, 01000100h
  sub Reg, Operand
  mov Tmp, Reg
  shr Tmp, 8
  and Tmp, 00010001h                                    ;0 = the result is negative
  imul Tmp, Tmp, 255
  and Reg, Tmp
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_SCL_RowCopy, Pxc_SCL_RowBlend, Pxc_SCL_RowPremul, Pxc_SCL_RowAdd, Pxc_SCL_RowSub,
;             Pxc_SCL_RowTint, Pxc_SCL_RowCover
; Purpose:    Row procedures, see PXC_KERNEL.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: -> Source pixels, coverage BYTEs (RowCover) or not used (FillXXX).
;             Arg3: Pixel count (> 0).
;             Arg4: -> PXC_ROW.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SCL_RowCopy proc uses xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xsi, pSrc
  mov ecx, dCount
  .if ecx >= 16
    rep movsd
  .else
    align 16
    .repeat                                             ;rep movsd starts too slowly for some pixels
      mov eax, [xsi]
      mov [xdi], eax
      add xsi, 4
      add xdi, 4
      dec ecx
    .until ZERO?
  .endif
  ret
Pxc_SCL_RowCopy endp

;Load the constants of a blit. dKey never matches if there is no color key.
PXC_SCL_BlitInit macro
  mov xdi, pDst
  mov xsi, pSrc
  mov xcx, pRow
  movzx eax, WORD ptr [xcx].PXC_ROW.Overall
  mov dOverall, eax
  m2m dAlphaOr, [xcx].PXC_ROW.AlphaOr, eax
  mov eax, [xcx].PXC_ROW.Key
  .if [xcx].PXC_ROW.KeyMask == 0
    mov eax, 0FFFFFFFFh
  .endif
  mov dKey, eax
endm

;Load a source pixel in eax. ZERO flag: it has the key color
PXC_SCL_BlitLoad macro
  mov eax, [xsi]
  mov ecx, eax
  and ecx, PXC_MASK_RGB
  cmp ecx, dKey
endm

align ALIGN_CODE
Pxc_SCL_RowBlend proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  local dOverall:DWORD, dAlphaOr:DWORD, dKey:DWORD

  PXC_SCL_BlitInit
  align 16
  .repeat
    PXC_SCL_BlitLoad
    .if !ZERO?
      PXC_SCL_Alpha
      PXC_SCL_Mix
      mov [xdi], eax
    .endif
    add xsi, 4
    add xdi, 4
    dec dCount
  .until ZERO?
  ret
Pxc_SCL_RowBlend endp

align ALIGN_CODE
Pxc_SCL_RowPremul proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  local dOverall:DWORD, dAlphaOr:DWORD, dKey:DWORD

  PXC_SCL_BlitInit
  m2z dAlphaOr
  align 16
  .repeat
    PXC_SCL_BlitLoad
    .if !ZERO?
      PXC_SCL_Alpha
      xor ecx, 255                                      ;255 - alpha
      ;Red and blue
      mov ebx, eax
      and ebx, 00FF00FFh
      imul ebx, dOverall
      add ebx, 00800080h
      PXC_SCL_Div255 ebx, edx
      mov edx, [xdi]
      and edx, 00FF00FFh
      imul edx, ecx
      add edx, 00800080h
      push xax
      PXC_SCL_Div255 edx, eax
      PXC_SCL_AddRB ebx, edx, eax
      pop xax
      ;Green
      shr eax, 8
      and eax, 0FFh
      imul eax, dOverall
      PXC_Scale255 eax, edx
      movzx edx, BYTE ptr [xdi + 1]
      imul edx, ecx
      PXC_Scale255 edx, ecx
      add eax, edx
      .if eax > 255
        mov eax, 255
      .endif
      mov [xdi + 1], al
      mov [xdi], bl
      shr ebx, 16
      mov [xdi + 2], bl
    .endif
    add xsi, 4
    add xdi, 4
    dec dCount
  .until ZERO?
  ret
Pxc_SCL_RowPremul endp

PXC_SCL_SatRowProc macro ProcName:req, OpRB:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    local dOverall:DWORD, dAlphaOr:DWORD, dKey:DWORD

    PXC_SCL_BlitInit
    align 16
    .repeat
      PXC_SCL_BlitLoad
      .if !ZERO?
        PXC_SCL_Alpha
        mov ebx, eax                                    ;Red and blue
        and ebx, 00FF00FFh
        imul ebx, ecx
        add ebx, 00800080h
        PXC_SCL_Div255 ebx, edx
        shr eax, 8                                      ;Green
        and eax, 0FFh
        imul eax, ecx
        PXC_Scale255 eax, edx
        mov edx, [xdi]
        and edx, 00FF00FFh
        OpRB edx, ebx, ecx
        movzx ebx, BYTE ptr [xdi + 1]
        OpRB ebx, eax, ecx
        mov [xdi], dl
        mov [xdi + 1], bl
        shr edx, 16
        mov [xdi + 2], dl
      .endif
      add xsi, 4
      add xdi, 4
      dec dCount
    .until ZERO?
    ret
  ProcName endp
endm

PXC_SCL_SatRowProc Pxc_SCL_RowAdd, PXC_SCL_AddRB
PXC_SCL_SatRowProc Pxc_SCL_RowSub, PXC_SCL_SubRB

PXC_SCL_TintRowProc macro ProcName:req, SrcOffset:req, SrcSize:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    local dOverall:DWORD, dColor:DWORD

    mov xdi, pDst
    mov xsi, pSrc
    mov xbx, pRow
    movzx eax, WORD ptr [xbx].PXC_ROW.Overall
    mov dOverall, eax
    movzx eax, BYTE ptr [xbx].PXC_ROW.ColorW[4]         ;Red
    shl eax, 8
    mov al, BYTE ptr [xbx].PXC_ROW.ColorW[2]
    shl eax, 8
    mov al, BYTE ptr [xbx].PXC_ROW.ColorW[0]
    mov dColor, eax
    align 16
    .repeat
      movzx ecx, BYTE ptr [xsi + SrcOffset]             ;Alpha of the source
      .if ecx != 0
        imul ecx, dOverall
        PXC_Scale255 ecx, edx
        mov eax, dColor
        PXC_SCL_Mix
        mov [xdi], eax
      .endif
      add xsi, SrcSize
      add xdi, 4
      dec dCount
    .until ZERO?
    ret
  ProcName endp
endm

PXC_SCL_TintRowProc Pxc_SCL_RowTint, 3, 4
PXC_SCL_TintRowProc Pxc_SCL_RowCover, 0, 1

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_SCL_FillCopy, Pxc_SCL_FillMix, Pxc_SCL_FillAdd, Pxc_SCL_FillSub, Pxc_SCL_FillAnd,
;             Pxc_SCL_FillOr, Pxc_SCL_FillXor
; Purpose:    Row procedures, see PXC_KERNEL.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: -> Source pixels, coverage BYTEs (RowCover) or not used (FillXXX).
;             Arg3: Pixel count (> 0).
;             Arg4: -> PXC_ROW.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SCL_FillCopy proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  mov eax, DWORD ptr [xdx].PXC_ROW.Value
  .if ecx >= 16
    rep stosd
  .else
    align 16
    .repeat                                             ;rep stosd starts too slowly for some pixels
      mov [xdi], eax
      add xdi, 4
      dec ecx
    .until ZERO?
  .endif
  ret
Pxc_SCL_FillCopy endp

align ALIGN_CODE
Pxc_SCL_FillMix proc uses xbx xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xbx, pRow
  align 16
  .repeat
    for Channel, <0, 1, 2>
      movzx eax, BYTE ptr [xdi + Channel]
      movzx ecx, WORD ptr [xbx].PXC_ROW.Weight[2*Channel]
      imul eax, ecx
      movzx ecx, WORD ptr [xbx].PXC_ROW.Bias[2*Channel]
      add eax, ecx
      mov ecx, eax
      shr ecx, 8
      add eax, ecx
      mov [xdi + Channel], ah
    endm
    add xdi, 4
    dec dCount
  .until ZERO?
  ret
Pxc_SCL_FillMix endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SCL_FillColor
; Purpose:    Set the color channels of a pixel row, the alpha channels are not changed.
; Arguments:  Arg1: -> Destination pixels.
;             Arg2: Not used.
;             Arg3: Pixel count (> 0).
;             Arg4: -> PXC_ROW. Value = color channels.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SCL_FillColor proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
  mov xdi, pDst
  mov xdx, pRow
  mov ecx, dCount
  mov edx, DWORD ptr [xdx].PXC_ROW.Value
  align 16
  .repeat
    mov eax, [xdi]
    and eax, PXC_MASK_ALPHA
    or eax, edx
    mov [xdi], eax
    add xdi, 4
    dec ecx
  .until ZERO?
  ret
Pxc_SCL_FillColor endp

PXC_SCL_SatFillProc macro ProcName:req, OpRB:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xdx, pRow
    mov esi, DWORD ptr [xdx].PXC_ROW.Value
    mov ebx, esi
    and esi, 00FF00FFh                                  ;Red and blue
    shr ebx, 8
    and ebx, 00FF00FFh                                  ;Alpha (0) and green
    align 16
    .repeat
      mov eax, [xdi]
      mov edx, eax
      and eax, 00FF00FFh
      OpRB eax, esi, ecx
      shr edx, 8
      and edx, 00FF00FFh
      OpRB edx, ebx, ecx
      shl edx, 8
      or eax, edx
      mov [xdi], eax
      add xdi, 4
      dec dCount
    .until ZERO?
    ret
  ProcName endp
endm

PXC_SCL_SatFillProc Pxc_SCL_FillAdd, PXC_SCL_AddRB
PXC_SCL_SatFillProc Pxc_SCL_FillSub, PXC_SCL_SubRB

PXC_SCL_BitFillProc macro ProcName:req, Operation:req
  align ALIGN_CODE
  ProcName proc uses xdi pDst:POINTER, pSrc:POINTER, dCount:DWORD, pRow:POINTER
    mov xdi, pDst
    mov xdx, pRow
    mov eax, DWORD ptr [xdx].PXC_ROW.Value
    mov ecx, dCount
    sub ecx, 4
    .if !CARRY?
      align 16
      .repeat                                           ;4 pixels per step
        mov edx, [xdi]
        Operation edx, eax
        mov [xdi], edx
        mov edx, [xdi + 4]
        Operation edx, eax
        mov [xdi + 4], edx
        mov edx, [xdi + 8]
        Operation edx, eax
        mov [xdi + 8], edx
        mov edx, [xdi + 12]
        Operation edx, eax
        mov [xdi + 12], edx
        add xdi, 16
        sub ecx, 4
      .until CARRY?
    .endif
    add ecx, 4
    .if !ZERO?
      .repeat
        Operation [xdi], eax
        add xdi, 4
        dec ecx
      .until ZERO?
    .endif
    ret
  ProcName endp
endm

PXC_SCL_BitFillProc Pxc_SCL_FillAnd, and
PXC_SCL_BitFillProc Pxc_SCL_FillOr, or
PXC_SCL_BitFillProc Pxc_SCL_FillXor, xor

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SCL_BezierCount
; Purpose:    Calculate the number of line segments of a spline, error below 0.1 pixel.
; Arguments:  Arg1: -> 4 PXC_POINTs.
; Return:     eax = Number of segments, max. 1025.

align ALIGN_CODE
Pxc_SCL_BezierCount proc uses xdi pPoints:POINTER
  local wOldCW:WORD, wNewCW:WORD, sdTemp:SDWORD

  ;n = sqrt(0.75*max(|P0 - 2*P1 + P2|, |P1 - 2*P2 + P3|)/tolerance)
  PXC_FpuOpen
  mov xdi, pPoints
  mov ecx, 2
  fldz                                                  ;Max. squared length
  align 16
  .repeat
    for Coor, <x, y>
      fld [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.Coor
      fsub [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.Coor
      fld [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.Coor
      fsub [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.Coor
      faddp st(1), st(0)
      fmul st(0), st(0)
    endm
    faddp st(1), st(0)
    fcomi st(0), st(1)
    .if !CARRY? && !ZERO?
      fstp st(1)
    .else
      fstp st(0)
    .endif
    add xdi, sizeof(PXC_POINT)
    dec ecx
  .until ZERO?
  fsqrt
  fmul PXC_r8Flat
  fsqrt
  PXC_FpuMin PXC_r8MaxSeg
  PXC_FpuTrunc ecx, sdTemp
  PXC_FpuClose
  lea eax, [ecx + 1]
  ret
Pxc_SCL_BezierCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SCL_BezierPoints
; Purpose:    Calculate the points of a spline.
; Arguments:  Arg1: -> PXC_POINTs, receives the result (dSegments + 1 points).
;             Arg2: -> 4 PXC_POINTs.
;             Arg3: Number of segments.
; Return:     Nothing.

align ALIGN_CODE
Pxc_SCL_BezierPoints proc uses xbx xdi pDst:POINTER, pPoints:POINTER, dSegments:DWORD
  local wOldCW:WORD, wNewCW:WORD, dIndex:DWORD
  local r8T:REAL8, r8S:REAL8, r8T2:REAL8, r8S2:REAL8, r8B0:REAL8, r8B1:REAL8, r8B2:REAL8, r8B3:REAL8

  PXC_FpuOpen
  mov xdi, pDst
  mov xbx, pPoints
  m2z dIndex
  align 16
  .repeat
    ;Weights of the 4 points
    fild dIndex
    fidiv dSegments
    fst r8T                                             ;t, exactly 1 at the end
    fsubr PXC_r8One
    fst r8S                                             ;s = 1 - t
    fmul st(0), st(0)
    fst r8S2                                            ;s^2
    fmul r8S
    fstp r8B0                                           ;s^3
    fld r8T
    fmul st(0), st(0)
    fst r8T2                                            ;t^2
    fmul r8T
    fstp r8B3                                           ;t^3
    fld r8S2
    fmul r8T
    fmul PXC_r8Three
    fstp r8B1                                           ;3*s^2*t
    fld r8T2
    fmul r8S
    fmul PXC_r8Three
    fstp r8B2                                           ;3*s*t^2

    for Coor, <x, y>
      fld [xbx + 0*sizeof(PXC_POINT)].PXC_POINT.Coor
      fmul r8B0
      fld [xbx + 1*sizeof(PXC_POINT)].PXC_POINT.Coor
      fmul r8B1
      faddp st(1), st(0)
      fld [xbx + 2*sizeof(PXC_POINT)].PXC_POINT.Coor
      fmul r8B2
      faddp st(1), st(0)
      fld [xbx + 3*sizeof(PXC_POINT)].PXC_POINT.Coor
      fmul r8B3
      faddp st(1), st(0)
      fstp [xdi].PXC_POINT.Coor
    endm
    add xdi, sizeof(PXC_POINT)
    inc dIndex
    mov eax, dIndex
  .until eax > dSegments
  PXC_FpuClose
  ret
Pxc_SCL_BezierPoints endp

; --------------------------------------------------------------------------------------------------
; Macro:      PXC_SCL_LineAxis
; Purpose:    Calculate the segment data of one axis. xbx -> start point, xcx -> end point.

PXC_SCL_LineAxis macro Coor:req, Field:req
  fld [xcx].PXC_POINT.Field
  fsub [xbx].PXC_POINT.Field
  fstp [xdi].Delta&Coor
  fld [xbx].PXC_POINT.Field
  fadd [xsi].Org&Coor
  fst [xdi].Coor&0
  fld [xcx].PXC_POINT.Field
  fadd [xsi].Org&Coor                                   ;End, start
  fcomi st(0), st(1)
  .if CARRY?
    fxch st(1)
  .endif                                                ;Bigger, smaller value
  fadd [xsi].Radius
  fstp [xdi].Coor&Max
  fsub [xsi].Radius
  fstp [xdi].Coor&Min
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SCL_LineInit
; Purpose:    Calculate the segments of a polyline and the rows to draw.
; Arguments:  Arg1: -> PXC_LINE. r4Width (> 0), dSegs, dStep, pSegments and Vis are set. sdMin and sdMax
;                      contain the origin.
;             Arg2: -> PXC_POINTs.
; Return:     eax = TRUE if there are rows to draw, otherwise FALSE.

align ALIGN_CODE
Pxc_SCL_LineInit proc uses xbx xdi xsi pLine:POINTER, pPoints:POINTER
  local wOldCW:WORD, wNewCW:WORD, dSeg:DWORD, dResult:DWORD
  local r8DX2:REAL8, r8DY2:REAL8, r8Len2:REAL8

  PXC_FpuOpen
  mov xsi, pLine
  assume xsi:ptr PXC_LINE
  mov xbx, pPoints
  mov xdi, [xsi].pSegments
  assume xdi:ptr PXC_SEGMENT

  ;Lines thinner than 1 pixel are drawn with 1 pixel and less coverage
  fld [xsi].r4Width
  PXC_FpuMin PXC_r8One
  fmul PXC_r8255
  fstp [xsi].Scale
  fld [xsi].r4Width
  PXC_FpuMax PXC_r8One
  fmul PXC_r8Half
  fadd PXC_r8Half
  fstp [xsi].Radius

  fild [xsi].sdMin
  fstp [xsi].OrgX
  fild [xsi].sdMax
  fstp [xsi].OrgY
  fld PXC_r8Huge
  fst [xsi].YMin
  fchs
  fstp [xsi].YMax

  m2m dSeg, [xsi].dSegs, eax
  align 16
  .repeat
    mov xcx, xbx                                        ;Next point or the same one (dot)
    .if [xsi].dStep != 0
      add xcx, sizeof(PXC_POINT)
    .endif

    PXC_SCL_LineAxis X, x
    PXC_SCL_LineAxis Y, y
    fld [xdi].YMin
    PXC_FpuMin [xsi].YMin
    fstp [xsi].YMin
    fld [xdi].YMax
    PXC_FpuMax [xsi].YMax
    fstp [xsi].YMax

    fldz
    fst [xdi].InvLen2
    fstp [xdi].Slope
    fld PXC_r8Huge
    fstp [xdi].HalfRow
    fld [xdi].DeltaX
    fmul st(0), st(0)
    fstp r8DX2
    fld [xdi].DeltaY
    fmul st(0), st(0)
    fst r8DY2
    fadd r8DX2
    fst r8Len2                                          ;length^2
    fldz
    fcomip st(0), st(1)
    fstp st(0)
    .if !ZERO?
      fld PXC_r8One
      fdiv r8Len2
      fstp [xdi].InvLen2
      fld r8DY2
      fldz
      fcomip st(0), st(1)
      fstp st(0)
      .if !ZERO?
        fld [xdi].DeltaX
        fdiv [xdi].DeltaY
        fstp [xdi].Slope
        fld r8Len2
        fdiv r8DY2
        fsqrt                                           ;length/|DeltaY|
        fmul [xsi].Radius
        fstp [xdi].HalfRow
      .endif
    .endif

    mov eax, [xsi].dStep
    add xbx, xax
    add xdi, sizeof(PXC_SEGMENT)
    dec dSeg
  .until ZERO?
  assume xdi:nothing

  ;Rows to draw. The visible area is never negative, so the conversion can't overflow
  fild [xsi].Vis.left
  fstp [xsi].Left
  mov eax, [xsi].Vis.right
  dec eax
  mov dSeg, eax
  fild dSeg
  fstp [xsi].Right

  mov dResult, FALSE
  mov eax, [xsi].Vis.bottom
  dec eax
  mov dSeg, eax
  fild dSeg
  PXC_FpuMin [xsi].YMax                                 ;Last row
  fild [xsi].Vis.top
  PXC_FpuMax [xsi].YMin                                 ;First row, last row
  fcomi st(0), st(1)
  .if CARRY? || ZERO?
    PXC_FpuTrunc ecx, dSeg
    mov [xsi].sdFirst, ecx
    PXC_FpuTrunc ecx, dSeg
    mov [xsi].sdLast, ecx
    mov dResult, TRUE
  .else
    fstp st(0)
    fstp st(0)
  .endif
  assume xsi:nothing
  PXC_FpuClose
  mov eax, dResult
  ret
Pxc_SCL_LineInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SCL_LineRow
; Purpose:    Calculate the coverage of the pixels of a row.
; Arguments:  Arg1: -> PXC_LINE.
;             Arg2: Row.
; Return:     Nothing. The touched pixels are sdMin..sdMax.

align ALIGN_CODE
Pxc_SCL_LineRow proc uses xbx xdi xsi pLine:POINTER, sdRow:SDWORD
  local wOldCW:WORD, wNewCW:WORD, dSeg:DWORD, sdX:SDWORD, sdEnd:SDWORD, sdTemp:SDWORD
  local r8PY:REAL8, r8PYDY:REAL8, r8Begin:REAL8

  PXC_FpuOpen
  mov xsi, pLine
  assume xsi:ptr PXC_LINE
  mov xbx, [xsi].pSegments
  assume xbx:ptr PXC_SEGMENT
  m2m dSeg, [xsi].dSegs, eax
@@NextSegment:
  fild sdRow
  fld [xbx].YMin
  fcomip st(0), st(1)
  ja @@SkipRow
  fld [xbx].YMax
  fcomip st(0), st(1)
  jb @@SkipRow
  fsub [xbx].Y0
  fst r8PY

  ;Pixels of this row that the segment can touch
  fmul [xbx].Slope
  fadd [xbx].X0
  fld st(0)
  fsub [xbx].HalfRow
  PXC_FpuMax [xbx].XMin
  PXC_FpuMax [xsi].Left
  fstp r8Begin
  fadd [xbx].HalfRow
  PXC_FpuMin [xbx].XMax
  PXC_FpuMin [xsi].Right
  fld r8Begin
  fcomi st(0), st(1)
  ja @@SkipPixels
  fist sdX                                              ;First pixel, rounded up
  fild sdX
  fcomip st(0), st(1)
  .if CARRY?
    inc sdX
  .endif
  fstp st(0)
  PXC_FpuTrunc edx, sdTemp                              ;Last pixel
  mov sdEnd, edx
  mov ecx, sdX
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
  fld r8PY
  fmul [xbx].DeltaY
  fstp r8PYDY

@@NextPixel:
  fild sdX
  fsub [xbx].X0                                         ;px
  fld st(0)                                             ;t = (p*Delta)/length^2, limited to 0..1
  fmul [xbx].DeltaX
  fadd r8PYDY
  fmul [xbx].InvLen2
  PXC_FpuMax PXC_r8Zero
  PXC_FpuMin PXC_r8One
  fld st(0)                                             ;Distance to the nearest point
  fmul [xbx].DeltaX
  fsubp st(2), st(0)
  fmul [xbx].DeltaY
  fsubr r8PY
  fmul st(0), st(0)
  fxch st(1)
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fsubr [xsi].Radius
  fldz
  fcomip st(0), st(1)
  .if CARRY?                                            ;Coverage > 0
    PXC_FpuMin PXC_r8One
    fmul [xsi].Scale
    fadd PXC_r8Half
    PXC_FpuTrunc eax, sdTemp
    .if al > BYTE ptr [xdi]
      mov BYTE ptr [xdi], al
    .endif
  .else
    fstp st(0)
  .endif
  inc xdi
  inc sdX
  mov eax, sdX
  cmp eax, sdEnd
  jle @@NextPixel
  jmp @@SegmentDone

@@SkipPixels:
  fstp st(0)
@@SkipRow:
  fstp st(0)
@@SegmentDone:
  add xbx, sizeof(PXC_SEGMENT)
  dec dSeg
  jnz @@NextSegment
  assume xbx:nothing
  assume xsi:nothing
  PXC_FpuClose
  ret
Pxc_SCL_LineRow endp

; --------------------------------------------------------------------------------------------------
; Procedures: Pxc_SCL_SampleNear, Pxc_SCL_SampleLin, Pxc_SCL_SampleLinA
; Purpose:    Read pixels of a transformed source: nearest pixel, mix of 4 pixels, mix of 4 pixels
;             that are multiplied with their alpha values before.
; Arguments:  Arg1: -> Pixels, receives the result.
;             Arg2: -> PXC_SAMPLER.
;             Arg3: Pixel count (> 0).
; Return:     Nothing.
; Note:       All positions are inside of the source. The parts are 0..255/256 pixels, the weights
;             0..255 with a sum of 255.

align ALIGN_CODE
Pxc_SCL_SampleNear proc uses xbx xdi xsi pDst:POINTER, pSmp:POINTER, dCount:DWORD
  local dLeft:DWORD

  mov xbx, pSmp
  assume xbx:ptr PXC_SAMPLER
  m2m dLeft, dCount, eax
  mov xcx, pDst
  mov esi, [xbx].sdU
  mov edi, [xbx].sdV
  .if [xbx].sdStepV == 0                                ;All pixels are in one row
    shr edi, 16
    imul edi, [xbx].dPitch
    shl xdi, PXC_LOG2_PIXEL
    add xdi, [xbx].pPixels
    mov ebx, [xbx].sdStepU
    align 16
    .repeat
      mov eax, esi
      shr eax, 16
      mov eax, [xdi + 4*xax]
      add esi, ebx
      mov [xcx], eax
      add xcx, 4
      dec dLeft
    .until ZERO?
  .else
    align 16
    .repeat
      mov eax, edi
      shr eax, 16
      imul eax, [xbx].dPitch
      mov edx, esi
      shr edx, 16
      add eax, edx
      mov xdx, [xbx].pPixels
      add esi, [xbx].sdStepU
      add edi, [xbx].sdStepV
      mov eax, [xdx + 4*xax]
      mov [xcx], eax
      add xcx, 4
      dec dLeft
    .until ZERO?
  .endif
  assume xbx:nothing
  ret
Pxc_SCL_SampleNear endp

;Add 2 texels side by side. xsi -> left texel, edi = red and blue, ebx = alpha and green
PXC_SCL_AddTexels macro Premul:req, WeightL:req, WeightR:req, First:req
  mov eax, [xsi]
  PXC_SCL_Split Premul
  imul eax, WeightL
  imul edx, WeightL
  if First
    mov edi, eax
    mov ebx, edx
  else
    add edi, eax
    add ebx, edx
  endif
  mov eax, [xsi + 4]
  PXC_SCL_Split Premul
  imul eax, WeightR
  imul edx, WeightR
  add edi, eax
  add ebx, edx
endm

PXC_SCL_LinProc macro ProcName:req, Premul:req
  align ALIGN_CODE
  ProcName proc uses xbx xdi xsi pDst:POINTER, pSmp:POINTER, dCount:DWORD
    local sdU:SDWORD, sdV:SDWORD, sdStepU:SDWORD, sdStepV:SDWORD, dPitch:DWORD, pPixels:POINTER
    local dW00:DWORD, dW10:DWORD, dW01:DWORD, dW11:DWORD, xPitch:XWORD

    mov xbx, pSmp
    assume xbx:ptr PXC_SAMPLER
    m2m sdU, [xbx].sdU, eax
    m2m sdV, [xbx].sdV, eax
    m2m sdStepU, [xbx].sdStepU, eax
    m2m sdStepV, [xbx].sdStepV, eax
    m2m pPixels, [xbx].pPixels, xax
    mov eax, [xbx].dPitch
    mov dPitch, eax
    shl xax, PXC_LOG2_PIXEL
    mov xPitch, xax
    assume xbx:nothing
    align 16
    .repeat
      mov eax, sdV
      movzx edx, ah
      shr eax, 16
      imul eax, dPitch
      mov esi, sdU
      mov ecx, esi
      shr ecx, 8
      and ecx, 0FFh
      shr esi, 16
      add esi, eax
      shl xsi, PXC_LOG2_PIXEL
      add xsi, pPixels
      PXC_SCL_Weights
      PXC_SCL_AddTexels Premul, dW00, dW10, 1
      add xsi, xPitch
      PXC_SCL_AddTexels Premul, dW01, dW11, 0
      mov eax, edi
      mov edx, ebx
      PXC_SCL_Join
      mov xdi, pDst
      mov [xdi], eax
      add pDst, 4
      mov eax, sdStepU
      add sdU, eax
      mov eax, sdStepV
      add sdV, eax
      dec dCount
    .until ZERO?
    ret
  ProcName endp
endm

PXC_SCL_LinProc Pxc_SCL_SampleLin, 0
PXC_SCL_LinProc Pxc_SCL_SampleLinA, 1

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SCL_RadialRow
; Purpose:    Calculate the pixels of a radial gradient.
; Arguments:  Arg1: -> Pixels, receives the result.
;             Arg2: -> PXC_RADIAL.
;             Arg3: First column.
;             Arg4: Pixel count (> 0).
; Return:     Nothing.

align ALIGN_CODE
Pxc_SCL_RadialRow proc uses xbx xdi xsi pDst:POINTER, pRadial:POINTER, sdX:SDWORD, dCount:DWORD
  local wOldCW:WORD, wNewCW:WORD, dCover:DWORD, dIndex:DWORD

  PXC_FpuOpen24                                         ;Same results as REAL4 SIMD instructions
  mov xbx, pRadial
  assume xbx:ptr PXC_RADIAL
  mov xdi, pDst
  mov xsi, [xbx].pTable
  align 16
  .repeat
    fild sdX
    fsub [xbx].CenterX
    fmul st(0), st(0)
    fadd [xbx].PosY2
    fsqrt                                               ;Distance
    fld [xbx].Edge
    fsub st(0), st(1)
    fld1
    fcomip st(0), st(1)
    .if CARRY? || ZERO?                                 ;Completely covered
      fstp st(0)
      fmul [xbx].Scale
      fistp dIndex
      mov eax, dIndex
      .if eax > 255
        mov eax, 255
      .endif
      mov eax, [xsi + 4*xax]
    .else
      fldz
      fcomip st(0), st(1)
      .if !CARRY?                                       ;Outside
        fstp st(0)
        fstp st(0)
        xor eax, eax
      .else
        fmul PXC_r8255
        fistp dCover
        fmul [xbx].Scale
        fistp dIndex
        mov eax, dIndex
        .if eax > 255
          mov eax, 255
        .endif
        mov eax, [xsi + 4*xax]
        mov ecx, eax                                    ;Alpha*coverage
        shr ecx, 24
        imul ecx, dCover
        PXC_Scale255 ecx, edx
        shl ecx, 24
        and eax, PXC_MASK_RGB
        or eax, ecx
      .endif
    .endif
    mov [xdi], eax
    add xdi, 4
    inc sdX
    dec dCount
  .until ZERO?
  assume xbx:nothing
  PXC_FpuClose
  ret
Pxc_SCL_RadialRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Pxc_SCL_ArcRow
; Purpose:    Calculate the coverage of the pixels of an arc.
; Arguments:  Arg1: -> Coverage BYTEs, receives the result.
;             Arg2: -> PXC_ARC.
;             Arg3: First column.
;             Arg4: Pixel count (> 0).
; Return:     Nothing.

align ALIGN_CODE
Pxc_SCL_ArcRow proc uses xbx xdi pDst:POINTER, pArc:POINTER, sdX:SDWORD, dCount:DWORD
  local wOldCW:WORD, wNewCW:WORD, dCover:DWORD

  PXC_FpuOpen24                                         ;Same results as REAL4 SIMD instructions
  mov xbx, pArc
  assume xbx:ptr PXC_ARC
  mov xdi, pDst
  align 16
  .repeat
    fild sdX
    fsub [xbx].CenterX                                  ;x
    .if [xbx].dMode == PXC_ARC_FULL
      xor ecx, ecx
    .else
      xor ecx, ecx                                      ;Bit 0: behind the start, bit 1: before the end
      fld [xbx].DirSY
      fmul st(0), st(1)
      fsubr [xbx].CrossS
      fldz
      fcomip st(0), st(1)
      fstp st(0)
      .if CARRY? || ZERO?
        or ecx, 1
      .endif
      fld [xbx].DirEY
      fmul st(0), st(1)
      fsubr [xbx].CrossE
      fldz
      fcomip st(0), st(1)
      fstp st(0)
      .if !CARRY? && !ZERO?
        or ecx, 2
      .endif
      .if [xbx].dMode == PXC_ARC_AND
        xor ecx, 3                                      ;ecx = 0: the ring is visible
      .else
        .if ecx != 0
          xor ecx, ecx
        .else
          inc ecx
        .endif
      .endif
    .endif
    .if ecx == 0
      fmul st(0), st(0)
      fadd [xbx].PosY2
      fsqrt
      fsub [xbx].Radius
      fabs
    .else                                               ;Distance from the end points
      fld st(0)
      fsub [xbx].StartX
      fmul st(0), st(0)
      fadd [xbx].StartY2
      fxch st(1)
      fsub [xbx].EndX
      fmul st(0), st(0)
      fadd [xbx].EndY2
      fcomi st(0), st(1)
      .if CARRY?
        fstp st(1)
      .else
        fstp st(0)
      .endif
      fsqrt
    .endif
    fsubr [xbx].Limit
    xor eax, eax
    fldz
    fcomip st(0), st(1)
    .if CARRY?
      fld1
      fcomi st(0), st(1)
      .if CARRY?
        fstp st(1)
      .else
        fstp st(0)
      .endif
      fmul [xbx].Scale
      fistp dCover
      mov eax, dCover
    .else
      fstp st(0)
    .endif
    mov [xdi], al
    inc xdi
    inc sdX
    dec dCount
  .until ZERO?
  assume xbx:nothing
  PXC_FpuClose
  ret
Pxc_SCL_ArcRow endp

.const
align ALIGN_DATA
PXC_SCL_Kernel PXC_KERNEL {\
  offset Pxc_SCL_RowCopy, offset Pxc_SCL_RowBlend, offset Pxc_SCL_RowPremul, \
  offset Pxc_SCL_RowAdd, offset Pxc_SCL_RowSub, offset Pxc_SCL_RowTint, \
  offset Pxc_SCL_RowCover, offset Pxc_SCL_FillCopy, offset Pxc_SCL_FillMix, \
  offset Pxc_SCL_FillAdd, offset Pxc_SCL_FillSub, offset Pxc_SCL_FillAnd, \
  offset Pxc_SCL_FillOr, offset Pxc_SCL_FillXor, offset Pxc_SCL_BezierCount, \
  offset Pxc_SCL_BezierPoints, offset Pxc_SCL_LineInit, offset Pxc_SCL_LineRow, \
  offset Pxc_SCL_FillColor, offset Pxc_SCL_RowBlend, offset Pxc_SCL_RowBlend, \
  offset Pxc_SCL_RowBlend, offset Pxc_SCL_RowPremul, offset Pxc_SCL_RowAdd, \
  offset Pxc_SCL_RowSub, offset Pxc_SCL_SampleNear, offset Pxc_SCL_SampleLin, \
  offset Pxc_SCL_SampleLinA, offset Pxc_SCL_RadialRow, offset Pxc_SCL_ArcRow }

.code

endif


; ==================================================================================================
;    Object
; ==================================================================================================

PXC_THIS      textequ <PixelCanvas_SCL>
PXC_ANCESTOR  textequ <Pixelmap_SCL>

PXC_GetKernel macro Reg:req
  lea Reg, PXC_SCL_Kernel
endm

%include &ObjPath&PixelCanvas_Common.inc
