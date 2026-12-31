; ==================================================================================================
; Title:      ChartBarSeries.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of ChartBarSeries objects.
; Notes:      Version 1.0.0, August 2021
;             Version 1.1.0, November 2026
;               - Drawing decimation (DecBuild).
;             Version 1.2.0, December 2026
;               - DPI awareness. Bar width, bar offset and border width are pixels at 96 DPI and
;                 are scaled to the DPI of the ChartWnd by DpiSync before drawing.
;             Version 1.3.0, December 2026
;               - Sorted bars are merged with the data summary.
;               - Bars without border or with a thin solid border are drawn with few calls (ChtFillBars).
;               - Bars that are only partly visible at the left or right side are drawn.
; ==================================================================================================



; ==================================================================================================
;    ChartBarSeries implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtFillBars
; Purpose:    Fill many rectangles in the passed order.
; Arguments:  Arg1: Output device context.
;             Arg2: -> CHT_POLYPATBLTs.
;             Arg3: Number of rectangles.
; Return:     Nothing.
; Note:       PolyPatBlt draws all rectangles with a single call. This function of gdi32.dll exists in
;             all Windows NT versions, but it is not documented. If it is missing or fails, PatBlt is
;             used.

ChtFillBars proc uses xbx hDC:HDC, pBars:POINTER, dCount:DWORD
  local hPrevBrush:HBRUSH
  if TARGET_BITNESS eq 32
    local dIsWow64:DWORD
  endif

  .if dCount != 0
    .if dPolyPatBltSearched == FALSE
      invoke GetModuleHandle, $OfsCStr("gdi32.dll")
      invoke GetProcAddress, xax, $OfsCStrA("PolyPatBlt")
      mov pPolyPatBlt, xax
      if TARGET_BITNESS eq 32
        ;A 32 bit program on a 64 bit Windows must use entries of 24 bytes, otherwise all bars but the
        ;first one are wrong. A 32 bit Windows uses 20 bytes => PatBlt is used there.
        mov dIsWow64, FALSE
        invoke IsWow64Process, -1, addr dIsWow64        ;-1 = pseudo handle of the current process
        .if dIsWow64 == FALSE
          mov pPolyPatBlt, NULL
        .endif
      endif
      mov dPolyPatBltSearched, TRUE
    .endif
    xor eax, eax
    .if pPolyPatBlt != NULL
      if TARGET_BITNESS eq 32
        mov ebx, pBars
        mov ecx, dCount
        .repeat
          mov [ebx].CHT_POLYPATBLT.dReserved, 0         ;High part of the 64 bit handle
          add ebx, sizeof(CHT_POLYPATBLT)
          dec ecx
        .until ZERO?
      endif
      invoke pPolyPatBlt, hDC, PATCOPY, pBars, dCount, 0
    .endif
    .if eax == FALSE
      mov hPrevBrush, $invoke(GetCurrentObject, hDC, OBJ_BRUSH)
      mov xbx, pBars
      .repeat
        invoke SelectObject, hDC, [xbx].CHT_POLYPATBLT.hBrush
        invoke PatBlt, hDC, [xbx].CHT_POLYPATBLT.sdX, [xbx].CHT_POLYPATBLT.sdY, \
                            [xbx].CHT_POLYPATBLT.sdW, [xbx].CHT_POLYPATBLT.sdH, PATCOPY
        add xbx, sizeof(CHT_POLYPATBLT)
        dec dCount
      .until ZERO?
      invoke SelectObject, hDC, hPrevBrush
    .endif
  .endif
  ret
ChtFillBars endp

; --------------------------------------------------------------------------------------------------
; Macro:      ChtDecAddBar
; Purpose:    Append a merged bar to the decimation cache. The buffer must have room for it.
;             Uses eax and xdx. Expects xsi -> series, xdi -> ChartWnd and the DecBuild locals
;             dIndex (pixel column), dColW, sdPy (bar end), sdBase (zero line) and dItemIndex.
; Arguments:  Arg1: TRUE for a positive bar, FALSE for a negative bar.

