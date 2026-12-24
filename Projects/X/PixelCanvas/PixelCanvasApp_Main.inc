; ==================================================================================================
; Title:      PixelCanvasApp_Main.inc
; Author:     G. Friedrich
; Version:    See PixelCanvasApp.asm
; Purpose:    ObjAsm PixelCanvas Application.
; Notes:      8 panels show the features of the object. Each one is drawn in a nested clip area, so
;             the drawing procedures use coordinates relative to their panel.
;             Animation: the positions depend on the elapsed time, not on the number of frames. One
;             frame is drawn for each screen refresh, OnIdle waits for it with DwmFlush.
;             The blits use whole pixels. Slow pictures would move in visible 1 pixel steps, so Glow
;             and Tile contain copies that are shifted by fractions of a pixel. The source RECT
;             selects the copy.
; ==================================================================================================


CLSSTYLE        equ   CS_VREDRAW or CS_HREDRAW
APPSTYLE        equ   WS_OVERLAPPED or WS_CAPTION or WS_SYSMENU or WS_MINIMIZEBOX
APPEXSTYLE      equ   WS_EX_LEFT or WS_EX_APPWINDOW

CLIENT_WIDTH    equ   820
CLIENT_HEIGHT   equ   500
PANEL_WIDTH     equ   190
PANEL_HEIGHT    equ   210
PANEL_STEP_X    equ   200
PANEL_STEP_Y    equ   240
PANEL_LEFT      equ   15
PANEL_TOP       equ   30
GLOW_SIZE       equ   80
SUB_BITS        equ   3
SUB_STEPS       equ   1 shl SUB_BITS                    ;Shifted copies per axis: 1/8 pixel
GLOW_CELL       equ   GLOW_SIZE + 2                     ;Size of one copy of the spot
TILE_SIZE       equ   30
TILE_SPEED      equ   25                                ;[pixel/s]
FADE_SPEED      equ   100                               ;[brightness levels/s]
TIMER_ID        equ   1
TIMER_PERIOD    equ   10                                ;[ms]
TIMER_MISSED    equ   4                                 ;Ticks without OnIdle before OnTimer draws
KEY_COLOR       equ   $RGB(255, 0, 255)

CStr szPixelCanvasApp, "OAC_PixelCanvasApp"

PanelProc       typedef proto :POINTER                  ;-> Application
PPanelProc      typedef ptr PanelProc

Object Application, ApplicationID, SdiApp               ;Single Document Interface App.
  RedefineMethod    Done
  RedefineMethod    Init
  RedefineMethod    OnIdle,       XWORD
  StaticMethod      Startup
  StaticMethod      DrawScene
  StaticMethod      NextFrame

  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnPaint,      WM_PAINT
  VirtualEvent      OnTimer,      WM_TIMER

  Embed     Canvas, PixelCanvas                         ;Drawing surface of the window
  Embed     Glow,   PixelCanvas                         ;Round spots in the alpha channel, 8 x 8 copies
  Embed     Sprite, PixelCanvas                         ;Picture with a color key
  Embed     Tile,   PixelCanvas                         ;Pattern, 8 copies
  Embed     Trail,  PixelCanvas                         ;Keeps its pixels between the frames

  DefineVariable    r8Time,       REAL8,    0.0         ;Animation time of this frame [s]
  DefineVariable    r8Prev,       REAL8,    0.0         ;Animation time of the previous frame [s]
  DefineVariable    qCounter,     QWORD,    0           ;Performance counter of this frame
  DefineVariable    qFrequency,   QWORD,    1           ;Performance counter ticks per second
  DefineVariable    dMissed,      DWORD,    0           ;Timer ticks since the last OnIdle
ObjectEnd

.const
r4MaxElapsed  REAL4   0.1                               ;Longest time step of a frame [s]
dTileAlpha1   DWORD   0, 32, 64, 96, 128, 159, 191, 223 ;255*f, f = shift of the copy: 0/8 to 7/8
dTileAlpha2   DWORD   0, 28, 51, 70, 85, 98, 109, 119   ;255*f/(1 + f)
dTileAlpha3   DWORD   0, 4, 16, 36, 64, 100, 143, 195   ;255*f*f
dOpColors     DWORD   $RGB(255, 160, 60), $RGB(90, 60, 0, 255), $RGB(0, 60, 90, 255)
              DWORD   $RGB(240, 240, 0), $RGB(0, 80, 160), $RGB(255, 128, 0), $RGB(0, 0, 0)
