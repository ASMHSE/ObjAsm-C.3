; ==================================================================================================
; Title:      NeoToast.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoToast objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoToastClass, "OAC_NeoToast"
else
  externdef szNeoToastClass:CHR                         ;Defined in the object library
endif

;Message between the toasts
NTSM_GETSPACE         equ   WM_USER + 240               ;wParam = number of the caller. Height, if it is above

NMBN_BODY             equ   2                           ;WM_COMMAND: click on the text


; --------------------------------------------------------------------------------------------------
; Object:     NeoToast
; Purpose:    Implement a small window with a message at the lower right corner of a program window.
; Notes:      - Popup shows a message: DCall NULL::NeoToast.Popup, hWnd, addr Message. Message is a
;             NEO_MESSAGE,
;               see NeoMessageBar. The window destroys itself.
;             - It follows the owner window. If the owner is minimized or zero, it is at the corner
;             of the
;               screen. More toasts are placed above the older ones.
;             - The owner gets WM_COMMAND with NEO_MESSAGE.dCtlID and NMBN_ACTION for the button,
;             NMBN_CLOSED for X
;               or the end of the time, and NMBN_BODY for a click on the text. Each of them closes
;             it.
;             - It never takes the focus, so it can't be used with the keyboard. Offer the same
;             action somewhere
;               else too, e.g. in the menu. The time stops while the mouse is on it.
;             - It fades in and out, but not if Windows has no animations.

Object NeoToast, NeoToastID, NeoMessageBar
  StaticMethod      Popup,          HWND, PNEO_MESSAGE
  RedefineMethod    Arrange,        DWORD, DWORD
  RedefineMethod    GetBackground
  RedefineMethod    Hide
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    Place
  RedefineMethod    SendCommand,    DWORD
  RedefineMethod    Show,           PNEO_MESSAGE
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetSpace,     NTSM_GETSPACE
  VirtualEvent      OnMouseActivate, WM_MOUSEACTIVATE
  RedefineMethod    OnMsgTimer,     WPARAM, LPARAM

  DefineVariable    dMsgID,         DWORD,      0       ;ID for WM_COMMAND
  DefineVariable    dNumber,        DWORD,      0       ;The older one has the smaller number
  DefineVariable    dHiding,        DWORD,      FALSE   ;It is fading out
  DefineVariable    dHasTime,       DWORD,      FALSE   ;It disappears after a time
  DefineVariable    dLastTick,      DWORD,      0       ;Time of the last timer message [ms]
  DefineVariable    dVisibility,    DWORD,      0       ;0 to 255

  RedefineVariable  dBackColor,     NTC_FACE
  RedefineVariable  pClassName,     offset szNeoToastClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NTW_WIDTH             equ   320                         ;Metrics at 96 DPI
NTW_MARGIN            equ   16                          ;Distance from the corner
NTW_SPACE             equ   8                           ;Between two toasts
NTW_LINE_GAP          equ   8                           ;Before the button
NTW_TICK              equ   20                          ;[ms]
NTW_MAX_STEP          equ   250                         ;[ms], a blocked program doesn't use up the time
NTW_BUTTON            equ   24
NTW_BUTTON_TOUCH      equ   36
NTW_FADE              equ   32                          ;Change of the visibility in each tick

.data
NeoToastCounter       DWORD     0

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.Arrange
; Purpose:    Calculate the places of all parts. The button is below the text.
; Arguments:  Arg1: Width in pixels.
;             Arg2: Height in pixels, 0 = only measure.
; Return:     eax = Height that the message needs.

