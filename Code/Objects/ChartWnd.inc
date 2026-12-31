; ==================================================================================================
; Title:      ChartWnd.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of ChartWnd objects.
; Notes:      Version C.1.0, August 2021
;               - Initial release.
;             Version C.1.1, December 2026
;               - Refresh invalidates the window instead of drawing at once, so that mouse moves
;                 are coalesced into one redraw. Pan and zoom update fScaleMin/fScaleMax at once,
;                 so that moves arriving before the next redraw add up correctly.
;             Version C.1.2, December 2026
;               - GDI+ is started on first use when CHT_WND_ANTIALIAS is set (ChtGdipAcquire)
;                 and shut down when the last ChartWnd using it is done (ChtGdipRelease).
;             Version C.1.3, December 2026
;               - New strategy for major and minor divisions, see "Scale divisions" below. The steps
;                 depend on the plot size and stay constant while panning.
;               - Grid, divisions and labels of all scales share the same code. The minor grid no
;                 longer depends on the visibility of the minor divisions.
;             Version C.1.4, December 2026
;               - Per monitor DPI awareness. dDpi holds the DPI of the window (ChtGetDpi). The fonts
;                 are created for it (FontsCreate) and Padding, frame, grid and division pens, the
;                 dialog popup offset and the wheel steps are scaled from 96 DPI. DpiUpdate is
;                 called on WM_DPICHANGED, WM_DPICHANGED_AFTERPARENT and WM_PAINT.
;             Version C.1.5, December 2026
;               - Init selects the calculation kernels (ChtInitKernel).
; ==================================================================================================



; ==================================================================================================
;    GDI+ reference counting (shared by all ChartWnd objects of the module)
; ==================================================================================================

.data?
xChtGdipToken     XWORD     ?                           ;GdiplusStartup token
dChtGdipRefs      DWORD     ?                           ;Number of ChartWnds using GDI+
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtGdipAcquire
; Purpose:    Start GDI+ if it is not running yet and add a reference.
; Arguments:  None.
; Return:     eax = TRUE if GDI+ can be used, otherwise FALSE.

ChtGdipAcquire proc
  local GdipInput:CHT_GDIP_STARTUP_INPUT

  .if dChtGdipRefs == 0
    mov GdipInput.dGdiplusVersion, 1
    m2z GdipInput.pDebugEventCallback
    m2z GdipInput.dSuppressBackgroundThread
    m2z GdipInput.dSuppressExternalCodecs
    invoke GdiplusStartup, offset xChtGdipToken, addr GdipInput, NULL
    .if eax != CHT_GDIP_OK
      xor eax, eax
      ret
    .endif
  .endif
  inc dChtGdipRefs
  mov eax, TRUE
  ret
ChtGdipAcquire endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtGdipRelease
; Purpose:    Release a reference obtained with ChtGdipAcquire. The last one shuts GDI+ down.
; Arguments:  None.
; Return:     Nothing.

ChtGdipRelease proc
  .if dChtGdipRefs != 0
    dec dChtGdipRefs
    .if ZERO?
      invoke GdiplusShutdown, xChtGdipToken
    .endif
  .endif
  ret
ChtGdipRelease endp



; ==================================================================================================
;    DPI support (shared by all ChartWnd objects of the module)
; ==================================================================================================

ChtGetDpiForWindowProc      typedef proto :HWND
PChtGetDpiForWindowProc     typedef ptr ChtGetDpiForWindowProc

.data?
ChtApi_pGetDpiForWindow     PChtGetDpiForWindowProc   ?     ;NULL before Windows 10 1607
dChtApiLoaded               DWORD     ?                     ;TRUE once GetProcAddress was called

;GetModuleHandleA and GetProcAddress expect ANSI strings in any build.
.const
szChtUser32                 db "user32.dll", 0
szChtGetDpiForWindow        db "GetDpiForWindow", 0
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtGetDpi
; Purpose:    Return the DPI of a window. GetDpiForWindow is loaded on the first call. Without it,
;             the system DPI is returned.
; Arguments:  Arg1: Window HANDLE.
; Return:     eax = DPI.

ChtGetDpi proc hWnd:HWND
  local hDC:HDC, dDpi:DWORD

  .if dChtApiLoaded == FALSE
    mov dChtApiLoaded, TRUE
    invoke GetModuleHandleA, offset szChtUser32
    .if xax != 0
      invoke GetProcAddress, xax, offset szChtGetDpiForWindow
      mov ChtApi_pGetDpiForWindow, xax
    .endif
  .endif

  mov xax, ChtApi_pGetDpiForWindow
  .if (xax != NULL) && (hWnd != 0)
    invoke ChtApi_pGetDpiForWindow, hWnd
    .if eax != 0
      ret
    .endif
  .endif

  mov hDC, $invoke(GetDC, NULL)
  invoke GetDeviceCaps, hDC, LOGPIXELSY
  mov dDpi, eax
  invoke ReleaseDC, NULL, hDC
  mov eax, dDpi
  .if eax == 0
    mov eax, CHT_DPI_DEFAULT
  .endif
  ret
ChtGetDpi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtCreatePen
; Purpose:    Create a pen like CreatePen, but dashed and dotted pens wider than 1 pixel are created
;             as geometric pens. CreatePen draws them solid.
; Arguments:  Arg1: Pen style (PS_xxx).
;             Arg2: Width in pixels.
;             Arg3: Color.
; Return:     xax = Pen HANDLE.

ChtCreatePen proc dStyle:DWORD, dWidth:DWORD, PenColor:COLORREF
  local PenBrush:LOGBRUSH, dExtStyle:DWORD

  mov eax, dStyle
  .if (dWidth > 1) && (eax >= PS_DASH) && (eax <= PS_DASHDOTDOT)
    mov PenBrush.lbStyle, BS_SOLID
    m2m PenBrush.lbColor, PenColor, ecx
    m2z PenBrush.lbHatch
    or eax, PS_GEOMETRIC or PS_ENDCAP_FLAT
    mov dExtStyle, eax
    invoke ExtCreatePen, dExtStyle, dWidth, addr PenBrush, 0, NULL
  .else
    invoke CreatePen, dStyle, dWidth, PenColor
  .endif
  ret
ChtCreatePen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtAaPenWidth
; Purpose:    Return the GDI+ pen width of an antialiased line.
;             Antialiasing spreads a 1 pixel line over 2 pixels, which looks weaker than the GDI
;             line. GDI+ draws all antialiased pens up to 1.5 pixels as the same thin line, so the
;             width is at least cChtAaThinWidth (> 1.5). Wider lines are scaled exactly (no rounding).
; Arguments:  Arg1: Line width in pixels at 96 DPI.
;             Arg2: DPI.
; Return:     eax = REAL4 width in pixels.

ChtAaPenWidth proc dWidth:DWORD, dDpi:DWORD
  local fWidth:REAL4

  .if dWidth == 0
    mov dWidth, 1
  .endif
  fild dWidth
  fimul dDpi
  fidiv cChtDpiDefault                                  ;Width
  fld cChtAaThinWidth                                   ;Thin | Width
  fcomi st(0), st(1)
  .if !CARRY?                                           ;Thin >= Width
    fxch
  .endif
  fUnload                                               ;Max(Thin, Width)
  fstp fWidth
  mov eax, DWORD ptr fWidth
  ret
ChtAaPenWidth endp



; ==================================================================================================
;    Scale divisions shared by all scales
; ==================================================================================================

; Strategy: - All lines are placed on whole multiples of the minor step: Value = Index*MnrStep.
;             A line is a major one if Index is a multiple of dDivMnrCount. This way the lines do not
;             depend on the start of the scale and rounding errors do not add up.
;           - CalcScaleDivs chooses the steps, ChtTicksInit/ChtTicksNext enumerate the lines. They
;             are the only source of positions for grid, divisions and labels of all scales.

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

CHT_MAX_TICKS     equ   10000                           ;Safety limit

.const
cChtTickEps       REAL8     0.001                       ;Tolerance at the scale ends in minor steps
cChtSqrt2         REAL8     1.4142135623730951          ;Geometric limits between 1, 2, 5 and 10
cChtSqrt10        REAL8     3.1622776601683795
cChtSqrt50        REAL8     7.0710678118654755
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtTicksInit
; Purpose:    Start the enumeration of the divisions of a scale.
; Arguments:  Arg1: -> CHT_TICKS.
;             Arg2: -> CHT_SCALE_DATA.
; Return:     Nothing.

ChtTicksInit proc uses xbx xdi pTicks:PCHT_TICKS, pScaleData:PCHT_SCALE_DATA
  mov xbx, pTicks
  mov xdi, pScaleData

  fld [xdi].CHT_SCALE_DATA.fDivMjrStp
  fidiv [xdi].CHT_SCALE_DATA.dDivMnrCount
  fst [xbx].CHT_TICKS.r8Step                            ;Step
  fld [xdi].CHT_SCALE_DATA.fScaleMin
  fdiv st(0), st(1)
  fsub cChtTickEps
  fRndUp
  fst [xbx].CHT_TICKS.r8Start                           ;First | Step
  fld [xdi].CHT_SCALE_DATA.fScaleMax
  fdiv st(0), st(2)
  fadd cChtTickEps
  fRndDn
  fsub st(0), st(1)
  fld1
  faddp st(1), st(0)                                    ;Count | First | Step
  fistp [xbx].CHT_TICKS.dRemaining                      ;80000000h if invalid
  mov eax, [xbx].CHT_TICKS.dRemaining
  .if SDWORD ptr eax < 0
    xor eax, eax
  .elseif eax > CHT_MAX_TICKS
    mov eax, CHT_MAX_TICKS
  .endif
  mov [xbx].CHT_TICKS.dRemaining, eax

  ;First major index = RndUp(First/MnrCount)*MnrCount
  fld st(0)
  fidiv [xdi].CHT_SCALE_DATA.dDivMnrCount
  fRndUp
  fimul [xdi].CHT_SCALE_DATA.dDivMnrCount
  fsub st(0), st(1)
  fistp [xbx].CHT_TICKS.dToMajor
  fUnload 2

  m2z [xbx].CHT_TICKS.dTickIndex
  ret
ChtTicksInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtTicksNext
; Purpose:    Get the next division of a scale in ascending order.
; Arguments:  Arg1: -> CHT_TICKS.
;             Arg2: -> CHT_SCALE_DATA.
;             Arg3: -> Plot RECT.
; Return:     eax = TRUE if r8Value, sdPosition and dIsMajor are valid, FALSE if there are no more.

ChtTicksNext proc uses xbx xdi pTicks:PCHT_TICKS, pScaleData:PCHT_SCALE_DATA, pPlotRect:PRECT
  mov xbx, pTicks
  mov xdi, pScaleData

  xor eax, eax
  .if [xbx].CHT_TICKS.dRemaining != 0
    dec [xbx].CHT_TICKS.dRemaining

    fld [xbx].CHT_TICKS.r8Start
    fiadd [xbx].CHT_TICKS.dTickIndex
    fmul [xbx].CHT_TICKS.r8Step
    fst [xbx].CHT_TICKS.r8Value
    fsub [xdi].CHT_SCALE_DATA.fScaleMin
    fmul [xdi].CHT_SCALE_DATA.fScaleFactor
    fistp [xbx].CHT_TICKS.sdPosition
    inc [xbx].CHT_TICKS.dTickIndex

    mov xcx, pPlotRect
    .if [xdi].CHT_SCALE_DATA.dID == CHT_ID_SCALEX
      mov eax, [xcx].RECT.left
      add eax, [xbx].CHT_TICKS.sdPosition
    .else
      mov eax, [xcx].RECT.bottom
      sub eax, [xbx].CHT_TICKS.sdPosition
    .endif
    mov [xbx].CHT_TICKS.sdPosition, eax

    .if [xbx].CHT_TICKS.dToMajor == 0
      mov [xbx].CHT_TICKS.dIsMajor, TRUE
      mov eax, [xdi].CHT_SCALE_DATA.dDivMnrCount
      mov [xbx].CHT_TICKS.dToMajor, eax
    .else
      mov [xbx].CHT_TICKS.dIsMajor, FALSE
    .endif
    dec [xbx].CHT_TICKS.dToMajor
    mov eax, TRUE
  .endif
  ret
ChtTicksNext endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtTickLength
; Purpose:    Get the length of a division according to the scale options.
; Arguments:  Arg1: -> CHT_SCALE_DATA.
;             Arg2: TRUE for a major division, otherwise FALSE.
; Return:     eax = Length in pixels, zero if the division is hidden.
; Note:       If only the minor divisions are shown, the major ones are drawn like minor ones.

ChtTickLength proc uses xbx pScaleData:PCHT_SCALE_DATA, dMajor:DWORD
  mov xbx, pScaleData
  xor eax, eax
  .ifBitSet [xbx].CHT_SCALE_DATA.dFlags, CHT_SCALE_SHOW_MNR_DIV
    mov eax, [xbx].CHT_SCALE_DATA.dDivMnrLen
  .endif
  .if dMajor != FALSE
    .ifBitSet [xbx].CHT_SCALE_DATA.dFlags, CHT_SCALE_SHOW_MJR_DIV
      mov eax, [xbx].CHT_SCALE_DATA.dDivMjrLen
    .endif
  .endif
  ret
ChtTickLength endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtLabelWidth
; Purpose:    Get the width of the widest label of a scale, using dDecimals.
; Arguments:  Arg1: Device context with the label font selected.
;             Arg2: -> CHT_SCALE_DATA.
; Return:     eax = Width in pixels.

ChtMeasureLabel macro                                   ;;xdi -> String. Updates dMaxWidth
  invoke StrLength, xdi
  mov dChars, eax
  invoke GetTextExtentPoint32, hDC, xdi, dChars, addr TextExtent
  mov eax, TextExtent.x
  .if eax > dMaxWidth
    mov dMaxWidth, eax
  .endif
endm

