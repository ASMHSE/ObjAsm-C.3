; ==================================================================================================
; Title:      NeoLevel.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoLevel objects.
; Notes:      Version C.1.0, January 2027
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoLevelClass, "OAC_NeoLevel"
else
  externdef szNeoLevelClass:CHR                            ;Defined in the object library
endif

DEF_NEOLEVEL          textequ <DEF_NEOCONTROL>

;Shape (dShape)
NLS_DROP              equ   0
NLS_TANK              equ   1
NLS_BATTERY           equ   2


; --------------------------------------------------------------------------------------------------
; Object:     NeoLevel
; Purpose:    Show a value as the level of a drop, a tank or a battery.
; Notes:      - Options besides those of NeoIndicator:
;                 shape=drop        drop, tank or battery
;             - Only the tank has a scale. The limit is a line in the tank or the battery.
;             - A battery that is wider than high lies.
;             - Dialog resource:
;                 CONTROL "Humidity|unit=%; zones=30 warning Dry, 100 accent Fine", ID, \
;                         "OAC_NeoLevel", 0, x, y, w, h

Object NeoLevel, NeoLevelID, NeoIndicator
  RedefineMethod    PaintBody
  RedefineMethod    SetOption,        PSTRING, PSTRING
  StaticMethod      Startup
  RedefineMethod    WndProc,          DWORD, WPARAM, LPARAM

  Private
  StaticMethod      DrawBody,         REAL4, REAL4, REAL4, COLORREF
  StaticMethod      DrawDrop,         REAL4, REAL4, COLORREF, DWORD
  StaticMethod      DrawScale
  PrivateEnd

  DefineVariable    dShape,           DWORD,      NLS_DROP

  ;Set by PaintBody, the shape
  DefineVariable    r4X,              REAL4,      0.0
  DefineVariable    r4Y,              REAL4,      0.0
  DefineVariable    r4W,              REAL4,      0.0
  DefineVariable    r4H,              REAL4,      0.0
  DefineVariable    r4Inner,          REAL4,      0.0   ;Distance of the liquid from the edge

  RedefineVariable  pClassName,       offset szNeoLevelClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NLV_CURVE             equ   14                          ;Lines of a side of the drop
NLV_ARC               equ   28                          ;Lines of its round part

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoLevel.DrawBody
; Purpose:    Fill the shape.
; Arguments:  Arg1: Offset X.
;             Arg2: Offset Y.
;             Arg3: Distance from the edge.
;             Arg4: Color.
; Return:     Nothing.


Method NeoLevel.DrawBody, uses xsi, r4OffX:REAL4, r4OffY:REAL4, r4Inset:REAL4, dColor:COLORREF
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4
  local r4Radius:REAL4

  SetObject xsi
  .if [xsi].dShape == NLS_DROP
    OCall xsi.DrawDrop, r4OffX, r4OffY, dColor, FALSE
  .else
    fld $CReal4(10.0)
    fmul [xsi].r4Unit
    fstp r4Radius
    .if [xsi].dShape == NLS_BATTERY
      fld $CReal4(6.0)
      fmul [xsi].r4Unit
      fstp r4Radius
    .endif
    ;r4Radius = max(r4Radius - r4Inset, 2*xsi.r4Unit)
    fld r4Radius
    fsub r4Inset
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4Radius
    ;r4T1 = xsi.r4X + r4OffX + r4Inset
    fld [xsi].r4X
    fadd r4OffX
    fadd r4Inset
    fstp r4T1
    ;r4T2 = xsi.r4Y + r4OffY + r4Inset
    fld [xsi].r4Y
    fadd r4OffY
    fadd r4Inset
    fstp r4T2
    ;r4T3 = xsi.r4W - 2*r4Inset
    fld $CReal4(2.0)
    fmul r4Inset
    fsubr [xsi].r4W
    fstp r4T3
    ;r4T4 = xsi.r4H - 2*r4Inset
    fld $CReal4(2.0)
    fmul r4Inset
    fsubr [xsi].r4H
    fstp r4T4
    OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4Radius, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLevel.DrawDrop
