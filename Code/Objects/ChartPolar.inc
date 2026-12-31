; ==================================================================================================
; Title:      ChartPolar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm cluster to support polar chart objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - ChartPolarWnd reuses the scales of ChartWnd: ScaleX is the angle, ScaleY1 is the
;                 radius. ScaleY2 is not used.
;               - ChartPolarSeries holds (angle, radius) pairs. Lines between 2 data points are
;                 straight.
;               - The center of the plot is ScaleY1.fScaleMin. Smaller values are drawn at the center.
;               - In auto mode, the outer ring is a major division. If all radii are positive, the
;                 center is zero.
;               - Dragging rotates the plot. Dragging with CTRL pressed or CTRL + wheel zooms the
;                 radius. CTRL + double-click restores the auto radius and the initial rotation.
;               - If INCLUDE_CHART_SETUP_DIALOG is defined, a double-click opens ChartPolarSetup. Its
;                 tabs edit the plot, the angle, the radius and all series. The resources are listed
;                 in ChartPolarSetup.inc.
;             Version C.1.1, December 2026
;               - Decimation of lines and markers, see ChartPolarSeries.inc.
; ==================================================================================================



CHT_POLAR_RADIANS           equ   BIT00                 ;Angle data in radians, otherwise in degrees
CHT_POLAR_CLOCKWISE         equ   BIT01                 ;Angles grow clockwise (compass)

CHT_SERIES_CLOSED           equ   BIT07                 ;Connect the last point with the first one

CHT_POLAR_CACHE_MIN         equ   CHT_AA_MAX_POINTS     ;Keep the results above this number of points
CHT_POLAR_MAX_SECTORS       equ   360                   ;Limits for manual divisions
CHT_POLAR_MAX_MNR           equ   60

ifndef GdipDrawLineI
  GdipDrawLineI         proto :POINTER, :POINTER, :SDWORD, :SDWORD, :SDWORD, :SDWORD
endif
ifndef GdipDrawEllipseI
  GdipDrawEllipseI      proto :POINTER, :POINTER, :SDWORD, :SDWORD, :SDWORD, :SDWORD
endif
ifndef GdipFillEllipseI
  GdipFillEllipseI      proto :POINTER, :POINTER, :SDWORD, :SDWORD, :SDWORD, :SDWORD
endif
ifndef GdipCreateSolidFill
  GdipCreateSolidFill   proto :DWORD, :POINTER
endif
ifndef GdipDeleteBrush
  GdipDeleteBrush       proto :POINTER
endif
ifndef GdipSetClipHrgn
  GdipSetClipHrgn       proto :POINTER, :HRGN, :DWORD
endif

;Helpers of ChartWnd.inc. These definitions are needed if Chart comes from its library.
ifndef CHT_TICKS
  CHT_TICKS struct
    r8Start     REAL8     ?                               ;Index of the first division (integer)
    r8Step      REAL8     ?                               ;Minor step
    r8Value     REAL8     ?                               ;Value of the current division
    sdPosition  SDWORD    ?                               ;Device coordinate of the current division
    dIsMajor    DWORD     ?                               ;TRUE if the current division is a major one
    dTickIndex  DWORD     ?                               ;Index relative to r8Start
    dRemaining  DWORD     ?                               ;Number of divisions still to enumerate
    dToMajor    DWORD     ?                               ;Divisions to skip up to the next major one
  CHT_TICKS ends
  PCHT_TICKS typedef ptr CHT_TICKS
endif
ifndef ChtTicksInit
  ChtTicksInit          proto :PCHT_TICKS, :PCHT_SCALE_DATA
endif
ifndef ChtTicksNext
  ChtTicksNext          proto :PCHT_TICKS, :PCHT_SCALE_DATA, :PRECT
endif
ifndef ChtGdipAcquire
  ChtGdipAcquire        proto
endif

