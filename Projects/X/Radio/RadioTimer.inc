; ==================================================================================================
; Title:      RadioTimer.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm dialog of Radio for the stop timer, and the calculation of the time.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - "After" counts the elapsed time, also while the PC sleeps (GetTickCount). "At" compares
;               with the local time, so it follows a new clock setting and daylight saving time.
;             - The timer itself is in RadioSleep.inc.
; ==================================================================================================


STOP_NONE         equ   0                               ;STOP_TIMER.dKind
STOP_AFTER        equ   1
STOP_AT           equ   2

STOP_MINUTE       equ   60000                           ;ms
STOP_WARN         equ   60000                           ;The last part of the time, with a note
STOP_FADE         equ   10000                           ;The volume goes down
STOP_MORE         equ   15                              ;Minutes, see IDM_TIMER_MORE
STOP_MAX          equ   24*60 - 1                       ;Minutes for "After"
MAX_TIMER_CHARS   equ   64

STOP_TIMER struct
  dKind           DWORD     ?                           ;STOP_xxx, STOP_NONE = not running
  dStart          DWORD     ?                           ;STOP_AFTER: tick and duration in ms
  dLength         DWORD     ?
  FtAt            FILETIME  <>                          ;STOP_AT: local time
  dClose          DWORD     ?                           ;TRUE = close Radio afterwards
  dWarned         DWORD     ?                           ;TRUE = the note was shown
  dSetKind        DWORD     ?                           ;Last choice of the user
  dSetMinutes     DWORD     ?
  dSetAt          DWORD     ?                           ;Minute of the day
  dSetClose       DWORD     ?
STOP_TIMER ends
PSTOP_TIMER typedef ptr STOP_TIMER

TMR_NOTHING       equ   0                               ;RadioTimerDlg.dResult
TMR_START         equ   1
TMR_CANCEL        equ   2


; --------------------------------------------------------------------------------------------------
; Object:     RadioTimerDlg
; Purpose:    Modal dialog. Usage: New, Init, set pTimer, Show, read dResult, Done.

Object RadioTimerDlg,, DialogModal
  RedefineMethod    CtlsSet
  StaticMethod      GetChoice,      PSTOP_TIMER                 ;-> STOP_TIMER
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, parent window
  RedefineMethod    OnCommand,      WPARAM, LPARAM
  StaticMethod      SetKind,        DWORD                       ;STOP_xxx
  StaticMethod      SetMinutes,     DWORD
  StaticMethod      SetText,        DWORD, PSTRING              ;Control ID, -> text
  StaticMethod      ShowState

  VirtualEvent      OnDpiChanged,   WM_DPICHANGED
  VirtualEvent      OnLayout,       WM_APP_LAYOUT
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnTimer,        WM_TIMER

  DefineVariable    pTimer,         POINTER,    NULL            ;-> STOP_TIMER of the application
  DefineVariable    dResult,        DWORD,      TMR_NOTHING
  DefineVariable    dFilling,       DWORD,      TRUE            ;TRUE = not changed by the user
ObjectEnd


TimerFormat       proto :PSTOP_TIMER, :PSTRING, :PSTRING

.const
TimerRows         dw    IDC_TMR_15, IDC_TMR_30, IDC_TMR_60, IDC_TMR_90, 0  ;See AppTrRow
                  dw    IDC_TMR_CLOSE, 0
                  dw    ROW_RIGHT, IDOK, IDC_TMR_CANCEL, IDCANCEL, 0, 0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  TimerNow
; Purpose:    Return the local time.
; Arguments:  Arg1: -> FILETIME.
; Return:     Nothing.

TimerNow proc pTime:POINTER
  local STime:SYSTEMTIME

  invoke GetLocalTime, addr STime
  invoke SystemTimeToFileTime, addr STime, pTime
  ret
TimerNow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TimerLeft
; Purpose:    Return how long the timer still runs.
; Arguments:  Arg1: -> STOP_TIMER.
; Return:     eax = Milliseconds, 0 = the time is over.

