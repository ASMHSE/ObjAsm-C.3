; ==================================================================================================
; Title:      Chart.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm cluster to support chart base objects and their setup.
; Notes:      Version 1.0.0, August 2021
;               - Initial release. This code is based on the legacy PlotXY object.
;                 The ChartWnd object has the ability to pan and zoom the plot area.
;                 It reacts in different ways according to the mouse position on different chart
;                 areas like the scales or plot.
;                 The flags CHT_WND_ZOOMABLE and CHT_WND_PANABLE control these features.
;                 If activated, the following rules apply:
;                   - pressing the CTRL key, a zooming action is performed
;                   - pressing the SHIFT key, actions apply on the x axis, otherwise to the y axis
;                 Touchpad or touch display gestures are also supported.
;                 A double-click on the plot area shows up, if activated, the color setting dialog.
;                 A double-click on a scale shows up, if activated, the scale setup dialog.
;                 The mouse left button acts on the Y1 scale, while the right buttom acts on the
;                 Y2 scale.
;                 Holding down the CTRL key and double-clicking a scale will reset it to the
;                 auto max & min values.
;                 Holding down the CTRL and SHIFT keys and double-clicking a scale will reset it
;                 to the initial max & min values.
;             Version 1.1.0, November 2026
;               - Drawing decimation. When a series has many more points than the plot has pixel
;                 columns, ChartXYSeries draws a per-pixel-column min/max/first/last (M4) polyline
;                 and stamps all markers into a coverage map that is copied with 2 BitBlt calls
;                 (same look as drawing every marker). ChartBarSeries merges the bars of
;                 a pixel column into its max positive and min negative bar.
;                 The decimated result is cached per series and rebuilt only when the data range,
;                 the scales, the plot rectangle or the series flags change.
;                 After changing series data, call ChartSeries.Scan (or ChartSeries.DecInvalidate)
;                 before refreshing, so that the cache is rebuilt.
;                 Set CHT_SERIES_NO_DECIMATION on a series to draw every point as before.
;             Version 1.2.0, December 2026
;               - Antialiased series lines. If CHT_WND_ANTIALIAS is set, ChartXYSeries draws its
;                 line with GDI+ (antialiased, sub-pixel coordinates), but only when the line is
;                 not decimated. Decimated lines, axes, grid and markers stay on plain GDI.
;                 GDI+ is started on first use and shut down when the last ChartWnd is done.
;             Version 1.3.0, December 2026
;               - Major divisions use steps of 1, 2 or 5 * 10^n that fit the plot size. A manual
;                 number of major divisions (dSetupMjrDiv) is a target, rounded to such a step.
;               - Solid grid lines by default. All minor lines are drawn below the major ones.
;             Version 1.4.0, December 2026
;               - Per monitor DPI awareness. All sizes given in pixels (padding, line widths,
;                 marker sizes, bar widths and offsets, wheel steps) are pixels at 96 DPI and are
;                 scaled to the DPI of the chart window (ChartWnd.dDpi) when drawing. The font is
;                 created for that DPI, so the divisions, labels and gaps that derive from the
;                 font metrics follow it. GetDpiForWindow is loaded dynamically (Windows 10 1607+),
;                 otherwise the system DPI is used. WM_DPICHANGED (top level chart) and
;                 WM_DPICHANGED_AFTERPARENT (child chart) update the DPI. WM_PAINT checks it too,
;                 for processes that are not per monitor v2 aware.
;               - Dashed or dotted lines wider than 1 pixel use a geometric pen (ChtCreatePen),
;                 since GDI draws them solid with CreatePen.
;             Version 1.5.0, December 2026
;               - The data loops are in ChartKernel.inc, as scalar, SSE2 and AVX code. The best version for
;                 the CPU of the PC is selected at runtime. ChtSetKernel selects another one.
;               - Scan creates a summary with the min and max values of each 64 points. The decimation of
;                 sorted data reads only a small part of the data.
; ==================================================================================================



CHT_FLOAT textequ <REAL4>

CHT_DPI_DEFAULT             equ   96                    ;Sizes in pixels are given at this DPI

ifndef WM_DPICHANGED
  WM_DPICHANGED             equ   02E0h
endif
ifndef WM_DPICHANGED_AFTERPARENT
  WM_DPICHANGED_AFTERPARENT equ   02E3h
endif

.const
if type(CHT_FLOAT) eq REAL4
  FLOAT_MAX equ R4_MAX
  FLOAT_MIN equ R4_MIN
  cFloatMax DWORD FLOAT_MAX
  cFloatMin DWORD FLOAT_MIN
else
  FLOAT_MAX equ R8_MAX
  FLOAT_MIN equ R8_MIN
  cFloatMax QWORD FLOAT_MAX
  cFloatMin QWORD FLOAT_MIN
endif
cChtRelBump CHT_FLOAT 1.0e-3                            ;Relative widening used when Min = Max
cChtDecPixMax CHT_FLOAT  4194304.0                      ;Device coordinate clamp for decimation
cChtDecPixMin CHT_FLOAT -4194304.0                      ;  keeps fistp in range and slopes exact
cChtDecHalf   CHT_FLOAT  0.5
cChtAaThinWidth REAL4 1.51                              ;GDI+ pen width for lines 0 or 1 wide (> 1.5)
cChtDpiDefault  DWORD CHT_DPI_DEFAULT

