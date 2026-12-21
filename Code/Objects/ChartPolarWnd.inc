; ==================================================================================================
; Title:      ChartPolarWnd.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of ChartPolarWnd objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - DPI awareness: padding, grid and border pens, the minimal ring distance and the
;                 rotation dead zone are pixels at 96 DPI, scaled to ChartWnd.dDpi.
; ==================================================================================================


.const
r8ChtPolarDegToRad    REAL8     0.017453292519943295    ;Pi/180
r8ChtPolarRadToDeg    REAL8     57.295779513082321      ;180/Pi
r8ChtPolarTwoPi       REAL8     6.2831853071795865
r8ChtPolarFullTurn    REAL8     360.0
r8ChtPolarTickEps     REAL8     0.001                   ;Tolerance at the scale ends in major steps
fChtPolarZoomIn       REAL4     0.9
fChtPolarZoomOut      REAL4     1.1111111
fChtPolarWheelTurn    REAL4     5.0                     ;Degrees per wheel notch
fChtPolarHalf         REAL4     0.5
fChtPolarMinRing      REAL4     4.0                     ;Minimal distance between major rings in pixels
fChtPolarTen          REAL4     10.0
r8ChtPolarDecEps      REAL8     1.0e-5                  ;Relative tolerance to count decimal digits
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtPolarMap
; Purpose:    Convert a data point into device coordinates.
; Arguments:  Arg1: -> ChartPolarWnd.
;             Arg2: -> CHT_POINTF receiving the result.
;             st(0): Data angle, st(1): data radius. Both are removed from the FPU stack.
; Return:     Nothing.

ChtPolarMap proc uses xbx pPolarWnd:POINTER, pPoint:POINTER
  mov xbx, pPolarWnd
  assume xbx:$ObjPtr(ChartPolarWnd)
  fmul [xbx].r8AngleMul
  fadd [xbx].r8AngleOfs                                 ;Phi | Value
  fxch
  fsub [xbx].ScaleY1.fScaleMin                          ;Delta | Phi
  fldz
  fcomi st(0), st(1)
  .if !CARRY?                                           ;Delta <= 0 => center
    fxch
  .endif
  fUnload
  fmul [xbx].ScaleY1.fScaleFactor
  ChtDecClampSt0                                        ;Rho | Phi
  fxch
  fsincos                                               ;Cos | Sin | Rho
  mov xcx, pPoint
  fmul st(0), st(2)
  fiadd [xbx].Center.x
  fstp [xcx].CHT_POINTF.x                               ;Sin | Rho
  fmulp st(1), st(0)
  fisubr [xbx].Center.y
  fstp [xcx].CHT_POINTF.y
  assume xbx:NOTHING
  ret
ChtPolarMap endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtPolarLoadDir
; Purpose:    Load the screen direction of an angle division.
; Arguments:  Arg1: -> ChartPolarWnd.
;             Arg2: Division index.
;             Arg3: Number of divisions per turn.
; Return:     st(0) = Cos, st(1) = Sin.

ChtPolarLoadDir proc uses xbx pPolarWnd:POINTER, dIndex:DWORD, dCount:DWORD
  mov xbx, pPolarWnd
  assume xbx:$ObjPtr(ChartPolarWnd)
  fild dIndex
  fidiv dCount
  fmul r8ChtPolarTwoPi
  .ifBitSet [xbx].dPolarFlags, CHT_POLAR_CLOCKWISE
    fchs
  .endif
  fadd [xbx].r8AngleOfs
  fsincos
  assume xbx:NOTHING
  ret
ChtPolarLoadDir endp

; --------------------------------------------------------------------------------------------------
; Procedures: ChtCanvasInit, ChtCanvasDone, ChtCanvasPen, ChtCanvasPenFree, ChtCanvasRing,
;             ChtCanvasLine
; Purpose:    Draw rings and lines with GDI or, if it was started, antialiased with GDI+.

ChtCanvasInit proc uses xbx pCanvas:PCHT_POLAR_CANVAS, hDC:HDC, dUseGdip:DWORD
  mov xbx, pCanvas
  m2m [xbx].CHT_POLAR_CANVAS.hOutDC, hDC, xax
  m2z [xbx].CHT_POLAR_CANVAS.pGraphics
  .if dUseGdip != FALSE
    invoke GdipCreateFromHDC, hDC, addr [xbx].CHT_POLAR_CANVAS.pGraphics
    .if eax == CHT_GDIP_OK
      invoke GdipSetSmoothingMode, [xbx].CHT_POLAR_CANVAS.pGraphics, CHT_GDIP_SMOOTHING_AA8X8
      .if eax != CHT_GDIP_OK
        invoke GdipSetSmoothingMode, [xbx].CHT_POLAR_CANVAS.pGraphics, CHT_GDIP_SMOOTHING_AA
      .endif
    .else
      m2z [xbx].CHT_POLAR_CANVAS.pGraphics
    .endif
  .endif
  ret
ChtCanvasInit endp

ChtCanvasDone proc uses xbx pCanvas:PCHT_POLAR_CANVAS
  mov xbx, pCanvas
  .if [xbx].CHT_POLAR_CANVAS.pGraphics != NULL
    invoke GdipDeleteGraphics, [xbx].CHT_POLAR_CANVAS.pGraphics
  .endif
  ret
ChtCanvasDone endp

ChtCanvasPen proc uses xbx pCanvas:PCHT_POLAR_CANVAS, dPenColor:DWORD, dPenStyle:DWORD, dPenWidth:DWORD
  local fPenWidth:REAL4, dArgb:DWORD

  mov xbx, pCanvas
  .if dPenWidth == 0
    inc dPenWidth
  .endif
  .if [xbx].CHT_POLAR_CANVAS.pGraphics != NULL
    fild dPenWidth
    fstp fPenWidth
    mov eax, dPenColor
    bswap eax
    shr eax, 8
    or eax, 0FF000000h
    mov dArgb, eax
    m2z [xbx].CHT_POLAR_CANVAS.pGpPen
    invoke GdipCreatePen1, dArgb, fPenWidth, CHT_GDIP_UNIT_PIXEL, addr [xbx].CHT_POLAR_CANVAS.pGpPen
    .if (eax == CHT_GDIP_OK) && (dPenStyle != PS_SOLID)
      invoke GdipSetPenDashStyle, [xbx].CHT_POLAR_CANVAS.pGpPen, dPenStyle
    .endif
  .else
    mov [xbx].CHT_POLAR_CANVAS.hPen, $invoke(CreatePen, dPenStyle, dPenWidth, dPenColor)
    mov [xbx].CHT_POLAR_CANVAS.hPrevPen, $invoke(SelectObject, [xbx].CHT_POLAR_CANVAS.hOutDC, xax)
    invoke GetStockObject, NULL_BRUSH
    mov [xbx].CHT_POLAR_CANVAS.hPrevBrush, $invoke(SelectObject, [xbx].CHT_POLAR_CANVAS.hOutDC, xax)
  .endif
  ret
