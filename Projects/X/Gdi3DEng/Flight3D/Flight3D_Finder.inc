; ==================================================================================================
; Title:      Flight3D_Finder.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    Show the way to the airfields: names in the picture, an arrow at its edge and a map.
; Notes:      - The nearest airfield is yellow. If it is not in the picture, an arrow shows where to turn.
;             - North is at the top of the map. It shows a little more when the plane leaves the area.
;             - FlightPanel contributes GDI+ and the drawing of lines.
; ==================================================================================================


FlightFinderID      equ   900046                        ;Used only in this application

FINDER_NEAR         equ   0FFFFE282h                    ;Colors, AARRGGBBh
FINDER_OTHER        equ   0FFE6E8F0h
FINDER_EDGE         equ   0C0101418h

Object FlightFinder, FlightFinderID, FlightPanel
  StaticMethod    Arrow,            REAL4, REAL4, REAL4
  StaticMethod    DrawField,        $ObjPtr(FlightGame), DWORD
  VirtualMethod   DrawMap,          $ObjPtr(FlightGame)
  VirtualMethod   DrawMarkers,      $ObjPtr(FlightGame)
  StaticMethod    Finish
  StaticMethod    Label,            POINTER, REAL4, REAL4, DWORD
  StaticMethod    MapLine,          POINTER, REAL4, REAL4, REAL4, DWORD
  StaticMethod    Prepare
  StaticMethod    Shape,            POINTER, DWORD, REAL4, REAL4, DWORD

  DefineVariable  pCamera,          POINTER,      NULL    ;-> D3RasterCamera. The owner sets these variables
  DefineVariable  hTextFont,        HFONT,        0
  DefineVariable  hMapFont,         HFONT,        0
  DefineVariable  r4Unit,           REAL4,        1.0     ;Pixels per unit: 720 units = height of the picture
  DefineVariable  r4Margin,         REAL4,        18.0    ;Distance to the edge [pixel]
  DefineVariable  r4Wide,           REAL4,        0.0     ;Size of the picture [pixel]
  DefineVariable  r4High,           REAL4,        0.0
  DefineVariable  r4Turn,           REAL4,        1.0     ;Last arrow: 1 = to the right, -1 = to the left
ObjectEnd

.const
CStr szFinder0,  "Lakeside"
CStr szFinder1,  "Hillcrest"
CStr szFinder2,  "Westfield"
CStr szFinder3,  "Meadow"
align @WordSize
FinderNames     POINTER   offset szFinder0, offset szFinder1, offset szFinder2, offset szFinder3

;Shapes: x to the right, y ahead
ArrowShape      REAL4     0.0, 1.0,   0.85, -0.6,   0.0, -0.25,   -0.85, -0.6
ARROW_POINTS    equ       4
PlaneShape      REAL4     0.0, 1.0,   0.13, 0.75,   0.13, 0.35,   1.0, 0.15,   1.0, -0.12,   0.13, -0.05
                REAL4     0.09, -0.65,   0.42, -0.8,   0.42, -1.0,   0.0, -0.9
                REAL4     -0.42, -1.0,   -0.42, -0.8,   -0.09, -0.65,   -0.13, -0.05,   -1.0, -0.12,   -1.0, 0.15
                REAL4     -0.13, 0.35,   -0.13, 0.75
PLANE_POINTS    equ       18

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  WriteShadowText
; Purpose:    Write a line of text with a dark shadow.
; Arguments:  Arg1: Device context.
;             Arg2: -> Text.
;             Arg3: -> RECT.
;             Arg4: DT_xxx.
;             Arg5: Color.
; Return:     Nothing.

WriteShadowText proc uses xbx, hDC:HDC, pText:POINTER, pRect:POINTER, dFormat:DWORD, dColor:DWORD
  local Rct:RECT

  mov xbx, pRect
  s2s Rct, RECT ptr [xbx], xmm0, xmm1, xax, xcx
  invoke OffsetRect, addr Rct, 2, 2
  or dFormat, DT_SINGLELINE or DT_NOPREFIX
  invoke SetTextColor, hDC, $RGB(0, 0, 0)
  invoke DrawText, hDC, pText, -1, addr Rct, dFormat
  invoke SetTextColor, hDC, dColor
  invoke DrawText, hDC, pText, -1, pRect, dFormat
  ret
