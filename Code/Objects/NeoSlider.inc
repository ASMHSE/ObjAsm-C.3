; ==================================================================================================
; Title:      NeoSlider.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoSlider objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoSliderClass, "OAC_NeoSlider"
else
  externdef szNeoSliderClass:CHR                            ;Defined in the object library
endif

NEO_SLIDER_TRACK struct                                 ;Positions along the slider in pixels
  sdStart     SDWORD    ?                               ;Start of the track
  sdLength    SDWORD    ?                               ;Length of the track
  sdCenter    SDWORD    ?                               ;Center of the track, across
  sdThumb     SDWORD    ?                               ;Size of the thumb
  sdThumbPos  SDWORD    ?                               ;Center of the thumb
NEO_SLIDER_TRACK ends
PNEO_SLIDER_TRACK typedef ptr NEO_SLIDER_TRACK



; --------------------------------------------------------------------------------------------------
; Object:     NeoSlider
; Purpose:    Implement a slider to choose a value from a range.
; Notes:      - It works like the trackbar control of Windows. Messages: TBM_xxx for position, range, line
;               and page size, tick frequency and selection. Styles: TBS_VERT, TBS_AUTOTICKS, TBS_NOTICKS,
;               TBS_TOP, TBS_LEFT, TBS_BOTH, TBS_ENABLESELRANGE, TBS_NOTHUMB, TBS_REVERSED, TBS_DOWNISLEFT.
;             - Ticks are shown as soon as TBM_SETTICFREQ sets a frequency. With TBS_AUTOTICKS it is 1.
;               TBM_SETTIC adds a single one, TBM_CLEARTICS removes all. The number of ticks includes the
;               ends of the range, TBM_GETTIC, TBM_GETTICPOS and TBM_GETPTICS don't, like in Windows.
;             - TBM_GETTHUMBRECT, TBM_GETCHANNELRECT, TBM_SETTHUMBLENGTH [pixel], TBM_SETPOSNOTIFY.
;             - TBM_SETBUDDY puts a window before or behind the slider, it follows the slider.
;             - TBS_TOOLTIPS shows the position while the user drags the thumb. The parent can change the
;               text with TTN_GETDISPINFO. The program has to load the object NeoTooltip.
;             - The parent gets WM_HSCROLL or WM_VSCROLL (TBS_VERT) with TB_xxx codes. The new position is
;               already set, get it with TBM_GETPOS. wParam has only 16 bits for it.
;             - A click beside the thumb moves it there, it can be dragged at once.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoSlider", TBS_AUTOTICKS | WS_TABSTOP, x, y, w, h

Object NeoSlider, NeoSliderID, NeoControl
  VirtualMethod     GetTrack,         PNEO_SLIDER_TRACK
  VirtualMethod     PosToPixel,       SDWORD, PNEO_SLIDER_TRACK
  VirtualMethod     PixelToPos,       SDWORD, PNEO_SLIDER_TRACK
  VirtualMethod     SendScroll,       DWORD
  VirtualMethod     SetPos,           SDWORD
  VirtualMethod     Move,             SDWORD, DWORD
  RedefineMethod    DoAccess,         DWORD, SDWORD
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    Layout
  RedefineMethod    Done
  VirtualMethod     AlignBuddy,       HWND, DWORD
  VirtualMethod     AlignBuddies
  VirtualMethod     BuildTics
  VirtualMethod     HideTip
  VirtualMethod     ShowTip
  RedefineMethod    PartCancel
  RedefineMethod    OnDestroy,        WPARAM, LPARAM
  RedefineMethod    Paint,            PRECT
  VirtualMethod     PaintBar,         SDWORD, SDWORD, SDWORD, DWORD, COLORREF
  VirtualMethod     PaintTic,         SDWORD, SDWORD
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnGetPos,       TBM_GETPOS
  VirtualEvent      OnGetMin,       TBM_GETRANGEMIN
  VirtualEvent      OnGetMax,       TBM_GETRANGEMAX
  VirtualEvent      OnGetLine,      TBM_GETLINESIZE
  VirtualEvent      OnGetPage,      TBM_GETPAGESIZE
  VirtualEvent      OnGetSelStart,  TBM_GETSELSTART
  VirtualEvent      OnGetSelEnd,    TBM_GETSELEND
  VirtualEvent      OnSetMin,       TBM_SETRANGEMIN
  VirtualEvent      OnSetMax,       TBM_SETRANGEMAX
  VirtualEvent      OnSetLine,      TBM_SETLINESIZE
  VirtualEvent      OnSetPage,      TBM_SETPAGESIZE
  VirtualEvent      OnSetFreq,      TBM_SETTICFREQ
  VirtualEvent      OnSetSelStart,  TBM_SETSELSTART
  VirtualEvent      OnSetSelEnd,    TBM_SETSELEND
  VirtualEvent      OnSetPos,       TBM_SETPOS
  VirtualEvent      OnSetRange,     TBM_SETRANGE
  VirtualEvent      OnSetSel,       TBM_SETSEL
  VirtualEvent      OnClearSel,     TBM_CLEARSEL
  VirtualEvent      OnClearTics,    TBM_CLEARTICS
  VirtualEvent      OnGetBuddy,     TBM_GETBUDDY
  VirtualEvent      OnGetChannel,   TBM_GETCHANNELRECT
  VirtualEvent      OnGetPTics,     TBM_GETPTICS
  VirtualEvent      OnGetThumbLen,  TBM_GETTHUMBLENGTH
  VirtualEvent      OnGetThumbRect, TBM_GETTHUMBRECT
  VirtualEvent      OnGetTic,       TBM_GETTIC
  VirtualEvent      OnGetTicCount,  TBM_GETNUMTICS
  VirtualEvent      OnGetTicPos,    TBM_GETTICPOS
  VirtualEvent      OnGetTips,      TBM_GETTOOLTIPS
  VirtualEvent      OnMove,         WM_MOVE
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnSetBuddy,     TBM_SETBUDDY
  VirtualEvent      OnSetPosNotify, TBM_SETPOSNOTIFY
  VirtualEvent      OnSetThumbLen,  TBM_SETTHUMBLENGTH
  VirtualEvent      OnSetTic,       TBM_SETTIC
  VirtualEvent      OnSetTips,      TBM_SETTOOLTIPS
  VirtualEvent      OnSetTipSide,   TBM_SETTIPSIDE

  DefineVariable    sdMin,          SDWORD,     0
  DefineVariable    sdMax,          SDWORD,     100
  DefineVariable    sdPos,          SDWORD,     0
  DefineVariable    dLine,          DWORD,      1       ;Step of the arrow keys
  DefineVariable    dPage,          DWORD,      20
  DefineVariable    dTicFreq,       DWORD,      0       ;0 = no ticks
  DefineVariable    sdSelStart,     SDWORD,     0
  DefineVariable    sdSelEnd,       SDWORD,     0
  DefineVariable    sdGrab,         SDWORD,     0       ;Distance mouse - center of the thumb
  DefineVariable    pOwnTics,       POINTER,    NULL    ;TBM_SETTIC, SDWORDs
  DefineVariable    dOwnTics,       DWORD,      0
  DefineVariable    pTics,          POINTER,    NULL    ;BuildTics, SDWORDs without the ends of the range
  DefineVariable    dTics,          DWORD,      0
  DefineVariable    dThumbLength,   DWORD,      0       ;TBM_SETTHUMBLENGTH [pixel], 0 = default
  DefineVariable    hBuddyA,        HWND,       0       ;Left or top
  DefineVariable    hBuddyB,        HWND,       0       ;Right or bottom
  DefineVariable    hTips,          HWND,       0
  DefineVariable    hOwnTips,       HWND,       0       ;TBS_TOOLTIPS
  DefineVariable    dTipSide,       DWORD,      TBTS_TOP
  DefineVariable    dTipVisible,    DWORD,      FALSE

  RedefineVariable  pClassName,     offset szNeoSliderClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NSL_THUMB_MOUSE       equ   16                          ;Metrics at 96 DPI