dOpCodes      DWORD   PXC_OP_MUL, PXC_OP_ADD, PXC_OP_SUB, PXC_OP_AND, PXC_OP_OR, PXC_OP_XOR, PXC_OP_INVERT

.code

; ==================================================================================================
;    Drawing procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  Orbit
; Purpose:    Calculate a point on an ellipse: angle = time*Speed + Phase.
; Arguments:  Arg1: -> PXC_POINT.
;             Arg2: -> Animation time (REAL8) [s].
;             Arg3: Speed in radians/s.
;             Arg4: Phase in radians.
;             Arg5: Center X.
;             Arg6: Center Y.
;             Arg7: Radius X.
;             Arg8: Radius Y.
; Return:     Nothing.

Orbit proc pPoint:POINTER, pTime:POINTER, r4Speed:REAL4, r4Phase:REAL4, r4CX:REAL4, r4CY:REAL4, \
           r4RX:REAL4, r4RY:REAL4
  mov xcx, pPoint
  mov xdx, pTime
  fld REAL8 ptr [xdx]
  fmul r4Speed
  fadd r4Phase
  fsincos
  fmul r4RX
  fadd r4CX
  fstp [xcx].PXC_POINT.x
  fmul r4RY
  fadd r4CY
  fstp [xcx].PXC_POINT.y
  ret
Orbit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GlowDistance
; Purpose:    Distance of a pixel from the center of the spot along one axis.
; Arguments:  Arg1: Pixel index in the picture.
;             Arg2: Radius of the spot.
;             Arg3: SUB_STEPS.
; Return:     st(0) = Distance in pixels.

GlowDistance proc dPixel:DWORD, dRadius:DWORD, dSteps:DWORD
  local dInside:DWORD, dCopy:DWORD

  mov eax, dPixel
  xor edx, edx
  mov ecx, GLOW_CELL
  div ecx
  mov dCopy, eax
  mov dInside, edx
  fild dCopy
  fidiv dSteps
  fiadd dRadius
  fisubr dInside
  ret
GlowDistance endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MakeGlow
; Purpose:    Create white pictures with a soft round spot in the alpha channel. The spot of the
;             copy in column i and row j is shifted by i/8 pixels to the right and j/8 pixels down.

MakeGlow proc uses xbx xdi xsi pCanvas:$ObjPtr(PixelCanvas)
  local sdValue:SDWORD, dHalf:DWORD, dMax:DWORD, dSteps:DWORD, r4X:REAL4

  mov dHalf, GLOW_SIZE/2
  mov dMax, 255
  mov dSteps, SUB_STEPS
  mov xbx, pCanvas
  mov xdi, [xbx].$Obj(PixelCanvas).pPixels
  xor esi, esi
  .while esi < SUB_STEPS*GLOW_CELL
    xor ebx, ebx
    .while ebx < SUB_STEPS*GLOW_CELL
      invoke GlowDistance, ebx, dHalf, dSteps
      fstp r4X
      invoke GlowDistance, esi, dHalf, dSteps
      fmul st(0), st(0)
      fld r4X
      fmul st(0), st(0)
      faddp st(1), st(0)
      fsqrt
      fidiv dHalf
      fld1
      fsubrp st(1), st(0)                               ;1 - distance/radius
      fimul dMax
      fistp sdValue
      mov eax, sdValue
      .if SDWORD ptr eax < 0
        xor eax, eax
      .endif
      shl eax, 24
      or eax, 00FFFFFFh
      mov [xdi], eax
      add xdi, sizeof(DWORD)
      inc ebx
    .endw
    inc esi
  .endw
  ret
MakeGlow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MakeTile
; Purpose:    Create copies of a checkerboard. Copy k is shifted by k/8 pixels to the right and
;             k/8 pixels up. Each one is a weighted sum of 4 copies shifted by whole pixels.