WriteShadowText endp

; ==================================================================================================
;    FlightFinder implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.Arrow
; Purpose:    Draw a yellow arrow.
; Arguments:  Arg1: x of the middle [pixel].
;             Arg2: y.
;             Arg3: Direction, 0 = up, clockwise [rad].
; Return:     Nothing.

Method FlightFinder.Arrow, uses xsi, r4X:REAL4, r4Y:REAL4, r4Angle:REAL4
  local r4Size:REAL4

  SetObject xsi
  m2m [xsi].r4MiddleX, r4X, eax
  m2m [xsi].r4MiddleY, r4Y, eax
  movss xmm0, [xsi].r4Unit
  mulss xmm0, $CReal4(20.0)
  movss r4Size, xmm0
  OCall xsi.Shape, offset ArrowShape, ARROW_POINTS, r4Angle, r4Size, FINDER_NEAR
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.DrawField
; Purpose:    Show where an airfield is: name and distance, or an arrow for the nearest one.
; Arguments:  Arg1: -> FlightGame.
;             Arg2: Number of the airfield.
; Return:     Nothing.

Method FlightFinder.DrawField, uses xbx xdi xsi, pGame:$ObjPtr(FlightGame), dField:DWORD
  local cText[64]:CHR, pField:POINTER, pName:POINTER, bNear:DWORD, r4Dist:REAL4, sdDist:SDWORD, dTenth:DWORD, dColor:DWORD
  local Point:D3Vector, Pt[4]:REAL4, r4Left:REAL4, r4Right:REAL4, r4Top:REAL4, r4Bottom:REAL4
  local r4Side:REAL4, r4Ahead:REAL4, r4X:REAL4, r4Y:REAL4, bFront:DWORD, r4Length:REAL4, pTail:POINTER, dLineColor:DWORD

  SetObject xsi
  mov xbx, pGame
  mov xdi, [xsi].pCamera
  imul eax, dField, sizeof AIRFIELD
  lea xcx, Airfields
  add xcx, xax
  mov pField, xcx
  mov eax, dField
  lea xdx, FinderNames
  m2m pName, [xdx + sizeof(POINTER)*xax], xax
  xor eax, eax
  mov xdx, pField
  .if xdx == [xbx].$Obj(FlightGame).pField
    inc eax
  .endif
  mov bNear, eax
  mov dColor, $RGB(230, 232, 240)
  .if eax != FALSE
    mov dColor, $RGB(255, 226, 130)
  .endif

  ;Distance to the middle of the runway
  fld [xdx].AIRFIELD.Pos.r4X
  fsub [xbx].$Obj(FlightGame).Plane.Pos.r4X
  fmul st(0), st(0)
  fld [xdx].AIRFIELD.Pos.r4Z
  fsub [xbx].$Obj(FlightGame).Plane.Pos.r4Z
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fstp r4Dist
  .if bNear != FALSE
    .if [xbx].$Obj(FlightGame).Plane.dWheels != 0       ;On the ground or just above the runway it is not needed
      ExitMethod
    .endif
    movss xmm0, [xbx].$Obj(FlightGame).r4Side
    andps xmm0, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(80.0)
    .if CARRY?
      movss xmm0, [xbx].$Obj(FlightGame).r4Along
      andps xmm0, OWORD ptr Mt16Abs
      subss xmm0, [xdx].AIRFIELD.r4Half
      comiss xmm0, $CReal4(150.0)
      .if CARRY?
        movss xmm0, [xbx].$Obj(FlightGame).Plane.r4Clear
        comiss xmm0, $CReal4(40.0)
        .if CARRY?
          ExitMethod
        .endif
      .endif
    .endif
  .else
    movss xmm0, r4Dist
    comiss xmm0, $CReal4(14000.0)
    .if !CARRY?
      ExitMethod
    .endif
  .endif

  ;Part of the picture where the runway can be seen
  movss xmm0, [xsi].r4Unit
  mulss xmm0, $CReal4(16.0)
  addss xmm0, [xsi].r4Margin
  movss r4Left, xmm0
  movss xmm1, [xsi].r4Wide
  subss xmm1, xmm0
  movss r4Right, xmm1
  movss xmm0, [xsi].r4High
  mulss xmm0, $CReal4(0.24)
  movss r4Top, xmm0
  movss xmm0, [xsi].r4High
  mulss xmm0, $CReal4(0.86)
  movss r4Bottom, xmm0
  .if [xbx].$Obj(FlightGame).dView == VIEW_COCKPIT      ;Above the upper edge of the panel, 8 degrees below the nose
    VMad Point, [xdi].$Obj(D3RasterCamera).Displacement, [xbx].$Obj(FlightGame).Plane.Pose.AxisZ, $CReal4(10.0)
    VMad Point, Point, [xbx].$Obj(FlightGame).Plane.Pose.AxisY, $CReal4(-1.40)
    .if $invoke(ScreenPoint, xdi, addr Point, addr Pt) != FALSE
      movss xmm0, [xsi].r4High
      mulss xmm0, $CReal4(0.34)
      maxss xmm0, Pt[4]
      minss xmm0, r4Bottom
      movss r4Bottom, xmm0
    .endif
  .endif

  mov xcx, pField
  VCopy Point, [xcx].AIRFIELD.Pos
  mov bFront, $32($invoke(ScreenPoint, xdi, addr Point, addr Pt))
  .if eax != FALSE
    movss xmm0, Pt[0]
    comiss xmm0, r4Left
    .if CARRY?
      mov bFront, FALSE
    .endif
    comiss xmm0, r4Right
    .if !CARRY?
      mov bFront, FALSE
    .endif
  .endif
  .if bNear == FALSE                                    ;Only if it is in the picture
    .if bFront == FALSE
      ExitMethod
    .endif
    movss xmm0, Pt[4]
    comiss xmm0, r4Top
    .if CARRY?
      ExitMethod
    .endif
    comiss xmm0, r4Bottom
    .if !CARRY?
      ExitMethod
    .endif
  .endif

  ;Text: 850 m, 2.4 km
  c2m pTail, $OfsCStr(""), xax
  .if bNear != FALSE && bFront == FALSE
    ;Direction of the view on the ground: ahead = d*z, side = d x z
    mov xcx, pField
    fld [xcx].AIRFIELD.Pos.r4X
    fsub [xdi].$Obj(D3RasterCamera).Displacement.r4X
    fld [xcx].AIRFIELD.Pos.r4Z
    fsub [xdi].$Obj(D3RasterCamera).Displacement.r4Z    ;dz, dx
    fld st(1)
    fmul [xdi].$Obj(D3RasterCamera).VectronZ.Vt.r4X
    fld st(1)
    fmul [xdi].$Obj(D3RasterCamera).VectronZ.Vt.r4Z
    faddp st(1), st(0)
    fstp r4Ahead                                        ;dz, dx
    fmul [xdi].$Obj(D3RasterCamera).VectronZ.Vt.r4X
    fxch st(1)
    fmul [xdi].$Obj(D3RasterCamera).VectronZ.Vt.r4Z
    fsubrp st(1), st(0)                                 ;dx*zz - dz*zx
    fstp r4Side
    movss xmm0, r4Side
    andps xmm0, OWORD ptr Mt16Abs
    movss xmm1, r4Ahead
    xorps xmm1, OWORD ptr Mt16Sign
    movss xmm2, xmm1
    mulss xmm2, $CReal4(0.18)                           ;10 degrees: almost behind the plane, keep the side
    comiss xmm0, xmm2
    .if !CARRY?
      m2m [xsi].r4Turn, r4MtOne, eax
      movss xmm2, r4Side
      xorps xmm3, xmm3
      comiss xmm2, xmm3
      .if CARRY?
        m2m [xsi].r4Turn, r4MtMinusOne, eax
      .endif
    .endif
    mulss xmm1, $CReal4(0.58)                           ;30 degrees
    comiss xmm0, xmm1
    .if CARRY?
      c2m pTail, $OfsCStr(", behind you"), xax
    .endif
  .endif
  movss xmm0, r4Dist
  comiss xmm0, $CReal4(995.0)
  .if CARRY?
    mulss xmm0, $CReal4(0.1)
    cvtss2si eax, xmm0
    imul eax, eax, 10
    mov sdDist, eax
    invoke wsprintf, addr cText, $OfsCStr("%s  %u m%s"), pName, sdDist, pTail
  .else
    mulss xmm0, $CReal4(0.01)
    cvtss2si eax, xmm0
    xor edx, edx
    mov ecx, 10
    div ecx
    mov sdDist, eax
    mov dTenth, edx
    invoke wsprintf, addr cText, $OfsCStr("%s  %u.%u km%s"), pName, sdDist, dTenth, pTail
  .endif

  .if bFront != FALSE
    m2m r4X, Pt[0], eax
    movss xmm0, Pt[4]
    comiss xmm0, r4Bottom
    .if !CARRY?                                         ;Below the picture or behind the panel
      movss xmm0, r4Bottom
      movss xmm1, [xsi].r4Unit
      mulss xmm1, $CReal4(16.0)
      subss xmm0, xmm1
      movss r4Y, xmm0
      OCall xsi.Arrow, r4X, r4Y, $CReal4(3.1415927)
      movss xmm0, r4Y
      movss xmm1, [xsi].r4Unit
      mulss xmm1, $CReal4(46.0)
      subss xmm0, xmm1
      movss r4Y, xmm0
    .else
      comiss xmm0, r4Top
      .if CARRY?                                        ;Above it
        movss xmm0, r4Top
        movss r4Y, xmm0
        OCall xsi.Arrow, r4X, r4Y, $CReal4(0.0)
        movss xmm0, r4Y
        movss xmm1, [xsi].r4Unit
        mulss xmm1, $CReal4(18.0)
        addss xmm0, xmm1
        movss r4Y, xmm0
      .else
        ;A thin line from the text to the runway
        m2m [xsi].r4MiddleX, r4X, eax
        m2m [xsi].r4MiddleY, Pt[4], eax
        m2m [xsi].r4Radius, [xsi].r4Unit, eax
        m2m r4Length, $CReal4(-24.0), eax
        .if bNear != FALSE
          m2m r4Length, $CReal4(-40.0), eax
        .endif
        OCall xsi.Line, $CReal4(0.0), r4Length, $CReal4(0.0), $CReal4(-5.0), $CReal4(3.4), FINDER_EDGE
        mov dLineColor, FINDER_OTHER
        .if bNear != FALSE
          mov dLineColor, FINDER_NEAR
        .endif
        OCall xsi.Line, $CReal4(0.0), r4Length, $CReal4(0.0), $CReal4(-6.0), $CReal4(1.6), dLineColor
        movss xmm0, r4Length
        subss xmm0, $CReal4(24.0)                       ;Height of the text
        mulss xmm0, [xsi].r4Unit
        addss xmm0, Pt[4]
        movss r4Y, xmm0
      .endif
    .endif
    OCall xsi.Label, addr cText, r4X, r4Y, dColor
    ExitMethod
  .endif

  ;Arrow at the left or right edge
  movss xmm0, [xsi].r4High
  mulss xmm0, $CReal4(0.42)
  movss r4Y, xmm0
  m2m r4X, r4Left, eax
  movss xmm0, [xsi].r4Turn
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  .if !CARRY?
    m2m r4X, r4Right, eax
  .endif
  mulss xmm0, $CReal4(1.5707963)
  movss r4Side, xmm0
  OCall xsi.Arrow, r4X, r4Y, r4Side
  movss xmm0, [xsi].r4Unit
  mulss xmm0, $CReal4(23.0)
  addss xmm0, r4Y
  movss r4Y, xmm0
  OCall xsi.Label, addr cText, r4X, r4Y, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.DrawMap