TimerLeft proc uses xbx pTimer:PSTOP_TIMER
  local Now:FILETIME

  mov xbx, pTimer
  .if [xbx].STOP_TIMER.dKind == STOP_AT
    invoke TimerNow, addr Now
    mov eax, [xbx].STOP_TIMER.FtAt.dwLowDateTime
    mov edx, [xbx].STOP_TIMER.FtAt.dwHighDateTime
    sub eax, Now.dwLowDateTime
    sbb edx, Now.dwHighDateTime
    .if SDWORD ptr edx < 0
      xor eax, eax
    .elseif edx >= 5000                                 ;The clock was put back by many days
      mov eax, 7FFFFFFFh
    .else
      mov ecx, 10000                                    ;100 ns to ms
      div ecx
    .endif
  .else
    invoke GetTickCount
    sub eax, [xbx].STOP_TIMER.dStart
    mov ecx, [xbx].STOP_TIMER.dLength
    sub ecx, eax
    .if eax >= [xbx].STOP_TIMER.dLength
      xor ecx, ecx
    .endif
    mov eax, ecx
  .endif
  ret
TimerLeft endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TimerSet
; Purpose:    Start with the last choice of the user.
; Arguments:  Arg1: -> STOP_TIMER.
; Return:     Nothing.

TimerSet proc uses xbx pTimer:PSTOP_TIMER
  local STime:SYSTEMTIME, Now:FILETIME

  mov xbx, pTimer
  m2m [xbx].STOP_TIMER.dKind, [xbx].STOP_TIMER.dSetKind, eax
  m2m [xbx].STOP_TIMER.dClose, [xbx].STOP_TIMER.dSetClose, eax
  m2z [xbx].STOP_TIMER.dWarned
  mov [xbx].STOP_TIMER.dStart, $32($invoke(GetTickCount))
  mov eax, [xbx].STOP_TIMER.dSetMinutes
  imul eax, eax, STOP_MINUTE
  mov [xbx].STOP_TIMER.dLength, eax
  .if [xbx].STOP_TIMER.dKind == STOP_AT
    invoke TimerNow, addr Now
    invoke FileTimeToSystemTime, addr Now, addr STime
    mov eax, [xbx].STOP_TIMER.dSetAt
    xor edx, edx
    mov ecx, 60
    div ecx
    mov STime.wHour, ax
    mov STime.wMinute, dx
    mov STime.wSecond, 0
    mov STime.wMilliseconds, 0
    invoke SystemTimeToFileTime, addr STime, addr [xbx].STOP_TIMER.FtAt
    mov eax, Now.dwLowDateTime
    mov edx, Now.dwHighDateTime
    sub eax, [xbx].STOP_TIMER.FtAt.dwLowDateTime
    sbb edx, [xbx].STOP_TIMER.FtAt.dwHighDateTime
    .if SDWORD ptr edx >= 0                             ;Already past: tomorrow
      add [xbx].STOP_TIMER.FtAt.dwLowDateTime, 2A69C000h  ;24 h in 100 ns
      adc [xbx].STOP_TIMER.FtAt.dwHighDateTime, 0C9h
    .endif
  .endif
  ret
TimerSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TimerExtend
; Purpose:    Move the end.
; Arguments:  Arg1: -> STOP_TIMER.
;             Arg2: Minutes.
; Return:     Nothing.

TimerExtend proc uses xbx pTimer:PSTOP_TIMER, dMinutes:DWORD
  mov xbx, pTimer
  mov eax, dMinutes
  .if [xbx].STOP_TIMER.dKind == STOP_AT
    mov ecx, 600000000                                  ;1 minute in 100 ns
    mul ecx
    add [xbx].STOP_TIMER.FtAt.dwLowDateTime, eax
    adc [xbx].STOP_TIMER.FtAt.dwHighDateTime, edx
  .else
    imul eax, eax, STOP_MINUTE
    add [xbx].STOP_TIMER.dLength, eax
  .endif
  m2z [xbx].STOP_TIMER.dWarned
  ret