DEF_CHART struc
  xCtlID        XWORD     ?                             ;Contol ID
  dStyle        DWORD     ?                             ;Style
  dExStyle      DWORD     ?                             ;Extended style
  union
    rect        RECT      {}
    struct
      sdPosX    SDWORD    ?                             ;X position
      sdPosY    SDWORD    ?                             ;Y position
      dWidth    DWORD     ?                             ;Width
      dHeight   DWORD     ?                             ;Height
    ends
  ends
DEF_CHART ends
PDEF_CHART typedef ptr DEF_CHART

CHT_SERIES_SHOW_DEPICTION   equ   BIT00                 ;Bar, Line, etc.
CHT_SERIES_SHOW_MARKER      equ   BIT01
CHT_SERIES_SHOW_TAB         equ   BIT02                 ;Show series tab on the setup dialog
CHT_SERIES_SHOW_Y2_CHK      equ   BIT03                 ;Show Y2 checkbox to enable modification
CHT_SERIES_USE_Y2           equ   BIT04                 ;Attack data series to Y2
CHT_SERIES_NO_DECIMATION    equ   BIT05                 ;Draw every data point (no decimation)
CHT_SERIES_X_SORTED         equ   BIT06                 ;Helper, set by Scan if X is ascending

CHT_SERIES_DEFAULT_FLAGS equ CHT_SERIES_SHOW_DEPICTION or CHT_SERIES_SHOW_MARKER or \
                             CHT_SERIES_SHOW_TAB or CHT_SERIES_USE_Y2

CHT_SCALE_AUTO_MIN          equ   BIT00
CHT_SCALE_AUTO_MAX          equ   BIT01
CHT_SCALE_AUTO_MJR_DIV      equ   BIT02
CHT_SCALE_AUTO_MNR_DIV      equ   BIT03
CHT_SCALE_SHOW_MJR_GRID     equ   BIT04
CHT_SCALE_SHOW_MNR_GRID     equ   BIT05
CHT_SCALE_SHOW_MJR_DIV      equ   BIT06
CHT_SCALE_SHOW_MNR_DIV      equ   BIT07
CHT_SCALE_SHOW_LABEL        equ   BIT08
CHT_SCALE_SHOW_TITLE        equ   BIT09
CHT_SCALE_SHOW_AS_DATE      equ   BIT10                 ;Int(VARINAT time), zero @ 30.12.1899
CHT_SCALE_SHOW_AS_DATEDIFF  equ   BIT11
CHT_SCALE_SHOW_AS_TIME      equ   BIT12                 ;Frac(VARINAT time)
CHT_SCALE_SHOW_TAB          equ   BIT13                 ;Show scale tab on the setup dialog

CHT_SCALE_DEFAULT_FLAGS = CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX or \
                          CHT_SCALE_AUTO_MJR_DIV or CHT_SCALE_AUTO_MNR_DIV or \
                          CHT_SCALE_SHOW_MJR_GRID or CHT_SCALE_SHOW_MNR_GRID or \
                          CHT_SCALE_SHOW_MJR_DIV or CHT_SCALE_SHOW_MNR_DIV or \
                          CHT_SCALE_SHOW_LABEL or CHT_SCALE_SHOW_TITLE or \
                          CHT_SCALE_SHOW_TAB

;Note: CHT_WND_PANABLE & CHT_WND_ZOOMABLE may be splitted into X, Y1 & Y2 for finer control
CHT_WND_PANABLE             equ   BIT00                 ;Plot is panable
CHT_WND_ZOOMABLE            equ   BIT01                 ;Plot is zoomable
CHT_WND_COLOR               equ   BIT02                 ;Color or B&W output
CHT_WND_SHOW_GENERAL_TAB    equ   BIT03                 ;Show the general tab on the setup dialog
CHT_WND_CTRL_DBLCLK         equ   BIT04                 ;Enable CTRL double click to center scale
CHT_WND_DATA_TOOLTIPS_SHOW  equ   BIT05                 ;Enable ToolTips showing data information
CHT_WND_FORCE_Y1            equ   BIT06                 ;Force display of Y1 scale
CHT_WND_FORCE_Y2            equ   BIT07                 ;Force display of Y2 scale
CHT_WND_ANTIALIAS           equ   BIT08                 ;Antialiased (GDI+) lines if not decimated

;Internal flags
CHT_WND_SHOWN_FIRST_TIME    equ   BIT26                 ;Helper, 1 if chart has already been shown
CHT_WND_SHOW_Y1             equ   BIT27                 ;Helper, if set it shows the Y1 scale
CHT_WND_SHOW_Y2             equ   BIT28                 ;Helper, if set it shows the Y2 scale
CHT_WND_TOOLTIP_ACTIVE      equ   BIT29                 ;Helper, TooTip activation
CHT_WND_TOOLTIP_SHOW        equ   BIT30                 ;Helper, ToolTip visibility
CHT_WND_SELF_INST           equ   BIT31                 ;Helper, if was instanced by CreateWindowEx


CHT_WND_DEFAULT_FLAGS = CHT_WND_PANABLE or CHT_WND_ZOOMABLE or CHT_WND_COLOR or \
                        CHT_WND_SHOW_GENERAL_TAB or CHT_WND_CTRL_DBLCLK or \
                        CHT_WND_DATA_TOOLTIPS_SHOW

