; ==================================================================================================
; Title:      Flight3D_Panel.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    Instruments of the plane.
; Notes:      - Two rows of four round instruments: airspeed, artificial horizon, altimeter, climb
;               rate, turn indicator, compass, engine speed and the levers.
;             - The faces are drawn once per picture size, the hands for each picture (GDI+).
;             - The instruments are painted over the finished picture, at the place of the panel in
;               the pictures of FlightCabin.
;             - Angles of the faces: 0 = top, clockwise [degrees].
; ==================================================================================================


GDIPVER equ 0100h
% include &IncPath&Windows\GdiplusPixelFormats.inc
% include &IncPath&Windows\GdiplusInit.inc
% include &IncPath&Windows\GdiplusEnums.inc
% include &IncPath&Windows\GdiplusGpStubs.inc
% include &IncPath&Windows\GdiPlusFlat.inc

FlightPanelID       equ   900044                        ;Used only in this application

GAUGE_SPEED         equ   0
GAUGE_HORIZON       equ   1
GAUGE_HEIGHT        equ   2
GAUGE_CLIMB         equ   3
GAUGE_TURN          equ   4
GAUGE_COMPASS       equ   5
GAUGE_ENGINE        equ   6
GAUGE_LEVERS        equ   7
GAUGE_COUNT         equ   8

GAUGE struc
  pTitle        POINTER   ?
  r4From        REAL4     ?                             ;Angle of the first line
  r4Step        REAL4     ?                             ;Angle between two long lines
  dLines        DWORD     ?                             ;Number of long lines, 0 = none
  dShort        DWORD     ?                             ;Parts between two long lines
  pLabels       POINTER   ?                             ;-> Texts, each one with 4 characters
GAUGE ends

GAUGEARC struc
  dGauge        DWORD     ?
  r4From        REAL4     ?                             ;Angle
  r4Sweep       REAL4     ?
  dColor        DWORD     ?                             ;AARRGGBBh
  r4Radius      REAL4     ?                             ;Part of the radius of the instrument
GAUGEARC ends

GPOINT struc
  r4X           REAL4     ?
  r4Y           REAL4     ?
GPOINT ends

Object FlightPanel, FlightPanelID, Primer
  RedefineMethod  Done
  StaticMethod    Bevel,            REAL4, DWORD, DWORD
  StaticMethod    Disc,             REAL4, DWORD
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), POINTER
  StaticMethod    DrawGauge,        POINTER, DWORD
  StaticMethod    DrawHorizon,      POINTER
  StaticMethod    Hand,             REAL4, REAL4, REAL4, REAL4, DWORD
  RedefineMethod  Init,             POINTER
  StaticMethod    Line,             REAL4, REAL4, REAL4, REAL4, REAL4, DWORD
  StaticMethod    MakeFace,         DWORD
  StaticMethod    MakeFaces,        REAL4

  DefineVariable  xToken,           XWORD,        0       ;GDI+
  DefineVariable  hDC,              HDC,          0       ;Contains the faces, one below the other
  DefineVariable  hBmp,             HBITMAP,      0
  DefineVariable  hOldBmp,          HBITMAP,      0
  DefineVariable  dSide,            DWORD,        0       ;Width of a face [pixel]
  DefineVariable  r4Radius,         REAL4,        0.0
  DefineVariable  r4MiddleX,        REAL4,        0.0     ;Instrument that is drawn
  DefineVariable  r4MiddleY,        REAL4,        0.0
  DefineVariable  pGraphics,        POINTER,      NULL
ObjectEnd

.const
CStr szGauge0,  "knots"
CStr szGauge2,  "feet"
CStr szGauge3,  "climb"
CStr szGauge4,  "turn"
CStr szGauge6,  "100 rpm"
CStr szGaugeNo, ""
;Numbers of the faces, 4 characters each
SpeedLabels     CHR       "0", 0, 0, 0, "2", "0", 0, 0, "4", "0", 0, 0, "6", "0", 0, 0, "8", "0", 0, 0
                CHR       "1", "0", "0", 0, "1", "2", "0", 0, "1", "4", "0", 0, "1", "6", "0", 0
HeightLabels    CHR       "0", 0, 0, 0, "1", 0, 0, 0, "2", 0, 0, 0, "3", 0, 0, 0, "4", 0, 0, 0
                CHR       "5", 0, 0, 0, "6", 0, 0, 0, "7", 0, 0, 0, "8", 0, 0, 0, "9", 0, 0, 0
ClimbLabels     CHR       "2", "0", 0, 0, "1", "5", 0, 0, "1", "0", 0, 0, "5", 0, 0, 0, "0", 0, 0, 0
                CHR       "5", 0, 0, 0, "1", "0", 0, 0, "1", "5", 0, 0, "2", "0", 0, 0
CompassLabels   CHR       "N", 0, 0, 0, "3", 0, 0, 0, "6", 0, 0, 0, "E", 0, 0, 0, "1", "2", 0, 0
                CHR       "1", "5", 0, 0, "S", 0, 0, 0, "2", "1", 0, 0, "2", "4", 0, 0, "W", 0, 0, 0
                CHR       "3", "0", 0, 0, "3", "3", 0, 0
EngineLabels    CHR       "0", 0, 0, 0, "5", 0, 0, 0, "1", "0", 0, 0, "1", "5", 0, 0, "2", "0", 0, 0
                CHR       "2", "5", 0, 0, "3", "0", 0, 0
align @WordSize
Gauges          GAUGE     {offset szGauge0, 30.0, 37.5, 9, 4, offset SpeedLabels}
                GAUGE     {offset szGaugeNo, 0.0, 0.0, 0, 0, NULL}
                GAUGE     {offset szGauge2, 0.0, 36.0, 10, 5, offset HeightLabels}
                GAUGE     {offset szGauge3, 110.0, 40.0, 9, 5, offset ClimbLabels}
                GAUGE     {offset szGauge4, 0.0, 0.0, 0, 0, NULL}
                GAUGE     {offset szGaugeNo, 0.0, 30.0, 12, 3, offset CompassLabels}
                GAUGE     {offset szGauge6, 225.0, 45.0, 7, 5, offset EngineLabels}
                GAUGE     {offset szGaugeNo, 0.0, 0.0, 0, 0, NULL}