; Purpose:    Draw the map in the lower right corner.
; Arguments:  Arg1: -> FlightGame.
; Return:     Nothing.

MapPlace macro WorldX:req, WorldZ:req, MapX:req, MapY:req   ;;-1..1, y downwards
  movss xmm0, WorldX
  subss xmm0, $CReal4(-1280.0)                          ;;Middle between the airfields [m]
  divss xmm0, r4Range
  movss MapX, xmm0
  movss xmm0, $CReal4(-640.0)
  subss xmm0, WorldZ
  divss xmm0, r4Range
  movss MapY, xmm0
endm

Method FlightFinder.DrawMap, uses xbx xdi xsi, pGame:$ObjPtr(FlightGame)
  local r4Range:REAL4, r4Half:REAL4, r4X:REAL4, r4Y:REAL4, r4Left:REAL4, r4Top:REAL4, r4Side:REAL4, r4Along:REAL4, pBrush:POINTER, dLeft:DWORD
  local r4MapX:REAL4, r4MapY:REAL4, r4XA:REAL4, r4YA:REAL4, r4XB:REAL4, r4YB:REAL4, dColor:DWORD, r4Thick:REAL4, hDC:HDC, Rct:RECT, pName:POINTER
  local r4Angle:REAL4, r4Size:REAL4

  SetObject xsi
  .if [xsi].pGraphics == NULL
    ExitMethod
  .endif
  mov xbx, pGame

  ;Shown area: all airfields and the plane
  m2m r4Range, $CReal4(6800.0), eax                     ;Half of the width [m]
  movss xmm0, [xbx].$Obj(FlightGame).Plane.Pos.r4X
  subss xmm0, $CReal4(-1280.0)
  andps xmm0, OWORD ptr Mt16Abs
  movss xmm1, [xbx].$Obj(FlightGame).Plane.Pos.r4Z
  subss xmm1, $CReal4(-640.0)
  andps xmm1, OWORD ptr Mt16Abs
  maxss xmm0, xmm1
  mulss xmm0, $CReal4(1.12)
  maxss xmm0, r4Range
  minss xmm0, $CReal4(9200.0)                           ;The names need their place. Farther planes stay at the edge
  movss r4Range, xmm0

  movss xmm0, [xsi].r4Unit
  mulss xmm0, $CReal4(92.0)                             ;Half of the size
  movss r4Half, xmm0
  movss [xsi].r4Radius, xmm0
  movss xmm1, [xsi].r4Wide
  subss xmm1, [xsi].r4Margin
  subss xmm1, xmm0
  cvtss2si eax, xmm1
  cvtsi2ss xmm1, eax
  movss r4MapX, xmm1
  movss [xsi].r4MiddleX, xmm1
  subss xmm1, xmm0
  movss r4Left, xmm1
  movss xmm1, [xsi].r4High
  subss xmm1, [xsi].r4Margin
  subss xmm1, xmm0
  cvtss2si eax, xmm1
  cvtsi2ss xmm1, eax
  movss r4MapY, xmm1
  movss [xsi].r4MiddleY, xmm1
  subss xmm1, xmm0
  movss r4Top, xmm1
  addss xmm0, xmm0
  movss r4Size, xmm0
  invoke GdipCreateSolidFill, 0B0141C24h, addr pBrush   ;Dark, a little transparent
  .if eax == 0
    invoke GdipFillRectangle, [xsi].pGraphics, pBrush, r4Left, r4Top, r4Size, r4Size
    invoke GdipDeleteBrush, pBrush
  .endif
  OCall xsi.Line, $CReal4(-1.0), $CReal4(-1.0), $CReal4(1.0), $CReal4(-1.0), $CReal4(0.012), 0A0C8D0DCh
  OCall xsi.Line, $CReal4(1.0), $CReal4(-1.0), $CReal4(1.0), $CReal4(1.0), $CReal4(0.012), 0A0C8D0DCh
  OCall xsi.Line, $CReal4(1.0), $CReal4(1.0), $CReal4(-1.0), $CReal4(1.0), $CReal4(0.012), 0A0C8D0DCh
  OCall xsi.Line, $CReal4(-1.0), $CReal4(1.0), $CReal4(-1.0), $CReal4(-1.0), $CReal4(0.012), 0A0C8D0DCh
  invoke GdipSetClipRect, [xsi].pGraphics, r4Left, r4Top, r4Size, r4Size, CombineModeReplace

  ;Runways, longer than they are. The nearest one with the line of its approach
  lea xdi, Airfields
  mov dLeft, AIRFIELD_COUNT
  .while dLeft != 0
    .if xdi == [xbx].$Obj(FlightGame).pField
      m2m r4Along, $CReal4(3300.0), eax                 ;[m]
      mov dColor, 070FFE282h
      m2m r4Thick, $CReal4(0.014), eax
      OCall xsi.MapLine, xdi, r4Along, r4Range, r4Thick, dColor
      mov dColor, FINDER_NEAR
    .else
      mov dColor, FINDER_OTHER
    .endif
    movss xmm0, [xdi].AIRFIELD.r4Half
    mulss xmm0, $CReal4(1.7)
    movss r4Along, xmm0
    m2m r4Thick, $CReal4(0.05), eax
    OCall xsi.MapLine, xdi, r4Along, r4Range, r4Thick, dColor
    add xdi, sizeof AIRFIELD
    dec dLeft
  .endw

  ;Names
  invoke GdipFlush, [xsi].pGraphics, FlushIntentionSync
  mov xdi, [xsi].pCamera
  m2m hDC, [xdi].$Obj(D3RasterCamera).hDC, xax
  invoke SelectObject, hDC, [xsi].hMapFont
  mov dLeft, 0
  .while dLeft < AIRFIELD_COUNT
    imul eax, dLeft, sizeof AIRFIELD
    lea xdi, Airfields
    add xdi, xax
    MapPlace [xdi].AIRFIELD.Pos.r4X, [xdi].AIRFIELD.Pos.r4Z, r4X, r4Y
    movss xmm0, r4X
    maxss xmm0, $CReal4(-0.64)                          ;The name stays in the map
    minss xmm0, $CReal4(0.64)
    mulss xmm0, r4Half
    addss xmm0, r4MapX
    cvtss2si eax, xmm0
    mov Rct.left, eax
    mov Rct.right, eax
    movss xmm0, r4Half
    cvtss2si eax, xmm0
    sub Rct.left, eax
    add Rct.right, eax
    movss xmm0, r4Y
    comiss xmm0, $CReal4(0.68)
    .if CARRY?
      addss xmm0, $CReal4(0.12)                         ;Below the runway
    .else
      subss xmm0, $CReal4(0.30)                         ;No place there: above it
    .endif
    mulss xmm0, r4Half
    addss xmm0, r4MapY
    cvtss2si eax, xmm0
    mov Rct.top, eax
    add eax, 100                                        ;More than the height of the text
    mov Rct.bottom, eax
    mov eax, dLeft
    lea xcx, FinderNames
    m2m pName, [xcx + sizeof(POINTER)*xax], xdx
    mov dColor, $RGB(214, 218, 228)
    .if xdi == [xbx].$Obj(FlightGame).pField
      mov dColor, $RGB(255, 226, 130)
    .endif
    invoke WriteShadowText, hDC, pName, addr Rct, DT_CENTER or DT_TOP, dColor
    inc dLeft
  .endw
  movss xmm0, r4Left
  cvtss2si eax, xmm0
  mov Rct.left, eax
  movss xmm0, r4Size
  cvtss2si ecx, xmm0
  add eax, ecx
  mov Rct.right, eax
  movss xmm0, r4Top
  cvtss2si eax, xmm0
  mov Rct.top, eax
  add eax, 100                                          ;More than the height of the text
  mov Rct.bottom, eax
  invoke WriteShadowText, hDC, $OfsCStr("N"), addr Rct, DT_CENTER or DT_TOP, $RGB(214, 218, 228)
  invoke GdiFlush

  ;Plane
  MapPlace [xbx].$Obj(FlightGame).Plane.Pos.r4X, [xbx].$Obj(FlightGame).Plane.Pos.r4Z, r4X, r4Y
  movss xmm0, r4X
  maxss xmm0, $CReal4(-0.92)
  minss xmm0, $CReal4(0.92)
  mulss xmm0, r4Half
  addss xmm0, r4MapX
  movss [xsi].r4MiddleX, xmm0
  movss xmm0, r4Y
  maxss xmm0, $CReal4(-0.92)
  minss xmm0, $CReal4(0.92)
  mulss xmm0, r4Half
  addss xmm0, r4MapY
  movss [xsi].r4MiddleY, xmm0
  movss xmm0, [xsi].r4Unit
  mulss xmm0, $CReal4(10.0)
  movss r4Size, xmm0
  OCall xsi.Shape, offset PlaneShape, PLANE_POINTS, [xbx].$Obj(FlightGame).Plane.r4Yaw, r4Size, 0FFFFFFFFh
  invoke GdipResetClip, [xsi].pGraphics
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.DrawMarkers
; Purpose:    Draw the markers of all airfields, the nearest one last.
; Arguments:  Arg1: -> FlightGame.
; Return:     Nothing.