ChtMeasureValue macro Value:req, Decimals:req
  fld Value
  invoke St0ToStr, xdi, 0, Decimals, f_NOR
  fUnload
  ChtMeasureLabel
endm

ChtLabelWidth proc uses xbx xdi hDC:HDC, pScaleData:PCHT_SCALE_DATA
  local TextExtent:POINT, dMaxWidth:DWORD, dChars:DWORD, cBuffer[256]:CHR

  mov xbx, pScaleData
  lea xdi, cBuffer
  m2z dMaxWidth
  .ifBitSet [xbx].CHT_SCALE_DATA.dFlags, CHT_SCALE_SHOW_AS_DATE or CHT_SCALE_SHOW_AS_DATEDIFF or \
                                         CHT_SCALE_SHOW_AS_TIME
    .ifBitSet [xbx].CHT_SCALE_DATA.dFlags, CHT_SCALE_SHOW_AS_DATEDIFF
      ChtMeasureValue [xbx].CHT_SCALE_DATA.fScaleMin, 0
      ChtMeasureValue [xbx].CHT_SCALE_DATA.fScaleMax, 0
    .elseIfBitSet [xbx].CHT_SCALE_DATA.dFlags, CHT_SCALE_SHOW_AS_DATE
      FillString CHR ptr [xdi], <DD.MM.YYYY>
      ChtMeasureLabel
    .endif
    .ifBitSet [xbx].CHT_SCALE_DATA.dFlags, CHT_SCALE_SHOW_AS_TIME
      FillString CHR ptr [xdi], <00:00:00>
      ChtMeasureLabel
    .endif
  .else
    ChtMeasureValue [xbx].CHT_SCALE_DATA.fScaleMin, [xbx].CHT_SCALE_DATA.dDecimals
    ChtMeasureValue [xbx].CHT_SCALE_DATA.fScaleMax, [xbx].CHT_SCALE_DATA.dDecimals
  .endif
  mov eax, dMaxWidth
  ret
ChtLabelWidth endp



; ==================================================================================================
;    ChartWnd implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Calc
; Purpose:    Compute internal values of a scale.
; Arguments:  Arg1: Output device context.
;             Arg2: -> Output rect.
; Return:     Nothing.

CalcScaleInternalValues macro Scale
  .ifBitSet Scale.dFlags, CHT_SCALE_AUTO_MIN
    s2s Scale.fScaleMin, Scale.fDataMin, xcx, xdx
  .else
    s2s Scale.fScaleMin, Scale.fSetupMin, xcx, xdx
  .endif

  .ifBitSet Scale.dFlags, CHT_SCALE_AUTO_MAX
    s2s Scale.fScaleMax, Scale.fDataMax, xcx, xdx
  .else
    s2s Scale.fScaleMax, Scale.fSetupMax, xcx, xdx
  .endif

  fld Scale.fScaleMin
  fcomp Scale.fScaleMax
  fGetFlags
  .if ZERO?                                             ;Min = Max
    ;Widen by Max(1, |Max|*cChtRelBump). A fixed +1 is lost for large values.
    fld Scale.fScaleMax                                 ;Max
    fld st(0)
    fabs
    fmul cChtRelBump                                    ;d | Max
    fld1                                                ;1 | d | Max
    fcomi st(0), st(1)
    .if !CARRY?                                         ;1 >= d
      fxch
    .endif
    fUnload                                             ;Max(1, d) | Max
    faddp st(1), st(0)
    fstp Scale.fScaleMax
  .elseif !CARRY?                                       ;if Min > Max => swap
    s2s TempScaleEnd, Scale.fScaleMin, xcx, xdx
    s2s Scale.fScaleMin, Scale.fScaleMax, xcx, xdx
    s2s Scale.fScaleMax, TempScaleEnd, xcx, xdx
  .endif
endm

SetScaleTitle macro Scale
  lea xdi, cBuffer
  mov ebx, sizeof cBuffer - sizeof(CHR)
  m2z CHR ptr [xdi]                                     ;Set first CHR to zero
  .if Scale.pDescription != NULL
    mov xax, Scale.pDescription
    .if CHR ptr [xax] != 0
      mov dValue, ebx
      shr dValue, $Log2(sizeof(CHR))                    ;StrCCopy expects characters, not BYTEs
      invoke StrCCopy, xdi, xax, dValue
      sub eax, sizeof(CHR)
      add xdi, xax
      sub ebx, eax
    .endif
  .endif
  .if ebx != 0 && Scale.pUnit != NULL
    invoke StrSize, Scale.pUnit
    add eax, (2-1)*sizeof(CHR)                         ;2 chars - ZTC
    .if eax < ebx
      WriteF xdi, " [¦ST]", Scale.pUnit
    .endif
  .endif

  invoke StrDispose, Scale.pTitle
  .if Scale.pDescription != NULL || Scale.pUnit != NULL
    mov Scale.pTitle, $invoke(StrNew, addr cBuffer)
  .else
    mov Scale.pTitle, NULL
  .endif
endm

Method ChartWnd.Calc, uses xbx xdi xsi, hDC:HWND, pOutRect:PRECT
  local hPrevFont:HFONT, dHalfLabel:DWORD
  local cBuffer[1024]:CHR, dValue:DWORD, TempScaleEnd:CHT_FLOAT

;  DbgText "ChartWnd.Calc"
  SetObject xsi
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFontHorz)

  ;Padding is given in pixels at 96 DPI
  ChtDpiScale [xsi].Padding.left, xsi
  mov [xsi].DpiPadding.left, eax
  ChtDpiScale [xsi].Padding.top, xsi
  mov [xsi].DpiPadding.top, eax
  ChtDpiScale [xsi].Padding.right, xsi
  mov [xsi].DpiPadding.right, eax
  ChtDpiScale [xsi].Padding.bottom, xsi
  mov [xsi].DpiPadding.bottom, eax

  ;Set ViewRect = OutRect and DrawRect = ViewRect - DpiPadding
  mov xbx, pOutRect
  mrm [xsi].ViewRect.left, [xbx].RECT.left, eax
  add eax, [xsi].DpiPadding.left
  mov [xsi].DrawRect.left, eax
  mrm [xsi].ViewRect.top, [xbx].RECT.top, eax
  add eax, [xsi].DpiPadding.top
  mov [xsi].DrawRect.top, eax
  mrm [xsi].ViewRect.right, [xbx].RECT.right, eax
  sub eax, [xsi].DpiPadding.right
  mov [xsi].DrawRect.right, eax
  mrm [xsi].ViewRect.bottom, [xbx].RECT.bottom, eax
  sub eax, [xsi].DpiPadding.bottom
  mov [xsi].DrawRect.bottom, eax

  ;Set scale titles -------------------------------------------------
  SetScaleTitle [xsi].ScaleX
  SetScaleTitle [xsi].ScaleY1
  SetScaleTitle [xsi].ScaleY2

  ;Calculate scale ranges --------------------------------------------
  CalcScaleInternalValues [xsi].ScaleX
  CalcScaleInternalValues [xsi].ScaleY1
  CalcScaleInternalValues [xsi].ScaleY2

  ;Calculate some plot metrics based on the font metrics ------------
  mov eax, [xsi].TextMetricHorz.tmHeight                ;height = ascent + descent
  shr eax, 1
  mov [xsi].ScaleX.dDivMjrLen, eax
  mov [xsi].ScaleY1.dDivMjrLen, eax
  mov [xsi].ScaleY2.dDivMjrLen, eax
  inc eax
  shr eax, 1
  mov [xsi].ScaleX.dDivMnrLen, eax
  mov [xsi].ScaleY1.dDivMnrLen, eax
  mov [xsi].ScaleY2.dDivMnrLen, eax
  mov [xsi].ScaleY1.dLabelSep, eax                      ;Gap between divisions and label on Y scale
  mov [xsi].ScaleY2.dLabelSep, eax
  mov [xsi].ScaleX.dLabelSep, eax                       ;Gap between divisions and label on X scale
  mov [xsi].ScaleX.dTitleSep, eax                       ;Gap between title and label on X scale
  mov [xsi].ScaleY1.dTitleSep, eax                      ;Gap between title and label on Y scale
  mov [xsi].ScaleY2.dTitleSep, eax

  ;Determine the top plot border ------------------------------------
  mov eax, [xsi].TextMetricHorz.tmHeight                ;height = ascent + descent
  inc eax
  shr eax, 1
  add eax, [xsi].DrawRect.top                           ;Let a small distance
  mov [xsi].PlotRect.top, eax

  ;Determine the bottom plot border ---------------------------------
  invoke ChtTickLength, addr [xsi].ScaleX, TRUE
  mov ecx, eax                                          ;Division length
  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_TITLE
    .if [xsi].ScaleX.pTitle != NULL
      add ecx, [xsi].TextMetricHorz.tmHeight
      sub ecx, [xsi].TextMetricHorz.tmInternalLeading
      add ecx, [xsi].ScaleX.dTitleSep                   ;X scale title height + separation
    .endif
  .endif

  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_LABEL
    add ecx, [xsi].TextMetricHorz.tmHeight              ;Scale label height
    sub ecx, [xsi].TextMetricHorz.tmInternalLeading
    add ecx, [xsi].ScaleX.dLabelSep                     ;Label separation
    .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_AS_DATE or CHT_SCALE_SHOW_AS_DATEDIFF
      .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_AS_TIME
        add ecx, [xsi].TextMetricHorz.tmHeight          ;Add an additional line
        add ecx, [xsi].TextMetricHorz.tmDescent         ;Add a bit more space
      .endif
    .endif
  .endif

  mov eax, [xsi].DrawRect.bottom
  sub eax, ecx

  .if SDWORD ptr eax < [xsi].PlotRect.top
    mov eax, [xsi].PlotRect.top
    add ecx, eax
    mov [xsi].DrawRect.bottom, ecx
  .endif
  mov [xsi].PlotRect.bottom, eax                        ;This edge is not included in the plot area

  ;Calculate the Y scale divisions. Their labels define the plot width.
  sub eax, [xsi].PlotRect.top
  mov dValue, eax
  OCall xsi.CalcScaleDivs, addr [xsi].ScaleY1, hDC, dValue
  OCall xsi.CalcScaleDivs, addr [xsi].ScaleY2, hDC, dValue

  ;Estimate the X scale divisions, since the plot width is not known yet
  mov eax, [xsi].DrawRect.right
  sub eax, [xsi].DrawRect.left
  mov dValue, eax
  OCall xsi.CalcScaleDivs, addr [xsi].ScaleX, hDC, dValue

  ;Half of the widest X label, needed on a side without Y scale
  m2z dHalfLabel
  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_LABEL
    invoke ChtLabelWidth, hDC, addr [xsi].ScaleX
    inc eax
    shr eax, 1
    mov dHalfLabel, eax
  .endif

  ;Determine the left plot border -----------------------------------
  mov ebx, [xsi].DrawRect.left
  .ifBitSet [xsi].dFlags, CHT_WND_SHOW_Y1
    invoke ChtTickLength, addr [xsi].ScaleY1, TRUE
    add ebx, eax                                        ;Division length
    .ifBitSet [xsi].ScaleY1.dFlags, CHT_SCALE_SHOW_LABEL
      invoke ChtLabelWidth, hDC, addr [xsi].ScaleY1
      add ebx, eax                                      ;Widest Y scale label
      add ebx, [xsi].ScaleY1.dLabelSep                  ;Label separation
    .endif
    .ifBitSet [xsi].ScaleY1.dFlags, CHT_SCALE_SHOW_TITLE
      .if [xsi].ScaleY1.pTitle != NULL
        add ebx, [xsi].TextMetricVert.tmHeight
        add ebx, [xsi].ScaleY1.dTitleSep                ;Y scale title height + separation
      .endif
    .endif
  .else
    add ebx, dHalfLabel
  .endif
  mov [xsi].PlotRect.left, ebx

  ;Determine the right plot border ----------------------------------
  mov ebx, [xsi].DrawRect.right
  .ifBitSet [xsi].dFlags, CHT_WND_SHOW_Y2
    invoke ChtTickLength, addr [xsi].ScaleY2, TRUE
    sub ebx, eax                                        ;Division length
    .ifBitSet [xsi].ScaleY2.dFlags, CHT_SCALE_SHOW_LABEL
      invoke ChtLabelWidth, hDC, addr [xsi].ScaleY2
      sub ebx, eax                                      ;Widest Y scale label
      sub ebx, [xsi].ScaleY2.dLabelSep                  ;Label separation
    .endif
    .ifBitSet [xsi].ScaleY2.dFlags, CHT_SCALE_SHOW_TITLE
      .if [xsi].ScaleY2.pTitle != NULL
        sub ebx, [xsi].TextMetricVert.tmHeight
        sub ebx, [xsi].ScaleY2.dTitleSep                ;Y scale title height + separation
      .endif
    .endif
  .else
    sub ebx, dHalfLabel
  .endif
  .if SDWORD ptr ebx < [xsi].PlotRect.left
    mov ebx, [xsi].PlotRect.left
  .endif
  mov [xsi].PlotRect.right, ebx                         ;This edge is not included in the plot area

  ;Calculate the final X scale divisions
  sub ebx, [xsi].PlotRect.left
  OCall xsi.CalcScaleDivs, addr [xsi].ScaleX, hDC, ebx

  ;Calculate scale factors ----------------------------------------
  mov eax, [xsi].PlotRect.right
  sub eax, [xsi].PlotRect.left
  mov dValue, eax
  fld [xsi].ScaleX.fScaleMax
  fsub [xsi].ScaleX.fScaleMin
  fidivr dValue
  fstp [xsi].ScaleX.fScaleFactor

  mov eax, [xsi].PlotRect.bottom
  sub eax, [xsi].PlotRect.top
  mov dValue, eax
  fld [xsi].ScaleY1.fScaleMax
  fsub [xsi].ScaleY1.fScaleMin
  fidivr dValue
  fstp [xsi].ScaleY1.fScaleFactor

  fld [xsi].ScaleY2.fScaleMax
  fsub [xsi].ScaleY2.fScaleMin
  fidivr dValue
  fstp [xsi].ScaleY2.fScaleFactor

  invoke SelectObject, hDC, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.CalcScaleDivs
