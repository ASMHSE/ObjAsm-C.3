; ==================================================================================================
; Title:      SplineDemo_Main.inc
; Author:     G. Friedrich
; Version:    See SplineDemo.asm
; Purpose:    ObjAsm Spline demo.
; Notes:      Left panel:  2D curves through (Catmull-Rom) or near (B-spline) points that can be
;                          moved, added and deleted with the mouse.
;             Right panel: 3D curves of a fixed knot, rotated and projected.
;             The 2D curves are calculated with CalcCurve, the 3D curves with the WalkPoints methods.
;             The moving dots use the Advance methods. WalkPoints and Advance need the position in
;             the point list, so they use separate objects.
; ==================================================================================================


CLSSTYLE        equ   CS_VREDRAW or CS_HREDRAW
APPSTYLE        equ   WS_OVERLAPPED or WS_CAPTION or WS_SYSMENU or WS_MINIMIZEBOX
APPEXSTYLE      equ   WS_EX_LEFT or WS_EX_APPWINDOW

CLIENT_WIDTH    equ   980
CLIENT_HEIGHT   equ   560
PANEL_TOP       equ   34
PANEL_HEIGHT    equ   490
PANEL2_LEFT     equ   15                                ;2D panel
PANEL2_WIDTH    equ   540
PANEL3_LEFT     equ   570                               ;3D panel
PANEL3_WIDTH    equ   395

START_POINTS    equ   8                                 ;Initial 2D points
MAX_POINTS      equ   32                                ;2D points
KNOT_POINTS     equ   12                                ;3D points
CURVE_STEPS     equ   16                                ;Lines per segment. Power of 2: t is exact
MAX_CURVE       equ   MAX_POINTS*(CURVE_STEPS + 1)      ;Points of a drawn curve
HIT_RADIUS      equ   10                                ;[pixel]

TIMER_ID        equ   1
TIMER_PERIOD    equ   10                                ;[ms]
TIMER_MISSED    equ   4                                 ;Ticks without OnIdle before OnTimer draws

;Options: bit n belongs to the menu item IDM_BSPLINE + n
OPT_BSPLINE     equ   BIT00
OPT_CATMULL     equ   BIT01
OPT_LINES       equ   BIT02
OPT_LOOP        equ   BIT03
OPT_PAUSE       equ   BIT04
OPT_DEFAULT     equ   OPT_BSPLINE or OPT_CATMULL or OPT_LINES or OPT_LOOP

COLOR_BACK      equ   $RGB(48, 54, 66)
COLOR_PANEL     equ   $RGB(20, 24, 32)
COLOR_LINES     equ   $RGB(110, 120, 140, 160)
COLOR_POINT     equ   $RGB(230, 235, 245, 255)
COLOR_BSPLINE   equ   $RGB(90, 180, 255, 255)
COLOR_CATMULL   equ   $RGB(255, 170, 60, 255)

CStr szSplineDemo, "OAC_SplineDemo"

Object Application, ApplicationID, SdiApp               ;Single Document Interface App.
  RedefineMethod    Done
  RedefineMethod    Init
  RedefineMethod    OnIdle,       XWORD
  RedefineMethod    OnLButtonUp,  WPARAM, LPARAM
  RedefineMethod    OnMouseMove,  WPARAM, LPARAM
  StaticMethod      Startup
  StaticMethod      DrawScene
  StaticMethod      DrawPanel2D
  StaticMethod      DrawPanel3D
  StaticMethod      HitTest,      LPARAM
  StaticMethod      NextFrame
  StaticMethod      ResetPoints
  StaticMethod      Restart2D
  StaticMethod      Restart3D
  StaticMethod      SetMouse,     LPARAM
  StaticMethod      ToggleOption, DWORD

  VirtualEvent      OnCaptureChg, WM_CAPTURECHANGED
  VirtualEvent      OnChar,       WM_CHAR
  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnLButtonDn,  WM_LBUTTONDOWN
  VirtualEvent      OnPaint,      WM_PAINT
  VirtualEvent      OnRButtonDn,  WM_RBUTTONDOWN
  VirtualEvent      OnTimer,      WM_TIMER

  Embed     Canvas,   PixelCanvas                       ;Drawing surface of the window
  Embed     Curve2,   Spline2D                          ;2D: drawn curves
  Embed     DotB2,    Spline2D                          ;    moving dot on the B-spline
  Embed     DotC2,    Spline2D                          ;    moving dot on the Catmull-Rom spline
  Embed     Curve3,   Spline3D                          ;3D
  Embed     DotB3,    Spline
  Embed     DotC3,    Spline

  DefineVariable    Points,       PXC_POINT, MAX_POINTS dup({})   ;2D points, panel coordinates
  DefineVariable    dPoints,      DWORD,    0
  DefineVariable    sdDrag,       SDWORD,   -1          ;Index of the moved point or -1
  DefineVariable    dOptions,     DWORD,    OPT_DEFAULT
  DefineVariable    r8Time,       REAL8,    0.0         ;Animation time [s]
  DefineVariable    r4Sin,        REAL4,    0.0         ;Rotation of the 3D view
  DefineVariable    r4Cos,        REAL4,    1.0
  DefineVariable    qCounter,     QWORD,    0           ;Performance counter of this frame
  DefineVariable    qFrequency,   QWORD,    1           ;Performance counter ticks per second
  DefineVariable    dMissed,      DWORD,    0           ;Timer ticks since the last OnIdle
  DefineVariable    CurveBuf,     PXC_POINT, MAX_CURVE dup({})    ;Points of a drawn curve
