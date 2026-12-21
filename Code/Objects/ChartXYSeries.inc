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
; Method:     ChartXYSeries.DecBuild
; Purpose:    Build the decimation cache if the chart state changed since the last build.
;             Line: the visible points are walked in data order. Consecutive points that fall in
;                   the same pixel column form a run. Each run is replaced by its first, min, max
;                   and last point (in data order). The result is pixel identical to drawing all
;                   segments and is drawn with a single Polyline call.
;             Markers: each marker sized cell gets at most one marker (bitmap of used cells). Each
;                   marker is drawn at its exact position and keeps the index of its data point,
;                   so tooltips and hit-testing see real data.
;             Decimation is used when the visible point count exceeds CHT_DEC_LINE_THRESHOLD
;             points per pixel column. Otherwise all points are drawn as before.
; Arguments:  None.
; Return:     eax = TRUE if the decimated cache has to be drawn, otherwise FALSE.

Method ChartXYSeries.DecBuild, uses xbx xdi xsi
  local dFirst:DWORD, dEnd:DWORD, dIndex:DWORD, dHaveRun:DWORD, dNeeded:DWORD
  local sdPx:SDWORD, sdPy:SDWORD, sdRunX:SDWORD
  local dRunFirst:DWORD, dRunLast:DWORD, dRunMin:DWORD, dRunMax:DWORD
  local fRunStart:REAL8, fRunEnd:REAL8, fInvFactorX:REAL8
  local fRunMinY:CHT_FLOAT, fRunMaxY:CHT_FLOAT
  local sdOrgX:SDWORD, sdOrgY:SDWORD, dPixW:DWORD, dPixH:DWORD, dCell:DWORD
  local dBmpW:DWORD, dBmpH:DWORD, pBitmap:POINTER, xBmpSize:XWORD, sdKeyExtra:SDWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  .ifBitSet [xsi].dFlags, CHT_SERIES_USE_Y2
    lea xbx, [xdi].ScaleY2
  .else
    lea xbx, [xdi].ScaleY1
  .endif

  ;The marker shape and border width change the coverage map too
  mov eax, [xsi].Setup.dMarkerShape
  shl eax, 16
  mov ecx, [xsi].dPxMarkerBorderWidth
  shl ecx, 24
  xor eax, ecx
  xor eax, [xsi].dPxMarkerSize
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

      ;Line (M4) ------------------------------------------------------------------------------
      ;Per point, only the X value is compared with the data range of the current pixel column
      ;and the Y value with the run min and max. Device coordinates are computed once per run.
      .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION
        fld1
        fdiv [xdi].ScaleX.fScaleFactor
        fstp fInvFactorX                                ;Data units per pixel
        mov dHaveRun, FALSE
        m2m dIndex, dFirst, eax
        .while TRUE
          mov ecx, dIndex
          .if (ecx < dEnd) && (dHaveRun != FALSE)
            shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
            add xcx, [xsi].pData                        ;xcx -> (X, Y)
            fld fRunEnd                                 ;End
            fld CHT_FLOAT ptr [xcx]                     ;X | End
            fcomip st(0), st(1)                         ;End
            fUnload
            .if CARRY?                                  ;X < End
              fld fRunStart                             ;Start
              fld CHT_FLOAT ptr [xcx]                   ;X | Start
              fcomip st(0), st(1)                       ;Start
              fUnload
              .if !CARRY?                               ;X >= Start => same pixel column
                fld CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)] ;Y
                fld fRunMinY                            ;Min | Y
                fcomip st(0), st(1)                     ;Y
                .if !CARRY? && !ZERO?                   ;Min > Y
                  fst fRunMinY
                  m2m dRunMin, dIndex, eax
                .endif
                fld fRunMaxY                            ;Max | Y
                fcomip st(0), st(1)                     ;Y
                .if CARRY?                              ;Max < Y
                  fst fRunMaxY
                  m2m dRunMax, dIndex, eax
                .endif
                fUnload
                m2m dRunLast, dIndex, eax
                inc dIndex
                .continue
              .endif
            .endif
          .endif

          ;New pixel column or end of data => flush the current run
          .if dHaveRun != FALSE
            mov eax, [xsi].dDecCount
            add eax, 4
            shl eax, $Log2(sizeof(POINT))
            .if eax > [xsi].dDecCapacity
              mov dNeeded, eax
              OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dNeeded
              .if xax == NULL
                mov [xsi].dDecState, CHT_DEC_DIRECT     ;Out of memory => draw all points
                .break
              .endif
            .endif
            mov edx, dRunFirst
            shl xdx, 1 + $Log2(sizeof(CHT_FLOAT))
            add xdx, [xsi].pData
            ChtDecToPixY sdPy, <CHT_FLOAT ptr [xdx + sizeof(CHT_FLOAT)]>, xdi, xbx
            ChtDecEmit sdRunX, sdPy
            mov eax, dRunMin
            .if eax < dRunMax                           ;Keep the data order of min and max
              ChtDecToPixY sdPy, fRunMinY, xdi, xbx
              ChtDecEmit sdRunX, sdPy
              ChtDecToPixY sdPy, fRunMaxY, xdi, xbx
              ChtDecEmit sdRunX, sdPy
            .else
              ChtDecToPixY sdPy, fRunMaxY, xdi, xbx
              ChtDecEmit sdRunX, sdPy
              ChtDecToPixY sdPy, fRunMinY, xdi, xbx
              ChtDecEmit sdRunX, sdPy
            .endif
            mov edx, dRunLast
            shl xdx, 1 + $Log2(sizeof(CHT_FLOAT))
            add xdx, [xsi].pData
            ChtDecToPixY sdPy, <CHT_FLOAT ptr [xdx + sizeof(CHT_FLOAT)]>, xdi, xbx
            ChtDecEmit sdRunX, sdPy
          .endif

          mov ecx, dIndex
          .break .if ecx >= dEnd

          ;Start a new run
          shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
          add xcx, [xsi].pData                          ;xcx -> (X, Y)
          ChtDecToPixX sdRunX, <CHT_FLOAT ptr [xcx]>, xdi
          mov eax, sdRunX
          sub eax, [xdi].PlotRect.left
          .if (SDWORD ptr eax > -4194300) && (SDWORD ptr eax < 4194300)
            ;X range of this pixel column: Min + (Column -/+ 0.5) / Factor
            mov sdPy, eax
            fild sdPy
            fsub cChtDecHalf
            fmul fInvFactorX
            fadd [xdi].ScaleX.fScaleMin
            fstp fRunStart
            fild sdPy
            fadd cChtDecHalf
            fmul fInvFactorX
            fadd [xdi].ScaleX.fScaleMin
            fstp fRunEnd
          .else
            ;Clamped coordinate => single point run
            fld CHT_FLOAT ptr [xcx]
            fst fRunStart
            fstp fRunEnd
          .endif
          fld CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]
          fst fRunMinY
          fstp fRunMaxY
          mov eax, dIndex
          mov dRunFirst, eax
          mov dRunLast, eax
          mov dRunMin, eax
          mov dRunMax, eax
          mov dHaveRun, TRUE
          inc dIndex
        .endw
      .endif

      ;Markers (deduplication) -----------------------------------------------------------------
      ;The marker area is divided in square cells of marker size. Only the first marker found in a
      ;cell is drawn, at its exact position. The dropped markers overlap it at least partially.
      ;This bounds the GDI calls to the number of cells instead of the number of pixels.
      .if [xsi].dDecState == CHT_DEC_DECIMATED
        .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_MARKER
          mov eax, [xsi].dPxMarkerSize
          .if eax == 0
            inc eax
          .endif
          mov dCell, eax                                ;Cell size in pixels

          ;The cells cover all marker centers whose marker touches the plot area
          mov eax, [xsi].dPxMarkerSize
          shr eax, 1                                    ;eax = half marker size
          mov ecx, [xdi].PlotRect.left
          sub ecx, eax
          mov sdOrgX, ecx
          mov ecx, [xdi].PlotRect.top
          sub ecx, eax
          mov sdOrgY, ecx
          mov ecx, [xdi].PlotRect.right
          sub ecx, [xdi].PlotRect.left
          lea ecx, [ecx + 2*eax + 1]
          mov dPixW, ecx
          mov edx, [xdi].PlotRect.bottom
          sub edx, [xdi].PlotRect.top
          lea edx, [edx + 2*eax + 1]
          mov dPixH, edx

          mov eax, dPixW
          add eax, dCell
          dec eax
          xor edx, edx
          div dCell
          mov dBmpW, eax                                ;Cells per row
          mov eax, dPixH
          add eax, dCell
          dec eax
          xor edx, edx
          div dCell
          mov dBmpH, eax                                ;Cells per column
          mul dBmpW                                     ;eax = number of cells (bits)
          add eax, 7
          shr eax, 3
          add eax, sizeof(DWORD)                        ;bts accesses DWORDs
          mov xBmpSize, xax
          MemAlloc xBmpSize, MEM_INIT_ZERO
          mov pBitmap, xax
          .if xax == NULL
            mov [xsi].dDecState, CHT_DEC_DIRECT         ;Out of memory => draw all points
          .else
            ;Walk backwards like the direct drawing, so the InfoArea order is the same
            m2m dIndex, dEnd, eax
            .while TRUE
              mov ecx, dIndex
              .break .if ecx <= dFirst
              dec ecx
              mov dIndex, ecx
              shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
              add xcx, [xsi].pData                      ;xcx -> (X, Y)
              ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
              ChtDecToPixY sdPy, <CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]>, xdi, xbx

              ;Check if any part of the marker is visible
              mov eax, sdPy
              sub eax, sdOrgY
              .continue .if SDWORD ptr eax < 0
              .continue .if eax >= dPixH
              xor edx, edx
              div dCell
              mul dBmpW
              mov dNeeded, eax                          ;Cell row * cells per row
              mov eax, sdPx
              sub eax, sdOrgX
              .continue .if SDWORD ptr eax < 0
              .continue .if eax >= dPixW
              xor edx, edx
              div dCell
              add eax, dNeeded                          ;eax = cell index

              ;Check if this cell already has a marker
              mov xdx, pBitmap
              bts DWORD ptr [xdx], eax
              .continue .if CARRY?

              mov eax, [xsi].dDecMarkerCount
              inc eax
              imul eax, eax, sizeof(CHT_DEC_MARKER)
              .if eax > [xsi].dDecMarkerCapacity
                mov dNeeded, eax
                OCall xsi.DecGrow, addr [xsi].pDecMarkers, addr [xsi].dDecMarkerCapacity, dNeeded
                .if xax == NULL
                  mov [xsi].dDecState, CHT_DEC_DIRECT   ;Out of memory => draw all points
                  .break
                .endif
              .endif
              mov eax, [xsi].dDecMarkerCount
              imul eax, eax, sizeof(CHT_DEC_MARKER)
              add xax, [xsi].pDecMarkers
              m2m [xax].CHT_DEC_MARKER.Center.x, sdPx, ecx
              m2m [xax].CHT_DEC_MARKER.Center.y, sdPy, ecx
              m2m [xax].CHT_DEC_MARKER.dDataIndex, dIndex, ecx
              inc [xsi].dDecMarkerCount
            .endw
            MemFree pBitmap

            ;Exact coverage map of all markers. It is drawn instead of the per cell markers,
            ;which are only kept for the tooltips.
            .if [xsi].dDecState == CHT_DEC_DECIMATED
              OCall xsi.DecStamp, dFirst, dEnd
            .endif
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
; Method:     ChartXYSeries.DecStamp
; Purpose:    Build the marker coverage map of the decimated scatter.
;             The marker is rendered once with GDI (DrawMarkerAt) into a small DIB, which gives
;             its exact pixels (border or fill). These pixels are then stamped at the position
;             of every visible data point into a plot area sized BYTE map. The direct drawing
;             walks the data backwards, so the marker of the lowest index ends on top. Here the
;             data is walked forwards and a pixel is only written if it is still empty, which
;             gives the same result. A marker whose center pixel already got a marker is hidden
;             completely and skipped.
; Arguments:  Arg1: First data index.
;             Arg2: End data index (last index + 1).
; Return:     Nothing. dStampValid is TRUE if the map was built.