NSL_THUMB_TOUCH       equ   28

NSL_TICS_MAX          equ   65536                       ;Regular ticks in the list of BuildTics

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.AlignBuddies
; Purpose:    Put the buddy windows beside the slider.
; Arguments:  None.
; Return:     Nothing.


Method NeoSlider.AlignBuddies, uses xsi
  SetObject xsi
  OCall xsi.AlignBuddy, [xsi].hBuddyA, TRUE
  OCall xsi.AlignBuddy, [xsi].hBuddyB, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.AlignBuddy
; Purpose:    Put a buddy window beside the slider.
; Arguments:  Arg1: HANDLE or 0.
;             Arg2: TRUE = left or top, FALSE = right or bottom.
; Return:     Nothing.


Method NeoSlider.AlignBuddy, uses xbx xdi xsi, hBuddy:HWND, dFirst:DWORD
  local Rct:RECT, Buddy:RECT, Pnt:POINT, hParent:HWND

  SetObject xsi
  .if hBuddy != 0
    invoke GetWindowRect, [xsi].hWnd, addr Rct
    invoke GetWindowRect, hBuddy, addr Buddy
    mov ebx, Buddy.right
    sub ebx, Buddy.left                                 ;Width
    mov edi, Buddy.bottom
    sub edi, Buddy.top                                  ;Height
    .ifBitSet [xsi].dStyle, TBS_VERT
      mov eax, Rct.left
      add eax, Rct.right
      sub eax, ebx
      sar eax, 1
      mov Pnt.x, eax
      m2m Pnt.y, Rct.bottom, eax
      .if dFirst != FALSE
        mov eax, Rct.top
        sub eax, edi
        mov Pnt.y, eax
      .endif
    .else
      mov eax, Rct.top
      add eax, Rct.bottom
      sub eax, edi
      sar eax, 1
      mov Pnt.y, eax
      m2m Pnt.x, Rct.right, eax
      .if dFirst != FALSE
        mov eax, Rct.left
        sub eax, ebx
        mov Pnt.x, eax
      .endif
    .endif
    mov hParent, $invoke(GetParent, hBuddy)
    invoke ScreenToClient, hParent, addr Pnt
    invoke SetWindowPos, hBuddy, 0, Pnt.x, Pnt.y, 0, 0, SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.BuildTics
; Purpose:    Make a sorted list of all ticks, without the ends of the range.
; Arguments:  None.
; Return:     eax = Number of ticks. They are in pTics.


Method NeoSlider.BuildTics, uses xbx xdi xsi
  local dRoom:DWORD, sdTic:SDWORD

  SetObject xsi
  .if [xsi].pTics != NULL
    MemFree [xsi].pTics
    m2z [xsi].pTics
  .endif
  m2z [xsi].dTics
  .if !([xsi].dStyle & TBS_NOTICKS)
    ;Regular ticks
    xor eax, eax
    .if [xsi].dTicFreq != 0
      mov eax, [xsi].sdMax
      sub eax, [xsi].sdMin
      xor edx, edx
      div [xsi].dTicFreq
      uMin eax, NSL_TICS_MAX, eax
    .endif
    mov ebx, eax
    add eax, [xsi].dOwnTics
    mov dRoom, eax
    .if eax != 0
      shl eax, 2
      MemAlloc eax
      mov [xsi].pTics, xax
      .if xax != NULL
        mov xdi, xax
        mov eax, [xsi].sdMin
        .while ebx != 0
          add eax, [xsi].dTicFreq
          .break .if SDWORD ptr eax >= [xsi].sdMax
          mov [xdi], eax
          add xdi, 4
          inc [xsi].dTics
          dec ebx
        .endw
        ;Single ticks, each one goes to its place
        xor ebx, ebx
        .while ebx < [xsi].dOwnTics
          mov xcx, [xsi].pOwnTics
          mov eax, SDWORD ptr [xcx + 4*xbx]
          mov sdTic, eax
          .if SDWORD ptr eax > [xsi].sdMin && SDWORD ptr eax < [xsi].sdMax
            mov xdi, [xsi].pTics
            mov ecx, [xsi].dTics
            .while ecx != 0 && SDWORD ptr [xdi + 4*xcx - 4] > eax
              dec ecx
            .endw
            .if ecx == 0 || SDWORD ptr [xdi + 4*xcx - 4] != eax
              mov edx, [xsi].dTics
              .while edx > ecx
                mov eax, SDWORD ptr [xdi + 4*xdx - 4]
                mov SDWORD ptr [xdi + 4*xdx], eax
                dec edx
              .endw
              mov eax, sdTic
              mov SDWORD ptr [xdi + 4*xcx], eax
              inc [xsi].dTics
            .endif
          .endif
          inc ebx
        .endw
      .endif
    .endif
  .endif
  mov eax, [xsi].dTics
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: New value for NAX_SETVALUE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoSlider.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_SETVALUE
    OCall xsi.Move, sdValue, TB_THUMBPOSITION
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.Done
; Purpose:    Finalize the NeoSlider object.
; Arguments:  None.
; Return:     Nothing.