ChtDecAddBar macro dPositive:req
  mov eax, [xsi].dDecCount
  imul eax, eax, sizeof(CHT_DEC_BAR)
  mov xdx, [xsi].pDecBuffer
  add xdx, xax                                          ;xdx -> CHT_DEC_BAR
  mov eax, dIndex
  add eax, [xdi].PlotRect.left
  mov [xdx].CHT_DEC_BAR.Rect.left, eax
  add eax, dColW
  mov [xdx].CHT_DEC_BAR.Rect.right, eax
  mov eax, sdPy
  .if SDWORD ptr eax <= sdBase
    mov [xdx].CHT_DEC_BAR.Rect.top, eax
    mov eax, sdBase
    mov [xdx].CHT_DEC_BAR.Rect.bottom, eax
  .else
    mov [xdx].CHT_DEC_BAR.Rect.bottom, eax
    mov eax, sdBase
    mov [xdx].CHT_DEC_BAR.Rect.top, eax
  .endif
  mov eax, [xdx].CHT_DEC_BAR.Rect.top
  .if eax == [xdx].CHT_DEC_BAR.Rect.bottom              ;Keep tiny bars visible (1 px)
    if dPositive
      dec [xdx].CHT_DEC_BAR.Rect.top
    else
      inc [xdx].CHT_DEC_BAR.Rect.bottom
    endif
  .endif
  m2m [xdx].CHT_DEC_BAR.dDataIndex, dItemIndex, eax
  inc [xsi].dDecCount
endm

; --------------------------------------------------------------------------------------------------
; Method:     ChartBarSeries.DecBuild
; Purpose:    Build the decimation cache if the chart state changed since the last build.
;             When more than one bar per 2 pixel columns is visible, the bars are merged by the pixel
;             column of their center. Each column keeps its max positive and its min
;             negative value, so spikes and negative bars stay visible. Each merged bar keeps the
;             index of its extreme data point, so tooltips and hit-testing see real data.
; Arguments:  None.
; Return:     eax = TRUE if the decimated cache has to be drawn, otherwise FALSE.

