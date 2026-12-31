; ==================================================================================================
; Title:      ChartKernel.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Calculation kernels of the chart objects: scalar (FPU), SSE2 and AVX code.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;
;             All data loops of the chart series are here. There are 3 versions of each procedure,
;             collected in the tables ChtKernel_SCL, ChtKernel_SSE2 and ChtKernel_AVX. By default,
;             the best version for the CPU of the PC is selected the first time a chart needs it.
;             ChtSetKernel selects another one. All versions produce the same results.
;             The coordinates are calculated with REAL8 precision.
;             The AVX table contains some SSE2 procedures, where 256 bit registers have no
;             advantage or would require AVX2.
;             The SSE2 and AVX code needs CHT_FLOAT = REAL4, otherwise the scalar code is used.
; ==================================================================================================


CHT_SIZE_POINT    equ   2*sizeof(CHT_FLOAT)
CHT_MM_BLOCK      equ   128                             ;Points per block of MinMaxY

CHT_DATA segment align(32) readonly 'CONST'
align 32
Cht_Inf         DWORD   8 dup(07F800000h)
Cht_NegInf      DWORD   8 dup(0FF800000h)
Cht_AllBits     DWORD   8 dup(-1)
Cht_PixMax      REAL8   4 dup(4194304.0)                ;Same values as cChtDecPixMax/Min
Cht_PixMin      REAL8   4 dup(-4194304.0)
Cht_NegY        DWORD   0, -1, 0, -1                    ;Changes the sign of the y values
Cht_BorderCode  BYTE    16 dup(1)
Cht_FillCode    BYTE    16 dup(2)
align 32
Cht_PhiMax      REAL8   4 dup(1.0e9)                    ;Limits of the angles in radians
Cht_PhiMin      REAL8   4 dup(-1.0e9)
Cht_2DivPi      REAL8   4 dup(0.63661977236758134308)
Cht_PiDiv2_1    REAL8   4 dup(1.5707963267341256)       ;Pi/2 in 2 parts, the first one has 33 bits
Cht_PiDiv2_2    REAL8   4 dup(6.077100506506192e-11)
Cht_S1          REAL8   4 dup(-1.66666666666666324348e-1)
Cht_S2          REAL8   4 dup(8.33333333332248946124e-3)
Cht_S3          REAL8   4 dup(-1.98412698298579493134e-4)
Cht_S4          REAL8   4 dup(2.75573137070700676789e-6)
Cht_S5          REAL8   4 dup(-2.50507602534068634195e-8)
Cht_C1          REAL8   4 dup(4.16666666666666019037e-2)
Cht_C2          REAL8   4 dup(-1.38888888888741095749e-3)
Cht_C3          REAL8   4 dup(2.48015872894767294178e-5)
Cht_C4          REAL8   4 dup(-2.75573143513906633035e-7)
Cht_C5          REAL8   4 dup(2.08757232129817482790e-9)
Cht_Half        REAL8   4 dup(0.5)
Cht_One         REAL8   4 dup(1.0)
CHT_DATA ends

.code

; ==================================================================================================
;    Scalar code
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtSummary_xxx
; Purpose:    Get the smallest and biggest y value of each block of CHT_SUM_POINTS points and check
;             if the x values are ascending. NaNs are ignored, but NaNs in x are not ascending.
; Arguments:  Arg1: -> Points.
;             Arg2: Number of points.
;             Arg3: -> CHT_RANGEs, one per block. The last block can be shorter.
; Return:     eax = TRUE if the x values are ascending, otherwise FALSE.

ChtSummary_SCL proc uses xbx xdi xsi pPoints:POINTER, dCount:DWORD, pSummary:POINTER
  local dSorted:DWORD, dBlock:DWORD

  mov dSorted, TRUE
  mov xsi, pPoints
  mov xdi, pSummary
  mov ebx, dCount
  .if ebx != 0
    fld CHT_FLOAT ptr [xsi]                             ;Previous X
    .while ebx != 0
      mov ecx, CHT_SUM_POINTS
      .if ecx > ebx
        mov ecx, ebx
      .endif
      sub ebx, ecx
      fld REAL4 ptr Cht_Inf
      fld REAL4 ptr Cht_NegInf                          ;Max | Min | Prev
      .repeat
        fld CHT_FLOAT ptr [xsi]                         ;X | Max | Min | Prev
        fcomi st(0), st(3)
        .if CARRY?                                      ;Less than the previous one or NaN
          mov dSorted, FALSE
        .endif
        fstp st(3)                                      ;Max | Min | X
        fld CHT_FLOAT ptr [xsi + sizeof(CHT_FLOAT)]     ;Y | Max | Min | X
        fcomi st(0), st(1)
        .if !CARRY? && !ZERO?                           ;Y > Max
          fst st(1)
        .endif
        fcomi st(0), st(2)
        jp @F
        .if CARRY?                                      ;Y < Min
          fst st(2)
        .endif
      @@:
        fUnload
        add xsi, CHT_SIZE_POINT
        dec ecx
      .until ZERO?
      fstp [xdi].CHT_RANGE.fTop
      fstp [xdi].CHT_RANGE.fLow
      add xdi, sizeof(CHT_RANGE)
    .endw
    fUnload
  .endif
  mov eax, dSorted
  ret
ChtSummary_SCL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtMinMaxY_xxx, ChtMinMaxX_xxx
; Purpose:    Find the smallest and biggest y or x value. NaNs are ignored.
; Arguments:  Arg1: -> Points.
;             Arg2: Number of points.
;             Arg3: -> CHT_MINMAX. The indices are those of the first point with this value or -1 if
;                   there is no value.
; Return:     Nothing.

ChtMakeMinMax_SCL macro Name:req, Offs:req
Name proc uses xbx pPoints:POINTER, dCount:DWORD, pResult:POINTER
  mov xbx, pResult
  mov [xbx].CHT_MINMAX.dMinIndex, -1
  mov [xbx].CHT_MINMAX.dMaxIndex, -1
  mov xdx, pPoints
  xor ecx, ecx
  fld REAL4 ptr Cht_Inf
  fld REAL4 ptr Cht_NegInf                              ;;Max | Min
  .while ecx < dCount
    fld CHT_FLOAT ptr [xdx + Offs]                      ;;V | Max | Min
    fcomi st(0), st(1)
    .if !CARRY? && !ZERO?                               ;;V > Max
      fst st(1)
      mov [xbx].CHT_MINMAX.dMaxIndex, ecx
    .endif
    fcomi st(0), st(2)
    jp @F
    .if CARRY?                                          ;;V < Min
      fst st(2)
      mov [xbx].CHT_MINMAX.dMinIndex, ecx
    .endif
  @@:
    fUnload
    add xdx, CHT_SIZE_POINT
    inc ecx
  .endw
  fstp [xbx].CHT_MINMAX.fTop
  fstp [xbx].CHT_MINMAX.fLow
  ret
Name endp
endm

ChtMakeMinMax_SCL ChtMinMaxY_SCL, sizeof(CHT_FLOAT)
ChtMakeMinMax_SCL ChtMinMaxX_SCL, 0

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtMergeRanges_xxx
; Purpose:    Find the smallest fLow and the biggest fTop.
; Arguments:  Arg1: -> CHT_RANGEs.
;             Arg2: Number of CHT_RANGEs.
;             Arg3: -> CHT_MINMAX. The indices are those of the first CHT_RANGE with this value or
;                   -1 if there is no value.
; Return:     Nothing.

