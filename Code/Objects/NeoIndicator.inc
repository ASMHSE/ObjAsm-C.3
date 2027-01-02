; ==================================================================================================
; Title:      NeoIndicator.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoIndicator objects.
; Notes:      Version C.1.0, January 2027
;               - Initial release.
; ==================================================================================================


ifndef NEO_CLR_DEFAULT
NEO_CLR_DEFAULT       equ   0FF000000h                  ;CLR_DEFAULT, color of the theme
endif

;Messages
NINM_SETVALUE         equ   WM_USER + 1                 ;wParam = channel, lParam = whole number
NINM_GETVALUE         equ   WM_USER + 2                 ;wParam = channel, returns the rounded value
NINM_SETREAL          equ   WM_USER + 3                 ;wParam = channel, lParam -> REAL8
NINM_GETREAL          equ   WM_USER + 4                 ;wParam = channel, lParam -> REAL8
NINM_SETOPTIONS       equ   WM_USER + 5                 ;lParam -> Text, see NeoIndicator
NINM_RESETPEAK        equ   WM_USER + 6
WM_NEO_INDSTEP        equ   WM_USER + 200               ;Private message, lParam = time [0.1 ms]

NEO_IND_CHANNELS      equ   4                           ;Channels of an indicator
NEO_IND_ZONETEXT      equ   32                          ;Characters of the name of a zone
NEO_IND_POINTS        equ   64                          ;Maximal number of points of a shape

if TARGET_STR_TYPE eq STR_TYPE_WIDE                     ;Register for a character
  $IndChr             textequ <ax>
else
  $IndChr             textequ <al>
endif

;Text (dTextMode)
NIT_NONE              equ   0
NIT_VALUE             equ   1
NIT_PERCENT           equ   2
NIT_ZONE              equ   3                           ;Name of the zone
NIT_BOTH              equ   4                           ;Value and name of the zone

;Color (dColorMode)
NIC_ZONES             equ   0                           ;Of the zone, LED segments have their own one
NIC_ACCENT            equ   1
NIC_NOW               equ   2                           ;All LED segments: of the zone of the value

;Peak memory (dPeakMode)
NIP_OFF               equ   0
NIP_FALL              equ   1                           ;The highest value falls back after a while
NIP_STAY              equ   2                           ;The highest value stays
NIP_BOTH              equ   3                           ;The lowest and the highest value stay

;Colors of a zone (NEO_ZONE.dKind)
NZC_ACCENT            equ   0
NZC_GOOD              equ   1
NZC_WARNING           equ   2
NZC_ERROR             equ   3
NZC_NEUTRAL           equ   4
NZC_OWN               equ   5                           ;NEO_ZONE.dColor

;Position of a text (DrawString)
NIA_CENTER            equ   0
NIA_LEFT              equ   1
NIA_RIGHT             equ   2
NIA_BOLD              equ   4

NEO_ZONE struct                                         ;Item of NeoIndicator.Zones
  r8To        REAL8     ?                               ;End of the zone
  dKind       DWORD     ?                               ;NZC_xxx
  dColor      COLORREF  ?                               ;NZC_OWN
  cName       CHR       NEO_IND_ZONETEXT dup(?)
NEO_ZONE ends
PNEO_ZONE typedef ptr NEO_ZONE

NEO_IND_FONT struct                                     ;Item of NeoIndicator.Fonts
  hBase       HFONT     ?                               ;Font of the control
  hFont       HFONT     ?
  dSize       DWORD     ?                               ;Height in pixels
  dBold       DWORD     ?
NEO_IND_FONT ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoIndicator
; Purpose:    Base of the controls that show a measured value: NeoGauge, NeoMeter, NeoLevel, NeoDigits and
;             NeoLamp.
; Notes:      - Value: SetValue or NINM_SETREAL for a REAL8, NINM_SETVALUE for a whole number. Some
;               indicators have several channels, the first one is 0.
;             - Everything else is set with a text of options, NINM_SETOPTIONS or SetOptions:
;               "max=180; unit=km/h; zones=120 accent Normal, 180 error Too fast". Options that are
;               not in the text stay as they are. All indicators know these options:
;                 title=text        Same as the window text
;                 min=, max=        Range
;                 value=            Value of the first channel
;                 dec=0             Decimal places, 0 to 6
;                 unit=text
;                 text=value        none, value, percent, zone (name of the zone) or both
;                 zones=            End, color and name of each zone, separated by commas. Colors: accent,
;                                   good, warning, error, neutral or #RRGGBB. "zones=" removes them
;                 color=zones       zones, accent or now
;                 limit=none        Value with a mark
;                 peak=off          off, fall, stay or both. Peak memory, NINM_RESETPEAK starts it again
;                 glide=300         Time [ms] that the indicator needs for most of the way, 0 = it jumps
;                 frame=0           1 = frame around the control
;                 ticks=1, step=20, minor=4, nums=1   Scale: marks, distance of the marks, parts between
;                                   two marks, numbers
;             - Dialog resource: the title and the options are in the text, separated by |.
;                 CONTROL "Speed|max=180; unit=km/h", ID, "OAC_NeoGauge", 0, x, y, w, h
;             - Distances in the options are pixels at 96 DPI.
;             - High contrast has only one color for all zones. Gaps, marks and the text show the state.
;             - The control jumps if the animations of Windows are switched off.
;             - The mouse goes through to the parent. Screen readers get title, value and name of the zone.
;             - Descendants redefine PaintBody and SetOption. They draw with PixelCanvas, the methods
;               DrawXxx have positions in pixels, where x.0 is the left side of a pixel.

Object NeoIndicator, NeoIndicatorID, NeoControl
  RedefineMethod    Done
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    Paint,            PRECT

  ;For descendants
  VirtualMethod     PaintBody
  VirtualMethod     SetOption,        PSTRING, PSTRING
  VirtualMethod     ValueChanged

  VirtualMethod     GetValue,         DWORD, POINTER
  VirtualMethod     ResetPeak
  VirtualMethod     SetOptions,       PSTRING
  VirtualMethod     SetValue,         DWORD, POINTER

  ;Tools
  StaticMethod      AddUnit,          PSTRING
  StaticMethod      AddZones,         PSTRING
  StaticMethod      DrawBand,         REAL4, REAL4, REAL4, REAL4, REAL4, REAL4, COLORREF
  StaticMethod      DrawBox,          REAL4, REAL4, REAL4, REAL4, REAL4, COLORREF
  StaticMethod      DrawRule,         REAL4, REAL4, REAL4, REAL4, REAL4, COLORREF
  StaticMethod      DrawShape,        POINTER, DWORD, COLORREF
  StaticMethod      DrawString,       PSTRING, REAL4, REAL4, REAL4, COLORREF, DWORD
  StaticMethod      FitSize,          PSTRING, REAL4, REAL4, DWORD
  StaticMethod      FormatMark,       POINTER, PSTRING
  StaticMethod      FormatValue,      POINTER, DWORD, PSTRING
  StaticMethod      GetFullLabel,     PSTRING
  StaticMethod      GetLabel,         PSTRING
  StaticMethod      GetPart,          POINTER
  StaticMethod      GetStep
  StaticMethod      GetSizedFont,     DWORD, DWORD
  StaticMethod      GetTextOn,        COLORREF
  StaticMethod      GetTextWidth,     PSTRING, REAL4, DWORD
  StaticMethod      GetValueColor,    POINTER
  StaticMethod      GetZone,          POINTER
  StaticMethod      GetZoneColor,     POINTER
  StaticMethod      IsAnimated
  StaticMethod      ParseChoice,      PSTRING, PSTRING, POINTER
  StaticMethod      ParseNumber,      PSTRING, POINTER, SDWORD, SDWORD
  StaticMethod      StartMoving

  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDestroy,        WPARAM, LPARAM
  RedefineMethod    OnNcHitTest,      WPARAM, LPARAM
  VirtualEvent      OnGetDlgCode,     WM_GETDLGCODE
  VirtualEvent      OnGetReal,        NINM_GETREAL
  VirtualEvent      OnGetValue,       NINM_GETVALUE
  VirtualEvent      OnResetPeak,      NINM_RESETPEAK
  VirtualEvent      OnSetOptions,     NINM_SETOPTIONS
  VirtualEvent      OnSetReal,        NINM_SETREAL
  VirtualEvent      OnSetValue,       NINM_SETVALUE
  VirtualEvent      OnStep,           WM_NEO_INDSTEP

  Private
  StaticMethod      Animate
  StaticMethod      FlushFonts
  StaticMethod      UpdatePeak,       DWORD
  PrivateEnd

  ;Options
  DefineVariable    r8Min,            REAL8,      0.0
  DefineVariable    r8Max,            REAL8,      100.0
  DefineVariable    r8Limit,          REAL8,      0.0
  DefineVariable    r8Step,           REAL8,      20.0  ;Distance of the marks of the scale
  DefineVariable    dHasLimit,        DWORD,      FALSE
  DefineVariable    dDecimals,        DWORD,      0
  DefineVariable    dTextMode,        DWORD,      NIT_VALUE
  DefineVariable    dColorMode,       DWORD,      NIC_ZONES
  DefineVariable    dPeakMode,        DWORD,      NIP_OFF
  DefineVariable    dGlide,           DWORD,      300   ;[ms]
  DefineVariable    dFrame,           DWORD,      FALSE
  DefineVariable    dTicks,           DWORD,      TRUE
  DefineVariable    dMinor,           DWORD,      4
  DefineVariable    dNumbers,         DWORD,      TRUE
  DefineVariable    dChannels,        DWORD,      1     ;Channels in use
  DefineVariable    cUnit,            CHR,        16 dup(0)

  ;Values of the channels
  DefineVariable    r8Value,          REAL8,      NEO_IND_CHANNELS dup(0.0)
  DefineVariable    r8Shown,          REAL8,      NEO_IND_CHANNELS dup(0.0)  ;It follows r8Value
  DefineVariable    r8High,           REAL8,      NEO_IND_CHANNELS dup(0.0)
  DefineVariable    r8Low,            REAL8,      NEO_IND_CHANNELS dup(0.0)
  DefineVariable    sdHold,           SDWORD,     NEO_IND_CHANNELS dup(0)  ;[0.1 ms] Until r8High falls
  DefineVariable    sdSpoken,         SDWORD,     80000000h  ;Last value for screen readers

  ;Set by Paint for PaintBody
  DefineVariable    r4Unit,           REAL4,      1.0   ;Pixels of 1/96 inch
  DefineVariable    r4Width,          REAL4,      0.0
  DefineVariable    r4Height,         REAL4,      0.0
  DefineVariable    dClrText,         COLORREF,   0
  DefineVariable    dClrDim,          COLORREF,   0     ;Title and names
  DefineVariable    dClrEdge,         COLORREF,   0
  DefineVariable    dClrTrack,        COLORREF,   0     ;Dark LEDs, empty bar
  DefineVariable    dClrFace,         COLORREF,   0
  DefineVariable    dClrBack,         COLORREF,   0     ;Behind the indicator

  DefineVariable    dLastTick,        DWORD,      0     ;[0.1 ms] 0 = the movement starts
  DefineVariable    dMoving,          DWORD,      FALSE ;The thread sends WM_NEO_INDSTEP
  DefineVariable    dPending,         DWORD,      FALSE ;The last WM_NEO_INDSTEP was not processed yet
  DefineVariable    dQuit,            DWORD,      FALSE ;Command for the thread
  DefineVariable    dReady,           DWORD,      FALSE ;Zones and Fonts are initialized
  DefineVariable    hThread,          HANDLE,     0
  DefineVariable    hWake,            HANDLE,     0     ;Event
  Embed             Zones,            DataCollection    ;NEO_ZONE, sorted
  Embed             Fonts,            DataCollection    ;NEO_IND_FONT