MakeTile proc uses xbx xsi pApp:POINTER
  local Pattern:$Obj(PixelCanvas), Rct:RECT, Pos:POINT, dAlpha:DWORD

  SetObject xsi, Application, pApp
  New Pattern::PixelCanvas
  OCall Pattern::PixelCanvas.Init, xsi, TILE_SIZE, TILE_SIZE
  OCall Pattern::PixelCanvas.FillArea, NULL, $RGB(70, 90, 110), PXC_OP_COPY
  invoke SetRect, addr Rct, 0, 0, TILE_SIZE/2, TILE_SIZE/2
  OCall Pattern::PixelCanvas.FillArea, addr Rct, $RGB(130, 150, 170), PXC_OP_COPY
  invoke SetRect, addr Rct, TILE_SIZE/2, TILE_SIZE/2, TILE_SIZE, TILE_SIZE
  OCall Pattern::PixelCanvas.FillArea, addr Rct, $RGB(130, 150, 170), PXC_OP_COPY

  xor ebx, ebx
  .while ebx < SUB_STEPS
    imul eax, ebx, TILE_SIZE
    mov Rct.left, eax
    add eax, TILE_SIZE
    mov Rct.right, eax
    m2z Rct.top
    mov Rct.bottom, TILE_SIZE
    m2z Pos.x
    m2z Pos.y
    OCall [xsi].Tile::PixelCanvas.BlitTile, addr Pattern, NULL, addr Rct, Pos, 255, PXC_BLT_COPY, 0
    dec Pos.x                                           ;1 pixel to the right
    lea xax, dTileAlpha1
    m2m dAlpha, DWORD ptr [xax + sizeof(DWORD)*xbx], ecx
    OCall [xsi].Tile::PixelCanvas.BlitTile, addr Pattern, NULL, addr Rct, Pos, dAlpha, PXC_BLT_COPY, 0
    inc Pos.x                                           ;1 pixel up
    inc Pos.y
    lea xax, dTileAlpha2
    m2m dAlpha, DWORD ptr [xax + sizeof(DWORD)*xbx], ecx
    OCall [xsi].Tile::PixelCanvas.BlitTile, addr Pattern, NULL, addr Rct, Pos, dAlpha, PXC_BLT_COPY, 0
    dec Pos.x                                           ;1 pixel to the right and up
    lea xax, dTileAlpha3
    m2m dAlpha, DWORD ptr [xax + sizeof(DWORD)*xbx], ecx
    OCall [xsi].Tile::PixelCanvas.BlitTile, addr Pattern, NULL, addr Rct, Pos, dAlpha, PXC_BLT_COPY, 0
    inc ebx
  .endw
  OCall Pattern::PixelCanvas.Done
  ret
MakeTile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PointToPos
; Purpose:    Convert a PXC_POINT to the left top corner of a picture with this center.

PointToPos proc pPos:POINTER, pPoint:POINTER, dSize:DWORD
  mov xcx, pPoint
  mov xdx, pPos
  mov eax, dSize
  shr eax, 1
  fld [xcx].PXC_POINT.x
  fistp [xdx].POINT.x
  fld [xcx].PXC_POINT.y
  fistp [xdx].POINT.y
  sub [xdx].POINT.x, eax
  sub [xdx].POINT.y, eax
  ret
PointToPos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PointToGlow
; Purpose:    Select the shifted copy of the spot and its position for a center with fractions.
; Arguments:  Arg1: -> POINT, receives the destination.
;             Arg2: -> RECT, receives the source area in Glow.
;             Arg3: -> PXC_POINT, center.

PointToGlow proc uses xbx pPos:POINTER, pSrcRct:PRECT, pPoint:POINTER
  local sdX:SDWORD, sdY:SDWORD, dSteps:DWORD

  mov dSteps, SUB_STEPS
  mov xbx, pPoint
  fld [xbx].PXC_POINT.x
  fimul dSteps
  fistp sdX
  fld [xbx].PXC_POINT.y
  fimul dSteps
  fistp sdY
  mov xbx, pPos
  mov xcx, pSrcRct
  mov eax, sdX                                          ;1/8 pixels
  mov edx, eax
  sar eax, SUB_BITS
  sub eax, GLOW_SIZE/2
  mov [xbx].POINT.x, eax
  and edx, SUB_STEPS - 1
  imul edx, edx, GLOW_CELL
  mov [xcx].RECT.left, edx
  add edx, GLOW_CELL
  mov [xcx].RECT.right, edx
  mov eax, sdY
  mov edx, eax
  sar eax, SUB_BITS
  sub eax, GLOW_SIZE/2
  mov [xbx].POINT.y, eax
  and edx, SUB_STEPS - 1
  imul edx, edx, GLOW_CELL
  mov [xcx].RECT.top, edx
  add edx, GLOW_CELL
  mov [xcx].RECT.bottom, edx
  ret
