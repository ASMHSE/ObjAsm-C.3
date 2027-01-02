; ==================================================================================================
; Title:      NeoMeter.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoMeter objects.
; Notes:      Version C.1.0, January 2027
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoMeterClass, "OAC_NeoMeter"
else
  externdef szNeoMeterClass:CHR                            ;Defined in the object library
endif

DEF_NEOMETER          textequ <DEF_NEOCONTROL>

;Body (dBody)
NMB_BAR               equ   0
NMB_LED               equ   1                           ;Segments
NMB_THERMO            equ   2                           ;Thermometer


; --------------------------------------------------------------------------------------------------
; Object:     NeoMeter
; Purpose:    Show 1 to 4 values as bars, LED bars or thermometers.
; Notes:      - Options besides those of NeoIndicator:
;                 bar=smooth        smooth, led or thermo
;                 dir=h             h (horizontal) or v (vertical)
;                 channels=1        1 to 4 bars side by side, NINM_SETVALUE has the channel in wParam
;                 thick=16          Thickness of a bar
;                 segments=20, gap=2   Number of LEDs, distance between them
;                 round=0           1 = round ends
;                 origin=0          Value where the bar starts, e.g. 0 for a range from -50 to 50
;             - Dialog resource:
;                 CONTROL "Level|min=-60; max=6; unit=dB; bar=led; channels=2; peak=fall", ID, \
;                         "OAC_NeoMeter", 0, x, y, w, h

Object NeoMeter, NeoMeterID, NeoIndicator
  RedefineMethod    PaintBody
  RedefineMethod    SetOption,        PSTRING, PSTRING
  StaticMethod      Startup
  RedefineMethod    WndProc,          DWORD, WPARAM, LPARAM

  Private
  StaticMethod      DrawBar,          DWORD, REAL4
  StaticMethod      DrawLeds,         DWORD, REAL4
  StaticMethod      DrawLimit,        REAL4, REAL4
  StaticMethod      DrawMark,         POINTER, REAL4, REAL4, REAL4, COLORREF
  StaticMethod      DrawScale,        REAL4
  StaticMethod      DrawSpan,         REAL4, REAL4, REAL4, REAL4, REAL4, COLORREF
  StaticMethod      DrawThermo,       DWORD, REAL4
  StaticMethod      GetOrigin,        POINTER
  StaticMethod      GetPos,           POINTER
  PrivateEnd

  DefineVariable    dBody,            DWORD,      NMB_BAR
  DefineVariable    dVertical,        DWORD,      FALSE
  DefineVariable    dThick,           DWORD,      16
  DefineVariable    dSegments,        DWORD,      20
  DefineVariable    dGap,             DWORD,      2
  DefineVariable    dRound,           DWORD,      FALSE
  DefineVariable    sdOrigin,         SDWORD,     0

  ;Set by PaintBody
  DefineVariable    r4Low,            REAL4,      0.0   ;Position of the lowest value
  DefineVariable    r4Top,            REAL4,      0.0   ;Position of the highest value
  DefineVariable    r4Thick,          REAL4,      0.0
  DefineVariable    r4Bulb,           REAL4,      0.0   ;Radius, thermometer

  RedefineVariable  pClassName,       offset szNeoMeterClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.DrawBar
; Purpose:    Draw a smooth bar.
; Arguments:  Arg1: Channel.
;             Arg2: Position across the bar.
; Return:     Nothing.


Method NeoMeter.DrawBar, uses xbx xsi, dChannel:DWORD, r4Across:REAL4
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4, r4T5:REAL4
  local r8Origin:REAL8, r4From:REAL4, r4To:REAL4, r4Radius:REAL4, dColor:COLORREF

  SetObject xsi
  mov ebx, dChannel
  fld $CReal4(3.0)
  fmul [xsi].r4Unit
  fstp r4Radius
  .if [xsi].dRound != FALSE
    fld $CReal4(0.5)
    fmul [xsi].r4Thick
    fstp r4Radius
  .endif
  OCall xsi.DrawSpan, [xsi].r4Low, [xsi].r4Top, r4Across, [xsi].r4Thick, r4Radius, [xsi].dClrTrack
  OCall xsi.GetOrigin, addr r8Origin
  OCall xsi.GetPos, addr r8Origin
  fstp r4From
  OCall xsi.GetPos, addr [xsi + sizeof(REAL8)*xbx].r8Shown
  fstp r4To
  mov dColor, $32($OCall(xsi.GetValueColor, addr [xsi + sizeof(REAL8)*xbx].r8Shown))
  OCall xsi.DrawSpan, r4From, r4To, r4Across, [xsi].r4Thick, r4Radius, dColor
  ;r8Origin > xsi.r8Min
  fld r8Origin
  fld [xsi].r8Min
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    ;r8Origin < xsi.r8Max
    fld [xsi].r8Max
    fld r8Origin
    fcomip st(0), st(1)
    fstp st(0)
    .if CARRY?
      fld r4From
      fsub [xsi].r4Unit
      fstp r4T1
      fld r4From
      fadd [xsi].r4Unit
      fstp r4T2
      ;r4T3 = r4Across - 3*xsi.r4Unit
      fld $CReal4(3.0)
      fmul [xsi].r4Unit
      fsubr r4Across
      fstp r4T3
      ;r4T4 = xsi.r4Thick + 6*xsi.r4Unit
      fld $CReal4(6.0)
      fmul [xsi].r4Unit
      fadd [xsi].r4Thick
      fstp r4T4
      fldz
      fstp r4T5
      OCall xsi.DrawSpan, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrText
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.DrawLeds
; Purpose:    Draw a bar of segments.
; Arguments:  Arg1: Channel.
;             Arg2: Position across the bar.
; Return:     Nothing.


