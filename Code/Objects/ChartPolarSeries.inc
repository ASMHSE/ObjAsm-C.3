; ==================================================================================================
; Title:      ChartPolarSeries.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of ChartPolarSeries objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - DPI awareness: Setup sizes are scaled by ChartXYSeries.DpiSync before drawing.
;             Version C.1.2, December 2026
;               - Decimation: lines with sorted angles are reduced to the first, min, max and last point per
;                 half pixel at the plot border. The result is kept above CHT_POLAR_CACHE_MIN points. After
;                 changing such data, call Scan or DecInvalidate.
;               - Markers are drawn like the ones of ChartXYSeries. If there are many, only one InfoArea is
;                 created per marker sized cell.
;               - Only the parts of a line near the plot border are clipped to the circle (ChtPolarLine).
; ==================================================================================================



; ==================================================================================================
;    ChartPolarSeries implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtPolarGetMap
; Purpose:    Get the parameters of the conversion from data points into device coordinates.
; Arguments:  Arg1: -> ChartPolarWnd.
;             Arg2: -> CHT_MAP_POLAR.
; Return:     Nothing.

ChtPolarGetMap proc uses xbx pPolarWnd:POINTER, pMap:POINTER
  mov xbx, pPolarWnd
  mov xdx, pMap
  assume xbx:$ObjPtr(ChartPolarWnd)
  fld [xbx].r8AngleMul
  fstp [xdx].CHT_MAP_POLAR.r8AngleMul
  fld [xbx].r8AngleOfs
  fstp [xdx].CHT_MAP_POLAR.r8AngleOfs
  fld [xbx].ScaleY1.fScaleMin
  fstp [xdx].CHT_MAP_POLAR.r8RadiusMin
  fld [xbx].ScaleY1.fScaleFactor
  fstp [xdx].CHT_MAP_POLAR.r8RadiusMul
  fild [xbx].Center.x
  fstp [xdx].CHT_MAP_POLAR.r8CenterX
  fild [xbx].Center.y
  fstp [xdx].CHT_MAP_POLAR.r8CenterY
  assume xbx:NOTHING
  ret
ChtPolarGetMap endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtPolarLine
; Purpose:    Draw all parts of a polyline that are inside or outside of a circle. A part is inside
;             if both end points are inside.
; Arguments:  Arg1: Output device context.
;             Arg2: -> POINTs.
;             Arg3: Number of points.
;             Arg4: -> Center POINT.
;             Arg5: Radius.
;             Arg6: Pen width.
;             Arg7: TRUE = draw the inside, FALSE = draw the outside.
; Return:     Nothing.

ChtPolarLine proc uses xbx xdi xsi hDC:HDC, pPoints:POINTER, dCount:DWORD, pCenter:POINTER, sdRadius:SDWORD, dWidth:DWORD, dInside:DWORD
  local sdLimit:SDWORD, dPrev:DWORD, pStart:POINTER, dItems:DWORD

  mov xsi, pPoints
  mov xbx, pCenter
  mov eax, sdRadius
  .if SDWORD ptr eax < 0
    xor eax, eax
    mov sdRadius, eax
  .endif
  imul eax, eax
  mov sdLimit, eax
  mov pStart, NULL                                      ;-> First point of the pending part
  mov dPrev, -1                                         ;The first point has no predecessor
  mov edi, dCount
  .while edi != 0
    ;ecx = 1 if the point is inside
    xor ecx, ecx
    mov eax, [xsi].POINT.x
    sub eax, [xbx].POINT.x
    .if SDWORD ptr eax < 0
      neg eax
    .endif
    mov edx, [xsi].POINT.y
    sub edx, [xbx].POINT.y
    .if SDWORD ptr edx < 0
      neg edx
    .endif
    .if (eax <= sdRadius) && (edx <= sdRadius)          ;No overflow of the squares
      imul eax, eax
      imul edx, edx
      add eax, edx
      .if eax < sdLimit
        inc ecx
      .endif
    .endif
    .if dPrev != -1
      mov eax, ecx
      and eax, dPrev                                    ;Segment from the previous point to this one
      .if eax == dInside
        .if pStart == NULL
          lea xax, [xsi - sizeof(POINT)]
          mov pStart, xax
        .endif
      .elseif pStart != NULL
        mov dPrev, ecx
        mov xax, xsi
        sub xax, pStart
        shr xax, $Log2(sizeof(POINT))
        mov dItems, eax                                 ;The part ends with the previous point
        invoke ChtPolyline, hDC, pStart, dItems, dWidth, PS_SOLID
        mov pStart, NULL
        mov ecx, dPrev
      .endif
    .endif
    mov dPrev, ecx
    add xsi, sizeof(POINT)
    dec edi
  .endw
  .if pStart != NULL
    mov xax, xsi
    sub xax, pStart
    shr xax, $Log2(sizeof(POINT))
    mov dItems, eax
    invoke ChtPolyline, hDC, pStart, dItems, dWidth, PS_SOLID
  .endif
  ret