ObjectEnd


; ==================================================================================================
;    Macros for SetOption of the descendants
; ==================================================================================================

;;Number with limits
NioNumber macro cName:req, Variable:req, sdLow:req, sdHigh:req
  invoke StrIComp, pName, $OfsCStr(cName)
  .if eax == 0
    OCall xsi.ParseNumber, pValue, addr Variable, sdLow, sdHigh
    ExitMethod
  .endif
endm

;;One of several words, separated by |
NioChoice macro cName:req, Variable:req, cWords:req
  invoke StrIComp, pName, $OfsCStr(cName)
  .if eax == 0
    OCall xsi.ParseChoice, pValue, $OfsCStr(cWords), addr Variable
    ExitMethod
  .endif
endm


; ==================================================================================================

if IMPLEMENT

NEO_IND_OPTIONS       equ   1024                        ;Characters of the title and the options
NEO_IND_HOLD          equ   12000                       ;[0.1 ms] Until the highest value falls
NEO_IND_FALL          equ   25000                       ;[0.1 ms] Fall over the whole range
NEO_IND_FLUSH_MIN     equ   10                          ;[0.1 ms] A shorter DwmFlush has not waited
NEO_IND_MARKS         equ   100                         ;Maximal number of marks of a scale
NEO_IND_CORNER        equ   8                           ;Lines of a round corner

NeoIndFlushProc       typedef proto
PNeoIndFlushProc      typedef ptr NeoIndFlushProc

.const
align 4
;Accent is not used
NeoIndLight           COLORREF 0, $RGB(022,135,026), $RGB(227,154,000), $RGB(196,043,028), $RGB(135,135,135)
NeoIndDark            COLORREF 0, $RGB(108,203,095), $RGB(252,196,025), $RGB(255,123,132), $RGB(150,150,150)

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.AddUnit
; Purpose:    Add the unit to a number. % and the degree sign follow it without a space.
; Arguments:  Arg1: -> Buffer.
; Return:     Nothing.


Method NeoIndicator.AddUnit, uses xdi xsi, pBuffer:PSTRING
  SetObject xsi
  mov xdi, pBuffer
  .if [xsi].cUnit != 0
    .if ([xsi].cUnit != '%' && [xsi].cUnit != 0B0h) || [xsi].cUnit[sizeof(CHR)] != 0
      invoke StrCat, xdi, $OfsCStr(" ")
    .endif
    invoke StrCat, xdi, addr [xsi].cUnit
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.AddZones
; Purpose:    Replace the zones.
; Arguments:  Arg1: -> Text: "end color name, end color name".
; Return:     eax = TRUE if the text is correct.


Method NeoIndicator.AddZones, uses xbx xdi xsi, pText:PSTRING
  local cPart[128]:CHR, pZone:PNEO_ZONE, dResult:DWORD, dIndex:DWORD

  SetObject xsi
  OCall [xsi].Zones::DataCollection.DisposeAll
  mov dResult, TRUE
  mov xdi, pText
  .while CHR ptr [xdi] != 0
    ;Copy one zone
    xor ebx, ebx
    lea xdx, cPart
    .while CHR ptr [xdi] != 0 && CHR ptr [xdi] != ','
      mov $IndChr, CHR ptr [xdi]
      .if ebx < lengthof cPart - 1 && !(ebx == 0 && $IndChr == ' ')
        mov CHR ptr [xdx], $IndChr
        add xdx, sizeof(CHR)
        inc ebx
      .endif
      add xdi, sizeof(CHR)
    .endw
    mov CHR ptr [xdx], 0
    .if CHR ptr [xdi] != 0
      add xdi, sizeof(CHR)
    .endif
    .continue .if ebx == 0

    ;End
    MemAlloc sizeof(NEO_ZONE), MEM_INIT_ZERO
    .break .if xax == NULL
    mov pZone, xax
    lea xbx, cPart
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ' '
      add xbx, sizeof(CHR)
    .endw
    .if CHR ptr [xbx] != 0
      mov CHR ptr [xbx], 0
      add xbx, sizeof(CHR)
    .endif
    invoke StrToSt0, addr cPart
    .if eax != f_OK
      mov dResult, FALSE
      fldz
    .endif
    mov xax, pZone
    fstp [xax].NEO_ZONE.r8To

    ;Color
    .while CHR ptr [xbx] == ' '
      add xbx, sizeof(CHR)
    .endw
    lea xdx, cPart
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ' '
      mov $IndChr, CHR ptr [xbx]
      mov CHR ptr [xdx], $IndChr
      add xbx, sizeof(CHR)
      add xdx, sizeof(CHR)
    .endw
    mov CHR ptr [xdx], 0
    .if cPart == '#'
      invoke hex2dword, addr cPart[sizeof(CHR)]
      bswap eax                                         ;RRGGBB -> COLORREF
      shr eax, 8
      mov xcx, pZone
      mov [xcx].NEO_ZONE.dColor, eax
      mov [xcx].NEO_ZONE.dKind, NZC_OWN
    .elseif cPart != 0
      mov xcx, pZone
      lea xax, [xcx].NEO_ZONE.dKind
      OCall xsi.ParseChoice, addr cPart, $OfsCStr("accent|good|warning|error|neutral"), xax
      .if eax == FALSE
        mov dResult, FALSE
      .endif
    .endif

    ;Name
    .while CHR ptr [xbx] == ' '
      add xbx, sizeof(CHR)
    .endw
    mov xcx, pZone
    lea xdx, [xcx].NEO_ZONE.cName
    invoke StrCCopy, xdx, xbx, NEO_IND_ZONETEXT - 1

    ;Insert it before the first one with a higher end
    m2z dIndex
    .ColForEach [xsi].Zones, ebx
      mov xcx, pZone
      fld [xcx].NEO_ZONE.r8To
      fld [xax].NEO_ZONE.r8To
      fcomip st(0), st(1)
      fstp st(0)
      .if CARRY? || ZERO?
        inc dIndex
      .endif
    .ColNext
    OCall [xsi].Zones::DataCollection.InsertAt, dIndex, pZone
  .endw
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.Animate
; Purpose:    Procedure of the thread. It waits for the refresh of the screen and sends
;             WM_NEO_INDSTEP, see NeoProgress.Animate.
; Arguments:  None.
; Return:     eax = Zero.