Method NeoMeter.DrawLeds, uses xbx xdi xsi, dChannel:DWORD, r4Across:REAL4
  local r4T1:REAL4
  local r8Origin:REAL8, r8Mid:REAL8, r8Num:REAL8, r4Gap:REAL4, r4Size:REAL4, r4Dir:REAL4, r4From:REAL4
  local r4Radius:REAL4, sdPeak:SDWORD, sdLow:SDWORD, dColor:COLORREF, dIndex:DWORD, dLit:DWORD

  SetObject xsi
  mov ebx, dChannel
  lea xdi, [xsi + sizeof(REAL8)*xbx].r8Shown
  OCall xsi.GetOrigin, addr r8Origin
  ;Size of a segment: (length + gap)/number - gap
  ;r4Size = abs(xsi.r4Top - xsi.r4Low)
  fld [xsi].r4Top
  fsub [xsi].r4Low
  fabs
  fstp r4Size
  ;r4Gap = min(xsi.dGap*xsi.r4Unit, 0.7*r4Size/xsi.dSegments)
  fild [xsi].dGap
  fmul [xsi].r4Unit
  fld $CReal4(0.7)
  fmul r4Size
  fidiv [xsi].dSegments
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fstp r4Gap
  ;r4Size = (r4Size + r4Gap)/xsi.dSegments - r4Gap
  fld r4Size
  fadd r4Gap
  fidiv [xsi].dSegments
  fsub r4Gap
  fstp r4Size
  fld1
  fstp r4Dir
  .if [xsi].dVertical != FALSE
    fld $CReal4(-1.0)
    fstp r4Dir
  .endif
  fld [xsi].r4Unit
  fstp r4Radius
  .if [xsi].dRound != FALSE
    ;r4Radius = 0.5*min(r4Size, xsi.r4Thick)
    fld r4Size
    fld [xsi].r4Thick
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fmul $CReal4(0.5)
    fstp r4Radius
  .endif
  ;Segments with the highest and the lowest value, a half more is the limit of a segment
  mov sdPeak, -1
  mov sdLow, -1
  .if [xsi].dPeakMode != NIP_OFF
    OCall xsi.GetPart, addr [xsi + sizeof(REAL8)*xbx].r8High
    fstp r8Num
    ;sdPeak = r8Num*xsi.dSegments - 0.501
    fld r8Num
    fimul [xsi].dSegments
    fsub $CReal4(0.501)
    fistp sdPeak
    .if [xsi].dPeakMode == NIP_BOTH
      OCall xsi.GetPart, addr [xsi + sizeof(REAL8)*xbx].r8Low
      fstp r8Num
      ;sdLow = r8Num*xsi.dSegments - 0.501
      fld r8Num
      fimul [xsi].dSegments
      fsub $CReal4(0.501)
      fistp sdLow
      .if sdLow == -1
        m2z sdLow
      .endif
    .endif
  .endif

  m2z dIndex
  fld [xsi].r4Low
  fstp r4From
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dSegments
    ;r8Mid = xsi.r8Min + (xsi.r8Max - xsi.r8Min)*(dIndex + 0.5)/xsi.dSegments
    fld [xsi].r8Max
    fsub [xsi].r8Min
    fild dIndex
    fadd $CReal4(0.5)
    fmulp st(1), st(0)
    fidiv [xsi].dSegments
    fadd [xsi].r8Min
    fstp r8Mid
    m2z dLit
    ;REAL8 ptr [xdi] >= r8Origin
    fld r8Origin
    fld REAL8 ptr [xdi]
    fcomip st(0), st(1)
    fstp st(0)
    .if !CARRY?
      ;r8Mid >= r8Origin
      fld r8Origin
      fld r8Mid
      fcomip st(0), st(1)
      fstp st(0)
      .if !CARRY?
        ;r8Mid <= REAL8 ptr [xdi]
        fld r8Mid
        fld REAL8 ptr [xdi]
        fcomip st(0), st(1)
        fstp st(0)
        .if !CARRY?
          mov dLit, TRUE
        .endif
      .endif
    .else
      ;r8Mid <= r8Origin
      fld r8Mid
      fld r8Origin
      fcomip st(0), st(1)
      fstp st(0)
      .if !CARRY?
        ;r8Mid >= REAL8 ptr [xdi]
        fld REAL8 ptr [xdi]
        fld r8Mid
        fcomip st(0), st(1)
        fstp st(0)
        .if !CARRY?
          mov dLit, TRUE
        .endif
      .endif
    .endif
    mov eax, dIndex
    .if eax == sdPeak || eax == sdLow
      mov dLit, TRUE
    .endif
    m2m dColor, [xsi].dClrTrack, eax
    .if dLit != FALSE
      lea xax, r8Mid
      .if [xsi].dColorMode == NIC_NOW
        mov xax, xdi
      .endif
      OCall xsi.GetValueColor, xax
      mov dColor, eax
    .endif
    ;r4T1 = r4From + r4Dir*r4Size
    fld r4Dir
    fmul r4Size
    fadd r4From
    fstp r4T1
    OCall xsi.DrawSpan, r4From, r4T1, r4Across, [xsi].r4Thick, r4Radius, dColor
    ;r4From = r4From + r4Dir*(r4Size + r4Gap)
    fld r4Size
    fadd r4Gap
    fmul r4Dir
    fadd r4From
    fstp r4From
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.DrawLimit
; Purpose:    Draw the mark of the limit, a line with a triangle.
; Arguments:  Arg1: Position across the bars.
;             Arg2: Thickness of all bars.
; Return:     Nothing.