Method FlightFinder.DrawMarkers, uses xbx xdi xsi, pGame:$ObjPtr(FlightGame)
  local dNear:DWORD

  SetObject xsi
  .if [xsi].pGraphics == NULL
    ExitMethod
  .endif
  mov xdi, pGame
  mov dNear, 0
  xor ebx, ebx
  .while ebx < AIRFIELD_COUNT
    imul eax, ebx, sizeof AIRFIELD
    lea xcx, Airfields
    add xcx, xax
    .if xcx == [xdi].$Obj(FlightGame).pField
      mov dNear, ebx
    .else
      OCall xsi.DrawField, xdi, ebx
    .endif
    inc ebx
  .endw
  OCall xsi.DrawField, xdi, dNear
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.Finish
; Purpose:    End the drawing.
; Arguments:  None.
; Return:     Nothing.

Method FlightFinder.Finish, uses xsi
  SetObject xsi
  .if [xsi].pGraphics != NULL
    invoke GdipDeleteGraphics, [xsi].pGraphics
    m2z [xsi].pGraphics
  .endif
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.Label
; Purpose:    Write a text in the picture. It does not leave it.
; Arguments:  Arg1: -> Text.
;             Arg2: x of the middle [pixel].
;             Arg3: Upper edge.
;             Arg4: Color.
; Return:     Nothing.