; Purpose:    Draw a drop. It is 84 wide and 124 high, in its own units.
; Arguments:  Arg1: Offset X.
;             Arg2: Offset Y.
;             Arg3: Color.
;             Arg4: TRUE = only its outline.
; Return:     Nothing.


Method NeoLevel.DrawDrop, uses xbx xdi xsi, r4OffX:REAL4, r4OffY:REAL4, dColor:COLORREF, dOutline:DWORD
  local Points[NEO_IND_POINTS]:PXC_POINT, r4Unit:REAL4, r4MidX:REAL4, r4Top:REAL4, r4T:REAL4, r4R:REAL4
  local r4PX:REAL4, r4PY:REAL4, r4Line:REAL4, dIndex:DWORD

  SetObject xsi
  fld [xsi].r4H
  fdiv $CReal4(124.0)
  fstp r4Unit
  ;r4MidX = xsi.r4X + 0.5*xsi.r4W + r4OffX
  fld $CReal4(0.5)
  fmul [xsi].r4W
  fadd [xsi].r4X
  fadd r4OffX
  fstp r4MidX
  fld [xsi].r4Y
  fadd r4OffY
  fstp r4Top
  ;Right side downwards, left side in the mirror, both curves go from (0, 0) to (42, 82)
  m2z dIndex
  lea xdi, Points
  lea xbx, Points[(2*NLV_CURVE + NLV_ARC - 1)*sizeof(PXC_POINT)]
  .while dIndex <= NLV_CURVE
    fild dIndex
    fdiv $CReal4(14.0)
    fstp r4T
    fld1
    fsub r4T
    fstp r4R
    ;r4PX = r4Unit*r4T*(12*r4R*r4R + 126*r4R*r4T + 42*r4T*r4T)
    fld r4Unit
    fmul r4T
    fld $CReal4(12.0)
    fmul r4R
    fmul r4R
    fld $CReal4(126.0)
    fmul r4R
    fmul r4T
    faddp st(1), st(0)
    fld $CReal4(42.0)
    fmul r4T
    fmul r4T
    faddp st(1), st(0)
    fmulp st(1), st(0)
    fstp r4PX
    ;r4PY = r4Unit*r4T*(42*r4R*r4R + 150*r4R*r4T + 82*r4T*r4T)
    fld r4Unit
    fmul r4T
    fld $CReal4(42.0)
    fmul r4R
    fmul r4R
    fld $CReal4(150.0)
    fmul r4R
    fmul r4T
    faddp st(1), st(0)
    fld $CReal4(82.0)
    fmul r4T
    fmul r4T
    faddp st(1), st(0)
    fmulp st(1), st(0)
    fstp r4PY
    fld r4MidX
    fadd r4PX
    fstp [xdi].PXC_POINT.x
    fld r4Top
    fadd r4PY
    fstp [xdi].PXC_POINT.y
    .if dIndex != 0 && dIndex != NLV_CURVE
      fld r4MidX
      fsub r4PX
      fstp [xbx].PXC_POINT.x
      fld r4Top
      fadd r4PY
      fstp [xbx].PXC_POINT.y
      sub xbx, sizeof(PXC_POINT)
    .endif
    add xdi, sizeof(PXC_POINT)
    inc dIndex
  .endw
  ;Half circle from the right to the left side
  fld $CReal4(42.0)
  fmul r4Unit
  fstp r4R
  ;r4PY = r4Top + 82*r4Unit
  fld $CReal4(82.0)
  fmul r4Unit
  fadd r4Top
  fstp r4PY
  mov dIndex, 1
  .while dIndex <= NLV_ARC
    fild dIndex
    fmul $CReal4(0.112199474)
    fstp r4T
    ;xdi.PXC_POINT.x = r4MidX + r4R*cos(r4T)
    fld r4T
    fcos
    fmul r4R
    fadd r4MidX
    fstp [xdi].PXC_POINT.x
    ;xdi.PXC_POINT.y = r4PY + r4R*sin(r4T)
    fld r4T
    fsin
    fmul r4R
    fadd r4PY
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    inc dIndex
  .endw
  .if dOutline == FALSE
    OCall xsi.DrawShape, addr Points, 2*NLV_CURVE + NLV_ARC, dColor
  .else
    ;Close it. PixelCanvas: x.0 = center of a pixel
    m2m Points[(2*NLV_CURVE + NLV_ARC)*sizeof(PXC_POINT)].x, Points.x, eax
    m2m Points[(2*NLV_CURVE + NLV_ARC)*sizeof(PXC_POINT)].y, Points.y, eax
    lea xdi, Points
    mov ebx, 2*NLV_CURVE + NLV_ARC + 1
    .while ebx != 0
      fld [xdi].PXC_POINT.x
      fsub $CReal4(0.5)
      fstp [xdi].PXC_POINT.x
      fld [xdi].PXC_POINT.y
      fsub $CReal4(0.5)
      fstp [xdi].PXC_POINT.y
      add xdi, sizeof(PXC_POINT)
      dec ebx
    .endw
    fld $CReal4(1.5)
    fmul [xsi].r4Unit
    fstp r4Line
    or dColor, 0FF000000h
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Points, 2*NLV_CURVE + NLV_ARC + 1, \
          r4Line, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLevel.DrawScale