Method NeoMeter.DrawLimit, uses xsi, r4Across:REAL4, r4Size:REAL4
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4, r4T5:REAL4
  local Points[3]:PXC_POINT, r4Pos:REAL4

  SetObject xsi
  OCall xsi.GetPos, addr [xsi].r8Limit
  fstp r4Pos
  fld r4Pos
  fsub [xsi].r4Unit
  fstp r4T1
  fld r4Pos
  fadd [xsi].r4Unit
  fstp r4T2
  ;r4T3 = r4Across - 3*xsi.r4Unit
  fld $CReal4(3.0)
  fmul [xsi].r4Unit
  fsubr r4Across
  fstp r4T3
  ;r4T4 = r4Size + 6*xsi.r4Unit
  fld $CReal4(6.0)
  fmul [xsi].r4Unit
  fadd r4Size
  fstp r4T4
  fldz
  fstp r4T5
  OCall xsi.DrawSpan, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrText
  lea xdx, Points
  .if [xsi].dVertical == FALSE
    ;xdx.PXC_POINT.x = r4Pos - 5*xsi.r4Unit
    fld $CReal4(5.0)
    fmul [xsi].r4Unit
    fsubr r4Pos
    fstp [xdx].PXC_POINT.x
    ;xdx.PXC_POINT.y = r4Across - 9*xsi.r4Unit
    fld $CReal4(9.0)
    fmul [xsi].r4Unit
    fsubr r4Across
    fstp [xdx].PXC_POINT.y
    add xdx, sizeof(PXC_POINT)
    ;xdx.PXC_POINT.x = r4Pos + 5*xsi.r4Unit
    fld $CReal4(5.0)
    fmul [xsi].r4Unit
    fadd r4Pos
    fstp [xdx].PXC_POINT.x
    ;xdx.PXC_POINT.y = r4Across - 9*xsi.r4Unit
    fld $CReal4(9.0)
    fmul [xsi].r4Unit
    fsubr r4Across
    fstp [xdx].PXC_POINT.y
    add xdx, sizeof(PXC_POINT)
    fld r4Pos
    fstp [xdx].PXC_POINT.x
    ;xdx.PXC_POINT.y = r4Across - 2*xsi.r4Unit
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fsubr r4Across
    fstp [xdx].PXC_POINT.y
  .else
    ;xdx.PXC_POINT.x = r4Across - 9*xsi.r4Unit
    fld $CReal4(9.0)
    fmul [xsi].r4Unit
    fsubr r4Across
    fstp [xdx].PXC_POINT.x
    ;xdx.PXC_POINT.y = r4Pos - 5*xsi.r4Unit
    fld $CReal4(5.0)
    fmul [xsi].r4Unit
    fsubr r4Pos
    fstp [xdx].PXC_POINT.y
    add xdx, sizeof(PXC_POINT)
    ;xdx.PXC_POINT.x = r4Across - 2*xsi.r4Unit
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fsubr r4Across
    fstp [xdx].PXC_POINT.x
    fld r4Pos
    fstp [xdx].PXC_POINT.y
    add xdx, sizeof(PXC_POINT)
    ;xdx.PXC_POINT.x = r4Across - 9*xsi.r4Unit
    fld $CReal4(9.0)
    fmul [xsi].r4Unit
    fsubr r4Across
    fstp [xdx].PXC_POINT.x
    ;xdx.PXC_POINT.y = r4Pos + 5*xsi.r4Unit
    fld $CReal4(5.0)
    fmul [xsi].r4Unit
    fadd r4Pos
    fstp [xdx].PXC_POINT.y
  .endif
  OCall xsi.DrawShape, addr Points, 3, [xsi].dClrText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.DrawMark
