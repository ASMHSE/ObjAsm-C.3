; ==================================================================================================
; Title:      NeoUpDown.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoUpDown objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoUpDownClass, "OAC_NeoUpDown"
else
  externdef szNeoUpDownClass:CHR                            ;Defined in the object library
endif

NUD_ACCEL_MAX         equ   8


; --------------------------------------------------------------------------------------------------
; Object:     NeoUpDown
; Purpose:    Implement a pair of arrows that change the number in the field beside it.
; Notes:      - It works like the up-down control of Windows. Messages: UDM_xxx. Styles: UDS_WRAP,
;               UDS_SETBUDDYINT, UDS_ALIGNRIGHT, UDS_ALIGNLEFT, UDS_AUTOBUDDY, UDS_NOTHOUSANDS,
;               UDS_ARROWKEYS (only for a NeoEdit, also its mouse wheel), UDS_HORZ (only the message).
;             - The parent gets WM_NOTIFY with UDN_DELTAPOS before each step and WM_VSCROLL (WM_HSCROLL with
;               UDS_HORZ) with SB_THUMBPOSITION after it.
;             - The range is 0 to 100 at the beginning, the upper arrow counts up. If the lower limit is
;               larger than the upper one, it counts down.
;             - In touch mode the arrows are side by side.
;             - UDS_ALIGNxxx: call Attach after the field was moved. NeoDialog does it for its resources.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoUpDown", UDS_AUTOBUDDY | UDS_ALIGNRIGHT |
;                                        UDS_SETBUDDYINT | UDS_ARROWKEYS, 0, 0, 0, 0

Object NeoUpDown, NeoUpDownID, NeoControl
  VirtualMethod     Attach,           PRECT
  VirtualMethod     GetWidth
  VirtualMethod     IsWide
  VirtualMethod     ReadBuddy
  VirtualMethod     SetPos,           SDWORD
  VirtualMethod     Step,             SDWORD
  VirtualMethod     WriteBuddy
  RedefineMethod    DoAccess,         DWORD, SDWORD
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnNcDestroy,      WPARAM, LPARAM
  RedefineMethod    Paint,            PRECT
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetAccel,     UDM_GETACCEL
  VirtualEvent      OnSetAccel,     UDM_SETACCEL
  VirtualEvent      OnGetBase,      UDM_GETBASE
  VirtualEvent      OnSetBase,      UDM_SETBASE
  VirtualEvent      OnGetBuddy,     UDM_GETBUDDY
  VirtualEvent      OnSetBuddy,     UDM_SETBUDDY
  VirtualEvent      OnGetPos,       UDM_GETPOS
  VirtualEvent      OnGetPos32,     UDM_GETPOS32
  VirtualEvent      OnSetPos,       UDM_SETPOS
  VirtualEvent      OnSetPos32,     UDM_SETPOS32
  VirtualEvent      OnGetRange,     UDM_GETRANGE
  VirtualEvent      OnGetRange32,   UDM_GETRANGE32
  VirtualEvent      OnSetRange,     UDM_SETRANGE
  VirtualEvent      OnSetRange32,   UDM_SETRANGE32
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnTimer,        WM_TIMER

  DefineVariable    hBuddy,         HWND,       0
  DefineVariable    sdLower,        SDWORD,     0
  DefineVariable    sdUpper,        SDWORD,     100
  DefineVariable    sdPos,          SDWORD,     0
  DefineVariable    dBase,          DWORD,      10
  DefineVariable    dStartTime,     DWORD,      0       ;Time of the mouse click
  DefineVariable    dAccels,        DWORD,      3
  DefineVariable    Accel,          UDACCEL,    NUD_ACCEL_MAX dup({})

  RedefineVariable  pClassName,     offset szNeoUpDownClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NUD_WIDTH_MOUSE       equ   24                          ;Metrics at 96 DPI
NUD_WIDTH_TOUCH       equ   83

NUD_PART_UP           equ   1
NUD_PART_DOWN         equ   2

