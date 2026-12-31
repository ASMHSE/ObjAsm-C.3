; ==================================================================================================
; Title:      ChartBar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm cluster to support Bar-chart objects and their setup.
; Notes:      Version C.1.0, August 2021
;               - Initial release.
;             Version C.1.1, November 2026
;               - Drawing decimation (see Chart.inc). When there are more than 1 bar per 2 pixel
;                 columns, the bars of each pixel column are merged into the max positive and the
;                 min negative bar. They are drawn 1 or 2 pixels wide, without border.
;             Version C.1.2, December 2026
;               - Faster decimation and drawing, see ChartBarSeries.inc.
; ==================================================================================================



SeriesSetupBar struct
  dBarWidth          DWORD      ?
  sdBarOffset        SDWORD     ?
  dBorderWidth       DWORD      ?
  dBorderStyle       DWORD      ?
  BorderColor        COLORREF   ?
  FillColorFore      COLORREF   ?
  FillColorBack      COLORREF   ?
  dFillStyle         DWORD      ?
SeriesSetupBar ends

; --------------------------------------------------------------------------------------------------
; Object:     ChartBarTabSeries
; Purpose:    Series Tab of ChartSetup.

ifdef INCLUDE_CHART_SETUP_DIALOG
Object ChartBarTabSeries, , ChartTabSeries
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Init,               POINTER, HWND, $ObjPtr(MaskedImageList)
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  RedefineMethod    Restore

  DefineVariable    LocalSetup,         SeriesSetupBar,   {}
ObjectEnd
endif

; --------------------------------------------------------------------------------------------------
; Object:  ChartBarSeries
; Purpose: Implement a data series for plot usage.
; Note:    - Data must be floating point numbers (REAL4 or REAL8). See CHT_FLOAT.
;          - The generic memory layout is [(x0, y0), (x1, y1), (x2, y2), ...]

Object ChartBarSeries, ChartBarSeriesID, ChartSeries
  VirtualMethod     DecBuild                                          ;Build the decimation cache
  VirtualMethod     DpiSync                                           ;Scale the Setup sizes
  RedefineMethod    Draw,               HDC
  VirtualMethod     DrawMerged,         HDC                           ;Draw the decimation cache
  ifdef INCLUDE_CHART_SETUP_DIALOG
  RedefineMethod    GetSetupDialogTab,  HWND, $ObjPtr(MaskedImageList)
  endif
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO  ;-> Stream, -> DESER_INFO
  RedefineMethod    Store,              $ObjPtr(Stream)             ;-> Stream

  DefineVariable    Setup,    SeriesSetupBar,     {20, 0, 1, PS_SOLID, 0, 00FFFFFFh, 00FFFFFFh, HS_DIAGCROSS + 1}

  ;Setup sizes scaled to the DPI of the ChartWnd (DpiSync)
  DefineVariable    dPxBarWidth,        DWORD,      20
  DefineVariable    sdPxBarOffset,      SDWORD,     0
  DefineVariable    dPxBorderWidth,     DWORD,      1
ObjectEnd


; ==================================================================================================


if IMPLEMENT

CHT_BAR_BATCH         equ   64                          ;Bars drawn with a single call

CHT_POLYPATBLT struct                                   ;Argument of PolyPatBlt
  sdX                 SDWORD    ?
  sdY                 SDWORD    ?
  sdW                 SDWORD    ?
  sdH                 SDWORD    ?
  hBrush              HBRUSH    ?
if TARGET_BITNESS eq 32
  dReserved           DWORD     ?                       ;64 bit Windows reads 24 bytes per entry
endif
CHT_POLYPATBLT ends

ChtPolyPatBltProc     typedef proto WIN_STD_CALL_CONV :HDC, :DWORD, :POINTER, :DWORD, :DWORD
PChtPolyPatBltProc    typedef ptr ChtPolyPatBltProc

.data
align @WordSize
pPolyPatBlt           PChtPolyPatBltProc  NULL
dPolyPatBltSearched   DWORD     FALSE
.code

BAR_FILL_STYLE_SOLID  equ   HS_DIAGCROSS + 1            ;HS_DIAGCROSS is the last item in the enum.

ifdef INCLUDE_CHART_SETUP_DIALOG
% include &ObjPath&ChartBarTabSeries.inc
endif
% include &ObjPath&ChartBarSeries.inc

endif
