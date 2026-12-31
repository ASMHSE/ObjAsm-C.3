; ==================================================================================================
; Title:      ChartHeatWnd.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of ChartHeatWnd objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================



; ==================================================================================================
;    ChartHeatWnd implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatWnd.Calc
; Purpose:    Compute the chart layout and reserve the space for the legend at the right side.
; Arguments:  Arg1: Output device context.
;             Arg2: -> Output rect.
; Return:     Nothing.

Method ChartHeatWnd.Calc, uses xbx xdi xsi, hDC:HDC, pOutRect:PRECT
  local Area:RECT, hPrevFont:HFONT, dGap:DWORD, dBarWidth:DWORD, dNeeded:DWORD, sdPlotH:SDWORD

  SetObject xsi
  ACall xsi.Calc, hDC, pOutRect                         ;Defines the plot height

  m2z [xsi].LegendRect.left
  m2z [xsi].LegendRect.right
  .ifBitSet [xsi].dHeatFlags, CHT_HEAT_SHOW_LEGEND
    mov xdi, $OCall(xsi.GetHeatSeries)
    .if xdi != NULL
      assume xdi:$ObjPtr(ChartHeatSeries)
      OCall xdi::ChartHeatSeries.CalcScaleZ

      ;Same metrics as the other scales
      m2m [xdi].ScaleZ.dDivMjrLen, [xsi].ScaleY1.dDivMjrLen, eax
      m2m [xdi].ScaleZ.dDivMnrLen, [xsi].ScaleY1.dDivMnrLen, eax
      m2m [xdi].ScaleZ.dLabelSep, [xsi].ScaleY1.dLabelSep, eax
      m2m [xdi].ScaleZ.dTitleSep, [xsi].ScaleY1.dTitleSep, eax
      mov eax, [xsi].PlotRect.bottom
      sub eax, [xsi].PlotRect.top
      mov sdPlotH, eax
      mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFontHorz)
      OCall xsi.CalcScaleDivs, addr [xdi].ScaleZ, hDC, sdPlotH

      ;Width = Gap + Bar + Divisions + Labels + Title
      m2m dBarWidth, [xsi].TextMetricHorz.tmHeight, eax
      mov dGap, eax
      mov ebx, eax
      add ebx, eax
      invoke ChtTickLength, addr [xdi].ScaleZ, TRUE
      add ebx, eax
      .ifBitSet [xdi].ScaleZ.dFlags, CHT_SCALE_SHOW_LABEL
        invoke ChtLabelWidth, hDC, addr [xdi].ScaleZ
        add ebx, eax
        add ebx, [xdi].ScaleZ.dLabelSep
      .endif
      .ifBitSet [xdi].ScaleZ.dFlags, CHT_SCALE_SHOW_TITLE
        .if [xdi].ScaleZ.pTitle != NULL
          add ebx, [xsi].TextMetricVert.tmHeight
          add ebx, [xdi].ScaleZ.dTitleSep
        .endif
      .endif
      invoke SelectObject, hDC, hPrevFont
      mov dNeeded, ebx

      ;Hide the legend if it would take more than half of the plot width
      mov eax, [xsi].PlotRect.right
      sub eax, [xsi].PlotRect.left
      shr eax, 1
      .if (SDWORD ptr eax > dNeeded) && (sdPlotH > 0)
        m2m [xsi].sdLegendEnd, [xsi].DrawRect.right, eax
        mov xcx, pOutRect
        s2s Area, RECT ptr [xcx], xax, xdx, xmm0, xmm1
        mov eax, dNeeded
        sub Area.right, eax
        ACall xsi.Calc, hDC, addr Area

        mov eax, [xsi].DrawRect.right
        add eax, dGap
        mov [xsi].LegendRect.left, eax
        add eax, dBarWidth
        mov [xsi].LegendRect.right, eax
        m2m [xsi].LegendRect.top, [xsi].PlotRect.top, eax
        m2m [xsi].LegendRect.bottom, [xsi].PlotRect.bottom, eax

        ;Pixels per unit
        fild sdPlotH
        fld [xdi].ScaleZ.fScaleMax
        fsub [xdi].ScaleZ.fScaleMin
        fdivp st(1), st(0)
        fstp [xdi].ScaleZ.fScaleFactor
      .endif
      assume xdi:NOTHING
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatWnd.DrawFrame
; Purpose:    Draw the chart frame and the legend.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartHeatWnd.DrawFrame, uses xsi, hDC:HDC
  local sdViewRight:SDWORD

  SetObject xsi
  mov eax, [xsi].LegendRect.right
  .if eax != [xsi].LegendRect.left
    ;The background must also cover the legend. Afterwards, ViewRect is used to find out which scale
    ;was clicked, and it must not include the legend.
    m2m sdViewRight, [xsi].ViewRect.right, eax
    mov eax, [xsi].sdLegendEnd
    add eax, [xsi].DpiPadding.right
    mov [xsi].ViewRect.right, eax
    ACall xsi.DrawFrame, hDC
    m2m [xsi].ViewRect.right, sdViewRight, eax
    OCall xsi.DrawLegend, hDC
  .else
    ACall xsi.DrawFrame, hDC
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatWnd.DrawLegend
; Purpose:    Draw the color bar and its scale.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartHeatWnd.DrawLegend, uses xbx xdi xsi, hDC:HDC
  local BmpInfo:BITMAPINFO, dBarW:DWORD, dBarH:DWORD, hBrush:HBRUSH, FrameColor:COLORREF
  local SavedPlot:RECT, sdSavedRight:SDWORD, dPrevMode:DWORD, dLineSize:DWORD, FrameArea:RECT

  SetObject xsi
  mov xdi, $OCall(xsi.GetHeatSeries)
  .if xdi != NULL
    assume xdi:$ObjPtr(ChartHeatSeries)
    OCall xdi::ChartHeatSeries.PaletteBuild

    ;The color table is a 1 x 256 pixel bitmap. It is a bottom-up DIB => color 0 is at the bottom
    invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
    mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
    mov BmpInfo.bmiHeader.biWidth, 1
    mov BmpInfo.bmiHeader.biHeight, 256
    mov BmpInfo.bmiHeader.biPlanes, 1
    mov BmpInfo.bmiHeader.biBitCount, 32
    mov BmpInfo.bmiHeader.biCompression, BI_RGB
    mov eax, [xsi].LegendRect.right
    sub eax, [xsi].LegendRect.left
    mov dBarW, eax
    mov eax, [xsi].LegendRect.bottom
    sub eax, [xsi].LegendRect.top
    mov dBarH, eax
    mov dPrevMode, $32($invoke(SetStretchBltMode, hDC, COLORONCOLOR))
    invoke StretchDIBits, hDC, [xsi].LegendRect.left, [xsi].LegendRect.top, dBarW, dBarH, \
                          0, 0, 1, 256, addr [xdi].dColorTable, addr BmpInfo, DIB_RGB_COLORS, SRCCOPY
    invoke SetStretchBltMode, hDC, dPrevMode

    ;Frame it like the plot area
    mov FrameColor, $RGB(000,000,000)
    .ifBitSet [xsi].dFlags, CHT_WND_COLOR
      m2m FrameColor, [xsi].Colors.PlotBorder, eax
    .endif
    mov hBrush, $invoke(CreateSolidBrush, FrameColor)
    ChtDpiScale 1, xsi
    mov dLineSize, eax
    s2s FrameArea, [xsi].LegendRect, xax, xcx, xmm0, xmm1
    inc FrameArea.right                                 ;The plot border has the same position
    inc FrameArea.bottom
    xor ebx, ebx
    .while ebx < dLineSize
      invoke FrameRect, hDC, addr FrameArea, hBrush
      invoke InflateRect, addr FrameArea, -1, -1
      inc ebx
    .endw
    invoke DeleteObject, hBrush

    ;DrawScaleY draws right of the plot area => use the color bar as plot area
    s2s SavedPlot, [xsi].PlotRect, xax, xcx, xmm0, xmm1
    m2m sdSavedRight, [xsi].DrawRect.right, eax
    s2s [xsi].PlotRect, [xsi].LegendRect, xax, xcx, xmm0, xmm1
    m2m [xsi].DrawRect.right, [xsi].sdLegendEnd, eax
    OCall xsi.DrawScaleY, hDC, addr [xdi].ScaleZ
    s2s [xsi].PlotRect, SavedPlot, xax, xcx, xmm0, xmm1
    m2m [xsi].DrawRect.right, sdSavedRight, eax
    assume xdi:NOTHING
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatWnd.GetHeatSeries
; Purpose:    Find the series the legend belongs to.
; Arguments:  None.
; Return:     xax -> First ChartHeatSeries of the chart or NULL if there is none.

