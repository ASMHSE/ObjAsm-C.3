; ==================================================================================================
; Title:      ChartXYSeries.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of ChartXYSeries objects.
; Notes:      Version 1.0.0, August 2021
;             Version 1.1.0, November 2026
;               - Drawing decimation (DecBuild).
;               - Faster line decimation (X compared with the column range, coordinates per run)
;                 and marker deduplication per marker sized cell.
;             Version 1.2.0, December 2026
;               - Decimated markers are drawn from an exact coverage map (DecStamp).
;             Version 1.3.0, December 2026
;               - Antialiased lines with GDI+ on the non decimated path (CHT_WND_ANTIALIAS).
;             Version 1.4.0, December 2026
;               - DPI awareness. DpiSync scales line width, marker size and marker border width
;                 from 96 DPI to the DPI of the ChartWnd. All drawing uses the dPxXxx values.
;                 Dashed lines wider than 1 pixel stay dashed (ChtCreatePen).
;             Version 1.5.0, December 2026
;               - Sorted lines are decimated with the data summary. All coordinates are calculated by the
;                 kernels (DecMap).
;               - Lines that are not decimated are drawn with a single call too.
;               - Lines wider than 1 pixel are drawn in chunks (ChtPolyline). GDI needs seconds for a single
;                 wide line with some thousand points.
;               - All markers are composed in one bitmap with alpha channel and drawn with one call.
; ==================================================================================================



; ==================================================================================================
;    ChartXYSeries implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      ChtDecEmit
; Purpose:    Append a POINT to the decimated polyline, unless it equals the last one.
;             The buffer must have room for it. Uses eax, ecx and xdx. Expects xsi -> series.
; Arguments:  Arg1: X coordinate.
;             Arg2: Y coordinate.

ChtDecEmit macro sdX:req, sdY:req
  mov eax, sdX
  mov ecx, sdY
  mov edx, [xsi].dDecCount
  shl xdx, $Log2(sizeof(POINT))
  add xdx, [xsi].pDecBuffer
  .if ([xsi].dDecCount == 0) || (eax != [xdx - sizeof(POINT)].POINT.x) || \
                                (ecx != [xdx - sizeof(POINT)].POINT.y)
    mov [xdx].POINT.x, eax
    mov [xdx].POINT.y, ecx
    inc [xsi].dDecCount
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDecCreateDib
; Purpose:    Create a top-down 32 bit DIB section.
; Arguments:  Arg1: Width in pixels.
;             Arg2: Height in pixels.
;             Arg3: -> POINTER receiving the address of the pixels.
; Return:     xax = HBITMAP or 0 if failed.

ChtDecCreateDib proc dWidth:DWORD, dHeight:DWORD, ppBits:POINTER
  local BMI:BITMAPINFO

  mov BMI.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  mov eax, dWidth
  mov BMI.bmiHeader.biWidth, eax
  mov eax, dHeight
  neg eax
  mov BMI.bmiHeader.biHeight, eax                       ;Negative height => top-down
  mov BMI.bmiHeader.biPlanes, 1
  mov BMI.bmiHeader.biBitCount, 32
  mov BMI.bmiHeader.biCompression, BI_RGB
  xor eax, eax
  mov BMI.bmiHeader.biSizeImage, eax
  mov BMI.bmiHeader.biXPelsPerMeter, eax
  mov BMI.bmiHeader.biYPelsPerMeter, eax
  mov BMI.bmiHeader.biClrUsed, eax
  mov BMI.bmiHeader.biClrImportant, eax
  invoke CreateDIBSection, 0, addr BMI, DIB_RGB_COLORS, ppBits, 0, 0
  ret
ChtDecCreateDib endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDecimate
; Purpose:    Simplify a polyline in device coordinates. Consecutive points in the same pixel column
;             or in the same pixel row form a run. Each run is replaced by its first, min, max and
;             last point, so a solid line covers exactly the same pixels. The points can be passed
;             in several chunks, the state is kept in the CHT_DECIMATOR.
; Arguments:  Arg1: -> CHT_DECIMATOR.
;             Arg2: -> POINTs.
;             Arg3: Number of points, 0 = write the last run.
; Return:     Nothing. pOut -> behind the last written POINT.
; Note:       The output never has more points than the input.

ChtDecOut macro sdX:req, sdY:req
  mov eax, sdX
  mov edx, sdY
  mov [xdi].POINT.x, eax
  mov [xdi].POINT.y, edx
  add xdi, sizeof(POINT)
endm

ChtDecimate proc uses xbx xdi xsi pDecimator:POINTER, pPoints:POINTER, dCount:DWORD
  mov xbx, pDecimator
  assume xbx:ptr CHT_DECIMATOR
  mov xsi, pPoints
  mov xdi, [xbx].pOut
  mov ecx, dCount
  test ecx, ecx
  jz @@Flush

  align 16
@@Next:
  mov eax, [xsi].POINT.x
  mov edx, [xsi].POINT.y
  cmp [xbx].dMode, CHT_DECIMATE_COLUMN
  jb @@Single
  ja @@Row
  cmp eax, [xbx].First.x
  jne @@Flush
  mov [xbx].Last.y, edx
  cmp edx, [xbx].sdLow
  jl @@Low
  cmp edx, [xbx].sdHigh
  jle @@Done
  mov [xbx].sdHigh, edx
  jmp @@Done
@@Low:
  mov [xbx].sdLow, edx
  jmp @@Done

@@Row:
  cmp edx, [xbx].First.y
  jne @@Flush
  mov [xbx].Last.x, eax
  cmp eax, [xbx].sdLow
  jl @@LowX
  cmp eax, [xbx].sdHigh
  jle @@Done
  mov [xbx].sdHigh, eax
  jmp @@Done
@@LowX:
  mov [xbx].sdLow, eax
  jmp @@Done

@@Single:
  cmp [xbx].dMode, CHT_DECIMATE_EMPTY
  je @@Start
  .if eax == [xbx].First.x
    cmp edx, [xbx].First.y
    je @@Done                                           ;Same pixel
    cmp [xbx].dMerge, FALSE
    je @@Flush
    mov [xbx].dMode, CHT_DECIMATE_COLUMN
    mov [xbx].Last.y, edx
    mov eax, [xbx].First.y
    .if SDWORD ptr eax > edx
      xchg eax, edx
    .endif
    mov [xbx].sdLow, eax
    mov [xbx].sdHigh, edx
    jmp @@Done
  .elseif edx == [xbx].First.y
    cmp [xbx].dMerge, FALSE
    je @@Flush
    mov [xbx].dMode, CHT_DECIMATE_ROW
    mov [xbx].Last.x, eax
    mov edx, [xbx].First.x
    .if SDWORD ptr eax > edx
      xchg eax, edx
    .endif
    mov [xbx].sdLow, eax
    mov [xbx].sdHigh, edx
    jmp @@Done
  .endif

@@Flush:
  .if [xbx].dMode != CHT_DECIMATE_EMPTY
    ChtDecOut [xbx].First.x, [xbx].First.y
    .if [xbx].dMode == CHT_DECIMATE_COLUMN
      mov eax, [xbx].sdLow
      .if (eax != [xbx].First.y) && (eax != [xbx].Last.y)
        ChtDecOut [xbx].First.x, [xbx].sdLow
      .endif
      mov eax, [xbx].sdHigh
      .if (eax != [xbx].First.y) && (eax != [xbx].Last.y)
        ChtDecOut [xbx].First.x, [xbx].sdHigh
      .endif
      ChtDecOut [xbx].Last.x, [xbx].Last.y
    .elseif [xbx].dMode == CHT_DECIMATE_ROW
      mov eax, [xbx].sdLow
      .if (eax != [xbx].First.x) && (eax != [xbx].Last.x)
        ChtDecOut [xbx].sdLow, [xbx].First.y
      .endif
      mov eax, [xbx].sdHigh
      .if (eax != [xbx].First.x) && (eax != [xbx].Last.x)
        ChtDecOut [xbx].sdHigh, [xbx].First.y
      .endif
      ChtDecOut [xbx].Last.x, [xbx].Last.y
    .endif
    mov [xbx].dMode, CHT_DECIMATE_EMPTY
  .endif
  test ecx, ecx
  jz @@Exit
  mov eax, [xsi].POINT.x
  mov edx, [xsi].POINT.y

@@Start:
  mov [xbx].First.x, eax
  mov [xbx].First.y, edx
  mov [xbx].Last.x, eax
  mov [xbx].Last.y, edx
  mov [xbx].dMode, CHT_DECIMATE_SINGLE

@@Done:
  add xsi, sizeof(POINT)
  dec ecx
  jnz @@Next

@@Exit:
  mov [xbx].pOut, xdi
  assume xbx:NOTHING
  ret
ChtDecimate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtPolyline
; Purpose:    Draw a polyline with the selected pen.
; Arguments:  Arg1: Output device context.
;             Arg2: -> POINTs.
;             Arg3: Number of points.
;             Arg4: Pen width.
;             Arg5: Pen style.
; Return:     Nothing.
; Note:       The time GDI needs for lines wider than 1 pixel grows with the square of the number of
;             points (seconds for some thousand points). They are drawn in chunks that share their end
;             points. These pens have round joins and caps, so the result is the same.

ChtPolyline proc uses xbx hDC:HDC, pPoints:POINTER, dCount:DWORD, dWidth:DWORD, dStyle:DWORD
  local dChunk:DWORD, dItems:DWORD

  .if dWidth <= 1
    .if dCount > 1
      invoke Polyline, hDC, pPoints, dCount
    .endif
  .else
    mov dChunk, CHT_LINE_CHUNK
    .if dStyle != PS_SOLID
      mov dChunk, CHT_LINE_CHUNK_STYLED                 ;The pattern starts again with each chunk
    .endif
    mov xbx, pPoints
    .while dCount > 1
      mov eax, dCount
      .if eax > dChunk
        mov eax, dChunk
      .endif
      mov dItems, eax
      invoke Polyline, hDC, xbx, dItems
      mov eax, dItems
      dec eax
      sub dCount, eax
      lea xbx, [xbx + sizeof(POINT)*xax]
    .endw
  .endif
  ret
ChtPolyline endp

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecBuild
; Purpose:    Build the decimation cache if the chart state changed since the last build.
;             Line: see DecLineSorted and DecLine. The result is pixel identical to drawing all
;                   segments and is drawn with a single Polyline call.
;             Markers: see DecMarkers.
;             Decimation is used when the visible point count exceeds CHT_DEC_LINE_THRESHOLD
;             points per pixel column. Otherwise all points are drawn.
; Arguments:  None.
; Return:     eax = TRUE if the decimated cache has to be drawn, otherwise FALSE.