NUD_TIMER_ID          equ   1
NUD_TIMER_FIRST       equ   400                         ;[ms] First repetition
NUD_TIMER_NEXT        equ   60                          ;[ms] Next repetitions

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.Attach
; Purpose:    Place the arrows beside the buddy. The buddy gets smaller.
; Arguments:  Arg1: -> RECT of buddy and arrows, parent coordinates. NULL = place of the buddy.
; Return:     Nothing.

Method NeoUpDown.Attach, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dRing:DWORD, dWidth:DWORD, dHeight:DWORD

  SetObject xsi
  .if [xsi].hBuddy != 0
    mov xbx, pRect
    .if xbx != NULL
      CloneRect Rct, RECT ptr [xbx], xax
    .else
      invoke GetWindowRect, [xsi].hBuddy, addr Rct
      mov xbx, $invoke(GetParent, [xsi].hWnd)
      invoke MapWindowPoints, 0, xbx, addr Rct, 2
    .endif
    mov dRing, $32($OCall(xsi.Scale, 3))
    mov dWidth, $32($OCall(xsi.GetWidth))
    mov ecx, Rct.right
    sub ecx, Rct.left
    shr ecx, 1
    .if eax > ecx
      mov dWidth, ecx                                   ;Narrow field: keep half of it for the text
    .endif
    mov eax, Rct.bottom
    sub eax, Rct.top
    mov dHeight, eax
    mov ebx, Rct.right
    sub ebx, dWidth
    .if [xsi].dStyle & UDS_ALIGNLEFT
      mov ebx, Rct.left
      add ebx, dWidth
      mov edi, Rct.right
      sub edi, ebx
      invoke SetWindowPos, [xsi].hBuddy, NULL, ebx, Rct.top, edi, dHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE
      mov ebx, Rct.left
      add ebx, dRing
    .else
      mov edi, ebx
      sub edi, Rct.left
      invoke SetWindowPos, [xsi].hBuddy, NULL, Rct.left, Rct.top, edi, dHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE
    .endif
    mov eax, dRing
    add Rct.top, eax
    shl eax, 1
    sub dHeight, eax
    mov eax, dWidth
    sub eax, dRing
    mov dWidth, eax
    invoke SetWindowPos, [xsi].hWnd, NULL, ebx, Rct.top, dWidth, dHeight, \
                         SWP_NOZORDER or SWP_NOACTIVATE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: New value for NAX_SETVALUE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoUpDown.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_SETVALUE
    OCall xsi.SetPos, sdValue
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoUpDown.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  local BuddyInfo:NEO_ACCESS_INFO

  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_SpinnerControlTypeId
  mov [xbx].dPatterns, NAP_RANGE
  OCall xsi.ReadBuddy
  m2m [xbx].sdValue, [xsi].sdPos, eax
  mov edx, [xsi].sdLower
  mov ecx, [xsi].sdUpper
  .if SDWORD ptr edx > ecx
    xchg ecx, edx
  .endif
  mov [xbx].sdMin, edx
  mov [xbx].sdMax, ecx
  mov [xbx].dSmall, 1
  mov [xbx].dLarge, 10
  .if [xbx].pName != NULL && [xsi].hBuddy != 0
    ;It has the name of its field
    invoke MemZero, addr BuddyInfo, sizeof(NEO_ACCESS_INFO)
    m2m BuddyInfo.pName, [xbx].pName, xax
    invoke SendMessage, [xsi].hBuddy, WM_NEO_ACCESS, NAX_INFO, addr BuddyInfo
    BitSet [xbx].dFlags, NAF_NAME
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.GetIdealSize
; Purpose:    Return the best size.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoUpDown.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  ACall xsi.GetIdealSize, xbx
  OCall xsi.GetWidth
  mov [xbx].POINT.x, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.GetWidth
; Purpose:    Return the width beside the buddy, with its focus ring.
; Arguments:  None.
; Return:     eax = Pixels.