Method FlightFinder.Label, uses xdi xsi, pText:POINTER, r4X:REAL4, r4Y:REAL4, dColor:DWORD
  local hDC:HDC, Rct:RECT, dWidth:DWORD, sdLeft:SDWORD

  SetObject xsi
  invoke GdipFlush, [xsi].pGraphics, FlushIntentionSync
  mov xdi, [xsi].pCamera
  m2m hDC, [xdi].$Obj(D3RasterCamera).hDC, xax
  invoke SelectObject, hDC, [xsi].hTextFont
  invoke SetRectEmpty, addr Rct
  invoke DrawText, hDC, pText, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
  mov eax, Rct.right
  mov dWidth, eax
  cvtsi2ss xmm1, eax
  mulss xmm1, r4MtHalf
  movss xmm0, r4X
  subss xmm0, xmm1
  maxss xmm0, [xsi].r4Margin
  movss xmm2, [xsi].r4Wide
  subss xmm2, [xsi].r4Margin
  subss xmm2, xmm1
  subss xmm2, xmm1
  minss xmm0, xmm2
  cvtss2si eax, xmm0
  mov Rct.left, eax
  add eax, dWidth
  mov Rct.right, eax
  movss xmm0, r4Y
  cvtss2si eax, xmm0
  add Rct.bottom, eax
  mov Rct.top, eax
  invoke WriteShadowText, hDC, pText, addr Rct, DT_LEFT or DT_TOP or DT_NOCLIP, dColor
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.MapLine
; Purpose:    Draw a line along a runway in the map.
; Arguments:  Arg1: -> AIRFIELD.
;             Arg2: Half of the length [m].
;             Arg3: Half of the width of the map [m].
;             Arg4: Width of the line, 1 = half of the map.
;             Arg5: Color.
; Return:     Nothing.