; Purpose:    Compute major and minor scale divisions and scale decimal digits.
; Arguments:  Arg1: -> Scale data.
;             Arg2: Device context with the label font selected.
;             Arg3: Scale length in pixels.
; Return:     Nothing.
; Note:       - The major step is always 1, 2 or 5 * 10^n. In auto mode it is the smallest one whose
;               labels fit into the available space. Otherwise it is the step that comes closest to
;               the number of divisions given by dSetupMjrDiv.
;             - The minor step divides the major step in round parts (1 => 5|2, 2 => 4|2, 5 => 5). In
;               auto mode, minor divisions are omitted when they get too close to each other.
;             - Both depend on the scale range and length, but not on the scale start. Panning does
;               not change them, unless the label width changes.

;Load dMantissa * 10^sdExponent into st(0). Negative powers are divided to get the best precision.
ChtLoadStep macro
  fild dMantissa
  fild sdExponent
  fabs
  fExpT
  frndint                                               ;;Exact power of 10
  .if sdExponent < 0
    fdivp st(1), st(0)
  .else
    fmulp st(1), st(0)
  .endif
endm

;Show only the decimal digits required by the major step
ChtSetDecimals macro
  xor eax, eax
  .if sdExponent < 0
    sub eax, sdExponent
    .if eax > 15
      mov eax, 15                                       ;;St0ToStr limit
    .endif
  .endif
  mov [xbx].dDecimals, eax
endm

;Set the number of minor divisions if they are not too close to each other, otherwise 1
ChtTryMnrCount macro Count:req
  .if [xbx].dDivMnrCount == 1
    mov eax, dMnrDist
    imul eax, eax, Count
    mov dNeeded, eax
    fild dNeeded
    fld r8Dist
    fcomip st(0), st(1)
    fstp st(0)                                          ;;Does not change the CPU flags
    .if !CARRY?
      mov [xbx].dDivMnrCount, Count
    .endif
  .endif
endm

Method ChartWnd.CalcScaleDivs, uses xbx xsi, pScaleData:PCHT_SCALE_DATA, hDC:HDC, sdPixels:SDWORD
  local dMantissa:DWORD, sdExponent:SDWORD, dTries:DWORD
  local dMjrDist:DWORD, dMnrDist:DWORD, dNeeded:DWORD, dWholeDays:DWORD
  local r8Range:REAL8, r8Dist:REAL8

  SetObject xsi
  mov xbx, pScaleData
  assume xbx:PCHT_SCALE_DATA

  .if sdPixels < 1
    mov sdPixels, 1
  .endif

  ;Minimal distances between lines, based on the font height
  mov eax, [xsi].TextMetricHorz.tmHeight
  imul eax, eax, 5
  mov ecx, eax
  shr eax, 1                                            ;2.5 * Height
  .if eax == 0
    inc eax
  .endif
  mov dMjrDist, eax
  shr ecx, 3                                            ;0.625 * Height
  .if ecx < 2
    mov ecx, 2
  .endif
  mov dMnrDist, ecx

  ;Labels showing only whole days can not have fractional steps
  m2z dWholeDays
  .ifBitSet [xbx].dFlags, CHT_SCALE_SHOW_AS_DATE or CHT_SCALE_SHOW_AS_DATEDIFF
    .ifBitClr [xbx].dFlags, CHT_SCALE_SHOW_AS_TIME
      mov dWholeDays, TRUE
    .endif
  .endif

  fld [xbx].fScaleMax
  fsub [xbx].fScaleMin
  fabs
  fst r8Range

  mov dMantissa, 1
  .ifBitSet [xbx].dFlags, CHT_SCALE_AUTO_MJR_DIV
    ;Start with a step that is too small or just fits
    fimul dMjrDist
    fidiv sdPixels
    fLogT
    fRndDn
    fistp sdExponent
    .if dWholeDays != FALSE
      .if sdExponent < 0
        m2z sdExponent
      .endif
    .endif

    mov dTries, 20
    .while TRUE
      ChtSetDecimals
      mov eax, dMjrDist
      mov dNeeded, eax
      .if [xbx].dID == CHT_ID_SCALEX
        .ifBitSet [xbx].dFlags, CHT_SCALE_SHOW_LABEL
          invoke ChtLabelWidth, hDC, xbx
          add eax, [xsi].TextMetricHorz.tmHeight        ;Gap between labels
          .if eax > dNeeded
            mov dNeeded, eax
          .endif
        .endif
      .endif

      ChtLoadStep
      fimul sdPixels
      fdiv r8Range                                      ;Distance between major divisions
      fild dNeeded
      fcomip st(0), st(1)
      fstp st(0)                                        ;Does not change the CPU flags
      .break .if CARRY? || ZERO?                        ;dNeeded <= Distance

      dec dTries
      .break .if ZERO?
      .if dMantissa == 1
        mov dMantissa, 2
      .elseif dMantissa == 2
        mov dMantissa, 5
      .else
        mov dMantissa, 1
        inc sdExponent
      .endif
    .endw
  .else
    ;Round Range/dSetupMjrDiv to the nearest 1, 2 or 5 * 10^n
    mov eax, [xbx].dSetupMjrDiv
    .if eax == 0
      inc eax
    .endif
    mov dNeeded, eax
    fidiv dNeeded
    fld st(0)
    fLogT
    fRndDn
    fistp sdExponent
    ChtLoadStep
    fdivp st(1), st(0)                                  ;1 <= x < 10
    fld cChtSqrt2
    fcomip st(0), st(1)
    .if CARRY?                                          ;Sqrt(2) < x
      mov dMantissa, 2
    .endif
    fld cChtSqrt10
    fcomip st(0), st(1)
    .if CARRY?
      mov dMantissa, 5
    .endif
    fld cChtSqrt50
    fcomip st(0), st(1)
    .if CARRY?
      mov dMantissa, 1
      inc sdExponent
    .endif
    fUnload
    .if dWholeDays != FALSE
      .if sdExponent < 0
        mov dMantissa, 1
        m2z sdExponent
      .endif
    .endif
    ChtSetDecimals
  .endif

  ChtLoadStep
  fst [xbx].fDivMjrStp                                  ;Step
  fld r8Range
  fdiv st(0), st(1)
  fistp [xbx].dDataMjrDiv
  fimul sdPixels
  fdiv r8Range
  fstp r8Dist                                           ;Distance between major divisions

  .ifBitSet [xbx].dFlags, CHT_SCALE_AUTO_MNR_DIV
    mov [xbx].dDivMnrCount, 1                           ;No minor divisions
    .if dMantissa == 1
      ChtTryMnrCount 5
      ChtTryMnrCount 2
    .elseif dMantissa == 2
      ChtTryMnrCount 4
      ChtTryMnrCount 2
    .else
      ChtTryMnrCount 5
    .endif
  .else
    mov eax, [xbx].dSetupMnrDiv
    .if eax == 0
      inc eax
    .endif
    mov [xbx].dDivMnrCount, eax
  .endif
  mov eax, [xbx].dDivMnrCount
  mov [xbx].dDataMnrDiv, eax

  ;First major division in the plot range
  fld [xbx].fDivMjrStp
  fld [xbx].fScaleMin
  fdiv st(0), st(1)
  fsub cChtTickEps
  fRndUp
  fmulp st(1), st(0)
  fstp [xbx].fDivMjrFst
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Dispatch
; Purpose:    Dispatching of window messages.
; Arguments:  Arg1: Window handle.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the message.

Method ChartWnd.Dispatch, uses xsi, hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg
  SetObject xsi
  DispatchEvent <DefWindowProc, hWnd>                   ;xsi -> Object instance
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Done
; Purpose:    Finalize the ChartWnd object.
; Arguments:  None.
; Return:     Nothing.

Method ChartWnd.Done, uses xsi
  SetObject xsi

  .if [xsi].hWnd != 0
    invoke DestroyWindow, [xsi].hWnd
    mov [xsi].hWnd, 0
  .endif

  invoke StrDispose, [xsi].ScaleX.pTitle
  invoke StrDispose, [xsi].ScaleX.pDescription
  invoke StrDispose, [xsi].ScaleX.pUnit

  invoke StrDispose, [xsi].ScaleY1.pTitle
  invoke StrDispose, [xsi].ScaleY1.pDescription
  invoke StrDispose, [xsi].ScaleY1.pUnit

  invoke StrDispose, [xsi].ScaleY2.pTitle
  invoke StrDispose, [xsi].ScaleY2.pDescription
  invoke StrDispose, [xsi].ScaleY2.pUnit

  OCall [xsi].Data::Collection.Done
  OCall [xsi].InfoAreas::DataCollection.Done

  invoke DestroyWindow, [xsi].hToolTip

  invoke DeleteObject, [xsi].hFontHorz
  invoke DeleteObject, [xsi].hFontVert

  .if [xsi].dGdipStarted != FALSE
    invoke ChtGdipRelease
    mov [xsi].dGdipStarted, FALSE
  .endif

  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DrawFrame
; Purpose:    Draw the chart frame.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartWnd.DrawFrame, uses xdi xsi, hDC:HDC
  local hPrevPen:HPEN, hPrevBrush:HBRUSH, dPenWidth:DWORD

  SetObject xsi

  ;Fill output area -------------------------------------------------
  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov eax, [xsi].Colors.Background
  .else
    mov eax, $RGB(255,255,255)
  .endif
  mov xdi, $invoke(CreateSolidBrush, eax)
  invoke FillRect, hDC, addr [xsi].ViewRect, xdi
  invoke DeleteObject, xdi

  ;Plot a line around the plot area and fill the interior  ----------
  ChtDpiScale 1, xsi
  mov dPenWidth, eax
  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov eax, [xsi].Colors.PlotBorder
  .else
    mov eax, $RGB(000,000,000)
  .endif
  invoke CreatePen, PS_SOLID, dPenWidth, eax
  mov hPrevPen, $invoke(SelectObject, hDC, xax)

  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov eax, [xsi].Colors.PlotArea
  .else
    mov eax, $RGB(255,255,255)
  .endif
  invoke CreateSolidBrush, eax
  mov hPrevBrush, $invoke(SelectObject, hDC, xax)

  mov eax, [xsi].PlotRect.right
  mov edi, [xsi].PlotRect.bottom
  inc eax
  inc edi
  invoke Rectangle, hDC, [xsi].PlotRect.left, [xsi].PlotRect.top, eax, edi

  invoke DeleteObject, $invoke(SelectObject, hDC, hPrevBrush)
  invoke DeleteObject, $invoke(SelectObject, hDC, hPrevPen)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DrawGrid
; Purpose:    Draw the grid lines of all visible scales. All minor lines are drawn first, so that they
;             never cross over a major line.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartWnd.DrawGrid, uses xsi, hDC:HDC
  local dPrevBkMode:DWORD, dMajor:DWORD

  SetObject xsi
  mov dPrevBkMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  mov dMajor, FALSE
  .while TRUE
    OCall xsi.DrawGridLines, hDC, addr [xsi].ScaleX, dMajor
    .ifBitSet [xsi].dFlags, CHT_WND_SHOW_Y1
      OCall xsi.DrawGridLines, hDC, addr [xsi].ScaleY1, dMajor
    .endif
    .ifBitSet [xsi].dFlags, CHT_WND_SHOW_Y2
      OCall xsi.DrawGridLines, hDC, addr [xsi].ScaleY2, dMajor
    .endif
    .break .if dMajor != FALSE
    mov dMajor, TRUE
  .endw
  invoke SetBkMode, hDC, dPrevBkMode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DrawGridLines
; Purpose:    Draw the major or the minor grid lines of a scale.
; Arguments:  Arg1: Output device context.
;             Arg2: -> Scale data.
;             Arg3: TRUE for the major lines, FALSE for the minor lines.
; Return:     Nothing.
; Note:       - If the major grid is hidden, the minor grid also covers the major positions.
;             - Without colors, solid major lines are dashed and solid minor lines are dotted.