Method NeoSlider.Done, uses xsi
  SetObject xsi
  .if [xsi].pTics != NULL
    MemFree [xsi].pTics
    m2z [xsi].pTics
  .endif
  .if [xsi].pOwnTics != NULL
    MemFree [xsi].pOwnTics
    m2z [xsi].pOwnTics
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoSlider.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_SliderControlTypeId
  mov [xbx].dPatterns, NAP_RANGE
  mov eax, NAF_HORIZONTAL
  .ifBitSet [xsi].dStyle, TBS_VERT
    mov eax, NAF_VERTICAL
  .endif
  or [xbx].dFlags, eax
  m2m [xbx].sdValue, [xsi].sdPos, eax
  m2m [xbx].sdMin, [xsi].sdMin, eax
  m2m [xbx].sdMax, [xsi].sdMax, eax
  m2m [xbx].dSmall, [xsi].dLine, eax
  m2m [xbx].dLarge, [xsi].dPage, eax
  .if [xbx].pName != NULL
    BitSet [xbx].dFlags, NAF_NAME
    OCall xsi.GetLabelName, [xbx].pName
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.GetTrack
; Purpose:    Calculate the positions of track and thumb.
; Arguments:  Arg1: -> NEO_SLIDER_TRACK.
; Return:     Nothing.

Method NeoSlider.GetTrack, uses xbx xsi, pTrack:PNEO_SLIDER_TRACK
  local Rct:RECT

  SetObject xsi
  mov xbx, pTrack
  assume xbx:ptr NEO_SLIDER_TRACK
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov xax, [xsi].pTheme
  mov edx, NSL_THUMB_MOUSE
  .ifBitSet [xax].$Obj(NeoTheme).dState, NTS_TOUCH
    mov edx, NSL_THUMB_TOUCH
  .endif
  .if [xsi].dThumbLength != 0
    mov eax, [xsi].dThumbLength
  .else
    OCall xsi.Scale, edx
  .endif
  mov [xbx].sdThumb, eax
  OCall xsi.Scale, 4                                    ;Focus ring
  mov ecx, [xbx].sdThumb
  shr ecx, 1
  add eax, ecx
  mov [xbx].sdStart, eax
  mov ecx, Rct.right
  mov edx, Rct.bottom
  .ifBitSet [xsi].dStyle, TBS_VERT
    xchg ecx, edx
  .endif
  sub ecx, eax
  sub ecx, eax
  sMax ecx, 1, ecx
  mov [xbx].sdLength, ecx
  shr edx, 1
  mov [xbx].sdCenter, edx
  mov ecx, [xsi].dTicFreq
  or ecx, [xsi].dOwnTics
  .if !([xsi].dStyle & (TBS_NOTICKS or TBS_BOTH)) && ecx != 0
    ;Place for the ticks at one side
    OCall xsi.Scale, 4
    .ifBitSet [xsi].dStyle, TBS_TOP
      neg eax
    .endif
    sub [xbx].sdCenter, eax
  .endif
  assume xbx:NOTHING
  OCall xsi.PosToPixel, [xsi].sdPos, xbx
  mov [xbx].NEO_SLIDER_TRACK.sdThumbPos, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.HideTip
; Purpose:    Hide the position of the thumb.
; Arguments:  None.
; Return:     Nothing.


Method NeoSlider.HideTip, uses xsi
  local TInfo:TOOLINFO

  SetObject xsi
  .if [xsi].dTipVisible != FALSE
    mov [xsi].dTipVisible, FALSE
    invoke MemZero, addr TInfo, sizeof(TOOLINFO)
    mov TInfo.cbSize, sizeof(TOOLINFO)
    m2m TInfo.hwnd, [xsi].hWnd, xax
    invoke SendMessage, [xsi].hTips, TTM_TRACKACTIVATE, FALSE, addr TInfo
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.Layout
; Purpose:    The buddy windows follow the slider.
; Arguments:  None.
; Return:     Nothing.


Method NeoSlider.Layout, uses xsi
  SetObject xsi
  ACall xsi.Layout
  OCall xsi.AlignBuddies
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.Move
; Purpose:    The user moves the slider with keyboard or wheel.
; Arguments:  Arg1: New position.
;             Arg2: TB_xxx.
; Return:     Nothing.

Method NeoSlider.Move, uses xbx xsi, sdNewPos:SDWORD, dCode:DWORD
  SetObject xsi
  mov xbx, [xsi].hWnd
  OCall xsi.SetPos, sdNewPos
  .if eax != FALSE
    OCall xsi.SendScroll, dCode
    invoke IsWindow, xbx
    .if eax != FALSE
      OCall xsi.SendScroll, TB_ENDTRACK                 ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnClearSel
; Purpose:    Event procedure for TBM_CLEARSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSlider.OnClearSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2z [xcx].sdSelStart
  m2z [xcx].sdSelEnd
  OCall xcx.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnClearTics
; Purpose:    Event procedure for TBM_CLEARTICS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoSlider.OnClearTics, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].dTicFreq
  m2z [xsi].dOwnTics
  .if [xsi].pOwnTics != NULL
    MemFree [xsi].pOwnTics
    m2z [xsi].pOwnTics
  .endif
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSlider.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  .ifBitSet [xsi].dStyle, TBS_AUTOTICKS
    mov [xsi].dTicFreq, 1
  .endif
  .ifBitSet [xsi].dStyle, TBS_VERT
    mov [xsi].dTipSide, TBTS_LEFT
  .endif
  .ifBitSet [xsi].dStyle, TBS_TOOLTIPS
    invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("OAC_NeoTooltip"), NULL, \
                           WS_POPUP or TTS_ALWAYSTIP or TTS_NOPREFIX, 0, 0, 0, 0, [xsi].hWnd, 0, hInstance, NULL
    mov [xsi].hOwnTips, xax
    OCall xsi.OnSetTips, xax, 0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoSlider.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].hTips
  mov [xsi].dTipVisible, FALSE
  .if [xsi].hOwnTips != 0
    invoke DestroyWindow, [xsi].hOwnTips
    m2z [xsi].hOwnTips
  .endif
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetBuddy
; Purpose:    Event procedure for TBM_GETBUDDY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HANDLE or 0.


Method NeoSlider.OnGetBuddy,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hBuddyB
  .if wParam != FALSE
    mov xax, [xcx].hBuddyA
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetChannel
; Purpose:    Event procedure for TBM_GETCHANNELRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoSlider.OnGetChannel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Track:NEO_SLIDER_TRACK

  SetObject xsi
  OCall xsi.GetTrack, addr Track
  OCall xsi.Scale, 2                                    ;Half of the track
  mov xbx, lParam
  mov ecx, Track.sdCenter
  sub ecx, eax
  lea edx, [ecx + 2*eax]
  mov eax, Track.sdStart
  ;Windows gives the area of a horizontal slider for a vertical one too: along the track in left and right
  mov [xbx].RECT.left, eax
  mov [xbx].RECT.top, ecx
  mov [xbx].RECT.bottom, edx
  add eax, Track.sdLength
  mov [xbx].RECT.right, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoSlider.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetLine
; Purpose:    Event procedure for TBM_GETLINESIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoSlider.OnGetLine,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dLine
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetMax
; Purpose:    Event procedure for TBM_GETRANGEMAX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoSlider.OnGetMax,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdMax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetMin
; Purpose:    Event procedure for TBM_GETRANGEMIN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoSlider.OnGetMin,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdMin
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetPage
; Purpose:    Event procedure for TBM_GETPAGESIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoSlider.OnGetPage,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dPage
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetPos
; Purpose:    Event procedure for TBM_GETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoSlider.OnGetPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetPTics
; Purpose:    Event procedure for TBM_GETPTICS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax -> Positions of the ticks, without the ends of the range, or NULL. Valid until
;             the next call.


Method NeoSlider.OnGetPTics, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.BuildTics
  .if eax != 0
    mov xax, [xsi].pTics
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetSelEnd
; Purpose:    Event procedure for TBM_GETSELEND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoSlider.OnGetSelEnd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdSelEnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetSelStart
; Purpose:    Event procedure for TBM_GETSELSTART message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoSlider.OnGetSelStart,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdSelStart
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetThumbLen
; Purpose:    Event procedure for TBM_GETTHUMBLENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Size of the thumb in pixels.


Method NeoSlider.OnGetThumbLen, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Track:NEO_SLIDER_TRACK

  SetObject xsi
  OCall xsi.GetTrack, addr Track
  mov eax, Track.sdThumb
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetThumbRect
; Purpose:    Event procedure for TBM_GETTHUMBRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoSlider.OnGetThumbRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Track:NEO_SLIDER_TRACK

  SetObject xsi
  OCall xsi.GetTrack, addr Track
  mov xbx, lParam
  mov eax, Track.sdThumbPos
  mov ecx, Track.sdCenter
  .ifBitSet [xsi].dStyle, TBS_VERT
    xchg eax, ecx
  .endif
  mov edx, Track.sdThumb
  shr edx, 1
  sub eax, edx
  sub ecx, edx
  mov [xbx].RECT.left, eax
  mov [xbx].RECT.top, ecx
  add eax, Track.sdThumb
  add ecx, Track.sdThumb
  mov [xbx].RECT.right, eax
  mov [xbx].RECT.bottom, ecx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetTic
; Purpose:    Event procedure for TBM_GETTIC message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value of a tick or -1.


Method NeoSlider.OnGetTic, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.BuildTics
  mov ecx, DWORD ptr wParam
  .if ecx < eax
    mov xdx, [xsi].pTics
    mov eax, SDWORD ptr [xdx + 4*xcx]
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetTicCount
; Purpose:    Event procedure for TBM_GETNUMTICS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of ticks with the ends of the range, 0 with TBS_NOTICKS.


Method NeoSlider.OnGetTicCount, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if !([xsi].dStyle & TBS_NOTICKS)
    OCall xsi.BuildTics
    add eax, 2
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetTicPos
; Purpose:    Event procedure for TBM_GETTICPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Position of a tick in client coordinates or -1.


Method NeoSlider.OnGetTicPos, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Track:NEO_SLIDER_TRACK, sdTic:SDWORD

  SetObject xsi
  OCall xsi.BuildTics
  mov ecx, DWORD ptr wParam
  .if ecx < eax
    mov xdx, [xsi].pTics
    mov eax, SDWORD ptr [xdx + 4*xcx]
    mov sdTic, eax
    OCall xsi.GetTrack, addr Track
    OCall xsi.PosToPixel, sdTic, addr Track
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnGetTips
; Purpose:    Event procedure for TBM_GETTOOLTIPS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HANDLE of the tooltip or 0.


