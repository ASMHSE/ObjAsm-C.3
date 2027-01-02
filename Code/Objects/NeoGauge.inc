; ==================================================================================================
; Title:      NeoGauge.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoGauge objects.
; Notes:      Version C.1.0, January 2027
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoGaugeClass, "OAC_NeoGauge"
else
  externdef szNeoGaugeClass:CHR                            ;Defined in the object library
endif

DEF_NEOGAUGE          textequ <DEF_NEOCONTROL>

;Pointer (dPointer)
NGP_NEEDLE            equ   0
NGP_ARC               equ   1
NGP_BOTH              equ   2

NGG_LABELS            equ   128                         ;Characters of the own texts


; --------------------------------------------------------------------------------------------------
; Object:     NeoGauge
; Purpose:    Show a value on a round scale, e.g. a dial, a half circle, a ring or a compass.
; Notes:      - Options besides those of NeoIndicator:
;                 start=-135        Angle of the lowest value in degrees, 0 = top, 90 = right side
;                 sweep=270         Angle of the whole scale, 30 to 360
;                 ccw=0             1 = counterclockwise
;                 pointer=needle    needle, arc or both
;                 band=10           Width of the ring, % of the radius
;                 zoneband=1        Show the zones on the ring. With an arc they are a thin ring around it
;                 side=in           Side of the marks and numbers: in or out
;                 labels=           Texts instead of the numbers, separated by commas: "N,NE,E,SE"
;             - It fills its window. Up to 200 degrees, value and title are below the center.
;             - Dialog resource:
;                 CONTROL "Load|unit=%; pointer=arc; band=18", ID, "OAC_NeoGauge", 0, x, y, w, h

Object NeoGauge, NeoGaugeID, NeoIndicator
  RedefineMethod    PaintBody
  RedefineMethod    SetOption,        PSTRING, PSTRING
  StaticMethod      Startup
  RedefineMethod    WndProc,          DWORD, WPARAM, LPARAM

  Private
  StaticMethod      CopyItem,         DWORD, PSTRING
  StaticMethod      DrawArc,          REAL4, REAL4, REAL4, REAL4, COLORREF
  StaticMethod      DrawLimit,        REAL4, REAL4
  StaticMethod      DrawMark,         POINTER, REAL4, REAL4, REAL4, COLORREF
  StaticMethod      DrawNeedle
  StaticMethod      DrawScale,        REAL4, REAL4
  StaticMethod      GetAngle,         POINTER
  PrivateEnd

  DefineVariable    sdStart,          SDWORD,     -135  ;[degree]
  DefineVariable    dSweep,           DWORD,      270   ;[degree]
  DefineVariable    dCounter,         DWORD,      FALSE ;Counterclockwise
  DefineVariable    dPointer,         DWORD,      NGP_NEEDLE
  DefineVariable    dBand,            DWORD,      10    ;[% of the radius]
  DefineVariable    dZoneBand,        DWORD,      TRUE
  DefineVariable    dOutside,         DWORD,      FALSE
  DefineVariable    cLabels,          CHR,        NGG_LABELS dup(0)

  ;Set by PaintBody
  DefineVariable    r4From,           REAL4,      0.0   ;[radian] Lowest value
  DefineVariable    r4Turn,           REAL4,      0.0   ;[radian] Whole scale, with sign
  DefineVariable    r4MidX,           REAL4,      0.0
  DefineVariable    r4MidY,           REAL4,      0.0
  DefineVariable    r4Radius,         REAL4,      0.0

  RedefineVariable  pClassName,       offset szNeoGaugeClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.CopyItem
; Purpose:    Copy one text of cLabels. After the last one it starts again.
; Arguments:  Arg1: Index.
;             Arg2: -> Buffer, 40 characters.
; Return:     Nothing.


Method NeoGauge.CopyItem, uses xbx xdi xsi, dIndex:DWORD, pBuffer:PSTRING
  SetObject xsi
  lea xbx, [xsi].cLabels
  .while dIndex != 0
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ','
      add xbx, sizeof(CHR)
    .endw
    .if CHR ptr [xbx] == 0
      lea xbx, [xsi].cLabels
    .else
      add xbx, sizeof(CHR)
    .endif
    dec dIndex
  .endw
  mov xdi, pBuffer
  xor ecx, ecx
  .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ',' && ecx < 39
    mov $IndChr, CHR ptr [xbx]
    mov CHR ptr [xdi], $IndChr
    add xbx, sizeof(CHR)
    add xdi, sizeof(CHR)
    inc ecx
  .endw
  mov CHR ptr [xdi], 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.DrawArc
; Purpose:    Draw a part of the ring.
; Arguments:  Arg1: Start angle.
;             Arg2: End angle.
;             Arg3: Outer radius.
;             Arg4: Thickness.
;             Arg5: Color.
; Return:     Nothing.


