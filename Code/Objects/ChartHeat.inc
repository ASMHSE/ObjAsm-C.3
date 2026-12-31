; ==================================================================================================
; Title:      ChartHeat.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm cluster to support heatmap chart objects and their setup.
; Notes:      Version C.1.1, December 2026
;               - ChartHeatSeries_SCL, ChartHeatSeries_SSE2 and ChartHeatSeries_AVX.
;             Version C.1.0, December 2026
;               - Initial release.
;                 A ChartHeatSeries holds a grid of dCols x dRows values that are drawn as colored
;                 cells. ChartHeatWnd is a ChartWnd that shows a color legend at the right side.
;                 A ChartHeatSeries can share its chart with other series (e.g. ChartXYSeries).
;                 Insert it first, since the series are drawn in the order of insertion.
;
;                 Usage:
;                   mov xdi, $New(ChartHeatSeries)
;                   OCall xdi::ChartHeatSeries.Init, addr [xsi].Chart.Data, dCols, dRows
;                   OCall xdi::ChartHeatSeries.SetExtent, fXMin, fXMax, fYMin, fYMax
;                   OCall xdi::ChartHeatSeries.ValueAt, dCol, dRow    ;xax -> CHT_FLOAT value
;                 After changing values of a chart that has already been shown, call
;                 ChartHeatSeries.Scan before refreshing.
;
;             ChartHeatSeries_SCL:   scalar code.
;             ChartHeatSeries_SSE2:  SSE2 code, derived from ChartHeatSeries_SCL.
;             ChartHeatSeries_AVX:   AVX code, derived from ChartHeatSeries_SCL.
;             ChartHeatSeries:       alias of one of them, depending on the CPU(...) option of
;                                    SysSetup:
;                               - CPU(AVX) or better selects ChartHeatSeries_AVX. The program does
;                                 not check the CPU and crashes on PCs without AVX.
;                               - CPU(SSE2) up to CPU(SSE4_2) selects ChartHeatSeries_SSE2.
;                               - 64-bit targets always have SSE2 and select at least
;                                 ChartHeatSeries_SSE2.
;             All objects are available and can also be used with their own names.
;             The selected object always gets ChartHeatSeriesID. A stream can be loaded by all
;               programs, no matter which code they use.
;             If CHT_FLOAT is changed to REAL8, all objects use the scalar code.
; ==================================================================================================



CHT_ID_SCALEZ             equ   -6                      ;ID of the color scale

;Color palette enumeration
CHTHEAT_PALETTE_VIRIDIS   equ   0
CHTHEAT_PALETTE_INFERNO   equ   1
CHTHEAT_PALETTE_BLUES     equ   2
CHTHEAT_PALETTE_BLUE_RED  equ   3                       ;Diverging, white in the middle
CHTHEAT_PALETTE_RAINBOW   equ   4
CHTHEAT_PALETTE_GRAY      equ   5                       ;Always used for B&W output
CHTHEAT_PALETTE_LAST      equ   CHTHEAT_PALETTE_GRAY

CHTHEAT_DECIMALS_MAX      equ   6

SeriesSetupHeat struct
  dPalette            DWORD       ?                     ;CHTHEAT_PALETTE_xxx
  dReverse            DWORD       ?                     ;TRUE to reverse the palette
  dDecimals           DWORD       ?                     ;Decimal digits of the cell labels
SeriesSetupHeat ends

CHT_HEAT_KEY struct                                     ;Values the image was built for, additional
  Setup               SeriesSetupHeat {}                ;  to CHT_DEC_KEY. No padding bytes!
  fZMin               CHT_FLOAT   ?
  fZMax               CHT_FLOAT   ?
  dColorMode          DWORD       ?                     ;CHT_WND_COLOR
  PlotArea            COLORREF    ?                     ;Color of the cells without value
CHT_HEAT_KEY ends

CHT_HEAT_IMAGE struct                                   ;Data of the image to calculate
  r8Factor            REAL8       ?                     ;255/(ZMax - ZMin)
  pPixels             POINTER     ?                     ;-> Pixels, 00RRGGBBh, top line first
  pColIndices         POINTER     ?                     ;-> Column of each pixel, plus the end
  pRowIndices         POINTER     ?                     ;-> Row of each pixel line (descending), plus the end
  dImageW             DWORD       ?                     ;Width in pixels
  dImageH             DWORD       ?                     ;Height in pixels
  NoDataColor         DWORD       ?                     ;Color of the cells without value
