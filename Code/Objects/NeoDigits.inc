; ==================================================================================================
; Title:      NeoDigits.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDigits objects.
; Notes:      Version C.1.0, January 2027
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDigitsClass, "OAC_NeoDigits"
else
  externdef szNeoDigitsClass:CHR                            ;Defined in the object library
endif

DEF_NEODIGITS          textequ <DEF_NEOCONTROL>


; --------------------------------------------------------------------------------------------------
; Object:     NeoDigits
; Purpose:    Show a value with seven-segment digits.
; Notes:      - Options besides those of NeoIndicator:
;                 digits=4          Number of digits with the sign, 1 to 10. Too long values are ----
;                 stroke=14         Thickness of the segments, % of the height
;                 slant=8           Angle in degrees, 0 to 20
;                 ghost=1           Show the dark segments
;                 lead=0            1 = zeros before the number
;             - The unit is at the right side.
;             - Dialog resource:
;                 CONTROL "Time|digits=6; lead=1; max=999999", ID, "OAC_NeoDigits", 0, x, y, w, h

Object NeoDigits, NeoDigitsID, NeoIndicator
  RedefineMethod    PaintBody
  RedefineMethod    SetOption,        PSTRING, PSTRING
  StaticMethod      Startup
  RedefineMethod    WndProc,          DWORD, WPARAM, LPARAM

  Private
  StaticMethod      DrawSegment,      REAL4, REAL4, REAL4, REAL4, COLORREF
  StaticMethod      GetDigits,        PSTRING
  PrivateEnd

  DefineVariable    dDigits,          DWORD,      4
  DefineVariable    dStroke,          DWORD,      14    ;[% of the height]
  DefineVariable    dSlant,           DWORD,      8     ;[degree]
  DefineVariable    dGhost,           DWORD,      TRUE
  DefineVariable    dLeading,         DWORD,      FALSE

  ;Set by PaintBody
  DefineVariable    r4Stroke,         REAL4,      0.0
  DefineVariable    r4Skew,           REAL4,      0.0   ;Tangent of the slant
  DefineVariable    r4Base,           REAL4,      0.0   ;Lower side of the digits

  RedefineVariable  pClassName,       offset szNeoDigitsClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.const
;      a
;    f   b       a = BIT00 to g = BIT06
;      g
;    e   c
;      d
NeoDigitMasks         BYTE  3Fh, 06h, 5Bh, 4Fh, 66h, 6Dh, 7Dh, 07h, 7Fh, 6Fh

;;;;Draw a segment in the color of the value or as dark segment. ebx = mask of the digit
NdgSegment macro Mask:req, X1:req, Y1:req, X2:req, Y2:req
  .if ebx & Mask
    OCall xsi.DrawSegment, X1, Y1, X2, Y2, dColor
  .elseif [xsi].dGhost != FALSE
    OCall xsi.DrawSegment, X1, Y1, X2, Y2, dClrDark
  .endif
endm

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDigits.DrawSegment
; Purpose:    Draw one segment, a line with two tips.
; Arguments:  Arg1: Start X.
;             Arg2: Start Y.
;             Arg3: End X.
;             Arg4: End Y, the line is horizontal or vertical.
;             Arg5: Color.
; Return:     Nothing.