Method ChartBarSeries.DecBuild, uses xbx xdi xsi
  local dFirst:DWORD, dEnd:DWORD, dIndex:DWORD, dPlotW:DWORD, dColW:DWORD, dNeeded:DWORD
  local sdPx:SDWORD, sdPy:SDWORD, sdBase:SDWORD, dItemIndex:DWORD
  local pBuckets:POINTER, xSize:XWORD, dVisible:DWORD, dStop:DWORD, MinMax:CHT_MINMAX
  local sdToLeft:SDWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  .ifBitSet [xsi].dFlags, CHT_SERIES_USE_Y2
    lea xbx, [xdi].ScaleY2
  .else
    lea xbx, [xdi].ScaleY1
  .endif

  OCall xsi.DecCheck, xbx, [xsi].sdPxBarOffset
  .if eax == FALSE
    ;Rebuild the cache
    mov [xsi].dDecCount, 0
    mov [xsi].dDecState, CHT_DEC_DIRECT
    OCall xsi.DecFindRange, addr dFirst, addr dEnd      ;eax = visible bars
    mov dVisible, eax
    ;The offset can move more bars into the plot area
    mov eax, [xsi].sdPxBarOffset
    neg eax
    mov sdToLeft, eax
    OCall xsi.DecWiden, addr dFirst, addr dEnd, [xsi].sdPxBarOffset, sdToLeft
    mov eax, dVisible
    mov ecx, [xdi].PlotRect.right
    sub ecx, [xdi].PlotRect.left
    mov dPlotW, ecx
    shr ecx, 1
    .if (eax > ecx) && ([xsi].dFlags & CHT_SERIES_SHOW_DEPICTION)
      ;Bar width: 1 px if there is more than one bar per pixel column, otherwise 2 px
      mov dColW, 1
      .if eax < dPlotW
        mov dColW, 2
      .endif
      mov ecx, [xsi].dPxBarWidth
      .if (ecx != 0) && (ecx < dColW)
        mov dColW, ecx
      .endif

      ;Reserve room for 2 bars per pixel column
      mov eax, dPlotW
      imul eax, eax, 2*sizeof(CHT_DEC_BAR)
      mov dNeeded, eax
      OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dNeeded
      .if xax != NULL
        ;Zero line
        fldz
        fsub [xbx].CHT_SCALE_DATA.fScaleMin
        fmul [xbx].CHT_SCALE_DATA.fScaleFactor
        ChtDecClampSt0
        fistp sdBase
        neg sdBase
        mov eax, [xdi].PlotRect.bottom
        add sdBase, eax

        .ifBitSet [xsi].dFlags, CHT_SERIES_X_SORTED
          ;Ascending X values: each pixel column is a data range. Min and max are found with the
          ;data summary, so only a small part of the data is read.
          mov [xsi].dDecState, CHT_DEC_DECIMATED
          mov eax, dFirst
          .while eax < dEnd
            shl xax, 1 + $Log2(sizeof(CHT_FLOAT))
            add xax, [xsi].pData                        ;xax -> (X, Y)
            mov xcx, xax
            ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
            OCall xsi.DecColumnEnd, dFirst, dEnd, sdPx
            mov dStop, eax
            mov eax, sdPx
            sub eax, [xdi].PlotRect.left
            add eax, [xsi].sdPxBarOffset                ;eax = pixel column
            .if (SDWORD ptr eax >= 0) && (eax < dPlotW)
              mov dIndex, eax
              OCall xsi.DecMinMax, dFirst, dStop, addr MinMax
              .if MinMax.dMaxIndex != -1
                fldz
                fld MinMax.fTop
                fcomip st(0), st(1)
                fUnload
                .if !CARRY? && !ZERO?                   ;Max > 0 => positive bar
                  m2m dItemIndex, MinMax.dMaxIndex, eax
                  ChtDecToPixY sdPy, MinMax.fTop, xdi, xbx
                  ChtDecAddBar TRUE
                .endif
              .endif
              .if MinMax.dMinIndex != -1
                fldz
                fld MinMax.fLow
                fcomip st(0), st(1)
                fUnload
                .if CARRY?                              ;Min < 0 => negative bar
                  m2m dItemIndex, MinMax.dMinIndex, eax
                  ChtDecToPixY sdPy, MinMax.fLow, xdi, xbx
                  ChtDecAddBar FALSE
                .endif
              .endif
            .endif
            mov eax, dStop
            mov dFirst, eax
          .endw

        .else
          mov eax, dPlotW
          imul eax, eax, sizeof(CHT_DEC_BAR_BUCKET)
          mov xSize, xax
          MemAlloc xSize, MEM_INIT_ZERO
          mov pBuckets, xax
          .if xax != NULL
            mov [xsi].dDecState, CHT_DEC_DECIMATED

            ;Put each bar in the bucket of its pixel column
            m2m dIndex, dFirst, eax
            mov eax, dIndex
            .while eax < dEnd
              mov ecx, eax
              shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
              add xcx, [xsi].pData                      ;xcx -> (X, Y)
              ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
              mov eax, sdPx
              sub eax, [xdi].PlotRect.left
              add eax, [xsi].sdPxBarOffset            ;eax = pixel column
              .if (SDWORD ptr eax >= 0) && (eax < dPlotW)
                imul eax, eax, sizeof(CHT_DEC_BAR_BUCKET)
                mov xdx, pBuckets
                add xdx, xax                            ;xdx -> CHT_DEC_BAR_BUCKET
                fld CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)] ;Y
                fldz                                    ;0 | Y
                fcomip st(0), st(1)                     ;Y
                .if PARITY?                             ;Y is NaN => ignore
                .elseif CARRY?                          ;0 < Y => positive bar
                  .if [xdx].CHT_DEC_BAR_BUCKET.dMaxIndex != 0
                    fld [xdx].CHT_DEC_BAR_BUCKET.fMaxVal     ;Max | Y
                    fcomip st(0), st(1)                 ;Y
                    jae @@SkipMax                       ;Max >= Y
                  .endif
                  fst [xdx].CHT_DEC_BAR_BUCKET.fMaxVal
                  mov eax, dIndex
                  inc eax
                  mov [xdx].CHT_DEC_BAR_BUCKET.dMaxIndex, eax
                @@SkipMax:
                .elseif !ZERO?                          ;0 > Y => negative bar
                  .if [xdx].CHT_DEC_BAR_BUCKET.dMinIndex != 0
                    fld [xdx].CHT_DEC_BAR_BUCKET.fMinVal     ;Min | Y
                    fcomip st(0), st(1)                 ;Y
                    jbe @@SkipMin                       ;Min <= Y
                  .endif
                  fst [xdx].CHT_DEC_BAR_BUCKET.fMinVal
                  mov eax, dIndex
                  inc eax
                  mov [xdx].CHT_DEC_BAR_BUCKET.dMinIndex, eax
                @@SkipMin:
                .endif
                fUnload                                 ;Y = 0 draws nothing
              .endif
              inc dIndex
              mov eax, dIndex
            .endw

            ;Create the merged bars
            mov dIndex, 0
            mov eax, dIndex
            .while eax < dPlotW
              imul eax, eax, sizeof(CHT_DEC_BAR_BUCKET)
              mov xcx, pBuckets
              add xcx, xax                              ;xcx -> CHT_DEC_BAR_BUCKET
              mov eax, [xcx].CHT_DEC_BAR_BUCKET.dMaxIndex
              .if eax != 0
                dec eax
                mov dItemIndex, eax
                ChtDecToPixY sdPy, <[xcx].CHT_DEC_BAR_BUCKET.fMaxVal>, xdi, xbx
                ChtDecAddBar TRUE
              .endif
              mov eax, [xcx].CHT_DEC_BAR_BUCKET.dMinIndex
              .if eax != 0
                dec eax
                mov dItemIndex, eax
                ChtDecToPixY sdPy, <[xcx].CHT_DEC_BAR_BUCKET.fMinVal>, xdi, xbx
                ChtDecAddBar FALSE
              .endif
              inc dIndex
              mov eax, dIndex
            .endw
            MemFree pBuckets
          .endif
        .endif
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
; Method:     ChartBarSeries.DpiSync
; Purpose:    Scale the Setup sizes, given in pixels at 96 DPI, to the DPI of the owner ChartWnd.
;             Results: dPxBarWidth, sdPxBarOffset and dPxBorderWidth.
; Arguments:  None.
; Return:     Nothing.