ChtPolarLine endp

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSeries.DecBuild
; Purpose:    Prepare the polyline (pDecBuffer) and the marker list (pDecMarkers). Up to
;             CHT_POLAR_CACHE_MIN points they are always created from the current data. Above, they are
;             kept until the chart state changes or Scan or DecInvalidate are called.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarSeries.DecBuild, uses xdi xsi
  local dFirst:DWORD, dEnd:DWORD, dKey:DWORD, dBytes:DWORD, dMerge:DWORD, dUnique:DWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartPolarWnd
  assume xdi:$ObjPtr(ChartPolarWnd)

  mov dMerge, FALSE                                     ;Keep the pattern of dashed lines
  .if [xsi].Setup.dLineStyle == PS_SOLID
    mov dMerge, TRUE
  .endif

  ;Settings that are not in the standard key: rotation, angle unit and direction
  OCall xsi.DecMarkerKey
  mov ecx, 01000193h                                    ;Prime number of the FNV hash
  imul eax, ecx
  xor eax, DWORD ptr [xdi].r8AngleMul
  imul eax, ecx
  xor eax, DWORD ptr [xdi].r8AngleMul[sizeof(DWORD)]
  imul eax, ecx
  xor eax, DWORD ptr [xdi].r8AngleOfs
  imul eax, ecx
  xor eax, DWORD ptr [xdi].r8AngleOfs[sizeof(DWORD)]
  imul eax, ecx
  mov edx, [xsi].dFlags
  and edx, CHT_SERIES_CLOSED
  xor eax, edx
  xor eax, dMerge
  mov dKey, eax
  OCall xsi.DecCheck, addr [xdi].ScaleY1, dKey
  .if ([xsi].dDataCount <= CHT_POLAR_CACHE_MIN) || (eax == FALSE)
    mov [xsi].dDecCount, 0
    mov [xsi].dDecMarkerCount, 0
    mov eax, [xsi].dDataFrom
    mov dFirst, eax
    add eax, [xsi].dDataCount
    mov dEnd, eax

    .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION
      .if [xsi].dSmooth == FALSE
        .if (dMerge != FALSE) && ([xsi].dFlags & CHT_SERIES_X_SORTED) && \
            !([xsi].dFlags & CHT_SERIES_NO_DECIMATION) && ([xsi].dDataCount > CHT_POLAR_CACHE_MIN)
          OCall xsi.DecLineSorted, dFirst, dEnd
        .else
          OCall xsi.DecLine, dFirst, dEnd, dMerge
        .endif
        .ifBitSet [xsi].dFlags, CHT_SERIES_CLOSED
          mov eax, [xsi].dDecCount
          .if eax > 2
            inc eax
            shl eax, $Log2(sizeof(POINT))
            mov dBytes, eax
            OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dBytes
            .if xax != NULL
              mov ecx, [xsi].dDecCount
              lea xdx, [xax + sizeof(POINT)*xcx]
              mov ecx, [xax].POINT.x
              mov [xdx].POINT.x, ecx
              mov ecx, [xax].POINT.y
              mov [xdx].POINT.y, ecx
              inc [xsi].dDecCount
            .endif
          .endif
        .endif
      .endif
    .endif

    .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_MARKER
      ;Many points: one InfoArea per marker sized cell, like ChartXYSeries
      mov dUnique, FALSE
      mov eax, [xdi].PlotRect.right
      sub eax, [xdi].PlotRect.left
      imul eax, eax, CHT_DEC_LINE_THRESHOLD
      .if ([xsi].dDataCount > eax) && !([xsi].dFlags & CHT_SERIES_NO_DECIMATION)
        mov dUnique, TRUE
      .endif
      OCall xsi.DecMarkers, dFirst, dEnd, dUnique
    .endif

    mov [xsi].dDecState, CHT_DEC_DECIMATED
    .if [xsi].dDataCount <= CHT_POLAR_CACHE_MIN
      mov [xsi].dDecState, CHT_DEC_INVALID
    .endif
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSeries.DecLineSorted
; Purpose:    Create the polyline of a data range with ascending angles in the cache. The angle is
;             divided in steps of half a pixel at the plot border. The points of each step are
;             replaced by the first, min, max and last point (in data order). They are found with the
;             data summary, so only a small part of the data is read. If there are only a few points
;             per step, all points are used.
; Arguments:  Arg1: First data index.
;             Arg2: End data index (last index + 1).
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       The deviation from drawing all lines is less than a pixel.