PointToGlow endp

; --------------------------------------------------------------------------------------------------
; Clip and origin stack: the spline is drawn dark on the whole panel and bright in a moving window

Panel_Clip proc uses xsi pApp:POINTER
  local Points[4]:PXC_POINT, Pnt:PXC_POINT, Rct:RECT, Pos:POINT

  SetObject xsi, Application, pApp
  invoke Orbit, addr Points[0*sizeof(PXC_POINT)], addr [xsi].r8Time, $CReal4(0.5), $CReal4(0.0), $CReal4(20.0), $CReal4(105.0), $CReal4(40.0), $CReal4(80.0)
  invoke Orbit, addr Points[1*sizeof(PXC_POINT)], addr [xsi].r8Time, $CReal4(0.7), $CReal4(2.0), $CReal4(95.0), $CReal4(105.0), $CReal4(120.0), $CReal4(150.0)
  invoke Orbit, addr Points[2*sizeof(PXC_POINT)], addr [xsi].r8Time, $CReal4(0.9), $CReal4(4.0), $CReal4(95.0), $CReal4(105.0), $CReal4(120.0), $CReal4(150.0)
  invoke Orbit, addr Points[3*sizeof(PXC_POINT)], addr [xsi].r8Time, $CReal4(0.6), $CReal4(3.0), $CReal4(170.0), $CReal4(105.0), $CReal4(40.0), $CReal4(80.0)
  OCall [xsi].Canvas::PixelCanvas.DrawSmoothBezier, addr Points, $CReal4(8.0), $RGB(70, 80, 100, 255), 0

  invoke Orbit, addr Pnt, addr [xsi].r8Time, $CReal4(1.0), $CReal4(0.0), $CReal4(95.0), $CReal4(105.0), $CReal4(70.0), $CReal4(70.0)
  invoke PointToPos, addr Pos, addr Pnt, 90
  mov eax, Pos.x
  mov ecx, Pos.y
  mov Rct.left, eax
  mov Rct.top, ecx
  add eax, 90
  add ecx, 90
  mov Rct.right, eax
  mov Rct.bottom, ecx
  OCall [xsi].Canvas::PixelCanvas.PushClip, addr Rct
  .if eax != FALSE
    OCall [xsi].Canvas::PixelCanvas.FillArea, NULL, $RGB(40, 60, 110), PXC_OP_COPY
    neg Pos.x                                           ;Origin back to the panel corner
    neg Pos.y
    mov eax, Pos.x
    mov ecx, Pos.y
    mov Rct.left, eax
    mov Rct.top, ecx
    add eax, PANEL_WIDTH
    add ecx, PANEL_HEIGHT
    mov Rct.right, eax
    mov Rct.bottom, ecx
    OCall [xsi].Canvas::PixelCanvas.PushClip, addr Rct
    .if eax != FALSE
      OCall [xsi].Canvas::PixelCanvas.DrawSmoothBezier, addr Points, $CReal4(8.0), $RGB(255, 220, 80, 255), 0
      OCall [xsi].Canvas::PixelCanvas.PopClip
    .endif
    OCall [xsi].Canvas::PixelCanvas.PopClip
  .endif
  ret
Panel_Clip endp

; --------------------------------------------------------------------------------------------------
; Moving tiles, pictures with color key and different overall alpha