Method FlightFinder.MapLine, uses xsi, pField:POINTER, r4Along:REAL4, r4Range:REAL4, r4Thick:REAL4, dColor:DWORD
  local r4X:REAL4, r4Z:REAL4, r4XA:REAL4, r4YA:REAL4, r4XB:REAL4, r4YB:REAL4, r4Back:REAL4

  SetObject xsi
  invoke FieldPlace, pField, $CReal4(0.0), r4Along
  movss r4X, xmm0
  movss r4Z, xmm1
  MapPlace r4X, r4Z, r4XA, r4YA
  movss xmm0, r4Along
  xorps xmm0, OWORD ptr Mt16Sign
  movss r4Back, xmm0
  invoke FieldPlace, pField, $CReal4(0.0), r4Back
  movss r4X, xmm0
  movss r4Z, xmm1
  MapPlace r4X, r4Z, r4XB, r4YB
  OCall xsi.Line, r4XA, r4YA, r4XB, r4YB, r4Thick, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.Prepare
; Purpose:    Begin the drawing. The owner has set the variables before.
; Arguments:  None.
; Return:     Nothing. pGraphics = NULL if it failed.

Method FlightFinder.Prepare, uses xdi xsi
  SetObject xsi
  m2z [xsi].pGraphics
  mov xdi, [xsi].pCamera
  .if [xsi].xToken == 0 || xdi == NULL
    ExitMethod
  .endif
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeX
  movss [xsi].r4Wide, xmm0
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeY
  movss [xsi].r4High, xmm0
  invoke GdiFlush
  invoke SetBkMode, [xdi].$Obj(D3RasterCamera).hDC, TRANSPARENT
  invoke GdipCreateFromHDC, [xdi].$Obj(D3RasterCamera).hDC, addr [xsi].pGraphics
  .if eax != 0
    m2z [xsi].pGraphics
    ExitMethod
  .endif
  invoke GdipSetSmoothingMode, [xsi].pGraphics, SmoothingModeAntiAlias
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightFinder.Shape
; Purpose:    Draw a turned shape with a dark edge around r4MiddleX, r4MiddleY.
; Arguments:  Arg1: -> Points, 2 REAL4 each. x to the right, y ahead.
;             Arg2: Number of points, not more than 20.
;             Arg3: Direction, 0 = up, clockwise [rad].
;             Arg4: Size [pixel].
;             Arg5: Color, AARRGGBBh.
; Return:     Nothing.