ObjectEnd

.const
align 8
r8Duration    REAL8   0.8                               ;Time of the dots per segment [s]
r8Step        REAL8   0.0625                            ;1/CURVE_STEPS
r4MaxElapsed  REAL4   0.1                               ;Longest time step of a frame [s]
r4Turn        REAL4   0.4                               ;Rotation speed [rad/s]
r4TiltSin     REAL4   0.3420                            ;The 3D view is tilted by 20 degrees
r4TiltCos     REAL4   0.9397
r4Distance    REAL4   9.0                               ;Distance of the eye
r4Zoom        REAL4   520.0
r4Center3X    REAL4   197.0
r4Center3Y    REAL4   245.0
StartPoints   PXC_POINT {70.0, 380.0}, {110.0, 110.0}, {230.0, 60.0}, {290.0, 250.0}
              PXC_POINT {380.0, 90.0}, {480.0, 160.0}, {440.0, 390.0}, {250.0, 430.0}

.code

; ==================================================================================================
;    Drawing procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  Project
; Purpose:    Rotate and project a 3D point.
; Arguments:  Arg1: -> PXC_POINT, receives the panel coordinates.
;             Arg2: -> Application.
;             FPU:  st(2) = x, st(1) = y, st(0) = z. They are removed.
; Return:     Nothing.

Project proc pPoint:POINTER, pApp:POINTER
  local r4X:REAL4, r4Y:REAL4, r4Z:REAL4, r4ZR:REAL4

  mov xcx, pPoint
  mov xdx, pApp
  assume xdx:ptr $Obj(Application)
  fstp r4Z
  fstp r4Y
  fstp r4X
  fld r4Z                                               ;Turn around the y axis
  fmul [xdx].r4Cos
  fld r4X
  fmul [xdx].r4Sin
  fsubp st(1), st(0)
  fstp r4ZR
  fld r4X
  fmul [xdx].r4Cos
  fld r4Z
  fmul [xdx].r4Sin
  faddp st(1), st(0)                                    ;st0 = x
  fld r4Y                                               ;Tilt around the x axis
  fmul r4TiltCos
  fld r4ZR
  fmul r4TiltSin
  fsubp st(1), st(0)                                    ;st0 = y, st1 = x
  fld r4Zoom
  fld r4Y
  fmul r4TiltSin
  fld r4ZR
  fmul r4TiltCos
  faddp st(1), st(0)
  fadd r4Distance
  fdivp st(1), st(0)                                    ;st0 = scale, st1 = y, st2 = x
  fmul st(2), st(0)
  fmulp st(1), st(0)
  fsubr r4Center3Y                                      ;Screen y points down
  fstp [xcx].PXC_POINT.y
  fadd r4Center3X
  fstp [xcx].PXC_POINT.x
  assume xdx:nothing
  ret
Project endp

; --------------------------------------------------------------------------------------------------
; Macro:      DrawCurve
; Purpose:    Draw a complete curve using CalcCurve (2D) or the WalkPoints methods (3D).
; Arguments:  Arg1: Dimension, 2 or 3.
;             Arg2: Embedded Spline2D or Spline3D object.
;             Arg3: Curve type, SPL_XXX.
;             Arg4: Color.
; Note:       xsi -> Application. Destroys xbx and xdi.