Method NeoUpDown.GetWidth
  SetObject xcx
  mov xdx, [xcx].pTheme
  mov eax, NUD_WIDTH_MOUSE
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NUD_WIDTH_TOUCH                            ;The arrows are side by side
  .endif
  OCall xcx.Scale, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.IsWide
; Purpose:    Check if the arrows are side by side.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoUpDown.IsWide, uses xsi
  local Rct:RECT

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr Rct
  xor eax, eax
  mov ecx, Rct.right
  .if ecx > Rct.bottom
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoUpDown.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  mov [xsi].Accel.nInc, 1
  mov [xsi].Accel[1*sizeof(UDACCEL)].nSec, 2
  mov [xsi].Accel[1*sizeof(UDACCEL)].nInc, 5
  mov [xsi].Accel[2*sizeof(UDACCEL)].nSec, 5
  mov [xsi].Accel[2*sizeof(UDACCEL)].nInc, 20
  .ifBitSet [xsi].dStyle, UDS_AUTOBUDDY
    ;Not placed yet: the window that was created before it
    invoke GetWindow, [xsi].hWnd, GW_HWNDPREV
    .if xax != 0
      OCall xsi.OnSetBuddy, xax, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnGetAccel
; Purpose:    Event procedure for UDM_GETACCEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of steps.

Method NeoUpDown.OnGetAccel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, [xsi].dAccels
  .if lParam != NULL
    mov ebx, DWORD ptr wParam
    .if ebx > eax
      mov ebx, eax
    .endif
    shl ebx, 3                                          ;sizeof(UDACCEL)
    invoke MemClone, lParam, addr [xsi].Accel, ebx
  .endif
  mov eax, [xsi].dAccels
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnGetBase
; Purpose:    Event procedure for UDM_GETBASE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = 10 or 16.

Method NeoUpDown.OnGetBase,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dBase
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnGetBuddy
; Purpose:    Event procedure for UDM_GETBUDDY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Window HANDLE.

Method NeoUpDown.OnGetBuddy,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hBuddy
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnGetPos
; Purpose:    Event procedure for UDM_GETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Position (LOWORD), HIWORD = 0 if succeeded.

Method NeoUpDown.OnGetPos, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($OCall(xsi.ReadBuddy))
  movzx eax, SWORD ptr [xsi].sdPos
  .if ebx == FALSE
    or eax, 10000h
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnGetPos32
; Purpose:    Event procedure for UDM_GETPOS32 message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Position.

Method NeoUpDown.OnGetPos32, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ReadBuddy
  mov xcx, lParam
  .if xcx != NULL
    xor eax, 1
    mov [xcx], eax                                      ;TRUE = error
  .endif
  mov eax, [xsi].sdPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnGetRange
; Purpose:    Event procedure for UDM_GETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Upper (LOWORD) and lower limit (HIWORD).

Method NeoUpDown.OnGetRange,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdLower
  shl eax, 16
  mov ax, WORD ptr [xcx].sdUpper
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnGetRange32
; Purpose:    Event procedure for UDM_GETRANGE32 message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoUpDown.OnGetRange32,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, wParam
  .if xdx != NULL
    m2m DWORD ptr [xdx], [xcx].sdLower, eax
  .endif
  mov xdx, lParam
  .if xdx != NULL
    m2m DWORD ptr [xdx], [xcx].sdUpper, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message. NeoEdit sends its arrow keys.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoUpDown.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if !([xsi].dCtlState & NEOS_DISABLED)
    .if wParam == VK_UP
      OCall xsi.Step, 1
    .elseif wParam == VK_DOWN
      OCall xsi.Step, -1
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnNcDestroy
; Purpose:    Event procedure for WM_NCDESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoUpDown.OnNcDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hBuddy != 0
    invoke RemoveProp, [xsi].hBuddy, $OfsCStr("OAP_NeoUpDown")
  .endif
  ACall xsi.OnNcDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnSetAccel
; Purpose:    Event procedure for UDM_SETACCEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoUpDown.OnSetAccel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  .if ebx == 0 || ebx > NUD_ACCEL_MAX || lParam == NULL
    xor eax, eax
  .else
    mov [xsi].dAccels, ebx
    shl ebx, 3                                          ;sizeof(UDACCEL)
    invoke MemClone, addr [xsi].Accel, lParam, ebx
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnSetBase
; Purpose:    Event procedure for UDM_SETBASE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous base, 0 = failed.

Method NeoUpDown.OnSetBase, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if wParam == 10 || wParam == 16
    OCall xsi.ReadBuddy
    mov ebx, [xsi].dBase
    m2m [xsi].dBase, DWORD ptr wParam, eax
    OCall xsi.WriteBuddy
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnSetBuddy
; Purpose:    Event procedure for UDM_SETBUDDY message.
; Arguments:  Arg1: First message parameter, window HANDLE of the field.
;             Arg2: Second message parameter.
; Return:     xax = Previous buddy.

Method NeoUpDown.OnSetBuddy, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hBuddy
  .if xbx != 0
    invoke RemoveProp, xbx, $OfsCStr("OAP_NeoUpDown")
  .endif
  m2m [xsi].hBuddy, HWND ptr wParam, xax
  .if xax != 0
    .if [xsi].dStyle & UDS_ARROWKEYS
      ;NeoEdit sends its up and down keys and the wheel to this window
      invoke SetProp, [xsi].hBuddy, $OfsCStr("OAP_NeoUpDown"), [xsi].hWnd
    .endif
    .if [xsi].dStyle & (UDS_ALIGNLEFT or UDS_ALIGNRIGHT)
      OCall xsi.Attach, NULL
    .endif
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnSetPos
; Purpose:    Event procedure for UDM_SETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous position.

Method NeoUpDown.OnSetPos, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdPos
  movsx eax, lParam.DOUBLEWORD.LoWrd
  OCall xsi.SetPos, eax
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnSetPos32
; Purpose:    Event procedure for UDM_SETPOS32 message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous position.

Method NeoUpDown.OnSetPos32, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdPos
  mov eax, DWORD ptr lParam
  OCall xsi.SetPos, eax
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnSetRange
; Purpose:    Event procedure for UDM_SETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoUpDown.OnSetRange,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  movsx eax, lParam.DOUBLEWORD.LoWrd
  mov [xcx].sdUpper, eax
  movsx eax, lParam.DOUBLEWORD.HiWrd
  mov [xcx].sdLower, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnSetRange32
; Purpose:    Event procedure for UDM_SETRANGE32 message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoUpDown.OnSetRange32,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].sdLower, DWORD ptr wParam, eax
  m2m [xcx].sdUpper, DWORD ptr lParam, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.OnTimer
; Purpose:    Event procedure for WM_TIMER message. The steps grow with the time.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoUpDown.OnTimer, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dPressedPart
  .if ebx == NEO_PART_NONE
    invoke KillTimer, [xsi].hWnd, NUD_TIMER_ID
  .else
    invoke SetTimer, [xsi].hWnd, NUD_TIMER_ID, NUD_TIMER_NEXT, NULL
    .if ebx == [xsi].dHotPart
      invoke GetTickCount
      sub eax, [xsi].dStartTime
      xor edx, edx
      mov ecx, 1000
      div ecx                                           ;eax = seconds
      lea xdx, [xsi].Accel
      mov ecx, [xsi].dAccels
      mov edi, 1
      .while ecx != 0
        .if eax >= [xdx].UDACCEL.nSec
          mov edi, [xdx].UDACCEL.nInc
        .endif
        add xdx, sizeof(UDACCEL)
        dec ecx
      .endw
      .if ebx == NUD_PART_DOWN
        neg edi
      .endif
      OCall xsi.Step, edi                               ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.Paint
