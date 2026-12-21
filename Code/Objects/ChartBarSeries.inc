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
; ==================================================================================================



; ==================================================================================================
;    ChartBarSeries implementation
; ==================================================================================================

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
;             When more than one bar per 2 pixel columns is visible, the bars are put in buckets by
;             the pixel column of their center. Each column keeps its max positive and its min
;             negative value, so spikes and negative bars stay visible. Each merged bar keeps the
;             index of its extreme data point, so tooltips and hit-testing see real data.
; Arguments:  None.
; Return:     eax = TRUE if the decimated cache has to be drawn, otherwise FALSE.

Method ChartBarSeries.DecBuild, uses xbx xdi xsi
  local dFirst:DWORD, dEnd:DWORD, dIndex:DWORD, dPlotW:DWORD, dColW:DWORD, dNeeded:DWORD
  local sdPx:SDWORD, sdPy:SDWORD, sdBase:SDWORD, dItemIndex:DWORD
  local pBuckets:POINTER, xSize:XWORD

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

      mov eax, dPlotW
      imul eax, eax, sizeof(CHT_DEC_BAR_BUCKET)
      mov xSize, xax
      MemAlloc xSize, MEM_INIT_ZERO
      mov pBuckets, xax
      .if xax != NULL
        ;Reserve room for 2 bars per pixel column
        mov eax, dPlotW
        imul eax, eax, 2*sizeof(CHT_DEC_BAR)
        mov dNeeded, eax
        OCall xsi.DecGrow, addr [xsi].pDecBuffer, addr [xsi].dDecCapacity, dNeeded
        .if xax != NULL
          mov [xsi].dDecState, CHT_DEC_DECIMATED

          ;Put each bar in the bucket of its pixel column
          m2m dIndex, dFirst, eax
          mov eax, dIndex
          .while eax < dEnd
            mov ecx, eax
            shl xcx, 1 + $Log2(sizeof(CHT_FLOAT))
            add xcx, [xsi].pData                        ;xcx -> (X, Y)
            ChtDecToPixX sdPx, <CHT_FLOAT ptr [xcx]>, xdi
            mov eax, sdPx
            sub eax, [xdi].PlotRect.left
            add eax, [xsi].sdPxBarOffset            ;eax = pixel column
            .if (SDWORD ptr eax >= 0) && (eax < dPlotW)
              imul eax, eax, sizeof(CHT_DEC_BAR_BUCKET)
              mov xdx, pBuckets
              add xdx, xax                              ;xdx -> CHT_DEC_BAR_BUCKET
              fld CHT_FLOAT ptr [xcx + sizeof(CHT_FLOAT)] ;Y
              fldz                                      ;0 | Y
              fcomip st(0), st(1)                       ;Y
              .if PARITY?                               ;Y is NaN => ignore
              .elseif CARRY?                            ;0 < Y => positive bar
                .if [xdx].CHT_DEC_BAR_BUCKET.dMaxIndex != 0
                  fld [xdx].CHT_DEC_BAR_BUCKET.fMaxVal     ;Max | Y
                  fcomip st(0), st(1)                   ;Y
                  jae @@SkipMax                         ;Max >= Y
                .endif
                fst [xdx].CHT_DEC_BAR_BUCKET.fMaxVal
                mov eax, dIndex
                inc eax
                mov [xdx].CHT_DEC_BAR_BUCKET.dMaxIndex, eax
              @@SkipMax:
              .elseif !ZERO?                            ;0 > Y => negative bar
                .if [xdx].CHT_DEC_BAR_BUCKET.dMinIndex != 0
                  fld [xdx].CHT_DEC_BAR_BUCKET.fMinVal     ;Min | Y
                  fcomip st(0), st(1)                   ;Y
                  jbe @@SkipMin                         ;Min <= Y
                .endif
                fst [xdx].CHT_DEC_BAR_BUCKET.fMinVal
                mov eax, dIndex
                inc eax
                mov [xdx].CHT_DEC_BAR_BUCKET.dMinIndex, eax
              @@SkipMin:
              .endif
              fUnload                                   ;Y = 0 draws nothing
            .endif
            inc dIndex
            mov eax, dIndex
          .endw

          ;Zero line
          fldz
          fsub [xbx].CHT_SCALE_DATA.fScaleMin
          fmul [xbx].CHT_SCALE_DATA.fScaleFactor
          ChtDecClampSt0
          fistp sdBase
          neg sdBase
          mov eax, [xdi].PlotRect.bottom
          add sdBase, eax

          ;Create the merged bars
          mov dIndex, 0
          mov eax, dIndex
          .while eax < dPlotW
            imul eax, eax, sizeof(CHT_DEC_BAR_BUCKET)
            mov xcx, pBuckets
            add xcx, xax                                ;xcx -> CHT_DEC_BAR_BUCKET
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
        .endif
        MemFree pBuckets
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
  local dDecimated:DWORD, dItemIndex:DWORD, dBarW:DWORD, dBarH:DWORD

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
      xor ebx, ebx
      .while ebx < [xsi].dDecCount
        mov eax, ebx
        imul eax, eax, sizeof(CHT_DEC_BAR)
        add xax, [xsi].pDecBuffer
        s2s Bounds, [xax].CHT_DEC_BAR.Rect, xcx, xdx, xmm0, xmm1
        m2m dItemIndex, [xax].CHT_DEC_BAR.dDataIndex, ecx
        mov eax, Bounds.right
        sub eax, Bounds.left
        mov dBarW, eax
        mov eax, Bounds.bottom
        sub eax, Bounds.top
        mov dBarH, eax
        invoke PatBlt, hDC, Bounds.left, Bounds.top, dBarW, dBarH, PATCOPY

        ;Create an ChartInfoArea for each visible merged bar
        invoke IntersectRect, addr Intersection, addr [xdi].PlotRect, addr Bounds
        .if eax != 0
          MemAlloc sizeof(ChartInfoArea)
          OCall [xdi].InfoAreas::DataCollection.Insert, xax
          s2s [xax].ChartInfoArea.Rect, Intersection, xcx, xdx, xmm0, xmm1
          ;Save additional information
          mov [xax].ChartInfoArea.pSeries, xsi
          m2m [xax].ChartInfoArea.dDataIndex, dItemIndex, ecx
        .endif
        inc ebx
      .endw
    .else
      mov ebx, [xsi].dDataFrom
      add ebx, [xsi].dDataCount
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

      .while (SDWORD ptr ebx >= [xsi].dDataFrom)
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

        invoke Rectangle, hDC, Bounds.left, Bounds.top, Bounds.right, Bounds.bottom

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
; Method:    ChartBarSeries.Scan
; Purpose:   Scan the buffers X and Y data to find the min and max values => Min & Max indices are set.
; Arguments: Arg1: First element index, starting from 0 to dCapacity - 1.
;            Arg2: Element count.
; Return:    Nothing.