DrawCurve macro Dim:req, Obj:req, Curve:req, Color:req
  mov [xsi].Obj.dCurve, Curve
  if Dim eq 2
    OCall [xsi].Obj::Spline.CalcCurve, addr [xsi].CurveBuf, MAX_CURVE, CURVE_STEPS
    mov ebx, eax                                        ;;Number of points
  else
    lea xdi, [xsi].CurveBuf
    xor ebx, ebx                                        ;;Number of points
    fldz
    fstp r8T
    OCall [xsi].Obj::Spline.WalkPoints_First
    .while ebx < MAX_CURVE
      OCall [xsi].Obj::Spline.WalkPoints_Next, r8T
      .if eax != FALSE
        invoke Project, xdi, xsi
        add xdi, sizeof(PXC_POINT)
        inc ebx
        fld r8T
        fadd r8Step
        fstp r8T
      .else
        .break .if edx != 0                             ;;End of the curve
        fldz
        fstp r8T
      .endif
    .endw
  endif
  .if ebx != 0
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr [xsi].CurveBuf, ebx, $CReal4(3.0), Color
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      DrawDot
; Purpose:    Draw the moving dot of a curve using the Advance methods.
; Arguments:  Arg1: Dimension, 2 or 3.
;             Arg2: Embedded Spline2D or Spline3D object.
;             Arg3: Color.
;             Arg4: Method that restarts the dots at the end of an open curve.
; Note:       xsi -> Application.

DrawDot macro Dim:req, Obj:req, Color:req, Restart:req
  OCall [xsi].Obj::Spline.Advance, [xsi].r8Time
  .if eax == FALSE
    OCall xsi.Restart
    OCall [xsi].Obj::Spline.Advance, [xsi].r8Time
  .endif
  .if eax != FALSE
    if Dim eq 3
      invoke Project, addr Pnt, xsi
    else
      fstp Pnt.y
      fstp Pnt.x
    endif
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Pnt, 1, $CReal4(17.0), COLOR_PANEL or 0FF000000h
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Pnt, 1, $CReal4(13.0), Color
  .endif
endm

; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Release resources & finalize the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  OCall [xsi].Canvas::PixelCanvas.Done
  OCall [xsi].Curve2::Spline2D.Done
  OCall [xsi].DotB2::Spline2D.Done
  OCall [xsi].DotC2::Spline2D.Done
  OCall [xsi].Curve3::Spline3D.Done
  OCall [xsi].DotB3::Spline3D.Done
  OCall [xsi].DotC3::Spline3D.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPanel2D