GaugeArcs       GAUGEARC  {GAUGE_SPEED, 125.6, 103.2, 0FF30B050h, 0.93}      ;51 .. 106 kn: normal
                GAUGEARC  {GAUGE_SPEED, 228.8, 54.3, 0FFE8C030h, 0.93}       ;106 .. 135 kn: only in calm air
                GAUGEARC  {GAUGE_SPEED, 110.6, 69.4, 0FFE8E8E8h, 0.87}       ;43 .. 80 kn: with flaps
                GAUGEARC  {GAUGE_SPEED, 282.0, 3.0, 0FFE83828h, 0.90}        ;Never faster
                GAUGEARC  {GAUGE_ENGINE, 45.0, 85.0, 0FF30B050h, 0.93}       ;20 .. 27
                GAUGEARC  {GAUGE_ENGINE, 107.0, 3.0, 0FFE83828h, 0.90}
GAUGE_ARCS      equ       6

r4PnColumn      REAL4     0.173                         ;Distance of the columns [m], see build in Flight3D_Cockpit.c
r4PnRow0        REAL4     -0.193                        ;Height of the rows in the normal view
r4PnRow1        REAL4     -0.367
r4PnDeep        REAL4     0.797                         ;Distance of the panel from the eye
r4PnRadius      REAL4     0.081
r4PnTiltS       REAL4     0.0871557                     ;Sine and cosine of 5 degrees: the normal view is a little down
r4PnTiltC       REAL4     0.9961947
r4PnRad         REAL4     0.01745329                    ;pi/180
r4PnDeg         REAL4     57.29578                      ;180/pi

.code
; ==================================================================================================
;    FlightPanel implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method FlightPanel.Done, uses xsi
  SetObject xsi
  .if [xsi].hBmp != 0
    invoke SelectObject, [xsi].hDC, [xsi].hOldBmp
    invoke DeleteObject, [xsi].hBmp
    m2z [xsi].hBmp
  .endif
  .if [xsi].hDC != 0
    invoke DeleteDC, [xsi].hDC
    m2z [xsi].hDC
  .endif
  .if [xsi].xToken != 0
    invoke GdiplusShutdown, [xsi].xToken
    m2z [xsi].xToken
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.Bevel
; Purpose:    Draw a disc with a color that changes from the top to the bottom, around the middle of the instrument.
; Arguments:  Arg1: Radius, 1 = radius of the instrument.
;             Arg2: Color at the top AARRGGBBh.
;             Arg3: Color at the bottom.
; Return:     Nothing.

Method FlightPanel.Bevel, uses xsi, r4Size:REAL4, dUpper:DWORD, dLower:DWORD
  local pBrush:POINTER, r4Left:REAL4, r4Top:REAL4, r4Wide:REAL4, PosA:GPOINT, PosB:GPOINT

  SetObject xsi
  movss xmm2, r4Size
  mulss xmm2, [xsi].r4Radius
  movss xmm0, [xsi].r4MiddleX
  subss xmm0, xmm2
  movss r4Left, xmm0
  movss xmm0, [xsi].r4MiddleY
  subss xmm0, xmm2
  movss r4Top, xmm0
  addss xmm2, xmm2
  movss r4Wide, xmm2
  m2m PosA.r4X, r4Left, eax
  m2m PosB.r4X, r4Left, eax
  movss xmm0, r4Top
  subss xmm0, r4MtOne
  movss PosA.r4Y, xmm0
  addss xmm0, r4Wide
  addss xmm0, $CReal4(2.0)
  movss PosB.r4Y, xmm0
  invoke GdipCreateLineBrush, addr PosA, addr PosB, dUpper, dLower, 0, addr pBrush  ;0 = WrapModeTile
  .if eax == 0
    invoke GdipFillEllipse, [xsi].pGraphics, pBrush, r4Left, r4Top, r4Wide, r4Wide
    invoke GdipDeleteBrush, pBrush
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.Disc
; Purpose:    Draw a filled disc around the middle of the instrument.
; Arguments:  Arg1: Radius, 1 = radius of the instrument.
;             Arg2: Color AARRGGBBh.
; Return:     Nothing.

Method FlightPanel.Disc, uses xsi, r4Size:REAL4, dColor:DWORD
  local pBrush:POINTER, r4Left:REAL4, r4Top:REAL4, r4Wide:REAL4

  SetObject xsi
  movss xmm2, r4Size
  mulss xmm2, [xsi].r4Radius
  movss xmm0, [xsi].r4MiddleX
  subss xmm0, xmm2
  movss r4Left, xmm0
  movss xmm0, [xsi].r4MiddleY
  subss xmm0, xmm2
  movss r4Top, xmm0
  addss xmm2, xmm2
  movss r4Wide, xmm2
  invoke GdipCreateSolidFill, dColor, addr pBrush
  .if eax == 0
    invoke GdipFillEllipse, [xsi].pGraphics, pBrush, r4Left, r4Top, r4Wide, r4Wide
    invoke GdipDeleteBrush, pBrush
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.Draw
; Purpose:    Draw all instruments into the finished picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> FlightPlane.
; Return:     Nothing.