TimerExtend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TimerClock
; Purpose:    Return the time of day of the end, in the format of the user.
; Arguments:  Arg1: -> STOP_TIMER.
;             Arg2: -> Buffer for 32 characters.
; Return:     eax = Days from today: 0, 1...

TimerClock proc uses xbx pTimer:PSTOP_TIMER, pBuffer:PSTRING
  local STime:SYSTEMTIME, Today:SYSTEMTIME, Now:FILETIME, Ft:FILETIME

  mov xbx, pTimer
  invoke TimerNow, addr Now
  .if [xbx].STOP_TIMER.dKind == STOP_AT
    m2m Ft.dwLowDateTime, [xbx].STOP_TIMER.FtAt.dwLowDateTime, eax
    m2m Ft.dwHighDateTime, [xbx].STOP_TIMER.FtAt.dwHighDateTime, eax
  .else
    invoke TimerLeft, xbx
    mov ecx, 10000
    mul ecx
    add eax, Now.dwLowDateTime
    adc edx, Now.dwHighDateTime
    mov Ft.dwLowDateTime, eax
    mov Ft.dwHighDateTime, edx
  .endif
  invoke FileTimeToSystemTime, addr Ft, addr STime
  invoke FileTimeToSystemTime, addr Now, addr Today
  mov xcx, pBuffer
  m2z CHR ptr [xcx]
  invoke GetTimeFormat, LOCALE_USER_DEFAULT, TIME_NOSECONDS, addr STime, NULL, pBuffer, 32
  xor eax, eax
  mov cx, STime.wDay
  .if cx != Today.wDay
    inc eax
  .endif
  ret
TimerClock endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TimerFormat
; Purpose:    Set pTrFormat to one of two texts: only stop, or also close the program.
; Arguments:  Arg1: -> STOP_TIMER.
;             Arg2: -> English text for stop.
;             Arg3: -> English text for close.
; Return:     Nothing.

TimerFormat proc pTimer:PSTOP_TIMER, pStops:PSTRING, pCloses:PSTRING
  mov xcx, pTimer
  .if [xcx].STOP_TIMER.dClose != FALSE
    mov pTrFormat, $invoke(AppTrStr, pCloses)
  .else
    mov pTrFormat, $invoke(AppTrStr, pStops)
  .endif
  ret
TimerFormat endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TimerText
; Purpose:    Describe when the timer stops: the time of day or the remaining time.
; Arguments:  Arg1: -> STOP_TIMER.
;             Arg2: -> Buffer for MAX_TIMER_CHARS characters. Empty if the timer is not running.
; Return:     Nothing.

TimerText proc uses xbx xdi pTimer:PSTOP_TIMER, pBuffer:PSTRING
  local cClock[32]:CHR, dHours:DWORD, dMinutes:DWORD

  mov xbx, pTimer
  mov xcx, pBuffer
  m2z CHR ptr [xcx]
  .if [xbx].STOP_TIMER.dKind != STOP_NONE
    invoke TimerLeft, xbx
    mov edi, eax
    .if edi <= STOP_WARN
      mov eax, edi
      add eax, 999
      xor edx, edx
      mov ecx, 1000
      div ecx
      mov dMinutes, eax
      invoke TimerFormat, xbx, $OfsCStr("Stops in %u s"), $OfsCStr("Closes in %u s")
      invoke wsprintf, pBuffer, pTrFormat, dMinutes
    .elseif [xbx].STOP_TIMER.dKind == STOP_AT
      invoke TimerClock, xbx, addr cClock
      invoke TimerFormat, xbx, $OfsCStr("Stops at %s"), $OfsCStr("Closes at %s")
      invoke wsprintf, pBuffer, pTrFormat, addr cClock
    .else
      mov eax, edi
      add eax, STOP_MINUTE - 1                          ;Started minutes count
      xor edx, edx
      mov ecx, STOP_MINUTE
      div ecx
      xor edx, edx
      mov ecx, 60
      div ecx
      mov dHours, eax
      mov dMinutes, edx
      .if eax == 0
        invoke TimerFormat, xbx, $OfsCStr("Stops in %u min"), $OfsCStr("Closes in %u min")
        invoke wsprintf, pBuffer, pTrFormat, dMinutes
      .elseif edx == 0
        invoke TimerFormat, xbx, $OfsCStr("Stops in %u h"), $OfsCStr("Closes in %u h")
        invoke wsprintf, pBuffer, pTrFormat, dHours
      .else
        invoke TimerFormat, xbx, $OfsCStr("Stops in %u h %u min"), $OfsCStr("Closes in %u h %u min")
        invoke wsprintf, pBuffer, pTrFormat, dHours, dMinutes
      .endif
    .endif
  .endif
  ret