; Purpose:    Draw the 2D curves, points and dots.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawPanel2D, uses xbx xdi xsi
  local r8T:REAL8, Pnt:PXC_POINT, dColor:DWORD, Lines[MAX_POINTS + 1]:PXC_POINT

  SetObject xsi
  .ifBitSet [xsi].dOptions, OPT_LINES
    xor ebx, ebx
    lea xcx, [xsi].Points
    lea xdx, Lines
    .while ebx < [xsi].dPoints
      m2m [xdx + sizeof(PXC_POINT)*xbx].PXC_POINT.x, [xcx + sizeof(PXC_POINT)*xbx].PXC_POINT.x, eax
      m2m [xdx + sizeof(PXC_POINT)*xbx].PXC_POINT.y, [xcx + sizeof(PXC_POINT)*xbx].PXC_POINT.y, eax
      inc ebx
    .endw
    .ifBitSet [xsi].dOptions, OPT_LOOP
      m2m [xdx + sizeof(PXC_POINT)*xbx].PXC_POINT.x, [xcx].PXC_POINT.x, eax
      m2m [xdx + sizeof(PXC_POINT)*xbx].PXC_POINT.y, [xcx].PXC_POINT.y, eax
      inc ebx
    .endif
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Lines, ebx, $CReal4(1.0), COLOR_LINES
  .endif

  .ifBitSet [xsi].dOptions, OPT_BSPLINE
    DrawCurve 2, Curve2, SPL_BSPLINE, COLOR_BSPLINE
  .endif
  .ifBitSet [xsi].dOptions, OPT_CATMULL
    DrawCurve 2, Curve2, SPL_CATMULL_ROM, COLOR_CATMULL
  .endif

  xor ebx, ebx
  lea xdi, [xsi].Points
  .while ebx < [xsi].dPoints
    mov dColor, COLOR_POINT
    .if ebx == [xsi].sdDrag
      mov dColor, $RGB(255, 90, 90, 255)
    .endif
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, xdi, 1, $CReal4(9.0), dColor
    add xdi, sizeof(PXC_POINT)
    inc ebx
  .endw

  .ifBitSet [xsi].dOptions, OPT_BSPLINE
    DrawDot 2, DotB2, COLOR_BSPLINE, Restart2D
  .endif
  .ifBitSet [xsi].dOptions, OPT_CATMULL
    DrawDot 2, DotC2, COLOR_CATMULL, Restart2D
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPanel3D
; Purpose:    Draw the 3D curves, points and dots.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawPanel3D, uses xbx xdi xsi
  local r8T:REAL8, Pnt:PXC_POINT, Lines[KNOT_POINTS + 1]:PXC_POINT

  SetObject xsi
  fld [xsi].r8Time
  fmul r4Turn
  fsincos
  fstp [xsi].r4Cos
  fstp [xsi].r4Sin

  xor ebx, ebx
  .while ebx < KNOT_POINTS
    lea eax, [xbx + 2*xbx]
    shl eax, $Log2(sizeof(REAL4))
    add xax, [xsi].Curve3.pItems
    fld REAL4 ptr [xax + 0*sizeof(REAL4)]
    fld REAL4 ptr [xax + 1*sizeof(REAL4)]
    fld REAL4 ptr [xax + 2*sizeof(REAL4)]
    lea xdi, Lines
    lea xdi, [xdi + sizeof(PXC_POINT)*xbx]
    invoke Project, xdi, xsi
    inc ebx
  .endw
  m2m Lines[KNOT_POINTS*sizeof(PXC_POINT)].x, Lines[0].x, eax
  m2m Lines[KNOT_POINTS*sizeof(PXC_POINT)].y, Lines[0].y, eax

  .ifBitSet [xsi].dOptions, OPT_LINES
    .ifBitSet [xsi].dOptions, OPT_LOOP
      inc ebx
    .endif
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Lines, ebx, $CReal4(1.0), COLOR_LINES
  .endif

  .ifBitSet [xsi].dOptions, OPT_BSPLINE
    DrawCurve 3, Curve3, SPL_BSPLINE, COLOR_BSPLINE
  .endif
  .ifBitSet [xsi].dOptions, OPT_CATMULL
    DrawCurve 3, Curve3, SPL_CATMULL_ROM, COLOR_CATMULL
  .endif

  xor ebx, ebx
  lea xdi, Lines
  .while ebx < KNOT_POINTS
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, xdi, 1, $CReal4(6.0), COLOR_POINT
    add xdi, sizeof(PXC_POINT)
    inc ebx
  .endw

  .ifBitSet [xsi].dOptions, OPT_BSPLINE
    DrawDot 3, DotB3, COLOR_BSPLINE, Restart3D
  .endif
  .ifBitSet [xsi].dOptions, OPT_CATMULL
    DrawDot 3, DotC3, COLOR_CATMULL, Restart3D
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawScene
; Purpose:    Draw both panels on the canvas. They use coordinates relative to their corner.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawScene, uses xsi
  local Rct:RECT

  SetObject xsi
  invoke SetRect, addr Rct, PANEL2_LEFT, PANEL_TOP, PANEL2_LEFT + PANEL2_WIDTH, PANEL_TOP + PANEL_HEIGHT
  OCall [xsi].Canvas::PixelCanvas.PushClip, addr Rct
  .if eax != FALSE
    OCall [xsi].Canvas::PixelCanvas.FillArea, NULL, COLOR_PANEL, PXC_OP_COPY
    OCall xsi.DrawPanel2D
    OCall [xsi].Canvas::PixelCanvas.PopClip
  .endif
  invoke SetRect, addr Rct, PANEL3_LEFT, PANEL_TOP, PANEL3_LEFT + PANEL3_WIDTH, PANEL_TOP + PANEL_HEIGHT
  OCall [xsi].Canvas::PixelCanvas.PushClip, addr Rct
  .if eax != FALSE
    OCall [xsi].Canvas::PixelCanvas.FillArea, NULL, COLOR_PANEL, PXC_OP_COPY
    OCall xsi.DrawPanel3D
    OCall [xsi].Canvas::PixelCanvas.PopClip
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.HitTest
; Purpose:    Find the 2D point at a mouse position.
; Arguments:  Arg1: Mouse position (lParam of the mouse messages).
; Return:     eax = Index of the point, -1 = no point, -2 = outside of the 2D panel.