Method FlightPanel.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pPlane:POINTER
  local dGauge:DWORD, r4X:REAL4, r4Y:REAL4, r4Z:REAL4, Point:D3Vector, r4Focal:REAL4, Blend:BLENDFUNCTION, sdLeft:SDWORD, sdTop:SDWORD, sdSource:SDWORD
  local r4Goal:REAL4

  SetObject xsi
  mov xdi, pCam
  mov xbx, pPlane
  .if [xsi].xToken == 0
    ExitMethod
  .endif
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeY
  mulss xmm0, r4MtHalf
  divss xmm0, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Focal, xmm0
  mulss xmm0, r4PnRadius
  divss xmm0, r4PnDeep
  movss r4Goal, xmm0
  comiss xmm0, [xsi].r4Radius
  .if !ZERO?
    OCall xsi.MakeFaces, r4Goal
  .endif
  .if [xsi].hBmp == 0
    ExitMethod
  .endif
  invoke GdiFlush
  invoke GdipCreateFromHDC, [xdi].$Obj(D3RasterCamera).hDC, addr [xsi].pGraphics
  .if eax != 0
    ExitMethod
  .endif
  invoke GdipSetSmoothingMode, [xsi].pGraphics, SmoothingModeAntiAlias
  mov Blend.BlendOp, AC_SRC_OVER
  mov Blend.BlendFlags, 0
  mov Blend.SourceConstantAlpha, 255
  mov Blend.AlphaFormat, AC_SRC_ALPHA
  mov dGauge, 0
  .while dGauge < GAUGE_COUNT
    ;Place in the normal view: x = (column - 1.5)*distance
    mov eax, dGauge
    and eax, 3
    cvtsi2ss xmm0, eax
    subss xmm0, $CReal4(1.5)
    mulss xmm0, r4PnColumn
    movss r4X, xmm0
    movss xmm0, r4PnRow0
    .if dGauge > 3
      movss xmm0, r4PnRow1
    .endif
    movss xmm1, xmm0                                    ;Turned by the 5 degrees of the normal view
    mulss xmm0, r4PnTiltC
    movss xmm2, r4PnDeep
    mulss xmm2, r4PnTiltS
    subss xmm0, xmm2
    movss r4Y, xmm0
    mulss xmm1, r4PnTiltS
    movss xmm2, r4PnDeep
    mulss xmm2, r4PnTiltC
    addss xmm1, xmm2
    movss r4Z, xmm1
    VMad Point, MtZero, [xbx].$Obj(FlightPlane).Pose.AxisX, r4X
    VMad Point, Point, [xbx].$Obj(FlightPlane).Pose.AxisY, r4Y
    VMad Point, Point, [xbx].$Obj(FlightPlane).Pose.AxisZ, r4Z
    VDot Point, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
    movss r4Z, xmm0
    comiss xmm0, $CReal4(0.25)                          ;Not behind the pilot [m]
    .if !CARRY?
      VDot Point, [xdi].$Obj(D3RasterCamera).VectronX.Vt
      mulss xmm0, r4Focal
      divss xmm0, r4Z
      cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
      mulss xmm1, r4MtHalf
      addss xmm0, xmm1
      movss [xsi].r4MiddleX, xmm0
      VDot Point, [xdi].$Obj(D3RasterCamera).VectronY.Vt
      mulss xmm0, r4Focal
      divss xmm0, r4Z
      cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeY
      mulss xmm1, r4MtHalf
      subss xmm1, xmm0
      movss [xsi].r4MiddleY, xmm1
      cvtsi2ss xmm2, [xsi].dSide
      mulss xmm2, r4MtHalf
      movss xmm0, [xsi].r4MiddleX
      subss xmm0, xmm2
      cvtss2si eax, xmm0
      mov sdLeft, eax
      cvtsi2ss xmm0, eax                                ;The hands turn exactly around the middle of the face
      addss xmm0, xmm2
      movss [xsi].r4MiddleX, xmm0
      movss xmm0, [xsi].r4MiddleY
      subss xmm0, xmm2
      cvtss2si eax, xmm0
      mov sdTop, eax
      cvtsi2ss xmm0, eax
      addss xmm0, xmm2
      movss [xsi].r4MiddleY, xmm0
      mov eax, dGauge
      imul eax, [xsi].dSide
      mov sdSource, eax
      invoke AlphaBlend, [xdi].$Obj(D3RasterCamera).hDC, sdLeft, sdTop, [xsi].dSide, [xsi].dSide, \
                         [xsi].hDC, 0, sdSource, [xsi].dSide, [xsi].dSide, Blend
      OCall xsi.DrawGauge, xbx, dGauge
    .endif
    inc dGauge
  .endw
  invoke GdipDeleteGraphics, [xsi].pGraphics
  m2z [xsi].pGraphics
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.DrawGauge
; Purpose:    Draw the moving parts of an instrument.
; Arguments:  Arg1: -> FlightPlane.
;             Arg2: GAUGE_xxx.
; Return:     Nothing.

HAND_WHITE          equ   0FFF4F4F0h                    ;AARRGGBBh
HAND_AMBER          equ   0FFFFB030h
HAND_BLACK          equ   0FF101214h

LeverBar macro Value:req, r4Place:req, Color:req, Middle:=<0>  ;;Bar of a lever: value 0..1 or -1..1 around the middle
  movss xmm0, Value
  if Middle
    mulss xmm0, $CReal4(0.45)
  else
    mulss xmm0, $CReal4(-0.9)
    addss xmm0, $CReal4(0.45)
  endif
  if Middle
    xorps xmm0, OWORD ptr Mt16Sign
  endif
  movss r4Value, xmm0
  if Middle
    movss xmm1, xmm0
    subss xmm1, $CReal4(0.05)
    movss r4First, xmm1
    addss xmm0, $CReal4(0.05)
    movss r4Value, xmm0
    OCall xsi.Line, $CReal4(r4Place), r4First, $CReal4(r4Place), r4Value, $CReal4(0.16), Color
  else
    OCall xsi.Line, $CReal4(r4Place), $CReal4(0.45), $CReal4(r4Place), r4Value, $CReal4(0.16), Color
  endif
endm