ChtCanvasPen endp

ChtCanvasPenFree proc uses xbx pCanvas:PCHT_POLAR_CANVAS
  mov xbx, pCanvas
  .if [xbx].CHT_POLAR_CANVAS.pGraphics != NULL
    .if [xbx].CHT_POLAR_CANVAS.pGpPen != NULL
      invoke GdipDeletePen, [xbx].CHT_POLAR_CANVAS.pGpPen
    .endif
  .else
    invoke SelectObject, [xbx].CHT_POLAR_CANVAS.hOutDC, [xbx].CHT_POLAR_CANVAS.hPrevBrush
    invoke SelectObject, [xbx].CHT_POLAR_CANVAS.hOutDC, [xbx].CHT_POLAR_CANVAS.hPrevPen
    invoke DeleteObject, [xbx].CHT_POLAR_CANVAS.hPen
  .endif
  ret
ChtCanvasPenFree endp

ChtCanvasRing proc uses xbx pCanvas:PCHT_POLAR_CANVAS, sdCenterX:SDWORD, sdCenterY:SDWORD, sdRingRadius:SDWORD
  local Box:RECT, sdDiameter:SDWORD

  mov xbx, pCanvas
  mov ecx, sdRingRadius
  mov eax, sdCenterX
  sub eax, ecx
  mov Box.left, eax
  mov eax, sdCenterY
  sub eax, ecx
  mov Box.top, eax
  shl ecx, 1
  mov sdDiameter, ecx
  .if [xbx].CHT_POLAR_CANVAS.pGraphics != NULL
    invoke GdipDrawEllipseI, [xbx].CHT_POLAR_CANVAS.pGraphics, [xbx].CHT_POLAR_CANVAS.pGpPen, \
                             Box.left, Box.top, sdDiameter, sdDiameter
  .else
    mov eax, sdDiameter
    inc eax                                             ;Right and bottom edges are excluded
    mov ecx, eax
    add eax, Box.left
    add ecx, Box.top
    mov Box.right, eax
    mov Box.bottom, ecx
    invoke Ellipse, [xbx].CHT_POLAR_CANVAS.hOutDC, Box.left, Box.top, Box.right, Box.bottom
  .endif
  ret
ChtCanvasRing endp

ChtCanvasLine proc uses xbx pCanvas:PCHT_POLAR_CANVAS, sdX0:SDWORD, sdY0:SDWORD, sdX1:SDWORD, sdY1:SDWORD
  mov xbx, pCanvas
  .if [xbx].CHT_POLAR_CANVAS.pGraphics != NULL
    invoke GdipDrawLineI, [xbx].CHT_POLAR_CANVAS.pGraphics, [xbx].CHT_POLAR_CANVAS.pGpPen, \
                          sdX0, sdY0, sdX1, sdY1
  .else
    invoke MoveToEx, [xbx].CHT_POLAR_CANVAS.hOutDC, sdX0, sdY0, NULL
    invoke LineTo, [xbx].CHT_POLAR_CANVAS.hOutDC, sdX1, sdY1
  .endif
  ret
ChtCanvasLine endp



; ==================================================================================================
;    ChartPolarWnd implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.Calc
; Purpose:    Compute the plot circle and the angle and radius divisions.
; Arguments:  Arg1: Output device context.
;             Arg2: -> Output rect.
; Return:     Nothing.

