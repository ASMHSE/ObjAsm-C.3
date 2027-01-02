; ==================================================================================================
; Title:      NeoLamp.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoLamp objects.
; Notes:      Version C.1.0, January 2027
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoLampClass, "OAC_NeoLamp"
else
  externdef szNeoLampClass:CHR                            ;Defined in the object library
endif

DEF_NEOLAMP          textequ <DEF_NEOCONTROL>

;Shape (dShape)
NLP_ROUND             equ   0
NLP_SQUARE            equ   1
NLP_WIDE              equ   2

;Blinking (dBlink)
NLB_NO                equ   0
NLB_LAST              equ   1                           ;In the last zone
NLB_ALWAYS            equ   2


; --------------------------------------------------------------------------------------------------
; Object:     NeoLamp
; Purpose:    Show the zone of a value with a lamp or with one lamp for each zone.
; Notes:      - Options besides those of NeoIndicator:
;                 shape=round       round, square or wide
;                 lamps=one         one, or all = a lamp for each zone, like a traffic light
;                 dir=h             h (horizontal) or v (vertical), for lamps=all
;                 size=20           Size of a lamp. It is smaller if there is not enough room
;                 glow=1            Light around the lamp
;                 blink=no          no, last (in the last zone) or always
;             - It doesn't blink if the animations of Windows are switched off.
;             - The color is not enough for everybody. text=zone also shows the name of the zone.
;             - Dialog resource:
;                 CONTROL "Pump|max=3; text=zone; zones=1 neutral Off, 2 good Running, 3 error Fault", \
;                         ID, "OAC_NeoLamp", 0, x, y, w, h

Object NeoLamp, NeoLampID, NeoIndicator
  RedefineMethod    PaintBody
  RedefineMethod    SetOption,        PSTRING, PSTRING
  StaticMethod      Startup
  RedefineMethod    ValueChanged
  RedefineMethod    WndProc,          DWORD, WPARAM, LPARAM

  VirtualEvent      OnTimer,          WM_TIMER

  Private
  StaticMethod      DrawLamp,         REAL4, REAL4, POINTER, DWORD
  PrivateEnd

  DefineVariable    dShape,           DWORD,      NLP_ROUND
  DefineVariable    dAll,             DWORD,      FALSE ;A lamp for each zone
  DefineVariable    dVertical,        DWORD,      FALSE
  DefineVariable    dSize,            DWORD,      20
  DefineVariable    dGlow,            DWORD,      TRUE
  DefineVariable    dBlink,           DWORD,      NLB_NO
  DefineVariable    dBlinking,        DWORD,      FALSE ;The timer runs
  DefineVariable    dDark,            DWORD,      FALSE ;Dark half of the blinking

  ;Set by PaintBody
  DefineVariable    r4High,           REAL4,      0.0
  DefineVariable    r4Wide,           REAL4,      0.0

  RedefineVariable  pClassName,       offset szNeoLampClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NLP_TIMER             equ   91
NLP_PERIOD            equ   500                         ;[ms] Half period of the blinking

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoLamp.DrawLamp
; Purpose:    Draw one lamp.
; Arguments:  Arg1: Left side.
;             Arg2: Upper side.
;             Arg3: -> NEO_ZONE or NULL.
;             Arg4: TRUE = it shines.
; Return:     Nothing.