Method ChartXYSeries.DecStamp, uses xbx xdi xsi, dFirst:DWORD, dEnd:DWORD
  local dMapW:DWORD, dMapH:DWORD, dStampSize:DWORD, dStampCtr:DWORD, dEntries:DWORD, dRow:DWORD, dIndex:DWORD
  local hStampDC:HDC, hStampBmp:HBITMAP, pStampBits:POINTER, hPrevBmp:HBITMAP
  local hPen:HPEN, hBrush:HBRUSH, hPrevPen:HPEN, hPrevBrush:HBRUSH
  local pEntries:POINTER, pCenters:POINTER, xSize:XWORD, sdPx:SDWORD, sdPy:SDWORD
  local xSaveDi:XWORD

  SetObject xsi
  mov [xsi].dStampValid, FALSE
  mov pEntries, NULL
  mov pCenters, NULL
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  .ifBitSet [xsi].dFlags, CHT_SERIES_USE_Y2
    lea xbx, [xdi].ScaleY2
  .else
    lea xbx, [xdi].ScaleY1
  .endif

  ;Plot area size
  mov eax, [xdi].PlotRect.right
  sub eax, [xdi].PlotRect.left
  mov ecx, [xdi].PlotRect.bottom
  sub ecx, [xdi].PlotRect.top
  .if (SDWORD ptr eax <= 0) || (SDWORD ptr ecx <= 0) || ([xsi].dPxMarkerSize == 0)
    jmp @@Exit
  .endif
  mov dMapW, eax
  mov dMapH, ecx

  ;(Re)allocate the map if the plot area size changed
  .if (eax != [xsi].dStampW) || (ecx != [xsi].dStampH) || ([xsi].pStampCodes == NULL)
    OCall xsi.DecStampFree
    mov eax, dMapW
    mul dMapH
    mov xSize, xax
    MemAlloc xSize
    .if xax == NULL
      jmp @@Exit
    .endif
    mov [xsi].pStampCodes, xax
    m2m [xsi].dStampW, dMapW, eax
    m2m [xsi].dStampH, dMapH, eax
  .endif

  ;Clear the map
  mov xSaveDi, xdi                                      ;No push: locals may be RSP based
  mov xdi, [xsi].pStampCodes
  mov eax, dMapW
  mul dMapH
  mov ecx, eax
  xor eax, eax
  rep stosb
  mov xdi, xSaveDi

  ;Render one marker with GDI to get its exact pixels: border = red, fill = green
  mov eax, [xsi].dPxMarkerSize
  mov ecx, [xsi].dPxMarkerBorderWidth
  lea eax, [eax + 2*ecx + 4]
  mov dStampSize, eax                                           ;Stamp DIB size
  shr eax, 1
  mov dStampCtr, eax                                           ;Marker center in the stamp DIB
  mov hStampBmp, $invoke(ChtDecCreateDib, dStampSize, dStampSize, addr pStampBits)
  .if xax == 0
    jmp @@Exit
  .endif
  mov hStampDC, $invoke(CreateCompatibleDC, 0)
  mov hPrevBmp, $invoke(SelectObject, hStampDC, hStampBmp)
  invoke GdiFlush
  mov xSaveDi, xdi                                      ;No push: locals may be RSP based
  mov xdi, pStampBits
  mov eax, dStampSize
  mul dStampSize
  mov ecx, eax
  xor eax, eax
  rep stosd
  mov xdi, xSaveDi
  mov hPen, $invoke(CreatePen, PS_SOLID, [xsi].dPxMarkerBorderWidth, $RGB(255,000,000))
  mov hPrevPen, $invoke(SelectObject, hStampDC, hPen)
  mov hBrush, $invoke(CreateSolidBrush, $RGB(000,255,000))
  mov hPrevBrush, $invoke(SelectObject, hStampDC, hBrush)
  OCall xsi.DrawMarkerAt, hStampDC, dStampCtr, dStampCtr
  invoke GdiFlush
  invoke SelectObject, hStampDC, hPrevPen
  invoke DeleteObject, hPen
  invoke SelectObject, hStampDC, hPrevBrush
  invoke DeleteObject, hBrush

  ;Collect the marker pixels
  mov eax, dStampSize
  mul dStampSize
  imul eax, eax, sizeof(CHT_DEC_STAMP)
  mov xSize, xax
  MemAlloc xSize
  mov pEntries, xax
  mov dEntries, 0
  .if xax != NULL
    mov dRow, 0
    .while TRUE
      mov eax, dRow
      .break .if eax >= dStampSize
      mov dIndex, 0
      .while TRUE
        mov eax, dIndex
        .break .if eax >= dStampSize
        mov eax, dRow
        mul dStampSize
        add eax, dIndex
        mov xcx, pStampBits
        mov eax, [xcx + 4*xax]                          ;DIB pixel = 00RRGGBBh
        and eax, 00FFFFFFh
        .if eax != 0
          .if eax & 00FF0000h                           ;Red => border
            mov edx, 1
          .else                                         ;Green => fill
            mov edx, 2
          .endif
          mov eax, dEntries
          imul eax, eax, sizeof(CHT_DEC_STAMP)
          add xax, pEntries
          mov ecx, dIndex
          sub ecx, dStampCtr
          mov [xax].CHT_DEC_STAMP.sdDX, ecx
          mov ecx, dRow
          sub ecx, dStampCtr
          mov [xax].CHT_DEC_STAMP.sdDY, ecx
          mov [xax].CHT_DEC_STAMP.dCode, edx
          inc dEntries
        .endif
        inc dIndex
      .endw
      inc dRow
    .endw
  .endif
  invoke SelectObject, hStampDC, hPrevBmp
  invoke DeleteDC, hStampDC
  invoke DeleteObject, hStampBmp

  ;Bitmap of the plot area pixels that already got a marker center
  mov eax, dMapW
  mul dMapH
  add eax, 7 + 8*sizeof(DWORD)
  shr eax, 3
  mov xSize, xax
  MemAlloc xSize, MEM_INIT_ZERO
  mov pCenters, xax

  .if (pEntries != NULL) && (dEntries != 0) && (pCenters != NULL)
    m2m dIndex, dFirst, eax
    .while TRUE
      mov ecx, dIndex
      .break .if ecx >= dEnd
      inc dIndex
      shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
      add xcx, [xsi].pData                              ;xcx -> (X, Y)
      ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
      ChtDecToPixY sdPy, <CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)]>, xdi, xbx

      ;Make the position relative to the plot area
      mov eax, sdPx
      sub eax, [xdi].PlotRect.left
      mov sdPx, eax
      mov ecx, sdPy
      sub ecx, [xdi].PlotRect.top
      mov sdPy, ecx

      ;Skip markers that can not touch the plot area
      mov edx, dStampSize
      neg edx
      .continue .if SDWORD ptr eax <= edx
      .continue .if SDWORD ptr ecx <= edx
      mov edx, dMapW
      add edx, dStampSize
      .continue .if SDWORD ptr eax >= edx
      mov edx, dMapH
      add edx, dStampSize
      .continue .if SDWORD ptr ecx >= edx

      ;Skip markers whose center pixel already got a marker, they are completely hidden
      .if (eax < dMapW) && (ecx < dMapH)                      ;Unsigned => also >= 0
        mov eax, sdPy
        mul dMapW
        add eax, sdPx
        mov xdx, pCenters
        bts DWORD ptr [xdx], eax
        .continue .if CARRY?
      .endif

      ;Stamp the marker pixels into the empty map pixels
      mov xdx, pEntries
      m2m dRow, dEntries, eax
      .repeat
        mov eax, [xdx].CHT_DEC_STAMP.sdDY
        add eax, sdPy
        .if eax < dMapH                                    ;Unsigned => also >= 0
          mov ecx, [xdx].CHT_DEC_STAMP.sdDX
          add ecx, sdPx
          .if ecx < dMapW
            imul eax, dMapW
            add eax, ecx
            add xax, [xsi].pStampCodes
            .if BYTE ptr [xax] == 0
              mov ecx, [xdx].CHT_DEC_STAMP.dCode
              mov [xax], cl
            .endif
          .endif
        .endif
        add xdx, sizeof(CHT_DEC_STAMP)
        dec dRow
      .until ZERO?
    .endw
    mov [xsi].dStampValid, TRUE
    mov [xsi].dStampDirty, TRUE
  .endif