Method FlightPanel.DrawGauge, uses xbx xsi, pPlane:POINTER, dGauge:DWORD
  local r4Value:REAL4, r4First:REAL4

  SetObject xsi
  mov xbx, pPlane
  mov eax, dGauge
  .if eax == GAUGE_SPEED
    movss xmm0, [xbx].$Obj(FlightPlane).r4Speed
    mulss xmm0, $CReal4(3.6447)                         ;1.94384 knots per m/s, 37.5 degrees per 20 knots
    addss xmm0, $CReal4(30.0)
    minss xmm0, $CReal4(345.0)
    movss r4Value, xmm0
    OCall xsi.Hand, r4Value, $CReal4(0.84), $CReal4(0.2), $CReal4(0.045), HAND_WHITE

  .elseif eax == GAUGE_HORIZON
    OCall xsi.DrawHorizon, xbx

  .elseif eax == GAUGE_HEIGHT
    movss xmm0, [xbx].$Obj(FlightPlane).Pos.r4Y
    subss xmm0, $CReal4(1.2)                            ;Height of the wheels
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    mulss xmm0, $CReal4(0.118110)                       ;3.28084 feet per meter, 36 degrees per 1000 feet: short hand
    movss r4Value, xmm0
    OCall xsi.Hand, r4Value, $CReal4(0.50), $CReal4(0.14), $CReal4(0.075), HAND_WHITE
    fld $CReal4(360.0)
    fld r4Value
    fmul $CReal4(10.0)                                  ;Long hand: 100 feet
    fprem
    fstp r4Value
    fstp st(0)
    OCall xsi.Hand, r4Value, $CReal4(0.84), $CReal4(0.2), $CReal4(0.045), HAND_WHITE

  .elseif eax == GAUGE_CLIMB
    movss xmm0, [xbx].$Obj(FlightPlane).Vel.r4Y
    mulss xmm0, $CReal4(15.748)                         ;1.9685 x 100 feet per minute for 1 m/s, 40 degrees per 500
    maxss xmm0, $CReal4(-170.0)
    minss xmm0, $CReal4(170.0)
    addss xmm0, $CReal4(270.0)
    movss r4Value, xmm0
    OCall xsi.Hand, r4Value, $CReal4(0.84), $CReal4(0.2), $CReal4(0.045), HAND_WHITE

  .elseif eax == GAUGE_TURN
    ;Rate of the turn around the vertical axis. 3 degrees per second = mark
    movss xmm0, [xbx].$Obj(FlightPlane).r4RateY
    mulss xmm0, [xbx].$Obj(FlightPlane).Pose.AxisY.r4Y
    movss xmm1, [xbx].$Obj(FlightPlane).r4RateZ
    mulss xmm1, [xbx].$Obj(FlightPlane).Pose.AxisX.r4Y
    subss xmm0, xmm1
    mulss xmm0, $CReal4(382.0)                          ;57.3 degrees, the mark is at 20 degrees
    maxss xmm0, $CReal4(-40.0)
    minss xmm0, $CReal4(40.0)
    movss r4Value, xmm0
    addss xmm0, $CReal4(90.0)
    movss r4First, xmm0
    OCall xsi.Hand, r4First, $CReal4(0.72), $CReal4(0.72), $CReal4(0.05), HAND_WHITE
    OCall xsi.Hand, r4Value, $CReal4(0.26), $CReal4(0.0), $CReal4(0.05), HAND_WHITE
    OCall xsi.Disc, $CReal4(0.11), HAND_WHITE
    ;The ball shows a flight to the side
    movss xmm0, [xbx].$Obj(FlightPlane).r4Beta
    mulss xmm0, $CReal4(1.6)
    maxss xmm0, $CReal4(-0.28)
    minss xmm0, $CReal4(0.28)
    movss r4Value, xmm0
    addss xmm0, $CReal4(0.01)
    movss r4First, xmm0
    OCall xsi.Line, r4Value, $CReal4(0.52), r4First, $CReal4(0.52), $CReal4(0.15), HAND_BLACK

  .elseif eax == GAUGE_COMPASS
    movss xmm0, [xbx].$Obj(FlightPlane).r4Yaw
    mulss xmm0, r4PnDeg
    movss r4Value, xmm0
    ;A small plane shows the direction
    OCall xsi.Hand, r4Value, $CReal4(0.60), $CReal4(0.42), $CReal4(0.06), HAND_AMBER
    movss xmm0, r4Value
    addss xmm0, $CReal4(90.0)
    movss r4Value, xmm0
    OCall xsi.Hand, r4Value, $CReal4(0.40), $CReal4(0.40), $CReal4(0.06), HAND_AMBER

  .elseif eax == GAUGE_ENGINE
    movss xmm0, [xbx].$Obj(FlightPlane).r4Rps
    mulss xmm0, $CReal4(5.4)                            ;0.6 x 100 turns per minute for 1 per second, 9 degrees for each
    addss xmm0, $CReal4(225.0)
    minss xmm0, $CReal4(500.0)
    movss r4Value, xmm0
    OCall xsi.Hand, r4Value, $CReal4(0.84), $CReal4(0.2), $CReal4(0.045), HAND_WHITE

  .else
    LeverBar [xbx].$Obj(FlightPlane).r4Throttle, -0.51, HAND_WHITE
    LeverBar [xbx].$Obj(FlightPlane).r4Flap, -0.17, 0FF60B0F0h
    LeverBar [xbx].$Obj(FlightPlane).r4Trim, 0.17, HAND_AMBER, 1
    LeverBar [xbx].$Obj(FlightPlane).r4Brake, 0.51, 0FFF05040h
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.DrawHorizon
; Purpose:    Draw the artificial horizon: blue sky above brown ground.
; Arguments:  Arg1: -> FlightPlane.
; Return:     Nothing.

HORIZON_POINTS      equ   25