Method NeoGauge.DrawArc, uses xsi, r4Start:REAL4, r4End:REAL4, r4Outer:REAL4, r4Thick:REAL4, \
                         dColor:COLORREF
  local r4T1:REAL4, r4T2:REAL4
  SetObject xsi
  ;abs(r4End - r4Start) > 0.0005
  fld r4End
  fsub r4Start
  fabs
  fld $CReal4(0.0005)
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    ;r4T1 = max(r4Outer - r4Thick, 0.5)
    fld r4Outer
    fsub r4Thick
    fld $CReal4(0.5)
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4T1
    fld r4End
    fsub r4Start
    fstp r4T2
    OCall xsi.DrawBand, [xsi].r4MidX, [xsi].r4MidY, r4Outer, r4T1, r4Start, r4T2, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.DrawLimit
; Purpose:    Draw the mark of the limit, a triangle on the ring.
; Arguments:  Arg1: Outer radius.
;             Arg2: Inner radius.
; Return:     Nothing.


Method NeoGauge.DrawLimit, uses xsi, r4Outer:REAL4, r4Inner:REAL4
  local Points[3]:PXC_POINT, r4Angle:REAL4

  SetObject xsi
  OCall xsi.GetAngle, addr [xsi].r8Limit
  fstp r4Angle
  lea xdx, Points
  ;[xdx].PXC_POINT.x = xsi.r4MidX + r4Outer*sin(r4Angle - 0.065)
  fld r4Angle
  fsub $CReal4(0.065)
  fsin
  fmul r4Outer
  fadd [xsi].r4MidX
  fstp [xdx].PXC_POINT.x
  ;[xdx].PXC_POINT.y = xsi.r4MidY - r4Outer*cos(r4Angle - 0.065)
  fld r4Angle
  fsub $CReal4(0.065)
  fcos
  fmul r4Outer
  fsubr [xsi].r4MidY
  fstp [xdx].PXC_POINT.y
  add xdx, sizeof(PXC_POINT)
  ;[xdx].PXC_POINT.x = xsi.r4MidX + r4Outer*sin(r4Angle + 0.065)
  fld r4Angle
  fadd $CReal4(0.065)
  fsin
  fmul r4Outer
  fadd [xsi].r4MidX
  fstp [xdx].PXC_POINT.x
  ;[xdx].PXC_POINT.y = xsi.r4MidY - r4Outer*cos(r4Angle + 0.065)
  fld r4Angle
  fadd $CReal4(0.065)
  fcos
  fmul r4Outer
  fsubr [xsi].r4MidY
  fstp [xdx].PXC_POINT.y
  add xdx, sizeof(PXC_POINT)
  ;[xdx].PXC_POINT.x = xsi.r4MidX + r4Inner*sin(r4Angle)
  fld r4Angle
  fsin
  fmul r4Inner
  fadd [xsi].r4MidX
  fstp [xdx].PXC_POINT.x
  ;[xdx].PXC_POINT.y = xsi.r4MidY - r4Inner*cos(r4Angle)
  fld r4Angle
  fcos
  fmul r4Inner
  fsubr [xsi].r4MidY
  fstp [xdx].PXC_POINT.y
  OCall xsi.DrawShape, addr Points, 3, [xsi].dClrText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.DrawMark
; Purpose:    Draw a short line towards the center.
; Arguments:  Arg1: -> REAL8, value.
;             Arg2: Radius of one end.
;             Arg3: Radius of the other end.
;             Arg4: Thickness.
;             Arg5: Color.
; Return:     Nothing.


Method NeoGauge.DrawMark, uses xsi, pNumber:POINTER, r4R1:REAL4, r4R2:REAL4, r4Thick:REAL4, \
                          dColor:COLORREF
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4
  local r4Sin:REAL4, r4Cos:REAL4

  SetObject xsi
  OCall xsi.GetAngle, pNumber
  fsincos
  fstp r4Cos
  fstp r4Sin
  ;r4T1 = xsi.r4MidX + r4R1*r4Sin
  fld r4R1
  fmul r4Sin
  fadd [xsi].r4MidX
  fstp r4T1
  ;r4T2 = xsi.r4MidY - r4R1*r4Cos
  fld r4R1
  fmul r4Cos
  fsubr [xsi].r4MidY
  fstp r4T2
  ;r4T3 = xsi.r4MidX + r4R2*r4Sin
  fld r4R2
  fmul r4Sin
  fadd [xsi].r4MidX
  fstp r4T3
  ;r4T4 = xsi.r4MidY - r4R2*r4Cos
  fld r4R2
  fmul r4Cos
  fsubr [xsi].r4MidY
  fstp r4T4
  OCall xsi.DrawRule, r4T1, r4T2, r4T3, r4T4, r4Thick, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.DrawNeedle
; Purpose:    Draw the needle and its axis.
; Arguments:  None.
; Return:     Nothing.