Method ChartBarSeries.DpiSync, uses xdi xsi
  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  ChtDpiScale [xsi].Setup.dBarWidth, xdi
  mov [xsi].dPxBarWidth, eax
  ChtDpiScale [xsi].Setup.sdBarOffset, xdi
  mov [xsi].sdPxBarOffset, eax
  ChtDpiScale [xsi].Setup.dBorderWidth, xdi
  mov [xsi].dPxBorderWidth, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartBarSeries.Draw
; Purpose:    Draw the series bar representation.
; Arguments:  Arg1: hDC.
; Return:     Nothing.

Method ChartBarSeries.Draw, uses xbx xdi xsi, hDC:HDC
  local hRgn:HRGN, hPrevRgn:HRGN, hPrvPen:HPEN, hPrvBrush:HBRUSH
  local Pnt:POINT, Bounds:RECT, Intersection:RECT, dHadClipRgn:DWORD
  local dDecimated:DWORD, dFirst:DWORD, dEnd:DWORD, sdToRight:SDWORD, sdToLeft:SDWORD
  local Bars[CHT_BAR_BATCH]:CHT_POLYPATBLT, dBatch:DWORD, hFrameBrush:HBRUSH, hFillBrush:HBRUSH

  SetObject xsi
  OCall xsi.DpiSync                                     ;Setup sizes => pixels of the current DPI
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner
  assume xdi:$ObjPtr(ChartWnd)

  ;Clip drowing to the plotarea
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

  .ifBitSet [xsi].dFlags, CHT_SERIES_SHOW_DEPICTION
    .ifBitSet [xdi].dFlags, CHT_WND_COLOR
      mov eax, [xsi].Setup.BorderColor
    .else
      mov eax, $RGB(000,000,000)
    .endif
    invoke ChtCreatePen, [xsi].Setup.dBorderStyle, [xsi].dPxBorderWidth, eax
    mov hPrvPen, $invoke(SelectObject, hDC, xax)

    .if [xsi].Setup.dFillStyle == BAR_FILL_STYLE_SOLID
      .ifBitSet [xdi].dFlags, CHT_WND_COLOR
        mov eax, [xsi].Setup.FillColorBack
      .else
        mov eax, $RGB(255,255,255)
      .endif
      invoke CreateSolidBrush, eax
    .else
      .ifBitSet [xdi].dFlags, CHT_WND_COLOR
        invoke SetBkMode, hDC, OPAQUE
        invoke SetBkColor, hDC, [xsi].Setup.FillColorBack
        invoke CreateHatchBrush, [xsi].Setup.dFillStyle, [xsi].Setup.FillColorFore
      .else
        invoke SetBkMode, hDC, OPAQUE
        invoke SetBkColor, hDC, $RGB(255,255,255) 
        invoke CreateHatchBrush, [xsi].Setup.dFillStyle, $RGB(000,000,000)
      .endif
    .endif
    mov hPrvBrush, $invoke(SelectObject, hDC, xax)

    .if dDecimated != FALSE
      ;Draw the cached merged bars, without border
      OCall xsi.DrawMerged, hDC
    .else
      ;Bars with a thin solid border are collected and filled with few calls
      mov dBatch, 0
      mov hFrameBrush, 0
      .if ([xsi].Setup.dBorderStyle == PS_SOLID) && ([xsi].dPxBorderWidth <= 1)
        mov hFillBrush, $invoke(GetCurrentObject, hDC, OBJ_BRUSH)
        mov eax, $RGB(000,000,000)
        .ifBitSet [xdi].dFlags, CHT_WND_COLOR
          mov eax, [xsi].Setup.BorderColor
        .endif
        mov hFrameBrush, $invoke(CreateSolidBrush, eax)
      .endif

      ;Only the bars that can reach into the plot area
      OCall xsi.DecFindRange, addr dFirst, addr dEnd
      mov eax, [xsi].dPxBarWidth
      add eax, [xsi].dPxBorderWidth
      mov ecx, eax
      add eax, [xsi].sdPxBarOffset
      mov sdToRight, eax
      sub ecx, [xsi].sdPxBarOffset
      mov sdToLeft, ecx
      OCall xsi.DecWiden, addr dFirst, addr dEnd, sdToRight, sdToLeft
      mov ebx, dEnd
      dec ebx

      fld [xdi].ScaleX.fScaleMin
      fld [xdi].ScaleX.fScaleFactor
      .ifBitClr [xsi].dFlags, CHT_SERIES_USE_Y2
        fld [xdi].ScaleY1.fScaleMin
        fld [xdi].ScaleY1.fScaleFactor        ;Y1.fScaleFactor|Y1.fScaleMin|X.fScaleFactor|X.fScaleMin
      .else
        fld [xdi].ScaleY2.fScaleMin
        fld [xdi].ScaleY2.fScaleFactor        ;Y2.fScaleFactor|Y2.fScaleMin|X.fScaleFactor|X.fScaleMin
      .endif

      .while (SDWORD ptr ebx >= dFirst)
        OCall xsi::ChartBarSeries.ItemAt, 0, ebx
        fld CHT_FLOAT ptr [xax + 1*sizeof(CHT_FLOAT)]     ;Y
        fsub st(0), st(2)
        fmul st(0), st(1)
        fistp Bounds.top
        neg Bounds.top
        mov edx, [xdi].PlotRect.bottom
        add Bounds.top, edx

        fldz
        fsub st(0), st(2)
        fmul st(0), st(1)
        fistp Bounds.bottom
        neg Bounds.bottom
        mov edx, [xdi].PlotRect.bottom
        add Bounds.bottom, edx

        ;Normalize the RECT for negative values (top must be above bottom)
        mov ecx, Bounds.top
        mov edx, Bounds.bottom
        .if SDWORD ptr ecx > edx
          mov Bounds.top, edx
          mov Bounds.bottom, ecx
        .endif

        fld CHT_FLOAT ptr [xax]                           ;X
        fsub st(0), st(4)
        fmul st(0), st(3)
        fistp Pnt.x
        mov edx, [xdi].PlotRect.left
        add edx, [xsi].sdPxBarOffset
        add Pnt.x, edx

        mov ecx, [xsi].dPxBarWidth
        mov eax, ecx
        shr ecx, 1
        mov edx, Pnt.x
        sub edx, ecx
        mov Bounds.left, edx
        add edx, eax
        mov Bounds.right, edx

        .if hFrameBrush == 0
          invoke Rectangle, hDC, Bounds.left, Bounds.top, Bounds.right, Bounds.bottom
        .else
          ;Same pixels as Rectangle: the frame is filled first, then the inner part
          .if dBatch >= CHT_BAR_BATCH - 1
            invoke ChtFillBars, hDC, addr Bars, dBatch
            mov dBatch, 0
          .endif
          mov eax, dBatch
          imul eax, eax, sizeof(CHT_POLYPATBLT)
          lea xdx, Bars
          add xdx, xax
          m2m [xdx].CHT_POLYPATBLT.hBrush, hFrameBrush, xax
          mov eax, Bounds.left
          mov [xdx].CHT_POLYPATBLT.sdX, eax
          mov ecx, Bounds.right
          sub ecx, eax
          mov [xdx].CHT_POLYPATBLT.sdW, ecx
          mov eax, Bounds.top
          mov [xdx].CHT_POLYPATBLT.sdY, eax
          mov eax, Bounds.bottom
          sub eax, Bounds.top
          mov [xdx].CHT_POLYPATBLT.sdH, eax
          .if (SDWORD ptr eax > 0) && (SDWORD ptr ecx > 0)
            inc dBatch
            .if (SDWORD ptr eax > 2) && (SDWORD ptr ecx > 2)
              sub eax, 2
              sub ecx, 2
              mov [xdx + sizeof(CHT_POLYPATBLT)].CHT_POLYPATBLT.sdH, eax
              mov [xdx + sizeof(CHT_POLYPATBLT)].CHT_POLYPATBLT.sdW, ecx
              mov eax, Bounds.left
              inc eax
              mov [xdx + sizeof(CHT_POLYPATBLT)].CHT_POLYPATBLT.sdX, eax
              mov eax, Bounds.top
              inc eax
              mov [xdx + sizeof(CHT_POLYPATBLT)].CHT_POLYPATBLT.sdY, eax
              m2m [xdx + sizeof(CHT_POLYPATBLT)].CHT_POLYPATBLT.hBrush, hFillBrush, xax
              inc dBatch
            .endif
          .endif
        .endif

        ;Check if any part of the bar is visible taking the border into account
        mov ecx, [xsi].dPxBorderWidth
        shr ecx, 1
        sub Bounds.left, ecx
        mov edx, Bounds.left
        add edx, [xsi].dPxBarWidth
        add edx, [xsi].dPxBorderWidth
        mov Bounds.right, edx

        mov edx, Bounds.bottom
        sub edx, Bounds.top
        sub Bounds.top, ecx
        mov ecx, Bounds.top
        add ecx, edx
        add ecx, [xsi].dPxBorderWidth
        mov Bounds.bottom, ecx

        ;Create an ChartInfoArea for each visible bar
        invoke IntersectRect, addr Intersection, addr [xdi].PlotRect, addr Bounds
        .if eax != 0
          MemAlloc sizeof(ChartInfoArea)                                          ;§§§
          OCall [xdi].InfoAreas::DataCollection.Insert, xax
          s2s [xax].ChartInfoArea.Rect, Intersection, xcx, xdx, xmm0, xmm1
          ;Save additional information
          mov [xax].ChartInfoArea.pSeries, xsi
          mov [xax].ChartInfoArea.dDataIndex, ebx
        .endif
        dec ebx
      .endw
      fUnload 4
      .if hFrameBrush != 0
        invoke ChtFillBars, hDC, addr Bars, dBatch
        invoke DeleteObject, hFrameBrush
      .endif
    .endif
    invoke DeleteObject, $invoke(SelectObject, hDC, hPrvBrush)
    invoke DeleteObject, $invoke(SelectObject, hDC, hPrvPen)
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
; Method:     ChartBarSeries.DrawMerged
; Purpose:    Draw the merged bars of the cache, without border, and create their InfoAreas.
; Arguments:  Arg1: hDC. The brush of the bars is selected.
; Return:     Nothing.