; Purpose:    Draw a line across the bar.
; Arguments:  Arg1: -> REAL8, value.
;             Arg2: Position across the bar.
;             Arg3: Length.
;             Arg4: Thickness.
;             Arg5: Color.
; Return:     Nothing.


Method NeoMeter.DrawMark, uses xsi, pNumber:POINTER, r4Across:REAL4, r4Size:REAL4, r4Line:REAL4, \
                          dColor:COLORREF
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4
  local r4Pos:REAL4

  SetObject xsi
  OCall xsi.GetPos, pNumber
  fstp r4Pos
  ;r4T1 = r4Pos - 0.5*r4Line
  fld $CReal4(0.5)
  fmul r4Line
  fsubr r4Pos
  fstp r4T1
  ;r4T2 = r4Pos + 0.5*r4Line
  fld $CReal4(0.5)
  fmul r4Line
  fadd r4Pos
  fstp r4T2
  fldz
  fstp r4T3
  OCall xsi.DrawSpan, r4T1, r4T2, r4Across, r4Size, r4T3, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.DrawScale
; Purpose:    Draw the marks and the numbers.
; Arguments:  Arg1: Position across the bars.
; Return:     Nothing.


Method NeoMeter.DrawScale, uses xbx xdi xsi, r4Across:REAL4
  local r4T1:REAL4, r4T2:REAL4
  local r8Step:REAL8, r8Mark:REAL8, r8Part:REAL8, r8End:REAL8, r4Pos:REAL4, r4Text:REAL4
  local cText[40]:CHR, dPart:DWORD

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
  ;r4Text = r4Across + 3*xsi.r4Unit
  fld $CReal4(3.0)
  fmul [xsi].r4Unit
  fadd r4Across
  fstp r4Text
  .if [xsi].dVertical == FALSE
    ;r4Text = r4Text + 5*xsi.r4Unit
    fld $CReal4(5.0)
    fmul [xsi].r4Unit
    fadd r4Text
    fstp r4Text
  .endif
  .if [xsi].dTicks != FALSE
    ;r4Text = r4Text + 7*xsi.r4Unit
    fld $CReal4(7.0)
    fmul [xsi].r4Unit
    fadd r4Text
    fstp r4Text
  .endif
  .while TRUE
    ;r8Mark > r8End
    fld r8Mark
    fld r8End
    fcomip st(0), st(1)
    fstp st(0)
    .break .if CARRY?
    .if [xsi].dTicks != FALSE
      mov dPart, 1
      .while TRUE
        mov eax, dPart
        .break .if eax >= [xsi].dMinor
        ;r8Part = r8Mark + r8Step*dPart/xsi.dMinor
        fld r8Step
        fimul dPart
        fidiv [xsi].dMinor
        fadd r8Mark
        fstp r8Part
        ;r8Part > xsi.r8Max
        fld r8Part
        fld [xsi].r8Max
        fcomip st(0), st(1)
        fstp st(0)
        .break .if CARRY?
        fld $CReal4(3.0)
        fmul [xsi].r4Unit
        fstp r4T1
        OCall xsi.DrawMark, addr r8Part, r4Across, r4T1, [xsi].r4Unit, [xsi].dClrEdge
        inc dPart
      .endw
      fld $CReal4(6.0)
      fmul [xsi].r4Unit
      fstp r4T1
      fld $CReal4(1.25)
      fmul [xsi].r4Unit
      fstp r4T2
      OCall xsi.DrawMark, addr r8Mark, r4Across, r4T1, r4T2, [xsi].dClrText
    .endif
    .if [xsi].dNumbers != FALSE
      OCall xsi.FormatMark, addr r8Mark, addr cText
      OCall xsi.GetPos, addr r8Mark
      fstp r4Pos
      .if [xsi].dVertical == FALSE
        fld $CReal4(12.0)
        fmul [xsi].r4Unit
        fstp r4T1
        OCall xsi.DrawString, addr cText, r4Pos, r4Text, r4T1, [xsi].dClrText, NIA_CENTER
      .else
        fld $CReal4(12.0)
        fmul [xsi].r4Unit
        fstp r4T1
        OCall xsi.DrawString, addr cText, r4Text, r4Pos, r4T1, [xsi].dClrText, NIA_LEFT
      .endif
    .endif
    fld r8Mark
    fadd r8Step
    fstp r8Mark
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.DrawSpan
; Purpose:    Draw a box between two positions along the bar.
; Arguments:  Arg1: Start position.
;             Arg2: End position.
;             Arg3: Position across the bar.
;             Arg4: Thickness.
;             Arg5: Radius of the corners.
;             Arg6: Color.
; Return:     Nothing.