CHT_HEAT_IMAGE ends

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  ChartHeatSeries_SCL_ID    equ   ChartHeatSeriesAltID
  ChartHeatSeries_SSE2_ID   equ   ChartHeatSeriesAlt2ID
  ChartHeatSeries_AVX_ID    equ   ChartHeatSeriesID
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  ChartHeatSeries_SCL_ID    equ   ChartHeatSeriesAltID
  ChartHeatSeries_SSE2_ID   equ   ChartHeatSeriesID
  ChartHeatSeries_AVX_ID    equ   ChartHeatSeriesAlt2ID
else
  ChartHeatSeries_SCL_ID    equ   ChartHeatSeriesID
  ChartHeatSeries_SSE2_ID   equ   ChartHeatSeriesAltID
  ChartHeatSeries_AVX_ID    equ   ChartHeatSeriesAlt2ID
endif

; --------------------------------------------------------------------------------------------------
; Object:     ChartHeatTabSeries
; Purpose:    Series Tab of ChartSetup.

ifdef INCLUDE_CHART_SETUP_DIALOG
Object ChartHeatTabSeries, , ChartTabSeries
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Init,               POINTER, HWND, $ObjPtr(MaskedImageList)
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  RedefineMethod    Restore

  DefineVariable    LocalSetup,         SeriesSetupHeat,  {}
  DefineVariable    dLocalZFlags,       DWORD,            0         ;Color scale settings
  DefineVariable    fLocalZMin,         CHT_FLOAT,        0.0
  DefineVariable    fLocalZMax,         CHT_FLOAT,        0.0
ObjectEnd
endif

; --------------------------------------------------------------------------------------------------
; Object:  ChartHeatSeries_SCL
; Purpose: Implement a grid of values for plot usage.
; Note:    - Values must be floating point numbers (REAL4 or REAL8). See CHT_FLOAT.
;          - A NaN value is a cell without data (all cells after Init). It is drawn with the color of the plot area.
;          - The memory layout of pValues is row by row. Row 0 is the lowest one (fYMin).
;          - The inherited array holds only the 2 corners of the grid: (XMin, YMin), (XMax, YMax).
;            They are the outer edges of the border cells, not their centers.
;          - CHT_SERIES_SHOW_DEPICTION shows the cells, CHT_SERIES_SHOW_MARKER writes the value into
;            each cell, provided that the cells are big enough.
;          - If there are more cells than pixels, each pixel shows the mean value of its cells.
;            With CHT_SERIES_NO_DECIMATION it shows the value of a single cell.

Object ChartHeatSeries_SCL, ChartHeatSeries_SCL_ID, ChartSeries
  VirtualMethod     BuildImage,         POINTER                       ;-> CHT_HEAT_IMAGE
  VirtualMethod     CalcScaleZ                                        ;Compute the color scale range
  VirtualMethod     CellAt,             SDWORD, SDWORD, POINTER, POINTER  ;X, Y, -> Col, -> Row
  VirtualMethod     DecBuild                                          ;Build the image
  RedefineMethod    Done
  RedefineMethod    Draw,               HDC
  VirtualMethod     DrawValues,         HDC
  VirtualMethod     FindRange                                         ;Find the min and max values
  ifdef INCLUDE_CHART_SETUP_DIALOG
    RedefineMethod  GetSetupDialogTab,  HWND, $ObjPtr(MaskedImageList)
  endif
  RedefineMethod    GetToolTipText,     PSTRING, DWORD
  RedefineMethod    Init,               POINTER, DWORD, DWORD         ;-> Owner, Columns, Rows
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO  ;-> Stream, -> DESER_INFO
  VirtualMethod     PaletteBuild                                      ;Fill the color table
  RedefineMethod    Scan,               DWORD, DWORD
  VirtualMethod     SetExtent,          CHT_FLOAT, CHT_FLOAT, CHT_FLOAT, CHT_FLOAT
  RedefineMethod    Store,              $ObjPtr(Stream)               ;-> Stream
  VirtualMethod     ValueAt,            DWORD, DWORD                  ;Column, Row

  DefineVariable    Setup,              SeriesSetupHeat,  {CHTHEAT_PALETTE_VIRIDIS, FALSE, 1}
  DefineVariable    ScaleZ,             CHT_SCALE_DATA,   {{},{CHT_ID_SCALEZ}}  ;Color scale
  DefineVariable    dCols,              DWORD,            0
  DefineVariable    dRows,              DWORD,            0
  DefineVariable    pValues,            POINTER,          NULL        ;-> dCols x dRows CHT_FLOATs

  ;Internal data. The image is stored in pDecBuffer, the cell indices per pixel in pDecMarkers
  DefineVariable    ImageRect,          RECT,             {}          ;Visible part of the grid
  DefineVariable    HeatKey,            CHT_HEAT_KEY,     {}          ;Values the image was built for
  DefineVariable    dColorTable,        DWORD,            256 dup(0)  ;DIB colors (00RRGGBBh)
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartHeatSeries_SSE2
; Purpose: ChartHeatSeries that uses SSE2 instructions. A CPU with SSE2 is required.

Object ChartHeatSeries_SSE2, ChartHeatSeries_SSE2_ID, ChartHeatSeries_SCL
  if sizeof(CHT_FLOAT) eq sizeof(REAL4)
    RedefineMethod  BuildImage,         POINTER
    RedefineMethod  FindRange
  endif
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartHeatSeries_AVX
; Purpose: ChartHeatSeries that uses AVX instructions. A CPU with AVX is required.

Object ChartHeatSeries_AVX, ChartHeatSeries_AVX_ID, ChartHeatSeries_SCL
  if sizeof(CHT_FLOAT) eq sizeof(REAL4)
    RedefineMethod  BuildImage,         POINTER
    RedefineMethod  FindRange
  endif
ObjectEnd

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  @CatStr(%??ObjPfx, <ChartHeatSeries>) textequ @CatStr(%??ObjPfx, <ChartHeatSeries_AVX>)
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  @CatStr(%??ObjPfx, <ChartHeatSeries>) textequ @CatStr(%??ObjPfx, <ChartHeatSeries_SSE2>)
else
  @CatStr(%??ObjPfx, <ChartHeatSeries>) textequ @CatStr(%??ObjPfx, <ChartHeatSeries_SCL>)
endif

; --------------------------------------------------------------------------------------------------
; Object:  ChartHeatWnd
; Purpose: ChartWnd with a color legend that belongs to the first ChartHeatSeries.
; Note:    A double-click on the legend opens the setup of the series.

CHT_HEAT_SHOW_LEGEND      equ   BIT00

Object ChartHeatWnd, ChartHeatWndID, ChartWnd
  RedefineMethod    Calc,               HDC, PRECT
  RedefineMethod    DrawFrame,          HDC
  VirtualMethod     DrawLegend,         HDC
  VirtualMethod     GetHeatSeries                                     ;-> First ChartHeatSeries
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO
  RedefineMethod    OnMouseMove,        WPARAM, LPARAM
  RedefineMethod    Show,               HDC, PRECT
  RedefineMethod    Store,              $ObjPtr(Stream)

  DefineVariable    dHeatFlags,         DWORD,      CHT_HEAT_SHOW_LEGEND
  ;Internal data
  DefineVariable    LegendRect,         RECT,       {}                ;Color bar. Empty if hidden
  DefineVariable    sdLegendEnd,        SDWORD,     0                 ;Right edge of the legend title
  DefineVariable    dTipCol,            DWORD,      -1                ;Cell shown on the tooltip
  DefineVariable    dTipRow,            DWORD,      -1
ObjectEnd


; ==================================================================================================


if IMPLEMENT

ifdef INCLUDE_CHART_SETUP_DIALOG
% include &ObjPath&ChartHeatTabSeries.inc
endif
% include &ObjPath&ChartHeatSeries.inc
if sizeof(CHT_FLOAT) eq sizeof(REAL4)
% include &ObjPath&ChartHeatSeries_SIMD.inc
endif
% include &ObjPath&ChartHeatWnd.inc

endif