TimerText endp

; ==================================================================================================
;    RadioTimerDlg implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RadioTimerDlg.CtlsSet
; Purpose:    Show the last choice and center the dialog on its parent.
; Arguments:  None.
; Return:     Nothing.

Method RadioTimerDlg.CtlsSet, uses xbx xdi xsi
  local Rct:RECT, PRect:RECT, STime:SYSTEMTIME, cFormat[80]:CHR

  SetObject xsi
  mov xdi, [xsi].pTimer
  invoke DlgTouch, [xsi].hWnd, DT_TIMER
  invoke AppTrDialog, [xsi].hWnd, offset TimerRows
  invoke AppTrGrow, [xsi].hWnd, IDC_TMR_NOTE
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_TMR_SPIN_H, UDM_SETRANGE32, 0, 23
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_TMR_SPIN_M, UDM_SETRANGE32, 0, 59
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_TMR_HOURS, EM_LIMITTEXT, 2, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_TMR_MINUTES, EM_LIMITTEXT, 3, 0
  OCall xsi.SetMinutes, [xdi].STOP_TIMER.dSetMinutes

  invoke GetLocaleInfo, LOCALE_USER_DEFAULT, LOCALE_SSHORTTIME, addr cFormat, lengthof(cFormat)
  .if eax != 0
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_TMR_TIME, DTM_SETFORMAT, 0, addr cFormat
  .endif
  invoke GetLocalTime, addr STime
  mov eax, [xdi].STOP_TIMER.dSetAt
  xor edx, edx
  mov ecx, 60
  div ecx
  mov STime.wHour, ax
  mov STime.wMinute, dx
  mov STime.wSecond, 0
  mov STime.wMilliseconds, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_TMR_TIME, DTM_SETSYSTEMTIME, GDT_VALID, addr STime
  invoke CheckDlgButton, [xsi].hWnd, IDC_TMR_CLOSE, [xdi].STOP_TIMER.dSetClose
  OCall xsi.SetKind, [xdi].STOP_TIMER.dSetKind
  m2z [xsi].dFilling
  OCall xsi.ShowState
  invoke SetTimer, [xsi].hWnd, 1, 500, NULL

  invoke GetWindowRect, [xsi].hWnd, addr Rct
  invoke GetWindowRect, [xsi].hParent, addr PRect
  mov ebx, PRect.left
  add ebx, PRect.right
  sub ebx, Rct.right
  add ebx, Rct.left
  sar ebx, 1
  mov edi, PRect.top
  add edi, PRect.bottom
  sub edi, Rct.bottom
  add edi, Rct.top
  sar edi, 1
  invoke MoveWindowVisible, [xsi].hWnd, ebx, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioTimerDlg.GetChoice
; Purpose:    Read the controls.
; Arguments:  Arg1: -> STOP_TIMER. Only the choice of the user is changed.
; Return:     eax = TRUE if the choice is valid.

