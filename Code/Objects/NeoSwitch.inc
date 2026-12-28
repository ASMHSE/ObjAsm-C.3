; ==================================================================================================
; Title:      NeoSwitch.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoSwitch objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoSwitchClass, "OAC_NeoSwitch"
else
  externdef szNeoSwitchClass:CHR                            ;Defined in the object library
endif

; --------------------------------------------------------------------------------------------------
; Object:     NeoSwitch
; Purpose:    Implement a switch, an on/off control that works at once.
; Notes:      - Messages, notifications and styles like NeoCheckBox: BM_GETCHECK, BM_SETCHECK, BS_AUTOCHECKBOX.
;             - The knob moves to the other side, but not if Windows has no animations.
;             - Dialog resource: CONTROL "&Text", ID, "OAC_NeoSwitch",
;                                        BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, h

Object NeoSwitch, NeoSwitchID, NeoCheckBox
  VirtualMethod     GetTrackSize,     PPOINT
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    SetCheck,         DWORD
  RedefineMethod    Paint,            PRECT
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnSwitchTimer,  WM_TIMER

  DefineVariable    dMoving,        DWORD,      FALSE   ;The knob is moving
  DefineVariable    dStart,         DWORD,      0       ;GetTickCount at the start of the movement

  RedefineVariable  pClassName,     offset szNeoSwitchClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_SWITCH_WIDTH      equ   40                          ;Size of the track at 96 DPI
NEO_SWITCH_HEIGHT     equ   20
NEO_SWITCH_KNOB       equ   12
NEO_SWITCH_TIMER      equ   1
NEO_SWITCH_TIME       equ   120                         ;[ms] Way of the knob

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoSwitch.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoSwitch.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ;Button with a toggle state, like the switch of Windows
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_ButtonControlTypeId
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSwitch.GetIdealSize
; Purpose:    Return the best size of the switch.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoSwitch.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  ACall xsi.GetIdealSize, xbx
  OCall xsi.Scale, NEO_SWITCH_WIDTH - NEO_CHECK_BOX
  add [xbx].POINT.x, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSwitch.GetTrackSize
; Purpose:    Return the size of the track.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoSwitch.GetTrackSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  mov [xbx].POINT.x, $32($OCall(xsi.Scale, NEO_SWITCH_WIDTH))
  mov [xbx].POINT.y, $32($OCall(xsi.Scale, NEO_SWITCH_HEIGHT))
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSwitch.OnSwitchTimer
; Purpose:    Event procedure for WM_TIMER message. The knob is moving.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSwitch.OnSwitchTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NEO_SWITCH_TIMER
    invoke GetTickCount
    sub eax, [xsi].dStart
    .if eax >= NEO_SWITCH_TIME
      m2z [xsi].dMoving
      invoke KillTimer, [xsi].hWnd, NEO_SWITCH_TIMER
    .endif
    OCall xsi.Invalidate
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSwitch.Paint
; Purpose:    Paint focus ring, track, knob and text.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoSwitch.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Box:RECT, TrackSize:POINT, sdWay:SDWORD, sdKnob:SDWORD

  SetObject xsi
  mov xbx, pRect
  OCall xsi.PaintFocus, xbx
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.GetTrackSize, addr TrackSize
  OCall xsi.Scale, NEO_CHECK_RING + NEO_CHECK_GAP/2
  add eax, Rct.left
  mov Box.left, eax
  add eax, TrackSize.x
  mov Box.right, eax
  mov eax, Rct.top
  add eax, Rct.bottom
  sub eax, TrackSize.y
  sar eax, 1
  mov Box.top, eax
  add eax, TrackSize.y
  mov Box.bottom, eax

  ;Text
  OCall xsi.Scale, NEO_CHECK_GAP
  add eax, Box.right
  mov Rct.left, eax
  mov eax, NTC_WINDOWTEXT
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_TEXT_DISABLED
  .endif
  OCall xsi.GetColor, eax
  mov edi, eax
  OCall xsi.DrawLabel, addr Rct, edi, DT_LEFT or DT_VCENTER or DT_SINGLELINE or DT_END_ELLIPSIS

  ;Track. The result is the color of the knob
  mov edi, TrackSize.y
  shr edi, 1
  OCall xsi.PaintMarkFace, addr Box, edi, [xsi].dCheck
  mov edi, eax

  ;Knob: from one side to the other
  mov sdKnob, $32($OCall(xsi.Scale, NEO_SWITCH_KNOB))
  mov eax, TrackSize.x
  sub eax, TrackSize.y
  mov sdWay, eax
  .if [xsi].dMoving != FALSE
    invoke GetTickCount
    sub eax, [xsi].dStart
    uMin eax, NEO_SWITCH_TIME, ecx
    mov eax, sdWay
    mul ecx
    xor edx, edx
    mov ecx, NEO_SWITCH_TIME
    div ecx
    .if [xsi].dCheck == BST_UNCHECKED
      mov ecx, sdWay
      sub ecx, eax
      mov eax, ecx
    .endif
  .else
    mov eax, sdWay
    .if [xsi].dCheck == BST_UNCHECKED
      xor eax, eax
    .endif
  .endif
  mov ecx, TrackSize.y
  sub ecx, sdKnob
  sar ecx, 1
  add eax, Box.left
  add eax, ecx
  mov Box.left, eax
  add eax, sdKnob
  mov Box.right, eax
  add Box.top, ecx
  mov eax, Box.top
  add eax, sdKnob
  mov Box.bottom, eax
  OCall xsi.FillBox, addr Box, sdKnob, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSwitch.SetCheck
; Purpose:    Set the state. The parent is not notified. The knob moves if animations are switched on.
; Arguments:  Arg1: BST_UNCHECKED or BST_CHECKED.
; Return:     Nothing.

Method NeoSwitch.SetCheck, uses xsi, dState:DWORD
  local dAnimate:DWORD

  SetObject xsi
  mov eax, dState
  .if eax != [xsi].dCheck
    m2z dAnimate
    invoke IsWindowVisible, [xsi].hWnd
    .if eax != FALSE
      invoke SystemParametersInfo, 1042h, 0, addr dAnimate, 0 ;SPI_GETCLIENTAREAANIMATION
    .endif
    .if dAnimate != FALSE
      mov [xsi].dStart, $32($invoke(GetTickCount))
      mov [xsi].dMoving, TRUE
      invoke SetTimer, [xsi].hWnd, NEO_SWITCH_TIMER, 10, NULL
    .endif
    ACall xsi.SetCheck, dState
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSwitch.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoSwitch.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoSwitchClass, $MethodAddr(NeoSwitch.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSwitch.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSwitch.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoSwitchID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