; Purpose:    Paint the two arrows.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoUpDown.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, dPart:DWORD, dClrArrow:DWORD, dClrFace:DWORD
  local dWide:DWORD

  SetObject xsi
  mov xbx, pRect
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dWide, $32($OCall(xsi.IsWide))
  mov eax, NTC_BORDER
  mov edi, NTC_FACE
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_BORDER_DISABLED
    mov edi, NTC_FACE_DISABLED
  .endif
  OCall xsi.GetColor, eax
  OCall xsi.FillBox, xbx, dRadius, eax
  CloneRect Rct, RECT ptr [xbx], xax
  mov ecx, dPixel
  neg ecx
  mov eax, ecx
  GrowRect Rct, eax
  OCall xsi.GetColor, edi
  mov edi, dRadius
  sub edi, dPixel
  OCall xsi.FillBox, addr Rct, edi, eax

  mov dPart, NUD_PART_UP
  .while dPart <= NUD_PART_DOWN
    mov xbx, pRect
    CloneRect Rct, RECT ptr [xbx], xax
    ;Upper half = up. Side by side: left = down
    .if dWide != FALSE
      mov eax, Rct.right
      shr eax, 1
      .if dPart == NUD_PART_UP
        mov Rct.left, eax
      .else
        mov Rct.right, eax
      .endif
    .else
      mov eax, Rct.bottom
      shr eax, 1
      .if dPart == NUD_PART_UP
        mov Rct.bottom, eax
      .else
        mov Rct.top, eax
      .endif
    .endif
    mov dClrArrow, NTC_TEXT
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
      OCall xsi.GetColor, NTC_BUTTON
      OCall xsi.FillBox, addr Rct, 0, eax
      mov ebx, NEO_EDGE_RAISED
      mov eax, dPart
      .if eax == [xsi].dPressedPart
        mov ebx, NEO_EDGE_SUNKEN
      .endif
      OCall xsi.PaintEdge, addr Rct, ebx
    .endif
    mov eax, dPart
    .ifBitSet [xsi].dCtlState, NEOS_DISABLED
      mov dClrArrow, NTC_TEXT_DISABLED
    .elseif eax == [xsi].dHotPart
      mov xdx, [xsi].pTheme
      .ifBitClr [xdx].$Obj(NeoTheme).dState, NTS_EDGES
        mov dClrFace, NTC_FACE_HOT
        .if eax == [xsi].dPressedPart
          mov dClrFace, NTC_FACE_PRESSED
        .endif
        mov ebx, $32($OCall(xsi.Scale, -2))
        GrowRect Rct, ebx
        OCall xsi.GetColor, dClrFace
        mov edi, dRadius
        sub edi, dPixel
        OCall xsi.FillBox, addr Rct, edi, eax
        neg ebx
        GrowRect Rct, ebx
      .endif
    .endif
    mov ebx, NEO_ARROW_UP
    .if dPart == NUD_PART_DOWN
      mov ebx, NEO_ARROW_DOWN
    .endif
    OCall xsi.GetColor, dClrArrow
    OCall xsi.DrawArrow, addr Rct, ebx, eax
    inc dPart
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NUD_PART_UP, NUD_PART_DOWN or NEO_PART_NONE.

Method NeoUpDown.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  mov ebx, $32($ACall(xsi.PartAt, sdX, sdY))
  .if ebx != NEO_PART_NONE
    invoke GetClientRect, [xsi].hWnd, addr Rct
    OCall xsi.IsWide
    mov ebx, NUD_PART_UP
    .if eax != FALSE
      mov ecx, Rct.right
      shr ecx, 1
      .if SDWORD ptr ecx > sdX
        mov ebx, NUD_PART_DOWN
      .endif
    .else
      mov ecx, Rct.bottom
      shr ecx, 1
      .if SDWORD ptr ecx <= sdY
        mov ebx, NUD_PART_DOWN
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.PartPress
; Purpose:    Change the position, again and again while the button is down.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoUpDown.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].hBuddy != 0
    invoke SetFocus, [xsi].hBuddy
  .endif
  mov [xsi].dStartTime, $32($invoke(GetTickCount))
  invoke SetTimer, [xsi].hWnd, NUD_TIMER_ID, NUD_TIMER_FIRST, NULL
  mov eax, 1
  .if dPart == NUD_PART_DOWN
    neg eax
  .endif
  OCall xsi.Step, eax                                   ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.ReadBuddy