Method ChartHeatWnd.GetHeatSeries, uses xbx xdi xsi
  local pFound:POINTER

  SetObject xsi
  mov pFound, NULL
  .ColForEach [xsi].Data, ebx
    mov xdi, xax
    invoke GetObjectID, xdi
    .if eax == ChartHeatSeriesID || eax == ChartHeatSeriesAltID || eax == ChartHeatSeriesAlt2ID
      mov pFound, xdi
      .break
    .endif
  .ColNext
  mov xax, pFound
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatWnd.Load
; Purpose:    Load the chart from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

Method ChartHeatWnd.Load, uses xbx xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  mov [xsi].dHeatFlags, $32($OCall(pStream::Stream.BinRead32))
  .ColForEach [xsi].Data, ebx                           ;Array does not store the owner
    lea xcx, [xsi].Data
    mov [xax].$Obj(ChartSeries).pOwner, xcx
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatWnd.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
;             The whole grid is a single ChartInfoArea. When the mouse moves to another cell, the
;             tooltip is reset, so that ChartWnd asks for the text of the new cell.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartHeatWnd.OnMouseMove, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  local MousePos:POINT, dCol:DWORD, dRow:DWORD

  SetObject xsi
  .if [xsi].sbButtonDownOn == CHT_ID_NONE
    mov xdi, $OCall(xsi.GetHeatSeries)
    .if xdi != NULL
      PntS2Pnt MousePos, lParam
      OCall xdi::ChartHeatSeries.CellAt, MousePos.x, MousePos.y, addr dCol, addr dRow
      mov eax, dCol
      mov ecx, dRow
      .if (eax != [xsi].dTipCol) || (ecx != [xsi].dTipRow)
        mov [xsi].dTipCol, eax
        mov [xsi].dTipRow, ecx
        .ifBitSet [xsi].dFlags, CHT_WND_TOOLTIP_ACTIVE
          BitClr [xsi].dFlags, CHT_WND_TOOLTIP_ACTIVE
          invoke SendMessage, [xsi].hToolTip, TTM_ACTIVATE, FALSE, 0
        .endif
      .endif
    .endif
  .endif
  ACall xsi.OnMouseMove, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatWnd.Show
; Purpose:    Draw the ChartHeatWnd object.
; Arguments:  Arg1: DC handle.
;             Arg2: -> RECT structure that indicates where to draw.
; Return:     Nothing.

Method ChartHeatWnd.Show, uses xbx xsi, hDC:HDC, pRect:PRECT
  SetObject xsi
  ACall xsi.Show, hDC, pRect

  ;A ChartInfoArea on the legend opens the setup of the series with a double-click
  mov eax, [xsi].LegendRect.right
  .if eax != [xsi].LegendRect.left
    mov xbx, $OCall(xsi.GetHeatSeries)
    .if xbx != NULL
      MemAlloc sizeof(ChartInfoArea)
      .if xax != NULL
        OCall [xsi].InfoAreas::DataCollection.Insert, xax
        s2s [xax].ChartInfoArea.Rect, [xsi].LegendRect, xcx, xdx, xmm0, xmm1
        mov [xax].ChartInfoArea.pSeries, xbx
        m2z [xax].ChartInfoArea.dDataIndex
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatWnd.Store
; Purpose:    Store the chart to a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method ChartHeatWnd.Store, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream
  OCall pStream::Stream.BinWrite32, [xsi].dHeatFlags
MethodEnd