ChtMergeRanges_SCL proc uses xbx pRanges:POINTER, dCount:DWORD, pResult:POINTER
  mov xbx, pResult
  mov [xbx].CHT_MINMAX.dMinIndex, -1
  mov [xbx].CHT_MINMAX.dMaxIndex, -1
  mov xdx, pRanges
  xor ecx, ecx
  fld REAL4 ptr Cht_Inf
  fld REAL4 ptr Cht_NegInf                              ;Max | Min
  .while ecx < dCount
    fld [xdx].CHT_RANGE.fTop
    fcomi st(0), st(1)
    .if !CARRY? && !ZERO?
      fst st(1)
      mov [xbx].CHT_MINMAX.dMaxIndex, ecx
    .endif
    fUnload
    fld [xdx].CHT_RANGE.fLow
    fcomi st(0), st(2)
    .if CARRY?
      fst st(2)
      mov [xbx].CHT_MINMAX.dMinIndex, ecx
    .endif
    fUnload
    add xdx, sizeof(CHT_RANGE)
    inc ecx
  .endw
  fstp [xbx].CHT_MINMAX.fTop
  fstp [xbx].CHT_MINMAX.fLow
  ret
ChtMergeRanges_SCL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtCountX_xxx
; Purpose:    Count the points whose x value is within a range, including both limits.
; Arguments:  Arg1: -> Points.
;             Arg2: Number of points.
;             Arg3: -> CHT_RANGE.
; Return:     eax = Number of points.

ChtCountX_SCL proc pPoints:POINTER, dCount:DWORD, pRange:POINTER
  mov xcx, pRange
  fld [xcx].CHT_RANGE.fLow
  fld [xcx].CHT_RANGE.fTop                              ;Max | Min
  mov xdx, pPoints
  mov ecx, dCount
  xor eax, eax
  .while ecx != 0
    fld CHT_FLOAT ptr [xdx]                             ;X | Max | Min
    fcomi st(0), st(2)
    .if !CARRY?                                         ;X >= Min
      fcomi st(0), st(1)
      .if CARRY? || ZERO?                               ;X <= Max
        inc eax
      .endif
    .endif
    fUnload
    add xdx, CHT_SIZE_POINT
    dec ecx
  .endw
  fUnload 2
  ret
ChtCountX_SCL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtMapXY_xxx
; Purpose:    Convert data points into device coordinates. They are limited to -/+cChtDecPixMax
;             pixels around the origin of the plot area.
; Arguments:  Arg1: -> Points.
;             Arg2: -> POINTs.
;             Arg3: Number of points.
;             Arg4: -> CHT_MAP.
; Return:     eax = Zero if no coordinate had to be limited.

ChtMapXY_SCL proc uses xbx xdi xsi pPoints:POINTER, pDest:POINTER, dCount:DWORD, pMap:POINTER
  mov xsi, pPoints
  mov xdi, pDest
  mov xbx, pMap
  mov ecx, dCount
  xor edx, edx
  .while ecx != 0
    for Axis, <0, 1>
      fld CHT_FLOAT ptr [xsi + Axis*sizeof(CHT_FLOAT)]
      fsub [xbx + Axis*sizeof(REAL8)].CHT_MAP.r8Min
      fmul [xbx + Axis*sizeof(REAL8)].CHT_MAP.r8Factor  ;V
      fld REAL8 ptr Cht_PixMax                          ;Max | V
      fcomi st(0), st(1)
      .if CARRY?                                        ;Max < V or NaN
        fxch
        inc edx
      .endif
      fUnload                                           ;Min(V, Max)
      fld REAL8 ptr Cht_PixMin                          ;Min | V
      fcomi st(0), st(1)
      .if !CARRY?                                       ;Min >= V
        fxch
        inc edx
      .endif
      fUnload                                           ;Max(V, Min)
      fistp SDWORD ptr [xdi + Axis*sizeof(DWORD)]
      if Axis
        neg SDWORD ptr [xdi + Axis*sizeof(DWORD)]
      endif
      mov eax, [xbx + Axis*sizeof(DWORD)].CHT_MAP.sdOrigin
      add [xdi + Axis*sizeof(DWORD)], eax
    endm
    add xsi, CHT_SIZE_POINT
    add xdi, sizeof(POINT)
    dec ecx
  .endw
  mov eax, edx
  ret
ChtMapXY_SCL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtMapPolar_xxx
; Purpose:    Convert polar data points (angle, radius) into device coordinates.
; Arguments:  Arg1: -> Points.
;             Arg2: -> CHT_POINTFs.
;             Arg3: Number of points.
;             Arg4: -> CHT_MAP_POLAR.
; Return:     Nothing.

ChtMapPolar_SCL proc uses xbx xdi xsi pPoints:POINTER, pDest:POINTER, dCount:DWORD, pMap:POINTER
  mov xsi, pPoints
  mov xdi, pDest
  mov xbx, pMap
  mov ecx, dCount
  .while ecx != 0
    fld CHT_FLOAT ptr [xsi + sizeof(CHT_FLOAT)]
    fsub [xbx].CHT_MAP_POLAR.r8RadiusMin                ;Delta
    fldz
    fcomi st(0), st(1)
    jp @F                                               ;NaN => center
    .if CARRY?                                          ;Delta > 0
      fxch
    .endif
  @@:
    fstp st(1)
    fmul [xbx].CHT_MAP_POLAR.r8RadiusMul
    fld REAL8 ptr Cht_PixMax                            ;Max | V
    fcomi st(0), st(1)
    .if CARRY?                                          ;Max < V
      fxch
    .endif
    fUnload                                             ;Rho
    fld CHT_FLOAT ptr [xsi]
    fmul [xbx].CHT_MAP_POLAR.r8AngleMul
    fadd [xbx].CHT_MAP_POLAR.r8AngleOfs                 ;Phi | Rho
    fld REAL8 ptr Cht_PhiMax
    fcomi st(0), st(1)
    .if CARRY?
      fxch
    .endif
    fUnload
    fld REAL8 ptr Cht_PhiMin
    fcomi st(0), st(1)
    .if !CARRY?
      fxch
    .endif
    fUnload
    fsincos                                             ;Cos | Sin | Rho
    fmul st(0), st(2)
    fadd [xbx].CHT_MAP_POLAR.r8CenterX
    fstp [xdi].CHT_POINTF.x                             ;Sin | Rho
    fmulp st(1), st(0)
    fsubr [xbx].CHT_MAP_POLAR.r8CenterY
    fstp [xdi].CHT_POINTF.y
    add xsi, CHT_SIZE_POINT
    add xdi, sizeof(CHT_POINTF)
    dec ecx
  .endw
  ret
ChtMapPolar_SCL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtRoundPoints_xxx
; Purpose:    Convert CHT_POINTFs into POINTs.
; Arguments:  Arg1: -> CHT_POINTFs.
;             Arg2: -> POINTs, can be the same buffer.
;             Arg3: Number of points.
; Return:     Nothing.

ChtRoundPoints_SCL proc pPoints:POINTER, pDest:POINTER, dCount:DWORD
  mov xcx, pPoints
  mov xdx, pDest
  mov eax, dCount
  .while eax != 0
    fld [xcx].CHT_POINTF.x
    fistp [xdx].POINT.x
    fld [xcx].CHT_POINTF.y
    fistp [xdx].POINT.y
    add xcx, sizeof(CHT_POINTF)
    add xdx, sizeof(POINT)
    dec eax
  .endw
  ret
ChtRoundPoints_SCL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtStamp_xxx
; Purpose:    Copy a marker into the coverage map. Only empty (zero) BYTEs of the map are changed.
; Arguments:  Arg1: -> Top left position in the map.
;             Arg2: Stride of the map.
;             Arg3: -> Marker, one BYTE per pixel.
;             Arg4: Number of rows.
;             Arg5: BYTEs per row, a multiple of 16.
; Return:     Nothing.