Panel_Blit proc uses xbx xsi pApp:POINTER
  local Pnt:PXC_POINT, Pos:POINT, Rct:RECT, SrcRct:RECT, dAlpha:DWORD, r4Phase:REAL4, dSpeed:DWORD

  SetObject xsi, Application, pApp
  mov dSpeed, TILE_SPEED*SUB_STEPS
  fld [xsi].r8Time
  fimul dSpeed
  fchs
  fistp Pos.x                                           ;Shift of the pattern in 1/8 pixels
  mov eax, Pos.x
  mov edx, eax
  and edx, SUB_STEPS - 1
  imul edx, edx, TILE_SIZE
  mov SrcRct.left, edx
  add edx, TILE_SIZE
  mov SrcRct.right, edx
  m2z SrcRct.top
  mov SrcRct.bottom, TILE_SIZE
  sar eax, SUB_BITS
  mov Pos.y, eax
  neg eax
  mov Pos.x, eax
  invoke SetRect, addr Rct, 0, 0, PANEL_WIDTH, PANEL_HEIGHT
  OCall [xsi].Canvas::PixelCanvas.BlitTile, addr [xsi].Tile, addr SrcRct, addr Rct, Pos, 255, PXC_BLT_COPY, 0
  fldz
  fstp r4Phase
  mov dAlpha, 255
  mov ebx, 4
  .repeat
    invoke Orbit, addr Pnt, addr [xsi].r8Time, $CReal4(1.0), r4Phase, $CReal4(95.0), $CReal4(105.0), $CReal4(85.0), $CReal4(80.0)
    invoke PointToPos, addr Pos, addr Pnt, 48
    OCall [xsi].Canvas::PixelCanvas.Blit, addr [xsi].Sprite, NULL, Pos, dAlpha, PXC_BLT_COLORKEY, KEY_COLOR
    sub dAlpha, 60
    fld r4Phase
    fadd $CReal4(1.5708)                                ;Quarter of a turn
    fstp r4Phase
    dec ebx
  .until ZERO?
  ret
Panel_Blit endp

; --------------------------------------------------------------------------------------------------
; Additive blits: red, green and blue light

DrawLight proc uses xsi pApp:POINTER, r4Phase:REAL4, dColor:DWORD
  local Pnt:PXC_POINT, Pos:POINT, SrcRct:RECT

  SetObject xsi, Application, pApp
  invoke Orbit, addr Pnt, addr [xsi].r8Time, $CReal4(1.0), r4Phase, $CReal4(95.0), $CReal4(105.0), $CReal4(26.0), $CReal4(26.0)
  invoke PointToGlow, addr Pos, addr SrcRct, addr Pnt
  ;Color of the light: the alpha channel of Glow remains unchanged
  OCall [xsi].Glow::PixelCanvas.FillArea, addr SrcRct, $RGB(255, 255, 255), PXC_OP_OR
  OCall [xsi].Glow::PixelCanvas.FillArea, addr SrcRct, dColor, PXC_OP_AND
  OCall [xsi].Canvas::PixelCanvas.Blit, addr [xsi].Glow, addr SrcRct, Pos, 255, PXC_BLT_ADD or PXC_BLT_SRCALPHA, 0
  OCall [xsi].Canvas::PixelCanvas.Blit, addr [xsi].Glow, addr SrcRct, Pos, 255, PXC_BLT_ADD or PXC_BLT_SRCALPHA, 0
  ret
DrawLight endp

Panel_Add proc uses xsi pApp:POINTER
  SetObject xsi, Application, pApp
  invoke DrawLight, xsi, $CReal4(0.0), $RGB(255, 0, 0, 255)
  invoke DrawLight, xsi, $CReal4(2.094), $RGB(0, 255, 0, 255)
  invoke DrawLight, xsi, $CReal4(4.189), $RGB(0, 0, 255, 255)
  ret
Panel_Add endp

; --------------------------------------------------------------------------------------------------
; Fade: the Trail canvas gets darker with the time