Method NeoLamp.DrawLamp, uses xbx xdi xsi, r4X:REAL4, r4Y:REAL4, pZone:POINTER, dOn:DWORD
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4, r4T5:REAL4
  local r4Radius:REAL4, r4Out:REAL4, dColor:COLORREF, dWork:COLORREF, dContrast:DWORD

  SetObject xsi
  mov xdx, [xsi].pTheme
  mov eax, [xdx].$Obj(NeoTheme).dState
  and eax, NTS_HIGHCONTRAST
  mov dContrast, eax
  fld $CReal4(0.5)
  fmul [xsi].r4High
  fstp r4Radius
  .if [xsi].dShape == NLP_SQUARE
    ;r4Radius = min(4*xsi.r4Unit, r4Radius)
    fld $CReal4(4.0)
    fmul [xsi].r4Unit
    fld r4Radius
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r4Radius
  .endif
  mov dColor, $32($OCall(xsi.GetZoneColor, pZone))

  ;Light around it, two steps
  mov xbx, pZone
  mov edi, TRUE
  .if xbx != NULL && [xbx].NEO_ZONE.dKind == NZC_NEUTRAL
    xor edi, edi
  .endif
  .if dOn != FALSE && edi != FALSE && [xsi].dGlow != FALSE && dContrast == 0 && \
      !([xsi].dCtlState & NEOS_DISABLED)
    OCall [xsi].pTheme::NeoTheme.MixColors, [xsi].dClrBack, dColor, 36
    mov dWork, eax
    fld $CReal4(5.0)
    fmul [xsi].r4Unit
    fstp r4Out
    fld r4X
    fsub r4Out
    fstp r4T1
    fld r4Y
    fsub r4Out
    fstp r4T2
    ;r4T3 = xsi.r4Wide + 2*r4Out
    fld $CReal4(2.0)
    fmul r4Out
    fadd [xsi].r4Wide
    fstp r4T3
    ;r4T4 = xsi.r4High + 2*r4Out
    fld $CReal4(2.0)
    fmul r4Out
    fadd [xsi].r4High
    fstp r4T4
    fld r4Radius
    fadd r4Out
    fstp r4T5
    OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, dWork
    OCall [xsi].pTheme::NeoTheme.MixColors, [xsi].dClrBack, dColor, 91
    mov dWork, eax
    fld $CReal4(2.5)
    fmul [xsi].r4Unit
    fstp r4Out
    fld r4X
    fsub r4Out
    fstp r4T1
    fld r4Y
    fsub r4Out
    fstp r4T2
    ;r4T3 = xsi.r4Wide + 2*r4Out
    fld $CReal4(2.0)
    fmul r4Out
    fadd [xsi].r4Wide
    fstp r4T3
    ;r4T4 = xsi.r4High + 2*r4Out
    fld $CReal4(2.0)
    fmul r4Out
    fadd [xsi].r4High
    fstp r4T4
    fld r4Radius
    fadd r4Out
    fstp r4T5
    OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, dWork
  .endif

  .if dOn != FALSE
    OCall xsi.DrawBox, r4X, r4Y, [xsi].r4Wide, [xsi].r4High, r4Radius, dColor
    .if dContrast == 0
      ;Reflection
      OCall [xsi].pTheme::NeoTheme.MixColors, dColor, 0FFFFFFh, 112
      mov dWork, eax
      ;r4T1 = r4X + 0.22*xsi.r4Wide
      fld $CReal4(0.22)
      fmul [xsi].r4Wide
      fadd r4X
      fstp r4T1
      ;r4T2 = r4Y + 0.18*xsi.r4High
      fld $CReal4(0.18)
      fmul [xsi].r4High
      fadd r4Y
      fstp r4T2
      fld $CReal4(0.36)
      fmul [xsi].r4Wide
      fstp r4T3
      fld $CReal4(0.22)
      fmul [xsi].r4High
      fstp r4T4
      fld $CReal4(0.11)
      fmul [xsi].r4High
      fstp r4T5
      OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, dWork
    .endif
  .else
    OCall xsi.DrawBox, r4X, r4Y, [xsi].r4Wide, [xsi].r4High, r4Radius, [xsi].dClrEdge
    fld $CReal4(1.5)
    fmul [xsi].r4Unit
    fstp r4Out
    fld r4X
    fadd r4Out
    fstp r4T1
    fld r4Y
    fadd r4Out
    fstp r4T2
    ;r4T3 = xsi.r4Wide - 2*r4Out
    fld $CReal4(2.0)
    fmul r4Out
    fsubr [xsi].r4Wide
    fstp r4T3
    ;r4T4 = xsi.r4High - 2*r4Out
    fld $CReal4(2.0)
    fmul r4Out
    fsubr [xsi].r4High
    fstp r4T4
    ;r4T5 = max(r4Radius - r4Out, 0)
    fld r4Radius
    fsub r4Out
    fldz
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4T5
    OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrTrack
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLamp.OnTimer
; Purpose:    Event procedure for WM_TIMER message.
; Arguments:  Arg1: Timer identifier.
;             Arg2: Not used.
; Return:     eax = Zero.


Method NeoLamp.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if DWORD ptr wParam == NLP_TIMER
    OCall xsi.IsAnimated
    .if eax != FALSE
      mov eax, [xsi].dDark
      xor eax, TRUE
    .endif
    .if eax != [xsi].dDark
      mov [xsi].dDark, eax
      OCall xsi.Invalidate
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLamp.PaintBody
; Purpose:    Paint the lamps and the texts.
; Arguments:  None.
; Return:     Nothing.