.const
cChtPolarSteps      REAL8     2.0                       ;Steps per pixel at the plot border
cChtPolarMinPoints  REAL8     12.0                      ;Minimal number of points per step
.code

Method ChartPolarSeries.DecLineSorted, uses xbx xdi xsi, dFirst:DWORD, dEnd:DWORD
  local r8Step:REAL8, r8Limit:REAL8, Decimator:CHT_DECIMATOR, MinMax:CHT_MINMAX, dStop:DWORD
  local dGathered:DWORD, dBytes:DWORD, dCount:DWORD, dSelected[4]:DWORD, dUseSteps:DWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartPolarWnd
  assume xdi:$ObjPtr(ChartPolarWnd)

  ;Step in data units = 1/(Steps*Radius*|AngleMul|)
  mov dUseSteps, FALSE
  .if SDWORD ptr [xdi].sdRadius > 0
    fld1
    fld [xdi].r8AngleMul
    fabs
    fimul [xdi].sdRadius
    fmul cChtPolarSteps
    fdivp st(1), st(0)
    fst r8Step                                          ;Step
    ;Check if there are enough points per step
    mov ecx, dEnd
    sub ecx, dFirst
    mov dCount, ecx
    mov eax, dFirst
    shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
    add xax, [xsi].pData
    shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
    fld CHT_FLOAT ptr [xax + xcx - 2*sizeof(CHT_FLOAT)]
    fsub CHT_FLOAT ptr [xax]                            ;Range | Step
    fdivrp st(1), st(0)                                 ;Steps
    fmul cChtPolarMinPoints
    fild dCount                                         ;Points | Minimum
    fcomip st(0), st(1)
    .if !CARRY? && !PARITY?
      mov dUseSteps, TRUE
    .endif
    fUnload
  .endif
  .if dUseSteps == FALSE
    OCall xsi.DecLine, dFirst, dEnd, TRUE
    ExitMethod
  .endif

  ;The first half of the buffer gets the device coordinates, the second one the selected points
  OCall xsi.DecGrow, addr [xsi].pMapBuffer, addr [xsi].dMapCapacity, \
                     CHT_DEC_CHUNK*(sizeof(POINT) + 2*sizeof(CHT_FLOAT))
  .if xax == NULL
    ExitMethod                                          ;eax = FALSE
  .endif
  mov [xsi].dDecCount, 0
  mov dGathered, 0
  mov Decimator.dMode, CHT_DECIMATE_EMPTY
  mov Decimator.dMerge, TRUE

  .while TRUE
    mov eax, dFirst
    .if eax < dEnd
      ;Select the points of the next step
      shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
      add xax, [xsi].pData
      fld CHT_FLOAT ptr [xax]
      fadd r8Step
      fstp r8Limit
      OCall xsi.DecValueEnd, dFirst, dEnd, addr r8Limit
      mov dStop, eax
      dec eax
      mov ecx, dFirst
      mov dSelected[0*sizeof(DWORD)], ecx
      mov dSelected[1*sizeof(DWORD)], ecx
      mov dSelected[2*sizeof(DWORD)], eax
      mov dSelected[3*sizeof(DWORD)], eax
      sub eax, ecx
      .if eax > 1
        OCall xsi.DecMinMax, dFirst, dStop, addr MinMax
        mov eax, MinMax.dMinIndex
        mov ecx, MinMax.dMaxIndex
        .if (eax != -1) && (ecx != -1)
          .if eax > ecx
            xchg eax, ecx
          .endif
          mov dSelected[1*sizeof(DWORD)], eax
          mov dSelected[2*sizeof(DWORD)], ecx
        .endif
      .endif
      ;Copy them, without repetitions
      mov xbx, [xsi].pMapBuffer
      add xbx, CHT_DEC_CHUNK*sizeof(POINT)
      xor ecx, ecx
      .repeat
        mov eax, dSelected[xcx*sizeof(DWORD)]
        .if (ecx == 0) || (eax != dSelected[xcx*sizeof(DWORD) - sizeof(DWORD)])
          shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
          add xax, [xsi].pData
          mov edx, dGathered
          shl xdx, 1 + $Log2(sizeof(CHT_FLOAT))
          fld CHT_FLOAT ptr [xax]
          fstp CHT_FLOAT ptr [xbx + xdx]
          fld CHT_FLOAT ptr [xax + sizeof(CHT_FLOAT)]
          fstp CHT_FLOAT ptr [xbx + xdx + sizeof(CHT_FLOAT)]
          inc dGathered
        .endif
        inc ecx
      .until ecx == 4
      mov eax, dStop
      mov dFirst, eax
    .endif

    mov eax, dFirst
    .if (dGathered > CHT_DEC_CHUNK - 4) || (eax >= dEnd)
      ;Convert the selected points
      mov eax, [xsi].dDecCount
      add eax, CHT_DEC_CHUNK + 4
      shl eax, $Log2(sizeof(POINT))
      mov dBytes, eax
      OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dBytes
      .if xax == NULL
        mov [xsi].dDecCount, 0
        ExitMethod                                      ;eax = FALSE
      .endif
      mov ecx, [xsi].dDecCount
      lea xax, [xax + sizeof(POINT)*xcx]
      mov Decimator.pOut, xax
      mov xbx, [xsi].pMapBuffer
      OCall xsi.DecMap, addr [xbx + CHT_DEC_CHUNK*sizeof(POINT)], dGathered, xbx, FALSE
      invoke ChtDecimate, addr Decimator, xbx, dGathered
      mov dGathered, 0
      mov eax, dFirst
      .if eax >= dEnd
        invoke ChtDecimate, addr Decimator, NULL, 0
      .endif
      mov xax, Decimator.pOut
      sub xax, [xsi].pDecBuffer
      shr xax, $Log2(sizeof(POINT))
      mov [xsi].dDecCount, eax
      mov eax, dFirst
      .break .if eax >= dEnd
    .endif
  .endw
  mov eax, TRUE
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSeries.DecMap
; Purpose:    Convert data points into device coordinates.
; Arguments:  Arg1: -> Data points.
;             Arg2: Number of points.
;             Arg3: -> POINTs.
;             Arg4: TRUE = the points are marker positions. Markers whose radius is outside of the
;                   scale get the coordinate CHT_DEC_HIDDEN.
; Return:     eax = 0.

Method ChartPolarSeries.DecMap, uses xbx xdi xsi, pSource:POINTER, dCount:DWORD, pDest:POINTER, dMarkers:DWORD
  local Map:CHT_MAP_POLAR, Radius:CHT_RANGE, pRadius:POINTER, dItems:DWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartPolarWnd
  assume xdi:$ObjPtr(ChartPolarWnd)
  invoke ChtPolarGetMap, xdi, addr Map
  invoke ChtProcs.pMapPolar, pSource, pDest, dCount, addr Map
  invoke ChtProcs.pRoundPoints, pDest, pDest, dCount    ;CHT_POINTF and POINT have the same size

  .if (dMarkers != FALSE) && (dCount != 0)
    s2s Radius.fLow, [xdi].ScaleY1.fScaleMin, eax
    s2s Radius.fTop, [xdi].ScaleY1.fScaleMax, eax
    ;Usually, all points are visible. The radius of point i is checked like an X value. The last point
    ;is excluded, because the procedure would read behind it.
    mov xax, pSource
    add xax, sizeof(CHT_FLOAT)
    mov pRadius, xax
    mov eax, dCount
    dec eax
    mov dItems, eax
    invoke ChtProcs.pCountX, pRadius, dItems, addr Radius
    .if eax != dItems
      xor eax, eax                                      ;Check all points, otherwise only the last one
    .endif
    mov xdx, pSource
    mov xbx, pDest
    .while eax < dCount
      fld [xdi].ScaleY1.fScaleMin
      fld [xdi].ScaleY1.fScaleMax
      fld CHT_FLOAT ptr [xdx + 2*sizeof(CHT_FLOAT)*xax + sizeof(CHT_FLOAT)]
      xor ecx, ecx
      fcomi st(0), st(2)
      .if !CARRY?                                       ;Value >= Min
        fcomi st(0), st(1)
        .if CARRY? || ZERO?                             ;Value <= Max
          inc ecx
        .endif
      .endif
      fUnload 3
      .if ecx == 0
        mov [xbx + sizeof(POINT)*xax].POINT.x, CHT_DEC_HIDDEN
        mov [xbx + sizeof(POINT)*xax].POINT.y, CHT_DEC_HIDDEN
      .endif
      inc eax
    .endw
  .endif
  xor eax, eax
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSeries.Draw
; Purpose:    Draw the series representation and create the InfoAreas.
; Arguments:  Arg1: hDC.
; Return:     Nothing.
; Note:       The line and the markers are prepared by DecBuild.

Method ChartPolarSeries.Draw, uses xbx xdi xsi, hDC:HDC
  local hRgn:HRGN, hPrevRgn:HRGN, dHadClipRgn:DWORD, hPrvPen:HPEN, hPrvBrush:HBRUSH
  local dPoints:DWORD, dIndex:DWORD, dLineColor:DWORD, dArgb:DWORD, dBytes:DWORD, Map:CHT_MAP_POLAR
  local pGraphics:POINTER, pGpPen:POINTER, fPenWidth:REAL4, pFirst:POINTER, dChunk:DWORD
  local sdRight:SDWORD, sdBottom:SDWORD, hRectRgn:HRGN, sdLimit:SDWORD

  SetObject xsi
  ExitMethod .if [xsi].dDataCount == 0
  OCall xsi.DpiSync                                     ;Setup sizes => pixels of the current DPI
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartPolarWnd
  assume xdi:$ObjPtr(ChartPolarWnd)

  ;Clip drawing to the plot circle
  mov hPrevRgn, $invoke(CreateRectRgn, 0, 0, 0, 0)      ;GetClipRgn needs an existing region
  mov dHadClipRgn, $32($invoke(GetClipRgn, hDC, hPrevRgn))
  ChtDpiScale 2, xdi                                    ;Cover the pixels of the border ring
  mov [xsi].dMapExtra, eax
  mov ecx, eax
  add eax, [xdi].PlotRect.right
  add ecx, [xdi].PlotRect.bottom
  mov sdRight, eax
  mov sdBottom, ecx
  mov hRgn, $invoke(CreateEllipticRgn, [xdi].PlotRect.left, [xdi].PlotRect.top, sdRight, sdBottom)
  invoke SelectClipRgn, hDC, hRgn

  ;Prepare the line and the markers
  mov [xsi].dMarkerOrder, CHT_MARKERS_FORWARD
  mov [xsi].dSmooth, FALSE
  .ifBitSet [xdi].dFlags, CHT_WND_ANTIALIAS
    .if ([xdi].dGdipStarted != FALSE) && ([xsi].dDataCount <= CHT_AA_MAX_POINTS) && \
        ([xsi].Setup.dLineStyle != PS_NULL)
      mov [xsi].dSmooth, TRUE
    .endif
  .endif
  OCall xsi.DecBuild

  .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION
    .if [xsi].dSmooth != FALSE
      ;Antialiased: build the polyline with sub-pixel coordinates. Consecutive points on the same
      ;pixel are drawn once. One additional point may be needed to close the line.
      m2z dPoints
      mov eax, [xsi].dDataCount
      inc eax
      shl eax, $Log2(sizeof(CHT_POINTF))
      mov dBytes, eax
      OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dBytes
      .if xax != NULL
        OCall xsi.DecGrow, addr [xsi].pMapBuffer, addr [xsi].dMapCapacity, dBytes
      .endif
      .if xax != NULL
        invoke ChtPolarGetMap, xdi, addr Map
        mov eax, [xsi].dDataFrom
        shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
        add xax, [xsi].pData
        mov pFirst, xax
        invoke ChtProcs.pMapPolar, pFirst, [xsi].pDecBuffer, [xsi].dDataCount, addr Map
        invoke ChtProcs.pRoundPoints, [xsi].pDecBuffer, [xsi].pMapBuffer, [xsi].dDataCount
        mov dIndex, 0
        .while TRUE
          mov eax, dIndex
          .break .if eax >= [xsi].dDataCount
          mov xbx, [xsi].pMapBuffer
          lea xbx, [xbx + sizeof(POINT)*xax]
          mov ecx, [xbx].POINT.x
          mov edx, [xbx].POINT.y
          .if (eax == 0) || (ecx != [xbx - sizeof(POINT)].POINT.x) || \
                            (edx != [xbx - sizeof(POINT)].POINT.y)
            mov xbx, [xsi].pDecBuffer
            lea xcx, [xbx + sizeof(CHT_POINTF)*xax]
            mov eax, dPoints
            lea xdx, [xbx + sizeof(CHT_POINTF)*xax]
            m2m DWORD ptr [xdx].CHT_POINTF.x, DWORD ptr [xcx].CHT_POINTF.x, eax
            m2m DWORD ptr [xdx].CHT_POINTF.y, DWORD ptr [xcx].CHT_POINTF.y, eax
            inc dPoints
          .endif
          inc dIndex
        .endw
        .ifBitSet [xsi].dFlags, CHT_SERIES_CLOSED
          .if dPoints > 2
            mov xbx, [xsi].pDecBuffer
            mov edx, dPoints
            mov eax, DWORD ptr [xbx].CHT_POINTF.x
            mov ecx, DWORD ptr [xbx].CHT_POINTF.y
            lea xbx, [xbx + sizeof(CHT_POINTF)*xdx]
            mov DWORD ptr [xbx].CHT_POINTF.x, eax
            mov DWORD ptr [xbx].CHT_POINTF.y, ecx
            inc dPoints
          .endif
        .endif
      .endif
    .else
      m2m dPoints, [xsi].dDecCount, eax
    .endif

    mov eax, $RGB(000,000,000)
    .ifBitSet [xdi].dFlags, CHT_WND_COLOR
      mov eax, [xsi].Setup.LineColor
    .endif
    mov dLineColor, eax

    .if dPoints > 1
      .if [xsi].dSmooth != FALSE
        invoke GdipCreateFromHDC, hDC, addr pGraphics
        .if eax == CHT_GDIP_OK
          invoke GdipSetSmoothingMode, pGraphics, CHT_GDIP_SMOOTHING_AA8X8
          .if eax != CHT_GDIP_OK
            invoke GdipSetSmoothingMode, pGraphics, CHT_GDIP_SMOOTHING_AA
          .endif
          invoke GdipSetClipHrgn, pGraphics, hRgn, CHT_GDIP_COMBINE_REPLACE
          invoke ChtAaPenWidth, [xsi].Setup.dLineWidth, [xdi].dDpi  ;Same width as ChartXYSeries
          mov DWORD ptr fPenWidth, eax
          mov eax, dLineColor
          bswap eax
          shr eax, 8
          or eax, 0FF000000h
          mov dArgb, eax
          invoke GdipCreatePen1, dArgb, fPenWidth, CHT_GDIP_UNIT_PIXEL, addr pGpPen
          .if eax == CHT_GDIP_OK
            mov eax, [xsi].Setup.dLineStyle
            .if (eax != PS_SOLID) && (eax <= PS_DASHDOTDOT)
              invoke GdipSetPenDashStyle, pGpPen, eax
            .else
              invoke GdipSetPenStartCap, pGpPen, CHT_GDIP_LINECAP_ROUND
              invoke GdipSetPenEndCap, pGpPen, CHT_GDIP_LINECAP_ROUND
            .endif
            invoke GdipSetPenLineJoin, pGpPen, CHT_GDIP_LINEJOIN_ROUND

            ;Chunks share their end points. GDI+ gets slow on long polylines.
            m2m pFirst, [xsi].pDecBuffer, xax
            .while dPoints > 1
              mov eax, dPoints
              .if eax > CHT_AA_CHUNK
                mov eax, CHT_AA_CHUNK
              .endif
              mov dChunk, eax
              invoke GdipDrawLines, pGraphics, pGpPen, pFirst, dChunk
              mov eax, dChunk
              dec eax
              sub dPoints, eax
              shl eax, $Log2(sizeof(CHT_POINTF))
              add pFirst, xax
            .endw
            invoke GdipDeletePen, pGpPen
          .endif
          invoke GdipDeleteGraphics, pGraphics
        .endif
      .else
        invoke ChtCreatePen, [xsi].Setup.dLineStyle, [xsi].dPxLineWidth, dLineColor
        mov hPrvPen, $invoke(SelectObject, hDC, xax)
        .if [xsi].Setup.dLineStyle == PS_SOLID
          ;GDI is about 20 times slower if it has to clip the line to a circle => do it only for the
          ;parts of the line near the border
          mov eax, [xdi].sdRadius
          sub eax, [xsi].dPxLineWidth
          sub eax, 2                                    ;Rounding of the coordinates
          mov sdLimit, eax
          mov hRectRgn, $invoke(CreateRectRgn, [xdi].PlotRect.left, [xdi].PlotRect.top, sdRight, sdBottom)
          invoke SelectClipRgn, hDC, hRectRgn
          invoke ChtPolarLine, hDC, [xsi].pDecBuffer, dPoints, addr [xdi].Center, \
                               sdLimit, [xsi].dPxLineWidth, TRUE
          invoke SelectClipRgn, hDC, hRgn
          invoke DeleteObject, hRectRgn
          invoke ChtPolarLine, hDC, [xsi].pDecBuffer, dPoints, addr [xdi].Center, \
                               sdLimit, [xsi].dPxLineWidth, FALSE
        .else
          invoke ChtPolyline, hDC, [xsi].pDecBuffer, dPoints, [xsi].dPxLineWidth, [xsi].Setup.dLineStyle
        .endif
        invoke DeleteObject, $invoke(SelectObject, hDC, hPrvPen)
      .endif
    .endif
  .endif

  ;Draw the markers of all points inside of the radius range
  .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_MARKER
    mov eax, $RGB(000,000,000)
    .ifBitSet [xdi].dFlags, CHT_WND_COLOR
      mov eax, [xsi].Setup.MarkerBorderColor
    .endif
    invoke CreatePen, PS_SOLID, [xsi].dPxMarkerBorderWidth, eax
    mov hPrvPen, $invoke(SelectObject, hDC, xax)
    mov eax, $RGB(255,255,255)
    .ifBitSet [xdi].dFlags, CHT_WND_COLOR
      mov eax, [xsi].Setup.MarkerFillColor
    .endif
    invoke CreateSolidBrush, eax
    mov hPrvBrush, $invoke(SelectObject, hDC, xax)

    OCall xsi.DrawMarkers, hDC
    invoke DeleteObject, $invoke(SelectObject, hDC, hPrvPen)
    invoke DeleteObject, $invoke(SelectObject, hDC, hPrvBrush)
  .endif

  .if dHadClipRgn == 1
    invoke SelectClipRgn, hDC, hPrevRgn
  .else
    invoke SelectClipRgn, hDC, NULL
  .endif
  invoke DeleteObject, hPrevRgn
  invoke DeleteObject, hRgn
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSeries.GetToolTipText
; Purpose:    Return a string with information about a data point.
; Arguments:  Arg1: -> Destination buffer. Max 1024 chars.
;             Arg2: Data index into ChartPolarSeries.
; Return:     Nothing.

Method ChartPolarSeries.GetToolTipText, uses xbx xdi xsi, pBuffer:PSTRING, dDataIndex:DWORD
  local cAngle[20]:CHR, cRadius[20]:CHR

  SetObject xsi
  OCall xsi.ItemAt, 0, dDataIndex
  fld CHT_FLOAT ptr [xax]
  fld CHT_FLOAT ptr [xax + sizeof(CHT_FLOAT)]
  invoke St0ToStr, addr cRadius, 0, 7, f_NOR or f_TRIM
  fUnload
  invoke St0ToStr, addr cAngle, 0, 7, f_NOR or f_TRIM
  fUnload

  mov xcx, [xsi].pOwner
  mov xdx, [xcx].$Obj(Collection).pOwner
  mov xbx, [xdx].$Obj(ChartPolarWnd).ScaleX.pUnit
  mov xdi, [xdx].$Obj(ChartPolarWnd).ScaleY1.pUnit
  invoke wsprintf, pBuffer, $OfsCStr("Series Name: %s", CRLF, "Description: %s", CRLF, \
                                     "  Angle = %s %s", CRLF, "  Radius = %s %s"), \
                   [xsi].pName, [xsi].pDescription, addr cAngle, xbx, addr cRadius, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSeries.Init
; Purpose:    Initialize the ChartPolarSeries object.
; Arguments:  Arg1: -> Owner object = ChartPolarWnd.Data
;             Arg2: Capacity in data points.
; Return:     Nothing.

Method ChartPolarSeries.Init, uses xsi, pOwner:POINTER, dCapacity:DWORD
  SetObject xsi
  ACall xsi.Init, pOwner, dCapacity
  BitClr [xsi].dFlags, CHT_SERIES_USE_Y2                ;There is only one radius scale
MethodEnd