Method ChartPolarWnd.Calc, uses xbx xdi xsi, hDC:HDC, pOutRect:PRECT
  local hPrevFont:HFONT, TextExtent:POINT, cBuffer[8]:CHR, dTitleHeight:DWORD, sdArc:SDWORD
  local sdHalfW:SDWORD, sdHalfH:SDWORD, dPass:DWORD

  SetObject xsi
  ;Titles, scale ranges, DrawRect and text metrics are the same as for flat charts
  ACall xsi.Calc, hDC, pOutRect

  ;Data angle => screen angle
  fld [xsi].fAngleZero
  fadd [xsi].fRotation
  fmul r8ChtPolarDegToRad
  fstp [xsi].r8AngleOfs
  .ifBitSet [xsi].dPolarFlags, CHT_POLAR_RADIANS
    fld1
  .else
    fld r8ChtPolarDegToRad
  .endif
  .ifBitSet [xsi].dPolarFlags, CHT_POLAR_CLOCKWISE
    fchs
  .endif
  fstp [xsi].r8AngleMul

  ;Space for the angle labels and the title line
  m2z TextExtent.x
  m2z TextExtent.y
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFontHorz)
  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_LABEL
    lea xdi, cBuffer
    mov CHR ptr [xdi + 0*sizeof(CHR)], "0"
    mov CHR ptr [xdi + 1*sizeof(CHR)], "0"
    mov CHR ptr [xdi + 2*sizeof(CHR)], "0"
    mov CHR ptr [xdi + 3*sizeof(CHR)], 176              ;Degree sign
    mov CHR ptr [xdi + 4*sizeof(CHR)], 0
    invoke GetTextExtentPoint32, hDC, xdi, 4, addr TextExtent
    mov eax, [xsi].ScaleX.dLabelSep
    add TextExtent.x, eax
    add TextExtent.y, eax
  .endif
  m2z dTitleHeight
  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_TITLE
    .if [xsi].ScaleX.pTitle != NULL
      m2m dTitleHeight, [xsi].TextMetricHorz.tmHeight, eax
    .endif
  .endif
  .ifBitSet [xsi].ScaleY1.dFlags, CHT_SCALE_SHOW_TITLE
    .if [xsi].ScaleY1.pTitle != NULL
      m2m dTitleHeight, [xsi].TextMetricHorz.tmHeight, eax
    .endif
  .endif

  ;Center and radius
  mov eax, [xsi].DrawRect.right
  sub eax, [xsi].DrawRect.left
  sar eax, 1
  mov sdHalfW, eax
  add eax, [xsi].DrawRect.left
  mov [xsi].Center.x, eax
  mov ebx, sdHalfW
  sub ebx, TextExtent.x

  ;ChartWnd.Calc enlarges DrawRect.bottom if the window is too small => use ViewRect
  mov eax, [xsi].ViewRect.bottom
  sub eax, [xsi].DpiPadding.bottom
  mov [xsi].DrawRect.bottom, eax
  sub eax, [xsi].DrawRect.top
  sub eax, dTitleHeight
  sar eax, 1
  mov sdHalfH, eax
  add eax, [xsi].DrawRect.top
  mov [xsi].Center.y, eax
  mov ecx, sdHalfH
  sub ecx, TextExtent.y

  .if SDWORD ptr ebx > ecx
    mov ebx, ecx
  .endif
  .if SDWORD ptr ebx < 0
    xor ebx, ebx
  .endif
  mov [xsi].sdRadius, ebx

  mov eax, [xsi].Center.x
  mov ecx, eax
  sub eax, ebx
  add ecx, ebx
  mov [xsi].PlotRect.left, eax
  mov [xsi].PlotRect.right, ecx
  mov eax, [xsi].Center.y
  mov ecx, eax
  sub eax, ebx
  add ecx, ebx
  mov [xsi].PlotRect.top, eax
  mov [xsi].PlotRect.bottom, ecx

  ;Radius divisions. In auto mode, round the range to whole major steps.
  .ifBitSet [xsi].ScaleY1.dFlags, CHT_SCALE_AUTO_MIN
    fldz
    fld [xsi].ScaleY1.fScaleMin
    fcomip st(0), st(1)
    .if !CARRY?                                         ;fScaleMin >= 0
      fst [xsi].ScaleY1.fScaleMin
    .endif
    fUnload
  .endif
  mov dPass, 3                                          ;A wider range may need a bigger step
  .while dPass != 0
    OCall xsi.CalcScaleDivs, addr [xsi].ScaleY1, hDC, [xsi].sdRadius
    .ifBitSet [xsi].ScaleY1.dFlags, CHT_SCALE_AUTO_MAX
      fld [xsi].ScaleY1.fScaleMax
      fdiv [xsi].ScaleY1.fDivMjrStp
      fsub r8ChtPolarTickEps
      fRndUp
      fmul [xsi].ScaleY1.fDivMjrStp
      fstp [xsi].ScaleY1.fScaleMax
    .endif
    .ifBitSet [xsi].ScaleY1.dFlags, CHT_SCALE_AUTO_MIN
      fld [xsi].ScaleY1.fScaleMin
      fdiv [xsi].ScaleY1.fDivMjrStp
      fadd r8ChtPolarTickEps
      fRndDn
      fmul [xsi].ScaleY1.fDivMjrStp
      fstp [xsi].ScaleY1.fScaleMin
    .endif
    dec dPass
  .endw
  OCall xsi.CalcScaleDivs, addr [xsi].ScaleY1, hDC, [xsi].sdRadius
  fld [xsi].ScaleY1.fScaleMax
  fsub [xsi].ScaleY1.fScaleMin
  fidivr [xsi].sdRadius
  fstp [xsi].ScaleY1.fScaleFactor

  ;Angle divisions
  fild [xsi].sdRadius
  fmul r8ChtPolarTwoPi
  fistp sdArc                                           ;Circumference
  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_AUTO_MJR_DIV
    mov ecx, TextExtent.x
    add ecx, [xsi].TextMetricHorz.tmHeight
    mov ebx, 12                                         ;30 degrees
    imul eax, ecx, 12
    .if SDWORD ptr eax > sdArc
      mov ebx, 8                                        ;45 degrees
      imul eax, ecx, 8
      .if SDWORD ptr eax > sdArc
        mov ebx, 4                                      ;90 degrees
      .endif
    .endif
  .else
    mov ebx, [xsi].ScaleX.dSetupMjrDiv
    .if ebx == 0
      inc ebx
    .elseif ebx > CHT_POLAR_MAX_SECTORS
      mov ebx, CHT_POLAR_MAX_SECTORS
    .endif
  .endif
  mov [xsi].dSectors, ebx
  mov [xsi].ScaleX.dDataMjrDiv, ebx

  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_AUTO_MNR_DIV
    mov eax, [xsi].TextMetricHorz.tmHeight
    imul eax, ebx
    imul eax, eax, 3
    mov ebx, 1
    .if SDWORD ptr eax <= sdArc
      mov ebx, 3                                        ;30 => 10, 45 => 15, 90 => 30 degrees
    .endif
  .else
    mov ebx, [xsi].ScaleX.dSetupMnrDiv
    .if ebx == 0
      inc ebx
    .elseif ebx > CHT_POLAR_MAX_MNR
      mov ebx, CHT_POLAR_MAX_MNR
    .endif
  .endif
  mov [xsi].dSectorDivs, ebx
  mov [xsi].ScaleX.dDataMnrDiv, ebx

  invoke SelectObject, hDC, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.CalcScaleDivs
; Purpose:    Calculate the divisions of a scale. fRingStep fixes the distance between major rings.
; Arguments:  Arg1: -> Scale data.
;             Arg2: Output device context.
;             Arg3: Scale length in pixels.
; Return:     Nothing.
; Note:       If the rings would be too close, the automatic step is used.