Method NeoIndicator.Animate, uses xbx xsi
  local hDwm:HANDLE, pDwmFlush:PNeoIndFlushProc, qCounter:QWORD, qFrequency:QWORD, qStart:QWORD
  local dMissed:DWORD

  SetObject xsi
  m2z pDwmFlush
  m2z dMissed
  invoke QueryPerformanceFrequency, addr qFrequency
  mov hDwm, $invoke(LoadLibraryA, $OfsCStrA("dwmapi.dll"))
  .if xax != 0
    invoke GetProcAddress, hDwm, $OfsCStrA("DwmFlush")
    mov pDwmFlush, xax
  .endif
  .while [xsi].dQuit == FALSE
    .if [xsi].dMoving == FALSE
      invoke WaitForSingleObject, [xsi].hWake, INFINITE
      .continue
    .endif
    invoke IsWindowVisible, [xsi].hWnd
    .if eax == FALSE
      invoke WaitForSingleObject, [xsi].hWake, 200
      .continue
    .endif
    ;A timer has steps of 15.6 ms, the screen e.g. 16.7 ms: the movement would stutter
    mov ebx, 10
    .if pDwmFlush != NULL
      invoke QueryPerformanceCounter, addr qStart
      invoke pDwmFlush
      .if SDWORD ptr eax >= 0
        invoke QueryPerformanceCounter, addr qCounter
        fild qCounter
        fild qStart
        fsubp st(1), st(0)
        fmul $CReal4(10000.0)
        fild qFrequency
        fdivp st(1), st(0)
        fistp qStart
        .if DWORD ptr qStart < NEO_IND_FLUSH_MIN
          inc dMissed
        .else
          m2z dMissed
        .endif
        .if dMissed < 3
          xor ebx, ebx
        .endif
      .endif
    .endif
    .if ebx != 0                                        ;No composition of the desktop
      invoke WaitForSingleObject, [xsi].hWake, ebx
    .endif
    .break .if [xsi].dQuit != FALSE
    .if [xsi].dPending == FALSE
      invoke QueryPerformanceCounter, addr qCounter
      fild qCounter
      fmul $CReal4(10000.0)
      fild qFrequency
      fdivp st(1), st(0)
      fistp qCounter
      mov [xsi].dPending, TRUE
      mov ebx, DWORD ptr qCounter
      invoke PostMessage, [xsi].hWnd, WM_NEO_INDSTEP, 0, xbx
      .if eax == FALSE
        m2z [xsi].dPending
      .endif
    .endif
  .endw
  .if hDwm != 0
    invoke FreeLibrary, hDwm
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.


Method NeoIndicator.Done, uses xsi
  SetObject xsi
  ACall xsi.Done
  .if [xsi].dReady != FALSE
    m2z [xsi].dReady
    OCall xsi.FlushFonts
    OCall [xsi].Fonts::DataCollection.Done
    OCall [xsi].Zones::DataCollection.Done
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.DrawBand
; Purpose:    Fill a part of a ring.
; Arguments:  Arg1: Center X.
;             Arg2: Center Y.
;             Arg3: Outer radius.
;             Arg4: Inner radius.
;             Arg5: Start angle in radians, 0 = top, clockwise.
;             Arg6: Sweep angle in radians.
;             Arg7: Color.
; Return:     Nothing.


Method NeoIndicator.DrawBand, uses xsi, r4X:REAL4, r4Y:REAL4, r4Outer:REAL4, r4Inner:REAL4, \
                              r4Start:REAL4, r4Sweep:REAL4, dColor:COLORREF
  SetObject xsi
  or dColor, 0FF000000h
  fld r4X
  fsub $CReal4(0.5)
  fstp r4X
  fld r4Y
  fsub $CReal4(0.5)
  fstp r4Y
  fld r4Start
  fsub $CReal4(1.570796327)
  fstp r4Start
  OCall [xsi].Canvas::PixelCanvas.FillSmoothPie, r4X, r4Y, r4Outer, r4Inner, r4Start, r4Sweep, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.DrawBox
; Purpose:    Fill a box with round corners.
; Arguments:  Arg1: Left side.
;             Arg2: Upper side.
;             Arg3: Width.
;             Arg4: Height.
;             Arg5: Radius of the corners, it is limited to the half of the smaller side.
;             Arg6: Color.
; Return:     Nothing.