Method ChartWnd.DrawGridLines, uses xbx xdi xsi, hDC:HDC, pScaleData:PCHT_SCALE_DATA, dMajor:DWORD
  local hPen:HPEN, hPrevPen:HPEN, PenBrush:LOGBRUSH, dPenStyle:DWORD, dPenWidth:DWORD
  local dMnrOnly:DWORD, sdLineFrom:SDWORD, sdPlotLo:SDWORD, sdPlotHi:SDWORD, Ticks:CHT_TICKS, LastPoint:POINT

  SetObject xsi
  mov xdi, pScaleData
  assume xdi:PCHT_SCALE_DATA

  m2z dMnrOnly
  .ifBitClr [xdi].dFlags, CHT_SCALE_SHOW_MJR_GRID
    mov dMnrOnly, TRUE
  .endif

  ;Get the line attributes
  mov eax, [xdi].dFlags
  .if dMajor != FALSE
    and eax, CHT_SCALE_SHOW_MJR_GRID
    mov ebx, [xsi].Colors.MjrGrid
    mov ecx, [xdi].dGridMjrLineStyle
    mov edx, [xdi].dGridMjrLineSize
  .else
    and eax, CHT_SCALE_SHOW_MNR_GRID
    mov ebx, [xsi].Colors.MnrGrid
    mov ecx, [xdi].dGridMnrLineStyle
    mov edx, [xdi].dGridMnrLineSize
  .endif

  .if eax != 0
    mov dPenStyle, ecx
    mov dPenWidth, edx
    ChtDpiScale dPenWidth, xsi                          ;Line size is given at 96 DPI
    mov dPenWidth, eax
    .ifBitClr [xsi].dFlags, CHT_WND_COLOR
      mov ebx, $RGB(000,000,000)
      .if dPenStyle == PS_SOLID
        .if dMajor != FALSE
          mov dPenStyle, PS_DASH
        .else
          mov dPenStyle, PS_DOT
        .endif
      .endif
    .endif

    .if dPenStyle == PS_SOLID && dPenWidth <= 1
      mov hPen, $invoke(CreatePen, PS_SOLID, 1, ebx)    ;Cosmetic pens are much faster
    .else
      mov PenBrush.lbStyle, BS_SOLID
      mov PenBrush.lbColor, ebx
      m2z PenBrush.lbHatch
      or dPenStyle, PS_ENDCAP_FLAT or PS_GEOMETRIC
      mov hPen, $invoke(ExtCreatePen, dPenStyle, dPenWidth, addr PenBrush, 0, NULL)
    .endif
    mov hPrevPen, $invoke(SelectObject, hDC, hPen)

    ;Draw the lines inside of the plot border
    .if [xdi].dID == CHT_ID_SCALEX
      mov eax, [xsi].PlotRect.left
      mov ecx, [xsi].PlotRect.right
    .else
      mov eax, [xsi].PlotRect.top
      mov ecx, [xsi].PlotRect.bottom
    .endif
    mov sdPlotLo, eax
    mov sdPlotHi, ecx

    invoke ChtTicksInit, addr Ticks, xdi
    .while TRUE
      invoke ChtTicksNext, addr Ticks, xdi, addr [xsi].PlotRect
      .break .if eax == FALSE
      mov eax, Ticks.dIsMajor
      .if dMajor == FALSE && dMnrOnly != FALSE
        xor eax, eax                                    ;Handle all divisions as minor ones
      .endif
      .if eax == dMajor
        mov ebx, Ticks.sdPosition
        .if (SDWORD ptr ebx > sdPlotLo) && (SDWORD ptr ebx < sdPlotHi)
          .if [xdi].dID == CHT_ID_SCALEX
            mov eax, [xsi].PlotRect.top
            inc eax
            mov sdLineFrom, eax
            invoke MoveToEx, hDC, ebx, sdLineFrom, addr LastPoint
            invoke LineTo, hDC, ebx, [xsi].PlotRect.bottom
          .else
            mov eax, [xsi].PlotRect.left
            inc eax
            mov sdLineFrom, eax
            invoke MoveToEx, hDC, sdLineFrom, ebx, addr LastPoint
            invoke LineTo, hDC, [xsi].PlotRect.right, ebx
          .endif
        .endif
      .endif
    .endw

    invoke SelectObject, hDC, hPrevPen
    invoke DeleteObject, hPen
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DrawScaleDivs
; Purpose:    Draw the major and minor divisions of a scale outside of the plot area.
; Arguments:  Arg1: Output device context.
;             Arg2: -> Scale data.
; Return:     Nothing.

Method ChartWnd.DrawScaleDivs, uses xbx xdi xsi, hDC:HDC, pScaleData:PCHT_SCALE_DATA
  local hPen:HPEN, hPrevPen:HPEN, Ticks:CHT_TICKS, LastPoint:POINT, sdDivEnd:SDWORD, dPenWidth:DWORD

  SetObject xsi
  mov xdi, pScaleData
  assume xdi:PCHT_SCALE_DATA

  .ifBitSet [xdi].dFlags, CHT_SCALE_SHOW_MJR_DIV or CHT_SCALE_SHOW_MNR_DIV
    .ifBitSet [xsi].dFlags, CHT_WND_COLOR
      mov ebx, [xsi].Colors.Scales
    .else
      mov ebx, $RGB(000,000,000)
    .endif
    ChtDpiScale 1, xsi
    mov dPenWidth, eax
    mov hPen, $invoke(CreatePen, PS_SOLID, dPenWidth, ebx)
    mov hPrevPen, $invoke(SelectObject, hDC, hPen)

    invoke ChtTicksInit, addr Ticks, xdi
    .while TRUE
      invoke ChtTicksNext, addr Ticks, xdi, addr [xsi].PlotRect
      .break .if eax == FALSE
      invoke ChtTickLength, xdi, Ticks.dIsMajor
      .if eax != 0
        mov ebx, Ticks.sdPosition
        .if [xdi].dID == CHT_ID_SCALEX
          add eax, [xsi].PlotRect.bottom
          mov sdDivEnd, eax
          invoke MoveToEx, hDC, ebx, [xsi].PlotRect.bottom, addr LastPoint
          invoke LineTo, hDC, ebx, sdDivEnd
        .elseif [xdi].dID == CHT_ID_SCALEY1
          neg eax
          add eax, [xsi].PlotRect.left
          mov sdDivEnd, eax
          invoke MoveToEx, hDC, [xsi].PlotRect.left, ebx, addr LastPoint
          invoke LineTo, hDC, sdDivEnd, ebx
        .else
          add eax, [xsi].PlotRect.right
          mov sdDivEnd, eax
          invoke MoveToEx, hDC, [xsi].PlotRect.right, ebx, addr LastPoint
          invoke LineTo, hDC, sdDivEnd, ebx
        .endif
      .endif
    .endw

    invoke SelectObject, hDC, hPrevPen
    invoke DeleteObject, hPen
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DrawScaleX
; Purpose:    Draw the chart X-Scale: divisions, labels and title.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartWnd.DrawScaleX, uses xbx xdi xsi, hDC:HDC
  local dPrevBkMode:DWORD, hPrevFont:HFONT, dPrevAlign:DWORD, PrevColor:COLORREF
  local cBuffer[256]:CHR, dChars:DWORD, sdCenter:SDWORD, Ticks:CHT_TICKS
  local r8TimeCurrent:REAL8, pTimeCurrent:POINTER

  SetObject xsi
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFontHorz)
  mov dPrevAlign, $32($invoke(GetTextAlign, hDC))
  mov dPrevBkMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov ebx, [xsi].Colors.Scales
  .else
    mov ebx, $RGB(000,000,000)
  .endif
  mov PrevColor, $32($invoke(SetTextColor, hDC, ebx))

  mov edx, [xsi].PlotRect.left
  .if SDWORD ptr edx < [xsi].PlotRect.right
    OCall xsi.DrawScaleDivs, hDC, addr [xsi].ScaleX

    ;Draw X labels ----------------------------------------------------
    .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_LABEL
      invoke SetTextAlign, hDC, TA_TOP or TA_CENTER
      invoke ChtTickLength, addr [xsi].ScaleX, TRUE
      mov ebx, eax
      add ebx, [xsi].PlotRect.bottom
      sub ebx, [xsi].TextMetricHorz.tmInternalLeading
      add ebx, [xsi].ScaleX.dLabelSep
      lea xdi, cBuffer

      invoke ChtTicksInit, addr Ticks, addr [xsi].ScaleX
      .while TRUE
        invoke ChtTicksNext, addr Ticks, addr [xsi].ScaleX, addr [xsi].PlotRect
        .break .if eax == FALSE
        .continue .if Ticks.dIsMajor == FALSE

        .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_AS_DATE or CHT_SCALE_SHOW_AS_DATEDIFF or CHT_SCALE_SHOW_AS_TIME
          .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_AS_DATE or CHT_SCALE_SHOW_AS_DATEDIFF
            fld Ticks.r8Value
            fInt
            .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_AS_DATEDIFF
              invoke St0ToStr, xdi, 0, 0, f_NOR
              fUnload
            .else
              fstp r8TimeCurrent
              invoke VarBstrFromDate, r8TimeCurrent, 0, \
                                      LOCALE_NOUSEROVERRIDE or VAR_DATEVALUEONLY or VAR_FOURDIGITYEARS, \
                                      addr pTimeCurrent
              .if eax == S_OK
                mov xax, pTimeCurrent
                .if CHRW ptr [xax] == 0
                  FillString [xdi], <30.12.1899>
                .else
                  if TARGET_STR_TYPE eq STR_TYPE_ANSI
                    invoke WideCharToMultiByte, CP_ACP, 0, pTimeCurrent, -1, \
                                                xdi, lengthof cBuffer, NULL, NULL
                  else
                    invoke StrCopyW, xdi, pTimeCurrent
                  endif
                .endif
                invoke SysFreeString, pTimeCurrent
              .else
                m2z CHR ptr [xdi]
              .endif
            .endif
            invoke StrLength, xdi
            mov dChars, eax
            invoke TextOut, hDC, Ticks.sdPosition, ebx, xdi, dChars
          .endif

          .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_AS_TIME
            fld Ticks.r8Value
            fFrac
            fstp r8TimeCurrent
            invoke VarBstrFromDate, r8TimeCurrent, 0, \
                                    LOCALE_NOUSEROVERRIDE or VAR_TIMEVALUEONLY, \
                                    addr pTimeCurrent
            .if eax == S_OK
              if TARGET_STR_TYPE eq STR_TYPE_ANSI
                invoke WideCharToMultiByte, CP_ACP, 0, pTimeCurrent, -1, \
                                            xdi, lengthof cBuffer, NULL, NULL
              else
                invoke StrCopyW, xdi, pTimeCurrent
              endif
              invoke SysFreeString, pTimeCurrent
            .else
              m2z CHR ptr [xdi]
            .endif

            invoke StrLength, xdi
            mov dChars, eax
            .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_AS_DATE or CHT_SCALE_SHOW_AS_DATEDIFF
              add ebx, [xsi].TextMetricHorz.tmHeight    ;Second line
            .endif
            invoke TextOut, hDC, Ticks.sdPosition, ebx, xdi, dChars
            .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_AS_DATE or CHT_SCALE_SHOW_AS_DATEDIFF
              sub ebx, [xsi].TextMetricHorz.tmHeight
            .endif
          .endif
        .else
          fld Ticks.r8Value
          invoke St0ToStr, xdi, 0, [xsi].ScaleX.dDecimals, f_NOR
          fUnload
          invoke StrLength, xdi
          mov dChars, eax
          invoke TextOut, hDC, Ticks.sdPosition, ebx, xdi, dChars
        .endif
      .endw
    .endif
  .endif

  ;Draw X scale title -----------------------------------------------
  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_TITLE
    .if [xsi].ScaleX.pTitle != NULL
      invoke StrLength, [xsi].ScaleX.pTitle
      .if eax != 0
        mov dChars, eax
        invoke SetTextAlign, hDC, TA_CENTER or TA_BOTTOM
        mov eax, [xsi].PlotRect.right
        add eax, [xsi].PlotRect.left
        shr eax, 1
        mov sdCenter, eax
        invoke TextOut, hDC, sdCenter, [xsi].DrawRect.bottom, [xsi].ScaleX.pTitle, dChars
      .endif
    .endif
  .endif

  ;Restore previous DC resources
  invoke SelectObject, hDC, hPrevFont
  invoke SetTextAlign, hDC, dPrevAlign
  invoke SetTextColor, hDC, PrevColor
  invoke SetBkMode, hDC, dPrevBkMode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DrawScaleY
; Purpose:    Draw a chart Y-Scale: divisions, labels and title.
; Arguments:  Arg1: Output device context.
;             Arg2: -> Scale data (Y1 or Y2).
; Return:     Nothing.

Method ChartWnd.DrawScaleY, uses xbx xdi xsi, hDC:HDC, pScaleData:PCHT_SCALE_DATA
  local dPrevBkMode:DWORD, hPrevFont:HFONT, dPrevAlign:DWORD, PrevColor:COLORREF
  local cBuffer[256]:CHR, dChars:DWORD, sdLabelX:SDWORD, sdCenter:SDWORD, Ticks:CHT_TICKS

  SetObject xsi
  mov xdi, pScaleData
  assume xdi:PCHT_SCALE_DATA
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFontHorz)
  mov dPrevAlign, $32($invoke(GetTextAlign, hDC))
  mov dPrevBkMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov ebx, [xsi].Colors.Scales
  .else
    mov ebx, $RGB(000,000,000)
  .endif
  mov PrevColor, $32($invoke(SetTextColor, hDC, ebx))

  mov edx, [xsi].PlotRect.top
  .if SDWORD ptr edx < [xsi].PlotRect.bottom
    OCall xsi.DrawScaleDivs, hDC, xdi

    ;Draw Y labels ----------------------------------------------------
    .ifBitSet [xdi].dFlags, CHT_SCALE_SHOW_LABEL
      invoke ChtTickLength, xdi, TRUE
      add eax, [xdi].dLabelSep
      .if [xdi].dID == CHT_ID_SCALEY1
        neg eax
        add eax, [xsi].PlotRect.left
        mov ebx, TA_TOP or TA_RIGHT
      .else
        add eax, [xsi].PlotRect.right
        mov ebx, TA_TOP or TA_LEFT
      .endif
      mov sdLabelX, eax
      invoke SetTextAlign, hDC, ebx

      invoke ChtTicksInit, addr Ticks, xdi
      .while TRUE
        invoke ChtTicksNext, addr Ticks, xdi, addr [xsi].PlotRect
        .break .if eax == FALSE
        .continue .if Ticks.dIsMajor == FALSE

        fld Ticks.r8Value
        invoke St0ToStr, addr cBuffer, 0, [xdi].dDecimals, f_NOR
        fUnload
        invoke StrLength, addr cBuffer
        mov dChars, eax
        mov ecx, [xsi].TextMetricHorz.tmAscent
        add ecx, [xsi].TextMetricHorz.tmInternalLeading
        shr ecx, 1
        mov ebx, Ticks.sdPosition
        sub ebx, ecx
        invoke TextOut, hDC, sdLabelX, ebx, addr cBuffer, dChars
      .endw
    .endif
  .endif

  ;Draw Y scale title -----------------------------------------------
  .ifBitSet [xdi].dFlags, CHT_SCALE_SHOW_TITLE
    .if [xdi].pTitle != NULL
      invoke StrLength, [xdi].pTitle
      .if eax != 0
        mov dChars, eax
        invoke SelectObject, hDC, [xsi].hFontVert
        mov eax, [xsi].PlotRect.bottom
        add eax, [xsi].PlotRect.top
        shr eax, 1
        mov sdCenter, eax
        .if [xdi].dID == CHT_ID_SCALEY1
          invoke SetTextAlign, hDC, TA_CENTER or TA_TOP
          invoke TextOut, hDC, [xsi].DrawRect.left, sdCenter, [xdi].pTitle, dChars
        .else
          invoke SetTextAlign, hDC, TA_CENTER or TA_BOTTOM
          invoke TextOut, hDC, [xsi].DrawRect.right, sdCenter, [xdi].pTitle, dChars
        .endif
      .endif
    .endif
  .endif
  assume xdi:NOTHING

  ;Restore previous DC resources
  invoke SelectObject, hDC, hPrevFont
  invoke SetTextAlign, hDC, dPrevAlign
  invoke SetTextColor, hDC, PrevColor
  invoke SetBkMode, hDC, dPrevBkMode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DrawScaleY1