Method NeoToast.Arrange, uses xbx xdi xsi, dWidth:DWORD, dHeight:DWORD
  local pButton:PSTRING, hFont:HFONT, hBold:HFONT, Part:POINT, sdNeed:SDWORD, sdHeight:SDWORD

  SetObject xsi
  ;First without the button
  m2m pButton, [xsi].pAction, xax
  m2z [xsi].pAction
  ACall xsi.Arrange, dWidth, 0
  mov sdNeed, eax
  ACall xsi.Arrange, dWidth, sdNeed
  m2m [xsi].pAction, pButton, xax

  mov ebx, $32($OCall(xsi.Scale, 4))                    ;X in the corner
  mov eax, [xsi].CloseRect.bottom
  sub eax, [xsi].CloseRect.top
  add eax, ebx
  mov [xsi].CloseRect.top, ebx
  mov [xsi].CloseRect.bottom, eax

  .if pButton != NULL
    OCall xsi.GetFonts, addr hFont, addr hBold
    OCall xsi.MeasureText, pButton, hFont, 0, addr Part
    mov edi, NTW_BUTTON
    mov xcx, [xsi].pTheme
    .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
      mov edi, NTW_BUTTON_TOUCH
    .endif
    mov sdHeight, $32($OCall(xsi.Scale, edi))
    mov eax, [xsi].TextRect.left
    .if [xsi].pText == NULL
      mov eax, [xsi].HeadRect.left
    .endif
    mov [xsi].ActionRect.left, eax
    add eax, Part.x
    mov ebx, eax
    OCall xsi.Scale, 24
    add eax, ebx
    mov [xsi].ActionRect.right, eax
    mov edi, [xsi].TextRect.bottom
    .if [xsi].pText == NULL
      mov edi, [xsi].HeadRect.bottom
    .endif
    OCall xsi.Scale, NTW_LINE_GAP
    add edi, eax
    mov [xsi].ActionRect.top, edi
    add edi, sdHeight
    mov [xsi].ActionRect.bottom, edi
    OCall xsi.Scale, 12
    add eax, edi
    mov sdNeed, eax
  .endif
  mov eax, sdNeed
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.GetBackground
; Purpose:    Return the color of the background.
; Arguments:  None.
; Return:     eax = COLORREF.

Method NeoToast.GetBackground
  SetObject xcx
  OCall xcx.GetColor, NTC_FACE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.Hide
; Purpose:    Fade out and destroy the window.
; Arguments:  None.
; Return:     Nothing.

Method NeoToast.Hide
  SetObject xcx
  mov [xcx].dHiding, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.OnGetSpace
; Purpose:    Event procedure for NTSM_GETSPACE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Height with the space, zero if it is newer than the caller or fading out.

Method NeoToast.OnGetSpace, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  xor eax, eax
  mov ecx, DWORD ptr wParam
  .if [xsi].dHiding == FALSE && [xsi].dNumber < ecx
    invoke GetClientRect, [xsi].hWnd, addr Rct
    OCall xsi.Scale, NTW_SPACE
    add eax, Rct.bottom
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.OnMouseActivate
; Purpose:    Event procedure for WM_MOUSEACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = MA_NOACTIVATE.

Method NeoToast.OnMouseActivate,, wParam:WPARAM, lParam:LPARAM
  mov eax, MA_NOACTIVATE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.OnMsgTimer
; Purpose:    Event procedure for WM_TIMER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToast.OnMsgTimer, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dAnimate:DWORD

  SetObject xsi
  mov ebx, [xsi].dVisibility
  .if [xsi].dHiding != FALSE || ebx < 255
    m2z dAnimate
    invoke SystemParametersInfo, 1042h, 0, addr dAnimate, 0 ;SPI_GETCLIENTAREAANIMATION
    .if [xsi].dHiding != FALSE
      sub ebx, NTW_FADE
      .if SDWORD ptr ebx <= 0 || dAnimate == FALSE
        invoke DestroyWindow, [xsi].hWnd                ;The object is gone now
        xor eax, eax
        ExitMethod
      .endif
    .else
      add ebx, NTW_FADE
      .if ebx > 255 || dAnimate == FALSE
        mov ebx, 255
      .endif
    .endif
    mov [xsi].dVisibility, ebx
    invoke SetLayeredWindowAttributes, [xsi].hWnd, 0, bl, LWA_ALPHA
  .endif
  OCall xsi.Place
  invoke GetTickCount                                   ;WM_TIMER comes later than every NTW_TICK ms
  mov ecx, eax
  sub ecx, [xsi].dLastTick
  mov [xsi].dLastTick, eax
  .if ecx > NTW_MAX_STEP
    mov ecx, NTW_MAX_STEP
  .endif
  .if [xsi].dHiding == FALSE && [xsi].dHasTime != FALSE && !([xsi].dCtlState & NEOS_HOT)
    sub [xsi].sdTimeLeft, ecx
    .if [xsi].sdTimeLeft <= 0
      OCall xsi.PartRelease, NMB_PART_CLOSE, TRUE
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     eax = NMB_PART_xxx.