Method ChartPolarWnd.CalcScaleDivs, uses xbx xsi, pScaleData:PCHT_SCALE_DATA, hDC:HDC, sdPixels:SDWORD
  local r8Dist:REAL8, dMnrDist:DWORD, sdMnrDist:SDWORD

  SetObject xsi
  mov xbx, pScaleData
  assume xbx:PCHT_SCALE_DATA

  fldz
  fld [xsi].fRingStep
  fcomip st(0), st(1)
  fstp st(0)                                            ;Does not change the CPU flags
  seta al
  movzx eax, al                                         ;eax = TRUE if fRingStep > 0
  .if [xbx].dID != CHT_ID_SCALEY1
    xor eax, eax
  .endif
  .ifBitSet [xbx].dFlags, CHT_SCALE_AUTO_MJR_DIV
    xor eax, eax
  .endif
  .if eax == FALSE
    ACall xsi.CalcScaleDivs, xbx, hDC, sdPixels
    ExitMethod
  .endif

  BitSet [xbx].dFlags, CHT_SCALE_AUTO_MJR_DIV
  ACall xsi.CalcScaleDivs, xbx, hDC, sdPixels
  BitClr [xbx].dFlags, CHT_SCALE_AUTO_MJR_DIV

  .if sdPixels < 1
    mov sdPixels, 1
  .endif
  fld [xsi].fRingStep
  fimul sdPixels
  fld [xbx].fScaleMax
  fsub [xbx].fScaleMin
  fabs
  fdivp st(1), st(0)
  fst r8Dist                                            ;Distance between rings in pixels
  fld fChtPolarMinRing
  fimul [xsi].dDpi
  fidiv cChtDpiDefault                                  ;Minimal distance at the current DPI
  fcomip st(0), st(1)
  fstp st(0)                                            ;Does not change the CPU flags
  .if CARRY?                                            ;Minimum < Distance
    fld [xsi].fRingStep
    fst [xbx].fDivMjrStp
    fld [xbx].fScaleMax
    fsub [xbx].fScaleMin
    fabs
    fdiv st(0), st(1)
    fistp [xbx].dDataMjrDiv                             ;Step

    ;Number of decimal digits needed to write the step
    m2z [xbx].dDecimals
    .while [xbx].dDecimals < 7
      fld st(0)
      frndint
      fsub st(0), st(1)
      fabs                                              ;|Round(x) - x| | x
      fld st(1)
      fmul r8ChtPolarDecEps
      fcomip st(0), st(1)
      fstp st(0)                                        ;Does not change the CPU flags
      .break .if !CARRY?                                ;Tolerance >= Difference
      fmul fChtPolarTen
      inc [xbx].dDecimals
    .endw
    fUnload

    .ifBitSet [xbx].dFlags, CHT_SCALE_AUTO_MNR_DIV
      mov eax, [xsi].TextMetricHorz.tmHeight
      imul eax, eax, 5
      shr eax, 3                                        ;Same minimal distance as in ChartWnd
      .if eax < 2
        mov eax, 2
      .endif
      mov dMnrDist, eax
      fld r8Dist
      fistp sdMnrDist
      mov ecx, sdMnrDist
      mov [xbx].dDivMnrCount, 1
      imul eax, dMnrDist, 5
      .if eax <= ecx
        mov [xbx].dDivMnrCount, 5
      .else
        mov eax, dMnrDist
        shl eax, 1
        .if eax <= ecx
          mov [xbx].dDivMnrCount, 2
        .endif
      .endif
      m2m [xbx].dDataMnrDiv, [xbx].dDivMnrCount, eax
    .endif

    ;First major ring
    fld [xbx].fDivMjrStp
    fld [xbx].fScaleMin
    fdiv st(0), st(1)
    fsub r8ChtPolarTickEps
    fRndUp
    fmulp st(1), st(0)
    fstp [xbx].fDivMjrFst
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.DrawFrame
; Purpose:    Fill the background and the plot circle. The border is drawn by DrawGrid.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartPolarWnd.DrawFrame, uses xbx xdi xsi, hDC:HDC
  local Canvas:CHT_POLAR_CANVAS, pGpBrush:POINTER, dArgb:DWORD, sdDiameter:SDWORD
  local hPrevPen:HPEN, hPrevBrush:HBRUSH, hBackBrush:HBRUSH

  SetObject xsi
  ;ChartWnd.Show starts GDI+ after drawing the grid, but here it is already needed
  .ifBitSet [xsi].dFlags, CHT_WND_ANTIALIAS
    .if [xsi].dGdipStarted == FALSE
      invoke ChtGdipAcquire
      mov [xsi].dGdipStarted, eax
    .endif
  .endif

  mov eax, $RGB(255,255,255)
  mov ebx, eax
  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov eax, [xsi].Colors.Background
    mov ebx, [xsi].Colors.PlotArea
  .endif
  mov hBackBrush, $invoke(CreateSolidBrush, eax)
  invoke FillRect, hDC, addr [xsi].ViewRect, hBackBrush
  invoke DeleteObject, hBackBrush

  xor edi, edi
  .ifBitSet [xsi].dFlags, CHT_WND_ANTIALIAS
    mov edi, [xsi].dGdipStarted
  .endif
  invoke ChtCanvasInit, addr Canvas, hDC, edi
  .if Canvas.pGraphics != NULL
    bswap ebx
    shr ebx, 8
    or ebx, 0FF000000h
    mov dArgb, ebx
    mov eax, [xsi].sdRadius
    shl eax, 1
    mov sdDiameter, eax
    invoke GdipCreateSolidFill, dArgb, addr pGpBrush
    .if eax == CHT_GDIP_OK
      invoke GdipFillEllipseI, Canvas.pGraphics, pGpBrush, [xsi].PlotRect.left, [xsi].PlotRect.top, \
                               sdDiameter, sdDiameter
      invoke GdipDeleteBrush, pGpBrush
    .endif
  .else
    invoke CreateSolidBrush, ebx
    mov hPrevBrush, $invoke(SelectObject, hDC, xax)
    invoke GetStockObject, NULL_PEN
    mov hPrevPen, $invoke(SelectObject, hDC, xax)
    mov ebx, [xsi].PlotRect.right
    mov edi, [xsi].PlotRect.bottom
    inc ebx
    inc edi
    invoke Ellipse, hDC, [xsi].PlotRect.left, [xsi].PlotRect.top, ebx, edi
    invoke SelectObject, hDC, hPrevPen
    invoke DeleteObject, $invoke(SelectObject, hDC, hPrevBrush)
  .endif
  invoke ChtCanvasDone, addr Canvas
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.DrawGrid
; Purpose:    Draw rings (ScaleY1), spokes (ScaleX) and the plot border. All minor lines are drawn
;             first, so that they never cross over a major line.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.