ChtStamp_SCL proc uses xbx xdi xsi pMapPos:POINTER, dStride:DWORD, pMarker:POINTER, dRows:DWORD, dRowSize:DWORD
  mov xdi, pMapPos
  mov xsi, pMarker
  .while dRows != 0
    xor ebx, ebx
    .repeat
      mov ecx, [xsi + xbx]
      .if ecx != 0
        mov eax, [xdi + xbx]
        .if eax != 0
          mov edx, eax                                  ;The codes are 0, 1 and 2
          shr edx, 1
          or edx, eax
          and edx, 01010101h
          imul edx, edx, 0FFh                           ;0FFh in all BYTEs that are not empty
          not edx
          and ecx, edx
          or ecx, eax
        .endif
        mov [xdi + xbx], ecx
      .endif
      add ebx, sizeof(DWORD)
    .until ebx >= dRowSize
    mov eax, dRowSize
    add xsi, xax
    mov eax, dStride
    add xdi, xax
    dec dRows
  .endw
  ret
ChtStamp_SCL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtFillCodes_xxx
; Purpose:    Convert a row of the coverage map into pixels.
; Arguments:  Arg1: -> Codes, one BYTE per pixel: 0 = empty, 1 = border, 2 = fill.
;             Arg2: -> CHT_FILL, pPixels is moved behind the last written pixel.
;             Arg3: Number of pixels.
; Return:     Nothing.

ChtFillCodes_SCL proc uses xbx xdi xsi pCodes:POINTER, pFill:POINTER, dCount:DWORD
  mov xsi, pCodes
  mov xbx, pFill
  mov xdx, [xbx].CHT_FILL.pPixels
  mov ecx, dCount
  mov edi, [xbx].CHT_FILL.dFillPix
  .while ecx != 0
    movzx eax, BYTE ptr [xsi]
    .if eax != 0
      .if eax == 1
        mov eax, [xbx].CHT_FILL.dBorderPix
      .else
        mov eax, edi
      .endif
    .endif
    mov [xdx], eax
    inc xsi
    add xdx, sizeof(DWORD)
    dec ecx
  .endw
  mov [xbx].CHT_FILL.pPixels, xdx
  ret
ChtFillCodes_SCL endp

CHT_KERNEL_SCALAR textequ <{ChtSummary_SCL, ChtMinMaxY_SCL, ChtMinMaxX_SCL, ChtMergeRanges_SCL, ChtCountX_SCL, ChtMapXY_SCL, ChtMapPolar_SCL, ChtRoundPoints_SCL, ChtStamp_SCL, ChtFillCodes_SCL}>

.const
align @WordSize
ChtKernel_SCL   CHT_KERNEL CHT_KERNEL_SCALAR
.code


if type(CHT_FLOAT) eq REAL4

; ==================================================================================================
;    SSE2 and AVX code
; ==================================================================================================

; Only xmm0 to xmm5 are used without being saved.

; --------------------------------------------------------------------------------------------------
; Macros:     ChtReduceMin, ChtReduceMax
; Purpose:    Smallest or biggest REAL4 of xmm&Reg => lowest position. xmm&Tmp is destroyed.

ChtReduce macro Operation:req, Reg:req, Tmp:req
  movhlps xmm&Tmp, xmm&Reg
  Operation&ps xmm&Reg, xmm&Tmp
  movaps xmm&Tmp, xmm&Reg
  shufps xmm&Tmp, xmm&Tmp, 55h
  Operation&ss xmm&Reg, xmm&Tmp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      ChtMakeSummary
; Purpose:    Create ChtSummary_SSE2 and ChtSummary_AVX.
; Note:       "min new, old" returns old if new is a NaN.

ChtMakeSummary macro Name:req, UseAvx:req
Name proc uses xbx xdi xsi pPoints:POINTER, dCount:DWORD, pSummary:POINTER
  local dSorted:DWORD

  mov dSorted, TRUE
  mov xsi, pPoints
  mov xdi, pSummary
  mov ebx, dCount
  .if ebx != 0
    ;;The first point has no predecessor => compare it with itself
    movss xmm3, REAL4 ptr [xsi]
    .if ebx >= 2*CHT_SUM_POINTS
      mov ecx, CHT_SUM_POINTS                           ;;First block: scalar
    .else
      mov ecx, ebx
    .endif
    .while TRUE
      ;;Scalar blocks
      sub ebx, ecx
      .while ecx != 0
        mov edx, CHT_SUM_POINTS
        .if edx > ecx
          mov edx, ecx
        .endif
        sub ecx, edx
        movss xmm0, REAL4 ptr Cht_Inf
        movss xmm1, REAL4 ptr Cht_NegInf
        .repeat
          movss xmm2, REAL4 ptr [xsi]
          comiss xmm2, xmm3
          .if CARRY?                                    ;;Less than the previous one or NaN
            mov dSorted, FALSE
          .endif
          movaps xmm3, xmm2
          movss xmm4, REAL4 ptr [xsi + sizeof(REAL4)]
          movaps xmm5, xmm4
          minss xmm5, xmm0
          movaps xmm0, xmm5
          maxss xmm4, xmm1
          movaps xmm1, xmm4
          add xsi, CHT_SIZE_POINT
          dec edx
        .until ZERO?
        movss [xdi].CHT_RANGE.fLow, xmm0
        movss [xdi].CHT_RANGE.fTop, xmm1
        add xdi, sizeof(CHT_RANGE)
      .endw
      .break .if ebx == 0

      ;;Complete blocks
      if UseAvx
        vmovaps ymm2, YMMWORD ptr Cht_AllBits
      else
        movaps xmm2, XMMWORD ptr Cht_AllBits
      endif
      .while ebx >= CHT_SUM_POINTS
        if UseAvx
          vmovaps ymm0, YMMWORD ptr Cht_Inf
          vmovaps ymm1, YMMWORD ptr Cht_NegInf
          mov ecx, CHT_SUM_POINTS/8
          .repeat
            vmovups ymm3, YMMWORD ptr [xsi]
            vmovups ymm4, YMMWORD ptr [xsi + 32]
            vshufps ymm5, ymm3, ymm4, 88h               ;;X
            vshufps ymm3, ymm3, ymm4, 0DDh              ;;Y
            vminps ymm0, ymm3, ymm0
            vmaxps ymm1, ymm3, ymm1
            vmovups ymm3, YMMWORD ptr [xsi - 8]
            vshufps ymm3, ymm3, YMMWORD ptr [xsi + 24], 88h ;;Previous X
            vcmpps ymm3, ymm3, ymm5, 2                  ;;Previous X <= X
            vandps ymm2, ymm2, ymm3
            add xsi, 64
            dec ecx
          .until ZERO?
          vextractf128 xmm3, ymm0, 1
          vminps xmm0, xmm0, xmm3
          vextractf128 xmm3, ymm1, 1
          vmaxps xmm1, xmm1, xmm3
          vmovhlps xmm3, xmm0, xmm0
          vminps xmm0, xmm0, xmm3
          vshufps xmm3, xmm0, xmm0, 55h
          vminss xmm0, xmm0, xmm3
          vmovhlps xmm3, xmm1, xmm1
          vmaxps xmm1, xmm1, xmm3
          vshufps xmm3, xmm1, xmm1, 55h
          vmaxss xmm1, xmm1, xmm3
          vmovss [xdi].CHT_RANGE.fLow, xmm0
          vmovss [xdi].CHT_RANGE.fTop, xmm1
        else
          movaps xmm0, XMMWORD ptr Cht_Inf
          movaps xmm1, XMMWORD ptr Cht_NegInf
          mov ecx, CHT_SUM_POINTS/4
          .repeat
            movups xmm3, XMMWORD ptr [xsi]
            movups xmm4, XMMWORD ptr [xsi + 16]
            movaps xmm5, xmm3
            shufps xmm5, xmm4, 88h                      ;;X
            shufps xmm3, xmm4, 0DDh                     ;;Y
            movaps xmm4, xmm3
            minps xmm4, xmm0
            movaps xmm0, xmm4
            maxps xmm3, xmm1
            movaps xmm1, xmm3
            movups xmm3, XMMWORD ptr [xsi - 8]
            movups xmm4, XMMWORD ptr [xsi + 8]
            shufps xmm3, xmm4, 88h                      ;;Previous X
            cmpps xmm3, xmm5, 2                         ;;Previous X <= X
            andps xmm2, xmm3
            add xsi, 32
            dec ecx
          .until ZERO?
          ChtReduce min, 0, 3
          ChtReduce max, 1, 3
          movss [xdi].CHT_RANGE.fLow, xmm0
          movss [xdi].CHT_RANGE.fTop, xmm1
        endif
        add xdi, sizeof(CHT_RANGE)
        sub ebx, CHT_SUM_POINTS
      .endw
      if UseAvx
        vmovmskps eax, ymm2
        vzeroupper
        .if eax != 0FFh
          mov dSorted, FALSE
        .endif
      else
        movmskps eax, xmm2
        .if eax != 0Fh
          mov dSorted, FALSE
        .endif
      endif
      .break .if ebx == 0
      movss xmm3, REAL4 ptr [xsi - CHT_SIZE_POINT]      ;;Remaining points
      mov ecx, ebx
    .endw
  .endif
  mov eax, dSorted
  ret