Method ChartXYSeries.DecBuild, uses xbx xdi xsi
  local dFirst:DWORD, dEnd:DWORD, sdKeyExtra:SDWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  .ifBitSet [xsi].dFlags, CHT_SERIES_USE_Y2
    lea xbx, [xdi].ScaleY2
  .else
    lea xbx, [xdi].ScaleY1
  .endif

  OCall xsi.DecMarkerKey
  mov sdKeyExtra, eax
  OCall xsi.DecCheck, xbx, sdKeyExtra
  .if eax == FALSE
    ;Rebuild the cache
    mov [xsi].dDecCount, 0
    mov [xsi].dDecMarkerCount, 0
    mov [xsi].dDecState, CHT_DEC_DIRECT
    OCall xsi.DecFindRange, addr dFirst, addr dEnd      ;eax = visible points
    mov ecx, [xdi].PlotRect.right
    sub ecx, [xdi].PlotRect.left
    imul ecx, ecx, CHT_DEC_LINE_THRESHOLD
    .if eax > ecx
      mov [xsi].dDecState, CHT_DEC_DECIMATED
      .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION
        .ifBitSet [xsi].dFlags, CHT_SERIES_X_SORTED
          OCall xsi.DecLineSorted, dFirst, dEnd
        .else
          OCall xsi.DecLine, dFirst, dEnd, TRUE
        .endif
        .if eax == FALSE
          mov [xsi].dDecState, CHT_DEC_DIRECT           ;Out of memory => draw all points
        .endif
      .endif
      .if [xsi].dDecState == CHT_DEC_DECIMATED
        .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_MARKER
          OCall xsi.DecMarkers, dFirst, dEnd, TRUE
          .if eax == FALSE
            mov [xsi].dDecState, CHT_DEC_DIRECT
          .endif
        .endif
      .endif
      .if [xsi].dDecState != CHT_DEC_DECIMATED
        mov [xsi].dDecCount, 0
        mov [xsi].dDecMarkerCount, 0
      .endif
    .endif
  .endif

  xor eax, eax
  .if [xsi].dDecState == CHT_DEC_DECIMATED
    inc eax
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecLine
; Purpose:    Create the polyline of a data range in the cache: all points are converted into device
;             coordinates and simplified with ChtDecimate.
; Arguments:  Arg1: First data index.
;             Arg2: End data index (last index + 1).
;             Arg3: TRUE = simplify pixel columns and rows, FALSE = only drop repeated pixels.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
;             dDecLimited is not zero if any coordinate was limited.

Method ChartXYSeries.DecLine, uses xbx xdi xsi, dFirst:DWORD, dEnd:DWORD, dMerge:DWORD
  local Decimator:CHT_DECIMATOR, dPoints:DWORD, dBytes:DWORD, pSource:POINTER

  SetObject xsi
  mov [xsi].dDecCount, 0
  mov [xsi].dDecLimited, 0
  mov Decimator.dMode, CHT_DECIMATE_EMPTY
  m2m Decimator.dMerge, dMerge, eax
  OCall xsi.DecGrow, addr [xsi].pMapBuffer, addr [xsi].dMapCapacity, CHT_DEC_CHUNK*sizeof(POINT)
  .if xax != NULL
    mov xdi, xax
    mov ebx, dFirst
    .while ebx < dEnd
      mov eax, dEnd
      sub eax, ebx
      .if eax > CHT_DEC_CHUNK
        mov eax, CHT_DEC_CHUNK
      .endif
      mov dPoints, eax
      add eax, [xsi].dDecCount
      add eax, 4                                        ;Room for the pending run
      shl eax, $Log2(sizeof(POINT))
      mov dBytes, eax
      OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dBytes
      .if xax == NULL
        mov [xsi].dDecCount, 0
        xor eax, eax
        ExitMethod
      .endif
      mov ecx, [xsi].dDecCount
      lea xax, [xax + sizeof(POINT)*xcx]
      mov Decimator.pOut, xax
      mov eax, ebx
      shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
      add xax, [xsi].pData
      mov pSource, xax
      OCall xsi.DecMap, pSource, dPoints, xdi, FALSE
      or [xsi].dDecLimited, eax
      invoke ChtDecimate, addr Decimator, xdi, dPoints
      add ebx, dPoints
      .if ebx == dEnd
        invoke ChtDecimate, addr Decimator, NULL, 0
      .endif
      mov xax, Decimator.pOut
      sub xax, [xsi].pDecBuffer
      shr xax, $Log2(sizeof(POINT))
      mov [xsi].dDecCount, eax
    .endw
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecLineSorted
; Purpose:    Create the polyline of a data range with ascending X values in the cache. The points
;             of each pixel column are replaced by the first, min, max and last point (in data
;             order). The end of a column is found with a search and min and max with the data
;             summary, so only a small part of the data is read.
; Arguments:  Arg1: First data index.
;             Arg2: End data index (last index + 1).
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method ChartXYSeries.DecLineSorted, uses xbx xdi xsi, dFirst:DWORD, dEnd:DWORD
  local dIndex:DWORD, dStop:DWORD, sdPx:SDWORD, sdPy:SDWORD, dBytes:DWORD, MinMax:CHT_MINMAX

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)
  .ifBitSet [xsi].dFlags, CHT_SERIES_USE_Y2
    lea xbx, [xdi].ScaleY2
  .else
    lea xbx, [xdi].ScaleY1
  .endif

  m2m dIndex, dFirst, eax
  mov eax, dIndex
  .while eax < dEnd
    mov eax, [xsi].dDecCount
    add eax, 4
    shl eax, $Log2(sizeof(POINT))
    mov dBytes, eax
    OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dBytes
    .if xax == NULL
      ExitMethod                                        ;eax = FALSE
    .endif

    ;First point of the column
    mov ecx, dIndex
    shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
    add xcx, [xsi].pData                                ;xcx -> (X, Y)
    ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
    ChtDecToPixY sdPy, <CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]>, xdi, xbx
    ChtDecEmit sdPx, sdPy
    OCall xsi.DecColumnEnd, dIndex, dEnd, sdPx
    mov dStop, eax
    sub eax, dIndex
    .if eax > 2
      OCall xsi.DecMinMax, dIndex, dStop, addr MinMax
      .if (MinMax.dMinIndex != -1) && (MinMax.dMaxIndex != -1)
        mov eax, MinMax.dMinIndex
        .if eax < MinMax.dMaxIndex                      ;Keep the data order of min and max
          ChtDecToPixY sdPy, MinMax.fLow, xdi, xbx
          ChtDecEmit sdPx, sdPy
          ChtDecToPixY sdPy, MinMax.fTop, xdi, xbx
          ChtDecEmit sdPx, sdPy
        .else
          ChtDecToPixY sdPy, MinMax.fTop, xdi, xbx
          ChtDecEmit sdPx, sdPy
          ChtDecToPixY sdPy, MinMax.fLow, xdi, xbx
          ChtDecEmit sdPx, sdPy
        .endif
      .endif
    .endif
    mov ecx, dStop
    dec ecx
    .if ecx != dIndex
      shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
      add xcx, [xsi].pData
      ChtDecToPixY sdPy, <CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]>, xdi, xbx
      ChtDecEmit sdPx, sdPy
    .endif
    mov eax, dStop
    mov dIndex, eax
  .endw
  mov eax, TRUE
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecMap
; Purpose:    Convert data points into device coordinates.
; Arguments:  Arg1: -> Data points.
;             Arg2: Number of points.
;             Arg3: -> POINTs.
;             Arg4: TRUE = the points are marker positions. Markers that must not be drawn get the
;                   coordinate CHT_DEC_HIDDEN.
; Return:     eax = Zero if no coordinate had to be limited.

Method ChartXYSeries.DecMap, uses xdi xsi, pSource:POINTER, dCount:DWORD, pDest:POINTER, dMarkers:DWORD
  local Map:CHT_MAP

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)
  lea xcx, [xdi].ScaleY1
  .ifBitSet [xsi].dFlags, CHT_SERIES_USE_Y2
    lea xcx, [xdi].ScaleY2
  .endif
  fld [xdi].ScaleX.fScaleMin
  fstp Map.r8Min[0]
  fld [xcx].CHT_SCALE_DATA.fScaleMin
  fstp Map.r8Min[sizeof(REAL8)]
  fld [xdi].ScaleX.fScaleFactor
  fstp Map.r8Factor[0]
  fld [xcx].CHT_SCALE_DATA.fScaleFactor
  fstp Map.r8Factor[sizeof(REAL8)]
  m2m Map.sdOrigin[0], [xdi].PlotRect.left, eax
  m2m Map.sdOrigin[sizeof(SDWORD)], [xdi].PlotRect.bottom, eax
  invoke ChtProcs.pMapXY, pSource, pDest, dCount, addr Map
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecMarkerKey
; Purpose:    Combine all marker settings that change the coverage map.
; Arguments:  None.
; Return:     eax = Key.

Method ChartXYSeries.DecMarkerKey
  SetObject xdx
  mov eax, [xdx].Setup.dMarkerShape
  shl eax, 16
  mov ecx, [xdx].dPxMarkerBorderWidth
  shl ecx, 24
  xor eax, ecx
  xor eax, [xdx].dPxMarkerSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      ChtCellTable
; Purpose:    Fill a table with the cell index of each marker position (DecMarkers).

ChtCellTable macro pTable:req, dLimit:req, sdOrigin:req, Edge0:req, Edge1:req, dFactor:req
  mov eax, [xdi].PlotRect.Edge0
  sub eax, dHalf
  sub eax, sdOrigin
  mov dFrom, eax                                      ;;First visible position
  mov eax, [xdi].PlotRect.Edge1
  add eax, dHalf
  sub eax, sdOrigin
  mov dTo, eax                                        ;;Last visible position
  mov xbx, pTable
  xor ecx, ecx
  .while ecx < dLimit
    mov eax, -1
    .if (SDWORD ptr ecx >= dFrom) && (SDWORD ptr ecx <= dTo)
      mov eax, ecx
      sub eax, dFrom
      xor edx, edx
      div dCell
      imul eax, dFactor
    .endif
    mov [xbx + sizeof(DWORD)*xcx], eax
    inc ecx
  .endw