Method RadioTimerDlg.GetChoice, uses xbx xdi xsi, pChoice:PSTOP_TIMER
  local STime:SYSTEMTIME

  SetObject xsi
  mov xdi, pChoice
  mov [xdi].STOP_TIMER.dSetKind, STOP_AFTER
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_TMR_AT
  .if eax != BST_UNCHECKED
    mov [xdi].STOP_TIMER.dSetKind, STOP_AT
  .endif
  xor ebx, ebx
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_TMR_CLOSE
  .if eax != BST_UNCHECKED
    inc ebx
  .endif
  mov [xdi].STOP_TIMER.dSetClose, ebx
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_TMR_TIME, DTM_GETSYSTEMTIME, 0, addr STime
  .if eax == GDT_VALID
    movzx eax, STime.wHour
    imul eax, eax, 60
    movzx ecx, STime.wMinute
    add eax, ecx
    mov [xdi].STOP_TIMER.dSetAt, eax
  .endif
  invoke GetDlgItemInt, [xsi].hWnd, IDC_TMR_HOURS, NULL, FALSE
  imul ebx, eax, 60
  invoke GetDlgItemInt, [xsi].hWnd, IDC_TMR_MINUTES, NULL, FALSE
  add ebx, eax
  .if ebx > STOP_MAX
    mov ebx, STOP_MAX
  .endif
  .if ebx != 0
    mov [xdi].STOP_TIMER.dSetMinutes, ebx
  .endif
  mov eax, TRUE
  .if ebx == 0 && [xdi].STOP_TIMER.dSetKind == STOP_AFTER
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioTimerDlg.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     Nothing.

Method RadioTimerDlg.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND
  local Classes:INITCOMMONCONTROLSEX

  SetObject xsi
  mov Classes.dwSize, sizeof(Classes)
  mov Classes.dwICC, ICC_DATE_CLASSES or ICC_UPDOWN_CLASS
  invoke InitCommonControlsEx, addr Classes
  ACall xsi.Init, pOwner, hParentWnd, IDD_DLG_TIMER
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioTimerDlg.OnCommand
; Purpose:    Event procedure for WM_COMMAND.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method RadioTimerDlg.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  movzx ebx, ax
  shr eax, 16
  .if ebx == IDC_TMR_HOURS || ebx == IDC_TMR_MINUTES
    .if eax == EN_CHANGE && [xsi].dFilling == FALSE
      OCall xsi.SetKind, STOP_AFTER
      OCall xsi.ShowState
    .endif
  .elseif ebx >= IDC_TMR_15 && ebx <= IDC_TMR_90
    sub ebx, IDC_TMR_15
    .if ebx == 3
      mov ebx, 90
    .elseif ebx == 2
      mov ebx, 60
    .elseif ebx == 1
      mov ebx, 30
    .else
      mov ebx, 15
    .endif
    OCall xsi.SetKind, STOP_AFTER
    OCall xsi.SetMinutes, ebx
    OCall xsi.ShowState
  .elseif ebx == IDC_TMR_AFTER || ebx == IDC_TMR_AT || ebx == IDC_TMR_CLOSE
    OCall xsi.ShowState
  .elseif ebx == IDOK
    OCall xsi.GetChoice, [xsi].pTimer
    .if eax != FALSE
      mov [xsi].dResult, TMR_START
      OCall xsi.DestroyDialog, 0
    .else
      invoke GetDlgItem, [xsi].hWnd, IDC_TMR_MINUTES
      invoke SetFocus, xax
    .endif
  .elseif ebx == IDC_TMR_CANCEL
    mov [xsi].dResult, TMR_CANCEL
    OCall xsi.DestroyDialog, 0
  .elseif ebx == IDCANCEL
    OCall xsi.DestroyDialog, 0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioTimerDlg.OnDpiChanged, OnLayout, OnNotify, OnTimer
; Purpose:    Event procedures.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero, TRUE if DWLP_MSGRESULT is set.

Method RadioTimerDlg.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

Method RadioTimerDlg.OnLayout, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke MarksReset, [xsi].hWnd
  invoke AppTrRows, [xsi].hWnd, offset TimerRows
  invoke AppTrGrow, [xsi].hWnd, IDC_TMR_NOTE
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_ALLCHILDREN
  xor eax, eax
MethodEnd