Method NeoDigits.DrawSegment, uses xdi xsi, r4X1:REAL4, r4Y1:REAL4, r4X2:REAL4, r4Y2:REAL4, dColor:COLORREF
  local Points[6]:PXC_POINT, r4Gap:REAL4, r4Half:REAL4

  SetObject xsi
  ;r4Gap = max(0.08*xsi.r4Stroke, 0.6*xsi.r4Unit)
  fld $CReal4(0.08)
  fmul [xsi].r4Stroke
  fld $CReal4(0.6)
  fmul [xsi].r4Unit
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fstp r4Gap
  fld $CReal4(0.5)
  fmul [xsi].r4Stroke
  fstp r4Half
  lea xdi, Points
  ;abs(r4X2 - r4X1) > abs(r4Y2 - r4Y1)
  fld r4X2
  fsub r4X1
  fabs
  fld r4Y2
  fsub r4Y1
  fabs
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    fld r4X1
    fadd r4Gap
    fstp r4X1
    fld r4X2
    fsub r4Gap
    fstp r4X2
    fld r4X1
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X1
    fadd r4Half
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fsub r4Half
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X2
    fsub r4Half
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fsub r4Half
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X2
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X2
    fsub r4Half
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fadd r4Half
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X1
    fadd r4Half
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fadd r4Half
    fstp [xdi].PXC_POINT.y
  .else
    fld r4Y1
    fadd r4Gap
    fstp r4Y1
    fld r4Y2
    fsub r4Gap
    fstp r4Y2
    fld r4X1
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X1
    fadd r4Half
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fadd r4Half
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X1
    fadd r4Half
    fstp [xdi].PXC_POINT.x
    fld r4Y2
    fsub r4Half
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X1
    fstp [xdi].PXC_POINT.x
    fld r4Y2
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X1
    fsub r4Half
    fstp [xdi].PXC_POINT.x
    fld r4Y2
    fsub r4Half
    fstp [xdi].PXC_POINT.y
    add xdi, sizeof(PXC_POINT)
    fld r4X1
    fsub r4Half
    fstp [xdi].PXC_POINT.x
    fld r4Y1
    fadd r4Half
    fstp [xdi].PXC_POINT.y
  .endif
  ;Slant
  lea xdi, Points
  mov ecx, 6
  .while ecx != 0
    ;xdi.PXC_POINT.x = xdi.PXC_POINT.x + xsi.r4Skew*(xsi.r4Base - xdi.PXC_POINT.y)
    fld [xsi].r4Base
    fsub [xdi].PXC_POINT.y
    fmul [xsi].r4Skew
    fadd [xdi].PXC_POINT.x
    fstp [xdi].PXC_POINT.x
    add xdi, sizeof(PXC_POINT)
    dec ecx
  .endw
  OCall xsi.DrawShape, addr Points, 6, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDigits.GetDigits
; Purpose:    Return one character for each digit, without the decimal point.
; Arguments:  Arg1: -> Buffer, 16 characters.
; Return:     Nothing.


Method NeoDigits.GetDigits, uses xbx xdi xsi, pBuffer:PSTRING
  local cText[40]:CHR, dMinus:DWORD, dCount:DWORD

  SetObject xsi
  OCall xsi.FormatValue, addr [xsi].r8Shown, [xsi].dDecimals, addr cText
  m2z dMinus
  lea xbx, cText
  .if cText == '-'
    inc dMinus
    add xbx, sizeof(CHR)
  .endif
  ;Remove the decimal point
  lea xdi, cText
  m2z dCount
  .while CHR ptr [xbx] != 0
    mov $IndChr, CHR ptr [xbx]
    .if $IndChr != '.'
      mov CHR ptr [xdi], $IndChr
      add xdi, sizeof(CHR)
      inc dCount
    .endif
    add xbx, sizeof(CHR)
  .endw
  mov xdi, pBuffer
  mov ebx, [xsi].dDigits
  sub ebx, dMinus
  sub ebx, dCount                                       ;Digits that are left
  .if SIGN?
    mov ebx, [xsi].dDigits                              ;No room for the number
    .while ebx != 0
      mov CHR ptr [xdi], '-'
      add xdi, sizeof(CHR)
      dec ebx
    .endw
  .else
    .if dMinus != 0 && [xsi].dLeading != FALSE
      mov CHR ptr [xdi], '-'
      add xdi, sizeof(CHR)
    .endif
    .while ebx != 0
      mov CHR ptr [xdi], ' '
      .if [xsi].dLeading != FALSE
        mov CHR ptr [xdi], '0'
      .endif
      add xdi, sizeof(CHR)
      dec ebx
    .endw
    .if dMinus != 0 && [xsi].dLeading == FALSE
      mov CHR ptr [xdi], '-'
      add xdi, sizeof(CHR)
    .endif
    lea xbx, cText
    .while dCount != 0
      mov $IndChr, CHR ptr [xbx]
      mov CHR ptr [xdi], $IndChr
      add xbx, sizeof(CHR)
      add xdi, sizeof(CHR)
      dec dCount
    .endw
  .endif
  mov CHR ptr [xdi], 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDigits.PaintBody
; Purpose:    Paint the digits, the title and the unit.
; Arguments:  None.
; Return:     Nothing.