Panel_Fade proc uses xsi pApp:POINTER
  local Pnt1:PXC_POINT, Pnt2:PXC_POINT, Pos:POINT, dSpeed:DWORD, dLevel1:DWORD, dLevel2:DWORD

  SetObject xsi, Application, pApp
  mov dSpeed, FADE_SPEED
  fld [xsi].r8Prev
  fimul dSpeed
  fistp dLevel1
  fld [xsi].r8Time
  fimul dSpeed
  fistp dLevel2
  mov eax, dLevel2
  sub eax, dLevel1                                      ;Levels since the previous frame, 0 to 10
  imul eax, eax, 010101h
  or eax, 0FF000000h
  mov dLevel1, eax
  OCall [xsi].Trail::PixelCanvas.FillArea, NULL, dLevel1, PXC_OP_SUB
  invoke Orbit, addr Pnt1, addr [xsi].r8Prev, $CReal4(2.0), $CReal4(0.0), $CReal4(95.0), $CReal4(105.0), $CReal4(75.0), $CReal4(40.0)
  invoke Orbit, addr Pnt2, addr [xsi].r8Time, $CReal4(2.0), $CReal4(0.0), $CReal4(95.0), $CReal4(105.0), $CReal4(75.0), $CReal4(40.0)
  OCall [xsi].Trail::PixelCanvas.DrawSmoothLine, Pnt1.x, Pnt1.y, Pnt2.x, Pnt2.y, $CReal4(9.0), $RGB(120, 220, 255, 255)
  invoke Orbit, addr Pnt1, addr [xsi].r8Prev, $CReal4(1.5), $CReal4(1.0), $CReal4(95.0), $CReal4(105.0), $CReal4(35.0), $CReal4(85.0)
  invoke Orbit, addr Pnt2, addr [xsi].r8Time, $CReal4(1.5), $CReal4(1.0), $CReal4(95.0), $CReal4(105.0), $CReal4(35.0), $CReal4(85.0)
  OCall [xsi].Trail::PixelCanvas.DrawSmoothLine, Pnt1.x, Pnt1.y, Pnt2.x, Pnt2.y, $CReal4(5.0), $RGB(255, 150, 60, 255)
  m2z Pos.x
  m2z Pos.y
  OCall [xsi].Canvas::PixelCanvas.Blit, addr [xsi].Trail, NULL, Pos, 255, PXC_BLT_COPY, 0
  ret
Panel_Fade endp

; --------------------------------------------------------------------------------------------------
; Tint: one alpha mask drawn with different colors

DrawTint proc uses xsi pApp:POINTER, r4Phase:REAL4, dColor:DWORD
  local Pnt:PXC_POINT, Pos:POINT, SrcRct:RECT

  SetObject xsi, Application, pApp
  invoke Orbit, addr Pnt, addr [xsi].r8Time, $CReal4(-0.8), r4Phase, $CReal4(95.0), $CReal4(105.0), $CReal4(50.0), $CReal4(60.0)
  invoke PointToGlow, addr Pos, addr SrcRct, addr Pnt
  OCall [xsi].Canvas::PixelCanvas.BlitTint, addr [xsi].Glow, addr SrcRct, Pos, dColor
  ret
DrawTint endp

Panel_Tint proc uses xsi pApp:POINTER
  SetObject xsi, Application, pApp
  invoke DrawTint, xsi, $CReal4(0.0), $RGB(255, 90, 90, 255)
  invoke DrawTint, xsi, $CReal4(1.571), $RGB(90, 220, 120, 255)
  invoke DrawTint, xsi, $CReal4(3.142), $RGB(250, 220, 90, 255)
  invoke DrawTint, xsi, $CReal4(4.712), $RGB(130, 130, 255, 128)
  ret
Panel_Tint endp

; --------------------------------------------------------------------------------------------------
; Raster operations on tiles: MUL, ADD, SUB, AND, OR, XOR, INVERT

Panel_Raster proc uses xbx xsi pApp:POINTER
  local Rct:RECT, SrcRct:RECT, Pos:POINT

  SetObject xsi, Application, pApp
  m2z Pos.x
  m2z Pos.y
  invoke SetRect, addr SrcRct, 0, 0, TILE_SIZE, TILE_SIZE
  invoke SetRect, addr Rct, 0, 0, PANEL_WIDTH, PANEL_HEIGHT
  OCall [xsi].Canvas::PixelCanvas.BlitTile, addr [xsi].Tile, addr SrcRct, addr Rct, Pos, 255, PXC_BLT_COPY, 0
  xor ebx, ebx
  .while ebx < 7
    mov eax, ebx
    imul eax, eax, 29
    add eax, 6
    mov Rct.top, eax
    add eax, 23
    mov Rct.bottom, eax
    mov Rct.left, 25
    mov Rct.right, 165
    lea xax, dOpColors
    mov edx, [xax + sizeof(DWORD)*xbx]
    lea xax, dOpCodes
    mov eax, [xax + sizeof(DWORD)*xbx]
    mov Pos.x, edx
    mov Pos.y, eax
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, Pos.x, Pos.y
    inc ebx
  .endw
  ret
Panel_Raster endp

; --------------------------------------------------------------------------------------------------
; Smooth lines from 0.5 to 6 pixels