Method FlightPanel.DrawHorizon, uses xbx xdi xsi, pPlane:POINTER
  local Points[HORIZON_POINTS]:GPOINT, r4Shift:REAL4, r4Half:REAL4, r4Step:REAL4, r4Angle:REAL4, r4Sine:REAL4, r4Cosine:REAL4, r4Turn:REAL4
  local pBrush:POINTER, r4Big:REAL4, dMark:DWORD, r4CosT:REAL4, r4SinT:REAL4, r4Up:REAL4, r4Long:REAL4, r4XA:REAL4, r4YA:REAL4, r4XB:REAL4, r4YB:REAL4

  SetObject xsi
  mov xbx, pPlane
  OCall xsi.Disc, $CReal4(0.86), 0FF3C8CD8h
  ;Distance of the horizon from the middle, positive = below: 0.86 radius at 34 degrees
  movss xmm0, [xbx].$Obj(FlightPlane).r4Pitch
  mulss xmm0, $CReal4(1.45)
  maxss xmm0, $CReal4(-0.80)
  minss xmm0, $CReal4(0.80)
  movss r4Shift, xmm0
  ;Half of the angle of the ground, seen from the middle
  fld r4Shift
  fdiv $CReal4(0.86)
  fld st(0)
  fmul st(0), st(0)
  fld1
  fsubrp st(1), st(0)
  fsqrt
  fxch
  fpatan                                                ;acos(shift/radius)
  fst r4Half
  fadd st(0), st(0)
  fdiv $CReal4(24.0)                                    ;HORIZON_POINTS - 1
  fstp r4Step
  movss xmm0, [xsi].r4Radius
  mulss xmm0, $CReal4(0.86)
  movss r4Big, xmm0
  ;The ground lies opposite of the bank. The angle counts from the bottom
  movss xmm0, r4Half
  addss xmm0, [xbx].$Obj(FlightPlane).r4Roll
  xorps xmm0, OWORD ptr Mt16Sign
  movss r4Angle, xmm0
  lea xdi, Points
  mov ebx, HORIZON_POINTS
  .while ebx != 0
    SinCos r4Angle, r4Sine, r4Cosine
    movss xmm0, r4Sine
    mulss xmm0, r4Big
    movss xmm1, [xsi].r4MiddleX
    subss xmm1, xmm0
    movss [xdi].GPOINT.r4X, xmm1
    movss xmm0, r4Cosine
    mulss xmm0, r4Big
    addss xmm0, [xsi].r4MiddleY
    movss [xdi].GPOINT.r4Y, xmm0
    movss xmm0, r4Angle
    addss xmm0, r4Step
    movss r4Angle, xmm0
    add xdi, sizeof GPOINT
    dec ebx
  .endw
  invoke GdipCreateSolidFill, 0FF8A5A2Eh, addr pBrush
  .if eax == 0
    invoke GdipFillPolygon, [xsi].pGraphics, pBrush, addr Points, HORIZON_POINTS, FillModeAlternate
    invoke GdipDeleteBrush, pBrush
  .endif
  ;Lines: the horizon and marks for 10 and 20 degrees
  mov xbx, pPlane
  movss xmm0, [xbx].$Obj(FlightPlane).r4Roll
  xorps xmm0, OWORD ptr Mt16Sign
  movss r4Turn, xmm0
  SinCos r4Turn, r4SinT, r4CosT
  mov dMark, 0
  .while dMark < 5
    mov eax, dMark
    sub eax, 2
    cvtsi2ss xmm0, eax
    mulss xmm0, $CReal4(0.253)                          ;10 degrees x 1.45
    addss xmm0, r4Shift
    movss r4Up, xmm0                                    ;Below the middle
    mulss xmm0, xmm0
    movss xmm1, $CReal4(0.7396)                         ;0.86^2
    subss xmm1, xmm0
    xorps xmm2, xmm2
    maxss xmm1, xmm2
    sqrtss xmm1, xmm1
    .if dMark != 2
      comiss xmm1, $CReal4(0.30)
      .if CARRY?
        xorps xmm1, xmm1
      .else
        movss xmm1, $CReal4(0.16)
      .endif
    .endif
    movss r4Long, xmm1
    comiss xmm1, $CReal4(0.01)
    .if !CARRY?
      for Item, <A, B>
        movss xmm1, r4Long
        ifidn <Item>, <A>
          xorps xmm1, OWORD ptr Mt16Sign
        endif
        movss xmm0, xmm1
        mulss xmm0, r4CosT
        movss xmm2, r4Up
        mulss xmm2, r4SinT
        subss xmm0, xmm2
        movss r4X&Item, xmm0
        mulss xmm1, r4SinT
        movss xmm2, r4Up
        mulss xmm2, r4CosT
        addss xmm1, xmm2
        movss r4Y&Item, xmm1
      endm
      OCall xsi.Line, r4XA, r4YA, r4XB, r4YB, $CReal4(0.028), 0FFFFFFFFh
    .endif
    inc dMark
  .endw
  ;The plane stays in the middle
  OCall xsi.Line, $CReal4(-0.52), $CReal4(0.0), $CReal4(-0.18), $CReal4(0.0), $CReal4(0.065), HAND_AMBER
  OCall xsi.Line, $CReal4(0.18), $CReal4(0.0), $CReal4(0.52), $CReal4(0.0), $CReal4(0.065), HAND_AMBER
  OCall xsi.Disc, $CReal4(0.045), HAND_AMBER
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.Hand
; Purpose:    Draw a hand.
; Arguments:  Arg1: Angle in degrees, 0 = up, clockwise.
;             Arg2: Length, 1 = radius of the instrument.
;             Arg3: Length behind the middle.
;             Arg4: Half width.
;             Arg5: Color AARRGGBBh.
; Return:     Nothing.