Method NeoToast.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Pnt:POINT, Rct:RECT

  SetObject xsi
  ACall xsi.PartAt, sdX, sdY
  .if eax == NEO_PART_NONE
    m2m Pnt.x, sdX, eax
    m2m Pnt.y, sdY, eax
    invoke GetClientRect, [xsi].hWnd, addr Rct
    invoke IsPntInRect, addr Pnt, addr Rct
    .if eax != FALSE
      mov eax, NMB_PART_BODY
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.PartRelease
; Purpose:    A part was released.
; Arguments:  Arg1: NMB_PART_xxx.
;             Arg2: TRUE = the mouse is still on the part.
; Return:     Nothing.

Method NeoToast.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if [xsi].dHiding == FALSE
    .if dPart == NMB_PART_BODY
      .if dInside != FALSE
        OCall xsi.Hide
        OCall xsi.SendCommand, NMBN_BODY                ;Last call, it can destroy the object
      .endif
    .else
      ACall xsi.PartRelease, dPart, dInside             ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.Place
; Purpose:    Go to the lower right corner of the owner or of the screen, above the older ones.
; Arguments:  None.
; Return:     Nothing.

Method NeoToast.Place, uses xbx xdi xsi
  local Work:RECT, Own:RECT, hOwner:HWND, sdWidth:SDWORD, sdHeight:SDWORD, sdMargin:SDWORD, dPID:DWORD
  local dOtherPID:DWORD

  SetObject xsi
  mov hOwner, $invoke(GetWindow, [xsi].hWnd, GW_OWNER)
  xor ebx, ebx
  .if xax != 0
    invoke IsIconic, hOwner
    .if eax == FALSE
      invoke IsWindowVisible, hOwner
      mov ebx, eax
    .endif
  .endif
  .if ebx != 0
    invoke GetClientRect, hOwner, addr Work
    invoke MapWindowPoints, hOwner, HWND_DESKTOP, addr Work, 2
  .else
    invoke SystemParametersInfo, SPI_GETWORKAREA, 0, addr Work, 0
  .endif
  mov sdMargin, $32($OCall(xsi.Scale, NTW_MARGIN))
  mov sdWidth, $32($OCall(xsi.Scale, NTW_WIDTH))
  mov eax, Work.right
  sub eax, Work.left
  sub eax, sdMargin
  sub eax, sdMargin
  sMin eax, sdWidth, ecx
  mov sdWidth, ecx
  mov ebx, ecx
  OCall xsi.Arrange, ebx, 0
  mov sdHeight, eax

  ;Older toasts of the same owner
  mov edi, Work.bottom
  sub edi, sdMargin
  sub edi, sdHeight
  invoke GetCurrentProcessId
  mov dPID, eax
  mov xbx, $invoke(FindWindowEx, 0, 0, [xsi].pClassName, NULL)
  .while xbx != 0
    .if xbx != [xsi].hWnd
      invoke GetWindowThreadProcessId, xbx, addr dOtherPID
      mov eax, dPID
      .if eax == dOtherPID
        invoke GetWindow, xbx, GW_OWNER
        .if xax == hOwner
          invoke SendMessage, xbx, NTSM_GETSPACE, [xsi].dNumber, 0
          sub edi, eax
        .endif
      .endif
    .endif
    mov xbx, $invoke(FindWindowEx, 0, xbx, [xsi].pClassName, NULL)
  .endw

  mov eax, Work.right
  sub eax, sdMargin
  sub eax, sdWidth
  mov ebx, eax
  invoke GetWindowRect, [xsi].hWnd, addr Own
  mov eax, Own.right
  sub eax, Own.left
  mov ecx, Own.bottom
  sub ecx, Own.top
  .if ebx != Own.left || edi != Own.top || eax != sdWidth || ecx != sdHeight
    invoke SetWindowPos, [xsi].hWnd, NULL, ebx, edi, sdWidth, sdHeight, \
                         SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOOWNERZORDER
  .endif

  ;A window is always above its owner, but Wine doesn't keep this order after a click on the owner
  .if hOwner != 0
    mov xbx, $invoke(GetWindow, [xsi].hWnd, GW_HWNDPREV)
    .while xbx != 0 && xbx != hOwner
      mov xbx, $invoke(GetWindow, xbx, GW_HWNDPREV)
    .endw
    .if xbx != 0
      invoke SetWindowPos, [xsi].hWnd, HWND_TOP, 0, 0, 0, 0, \
                           SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE or SWP_NOOWNERZORDER
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.Popup
; Purpose:    Create a toast. pSelf is not used.
; Arguments:  Arg1: Window HANDLE of the owner or 0.
;             Arg2: -> NEO_MESSAGE.
; Return:     xax = Window HANDLE or 0. NMBM_HIDE closes it.