CHT_SCALE_STRINGS struc
  pDescription      PSTRING     NULL                    ;-> Description string
  pUnit             PSTRING     NULL                    ;-> Unit string
CHT_SCALE_STRINGS ends

CHT_SCALE_BASIC_DATA struc
  dFlags            DWORD       CHT_SCALE_DEFAULT_FLAGS ;Scale options
  fSetupMax         CHT_FLOAT   FLOAT_MAX               ;Setup max value
  fSetupMin         CHT_FLOAT   FLOAT_MIN               ;Setup min value
  fDataMax          CHT_FLOAT   FLOAT_MAX               ;Data max value
  fDataMin          CHT_FLOAT   FLOAT_MIN               ;Data min value
  dSetupMjrDiv      DWORD       2                       ;Setup major divisions (target value)
  dSetupMnrDiv      DWORD       2                       ;Setup minor divisions per major one
  dDataMjrDiv       DWORD       2                       ;Data major divisions
  dDataMnrDiv       DWORD       2                       ;Data minor divisions
  dGridMjrLineSize  DWORD       1
  dGridMjrLineStyle DWORD       PS_SOLID                ;Solid => PS_DASH without colors
  dGridMnrLineSize  DWORD       1
  dGridMnrLineStyle DWORD       PS_SOLID                ;Solid => PS_DOT without colors
  CHT_SCALE_STRINGS             {NULL, NULL}
CHT_SCALE_BASIC_DATA ends
PCHT_SCALE_BASIC_DATA typedef ptr CHT_SCALE_BASIC_DATA

CHT_SCALE_INTERNAL_DATA struc                           ;Do not use directly, internal data
  dID               DWORD       0                       ;E.g.: CHT_ID_SCALEX
  dDecimals         DWORD       1                       ;Nr of decimal digits used to draw labels
  fScaleMax         CHT_FLOAT   FLOAT_MAX               ;Max used for drawing scale
  fScaleMin         CHT_FLOAT   FLOAT_MIN               ;Min used for drawing scale
  fInitMax          CHT_FLOAT   FLOAT_MAX
  fInitMin          CHT_FLOAT   FLOAT_MIN
  fDivMjrFst        CHT_FLOAT   0.0                     ;Value of first major division in plot range
  fDivMjrStp        CHT_FLOAT   0.0                     ;Value major division step
  dDivMjrLen        DWORD       0                       ;Size of major division
  dDivMnrLen        DWORD       0                       ;Size of minor division
  dDivMnrCount      DWORD       0                       ;Number of minor divs between major divs
  dTitleSep         DWORD       0                       ;Separation between title and labels
  dLabelSep         DWORD       0                       ;Separation between labels and divisions
  pTitle            PSTRING     NULL                    ;Composed title string (local allocated)
  fScaleFactor      CHT_FLOAT   1.0                     ;Scale drawing factor
CHT_SCALE_INTERNAL_DATA ends
PCHT_SCALE_INTERNAL_DATA typedef ptr CHT_SCALE_INTERNAL_DATA

CHT_SCALE_DATA struc
  CHT_SCALE_BASIC_DATA        {}
  CHT_SCALE_INTERNAL_DATA     {}
CHT_SCALE_DATA ends
PCHT_SCALE_DATA typedef ptr CHT_SCALE_DATA

CHT_COLOR_CONFIG struc
  MjrGrid         COLORREF    $RGB(205,205,205)         ;Major grid color
  MnrGrid         COLORREF    $RGB(235,235,235)         ;Minor grid color
  PlotArea        COLORREF    $RGB(255,255,255)         ;Plot area color
  PlotBorder      COLORREF    $RGB(128,128,128)         ;Plot border color
  Scales          COLORREF    $RGB(096,096,096)         ;Scale divisions, labels and titles
  Background      COLORREF    $RGB(240,240,240)         ;Background color
CHT_COLOR_CONFIG ends
PCHT_COLOR_CONFIG typedef ptr CHT_COLOR_CONFIG


;CHT_ID identify different parts of the chart.
;Positive numbers denote chart series 0..ChartWnd.Data.dCount - 1
CHT_ID_NONE       equ     -1
CHT_ID_SCALEX     equ     -2
CHT_ID_SCALEY1    equ     -3
CHT_ID_SCALEY2    equ     -4
CHT_ID_PLOT       equ     -5

externdef $ObjTmpl(Application):$Obj(WinApp)

;Drawing decimation ---------------------------------------------------------------------------------
CHT_DEC_INVALID             equ   0                     ;Cache must be rebuilt
CHT_DEC_DIRECT              equ   1                     ;Draw all points, no decimation needed
CHT_DEC_DECIMATED           equ   2                     ;Draw the decimated cache

CHT_DEC_KEY_FLAGS           equ   CHT_SERIES_SHOW_DEPICTION or CHT_SERIES_SHOW_MARKER or \
                                  CHT_SERIES_USE_Y2 or CHT_SERIES_NO_DECIMATION or \
                                  CHT_SERIES_X_SORTED