Method NeoSlider.OnGetTips,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hTips
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSlider.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdPos
  mov ecx, DWORD ptr wParam
  mov edx, 1                                            ;Down and right = larger
  .ifBitSet [xsi].dStyle, TBS_VERT
    .ifBitSet [xsi].dStyle, TBS_DOWNISLEFT
      .if ecx == VK_UP || ecx == VK_DOWN
        neg edx
      .endif
    .endif
  .else
    .if ecx == VK_UP || ecx == VK_DOWN
      neg edx                                           ;Horizontal: up = larger
    .endif
  .endif
  .ifBitSet [xsi].dStyle, TBS_REVERSED
    neg edx
  .endif
  mov eax, [xsi].dLine
  imul eax, edx
  mov edi, -1
  .if ecx == VK_LEFT || ecx == VK_UP
    sub ebx, eax
    mov edi, TB_LINEUP
  .elseif ecx == VK_RIGHT || ecx == VK_DOWN
    add ebx, eax
    mov edi, TB_LINEDOWN
  .elseif ecx == VK_PRIOR
    sub ebx, [xsi].dPage
    mov edi, TB_PAGEUP
  .elseif ecx == VK_NEXT
    add ebx, [xsi].dPage
    mov edi, TB_PAGEDOWN
  .elseif ecx == VK_HOME
    mov ebx, [xsi].sdMin
    mov edi, TB_TOP
  .elseif ecx == VK_END
    mov ebx, [xsi].sdMax
    mov edi, TB_BOTTOM
  .endif
  .if edi != -1
    OCall xsi.Move, ebx, edi                            ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSlider.OnMouseWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdPos
  movsx eax, wParam.DOUBLEWORD.HiWrd
  .if SDWORD ptr eax > 0
    add ebx, [xsi].dLine
    OCall xsi.Move, ebx, TB_LINEUP                      ;Last call, it can destroy the object
  .else
    sub ebx, [xsi].dLine
    OCall xsi.Move, ebx, TB_LINEDOWN                    ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnMove
; Purpose:    Event procedure for WM_MOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoSlider.OnMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.AlignBuddies
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent. It can change the text of the tooltip.


Method NeoSlider.OnNotify, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  mov xax, [xbx].NMHDR.hwndFrom
  .if xax != 0 && xax == [xsi].hTips
    .if [xbx].NMHDR.code == TTN_GETDISPINFO
      invoke wsprintf, addr [xbx].NMTTDISPINFO.szText, $OfsCStr("%d"), [xsi].sdPos
      lea xax, [xbx].NMTTDISPINFO.szText
      mov [xbx].NMTTDISPINFO.lpszText, xax
      m2z [xbx].NMTTDISPINFO.hinst
    .endif
    invoke GetParent, [xsi].hWnd
    invoke SendMessage, xax, WM_NOTIFY, wParam, lParam
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetBuddy
; Purpose:    Event procedure for TBM_SETBUDDY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous HANDLE or 0.


Method NeoSlider.OnSetBuddy, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != FALSE
    mov xbx, [xsi].hBuddyA
    m2m [xsi].hBuddyA, lParam, xax
  .else
    mov xbx, [xsi].hBuddyB
    m2m [xsi].hBuddyB, lParam, xax
  .endif
  OCall xsi.AlignBuddies
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetFreq
; Purpose:    Event procedure for TBM_SETTICFREQ message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoSlider.OnSetFreq, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dTicFreq
  m2m [xsi].dTicFreq, DWORD ptr wParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetLine
; Purpose:    Event procedure for TBM_SETLINESIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoSlider.OnSetLine, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dLine
  m2m [xsi].dLine, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetMax
; Purpose:    Event procedure for TBM_SETRANGEMAX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoSlider.OnSetMax, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdMax
  m2m [xsi].sdMax, DWORD ptr lParam, eax
  OCall xsi.SetPos, [xsi].sdPos                         ;Keep it in the range
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetMin
; Purpose:    Event procedure for TBM_SETRANGEMIN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoSlider.OnSetMin, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdMin
  m2m [xsi].sdMin, DWORD ptr lParam, eax
  OCall xsi.SetPos, [xsi].sdPos                         ;Keep it in the range
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetPage
; Purpose:    Event procedure for TBM_SETPAGESIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoSlider.OnSetPage, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dPage
  m2m [xsi].dPage, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetPos
; Purpose:    Event procedure for TBM_SETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSlider.OnSetPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetPos, DWORD ptr lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetPosNotify
; Purpose:    Event procedure for TBM_SETPOSNOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. The parent gets TB_THUMBPOSITION.


Method NeoSlider.OnSetPosNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetPos, SDWORD ptr lParam
  OCall xsi.SendScroll, TB_THUMBPOSITION                ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetRange
; Purpose:    Event procedure for TBM_SETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSlider.OnSetRange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movsx eax, lParam.DOUBLEWORD.LoWrd
  mov [xsi].sdMin, eax
  movsx eax, lParam.DOUBLEWORD.HiWrd
  mov [xsi].sdMax, eax
  OCall xsi.SetPos, [xsi].sdPos                         ;Keep it in the range
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetSel
; Purpose:    Event procedure for TBM_SETSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSlider.OnSetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  movsx eax, lParam.DOUBLEWORD.LoWrd
  mov [xcx].sdSelStart, eax
  movsx eax, lParam.DOUBLEWORD.HiWrd
  mov [xcx].sdSelEnd, eax
  OCall xcx.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetSelEnd
; Purpose:    Event procedure for TBM_SETSELEND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoSlider.OnSetSelEnd, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdSelEnd
  m2m [xsi].sdSelEnd, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetSelStart
; Purpose:    Event procedure for TBM_SETSELSTART message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoSlider.OnSetSelStart, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdSelStart
  m2m [xsi].sdSelStart, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetThumbLen
; Purpose:    Event procedure for TBM_SETTHUMBLENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. Like in Windows it needs TBS_FIXEDLENGTH. 0 gives the normal size again.