Method ChartPolarWnd.DrawGrid, uses xbx xdi xsi, hDC:HDC
  local Canvas:CHT_POLAR_CANVAS, Ticks:CHT_TICKS, ZeroRect:RECT, dMajor:DWORD, dPrevBkMode:DWORD
  local dGridFlag:DWORD, dPenColor:DWORD, dPenStyle:DWORD, dPenWidth:DWORD
  local dIndex:DWORD, dCount:DWORD, dIsMajor:DWORD, sdInner:SDWORD, sdRing:SDWORD
  local PntA:POINT, PntB:POINT

  SetObject xsi
  ExitMethod .if [xsi].sdRadius == 0

  xor edi, edi
  .ifBitSet [xsi].dFlags, CHT_WND_ANTIALIAS
    mov edi, [xsi].dGdipStarted
  .endif
  invoke ChtCanvasInit, addr Canvas, hDC, edi
  mov dPrevBkMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  m2z ZeroRect.left
  m2z ZeroRect.top
  m2z ZeroRect.right
  m2z ZeroRect.bottom

  mov dMajor, FALSE
  .while TRUE
    lea xdi, [xsi].ScaleY1
    mov ebx, 1                                          ;Rings first, then spokes
    .while TRUE
      assume xdi:PCHT_SCALE_DATA
      .if dMajor == FALSE
        mov dGridFlag, CHT_SCALE_SHOW_MNR_GRID
        mov eax, [xsi].Colors.MnrGrid
        mov ecx, [xdi].dGridMnrLineStyle
        mov edx, [xdi].dGridMnrLineSize
      .else
        mov dGridFlag, CHT_SCALE_SHOW_MJR_GRID
        mov eax, [xsi].Colors.MjrGrid
        mov ecx, [xdi].dGridMjrLineStyle
        mov edx, [xdi].dGridMjrLineSize
      .endif
      mov dPenColor, eax
      mov dPenStyle, ecx
      mov dPenWidth, edx
      .ifBitClr [xsi].dFlags, CHT_WND_COLOR
        mov dPenColor, $RGB(000,000,000)
        .if dPenStyle == PS_SOLID
          mov dPenStyle, PS_DOT
          .if dMajor != FALSE
            mov dPenStyle, PS_DASH
          .endif
        .endif
      .endif

      mov eax, [xdi].dFlags
      and eax, dGridFlag
      .if eax != 0
        ChtDpiScale dPenWidth, xsi                      ;Line size is given at 96 DPI
        mov dPenWidth, eax
        invoke ChtCanvasPen, addr Canvas, dPenColor, dPenStyle, dPenWidth
        .if ebx != 0
          invoke ChtTicksInit, addr Ticks, xdi
          .while TRUE
            invoke ChtTicksNext, addr Ticks, xdi, addr ZeroRect
            .break .if eax == FALSE
            mov eax, Ticks.dIsMajor
            .if eax == dMajor
              mov eax, Ticks.sdPosition
              neg eax                                   ;Ring radius
              mov sdRing, eax
              .if (SDWORD ptr eax > 0) && (SDWORD ptr eax < [xsi].sdRadius)
                invoke ChtCanvasRing, addr Canvas, [xsi].Center.x, [xsi].Center.y, sdRing
              .endif
            .endif
          .endw
        .else
          ;Minor spokes start at the first major ring to keep the center readable
          m2z sdInner
          .if dMajor == FALSE
            fld [xsi].ScaleY1.fDivMjrStp
            fmul [xsi].ScaleY1.fScaleFactor
            fistp sdInner
            mov eax, sdInner
            .if SDWORD ptr eax > [xsi].sdRadius
              m2z sdInner
            .endif
          .endif
          mov eax, [xsi].dSectors
          imul eax, [xsi].dSectorDivs
          mov dCount, eax
          m2z dIndex
          .while TRUE
            mov eax, dIndex
            .break .if eax >= dCount
            xor edx, edx
            div [xsi].dSectorDivs
            mov dIsMajor, FALSE
            .if edx == 0
              mov dIsMajor, TRUE
            .endif
            mov eax, dIsMajor
            .if eax == dMajor
              invoke ChtPolarLoadDir, xsi, dIndex, dCount   ;Cos | Sin
              fild sdInner
              fmul st(0), st(1)
              fiadd [xsi].Center.x
              fistp PntA.x
              fimul [xsi].sdRadius
              fiadd [xsi].Center.x
              fistp PntB.x                              ;Sin
              fild sdInner
              fmul st(0), st(1)
              fisubr [xsi].Center.y
              fistp PntA.y
              fimul [xsi].sdRadius
              fisubr [xsi].Center.y
              fistp PntB.y
              invoke ChtCanvasLine, addr Canvas, PntA.x, PntA.y, PntB.x, PntB.y
            .endif
            inc dIndex
          .endw
        .endif
        invoke ChtCanvasPenFree, addr Canvas
      .endif
      assume xdi:NOTHING

      .break .if ebx == 0
      lea xdi, [xsi].ScaleX
      xor ebx, ebx
    .endw

    .break .if dMajor != FALSE
    mov dMajor, TRUE
  .endw

  ;Plot border
  mov eax, $RGB(000,000,000)
  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov eax, [xsi].Colors.PlotBorder
  .endif
  mov dPenColor, eax
  ChtDpiScale 1, xsi
  mov dPenWidth, eax
  invoke ChtCanvasPen, addr Canvas, dPenColor, PS_SOLID, dPenWidth
  invoke ChtCanvasRing, addr Canvas, [xsi].Center.x, [xsi].Center.y, [xsi].sdRadius
  invoke ChtCanvasPenFree, addr Canvas

  invoke SetBkMode, hDC, dPrevBkMode
  invoke ChtCanvasDone, addr Canvas
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.DrawScaleX
; Purpose:    Draw the angle labels around the plot and the angle title at the bottom left.
; Arguments:  Arg1: Output device context.
; Return:     Nothing.
; Note:       Labels are always shown in degrees.