endm

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecMarkers
; Purpose:    Create the list of all visible markers (pDecMarkers) and, if there are many of them,
;             an exact coverage map with the pixels of all markers.
;             The marker is rendered once with GDI (DecShape). These pixels are then copied into the
;             map at the position of every visible data point. The points are walked beginning with
;             the topmost marker and only empty map pixels are changed. A marker whose center pixel
;             already got a marker is completely hidden and skipped.
;             The list is walked in the opposite direction (drawing order), because the InfoAreas
;             are searched from the last to the first one.
; Arguments:  Arg1: First data index.
;             Arg2: End data index (last index + 1).
;             Arg3: TRUE = only the first marker found in each marker sized cell gets into the list.
;                   All other markers overlap it at least partially. This bounds the number of
;                   InfoAreas and GDI calls. All data points contribute to the coverage map.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
;             dStampValid = TRUE if there is a coverage map.
; Note:       dMarkerOrder = CHT_MARKERS_BACKWARD: the first data point is drawn last (topmost).

Method ChartXYSeries.DecMarkers, uses xbx xdi xsi, dFirst:DWORD, dEnd:DWORD, dUnique:DWORD
  local dWidth:DWORD, dHeight:DWORD, dHalf:DWORD, dCell:DWORD, dCellW:DWORD, dCells:DWORD, dUsed:DWORD
  local sdOrgX:SDWORD, sdOrgY:SDWORD, dLimX:DWORD, dLimY:DWORD, dStride:DWORD, dMapSize:DWORD
  local sdPosX:SDWORD, sdPosY:SDWORD, dBytes:DWORD, dPass:DWORD, dPasses:DWORD, dForward:DWORD
  local dFrom:DWORD, dTo:DWORD, dPoints:DWORD, dIndex:DWORD, dCounter:DWORD, dMapPos:DWORD, dStep:DWORD
  local dShapeSize:DWORD, dShapeRow:DWORD, dShapeCtr:DWORD, pShape:POINTER, pMap:POINTER, pSource:POINTER
  local pWork:POINTER, pCellsX:POINTER, pCellsY:POINTER, pCellBits:POINTER, pCenters:POINTER
  local PntLast:POINT, xSize:XWORD, dResult:DWORD

  SetObject xsi
  mov [xsi].dStampValid, FALSE
  mov [xsi].dDecMarkerCount, 0
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  mov eax, [xdi].PlotRect.right
  sub eax, [xdi].PlotRect.left
  mov ecx, [xdi].PlotRect.bottom
  sub ecx, [xdi].PlotRect.top
  .if (SDWORD ptr eax <= 0) || (SDWORD ptr ecx <= 0)
    mov eax, TRUE                                       ;Nothing visible
    ExitMethod
  .endif
  add eax, [xsi].dMapExtra
  add ecx, [xsi].dMapExtra
  mov dWidth, eax
  mov dHeight, ecx
  mov eax, [xsi].dPxMarkerSize
  mov ecx, eax
  .if ecx == 0
    inc ecx
  .endif
  mov dCell, ecx
  shr eax, 1
  mov dHalf, eax

  OCall xsi.DecGrow, addr [xsi].pMapBuffer, addr [xsi].dMapCapacity, CHT_DEC_CHUNK*sizeof(POINT)
  .if xax == NULL
    ExitMethod                                          ;eax = FALSE
  .endif

  ;The markers of more points can reach into the plot area
  .if [xsi].dMarkerOrder == CHT_MARKERS_BACKWARD        ;The X values of a polar chart are angles
    OCall xsi.DecWiden, addr dFirst, addr dEnd, dHalf, dHalf
  .endif

  mov dUsed, 0
  mov dCells, -1                                        ;Number of used cells is unknown
  mov dResult, TRUE
  mov pWork, NULL
  mov dPass, 1                                          ;Pass 0: map, pass 1: list
  mov dShapeRow, 0
  mov eax, dHalf
  inc eax
  mov dShapeCtr, eax                                    ;Values without coverage map
  mov eax, dCell
  add eax, 2
  mov dShapeSize, eax
  mov eax, dEnd
  sub eax, dFirst
  .if (eax >= CHT_DEC_STAMP_MIN) && ([xsi].dPxMarkerSize != 0)
    OCall xsi.DecShape                                  ;Render the marker
    .if eax != FALSE
      mov dPass, 0
      m2m dShapeSize, [xsi].dShapeSize, eax
      m2m dShapeRow, [xsi].dShapeRow, eax
      m2m dShapeCtr, [xsi].dShapeCtr, eax
      m2m pShape, [xsi].pShape, xax
    .endif
  .endif

  ;The map has a margin on all sides, so that no marker has to be clipped. Positions relative to
  ;(sdOrgX, sdOrgY) are the top left corners of the markers in the map.
  mov eax, dShapeSize
  mov ecx, dShapeCtr
  mov edx, [xdi].PlotRect.left
  add edx, ecx
  sub edx, eax
  mov sdOrgX, edx
  mov edx, [xdi].PlotRect.top
  add edx, ecx
  sub edx, eax
  mov sdOrgY, edx
  mov edx, dWidth
  add edx, eax
  mov dLimX, edx
  mov edx, dHeight
  add edx, eax
  mov dLimY, edx
  add edx, eax                                          ;Rows of the map
  mov ecx, dLimX
  add ecx, dShapeRow
  add ecx, 15
  and ecx, not 15
  mov dStride, ecx
  imul ecx, edx
  mov dMapSize, ecx

  .if dPass == 0
    ;(Re)allocate the map if the size changed
    mov eax, dWidth
    mov ecx, dHeight
    mov edx, dMapSize
    .if (eax != [xsi].dStampW) || (ecx != [xsi].dStampH) || (edx != [xsi].dStampBytes) || \
        ([xsi].pStampCodes == NULL)
      OCall xsi.DecStampFree
      mov eax, dMapSize
      mov xSize, xax
      MemAlloc xSize
      .if xax == NULL
        mov dPass, 1                                    ;Out of memory => draw the markers
      .else
        mov [xsi].pStampCodes, xax
        m2m [xsi].dStampW, dWidth, eax
        m2m [xsi].dStampH, dHeight, eax
        m2m [xsi].dStampBytes, dMapSize, eax
      .endif
    .endif
    m2m [xsi].dStampStride, dStride, eax
    m2m [xsi].dStampMargin, dShapeSize, eax
    m2m pMap, [xsi].pStampCodes, xax
  .endif

  ;Working memory: cell index of each column and row (DWORDs), used cells (bits), positions of the
  ;map that already got a marker (bits)
  mov eax, dLimX
  add eax, dCell
  xor edx, edx
  div dCell
  inc eax
  mov dCellW, eax                                       ;Cells per row
  mov eax, dLimY
  add eax, dCell
  xor edx, edx
  div dCell
  inc eax
  mul dCellW
  shr eax, 5
  add eax, 2
  shl eax, 2
  mov dBytes, eax                                       ;Size of the cell bits
  mov ecx, dLimX
  add ecx, dLimY
  lea eax, [eax + sizeof(DWORD)*ecx]
  mov ecx, dMapSize
  shr ecx, 5
  add ecx, 2
  lea eax, [eax + sizeof(DWORD)*ecx]
  mov xSize, xax
  MemAlloc xSize, MEM_INIT_ZERO
  .if xax == NULL
    ExitMethod                                          ;eax = FALSE
  .endif
  mov pWork, xax
  mov pCellsX, xax
  mov ecx, dLimX
  lea xax, [xax + sizeof(DWORD)*xcx]
  mov pCellsY, xax
  mov ecx, dLimY
  lea xax, [xax + sizeof(DWORD)*xcx]
  mov pCellBits, xax
  mov ecx, dBytes
  add xax, xcx
  mov pCenters, xax

  ;A marker is visible if its square touches the plot area. The cell grid begins with the first
  ;visible position. Positions without cell are -1.
  ChtCellTable pCellsX, dLimX, sdOrgX, left, right,  1
  ChtCellTable pCellsY, dLimY, sdOrgY, top,  bottom, dCellW

  .if dPass == 0
    invoke MemZero, pMap, dMapSize
  .endif

  .while dPass < 2
    ;Walk direction
    mov eax, [xsi].dMarkerOrder                         ;CHT_MARKERS_BACKWARD = 0
    .if dPass == 0
      xor eax, 1
    .endif
    mov dForward, eax
    mov PntLast.x, CHT_DEC_HIDDEN
    mov PntLast.y, CHT_DEC_HIDDEN
    m2m dFrom, dFirst, eax
    m2m dTo, dEnd, eax

    .while TRUE
      ;Convert the next chunk
      mov eax, dTo
      sub eax, dFrom
      .break .if ZERO? || CARRY?
      .if eax > CHT_DEC_CHUNK
        mov eax, CHT_DEC_CHUNK
      .endif
      mov dPoints, eax
      .if dForward != FALSE
        mov ecx, dFrom
        mov dIndex, ecx
        add dFrom, eax
      .else
        mov ecx, dTo
        sub ecx, eax
        mov dTo, ecx
        add eax, ecx
        dec eax
        mov dIndex, eax
      .endif
      shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
      add xcx, [xsi].pData
      mov pSource, xcx
      OCall xsi.DecMap, pSource, dPoints, [xsi].pMapBuffer, TRUE
      mov xbx, [xsi].pMapBuffer
      mov dStep, sizeof(POINT)
      .if dForward == FALSE
        mov eax, dPoints
        dec eax
        lea xbx, [xbx + sizeof(POINT)*xax]              ;Begin with the last point
      .endif
      m2m dCounter, dPoints, eax

      .if dPass == 0
        ;Copy the markers into the map -------------------------------------------------------------
        .repeat
          mov eax, [xbx].POINT.x
          sub eax, sdOrgX
          cmp eax, dLimX
          jae @@NextStamp
          mov ecx, [xbx].POINT.y
          sub ecx, sdOrgY
          cmp ecx, dLimY
          jae @@NextStamp
          imul ecx, dStride
          add ecx, eax                                  ;ecx = map position
          mov dMapPos, ecx
          mov eax, ecx
          shr eax, 5
          shl eax, 2
          add xax, pCenters
          mov edx, [xax]
          bts edx, ecx
          jc @@NextStamp                                ;Hidden
          mov [xax], edx
          .if dUnique != FALSE
            ;Count the used cells
            mov eax, [xbx].POINT.x
            sub eax, sdOrgX
            mov xdx, pCellsX
            mov ecx, [xdx + sizeof(DWORD)*xax]
            mov eax, [xbx].POINT.y
            sub eax, sdOrgY
            mov xdx, pCellsY
            mov eax, [xdx + sizeof(DWORD)*xax]
            .if (eax != -1) && (ecx != -1)
              add ecx, eax
              mov eax, ecx
              shr eax, 5
              shl eax, 2
              add xax, pCellBits
              mov edx, [xax]
              bts edx, ecx
              .if !CARRY?
                mov [xax], edx
                inc dUsed
              .endif
            .endif
          .endif
          mov eax, dMapPos
          add xax, pMap
          mov xcx, xax
          invoke ChtProcs.pStamp, xcx, dStride, pShape, [xsi].dShapeSize, dShapeRow
        @@NextStamp:
          .if dForward != FALSE
            add xbx, sizeof(POINT)
          .else
            sub xbx, sizeof(POINT)
          .endif
          dec dCounter
        .until ZERO?

      .else
        ;Add the markers to the list ---------------------------------------------------------------
        mov eax, dPoints
        add eax, [xsi].dDecMarkerCount
        imul eax, eax, sizeof(CHT_DEC_MARKER)
        mov dBytes, eax
        OCall xsi.DecGrow, addr [xsi].pDecMarkers, addr [xsi].dDecMarkerCapacity, dBytes
        .if xax == NULL
          mov dResult, FALSE
          .break
        .endif
        .repeat
          mov eax, [xbx].POINT.x
          sub eax, sdOrgX
          cmp eax, dLimX
          jae @@NextMarker
          mov xdx, pCellsX
          mov ecx, [xdx + sizeof(DWORD)*xax]
          mov eax, [xbx].POINT.y
          sub eax, sdOrgY
          cmp eax, dLimY
          jae @@NextMarker
          mov xdx, pCellsY
          mov eax, [xdx + sizeof(DWORD)*xax]
          cmp eax, -1
          je @@NextMarker                               ;Not visible
          cmp ecx, -1
          je @@NextMarker
          .if dUnique != FALSE
            ;Check if this cell already has a marker
            add ecx, eax
            mov eax, ecx
            shr eax, 5
            shl eax, 2
            add xax, pCellBits
            mov edx, [xax]
            bts edx, ecx
            jc @@NextMarker
            mov [xax], edx
          .elseif [xsi].dMarkerOrder == CHT_MARKERS_FORWARD
            ;Skip consecutive markers at the same position
            mov eax, [xbx].POINT.x
            mov ecx, [xbx].POINT.y
            .if (eax == PntLast.x) && (ecx == PntLast.y)
              jmp @@NextMarker
            .endif
            mov PntLast.x, eax
            mov PntLast.y, ecx
          .endif
          mov eax, [xsi].dDecMarkerCount
          imul eax, eax, sizeof(CHT_DEC_MARKER)
          add xax, [xsi].pDecMarkers
          m2m [xax].CHT_DEC_MARKER.Center.x, [xbx].POINT.x, ecx
          m2m [xax].CHT_DEC_MARKER.Center.y, [xbx].POINT.y, ecx
          m2m [xax].CHT_DEC_MARKER.dDataIndex, dIndex, ecx
          inc [xsi].dDecMarkerCount
          mov eax, [xsi].dDecMarkerCount
          .if eax == dCells
            mov dCounter, 1                             ;All cells have a marker => finish
            m2m dFrom, dTo, eax
          .endif
        @@NextMarker:
          .if dForward != FALSE
            add xbx, sizeof(POINT)
            inc dIndex
          .else
            sub xbx, sizeof(POINT)
            dec dIndex
          .endif
          dec dCounter
        .until ZERO?
      .endif
    .endw

    .if dPass == 0
      mov [xsi].dStampValid, TRUE
      mov [xsi].dStampDirty, TRUE
      .if dUnique != FALSE
        m2m dCells, dUsed, eax
        .if eax == 0
          inc dPass                                     ;Nothing visible
        .else
          ;Reset the used cells
          mov xax, pCenters
          sub xax, pCellBits
          mov dBytes, eax
          invoke MemZero, pCellBits, dBytes
        .endif
      .endif
    .endif
    inc dPass
  .endw

  MemFree pWork
  mov eax, dResult
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecShape
; Purpose:    Render one marker with GDI (DrawMarkerAt) to get its exact pixels.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
;             pShape -> One BYTE per pixel: 0 = empty, 1 = border, 2 = fill.
;             dShapeSize = Number of rows, dShapeRow = BYTEs per row, dShapeCtr = marker center.