Method NeoSlider.OnSetThumbLen, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitSet [xsi].dStyle, TBS_FIXEDLENGTH
    m2m [xsi].dThumbLength, DWORD ptr wParam, eax
    OCall xsi.Invalidate
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetTic
; Purpose:    Event procedure for TBM_SETTIC message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the position is in the range.


Method NeoSlider.OnSetTic, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, SDWORD ptr lParam
  .if SDWORD ptr eax < [xsi].sdMin || SDWORD ptr eax > [xsi].sdMax
    xor eax, eax
    ExitMethod
  .endif
  mov ebx, [xsi].dOwnTics
  lea eax, [4*ebx + 4]
  MemAlloc eax
  .if xax != NULL
    mov xdi, xax
    .if ebx != 0
      lea eax, [4*ebx]
      invoke MemClone, xdi, [xsi].pOwnTics, eax
      MemFree [xsi].pOwnTics
    .endif
    mov eax, SDWORD ptr lParam
    mov SDWORD ptr [xdi + 4*xbx], eax
    mov [xsi].pOwnTics, xdi
    inc [xsi].dOwnTics
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetTips
; Purpose:    Event procedure for TBM_SETTOOLTIPS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoSlider.OnSetTips, uses xsi, wParam:WPARAM, lParam:LPARAM
  local TInfo:TOOLINFO

  SetObject xsi
  OCall xsi.HideTip
  m2m [xsi].hTips, wParam, xax
  .if [xsi].hTips != 0
    invoke MemZero, addr TInfo, sizeof(TOOLINFO)
    mov TInfo.cbSize, sizeof(TOOLINFO)
    mov TInfo.uFlags, TTF_TRACK or TTF_ABSOLUTE
    m2m TInfo.hwnd, [xsi].hWnd, xax
    mov xax, LPSTR_TEXTCALLBACK
    mov TInfo.lpszText, xax
    invoke SendMessage, [xsi].hTips, TTM_ADDTOOL, 0, addr TInfo
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.OnSetTipSide
; Purpose:    Event procedure for TBM_SETTIPSIDE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous TBTS_xxx.


Method NeoSlider.OnSetTipSide,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dTipSide
  m2m [xcx].dTipSide, DWORD ptr wParam, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.Paint
; Purpose:    Paint track, ticks and thumb.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoSlider.Paint, uses xbx xdi xsi, pRect:PRECT
  local Track:NEO_SLIDER_TRACK, Rct:RECT, dHalf:DWORD, sdTic:SDWORD, sdGap:SDWORD, dClrFill:DWORD
  local sdFrom:SDWORD, sdTo:SDWORD, dFreq:DWORD

  SetObject xsi
  OCall xsi.PaintFocus, pRect
  OCall xsi.GetTrack, addr Track
  mov dHalf, $32($OCall(xsi.Scale, 2))                  ;Half of the track

  ;Ticks
  mov eax, [xsi].dTicFreq
  mov dFreq, eax
  or eax, [xsi].dOwnTics
  .if !([xsi].dStyle & TBS_NOTICKS) && eax != 0
    mov eax, Track.sdThumb
    shr eax, 1
    mov sdGap, eax
    xor edi, edi                                        ;Next single tick
    .if dFreq == 0                                      ;Only single ticks: they and the ends
      mov dFreq, 7FFFFFFFh
    .endif
    mov eax, [xsi].sdMin
    mov sdTic, eax
    .while SDWORD ptr eax <= [xsi].sdMax
      mov ebx, $32($OCall(xsi.PosToPixel, sdTic, addr Track))
      .if !([xsi].dStyle & TBS_TOP) || ([xsi].dStyle & TBS_BOTH)
        mov eax, Track.sdCenter
        add eax, sdGap
        add eax, dHalf
        OCall xsi.PaintTic, ebx, eax
      .endif
      .if [xsi].dStyle & (TBS_TOP or TBS_BOTH)
        OCall xsi.Scale, 4
        mov ecx, Track.sdCenter
        sub ecx, sdGap
        sub ecx, dHalf
        sub ecx, eax
        mov eax, ecx
        OCall xsi.PaintTic, ebx, eax
      .endif
      .if edi != 0                                      ;Single ticks after the regular ones
        .break .if edi > [xsi].dOwnTics
        inc edi
      .else
        mov eax, sdTic
        .if eax == [xsi].sdMax
          inc edi
        .else
          add eax, dFreq
          .if OVERFLOW? || SDWORD ptr eax > [xsi].sdMax
            inc edi
          .endif
        .endif
      .endif
      .if edi != 0
        mov eax, [xsi].sdMax                            ;The end of the range is the last one
        .if edi <= [xsi].dOwnTics
          mov xcx, [xsi].pOwnTics
          mov eax, SDWORD ptr [xcx + 4*xdi - 4]
        .elseif [xsi].dOwnTics == 0
          .break
        .endif
      .endif
      mov sdTic, eax
    .endw
  .endif

  ;Track
  mov edi, $32($OCall(xsi.GetColor, NTC_BORDER))
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov edi, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
  .endif
  mov ebx, Track.sdStart
  add ebx, Track.sdLength
  OCall xsi.PaintBar, Track.sdStart, ebx, Track.sdCenter, dHalf, edi

  ;Part before the thumb, or the selection
  .if [xsi].dStyle & TBS_ENABLESELRANGE
    mov sdFrom, $32($OCall(xsi.PosToPixel, [xsi].sdSelStart, addr Track))
    mov sdTo, $32($OCall(xsi.PosToPixel, [xsi].sdSelEnd, addr Track))
  .else
    mov sdFrom, $32($OCall(xsi.PosToPixel, [xsi].sdMin, addr Track))
    m2m sdTo, Track.sdThumbPos, eax
  .endif
  mov eax, sdFrom
  .if SDWORD ptr eax > sdTo
    m2m sdFrom, sdTo, ecx
    mov sdTo, eax
  .endif
  mov dClrFill, NTC_ACCENT
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrFill, NTC_BORDER_DISABLED
  .endif
  mov edi, $32($OCall(xsi.GetColor, dClrFill))
  OCall xsi.PaintBar, sdFrom, sdTo, Track.sdCenter, dHalf, edi

  ;Thumb
  .if !([xsi].dStyle & TBS_NOTHUMB)
    mov ebx, Track.sdThumb
    shr ebx, 1
    mov eax, Track.sdThumbPos
    mov Rct.left, eax
    mov Rct.right, eax
    m2m Rct.top, Track.sdCenter, eax
    mov Rct.bottom, eax
    .ifBitSet [xsi].dStyle, TBS_VERT
      m2m Rct.top, Track.sdThumbPos, eax
      mov Rct.bottom, eax
      m2m Rct.left, Track.sdCenter, eax
      mov Rct.right, eax
    .endif
    GrowRect Rct, ebx
    .if [xsi].dHotPart != NEO_PART_NONE || [xsi].dPressedPart != NEO_PART_NONE
      mov dClrFill, NTC_ACCENT_HOT
      .if [xsi].dPressedPart != NEO_PART_NONE
        mov dClrFill, NTC_ACCENT_PRESSED
      .endif
    .endif
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
      mov eax, ebx
      shr eax, 1
      .ifBitSet [xsi].dStyle, TBS_VERT
        add Rct.top, eax
        sub Rct.bottom, eax
      .else
        add Rct.left, eax
        sub Rct.right, eax
      .endif
      OCall xsi.GetColor, NTC_BUTTON
      OCall xsi.FillBox, addr Rct, 0, eax
      OCall xsi.PaintEdge, addr Rct, NEO_EDGE_RAISED
    .else
      OCall xsi.GetColor, dClrFill
      OCall xsi.FillBox, addr Rct, ebx, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.PaintBar