Method ChartPolarWnd.DrawScaleX, uses xbx xdi xsi, hDC:HDC
  local dPrevBkMode:DWORD, hPrevFont:HFONT, dPrevAlign:DWORD, PrevColor:COLORREF
  local cBuffer[64]:CHR, dChars:DWORD, dDecimals:DWORD, TextExtent:POINT, PntText:POINT

  SetObject xsi
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFontHorz)
  mov dPrevAlign, $32($invoke(SetTextAlign, hDC, TA_TOP or TA_CENTER))
  mov dPrevBkMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  mov ebx, $RGB(000,000,000)
  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov ebx, [xsi].Colors.Scales
  .endif
  mov PrevColor, $32($invoke(SetTextColor, hDC, ebx))

  .if [xsi].sdRadius != 0
    .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_LABEL
      ;One decimal digit if the sectors are not whole degrees
      m2z dDecimals
      mov eax, 360
      xor edx, edx
      div [xsi].dSectors
      .if edx != 0
        inc dDecimals
      .endif

      lea xdi, cBuffer
      xor ebx, ebx
      .while ebx < [xsi].dSectors
        mov dChars, ebx
        fild dChars
        fmul r8ChtPolarFullTurn
        fidiv [xsi].dSectors
        invoke St0ToStr, xdi, 0, dDecimals, f_NOR
        fUnload
        invoke StrLength, xdi
        mov CHR ptr [xdi + xax*sizeof(CHR)], 176        ;Degree sign
        mov CHR ptr [xdi + xax*sizeof(CHR) + sizeof(CHR)], 0
        inc eax
        mov dChars, eax
        invoke GetTextExtentPoint32, hDC, xdi, dChars, addr TextExtent

        ;Distance = Radius + Sep + |Cos|*W/2 + |Sin|*H/2 => the label box never touches the circle
        invoke ChtPolarLoadDir, xsi, ebx, [xsi].dSectors    ;Cos | Sin
        fld st(0)
        fabs
        fimul TextExtent.x                              ;|Cos|*W | Cos | Sin
        fld st(2)
        fabs
        fimul TextExtent.y
        faddp st(1), st(0)
        fmul fChtPolarHalf
        fiadd [xsi].sdRadius
        fiadd [xsi].ScaleX.dLabelSep                    ;Dist | Cos | Sin
        fmul st(2), st(0)
        fmulp st(1), st(0)                              ;Dx | Dy
        fiadd [xsi].Center.x
        fistp PntText.x
        fisubr [xsi].Center.y
        fistp PntText.y
        mov eax, TextExtent.y
        shr eax, 1
        sub PntText.y, eax
        invoke TextOut, hDC, PntText.x, PntText.y, xdi, dChars
        inc ebx
      .endw
    .endif
  .endif

  .ifBitSet [xsi].ScaleX.dFlags, CHT_SCALE_SHOW_TITLE
    .if [xsi].ScaleX.pTitle != NULL
      mov dChars, $32($invoke(StrLength, [xsi].ScaleX.pTitle))
      invoke SetTextAlign, hDC, TA_BOTTOM or TA_LEFT
      invoke TextOut, hDC, [xsi].DrawRect.left, [xsi].DrawRect.bottom, [xsi].ScaleX.pTitle, dChars
    .endif
  .endif

  invoke SelectObject, hDC, hPrevFont
  invoke SetTextAlign, hDC, dPrevAlign
  invoke SetTextColor, hDC, PrevColor
  invoke SetBkMode, hDC, dPrevBkMode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.DrawScaleY
; Purpose:    Draw the radius labels inside of their rings, in the middle of the first sector, and the
;             radius title at the bottom right.
; Arguments:  Arg1: Output device context.
;             Arg2: -> Scale data.
; Return:     Nothing.

Method ChartPolarWnd.DrawScaleY, uses xbx xdi xsi, hDC:HDC, pScaleData:PCHT_SCALE_DATA
  local dPrevBkMode:DWORD, hPrevFont:HFONT, dPrevAlign:DWORD, PrevColor:COLORREF
  local cBuffer[256]:CHR, dChars:DWORD, dHalfSectors:DWORD, TextExtent:POINT, PntText:POINT
  local Ticks:CHT_TICKS, ZeroRect:RECT, sdRing:SDWORD, sdDist:SDWORD

  SetObject xsi
  mov xdi, pScaleData
  assume xdi:PCHT_SCALE_DATA
  .if [xdi].dID != CHT_ID_SCALEY1                       ;There is only one radius scale
    ExitMethod
  .endif

  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFontHorz)
  mov dPrevAlign, $32($invoke(SetTextAlign, hDC, TA_TOP or TA_CENTER))
  mov dPrevBkMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  mov ebx, $RGB(000,000,000)
  .ifBitSet [xsi].dFlags, CHT_WND_COLOR
    mov ebx, [xsi].Colors.Scales
  .endif
  mov PrevColor, $32($invoke(SetTextColor, hDC, ebx))

  .if [xsi].sdRadius != 0
    .ifBitSet [xdi].dFlags, CHT_SCALE_SHOW_LABEL
      m2z ZeroRect.left
      m2z ZeroRect.top
      m2z ZeroRect.right
      m2z ZeroRect.bottom
      mov eax, [xsi].dSectors
      shl eax, 1
      mov dHalfSectors, eax

      invoke ChtTicksInit, addr Ticks, xdi
      .while TRUE
        invoke ChtTicksNext, addr Ticks, xdi, addr ZeroRect
        .break .if eax == FALSE
        .continue .if Ticks.dIsMajor == FALSE
        mov eax, Ticks.sdPosition
        neg eax
        mov sdRing, eax

        fld Ticks.r8Value
        invoke St0ToStr, addr cBuffer, 0, [xdi].dDecimals, f_NOR
        fUnload
        mov dChars, $32($invoke(StrLength, addr cBuffer))
        invoke GetTextExtentPoint32, hDC, addr cBuffer, dChars, addr TextExtent

        ;Distance = Ring - |Cos|*W/2 - |Sin|*H/2 => the label box stays inside of the ring
        invoke ChtPolarLoadDir, xsi, 1, dHalfSectors        ;Cos | Sin
        fld st(0)
        fabs
        fimul TextExtent.x
        fld st(2)
        fabs
        fimul TextExtent.y
        faddp st(1), st(0)
        fmul fChtPolarHalf
        fisubr sdRing                                   ;Dist | Cos | Sin
        fist sdDist
        fmul st(2), st(0)
        fmulp st(1), st(0)
        fiadd [xsi].Center.x
        fistp PntText.x
        fisubr [xsi].Center.y
        fistp PntText.y
        mov eax, TextExtent.y
        shr eax, 1
        sub PntText.y, eax
        .if sdDist > 0
          invoke TextOut, hDC, PntText.x, PntText.y, addr cBuffer, dChars
        .endif
      .endw
    .endif
  .endif

  .ifBitSet [xdi].dFlags, CHT_SCALE_SHOW_TITLE
    .if [xdi].pTitle != NULL
      mov dChars, $32($invoke(StrLength, [xdi].pTitle))
      invoke SetTextAlign, hDC, TA_BOTTOM or TA_RIGHT
      invoke TextOut, hDC, [xsi].DrawRect.right, [xsi].DrawRect.bottom, [xdi].pTitle, dChars
    .endif
  .endif
  assume xdi:NOTHING

  invoke SelectObject, hDC, hPrevFont
  invoke SetTextAlign, hDC, dPrevAlign
  invoke SetTextColor, hDC, PrevColor
  invoke SetBkMode, hDC, dPrevBkMode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.Init