Method NeoLamp.PaintBody, uses xbx xdi xsi
  local r4T1:REAL4
  local r4Margin:REAL4, r4Gap:REAL4, r4Ratio:REAL4, r4RoomW:REAL4, r4RoomH:REAL4, r4X:REAL4, r4Y:REAL4
  local r4StepX:REAL4, r4StepY:REAL4, r4Count:REAL4, r4Work:REAL4
  local pNow:POINTER, dCount:DWORD, dOn:DWORD, dRows:DWORD
  local cText[80]:CHR, cTitle[128]:CHR, pZoneName:POINTER

  SetObject xsi
  mov pNow, $OCall(xsi.GetZone, addr [xsi].r8Value)
  OCall xsi.GetLabel, addr cText
  invoke GetWindowText, [xsi].hWnd, addr cTitle, lengthof cTitle
  m2z pZoneName
  .if [xsi].dTextMode == NIT_BOTH && pNow != NULL
    mov xcx, pNow
    lea xdx, [xcx].NEO_ZONE.cName
    mov pZoneName, xdx
  .endif
  m2z dRows
  .if cTitle != 0
    inc dRows
  .endif
  .if cText != 0
    inc dRows
  .endif
  .if pZoneName != NULL
    inc dRows
  .endif
  mov dCount, 1
  .if [xsi].dAll != FALSE && [xsi].Zones.dCount != 0
    m2m dCount, [xsi].Zones.dCount, eax
  .endif

  ;Size of the lamps
  fld $CReal4(10.0)
  fmul [xsi].r4Unit
  fstp r4Margin
  fld $CReal4(12.0)
  fmul [xsi].r4Unit
  fstp r4Gap
  fld1
  fstp r4Ratio
  .if [xsi].dShape == NLP_WIDE
    fld $CReal4(1.9)
    fstp r4Ratio
  .endif
  ;r4RoomW = xsi.r4Width - 2*r4Margin
  fld $CReal4(2.0)
  fmul r4Margin
  fsubr [xsi].r4Width
  fstp r4RoomW
  ;r4RoomH = xsi.r4Height - 2*r4Margin
  fld $CReal4(2.0)
  fmul r4Margin
  fsubr [xsi].r4Height
  fstp r4RoomH
  .if dRows != 0
    ;r4RoomW = r4RoomW - 78*xsi.r4Unit
    fld $CReal4(78.0)
    fmul [xsi].r4Unit
    fsubr r4RoomW
    fstp r4RoomW
  .endif
  ;r4Work = (dCount - 1)*r4Gap
  fild dCount
  fsub $CReal4(1.0)
  fmul r4Gap
  fstp r4Work
  .if [xsi].dVertical != FALSE
    ;xsi.r4High = min(r4RoomW/r4Ratio, (r4RoomH - r4Work)/dCount)
    fld r4RoomW
    fdiv r4Ratio
    fld r4RoomH
    fsub r4Work
    fidiv dCount
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp [xsi].r4High
  .else
    ;xsi.r4High = min(r4RoomH, (r4RoomW - r4Work)/dCount/r4Ratio)
    fld r4RoomH
    fld r4RoomW
    fsub r4Work
    fidiv dCount
    fdiv r4Ratio
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp [xsi].r4High
  .endif
  ;xsi.r4High = max(min(xsi.r4High, xsi.dSize*xsi.r4Unit), 6*xsi.r4Unit)
  fld [xsi].r4High
  fild [xsi].dSize
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fld $CReal4(6.0)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fstp [xsi].r4High
  fld [xsi].r4High
  fmul r4Ratio
  fstp [xsi].r4Wide

  ;Position
  fldz
  fstp r4StepX
  fldz
  fstp r4StepY
  fld r4Margin
  fstp r4X
  .if [xsi].dVertical != FALSE
    fld [xsi].r4High
    fadd r4Gap
    fstp r4StepY
    .if dRows == 0
      ;r4X = r4Margin + 0.5*(r4RoomW - xsi.r4Wide)
      fld r4RoomW
      fsub [xsi].r4Wide
      fmul $CReal4(0.5)
      fadd r4Margin
      fstp r4X
    .endif
    ;r4Y = 0.5*(xsi.r4Height - dCount*xsi.r4High - r4Work)
    fild dCount
    fmul [xsi].r4High
    fsubr [xsi].r4Height
    fsub r4Work
    fmul $CReal4(0.5)
    fstp r4Y
  .else
    fld [xsi].r4Wide
    fadd r4Gap
    fstp r4StepX
    .if dRows == 0
      ;r4X = r4Margin + 0.5*(r4RoomW - dCount*xsi.r4Wide - r4Work)
      fild dCount
      fmul [xsi].r4Wide
      fsubr r4RoomW
      fsub r4Work
      fmul $CReal4(0.5)
      fadd r4Margin
      fstp r4X
    .endif
    ;r4Y = 0.5*(xsi.r4Height - xsi.r4High)
    fld [xsi].r4Height
    fsub [xsi].r4High
    fmul $CReal4(0.5)
    fstp r4Y
  .endif

  .if [xsi].dAll == FALSE || [xsi].Zones.dCount == 0
    mov eax, [xsi].dDark
    xor eax, TRUE
    mov dOn, eax
    OCall xsi.DrawLamp, r4X, r4Y, pNow, dOn
    fld r4X
    fadd r4StepX
    fstp r4X
  .else
    .ColForEach [xsi].Zones, ebx
      mov xdi, xax
      m2z dOn
      .if xdi == pNow && [xsi].dDark == FALSE
        inc dOn
      .endif
      OCall xsi.DrawLamp, r4X, r4Y, xdi, dOn
      fld r4X
      fadd r4StepX
      fstp r4X
      fld r4Y
      fadd r4StepY
      fstp r4Y
    .ColNext
  .endif

  ;Texts
  .if [xsi].dVertical != FALSE
    ;r4X = r4X + xsi.r4Wide + r4Gap
    fld r4X
    fadd [xsi].r4Wide
    fadd r4Gap
    fstp r4X
  .endif
  ;r4Y = 0.5*xsi.r4Height - 9.5*(dRows - 1)*xsi.r4Unit
  fld $CReal4(0.5)
  fmul [xsi].r4Height
  fild dRows
  fsub $CReal4(1.0)
  fmul $CReal4(9.5)
  fmul [xsi].r4Unit
  fsubp st(1), st(0)
  fstp r4Y
  .if cTitle != 0
    fld $CReal4(13.0)
    fmul [xsi].r4Unit
    fstp r4T1
    OCall xsi.DrawString, addr cTitle, r4X, r4Y, r4T1, [xsi].dClrDim, NIA_LEFT
    ;r4Y = r4Y + 19*xsi.r4Unit
    fld $CReal4(19.0)
    fmul [xsi].r4Unit
    fadd r4Y
    fstp r4Y
  .endif
  .if cText != 0
    fld $CReal4(14.0)
    fmul [xsi].r4Unit
    fstp r4T1
    OCall xsi.DrawString, addr cText, r4X, r4Y, r4T1, [xsi].dClrText, NIA_LEFT or NIA_BOLD
    ;r4Y = r4Y + 19*xsi.r4Unit
    fld $CReal4(19.0)
    fmul [xsi].r4Unit
    fadd r4Y
    fstp r4Y
  .endif
  .if pZoneName != NULL
    fld $CReal4(14.0)
    fmul [xsi].r4Unit
    fstp r4T1
    OCall xsi.DrawString, pZoneName, r4X, r4Y, r4T1, [xsi].dClrText, NIA_LEFT or NIA_BOLD
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLamp.SetOption
; Purpose:    Set one option.
; Arguments:  Arg1: -> Name.
;             Arg2: -> Value.
; Return:     eax = TRUE if the option is known and its value is correct.