; Purpose:    Draw the marks and the numbers of the tank.
; Arguments:  None.
; Return:     Nothing.


Method NeoLevel.DrawScale, uses xsi
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4, r4T5:REAL4
  local r8Step:REAL8, r8Mark:REAL8, r8End:REAL8, r4Pos:REAL4, r4Side:REAL4, cText[40]:CHR

  SetObject xsi
  OCall xsi.GetStep
  fstp r8Step
  ;r8End = xsi.r8Max + 0.0001*r8Step
  fld $CReal4(0.0001)
  fmul r8Step
  fadd [xsi].r8Max
  fstp r8End
  fld [xsi].r8Min
  fstp r8Mark
  fld [xsi].r4X
  fadd [xsi].r4W
  fstp r4Side
  .while TRUE
    ;r8Mark > r8End
    fld r8Mark
    fld r8End
    fcomip st(0), st(1)
    fstp st(0)
    .break .if CARRY?
    OCall xsi.GetPart, addr r8Mark
    fstp r4Pos
    ;r4Pos = xsi.r4Y + xsi.r4H - xsi.r4Inner - r4Pos*(xsi.r4H - 2*xsi.r4Inner)
    fld [xsi].r4Y
    fadd [xsi].r4H
    fsub [xsi].r4Inner
    fld $CReal4(2.0)
    fmul [xsi].r4Inner
    fsubr [xsi].r4H
    fmul r4Pos
    fsubp st(1), st(0)
    fstp r4Pos
    ;r4T1 = r4Side + 3*xsi.r4Unit
    fld $CReal4(3.0)
    fmul [xsi].r4Unit
    fadd r4Side
    fstp r4T1
    ;r4T2 = r4Pos - 0.6*xsi.r4Unit
    fld $CReal4(0.6)
    fmul [xsi].r4Unit
    fsubr r4Pos
    fstp r4T2
    fld $CReal4(6.0)
    fmul [xsi].r4Unit
    fstp r4T3
    fld $CReal4(1.25)
    fmul [xsi].r4Unit
    fstp r4T4
    fldz
    fstp r4T5
    OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrText
    .if [xsi].dNumbers != FALSE
      OCall xsi.FormatMark, addr r8Mark, addr cText
      ;r4T1 = r4Side + 12*xsi.r4Unit
      fld $CReal4(12.0)
      fmul [xsi].r4Unit
      fadd r4Side
      fstp r4T1
      fld $CReal4(12.0)
      fmul [xsi].r4Unit
      fstp r4T2
      OCall xsi.DrawString, addr cText, r4T1, r4Pos, r4T2, [xsi].dClrText, NIA_LEFT
    .endif
    fld r8Mark
    fadd r8Step
    fstp r8Mark
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLevel.PaintBody
; Purpose:    Paint the shape, the liquid and the texts.
; Arguments:  None.
; Return:     Nothing.