Method NeoMeter.DrawSpan, uses xsi, r4From:REAL4, r4To:REAL4, r4Across:REAL4, r4Size:REAL4, \
                          r4Radius:REAL4, dColor:COLORREF
  local r4T1:REAL4, r4T2:REAL4
  SetObject xsi
  .if [xsi].dVertical == FALSE
    ;r4T1 = min(r4From, r4To)
    fld r4From
    fld r4To
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r4T1
    ;r4T2 = abs(r4To - r4From)
    fld r4To
    fsub r4From
    fabs
    fstp r4T2
    OCall xsi.DrawBox, r4T1, r4Across, r4T2, r4Size, r4Radius, dColor
  .else
    ;r4T1 = min(r4From, r4To)
    fld r4From
    fld r4To
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r4T1
    ;r4T2 = abs(r4To - r4From)
    fld r4To
    fsub r4From
    fabs
    fstp r4T2
    OCall xsi.DrawBox, r4Across, r4T1, r4Size, r4T2, r4Radius, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.DrawThermo
; Purpose:    Draw a thermometer.
; Arguments:  Arg1: Channel.
;             Arg2: Position across the bar.
; Return:     Nothing.


Method NeoMeter.DrawThermo, uses xbx xdi xsi, dChannel:DWORD, r4Across:REAL4
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4, r4T5:REAL4
  local r4Dir:REAL4, r4Ball:REAL4, r4Mid:REAL4, r4Pos:REAL4, r4Ring:REAL4, r4Work:REAL4, dColor:COLORREF

  SetObject xsi
  mov ebx, dChannel
  fld [xsi].r4Unit
  fstp r4Dir
  .if [xsi].dVertical != FALSE
    fld [xsi].r4Unit
    fchs
    fstp r4Dir
  .endif
  ;Center of the ball
  ;r4Mid = r4Across + 0.5*xsi.r4Thick
  fld $CReal4(0.5)
  fmul [xsi].r4Thick
  fadd r4Across
  fstp r4Mid
  fld [xsi].r4Low
  fsub [xsi].r4Bulb
  fstp r4Ball
  .if [xsi].dVertical != FALSE
    fld [xsi].r4Low
    fadd [xsi].r4Bulb
    fstp r4Ball
  .endif
  ;Glass: edge, then inner side
  fld $CReal4(0.75)
  fmul [xsi].r4Unit
  fstp r4Ring
  m2m dColor, [xsi].dClrEdge, eax
  mov edi, 2
  .while edi != 0
    fld [xsi].r4Bulb
    fadd r4Ring
    fstp r4Work
    fld r4Ball
    fsub r4Work
    fstp r4T1
    fld r4Ball
    fadd r4Work
    fstp r4T2
    fld r4Mid
    fsub r4Work
    fstp r4T3
    fld $CReal4(2.0)
    fmul r4Work
    fstp r4T4
    OCall xsi.DrawSpan, r4T1, r4T2, r4T3, r4T4, r4Work, dColor
    fld r4Ball
    fstp r4T1
    ;r4T2 = xsi.r4Top + 4*r4Dir + r4Ring*r4Dir/xsi.r4Unit
    fld $CReal4(4.0)
    fmul r4Dir
    fadd [xsi].r4Top
    fld r4Ring
    fmul r4Dir
    fdiv [xsi].r4Unit
    faddp st(1), st(0)
    fstp r4T2
    fld r4Across
    fsub r4Ring
    fstp r4T3
    ;r4T4 = xsi.r4Thick + 2*r4Ring
    fld $CReal4(2.0)
    fmul r4Ring
    fadd [xsi].r4Thick
    fstp r4T4
    ;r4T5 = 0.5*xsi.r4Thick + r4Ring
    fld $CReal4(0.5)
    fmul [xsi].r4Thick
    fadd r4Ring
    fstp r4T5
    OCall xsi.DrawSpan, r4T1, r4T2, r4T3, r4T4, r4T5, dColor
    fld r4Ring
    fchs
    fstp r4Ring
    m2m dColor, [xsi].dClrFace, eax
    dec edi
  .endw
  ;Liquid
  mov dColor, $32($OCall(xsi.GetValueColor, addr [xsi + sizeof(REAL8)*xbx].r8Shown))
  OCall xsi.GetPos, addr [xsi + sizeof(REAL8)*xbx].r8Shown
  fstp r4Pos
  ;r4Ring = min(4*xsi.r4Unit, 0.3*xsi.r4Thick)
  fld $CReal4(4.0)
  fmul [xsi].r4Unit
  fld $CReal4(0.3)
  fmul [xsi].r4Thick
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fstp r4Ring
  fld [xsi].r4Bulb
  fsub r4Ring
  fstp r4Work
  fld r4Ball
  fsub r4Work
  fstp r4T1
  fld r4Ball
  fadd r4Work
  fstp r4T2
  fld r4Mid
  fsub r4Work
  fstp r4T3
  fld $CReal4(2.0)
  fmul r4Work
  fstp r4T4
  OCall xsi.DrawSpan, r4T1, r4T2, r4T3, r4T4, r4Work, dColor
  fld r4Across
  fadd r4Ring
  fstp r4T1
  ;r4T2 = xsi.r4Thick - 2*r4Ring
  fld $CReal4(2.0)
  fmul r4Ring
  fsubr [xsi].r4Thick
  fstp r4T2
  fld [xsi].r4Unit
  fstp r4T3
  OCall xsi.DrawSpan, r4Ball, r4Pos, r4T1, r4T2, r4T3, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.GetOrigin