Name endp
endm

ChtMakeSummary ChtSummary_SSE2, 0
ChtMakeSummary ChtSummary_AVX, 1

; --------------------------------------------------------------------------------------------------
; Macro:      ChtMakeMinMax
; Purpose:    Create ChtMinMaxY_xxx, ChtMinMaxX_xxx and ChtMergeRanges_xxx.
; Arguments:  Arg1: Name.
;             Arg2: 1 = AVX.
;             Arg3: Offset of the values for the minimum, 0 or 4.
;             Arg4: Offset of the values for the maximum, 0 or 4.
; Note:       The values are only compared per block. The index is searched at the end.

ChtFindIndex macro Offs:req, IndexField:req, ValueField:req, FirstVar:req
  mov eax, FirstVar
  .if eax != -1
    mov xcx, pPoints
    movss xmm0, [xbx].CHT_MINMAX.ValueField
    .while TRUE
      ucomiss xmm0, REAL4 ptr [xcx + xax*8 + Offs]
      .if ZERO? && !PARITY?
        .break
      .endif
      inc eax
    .endw
  .endif
  mov [xbx].CHT_MINMAX.IndexField, eax
endm

ChtMakeMinMax macro Name:req, UseAvx:req, OffsMin:req, OffsMax:req
  local ShufMin, ShufMax
  if OffsMin
    ShufMin = 0DDh
  else
    ShufMin = 88h
  endif
  if OffsMax
    ShufMax = 0DDh
  else
    ShufMax = 88h
  endif

Name proc uses xbx xdi xsi pPoints:POINTER, dCount:DWORD, pResult:POINTER
  local dMinBlock:DWORD, dMaxBlock:DWORD, dBlock:DWORD

  mov xsi, pPoints
  mov xbx, pResult
  mov edi, dCount
  mov dMinBlock, -1
  mov dMaxBlock, -1
  mov DWORD ptr [xbx].CHT_MINMAX.fLow, 7F800000h
  mov DWORD ptr [xbx].CHT_MINMAX.fTop, 0FF800000h
  xor edx, edx                                          ;;Index of the block
  .while edi != 0
    mov ecx, CHT_MM_BLOCK
    .if ecx > edi
      mov ecx, edi
    .endif
    sub edi, ecx
    mov dBlock, ecx
    mov eax, ecx
    if UseAvx
      vmovaps ymm0, YMMWORD ptr Cht_Inf
      vmovaps ymm1, ymm0
      vmovaps ymm2, YMMWORD ptr Cht_NegInf
      vmovaps ymm3, ymm2
      and ecx, 15
      shr eax, 4
      .if !ZERO?
        .repeat
          vmovups ymm4, YMMWORD ptr [xsi]
          if ShufMin eq ShufMax
            vshufps ymm5, ymm4, YMMWORD ptr [xsi + 32], ShufMin
            vminps ymm0, ymm5, ymm0
            vmaxps ymm2, ymm5, ymm2
          else
            vshufps ymm5, ymm4, YMMWORD ptr [xsi + 32], ShufMin
            vminps ymm0, ymm5, ymm0
            vshufps ymm5, ymm4, YMMWORD ptr [xsi + 32], ShufMax
            vmaxps ymm2, ymm5, ymm2
          endif
          vmovups ymm4, YMMWORD ptr [xsi + 64]
          if ShufMin eq ShufMax
            vshufps ymm5, ymm4, YMMWORD ptr [xsi + 96], ShufMin
            vminps ymm1, ymm5, ymm1
            vmaxps ymm3, ymm5, ymm3
          else
            vshufps ymm5, ymm4, YMMWORD ptr [xsi + 96], ShufMin
            vminps ymm1, ymm5, ymm1
            vshufps ymm5, ymm4, YMMWORD ptr [xsi + 96], ShufMax
            vmaxps ymm3, ymm5, ymm3
          endif
          add xsi, 128
          dec eax
        .until ZERO?
      .endif
      vminps ymm0, ymm0, ymm1
      vmaxps ymm2, ymm2, ymm3
      vextractf128 xmm1, ymm0, 1
      vextractf128 xmm3, ymm2, 1
      vminps xmm0, xmm0, xmm1
      vmaxps xmm2, xmm2, xmm3
      vmovhlps xmm1, xmm0, xmm0
      vmovhlps xmm3, xmm2, xmm2
      vminps xmm0, xmm0, xmm1
      vmaxps xmm2, xmm2, xmm3
      vshufps xmm1, xmm0, xmm0, 55h
      vshufps xmm3, xmm2, xmm2, 55h
      vminss xmm0, xmm0, xmm1
      vmaxss xmm2, xmm2, xmm3
      .while ecx != 0
        vmovss xmm4, REAL4 ptr [xsi + OffsMin]
        vminss xmm0, xmm4, xmm0
        vmovss xmm4, REAL4 ptr [xsi + OffsMax]
        vmaxss xmm2, xmm4, xmm2
        add xsi, 8
        dec ecx
      .endw
      vcomiss xmm0, [xbx].CHT_MINMAX.fLow
      .if CARRY?
        vmovss [xbx].CHT_MINMAX.fLow, xmm0
        mov dMinBlock, edx
      .endif
      vcomiss xmm2, [xbx].CHT_MINMAX.fTop
      .if !CARRY? && !ZERO?
        vmovss [xbx].CHT_MINMAX.fTop, xmm2
        mov dMaxBlock, edx
      .endif
    else
      movaps xmm0, XMMWORD ptr Cht_Inf
      movaps xmm1, xmm0
      movaps xmm2, XMMWORD ptr Cht_NegInf
      movaps xmm3, xmm2
      and ecx, 7
      shr eax, 3
      .if !ZERO?
        .repeat
          for Part, <0, 1>
            movups xmm4, XMMWORD ptr [xsi + Part*32]
            movups xmm5, XMMWORD ptr [xsi + Part*32 + 16]
            if ShufMin eq ShufMax
              shufps xmm4, xmm5, ShufMin
              movaps xmm5, xmm4
              minps xmm5, @CatStr(<xmm>, %Part)
              movaps @CatStr(<xmm>, %Part), xmm5
              maxps xmm4, @CatStr(<xmm>, %Part + 2)
              movaps @CatStr(<xmm>, %Part + 2), xmm4
            else
              shufps xmm4, xmm5, ShufMin
              minps xmm4, @CatStr(<xmm>, %Part)
              movaps @CatStr(<xmm>, %Part), xmm4
              movups xmm4, XMMWORD ptr [xsi + Part*32]
              shufps xmm4, xmm5, ShufMax
              maxps xmm4, @CatStr(<xmm>, %Part + 2)
              movaps @CatStr(<xmm>, %Part + 2), xmm4
            endif
          endm
          add xsi, 64
          dec eax
        .until ZERO?
      .endif
      minps xmm0, xmm1
      maxps xmm2, xmm3
      ChtReduce min, 0, 1
      ChtReduce max, 2, 3
      .while ecx != 0
        movss xmm4, REAL4 ptr [xsi + OffsMin]
        minss xmm4, xmm0
        movaps xmm0, xmm4
        movss xmm4, REAL4 ptr [xsi + OffsMax]
        maxss xmm4, xmm2
        movaps xmm2, xmm4
        add xsi, 8
        dec ecx
      .endw
      comiss xmm0, [xbx].CHT_MINMAX.fLow
      .if CARRY?
        movss [xbx].CHT_MINMAX.fLow, xmm0
        mov dMinBlock, edx
      .endif
      comiss xmm2, [xbx].CHT_MINMAX.fTop
      .if !CARRY? && !ZERO?
        movss [xbx].CHT_MINMAX.fTop, xmm2
        mov dMaxBlock, edx
      .endif
    endif
    add edx, dBlock
  .endw
  if UseAvx
    vzeroupper
  endif
  ChtFindIndex OffsMin, dMinIndex, fLow, dMinBlock
  ChtFindIndex OffsMax, dMaxIndex, fTop, dMaxBlock
  ret