; Purpose:    Draw the chart Y1-Axis.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartWnd.DrawScaleY1, uses xsi, hDC:HDC
  SetObject xsi
  OCall xsi.DrawScaleY, hDC, addr [xsi].ScaleY1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DrawScaleY2
; Purpose:    Draw the chart Y2-Axis.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartWnd.DrawScaleY2, uses xsi, hDC:HDC
  SetObject xsi
  OCall xsi.DrawScaleY, hDC, addr [xsi].ScaleY2
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.DpiUpdate
; Purpose:    Check the DPI of the window. If it changed, the fonts are created again and the
;             decimation caches are invalidated.
; Arguments:  None.
; Return:     eax = TRUE if the DPI changed, otherwise FALSE.

Method ChartWnd.DpiUpdate, uses xbx xsi
  local dTipWidth:DWORD, dChanged:DWORD

  SetObject xsi
  mov dChanged, FALSE
  .if [xsi].hWnd != 0
    invoke ChtGetDpi, [xsi].hWnd
    .if (eax != [xsi].dDpi) || ([xsi].hFontHorz == 0)
      mov [xsi].dDpi, eax
      OCall xsi.FontsCreate
      .if [xsi].hToolTip != 0
        ChtDpiScale 500, xsi
        mov dTipWidth, eax
        invoke SendMessage, [xsi].hToolTip, TTM_SETMAXTIPWIDTH, 0, dTipWidth
      .endif
      .ColForEach [xsi].Data, ebx
        OCall xax::ChartSeries.DecInvalidate            ;Marker and bar sizes changed
      .ColNext
      mov dChanged, TRUE
    .endif
  .endif
  mov eax, dChanged
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.FontsCreate
; Purpose:    Create the horizontal and vertical fonts for dDpi and get their metrics.
; Arguments:  None.
; Return:     Nothing.

Method ChartWnd.FontsCreate, uses xsi
  local LogFnt:LOGFONT, hDC:HDC, hPrevFont:HFONT

  SetObject xsi
  .if [xsi].hFontHorz != 0
    invoke DeleteObject, [xsi].hFontHorz
    m2z [xsi].hFontHorz
  .endif
  .if [xsi].hFontVert != 0
    invoke DeleteObject, [xsi].hFontVert
    m2z [xsi].hFontVert
  .endif

  FillString LogFnt.lfFaceName, <Segoe UI>
  invoke MulDiv, 9, [xsi].dDpi, -72                     ;9 points at the DPI of the window
  mov LogFnt.lfHeight, eax
  m2z LogFnt.lfWidth
  m2z LogFnt.lfEscapement
  m2z LogFnt.lfOrientation
  mov LogFnt.lfWeight, FW_DONTCARE
  m2z LogFnt.lfItalic
  m2z LogFnt.lfUnderline
  m2z LogFnt.lfStrikeOut
  mov LogFnt.lfCharSet, DEFAULT_CHARSET
  mov LogFnt.lfOutPrecision, OUT_DEFAULT_PRECIS
  mov LogFnt.lfClipPrecision, CLIP_DEFAULT_PRECIS
  mov LogFnt.lfQuality, DEFAULT_QUALITY
  mov LogFnt.lfPitchAndFamily, DEFAULT_PITCH or FF_DONTCARE
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  mov [xsi].hFontHorz, $invoke(CreateFontIndirect, addr LogFnt)
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr [xsi].TextMetricHorz

  mov LogFnt.lfEscapement, 900
  mov [xsi].hFontVert, $invoke(CreateFontIndirect, addr LogFnt)
  invoke SelectObject, hDC, xax
  invoke GetTextMetrics, hDC, addr [xsi].TextMetricVert

  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Init
; Purpose:    Initialize the ChartWnd object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent Window handle.
;             Arg3: -> Window initialization Data.
; Return:     Nothing.

Method ChartWnd.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_CHART
  ;DbgText "ChartBarWnd.Init"
  SetObject xsi
  OCall [xsi].Data::Collection.Init, xsi, 10, 10, COL_MAX_CAPACITY
  OCall [xsi].InfoAreas::DataCollection.Init, xsi, 100, 100, COL_MAX_CAPACITY     ;§§§
  mov xbx, pDefStruc
  assume xbx:PDEF_CHART
  mov eax, [xbx].dStyle
  or eax, WS_CHILD or WS_VISIBLE

  invoke CreateWindowEx, [xbx].dExStyle, offset(szChart), NULL, \
                         eax, [xbx].sdPosX, [xbx].sdPosY, [xbx].dWidth, [xbx].dHeight, \
                         hParent, [xbx].xCtlID, hInstance, xsi
  assume xbx:NOTHING
  ACall xsi.Init, pOwner, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Load
; Purpose:    Load buffer data from a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

;The binary read overwrites the string pointers => release the old strings first and read the new
;ones from the stream. pTitle is rebuilt by ChartWnd.Calc.
LoadScaleData macro Scale
  invoke StrDispose, Scale.pDescription
  invoke StrDispose, Scale.pUnit
  invoke StrDispose, Scale.pTitle
  OCall pStream::Stream.BinRead, addr Scale, sizeof(CHT_SCALE_DATA)
  mov Scale.pDescription, $OCall(pStream::Stream.StrRead)
  mov Scale.pUnit, $OCall(pStream::Stream.StrRead)
  mov Scale.pTitle, NULL
endm

Method ChartWnd.Load, uses xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  mov [xsi].dFlags, $32($OCall(pStream::Stream.BinRead32))
  LoadScaleData [xsi].ScaleX
  LoadScaleData [xsi].ScaleY1
  LoadScaleData [xsi].ScaleY2
  OCall pStream::Stream.BinRead, addr [xsi].Colors,   sizeof(CHT_COLOR_CONFIG)
  OCall pStream::Stream.BinRead, addr [xsi].ViewRect, sizeof(RECT)
  OCall pStream::Stream.BinRead, addr [xsi].Padding,  sizeof(RECT)
  OCall pStream::Stream.BinRead, addr [xsi].DrawRect, sizeof(RECT)
  OCall pStream::Stream.BinRead, addr [xsi].PlotRect, sizeof(RECT)
  OCall pStream::Stream.BinRead, addr [xsi].TextMetricHorz,  sizeof(TEXTMETRIC)
  OCall pStream::Stream.BinRead, addr [xsi].TextMetricVert,  sizeof(TEXTMETRIC)
  mov [xsi].sbButtonDownOn, $8($OCall(pStream::Stream.BinRead8))
  OCall pStream::Stream.BinRead, addr [xsi].LastCursorPos,  sizeof(POINT)
  mov [xsi].dGestureZoomFirst, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].dGestureZoomLast, $32($OCall(pStream::Stream.BinRead32))
  OCall [xsi].Data::Collection.Load, pStream, pDeserInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnButtonDblClk
; Purpose:    Event procedure for WM_LBUTTONDBLCLK and WM_RBUTTONDBLCLK messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartWnd.OnButtonDblClk, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local DblClkPnt:POINT, PopupPnt:POINT

  SetObject xsi
  PntS2Pnt DblClkPnt, lParam
  mrm PopupPnt.x, DblClkPnt.x, ebx
  mrm PopupPnt.y, DblClkPnt.y, edi
  mov eax, -1

  .ifBitSet [xsi].dFlags, CHT_WND_CTRL_DBLCLK
    .ifBitSet wParam, MK_CONTROL
      .ifBitSet wParam, MK_SHIFT
        ;Check if X scale was double-clicked
        .if [xsi].sbPrvButtonDownOn == CHT_ID_SCALEX
          BitClr [xsi].ScaleX.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
          s2s [xsi].ScaleX.fSetupMin, [xsi].ScaleX.fInitMin, xax, xcx
          s2s [xsi].ScaleX.fSetupMax, [xsi].ScaleX.fInitMax, xax, xcx
          OCall xsi.Refresh
        ;Check if an Y scale was double-clicked
        .elseif [xsi].sbPrvButtonDownOn == CHT_ID_SCALEY1
          BitClr [xsi].ScaleY1.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
          s2s [xsi].ScaleY1.fSetupMin, [xsi].ScaleY1.fInitMin, xax, xcx
          s2s [xsi].ScaleY1.fSetupMax, [xsi].ScaleY1.fInitMax, xax, xcx
          OCall xsi.Refresh
        .elseif [xsi].sbPrvButtonDownOn == CHT_ID_SCALEY2
          BitClr [xsi].ScaleY2.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
          s2s [xsi].ScaleY2.fSetupMin, [xsi].ScaleY2.fInitMin, xax, xcx
          s2s [xsi].ScaleY2.fSetupMax, [xsi].ScaleY2.fInitMax, xax, xcx
          OCall xsi.Refresh
        .endif
        xor eax, eax
        ExitMethod
      .endif
      ;Check if X scale was double-clicked
      .if [xsi].sbPrvButtonDownOn == CHT_ID_SCALEX
        BitSet [xsi].ScaleX.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
        OCall xsi.Refresh
      ;Check if an Y scale was double-clicked
      .elseif [xsi].sbPrvButtonDownOn == CHT_ID_SCALEY1
        BitSet [xsi].ScaleY1.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
        OCall xsi.Refresh
      .elseif [xsi].sbPrvButtonDownOn == CHT_ID_SCALEY2
        BitSet [xsi].ScaleY2.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
        OCall xsi.Refresh
      .endif
      xor eax, eax
      ExitMethod
    .endif
  .endif

ifdef INCLUDE_CHART_SETUP_DIALOG
  ;Get doubleclick client coordinates
  ChtDpiScale 10, xsi
  add PopupPnt.x, eax                                  ;Place the Dialog 10 px at the right
  ChtDpiScale 20, xsi
  add PopupPnt.y, eax                                  ;Place the Dialog 20 px below

  invoke ClientToScreen, [xsi].hWnd, addr PopupPnt     ;Transform to screen coordiantes
  ;Check if X scale was double clicked
  .if [xsi].sbPrvButtonDownOn == CHT_ID_SCALEX
    .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_TAB
      OCall xsi.ShowSetupDlg, PopupPnt.x, PopupPnt.y, CHT_ID_SCALEX
    .endif
  ;Check if Y1 scale was double clicked
  .elseif [xsi].sbPrvButtonDownOn == CHT_ID_SCALEY1
    .ifBitSet [xsi].ScaleY1.dFlags, CHT_SCALE_SHOW_TAB
      OCall xsi.ShowSetupDlg, PopupPnt.x, PopupPnt.y, CHT_ID_SCALEY1
    .endif
  ;Check if Y2 scale was double clicked
  .elseif [xsi].sbPrvButtonDownOn == CHT_ID_SCALEY2
    .ifBitSet [xsi].ScaleY2.dFlags, CHT_SCALE_SHOW_TAB
      OCall xsi.ShowSetupDlg, PopupPnt.x, PopupPnt.y, CHT_ID_SCALEY2
    .endif
  .else
    ;Check if a series was clicked
    .ColForEach [xsi].InfoAreas, ebx
      mov xdi, xax
      invoke PtInRect, addr [xdi].ChartInfoArea.Rect, DblClkPnt
      .if eax != FALSE
        mov xdx, [xdi].ChartInfoArea.pSeries
        .ifBitSet [xdx].$Obj(ChartSeries).dFlags, CHT_SERIES_SHOW_TAB
          OCall [xsi].Data::Collection.IndexOf, xdx
          ;eax is the same index on ChartSetup.TabSeriesColl
          OCall xsi.ShowSetupDlg, PopupPnt.x, PopupPnt.y, eax
          .break
        .endif
      .endif
    .ColNext
    .if ebx == [xsi].InfoAreas.dCount
      .ifBitSet [xsi].dFlags, CHT_WND_SHOW_GENERAL_TAB
        ;Launch the general tab on the setup dialog
        OCall xsi.ShowSetupDlg, PopupPnt.x, PopupPnt.y, CHT_ID_PLOT
      .endif
    .endif
  .endif
endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN and WM_RBUTTONDOWN messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartWnd.OnButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  ;DbgText "ChartWnd.OnButtonDown"
  SetObject xsi
  PntS2Regs lParam
  mov [xsi].LastCursorPos.x, eax
  mov [xsi].LastCursorPos.y, ecx

  ;Check if X scale was clicked
  .if (SDWORD ptr eax >= [xsi].PlotRect.left) && (SDWORD ptr eax < [xsi].PlotRect.right) && \
    (SDWORD ptr ecx >= [xsi].PlotRect.bottom) && (SDWORD ptr ecx < [xsi].ViewRect.bottom)
    mov [xsi].sbButtonDownOn, CHT_ID_SCALEX
    invoke SetCapture, [xsi].hWnd
  ;Check if Y1 scale was clicked
  .elseif (SDWORD ptr eax >= [xsi].ViewRect.left) && (SDWORD ptr eax < [xsi].PlotRect.left) && \
    (SDWORD ptr ecx >= [xsi].ViewRect.top) && (SDWORD ptr ecx < [xsi].PlotRect.bottom) && \
    ([xsi].dFlags & CHT_WND_SHOW_Y1)
    mov [xsi].sbButtonDownOn, CHT_ID_SCALEY1
    invoke SetCapture, [xsi].hWnd
  ;Check if Y2 scale was clicked
  .elseif (SDWORD ptr eax < [xsi].ViewRect.right) && (SDWORD ptr eax >= [xsi].PlotRect.right) && \
    (SDWORD ptr ecx >= [xsi].ViewRect.top) && (SDWORD ptr ecx < [xsi].PlotRect.bottom) && \
    ([xsi].dFlags & CHT_WND_SHOW_Y2)
    mov [xsi].sbButtonDownOn, CHT_ID_SCALEY2
    invoke SetCapture, [xsi].hWnd
  ;Check if plot area was clicked
  .elseif (SDWORD ptr eax >= [xsi].PlotRect.left) && (SDWORD ptr eax < [xsi].PlotRect.right) && \
    (SDWORD ptr ecx >= [xsi].PlotRect.top) && (SDWORD ptr ecx <= [xsi].PlotRect.bottom)
    mov [xsi].sbButtonDownOn, CHT_ID_PLOT
    invoke SetCapture, [xsi].hWnd
  .else
    ;It was clicked somewhere else
    mov [xsi].sbButtonDownOn, CHT_ID_NONE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartWnd.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  ;DbgText "ChartWnd.OnLButtonUp"
  SetObject xsi
  ACall xsi.OnLButtonUp, wParam, lParam  

  .ifBitClr wParam, MK_LBUTTON
    .ifBitClr wParam, MK_RBUTTON
      m2m [xsi].sbPrvButtonDownOn, [xsi].sbButtonDownOn, eax
      mov [xsi].sbButtonDownOn, CHT_ID_NONE
      invoke ReleaseCapture
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartWnd.OnRButtonUp,, wParam:WPARAM, lParam:LPARAM
  ;DbgText "ChartWnd.OnLButtonUp"
  SetObject xcx
  
  .ifBitClr wParam, MK_LBUTTON
    .ifBitClr wParam, MK_RBUTTON
      m2m [xcx].sbPrvButtonDownOn, [xcx].sbButtonDownOn, eax
      mov [xcx].sbButtonDownOn, CHT_ID_NONE
      invoke ReleaseCapture
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero to continue creation of the window, else -1.

Method ChartWnd.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local ToolInfo:TOOLINFO, dTipWidth:DWORD

  ;DbgText "ChartWnd.OnCreate"
  SetObject xsi
  invoke ChtInitKernel                                  ;Select the best code for this CPU
  invoke ChtGetDpi, [xsi].hWnd
  mov [xsi].dDpi, eax

  ;Create a ToolTip window to display popup information when hoovering over an ChartInfoArea
  invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("tooltips_class32"), NULL, \
                         WS_POPUP or TTS_NOPREFIX or TTS_ALWAYSTIP or TTS_BALLOON, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                         [xsi].hWnd, 0, hInstance, NULL
  mov [xsi].hToolTip, xax
  invoke SendMessage, [xsi].hToolTip, TTM_ACTIVATE, FALSE, 0
  BitClr [xsi].dFlags, CHT_WND_TOOLTIP_ACTIVE
  invoke SetWindowPos, [xsi].hToolTip, HWND_TOPMOST, 0, 0, 0, 0, \
                       SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE
  ChtDpiScale 500, xsi
  mov dTipWidth, eax
  invoke SendMessage, [xsi].hToolTip, TTM_SETMAXTIPWIDTH, 0, dTipWidth  ;Set max width to
                                                                        ;enable line breaks
  mov ToolInfo.cbSize, sizeof(ToolInfo)
  mov ToolInfo.uFlags, TTF_SUBCLASS or TTF_IDISHWND
  mrm ToolInfo.hwnd, [xsi].hWnd, xax
  mov ToolInfo.uId, xax
  mov ToolInfo.hinst, 0
  mov ToolInfo.lpszText, NULL
  mov ToolInfo.lParam, 0
  invoke SendMessage, [xsi].hToolTip, TTM_ADDTOOL, 0, addr ToolInfo ;Associate the tooltip

  OCall xsi.FontsCreate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED (top level window) and WM_DPICHANGED_AFTERPARENT
;             (child window) messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter. WM_DPICHANGED: -> suggested window RECT, otherwise 0.
; Return:     eax = Zero.

Method ChartWnd.OnDpiChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local sdNewWidth:SDWORD, sdNewHeight:SDWORD

  SetObject xsi
  .if lParam != 0
    invoke GetWindowLong, [xsi].hWnd, GWL_STYLE
    .ifBitClr eax, WS_CHILD
      ;A top level chart takes the size suggested by Windows
      mov xbx, lParam
      mov eax, [xbx].RECT.right
      sub eax, [xbx].RECT.left
      mov sdNewWidth, eax
      mov eax, [xbx].RECT.bottom
      sub eax, [xbx].RECT.top
      mov sdNewHeight, eax
      invoke SetWindowPos, [xsi].hWnd, NULL, [xbx].RECT.left, [xbx].RECT.top, \
                           sdNewWidth, sdNewHeight, SWP_NOZORDER or SWP_NOACTIVATE
    .endif
  .endif
  OCall xsi.DpiUpdate
  OCall xsi.Refresh
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnGesture
; Purpose:    Event procedure for WM_GESTURE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter. lParam = info HANDLE identifying the gesture command
; Return:     eax = Zero if handled.
; Link:       https://docs.microsoft.com/en-us/windows/win32/wintouch/improving-the-single-finger-panning-experience

Method ChartWnd.OnGesture, uses xsi, wParam:WPARAM, lParam:LPARAM
  local GestInfo:GESTUREINFO, bResult:BOOL, bHandled:BOOL, sdValue:SDWORD
;  local Pnt1:POINT, bHasChanged:BOOL, dError:DWORD

  ;DbgText "ChartWnd.OnGesture"
  SetObject xsi

  ;Populate and retrieve the extra message info.
  invoke MemZero, addr GestInfo, sizeof GestInfo
  mov GestInfo.cbSize, sizeof GestInfo
  mov bResult, $32($invoke(GetGestureInfo, lParam, addr GestInfo))
  mov bHandled, FALSE

  .if bResult != FALSE
    ;Now interpret the gesture
    .if GestInfo.dwID == GID_ZOOM

      .ifBitSet [xsi].dFlags, CHT_WND_ZOOMABLE
        .ifBitSet GestInfo.dwFlags, GF_BEGIN
          mov eax, DWORD ptr GestInfo.ullArguments
          mov [xsi].dGestureZoomFirst, eax
          mov [xsi].dGestureZoomLast, eax
        .else
          mov ecx, DWORD ptr GestInfo.ullArguments
          .if ecx != [xsi].dGestureZoomLast               ;Take an action if the value has changed
            mov [xsi].dGestureZoomLast, ecx               ;Remember the last value
            mov eax, ecx
            sub eax, [xsi].dGestureZoomFirst
            mov [xsi].dGestureZoomFirst, ecx
            mov sdValue, eax

            ;Pinch zooms X and Y. With SHIFT held, only X is zoomed.
            OCall xsi.ScaleShift, addr [xsi].ScaleX, sdValue, TRUE
            invoke GetKeyState, VK_SHIFT
            .ifBitClr eax, BIT15
              OCall xsi.ScaleShift, addr [xsi].ScaleY1, sdValue, TRUE
              OCall xsi.ScaleShift, addr [xsi].ScaleY2, sdValue, TRUE
            .endif
          .endif
          invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW
        .endif
      .endif
      mov bHandled, TRUE

      ;Handle the pan gesture the compatibility way