Method NeoDigits.PaintBody, uses xbx xdi xsi
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4
  local r4Margin:REAL4, r4Head:REAL4, r4UnitW:REAL4, r4RoomW:REAL4, r4RoomH:REAL4, r4High:REAL4
  local r4Wide:REAL4, r4Step:REAL4, r4Total:REAL4, r4Left:REAL4, r4Right:REAL4, r4Start:REAL4
  local r4A:REAL4, r4G:REAL4, r4D:REAL4, r4Work:REAL4
  local dColor:COLORREF, dClrDark:COLORREF, dIndex:DWORD, dLength:DWORD, cDigits[16]:CHR, cTitle[128]:CHR

  SetObject xsi
  invoke GetWindowText, [xsi].hWnd, addr cTitle, lengthof cTitle
  mov dLength, $32($invoke(StrLength, addr [xsi].cUnit))
  fld $CReal4(10.0)
  fmul [xsi].r4Unit
  fstp r4Margin
  fld r4Margin
  fstp r4Head
  ;r4T1 = r4Margin + 8*xsi.r4Unit
  fld $CReal4(8.0)
  fmul [xsi].r4Unit
  fadd r4Margin
  fstp r4T1
  fld $CReal4(13.0)
  fmul [xsi].r4Unit
  fstp r4T2
  OCall xsi.DrawString, addr cTitle, r4Margin, r4T1, r4T2, [xsi].dClrDim, NIA_LEFT
  .if cTitle != 0
    ;r4Head = r4Head + 20*xsi.r4Unit
    fld $CReal4(20.0)
    fmul [xsi].r4Unit
    fadd r4Head
    fstp r4Head
  .endif
  fldz
  fstp r4UnitW
  .if dLength != 0
    ;r4UnitW = 10*(dLength + 1)*xsi.r4Unit
    fild dLength
    fadd $CReal4(1.0)
    fmul $CReal4(10.0)
    fmul [xsi].r4Unit
    fstp r4UnitW
  .endif
  ;r4RoomW = xsi.r4Width - 2*r4Margin - r4UnitW
  fld $CReal4(2.0)
  fmul r4Margin
  fsubr [xsi].r4Width
  fsub r4UnitW
  fstp r4RoomW
  ;r4RoomH = xsi.r4Height - r4Margin - r4Head
  fld [xsi].r4Height
  fsub r4Margin
  fsub r4Head
  fstp r4RoomH
  fild [xsi].dSlant
  fmul $CReal4(0.0174532925)
  fstp r4Work
  ;xsi.r4Skew = sin(r4Work)/cos(r4Work)
  fld r4Work
  fsin
  fld r4Work
  fcos
  fdivp st(1), st(0)
  fstp [xsi].r4Skew
  ;r4High = max(min(r4RoomH, r4RoomW/(0.78*xsi.dDigits + xsi.r4Skew)), 4)
  fld r4RoomH
  fld $CReal4(0.78)
  fimul [xsi].dDigits
  fadd [xsi].r4Skew
  fdivr r4RoomW
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fld $CReal4(4.0)
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fstp r4High
  ;xsi.r4Stroke = r4High*xsi.dStroke/100
  fld r4High
  fimul [xsi].dStroke
  fdiv $CReal4(100.0)
  fstp [xsi].r4Stroke
  fld $CReal4(0.5)
  fmul r4High
  fstp r4Wide
  fld $CReal4(0.78)
  fmul r4High
  fstp r4Step
  ;r4Total = xsi.dDigits*r4Step + xsi.r4Skew*r4High
  fild [xsi].dDigits
  fmul r4Step
  fld [xsi].r4Skew
  fmul r4High
  faddp st(1), st(0)
  fstp r4Total
  ;r4Start = r4Margin + max(0, 0.5*(r4RoomW - r4Total))
  fldz
  fld r4RoomW
  fsub r4Total
  fmul $CReal4(0.5)
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fadd r4Margin
  fstp r4Start
  ;r4Work = r4Head + 0.5*(r4RoomH - r4High)
  fld r4RoomH
  fsub r4High
  fmul $CReal4(0.5)
  fadd r4Head
  fstp r4Work
  fld r4Work
  fadd r4High
  fstp [xsi].r4Base
  ;Middle of the horizontal segments
  ;r4A = r4Work + 0.5*xsi.r4Stroke
  fld $CReal4(0.5)
  fmul [xsi].r4Stroke
  fadd r4Work
  fstp r4A
  ;r4G = r4Work + 0.5*r4High
  fld $CReal4(0.5)
  fmul r4High
  fadd r4Work
  fstp r4G
  ;r4D = xsi.r4Base - 0.5*xsi.r4Stroke
  fld $CReal4(0.5)
  fmul [xsi].r4Stroke
  fsubr [xsi].r4Base
  fstp r4D

  mov dColor, $32($OCall(xsi.GetValueColor, addr [xsi].r8Shown))
  OCall [xsi].pTheme::NeoTheme.MixColors, [xsi].dClrBack, [xsi].dClrTrack, 140
  mov dClrDark, eax
  OCall xsi.GetDigits, addr cDigits
  lea xdi, cDigits
  ;r4Left = r4Start + 0.5*xsi.r4Stroke
  fld $CReal4(0.5)
  fmul [xsi].r4Stroke
  fadd r4Start
  fstp r4Left
  m2z dIndex
  .while CHR ptr [xdi] != 0
    movzx eax, CHR ptr [xdi]
    xor ebx, ebx
    .if eax == '-'
      mov ebx, 40h
    .elseif eax != ' '
      sub eax, '0'
      lea xcx, NeoDigitMasks
      movzx ebx, BYTE ptr [xcx + xax]
    .endif
    fld r4Left
    fadd r4Wide
    fstp r4Right
    NdgSegment 01h, r4Left, r4A, r4Right, r4A
    NdgSegment 02h, r4Right, r4A, r4Right, r4G
    NdgSegment 04h, r4Right, r4G, r4Right, r4D
    NdgSegment 08h, r4Left, r4D, r4Right, r4D
    NdgSegment 10h, r4Left, r4G, r4Left, r4D
    NdgSegment 20h, r4Left, r4A, r4Left, r4G
    NdgSegment 40h, r4Left, r4G, r4Right, r4G

    ;Decimal point
    .if [xsi].dDecimals != 0
      mov eax, [xsi].dDigits
      dec eax
      sub eax, [xsi].dDecimals
      .if eax == dIndex
        ;r4T1 = r4Right + 0.14*r4High - 0.5*xsi.r4Stroke
        fld $CReal4(0.14)
        fmul r4High
        fadd r4Right
        fld $CReal4(0.5)
        fmul [xsi].r4Stroke
        fsubp st(1), st(0)
        fstp r4T1
        fld [xsi].r4Base
        fsub [xsi].r4Stroke
        fstp r4T2
        fld $CReal4(0.25)
        fmul [xsi].r4Stroke
        fstp r4T3
        OCall xsi.DrawBox, r4T1, r4T2, [xsi].r4Stroke, [xsi].r4Stroke, r4T3, dColor
      .endif
    .endif
    fld r4Left
    fadd r4Step
    fstp r4Left
    add xdi, sizeof(CHR)
    inc dIndex
  .endw
  ;r4T1 = r4Start + r4Total + 4*xsi.r4Unit
  fld r4Start
  fadd r4Total
  fld $CReal4(4.0)
  fmul [xsi].r4Unit
  faddp st(1), st(0)
  fstp r4T1
  ;r4T2 = xsi.r4Base - 9*xsi.r4Unit
  fld $CReal4(9.0)
  fmul [xsi].r4Unit
  fsubr [xsi].r4Base
  fstp r4T2
  fld $CReal4(18.0)
  fmul [xsi].r4Unit
  fstp r4T3
  OCall xsi.DrawString, addr [xsi].cUnit, r4T1, r4T2, r4T3, [xsi].dClrText, NIA_LEFT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDigits.SetOption
; Purpose:    Set one option.
; Arguments:  Arg1: -> Name.
;             Arg2: -> Value.
; Return:     eax = TRUE if the option is known and its value is correct.


Method NeoDigits.SetOption, uses xsi, pName:PSTRING, pValue:PSTRING
  SetObject xsi
  NioNumber "digits", [xsi].dDigits, 1, 10
  NioNumber "stroke", [xsi].dStroke, 4, 24
  NioNumber "slant", [xsi].dSlant, 0, 20
  NioNumber "ghost", [xsi].dGhost, 0, 1
  NioNumber "lead", [xsi].dLeading, 0, 1
  ACall xsi.SetOption, pName, pValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDigits.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.


Method NeoDigits.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoDigitsClass, $MethodAddr(NeoDigits.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDigits.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.


Method NeoDigits.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoDigitsID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