; Purpose:    Paint a part of the track.
; Arguments:  Arg1: Start.
;             Arg2: End.
;             Arg3: Center of the track.
;             Arg4: Half of the thickness.
;             Arg5: Color.
; Return:     Nothing.

Method NeoSlider.PaintBar, uses xsi, sdFrom:SDWORD, sdTo:SDWORD, sdCenter:SDWORD, dHalf:DWORD, dColor:COLORREF
  local Rct:RECT

  SetObject xsi
  mov eax, sdCenter
  mov ecx, eax
  sub eax, dHalf
  add ecx, dHalf
  .ifBitSet [xsi].dStyle, TBS_VERT
    mov Rct.left, eax
    mov Rct.right, ecx
    m2m Rct.top, sdFrom, eax
    m2m Rct.bottom, sdTo, eax
  .else
    mov Rct.top, eax
    mov Rct.bottom, ecx
    m2m Rct.left, sdFrom, eax
    m2m Rct.right, sdTo, eax
  .endif
  mov eax, sdTo
  .if SDWORD ptr eax > sdFrom
    OCall xsi.FillBox, addr Rct, dHalf, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.PaintTic
; Purpose:    Paint a tick.
; Arguments:  Arg1: Place along the track.
;             Arg2: Place beside the track.
; Return:     Nothing.

Method NeoSlider.PaintTic, uses xbx xdi xsi, sdAlong:SDWORD, sdBeside:SDWORD
  local Rct:RECT

  SetObject xsi
  mov ebx, $32($OCall(xsi.Scale, 1))
  mov edi, $32($OCall(xsi.Scale, 4))
  m2m Rct.left, sdAlong, eax
  add eax, ebx
  mov Rct.right, eax
  m2m Rct.top, sdBeside, eax
  add eax, edi
  mov Rct.bottom, eax
  .ifBitSet [xsi].dStyle, TBS_VERT
    m2m Rct.top, sdAlong, eax
    add eax, ebx
    mov Rct.bottom, eax
    m2m Rct.left, sdBeside, eax
    add eax, edi
    mov Rct.right, eax
  .endif
  OCall xsi.GetColor, NTC_BORDER
  OCall xsi.FillBox, addr Rct, 0, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.PartCancel
; Purpose:    The drag has ended without the mouse button.
; Arguments:  None.
; Return:     Nothing.


Method NeoSlider.PartCancel, uses xsi
  SetObject xsi
  OCall xsi.HideTip
  ACall xsi.PartCancel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.PartDrag
; Purpose:    Move the thumb.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoSlider.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Track:NEO_SLIDER_TRACK

  SetObject xsi
  OCall xsi.GetTrack, addr Track
  mov ecx, sdX
  .ifBitSet [xsi].dStyle, TBS_VERT
    mov ecx, sdY
  .endif
  sub ecx, [xsi].sdGrab
  mov Track.sdThumb, ecx
  OCall xsi.PixelToPos, Track.sdThumb, addr Track
  OCall xsi.SetPos, eax
  .if eax != FALSE
    OCall xsi.ShowTip
    OCall xsi.SendScroll, TB_THUMBTRACK                 ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.PartPress
; Purpose:    Start to drag. A click beside the thumb moves it there.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoSlider.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local Track:NEO_SLIDER_TRACK

  SetObject xsi
  OCall xsi.GetTrack, addr Track
  mov ecx, sdX
  .ifBitSet [xsi].dStyle, TBS_VERT
    mov ecx, sdY
  .endif
  sub ecx, Track.sdThumbPos                             ;Distance mouse - center of the thumb
  mov [xsi].sdGrab, ecx
  mov eax, ecx
  .if SDWORD ptr eax < 0
    neg eax
  .endif
  mov ecx, Track.sdThumb
  shr ecx, 1
  .if eax > ecx
    m2z [xsi].sdGrab
    OCall xsi.PartDrag, sdX, sdY
  .else
    OCall xsi.ShowTip
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.PartRelease
; Purpose:    End of dragging.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over this part.
; Return:     Nothing.

Method NeoSlider.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  mov xbx, [xsi].hWnd
  OCall xsi.HideTip
  OCall xsi.Invalidate
  OCall xsi.SendScroll, TB_THUMBPOSITION
  invoke IsWindow, xbx
  .if eax != FALSE
    OCall xsi.SendScroll, TB_ENDTRACK                   ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.PixelToPos