Method FlightPanel.Hand, uses xbx xdi xsi, r4Angle:REAL4, r4Long:REAL4, r4Back:REAL4, r4Half:REAL4, dColor:DWORD
  local Points[4]:GPOINT, r4Sine:REAL4, r4Cosine:REAL4, pBrush:POINTER, r4Along[4]:REAL4, r4Side[4]:REAL4

  SetObject xsi
  movss xmm0, r4Angle
  mulss xmm0, r4PnRad
  movss r4Angle, xmm0
  SinCos r4Angle, r4Sine, r4Cosine
  movss xmm0, r4Long                                    ;Corners: two at the narrow tip, two at the back
  movss r4Along[0], xmm0
  movss r4Along[4], xmm0
  movss xmm0, r4Back
  xorps xmm0, OWORD ptr Mt16Sign
  movss r4Along[8], xmm0
  movss r4Along[12], xmm0
  movss xmm0, r4Half
  movss r4Side[8], xmm0
  movss xmm1, xmm0
  mulss xmm1, $CReal4(0.35)
  movss r4Side[4], xmm1
  xorps xmm0, OWORD ptr Mt16Sign
  xorps xmm1, OWORD ptr Mt16Sign
  movss r4Side[12], xmm0
  movss r4Side[0], xmm1
  lea xdi, Points
  xor ebx, ebx
  .while ebx < 4
    movss xmm0, r4Along[4*xbx]
    mulss xmm0, r4Sine
    movss xmm1, r4Side[4*xbx]
    mulss xmm1, r4Cosine
    addss xmm0, xmm1
    mulss xmm0, [xsi].r4Radius
    addss xmm0, [xsi].r4MiddleX
    movss [xdi].GPOINT.r4X, xmm0
    movss xmm0, r4Side[4*xbx]
    mulss xmm0, r4Sine
    movss xmm1, r4Along[4*xbx]
    mulss xmm1, r4Cosine
    subss xmm0, xmm1
    mulss xmm0, [xsi].r4Radius
    addss xmm0, [xsi].r4MiddleY
    movss [xdi].GPOINT.r4Y, xmm0
    add xdi, sizeof GPOINT
    inc ebx
  .endw
  invoke GdipCreateSolidFill, dColor, addr pBrush
  .if eax == 0
    invoke GdipFillPolygon, [xsi].pGraphics, pBrush, addr Points, 4, FillModeAlternate
    invoke GdipDeleteBrush, pBrush
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method FlightPanel.Init, uses xsi, pOwner:POINTER
  local GPSI:GdiplusStartupInput

  SetObject xsi
  ACall xsi.Init, pOwner
  mov GPSI.GdiplusVersion, 1
  mov GPSI.DebugEventCallback, NULL
  mov GPSI.SuppressBackgroundThread, FALSE
  mov GPSI.SuppressExternalCodecs, FALSE
  invoke GdiplusStartup, addr [xsi].xToken, addr GPSI, NULL
  .if eax != 0
    m2z [xsi].xToken                                    ;The instruments stay empty
  .endif
  mov [xsi].hDC, $invoke(CreateCompatibleDC, 0)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.Line
; Purpose:    Draw a line.
; Arguments:  Arg1-2: First point, 1 = radius of the instrument, y downwards.
;             Arg3-4: Last point.
;             Arg5: Width.
;             Arg6: Color AARRGGBBh.
; Return:     Nothing.

Method FlightPanel.Line, uses xsi, r4XA:REAL4, r4YA:REAL4, r4XB:REAL4, r4YB:REAL4, r4Wide:REAL4, dColor:DWORD
  local pPen:POINTER

  SetObject xsi
  for Item, <XA, XB>
    movss xmm0, r4&Item
    mulss xmm0, [xsi].r4Radius
    addss xmm0, [xsi].r4MiddleX
    movss r4&Item, xmm0
  endm
  for Item, <YA, YB>
    movss xmm0, r4&Item
    mulss xmm0, [xsi].r4Radius
    addss xmm0, [xsi].r4MiddleY
    movss r4&Item, xmm0
  endm
  movss xmm0, r4Wide
  mulss xmm0, [xsi].r4Radius
  movss r4Wide, xmm0
  invoke GdipCreatePen1, dColor, r4Wide, UnitPixel, addr pPen
  .if eax == 0
    invoke GdipDrawLine, [xsi].pGraphics, pPen, r4XA, r4YA, r4XB, r4YB
    invoke GdipDeletePen, pPen
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.MakeFace
; Purpose:    Draw a face into the bitmap: marks, colored arcs and numbers.
; Arguments:  Arg1: GAUGE_xxx.
; Return:     Nothing.

DialMark macro r4From:req, r4Wide:req                   ;;Line at r4Angle from this radius to the edge
  for Item, <A, B>
    ifidn <Item>, <A>
      movss xmm2, $CReal4(r4From)
    else
      movss xmm2, $CReal4(0.95)
    endif
    movss xmm0, r4Sine
    mulss xmm0, xmm2
    movss r4X&Item, xmm0
    movss xmm0, r4Cosine
    mulss xmm0, xmm2
    xorps xmm0, OWORD ptr Mt16Sign
    movss r4Y&Item, xmm0
  endm
  OCall xsi.Line, r4XA, r4YA, r4XB, r4YB, $CReal4(r4Wide), HAND_WHITE
endm

FaceText macro pText:req, r4PlaceX:req, r4PlaceY:req    ;;Text around a point of the face
  movss xmm0, r4PlaceX
  mulss xmm0, [xsi].r4Radius
  addss xmm0, [xsi].r4MiddleX
  cvtss2si eax, xmm0
  mov Rct.left, eax
  mov Rct.right, eax
  sub Rct.left, 100                                     ;;Wide enough for all texts
  add Rct.right, 100
  movss xmm0, r4PlaceY
  mulss xmm0, [xsi].r4Radius
  addss xmm0, [xsi].r4MiddleY
  cvtss2si eax, xmm0
  mov Rct.top, eax
  mov Rct.bottom, eax
  sub Rct.top, 50
  add Rct.bottom, 50
  invoke DrawText, [xsi].hDC, pText, -1, addr Rct, DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX
endm