;Everything the decimated cache depends on. When one of these values changes, it is rebuilt.
;Note: no padding bytes, since it is compared DWORD by DWORD.
CHT_DEC_KEY struct
  pData             POINTER     ?                       ;-> Series data
  PlotRect          RECT        {}                      ;Plot area
  fXMin             CHT_FLOAT   ?                       ;X scale range
  fXMax             CHT_FLOAT   ?
  fYMin             CHT_FLOAT   ?                       ;Y scale range (Y1 or Y2)
  fYMax             CHT_FLOAT   ?
  dDataFrom         DWORD       ?
  dDataCount        DWORD       ?
  sdExtra           SDWORD      ?                       ;Series specific (marker size, bar offset)
  dFlags            DWORD       ?                       ;Series flags masked with CHT_DEC_KEY_FLAGS
CHT_DEC_KEY ends
PCHT_DEC_KEY typedef ptr CHT_DEC_KEY

CHT_DEC_MARKER struct                                   ;Deduplicated scatter marker
  Center            POINT       {}                      ;Marker center in device coordinates
  dDataIndex        DWORD       ?                       ;Index of the data point
CHT_DEC_MARKER ends

CHT_DEC_BAR struct                                      ;Merged bar of a pixel column
  Rect              RECT        {}                      ;Bar rectangle in device coordinates
  dDataIndex        DWORD       ?                       ;Index of the extreme data point
CHT_DEC_BAR ends

CHT_DEC_BAR_BUCKET struct                               ;Temporary per pixel column bar extremes
  fMaxVal           CHT_FLOAT   ?                       ;Max positive value
  fMinVal           CHT_FLOAT   ?                       ;Min negative value
  dMaxIndex         DWORD       ?                       ;Data index + 1, 0 = none
  dMinIndex         DWORD       ?                       ;Data index + 1, 0 = none
CHT_DEC_BAR_BUCKET ends

CHT_DEC_LINE_THRESHOLD      equ   2                     ;Decimate lines above 2 points per column
CHT_DEC_CHUNK               equ   1024                  ;Points converted at once
CHT_DEC_STAMP_MIN           equ   200                   ;Use the coverage map from this number of markers on
CHT_DEC_MIN_ALLOC           equ   4096                  ;Minimal cache buffer size in BYTEs

; --------------------------------------------------------------------------------------------------
; Calculation kernels, see ChartKernel.inc. There is a scalar, an SSE2 and an AVX version of each
; procedure. The best one for the CPU is selected when the first chart is created.

CHT_KERNEL_AUTO             equ   0                     ;ChtSetKernel: best code for this CPU
CHT_KERNEL_SCL              equ   1                     ;Scalar (FPU)
CHT_KERNEL_SSE2             equ   2
CHT_KERNEL_AVX              equ   3

CHT_SUM_POINTS              equ   64                    ;Points per block of the data summary

CHT_RANGE struct
  fLow              CHT_FLOAT   ?
  fTop              CHT_FLOAT   ?
CHT_RANGE ends

CHT_MINMAX struct
  fLow              CHT_FLOAT   ?
  fTop              CHT_FLOAT   ?
  dMinIndex         DWORD       ?                       ;First index with this value, -1 = none
  dMaxIndex         DWORD       ?
CHT_MINMAX ends

CHT_MAP struct                                          ;Data => device coordinates (x, y)
  r8Min             REAL8       2 dup(?)
  r8Factor          REAL8       2 dup(?)
  sdOrigin          SDWORD      2 dup(?)
CHT_MAP ends

CHT_MAP_POLAR struct
  r8AngleMul        REAL8       ?
  r8AngleOfs        REAL8       ?
  r8RadiusMin       REAL8       ?
  r8RadiusMul       REAL8       ?
  r8CenterX         REAL8       ?
  r8CenterY         REAL8       ?
CHT_MAP_POLAR ends

CHT_FILL struct                                         ;Coverage map => pixels
  pPixels           POINTER     ?
  dBorderPix        DWORD       ?
  dFillPix          DWORD       ?
CHT_FILL ends

ChtDataProc         typedef proto :POINTER, :DWORD, :POINTER
ChtMapProc          typedef proto :POINTER, :POINTER, :DWORD, :POINTER
ChtRoundProc        typedef proto :POINTER, :POINTER, :DWORD
ChtStampProc        typedef proto :POINTER, :DWORD, :POINTER, :DWORD, :DWORD
ChtFillProc         typedef proto :POINTER, :POINTER, :DWORD
PChtDataProc        typedef ptr ChtDataProc
PChtMapProc         typedef ptr ChtMapProc
PChtRoundProc       typedef ptr ChtRoundProc
PChtStampProc       typedef ptr ChtStampProc
PChtFillProc        typedef ptr ChtFillProc

CHT_KERNEL struct
  pSummary          PChtDataProc  ?                     ;Min and max per block, check for ascending x
  pMinMaxY          PChtDataProc  ?
  pMinMaxX          PChtDataProc  ?
  pMergeRanges      PChtDataProc  ?
  pCountX           PChtDataProc  ?
  pMapXY            PChtMapProc   ?
  pMapPolar         PChtMapProc   ?
  pRoundPoints      PChtRoundProc ?
  pStamp            PChtStampProc ?
  pFillCodes        PChtFillProc  ?
CHT_KERNEL ends

externdef ChtProcs:CHT_KERNEL                           ;Selected procedures

; --------------------------------------------------------------------------------------------------
; GDI+ flat API subset used for antialiased series lines (CHT_WND_ANTIALIAS).

CHT_POINTF struct                                       ;GDI+ PointF
  x                 REAL4       ?
  y                 REAL4       ?
CHT_POINTF ends