Method NeoIndicator.DrawBox, uses xbx xdi xsi, r4X:REAL4, r4Y:REAL4, r4W:REAL4, r4H:REAL4, \
                             r4Radius:REAL4, dColor:COLORREF
  local Points[NEO_IND_POINTS]:PXC_POINT, r4CX:REAL4, r4CY:REAL4, r4Angle:REAL4, dCorner:DWORD

  SetObject xsi
  ;r4W <= 0
  fld r4W
  fldz
  fcomip st(0), st(1)
  fstp st(0)
  .if !CARRY?
    ExitMethod
  .endif
  ;r4H <= 0
  fld r4H
  fldz
  fcomip st(0), st(1)
  fstp st(0)
  .if !CARRY?
    ExitMethod
  .endif
  ;r4Radius = min(r4Radius, min(r4W, r4H)*0.5)
  fld r4Radius
  fld r4W
  fld r4H
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fmul $CReal4(0.5)
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
  fstp r4Radius
  lea xdi, Points
  ;r4Radius < 0.3
  fld $CReal4(0.3)
  fld r4Radius
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    fld r4X
    fst [xdi].PXC_POINT.x
    fst [xdi + 3*sizeof(PXC_POINT)].PXC_POINT.x
    fadd r4W
    fst [xdi + sizeof(PXC_POINT)].PXC_POINT.x
    fstp [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.x
    fld r4Y
    fst [xdi].PXC_POINT.y
    fst [xdi + sizeof(PXC_POINT)].PXC_POINT.y
    fadd r4H
    fst [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.y
    fstp [xdi + 3*sizeof(PXC_POINT)].PXC_POINT.y
    OCall xsi.DrawShape, addr Points, 4, dColor
    ExitMethod
  .endif
  ;Corners: right top, right bottom, left bottom, left top
  m2z dCorner
  fldz
  fstp r4Angle
  .while dCorner < 4
    .if dCorner < 2
      ;r4CX = r4X + r4W - r4Radius
      fld r4X
      fadd r4W
      fsub r4Radius
      fstp r4CX
    .else
      fld r4X
      fadd r4Radius
      fstp r4CX
    .endif
    .if dCorner == 1 || dCorner == 2
      ;r4CY = r4Y + r4H - r4Radius
      fld r4Y
      fadd r4H
      fsub r4Radius
      fstp r4CY
    .else
      fld r4Y
      fadd r4Radius
      fstp r4CY
    .endif
    mov ebx, NEO_IND_CORNER + 1
    .while ebx != 0
      ;xdi.PXC_POINT.x = r4CX + r4Radius*sin(r4Angle)
      fld r4Angle
      fsin
      fmul r4Radius
      fadd r4CX
      fstp [xdi].PXC_POINT.x
      ;xdi.PXC_POINT.y = r4CY - r4Radius*cos(r4Angle)
      fld r4Angle
      fcos
      fmul r4Radius
      fsubr r4CY
      fstp [xdi].PXC_POINT.y
      add xdi, sizeof(PXC_POINT)
      dec ebx
      .if ebx != 0
        fld r4Angle
        fadd $CReal4(0.196349541)
        fstp r4Angle
      .endif
    .endw
    inc dCorner
  .endw
  OCall xsi.DrawShape, addr Points, 4*(NEO_IND_CORNER + 1), dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.DrawRule
; Purpose:    Draw a line with straight ends.
; Arguments:  Arg1: Start X.
;             Arg2: Start Y.
;             Arg3: End X.
;             Arg4: End Y.
;             Arg5: Thickness.
;             Arg6: Color.
; Return:     Nothing.


Method NeoIndicator.DrawRule, uses xsi, r4X1:REAL4, r4Y1:REAL4, r4X2:REAL4, r4Y2:REAL4, \
                              r4Thick:REAL4, dColor:COLORREF
  local Points[4]:PXC_POINT, r4DX:REAL4, r4DY:REAL4, r4Scale:REAL4

  SetObject xsi
  ;Vector across the line, half of its thickness
  fld r4X2
  fsub r4X1
  fstp r4DX
  fld r4Y2
  fsub r4Y1
  fstp r4DY
  ;r4Scale = sqrt(r4DX*r4DX + r4DY*r4DY)
  fld r4DX
  fmul r4DX
  fld r4DY
  fmul r4DY
  faddp st(1), st(0)
  fsqrt
  fstp r4Scale
  ;r4Scale > 0.01
  fld r4Scale
  fld $CReal4(0.01)
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    ;r4Scale = 0.5*r4Thick/r4Scale
    fld $CReal4(0.5)
    fmul r4Thick
    fdiv r4Scale
    fstp r4Scale
    fld r4DX
    fmul r4Scale
    fstp r4DX
    fld r4DY
    fmul r4Scale
    fstp r4DY
    lea xdx, Points
    fld r4X1
    fadd r4DY
    fstp [xdx].PXC_POINT.x
    fld r4Y1
    fsub r4DX
    fstp [xdx].PXC_POINT.y
    add xdx, sizeof(PXC_POINT)
    fld r4X2
    fadd r4DY
    fstp [xdx].PXC_POINT.x
    fld r4Y2
    fsub r4DX
    fstp [xdx].PXC_POINT.y
    add xdx, sizeof(PXC_POINT)
    fld r4X2
    fsub r4DY
    fstp [xdx].PXC_POINT.x
    fld r4Y2
    fadd r4DX
    fstp [xdx].PXC_POINT.y
    add xdx, sizeof(PXC_POINT)
    fld r4X1
    fsub r4DY
    fstp [xdx].PXC_POINT.x
    fld r4Y1
    fadd r4DX
    fstp [xdx].PXC_POINT.y
    OCall xsi.DrawShape, addr Points, 4, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.DrawShape
; Purpose:    Fill a polygon.
; Arguments:  Arg1: -> PXC_POINTs, they are changed.
;             Arg2: Number of points.
;             Arg3: Color.
; Return:     Nothing.


Method NeoIndicator.DrawShape, uses xsi, pPoints:POINTER, dCount:DWORD, dColor:COLORREF
  SetObject xsi
  mov xdx, pPoints
  mov ecx, dCount
  fld $CReal4(0.5)                                      ;PixelCanvas: x.0 = center of a pixel
  .while ecx != 0
    fld [xdx].PXC_POINT.x
    fsub st(0), st(1)
    fstp [xdx].PXC_POINT.x
    fld [xdx].PXC_POINT.y
    fsub st(0), st(1)
    fstp [xdx].PXC_POINT.y
    add xdx, sizeof(PXC_POINT)
    dec ecx
  .endw
  fstp st(0)
  or dColor, 0FF000000h
  OCall [xsi].Canvas::PixelCanvas.FillSmoothPolygon, pPoints, dCount, dColor, PXC_FILL_WINDING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.DrawString
; Purpose:    Draw a text in one line.
; Arguments:  Arg1: -> Text.
;             Arg2: X position.
;             Arg3: Y position of its middle.
;             Arg4: Height of the font in pixels.
;             Arg5: Color.
;             Arg6: NIA_xxx.
; Return:     Nothing.


Method NeoIndicator.DrawString, uses xbx xdi xsi, pText:PSTRING, r4X:REAL4, r4Y:REAL4, r4Size:REAL4, \
                                dColor:COLORREF, dFlags:DWORD
  local hPrevFont:HFONT, TextSize:POINT, sdX:SDWORD, sdY:SDWORD, sdSize:SDWORD, dLength:DWORD

  SetObject xsi
  mov dLength, $32($invoke(StrLength, pText))
  .if eax != 0
    fld r4Size
    fistp sdSize
    mov eax, dFlags
    and eax, NIA_BOLD
    OCall xsi.GetSizedFont, sdSize, eax
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke GetTextExtentPoint32, [xsi].Canvas.hDC, pText, dLength, addr TextSize
    mov eax, dFlags
    and eax, NIA_LEFT or NIA_RIGHT
    .if eax == NIA_LEFT
      fld r4X
      fistp sdX
    .elseif eax == NIA_RIGHT
      fld r4X
      fisub TextSize.x
      fistp sdX
    .else
      ;sdX = r4X - TextSize.x*0.5
      fild TextSize.x
      fmul $CReal4(0.5)
      fsubr r4X
      fistp sdX
    .endif
    ;sdY = r4Y - TextSize.y*0.5
    fild TextSize.y
    fmul $CReal4(0.5)
    fsubr r4Y
    fistp sdY
    invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
    invoke SetTextColor, [xsi].Canvas.hDC, dColor
    invoke TextOut, [xsi].Canvas.hDC, sdX, sdY, pText, dLength
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    invoke GdiFlush                                     ;PixelCanvas accesses the bitmap directly
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.FitSize
; Purpose:    Return the height of the font for a text that must not be too wide.
; Arguments:  Arg1: -> Text.
;             Arg2: Wanted height of the font in pixels.
;             Arg3: Available width.
;             Arg4: NIA_xxx.
; Return:     st(0) = Height, not more than the wanted one.


Method NeoIndicator.FitSize, uses xsi, pText:PSTRING, r4Size:REAL4, r4Room:REAL4, dFlags:DWORD
  local r4Width:REAL4

  SetObject xsi
  OCall xsi.GetTextWidth, pText, r4Size, dFlags
  fstp r4Width
  ;r4Width > r4Room
  fld r4Width
  fld r4Room
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    ;r4Size = max(r4Size*r4Room/r4Width, 7*xsi.r4Unit)
    fld r4Size
    fmul r4Room
    fdiv r4Width
    fld $CReal4(7.0)
    fmul [xsi].r4Unit
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fstp r4Size
  .endif
  fld r4Size
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.FlushFonts
; Purpose:    Delete the fonts.
; Arguments:  None.
; Return:     Nothing.


Method NeoIndicator.FlushFonts, uses xbx xsi
  SetObject xsi
  .ColForEach [xsi].Fonts, ebx
    invoke DeleteObject, [xax].NEO_IND_FONT.hFont
  .ColNext
  OCall [xsi].Fonts::DataCollection.DisposeAll
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.FormatMark
; Purpose:    Convert a number of the scale to text, without unnecessary decimal places.
; Arguments:  Arg1: -> REAL8.
;             Arg2: -> Buffer, 40 characters.
; Return:     Nothing.


Method NeoIndicator.FormatMark, uses xbx xdi, pNumber:POINTER, pBuffer:PSTRING
  OCall pSelf::NeoIndicator.FormatValue, pNumber, 3, pBuffer
  mov xdi, pBuffer
  invoke StrLength, xdi
  .while eax > 1
    dec eax
    movzx ecx, CHR ptr [xdi + sizeof(CHR)*xax]
    .break .if ecx != '0' && ecx != '.'
    mov CHR ptr [xdi + sizeof(CHR)*xax], 0
    .break .if ecx == '.'
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.FormatValue
; Purpose:    Convert a number to text.
; Arguments:  Arg1: -> REAL8.
;             Arg2: Decimal places.
;             Arg3: -> Buffer, 40 characters.
; Return:     Nothing.


Method NeoIndicator.FormatValue, uses xbx xdi, pNumber:POINTER, dPlaces:DWORD, pBuffer:PSTRING
  mov xbx, pNumber
  mov xdi, pBuffer
  fld REAL8 ptr [xbx]
  invoke St0ToStr, xdi, 0, dPlaces, f_NOR
  fstp st(0)
  ;-0 or -0.0?
  .if CHR ptr [xdi] == '-'
    lea xcx, [xdi + sizeof(CHR)]
    .while CHR ptr [xcx] == '0' || CHR ptr [xcx] == '.'
      add xcx, sizeof(CHR)
    .endw
    .if CHR ptr [xcx] == 0
      lea xax, [xdi + sizeof(CHR)]
      invoke StrCopy, xdi, xax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.


Method NeoIndicator.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local cText[256]:CHR, cLabel[128]:CHR, sdNumber:SDWORD

  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_ProgressBarControlTypeId
  mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_RANGE
  fld [xsi].r8Value
  fistp sdNumber
  m2m [xbx].NEO_ACCESS_INFO.sdValue, sdNumber, eax
  fld [xsi].r8Min
  fistp sdNumber
  m2m [xbx].NEO_ACCESS_INFO.sdMin, sdNumber, eax
  fld [xsi].r8Max
  fistp sdNumber
  m2m [xbx].NEO_ACCESS_INFO.sdMax, sdNumber, eax
  or [xbx].NEO_ACCESS_INFO.dFlags, NAF_READONLY
  .if [xbx].NEO_ACCESS_INFO.pName != NULL
    ;"Title: value unit, name of the zone"
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_NAME
    invoke GetWindowText, [xsi].hWnd, addr cText, 64
    .if eax != 0
      invoke StrCat, addr cText, $OfsCStr(": ")
    .endif
    OCall xsi.FormatValue, addr [xsi].r8Value, [xsi].dDecimals, addr cLabel
    OCall xsi.AddUnit, addr cLabel
    invoke StrCat, addr cText, addr cLabel
    OCall xsi.GetZone, addr [xsi].r8Value
    .if xax != NULL && [xax].NEO_ZONE.cName != 0
      lea xdi, [xax].NEO_ZONE.cName
      invoke StrCat, addr cText, $OfsCStr(", ")
      invoke StrCat, addr cText, xdi
    .endif
    OCall xsi.CopyAccessText, [xbx].NEO_ACCESS_INFO.pName, addr cText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetFullLabel
; Purpose:    Return the text of the first channel. With NIT_BOTH, the name of the zone follows.
; Arguments:  Arg1: -> Buffer, 80 characters.
; Return:     Nothing.


Method NeoIndicator.GetFullLabel, uses xbx xsi, pBuffer:PSTRING
  SetObject xsi
  OCall xsi.GetLabel, pBuffer
  .if [xsi].dTextMode == NIT_BOTH
    OCall xsi.GetZone, addr [xsi].r8Value
    .if xax != NULL
      lea xbx, [xax].NEO_ZONE.cName
      invoke StrCat, pBuffer, $OfsCStr(" ")
      invoke StrCat, pBuffer, xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetLabel
; Purpose:    Return the text of the first channel, see dTextMode.
; Arguments:  Arg1: -> Buffer, 80 characters.
; Return:     Nothing.


Method NeoIndicator.GetLabel, uses xbx xdi xsi, pBuffer:PSTRING
  local r8Work:REAL8

  SetObject xsi
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  mov ebx, [xsi].dTextMode
  .if ebx == NIT_VALUE || ebx == NIT_BOTH
    ;The value moves, but it must end with its exact text
    OCall xsi.FormatValue, addr [xsi].r8Shown, [xsi].dDecimals, xdi
    OCall xsi.AddUnit, xdi
  .elseif ebx == NIT_PERCENT
    OCall xsi.GetPart, addr [xsi].r8Shown
    fmul $CReal4(100.0)
    fstp r8Work
    OCall xsi.FormatValue, addr r8Work, 0, xdi
    invoke StrCat, xdi, $OfsCStr(" %")
  .elseif ebx == NIT_ZONE
    OCall xsi.GetZone, addr [xsi].r8Value
    .if xax != NULL
      lea xbx, [xax].NEO_ZONE.cName
      invoke StrCopy, xdi, xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetPart
; Purpose:    Return the position of a value in the range.
; Arguments:  Arg1: -> REAL8.
; Return:     st(0) = 0.0 to 1.0.


Method NeoIndicator.GetPart,, pNumber:POINTER
  SetObject xcx
  mov xdx, pNumber
  fld REAL8 ptr [xdx]
  fsub [xcx].r8Min
  fld [xcx].r8Max
  fsub [xcx].r8Min
  fdivp st(1), st(0)
  fldz                                                  ;max(0, ..)
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
  fld1                                                  ;min(1, ..)
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)
  fstp st(1)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetSizedFont
; Purpose:    Return the font of the control in another size.
; Arguments:  Arg1: Height in pixels.
;             Arg2: TRUE = bold.
; Return:     xax = Font HANDLE. It belongs to the object.


Method NeoIndicator.GetSizedFont, uses xbx xdi xsi, dSize:DWORD, dBold:DWORD
  local LogFnt:LOGFONT, hBase:HFONT

  SetObject xsi
  OCall xsi.OnGetFont, 0, 0
  mov hBase, xax
  .ColForEach [xsi].Fonts, ebx
    mov xcx, hBase
    mov edx, dSize
    .if [xax].NEO_IND_FONT.hBase == xcx && [xax].NEO_IND_FONT.dSize == edx
      mov edx, dBold
      .if [xax].NEO_IND_FONT.dBold == edx
        mov xax, [xax].NEO_IND_FONT.hFont
        ExitMethod
      .endif
    .endif
  .ColNext

  .if [xsi].Fonts.dCount > 24                           ;The size of the control was changed
    OCall xsi.FlushFonts
  .endif
  invoke GetObject, hBase, sizeof(LOGFONT), addr LogFnt
  mov eax, dSize
  neg eax
  mov LogFnt.lfHeight, eax
  m2z LogFnt.lfWidth
  .if dBold != FALSE
    mov LogFnt.lfWeight, FW_BOLD
  .endif
  mov xbx, $invoke(CreateFontIndirect, addr LogFnt)
  .if xbx == 0
    mov xax, hBase
  .else
    MemAlloc sizeof(NEO_IND_FONT)
    .if xax != NULL
      mov xdi, xax
      mov [xdi].NEO_IND_FONT.hFont, xbx
      m2m [xdi].NEO_IND_FONT.hBase, hBase, xax
      m2m [xdi].NEO_IND_FONT.dSize, dSize, eax
      m2m [xdi].NEO_IND_FONT.dBold, dBold, eax
      OCall [xsi].Fonts::DataCollection.Insert, xdi
      mov xax, xbx
    .else
      invoke DeleteObject, xbx
      mov xax, hBase
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetStep
; Purpose:    Return the distance of the marks of the scale. It is limited to NEO_IND_MARKS marks.
; Arguments:  None.
; Return:     st(0) = Distance.


Method NeoIndicator.GetStep
  SetObject xcx
  fld [xcx].r8Max
  fsub [xcx].r8Min
  fmul $CReal4(0.01)                                    ;1/NEO_IND_MARKS
  fld [xcx].r8Step
  fcomi st(0), st(1)
  fcmovb st(0), st(1)
  fstp st(1)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetTextOn
; Purpose:    Return black or white, which can be read better on a color.
; Arguments:  Arg1: Color.
; Return:     eax = COLORREF.


Method NeoIndicator.GetTextOn,, dColor:COLORREF
  ;Brightness = (299*red + 587*green + 114*blue)/1000
  movzx eax, BYTE ptr dColor
  imul eax, eax, 299
  movzx ecx, BYTE ptr dColor[1]
  imul ecx, ecx, 587
  add eax, ecx
  movzx ecx, BYTE ptr dColor[2]
  imul ecx, ecx, 114
  add eax, ecx
  .if eax > 145000
    xor eax, eax
  .else
    mov eax, 0FFFFFFh
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetTextWidth
; Purpose:    Measure a text in one line.
; Arguments:  Arg1: -> Text.
;             Arg2: Height of the font in pixels.
;             Arg3: NIA_xxx.
; Return:     st(0) = Width in pixels.


Method NeoIndicator.GetTextWidth, uses xsi, pText:PSTRING, r4Size:REAL4, dFlags:DWORD
  local hPrevFont:HFONT, TextSize:POINT, sdSize:SDWORD, dLength:DWORD

  SetObject xsi
  m2z TextSize.x
  fld r4Size
  fistp sdSize
  mov dLength, $32($invoke(StrLength, pText))
  .if eax != 0
    mov eax, dFlags
    and eax, NIA_BOLD
    OCall xsi.GetSizedFont, sdSize, eax
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke GetTextExtentPoint32, [xsi].Canvas.hDC, pText, dLength, addr TextSize
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  .endif
  fild TextSize.x
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetValue
; Purpose:    Return the value of a channel.
; Arguments:  Arg1: Channel.
;             Arg2: -> REAL8.
; Return:     Nothing.


Method NeoIndicator.GetValue,, dChannel:DWORD, pNumber:POINTER
  SetObject xcx
  mov eax, dChannel
  .if eax < NEO_IND_CHANNELS
    fld [xcx + sizeof(REAL8)*xax].r8Value
    mov xdx, pNumber
    fstp REAL8 ptr [xdx]
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetValueColor
; Purpose:    Return the color for a value, see dColorMode.
; Arguments:  Arg1: -> REAL8.
; Return:     eax = COLORREF.


Method NeoIndicator.GetValueColor, uses xsi, pNumber:POINTER
  SetObject xsi
  xor eax, eax
  .if [xsi].dColorMode != NIC_ACCENT
    OCall xsi.GetZone, pNumber
  .endif
  OCall xsi.GetZoneColor, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetZone
; Purpose:    Find the zone of a value.
; Arguments:  Arg1: -> REAL8.
; Return:     xax -> NEO_ZONE, NULL = there are no zones.


Method NeoIndicator.GetZone, uses xbx xdi xsi, pNumber:POINTER
  SetObject xsi
  xor edi, edi
  .ColForEach [xsi].Zones, ebx
    mov xdi, xax                                        ;The last one is used for higher values
    mov xcx, pNumber
    fld [xdi].NEO_ZONE.r8To
    fld REAL8 ptr [xcx]
    fcomip st(0), st(1)
    fstp st(0)
    .if CARRY? || ZERO?
      mov xax, xdi
      ExitMethod
    .endif
  .ColNext
  mov xax, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.GetZoneColor
; Purpose:    Return the color of a zone.
; Arguments:  Arg1: -> NEO_ZONE or NULL.
; Return:     eax = COLORREF.


Method NeoIndicator.GetZoneColor, uses xsi, pZone:POINTER
  SetObject xsi
  mov xcx, pZone
  mov xdx, [xsi].pTheme
  mov edx, [xdx].$Obj(NeoTheme).dState
  .if [xsi].dCtlState & NEOS_DISABLED
    OCall xsi.GetColor, NTC_BORDER_DISABLED
  .elseif xcx == NULL || (edx & NTS_HIGHCONTRAST)
    OCall xsi.GetColor, NTC_ACCENT
  .else
    mov eax, [xcx].NEO_ZONE.dKind
    .if eax == NZC_OWN
      mov eax, [xcx].NEO_ZONE.dColor
    .elseif eax == NZC_ACCENT
      OCall xsi.GetColor, NTC_ACCENT
    .else
      lea xcx, NeoIndLight
      .if edx & NTS_DARK
        lea xcx, NeoIndDark
      .endif
      mov eax, [xcx + sizeof(COLORREF)*xax]
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.IsAnimated
; Purpose:    Check if movements can be seen and are wanted.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.


Method NeoIndicator.IsAnimated, uses xsi
  local dAnimate:DWORD

  SetObject xsi
  m2z dAnimate
  invoke IsWindowVisible, [xsi].hWnd
  .if eax != FALSE
    invoke SystemParametersInfo, 1042h, 0, addr dAnimate, 0 ;SPI_GETCLIENTAREAANIMATION
  .endif
  mov eax, dAnimate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnCreate
; Purpose:    Event procedure for WM_CREATE message. The text has the title and the options.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoIndicator.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local cText[NEO_IND_OPTIONS]:CHR

  SetObject xsi
  OCall [xsi].Zones::DataCollection.Init, xsi, 4, 4, COL_MAX_CAPACITY
  OCall [xsi].Fonts::DataCollection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  mov [xsi].dReady, TRUE
  ACall xsi.OnCreate, wParam, lParam
  invoke GetWindowText, [xsi].hWnd, addr cText, NEO_IND_OPTIONS
  lea xbx, cText
  .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != '|'
    add xbx, sizeof(CHR)
  .endw
  .if CHR ptr [xbx] != 0
    mov CHR ptr [xbx], 0
    add xbx, sizeof(CHR)
    invoke SetWindowText, [xsi].hWnd, addr cText
  .endif
  OCall xsi.SetOptions, xbx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoIndicator.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hThread != 0
    mov [xsi].dQuit, TRUE
    invoke SetEvent, [xsi].hWake
    invoke WaitForSingleObject, [xsi].hThread, INFINITE
    invoke CloseHandle, [xsi].hThread
    m2z [xsi].hThread
  .endif
  .if [xsi].hWake != 0
    invoke CloseHandle, [xsi].hWake
    m2z [xsi].hWake
  .endif
  m2z [xsi].dMoving
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_STATIC.


Method NeoIndicator.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_STATIC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnGetReal
; Purpose:    Event procedure for NINM_GETREAL message.
; Arguments:  Arg1: Channel.
;             Arg2: -> REAL8.
; Return:     eax = Zero.


Method NeoIndicator.OnGetReal,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  OCall xcx.GetValue, eax, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnGetValue
; Purpose:    Event procedure for NINM_GETVALUE message.
; Arguments:  Arg1: Channel.
;             Arg2: Not used.
; Return:     eax = Rounded value.


Method NeoIndicator.OnGetValue,, wParam:WPARAM, lParam:LPARAM
  local sdNumber:SDWORD

  SetObject xcx
  m2z sdNumber
  mov eax, DWORD ptr wParam
  .if eax < NEO_IND_CHANNELS
    fld [xcx + sizeof(REAL8)*xax].r8Value
    fistp sdNumber
  .endif
  mov eax, sdNumber
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnNcHitTest
; Purpose:    Event procedure for WM_NCHITTEST message. The mouse goes through to the parent.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HTTRANSPARENT.


Method NeoIndicator.OnNcHitTest,, wParam:WPARAM, lParam:LPARAM
  mov xax, HTTRANSPARENT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnResetPeak
; Purpose:    Event procedure for NINM_RESETPEAK message.
; Arguments:  Arg1: Not used.
;             Arg2: Not used.
; Return:     eax = Zero.


Method NeoIndicator.OnResetPeak,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.ResetPeak
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnSetOptions
; Purpose:    Event procedure for NINM_SETOPTIONS message.
; Arguments:  Arg1: Not used.
;             Arg2: -> Text.
; Return:     eax = TRUE if all options are correct.


Method NeoIndicator.OnSetOptions,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetOptions, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnSetReal
; Purpose:    Event procedure for NINM_SETREAL message.
; Arguments:  Arg1: Channel.
;             Arg2: -> REAL8.
; Return:     eax = Zero.


Method NeoIndicator.OnSetReal,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  OCall xcx.SetValue, eax, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnSetValue
; Purpose:    Event procedure for NINM_SETVALUE message.
; Arguments:  Arg1: Channel.
;             Arg2: Whole number.
; Return:     eax = Zero.


Method NeoIndicator.OnSetValue, uses xsi, wParam:WPARAM, lParam:LPARAM
  local r8Number:REAL8, sdNumber:SDWORD

  SetObject xsi
  m2m sdNumber, SDWORD ptr lParam, eax
  fild sdNumber
  fstp r8Number
  OCall xsi.SetValue, DWORD ptr wParam, addr r8Number
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.OnStep
; Purpose:    Event procedure for WM_NEO_INDSTEP message.
; Arguments:  Arg1: Not used.
;             Arg2: Time in 0.1 ms.
; Return:     eax = Zero.


Method NeoIndicator.OnStep, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local sdTime:SDWORD, r8Way:REAL8, r8Range:REAL8, dGoOn:DWORD

  SetObject xsi
  m2z [xsi].dPending
  .if [xsi].dMoving != FALSE
    ;Time since the last step
    mov eax, DWORD ptr lParam
    mov ecx, eax
    sub ecx, [xsi].dLastTick
    .if [xsi].dLastTick == 0 || ecx > 2000              ;The first one, or after a pause
      mov ecx, 160
    .endif
    mov [xsi].dLastTick, eax
    mov sdTime, ecx

    m2z dGoOn
    fld [xsi].r8Max
    fsub [xsi].r8Min
    fstp r8Range
    xor ebx, ebx
    .while ebx < [xsi].dChannels
      fld [xsi + sizeof(REAL8)*xbx].r8Value
      fsub [xsi + sizeof(REAL8)*xbx].r8Shown
      fstp r8Way
      ;abs(r8Way)*4096 > r8Range
      fld r8Way
      fabs
      fmul $CReal4(4096.0)
      fld r8Range
      fcomip st(0), st(1)
      fstp st(0)
      .if CARRY?
        ;After dGlide, 3/4 of the way is done
        ;[xsi + sizeof(REAL8)*xbx].r8Shown = [xsi + sizeof(REAL8)*xbx].r8Shown +
        ;  r8Way*sdTime/(sdTime + xsi.dGlide*3.3333)
        fld r8Way
        fimul sdTime
        fild [xsi].dGlide
        fmul $CReal4(3.3333)
        fiadd sdTime
        fdivp st(1), st(0)
        fadd [xsi + sizeof(REAL8)*xbx].r8Shown
        fstp [xsi + sizeof(REAL8)*xbx].r8Shown
        mov dGoOn, TRUE
      .else
        fld [xsi + sizeof(REAL8)*xbx].r8Value
        fstp [xsi + sizeof(REAL8)*xbx].r8Shown
      .endif
      OCall xsi.UpdatePeak, ebx

      .if [xsi].dPeakMode == NIP_FALL
        ;[xsi + sizeof(REAL8)*xbx].r8High > [xsi + sizeof(REAL8)*xbx].r8Shown
        fld [xsi + sizeof(REAL8)*xbx].r8High
        fld [xsi + sizeof(REAL8)*xbx].r8Shown
        fcomip st(0), st(1)
        fstp st(0)
        .if CARRY?
          mov dGoOn, TRUE
          mov eax, [xsi + sizeof(SDWORD)*xbx].sdHold
          sub eax, sdTime
          .if SDWORD ptr eax < 0
            xor eax, eax
            ;[xsi + sizeof(REAL8)*xbx].r8High = max([xsi + sizeof(REAL8)*xbx].r8High -
            ;  r8Range*sdTime/25000, [xsi + sizeof(REAL8)*xbx].r8Shown)
            fld r8Range
            fimul sdTime
            fdiv $CReal4(25000.0)
            fsubr [xsi + sizeof(REAL8)*xbx].r8High
            fld [xsi + sizeof(REAL8)*xbx].r8Shown
            fcomi st(0), st(1)
            fcmovb st(0), st(1)
            fstp st(1)
            fstp [xsi + sizeof(REAL8)*xbx].r8High
          .endif
          mov [xsi + sizeof(SDWORD)*xbx].sdHold, eax
        .endif
      .endif
      inc ebx
    .endw
    m2m [xsi].dMoving, dGoOn, eax
    OCall xsi.Invalidate
    invoke UpdateWindow, [xsi].hWnd
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.Paint
; Purpose:    Paint the frame and the indicator.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.


Method NeoIndicator.Paint, uses xbx xdi xsi, pRect:PRECT
  local r4T1:REAL4, r4T2:REAL4, r4T3:REAL4, r4T4:REAL4, r4T5:REAL4
  local r4Radius:REAL4, dClrBack:COLORREF

  SetObject xsi
  mov xbx, pRect
  fild [xsi].dDpi
  fdiv $CReal4(96.0)
  fstp [xsi].r4Unit
  fild [xbx].RECT.right
  fisub [xbx].RECT.left
  fstp [xsi].r4Width
  fild [xbx].RECT.bottom
  fisub [xbx].RECT.top
  fstp [xsi].r4Height

  mov dClrBack, $32($OCall(xsi.GetColor, NTC_WINDOW))
  mov edi, $32($OCall(xsi.GetColor, NTC_WINDOWTEXT))
  OCall [xsi].pTheme::NeoTheme.MixColors, dClrBack, edi, 40
  mov [xsi].dClrTrack, eax
  OCall [xsi].pTheme::NeoTheme.MixColors, dClrBack, edi, 176
  mov [xsi].dClrDim, eax
  mov [xsi].dClrText, edi
  mov [xsi].dClrEdge, $32($OCall(xsi.GetColor, NTC_BORDER))
  mov [xsi].dClrFace, $32($OCall(xsi.GetColor, NTC_FACE))
  mov xdx, [xsi].pTheme
  .if [xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST
    mov [xsi].dClrDim, edi
    mov [xsi].dClrEdge, edi
    m2m [xsi].dClrFace, dClrBack, eax
  .endif
  .if [xsi].dCtlState & NEOS_DISABLED
    OCall xsi.GetColor, NTC_TEXT_DISABLED
    mov [xsi].dClrText, eax
    mov [xsi].dClrDim, eax
    mov [xsi].dClrEdge, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
    OCall [xsi].pTheme::NeoTheme.MixColors, dClrBack, [xsi].dClrEdge, 90
    mov [xsi].dClrTrack, eax
  .endif

  m2m [xsi].dClrBack, dClrBack, eax
  .if [xsi].dFrame != FALSE
    m2m [xsi].dClrBack, [xsi].dClrFace, eax
    mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
    fld $CReal4(4.0)
    fmul [xsi].r4Unit
    fstp r4Radius
    OCall xsi.FillBox, xbx, edi, [xsi].dClrEdge
    mov ebx, $32($OCall(xsi.Scale, 1))
    sub edi, ebx
    fld [xsi].r4Unit
    fstp r4T1
    fld [xsi].r4Unit
    fstp r4T2
    ;r4T3 = xsi.r4Width - 2*xsi.r4Unit
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fsubr [xsi].r4Width
    fstp r4T3
    ;r4T4 = xsi.r4Height - 2*xsi.r4Unit
    fld $CReal4(2.0)
    fmul [xsi].r4Unit
    fsubr [xsi].r4Height
    fstp r4T4
    fld $CReal4(3.0)
    fmul [xsi].r4Unit
    fstp r4T5
    OCall xsi.DrawBox, r4T1, r4T2, r4T3, r4T4, r4T5, [xsi].dClrFace
  .endif
  OCall xsi.PaintBody
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.PaintBody
; Purpose:    Paint the indicator. Descendants redefine it. r4Unit, r4Width, r4Height and the colors
;             are set.
; Arguments:  None.
; Return:     Nothing.


Method NeoIndicator.PaintBody
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.ParseChoice
; Purpose:    Find a word in a list.
; Arguments:  Arg1: -> Word.
;             Arg2: -> List, its words are separated by vertical bars.
;             Arg3: -> DWORD that receives the index of the word, unchanged if it is not in the list.
; Return:     eax = TRUE if succeeded.


Method NeoIndicator.ParseChoice, uses xbx xdi, pValue:PSTRING, pList:PSTRING, pNumber:POINTER
  local cWord[32]:CHR, dIndex:DWORD

  m2z dIndex
  mov xbx, pList
  .while CHR ptr [xbx] != 0
    lea xdi, cWord
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != '|'
      mov $IndChr, CHR ptr [xbx]
      mov CHR ptr [xdi], $IndChr
      add xbx, sizeof(CHR)
      add xdi, sizeof(CHR)
    .endw
    mov CHR ptr [xdi], 0
    .if CHR ptr [xbx] != 0
      add xbx, sizeof(CHR)
    .endif
    invoke StrIComp, pValue, addr cWord
    .if eax == 0
      mov xcx, pNumber
      m2m DWORD ptr [xcx], dIndex, eax
      mov eax, TRUE
      ExitMethod
    .endif
    inc dIndex
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.ParseNumber
; Purpose:    Convert a text to a whole number.
; Arguments:  Arg1: -> Text.
;             Arg2: -> DWORD that receives the number, unchanged if the text is no number.
;             Arg3: Lowest number.
;             Arg4: Highest number.
; Return:     eax = TRUE if succeeded.


Method NeoIndicator.ParseNumber,, pValue:PSTRING, pNumber:POINTER, sdLow:SDWORD, sdHigh:SDWORD
  local sdNumber:SDWORD

  invoke StrToSt0, pValue
  .if eax != f_OK
    xor eax, eax
  .else
    fistp sdNumber
    mov eax, sdNumber
    .if SDWORD ptr eax < sdLow
      mov eax, sdLow
    .elseif SDWORD ptr eax > sdHigh
      mov eax, sdHigh
    .endif
    mov xcx, pNumber
    mov DWORD ptr [xcx], eax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.PartAt
; Purpose:    The mouse has no function here.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NEO_PART_NONE.


Method NeoIndicator.PartAt,, sdX:SDWORD, sdY:SDWORD
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.ResetPeak
; Purpose:    Start the peak memory again with the present value.
; Arguments:  None.
; Return:     Nothing.


Method NeoIndicator.ResetPeak, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  .while ebx < NEO_IND_CHANNELS
    fld [xsi + sizeof(REAL8)*xbx].r8Shown
    fst [xsi + sizeof(REAL8)*xbx].r8High
    fstp [xsi + sizeof(REAL8)*xbx].r8Low
    inc ebx
  .endw
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.SetOption
; Purpose:    Set one option. Descendants redefine it for their own options.
; Arguments:  Arg1: -> Name.
;             Arg2: -> Value.
; Return:     eax = TRUE if the option is known and its value is correct.


Method NeoIndicator.SetOption, uses xbx xsi, pName:PSTRING, pValue:PSTRING
  local r8Number:REAL8, dNumber:DWORD

  SetObject xsi
  NioNumber "dec", [xsi].dDecimals, 0, 6
  NioNumber "glide", [xsi].dGlide, 0, 60000
  NioNumber "frame", [xsi].dFrame, 0, 1
  NioNumber "ticks", [xsi].dTicks, 0, 1
  NioNumber "minor", [xsi].dMinor, 0, 10
  NioNumber "nums", [xsi].dNumbers, 0, 1
  NioChoice "text", [xsi].dTextMode, "none|value|percent|zone|both"
  NioChoice "color", [xsi].dColorMode, "zones|accent|now"
  NioChoice "peak", [xsi].dPeakMode, "off|fall|stay|both"

  invoke StrIComp, pName, $OfsCStr("title")
  .if eax == 0
    invoke SetWindowText, [xsi].hWnd, pValue
    mov eax, TRUE
    ExitMethod
  .endif
  invoke StrIComp, pName, $OfsCStr("unit")
  .if eax == 0
    invoke StrCCopy, addr [xsi].cUnit, pValue, 15
    mov eax, TRUE
    ExitMethod
  .endif
  invoke StrIComp, pName, $OfsCStr("zones")
  .if eax == 0
    OCall xsi.AddZones, pValue
    ExitMethod
  .endif

  ;Numbers with decimal places
  xor ebx, ebx
  invoke StrIComp, pName, $OfsCStr("min")
  .if eax == 0
    lea xbx, [xsi].r8Min
  .endif
  invoke StrIComp, pName, $OfsCStr("max")
  .if eax == 0
    lea xbx, [xsi].r8Max
  .endif
  invoke StrIComp, pName, $OfsCStr("value")
  .if eax == 0
    lea xbx, [xsi].r8Value
  .endif
  invoke StrIComp, pName, $OfsCStr("step")
  .if eax == 0
    lea xbx, [xsi].r8Step
  .endif
  invoke StrIComp, pName, $OfsCStr("limit")
  .if eax == 0
    lea xbx, [xsi].r8Limit
    mov [xsi].dHasLimit, TRUE
    invoke StrIComp, pValue, $OfsCStr("none")
    .if eax == 0
      m2z [xsi].dHasLimit
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  xor eax, eax
  .if xbx != NULL
    invoke StrToSt0, pValue
    .if eax == f_OK
      fstp REAL8 ptr [xbx]
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.SetOptions
; Purpose:    Set several options: "name=value; name=value".
; Arguments:  Arg1: -> Text.
; Return:     eax = TRUE if all options are known and correct.


Method NeoIndicator.SetOptions, uses xbx xdi xsi, pText:PSTRING
  local cName[32]:CHR, cValue[512]:CHR, dResult:DWORD

  SetObject xsi
  mov dResult, TRUE
  mov xbx, pText
  .if xbx == NULL
    xor eax, eax
    ExitMethod
  .endif
  .while TRUE
    .while CHR ptr [xbx] == ' ' || CHR ptr [xbx] == ';' || CHR ptr [xbx] == 13 || CHR ptr [xbx] == 10
      add xbx, sizeof(CHR)
    .endw
    .break .if CHR ptr [xbx] == 0

    lea xdi, cName
    xor ecx, ecx
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != '=' && CHR ptr [xbx] != ';'
      .if ecx < lengthof cName - 1
        mov $IndChr, CHR ptr [xbx]
        mov CHR ptr [xdi], $IndChr
        add xdi, sizeof(CHR)
        inc ecx
      .endif
      add xbx, sizeof(CHR)
    .endw
    mov CHR ptr [xdi], 0
    .if CHR ptr [xbx] == '='
      add xbx, sizeof(CHR)
    .endif

    lea xdi, cValue
    xor ecx, ecx
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ';' && CHR ptr [xbx] != 13
      .if ecx < lengthof cValue - 1
        mov $IndChr, CHR ptr [xbx]
        mov CHR ptr [xdi], $IndChr
        add xdi, sizeof(CHR)
        inc ecx
      .endif
      add xbx, sizeof(CHR)
    .endw
    mov CHR ptr [xdi], 0
    invoke StrLRTrim, addr cName, addr cName
    invoke StrLRTrim, addr cValue, addr cValue
    OCall xsi.SetOption, addr cName, addr cValue
    .if eax == FALSE
      mov dResult, FALSE
    .endif
  .endw

  ;The range must not be empty, and all values must be inside
  ;xsi.r8Max <= xsi.r8Min
  fld [xsi].r8Max
  fld [xsi].r8Min
  fcomip st(0), st(1)
  fstp st(0)
  .if !CARRY?
    fld [xsi].r8Min
    fadd $CReal4(1.0)
    fstp [xsi].r8Max
  .endif
  xor ebx, ebx
  .while ebx < NEO_IND_CHANNELS
    ;[xsi + sizeof(REAL8)*xbx].r8Value = min(max([xsi + sizeof(REAL8)*xbx].r8Value, xsi.r8Min),
    ;  xsi.r8Max)
    fld [xsi + sizeof(REAL8)*xbx].r8Value
    fld [xsi].r8Min
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fld [xsi].r8Max
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp [xsi + sizeof(REAL8)*xbx].r8Value
    fld [xsi + sizeof(REAL8)*xbx].r8Value
    fstp [xsi + sizeof(REAL8)*xbx].r8Shown
    inc ebx
  .endw
  OCall xsi.ResetPeak
  OCall xsi.ValueChanged
  OCall xsi.Invalidate
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.SetValue
; Purpose:    Set the value of a channel. It is limited to the range.
; Arguments:  Arg1: Channel.
;             Arg2: -> REAL8.
; Return:     Nothing.


Method NeoIndicator.SetValue, uses xbx xsi, dChannel:DWORD, pNumber:POINTER
  local r8New:REAL8, sdNumber:SDWORD

  SetObject xsi
  mov ebx, dChannel
  .if ebx < NEO_IND_CHANNELS
    mov xdx, pNumber
    fld REAL8 ptr [xdx]
    fstp r8New
    ;r8New = min(max(r8New, xsi.r8Min), xsi.r8Max)
    fld r8New
    fld [xsi].r8Min
    fcomi st(0), st(1)
    fcmovb st(0), st(1)
    fstp st(1)
    fld [xsi].r8Max
    fcomi st(0), st(1)
    fcmovnbe st(0), st(1)
    fstp st(1)
    fstp r8New
    fld r8New
    fld [xsi + sizeof(REAL8)*xbx].r8Value
    fcomip st(0), st(1)
    fstp st(0)
    .if !ZERO?
      fld r8New
      fstp [xsi + sizeof(REAL8)*xbx].r8Value
      xor eax, eax
      .if [xsi].dGlide != 0
        OCall xsi.IsAnimated
      .endif
      .if eax != FALSE
        OCall xsi.StartMoving
      .else
        fld r8New
        fstp [xsi + sizeof(REAL8)*xbx].r8Shown
        OCall xsi.UpdatePeak, ebx
        .if [xsi].dPeakMode == NIP_FALL
          OCall xsi.StartMoving
        .endif
        OCall xsi.Invalidate
      .endif
      OCall xsi.ValueChanged
      .if ebx == 0
        fld r8New
        fistp sdNumber
        mov eax, sdNumber
        .if eax != [xsi].sdSpoken
          mov [xsi].sdSpoken, eax
          OCall xsi.NotifyAccess
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.StartMoving
; Purpose:    Start the thread that sends WM_NEO_INDSTEP.
; Arguments:  None.
; Return:     Nothing.


Method NeoIndicator.StartMoving, uses xsi
  SetObject xsi
  .if [xsi].dMoving == FALSE
    m2z [xsi].dLastTick
    mov [xsi].dMoving, TRUE
    .if [xsi].hWake == 0
      mov [xsi].hWake, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
    .endif
    .if [xsi].hThread == 0
      invoke CreateThread, NULL, 0, $MethodAddr(NeoIndicator.Animate), xsi, 0, NULL
      mov [xsi].hThread, xax
    .endif
    invoke SetEvent, [xsi].hWake
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.UpdatePeak
; Purpose:    Compare the shown value of a channel with its lowest and highest value.
; Arguments:  Arg1: Channel.
; Return:     Nothing.


Method NeoIndicator.UpdatePeak, uses xbx xsi, dChannel:DWORD
  SetObject xsi
  mov ebx, dChannel
  ;[xsi + sizeof(REAL8)*xbx].r8Shown >= [xsi + sizeof(REAL8)*xbx].r8High
  fld [xsi + sizeof(REAL8)*xbx].r8High
  fld [xsi + sizeof(REAL8)*xbx].r8Shown
  fcomip st(0), st(1)
  fstp st(0)
  .if !CARRY?
    fld [xsi + sizeof(REAL8)*xbx].r8Shown
    fstp [xsi + sizeof(REAL8)*xbx].r8High
    mov [xsi + sizeof(SDWORD)*xbx].sdHold, NEO_IND_HOLD
  .endif
  ;[xsi + sizeof(REAL8)*xbx].r8Shown < [xsi + sizeof(REAL8)*xbx].r8Low
  fld [xsi + sizeof(REAL8)*xbx].r8Low
  fld [xsi + sizeof(REAL8)*xbx].r8Shown
  fcomip st(0), st(1)
  fstp st(0)
  .if CARRY?
    fld [xsi + sizeof(REAL8)*xbx].r8Shown
    fstp [xsi + sizeof(REAL8)*xbx].r8Low
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIndicator.ValueChanged
; Purpose:    Called after a value or the options have changed. Descendants can redefine it.
; Arguments:  None.
; Return:     Nothing.


Method NeoIndicator.ValueChanged
MethodEnd

endif
