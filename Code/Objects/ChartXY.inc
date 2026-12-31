; ==================================================================================================
; Title:      ChartXY.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm cluster to support XY-chart objects and their setup.
; Notes:      Version C.1.0, August 2021
;               - Initial release.
;                 Line clipping is implemented using the Liang-Barsky algorithm.
;                 https://www.skytopia.com/project/articles/compsci/clipping.html
;                 https://arxiv.org/pdf/1908.01350.pdf
;                 To speedup the line rendering, line clipping is implemented using an algorithm
;                 described here https://arxiv.org/pdf/1908.01350.pdf
;             Version C.1.1, November 2026
;               - Drawing decimation (see Chart.inc). Lines are reduced to the first, min, max and
;                 last point of each run of consecutive points in the same pixel column (M4) and
;                 drawn with a single Polyline call. At most one marker is drawn per marker
;                 sized cell.
;             Version C.1.2, December 2026
;               - Decimated markers: the marker shape is rendered once with GDI and stamped at
;                 every point into a coverage map, which is copied onto the chart with 2 BitBlt
;                 calls. The result looks like drawing every marker. The per cell markers are
;                 only kept for the tooltips.
;             Version C.1.3, December 2026
;               - Antialiased lines with GDI+ when CHT_WND_ANTIALIAS is set and the line is not
;                 decimated. Consecutive unclipped segments are joined into one GdipDrawLines call.
;             Version C.1.4, December 2026
;               - DPI awareness. Setup sizes (line width, marker size, marker border width) are
;                 pixels at 96 DPI. DpiSync scales them to the DPI of the ChartWnd before drawing.
;             Version C.1.5, December 2026
;               - Faster decimation and drawing, see ChartXYSeries.inc.
; ==================================================================================================



;Marker type enumeration
CHTXY_MARKER_SQUARE       equ   0
CHTXY_MARKER_RECT_HOR     equ   1
CHTXY_MARKER_RECT_VER     equ   2
CHTXY_MARKER_CIRCLE       equ   3
CHTXY_MARKER_ELLIPSE_HOR  equ   4
CHTXY_MARKER_ELLIPSE_VER  equ   5
CHTXY_MARKER_RHOMBUS      equ   6
CHTXY_MARKER_RHOMBUS_HOR  equ   7
CHTXY_MARKER_RHOMBUS_VER  equ   8
CHTXY_MARKER_CROSS        equ   9
CHTXY_MARKER_STAR_4       equ   10
CHTXY_MARKER_STAR_8       equ   11
CHTXY_MARKER_LAST         equ   CHTXY_MARKER_STAR_8

SeriesSetupXY struct
  dLineWidth          DWORD       ?
  dLineStyle          DWORD       ?
  LineColor           COLORREF    ?
  dMarkerSize         DWORD       ?
  dMarkerShape        DWORD       ?
  MarkerFillColor     COLORREF    ?
  MarkerBorderColor   COLORREF    ?
  dMarkerBorderWidth  DWORD       ?
SeriesSetupXY ends

CHT_DECIMATE_EMPTY          equ   0                     ;ChtDecimate: no pending points
CHT_DECIMATE_SINGLE         equ   1                     ;One pending pixel
CHT_DECIMATE_COLUMN         equ   2                     ;Run in the same pixel column
CHT_DECIMATE_ROW            equ   3                     ;Run in the same pixel row

CHT_DECIMATOR struct                                    ;State of ChtDecimate
  pOut              POINTER     ?                       ;-> Next POINT to write
  dMode             DWORD       ?                       ;CHT_DECIMATE_xxx
  dMerge            DWORD       ?                       ;FALSE = only drop repeated pixels
  First             POINT       <>                      ;First point of the run
  Last              POINT       <>                      ;Last point of the run
  sdLow             SDWORD      ?                       ;Smallest and biggest coordinate of the run
  sdHigh            SDWORD      ?
CHT_DECIMATOR ends

CHT_LINE_CHUNK              equ   64                    ;Points per GDI call, wide solid lines
CHT_LINE_CHUNK_STYLED       equ   256                   ;Points per GDI call, wide dashed lines

ifndef ChtDecimate
  ChtDecimate         proto :POINTER, :POINTER, :DWORD
endif
ifndef ChtPolyline
  ChtPolyline         proto :HDC, :POINTER, :DWORD, :DWORD, :DWORD
endif

CHT_DEC_HIDDEN              equ   80000000h             ;Coordinate of a marker that is not drawn
CHT_MARKERS_BACKWARD        equ   0                     ;The first marker is on top
CHT_MARKERS_FORWARD         equ   1                     ;The last marker is on top

; --------------------------------------------------------------------------------------------------
; Object:     ChartXYTabSeries
; Purpose:    Series Tab of ChartSetup.

ifdef INCLUDE_CHART_SETUP_DIALOG
Object ChartXYTabSeries, , ChartTabSeries
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Init,               POINTER, HWND, $ObjPtr(MaskedImageList)
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  RedefineMethod    Restore

  DefineVariable    LocalSetup,         SeriesSetupXY,    {}