Name endp
endm

ChtMakeMinMax ChtMinMaxY_SSE2,     0, 4, 4
ChtMakeMinMax ChtMinMaxY_AVX,      1, 4, 4
ChtMakeMinMax ChtMinMaxX_SSE2,     0, 0, 0
ChtMakeMinMax ChtMinMaxX_AVX,      1, 0, 0
ChtMakeMinMax ChtMergeRanges_SSE2, 0, 0, 4
ChtMakeMinMax ChtMergeRanges_AVX,  1, 0, 4

; --------------------------------------------------------------------------------------------------

ChtCountX_SSE2 proc uses xbx pPoints:POINTER, dCount:DWORD, pRange:POINTER
  mov xdx, pPoints
  mov xbx, pRange
  movss xmm0, [xbx].CHT_RANGE.fLow
  movss xmm1, [xbx].CHT_RANGE.fTop
  shufps xmm0, xmm0, 0
  shufps xmm1, xmm1, 0
  pxor xmm2, xmm2
  mov ecx, dCount
  shr ecx, 2
  .if !ZERO?
    .repeat
      movups xmm3, XMMWORD ptr [xdx]
      movups xmm4, XMMWORD ptr [xdx + 16]
      shufps xmm3, xmm4, 88h
      movaps xmm4, xmm0
      cmpps xmm4, xmm3, 2                               ;Min <= X
      cmpps xmm3, xmm1, 2                               ;X <= Max
      andps xmm4, xmm3
      psubd xmm2, xmm4
      add xdx, 32
      dec ecx
    .until ZERO?
  .endif
  pshufd xmm3, xmm2, 0EEh
  paddd xmm2, xmm3
  pshufd xmm3, xmm2, 55h
  paddd xmm2, xmm3
  movd eax, xmm2
  mov ecx, dCount
  and ecx, 3
  .while ecx != 0
    movss xmm3, REAL4 ptr [xdx]
    comiss xmm3, xmm0
    .if !CARRY?
      comiss xmm1, xmm3
      .if !CARRY?
        inc eax
      .endif
    .endif
    add xdx, 8
    dec ecx
  .endw
  ret
ChtCountX_SSE2 endp

ChtCountX_AVX proc uses xbx xdi pPoints:POINTER, dCount:DWORD, pRange:POINTER
  mov xdx, pPoints
  mov xbx, pRange
  vbroadcastss ymm0, [xbx].CHT_RANGE.fLow
  vbroadcastss ymm1, [xbx].CHT_RANGE.fTop
  xor eax, eax
  mov ecx, dCount
  shr ecx, 3
  .if !ZERO?
    .repeat
      vmovups ymm3, YMMWORD ptr [xdx]
      vshufps ymm3, ymm3, YMMWORD ptr [xdx + 32], 88h
      vcmpps ymm4, ymm0, ymm3, 2                        ;Min <= X
      vcmpps ymm3, ymm3, ymm1, 2                        ;X <= Max
      vandps ymm4, ymm4, ymm3
      vmovmskps edi, ymm4
      popcnt edi, edi
      add eax, edi
      add xdx, 64
      dec ecx
    .until ZERO?
  .endif
  mov ecx, dCount
  and ecx, 7
  .while ecx != 0
    vmovss xmm3, REAL4 ptr [xdx]
    vcomiss xmm3, xmm0
    .if !CARRY?
      vcomiss xmm1, xmm3
      .if !CARRY?
        inc eax
      .endif
    .endif
    add xdx, 8
    dec ecx
  .endw
  vzeroupper
  ret
ChtCountX_AVX endp

; --------------------------------------------------------------------------------------------------

ChtMapXY_SSE2 proc uses xbx xdi xsi pPoints:POINTER, pDest:POINTER, dCount:DWORD, pMap:POINTER
  mov xsi, pPoints
  mov xdi, pDest
  mov xbx, pMap
  movupd xmm1, XMMWORD ptr [xbx].CHT_MAP.r8Min
  movupd xmm2, XMMWORD ptr [xbx].CHT_MAP.r8Factor
  movq xmm3, QWORD ptr [xbx].CHT_MAP.sdOrigin
  pxor xmm5, xmm5
  mov ecx, dCount
  .if ecx != 0
    .repeat
      cvtps2pd xmm0, QWORD ptr [xsi]
      subpd xmm0, xmm1
      mulpd xmm0, xmm2
      movapd xmm4, xmm0
      minpd xmm0, XMMWORD ptr Cht_PixMax                ;NaN => Max
      maxpd xmm0, XMMWORD ptr Cht_PixMin
      cmppd xmm4, xmm0, 4                               ;Changed
      orpd xmm5, xmm4
      cvtpd2dq xmm0, xmm0
      pxor xmm0, XMMWORD ptr Cht_NegY
      psubd xmm0, XMMWORD ptr Cht_NegY
      paddd xmm0, xmm3
      movq QWORD ptr [xdi], xmm0
      add xsi, 8
      add xdi, 8
      dec ecx
    .until ZERO?
  .endif
  movmskpd eax, xmm5
  ret
ChtMapXY_SSE2 endp