Method ChartBarSeries.Scan, uses xbx xdi xsi, dFrom:DWORD, dCount:DWORD
  local dMaxX:DWORD, dMinX:DWORD, dMaxY:DWORD, dMinY:DWORD, dSorted:DWORD

  SetObject xsi
  mov [xsi].dDecState, CHT_DEC_INVALID                  ;Data may have changed
  mov dSorted, TRUE
  mov edi, dCount
  .if edi != 0
    mov ebx, dFrom
    mov dMaxX, edi
    mov dMinX, edi
    mov dMaxY, edi
    mov dMinY, edi
    shl ebx, 1 + $Log2(sizeof(CHT_FLOAT))
    add xbx, [xsi].pData

    fld CHT_FLOAT ptr [xbx]                               ;Load first X data
    fld st(0)                                             ;Copy it
    fld CHT_FLOAT ptr [xbx + sizeof(CHT_FLOAT)]           ;Load first Y data
    fld st(0)                                             ;Copy it
    dec edi
    .while !ZERO?                                         ;MaxY | MinY | MaxX | MinX
      add xbx, 2*sizeof(CHT_FLOAT)
      fld CHT_FLOAT ptr [xbx]                             ;  X  | MaxY | MinY | MaxX | MinX
      fcomi st(0), st(3)                                  ;Compare with maximum
      .if !CARRY?                                         ;st(0) > st(1)
        mov dMaxX, edi
        fst st(3)                                         ;Store new max
      .else
        mov dSorted, FALSE                                ;X is below a previous X
      .endif
      fcomi st(0), st(4)                                  ;Compare with minimum
      .if CARRY?                                          ;st(0) < st(1)
        mov dMinX, edi
        fst st(4)                                         ;Store new min
      .endif
      fUnload 1                                           ;MaxY | MinY | MaxX | MinX

      fld CHT_FLOAT ptr [xbx + sizeof(CHT_FLOAT)]         ;  Y  | MaxY | MinY | MaxX | MinX
      fcomi st(0), st(1)                                  ;Compare with maximum
      .if !CARRY?                                         ;st(0) > st(1)
        mov dMaxY, edi
        fst st(1)                                         ;Store new max
      .endif
      fcomi st(0), st(2)                                  ;Compare with minimum
      .if CARRY?                                          ;st(0) < st(1)
        mov dMinY, edi
        fst st(2)                                         ;Store new min
      .endif
      fUnload 1                                           ;MaxY | MinY | MaxX | MinX

      dec edi
    .endw
    fUnload 4                                             ;Unload FPU stack

    mov edx, dCount
    mov ecx, dFrom

    mov eax, edx
    sub eax, dMaxX                                        ;Calculate index of max data X
    add eax, ecx
    mov [xsi].dDataMaxXIndex, eax
    mov eax, edx
    sub eax, dMinX                                        ;Calculate index of min data X
    add eax, ecx
    mov [xsi].dDataMinXIndex, eax

    mov eax, edx
    sub eax, dMaxY                                        ;Calculate index of max data Y
    add eax, ecx
    mov [xsi].dDataMaxYIndex, eax
    sub edx, dMinY                                        ;Calculate index of min data Y
    add edx, ecx
    mov [xsi].dDataMinYIndex, edx

  .else
    mov ecx, -1
    mov [xsi].dDataMaxXIndex, ecx
    mov [xsi].dDataMinXIndex, ecx
    mov [xsi].dDataMaxYIndex, ecx
    mov [xsi].dDataMinYIndex, ecx
  .endif

  .if dSorted != FALSE
    BitSet [xsi].dFlags, CHT_SERIES_X_SORTED
  .else
    BitClr [xsi].dFlags, CHT_SERIES_X_SORTED
  .endif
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