Method Application.HitTest, uses xbx xdi xsi, lParam:LPARAM
  local sdPosX:SDWORD, sdPosY:SDWORD, sdPntX:SDWORD, sdPntY:SDWORD

  SetObject xsi
  mov xcx, lParam
  movsx eax, cx
  sub eax, PANEL2_LEFT
  mov sdPosX, eax
  sar ecx, 16
  sub ecx, PANEL_TOP
  mov sdPosY, ecx
  .if eax >= PANEL2_WIDTH || ecx >= PANEL_HEIGHT        ;Unsigned: also negative values
    ExitMethod <-2>
  .endif

  mov ebx, [xsi].dPoints
  .while ebx != 0                                       ;The last point is on top
    dec ebx
    lea xdi, [xsi].Points
    lea xdi, [xdi + sizeof(PXC_POINT)*xbx]
    fld [xdi].PXC_POINT.x
    fistp sdPntX
    fld [xdi].PXC_POINT.y
    fistp sdPntY
    mov eax, sdPntX
    sub eax, sdPosX
    imul eax, eax
    mov ecx, sdPntY
    sub ecx, sdPosY
    imul ecx, ecx
    add eax, ecx
    .if eax <= HIT_RADIUS*HIT_RADIUS
      mov eax, ebx
      ExitMethod
    .endif
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the SDI application object.
; Arguments:  None.
; Return:     Nothing.

Caption macro PosX:req, PosY:req, Color:req, Text:req
  invoke SetTextColor, [xsi].Canvas.hDC, Color and 0FFFFFFh
  invoke TextOut, [xsi].Canvas.hDC, PosX, PosY, $OfsCStr(Text), @SizeStr(Text) - 2
endm

Method Application.Init, uses xbx xsi
  local dWndPosX:DWORD, dWndPosY:DWORD, dWndWidth:DWORD, dWndHeight:DWORD
  local Rct:RECT, dIndex:DWORD, dHalf:DWORD, r4X:REAL4, r4Y:REAL4, r4Z:REAL4

  SetObject xsi
  ACall xsi.Init

  OCall [xsi].Canvas::PixelCanvas.Init, xsi, CLIENT_WIDTH, CLIENT_HEIGHT
  OCall [xsi].Canvas::PixelCanvas.FillArea, NULL, COLOR_BACK, PXC_OP_COPY
  OCall [xsi].Curve2::Spline2D.Init, xsi, 2*MAX_POINTS, 16, 2*MAX_POINTS
  OCall [xsi].DotB2::Spline2D.Init, xsi, 2*MAX_POINTS, 16, 2*MAX_POINTS
  OCall [xsi].DotC2::Spline2D.Init, xsi, 2*MAX_POINTS, 16, 2*MAX_POINTS
  OCall [xsi].Curve3::Spline3D.Init, xsi, 3*KNOT_POINTS, 16, 3*KNOT_POINTS
  OCall [xsi].DotB3::Spline3D.Init, xsi, 3*KNOT_POINTS, 16, 3*KNOT_POINTS
  OCall [xsi].DotC3::Spline3D.Init, xsi, 3*KNOT_POINTS, 16, 3*KNOT_POINTS

  mov [xsi].DotB2.dCurve, SPL_BSPLINE
  mov [xsi].DotC2.dCurve, SPL_CATMULL_ROM
  mov [xsi].DotB3.dCurve, SPL_BSPLINE
  mov [xsi].DotC3.dCurve, SPL_CATMULL_ROM

  ;Trefoil knot: x = sin(u) + 2*sin(2*u), y = cos(u) - 2*cos(2*u), z = -sin(3*u)
  mov dHalf, KNOT_POINTS/2
  xor ebx, ebx
  .while ebx < KNOT_POINTS
    mov dIndex, ebx
    fldpi
    fimul dIndex
    fidiv dHalf                                         ;u
    fld st(0)
    fmul $CReal4(3.0)
    fsin
    fchs
    fstp r4Z
    fld st(0)
    fadd st(0), st(0)
    fsincos                                             ;st0 = cos(2*u), st1 = sin(2*u), st2 = u
    fadd st(0), st(0)
    fstp r4Y
    fadd st(0), st(0)
    fstp r4X
    fsincos                                             ;st0 = cos(u), st1 = sin(u)
    fsub r4Y
    fstp r4Y
    fadd r4X
    fstp r4X
    for Obj, <Curve3, DotB3, DotC3>
      OCall [xsi].Obj::Spline3D.AddPoint, r4X, r4Y, r4Z
    endm
    inc ebx
  .endw
  OCall xsi.ResetPoints
  OCall xsi.Restart3D

  ;Captions, drawn with GDI
  invoke SelectObject, [xsi].Canvas.hDC, $invoke(GetStockObject, DEFAULT_GUI_FONT)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  Caption PANEL2_LEFT, 12, COLOR_POINT, "2D"
  Caption PANEL2_LEFT + 40, 12, COLOR_BSPLINE, "B-spline: smooth, near the points"
  Caption PANEL2_LEFT + 250, 12, COLOR_CATMULL, "Catmull-Rom: passes through the points"
  Caption PANEL3_LEFT, 12, COLOR_POINT, "3D"
  Caption PANEL2_LEFT, 536, COLOR_POINT, "Left button: move a point or add one at the end. Right button: delete a point (at least 4 remain)."
  invoke GdiFlush
  OCall xsi.DrawScene
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter

  ;Window
  invoke SetRect, addr Rct, 0, 0, CLIENT_WIDTH, CLIENT_HEIGHT
  invoke AdjustWindowRectEx, addr Rct, APPSTYLE, TRUE, APPEXSTYLE
  mov eax, Rct.right
  sub eax, Rct.left                                     ;Rct.left is negative
  mov dWndWidth, eax
  mov ecx, Rct.bottom
  sub ecx, Rct.top                                      ;Rct.top is negative
  mov dWndHeight, ecx
  mov dWndPosX, $32($invoke(CenterForm, dWndWidth, $32($invoke(GetSystemMetrics, SM_CXSCREEN))))
  mov dWndPosY, $32($invoke(CenterForm, dWndHeight, $32($invoke(GetSystemMetrics, SM_CYSCREEN))))
  invoke CreateWindowEx, APPEXSTYLE, \
                         offset szSplineDemo, offset szAppTitle, APPSTYLE, \
                         dWndPosX, dWndPosY, dWndWidth, dWndHeight, NULL, NULL, hInstance, pSelf
  OCall xsi.ToggleOption, 0                             ;Show the options in the menu
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd
  invoke SetTimer, [xsi].hWnd, TIMER_ID, TIMER_PERIOD, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NextFrame