Method FlightPanel.MakeFace, uses xbx xdi xsi, dGauge:DWORD
  local r4Angle:REAL4, r4Sine:REAL4, r4Cosine:REAL4, r4XA:REAL4, r4YA:REAL4, r4XB:REAL4, r4YB:REAL4, dLine:DWORD, dPart:DWORD
  local Rct:RECT, hFont:HFONT, hOldFont:HFONT, sdHeight:SDWORD, pPen:POINTER, pText:POINTER, dArc:DWORD, r4Left:REAL4, r4Top:REAL4, r4Wide:REAL4, r4Thick:REAL4

  SetObject xsi
  cvtsi2ss xmm0, [xsi].dSide
  mulss xmm0, r4MtHalf
  movss [xsi].r4MiddleX, xmm0
  cvtsi2ss xmm1, dGauge
  cvtsi2ss xmm2, [xsi].dSide
  mulss xmm1, xmm2
  addss xmm0, xmm1
  movss [xsi].r4MiddleY, xmm0
  invoke GdipCreateFromHDC, [xsi].hDC, addr [xsi].pGraphics
  .if eax != 0
    ExitMethod
  .endif
  invoke GdipSetSmoothingMode, [xsi].pGraphics, SmoothingModeAntiAlias
  ;Ring with light from above, then the shadow of the ring on the face. The ring is cut round later
  OCall xsi.Bevel, $CReal4(1.1), 0FF8A8D92h, 0FF1C1D20h
  OCall xsi.Bevel, $CReal4(0.985), 0FF4C4E54h, 0FF303136h
  OCall xsi.Bevel, $CReal4(0.955), 0FF08090Ah, 0FF686B72h
  OCall xsi.Bevel, $CReal4(0.935), 0FF060607h, 0FF1B1C1Fh
  OCall xsi.Bevel, $CReal4(0.90), 0FF0E0F11h, 0FF191A1Dh

  ;Colored arcs
  mov dArc, 0
  .while dArc < GAUGE_ARCS
    imul eax, dArc, sizeof GAUGEARC
    lea xbx, GaugeArcs
    add xbx, xax
    mov eax, [xbx].GAUGEARC.dGauge
    .if eax == dGauge
      movss xmm2, [xbx].GAUGEARC.r4Radius
      mulss xmm2, [xsi].r4Radius
      movss xmm0, [xsi].r4MiddleX
      subss xmm0, xmm2
      movss r4Left, xmm0
      movss xmm0, [xsi].r4MiddleY
      subss xmm0, xmm2
      movss r4Top, xmm0
      addss xmm2, xmm2
      movss r4Wide, xmm2
      movss xmm0, [xsi].r4Radius
      mulss xmm0, $CReal4(0.06)
      movss r4Thick, xmm0
      movss xmm0, [xbx].GAUGEARC.r4From
      subss xmm0, $CReal4(90.0)                         ;GDI+ counts from the right side
      movss r4Angle, xmm0
      invoke GdipCreatePen1, [xbx].GAUGEARC.dColor, r4Thick, UnitPixel, addr pPen
      .if eax == 0
        invoke GdipDrawArc, [xsi].pGraphics, pPen, r4Left, r4Top, r4Wide, r4Wide, r4Angle, [xbx].GAUGEARC.r4Sweep
        invoke GdipDeletePen, pPen
      .endif
    .endif
    inc dArc
  .endw

  ;Marks
  imul eax, dGauge, sizeof GAUGE
  lea xbx, Gauges
  add xbx, xax
  mov dLine, 0
  .while TRUE
    mov eax, dLine
    .break .if eax >= [xbx].GAUGE.dLines
    mov dPart, 0
    .while TRUE
      mov eax, dPart
      .break .if eax >= [xbx].GAUGE.dShort
      cvtsi2ss xmm0, eax
      cvtsi2ss xmm1, [xbx].GAUGE.dShort
      divss xmm0, xmm1
      cvtsi2ss xmm1, dLine
      addss xmm0, xmm1
      mulss xmm0, [xbx].GAUGE.r4Step
      addss xmm0, [xbx].GAUGE.r4From
      mulss xmm0, r4PnRad
      movss r4Angle, xmm0
      SinCos r4Angle, r4Sine, r4Cosine
      .if dPart == 0
        DialMark 0.80, 0.035
      .else
        DialMark 0.88, 0.018
      .endif
      inc dPart
      mov eax, dLine                                    ;Nothing behind the last long line
      inc eax
      mov ecx, dGauge
      .break .if eax == [xbx].GAUGE.dLines && ecx != GAUGE_HEIGHT && ecx != GAUGE_COMPASS
    .endw
    inc dLine
  .endw
  .if dGauge == GAUGE_TURN
    OCall xsi.Line, $CReal4(-0.95), $CReal4(0.0), $CReal4(-0.78), $CReal4(0.0), $CReal4(0.05), HAND_WHITE
    OCall xsi.Line, $CReal4(0.78), $CReal4(0.0), $CReal4(0.95), $CReal4(0.0), $CReal4(0.05), HAND_WHITE
    OCall xsi.Line, $CReal4(-0.89), $CReal4(0.325), $CReal4(-0.733), $CReal4(0.267), $CReal4(0.05), HAND_WHITE  ;20 degrees
    OCall xsi.Line, $CReal4(0.89), $CReal4(0.325), $CReal4(0.733), $CReal4(0.267), $CReal4(0.05), HAND_WHITE
    OCall xsi.Line, $CReal4(-0.40), $CReal4(0.52), $CReal4(0.40), $CReal4(0.52), $CReal4(0.22), 0FFD8DCD0h      ;Glass with the ball
    OCall xsi.Line, $CReal4(-0.10), $CReal4(0.41), $CReal4(-0.10), $CReal4(0.63), $CReal4(0.02), HAND_BLACK
    OCall xsi.Line, $CReal4(0.10), $CReal4(0.41), $CReal4(0.10), $CReal4(0.63), $CReal4(0.02), HAND_BLACK
  .elseif dGauge == GAUGE_LEVERS
    for Item, <-0.51, -0.17, 0.17, 0.51>
      OCall xsi.Line, $CReal4(Item), $CReal4(-0.47), $CReal4(Item), $CReal4(0.47), $CReal4(0.20), 0FF383C44h
    endm
  .endif
  invoke GdipDeleteGraphics, [xsi].pGraphics
  m2z [xsi].pGraphics
  invoke GdiFlush

  ;Numbers and name with GDI
  invoke SetBkMode, [xsi].hDC, TRANSPARENT
  invoke SetTextColor, [xsi].hDC, $RGB(244, 244, 240)
  movss xmm0, [xsi].r4Radius
  mulss xmm0, $CReal4(-0.27)
  cvtss2si eax, xmm0
  mov sdHeight, eax
  mov hFont, $invoke(CreateFont, sdHeight, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, \
                                 CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, $OfsCStr("Segoe UI"))
  mov hOldFont, $invoke(SelectObject, [xsi].hDC, hFont)
  mov dLine, 0
  .while TRUE
    mov eax, dLine
    .break .if eax >= [xbx].GAUGE.dLines
    shl eax, 2                                          ;4 characters
    mov xcx, [xbx].GAUGE.pLabels
    lea xcx, [xcx + sizeof(CHR)*xax]
    mov pText, xcx
    cvtsi2ss xmm0, dLine
    mulss xmm0, [xbx].GAUGE.r4Step
    addss xmm0, [xbx].GAUGE.r4From
    mulss xmm0, r4PnRad
    movss r4Angle, xmm0
    SinCos r4Angle, r4Sine, r4Cosine
    movss xmm0, r4Sine
    mulss xmm0, $CReal4(0.62)
    movss r4XA, xmm0
    movss xmm0, r4Cosine
    mulss xmm0, $CReal4(-0.62)
    movss r4YA, xmm0
    FaceText pText, r4XA, r4YA
    inc dLine
  .endw
  invoke SelectObject, [xsi].hDC, hOldFont
  invoke DeleteObject, hFont
  movss xmm0, [xsi].r4Radius
  mulss xmm0, $CReal4(-0.20)
  cvtss2si eax, xmm0
  mov sdHeight, eax
  mov hFont, $invoke(CreateFont, sdHeight, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, \
                                 CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, $OfsCStr("Segoe UI"))
  mov hOldFont, $invoke(SelectObject, [xsi].hDC, hFont)
  invoke SetTextColor, [xsi].hDC, $RGB(176, 184, 196)
  movss xmm0, $CReal4(0.32)
  .if dGauge == GAUGE_TURN
    movss xmm0, $CReal4(-0.52)
  .endif
  movss r4YA, xmm0
  FaceText [xbx].GAUGE.pTitle, $CReal4(0.0), r4YA
  .if dGauge == GAUGE_LEVERS                            ;Throttle, flaps, trim, brakes
    FaceText $OfsCStr("Th"), $CReal4(-0.50), $CReal4(-0.62)
    FaceText $OfsCStr("Fl"), $CReal4(-0.17), $CReal4(-0.62)
    FaceText $OfsCStr("Tr"), $CReal4(0.17), $CReal4(-0.62)
    FaceText $OfsCStr("Br"), $CReal4(0.50), $CReal4(-0.62)
  .endif
  invoke SelectObject, [xsi].hDC, hOldFont
  invoke DeleteObject, hFont
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPanel.MakeFaces
; Purpose:    Draw all faces for a new picture size.
; Arguments:  Arg1: Radius [pixel].
; Return:     Nothing.