Method NeoLamp.SetOption, uses xsi, pName:PSTRING, pValue:PSTRING
  SetObject xsi
  NioNumber "size", [xsi].dSize, 6, 400
  NioNumber "glow", [xsi].dGlow, 0, 1
  NioChoice "shape", [xsi].dShape, "round|square|wide"
  NioChoice "lamps", [xsi].dAll, "one|all"
  NioChoice "dir", [xsi].dVertical, "h|v"
  NioChoice "blink", [xsi].dBlink, "no|last|always"
  ACall xsi.SetOption, pName, pValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLamp.ValueChanged
; Purpose:    Start or stop the blinking.
; Arguments:  None.
; Return:     Nothing.


Method NeoLamp.ValueChanged, uses xbx xdi xsi
  SetObject xsi
  xor edi, edi
  .if [xsi].dBlink == NLB_ALWAYS
    mov edi, TRUE
  .elseif [xsi].dBlink == NLB_LAST && [xsi].Zones.dCount != 0
    mov xbx, $OCall(xsi.GetZone, addr [xsi].r8Value)
    mov eax, [xsi].Zones.dCount
    dec eax
    OCall [xsi].Zones::DataCollection.ItemAt, eax
    .if xax == xbx
      mov edi, TRUE
    .endif
  .endif
  .if edi != [xsi].dBlinking
    mov [xsi].dBlinking, edi
    m2z [xsi].dDark
    .if edi != FALSE
      invoke SetTimer, [xsi].hWnd, NLP_TIMER, NLP_PERIOD, NULL
    .else
      invoke KillTimer, [xsi].hWnd, NLP_TIMER
    .endif
  .endif
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLamp.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.


Method NeoLamp.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoLampClass, $MethodAddr(NeoLamp.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLamp.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.


Method NeoLamp.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoLampID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