; Purpose:    Advance the animation time, draw a frame and show it.
; Arguments:  None.
; Return:     Nothing.

Method Application.NextFrame, uses xbx xsi
  local qNow:QWORD, r4Elapsed:REAL4

  SetObject xsi
  invoke QueryPerformanceCounter, addr qNow
  fild qNow
  fild [xsi].qCounter
  fsubp st(1), st(0)
  fild [xsi].qFrequency
  fdivp st(1), st(0)
  fstp r4Elapsed
  mov eax, r4Elapsed                                    ;Not negative: compare like integers
  .if eax > r4MaxElapsed                                ;Continue without a jump after a delay
    m2m r4Elapsed, r4MaxElapsed, eax
  .endif
  .ifBitClr [xsi].dOptions, OPT_PAUSE
    fld [xsi].r8Time
    fadd r4Elapsed
    fstp [xsi].r8Time
  .endif
  fild qNow
  fistp [xsi].qCounter

  OCall xsi.DrawScene
  mov xbx, $invoke(GetDC, [xsi].hWnd)
  .if xbx != 0
    invoke BitBlt, xbx, 0, 0, CLIENT_WIDTH, CLIENT_HEIGHT, [xsi].Canvas.hDC, 0, 0, SRCCOPY
    invoke ReleaseDC, [xsi].hWnd, xbx
    invoke GdiFlush                                     ;The next frame is drawn without GDI
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCaptureChg
; Purpose:    Event procedure for WM_CAPTURECHANGED message: the movement of a point ends.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCaptureChg,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov [xcx].sdDrag, -1
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnChar
; Purpose:    Event procedure for WM_CHAR message: keys of the View menu.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnChar, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dItem:DWORD

  SetObject xsi
  mov xax, wParam
  .if eax >= "a" && eax <= "z"
    sub eax, "a" - "A"
  .endif
  xor ecx, ecx
  .if eax == "B"
    mov ecx, IDM_BSPLINE
  .elseif eax == "C"
    mov ecx, IDM_CATMULL
  .elseif eax == "L"
    mov ecx, IDM_LINES
  .elseif eax == "O"
    mov ecx, IDM_LOOP
  .elseif eax == " "
    mov ecx, IDM_PAUSE
  .elseif eax == "R"
    mov ecx, IDM_RESET
  .endif
  mov dItem, ecx
  .if ecx != 0
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, dItem, 0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Dlg:$Obj(DialogAbout), hIcon:HICON

  SetObject xsi
  mov xax, wParam
  movzx eax, ax
  .if eax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL
    xor eax, eax

  .elseif eax >= IDM_BSPLINE && eax <= IDM_PAUSE
    mov ecx, eax
    sub ecx, IDM_BSPLINE
    mov ebx, 1
    shl ebx, cl
    OCall xsi.ToggleOption, ebx
    xor eax, eax

  .elseif eax == IDM_RESET
    OCall xsi.ResetPoints
    xor eax, eax

  .elseif eax == IDM_ABOUT
    mov xbx, $New(Dlg::DialogAbout)
    mov hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
    OCall xbx::DialogAbout.Init, xsi, [xsi].hWnd, hIcon, offset szAboutText
    OCall xbx::DialogAbout.Show
    OCall xbx::DialogAbout.Done
    xor eax, eax

  .else
    invoke DefWindowProc, [xsi].hWnd, WM_COMMAND, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnIdle
; Purpose:    Draw one frame per screen refresh.
; Arguments:  Arg1: Number of times OnIdle was called since the last processed message.
; Return:     eax = Zero to stop getting more OnIdle calls.

Method Application.OnIdle, uses xsi, xCount:XWORD
  SetObject xsi
  .if [xsi].hWnd == 0 || $invoke(IsIconic, [xsi].hWnd) != FALSE
    xor eax, eax                                        ;Wait for the next message
  .else
    invoke DwmFlush                                     ;Wait for the screen refresh
    .if eax != S_OK
      invoke Sleep, 10                                  ;No desktop composition
    .endif
    m2z [xsi].dMissed
    OCall xsi.NextFrame
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonDn
; Purpose:    Event procedure for WM_LBUTTONDOWN message: take a point or add one.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButtonDn, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.HitTest, lParam
  mov ebx, eax
  .if ebx == -1 && [xsi].dPoints < MAX_POINTS           ;Empty place: new point at the end
    mov ebx, [xsi].dPoints
    inc [xsi].dPoints
    OCall xsi.Restart2D                                 ;SetMouse sets the coordinates
  .endif
  .if SDWORD ptr ebx >= 0
    invoke SetCapture, [xsi].hWnd
    mov [xsi].sdDrag, ebx
    OCall xsi.SetMouse, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].sdDrag != -1
    invoke ReleaseCapture                               ;Sends WM_CAPTURECHANGED
    xor eax, eax
  .else
    ACall xsi.OnLButtonUp, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].sdDrag != -1
    OCall xsi.SetMouse, lParam
    xor eax, eax
  .else
    ACall xsi.OnMouseMove, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, hDC:HDC

  SetObject xsi
  mov hDC, $invoke(BeginPaint, [xsi].hWnd, addr PS)
  invoke BitBlt, hDC, 0, 0, CLIENT_WIDTH, CLIENT_HEIGHT, [xsi].Canvas.hDC, 0, 0, SRCCOPY
  invoke EndPaint, [xsi].hWnd, addr PS
  invoke GdiFlush                                       ;The next frame is drawn without GDI
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnRButtonDn
; Purpose:    Event procedure for WM_RBUTTONDOWN message: delete a point.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButtonDn, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dPoints > 4 && [xsi].sdDrag == -1
    OCall xsi.HitTest, lParam
    .if SDWORD ptr eax >= 0
      dec [xsi].dPoints
      lea xdx, [xsi].Points
      .while eax < [xsi].dPoints                        ;Close the gap
        m2m [xdx + sizeof(PXC_POINT)*xax].PXC_POINT.x, [xdx + sizeof(PXC_POINT)*xax + sizeof(PXC_POINT)].PXC_POINT.x, ecx
        m2m [xdx + sizeof(PXC_POINT)*xax].PXC_POINT.y, [xdx + sizeof(PXC_POINT)*xax + sizeof(PXC_POINT)].PXC_POINT.y, ecx
        inc eax
      .endw
      OCall xsi.Restart2D
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnTimer
; Purpose:    Event procedure for WM_TIMER message: draw frames while OnIdle is not called, because a
;             menu, a dialog or the movement of the window runs its own message loop.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  inc [xsi].dMissed
  .if [xsi].dMissed >= TIMER_MISSED && $invoke(IsIconic, [xsi].hWnd) == FALSE
    OCall xsi.NextFrame
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ResetPoints
; Purpose:    Set the initial 2D points.
; Arguments:  None.
; Return:     Nothing.

Method Application.ResetPoints, uses xsi
  SetObject xsi
  invoke MemClone, addr [xsi].Points, offset StartPoints, START_POINTS*sizeof(PXC_POINT)
  mov [xsi].dPoints, START_POINTS
  mov [xsi].sdDrag, -1
  OCall xsi.Restart2D
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Restart2D
; Purpose:    Pass the 2D points to the Spline2D objects and start a new round of the dots.
; Arguments:  None.
; Return:     Nothing.