Method FlightFinder.Shape, uses xbx xdi xsi, pPoints:POINTER, dCount:DWORD, r4Angle:REAL4, r4Size:REAL4, dColor:DWORD
  local Points[20]:GPOINT, r4Sine:REAL4, r4Cosine:REAL4, pBrush:POINTER, pPen:POINTER, dLeft:DWORD, r4Edge:REAL4

  SetObject xsi
  SinCos r4Angle, r4Sine, r4Cosine
  mov xbx, pPoints
  lea xdi, Points
  m2m dLeft, dCount, eax
  .while dLeft != 0
    movss xmm0, REAL4 ptr [xbx]
    mulss xmm0, r4Cosine
    movss xmm1, REAL4 ptr [xbx + 4]
    mulss xmm1, r4Sine
    addss xmm0, xmm1
    mulss xmm0, r4Size
    addss xmm0, [xsi].r4MiddleX
    movss [xdi].GPOINT.r4X, xmm0
    movss xmm0, REAL4 ptr [xbx]
    mulss xmm0, r4Sine
    movss xmm1, REAL4 ptr [xbx + 4]
    mulss xmm1, r4Cosine
    subss xmm0, xmm1
    mulss xmm0, r4Size
    addss xmm0, [xsi].r4MiddleY
    movss [xdi].GPOINT.r4Y, xmm0
    add xbx, 2*sizeof(REAL4)
    add xdi, sizeof GPOINT
    dec dLeft
  .endw
  movss xmm0, [xsi].r4Unit
  mulss xmm0, $CReal4(2.4)
  movss r4Edge, xmm0
  invoke GdipCreatePen1, FINDER_EDGE, r4Edge, UnitPixel, addr pPen
  .if eax == 0
    invoke GdipDrawPolygon, [xsi].pGraphics, pPen, addr Points, dCount
    invoke GdipDeletePen, pPen
  .endif
  invoke GdipCreateSolidFill, dColor, addr pBrush
  .if eax == 0
    invoke GdipFillPolygon, [xsi].pGraphics, pBrush, addr Points, dCount, FillModeAlternate
    invoke GdipDeleteBrush, pBrush
  .endif
MethodEnd