Method FlightPanel.MakeFaces, uses xbx xdi xsi, r4Size:REAL4
  local Info:BITMAPINFO, dRow:DWORD, dCol:DWORD, dGauge:DWORD, r4Half:REAL4, hNew:HBITMAP, pBits:POINTER

  SetObject xsi
  m2m [xsi].r4Radius, r4Size, eax
  cvttss2si eax, r4Size
  add eax, 2                                            ;Border
  add eax, eax
  mov [xsi].dSide, eax
  .if [xsi].hBmp != 0
    invoke SelectObject, [xsi].hDC, [xsi].hOldBmp
    invoke DeleteObject, [xsi].hBmp
    m2z [xsi].hBmp
  .endif
  invoke MemZero, addr Info, sizeof(BITMAPINFO)
  mov Info.bmiHeader.biSize, sizeof BITMAPINFOHEADER
  m2m Info.bmiHeader.biWidth, [xsi].dSide, eax
  imul eax, [xsi].dSide, -GAUGE_COUNT                   ;Negative: top row first
  mov Info.bmiHeader.biHeight, eax
  mov Info.bmiHeader.biPlanes, 1
  mov Info.bmiHeader.biBitCount, 32
  invoke CreateDIBSection, 0, addr Info, DIB_RGB_COLORS, addr pBits, 0, 0
  .if xax == 0
    ExitMethod
  .endif
  mov [xsi].hBmp, xax
  mov [xsi].hOldBmp, $invoke(SelectObject, [xsi].hDC, [xsi].hBmp)
  mov dGauge, 0
  .while dGauge < GAUGE_COUNT
    OCall xsi.MakeFace, dGauge
    inc dGauge
  .endw

  ;Cut the round shape: alpha from the distance to the middle, colors multiplied by alpha
  cvtsi2ss xmm0, [xsi].dSide
  mulss xmm0, r4MtHalf
  movss r4Half, xmm0
  mov xdi, pBits
  mov dGauge, 0
  .while dGauge < GAUGE_COUNT
    mov dRow, 0
    .while TRUE
      mov eax, dRow
      .break .if eax >= [xsi].dSide
      mov dCol, 0
      .while TRUE
        mov eax, dCol
        .break .if eax >= [xsi].dSide
        cvtsi2ss xmm0, dCol
        addss xmm0, r4MtHalf                            ;Middle of the pixel
        subss xmm0, r4Half
        mulss xmm0, xmm0
        cvtsi2ss xmm1, dRow
        addss xmm1, r4MtHalf
        subss xmm1, r4Half
        mulss xmm1, xmm1
        addss xmm0, xmm1
        sqrtss xmm0, xmm0
        movss xmm1, [xsi].r4Radius
        subss xmm1, xmm0
        addss xmm1, r4MtHalf
        xorps xmm0, xmm0
        maxss xmm1, xmm0
        minss xmm1, r4MtOne
        mulss xmm1, $CReal4(255.0)
        cvtss2si ecx, xmm1
        mov ebx, ecx
        shl ebx, 24
        for Item, <0, 1, 2>
          movzx eax, BYTE ptr [xdi + Item]
          imul eax, ecx
          add eax, 128                                  ;Rounded division by 255
          mov edx, eax
          shr edx, 8
          add eax, edx
          shr eax, 8
          shl eax, 8*Item
          or ebx, eax
        endm
        mov DWORD ptr [xdi], ebx
        add xdi, 4
        inc dCol
      .endw
      inc dRow
    .endw
    inc dGauge
  .endw
MethodEnd