Panel_Lines proc uses xbx xsi pApp:POINTER
  local Pnt1:PXC_POINT, Pnt2:PXC_POINT, r4Width:REAL4, r4Phase:REAL4, dIndex:DWORD, dTwo:DWORD

  SetObject xsi, Application, pApp
  mov dTwo, 2
  xor ebx, ebx
  .while ebx < 12
    mov dIndex, ebx
    inc dIndex
    fild dIndex
    fidiv dTwo
    fst r4Width
    fmul $CReal4(1.0472)                                ;30 degrees
    fstp r4Phase
    invoke Orbit, addr Pnt1, addr [xsi].r8Time, $CReal4(0.3), r4Phase, $CReal4(95.0), $CReal4(105.0), $CReal4(22.0), $CReal4(22.0)
    invoke Orbit, addr Pnt2, addr [xsi].r8Time, $CReal4(0.3), r4Phase, $CReal4(95.0), $CReal4(105.0), $CReal4(85.0), $CReal4(85.0)
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, Pnt1.x, Pnt1.y, Pnt2.x, Pnt2.y, r4Width, $RGB(230, 235, 245, 255)
    inc ebx
  .endw
  ret
Panel_Lines endp

; --------------------------------------------------------------------------------------------------
; Translucent splines: no darker spots at joints and crossings

DrawLoop proc uses xsi pApp:POINTER, r4Phase:REAL4, r4Width:REAL4, dColor:DWORD
  local Points[4]:PXC_POINT

  SetObject xsi, Application, pApp
  m2m Points[0*sizeof(PXC_POINT)].x, $CReal4(25.0), eax
  m2m Points[0*sizeof(PXC_POINT)].y, $CReal4(180.0), eax
  invoke Orbit, addr Points[1*sizeof(PXC_POINT)], addr [xsi].r8Time, $CReal4(0.8), r4Phase, $CReal4(230.0), $CReal4(20.0), $CReal4(50.0), $CReal4(60.0)
  invoke Orbit, addr Points[2*sizeof(PXC_POINT)], addr [xsi].r8Time, $CReal4(-0.6), r4Phase, $CReal4(-40.0), $CReal4(20.0), $CReal4(50.0), $CReal4(60.0)
  m2m Points[3*sizeof(PXC_POINT)].x, $CReal4(165.0), eax
  m2m Points[3*sizeof(PXC_POINT)].y, $CReal4(180.0), eax
  OCall [xsi].Canvas::PixelCanvas.DrawSmoothBezier, addr Points, r4Width, dColor, 0
  ret
DrawLoop endp

Panel_Spline proc uses xsi pApp:POINTER
  SetObject xsi, Application, pApp
  invoke DrawLoop, xsi, $CReal4(0.0), $CReal4(14.0), $RGB(255, 90, 120, 128)
  invoke DrawLoop, xsi, $CReal4(2.1), $CReal4(10.0), $RGB(90, 200, 255, 128)
  invoke DrawLoop, xsi, $CReal4(4.2), $CReal4(1.0), $RGB(255, 255, 255, 255)
  ret
Panel_Spline endp

.const
align 8
PanelProcs    label POINTER
POINTER offset Panel_Clip, offset Panel_Blit, offset Panel_Add, offset Panel_Fade
POINTER offset Panel_Tint, offset Panel_Raster, offset Panel_Lines, offset Panel_Spline

.code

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
  OCall [xsi].Glow::PixelCanvas.Done
  OCall [xsi].Sprite::PixelCanvas.Done
  OCall [xsi].Tile::PixelCanvas.Done
  OCall [xsi].Trail::PixelCanvas.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawScene
; Purpose:    Draw all panels on the canvas.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawScene, uses xbx xdi xsi
  local Rct:RECT

  SetObject xsi
  xor ebx, ebx
  lea xdi, PanelProcs
  .while ebx < 8
    mov eax, ebx
    and eax, 3
    imul eax, eax, PANEL_STEP_X
    add eax, PANEL_LEFT
    mov Rct.left, eax
    add eax, PANEL_WIDTH
    mov Rct.right, eax
    mov eax, ebx
    shr eax, 2
    imul eax, eax, PANEL_STEP_Y
    add eax, PANEL_TOP
    mov Rct.top, eax
    add eax, PANEL_HEIGHT
    mov Rct.bottom, eax
    OCall [xsi].Canvas::PixelCanvas.PushClip, addr Rct
    .if eax != FALSE
      OCall [xsi].Canvas::PixelCanvas.FillArea, NULL, $RGB(20, 24, 32), PXC_OP_COPY
      invoke PPanelProc ptr [xdi], xsi
      OCall [xsi].Canvas::PixelCanvas.PopClip
    .endif
    add xdi, sizeof(POINTER)
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the SDI application object.
; Arguments:  None.
; Return:     Nothing.