@@Exit:
  MemFree pEntries, MEM_SAFE_FREE
  MemFree pCenters, MEM_SAFE_FREE
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecStampBlit
; Purpose:    Copy the marker coverage map onto the chart. The map is converted into 2 DIBs,
;             a mask (white = keep, black = marker) and an overlay (marker colors, black
;             elsewhere), which are combined with the chart using SRCAND and SRCPAINT.
;             The DIBs are only refilled when the map or the colors changed.
; Arguments:  Arg1: Output device context.
; Return:     Nothing. On failure dStampValid is set to FALSE, so the caller draws the markers.

Method ChartXYSeries.DecStampBlit, uses xbx xdi xsi, hDC:HDC
  local dBorderPix:DWORD, dFillPix:DWORD, hTmpDC:HDC, hPrevBmp:HBITMAP, dCount:DWORD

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
  mov dBorderPix, eax
  bswap ecx
  shr ecx, 8
  mov dFillPix, ecx

  ;Create the DIBs on first use
  .if [xsi].hStampMask == 0
    mov [xsi].hStampMask, $invoke(ChtDecCreateDib, [xsi].dStampW, [xsi].dStampH, \
                                                   addr [xsi].pStampMaskBits)
    mov [xsi].dStampDirty, TRUE
  .endif
  .if [xsi].hStampOver == 0
    mov [xsi].hStampOver, $invoke(ChtDecCreateDib, [xsi].dStampW, [xsi].dStampH, \
                                                   addr [xsi].pStampOverBits)
    mov [xsi].dStampDirty, TRUE
  .endif
  .if ([xsi].hStampMask == 0) || ([xsi].hStampOver == 0)
    mov [xsi].dStampValid, FALSE                        ;Out of resources => draw the markers
    ExitMethod
  .endif

  ;Refill the DIBs if needed
  mov eax, dBorderPix
  mov ecx, dFillPix
  .if ([xsi].dStampDirty != FALSE) || (eax != [xsi].dStampBorderPix) || \
      (ecx != [xsi].dStampFillPix)
    mov [xsi].dStampBorderPix, eax
    mov [xsi].dStampFillPix, ecx
    invoke GdiFlush
    mov eax, [xsi].dStampW
    mul [xsi].dStampH
    mov dCount, eax
    mov xbx, [xsi].pStampCodes
    mov xcx, [xsi].pStampMaskBits
    mov xdx, [xsi].pStampOverBits
    .while dCount != 0
      movzx eax, BYTE ptr [xbx]
      .if eax == 0
        mov DWORD ptr [xcx], 00FFFFFFh
        mov DWORD ptr [xdx], 0
      .else
        mov DWORD ptr [xcx], 0
        .if eax == 1
          mov eax, [xsi].dStampBorderPix
        .else
          mov eax, [xsi].dStampFillPix
        .endif
        mov [xdx], eax
      .endif
      inc xbx
      add xcx, sizeof(DWORD)
      add xdx, sizeof(DWORD)
      dec dCount
    .endw
    mov [xsi].dStampDirty, FALSE
  .endif

  ;Combine with the chart
  mov hTmpDC, $invoke(CreateCompatibleDC, hDC)
  mov hPrevBmp, $invoke(SelectObject, hTmpDC, [xsi].hStampMask)
  invoke BitBlt, hDC, [xdi].PlotRect.left, [xdi].PlotRect.top, [xsi].dStampW, [xsi].dStampH, \
                 hTmpDC, 0, 0, SRCAND
  invoke SelectObject, hTmpDC, [xsi].hStampOver
  invoke BitBlt, hDC, [xdi].PlotRect.left, [xdi].PlotRect.top, [xsi].dStampW, [xsi].dStampH, \
                 hTmpDC, 0, 0, SRCPAINT
  invoke SelectObject, hTmpDC, hPrevBmp
  invoke DeleteDC, hTmpDC
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartXYSeries.DecStampFree
; Purpose:    Release the marker coverage map and its DIBs.
; Arguments:  None.
; Return:     Nothing.