Method ChartXYSeries.DecShape, uses xbx xdi xsi
  local dKey:DWORD, dSize:DWORD, dRow:DWORD, dBytes:DWORD, dCounter:DWORD
  local hShapeDC:HDC, hShapeBmp:HBITMAP, pBits:POINTER, hPrevBmp:HBITMAP
  local hPen:HPEN, hBrush:HBRUSH, hPrevPen:HPEN, hPrevBrush:HBRUSH

  SetObject xsi
  OCall xsi.DecMarkerKey
  mov dKey, eax
  .if ([xsi].pShape == NULL) || (eax != [xsi].dShapeKey)
    mov eax, [xsi].dPxMarkerSize
    mov ecx, [xsi].dPxMarkerBorderWidth
    lea eax, [eax + 2*ecx + 4]                          ;Marker, border and a safety margin
    mov dSize, eax
    lea ecx, [eax + 15]
    and ecx, not 15
    mov dRow, ecx
    imul eax, ecx
    mov dBytes, eax
    mov [xsi].dShapeKey, -1
    OCall xsi.DecGrow, addr [xsi].pShape, addr [xsi].dShapeCapacity, dBytes
    .if xax == NULL
      ExitMethod                                        ;eax = FALSE
    .endif
    mov hShapeBmp, $invoke(ChtDecCreateDib, dRow, dSize, addr pBits)
    .if xax == 0
      ExitMethod
    .endif
    mov hShapeDC, $invoke(CreateCompatibleDC, 0)
    mov hPrevBmp, $invoke(SelectObject, hShapeDC, hShapeBmp)
    invoke GdiFlush
    mov eax, dBytes
    shl eax, 2
    mov dCounter, eax
    invoke MemZero, pBits, dCounter
    ;Border = red, fill = green
    mov hPen, $invoke(CreatePen, PS_SOLID, [xsi].dPxMarkerBorderWidth, $RGB(255,000,000))
    mov hPrevPen, $invoke(SelectObject, hShapeDC, hPen)
    mov hBrush, $invoke(CreateSolidBrush, $RGB(000,255,000))
    mov hPrevBrush, $invoke(SelectObject, hShapeDC, hBrush)
    mov ebx, dSize
    shr ebx, 1
    mov [xsi].dShapeCtr, ebx
    OCall xsi.DrawMarkerAt, hShapeDC, ebx, ebx
    invoke GdiFlush
    invoke SelectObject, hShapeDC, hPrevPen
    invoke DeleteObject, hPen
    invoke SelectObject, hShapeDC, hPrevBrush
    invoke DeleteObject, hBrush

    ;Convert the pixels
    mov xbx, pBits
    mov xdi, [xsi].pShape
    mov ecx, dBytes
    .repeat
      mov eax, [xbx]                                    ;DIB pixel = 00RRGGBBh
      xor edx, edx
      .if eax & 00FFFFFFh
        mov edx, 2                                      ;Green => fill
        .if eax & 00FF0000h                             ;Red => border
          mov edx, 1
        .endif
      .endif
      mov [xdi], dl
      add xbx, sizeof(DWORD)
      inc xdi
      dec ecx
    .until ZERO?
    invoke SelectObject, hShapeDC, hPrevBmp
    invoke DeleteDC, hShapeDC
    invoke DeleteObject, hShapeBmp
    m2m [xsi].dShapeSize, dSize, eax
    m2m [xsi].dShapeRow, dRow, eax
    m2m [xsi].dShapeKey, dKey, eax
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecStampBlit
; Purpose:    Copy the marker coverage map onto the chart. The map is converted into a DIB with an
;             alpha channel (marker colors, transparent elsewhere). A single AlphaBlend is much
;             faster than 2 BitBlt calls with SRCAND and SRCPAINT.
;             The DIB is only refilled when the map or the colors changed.
; Arguments:  Arg1: Output device context.
; Return:     Nothing. On failure dStampValid is set to FALSE, so the caller draws the markers.

Method ChartXYSeries.DecStampBlit, uses xbx xdi xsi, hDC:HDC
  local dBorderPix:DWORD, dFillPix:DWORD, hTmpDC:HDC, hPrevBmp:HBITMAP, dCount:DWORD
  local Fill:CHT_FILL, Blend:BLENDFUNCTION

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  ;Same colors as the direct marker drawing, converted from 00BBGGRRh into 00RRGGBBh
  .ifBitSet [xdi].dFlags, CHT_WND_COLOR
    mov eax, [xsi].Setup.MarkerBorderColor
    mov ecx, [xsi].Setup.MarkerFillColor
  .else
    mov eax, $RGB(000,000,000)
    mov ecx, $RGB(255,255,255)
  .endif
  bswap eax
  shr eax, 8
  or eax, 0FF000000h                                    ;Opaque
  mov dBorderPix, eax
  bswap ecx
  shr ecx, 8
  or ecx, 0FF000000h
  mov dFillPix, ecx

  ;Create the DIB on first use
  .if [xsi].hStampOver == 0
    mov [xsi].hStampOver, $invoke(ChtDecCreateDib, [xsi].dStampW, [xsi].dStampH, \
                                                   addr [xsi].pStampOverBits)
    mov [xsi].dStampDirty, TRUE
  .endif
  .if [xsi].hStampOver == 0
    mov [xsi].dStampValid, FALSE                        ;Out of resources => draw the markers
    ExitMethod
  .endif

  ;Refill the DIB if needed
  mov eax, dBorderPix
  mov ecx, dFillPix
  .if ([xsi].dStampDirty != FALSE) || (eax != [xsi].dStampBorderPix) || \
      (ecx != [xsi].dStampFillPix)
    mov [xsi].dStampBorderPix, eax
    mov [xsi].dStampFillPix, ecx
    invoke GdiFlush
    m2m Fill.pPixels, [xsi].pStampOverBits, xax
    m2m Fill.dBorderPix, dBorderPix, eax
    m2m Fill.dFillPix, dFillPix, eax
    ;The map has a margin on all sides
    mov eax, [xsi].dStampStride
    inc eax
    mul [xsi].dStampMargin
    mov xbx, [xsi].pStampCodes
    add xbx, xax
    m2m dCount, [xsi].dStampH, eax
    .while dCount != 0
      invoke ChtProcs.pFillCodes, xbx, addr Fill, [xsi].dStampW
      mov eax, [xsi].dStampStride
      add xbx, xax
      dec dCount
    .endw
    mov [xsi].dStampDirty, FALSE
  .endif

  ;Combine with the chart
  mov hTmpDC, $invoke(CreateCompatibleDC, hDC)
  mov hPrevBmp, $invoke(SelectObject, hTmpDC, [xsi].hStampOver)
  mov Blend.BlendOp, AC_SRC_OVER
  mov Blend.BlendFlags, 0
  mov Blend.SourceConstantAlpha, 255
  mov Blend.AlphaFormat, AC_SRC_ALPHA
  invoke GdiAlphaBlend, hDC, [xdi].PlotRect.left, [xdi].PlotRect.top, [xsi].dStampW, [xsi].dStampH, \
                        hTmpDC, 0, 0, [xsi].dStampW, [xsi].dStampH, Blend
  invoke SelectObject, hTmpDC, hPrevBmp
  invoke DeleteDC, hTmpDC
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecStampFree
; Purpose:    Release the marker coverage map and its DIB.
; Arguments:  None.
; Return:     Nothing.