CHT_GDIP_STARTUP_INPUT struct                           ;GDI+ GdiplusStartupInput
  dGdiplusVersion           DWORD       ?
  if @WordSize eq 8
    dPadding                DWORD       ?
  endif
  pDebugEventCallback       POINTER     ?
  dSuppressBackgroundThread DWORD       ?
  dSuppressExternalCodecs   DWORD       ?
CHT_GDIP_STARTUP_INPUT ends

CHT_GDIP_OK                 equ   0                     ;Status Ok
CHT_GDIP_SMOOTHING_AA       equ   4                     ;SmoothingModeAntiAlias (8x4)
CHT_GDIP_SMOOTHING_AA8X8    equ   5                     ;SmoothingModeAntiAlias8x8 (GDI+ 1.1)
CHT_GDIP_UNIT_PIXEL         equ   2                     ;UnitPixel
CHT_GDIP_COMBINE_REPLACE    equ   0                     ;CombineModeReplace
CHT_GDIP_LINECAP_ROUND      equ   2                     ;LineCapRound
CHT_GDIP_LINEJOIN_ROUND     equ   2                     ;LineJoinRound

CHT_AA_CHUNK                equ   256                   ;Max points per GdipDrawLines call
CHT_AA_MAX_POINTS           equ   20000                 ;More visible points => plain GDI

ifndef GdiplusStartup
  GdiplusStartup        proto :POINTER, :POINTER, :POINTER
endif
ifndef GdiplusShutdown
  GdiplusShutdown       proto :XWORD
endif
ifndef GdipCreateFromHDC
  GdipCreateFromHDC     proto :HDC, :POINTER
endif
ifndef GdipDeleteGraphics
  GdipDeleteGraphics    proto :POINTER
endif
ifndef GdipSetSmoothingMode
  GdipSetSmoothingMode  proto :POINTER, :DWORD
endif
ifndef GdipSetClipRectI
  GdipSetClipRectI      proto :POINTER, :SDWORD, :SDWORD, :SDWORD, :SDWORD, :DWORD
endif
ifndef GdipCreatePen1
  GdipCreatePen1        proto :DWORD, :REAL4, :DWORD, :POINTER
endif
ifndef GdipDeletePen
  GdipDeletePen         proto :POINTER
endif
ifndef GdipSetPenDashStyle
  GdipSetPenDashStyle   proto :POINTER, :DWORD
endif
ifndef GdipSetPenStartCap
  GdipSetPenStartCap    proto :POINTER, :DWORD
endif
ifndef GdipSetPenEndCap
  GdipSetPenEndCap      proto :POINTER, :DWORD
endif
ifndef GdipSetPenLineJoin
  GdipSetPenLineJoin    proto :POINTER, :DWORD
endif
ifndef GdipDrawLines
  GdipDrawLines         proto :POINTER, :POINTER, :POINTER, :SDWORD
endif

% includelib &LibPath&Windows\GdiPlus.lib

; --------------------------------------------------------------------------------------------------
; Macro:      ChtDpiScale
; Purpose:    Scale a size given in pixels at 96 DPI to the DPI of a ChartWnd.
; Arguments:  Arg1: Value (SDWORD register, memory or constant).
;             Arg2: -> ChartWnd register.
; Return:     eax = Scaled value (rounded).

ChtDpiScale macro Value:req, RegWnd:req
  ;;Field offset instead of [RegWnd].$Obj(ChartWnd).dDpi, which fails if RegWnd is ASSUMEd to a
  ;;ChartWnd descendant (e.g. ChartPolarWnd)
  invoke MulDiv, Value, DWORD ptr [RegWnd + $Obj(ChartWnd).dDpi], CHT_DPI_DEFAULT
endm

;Procedures implemented in ChartWnd.inc, also used by the series of other libraries
ifndef ChtGetDpi
  ChtGetDpi             proto :HWND
endif
ifndef ChtCreatePen
  ChtCreatePen          proto :DWORD, :DWORD, :COLORREF
endif
ifndef ChtAaPenWidth
  ChtAaPenWidth         proto :DWORD, :DWORD
endif
ifndef ChtSetKernel
  ChtSetKernel          proto :DWORD
endif
ifndef ChtTickLength
  ChtTickLength         proto :PCHT_SCALE_DATA, :DWORD
endif
ifndef ChtLabelWidth
  ChtLabelWidth         proto :HDC, :PCHT_SCALE_DATA
endif

; --------------------------------------------------------------------------------------------------
; Macro:      ChtDecClampSt0
; Purpose:    Clamp st(0) to [cChtDecPixMin, cChtDecPixMax]. NaN becomes cChtDecPixMax.
; Arguments:  None.
; Return:     st(0) = clamped value.

ChtDecClampSt0 macro
  fld cChtDecPixMax                                     ;Max | v
  fcomi st(0), st(1)
  .if CARRY?                                            ;Max < v or unordered
    fxch
  .endif
  fUnload                                               ;Min(v, Max)
  fld cChtDecPixMin                                     ;Min | v
  fcomi st(0), st(1)
  .if !CARRY?                                           ;Min >= v
    fxch
  .endif
  fUnload                                               ;Max(v, Min)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      ChtDecToPixX / ChtDecToPixY