; Purpose:    Initialize the ChartPolarWnd object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent Window handle.
;             Arg3: -> Window initialization Data.
; Return:     Nothing.

Method ChartPolarWnd.Init, uses xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_CHART
  SetObject xsi
  BitClr [xsi].ScaleY2.dFlags, CHT_SCALE_SHOW_TAB       ;Not used
  ACall xsi.Init, pOwner, hParent, pDefStruc
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.Load
; Purpose:    Load buffer data from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> Deserialization info.
; Return:     Nothing.

Method ChartPolarWnd.Load, uses xbx xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  mov [xsi].dPolarFlags, $32($OCall(pStream::Stream.BinRead32))
  OCall pStream::Stream.BinRead, addr [xsi].fAngleZero, sizeof(REAL4)
  OCall pStream::Stream.BinRead, addr [xsi].fRotation, sizeof(REAL4)
  OCall pStream::Stream.BinRead, addr [xsi].fRingStep, sizeof(REAL4)
  .ColForEach [xsi].Data, ebx                           ;Array does not store the owner
    lea xcx, [xsi].Data
    mov [xax].$Obj(ChartSeries).pOwner, xcx
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.OnButtonDblClk
; Purpose:    Event procedure for WM_LBUTTONDBLCLK and WM_RBUTTONDBLCLK messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarWnd.OnButtonDblClk, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitSet wParam, MK_CONTROL
    .ifBitSet [xsi].dFlags, CHT_WND_CTRL_DBLCLK
      BitSet [xsi].ScaleY1.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
      m2z [xsi].fRotation
      OCall xsi.Refresh
    .endif
    xor eax, eax
  .else
    ACall xsi.OnButtonDblClk, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.OnButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN and WM_RBUTTONDOWN messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarWnd.OnButtonDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  PntS2Regs lParam
  mov [xsi].LastCursorPos.x, eax
  mov [xsi].LastCursorPos.y, ecx
  sub eax, [xsi].Center.x
  sub ecx, [xsi].Center.y
  imul eax, eax
  imul ecx, ecx
  add eax, ecx
  mov ecx, [xsi].sdRadius
  imul ecx, ecx
  .if eax <= ecx
    mov [xsi].sbButtonDownOn, CHT_ID_PLOT
  .else
    mov [xsi].sbButtonDownOn, CHT_ID_SCALEX             ;Outside of the circle => angle scale
    mov eax, [xsi].DrawRect.bottom
    sub eax, [xsi].TextMetricHorz.tmHeight
    mov ecx, [xsi].Center.x
    .if (SDWORD ptr eax <= [xsi].LastCursorPos.y) && (SDWORD ptr ecx < [xsi].LastCursorPos.x)
      mov [xsi].sbButtonDownOn, CHT_ID_SCALEY1          ;Radius title at the bottom right
    .endif
  .endif
  invoke SetCapture, [xsi].hWnd
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.OnGesture
; Purpose:    Event procedure for WM_GESTURE message. The zoom gesture scales the radius.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarWnd.OnGesture, uses xsi, wParam:WPARAM, lParam:LPARAM
  local GestInfo:GESTUREINFO, dDistance:DWORD, fFactor:REAL4

  SetObject xsi
  invoke MemZero, addr GestInfo, sizeof GestInfo
  mov GestInfo.cbSize, sizeof GestInfo
  invoke GetGestureInfo, lParam, addr GestInfo
  .if (eax != FALSE) && (GestInfo.dwID == GID_ZOOM)
    .ifBitSet [xsi].dFlags, CHT_WND_ZOOMABLE
      mov eax, DWORD ptr GestInfo.ullArguments          ;Distance between both fingers
      mov dDistance, eax
      .ifBitClr GestInfo.dwFlags, GF_BEGIN
        .if (eax != 0) && (eax != [xsi].dGestureZoomLast) && ([xsi].dGestureZoomLast != 0)
          fild [xsi].dGestureZoomLast
          fidiv dDistance
          fstp fFactor
          OCall xsi.ZoomRadius, fFactor
        .endif
      .endif
      m2m [xsi].dGestureZoomLast, dDistance, eax
    .endif
    invoke CloseGestureInfoHandle, lParam
    xor eax, eax
  .else
    ACall xsi.OnGesture, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message. Rotate the plot or zoom the radius.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarWnd.OnMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local PntOld:POINT, PntNew:POINT, sdDist:SDWORD, fFactor:REAL4

  SetObject xsi
  .if [xsi].sbButtonDownOn == CHT_ID_NONE
    ACall xsi.OnMouseMove, wParam, lParam               ;Tooltips
  .else
    PntS2Pnt PntNew, lParam
    mov eax, PntNew.x
    mov ecx, PntNew.y
    .if (eax != [xsi].LastCursorPos.x) || (ecx != [xsi].LastCursorPos.y)
      ;Positions relative to the center
      mov edx, [xsi].LastCursorPos.x
      mov ebx, [xsi].LastCursorPos.y
      mov [xsi].LastCursorPos.x, eax
      mov [xsi].LastCursorPos.y, ecx
      sub eax, [xsi].Center.x
      sub ecx, [xsi].Center.y
      sub edx, [xsi].Center.x
      sub ebx, [xsi].Center.y
      mov PntNew.x, eax
      mov PntNew.y, ecx
      mov PntOld.x, edx
      mov PntOld.y, ebx

      fild PntOld.x
      fimul PntOld.x
      fild PntOld.y
      fimul PntOld.y
      faddp st(1), st(0)
      fsqrt                                             ;Old distance
      fist sdDist
      mov ebx, sdDist
      fild PntNew.x
      fimul PntNew.x
      fild PntNew.y
      fimul PntNew.y
      faddp st(1), st(0)
      fsqrt                                             ;New distance | Old distance
      fist sdDist
      fdivp st(1), st(0)                                ;Old/New
      fstp fFactor
      ChtDpiScale 4, xsi                                ;Dead zone of 4 px at 96 DPI
      .if (SDWORD ptr ebx > eax) && (sdDist > eax)      ;Too close to the center => undefined
        .ifBitSet wParam, MK_CONTROL
          .ifBitSet [xsi].dFlags, CHT_WND_ZOOMABLE
            OCall xsi.ZoomRadius, fFactor
          .endif
        .else
          .ifBitSet [xsi].dFlags, CHT_WND_PANABLE
            ;Counterclockwise angle between both positions = atan2(Cross, Dot), y grows downwards
            fild PntNew.x
            fimul PntOld.y
            fild PntNew.y
            fimul PntOld.x
            fsubp st(1), st(0)                          ;Cross
            fild PntNew.x
            fimul PntOld.x
            fild PntNew.y
            fimul PntOld.y
            faddp st(1), st(0)                          ;Dot | Cross
            fpatan
            fmul r8ChtPolarRadToDeg
            fadd [xsi].fRotation
            fstp [xsi].fRotation
            OCall xsi.Refresh
          .endif
        .endif
      .endif
    .endif
    invoke SetCursor, $invoke(LoadCursor, 0, IDC_SIZEALL)
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.OnMouseHWheel
; Purpose:    Event procedure for WM_MOUSEHWHEEL message. A polar chart has no X pan, so the
;             inherited ChartWnd handler is not used.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     DefWindowProc result.