ChtMapXY_AVX proc uses xbx xdi xsi pPoints:POINTER, pDest:POINTER, dCount:DWORD, pMap:POINTER
  mov xsi, pPoints
  mov xdi, pDest
  mov xbx, pMap
  vbroadcastf128 ymm1, XMMWORD ptr [xbx].CHT_MAP.r8Min
  vbroadcastf128 ymm2, XMMWORD ptr [xbx].CHT_MAP.r8Factor
  vmovddup xmm3, QWORD ptr [xbx].CHT_MAP.sdOrigin
  vxorpd ymm5, ymm5, ymm5
  mov ecx, dCount
  mov edx, ecx
  shr ecx, 1
  .if !ZERO?
    .repeat
      vcvtps2pd ymm0, XMMWORD ptr [xsi]
      vsubpd ymm0, ymm0, ymm1
      vmulpd ymm0, ymm0, ymm2
      vminpd ymm4, ymm0, YMMWORD ptr Cht_PixMax         ;NaN => Max
      vmaxpd ymm4, ymm4, YMMWORD ptr Cht_PixMin
      vcmppd ymm0, ymm0, ymm4, 4                        ;Changed
      vorpd ymm5, ymm5, ymm0
      vcvtpd2dq xmm0, ymm4
      vpxor xmm0, xmm0, XMMWORD ptr Cht_NegY
      vpsubd xmm0, xmm0, XMMWORD ptr Cht_NegY
      vpaddd xmm0, xmm0, xmm3
      vmovdqu XMMWORD ptr [xdi], xmm0
      add xsi, 16
      add xdi, 16
      dec ecx
    .until ZERO?
  .endif
  .if edx & 1
    vcvtps2pd xmm0, QWORD ptr [xsi]
    vsubpd xmm0, xmm0, xmm1
    vmulpd xmm0, xmm0, xmm2
    vminpd xmm4, xmm0, XMMWORD ptr Cht_PixMax
    vmaxpd xmm4, xmm4, XMMWORD ptr Cht_PixMin
    vcmppd xmm0, xmm0, xmm4, 4
    vinsertf128 ymm0, ymm0, xmm0, 1
    vorpd ymm5, ymm5, ymm0
    vcvtpd2dq xmm0, xmm4
    vpxor xmm0, xmm0, XMMWORD ptr Cht_NegY
    vpsubd xmm0, xmm0, XMMWORD ptr Cht_NegY
    vpaddd xmm0, xmm0, xmm3
    vmovq QWORD ptr [xdi], xmm0
  .endif
  vmovmskpd eax, ymm5
  vzeroupper
  ret
ChtMapXY_AVX endp

; --------------------------------------------------------------------------------------------------
; Algorithm:  Phi = q*Pi/2 + r, |r| <= Pi/4. Sin(r) and Cos(r) are calculated with polynomials.
;             They are exchanged if q is odd, the signs depend on bit 1 of q and q + 1.
; Note:       xmm6 and xmm7 are saved because they belong to the caller in 64 bit.

ChtMapPolar_SSE2 proc uses xbx xdi xsi pPoints:POINTER, pDest:POINTER, dCount:DWORD, pMap:POINTER
  local bSave[32]:BYTE, r4Last[4]:REAL4

  movups XMMWORD ptr bSave[0], xmm6
  movups XMMWORD ptr bSave[16], xmm7
  mov xsi, pPoints
  mov xdi, pDest
  mov xbx, pMap
  .while dCount != 0
    .if dCount >= 2
      movups xmm0, XMMWORD ptr [xsi]                    ;A0 R0 A1 R1
    .else
      movq xmm0, QWORD ptr [xsi]
    .endif
    ;Angle
    pshufd xmm1, xmm0, 08h                              ;A0 A1
    cvtps2pd xmm1, xmm1
    movsd xmm2, [xbx].CHT_MAP_POLAR.r8AngleMul
    unpcklpd xmm2, xmm2
    mulpd xmm1, xmm2
    movsd xmm2, [xbx].CHT_MAP_POLAR.r8AngleOfs
    unpcklpd xmm2, xmm2
    addpd xmm1, xmm2
    minpd xmm1, XMMWORD ptr Cht_PhiMax
    maxpd xmm1, XMMWORD ptr Cht_PhiMin                  ;Phi
    movapd xmm2, xmm1
    mulpd xmm2, XMMWORD ptr Cht_2DivPi
    cvtpd2dq xmm7, xmm2                                 ;q
    cvtdq2pd xmm2, xmm7
    movapd xmm3, xmm2
    mulpd xmm2, XMMWORD ptr Cht_PiDiv2_1
    mulpd xmm3, XMMWORD ptr Cht_PiDiv2_2
    subpd xmm1, xmm2
    subpd xmm1, xmm3                                    ;r
    movapd xmm2, xmm1
    mulpd xmm2, xmm2                                    ;z = r^2
    ;Sin
    movapd xmm3, xmm2
    mulpd xmm3, XMMWORD ptr Cht_S5
    addpd xmm3, XMMWORD ptr Cht_S4
    mulpd xmm3, xmm2
    addpd xmm3, XMMWORD ptr Cht_S3
    mulpd xmm3, xmm2
    addpd xmm3, XMMWORD ptr Cht_S2
    mulpd xmm3, xmm2
    addpd xmm3, XMMWORD ptr Cht_S1
    mulpd xmm3, xmm2
    mulpd xmm3, xmm1
    addpd xmm3, xmm1
    ;Cos
    movapd xmm4, xmm2
    mulpd xmm4, XMMWORD ptr Cht_C5
    addpd xmm4, XMMWORD ptr Cht_C4
    mulpd xmm4, xmm2
    addpd xmm4, XMMWORD ptr Cht_C3
    mulpd xmm4, xmm2
    addpd xmm4, XMMWORD ptr Cht_C2
    mulpd xmm4, xmm2
    addpd xmm4, XMMWORD ptr Cht_C1
    mulpd xmm4, xmm2
    mulpd xmm4, xmm2
    mulpd xmm2, XMMWORD ptr Cht_Half
    subpd xmm4, xmm2
    addpd xmm4, XMMWORD ptr Cht_One
    ;Exchange if q is odd
    pshufd xmm7, xmm7, 50h                              ;q0 q0 q1 q1
    movdqa xmm5, xmm7
    pslld xmm5, 31
    psrad xmm5, 31
    movapd xmm6, xmm3
    xorpd xmm6, xmm4
    andpd xmm6, xmm5
    xorpd xmm3, xmm6                                    ;|Sin|
    xorpd xmm4, xmm6                                    ;|Cos|
    ;Signs
    movdqa xmm6, xmm7
    psrld xmm6, 1
    psllq xmm6, 63
    xorpd xmm3, xmm6
    psubd xmm7, XMMWORD ptr Cht_AllBits                 ;q + 1
    psrld xmm7, 1
    psllq xmm7, 63
    xorpd xmm4, xmm7
    ;Radius
    pshufd xmm0, xmm0, 0Dh                              ;R0 R1
    cvtps2pd xmm0, xmm0
    movsd xmm2, [xbx].CHT_MAP_POLAR.r8RadiusMin
    unpcklpd xmm2, xmm2
    subpd xmm0, xmm2
    xorpd xmm2, xmm2
    maxpd xmm0, xmm2                                    ;NaN => 0
    movsd xmm2, [xbx].CHT_MAP_POLAR.r8RadiusMul
    unpcklpd xmm2, xmm2
    mulpd xmm0, xmm2
    minpd xmm0, XMMWORD ptr Cht_PixMax
    mulpd xmm4, xmm0
    mulpd xmm3, xmm0
    movsd xmm2, [xbx].CHT_MAP_POLAR.r8CenterX
    unpcklpd xmm2, xmm2
    addpd xmm4, xmm2
    movsd xmm2, [xbx].CHT_MAP_POLAR.r8CenterY
    unpcklpd xmm2, xmm2
    subpd xmm2, xmm3
    cvtpd2ps xmm4, xmm4
    cvtpd2ps xmm2, xmm2
    unpcklps xmm4, xmm2                                 ;X0 Y0 X1 Y1
    .if dCount >= 2
      movups XMMWORD ptr [xdi], xmm4
      add xsi, 16
      add xdi, 16
      sub dCount, 2
    .else
      movq QWORD ptr [xdi], xmm4
      dec dCount
    .endif
  .endw
  movups xmm6, XMMWORD ptr bSave[0]
  movups xmm7, XMMWORD ptr bSave[16]
  ret