;    .elseif GestInfo.dwID == GID_PAN
;      ;Code for panning goes here
;      .ifBitSet GestInfo.dwFlags, GF_BEGIN
;        movsx eax, GestInfo.ptsLocation.x
;        movsx ecx, GestInfo.ptsLocation.y
;        mov [xsi].GesturePanPos.x, eax
;        mov [xsi].GesturePanPos.y, ecx
;
;      .else
;        movsx ecx, GestInfo.ptsLocation.x
;        mov eax, ecx
;        sub eax, [xsi].GesturePanPos.x
;        mov [xsi].GesturePanPos.x, ecx
;        mov bHasChanged, FALSE
;
;        .ifBitSet [xsi].dFlags, TVIF_SHOW_SB_HORZ
;          mov bHasChanged, TRUE
;          .if SDWORD ptr eax > [xsi].Origin.x
;            mov [xsi].Origin.x, 0
;          .else
;            mov edx, [xsi].ClientRect.right
;            sub edx, [xsi].Padding.left
;            sub edx, [xsi].Padding.right                ;edx = drawable width on the client window
;
;            mov ecx, [xsi].DrawExtent.x
;            sub ecx, [xsi].Origin.x
;            add ecx, eax                                ;ecx = new visible height
;
;            .if SDWORD ptr ecx < edx
;              mov eax, [xsi].DrawExtent.x
;              sub eax, edx
;              mov [xsi].Origin.x, eax
;            .else
;              sub [xsi].Origin.x, eax
;            .endif
;          .endif
;          invoke SetScrollPos, [xsi].hWnd, SB_HORZ, [xsi].Origin.x, TRUE
;        .endif
;
;        movsx ecx, GestInfo.ptsLocation.y
;        mov eax, ecx
;        sub eax, [xsi].GesturePanPos.y                  ;eax = delta pos y
;        mov [xsi].GesturePanPos.y, ecx
;
;        .ifBitSet [xsi].dFlags, TVIF_SHOW_SB_VERT
;          .if SDWORD ptr eax > [xsi].Origin.y
;          mov bHasChanged, TRUE
;            mov [xsi].Origin.y, 0
;          .else
;            mov edx, [xsi].ClientRect.bottom
;            sub edx, [xsi].Padding.top
;            sub edx, [xsi].Padding.bottom               ;edx = drawable height on the client window
;
;            mov ecx, [xsi].DrawExtent.y
;            sub ecx, [xsi].Origin.y
;            add ecx, eax                                ;ecx = new visible height
;
;            .if SDWORD ptr ecx < edx
;              mov eax, [xsi].DrawExtent.y
;              sub eax, edx
;              mov [xsi].Origin.y, eax
;            .else
;              sub [xsi].Origin.y, eax
;            .endif
;          .endif
;          invoke SetScrollPos, [xsi].hWnd, SB_VERT, [xsi].Origin.y, TRUE
;        .endif
;
;        .if bHasChanged
;          invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW
;        .endif
;      .endif
;      invoke DefWindowProc, [xsi].hWnd, WM_GESTURE, wParam, lParam
;      ret
;
;      mov bHandled, TRUE

      invoke CloseGestureInfoHandle, lParam             ;Close the gesture handle
    .endif
  .endif

  .if bHandled
    xor eax, eax
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_GESTURE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartWnd.OnMouseMove, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdValue:SDWORD, dDoZoom:DWORD, dDoPan:DWORD, MouseClientPos:POINT
  local xCursor:XWORD, ToolInfo:TOOLINFO
  local cBuffer[1024]:CHR

  ;DbgText "ChartWnd.OnMouseMove"
  SetObject xsi
  ACall xsi.OnMouseMove, wParam, lParam

  ;Eliminate sprious WM_MOUSEMOVE messages
  ;https://devblogs.microsoft.com/oldnewthing/20031001-00/?p=42343
  PntS2Pnt MouseClientPos, lParam
  mov eax, MouseClientPos.x
  mov ecx, MouseClientPos.y
  ExitMethod .if eax == [xsi].LastCursorPos.x && ecx == [xsi].LastCursorPos.y

  mov dDoPan, FALSE
  mov dDoZoom, FALSE
  .ifBitClr wParam, MK_CONTROL
    .ifBitSet [xsi].dFlags, CHT_WND_PANABLE
      mov dDoPan, TRUE
    .endif
  .else
    .ifBitSet [xsi].dFlags, CHT_WND_ZOOMABLE
      mov dDoZoom, TRUE
    .endif
  .endif

  .if dDoPan != FALSE || dDoZoom != FALSE
    .if [xsi].sbButtonDownOn == CHT_ID_SCALEX
      BitClr [xsi].ScaleX.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)

      mov xax, lParam
      cwde
      mov ecx, [xsi].LastCursorPos.x
      mov [xsi].LastCursorPos.x, eax
      sub eax, ecx
      mov sdValue, eax

      fld [xsi].ScaleX.fScaleFactor
      fidivr SDWORD ptr sdValue
      fld [xsi].ScaleX.fScaleMax
      fsub st(0), st(1)
      fst [xsi].ScaleX.fScaleMax                        ;Use it until the next Calc
      fstp [xsi].ScaleX.fSetupMax
      fld [xsi].ScaleX.fScaleMin
      .if dDoZoom != FALSE
        fadd st(0), st(1)
      .else
        fsub st(0), st(1)
      .endif
      fst [xsi].ScaleX.fScaleMin                        ;Use it until the next Calc
      fstp [xsi].ScaleX.fSetupMin
      fUnload 1                                           ;Unload FPU stack
      OCall xsi.Refresh

    .elseif [xsi].sbButtonDownOn == CHT_ID_SCALEY1
      BitClr [xsi].ScaleY1.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)

      mov xax, lParam
      shr eax, 16
      cwde
      mov ecx, [xsi].LastCursorPos.y
      mov [xsi].LastCursorPos.y, eax
      sub ecx, eax
      mov sdValue, ecx

      fld [xsi].ScaleY1.fScaleFactor
      fidivr SDWORD ptr sdValue
      fld [xsi].ScaleY1.fScaleMax
      fsub st(0), st(1)
      fst [xsi].ScaleY1.fScaleMax                       ;Use it until the next Calc
      fstp [xsi].ScaleY1.fSetupMax
      fld [xsi].ScaleY1.fScaleMin
      .if dDoZoom != FALSE
        fadd st(0), st(1)
      .else
        fsub st(0), st(1)
      .endif
      fst [xsi].ScaleY1.fScaleMin                       ;Use it until the next Calc
      fstp [xsi].ScaleY1.fSetupMin
      fUnload 1                                         ;Unload FPU stack
      OCall xsi.Refresh

    .elseif [xsi].sbButtonDownOn == CHT_ID_SCALEY2
      BitClr [xsi].ScaleY2.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)

      mov xax, lParam
      shr eax, 16
      cwde
      mov ecx, [xsi].LastCursorPos.y
      mov [xsi].LastCursorPos.y, eax
      sub ecx, eax
      mov sdValue, ecx

      fld [xsi].ScaleY2.fScaleFactor
      fidivr SDWORD ptr sdValue
      fld [xsi].ScaleY2.fScaleMax
      fsub st(0), st(1)
      fst [xsi].ScaleY2.fScaleMax                       ;Use it until the next Calc
      fstp [xsi].ScaleY2.fSetupMax
      fld [xsi].ScaleY2.fScaleMin
      .if dDoZoom != FALSE
        fadd st(0), st(1)
      .else
        fsub st(0), st(1)
      .endif
      fst [xsi].ScaleY2.fScaleMin                       ;Use it until the next Calc
      fstp [xsi].ScaleY2.fSetupMin
      fUnload 1                                         ;Unload FPU stack
      OCall xsi.Refresh

    .elseif [xsi].sbButtonDownOn == CHT_ID_PLOT
      BitClr [xsi].ScaleX.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
      mov xax, lParam
      cwde
      mov ecx, [xsi].LastCursorPos.x
      mov [xsi].LastCursorPos.x, eax
      sub eax, ecx
      mov sdValue, eax

      fld [xsi].ScaleX.fScaleFactor
      fidivr SDWORD ptr sdValue
      fld [xsi].ScaleX.fScaleMax
      fsub st(0), st(1)
      fst [xsi].ScaleX.fScaleMax                        ;Use it until the next Calc
      fstp [xsi].ScaleX.fSetupMax
      fld [xsi].ScaleX.fScaleMin
      .if dDoZoom != FALSE
        fadd st(0), st(1)
      .else
        fsub st(0), st(1)
      .endif
      fst [xsi].ScaleX.fScaleMin                        ;Use it until the next Calc
      fstp [xsi].ScaleX.fSetupMin
      fUnload 1                                         ;Unload FPU stack

      mov xax, lParam
      shr eax, 16
      cwde
      mov ecx, [xsi].LastCursorPos.y
      mov [xsi].LastCursorPos.y, eax
      sub ecx, eax
      mov sdValue, ecx
      .ifBitSet wParam, MK_LBUTTON
        BitClr [xsi].ScaleY1.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
        fld [xsi].ScaleY1.fScaleFactor
        fidivr SDWORD ptr sdValue
        fld [xsi].ScaleY1.fScaleMax
        fsub st(0), st(1)
        fst [xsi].ScaleY1.fScaleMax                     ;Use it until the next Calc
        fstp [xsi].ScaleY1.fSetupMax
        fld [xsi].ScaleY1.fScaleMin
        .if dDoZoom != FALSE
          fadd st(0), st(1)
        .else
          fsub st(0), st(1)
        .endif
        fst [xsi].ScaleY1.fScaleMin                     ;Use it until the next Calc
        fstp [xsi].ScaleY1.fSetupMin
        fUnload 1                                       ;Unload FPU stack
      .endif

      .ifBitSet wParam, MK_RBUTTON
        BitClr [xsi].ScaleY2.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
        fld [xsi].ScaleY2.fScaleFactor
        fidivr SDWORD ptr sdValue
        fld [xsi].ScaleY2.fScaleMax
        fsub st(0), st(1)
        fst [xsi].ScaleY2.fScaleMax                     ;Use it until the next Calc
        fstp [xsi].ScaleY2.fSetupMax
        fld [xsi].ScaleY2.fScaleMin
        .if dDoZoom != FALSE
          fadd st(0), st(1)
        .else
          fsub st(0), st(1)
        .endif
        fst [xsi].ScaleY2.fScaleMin                     ;Use it until the next Calc
        fstp [xsi].ScaleY2.fSetupMin
        fUnload 1                                       ;Unload FPU stack
      .endif

      OCall xsi.Refresh
    .endif
  .endif

  mov xCursor, IDC_ARROW                                ;Set default cursor
  mov ebx, -1
  .ifBitSet [xsi].dFlags, CHT_WND_DATA_TOOLTIPS_SHOW
    .if [xsi].sbButtonDownOn == CHT_ID_NONE             ;Nothing clicked on
      invoke PtInRect, addr [xsi].PlotRect, MouseClientPos
      .if eax != FALSE
        mov ebx, [xsi].InfoAreas.dCount                 ;Search in reverse order than the series were drawn
        dec ebx
        .while !SIGN?
          mov xdi, $OCall([xsi].InfoAreas::DataCollection.ItemAt, ebx)
          invoke PtInRect, addr [xdi].ChartInfoArea.Rect, MouseClientPos
          .break .if eax != FALSE
          dec ebx
        .endw

        .ifBitClr [xsi].dFlags, CHT_WND_TOOLTIP_ACTIVE
          .if ebx != -1
            OCall [xdi].ChartInfoArea.pSeries::ChartSeries.GetToolTipText, addr cBuffer, [xdi].ChartInfoArea.dDataIndex
            .if CHR ptr cBuffer[0] != 0
              m2m [xsi].pPrvInfoAreaSeries, [xdi].ChartInfoArea.pSeries, xax
              mov ToolInfo.cbSize, sizeof(ToolInfo)
              lea xax, cBuffer
              m2m ToolInfo.lpszText, xax
              mrm ToolInfo.hwnd, [xsi].hWnd, xcx
              mov ToolInfo.uId, xcx
              invoke SendMessage, [xsi].hToolTip, TTM_ACTIVATE, TRUE, 0
              invoke SendMessage, [xsi].hToolTip, TTM_UPDATETIPTEXT, 0, addr ToolInfo
              BitSet [xsi].dFlags, CHT_WND_TOOLTIP_ACTIVE
            .endif
            jmp @F
          .endif
          invoke SendMessage, [xsi].hToolTip, TTM_ACTIVATE, FALSE, 0
          BitClr [xsi].dFlags, CHT_WND_TOOLTIP_ACTIVE
          m2z [xsi].pPrvInfoAreaSeries
        .else
          mov xax, [xsi].pPrvInfoAreaSeries
          .if ebx == -1 || xax != [xdi].ChartInfoArea.pSeries
            invoke SendMessage, [xsi].hToolTip, TTM_ACTIVATE, FALSE, 0
            BitClr [xsi].dFlags, CHT_WND_TOOLTIP_ACTIVE
            m2z [xsi].pPrvInfoAreaSeries
          .endif
        .endif
      .endif
    .endif
  .endif

  .if ebx != -1
    .ifBitClr [xsi].dFlags, CHT_WND_TOOLTIP_SHOW
      mov xCursor, IDC_HELP
    .endif
  .elseIfBitSet [xsi].dFlags, CHT_WND_PANABLE
    .if [xsi].sbButtonDownOn == CHT_ID_SCALEX
      mov xCursor, IDC_SIZEWE                           ;Moving horz direction
    .elseif [xsi].sbButtonDownOn == CHT_ID_SCALEY1 || [xsi].sbButtonDownOn == CHT_ID_SCALEY2
      mov xCursor, IDC_SIZENS                           ;Moving vert direction
    .elseif [xsi].sbButtonDownOn == CHT_ID_PLOT
      mov xCursor, IDC_SIZEALL                          ;Moving all directions
    .endif
  .endif
@@:
  invoke SetCursor, $invoke(LoadCursor, 0, xCursor)

  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnMouseHWheel
; Purpose:    Event procedure for WM_MOUSEHWHEEL message (tilt wheel, horizontal touchpad swipe).
;             Pans the X scale.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ChartWnd.OnMouseHWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  local sdValue:SDWORD

  SetObject xsi
  .ifBitClr wParam, MK_CONTROL
    .ifBitSet [xsi].dFlags, CHT_WND_PANABLE
      mov xax, wParam
      sar eax, 16 + 3
      neg eax                                             ;Positive delta = scroll right
      mov sdValue, eax
      ChtDpiScale sdValue, xsi                            ;15 px per notch at 96 DPI
      mov sdValue, eax
      OCall xsi.ScaleShift, addr [xsi].ScaleX, sdValue, FALSE
      OCall xsi.Refresh
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ChartWnd.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  local sdValue:SDWORD, dDoZoom:DWORD, dDoPan:DWORD

  ;DbgText "ChartWnd.OnMouseWheel"
  SetObject xsi
  mov dDoPan, FALSE
  mov dDoZoom, FALSE
  .ifBitClr wParam, MK_CONTROL
    .ifBitSet [xsi].dFlags, CHT_WND_PANABLE
      mov dDoPan, TRUE
    .endif
  .else
    .ifBitSet [xsi].dFlags, CHT_WND_ZOOMABLE
      mov dDoZoom, TRUE
    .endif
  .endif

  .if dDoPan != FALSE || dDoZoom != FALSE
    mov xax, wParam
    sar eax, 16 + 3
    mov sdValue, eax
    ChtDpiScale sdValue, xsi                              ;15 px per notch at 96 DPI
    mov sdValue, eax
    mov xax, wParam
    .ifBitSet ax, MK_SHIFT                                ;SHIFT: act on the X scale only
      OCall xsi.ScaleShift, addr [xsi].ScaleX, sdValue, dDoZoom
    .else
      ;Zoom (CTRL + wheel, also sent by a touchpad pinch) acts on X and Y; pan acts on Y
      .if dDoZoom != FALSE
        OCall xsi.ScaleShift, addr [xsi].ScaleX, sdValue, TRUE
      .endif
      OCall xsi.ScaleShift, addr [xsi].ScaleY1, sdValue, dDoZoom
      OCall xsi.ScaleShift, addr [xsi].ScaleY2, sdValue, dDoZoom
    .endif
    OCall xsi.Refresh
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.ScaleShift
; Purpose:    Pan or zoom a scale by a distance given in pixels.
; Arguments:  Arg1: -> CHT_SCALE_DATA.
;             Arg2: Distance in pixels.
;             Arg3: FALSE = pan (both ends move the same way), TRUE = zoom (ends move inwards).
; Return:     Nothing.
; Note:       The new limits are used at once and kept as setup limits until the next Calc.

Method ChartWnd.ScaleShift,, pScale:PCHT_SCALE_DATA, sdDistance:SDWORD, dZoom:DWORD
  mov xcx, pScale
  BitClr [xcx].CHT_SCALE_DATA.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
  fld [xcx].CHT_SCALE_DATA.fScaleFactor
  fidivr sdDistance                                     ;st(0) = distance in scale units
  fld [xcx].CHT_SCALE_DATA.fScaleMax
  fsub st(0), st(1)
  fst [xcx].CHT_SCALE_DATA.fScaleMax
  fstp [xcx].CHT_SCALE_DATA.fSetupMax
  fld [xcx].CHT_SCALE_DATA.fScaleMin
  .if dZoom != FALSE
    fadd st(0), st(1)
  .else
    fsub st(0), st(1)
  .endif
  fst [xcx].CHT_SCALE_DATA.fScaleMin
  fstp [xcx].CHT_SCALE_DATA.fSetupMin
  fUnload 1                                             ;Unload FPU stack
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ChartWnd.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
;  DbgText "ChartWnd.OnNotify"
  SetObject xsi
  mov xax, lParam
  mov xdx, [xsi].hToolTip
  .if [xax].NMHDR.hwndFrom == xdx
    .if [xax].NMHDR.code == TTN_SHOW
      BitSet [xsi].dFlags, CHT_WND_TOOLTIP_SHOW
    .elseif [xax].NMHDR.code == TTN_POP
      BitClr [xsi].dFlags, CHT_WND_TOOLTIP_SHOW
    .endif
    xor eax, eax
  .else
    invoke GetParent, [xsi].hWnd
    invoke SendMessage, xax, WM_NOTIFY, wParam, lParam  ;Forward the msg to the parent wnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ChartWnd.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, ClientRect:RECT

;  DbgText "ChartWnd.OnPaint"
  SetObject xsi
  OCall xsi.DpiUpdate                                   ;Not all processes get WM_DPICHANGED_xxx
  invoke BeginPaint, [xsi].hWnd, addr PS
  invoke GetClientRect, [xsi].hWnd, addr ClientRect
  OCall xsi.Show, PS.hdc, addr ClientRect
  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Refresh
; Purpose:    Refresh the plot object.
; Arguments:  None.
; Return:     Nothing.

Method ChartWnd.Refresh, uses xsi
  ;DbgText "ChartWnd.Refresh"
  SetObject xsi
  ;Invalidate instead of drawing at once. Windows sends WM_PAINT only when no other input is
  ;pending, so a burst of mouse moves produces a single redraw with the latest scale values.
  .if [xsi].hWnd != 0
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Show
; Purpose:    Draw the ChartWnd object.
; Arguments:  Arg1: DC handle.
;             Arg2: -> RECT structure that indicates where to draw.
; Return:     Nothing.

CheckScaleSetupValues macro Scale
  fld Scale.fSetupMin
  fcomp cFloatMin
  fGetFlags
  .if ZERO?                                             ;fSetupMin = cFloatMin
    s2s Scale.fSetupMin, Scale.fDataMin, xax, xcx
  .endif

  fld Scale.fSetupMax
  fcomp cFloatMax
  fGetFlags
  .if ZERO?                                             ;fSetupMax = cFloatMax
    s2s Scale.fSetupMax, Scale.fDataMax, xax, xcx
  .endif
endm