; Purpose:    Return the position at a place.
; Arguments:  Arg1: X (or Y) in client coordinates.
;             Arg2: -> NEO_SLIDER_TRACK.
; Return:     eax = Position.

Method NeoSlider.PixelToPos, uses xbx xdi xsi, sdPixel:SDWORD, pTrack:PNEO_SLIDER_TRACK
  SetObject xsi
  mov xbx, pTrack
  mov eax, sdPixel
  sub eax, [xbx].NEO_SLIDER_TRACK.sdStart
  mov ecx, [xbx].NEO_SLIDER_TRACK.sdLength
  sMin eax, ecx, eax
  sMax eax, 0, eax
  .ifBitSet [xsi].dStyle, TBS_REVERSED
    sub eax, ecx
    neg eax
  .endif
  mov edx, [xsi].sdMax
  sub edx, [xsi].sdMin
  sMax edx, 0, edx
  mov ebx, eax
  mov edi, ecx
  invoke MulDiv, ebx, edx, edi
  add eax, [xsi].sdMin
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.PosToPixel
; Purpose:    Return the place of a position.
; Arguments:  Arg1: Position.
;             Arg2: -> NEO_SLIDER_TRACK.
; Return:     eax = X (or Y) in client coordinates.

Method NeoSlider.PosToPixel, uses xbx xdi xsi, sdValue:SDWORD, pTrack:PNEO_SLIDER_TRACK
  SetObject xsi
  mov xbx, pTrack
  mov eax, sdValue
  sub eax, [xsi].sdMin
  mov ecx, [xsi].sdMax
  sub ecx, [xsi].sdMin
  .if SDWORD ptr ecx > 0
    .ifBitSet [xsi].dStyle, TBS_REVERSED
      sub eax, ecx
      neg eax
    .endif
    mov edi, eax
    mov eax, ecx
    invoke MulDiv, edi, [xbx].NEO_SLIDER_TRACK.sdLength, eax
  .else
    xor eax, eax
  .endif
  add eax, [xbx].NEO_SLIDER_TRACK.sdStart
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.SendScroll
; Purpose:    Send WM_HSCROLL or WM_VSCROLL to the parent.
; Arguments:  Arg1: TB_xxx.
; Return:     Nothing.

Method NeoSlider.SendScroll, uses xbx xdi xsi, dCode:DWORD
  SetObject xsi
  mov ebx, dCode
  .if ebx == TB_THUMBTRACK || ebx == TB_THUMBPOSITION
    mov eax, [xsi].sdPos
    shl eax, 16
    or ebx, eax
  .endif
  mov xdi, $invoke(GetParent, [xsi].hWnd)
  mov eax, WM_HSCROLL
  .ifBitSet [xsi].dStyle, TBS_VERT
    mov eax, WM_VSCROLL
  .endif
  invoke SendMessage, xdi, eax, xbx, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.SetPos
; Purpose:    Set the position. The parent isn't notified.
; Arguments:  Arg1: New position.
; Return:     eax = TRUE if it changed.

Method NeoSlider.SetPos, uses xbx xsi, sdNewPos:SDWORD
  SetObject xsi
  mov eax, sdNewPos
  sMin eax, [xsi].sdMax, eax
  sMax eax, [xsi].sdMin, eax
  xor ebx, ebx
  .if eax != [xsi].sdPos
    mov [xsi].sdPos, eax
    inc ebx
    OCall xsi.NotifyAccess
  .endif
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.ShowTip
; Purpose:    Show the position beside the thumb while the user moves it.
; Arguments:  None.
; Return:     Nothing.


Method NeoSlider.ShowTip, uses xbx xdi xsi
  local TInfo:TOOLINFO, Rct:RECT, sdWidth:SDWORD, sdHeight:SDWORD, dGap:DWORD

  SetObject xsi
  .if [xsi].hTips != 0
    invoke MemZero, addr TInfo, sizeof(TOOLINFO)
    mov TInfo.cbSize, sizeof(TOOLINFO)
    mov TInfo.uFlags, TTF_TRACK or TTF_ABSOLUTE
    m2m TInfo.hwnd, [xsi].hWnd, xax
    mov xax, LPSTR_TEXTCALLBACK
    mov TInfo.lpszText, xax
    invoke SendMessage, [xsi].hTips, TTM_UPDATETIPTEXT, 0, addr TInfo
    invoke SendMessage, [xsi].hTips, TTM_GETBUBBLESIZE, 0, addr TInfo
    movzx ecx, ax
    mov sdWidth, ecx
    shr eax, 16
    mov sdHeight, eax
    mov dGap, $32($OCall(xsi.Scale, 6))
    OCall xsi.OnGetThumbRect, 0, addr Rct
    invoke MapWindowPoints, [xsi].hWnd, HWND_DESKTOP, addr Rct, 2
    mov ebx, Rct.left                                   ;Middle of the thumb
    add ebx, Rct.right
    sub ebx, sdWidth
    sar ebx, 1
    mov edi, Rct.top
    add edi, Rct.bottom
    sub edi, sdHeight
    sar edi, 1
    mov eax, [xsi].dTipSide
    .if eax == TBTS_TOP
      mov edi, Rct.top
      sub edi, sdHeight
      sub edi, dGap
    .elseif eax == TBTS_BOTTOM
      mov edi, Rct.bottom
      add edi, dGap
    .elseif eax == TBTS_LEFT
      mov ebx, Rct.left
      sub ebx, sdWidth
      sub ebx, dGap
    .else
      mov ebx, Rct.right
      add ebx, dGap
    .endif
    shl edi, 16
    mov di, bx
    invoke SendMessage, [xsi].hTips, TTM_TRACKPOSITION, 0, xdi
    .if [xsi].dTipVisible == FALSE
      mov [xsi].dTipVisible, TRUE
      invoke SendMessage, [xsi].hTips, TTM_TRACKACTIVATE, TRUE, addr TInfo
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoSlider.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoSliderClass, $MethodAddr(NeoSlider.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSlider.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSlider.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoSliderID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