; Purpose:    Convert a data value to a clamped device coordinate.
; Arguments:  Arg1: Destination SDWORD.
;             Arg2: Source CHT_FLOAT memory operand.
;             Arg3: -> ChartWnd register.
;             Arg4: -> CHT_SCALE_DATA register (Y only).
; Return:     Nothing.

ChtDecToPixX macro Dst:req, Src:req, RegWnd:req
  fld Src
  fsub [RegWnd].$Obj(ChartWnd).ScaleX.fScaleMin
  fmul [RegWnd].$Obj(ChartWnd).ScaleX.fScaleFactor
  ChtDecClampSt0
  fistp Dst
  mov eax, [RegWnd].$Obj(ChartWnd).PlotRect.left
  add Dst, eax
endm

ChtDecToPixY macro Dst:req, Src:req, RegWnd:req, RegScale:req
  fld Src
  fsub [RegScale].CHT_SCALE_DATA.fScaleMin
  fmul [RegScale].CHT_SCALE_DATA.fScaleFactor
  ChtDecClampSt0
  fistp Dst
  neg Dst
  mov eax, [RegWnd].$Obj(ChartWnd).PlotRect.bottom
  add Dst, eax
endm

; --------------------------------------------------------------------------------------------------
; Object:  ChartSeries
; Purpose: Implement a data series for plot usage.
; Note:    - Data must be floating point numbers (REAL4 or REAL8). See CHT_FLOAT.
;          - The generic memory layout is [(x0, y0, z0), (x1, y1, z1), (x2, y2, z3), ...]

Object ChartSeries, ChartSeriesID, Array
  VirtualMethod     DecCheck,           PCHT_SCALE_DATA, SDWORD       ;Check & update the cache key
  VirtualMethod     DecColumnEnd,       DWORD, DWORD, SDWORD          ;Index, End, Pixel column
  VirtualMethod     DecFindRange,       POINTER, POINTER              ;-> First, -> End
  VirtualMethod     DecGrow,            POINTER, POINTER, DWORD       ;-> pBuffer, -> dCapacity, Size
  VirtualMethod     DecValueEnd,        DWORD, DWORD, POINTER         ;Index, End, -> REAL8 limit
  VirtualMethod     DecWiden,           POINTER, POINTER, SDWORD, SDWORD  ;-> First, -> End, Pixels
  VirtualMethod     DecInvalidate                                     ;Force a cache rebuild
  VirtualMethod     DecMinMax,          DWORD, DWORD, POINTER         ;First, End, -> CHT_MINMAX
  RedefineMethod    Done                                            ;Release allocated resources
  DynamicAbstract   Draw,               HDC
  DynamicMethod     GetToolTipText,     PSTRING, DWORD
  VirtualMethod     InfoReserve,        DWORD                         ;Number of new InfoAreas
  ifdef INCLUDE_CHART_SETUP_DIALOG
  DynamicAbstract   GetSetupDialogTab,  HWND, $ObjPtr(MaskedImageList)
  endif
  RedefineMethod    Init,               POINTER, DWORD              ;-> Owner, Capacity
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO  ;-> Stream, -> DESER_INFO
  DynamicMethod     Scan,               DWORD, DWORD                ;Scan the buffer from, count
  RedefineMethod    Store,              $ObjPtr(Stream)             ;-> Stream

  DefineVariable    dDataFrom,          DWORD,      0               ;First Data index
  DefineVariable    dDataCount,         DWORD,      0               ;Number of (x,y) points

  DefineVariable    dDataMaxXIndex,     DWORD,      -1              ;Biggest data element index
  DefineVariable    dDataMinXIndex,     DWORD,      -1              ;Smallest data element index
  DefineVariable    dDataMaxYIndex,     DWORD,      -1              ;Biggest data element index
  DefineVariable    dDataMinYIndex,     DWORD,      -1              ;Smallest data element index

  DefineVariable    dFlags,             DWORD,      CHT_SERIES_DEFAULT_FLAGS
  DefineVariable    pName,              PSTRING,    NULL            ;-> Series name
  DefineVariable    pDescription,       PSTRING,    NULL            ;-> Series description

  ;Drawing decimation cache
  DefineVariable    DecKey,             CHT_DEC_KEY,  {}            ;Values the cache was built for
  DefineVariable    dDecState,          DWORD,      CHT_DEC_INVALID
  DefineVariable    pDecBuffer,         POINTER,    NULL            ;-> POINTs (XY) or CHT_DEC_BARs
  DefineVariable    dDecCapacity,       DWORD,      0               ;Buffer size in BYTEs
  DefineVariable    dDecCount,          DWORD,      0               ;Number of buffer items
  DefineVariable    pDecMarkers,        POINTER,    NULL            ;-> CHT_DEC_MARKERs
  DefineVariable    dDecMarkerCapacity, DWORD,      0               ;Buffer size in BYTEs
  DefineVariable    dDecMarkerCount,    DWORD,      0               ;Number of markers

  ;Summary of the Y data, created by Scan. Decimation reads it instead of all data points.
  DefineVariable    pSummary,           POINTER,    NULL            ;-> CHT_RANGE per CHT_SUM_POINTS
  DefineVariable    dSumCapacity,       DWORD,      0               ;Buffer size in BYTEs
  DefineVariable    pSumData,           POINTER,    NULL            ;pData when it was created
  DefineVariable    dSumFrom,           DWORD,      0               ;First data index
  DefineVariable    dSumCount,          DWORD,      0               ;Number of points, 0 = not valid
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartWnd
; Purpose: This object is the base for all flat chart descendants.
;          It works using the ChartSeries object, that holds the information for each data
;          representation.
;          DialogChartScaleSetup and DialogChartSetup are used to customize the drawing. They are called
;          when the user doubleclicks on some of the chart elements.
;          Mouse drag actions move the chart area. Pressing simulaneously the CONTROL key, the chart
;          area is resized.
; Note:    - X and Y data must be floating point numbers (REAL4 or REAL8). See CHT_FLOAT.