; Purpose:    Return the value where the bar starts.
; Arguments:  Arg1: -> REAL8.
; Return:     Nothing.


Method NeoMeter.GetOrigin, uses xsi, pNumber:POINTER
  SetObject xsi
  mov xdx, pNumber
  ;REAL8 ptr [xdx] = min(max(xsi.sdOrigin, xsi.r8Min), xsi.r8Max)
  fild [xsi].sdOrigin
  fld [xsi].r8Min
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fld [xsi].r8Max
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fstp REAL8 ptr [xdx]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.GetPos
; Purpose:    Return the position of a value along the bar.
; Arguments:  Arg1: -> REAL8.
; Return:     st(0) = Position in pixels.


Method NeoMeter.GetPos, uses xsi, pNumber:POINTER
  SetObject xsi
  OCall xsi.GetPart, pNumber
  fld [xsi].r4Top
  fsub [xsi].r4Low
  fmulp st(1), st(0)
  fadd [xsi].r4Low
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.PaintBody
; Purpose:    Paint the texts, the bars and the scale.
; Arguments:  None.
; Return:     Nothing.


Method NeoMeter.PaintBody, uses xbx xdi xsi
  local r4T1:REAL4, r4T2:REAL4
  local r4Margin:REAL4, r4Head:REAL4, r4Foot:REAL4, r4Scale:REAL4, r4Room:REAL4, r4Gap:REAL4
  local r4Total:REAL4, r4Start:REAL4, r4Across:REAL4, r4Extra:REAL4, r4Work:REAL4
  local cText[80]:CHR, cTitle[128]:CHR

  SetObject xsi
  OCall xsi.GetFullLabel, addr cText
  invoke GetWindowText, [xsi].hWnd, addr cTitle, lengthof cTitle

  ;Texts
  fld $CReal4(8.0)
  fmul [xsi].r4Unit
  fstp r4Margin
  fld r4Margin
  fstp r4Head
  fld [xsi].r4Height
  fsub r4Margin
  fstp r4Foot
  ;r4Work = r4Margin + 8*xsi.r4Unit
  fld $CReal4(8.0)
  fmul [xsi].r4Unit
  fadd r4Margin
  fstp r4Work
  .if [xsi].dVertical == FALSE
    fld $CReal4(13.0)
    fmul [xsi].r4Unit
    fstp r4T1
    OCall xsi.DrawString, addr cTitle, r4Margin, r4Work, r4T1, [xsi].dClrDim, NIA_LEFT
    fld [xsi].r4Width
    fsub r4Margin
    fstp r4T1
    fld $CReal4(14.0)
    fmul [xsi].r4Unit
    fstp r4T2
    OCall xsi.DrawString, addr cText, r4T1, r4Work, r4T2, [xsi].dClrText, NIA_RIGHT or NIA_BOLD
    .if cTitle != 0 || cText != 0
      ;r4Head = r4Head + 20*xsi.r4Unit
      fld $CReal4(20.0)
      fmul [xsi].r4Unit
      fadd r4Head
      fstp r4Head
    .endif
  .else
    fld $CReal4(0.5)
    fmul [xsi].r4Width
    fstp r4T1
    fld $CReal4(13.0)
    fmul [xsi].r4Unit
    fstp r4T2
    OCall xsi.DrawString, addr cTitle, r4T1, r4Work, r4T2, [xsi].dClrDim, NIA_CENTER
    .if cTitle != 0
      ;r4Head = r4Head + 20*xsi.r4Unit
      fld $CReal4(20.0)
      fmul [xsi].r4Unit
      fadd r4Head
      fstp r4Head
    .endif
    .if cText != 0
      ;r4Foot = r4Foot - 20*xsi.r4Unit
      fld $CReal4(20.0)
      fmul [xsi].r4Unit
      fsubr r4Foot
      fstp r4Foot
      fld $CReal4(14.0)
      fmul [xsi].r4Unit
      fstp r4T1
      ;r4T2 = xsi.r4Width - 4*xsi.r4Unit
      fld $CReal4(4.0)
      fmul [xsi].r4Unit
      fsubr [xsi].r4Width
      fstp r4T2
      OCall xsi.FitSize, addr cText, r4T1, r4T2, NIA_BOLD
      fstp r4Work
      fld $CReal4(0.5)
      fmul [xsi].r4Width
      fstp r4T1
      ;r4T2 = r4Foot + 13*xsi.r4Unit
      fld $CReal4(13.0)
      fmul [xsi].r4Unit
      fadd r4Foot
      fstp r4T2
      OCall xsi.DrawString, addr cText, r4T1, r4T2, r4Work, [xsi].dClrText, NIA_CENTER or NIA_BOLD
    .endif
  .endif

  ;Room for the scale and the bars
  fldz
  fstp r4Scale
  .if [xsi].dTicks != FALSE
    fld $CReal4(9.0)
    fmul [xsi].r4Unit
    fstp r4Scale
  .endif
  .if [xsi].dNumbers != FALSE
    .if [xsi].dVertical != FALSE
      ;r4Scale = r4Scale + 30*xsi.r4Unit
      fld $CReal4(30.0)
      fmul [xsi].r4Unit
      fadd r4Scale
      fstp r4Scale
    .else
      ;r4Scale = r4Scale + 16*xsi.r4Unit
      fld $CReal4(16.0)
      fmul [xsi].r4Unit
      fadd r4Scale
      fstp r4Scale
    .endif
  .endif
  .if [xsi].dVertical != FALSE
    fld r4Margin
    fstp r4Start
    ;r4Room = xsi.r4Width - 2*r4Margin - r4Scale
    fld $CReal4(2.0)
    fmul r4Margin
    fsubr [xsi].r4Width
    fsub r4Scale
    fstp r4Room
  .else
    fld r4Head
    fstp r4Start
    ;r4Room = r4Foot - r4Head - r4Scale
    fld r4Foot
    fsub r4Head
    fsub r4Scale
    fstp r4Room
  .endif
  fld $CReal4(4.0)
  fmul [xsi].r4Unit
  fstp r4Gap
  fldz
  fstp [xsi].r4Bulb
  .if [xsi].dBody == NMB_THERMO
    ;xsi.r4Thick = max(min(xsi.dThick*xsi.r4Unit, r4Room/(2*xsi.dChannels - 0.1)), 3*xsi.r4Unit)
    fild [xsi].dThick
    fmul [xsi].r4Unit
    fld $CReal4(2.0)
    fimul [xsi].dChannels
    fsub $CReal4(0.1)
    fdivr r4Room
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fld $CReal4(3.0)
    fmul [xsi].r4Unit
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp [xsi].r4Thick
    fld [xsi].r4Thick
    fstp r4Gap
    fld $CReal4(0.95)
    fmul [xsi].r4Thick
    fstp [xsi].r4Bulb
  .else
    ;xsi.r4Thick = max(min(xsi.dThick*xsi.r4Unit, (r4Room - (xsi.dChannels -
    ;  1)*r4Gap)/xsi.dChannels), 3*xsi.r4Unit)
    fild [xsi].dThick
    fmul [xsi].r4Unit
    fild [xsi].dChannels
    fsub $CReal4(1.0)
    fmul r4Gap
    fsubr r4Room
    fidiv [xsi].dChannels
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fld $CReal4(3.0)
    fmul [xsi].r4Unit
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp [xsi].r4Thick
  .endif
  ;r4Total = xsi.dChannels*(xsi.r4Thick + r4Gap) - r4Gap
  fld [xsi].r4Thick
  fadd r4Gap
  fimul [xsi].dChannels
  fsub r4Gap
  fstp r4Total
  ;r4Start = r4Start + max(0, 0.5*(r4Room - r4Total))
  fldz
  fld r4Room
  fsub r4Total
  fmul $CReal4(0.5)
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fadd r4Start
  fstp r4Start

  ;Ends of the bar
  .if [xsi].dVertical != FALSE
    ;xsi.r4Top = r4Head + 6*xsi.r4Unit
    fld $CReal4(6.0)
    fmul [xsi].r4Unit
    fadd r4Head
    fstp [xsi].r4Top
    ;xsi.r4Low = r4Foot - max(2*xsi.r4Bulb, 6*xsi.r4Unit)
    fld $CReal4(2.0)
    fmul [xsi].r4Bulb
    fld $CReal4(6.0)
    fmul [xsi].r4Unit
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fsubr r4Foot
    fstp [xsi].r4Low
  .else
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fstp r4Extra
    .if [xsi].dNumbers != FALSE
      fld $CReal4(12.0)
      fmul [xsi].r4Unit
      fstp r4Extra
    .endif
    ;xsi.r4Low = r4Margin + max(2*xsi.r4Bulb, r4Extra)
    fld $CReal4(2.0)
    fmul [xsi].r4Bulb
    fld r4Extra
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fadd r4Margin
    fstp [xsi].r4Low
    ;xsi.r4Top = xsi.r4Width - r4Margin - r4Extra
    fld [xsi].r4Width
    fsub r4Margin
    fsub r4Extra
    fstp [xsi].r4Top
  .endif

  xor ebx, ebx
  fld r4Start
  fstp r4Across
  .while ebx < [xsi].dChannels
    .if [xsi].dBody == NMB_LED
      OCall xsi.DrawLeds, ebx, r4Across
    .else
      .if [xsi].dBody == NMB_BAR
        OCall xsi.DrawBar, ebx, r4Across
      .else
        OCall xsi.DrawThermo, ebx, r4Across
      .endif
      .if [xsi].dPeakMode != NIP_OFF
        fld $CReal4(3.0)
        fmul [xsi].r4Unit
        fstp r4T1
        OCall xsi.DrawMark, addr [xsi + sizeof(REAL8)*xbx].r8High, r4Across, [xsi].r4Thick, \
            r4T1, [xsi].dClrText
        .if [xsi].dPeakMode == NIP_BOTH
          fld $CReal4(3.0)
          fmul [xsi].r4Unit
          fstp r4T1
          OCall xsi.DrawMark, addr [xsi + sizeof(REAL8)*xbx].r8Low, r4Across, [xsi].r4Thick, \
              r4T1, [xsi].dClrText
        .endif
      .endif
    .endif
    ;r4Across = r4Across + xsi.r4Thick + r4Gap
    fld r4Across
    fadd [xsi].r4Thick
    fadd r4Gap
    fstp r4Across
    inc ebx
  .endw

  ;The ball is wider than the tube
  ;r4Work = r4Start + r4Total + 4*xsi.r4Unit
  fld r4Start
  fadd r4Total
  fld $CReal4(4.0)
  fmul [xsi].r4Unit
  faddp st(1), st(0)
  fstp r4Work
  fld r4Work
  fstp r4T1
  OCall xsi.DrawScale, r4T1
  .if [xsi].dHasLimit != FALSE
    OCall xsi.DrawLimit, r4Start, r4Total
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.SetOption
; Purpose:    Set one option.
; Arguments:  Arg1: -> Name.
;             Arg2: -> Value.
; Return:     eax = TRUE if the option is known and its value is correct.


Method NeoMeter.SetOption, uses xsi, pName:PSTRING, pValue:PSTRING
  SetObject xsi
  NioNumber "channels", [xsi].dChannels, 1, NEO_IND_CHANNELS
  NioNumber "thick", [xsi].dThick, 3, 400
  NioNumber "segments", [xsi].dSegments, 2, 100
  NioNumber "gap", [xsi].dGap, 0, 20
  NioNumber "round", [xsi].dRound, 0, 1
  NioNumber "origin", [xsi].sdOrigin, 80000001h, 7FFFFFFFh
  NioChoice "bar", [xsi].dBody, "smooth|led|thermo"
  NioChoice "dir", [xsi].dVertical, "h|v"
  ACall xsi.SetOption, pName, pValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.


Method NeoMeter.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoMeterClass, $MethodAddr(NeoMeter.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMeter.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.


Method NeoMeter.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoMeterID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