CHT_POLAR_CANVAS struct                                 ;Draws with GDI+ if pGraphics is not NULL
  hOutDC            HDC         ?
  pGraphics         POINTER     ?
  pGpPen            POINTER     ?
  hPen              HPEN        ?
  hPrevPen          HPEN        ?
  hPrevBrush        HBRUSH      ?
CHT_POLAR_CANVAS ends
PCHT_POLAR_CANVAS typedef ptr CHT_POLAR_CANVAS

; --------------------------------------------------------------------------------------------------
; Object:  ChartPolarWnd
; Purpose: Polar chart window.

Object ChartPolarWnd, ChartPolarWndID, ChartWnd
  RedefineMethod    Calc,               HDC, PRECT
  RedefineMethod    CalcScaleDivs,      PCHT_SCALE_DATA, HDC, SDWORD
  RedefineMethod    DrawFrame,          HDC
  RedefineMethod    DrawGrid,           HDC
  RedefineMethod    DrawScaleX,         HDC
  RedefineMethod    DrawScaleY,         HDC, PCHT_SCALE_DATA
  RedefineMethod    Init,               POINTER, HWND, PDEF_CHART
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO
  RedefineMethod    OnButtonDblClk,     WPARAM, LPARAM
  RedefineMethod    OnButtonDown,       WPARAM, LPARAM
  RedefineMethod    OnGesture,          WPARAM, LPARAM
  RedefineMethod    OnMouseMove,        WPARAM, LPARAM
  RedefineMethod    OnMouseHWheel,      WPARAM, LPARAM
  RedefineMethod    OnMouseWheel,       WPARAM, LPARAM
  RedefineMethod    Show,               HDC, PRECT
  ifdef INCLUDE_CHART_SETUP_DIALOG
    RedefineMethod  ShowSetupDlg,       SDWORD, SDWORD, SDWORD
  endif
  RedefineMethod    Store,              $ObjPtr(Stream)
  VirtualMethod     ZoomRadius,         REAL4                         ;Factor applied to the range

  DefineVariable    dPolarFlags,        DWORD,            0
  DefineVariable    fAngleZero,         REAL4,            0.0         ;Screen direction of angle zero in
                                                                      ;degrees, 0 = right, 90 = up
  DefineVariable    fRotation,          REAL4,            0.0         ;User rotation in degrees
  DefineVariable    fRingStep,          REAL4,            0.0         ;Distance between major rings. Used
                                                                      ;if CHT_SCALE_AUTO_MJR_DIV of
                                                                      ;ScaleY1 is cleared. 0 = not used
  ;Internal data, set by Calc
  DefineVariable    Center,             POINT,            {}          ;Plot center
  DefineVariable    sdRadius,           SDWORD,           0           ;Plot radius in pixels
  DefineVariable    r8AngleMul,         REAL8,            0.0         ;Data angle => screen radians
  DefineVariable    r8AngleOfs,         REAL8,            0.0
  DefineVariable    dSectors,           DWORD,            12          ;Major angle divisions
  DefineVariable    dSectorDivs,        DWORD,            1           ;Minor divisions per sector
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartPolarSeries
; Purpose: Data series for polar charts. Markers, line attributes and setup tab are inherited from
;          ChartXYSeries.
; Note:    - The memory layout is [(angle0, radius0), (angle1, radius1), ...]

Object ChartPolarSeries, ChartPolarSeriesID, ChartXYSeries
  RedefineMethod    DecBuild                                          ;Prepare the line and markers
  RedefineMethod    DecLineSorted,      DWORD, DWORD                  ;First, End
  RedefineMethod    DecMap,             POINTER, DWORD, POINTER, DWORD  ;Data => device coordinates
  RedefineMethod    Draw,               HDC
  RedefineMethod    GetToolTipText,     PSTRING, DWORD
  RedefineMethod    Init,               POINTER, DWORD                ;-> Owner, Capacity

  DefineVariable    dSmooth,            DWORD,      FALSE             ;Current drawing uses GDI+
ObjectEnd