PanelTitle macro Col:req, Row:req, Text:req
  invoke TextOut, [xsi].Canvas.hDC, PANEL_LEFT + Col*PANEL_STEP_X, PANEL_TOP + Row*PANEL_STEP_Y - 20, \
                  $OfsCStr(Text), @SizeStr(Text) - 2
endm

Method Application.Init, uses xsi
  local dWndPosX:DWORD, dWndPosY:DWORD, dWndWidth:DWORD, dWndHeight:DWORD
  local Rct:RECT

  SetObject xsi
  ACall xsi.Init

  ;Pictures
  OCall [xsi].Canvas::PixelCanvas.Init, xsi, CLIENT_WIDTH, CLIENT_HEIGHT
  OCall [xsi].Canvas::PixelCanvas.FillArea, NULL, $RGB(48, 54, 66), PXC_OP_COPY
  OCall [xsi].Trail::PixelCanvas.Init, xsi, PANEL_WIDTH, PANEL_HEIGHT
  OCall [xsi].Trail::PixelCanvas.FillArea, NULL, $RGB(0, 0, 0), PXC_OP_COPY
  OCall [xsi].Glow::PixelCanvas.Init, xsi, SUB_STEPS*GLOW_CELL, SUB_STEPS*GLOW_CELL
  invoke MakeGlow, addr [xsi].Glow

  OCall [xsi].Tile::PixelCanvas.Init, xsi, SUB_STEPS*TILE_SIZE, TILE_SIZE
  invoke MakeTile, xsi

  OCall [xsi].Sprite::PixelCanvas.Init, xsi, 48, 48
  OCall [xsi].Sprite::PixelCanvas.FillArea, NULL, KEY_COLOR, PXC_OP_COPY
  invoke SetRect, addr Rct, 0, 16, 48, 32
  OCall [xsi].Sprite::PixelCanvas.FillArea, addr Rct, $RGB(255, 170, 40), PXC_OP_COPY
  invoke SetRect, addr Rct, 16, 0, 32, 48
  OCall [xsi].Sprite::PixelCanvas.FillArea, addr Rct, $RGB(220, 60, 40), PXC_OP_COPY
  invoke SetRect, addr Rct, 21, 21, 27, 27              ;Hole
  OCall [xsi].Sprite::PixelCanvas.FillArea, addr Rct, KEY_COLOR, PXC_OP_COPY

  ;Captions, drawn with GDI
  invoke SelectObject, [xsi].Canvas.hDC, $invoke(GetStockObject, DEFAULT_GUI_FONT)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  invoke SetTextColor, [xsi].Canvas.hDC, $RGB(225, 230, 240)
  PanelTitle 0, 0, "Clip and origin stack"
  PanelTitle 1, 0, "Color key, overall alpha"
  PanelTitle 2, 0, "Additive blits"
  PanelTitle 3, 0, "Fade (saturated subtraction)"
  PanelTitle 0, 1, "Tint: one mask, four colors"
  PanelTitle 1, 1, "Mul Add Sub And Or Xor Invert"
  PanelTitle 2, 1, "Smooth lines, 0.5 to 6 pixels"
  PanelTitle 3, 1, "Translucent splines"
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
                         offset szPixelCanvasApp, offset szAppTitle, APPSTYLE, \
                         dWndPosX, dWndPosY, dWndWidth, dWndHeight, NULL, NULL, hInstance, pSelf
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
  .if eax > r4MaxElapsed                                ;Continue without a jump after a pause
    m2m r4Elapsed, r4MaxElapsed, eax
  .endif
  fld [xsi].r8Time
  fst [xsi].r8Prev
  fadd r4Elapsed
  fstp [xsi].r8Time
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
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Dlg:$Obj(DialogAbout), hIcon:HICON

  SetObject xsi
  mov xax, wParam
  .if ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL
    xor eax, eax

  .elseif ax == IDM_ABOUT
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
  c2m WC.lpszClassName, offset szPixelCanvasApp, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd
