; ==================================================================================================
; Title:      ChartHeatSeries_SIMD.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    SSE2 and AVX code of ChartHeatSeries_SSE2 and ChartHeatSeries_AVX.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Bitness independent code. Only xmm0-xmm5 (ymm0-ymm5) are used, they are volatile.
;             The AVX code needs only AVX, not AVX2.
;
;             Method: the rows of a pixel line are added first, 4 or 8 columns at once, then the
;             columns of each pixel. The minimum of the color scale is subtracted before adding. In
;             this way REAL4 is precise enough, even if the values are large and differ little.
;             Lines with empty cells (NaN) are detected at the end, because each sum with a NaN is a
;             NaN. They are calculated again with counted cells.
;             The colors are the same as those of ChartHeatSeries_SCL, except for rare rounding
;             differences of 1 step of the 256 colors.
; ==================================================================================================


HEAT_PIXEL struct                                       ;Columns of a pixel
  dStart          DWORD     ?                           ;First column, counted from the first visible one
  dNumber         DWORD     ?                           ;Number of columns, at least 1
  dBlocks         DWORD     ?                           ;Number of columns / 8
  dUnused         DWORD     ?
  pMask           POINTER   ?                           ;-> Mask of the remaining columns or NULL
HEAT_PIXEL ends

HEAT_LINE struct                                        ;Data of the SIMD procedures
  pSums           POINTER   ?                           ;Sum of the rows for each visible column
  pCounts         POINTER   ?                           ;Number of cells with data for each visible column
  pLine           POINTER   ?                           ;Sum for each pixel
  pScales         POINTER   ?                           ;1/Number of columns for each pixel
  pLineScales     POINTER   ?                           ;1/Number of cells with data for each pixel
  pPixelInfo      POINTER   ?                           ;-> HEAT_PIXEL for each pixel
  pColors         POINTER   ?                           ;256 colors + color of the cells without value
  dColCount       DWORD     ?                           ;Number of visible columns
  dPixels         DWORD     ?                           ;Number of pixels of a line
  r4Min           REAL4     ?
  r4Factor        REAL4     ?
HEAT_LINE ends

.const
align 16
r4HeatOnes        REAL4     8 dup(1.0)
r4HeatMax         REAL4     8 dup(255.0)
dHeatNoData       DWORD     8 dup(256)                  ;Index of the color of the cells without value
dHeatInfPos       DWORD     8 dup(07F800000h)
dHeatInfNeg       DWORD     8 dup(0FF800000h)
dHeatMasks        DWORD     8 dup(-1), 8 dup(0)
.code

; --------------------------------------------------------------------------------------------------
; Macros:     HtLoad, HtStore, HtReg, HtMem, HtCopy, HtFill
; Purpose:    One instruction with xmm registers for SSE2 or with ymm registers for AVX.
;             Memory operands of HtMem must be aligned to 16 bytes.

HtLoad macro Isa:req, Dst:req, Src:req
  ifidn <Isa>, <AVX>
    vmovups ymm&Dst, YMMWORD ptr [Src]
  else
    movups xmm&Dst, OWORD ptr [Src]
  endif
endm

HtStore macro Isa:req, Dst:req, Src:req
  ifidn <Isa>, <AVX>
    vmovups YMMWORD ptr [Dst], ymm&Src
  else
    movups OWORD ptr [Dst], xmm&Src
  endif
endm

HtReg macro Isa:req, Op:req, Dst:req, Src:req
  ifidn <Isa>, <AVX>
    v&Op ymm&Dst, ymm&Dst, ymm&Src
  else
    Op xmm&Dst, xmm&Src
  endif
endm

HtMem macro Isa:req, Op:req, Dst:req, Src:req
  ifidn <Isa>, <AVX>
    v&Op ymm&Dst, ymm&Dst, YMMWORD ptr Src
  else
    Op xmm&Dst, OWORD ptr Src
  endif
endm

HtCopy macro Isa:req, Dst:req, Src:req
  ifidn <Isa>, <AVX>
    vmovaps ymm&Dst, ymm&Src
  else
    movaps xmm&Dst, xmm&Src
  endif
endm

HtFill macro Isa:req, Dst:req, Src:req                  ;;All lanes = REAL4 value
  ifidn <Isa>, <AVX>
    vbroadcastss ymm&Dst, Src
  else
    movss xmm&Dst, Src
    shufps xmm&Dst, xmm&Dst, 0
  endif
endm

HtOrdered macro Isa:req, Dst:req, Src:req               ;;Mask of the lanes that are not NaN
  ifidn <Isa>, <AVX>
    vcmpps ymm&Dst, ymm&Src, ymm&Src, 7
  else
    movaps xmm&Dst, xmm&Src
    cmpps xmm&Dst, xmm&Src, 7
  endif
endm

;Load the last 1 to 3 (SSE2: only one of them) or 1 to 7 values. The other lanes are zero. ecx = number
HtLoadRest macro Isa:req, Dst:req, Aux:req, Src:req
  ifidn <Isa>, <AVX>
    lea xax, dHeatMasks
    shl ecx, 2
    sub xax, xcx
    vmovups ymm&Aux, YMMWORD ptr [xax + 32]
    vmaskmovps ymm&Dst, ymm&Aux, YMMWORD ptr [Src]
  else
    movss xmm&Dst, REAL4 ptr [Src]
  endif
endm

ChartHeatSimd macro Isa:req, Lanes:req

; --------------------------------------------------------------------------------------------------
; Procedure:  Heat_SSE2_AddRow, Heat_AVX_AddRow
; Purpose:    Add the visible values of a row to the sums. All of them must be valid.
; Arguments:  Arg1: -> HEAT_LINE.
;             Arg2: -> First visible value of the row.
;             Arg3: FALSE = first row, the previous sums are ignored.
; Return:     Nothing.

align ALIGN_CODE
Heat_&Isa&_AddRow proc uses xbx xdi xsi pData:POINTER, pRow:POINTER, dAdd:DWORD
  mov edx, dAdd
  mov xsi, pRow
  mov xbx, pData
  mov xdi, [xbx].HEAT_LINE.pSums
  mov ecx, [xbx].HEAT_LINE.dColCount
  HtFill Isa, 5, [xbx].HEAT_LINE.r4Min
  .while ecx >= Lanes
    HtLoad Isa, 0, xsi
    HtReg Isa, subps, 0, 5
    .if edx != FALSE
      HtMem Isa, addps, 0, [xdi]
    .endif
    HtStore Isa, xdi, 0
    add xsi, 4*Lanes
    add xdi, 4*Lanes
    sub ecx, Lanes
  .endw
  ifidn <Isa>, <AVX>
    .if ecx != 0
      HtLoadRest Isa, 0, 1, xsi
      vsubps ymm0, ymm0, ymm5
      .if edx != FALSE
        vaddps ymm0, ymm0, YMMWORD ptr [xdi]
      .endif
      vmovups YMMWORD ptr [xdi], ymm0                   ;;There is place behind the last sum
    .endif
    vzeroupper
  else
    .while ecx != 0
      movss xmm0, REAL4 ptr [xsi]
      subss xmm0, xmm5
      .if edx != FALSE
        addss xmm0, REAL4 ptr [xdi]
      .endif
      movss REAL4 ptr [xdi], xmm0
      add xsi, 4
      add xdi, 4
      dec ecx
    .endw
  endif
  ret
Heat_&Isa&_AddRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Heat_SSE2_AddRowCounted, Heat_AVX_AddRowCounted
; Purpose:    Add the visible values of a row to the sums and count them. NaN values are left out.
; Arguments:  See Heat_xxx_AddRow.
; Return:     eax = TRUE if all values are valid.

align ALIGN_CODE
Heat_&Isa&_AddRowCounted proc uses xbx xdi xsi pData:POINTER, pRow:POINTER, dAdd:DWORD
  mov edx, dAdd
  mov xsi, pRow
  mov xbx, pData
  mov xdi, [xbx].HEAT_LINE.pSums
  mov ecx, [xbx].HEAT_LINE.dColCount
  HtFill Isa, 5, [xbx].HEAT_LINE.r4Min
  mov xbx, [xbx].HEAT_LINE.pCounts
  HtLoad Isa, 4, r4HeatOnes
  HtOrdered Isa, 3, 4                                   ;;All bits set
  .while ecx != 0
    .if ecx >= Lanes
      HtLoad Isa, 0, xsi
    .else
      HtLoadRest Isa, 0, 1, xsi
      ifidn <Isa>, <AVX>
        mov ecx, Lanes                                  ;;This is the last step
      endif
    .endif
    HtOrdered Isa, 1, 0
    HtReg Isa, andps, 3, 1
    HtReg Isa, subps, 0, 5
    HtReg Isa, andps, 0, 1
    HtReg Isa, andps, 1, 4
    .if edx != FALSE
      HtLoad Isa, 2, xdi
      HtReg Isa, addps, 0, 2
      HtLoad Isa, 2, xbx
      HtReg Isa, addps, 1, 2
    .endif
    .if ecx >= Lanes
      HtStore Isa, xdi, 0
      HtStore Isa, xbx, 1
      add xsi, 4*Lanes
      add xdi, 4*Lanes
      add xbx, 4*Lanes
      sub ecx, Lanes
    .else
      movss REAL4 ptr [xdi], xmm0
      movss REAL4 ptr [xbx], xmm1
      add xsi, 4
      add xdi, 4
      add xbx, 4
      dec ecx
    .endif
  .endw
  ifidn <Isa>, <AVX>
    vmovmskps ecx, ymm3
    vzeroupper
  else
    movmskps ecx, xmm3
  endif
  xor eax, eax
  .if ecx == (1 shl Lanes) - 1
    inc eax
  .endif
  ret
Heat_&Isa&_AddRowCounted endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Heat_SSE2_AddColumns, Heat_AVX_AddColumns
; Purpose:    Add the columns of each pixel.
; Arguments:  Arg1: -> HEAT_LINE.
;             Arg2: -> Values of the visible columns.
;             Arg3: -> Destination, 1 value per pixel.
; Return:     Nothing.

align ALIGN_CODE
Heat_&Isa&_AddColumns proc uses xbx xdi xsi pData:POINTER, pSrc:POINTER, pDst:POINTER
  mov xdi, pDst
  mov xsi, pSrc
  mov xbx, pData
  mov xdx, [xbx].HEAT_LINE.pPixelInfo
  mov ebx, [xbx].HEAT_LINE.dPixels
  .repeat
    mov eax, [xdx].HEAT_PIXEL.dStart
    lea xax, [xsi + 4*xax]
    mov ecx, [xdx].HEAT_PIXEL.dNumber
    ifidn <Isa>, <AVX>
      .if ecx == 1
        vmovss xmm0, REAL4 ptr [xax]
      .else
        vxorps ymm0, ymm0, ymm0
        mov ecx, [xdx].HEAT_PIXEL.dBlocks
        .while ecx != 0
          vaddps ymm0, ymm0, YMMWORD ptr [xax]
          add xax, 32
          dec ecx
        .endw
        mov xcx, [xdx].HEAT_PIXEL.pMask
        .if xcx != NULL
          vmovups ymm1, YMMWORD ptr [xcx]
          vmaskmovps ymm1, ymm1, YMMWORD ptr [xax]
          vaddps ymm0, ymm0, ymm1
        .endif
        vextractf128 xmm1, ymm0, 1
        vaddps xmm0, xmm0, xmm1
        vmovhlps xmm1, xmm0, xmm0
        vaddps xmm0, xmm0, xmm1
        vshufps xmm1, xmm0, xmm0, 1
        vaddss xmm0, xmm0, xmm1
      .endif
      vmovss REAL4 ptr [xdi], xmm0
    else
      .if ecx >= 4
        movups xmm0, OWORD ptr [xax]
        add xax, 16
        sub ecx, 4
        .while ecx >= 4
          movups xmm1, OWORD ptr [xax]
          addps xmm0, xmm1
          add xax, 16
          sub ecx, 4
        .endw
        movhlps xmm1, xmm0
        addps xmm0, xmm1
        movaps xmm1, xmm0
        shufps xmm1, xmm1, 1
        addss xmm0, xmm1
      .else
        movss xmm0, REAL4 ptr [xax]
        add xax, 4
        dec ecx
      .endif
      .while ecx != 0
        addss xmm0, REAL4 ptr [xax]
        add xax, 4
        dec ecx
      .endw
      movss REAL4 ptr [xdi], xmm0
    endif
    add xdi, 4
    add xdx, sizeof(HEAT_PIXEL)
    dec ebx
  .until ZERO?
  ifidn <Isa>, <AVX>
    vzeroupper
  endif
  ret
Heat_&Isa&_AddColumns endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Heat_SSE2_Invert, Heat_AVX_Invert
; Purpose:    Replace the numbers of cells with data (pLineScales) by 1/Number.
; Arguments:  Arg1: -> HEAT_LINE.
; Return:     Nothing.

align ALIGN_CODE
Heat_&Isa&_Invert proc uses xbx pData:POINTER
  mov xbx, pData
  mov xdx, [xbx].HEAT_LINE.pLineScales
  mov ecx, [xbx].HEAT_LINE.dPixels
  HtLoad Isa, 1, r4HeatOnes
  .repeat
    HtCopy Isa, 0, 1
    HtMem Isa, divps, 0, [xdx]
    HtStore Isa, xdx, 0
    add xdx, 4*Lanes
    sub ecx, Lanes
  .until SDWORD ptr ecx <= 0
  ifidn <Isa>, <AVX>
    vzeroupper
  endif
  ret
Heat_&Isa&_Invert endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Heat_SSE2_SetColors, Heat_AVX_SetColors
; Purpose:    Set the pixels of a line: Index = Sum*Scale*Factor, limited to 0..255.
; Arguments:  Arg1: -> HEAT_LINE.
;             Arg2: -> Pixels.
;             Arg3: -> Scale for each pixel.
; Return:     eax = Zero if all sums are valid. The others get the color of the cells without value.

align ALIGN_CODE
Heat_&Isa&_SetColors proc uses xbx xdi xsi pData:POINTER, pDst:POINTER, pFactors:POINTER
  local dIndices[8]:DWORD, dCount:DWORD

  mov xdi, pDst
  mov xdx, pFactors
  mov xbx, pData
  mov xsi, [xbx].HEAT_LINE.pLine
  m2m dCount, [xbx].HEAT_LINE.dPixels, eax
  HtFill Isa, 4, [xbx].HEAT_LINE.r4Factor
  mov xbx, [xbx].HEAT_LINE.pColors
  HtLoad Isa, 5, r4HeatMax
  HtReg Isa, xorps, 3, 3                                ;;Collects the NaNs
  .repeat
    HtLoad Isa, 0, xsi
    HtMem Isa, mulps, 0, [xdx]
    HtReg Isa, mulps, 0, 4
    ifidn <Isa>, <AVX>
      vcmpps ymm1, ymm0, ymm0, 3                        ;;Unordered
    else
      movaps xmm1, xmm0
      cmpps xmm1, xmm0, 3
    endif
    HtReg Isa, orps, 3, 1
    HtReg Isa, xorps, 2, 2
    HtReg Isa, maxps, 0, 2                              ;;NaN => 0
    HtReg Isa, minps, 0, 5
    ifidn <Isa>, <AVX>
      vcvtps2dq ymm0, ymm0
    else
      cvtps2dq xmm0, xmm0
    endif
    HtMem Isa, andps, 1, dHeatNoData
    HtReg Isa, orps, 0, 1
    HtStore Isa, dIndices, 0
    .if dCount >= Lanes
      Offs = 0
      repeat Lanes
        mov eax, dIndices[Offs]
        mov eax, [xbx + 4*xax]
        mov [xdi + Offs], eax
        Offs = Offs + 4
      endm
      add xsi, 4*Lanes
      add xdx, 4*Lanes
      add xdi, 4*Lanes
      sub dCount, Lanes
    .else
      lea xsi, dIndices
      .while dCount != 0
        mov eax, [xsi]
        mov eax, [xbx + 4*xax]
        mov [xdi], eax
        add xsi, 4
        add xdi, 4
        dec dCount
      .endw
    .endif
  .until dCount == 0
  ifidn <Isa>, <AVX>
    vmovmskps eax, ymm3
    vzeroupper
  else
    movmskps eax, xmm3
  endif
  ret
Heat_&Isa&_SetColors endp

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SSE2.BuildImage, ChartHeatSeries_AVX.BuildImage
; Purpose:    Calculate the pixels of the image, see ChartHeatSeries_SCL.BuildImage.
; Arguments:  Arg1: -> CHT_HEAT_IMAGE.
; Return:     Nothing.

Method ChartHeatSeries_&Isa&.BuildImage, uses xbx xdi xsi, pImage:POINTER
  local Line:HEAT_LINE, pMemory:POINTER, pPixels:POINTER, pRow:POINTER, xRowSize:XWORD, r4Scale:REAL4
  local dRowFrom:DWORD, dRowTo:DWORD, dPrevFrom:DWORD, dPrevTo:DWORD, dPosY:DWORD, dRowCount:DWORD
  local dCounted:DWORD, dValid:DWORD, dFirstCol:DWORD, dColBytes:DWORD, dPixBytes:DWORD, dSize:DWORD
  local pMaskEnd:POINTER

  SetObject xsi
  mov xbx, pImage

  ;The factor must be a normal REAL4 number
  fld [xbx].CHT_HEAT_IMAGE.r8Factor
  fstp r4Scale
  mov eax, DWORD ptr r4Scale
  and eax, 7F800000h
  .if eax == 0 || eax == 7F800000h
    ACall xsi.BuildImage, pImage
    ExitMethod
  .endif

  ;Visible columns
  m2m Line.dPixels, [xbx].CHT_HEAT_IMAGE.dImageW, ecx
  mov xdx, [xbx].CHT_HEAT_IMAGE.pColIndices
  m2m dFirstCol, DWORD ptr [xdx], eax
  mov eax, [xdx + 4*xcx - 4]
  inc eax
  .if eax < [xdx + 4*xcx]
    mov eax, [xdx + 4*xcx]
  .endif
  sub eax, dFirstCol
  mov Line.dColCount, eax

  ;Get the buffers. All of them are aligned to 32 bytes and have place for 8 more values
  lea eax, [4*eax + 4*8 + 31]
  and eax, -32
  mov dColBytes, eax
  lea eax, [4*xcx + 4*8 + 31]
  and eax, -32
  mov dPixBytes, eax
  imul ecx, ecx, sizeof(HEAT_PIXEL)
  lea eax, [eax + 2*eax]                                ;;3 buffers with 1 value per pixel
  add eax, ecx
  add eax, dColBytes
  add eax, dColBytes
  add eax, 4*257 + 32
  mov dSize, eax
  MemAlloc dSize
  mov pMemory, xax
  .if xax == NULL
    ACall xsi.BuildImage, pImage
    ExitMethod
  .endif
  invoke MemZero, pMemory, dSize
  mov xax, pMemory
  add xax, 31
  and xax, -32
  mov ecx, dColBytes
  mov edx, dPixBytes
  mov Line.pSums, xax
  add xax, xcx
  mov Line.pCounts, xax
  add xax, xcx
  mov Line.pLine, xax
  add xax, xdx
  mov Line.pScales, xax
  add xax, xdx
  mov Line.pLineScales, xax
  add xax, xdx
  mov Line.pColors, xax
  add xax, 4*257
  mov Line.pPixelInfo, xax

  invoke MemClone, Line.pColors, addr [xsi].dColorTable, 4*256
  mov xcx, Line.pColors
  m2m DWORD ptr [xcx + 4*256], [xbx].CHT_HEAT_IMAGE.NoDataColor, eax
  m2m Line.r4Min, [xsi].ScaleZ.fScaleMin, eax

  ;Columns of each pixel
  lea xax, dHeatMasks + 32
  mov pMaskEnd, xax
  mov xdi, Line.pPixelInfo
  mov xdx, [xbx].CHT_HEAT_IMAGE.pColIndices
  mov xcx, Line.pScales
  xor ebx, ebx
  .while ebx < Line.dPixels
    mov eax, [xdx + 4*xbx]
    sub eax, dFirstCol
    mov [xdi].HEAT_PIXEL.dStart, eax
    mov eax, [xdx + 4*xbx + 4]
    sub eax, [xdx + 4*xbx]
    .if (SDWORD ptr eax < 1) || ([xsi].dFlags & CHT_SERIES_NO_DECIMATION)
      mov eax, 1
    .endif
    mov [xdi].HEAT_PIXEL.dNumber, eax
    fld1
    fidiv [xdi].HEAT_PIXEL.dNumber
    fstp REAL4 ptr [xcx + 4*xbx]
    mov dSize, eax
    shr eax, 3
    mov [xdi].HEAT_PIXEL.dBlocks, eax
    mov eax, dSize
    and eax, 7
    .if !ZERO?
      shl eax, 2
      neg xax
      add xax, pMaskEnd
    .endif
    mov [xdi].HEAT_PIXEL.pMask, xax
    add xdi, sizeof(HEAT_PIXEL)
    inc ebx
  .endw

  mov eax, [xsi].dCols
  shl xax, 2
  mov xRowSize, xax
  mov xbx, pImage
  mov xdi, [xbx].CHT_HEAT_IMAGE.pPixels
  mov dPrevFrom, -1
  mov dPrevTo, -1
  mov dCounted, FALSE
  m2z dPosY
  mov eax, dPosY
  .while eax < [xbx].CHT_HEAT_IMAGE.dImageH
    ;Rows covered by this pixel line
    mov xcx, [xbx].CHT_HEAT_IMAGE.pRowIndices
    mov edx, [xcx + 4*xax]
    mov dRowTo, edx
    mov eax, [xcx + 4*xax + 4]
    inc eax
    .if (SDWORD ptr eax > edx) || ([xsi].dFlags & CHT_SERIES_NO_DECIMATION)
      mov eax, edx
    .endif
    mov dRowFrom, eax

    mov ecx, Line.dPixels
    lea xcx, [4*xcx]
    .if (eax == dPrevFrom) && (edx == dPrevTo)
      mov xdx, xdi
      sub xdx, xcx
      mov dSize, ecx
      mov pPixels, xdx
      invoke MemClone, xdi, pPixels, dSize              ;;Same cells as the line above
    .else
      mov dPrevFrom, eax
      mov dPrevTo, edx
      sub edx, eax
      inc edx
      mov dRowCount, edx
      mov ecx, eax
      mov xax, xRowSize
      mul xcx
      add xax, [xsi].pValues
      mov ecx, dFirstCol
      lea xax, [xax + 4*xcx]
      mov pRow, xax

      .if dCounted == FALSE
        fld [xbx].CHT_HEAT_IMAGE.r8Factor
        fidiv dRowCount
        fstp Line.r4Factor
        m2m pPixels, pRow, xax
        xor ebx, ebx
        .while ebx < dRowCount
          invoke Heat_&Isa&_AddRow, addr Line, pPixels, ebx
          mov xax, xRowSize
          add pPixels, xax
          inc ebx
        .endw
        invoke Heat_&Isa&_AddColumns, addr Line, Line.pSums, Line.pLine
        invoke Heat_&Isa&_SetColors, addr Line, xdi, Line.pScales
        .if eax != 0
          mov dCounted, TRUE
        .endif
        mov xbx, pImage
      .endif

      .if dCounted != FALSE
        fld [xbx].CHT_HEAT_IMAGE.r8Factor
        fstp Line.r4Factor
        m2m pPixels, pRow, xax
        mov dValid, TRUE
        xor ebx, ebx
        .while ebx < dRowCount
          invoke Heat_&Isa&_AddRowCounted, addr Line, pPixels, ebx
          and dValid, eax
          mov xax, xRowSize
          add pPixels, xax
          inc ebx
        .endw
        invoke Heat_&Isa&_AddColumns, addr Line, Line.pSums, Line.pLine
        invoke Heat_&Isa&_AddColumns, addr Line, Line.pCounts, Line.pLineScales
        invoke Heat_&Isa&_Invert, addr Line
        invoke Heat_&Isa&_SetColors, addr Line, xdi, Line.pLineScales
        .if dValid != FALSE
          mov dCounted, FALSE                           ;;The next line has probably no empty cells
        .endif
        mov xbx, pImage
      .endif
    .endif

    mov ecx, Line.dPixels
    lea xdi, [xdi + 4*xcx]
    inc dPosY
    mov eax, dPosY
  .endw
  MemFree pMemory
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatSeries_SSE2.FindRange, ChartHeatSeries_AVX.FindRange
; Purpose:    Find the min and max values, see ChartHeatSeries_SCL.FindRange.
; Arguments:  None.
; Return:     eax = TRUE if there is at least one finite value.

Method ChartHeatSeries_&Isa&.FindRange, uses xbx xsi
  SetObject xsi
  mov eax, [xsi].dCols
  mov ecx, [xsi].dRows
  mul xcx                                               ;;xax = number of values
  mov xbx, [xsi].pValues
  HtLoad Isa, 4, dHeatInfPos                            ;;Min
  HtLoad Isa, 5, dHeatInfNeg                            ;;Max
  .while xax >= Lanes
    HtLoad Isa, 0, xbx
    HtCopy Isa, 1, 0
    HtReg Isa, subps, 1, 0                              ;;0 or NaN if the value is not finite
    HtReg Isa, addps, 0, 1
    ifidn <Isa>, <AVX>
      vminps ymm4, ymm0, ymm4                           ;;The second operand is the result for NaN
      vmaxps ymm5, ymm0, ymm5
    else
      movaps xmm1, xmm0
      minps xmm0, xmm4
      movaps xmm4, xmm0
      maxps xmm1, xmm5
      movaps xmm5, xmm1
    endif
    add xbx, 4*Lanes
    sub xax, Lanes
  .endw
  ifidn <Isa>, <AVX>
    vextractf128 xmm0, ymm4, 1
    vminps xmm4, xmm4, xmm0
    vextractf128 xmm0, ymm5, 1
    vmaxps xmm5, xmm5, xmm0
    vzeroupper
  endif
  movhlps xmm0, xmm4
  minps xmm4, xmm0
  movaps xmm0, xmm4
  shufps xmm0, xmm0, 1
  minss xmm4, xmm0
  movhlps xmm0, xmm5
  maxps xmm5, xmm0
  movaps xmm0, xmm5
  shufps xmm0, xmm0, 1
  maxss xmm5, xmm0
  .while xax != 0
    movss xmm0, REAL4 ptr [xbx]
    movaps xmm1, xmm0
    subss xmm1, xmm0
    addss xmm0, xmm1
    movaps xmm1, xmm0
    minss xmm0, xmm4
    movaps xmm4, xmm0
    maxss xmm1, xmm5
    movaps xmm5, xmm1
    add xbx, 4
    dec xax
  .endw
  movss [xsi].ScaleZ.fDataMin, xmm4
  movss [xsi].ScaleZ.fDataMax, xmm5
  xor eax, eax
  .if DWORD ptr [xsi].ScaleZ.fDataMin != 7F800000h
    inc eax
  .endif
MethodEnd

endm

ChartHeatSimd SSE2, 4
ChartHeatSimd AVX, 8