Method ChartXYSeries.DecStampFree, uses xsi
  SetObject xsi
  .if [xsi].pStampCodes != NULL
    MemFree [xsi].pStampCodes
    mov [xsi].pStampCodes, NULL
  .endif
  .if [xsi].hStampMask != 0
    invoke DeleteObject, [xsi].hStampMask
    mov [xsi].hStampMask, 0
    mov [xsi].pStampMaskBits, NULL
  .endif
  .if [xsi].hStampOver != 0
    invoke DeleteObject, [xsi].hStampOver
    mov [xsi].hStampOver, 0
    mov [xsi].pStampOverBits, NULL
  .endif
  mov [xsi].dStampW, 0
  mov [xsi].dStampH, 0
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
  local dDecimated:DWORD, dItemIndex:DWORD
  local dSmooth:DWORD, pGraphics:POINTER, pGpPen:POINTER, dRunCount:DWORD, dLineColor:DWORD
  local fPx0:REAL4, fPy0:REAL4, fPx1:REAL4, fPy1:REAL4, fPenWidth:REAL4
  local sdClipW:SDWORD, sdClipH:SDWORD, dAaFirst:DWORD, dAaEnd:DWORD, dArgb:DWORD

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
  mov dDecimated, FALSE
  .ifBitClr [xsi].dFlags, CHT_SERIES_NO_DECIMATION
    OCall xsi.DecBuild
    mov dDecimated, eax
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
        OCall xsi.DecFindRange, addr dAaFirst, addr dAaEnd
        .if eax <= CHT_AA_MAX_POINTS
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

    .if dDecimated != FALSE
      ;Draw the cached M4 polyline with a single call
      .if [xsi].dDecCount > 1
        invoke Polyline, hDC, [xsi].pDecBuffer, [xsi].dDecCount
      .endif
    .else
      mov eax, [xsi].dDataFrom
      add eax, [xsi].dDataCount
      dec eax
      mov dDataIndex, eax
      .while (SDWORD ptr eax > [xsi].dDataFrom)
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

    .if dDecimated != FALSE
      ;Copy the exact marker coverage map. If it is not available, draw one marker per cell.
      .if [xsi].dStampValid != FALSE
        OCall xsi.DecStampBlit, hDC
      .endif
      mov dDataIndex, 0
      mov eax, dDataIndex
      .while eax < [xsi].dDecMarkerCount
        imul eax, eax, sizeof(CHT_DEC_MARKER)
        add xax, [xsi].pDecMarkers
        m2m Pnt0.x, [xax].CHT_DEC_MARKER.Center.x, ecx
        m2m Pnt0.y, [xax].CHT_DEC_MARKER.Center.y, ecx
        m2m dItemIndex, [xax].CHT_DEC_MARKER.dDataIndex, ecx
        .if [xsi].dStampValid == FALSE
          OCall xsi.DrawMarkerAt, hDC, Pnt0.x, Pnt0.y
        .endif

        ;Create an ChartInfoArea for each marker
        MemAlloc sizeof(ChartInfoArea)
        OCall [xdi].InfoAreas::DataCollection.Insert, xax

        ;Calc bounding square RECT
        mov edx, [xsi].dPxMarkerSize
        mov ecx, Pnt0.x
        shr edx, 1
        sub ecx, edx
        mov [xax].ChartInfoArea.Rect.left, ecx
        add ecx, [xsi].dPxMarkerSize
        mov [xax].ChartInfoArea.Rect.right, ecx
        mov ecx, Pnt0.y
        sub ecx, edx
        mov [xax].ChartInfoArea.Rect.top, ecx
        add ecx, [xsi].dPxMarkerSize
        mov [xax].ChartInfoArea.Rect.bottom, ecx

        ;Save additional information
        m2m [xax].ChartInfoArea.dDataIndex, dItemIndex, ecx
        mov [xax].ChartInfoArea.pSeries, xsi

        inc dDataIndex
        mov eax, dDataIndex
      .endw
    .else
      mov eax, [xsi].dDataFrom
      add eax, [xsi].dDataCount
      dec eax
      mov dDataIndex, eax
      .while (SDWORD ptr eax >= [xsi].dDataFrom)
        OCall xsi::ChartXYSeries.ItemAt, 0, dDataIndex

        fld CHT_FLOAT ptr [xax]
        fsub [xdi].ScaleX.fScaleMin
        fmul [xdi].ScaleX.fScaleFactor
        fistp Pnt0.x
        mov edx, [xdi].PlotRect.left
        add Pnt0.x, edx
        fld CHT_FLOAT ptr [xax + sizeof(CHT_FLOAT)]
        fsub [xbx].CHT_SCALE_DATA.fScaleMin
        fmul [xbx].CHT_SCALE_DATA.fScaleFactor
        fistp Pnt0.y
        neg Pnt0.y
        mov edx, [xdi].PlotRect.bottom
        add Pnt0.y, edx

        ;Check if any part of the marker is visible
        mov ecx, Pnt0.x
        mov edx, [xsi].dPxMarkerSize
        shr edx, 1
        lea eax, [ecx + edx]                              ;eax = marker right border
        cmp eax, [xdi].PlotRect.left
        jl @F
        sub ecx, edx                                      ;ecx = marker left border
        cmp ecx, [xdi].PlotRect.right
        jg @F
        mov ecx, Pnt0.y
        lea eax, [ecx + edx]                              ;eax = marker bottom border
        cmp eax, [xdi].PlotRect.top
        jl @F
        sub ecx, edx                                      ;eax = marker top border
        cmp ecx, [xdi].PlotRect.bottom
        jg @F
        OCall xsi.DrawMarkerAt, hDC, Pnt0.x, Pnt0.y

        ;Create an ChartInfoArea for each visible marker
        MemAlloc sizeof(ChartInfoArea)
        OCall [xdi].InfoAreas::DataCollection.Insert, xax

        ;Calc bounding square RECT
        mov edx, [xsi].dPxMarkerSize
        mov ecx, Pnt0.x
        shr edx, 1
        sub ecx, edx
        mov [xax].ChartInfoArea.Rect.left, ecx
        add ecx, [xsi].dPxMarkerSize
        mov [xax].ChartInfoArea.Rect.right, ecx
        mov ecx, Pnt0.y
        sub ecx, edx
        mov [xax].ChartInfoArea.Rect.top, ecx
        add ecx, [xsi].dPxMarkerSize
        mov [xax].ChartInfoArea.Rect.bottom, ecx

        ;Save additional information
        m2m [xax].ChartInfoArea.dDataIndex, dDataIndex, ecx
        mov [xax].ChartInfoArea.pSeries, xsi

      @@:
        dec dDataIndex
        mov eax, dDataIndex
      .endw
    .endif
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