ObjectEnd
endif

; --------------------------------------------------------------------------------------------------
; Object:  ChartXYSeries
; Purpose: Implement a data series for plot usage.
; Note:    - Data must be floating point numbers (REAL4 or REAL8). See CHT_FLOAT.
;          - The generic memory layout is [(x0, y0), (x1, y1), (x2, y2), ...]

Object ChartXYSeries, ChartXYSeriesID, ChartSeries
  VirtualMethod     DecBuild                                          ;Build the decimation cache
  VirtualMethod     DecLine,            DWORD, DWORD, DWORD           ;First, End, Merge
  VirtualMethod     DecLineSorted,      DWORD, DWORD                  ;First, End
  VirtualMethod     DecMap,             POINTER, DWORD, POINTER, DWORD  ;Data => device coordinates
  VirtualMethod     DecMarkerKey                                      ;Key of the marker settings
  VirtualMethod     DecMarkers,         DWORD, DWORD, DWORD           ;First, End, Unique
  VirtualMethod     DecShape                                          ;Render the marker shape
  VirtualMethod     DecStampBlit,       HDC
  VirtualMethod     DecStampFree
  RedefineMethod    Done
  VirtualMethod     DpiSync                                           ;Scale the Setup sizes
  RedefineMethod    Draw,               HDC
  VirtualMethod     DrawMarkerAt,       HDC, SDWORD, SDWORD
  VirtualMethod     DrawMarkers,        HDC
  ifdef INCLUDE_CHART_SETUP_DIALOG
    RedefineMethod    GetSetupDialogTab,  HWND, $ObjPtr(MaskedImageList)
  endif
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO  ;-> Stream, -> DESER_INFO
  RedefineMethod    Store,              $ObjPtr(Stream)             ;-> Stream

  DefineVariable    Setup,              SeriesSetupXY,    {1, PS_SOLID, 0, 11, 0, 00FFFFFFh, 0, 1}

  ;Setup sizes scaled to the DPI of the ChartWnd (DpiSync)
  DefineVariable    dPxLineWidth,       DWORD,      1
  DefineVariable    dPxMarkerSize,      DWORD,      11
  DefineVariable    dPxMarkerBorderWidth, DWORD,    1

  ;Marker coverage map of the decimated scatter (plot area sized)
  DefineVariable    pStampCodes,        POINTER,    NULL            ;-> BYTE per pixel, 0/1/2
  DefineVariable    dStampW,            DWORD,      0               ;Map width
  DefineVariable    dStampH,            DWORD,      0               ;Map height
  DefineVariable    dStampValid,        DWORD,      FALSE           ;Map matches the cache
  DefineVariable    dStampDirty,        DWORD,      FALSE           ;DIB must be refilled
  DefineVariable    hStampOver,         HBITMAP,    0               ;Marker pixels, transparent elsewhere
  DefineVariable    pStampOverBits,     POINTER,    NULL
  DefineVariable    dStampBorderPix,    DWORD,      0               ;Colors the DIB was filled with
  DefineVariable    dStampFillPix,      DWORD,      0
  DefineVariable    dStampBytes,        DWORD,      0               ;Map size
  DefineVariable    dStampStride,       DWORD,      0               ;BYTEs per map row
  DefineVariable    dStampMargin,       DWORD,      0               ;Map margin on each side

  ;Marker shape, rendered with GDI
  DefineVariable    pShape,             POINTER,    NULL            ;-> BYTE per pixel, 0/1/2
  DefineVariable    dShapeCapacity,     DWORD,      0               ;Buffer size in BYTEs
  DefineVariable    dShapeKey,          DWORD,      -1              ;Settings of the shape
  DefineVariable    dShapeSize,         DWORD,      0               ;Number of rows
  DefineVariable    dShapeRow,          DWORD,      0               ;BYTEs per row, multiple of 16
  DefineVariable    dShapeCtr,          DWORD,      0               ;Position of the marker center
  DefineVariable    dMarkerOrder,       DWORD,      CHT_MARKERS_BACKWARD
  DefineVariable    dMapExtra,          DWORD,      0               ;Additional map pixels right/bottom

  ;Coordinate conversion
  DefineVariable    pMapBuffer,         POINTER,    NULL            ;-> Chunk of POINTs
  DefineVariable    dMapCapacity,       DWORD,      0               ;Buffer size in BYTEs
  DefineVariable    dDecLimited,        DWORD,      0               ;<> 0: coordinates were limited

  ;Antialiased (GDI+) line drawing
  DefineVariable    pAaBuffer,          POINTER,    NULL            ;-> CHT_POINTFs of a line run
  DefineVariable    dAaCapacity,        DWORD,      0               ;Buffer size in BYTEs
ObjectEnd


; ==================================================================================================


if IMPLEMENT

ifdef INCLUDE_CHART_SETUP_DIALOG
% include &ObjPath&ChartXYTabSeries.inc
endif
% include &ObjPath&ChartXYSeries.inc

endif