Method NeoToast.Popup, uses xbx, hOwner:HWND, pMessage:PNEO_MESSAGE
  mov ebx, WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE or WS_EX_LAYERED
  .if hOwner == 0
    or ebx, WS_EX_TOPMOST
  .endif
  invoke CreateWindowEx, ebx, offset szNeoToastClass, NULL, WS_POPUP, 0, 0, 0, 0, hOwner, 0, \
                         hInstance, NULL
  mov xbx, xax
  .if xax != 0
    invoke SendMessage, xbx, NMBM_SHOW, 0, pMessage
  .endif
  mov xax, xbx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.SendCommand
; Purpose:    Send WM_COMMAND to the owner.
; Arguments:  Arg1: NMBN_xxx.
; Return:     Nothing.

Method NeoToast.SendCommand, uses xbx xsi, dCode:DWORD
  SetObject xsi
  mov ebx, dCode
  shl ebx, 16
  mov eax, [xsi].dMsgID
  and eax, 0FFFFh
  or ebx, eax
  invoke GetWindow, [xsi].hWnd, GW_OWNER
  .if xax != 0
    invoke SendMessage, xax, WM_COMMAND, xbx, [xsi].hWnd
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.Show
; Purpose:    Show a message.
; Arguments:  Arg1: -> NEO_MESSAGE.
; Return:     Nothing.

Method NeoToast.Show, uses xbx xsi, pMessage:PNEO_MESSAGE
  SetObject xsi
  mov xbx, pMessage
  m2m [xsi].dMsgID, [xbx].NEO_MESSAGE.dCtlID, eax
  m2m [xsi].dHasTime, [xbx].NEO_MESSAGE.dTime, eax
  .if [xsi].dNumber == 0
    inc NeoToastCounter
    m2m [xsi].dNumber, NeoToastCounter, eax
    invoke SetLayeredWindowAttributes, [xsi].hWnd, 0, 0, LWA_ALPHA
  .endif
  ACall xsi.Show, xbx
  mov [xsi].dLastTick, $32($invoke(GetTickCount))
  invoke SetTimer, [xsi].hWnd, NMB_TIMER, NTW_TICK, NULL
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoToast.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoToastClass, $MethodAddr(NeoToast.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToast.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoToast.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoToastID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