; Purpose:    Take the position from the text of the buddy.
; Arguments:  None.
; Return:     eax = TRUE if the text is a number.

Method NeoUpDown.ReadBuddy, uses xbx xdi xsi
  local cText[64]:CHR, sdValue:SDWORD, dDigits:DWORD, dNeg:DWORD

  SetObject xsi
  .if [xsi].hBuddy == 0 || !([xsi].dStyle & UDS_SETBUDDYINT)
    mov eax, TRUE
    ExitMethod
  .endif
  invoke GetWindowText, [xsi].hBuddy, addr cText, lengthof cText
  lea xbx, cText
  m2z sdValue
  m2z dDigits
  m2z dNeg
  .if CHR ptr [xbx] == '-'
    inc dNeg
    add xbx, sizeof(CHR)
  .elseif [xsi].dBase == 16 && CHR ptr [xbx] == '0' && CHR ptr [xbx + sizeof(CHR)] == 'x'
    add xbx, 2*sizeof(CHR)
  .endif
  .while CHR ptr [xbx] != 0
    movzx edi, CHR ptr [xbx]
    .if edi >= '0' && edi <= '9'
      sub edi, '0'
    .elseif edi >= 'A' && edi <= 'F'
      sub edi, 'A' - 10
    .elseif edi >= 'a' && edi <= 'f'
      sub edi, 'a' - 10
    .else
      mov edi, -1                                       ;Thousands separator
    .endif
    .if edi != -1
      .if edi >= [xsi].dBase
        xor eax, eax
        ExitMethod
      .endif
      mov eax, sdValue
      mul [xsi].dBase
      .if edx != 0
        xor eax, eax
        ExitMethod
      .endif
      add eax, edi
      mov sdValue, eax
      inc dDigits
    .endif
    add xbx, sizeof(CHR)
  .endw
  .if dDigits == 0
    xor eax, eax
    ExitMethod
  .endif
  mov eax, sdValue
  .if dNeg != 0
    neg eax
  .endif
  ;Outside of the range the position is the next limit
  mov edx, [xsi].sdLower
  mov ecx, [xsi].sdUpper
  .if SDWORD ptr edx > ecx
    xchg ecx, edx
  .endif
  sMin eax, ecx, eax
  sMax eax, edx, eax
  mov [xsi].sdPos, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.SetPos
; Purpose:    Set the position and the text of the buddy.
; Arguments:  Arg1: New position.
; Return:     Nothing.

Method NeoUpDown.SetPos, uses xsi, sdNewPos:SDWORD
  SetObject xsi
  mov eax, sdNewPos
  mov edx, [xsi].sdLower
  mov ecx, [xsi].sdUpper
  .if SDWORD ptr edx > ecx
    xchg ecx, edx
  .endif
  sMin eax, ecx, eax
  sMax eax, edx, eax
  mov [xsi].sdPos, eax
  OCall xsi.WriteBuddy
  OCall xsi.NotifyAccess
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.Step
; Purpose:    Change the position by some steps. The parent is asked first (UDN_DELTAPOS).
; Arguments:  Arg1: Steps, positive = upper arrow.
; Return:     Nothing.