Object ChartWnd, ChartWndID, Window
  VirtualMethod     Calc,               HDC, PRECT
  VirtualMethod     CalcScaleDivs,      PCHT_SCALE_DATA, HDC, SDWORD
  VirtualMethod     Dispatch,           HWND, DWORD, WPARAM, LPARAM
  RedefineMethod    Done
  VirtualMethod     DpiUpdate                                         ;Check the DPI of the window
  VirtualMethod     DrawFrame,          HDC
  VirtualMethod     DrawGrid,           HDC
  VirtualMethod     DrawGridLines,      HDC, PCHT_SCALE_DATA, DWORD
  VirtualMethod     DrawScaleDivs,      HDC, PCHT_SCALE_DATA
  VirtualMethod     DrawScaleX,         HDC
  VirtualMethod     DrawScaleY,         HDC, PCHT_SCALE_DATA
  VirtualMethod     DrawScaleY1,        HDC
  VirtualMethod     DrawScaleY2,        HDC
  VirtualMethod     FontsCreate                                       ;Create the fonts for dDpi
  RedefineMethod    Init,               POINTER, HWND, PDEF_CHART
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO  ;-> Stream
  RedefineMethod    OnLButtonUp,        WPARAM, LPARAM
  VirtualMethod     Refresh
  StaticMethod      ScaleShift,         PCHT_SCALE_DATA, SDWORD, DWORD
  VirtualMethod     Show,               HDC, PRECT
  ifdef INCLUDE_CHART_SETUP_DIALOG
    VirtualMethod   ShowSetupDlg,       SDWORD, SDWORD, SDWORD
  endif
  RedefineMethod    Store,              $ObjPtr(Stream)               ;-> Stream
  StaticMethod      Startup
  RedefineMethod    OnMouseMove,        WPARAM, LPARAM
  RedefineMethod    WndProc,            DWORD, WPARAM, LPARAM

  VirtualEvent      OnButtonDblClk,     WM_LBUTTONDBLCLK, WM_RBUTTONDBLCLK
  VirtualEvent      OnButtonDown,       WM_LBUTTONDOWN, WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,        WM_RBUTTONUP
  VirtualEvent      OnCreate,           WM_CREATE
  VirtualEvent      OnDpiChanged,       WM_DPICHANGED, WM_DPICHANGED_AFTERPARENT
  VirtualEvent      OnGesture,          WM_GESTURE
  VirtualEvent      OnMouseWheel,       WM_MOUSEWHEEL
  VirtualEvent      OnMouseHWheel,      020Eh                         ;WM_MOUSEHWHEEL
  VirtualEvent      OnNotify,           WM_NOTIFY
  VirtualEvent      OnPaint,            WM_PAINT

  DefineVariable    dFlags,             DWORD,            CHT_WND_DEFAULT_FLAGS
  DefineVariable    ScaleX,             CHT_SCALE_DATA,   {{},{CHT_ID_SCALEX}}
  DefineVariable    ScaleY1,            CHT_SCALE_DATA,   {{},{CHT_ID_SCALEY1}}
  DefineVariable    ScaleY2,            CHT_SCALE_DATA,   {{},{CHT_ID_SCALEY2}}
  DefineVariable    Colors,             CHT_COLOR_CONFIG, {}

  DefineVariable    ViewRect,           RECT,             {}
  DefineVariable    Padding,            RECT,             {}          ;In pixels at 96 DPI
  DefineVariable    DrawRect,           RECT,             {}          ;DrawRect = ViewRect - Padding
  DefineVariable    PlotRect,           RECT,             {}
  DefineVariable    hFontHorz,          HFONT,            0           ;Horizontal font
  DefineVariable    hFontVert,          HFONT,            0           ;Vertical font
  DefineVariable    TextMetricHorz,     TEXTMETRIC,       {}
  DefineVariable    TextMetricVert,     TEXTMETRIC,       {}
  DefineVariable    sbButtonDownOn,     SBYTE,            CHT_ID_NONE ;Selected element
  DefineVariable    sbPrvButtonDownOn,  SBYTE,            CHT_ID_NONE ;Selected element
  DefineVariable    LastCursorPos,      POINT,            {}
  DefineVariable    dGestureZoomFirst,  DWORD,            0
  DefineVariable    dGestureZoomLast,   DWORD,            0
  DefineVariable    hToolTip,           HWND,             0
  DefineVariable    pPrvInfoAreaSeries, $ObjPtr(ChartSeries), NULL
  DefineVariable    dGdipStarted,       DWORD,            FALSE       ;Holds a GDI+ reference
  DefineVariable    dDpi,               DWORD,            CHT_DPI_DEFAULT ;DPI of the window
  DefineVariable    DpiPadding,         RECT,             {}          ;Padding scaled to dDpi

  Embed   Data,       Collection                                      ;Collection of ChartSeries
  Embed   InfoAreas,  DataCollection                                  ;Datacollection of ChartInfoArea
ObjectEnd

ifdef INCLUDE_CHART_SETUP_DIALOG
; --------------------------------------------------------------------------------------------------
; Object:     ChartTabGeneral
; Purpose:    Color Tab of ChartSetup.

Object ChartTabGeneral, , DialogModeless
  RedefineMethod    Init,               POINTER, $ObjPtr(ChartWnd)
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  VirtualMethod     Restore

  VirtualEvent      OnCtlColorDlg,      WM_CTLCOLORDLG, WM_CTLCOLORSTATIC

  DefineVariable    LocalColors,        CHT_COLOR_CONFIG,   {}
  DefineVariable    pChartWnd,          $ObjPtr(ChartWnd),  NULL
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     ChartTabScale
; Purpose:    Scale Tab of ChartSetup.

Object ChartTabScale, , DialogModeless
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER, PCHT_SCALE_DATA
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  VirtualMethod     Restore

  VirtualEvent      OnCtlColorDlg,      WM_CTLCOLORDLG, WM_CTLCOLORSTATIC

  DefineVariable    pScaleData,         PCHT_SCALE_DATA,  NULL
  DefineVariable    pLocalDescription,  PSTRING,          NULL
  DefineVariable    pLocalUnit,         PSTRING,          NULL
  DefineVariable    LocalScaleData,     CHT_SCALE_BASIC_DATA, {}    ;Only basic data!
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     ChartTabSeries
; Purpose:    Series Tab of ChartSetup.

Object ChartTabSeries, , DialogModeless
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER
  VirtualEvent      OnCtlColorDlg,      WM_CTLCOLORDLG, WM_CTLCOLORSTATIC
  VirtualMethod     Restore

  DefineVariable    dIconIndex,         DWORD,      0
  DefineVariable    pTabTitle,          PSTRING,    NULL            ;-> Title of the setup tab (type)
  DefineVariable    dLocalFlags,        DWORD,      0
  DefineVariable    pLocalName,         PSTRING,    NULL            ;-> Series name
  DefineVariable    pLocalDescription,  PSTRING,    NULL            ;-> Series description
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     ChartTabSeriesHost
; Purpose:    Series Tab of ChartSetup. It has a combobox to select a series and shows the
;             ChartTabSeries page of the selected one. There is one host per series type
;             (pTabTitle of the pages), e.g. "Bars" and "XY".

Object ChartTabSeriesHost, , DialogModeless
  VirtualMethod     AddPage,            $ObjPtr(ChartTabSeries)
  RedefineMethod    CtlsSet
  RedefineMethod    Init,               POINTER, POINTER
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  VirtualMethod     PageAt,             DWORD
  VirtualMethod     PageIndex,          $ObjPtr(ChartTabSeries)
  VirtualMethod     SelectPage,         $ObjPtr(ChartTabSeries)
  RedefineMethod    Show

  VirtualEvent      OnCtlColorDlg,      WM_CTLCOLORDLG, WM_CTLCOLORSTATIC

  DefineVariable    pSetup,             POINTER,                  NULL  ;-> ChartSetup
  DefineVariable    pTitle,             PSTRING,                  NULL  ;Pages with this pTabTitle
  DefineVariable    pPage,              $ObjPtr(ChartTabSeries),  NULL  ;-> Page of the selected series
  DefineVariable    dTabIndex,          DWORD,                    0     ;Index in the TabControl
  DefineVariable    dStripHeight,       DWORD,                    0     ;Height above the pages in pixel
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     ChartSetup
; Purpose:    Custom Setup dialog.

Object ChartSetup, , DialogModal
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER, HWND, DWORD
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnDestroy,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  VirtualMethod     Restore

  DefineVariable    sdSelElementID,     DWORD,  CHT_ID_NONE
  DefineVariable    dTabCount,          DWORD,  0
  DefineVariable    dSelTabIndex,       DWORD,  0
  DefineVariable    hSelTabWnd,         HWND,   0

  Embed     IconImageList,    MaskedImageList
  Embed     TabControl,       TabCtrl

  Embed     TabGeneral,       ChartTabGeneral
  Embed     TabScaleX,        ChartTabScale
  Embed     TabScaleY1,       ChartTabScale
  Embed     TabScaleY2,       ChartTabScale
  Embed     TabHostColl,      Collection                              ;ChartTabSeriesHost per type
  Embed     TabSeriesColl,    Collection                              ;Collection of ChartTabSeries
ObjectEnd

endif

ChartInfoArea struct
  Rect        RECT    {}
  pSeries     $ObjPtr(ChartSeries) ?
  dDataIndex  DWORD   ?
ChartInfoArea ends

; ==================================================================================================

if IMPLEMENT

CStr szChart, "OAC_Chart"

.code
% include &ObjPath&ChartKernel.inc
% include &ObjPath&ChartSeries.inc
% include &ObjPath&ChartWnd.inc

ifdef INCLUDE_CHART_SETUP_DIALOG
% include &ObjPath&ChartTabGeneral.inc
% include &ObjPath&ChartTabScale.inc
% include &ObjPath&ChartTabSeries.inc
% include &ObjPath&ChartTabSeriesHost.inc
% include &ObjPath&ChartSetup.inc
endif

endif