Method NeoGauge.DrawNeedle, uses xsi
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4
  local Points[4]:PXC_POINT, r4Sin:REAL4, r4Cos:REAL4, r4Size:REAL4, dColor:COLORREF

  SetObject xsi
  OCall xsi.GetAngle, addr [xsi].r8Shown
  fsincos
  fstp r4Cos
  fstp r4Sin
  ;Tip, right side, tail, left side
  lea xdx, Points
  fld $CReal4(0.86)
  fmul [xsi].r4Radius
  fstp r4Size
  ;[xdx].PXC_POINT.x = xsi.r4MidX + r4Size*r4Sin
  fld r4Size
  fmul r4Sin
  fadd [xsi].r4MidX
  fstp [xdx].PXC_POINT.x
  ;[xdx].PXC_POINT.y = xsi.r4MidY - r4Size*r4Cos
  fld r4Size
  fmul r4Cos
  fsubr [xsi].r4MidY
  fstp [xdx].PXC_POINT.y
  ;r4Size = max(0.05*xsi.r4Radius, 2*xsi.r4Unit)
  fld $CReal4(0.05)
  fmul [xsi].r4Radius
  fld $CReal4(2.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fstp r4Size
  add xdx, sizeof(PXC_POINT)
  ;[xdx].PXC_POINT.x = xsi.r4MidX + r4Size*r4Cos
  fld r4Size
  fmul r4Cos
  fadd [xsi].r4MidX
  fstp [xdx].PXC_POINT.x
  ;[xdx].PXC_POINT.y = xsi.r4MidY + r4Size*r4Sin
  fld r4Size
  fmul r4Sin
  fadd [xsi].r4MidY
  fstp [xdx].PXC_POINT.y
  add xdx, 2*sizeof(PXC_POINT)
  ;[xdx].PXC_POINT.x = xsi.r4MidX - r4Size*r4Cos
  fld r4Size
  fmul r4Cos
  fsubr [xsi].r4MidX
  fstp [xdx].PXC_POINT.x
  ;[xdx].PXC_POINT.y = xsi.r4MidY - r4Size*r4Sin
  fld r4Size
  fmul r4Sin
  fsubr [xsi].r4MidY
  fstp [xdx].PXC_POINT.y
  sub xdx, sizeof(PXC_POINT)
  fld $CReal4(0.16)
  fmul [xsi].r4Radius
  fstp r4Size
  ;[xdx].PXC_POINT.x = xsi.r4MidX - r4Size*r4Sin
  fld r4Size
  fmul r4Sin
  fsubr [xsi].r4MidX
  fstp [xdx].PXC_POINT.x
  ;[xdx].PXC_POINT.y = xsi.r4MidY + r4Size*r4Cos
  fld r4Size
  fmul r4Cos
  fadd [xsi].r4MidY
  fstp [xdx].PXC_POINT.y
  OCall xsi.DrawShape, addr Points, 4, [xsi].dClrText

  mov dColor, $32($OCall(xsi.GetZoneColor, NULL))
  fld $CReal4(0.075)
  fmul [xsi].r4Radius
  fstp r4Size
  fld [xsi].r4MidX
  fsub r4Size
  fstp r4T1
  fld [xsi].r4MidY
  fsub r4Size
  fstp r4T2
  fld $CReal4(2.0)
  fmul r4Size
  fstp r4T3
  fld $CReal4(2.0)
  fmul r4Size
  fstp r4T4
  OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4Size, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.DrawScale
; Purpose:    Draw the marks and the numbers.
; Arguments:  Arg1: Radius of the start of the marks.
;             Arg2: Height of the numbers.
; Return:     Nothing.


Method NeoGauge.DrawScale, uses xbx xdi xsi, r4Start:REAL4, r4Size:REAL4
  local r4T1:REAL4, r4T2:REAL4
  local r8Step:REAL8, r8Mark:REAL8, r8Part:REAL8, r8End:REAL8, r4Sign:REAL4, r4Sin:REAL4, r4Cos:REAL4
  local r4Text:REAL4, r4Tick:REAL4, r4Wide:REAL4, cText[40]:CHR

  SetObject xsi
  fld $CReal4(-1.0)
  fstp r4Sign
  .if [xsi].dOutside != FALSE
    fld1
    fstp r4Sign
  .endif
  OCall xsi.GetStep
  fstp r8Step
  ;r8End = xsi.r8Max + 0.0001*r8Step
  fld $CReal4(0.0001)
  fmul r8Step
  fadd [xsi].r8Max
  fstp r8End
  fld $CReal4(3.0)
  fmul [xsi].r4Unit
  fstp r4Tick
  .if [xsi].dTicks != FALSE
    ;r4Tick = r4Tick + 0.08*xsi.r4Radius
    fld $CReal4(0.08)
    fmul [xsi].r4Radius
    fadd r4Tick
    fstp r4Tick
  .endif
  xor ebx, ebx
  fld [xsi].r8Min
  fstp r8Mark
  .while TRUE
    ;r8Mark > r8End
    fld r8Mark
    fld r8End
    fcomip st(0), st(1)
    fstp st(0)
    .break .if CARRY?
    .if [xsi].dTicks != FALSE
      ;r4T1 = r4Start + 0.08*r4Sign*xsi.r4Radius
      fld $CReal4(0.08)
      fmul r4Sign
      fmul [xsi].r4Radius
      fadd r4Start
      fstp r4T1
      fld $CReal4(1.5)
      fmul [xsi].r4Unit
      fstp r4T2
      OCall xsi.DrawMark, addr r8Mark, r4Start, r4T1, r4T2, [xsi].dClrText
      mov edi, 1
      .while edi < [xsi].dMinor
        mov eax, edi
        mov DWORD ptr r8Part, eax
        fild DWORD ptr r8Part
        fidiv [xsi].dMinor
        fmul r8Step
        fadd r8Mark
        fstp r8Part
        ;r8Part > xsi.r8Max
        fld r8Part
        fld [xsi].r8Max
        fcomip st(0), st(1)
        fstp st(0)
        .break .if CARRY?
        ;r4T1 = r4Start + 0.04*r4Sign*xsi.r4Radius
        fld $CReal4(0.04)
        fmul r4Sign
        fmul [xsi].r4Radius
        fadd r4Start
        fstp r4T1
        fld [xsi].r4Unit
        fstp r4T2
        OCall xsi.DrawMark, addr r8Part, r4Start, r4T1, r4T2, [xsi].dClrEdge
        inc edi
      .endw
    .endif
    .if [xsi].dNumbers != FALSE
      ;On a complete circle, the end is the start
      mov eax, TRUE
      .if [xsi].dSweep == 360
        ;r8Mark > xsi.r8Max - 0.0001*r8Step
        fld r8Mark
        fld $CReal4(0.0001)
        fmul r8Step
        fsubr [xsi].r8Max
        fcomip st(0), st(1)
        fstp st(0)
        .if CARRY?
          xor eax, eax
        .else
          mov eax, TRUE
        .endif
      .endif
      .if eax != FALSE
        .if [xsi].cLabels != 0
          OCall xsi.CopyItem, ebx, addr cText
        .else
          OCall xsi.FormatMark, addr r8Mark, addr cText
        .endif
        OCall xsi.GetAngle, addr r8Mark
        fsincos
        fstp r4Cos
        fstp r4Sin
        ;The text must not touch the mark
        OCall xsi.GetTextWidth, addr cText, r4Size, 0
        fstp r4Wide
        ;r4Text = r4Start + r4Sign*(r4Tick + 0.5*abs(r4Sin)*r4Wide + 0.45*abs(r4Cos)*r4Size)
        fld r4Sin
        fabs
        fmul $CReal4(0.5)
        fmul r4Wide
        fadd r4Tick
        fld r4Cos
        fabs
        fmul $CReal4(0.45)
        fmul r4Size
        faddp st(1), st(0)
        fmul r4Sign
        fadd r4Start
        fstp r4Text
        ;r4T1 = xsi.r4MidX + r4Text*r4Sin
        fld r4Text
        fmul r4Sin
        fadd [xsi].r4MidX
        fstp r4T1
        ;r4T2 = xsi.r4MidY - r4Text*r4Cos
        fld r4Text
        fmul r4Cos
        fsubr [xsi].r4MidY
        fstp r4T2
        OCall xsi.DrawString, addr cText, r4T1, r4T2, r4Size, [xsi].dClrText, NIA_CENTER
      .endif
    .endif
    fld r8Mark
    fadd r8Step
    fstp r8Mark
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.GetAngle
; Purpose:    Return the angle of a value.
; Arguments:  Arg1: -> REAL8.
; Return:     st(0) = Angle in radians, 0 = top, clockwise.


Method NeoGauge.GetAngle, uses xsi, pNumber:POINTER
  SetObject xsi
  OCall xsi.GetPart, pNumber
  fmul [xsi].r4Turn
  fadd [xsi].r4From
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.PaintBody
; Purpose:    Paint the gauge.
; Arguments:  None.
; Return:     Nothing.


Method NeoGauge.PaintBody, uses xbx xdi xsi
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4
  local r4X0:REAL4, r4X1:REAL4, r4Y0:REAL4, r4Y1:REAL4, r4Angle:REAL4, r4Work:REAL4, r4Margin:REAL4
  local r4Rows:REAL4, r4Below:REAL4, r4Size:REAL4, r4Y:REAL4, r4X:REAL4, r4Thick:REAL4, r4Bottom:REAL4
  local r4ZoneT:REAL4, r4ArcR:REAL4, r4ArcT:REAL4, r4Small:REAL4, r4Prev:REAL4, r4Gap:REAL4, r4Head:REAL4
  local dOpen:DWORD, dNeedle:DWORD, dArc:DWORD, dColor:COLORREF, r8Base:REAL8, pZoneName:POINTER
  local cText[80]:CHR, cTitle[128]:CHR

  SetObject xsi
  m2z dNeedle
  m2z dArc
  .if [xsi].dPointer != NGP_ARC
    mov dNeedle, TRUE
  .endif
  .if [xsi].dPointer != NGP_NEEDLE
    mov dArc, TRUE
  .endif
  m2z dOpen
  .if [xsi].dSweep <= 200
    mov dOpen, TRUE
  .endif
  fild [xsi].sdStart
  fmul $CReal4(0.0174532925)
  fstp [xsi].r4From
  fild [xsi].dSweep
  fmul $CReal4(0.0174532925)
  fstp [xsi].r4Turn
  .if [xsi].dCounter != FALSE
    fld [xsi].r4Turn
    fchs
    fstp [xsi].r4Turn
  .endif

  ;Extent of the scale for the radius 1
  fld $CReal4(-0.1)
  fstp r4X0
  fld $CReal4(-0.1)
  fstp r4Y0
  fld $CReal4(0.1)
  fstp r4X1
  fld $CReal4(0.1)
  fstp r4Y1
  xor ebx, ebx
  .while ebx <= 72
    mov dColor, ebx
    ;r4Angle = xsi.r4From + xsi.r4Turn*dColor/72
    fld [xsi].r4Turn
    fimul dColor
    fdiv $CReal4(72.0)
    fadd [xsi].r4From
    fstp r4Angle
    fld r4Angle
    fsin
    fstp r4X
    ;r4Y = -cos(r4Angle)
    fld r4Angle
    fcos
    fchs
    fstp r4Y
    ;r4X0 = min(r4X0, r4X)
    fld r4X0
    fld r4X
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r4X0
    ;r4X1 = max(r4X1, r4X)
    fld r4X1
    fld r4X
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4X1
    ;r4Y0 = min(r4Y0, r4Y)
    fld r4Y0
    fld r4Y
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r4Y0
    ;r4Y1 = max(r4Y1, r4Y)
    fld r4Y1
    fld r4Y
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4Y1
    inc ebx
  .endw

  ;Texts
  invoke GetWindowText, [xsi].hWnd, addr cTitle, lengthof cTitle
  OCall xsi.GetLabel, addr cText
  m2z pZoneName
  .if [xsi].dTextMode == NIT_BOTH
    OCall xsi.GetZone, addr [xsi].r8Value
    .if xax != NULL
      lea xcx, [xax].NEO_ZONE.cName
      mov pZoneName, xcx
    .endif
  .endif
  fldz
  fstp r4Rows
  .if cText != 0
    fld1
    fstp r4Rows
  .endif
  .if pZoneName != NULL
    fld r4Rows
    fadd $CReal4(0.6)
    fstp r4Rows
  .endif
  .if cTitle != 0
    fld r4Rows
    fadd $CReal4(0.6)
    fstp r4Rows
  .endif

  ;Largest radius
  fld $CReal4(8.0)
  fmul [xsi].r4Unit
  fstp r4Margin
  .if [xsi].dOutside != FALSE
    .if [xsi].dNumbers != FALSE
      fld $CReal4(30.0)
      fmul [xsi].r4Unit
      fstp r4Margin
    .elseif [xsi].dTicks != FALSE
      fld $CReal4(14.0)
      fmul [xsi].r4Unit
      fstp r4Margin
    .endif
  .endif
  fld r4Margin
  fstp r4Bottom
  .if dOpen != FALSE
    fld $CReal4(8.0)
    fmul [xsi].r4Unit
    fstp r4Bottom
  .endif
  fldz
  fstp r4Below
  fld $CReal4(4.0)
  fstp [xsi].r4Radius
  .while TRUE
    fld [xsi].r4Radius
    fadd $CReal4(1.0)
    fstp r4Work
    .if dOpen != FALSE
      ;r4Below = r4Rows*min(r4Work*0.3, 30*xsi.r4Unit) + 6*xsi.r4Unit
      fld r4Work
      fmul $CReal4(0.3)
      fld $CReal4(30.0)
      fmul [xsi].r4Unit
      fcomi st(0), st(1)
      fcmovnbe st(0), st(1)
      fstp st(1)
      fmul r4Rows
      fld $CReal4(6.0)
      fmul [xsi].r4Unit
      faddp st(1), st(0)
      fstp r4Below
      .if dNeedle == FALSE
        ;r4Below = r4Below - r4Work*0.3
        fld r4Work
        fmul $CReal4(0.3)
        fsubr r4Below
        fstp r4Below
      .endif
      ;r4Below = max(r4Below, 0)
      fld r4Below
      fldz
      fcomi st(0), st(1)
      fcmovb st(0), st(1)
      fstp st(1)
      fstp r4Below
    .endif
    ;(r4X1 - r4X0)*r4Work + 2*r4Margin > xsi.r4Width
    fld r4X1
    fsub r4X0
    fmul r4Work
    fld $CReal4(2.0)
    fmul r4Margin
    faddp st(1), st(0)
    fld [xsi].r4Width
    fcomip st(0), st(1)
    fstp st(0)
    .break .if CARRY?
    ;(r4Y1 - r4Y0)*r4Work + r4Margin + r4Bottom + r4Below > xsi.r4Height
    fld r4Y1
    fsub r4Y0
    fmul r4Work
    fadd r4Margin
    fadd r4Bottom
    fadd r4Below
    fld [xsi].r4Height
    fcomip st(0), st(1)
    fstp st(0)
    .break .if CARRY?
    fld r4Work
    fstp [xsi].r4Radius
  .endw
  ;xsi.r4MidX = (xsi.r4Width - (r4X0 + r4X1)*xsi.r4Radius)*0.5
  fld r4X0
  fadd r4X1
  fmul [xsi].r4Radius
  fsubr [xsi].r4Width
  fmul $CReal4(0.5)
  fstp [xsi].r4MidX
  ;xsi.r4MidY = (xsi.r4Height + r4Margin - r4Bottom - r4Below - (r4Y0 + r4Y1)*xsi.r4Radius)*0.5
  fld [xsi].r4Height
  fadd r4Margin
  fsub r4Bottom
  fsub r4Below
  fld r4Y0
  fadd r4Y1
  fmul [xsi].r4Radius
  fsubp st(1), st(0)
  fmul $CReal4(0.5)
  fstp [xsi].r4MidY

  ;Ring
  ;r4Thick = max(xsi.r4Radius*xsi.dBand/100, 2*xsi.r4Unit)
  fld [xsi].r4Radius
  fimul [xsi].dBand
  fdiv $CReal4(100.0)
  fld $CReal4(2.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fstp r4Thick
  fld [xsi].r4Radius
  fstp r4ArcR
  fld r4Thick
  fstp r4ArcT
  fld r4Thick
  fstp r4ZoneT
  .if dArc != FALSE && [xsi].dZoneBand != FALSE
    ;r4ZoneT = max(r4Thick*0.22, 3*xsi.r4Unit)
    fld r4Thick
    fmul $CReal4(0.22)
    fld $CReal4(3.0)
    fmul [xsi].r4Unit
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4ZoneT
    ;r4ArcR = r4ArcR - r4ZoneT - 2*xsi.r4Unit
    fld r4ArcR
    fsub r4ZoneT
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fsubp st(1), st(0)
    fstp r4ArcR
    ;r4ArcT = max(r4Thick - r4ZoneT - 2*xsi.r4Unit, 2*xsi.r4Unit)
    fld r4Thick
    fsub r4ZoneT
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fsubp st(1), st(0)
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4ArcT
  .endif
  fld [xsi].r4From
  fadd [xsi].r4Turn
  fstp r4T1
  OCall xsi.DrawArc, [xsi].r4From, r4T1, r4ArcR, r4ArcT, [xsi].dClrTrack
  .if [xsi].dZoneBand != FALSE
    ;Small gaps between the zones, larger ones with high contrast
    fld [xsi].r4Unit
    fdiv [xsi].r4Radius
    fstp r4Gap
    mov xdx, [xsi].pTheme
    .if [xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST
      fld $CReal4(4.0)
      fmul r4Gap
      fstp r4Gap
    .endif
    .if [xsi].dCounter != FALSE
      fld r4Gap
      fchs
      fstp r4Gap
    .endif
    fld [xsi].r4From
    fstp r4Prev
    .ColForEach [xsi].Zones, ebx
      mov xdi, xax
      OCall xsi.GetAngle, xdi                           ;r8To is the first member
      fstp r4Angle
      mov dColor, $32($OCall(xsi.GetZoneColor, xdi))
      ;abs(r4Angle - xsi.r4From) > abs(r4Prev - xsi.r4From)
      fld r4Angle
      fsub [xsi].r4From
      fabs
      fld r4Prev
      fsub [xsi].r4From
      fabs
      fcomip st(0), st(1)
      fstp st(0)
      .if CARRY?
        .if ebx != 0
          fld r4Prev
          fadd r4Gap
          fstp r4Prev
        .endif
        OCall xsi.DrawArc, r4Prev, r4Angle, [xsi].r4Radius, r4ZoneT, dColor
        fld r4Angle
        fstp r4Prev
      .endif
    .ColNext
  .endif
  .if dArc != FALSE
    ;r8Base = min(max(0, xsi.r8Min), xsi.r8Max)
    fldz
    fld [xsi].r8Min
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fld [xsi].r8Max
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r8Base
    OCall xsi.GetAngle, addr r8Base
    fstp r4Prev
    OCall xsi.GetAngle, addr [xsi].r8Shown
    fstp r4Angle
    mov dColor, $32($OCall(xsi.GetValueColor, addr [xsi].r8Shown))
    OCall xsi.DrawArc, r4Prev, r4Angle, r4ArcR, r4ArcT, dColor
  .endif

  ;Scale and marks
  ;r4Small = min(max(xsi.r4Radius*0.125, 8*xsi.r4Unit), 12*xsi.r4Unit)
  fld [xsi].r4Radius
  fmul $CReal4(0.125)
  fld $CReal4(8.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fld $CReal4(12.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fstp r4Small
  .if [xsi].dOutside != FALSE
    ;r4T1 = xsi.r4Radius + 3*xsi.r4Unit
    fld $CReal4(3.0)
    fmul [xsi].r4Unit
    fadd [xsi].r4Radius
    fstp r4T1
    OCall xsi.DrawScale, r4T1, r4Small
  .else
    ;r4T1 = xsi.r4Radius - r4Thick - 3*xsi.r4Unit
    fld [xsi].r4Radius
    fsub r4Thick
    fld $CReal4(3.0)
    fmul [xsi].r4Unit
    fsubp st(1), st(0)
    fstp r4T1
    OCall xsi.DrawScale, r4T1, r4Small
  .endif
  .if [xsi].dHasLimit != FALSE
    ;r4T1 = xsi.r4Radius + 4*xsi.r4Unit
    fld $CReal4(4.0)
    fmul [xsi].r4Unit
    fadd [xsi].r4Radius
    fstp r4T1
    ;r4T2 = xsi.r4Radius - r4Thick - xsi.r4Unit
    fld [xsi].r4Radius
    fsub r4Thick
    fsub [xsi].r4Unit
    fstp r4T2
    OCall xsi.DrawLimit, r4T1, r4T2
  .endif
  .if [xsi].dPeakMode != NIP_OFF
    ;r4T1 = xsi.r4Radius - r4Thick - xsi.r4Unit
    fld [xsi].r4Radius
    fsub r4Thick
    fsub [xsi].r4Unit
    fstp r4T1
    ;r4T2 = xsi.r4Radius + 2*xsi.r4Unit
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fadd [xsi].r4Radius
    fstp r4T2
    fld $CReal4(3.0)
    fmul [xsi].r4Unit
    fstp r4T3
    OCall xsi.DrawMark, addr [xsi].r8High, r4T1, r4T2, r4T3, [xsi].dClrText
    .if [xsi].dPeakMode == NIP_BOTH
      ;r4T1 = xsi.r4Radius - r4Thick - xsi.r4Unit
      fld [xsi].r4Radius
      fsub r4Thick
      fsub [xsi].r4Unit
      fstp r4T1
      ;r4T2 = xsi.r4Radius + 2*xsi.r4Unit
      fld $CReal4(2.0)
      fmul [xsi].r4Unit
      fadd [xsi].r4Radius
      fstp r4T2
      fld $CReal4(3.0)
      fmul [xsi].r4Unit
      fstp r4T3
      OCall xsi.DrawMark, addr [xsi].r8Low, r4T1, r4T2, r4T3, [xsi].dClrText
    .endif
  .endif

  ;Texts
  ;r4Size = min(xsi.r4Radius*0.3, 30*xsi.r4Unit)
  fld [xsi].r4Radius
  fmul $CReal4(0.3)
  fld $CReal4(30.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fstp r4Size
  ;r4Small = max(r4Size*0.5, 9*xsi.r4Unit)
  fld r4Size
  fmul $CReal4(0.5)
  fld $CReal4(9.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fstp r4Small
  ;r4T1 = xsi.r4Width - 8*xsi.r4Unit
  fld $CReal4(8.0)
  fmul [xsi].r4Unit
  fsubr [xsi].r4Width
  fstp r4T1
  OCall xsi.FitSize, addr cTitle, r4Small, r4T1, 0
  fstp r4Head
  fld [xsi].r4MidX
  fstp r4X
  .if dOpen != FALSE
    ;r4X = xsi.r4MidX + (r4X0 + r4X1)*0.5*xsi.r4Radius
    fld r4X0
    fadd r4X1
    fmul $CReal4(0.5)
    fmul [xsi].r4Radius
    fadd [xsi].r4MidX
    fstp r4X
    .if dNeedle != FALSE
      ;r4Y = xsi.r4MidY + 0.1*xsi.r4Radius + 0.55*r4Size
      fld $CReal4(0.1)
      fmul [xsi].r4Radius
      fadd [xsi].r4MidY
      fld $CReal4(0.55)
      fmul r4Size
      faddp st(1), st(0)
      fstp r4Y
    .else
      ;r4Y = xsi.r4MidY - 0.2*xsi.r4Radius + 0.55*r4Size
      fld $CReal4(0.2)
      fmul [xsi].r4Radius
      fsubr [xsi].r4MidY
      fld $CReal4(0.55)
      fmul r4Size
      faddp st(1), st(0)
      fstp r4Y
    .endif
  .elseif dNeedle != FALSE
    ;r4Y = xsi.r4MidY + 0.36*xsi.r4Radius
    fld $CReal4(0.36)
    fmul [xsi].r4Radius
    fadd [xsi].r4MidY
    fstp r4Y
    ;r4T1 = xsi.r4MidY - 0.3*xsi.r4Radius
    fld $CReal4(0.3)
    fmul [xsi].r4Radius
    fsubr [xsi].r4MidY
    fstp r4T1
    OCall xsi.DrawString, addr cTitle, [xsi].r4MidX, r4T1, r4Head, [xsi].dClrDim, NIA_CENTER
    mov cTitle, 0
  .else
    fld [xsi].r4MidY
    fstp r4Y
    .if cTitle != 0
      ;r4Y = r4Y - 0.25*r4Size
      fld $CReal4(0.25)
      fmul r4Size
      fsubr r4Y
      fstp r4Y
    .endif
  .endif
  .if cText != 0
    fld $CReal4(0.8)
    fmul r4Size
    fstp r4Work
    .if dNeedle == FALSE && dOpen == FALSE
      fld $CReal4(1.15)
      fmul r4Size
      fstp r4Work
    .endif
    ;Width between the numbers or inside the ring
    ;r4Gap = xsi.r4Width - 8*xsi.r4Unit
    fld $CReal4(8.0)
    fmul [xsi].r4Unit
    fsubr [xsi].r4Width
    fstp r4Gap
    .if dOpen == FALSE
      fld [xsi].r4Radius
      fsub r4Thick
      fstp r4Angle
      .if [xsi].dOutside == FALSE && dNeedle != FALSE
        .if [xsi].dNumbers != FALSE
          ;r4Angle = r4Angle - 2*min(max(xsi.r4Radius*0.125, 8*xsi.r4Unit), 12*xsi.r4Unit)
          fld [xsi].r4Radius
          fmul $CReal4(0.125)
          fld $CReal4(8.0)
          fmul [xsi].r4Unit
          fcomi st(0), st(1)
          fcmovb st(0), st(1)
          fstp st(1)
          fld $CReal4(12.0)
          fmul [xsi].r4Unit
          fcomi st(0), st(1)
          fcmovnbe st(0), st(1)
          fstp st(1)
          fmul $CReal4(2.0)
          fsubr r4Angle
          fstp r4Angle
        .endif
        .if [xsi].dTicks != FALSE
          ;r4Angle = r4Angle - 0.08*xsi.r4Radius
          fld $CReal4(0.08)
          fmul [xsi].r4Radius
          fsubr r4Angle
          fstp r4Angle
        .endif
      .endif
      ;r4Prev = r4Y + 0.35*r4Work - xsi.r4MidY
      fld $CReal4(0.35)
      fmul r4Work
      fadd r4Y
      fsub [xsi].r4MidY
      fstp r4Prev
      ;r4Gap = 1.84*sqrt(max(r4Angle*r4Angle - r4Prev*r4Prev, 9))
      fld r4Angle
      fmul r4Angle
      fld r4Prev
      fmul r4Prev
      fsubp st(1), st(0)
      fld $CReal4(9.0)
      fcomi st(0), st(1)
      fcmovb st(0), st(1)
      fstp st(1)
      fsqrt
      fmul $CReal4(1.84)
      fstp r4Gap
    .endif
    OCall xsi.FitSize, addr cText, r4Work, r4Gap, NIA_BOLD
    fstp r4Work
    OCall xsi.DrawString, addr cText, r4X, r4Y, r4Work, [xsi].dClrText, NIA_CENTER or NIA_BOLD
    ;r4Y = r4Y + r4Work*0.5 + r4Small*0.7
    fld r4Work
    fmul $CReal4(0.5)
    fadd r4Y
    fld r4Small
    fmul $CReal4(0.7)
    faddp st(1), st(0)
    fstp r4Y
  .endif
  .if pZoneName != NULL
    OCall xsi.DrawString, pZoneName, r4X, r4Y, r4Small, [xsi].dClrDim, NIA_CENTER
    ;r4Y = r4Y + 1.2*r4Small
    fld $CReal4(1.2)
    fmul r4Small
    fadd r4Y
    fstp r4Y
  .endif
  OCall xsi.DrawString, addr cTitle, r4X, r4Y, r4Head, [xsi].dClrDim, NIA_CENTER
  .if dNeedle != FALSE
    OCall xsi.DrawNeedle
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.SetOption
; Purpose:    Set one option.
; Arguments:  Arg1: -> Name.
;             Arg2: -> Value.
; Return:     eax = TRUE if the option is known and its value is correct.


Method NeoGauge.SetOption, uses xsi, pName:PSTRING, pValue:PSTRING
  SetObject xsi
  NioNumber "start", [xsi].sdStart, -360, 360
  NioNumber "sweep", [xsi].dSweep, 30, 360
  NioNumber "ccw", [xsi].dCounter, 0, 1
  NioNumber "band", [xsi].dBand, 1, 100
  NioNumber "zoneband", [xsi].dZoneBand, 0, 1
  NioChoice "pointer", [xsi].dPointer, "needle|arc|both"
  NioChoice "side", [xsi].dOutside, "in|out"
  invoke StrIComp, pName, $OfsCStr("labels")
  .if eax == 0
    invoke StrCCopy, addr [xsi].cLabels, pValue, NGG_LABELS - 1
    mov eax, TRUE
    ExitMethod
  .endif
  ACall xsi.SetOption, pName, pValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.


Method NeoGauge.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoGaugeClass, $MethodAddr(NeoGauge.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGauge.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.


Method NeoGauge.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoGaugeID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