ChtMapPolar_SSE2 endp

ChtMapPolar_AVX proc uses xbx xdi xsi pPoints:POINTER, pDest:POINTER, dCount:DWORD, pMap:POINTER
  local bSave[32]:BYTE

  vmovups XMMWORD ptr bSave[0], xmm6
  vmovups XMMWORD ptr bSave[16], xmm7
  mov xsi, pPoints
  mov xdi, pDest
  mov xbx, pMap
  .while dCount >= 4
    vmovups xmm0, XMMWORD ptr [xsi]                     ;A0 R0 A1 R1
    vshufps xmm1, xmm0, XMMWORD ptr [xsi + 16], 88h     ;A0 A1 A2 A3
    vshufps xmm0, xmm0, XMMWORD ptr [xsi + 16], 0DDh    ;R0 R1 R2 R3
    ;Angle
    vcvtps2pd ymm1, xmm1
    vbroadcastsd ymm2, [xbx].CHT_MAP_POLAR.r8AngleMul
    vmulpd ymm1, ymm1, ymm2
    vbroadcastsd ymm2, [xbx].CHT_MAP_POLAR.r8AngleOfs
    vaddpd ymm1, ymm1, ymm2
    vminpd ymm1, ymm1, YMMWORD ptr Cht_PhiMax
    vmaxpd ymm1, ymm1, YMMWORD ptr Cht_PhiMin           ;Phi
    vmulpd ymm2, ymm1, YMMWORD ptr Cht_2DivPi
    vcvtpd2dq xmm7, ymm2                                ;q
    vcvtdq2pd ymm2, xmm7
    vmulpd ymm3, ymm2, YMMWORD ptr Cht_PiDiv2_2
    vmulpd ymm2, ymm2, YMMWORD ptr Cht_PiDiv2_1
    vsubpd ymm1, ymm1, ymm2
    vsubpd ymm1, ymm1, ymm3                             ;r
    vmulpd ymm2, ymm1, ymm1                             ;z = r^2
    ;Sin
    vmulpd ymm3, ymm2, YMMWORD ptr Cht_S5
    vaddpd ymm3, ymm3, YMMWORD ptr Cht_S4
    vmulpd ymm3, ymm3, ymm2
    vaddpd ymm3, ymm3, YMMWORD ptr Cht_S3
    vmulpd ymm3, ymm3, ymm2
    vaddpd ymm3, ymm3, YMMWORD ptr Cht_S2
    vmulpd ymm3, ymm3, ymm2
    vaddpd ymm3, ymm3, YMMWORD ptr Cht_S1
    vmulpd ymm3, ymm3, ymm2
    vmulpd ymm3, ymm3, ymm1
    vaddpd ymm3, ymm3, ymm1
    ;Cos
    vmulpd ymm4, ymm2, YMMWORD ptr Cht_C5
    vaddpd ymm4, ymm4, YMMWORD ptr Cht_C4
    vmulpd ymm4, ymm4, ymm2
    vaddpd ymm4, ymm4, YMMWORD ptr Cht_C3
    vmulpd ymm4, ymm4, ymm2
    vaddpd ymm4, ymm4, YMMWORD ptr Cht_C2
    vmulpd ymm4, ymm4, ymm2
    vaddpd ymm4, ymm4, YMMWORD ptr Cht_C1
    vmulpd ymm4, ymm4, ymm2
    vmulpd ymm4, ymm4, ymm2
    vmulpd ymm2, ymm2, YMMWORD ptr Cht_Half
    vsubpd ymm4, ymm4, ymm2
    vaddpd ymm4, ymm4, YMMWORD ptr Cht_One
    ;Exchange if q is odd. The highest bit of each REAL8 selects the source of vblendvpd
    vpslld xmm5, xmm7, 31
    vpshufd xmm6, xmm5, 50h                             ;q0 q0 q1 q1
    vpshufd xmm5, xmm5, 0FAh                            ;q2 q2 q3 q3
    vinsertf128 ymm5, ymm6, xmm5, 1
    vblendvpd ymm6, ymm3, ymm4, ymm5                    ;|Sin|
    vblendvpd ymm4, ymm4, ymm3, ymm5                    ;|Cos|
    ;Signs
    vpsrld xmm5, xmm7, 1
    vpshufd xmm3, xmm5, 50h
    vpsllq xmm3, xmm3, 63
    vpshufd xmm5, xmm5, 0FAh
    vpsllq xmm5, xmm5, 63
    vinsertf128 ymm5, ymm3, xmm5, 1
    vxorpd ymm3, ymm6, ymm5
    vpsubd xmm7, xmm7, XMMWORD ptr Cht_AllBits          ;q + 1
    vpsrld xmm7, xmm7, 1
    vpshufd xmm6, xmm7, 50h
    vpsllq xmm6, xmm6, 63
    vpshufd xmm7, xmm7, 0FAh
    vpsllq xmm7, xmm7, 63
    vinsertf128 ymm7, ymm6, xmm7, 1
    vxorpd ymm4, ymm4, ymm7
    ;Radius
    vcvtps2pd ymm0, xmm0
    vbroadcastsd ymm2, [xbx].CHT_MAP_POLAR.r8RadiusMin
    vsubpd ymm0, ymm0, ymm2
    vxorpd ymm2, ymm2, ymm2
    vmaxpd ymm0, ymm0, ymm2                             ;NaN => 0
    vbroadcastsd ymm2, [xbx].CHT_MAP_POLAR.r8RadiusMul
    vmulpd ymm0, ymm0, ymm2
    vminpd ymm0, ymm0, YMMWORD ptr Cht_PixMax
    vmulpd ymm4, ymm4, ymm0
    vmulpd ymm3, ymm3, ymm0
    vbroadcastsd ymm2, [xbx].CHT_MAP_POLAR.r8CenterX
    vaddpd ymm4, ymm4, ymm2
    vbroadcastsd ymm2, [xbx].CHT_MAP_POLAR.r8CenterY
    vsubpd ymm3, ymm2, ymm3
    vcvtpd2ps xmm4, ymm4
    vcvtpd2ps xmm3, ymm3
    vunpcklps xmm2, xmm4, xmm3                          ;X0 Y0 X1 Y1
    vunpckhps xmm3, xmm4, xmm3                          ;X2 Y2 X3 Y3
    vmovups XMMWORD ptr [xdi], xmm2
    vmovups XMMWORD ptr [xdi + 16], xmm3
    add xsi, 32
    add xdi, 32
    sub dCount, 4
  .endw
  vzeroupper
  movups xmm6, XMMWORD ptr bSave[0]
  movups xmm7, XMMWORD ptr bSave[16]
  .if dCount != 0
    invoke ChtMapPolar_SSE2, xsi, xdi, dCount, xbx      ;Remaining points
  .endif
  ret
ChtMapPolar_AVX endp

; --------------------------------------------------------------------------------------------------

ChtRoundPoints_SSE2 proc pPoints:POINTER, pDest:POINTER, dCount:DWORD
  mov xcx, pPoints
  mov xdx, pDest
  mov eax, dCount
  .while eax >= 2
    movups xmm0, XMMWORD ptr [xcx]
    cvtps2dq xmm0, xmm0
    movdqu XMMWORD ptr [xdx], xmm0
    add xcx, 16
    add xdx, 16
    sub eax, 2
  .endw
  .if eax != 0
    movq xmm0, QWORD ptr [xcx]
    cvtps2dq xmm0, xmm0
    movq QWORD ptr [xdx], xmm0
  .endif
  ret
ChtRoundPoints_SSE2 endp

; --------------------------------------------------------------------------------------------------

ChtStamp_SSE2 proc uses xbx xdi xsi pMapPos:POINTER, dStride:DWORD, pMarker:POINTER, dRows:DWORD, dRowSize:DWORD
  mov xdi, pMapPos
  mov xsi, pMarker
  mov ecx, dRows
  mov edx, dStride
  mov eax, dRowSize
  pxor xmm3, xmm3
  .if eax == 16                                         ;Most markers
    .repeat
      movdqu xmm0, XMMWORD ptr [xdi]
      movdqu xmm1, XMMWORD ptr [xsi]
      movdqa xmm2, xmm0
      pcmpeqb xmm2, xmm3                                ;Empty pixels
      pand xmm1, xmm2
      por xmm0, xmm1
      movdqu XMMWORD ptr [xdi], xmm0
      add xsi, 16
      add xdi, xdx
      dec ecx
    .until ZERO?
  .else
    .repeat
      xor ebx, ebx
      .repeat
        movdqu xmm0, XMMWORD ptr [xdi + xbx]
        movdqu xmm1, XMMWORD ptr [xsi + xbx]
        movdqa xmm2, xmm0
        pcmpeqb xmm2, xmm3
        pand xmm1, xmm2
        por xmm0, xmm1
        movdqu XMMWORD ptr [xdi + xbx], xmm0
        add ebx, 16
      .until ebx >= eax
      add xsi, xax
      add xdi, xdx
      dec ecx
    .until ZERO?
  .endif
  ret
ChtStamp_SSE2 endp

; --------------------------------------------------------------------------------------------------

ChtFillCodes_SSE2 proc uses xbx xdi xsi pCodes:POINTER, pFill:POINTER, dCount:DWORD
  mov xsi, pCodes
  mov xbx, pFill
  mov xdx, [xbx].CHT_FILL.pPixels
  movd xmm3, [xbx].CHT_FILL.dBorderPix
  movd xmm4, [xbx].CHT_FILL.dFillPix
  pshufd xmm3, xmm3, 0
  pshufd xmm4, xmm4, 0
  pxor xmm5, xmm5
  mov edi, dCount
  .while edi >= 16
    movdqu xmm0, XMMWORD ptr [xsi]
    movdqa xmm1, xmm0
    pcmpeqb xmm1, xmm5
    pmovmskb eax, xmm1
    .if eax == 0FFFFh                                   ;No marker
      for Part, <0, 16, 32, 48>
        movdqu XMMWORD ptr [xdx + Part], xmm5
      endm
    .else
      for Part, <0, 16, 32, 48>
        movdqa xmm1, xmm0
        punpcklbw xmm1, xmm1
        punpcklwd xmm1, xmm1                            ;4 codes, each one 4 times
        psrldq xmm0, 4
        movdqa xmm2, xmm1
        pcmpeqb xmm2, XMMWORD ptr Cht_BorderCode
        pand xmm2, xmm3
        pcmpeqb xmm1, XMMWORD ptr Cht_FillCode
        pand xmm1, xmm4
        por xmm1, xmm2
        movdqu XMMWORD ptr [xdx + Part], xmm1
      endm
    .endif
    add xsi, 16
    add xdx, 64
    sub edi, 16
  .endw
  mov [xbx].CHT_FILL.pPixels, xdx
  .if edi != 0
    invoke ChtFillCodes_SCL, xsi, xbx, edi              ;Remaining pixels
  .endif
  ret
ChtFillCodes_SSE2 endp

CHT_KERNEL_SSE2_PROCS textequ <{ChtSummary_SSE2, ChtMinMaxY_SSE2, ChtMinMaxX_SSE2, ChtMergeRanges_SSE2, ChtCountX_SSE2, ChtMapXY_SSE2, ChtMapPolar_SSE2, ChtRoundPoints_SSE2, ChtStamp_SSE2, ChtFillCodes_SSE2}>
CHT_KERNEL_AVX_PROCS  textequ <{ChtSummary_AVX, ChtMinMaxY_AVX, ChtMinMaxX_AVX, ChtMergeRanges_AVX, ChtCountX_AVX, ChtMapXY_AVX, ChtMapPolar_AVX, ChtRoundPoints_SSE2, ChtStamp_SSE2, ChtFillCodes_SSE2}>

.const
align @WordSize
ChtKernel_SSE2  CHT_KERNEL CHT_KERNEL_SSE2_PROCS
ChtKernel_AVX   CHT_KERNEL CHT_KERNEL_AVX_PROCS
.code

endif


; ==================================================================================================
;    Selection
; ==================================================================================================

.data
align @WordSize
ChtProcs          CHT_KERNEL CHT_KERNEL_SCALAR          ;Selected procedures
dChtKernelID      DWORD     CHT_KERNEL_AUTO             ;CHT_KERNEL_AUTO = not selected yet
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtSetKernel
; Purpose:    Select the code used by all charts of the module.
; Arguments:  Arg1: CHT_KERNEL_AUTO, CHT_KERNEL_SCL, CHT_KERNEL_SSE2 or CHT_KERNEL_AVX.
; Return:     eax = Selected code. If the CPU or the operating system do not support the requested
;             one, the best available code is selected.

ChtSetKernel proc uses xbx xdi xsi dKernelID:DWORD
  local dBest:DWORD

  mov dBest, CHT_KERNEL_SCL
  if type(CHT_FLOAT) eq REAL4
    mov eax, 1
    xor ecx, ecx
    cpuid                                               ;Destroys ebx
    .if edx & BIT26                                     ;SSE2
      mov dBest, CHT_KERNEL_SSE2
      and ecx, BIT23 or BIT27 or BIT28                  ;POPCNT, OSXSAVE, AVX
      .if ecx == (BIT23 or BIT27 or BIT28)
        xor ecx, ecx
        xgetbv
        and eax, 6
        .if eax == 6                                    ;The OS saves the YMM registers
          mov dBest, CHT_KERNEL_AVX
        .endif
      .endif
    .endif
  endif

  mov eax, dKernelID
  .if (eax == CHT_KERNEL_AUTO) || (eax > dBest)
    mov eax, dBest
  .endif
  mov dChtKernelID, eax
  lea xsi, ChtKernel_SCL
  if type(CHT_FLOAT) eq REAL4
    .if eax == CHT_KERNEL_SSE2
      lea xsi, ChtKernel_SSE2
    .elseif eax == CHT_KERNEL_AVX
      lea xsi, ChtKernel_AVX
    .endif
  endif
  lea xdi, ChtProcs
  mov ecx, sizeof(CHT_KERNEL)/sizeof(DWORD)
  rep movsd
  mov eax, dChtKernelID
  ret
ChtSetKernel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtInitKernel
; Purpose:    Select the best code, unless there is already a selection.
; Arguments:  None.
; Return:     Nothing.

ChtInitKernel proc
  .if dChtKernelID == CHT_KERNEL_AUTO
    invoke ChtSetKernel, CHT_KERNEL_AUTO
  .endif
  ret
ChtInitKernel endp