Method ChartXYSeries.DecStampFree, uses xsi
  SetObject xsi
  .if [xsi].pStampCodes != NULL
    MemFree [xsi].pStampCodes
    mov [xsi].pStampCodes, NULL
  .endif
  .if [xsi].hStampOver != 0
    invoke DeleteObject, [xsi].hStampOver
    mov [xsi].hStampOver, 0
    mov [xsi].pStampOverBits, NULL
  .endif
  mov [xsi].dStampW, 0
  mov [xsi].dStampH, 0
  mov [xsi].dStampBytes, 0
  mov [xsi].dStampValid, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.Done
; Purpose:    Finalize the ChartXYSeries object.
; Arguments:  None.
; Return:     Nothing.

Method ChartXYSeries.Done, uses xsi
  SetObject xsi
  OCall xsi.DecStampFree
  MemFree [xsi].pAaBuffer, MEM_SAFE_FREE
  mov [xsi].pAaBuffer, NULL
  mov [xsi].dAaCapacity, 0
  MemFree [xsi].pMapBuffer, MEM_SAFE_FREE
  mov [xsi].pMapBuffer, NULL
  mov [xsi].dMapCapacity, 0
  MemFree [xsi].pShape, MEM_SAFE_FREE
  mov [xsi].pShape, NULL
  mov [xsi].dShapeCapacity, 0
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DpiSync
; Purpose:    Scale the Setup sizes, given in pixels at 96 DPI, to the DPI of the owner ChartWnd.
;             Results: dPxLineWidth, dPxMarkerSize and dPxMarkerBorderWidth.
; Arguments:  None.
; Return:     Nothing.
; Note:       An odd marker size stays odd, so that the marker remains centered on its point.

Method ChartXYSeries.DpiSync, uses xdi xsi
  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  ChtDpiScale [xsi].Setup.dLineWidth, xdi
  mov [xsi].dPxLineWidth, eax
  ChtDpiScale [xsi].Setup.dMarkerBorderWidth, xdi
  mov [xsi].dPxMarkerBorderWidth, eax
  ChtDpiScale [xsi].Setup.dMarkerSize, xdi
  .if [xsi].Setup.dMarkerSize & 1
    or eax, 1
  .endif
  mov [xsi].dPxMarkerSize, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DrawMarkerAt
; Purpose:    Display a marker at a specific position.
; Arguments:  Arg1: Output device context.
;             Arg3: Marker center position X.
;             Arg4: Marker center position Y.
; Return:     Nothing.

Method ChartXYSeries.DrawMarkerAt, uses xbx xsi, hDC:HDC, sdPosX:SDWORD, sdPosY:SDWORD
  local Pos:RECT, PolyPnts[16]:POINT

  SetObject xsi
  .if [xsi].dPxMarkerSize != 0
    .if [xsi].Setup.dMarkerShape == CHTXY_MARKER_SQUARE
      mov edx, [xsi].dPxMarkerSize
      mov eax, edx
      shr eax, 1
      mov ecx, sdPosX
      sub ecx, eax
      mov Pos.left, ecx
      add ecx, edx
      mov Pos.right, ecx
      mov ecx, sdPosY
      sub ecx, eax
      mov Pos.top, ecx
      add ecx, edx
      mov Pos.bottom, ecx
      invoke Rectangle, hDC, Pos.left, Pos.top, Pos.right, Pos.bottom

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_RECT_VER
      mov edx, [xsi].dPxMarkerSize
      mov eax, edx
      shr eax, 1
      mov ecx, sdPosY
      sub ecx, eax
      mov Pos.top, ecx
      add ecx, edx
      mov Pos.bottom, ecx
      shr edx, 1
      shr eax, 1
      mov ecx, sdPosX
      sub ecx, eax
      mov Pos.left, ecx
      add ecx, edx
      mov Pos.right, ecx
      invoke Rectangle, hDC, Pos.left, Pos.top, Pos.right, Pos.bottom

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_RECT_HOR
      mov edx, [xsi].dPxMarkerSize
      mov eax, edx
      shr eax, 1
      mov ecx, sdPosX
      sub ecx, eax
      mov Pos.left, ecx
      add ecx, edx
      mov Pos.right, ecx
      shr edx, 1
      shr eax, 1
      mov ecx, sdPosY
      sub ecx, eax
      mov Pos.top, ecx
      add ecx, edx
      mov Pos.bottom, ecx
      invoke Rectangle, hDC, Pos.left, Pos.top, Pos.right, Pos.bottom

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_CIRCLE
      mov edx, [xsi].dPxMarkerSize
      mov eax, edx
      shr eax, 1
      mov ecx, sdPosX
      sub ecx, eax
      mov Pos.left, ecx
      add ecx, edx
      mov Pos.right, ecx
      mov ecx, sdPosY
      sub ecx, eax
      mov Pos.top, ecx
      add ecx, edx
      mov Pos.bottom, ecx
      invoke Ellipse, hDC, Pos.left, Pos.top, Pos.right, Pos.bottom

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_ELLIPSE_VER
      mov edx, [xsi].dPxMarkerSize
      mov eax, edx
      shr eax, 1
      mov ecx, sdPosY
      sub ecx, eax
      mov Pos.top, ecx
      add ecx, edx
      mov Pos.bottom, ecx
      shr edx, 1
      shr eax, 1
      mov ecx, sdPosX
      sub ecx, eax
      mov Pos.left, ecx
      add ecx, edx
      mov Pos.right, ecx
      invoke Ellipse, hDC, Pos.left, Pos.top, Pos.right, Pos.bottom

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_ELLIPSE_HOR
      mov edx, [xsi].dPxMarkerSize
      mov eax, edx
      shr eax, 1
      mov ecx, sdPosX
      sub ecx, eax
      mov Pos.left, ecx
      add ecx, edx
      mov Pos.right, ecx
      shr edx, 1
      shr eax, 1
      mov ecx, sdPosY
      sub ecx, eax
      mov Pos.top, ecx
      add ecx, edx
      mov Pos.bottom, ecx
      invoke Ellipse, hDC, Pos.left, Pos.top, Pos.right, Pos.bottom

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_RHOMBUS
      lea xbx, PolyPnts
      mov eax, sdPosX
      mov [xbx + 0*sizeof(POINT)].POINT.x, eax
      mov [xbx + 2*sizeof(POINT)].POINT.x, eax
      mov ecx, sdPosY
      mov [xbx + 1*sizeof(POINT)].POINT.y, ecx
      mov [xbx + 3*sizeof(POINT)].POINT.y, ecx
      mov edx, [xsi].dPxMarkerSize
      shr edx, 1
      sub eax, edx
      mov [xbx + 3*sizeof(POINT)].POINT.x, eax
      add eax, [xsi].dPxMarkerSize
      dec eax
      mov [xbx + 1*sizeof(POINT)].POINT.x, eax
      sub ecx, edx
      mov [xbx + 0*sizeof(POINT)].POINT.y, ecx
      add ecx, [xsi].dPxMarkerSize
      dec ecx
      mov [xbx + 2*sizeof(POINT)].POINT.y, ecx
      invoke Polygon, hDC, xbx, 4

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_RHOMBUS_HOR
      lea xbx, PolyPnts
      mov eax, sdPosX
      mov [xbx + 0*sizeof(POINT)].POINT.x, eax
      mov [xbx + 2*sizeof(POINT)].POINT.x, eax
      mov ecx, sdPosY
      mov [xbx + 1*sizeof(POINT)].POINT.y, ecx
      mov [xbx + 3*sizeof(POINT)].POINT.y, ecx
      mov edx, [xsi].dPxMarkerSize
      shr edx, 1
      sub eax, edx
      mov [xbx + 3*sizeof(POINT)].POINT.x, eax
      add eax, [xsi].dPxMarkerSize
      dec eax
      mov [xbx + 1*sizeof(POINT)].POINT.x, eax
      mov eax, edx
      shr edx, 1
      sub ecx, edx
      mov [xbx + 0*sizeof(POINT)].POINT.y, ecx
      add ecx, eax
      dec ecx
      mov [xbx + 2*sizeof(POINT)].POINT.y, ecx
      invoke Polygon, hDC, xbx, 4

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_RHOMBUS_VER
      lea xbx, PolyPnts
      mov eax, sdPosX
      mov [xbx + 0*sizeof(POINT)].POINT.x, eax
      mov [xbx + 2*sizeof(POINT)].POINT.x, eax
      mov ecx, sdPosY
      mov [xbx + 1*sizeof(POINT)].POINT.y, ecx
      mov [xbx + 3*sizeof(POINT)].POINT.y, ecx
      mov edx, [xsi].dPxMarkerSize
      shr edx, 1
      sub ecx, edx
      mov [xbx + 0*sizeof(POINT)].POINT.y, ecx
      add ecx, [xsi].dPxMarkerSize
      dec ecx
      mov [xbx + 2*sizeof(POINT)].POINT.y, ecx
      mov ecx, edx
      shr edx, 1
      sub eax, edx
      mov [xbx + 3*sizeof(POINT)].POINT.x, eax
      add eax, ecx
      dec eax
      mov [xbx + 1*sizeof(POINT)].POINT.x, eax

      invoke Polygon, hDC, xbx, 4

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_CROSS
      lea xbx, PolyPnts
      mov eax, sdPosX
      mov [xbx + 00*sizeof(POINT)].POINT.x, eax
      mov [xbx + 06*sizeof(POINT)].POINT.x, eax
      mov ecx, sdPosY
      mov [xbx + 03*sizeof(POINT)].POINT.y, ecx
      mov [xbx + 09*sizeof(POINT)].POINT.y, ecx
      mov edx, [xsi].dPxMarkerSize
      shr edx, 1
      sub eax, edx
      mov [xbx + 08*sizeof(POINT)].POINT.x, eax
      mov [xbx + 10*sizeof(POINT)].POINT.x, eax
      add eax, [xsi].dPxMarkerSize
      dec eax
      mov [xbx + 02*sizeof(POINT)].POINT.x, eax
      mov [xbx + 04*sizeof(POINT)].POINT.x, eax
      sub ecx, edx
      mov [xbx + 01*sizeof(POINT)].POINT.y, ecx
      mov [xbx + 11*sizeof(POINT)].POINT.y, ecx
      add ecx, [xsi].dPxMarkerSize
      dec ecx
      mov [xbx + 05*sizeof(POINT)].POINT.y, ecx
      mov [xbx + 07*sizeof(POINT)].POINT.y, ecx
      mov ecx, edx
      shr edx, 1
      mov eax, sdPosX
      sub eax, edx
      mov [xbx + 07*sizeof(POINT)].POINT.x, eax
      mov [xbx + 09*sizeof(POINT)].POINT.x, eax
      mov [xbx + 11*sizeof(POINT)].POINT.x, eax
      add eax, ecx
      mov [xbx + 01*sizeof(POINT)].POINT.x, eax
      mov [xbx + 03*sizeof(POINT)].POINT.x, eax
      mov [xbx + 05*sizeof(POINT)].POINT.x, eax
      mov eax, sdPosY
      sub eax, edx
      mov [xbx + 00*sizeof(POINT)].POINT.y, eax
      mov [xbx + 02*sizeof(POINT)].POINT.y, eax
      mov [xbx + 10*sizeof(POINT)].POINT.y, eax
      add eax, ecx
      mov [xbx + 04*sizeof(POINT)].POINT.y, eax
      mov [xbx + 06*sizeof(POINT)].POINT.y, eax
      mov [xbx + 08*sizeof(POINT)].POINT.y, eax

      invoke Polygon, hDC, xbx, 12

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_STAR_4
      lea xbx, PolyPnts
      mov eax, sdPosX
      mov [xbx + 00*sizeof(POINT)].POINT.x, eax
      mov [xbx + 04*sizeof(POINT)].POINT.x, eax
      mov ecx, sdPosY
      mov [xbx + 02*sizeof(POINT)].POINT.y, ecx
      mov [xbx + 06*sizeof(POINT)].POINT.y, ecx
      mov edx, [xsi].dPxMarkerSize
      shr edx, 1
      sub eax, edx
      mov [xbx + 06*sizeof(POINT)].POINT.x, eax
      add eax, [xsi].dPxMarkerSize
      dec eax
      mov [xbx + 02*sizeof(POINT)].POINT.x, eax
      sub ecx, edx
      mov [xbx + 00*sizeof(POINT)].POINT.y, ecx
      add ecx, [xsi].dPxMarkerSize
      dec ecx
      mov [xbx + 04*sizeof(POINT)].POINT.y, ecx
      shr edx, 1
      mov ecx, edx
      shr edx, 1
      mov eax, sdPosX
      sub eax, edx
      mov [xbx + 05*sizeof(POINT)].POINT.x, eax
      mov [xbx + 07*sizeof(POINT)].POINT.x, eax
      add eax, ecx
      mov [xbx + 01*sizeof(POINT)].POINT.x, eax
      mov [xbx + 03*sizeof(POINT)].POINT.x, eax
      mov eax, sdPosY
      sub eax, edx
      mov [xbx + 01*sizeof(POINT)].POINT.y, eax
      mov [xbx + 07*sizeof(POINT)].POINT.y, eax
      add eax, ecx
      mov [xbx + 03*sizeof(POINT)].POINT.y, eax
      mov [xbx + 05*sizeof(POINT)].POINT.y, eax
      invoke Polygon, hDC, xbx, 8

    .elseif [xsi].Setup.dMarkerShape == CHTXY_MARKER_STAR_8
      lea xbx, PolyPnts
      mov eax, sdPosX
      mov [xbx + 00*sizeof(POINT)].POINT.x, eax
      mov [xbx + 08*sizeof(POINT)].POINT.x, eax
      mov ecx, sdPosY
      mov [xbx + 04*sizeof(POINT)].POINT.y, ecx
      mov [xbx + 12*sizeof(POINT)].POINT.y, ecx

      mov edx, [xsi].dPxMarkerSize
      shr edx, 1
      sub eax, edx
      mov [xbx + 12*sizeof(POINT)].POINT.x, eax
      add eax, [xsi].dPxMarkerSize
      dec eax
      mov [xbx + 04*sizeof(POINT)].POINT.x, eax
      sub ecx, edx
      mov [xbx + 00*sizeof(POINT)].POINT.y, ecx
      add ecx, [xsi].dPxMarkerSize
      dec ecx
      mov [xbx + 08*sizeof(POINT)].POINT.y, ecx


      mov ecx, edx
      shr edx, 1
      mov eax, sdPosX
      sub eax, edx
      mov [xbx + 11*sizeof(POINT)].POINT.x, eax
      mov [xbx + 13*sizeof(POINT)].POINT.x, eax
      add eax, ecx
      mov [xbx + 03*sizeof(POINT)].POINT.x, eax
      mov [xbx + 05*sizeof(POINT)].POINT.x, eax

      mov eax, sdPosY
      sub eax, edx
      mov [xbx + 01*sizeof(POINT)].POINT.y, eax
      mov [xbx + 15*sizeof(POINT)].POINT.y, eax
      add eax, ecx
      mov [xbx + 07*sizeof(POINT)].POINT.y, eax
      mov [xbx + 09*sizeof(POINT)].POINT.y, eax


      mov ecx, edx
      shr edx, 1
      mov eax, sdPosX
      sub eax, edx
      mov [xbx + 09*sizeof(POINT)].POINT.x, eax
      mov [xbx + 15*sizeof(POINT)].POINT.x, eax
      add eax, ecx
      mov [xbx + 01*sizeof(POINT)].POINT.x, eax
      mov [xbx + 07*sizeof(POINT)].POINT.x, eax

      mov eax, sdPosY
      sub eax, edx
      mov [xbx + 03*sizeof(POINT)].POINT.y, eax
      mov [xbx + 13*sizeof(POINT)].POINT.y, eax
      add eax, ecx
      mov [xbx + 05*sizeof(POINT)].POINT.y, eax
      mov [xbx + 11*sizeof(POINT)].POINT.y, eax


      mov ecx, [xsi].dPxMarkerSize
      lea ecx, [2*ecx + ecx]
      shr ecx, 2
      mov edx, ecx
      shr edx, 1

      mov eax, sdPosX
      sub eax, edx
      mov [xbx + 10*sizeof(POINT)].POINT.x, eax
      mov [xbx + 14*sizeof(POINT)].POINT.x, eax
      add eax, ecx
      mov [xbx + 02*sizeof(POINT)].POINT.x, eax
      mov [xbx + 06*sizeof(POINT)].POINT.x, eax

      mov eax, sdPosY
      sub eax, edx
      mov [xbx + 02*sizeof(POINT)].POINT.y, eax
      mov [xbx + 14*sizeof(POINT)].POINT.y, eax
      add eax, ecx
      mov [xbx + 06*sizeof(POINT)].POINT.y, eax
      mov [xbx + 10*sizeof(POINT)].POINT.y, eax

      invoke Polygon, hDC, xbx, 16

    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.Draw