Method RadioTimerDlg.OnNotify, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  .if [xbx].NMHDR.code == DTN_DATETIMECHANGE
    .if [xsi].dFilling == FALSE
      OCall xsi.SetKind, STOP_AT
      OCall xsi.ShowState
    .endif
    xor eax, eax
  .else
    invoke MarksCustomDraw, [xsi].hWnd, xbx
  .endif
MethodEnd

Method RadioTimerDlg.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ShowState
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioTimerDlg.SetKind, SetMinutes, SetText
; Purpose:    Set the radio buttons, the duration or a text.
; Arguments:  See the object.
; Return:     Nothing.

Method RadioTimerDlg.SetKind, uses xsi, dKind:DWORD
  SetObject xsi
  mov ecx, IDC_TMR_AFTER
  .if dKind == STOP_AT
    mov ecx, IDC_TMR_AT
  .endif
  mov eax, ecx
  invoke CheckRadioButton, [xsi].hWnd, IDC_TMR_AFTER, IDC_TMR_AT, eax
MethodEnd

Method RadioTimerDlg.SetMinutes, uses xbx xdi xsi, dMinutes:DWORD
  SetObject xsi
  mov edi, [xsi].dFilling
  mov [xsi].dFilling, TRUE
  mov eax, dMinutes
  xor edx, edx
  mov ecx, 60
  div ecx
  mov ebx, edx
  invoke SetDlgItemInt, [xsi].hWnd, IDC_TMR_HOURS, eax, FALSE
  invoke SetDlgItemInt, [xsi].hWnd, IDC_TMR_MINUTES, ebx, FALSE
  mov [xsi].dFilling, edi
MethodEnd

Method RadioTimerDlg.SetText, uses xsi, dID:DWORD, pText:PSTRING
  local cOld[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov pText, $invoke(AppTrStr, pText)
  invoke GetDlgItemText, [xsi].hWnd, dID, addr cOld, lengthof(cOld)
  invoke StrComp, addr cOld, pText
  .if eax != 0                                          ;Without flicker
    invoke SetDlgItemText, [xsi].hWnd, dID, pText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioTimerDlg.ShowState
; Purpose:    Show when this choice stops, and if a timer is running.
; Arguments:  None.
; Return:     Nothing.

Method RadioTimerDlg.ShowState, uses xbx xdi xsi
  local Choice:STOP_TIMER, cClock[32]:CHR, cTimer[MAX_TIMER_CHARS]:CHR, cText[MAX_NAME_CHARS]:CHR

  SetObject xsi
  invoke MemZero, addr Choice, sizeof(Choice)
  OCall xsi.GetChoice, addr Choice
  mov ebx, eax
  m2z cText[0]
  .if ebx != FALSE
    invoke TimerSet, addr Choice
    invoke TimerClock, addr Choice, addr cClock
    .if eax == 0
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Stops today at %s"))
    .else
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Stops tomorrow at %s"))
    .endif
    invoke wsprintf, addr cText, pTrFormat, addr cClock
  .endif
  OCall xsi.SetText, IDC_TMR_RESULT, addr cText
  invoke GetDlgItem, [xsi].hWnd, IDOK
  invoke EnableWindow, xax, ebx

  mov xdi, [xsi].pTimer
  xor ebx, ebx
  .if [xdi].STOP_TIMER.dKind != STOP_NONE
    inc ebx
    invoke TimerText, xdi, addr cTimer
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Running: %s"))
    invoke wsprintf, addr cText, pTrFormat, addr cTimer
    OCall xsi.SetText, IDC_TMR_STATE, addr cText
  .else
    OCall xsi.SetText, IDC_TMR_STATE, $OfsCStr("No timer is running")
  .endif
  mov xdi, $invoke(GetDlgItem, [xsi].hWnd, IDC_TMR_CANCEL)
  .if ebx == FALSE
    invoke GetFocus
    .if xax == xdi                                      ;A disabled button must not keep the keyboard
      invoke GetDlgItem, [xsi].hWnd, IDCANCEL
      invoke SetFocus, xax
    .endif
  .endif
  invoke EnableWindow, xdi, ebx
MethodEnd