GetScaleMinMax macro Index, MinIndex, MaxIndex
  mov pSeries, xax
  mov eax, [xax].$Obj(ChartSeries).&MaxIndex
  .if eax != -1
    inc edi                                             ;Set flag
    OCall pSeries::ChartSeries.ItemAt, Index, eax
    fld CHT_FLOAT ptr [xax]                             ;Xmax| Min | Max
    fcomi st(0), st(2)                                  ;Compare with maximum
    .if !CARRY?                                         ;st(0) > st(1)
      fst st(2)                                         ;Xmax| Min |Xmax
    .endif
    fUnload 1                                           ;Min | Max
  .endif

  mov xcx, pSeries
  mov eax, [xcx].$Obj(ChartSeries).&MinIndex
  .if eax != -1
    inc edi                                             ;Set flag
    OCall pSeries::ChartSeries.ItemAt, Index, eax
    fld CHT_FLOAT ptr [xax]                             ;Xmin| Min | Max
    fcomi st(0), st(1)                                  ;Compare with minimum
    .if CARRY?                                          ;st(0) < st(1)
      fst st(1)                                         ;Xmin|Xmin| Max
    .endif
    fUnload 1                                           ;Min | Max
  .endif
endm

Method ChartWnd.Show, uses xbx xdi xsi, hDC:HDC, pRect:PRECT
  local hPrevBmp:HBITMAP, pSeries:$ObjPtr(ChartSeries)

;  DbgText "ChartWnd.Show"
  SetObject xsi

  ;Reset Tooltip
  invoke SendMessage, [xsi].hToolTip, TTM_ACTIVATE, FALSE, 0
  BitClr [xsi].dFlags, CHT_WND_TOOLTIP_ACTIVE

  ;Do some initialization if the chart is shown for the first time
  .ifBitClr [xsi].dFlags, CHT_WND_SHOWN_FIRST_TIME

    ;Scan all series
    .ColForEach [xsi].Data, ebx
      OCall xax::ChartSeries.Scan, [xax].$Obj(ChartSeries).dDataFrom, \
                                   [xax].$Obj(ChartSeries).dDataCount
    .ColNext

    ;Set fDataMin and fDataMax values for the ScaleX
    fld cFloatMin                                         ;Min
    fld cFloatMax                                         ;Min | Max
    xor edi, edi                                          ;Reset flag
    .ColForEach [xsi].Data, ebx
      GetScaleMinMax 0, dDataMinXIndex, dDataMaxXIndex    ;Modifies edi
    .ColNext
    .if edi != 0                                          ;Check if something has changed
      fstp CHT_FLOAT ptr [xsi].ScaleX.fDataMin
      fstp CHT_FLOAT ptr [xsi].ScaleX.fDataMax
    .else
      fUnload 2
    .endif

    ;Set fDataMin and fDataMax values for the ScaleY1
    fld cFloatMin                                         ;Min
    fld cFloatMax                                         ;Min | Max
    xor edi, edi                                          ;Reset flag
    .ColForEach [xsi].Data, ebx
      .ifBitClr [xax].$Obj(ChartSeries).dFlags, CHT_SERIES_USE_Y2
        GetScaleMinMax 1, dDataMinYIndex, dDataMaxYIndex  ;Modifies edi
      .endif
    .ColNext
    .if edi != 0                                          ;Check if something has changed
      fstp CHT_FLOAT ptr [xsi].ScaleY1.fDataMin
      fstp CHT_FLOAT ptr [xsi].ScaleY1.fDataMax
    .else
      fUnload 2
    .endif

    ;Set fDataMin and fDataMax values for the ScaleY2
    fld cFloatMin                                         ;Min
    fld cFloatMax                                         ;Min | Max
    xor edi, edi                                          ;Reset flag
    .ColForEach [xsi].Data, ebx
      .ifBitSet [xax].$Obj(ChartSeries).dFlags, CHT_SERIES_USE_Y2
        GetScaleMinMax 1, dDataMinYIndex, dDataMaxYIndex  ;Modifies edi
      .endif
    .ColNext
    .if edi != 0                                          ;Check if something has changed
      fstp CHT_FLOAT ptr [xsi].ScaleY2.fDataMin
      fstp CHT_FLOAT ptr [xsi].ScaleY2.fDataMax
    .else
      fUnload 2
    .endif

    ;Sanity check fSetupMin and fSetupMax values
    CheckScaleSetupValues [xsi].ScaleX
    CheckScaleSetupValues [xsi].ScaleY1
    CheckScaleSetupValues [xsi].ScaleY2

    ;Store fInit values
    s2s [xsi].ScaleX.fInitMin, [xsi].ScaleX.fSetupMin, xax, xcx
    s2s [xsi].ScaleX.fInitMax, [xsi].ScaleX.fSetupMax, xax, xcx
    s2s [xsi].ScaleY1.fInitMin, [xsi].ScaleY1.fSetupMin, xax, xcx
    s2s [xsi].ScaleY1.fInitMax, [xsi].ScaleY1.fSetupMax, xax, xcx
    s2s [xsi].ScaleY2.fInitMin, [xsi].ScaleY2.fSetupMin, xax, xcx
    s2s [xsi].ScaleY2.fInitMax, [xsi].ScaleY2.fSetupMax, xax, xcx

    BitSet [xsi].dFlags, CHT_WND_SHOWN_FIRST_TIME
  .endif

  ;Draw on a memory DC to avoid flicker
  mov xdi, $invoke(CreateCompatibleDC, hDC)             ;Create Mem DC
  mov xbx, pRect
  invoke CreateCompatibleBitmap, hDC, [xbx].RECT.right, [xbx].RECT.bottom
  mov hPrevBmp, $invoke(SelectObject, xdi, xax)

  ;Check if we need an Y1 scale
  .ifBitSet [xsi].dFlags, CHT_WND_FORCE_Y1
    BitSet [xsi].dFlags, CHT_WND_SHOW_Y1
  .else
    BitClr [xsi].dFlags, CHT_WND_SHOW_Y1
    .ColForEach [xsi].Data, ebx
      ;Check if a series did not use Y2 => use Y1
      .ifBitClr [xax].$Obj(ChartSeries).dFlags, CHT_SERIES_USE_Y2
        BitSet [xsi].dFlags, CHT_WND_SHOW_Y1
        .break
      .endif
    .ColNext
  .endif

  ;Check if we need an Y2 scale
  .ifBitSet [xsi].dFlags, CHT_WND_FORCE_Y2
    BitSet [xsi].dFlags, CHT_WND_SHOW_Y2
  .else
    BitClr [xsi].dFlags, CHT_WND_SHOW_Y2
    .ColForEach [xsi].Data, ebx
      .ifBitSet [xax].$Obj(ChartSeries).dFlags, CHT_SERIES_USE_Y2
        BitSet [xsi].dFlags, CHT_WND_SHOW_Y2
        .break
      .endif
    .ColNext
  .endif

  ;Draw frame, scales, etc.
  OCall xsi.Calc, xdi, pRect

  OCall xsi.DrawFrame, xdi
  OCall xsi.DrawGrid, xdi
  OCall xsi.DrawScaleX, xdi
  .ifBitSet [xsi].dFlags, CHT_WND_SHOW_Y1
    OCall xsi.DrawScaleY1, xdi
  .endif
  .ifBitSet [xsi].dFlags, CHT_WND_SHOW_Y2
    OCall xsi.DrawScaleY2, xdi
  .endif

  ;Start GDI+ the first time antialiasing is requested. Series check dGdipStarted.
  .ifBitSet [xsi].dFlags, CHT_WND_ANTIALIAS
    .if [xsi].dGdipStarted == FALSE
      invoke ChtGdipAcquire
      mov [xsi].dGdipStarted, eax
    .endif
  .endif

  ;Draw all series
  OCall [xsi].InfoAreas::DataCollection.DisposeAll      ;Dispose all previous ChartInfoAreas
  mov eax, [xsi].PlotRect.right
  mov ecx, [xsi].PlotRect.bottom
  .if (SDWORD ptr eax > [xsi].PlotRect.left) && (SDWORD ptr ecx > [xsi].PlotRect.top)
    .ColForEach [xsi].Data, ebx
      OCall xax::ChartSeries.Draw, xdi                  ;Polymorphic call
    .ColNext
  .endif

  ;Copy the drawn chart on memory DC to window DC
  mov xbx, pRect
  invoke BitBlt, hDC, [xbx].RECT.left, [xbx].RECT.top, [xbx].RECT.right, [xbx].RECT.bottom, \
                 xdi, [xbx].RECT.left, [xbx].RECT.top, SRCCOPY

  invoke DeleteObject, $invoke(SelectObject, xdi, hPrevBmp)   ;Release hMemBmp
  invoke DeleteDC, xdi                                        ;Release memory DC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.ShowSetupDlg
; Purpose:    Displays the chart setup dialog.
; Arguments:  Arg1: Dialog popup X position on screen.
;             Arg2: Dialog popup Y position on screen.
;             Arg3: ID of the selected chart element.
; Return:     Nothing.

ifdef INCLUDE_CHART_SETUP_DIALOG
Method ChartWnd.ShowSetupDlg, uses xsi, sdPosX:SDWORD, sdPosY:SDWORD, sdSelElementID:SDWORD
  local SetupDlg:$Obj(ChartSetup)

  ;DbgText "ChartWnd.ShowSetupDlg"
  SetObject xsi
  New SetupDlg::ChartSetup
  OCall SetupDlg::ChartSetup.Init, xsi, [xsi].hWnd, sdSelElementID
  OCall SetupDlg::ChartSetup.ShowAt, sdPosX, sdPosY
  OCall SetupDlg::ChartSetup.Done
MethodEnd
endif
; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Store
; Purpose:    Store buffer data to a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

;String pointers can not be serialized as binary data. They are stored as strings after the struct.
StoreScaleData macro Scale
  OCall pStream::Stream.BinWrite, addr Scale, sizeof(CHT_SCALE_DATA)
  OCall pStream::Stream.StrWrite, Scale.pDescription
  OCall pStream::Stream.StrWrite, Scale.pUnit
endm

Method ChartWnd.Store, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream
  OCall pStream::Stream.BinWrite32, [xsi].dFlags
  StoreScaleData [xsi].ScaleX
  StoreScaleData [xsi].ScaleY1
  StoreScaleData [xsi].ScaleY2
  OCall pStream::Stream.BinWrite, addr [xsi].Colors,   sizeof(CHT_COLOR_CONFIG)
  OCall pStream::Stream.BinWrite, addr [xsi].ViewRect, sizeof(RECT)
  OCall pStream::Stream.BinWrite, addr [xsi].Padding,  sizeof(RECT)
  OCall pStream::Stream.BinWrite, addr [xsi].DrawRect, sizeof(RECT)
  OCall pStream::Stream.BinWrite, addr [xsi].PlotRect, sizeof(RECT)
  OCall pStream::Stream.BinWrite, addr [xsi].TextMetricHorz,  sizeof(TEXTMETRIC)
  OCall pStream::Stream.BinWrite, addr [xsi].TextMetricVert,  sizeof(TEXTMETRIC)
  OCall pStream::Stream.BinWrite8, [xsi].sbButtonDownOn
  OCall pStream::Stream.BinWrite, addr [xsi].LastCursorPos,   sizeof(POINT)
  OCall pStream::Stream.BinWrite32, [xsi].dGestureZoomFirst
  OCall pStream::Stream.BinWrite32, [xsi].dGestureZoomLast
  OCall [xsi].Data::Collection.Store, pStream
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.Startup
; Purpose:    Register the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method ChartWnd.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, CS_DBLCLKS or CS_HREDRAW or CS_VREDRAW
  m2m WC.lpfnWndProc, $MethodAddr(ChartWnd.WndProc), xdx
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xdx
  m2z WC.hbrBackground
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szChart, xdx
  mov WC.hIcon, 0
  mov WC.hCursor, 0
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartWnd.WindowProc
; Purpose:    Dispatching of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the msg ID.
;             Window HANDLE is passed in pSelf (hidden parameter).

Method ChartWnd.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  ;DbgMessage uMsg,, "ChartWnd.WndProc"
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    .if [xax].CREATESTRUCT.lpCreateParams == NULL
      ;If lpCreateParams is 0, then it is a resource call => Create new object instance
      mov xsi, $New(ChartWnd)
      ;ChartWnd.Init is bypassed on this path => initialize the embedded collections here
      OCall [xsi].$Obj(ChartWnd).Data::Collection.Init, xsi, 10, 10, COL_MAX_CAPACITY
      OCall [xsi].$Obj(ChartWnd).InfoAreas::DataCollection.Init, xsi, 100, 100, COL_MAX_CAPACITY
      invoke GetParent, pSelf
      .if xax != 0
        invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0 ;Get instance POINTER of the parent object
      .endif
      ACall xsi::ChartWnd.Init, xax, pSelf              ;Window.Init
      BitSet [xsi].$Obj(ChartWnd).dFlags, CHT_WND_SELF_INST
    .else
      ;Code call
      mov xsi, [xax].CREATESTRUCT.lpCreateParams
      m2m [xsi].$Obj(ChartWnd).hWnd, pSelf, xax
      BitClr [xsi].$Obj(ChartWnd).dFlags, CHT_WND_SELF_INST
    .endif
    invoke SetWindowLongPtr, pSelf, GWLP_USERDATA, xsi  ;Store the instance pointer
    OCall xsi::ChartWnd.Dispatch, pSelf, uMsg, wParam, lParam
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA       ;if GWLP_USERDATA wasn't set,
    .if xax == NULL                                     ;GetWindowLongPtr returns NULL
      invoke DefWindowProc, pSelf, uMsg, wParam, lParam
    .else
      mov xsi, xax
      OCall xsi::ChartWnd.Dispatch, pSelf, uMsg, wParam, lParam
      .if uMsg == WM_NCDESTROY
        .ifBitSet [xsi].$Obj(ChartWnd).dFlags, CHT_WND_SELF_INST
          Destroy xsi
        .endif
      .endif
    .endif
  .endif
MethodEnd