Method NeoLevel.PaintBody, uses xbx xdi xsi
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4, r4T5:REAL4
  local r4Margin:REAL4, r4Head:REAL4, r4RoomW:REAL4, r4RoomH:REAL4, r4Work:REAL4, r4Part:REAL4
  local r4TextX:REAL4, r4TextY:REAL4, r4NameY:REAL4, r4Size:REAL4, r4Small:REAL4, r4OffX:REAL4, r4OffY:REAL4
  local Liquid:RECT, dColor:COLORREF, dClrOn:COLORREF, dLying:DWORD, dPass:DWORD, pZoneName:POINTER
  local hSaved:DWORD, cText[80]:CHR, cTitle[128]:CHR

  SetObject xsi
  m2z dLying
  m2z pZoneName
  OCall xsi.GetLabel, addr cText
  .if [xsi].dTextMode == NIT_BOTH
    OCall xsi.GetZone, addr [xsi].r8Value
    .if xax != NULL
      lea xcx, [xax].NEO_ZONE.cName
      mov pZoneName, xcx
    .endif
  .endif
  invoke GetWindowText, [xsi].hWnd, addr cTitle, lengthof cTitle

  ;Room
  fld $CReal4(8.0)
  fmul [xsi].r4Unit
  fstp r4Margin
  fld r4Margin
  fstp r4Head
  .if cTitle != 0
    ;r4Head = r4Head + 20*xsi.r4Unit
    fld $CReal4(20.0)
    fmul [xsi].r4Unit
    fadd r4Head
    fstp r4Head
  .endif
  ;r4RoomW = xsi.r4Width - 2*r4Margin
  fld $CReal4(2.0)
  fmul r4Margin
  fsubr [xsi].r4Width
  fstp r4RoomW
  ;r4RoomH = xsi.r4Height - r4Margin - r4Head
  fld [xsi].r4Height
  fsub r4Margin
  fsub r4Head
  fstp r4RoomH
  fld r4Margin
  fstp [xsi].r4X
  fld r4Head
  fstp [xsi].r4Y
  fld r4RoomW
  fstp [xsi].r4W
  fld r4RoomH
  fstp [xsi].r4H
  fld $CReal4(4.0)
  fmul [xsi].r4Unit
  fstp [xsi].r4Inner

  ;Shape
  .if [xsi].dShape == NLS_DROP
    fldz
    fstp [xsi].r4Inner
    ;r4Work = min(r4RoomW/84, r4RoomH/124)
    fld r4RoomW
    fdiv $CReal4(84.0)
    fld r4RoomH
    fdiv $CReal4(124.0)
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r4Work
    fld $CReal4(84.0)
    fmul r4Work
    fstp [xsi].r4W
    fld $CReal4(124.0)
    fmul r4Work
    fstp [xsi].r4H
    ;xsi.r4X = 0.5*(xsi.r4Width - xsi.r4W)
    fld [xsi].r4Width
    fsub [xsi].r4W
    fmul $CReal4(0.5)
    fstp [xsi].r4X
    ;xsi.r4Y = r4Head + 0.5*(r4RoomH - xsi.r4H)
    fld r4RoomH
    fsub [xsi].r4H
    fmul $CReal4(0.5)
    fadd r4Head
    fstp [xsi].r4Y
  .elseif [xsi].dShape == NLS_TANK
    .if [xsi].dTicks != FALSE
      ;xsi.r4W = r4RoomW - 36*xsi.r4Unit
      fld $CReal4(36.0)
      fmul [xsi].r4Unit
      fsubr r4RoomW
      fstp [xsi].r4W
    .endif
  .else
    ;r4RoomW >= r4RoomH
    fld r4RoomH
    fld r4RoomW
    fcomip st(0), st(1)
    fstp st(0)
    .if !CARRY?
      mov dLying, TRUE
      ;xsi.r4H = min(r4RoomH, 0.5*r4RoomW)
      fld r4RoomH
      fld $CReal4(0.5)
      fmul r4RoomW
      fcomi st(0), st(1)
      fcmovnbe st(0), st(1)
      fstp st(1)
      fstp [xsi].r4H
      ;xsi.r4Y = r4Head + 0.5*(r4RoomH - xsi.r4H)
      fld r4RoomH
      fsub [xsi].r4H
      fmul $CReal4(0.5)
      fadd r4Head
      fstp [xsi].r4Y
      ;xsi.r4W = r4RoomW - 7*xsi.r4Unit
      fld $CReal4(7.0)
      fmul [xsi].r4Unit
      fsubr r4RoomW
      fstp [xsi].r4W
      ;r4T1 = xsi.r4X + xsi.r4W + xsi.r4Unit
      fld [xsi].r4X
      fadd [xsi].r4W
      fadd [xsi].r4Unit
      fstp r4T1
      ;r4T2 = xsi.r4Y + 0.3*xsi.r4H
      fld $CReal4(0.3)
      fmul [xsi].r4H
      fadd [xsi].r4Y
      fstp r4T2
      fld $CReal4(5.0)
      fmul [xsi].r4Unit
      fstp r4T3
      fld $CReal4(0.4)
      fmul [xsi].r4H
      fstp r4T4
      fld $CReal4(2.0)
      fmul [xsi].r4Unit
      fstp r4T5
      OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrEdge
    .else
      ;xsi.r4W = min(r4RoomW, 0.5*r4RoomH)
      fld r4RoomW
      fld $CReal4(0.5)
      fmul r4RoomH
      fcomi st(0), st(1)
      fcmovnbe st(0), st(1)
      fstp st(1)
      fstp [xsi].r4W
      ;xsi.r4X = r4Margin + 0.5*(r4RoomW - xsi.r4W)
      fld r4RoomW
      fsub [xsi].r4W
      fmul $CReal4(0.5)
      fadd r4Margin
      fstp [xsi].r4X
      ;xsi.r4Y = r4Head + 7*xsi.r4Unit
      fld $CReal4(7.0)
      fmul [xsi].r4Unit
      fadd r4Head
      fstp [xsi].r4Y
      ;xsi.r4H = r4RoomH - 7*xsi.r4Unit
      fld $CReal4(7.0)
      fmul [xsi].r4Unit
      fsubr r4RoomH
      fstp [xsi].r4H
      ;r4T1 = xsi.r4X + 0.3*xsi.r4W
      fld $CReal4(0.3)
      fmul [xsi].r4W
      fadd [xsi].r4X
      fstp r4T1
      fld r4Head
      fadd [xsi].r4Unit
      fstp r4T2
      fld $CReal4(0.4)
      fmul [xsi].r4W
      fstp r4T3
      fld $CReal4(5.0)
      fmul [xsi].r4Unit
      fstp r4T4
      fld $CReal4(2.0)
      fmul [xsi].r4Unit
      fstp r4T5
      OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrEdge
    .endif
  .endif
  .if [xsi].dShape != NLS_DROP
    fldz
    fstp r4T1
    fldz
    fstp r4T2
    fldz
    fstp r4T3
    OCall xsi.DrawBody, r4T1, r4T2, r4T3, [xsi].dClrEdge
    fldz
    fstp r4T1
    fldz
    fstp r4T2
    fld $CReal4(1.5)
    fmul [xsi].r4Unit
    fstp r4T3
    OCall xsi.DrawBody, r4T1, r4T2, r4T3, [xsi].dClrFace
  .else
    fldz
    fstp r4T1
    fldz
    fstp r4T2
    fldz
    fstp r4T3
    OCall xsi.DrawBody, r4T1, r4T2, r4T3, [xsi].dClrFace
  .endif

  ;Box of the liquid
  OCall xsi.GetPart, addr [xsi].r8Shown
  fstp r4Part
  fld [xsi].r4X
  fsub $CReal4(1.0)
  fistp Liquid.left
  fld [xsi].r4Y
  fsub $CReal4(1.0)
  fistp Liquid.top
  ;Liquid.right = xsi.r4X + xsi.r4W + 1
  fld [xsi].r4X
  fadd [xsi].r4W
  fadd $CReal4(1.0)
  fistp Liquid.right
  ;Liquid.bottom = xsi.r4Y + xsi.r4H + 1
  fld [xsi].r4Y
  fadd [xsi].r4H
  fadd $CReal4(1.0)
  fistp Liquid.bottom
  .if dLying != FALSE
    ;Liquid.right = xsi.r4X + xsi.r4Inner + r4Part*(xsi.r4W - 2*xsi.r4Inner)
    fld [xsi].r4X
    fadd [xsi].r4Inner
    fld $CReal4(2.0)
    fmul [xsi].r4Inner
    fsubr [xsi].r4W
    fmul r4Part
    faddp st(1), st(0)
    fistp Liquid.right
  .else
    ;Liquid.top = xsi.r4Y + xsi.r4H - xsi.r4Inner - r4Part*(xsi.r4H - 2*xsi.r4Inner)
    fld [xsi].r4Y
    fadd [xsi].r4H
    fsub [xsi].r4Inner
    fld $CReal4(2.0)
    fmul [xsi].r4Inner
    fsubr [xsi].r4H
    fmul r4Part
    fsubp st(1), st(0)
    fistp Liquid.top
  .endif
  mov dColor, $32($OCall(xsi.GetValueColor, addr [xsi].r8Shown))
  ;r4Part > 0
  fld r4Part
  fldz
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    OCall [xsi].Canvas::PixelCanvas.PushClip, addr Liquid
    .if eax != FALSE
      ;The origin is the corner of Liquid now
      fild Liquid.left
      fchs
      fstp r4OffX
      fild Liquid.top
      fchs
      fstp r4OffY
      OCall xsi.DrawBody, r4OffX, r4OffY, [xsi].r4Inner, dColor
      OCall [xsi].Canvas::PixelCanvas.PopClip
    .endif
  .endif
  .if [xsi].dShape == NLS_DROP
    fldz
    fstp r4T1
    fldz
    fstp r4T2
    OCall xsi.DrawDrop, r4T1, r4T2, [xsi].dClrEdge, TRUE
  .endif

  ;Title above the shape
  ;r4T1 = xsi.r4X + 0.5*xsi.r4W
  fld $CReal4(0.5)
  fmul [xsi].r4W
  fadd [xsi].r4X
  fstp r4T1
  ;r4T2 = r4Margin + 8*xsi.r4Unit
  fld $CReal4(8.0)
  fmul [xsi].r4Unit
  fadd r4Margin
  fstp r4T2
  fld $CReal4(13.0)
  fmul [xsi].r4Unit
  fstp r4T3
  OCall xsi.DrawString, addr cTitle, r4T1, r4T2, r4T3, [xsi].dClrDim, NIA_CENTER

  ;Texts: once for the empty part, once for the liquid
  ;r4Size = min(min(0.26*xsi.r4W, 0.5*xsi.r4H), 30*xsi.r4Unit)
  fld $CReal4(0.26)
  fmul [xsi].r4W
  fld $CReal4(0.5)
  fmul [xsi].r4H
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fld $CReal4(30.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fstp r4Size
  fld $CReal4(0.84)
  fmul [xsi].r4W
  fstp r4T1
  OCall xsi.FitSize, addr cText, r4Size, r4T1, NIA_BOLD
  fstp r4Size
  ;r4Small = max(0.5*r4Size, 9*xsi.r4Unit)
  fld $CReal4(0.5)
  fmul r4Size
  fld $CReal4(9.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fstp r4Small
  ;r4TextX = xsi.r4X + 0.5*xsi.r4W
  fld $CReal4(0.5)
  fmul [xsi].r4W
  fadd [xsi].r4X
  fstp r4TextX
  ;r4TextY = xsi.r4Y + 0.5*xsi.r4H
  fld $CReal4(0.5)
  fmul [xsi].r4H
  fadd [xsi].r4Y
  fstp r4TextY
  .if [xsi].dShape == NLS_DROP
    ;r4TextY = xsi.r4Y + 0.64*xsi.r4H
    fld $CReal4(0.64)
    fmul [xsi].r4H
    fadd [xsi].r4Y
    fstp r4TextY
  .endif
  .if pZoneName != NULL && [xsi].dShape != NLS_DROP
    ;Both lines in the middle
    ;r4Size = min(r4Size, 0.42*xsi.r4H)
    fld r4Size
    fld $CReal4(0.42)
    fmul [xsi].r4H
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r4Size
    ;r4Small = max(0.5*r4Size, 9*xsi.r4Unit)
    fld $CReal4(0.5)
    fmul r4Size
    fld $CReal4(9.0)
    fmul [xsi].r4Unit
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4Small
    ;r4TextY = r4TextY - 0.5*r4Small
    fld $CReal4(0.5)
    fmul r4Small
    fsubr r4TextY
    fstp r4TextY
  .endif
  ;r4NameY = r4TextY + 0.5*(r4Size + r4Small)
  fld r4Size
  fadd r4Small
  fmul $CReal4(0.5)
  fadd r4TextY
  fstp r4NameY
  mov eax, dColor
  OCall xsi.GetTextOn, eax
  mov dClrOn, eax
  .if [xsi].dCtlState & NEOS_DISABLED
    m2m dClrOn, [xsi].dClrText, eax
  .endif
  m2z dPass
  .while dPass < 2
    mov hSaved, $32($invoke(SaveDC, [xsi].Canvas.hDC))
    .if dPass == 0
      invoke ExcludeClipRect, [xsi].Canvas.hDC, Liquid.left, Liquid.top, Liquid.right, Liquid.bottom
      mov ebx, [xsi].dClrText
    .else
      invoke IntersectClipRect, [xsi].Canvas.hDC, Liquid.left, Liquid.top, Liquid.right, Liquid.bottom
      mov ebx, dClrOn
    .endif
    OCall xsi.DrawString, addr cText, r4TextX, r4TextY, r4Size, ebx, NIA_CENTER or NIA_BOLD
    .if pZoneName != NULL
      OCall xsi.DrawString, pZoneName, r4TextX, r4NameY, r4Small, ebx, NIA_CENTER
    .endif
    invoke RestoreDC, [xsi].Canvas.hDC, hSaved
    inc dPass
  .endw

  .if [xsi].dShape == NLS_TANK && [xsi].dTicks != FALSE
    OCall xsi.DrawScale
  .endif
  .if [xsi].dHasLimit != FALSE && [xsi].dShape != NLS_DROP
    OCall xsi.GetPart, addr [xsi].r8Limit
    fstp r4Part
    .if dLying != FALSE
      ;r4T1 = xsi.r4X + xsi.r4Inner + r4Part*(xsi.r4W - 2*xsi.r4Inner) - xsi.r4Unit
      fld [xsi].r4X
      fadd [xsi].r4Inner
      fld $CReal4(2.0)
      fmul [xsi].r4Inner
      fsubr [xsi].r4W
      fmul r4Part
      faddp st(1), st(0)
      fsub [xsi].r4Unit
      fstp r4T1
      fld [xsi].r4Y
      fadd [xsi].r4Inner
      fstp r4T2
      fld $CReal4(2.0)
      fmul [xsi].r4Unit
      fstp r4T3
      ;r4T4 = xsi.r4H - 2*xsi.r4Inner
      fld $CReal4(2.0)
      fmul [xsi].r4Inner
      fsubr [xsi].r4H
      fstp r4T4
      fldz
      fstp r4T5
      OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrText
    .else
      fld [xsi].r4X
      fadd [xsi].r4Inner
      fstp r4T1
      ;r4T2 = xsi.r4Y + xsi.r4H - xsi.r4Inner - r4Part*(xsi.r4H - 2*xsi.r4Inner) - xsi.r4Unit
      fld [xsi].r4Y
      fadd [xsi].r4H
      fsub [xsi].r4Inner
      fld $CReal4(2.0)
      fmul [xsi].r4Inner
      fsubr [xsi].r4H
      fmul r4Part
      fsubp st(1), st(0)
      fsub [xsi].r4Unit
      fstp r4T2
      ;r4T3 = xsi.r4W - 2*xsi.r4Inner
      fld $CReal4(2.0)
      fmul [xsi].r4Inner
      fsubr [xsi].r4W
      fstp r4T3
      fld $CReal4(2.0)
      fmul [xsi].r4Unit
      fstp r4T4
      fldz
      fstp r4T5
      OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrText
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLevel.SetOption
; Purpose:    Set one option.
; Arguments:  Arg1: -> Name.
;             Arg2: -> Value.
; Return:     eax = TRUE if the option is known and its value is correct.


Method NeoLevel.SetOption, uses xsi, pName:PSTRING, pValue:PSTRING
  SetObject xsi
  NioChoice "shape", [xsi].dShape, "drop|tank|battery"
  ACall xsi.SetOption, pName, pValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLevel.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.


Method NeoLevel.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoLevelClass, $MethodAddr(NeoLevel.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLevel.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.


Method NeoLevel.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoLevelID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