ifdef INCLUDE_CHART_SETUP_DIALOG
; --------------------------------------------------------------------------------------------------
; Object:  ChartPolarTab
; Purpose: Base of all ChartPolarSetup tabs.

Object ChartPolarTab, , DialogModeless
  RedefineMethod    Init,               POINTER, POINTER, POINTER     ;-> TabCtrl, -> Chart, Template
  VirtualMethod     PickColor,          DWORD
  VirtualMethod     Validate

  VirtualEvent      OnCtlColorDlg,      WM_CTLCOLORDLG, WM_CTLCOLORSTATIC

  DefineVariable    pChart,             $ObjPtr(ChartPolarWnd), NULL
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartPolarTabPlot
; Purpose: Colors, display and mouse options.

Object ChartPolarTabPlot, , ChartPolarTab
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    OnCommand,          WPARAM, LPARAM
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartPolarTabAngle
; Purpose: Orientation, data unit, sectors and spokes.

Object ChartPolarTabAngle, , ChartPolarTab
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  VirtualMethod     SwapUnit,           PSTRING, PSTRING
  RedefineMethod    Validate
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartPolarTabRadius
; Purpose: Radius range and rings.

Object ChartPolarTabRadius, , ChartPolarTab
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  VirtualMethod     EnableEdit,         DWORD
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  RedefineMethod    Validate
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartPolarTabSeries
; Purpose: Line and markers of all series.

Object ChartPolarTabSeries, , ChartPolarTab
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  VirtualMethod     EnableCtls
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  VirtualMethod     ShowSeries

  DefineVariable    pSeries,            $ObjPtr(ChartPolarSeries), NULL  ;-> Series shown
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ChartPolarSetup
; Purpose: Setup dialog of ChartPolarWnd.

CHT_POLAR_BACKUP struct                                 ;Values restored by the Cancel button
  dFlags            DWORD       ?
  dPolarFlags       DWORD       ?
  fAngleZero        REAL4       ?
  fRotation         REAL4       ?
  fRingStep         REAL4       ?
  Colors            CHT_COLOR_CONFIG      {}
  AngleData         CHT_SCALE_BASIC_DATA  {}
  RadiusData        CHT_SCALE_BASIC_DATA  {}
CHT_POLAR_BACKUP ends

CHT_POLAR_SERIES_BACKUP struct
  dFlags            DWORD       ?
  Setup             SeriesSetupXY         {}
  pName             PSTRING     ?
  pDescription      PSTRING     ?
CHT_POLAR_SERIES_BACKUP ends

Object ChartPolarSetup, , DialogModal
  VirtualMethod     BackupCreate
  VirtualMethod     BackupFree
  VirtualMethod     BackupRestore
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER, HWND, DWORD
  RedefineMethod    OnCommand,          WPARAM, LPARAM
  RedefineMethod    OnInitDialog,       WPARAM, LPARAM
  VirtualMethod     SelectTab,          HWND
  VirtualMethod     Validate

  DefineVariable    sdSelElementID,     DWORD,            CHT_ID_NONE
  DefineVariable    Backup,             CHT_POLAR_BACKUP, {}
  DefineVariable    pSeriesBackup,      POINTER,          NULL        ;-> CHT_POLAR_SERIES_BACKUPs

  Embed     IconImageList,    MaskedImageList
  Embed     TabControl,       TabCtrl
  Embed     TabPlot,          ChartPolarTabPlot
  Embed     TabAngle,         ChartPolarTabAngle
  Embed     TabRadius,        ChartPolarTabRadius
  Embed     TabSeries,        ChartPolarTabSeries
ObjectEnd
endif


; ==================================================================================================


if IMPLEMENT

% include &ObjPath&ChartPolarWnd.inc
% include &ObjPath&ChartPolarSeries.inc
ifdef INCLUDE_CHART_SETUP_DIALOG
% include &ObjPath&ChartPolarSetup.inc
endif

endif