; Purpose:    Draw the series representation and create the InfoAreas.
; Arguments:  Arg1: hDC.
; Return:     Nothing.

Method ChartXYSeries.Draw, uses xbx xdi xsi, hDC:HDC
  local hRgn:HRGN, hPrevRgn:HRGN, hPrvPen:HPEN, hPrvBrush:HBRUSH
  local dDataIndex:DWORD, fXdelta:CHT_FLOAT, fYdelta:CHT_FLOAT
  local fX0:CHT_FLOAT, fY0:CHT_FLOAT, fX1:CHT_FLOAT, fY1:CHT_FLOAT
  local Pnt0:POINT, Pnt1:POINT, PrvPnt0:POINT, PrvPnt1:POINT, dHadClipRgn:DWORD
  local dDecimated:DWORD, dSingleCall:DWORD, dItemIndex:DWORD
  local dSmooth:DWORD, pGraphics:POINTER, pGpPen:POINTER, dRunCount:DWORD, dLineColor:DWORD
  local fPx0:REAL4, fPy0:REAL4, fPx1:REAL4, fPy1:REAL4, fPenWidth:REAL4
  local sdClipW:SDWORD, sdClipH:SDWORD, dFirst:DWORD, dEnd:DWORD, dVisible:DWORD, dArgb:DWORD