Method ChartBarSeries.DrawMerged, uses xbx xdi xsi, hDC:HDC
  local Bars[CHT_BAR_BATCH]:CHT_POLYPATBLT, dBatch:DWORD, dIndex:DWORD, hBrush:HBRUSH
  local Intersection:RECT, dCount:DWORD

  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(Collection).pOwner                ;xdi -> ChartWnd
  assume xdi:$ObjPtr(ChartWnd)

  mov hBrush, $invoke(GetCurrentObject, hDC, OBJ_BRUSH)
  mov dIndex, 0
  mov eax, dIndex
  .while eax < [xsi].dDecCount
    ;Collect the next rectangles
    mov dBatch, 0
    lea xbx, Bars
    xor eax, eax
    .while eax < CHT_BAR_BATCH
      mov eax, dIndex
      .break .if eax >= [xsi].dDecCount
      imul eax, eax, sizeof(CHT_DEC_BAR)
      add xax, [xsi].pDecBuffer
      mov ecx, [xax].CHT_DEC_BAR.Rect.left
      mov [xbx].CHT_POLYPATBLT.sdX, ecx
      mov edx, [xax].CHT_DEC_BAR.Rect.right
      sub edx, ecx
      mov [xbx].CHT_POLYPATBLT.sdW, edx
      mov ecx, [xax].CHT_DEC_BAR.Rect.top
      mov [xbx].CHT_POLYPATBLT.sdY, ecx
      mov edx, [xax].CHT_DEC_BAR.Rect.bottom
      sub edx, ecx
      mov [xbx].CHT_POLYPATBLT.sdH, edx
      m2m [xbx].CHT_POLYPATBLT.hBrush, hBrush, xcx
      add xbx, sizeof(CHT_POLYPATBLT)
      inc dIndex
      inc dBatch
      mov eax, dBatch
    .endw
    invoke ChtFillBars, hDC, addr Bars, dBatch
    mov eax, dIndex
  .endw

  ;Create an ChartInfoArea for each visible merged bar
  mov eax, [xsi].dDecCount
  .if eax != 0
    mov dCount, eax
    OCall xsi.InfoReserve, dCount
    mov xbx, [xsi].pDecBuffer
    .repeat
      invoke IntersectRect, addr Intersection, addr [xdi].PlotRect, addr [xbx].CHT_DEC_BAR.Rect
      .if eax != 0
        MemAlloc sizeof(ChartInfoArea)
        .break .if xax == NULL
        s2s [xax].ChartInfoArea.Rect, Intersection, xcx, xdx, xmm0, xmm1
        mov [xax].ChartInfoArea.pSeries, xsi
        m2m [xax].ChartInfoArea.dDataIndex, [xbx].CHT_DEC_BAR.dDataIndex, ecx
        OCall [xdi].InfoAreas::DataCollection.Insert, xax
      .endif
      add xbx, sizeof(CHT_DEC_BAR)
      dec dCount
    .until ZERO?
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartBarSeries.GetSetupDialogTab
; Purpose:    Creates a new Tab dialog for this series.
; Arguments:  Arg1: Parent window HANDLE.
;             Arg2: -> MaskedImageList.
; Return:     xax -> ChartBarTabSeries.

ifdef INCLUDE_CHART_SETUP_DIALOG
Method ChartBarSeries.GetSetupDialogTab, uses xbx, hParent:HWND, pImageList:$ObjPtr(MaskedImageList)
  ;Create a new modeless dialog
  ;It is destroyed when it is disposed from the parent collection.
  mov xbx, $New(ChartBarTabSeries)
  OCall xbx::ChartBarTabSeries.Init, pSelf, hParent, pImageList
  mov xax, xbx
MethodEnd
endif

; --------------------------------------------------------------------------------------------------
; Method:     ChartBarSeries.Load
; Purpose:    Load buffer data from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

Method ChartBarSeries.Load, uses xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  OCall pStream::Stream.BinRead, addr [xsi].Setup, sizeof(SeriesSetupBar)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartBarSeries.Store
; Purpose:    Store buffer data to a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method ChartBarSeries.Store, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream
  OCall pStream::Stream.BinWrite, addr [xsi].Setup, sizeof(SeriesSetupBar)
MethodEnd