Method ChartPolarWnd.OnMouseHWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke DefWindowProc, [xsi].hWnd, 020Eh, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ChartPolarWnd.OnMouseWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  mov ebx, eax
  sar ebx, 16                                           ;Wheel delta
  .if ebx != 0
    .ifBitSet wParam, MK_CONTROL
      .ifBitSet [xsi].dFlags, CHT_WND_ZOOMABLE
        .if SDWORD ptr ebx > 0
          OCall xsi.ZoomRadius, fChtPolarZoomIn
        .else
          OCall xsi.ZoomRadius, fChtPolarZoomOut
        .endif
      .endif
    .else
      .ifBitSet [xsi].dFlags, CHT_WND_PANABLE
        fld fChtPolarWheelTurn
        .if SDWORD ptr ebx < 0
          fchs
        .endif
        fadd [xsi].fRotation
        fstp [xsi].fRotation
        OCall xsi.Refresh
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.Show
; Purpose:    Show the chart.
; Arguments:  Arg1: Output device context.
;             Arg2: -> Output rect.
; Return:     Nothing.
; Note:       CHT_SERIES_DEFAULT_FLAGS attaches a series to Y2, but there is only one radius scale.

Method ChartPolarWnd.Show, uses xbx xsi, hDC:HDC, pRect:PRECT
  SetObject xsi
  .ColForEach [xsi].Data, ebx
    BitClr [xax].$Obj(ChartSeries).dFlags, CHT_SERIES_USE_Y2
  .ColNext
  ACall xsi.Show, hDC, pRect
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.ShowSetupDlg
; Purpose:    Show the setup dialog.
; Arguments:  Arg1: X position in screen coordinates.
;             Arg2: Y position in screen coordinates.
;             Arg3: ID of the selected chart element.
; Return:     Nothing.

ifdef INCLUDE_CHART_SETUP_DIALOG
Method ChartPolarWnd.ShowSetupDlg, uses xsi, sdPosX:SDWORD, sdPosY:SDWORD, sdSelElementID:SDWORD
  local SetupDlg:$Obj(ChartPolarSetup)

  SetObject xsi
  New SetupDlg::ChartPolarSetup
  OCall SetupDlg::ChartPolarSetup.Init, xsi, [xsi].hWnd, sdSelElementID
  OCall SetupDlg::ChartPolarSetup.ShowAt, sdPosX, sdPosY
  OCall SetupDlg::ChartPolarSetup.Done
MethodEnd
endif

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.Store
; Purpose:    Store buffer data to a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method ChartPolarWnd.Store, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream
  OCall pStream::Stream.BinWrite32, [xsi].dPolarFlags
  OCall pStream::Stream.BinWrite, addr [xsi].fAngleZero, sizeof(REAL4)
  OCall pStream::Stream.BinWrite, addr [xsi].fRotation, sizeof(REAL4)
  OCall pStream::Stream.BinWrite, addr [xsi].fRingStep, sizeof(REAL4)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarWnd.ZoomRadius
; Purpose:    Scale the radius range. The value at the center does not change.
; Arguments:  Arg1: Factor. Values below 1 zoom in.
; Return:     Nothing.

Method ChartPolarWnd.ZoomRadius, uses xsi, fFactor:REAL4
  SetObject xsi
  BitClr [xsi].ScaleY1.dFlags, (CHT_SCALE_AUTO_MIN or CHT_SCALE_AUTO_MAX)
  fld [xsi].ScaleY1.fScaleMax
  fsub [xsi].ScaleY1.fScaleMin
  fmul fFactor
  fadd [xsi].ScaleY1.fScaleMin
  fst [xsi].ScaleY1.fScaleMax                           ;Use it until the next Calc
  fstp [xsi].ScaleY1.fSetupMax
  fld [xsi].ScaleY1.fScaleMin
  fstp [xsi].ScaleY1.fSetupMin
  OCall xsi.Refresh
MethodEnd