;  DbgText "ChartXYSeries.Draw"
  SetObject xsi
  OCall xsi.DpiSync                                     ;Setup sizes => pixels of the current DPI
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  .ifBitSet [xsi].dFlags, CHT_SERIES_USE_Y2
    lea xbx, [xdi].ScaleY2
  .else
    lea xbx, [xdi].ScaleY1
  .endif

  ;Clip drawing to the plotarea
  mov hPrevRgn, $invoke(CreateRectRgn, 0, 0, 0, 0)       ;GetClipRgn needs an existing region
  mov dHadClipRgn, $32($invoke(GetClipRgn, hDC, hPrevRgn))
  mov hRgn, $invoke(CreateRectRgn, [xdi].PlotRect.left,  [xdi].PlotRect.top, \
                                   [xdi].PlotRect.right, [xdi].PlotRect.bottom)
  invoke SelectClipRgn, hDC, hRgn

  ;Build or reuse the decimation cache
  mov dSingleCall, FALSE
  mov dDecimated, FALSE
  .ifBitClr [xsi].dFlags, CHT_SERIES_NO_DECIMATION
    OCall xsi.DecBuild
    mov dDecimated, eax
  .endif
  .if dDecimated == FALSE
    OCall xsi.DecFindRange, addr dFirst, addr dEnd      ;Data that can be visible
    mov dVisible, eax
  .endif

  ;Reset all PrvPnt
  xor eax, eax
  mov PrvPnt0.x, eax
  mov PrvPnt0.y, eax
  mov PrvPnt1.x, eax
  mov PrvPnt1.y, eax

  .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION
    .ifBitSet [xdi].dFlags, CHT_WND_COLOR
      mov eax, [xsi].Setup.LineColor
    .else
      mov eax, $RGB(000,000,000)
    .endif
    mov dLineColor, eax
    invoke ChtCreatePen, [xsi].Setup.dLineStyle, [xsi].dPxLineWidth, eax
    mov hPrvPen, $invoke(SelectObject, hDC, xax)

    ;Antialiased drawing with GDI+, only if the line is not decimated
    mov dSmooth, FALSE
    mov dRunCount, 0
    .if (dDecimated == FALSE) && ([xdi].dGdipStarted != FALSE) && \
        ([xsi].Setup.dLineStyle != PS_NULL) && ([xsi].dDataCount > 1)
      .ifBitSet [xdi].dFlags, CHT_WND_ANTIALIAS
        ;Too many visible points are slow with GDI+ => plain GDI
        .if dVisible <= CHT_AA_MAX_POINTS
          ;Runs are drawn in chunks of at most CHT_AA_CHUNK points
          OCall xsi.DecGrow, addr [xsi].pAaBuffer, addr [xsi].dAaCapacity, \
                             CHT_AA_CHUNK*sizeof(CHT_POINTF)
        .else
          xor eax, eax
        .endif
        .if xax != NULL
          invoke GdipCreateFromHDC, hDC, addr pGraphics
          .if eax == CHT_GDIP_OK
            ;8x8 supersampling needs GDI+ 1.1. If it is rejected, use the 8x4 mode of GDI+ 1.0.
            ;Gamma corrected compositing is not used: it breaks up thin dark lines on a light
            ;background. A pixel offset mode is not used either: it shifts the line by 0.5 pixels.
            invoke GdipSetSmoothingMode, pGraphics, CHT_GDIP_SMOOTHING_AA8X8
            .if eax != CHT_GDIP_OK
              invoke GdipSetSmoothingMode, pGraphics, CHT_GDIP_SMOOTHING_AA
            .endif
            mov eax, [xdi].PlotRect.right
            sub eax, [xdi].PlotRect.left
            mov sdClipW, eax
            mov eax, [xdi].PlotRect.bottom
            sub eax, [xdi].PlotRect.top
            mov sdClipH, eax
            invoke GdipSetClipRectI, pGraphics, [xdi].PlotRect.left, [xdi].PlotRect.top, \
                                     sdClipW, sdClipH, CHT_GDIP_COMBINE_REPLACE
            ;Pen width: antialiasing spreads a 1 pixel line over 2 pixels, which looks weaker than
            ;the GDI line. Widths 0 (cosmetic) and 1 use a slightly wider pen to compensate it.
            ;GDI+ draws all antialiased pens up to 1.5 pixels as the same thin line, so the
            ;constant must be greater than 1.5 to have any effect. See ChtAaPenWidth.
            invoke ChtAaPenWidth, [xsi].Setup.dLineWidth, [xdi].dDpi
            mov DWORD ptr fPenWidth, eax
            ;COLORREF (00BBGGRR) => opaque ARGB (FFRRGGBB)
            mov eax, dLineColor
            bswap eax
            shr eax, 8
            or eax, 0FF000000h
            mov dArgb, eax
            invoke GdipCreatePen1, dArgb, fPenWidth, CHT_GDIP_UNIT_PIXEL, addr pGpPen
            .if eax == CHT_GDIP_OK
              mov eax, [xsi].Setup.dLineStyle
              .if (eax != PS_SOLID) && (eax <= PS_DASHDOTDOT)
                ;PS_DASH .. PS_DASHDOTDOT have the same values as the GDI+ DashStyles
                invoke GdipSetPenDashStyle, pGpPen, eax
              .else
                invoke GdipSetPenStartCap, pGpPen, CHT_GDIP_LINECAP_ROUND
                invoke GdipSetPenEndCap, pGpPen, CHT_GDIP_LINECAP_ROUND
              .endif
              invoke GdipSetPenLineJoin, pGpPen, CHT_GDIP_LINEJOIN_ROUND
              mov dSmooth, TRUE
            .else
              invoke GdipDeleteGraphics, pGraphics
            .endif
          .endif
        .endif
      .endif
    .endif

    .if (dDecimated == FALSE) && (dSmooth == FALSE) && ([xsi].Setup.dLineStyle == PS_SOLID)
      ;Few points: all lines are drawn with a single call too. If coordinates had to be limited,
      ;the lines are clipped one by one, so that they keep their slopes.
      .ifBitClr [xsi].dFlags, CHT_SERIES_NO_DECIMATION
        OCall xsi.DecLine, dFirst, dEnd, TRUE
        .if (eax != FALSE) && ([xsi].dDecLimited == 0)
          mov dSingleCall, TRUE
        .endif
      .endif
    .endif

    .if (dDecimated != FALSE) || (dSingleCall != FALSE)
      ;Draw the cached polyline with a single call
      .if [xsi].dDecCount > 1
        invoke ChtPolyline, hDC, [xsi].pDecBuffer, [xsi].dDecCount, [xsi].dPxLineWidth, [xsi].Setup.dLineStyle
      .endif
    .else
      mov eax, dEnd
      dec eax
      mov dDataIndex, eax
      .while (SDWORD ptr eax > dFirst)
        OCall xsi::ChartXYSeries.ItemAt, 0, dDataIndex
        fld [xdi].ScaleX.fScaleMin
        fld [xdi].ScaleX.fScaleMax
        fld CHT_FLOAT ptr [xax - 2*sizeof(CHT_FLOAT)]     ;xa, xmax, xmin
        fst fX0
        fcomi st(0), st(2)
        fld CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]     ;xb, xa, xmax, xmin
        fst fX1
        jae @F
        fcomi st(0), st(3)
        jb @NextLine4                                     ;=> fUnload 4
      @@:
        fcomip st(0), st(2)                               ;xa, xmax, xmin
        jbe @F
        fcomi st(0), st(1)                                ;xa, xmax, xmin
        ja @NextLine3                                     ;=> fUnload 3
      @@:
        fUnload 3

        fld [xbx].CHT_SCALE_DATA.fScaleMin
        fld [xbx].CHT_SCALE_DATA.fScaleMax
        fld CHT_FLOAT ptr [xax - 1*sizeof(CHT_FLOAT)]     ;ya, ymax, ymin
        fst fY0
        fcomi st(0), st(2)
        fld CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]     ;yb, ya, ymax, ymin
        fst fY1
        jae @F
        fcomi st(0), st(3)
        jb @NextLine4                                     ;=> fUnload 4
      @@:
        fcomip st(0), st(2)                               ;ya, ymax, ymin
        jbe @F
        fcomi st(0), st(1)                                ;ya, ymax, ymin
        ja @NextLine3                                     ;=> fUnload 3
      @@:
        fUnload 1                                         ;ymax, ymin
        ;If we are here, we excluded all obvious lines outside the clipping rectangle

        fld fX1
        fsub fX0
        fstp fXdelta
        fld fY1
        fsub fY0
        fstp fYdelta

        fld fY0                                           ;fY0, ymax, ymin
        fcomi st(0), st(1)
        jbe @F
        ;Calc intersection on top edge
        fUnload
        fst fY0                                           ;ymax, ymin
        fsub CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]    ;ymax - fYb, ymin
        fmul fXdelta
        fdiv fYdelta
        fadd CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]    ;(fXdelta/fYdelta)(ymax - fYb) + fXb, ymin
        fstp fX0                                          ;ymin
        fUnload
        jmp @1C
      @@:
        fcomi st(0), st(2)                                ;fY0, ymax, ymin
        jae @1B
        ;Calc intersection on bottom edge
        fUnload 2                                         ;ymin
        fst fY0
        fsub CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]    ;ymin - fYb
        fmul fXdelta
        fdiv fYdelta
        fadd CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]    ;(fXdelta/fYdelta)(ymin - fYb) + fXb
        fstp fX0
        jmp @1C
      @1B:
        fUnload 3
      @1C:
        fld [xdi].ScaleX.fScaleMin
        fld [xdi].ScaleX.fScaleMax
        fld fX0                                           ;fX0, xmax, xmin
        fcomi st(0), st(1)
        jbe @F
        fUnload                                           ;xmax, xmin
        ;Calc intersection on right edge
        fst fX0
        fsub CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]
        fmul fYdelta
        fdiv fXdelta
        fadd CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]
        fstp fY0
        jmp @2A                                           ;xmin
      @@:
        fcomi st(0), st(2)                                ;fX0, xmax, xmin
        fUnload 2                                         ;xmin
        jae @2A
        ;Calc intersection on left edge
        fst fX0
        fsub CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]
        fmul fYdelta
        fdiv fXdelta
        fadd CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]
        fst fY0
      @2A:
        fUnload

        fld [xbx].CHT_SCALE_DATA.fScaleMin
        fld [xbx].CHT_SCALE_DATA.fScaleMax
        fld fY1                                           ;fY1, ymax, ymin
        fcomi st(0), st(1)
        jbe @F
        ;Calc intersection on top edge
        fUnload
        fst fY1                                           ;ymax, ymin
        fsub CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]    ;ymax - fYb, ymin
        fmul fXdelta
        fdiv fYdelta
        fadd CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]    ;(fXdelta/fYdelta)(ymax - fYb) + fXb, ymin
        fstp fX1                                          ;ymin
        fUnload
        jmp @2C
      @@:
        fcomi st(0), st(2)                                ;fY1, ymax, ymin
        jae @2B
        ;Calc intersection on bottom edge
        fUnload 2                                         ;ymin
        fst fY1
        fsub CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]    ;ymin - fYb
        fmul fXdelta
        fdiv fYdelta
        fadd CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]    ;(fXdelta/fYdelta)(ymin - fYb) + fXb
        fstp fX1
        jmp @2C
      @2B:
        fUnload 3
      @2C:
        fld [xdi].ScaleX.fScaleMin
        fld [xdi].ScaleX.fScaleMax
        fld fX1                                           ;fX1, xmax, xmin
        fcomi st(0), st(1)
        jbe @F
        fUnload                                           ;xmax, xmin
        ;Calc intersection on right edge
        fst fX1
        fsub CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]
        fmul fYdelta
        fdiv fXdelta
        fadd CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]
        fstp fY1
        jmp @3                                            ;xmin
      @@:
        fcomi st(0), st(2)
        fUnload 2                                         ;xmin
        jae @3
        ;Calc intersection on left edge
        fst fX1
        fsub CHT_FLOAT ptr [xax - 0*sizeof(CHT_FLOAT)]
        fmul fYdelta
        fdiv fXdelta
        fadd CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]
        fst fY1
      @3:
        fUnload
        ;If we are here, we will check our results

        fld [xdi].ScaleX.fScaleMin
        fld [xdi].ScaleX.fScaleMax
        fld fX0                                           ;fX0, xmax, xmin
        fcomi st(0), st(2)
        fld fX1                                           ;fX1, fX0, xmax, xmin
        jae @F
        fcomi st(0), st(3)
        jb @NextLine4                                     ;=> fUnload 4
      @@:
        fcomip st(0), st(2)                               ;fX0, xmax, xmin
        jbe @F
        fcomi st(0), st(1)                                ;xa, xmax, xmin
        ja @NextLine3                                     ;=> fUnload 3
      @@:
        fUnload 3

        ;If we are here, we will draw finally our line
        .if dSmooth != FALSE
          ;Antialiased: sub-pixel device coordinates, segments joined into runs
          fld fX0
          fsub [xdi].ScaleX.fScaleMin
          fmul [xdi].ScaleX.fScaleFactor
          fiadd [xdi].PlotRect.left
          fstp fPx0
          fld fY0
          fsub [xbx].CHT_SCALE_DATA.fScaleMin
          fmul [xbx].CHT_SCALE_DATA.fScaleFactor
          fisubr [xdi].PlotRect.bottom
          fstp fPy0
          fld fX1
          fsub [xdi].ScaleX.fScaleMin
          fmul [xdi].ScaleX.fScaleFactor
          fiadd [xdi].PlotRect.left
          fstp fPx1
          fld fY1
          fsub [xbx].CHT_SCALE_DATA.fScaleMin
          fmul [xbx].CHT_SCALE_DATA.fScaleFactor
          fisubr [xdi].PlotRect.bottom
          fstp fPy1

          ;Data is walked backwards: this segment continues the run if its end point (1) is
          ;the last point of the run. Clipped end points never match, so they start a new run.
          mov ecx, dRunCount
          .if ecx != 0
            mov xdx, [xsi].pAaBuffer
            lea xdx, [xdx + xcx*sizeof(CHT_POINTF) - sizeof(CHT_POINTF)]
            mov eax, DWORD ptr fPx1
            mov ecx, DWORD ptr fPy1
            .if (eax == DWORD ptr [xdx].CHT_POINTF.x) && (ecx == DWORD ptr [xdx].CHT_POINTF.y)
              mov eax, DWORD ptr fPx0
              mov ecx, DWORD ptr fPy0
              mov DWORD ptr [xdx + sizeof(CHT_POINTF)].CHT_POINTF.x, eax
              mov DWORD ptr [xdx + sizeof(CHT_POINTF)].CHT_POINTF.y, ecx
              inc dRunCount
              .if dRunCount >= CHT_AA_CHUNK
                ;GDI+ gets slow on long polylines: draw this chunk and continue the run
                ;from its last point
                invoke GdipDrawLines, pGraphics, pGpPen, [xsi].pAaBuffer, dRunCount
                mov xdx, [xsi].pAaBuffer
                mov eax, DWORD ptr fPx0
                mov ecx, DWORD ptr fPy0
                mov DWORD ptr [xdx].CHT_POINTF.x, eax
                mov DWORD ptr [xdx].CHT_POINTF.y, ecx
                mov dRunCount, 1
              .endif
              jmp @@NextSegment
            .endif
            .if dRunCount > 1
              invoke GdipDrawLines, pGraphics, pGpPen, [xsi].pAaBuffer, dRunCount
            .endif
          .endif
          ;Start a new run with this segment
          mov xdx, [xsi].pAaBuffer
          mov eax, DWORD ptr fPx1
          mov ecx, DWORD ptr fPy1
          mov DWORD ptr [xdx].CHT_POINTF.x, eax
          mov DWORD ptr [xdx].CHT_POINTF.y, ecx
          mov eax, DWORD ptr fPx0
          mov ecx, DWORD ptr fPy0
          mov DWORD ptr [xdx + sizeof(CHT_POINTF)].CHT_POINTF.x, eax
          mov DWORD ptr [xdx + sizeof(CHT_POINTF)].CHT_POINTF.y, ecx
          mov dRunCount, 2
          jmp @@NextSegment
        .endif

        fld fX0
        fsub [xdi].ScaleX.fScaleMin
        fmul [xdi].ScaleX.fScaleFactor
        fistp Pnt0.x
        mov edx, [xdi].PlotRect.left
        add Pnt0.x, edx
        fld fY0
        fsub [xbx].CHT_SCALE_DATA.fScaleMin
        fmul [xbx].CHT_SCALE_DATA.fScaleFactor
        fistp Pnt0.y
        neg Pnt0.y
        mov edx, [xdi].PlotRect.bottom
        add Pnt0.y, edx

        fld fX1
        fsub [xdi].ScaleX.fScaleMin
        fmul [xdi].ScaleX.fScaleFactor
        fistp Pnt1.x
        mov edx, [xdi].PlotRect.left
        add Pnt1.x, edx
        fld fY1
        fsub [xbx].CHT_SCALE_DATA.fScaleMin
        fmul [xbx].CHT_SCALE_DATA.fScaleFactor
        fistp Pnt1.y
        neg Pnt1.y
        mov edx, [xdi].PlotRect.bottom
        add Pnt1.y, edx

        ;Avoid drawing the same line again.
        ;If the previous line has the same endpoints, then skip it
        mov eax, Pnt1.x
        mov ecx, Pnt1.y
        cmp eax, PrvPnt0.x
        jne @F
        cmp ecx, PrvPnt0.y
        lea xdx, PrvPnt1                          ;If we have a match with PrvPnt0 => check only PrvPnt1
        je @@CheckNextPnt
      @@:
        cmp eax, PrvPnt1.x
        jne @@DrawLine
        cmp ecx, PrvPnt1.y
        jne @@DrawLine
        lea xdx, PrvPnt0                          ;We have a match with PrvPnt1 => check only PrvPnt0

      @@CheckNextPnt:
        mov eax, Pnt0.x
        mov ecx, Pnt0.y
        cmp eax, [xdx].POINT.x
        jne @@DrawLine
        cmp ecx, [xdx].POINT.y
        jne @@DrawLine
        je @F                                     ;Line match found => skip this line

      @@DrawLine:
        invoke MoveToEx, hDC, Pnt0.x, Pnt0.y, NULL
        invoke LineTo, hDC, Pnt1.x, Pnt1.y
        s2s PrvPnt0, Pnt0, xax, xcx, xmm0
        s2s PrvPnt1, Pnt1, xax, xcx, xmm0
        jmp @F
      @NextLine4:
        fUnload
      @NextLine3:
        fUnload 3
      @@NextSegment:
      @@:
        dec dDataIndex
        mov eax, dDataIndex
      .endw
    .endif

    .if dSmooth != FALSE
      ;Draw the last run and release the GDI+ objects before GDI is used again
      .if dRunCount > 1
        invoke GdipDrawLines, pGraphics, pGpPen, [xsi].pAaBuffer, dRunCount
      .endif
      invoke GdipDeletePen, pGpPen
      invoke GdipDeleteGraphics, pGraphics
    .endif
    invoke DeleteObject, $invoke(SelectObject, hDC, hPrvPen)
  .endif

  ;Draw the markers
  .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_MARKER
    .ifBitSet [xdi].dFlags, CHT_WND_COLOR
      mov eax, [xsi].Setup.MarkerBorderColor
    .else
      mov eax, $RGB(000,000,000)
    .endif
    invoke CreatePen, PS_SOLID, [xsi].dPxMarkerBorderWidth, eax
    mov hPrvPen, $invoke(SelectObject, hDC, xax)
    .ifBitSet [xdi].dFlags, CHT_WND_COLOR
      mov eax, [xsi].Setup.MarkerFillColor
    .else
      mov eax, $RGB(255,255,255)
    .endif
    invoke CreateSolidBrush, eax
    mov hPrvBrush, $invoke(SelectObject, hDC, xax)

    .if dDecimated == FALSE
      OCall xsi.DecMarkers, dFirst, dEnd, FALSE         ;List all visible markers
    .endif
    OCall xsi.DrawMarkers, hDC
    invoke DeleteObject, $invoke(SelectObject, hDC, hPrvPen)
    invoke DeleteObject, $invoke(SelectObject, hDC, hPrvBrush)
  .endif

  .if dHadClipRgn == 1
    invoke SelectClipRgn, hDC, hPrevRgn
  .else
    invoke SelectClipRgn, hDC, NULL                     ;There was no clipping region before
  .endif
  invoke DeleteObject, hPrevRgn
  invoke DeleteObject, hRgn
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DrawMarkers
; Purpose:    Draw the markers prepared by DecMarkers and create their InfoAreas.
; Arguments:  Arg1: hDC. The pen and the brush of the markers are selected.
; Return:     Nothing.