Method Application.Restart2D, uses xbx xdi xsi
  local dLoop:DWORD

  SetObject xsi
  mov eax, [xsi].dOptions
  and eax, OPT_LOOP
  mov dLoop, eax
  for Obj, <Curve2, DotB2, DotC2>
    m2m [xsi].Obj.bLooping, dLoop, eax
    OCall [xsi].Obj::Spline2D.DeleteAll
    lea xdi, [xsi].Points
    xor ebx, ebx
    .while ebx < [xsi].dPoints
      OCall [xsi].Obj::Spline2D.AddPoint, [xdi].PXC_POINT.x, [xdi].PXC_POINT.y
      add xdi, sizeof(PXC_POINT)
      inc ebx
    .endw
    OCall [xsi].Obj::Spline2D.Init_TimeSpline, [xsi].r8Time, r8Duration
  endm
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Restart3D
; Purpose:    Start a new round of the 3D dots.
; Arguments:  None.
; Return:     Nothing.

Method Application.Restart3D, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].dOptions
  and ebx, OPT_LOOP
  for Obj, <Curve3, DotB3, DotC3>
    mov [xsi].Obj.bLooping, ebx
    OCall [xsi].Obj::Spline3D.Init_TimeSpline, [xsi].r8Time, r8Duration
  endm
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetMouse
; Purpose:    Move the selected 2D point to a mouse position inside of the panel.
; Arguments:  Arg1: Mouse position (lParam of the mouse messages).
; Return:     Nothing.

Method Application.SetMouse, uses xdi xsi, lParam:LPARAM
  local sdPosX:SDWORD, sdPosY:SDWORD

  SetObject xsi
  mov xcx, lParam
  movsx eax, cx
  sub eax, PANEL2_LEFT
  .if SDWORD ptr eax < 0
    xor eax, eax
  .elseif SDWORD ptr eax > PANEL2_WIDTH - 1
    mov eax, PANEL2_WIDTH - 1
  .endif
  mov sdPosX, eax
  sar ecx, 16
  sub ecx, PANEL_TOP
  .if SDWORD ptr ecx < 0
    xor ecx, ecx
  .elseif SDWORD ptr ecx > PANEL_HEIGHT - 1
    mov ecx, PANEL_HEIGHT - 1
  .endif
  mov sdPosY, ecx

  mov eax, [xsi].sdDrag
  lea xdi, [xsi].Points
  lea xdi, [xdi + sizeof(PXC_POINT)*xax]
  fild sdPosX
  fstp [xdi].PXC_POINT.x
  fild sdPosY
  fstp [xdi].PXC_POINT.y
  for Obj, <Curve2, DotB2, DotC2>                       ;The dots continue
    OCall [xsi].Obj::Spline2D.PutPoint, [xsi].sdDrag, [xdi].PXC_POINT.x, [xdi].PXC_POINT.y
  endm
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Startup
; Purpose:    Register the object class with the OS.
; Arguments:  None.
; Return:     Nothing.

Method Application.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, CLSSTYLE
  m2m WC.lpfnWndProc, $MethodAddr(Application.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xax
  m2z WC.hbrBackground
  c2m WC.lpszMenuName, $OfsCStr("MENU_APP"), xax
  c2m WC.lpszClassName, offset szSplineDemo, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ToggleOption
; Purpose:    Change an option and show all options in the menu.
; Arguments:  Arg1: OPT_XXX or 0.
; Return:     Nothing.

Method Application.ToggleOption, uses xbx xsi, dOption:DWORD
  local hMenu:HMENU, dCheck:DWORD

  SetObject xsi
  mov eax, dOption
  xor [xsi].dOptions, eax
  .ifBitSet dOption, OPT_LOOP
    OCall xsi.Restart2D
    OCall xsi.Restart3D
  .endif

  mov hMenu, $invoke(GetMenu, [xsi].hWnd)
  xor ebx, ebx
  .while ebx <= IDM_PAUSE - IDM_BSPLINE
    xor ecx, ecx                                        ;MF_BYCOMMAND or MF_UNCHECKED
    bt [xsi].dOptions, ebx
    .if CARRY?
      mov ecx, MF_CHECKED
    .endif
    mov dCheck, ecx
    lea edx, [xbx + IDM_BSPLINE]
    invoke CheckMenuItem, hMenu, edx, dCheck
    inc ebx
  .endw
MethodEnd