Method NeoUpDown.Step, uses xbx xdi xsi, sdSteps:SDWORD
  local Info:NMUPDOWN, hParentWnd:HWND, hThis:HWND

  SetObject xsi
  OCall xsi.ReadBuddy
  mov ebx, sdSteps
  mov eax, [xsi].sdUpper
  .if SDWORD ptr eax < [xsi].sdLower                    ;The upper arrow goes to sdUpper
    neg ebx
  .endif
  m2m hThis, [xsi].hWnd, xax
  mov hParentWnd, $invoke(GetParent, hThis)
  m2m Info.hdr.hwndFrom, hThis, xax
  invoke GetWindowLongPtr, hThis, GWL_ID
  mov Info.hdr.idFrom, xax
  mov Info.hdr.code, UDN_DELTAPOS
  m2m Info.iPos, [xsi].sdPos, eax
  mov Info.iDelta, ebx
  invoke SendMessage, hParentWnd, WM_NOTIFY, Info.hdr.idFrom, addr Info
  mov edi, eax
  invoke IsWindow, hThis                                ;The parent can destroy the object
  .if eax != FALSE && edi == 0
    mov ebx, Info.iDelta
    add ebx, [xsi].sdPos
    mov edx, [xsi].sdLower
    mov ecx, [xsi].sdUpper
    .if SDWORD ptr edx > ecx
      xchg ecx, edx
    .endif
    .if [xsi].dStyle & UDS_WRAP
      .if SDWORD ptr ebx > ecx
        mov ebx, edx
      .elseif SDWORD ptr ebx < edx
        mov ebx, ecx
      .endif
    .endif
    OCall xsi.SetPos, ebx
    movzx eax, SWORD ptr [xsi].sdPos
    shl eax, 16
    or eax, SB_THUMBPOSITION
    mov ecx, WM_VSCROLL
    .if [xsi].dStyle & UDS_HORZ
      mov ecx, WM_HSCROLL
    .endif
    mov edi, eax
    mov ebx, ecx
    invoke SendMessage, hParentWnd, ebx, xdi, hThis     ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.WriteBuddy
; Purpose:    Show the position in the buddy.
; Arguments:  None.
; Return:     Nothing.

Method NeoUpDown.WriteBuddy, uses xbx xdi xsi
  local cText[64]:CHR, cPlain[32]:CHR, cSep[8]:CHR, cOld[64]:CHR, dDigits:DWORD

  SetObject xsi
  .if [xsi].hBuddy != 0 && [xsi].dStyle & UDS_SETBUDDYINT
    .if [xsi].dBase == 16
      invoke wsprintf, addr cText, $OfsCStr("0x%04X"), [xsi].sdPos
    .else
      invoke wsprintf, addr cPlain, $OfsCStr("%d"), [xsi].sdPos
      mov CHR ptr cSep, 0
      .if !([xsi].dStyle & UDS_NOTHOUSANDS)
        invoke GetLocaleInfo, LOCALE_USER_DEFAULT, LOCALE_STHOUSAND, addr cSep, lengthof cSep
      .endif
      ;Copy the digits, a separator before each group of 3
      mov dDigits, $32($invoke(StrLength, addr cPlain))
      lea xbx, cPlain
      lea xdi, cText
      .if CHR ptr [xbx] == '-'
        mov CHR ptr [xdi], '-'
        add xbx, sizeof(CHR)
        add xdi, sizeof(CHR)
        dec dDigits
      .endif
      .while dDigits != 0
        movzx eax, CHR ptr [xbx]
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          mov [xdi], ax
        else
          mov [xdi], al
        endif
        add xbx, sizeof(CHR)
        add xdi, sizeof(CHR)
        dec dDigits
        mov eax, dDigits
        .if eax != 0 && CHR ptr cSep != 0
          xor edx, edx
          mov ecx, 3
          div ecx
          .if edx == 0
            movzx eax, CHR ptr cSep
            if TARGET_STR_TYPE eq STR_TYPE_WIDE
              mov [xdi], ax
            else
              mov [xdi], al
            endif
            add xdi, sizeof(CHR)
          .endif
        .endif
      .endw
      mov CHR ptr [xdi], 0
    .endif
    invoke GetWindowText, [xsi].hBuddy, addr cOld, lengthof cOld
    invoke lstrcmp, addr cOld, addr cText
    .if eax != 0
      invoke SetWindowText, [xsi].hBuddy, addr cText
      invoke SendMessage, [xsi].hBuddy, EM_SETSEL, 0, -1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoUpDown.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoUpDownClass, $MethodAddr(NeoUpDown.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoUpDown.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoUpDown.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoUpDownID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