Method ChartXYSeries.DrawMarkers, uses xbx xdi xsi, hDC:HDC
  local dCount:DWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  .if [xsi].dStampValid != FALSE
    OCall xsi.DecStampBlit, hDC                         ;All markers at once
  .endif

  mov eax, [xsi].dDecMarkerCount
  .if eax != 0
    mov dCount, eax
    OCall xsi.InfoReserve, dCount
    mov xbx, [xsi].pDecMarkers
    .repeat
      .if [xsi].dStampValid == FALSE
        OCall xsi.DrawMarkerAt, hDC, [xbx].CHT_DEC_MARKER.Center.x, [xbx].CHT_DEC_MARKER.Center.y
      .endif

      ;Create an ChartInfoArea for each marker
      MemAlloc sizeof(ChartInfoArea)
      .break .if xax == NULL
      mov edx, [xsi].dPxMarkerSize
      mov ecx, [xbx].CHT_DEC_MARKER.Center.x
      shr edx, 1
      sub ecx, edx
      mov [xax].ChartInfoArea.Rect.left, ecx
      add ecx, [xsi].dPxMarkerSize
      mov [xax].ChartInfoArea.Rect.right, ecx
      mov ecx, [xbx].CHT_DEC_MARKER.Center.y
      sub ecx, edx
      mov [xax].ChartInfoArea.Rect.top, ecx
      add ecx, [xsi].dPxMarkerSize
      mov [xax].ChartInfoArea.Rect.bottom, ecx
      m2m [xax].ChartInfoArea.dDataIndex, [xbx].CHT_DEC_MARKER.dDataIndex, ecx
      mov [xax].ChartInfoArea.pSeries, xsi
      OCall [xdi].InfoAreas::DataCollection.Insert, xax
      add xbx, sizeof(CHT_DEC_MARKER)
      dec dCount
    .until ZERO?
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.GetSetupDialogTab
; Purpose:    Creates a new Tab dialog for this series.
; Arguments:  Arg1: Parent window HANDLE.
;             Arg2: -> MaskedImageList.
; Return:     xax -> ChartXYTabSeries.

ifdef INCLUDE_CHART_SETUP_DIALOG
Method ChartXYSeries.GetSetupDialogTab, uses xbx, hParent:HWND, pImageList:$ObjPtr(MaskedImageList)
  ;Create a new modeless dialog
  ;It is destroyed when it is disposed from the parent collection.
  mov xbx, $New(ChartXYTabSeries)
  OCall xbx::ChartXYTabSeries.Init, pSelf, hParent, pImageList
  mov xax, xbx
MethodEnd
endif

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.Load
; Purpose:    Load buffer data from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

Method ChartXYSeries.Load, uses xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  OCall pStream::Stream.BinRead, addr [xsi].Setup, sizeof(SeriesSetupXY)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.Store
; Purpose:    Store buffer data to a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method ChartXYSeries.Store, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream
  OCall pStream::Stream.BinWrite, addr [xsi].Setup, sizeof(SeriesSetupXY)
MethodEnd
