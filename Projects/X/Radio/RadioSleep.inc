; ==================================================================================================
; Title:      RadioSleep.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio, application object: stop timer, and playback before and after the sleep of
;             the PC.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Before the PC sleeps, the player stops. After it wakes up, the same station continues when
;               the user is there. Windows also wakes up by itself for its maintenance, then Radio waits.
;             - A TV plays on while the PC sleeps. RadioCast.Wake connects again.
;             - While dWake is not WAKE_NONE, Player.dState is RPS_CONNECTING. So Stop and an other
;               station work as usual, PlayStop and PlayStart end the waiting.
; ==================================================================================================


.data
pfnSuspendNotify  POINTER   0                           ;Windows 8 and later

.data?
dBoxes            DWORD     ?                           ;Message boxes found by TimerBoxes

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.OnPowerBroadcast
; Purpose:    Event procedure for WM_POWERBROADCAST. The messages may come more than once.
; Arguments:  Arg1: PBT_xxx.
;             Arg2: Not used.
; Return:     eax = TRUE.

Method Application.OnPowerBroadcast, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == PBT_APMSUSPEND
    OCall xsi.SleepEnter
  .elseif eax == PBT_APMRESUMEAUTOMATIC
    OCall xsi.SleepLeave, FALSE
  .elseif eax == PBT_APMRESUMESUSPEND                   ;The user is there
    OCall xsi.SleepLeave, TRUE
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SleepInit
; Purpose:    Ask for the messages, also on PCs with modern standby.
; Arguments:  None.
; Return:     Nothing.

Method Application.SleepInit, uses xbx xsi
  SetObject xsi
  mov xbx, $invoke(GetModuleHandle, $OfsCStr("user32.dll"))
  mov pfnSuspendNotify, $invoke(GetProcAddress, xbx, $OfsCStrA("RegisterSuspendResumeNotification"))
  .if xax != NULL
    if TARGET_BITNESS eq 64
      mov rcx, [xsi].hWnd
      xor edx, edx                                      ;DEVICE_NOTIFY_WINDOW_HANDLE
      sub rsp, 32
      call pfnSuspendNotify
      add rsp, 32
    else
      push 0
      push [xsi].hWnd
      call pfnSuspendNotify
    endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SleepEnter
; Purpose:    The PC goes to sleep: stop the player and remember the station.
; Arguments:  None.
; Return:     Nothing.
; Note:       Windows allows about 2 seconds.

Method Application.SleepEnter, uses xbx xsi
  SetObject xsi
  .if [xsi].dAsleep != FALSE
    ExitMethod
  .endif
  mov [xsi].dAsleep, TRUE
  OCall xsi.SongsUpdate
  .if [xsi].dWake == WAKE_TRYING                        ;Back to sleep before it plays
    mov [xsi].dWake, WAKE_ASLEEP
  .endif
  xor ebx, ebx
  .if [xsi].Finder.dActive != FALSE || [xsi].Player.dState != RPS_STOPPED
    inc ebx
    .if [xsi].Cast.dSelected != FALSE && [xsi].Cast.dPlay != CP_NONE
      dec ebx                                           ;The TV plays on or its thread starts it
    .endif
    .if [xsi].Cast.dSelected != FALSE && [xsi].Cast.Keep.cOwn[0] != 0 && [xsi].Cast.dRetry != FALSE
      xor ebx, ebx
    .endif
  .endif
  .if ebx != 0 && [xsi].cPlayURL[0] != 0
    mov ebx, [xsi].sdNewItem
    OCall xsi.FindCancel
    OCall [xsi].Player::RadioPlayer.Stop
    .if [xsi].Cast.dSelected != FALSE
      OCall [xsi].Cast::RadioCast.Stop                  ;The test of the station is stale
    .endif
    mov [xsi].sdNewItem, ebx
    mov [xsi].dWake, WAKE_ASLEEP
    mov [xsi].Player.dState, RPS_CONNECTING
    OCall xsi.SetSong, $OfsCStr(""), $OfsCStr("")
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Continues after sleep")
    invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_PLAY, $invoke(AppTrStr, $OfsCStr("&Stop"))
    OCall [xsi].Output::RadioOutput.Missing
    mov [xsi].dMissing, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SleepLeave
; Purpose:    The PC is awake.
; Arguments:  Arg1: TRUE = the user is there.
; Return:     Nothing.

Method Application.SleepLeave, uses xsi, dUser:DWORD
  SetObject xsi
  .if [xsi].dAsleep != FALSE
    m2z [xsi].dAsleep
    mov [xsi].dResumed, TRUE
    mov [xsi].dResumeTick, $32($invoke(GetTickCount))
    OCall [xsi].Cast::RadioCast.Wake
    OCall xsi.SongsUpdate
    OCall xsi.TimerTick                                 ;Stops at once if the time is over
    .if [xsi].dWake == WAKE_ASLEEP
      invoke SetTimer, [xsi].hWnd, TIMER_WAKE, 500, NULL
    .endif
  .endif
  .if dUser != FALSE
    OCall xsi.WakeStart
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WakeStart
; Purpose:    Begin to connect to the station that was playing before the sleep.
; Arguments:  None.
; Return:     Nothing.

Method Application.WakeStart, uses xbx xsi
  SetObject xsi
  .if [xsi].dWake == WAKE_ASLEEP
    mov [xsi].dWake, WAKE_TRYING
    mov [xsi].dWakeError, BASS_ERROR_TIMEOUT
    mov ebx, $32($invoke(GetTickCount))
    mov [xsi].dWakeTick, ebx
    mov [xsi].dWakeFrom, ebx
    mov [xsi].dWakeWait, WAKE_FIRST
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Connecting again after sleep...")
    invoke SetTimer, [xsi].hWnd, TIMER_WAKE, 500, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WakeCancel
; Purpose:    The user has decided something else, or it plays.
; Arguments:  None.
; Return:     Nothing.

Method Application.WakeCancel, uses xsi
  SetObject xsi
  .if [xsi].dWake != WAKE_NONE && [xsi].dWakeBusy == FALSE
    mov [xsi].dWake, WAKE_NONE
    invoke KillTimer, [xsi].hWnd, TIMER_WAKE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WakeRetry
; Purpose:    An attempt has failed: wait for the next one.
; Arguments:  Arg1: BASS error code.
; Return:     Nothing.

Method Application.WakeRetry, uses xsi, dError:DWORD
  SetObject xsi
  m2m [xsi].dWakeError, dError, eax
  OCall [xsi].Player::RadioPlayer.Stop
  mov [xsi].Player.dState, RPS_CONNECTING
  mov [xsi].dWakeFrom, $32($invoke(GetTickCount))
  mov [xsi].dWakeWait, WAKE_NEXT
  OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("No connection yet after sleep, trying again...")
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WakeTimer
; Purpose:    Called twice per second while dWake is not WAKE_NONE.
; Arguments:  None.
; Return:     Nothing.

Method Application.WakeTimer, uses xbx xdi xsi
  local Input:LASTINPUTINFO, cName[MAX_NAME_CHARS]:CHR, cURL[MAX_URL_CHARS + 8]:CHR

  SetObject xsi
  .if [xsi].dWake == WAKE_ASLEEP
    .if [xsi].dAsleep == FALSE                          ;Windows woke up by itself. Is the user back?
      mov Input.cbSize, sizeof(Input)
      invoke GetLastInputInfo, addr Input
      .if eax != FALSE
        mov eax, Input.dwTime
        sub eax, [xsi].dResumeTick
        .if SDWORD ptr eax > 0
          OCall xsi.WakeStart
        .endif
      .endif
    .endif
    ExitMethod
  .elseif [xsi].dWake == WAKE_NONE
    invoke KillTimer, [xsi].hWnd, TIMER_WAKE
    ExitMethod
  .endif

  mov ebx, $32($invoke(GetTickCount))
  mov edi, ebx
  sub edi, [xsi].dWakeTick                              ;edi = time since the user is back
  .if [xsi].Cast.dSelected != FALSE
    .if [xsi].Cast.dPlay != CP_NONE                     ;Now the thread of the TV does it
      OCall xsi.WakeCancel
      ExitMethod
    .endif
  .elseif [xsi].Player.dState == RPS_PLAYING
    OCall [xsi].Player::RadioPlayer.GetBuffering
    .if eax == -1
      OCall xsi.WakeCancel
      ExitMethod
    .endif
  .endif
  .if edi > WAKE_TIME
    mov ebx, [xsi].dWakeWait
    OCall xsi.WakeCancel
    .if ebx != 0                                        ;No attempt is running
      OCall xsi.ShowError, [xsi].dWakeError
    .endif
    ExitMethod
  .endif
  .if [xsi].dWakeWait != 0
    sub ebx, [xsi].dWakeFrom
    .if ebx >= [xsi].dWakeWait
      .if [xsi].Player.pOutput != NULL && [xsi].Cast.dSelected == FALSE
        OCall [xsi].Output::RadioOutput.Refresh
        OCall [xsi].Output::RadioOutput.Missing
        .if eax > [xsi].dMissing && edi < WAKE_DEVICE
          OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Waiting for the sound device...")
          ExitMethod
        .endif
        OCall [xsi].Output::RadioOutput.Restart
      .endif
      m2z [xsi].dWakeWait
      mov ebx, [xsi].sdNewItem
      invoke StrCopy, addr cName, addr [xsi].cPlayName
      invoke StrCopy, addr cURL, addr [xsi].cPlayURL
      mov [xsi].dWakeBusy, TRUE
      OCall xsi.PlayStart, addr cName, addr cURL
      m2z [xsi].dWakeBusy
      mov [xsi].sdNewItem, ebx
      .if [xsi].dWakeWait == 0 && [xsi].Cast.dSelected == FALSE
        OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Connecting again after sleep...")
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CanFind
; Purpose:    Return if a failed station may start the search of its address.
; Arguments:  None.
; Return:     eax = FALSE shortly after the PC woke up: the network may still be off.

Method Application.CanFind, uses xsi
  SetObject xsi
  .if [xsi].dResumed != FALSE
    invoke GetTickCount
    sub eax, [xsi].dResumeTick
    .if eax < WAKE_NO_FIND
      xor eax, eax
      ExitMethod
    .endif
    m2z [xsi].dResumed
  .endif
  mov eax, TRUE
  .if [xsi].dWake != WAKE_NONE
    xor eax, eax
  .endif
MethodEnd

; ==================================================================================================
;    Stop timer
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.AskTimer
; Purpose:    Let the user start or cancel the timer.
; Arguments:  None.
; Return:     Nothing.

Method Application.AskTimer, uses xbx xsi
  local Dlg:$Obj(RadioTimerDlg)

  SetObject xsi
  .if [xsi].pModal == NULL && [xsi].dCloseWait == FALSE
    New Dlg::RadioTimerDlg
    OCall Dlg::RadioTimerDlg.Init, xsi, [xsi].hWnd
    lea xax, [xsi].StopTimer
    mov Dlg.pTimer, xax
    lea xax, Dlg
    mov [xsi].pModal, xax
    OCall Dlg::RadioTimerDlg.Show
    m2z [xsi].pModal
    mov ebx, Dlg.dResult
    OCall Dlg::RadioTimerDlg.Done
    .if [xsi].dCloseWait != FALSE                       ;Its time was over in the meantime
      ExitMethod
    .endif
    .if ebx == TMR_START
      OCall xsi.TimerEnd                                ;The old one
      invoke TimerSet, addr [xsi].StopTimer
      invoke TimerLeft, addr [xsi].StopTimer
      .if eax <= STOP_WARN
        mov [xsi].StopTimer.dWarned, TRUE               ;The user knows it
      .endif
      OCall xsi.TimerTick
    .elseif ebx == TMR_CANCEL
      OCall xsi.TimerEnd
      OCall xsi.ShowNote, $OfsCStr("Timer canceled")
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TimerMore
; Purpose:    Extend the time. A fade-out ends.
; Arguments:  None.
; Return:     Nothing.

Method Application.TimerMore, uses xsi
  local cText[64]:CHR

  SetObject xsi
  .if [xsi].StopTimer.dKind != STOP_NONE
    invoke TimerExtend, addr [xsi].StopTimer, STOP_MORE
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%u minutes more"))
    invoke wsprintf, addr cText, pTrFormat, STOP_MORE
    OCall xsi.ShowNote, addr cText
    OCall xsi.TimerTick
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TimerTick
; Purpose:    Show the remaining time and do what is due.
; Arguments:  None.
; Return:     Nothing.

Method Application.TimerTick, uses xbx xdi xsi
  local cTimer[MAX_TIMER_CHARS]:CHR, cText[2*MAX_TIMER_CHARS]:CHR

  SetObject xsi
  .if [xsi].dCloseWait != FALSE
    OCall xsi.TimerClose
    ExitMethod
  .endif
  .if [xsi].StopTimer.dKind == STOP_NONE
    ExitMethod
  .endif
  invoke TimerLeft, addr [xsi].StopTimer
  mov ebx, eax
  .if ebx == 0
    OCall xsi.TimerDue
    ExitMethod
  .endif

  .if ebx <= STOP_WARN && [xsi].StopTimer.dWarned == FALSE
    mov [xsi].StopTimer.dWarned, TRUE
    invoke TimerFormat, addr [xsi].StopTimer, $OfsCStr("Stops in 1 minute. Menu Sound: %u minutes more"), \
                        $OfsCStr("Closes in 1 minute. Menu Sound: %u minutes more")
    invoke wsprintf, addr cText, pTrFormat, STOP_MORE
    OCall xsi.ShowNote, addr cText
    invoke SetTimer, [xsi].hWnd, TIMER_NOTE, WARN_NOTE_TIME, NULL
    mov [xsi].dWarnNote, TRUE
  .endif
  invoke TimerText, addr [xsi].StopTimer, addr cTimer
  .if [xsi].dWarnNote != FALSE                          ;The note needs the room
    m2z cTimer[0]
  .endif
  OCall [xsi].Display::RadioDisplay.SetTimer, addr cTimer

  ;Fade out, square of the remaining part: sounds even
  mov eax, 1000
  .if ebx < STOP_FADE
    imul eax, ebx, 1000
    xor edx, edx
    mov ecx, STOP_FADE
    div ecx
    mul eax
    xor edx, edx
    mov ecx, 1000
    div ecx
  .endif
  OCall [xsi].Output::RadioOutput.SetFade, eax

  mov edi, 1000
  .if ebx < STOP_FADE + 1500
    mov edi, 50
  .endif
  invoke SetTimer, [xsi].hWnd, TIMER_STOP, edi, NULL
  OCall xsi.IsActive
  OCall xsi.KeepAwake, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.IsActive
; Purpose:    Return if something plays or is about to play.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method Application.IsActive, uses xsi
  SetObject xsi
  xor eax, eax
  .if [xsi].Player.dState != RPS_STOPPED || [xsi].Finder.dActive != FALSE || \
      ([xsi].Cast.dSelected != FALSE && [xsi].Cast.Keep.cOwn[0] != 0)  ;Also if its connection was lost
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.KeepAwake
; Purpose:    Tell Windows not to sleep by itself. The monitor may turn off.
; Arguments:  Arg1: TRUE = on. Windows also ends it with the program.
; Return:     Nothing.

Method Application.KeepAwake, uses xsi, dOn:DWORD
  SetObject xsi
  mov eax, dOn
  .if eax != [xsi].dKeepAwake
    mov [xsi].dKeepAwake, eax
    .if eax != FALSE
      invoke SetThreadExecutionState, ES_CONTINUOUS or ES_SYSTEM_REQUIRED
    .else
      invoke SetThreadExecutionState, ES_CONTINUOUS
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TimerEnd
; Purpose:    End the timer without any other action.
; Arguments:  None.
; Return:     Nothing.

Method Application.TimerEnd, uses xsi
  SetObject xsi
  mov [xsi].StopTimer.dKind, STOP_NONE
  invoke KillTimer, [xsi].hWnd, TIMER_STOP
  .if [xsi].dWarnNote != FALSE
    OCall xsi.OnTimer, TIMER_NOTE, 0
  .endif
  OCall [xsi].Display::RadioDisplay.SetTimer, $OfsCStr("")
  OCall [xsi].Output::RadioOutput.SetFade, 1000
  OCall xsi.KeepAwake, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TimerDue
; Purpose:    The time is over: stop, then close Radio if the user wants it.
; Arguments:  None.
; Return:     Nothing.

Method Application.TimerDue, uses xsi
  SetObject xsi
  OCall xsi.IsActive
  .if eax != FALSE
    OCall xsi.PlayStop, $OfsCStr("Stopped by the timer")
  .elseif [xsi].StopTimer.dClose == FALSE
    OCall xsi.ShowNote, $OfsCStr("The timer has ended")
  .endif
  OCall xsi.TimerEnd                                    ;After the stop: the volume comes back
  .if [xsi].StopTimer.dClose != FALSE
    mov [xsi].dCloseWait, TRUE
    m2z [xsi].dCloseTries
    mov [xsi].dCloseTick, $32($invoke(GetTickCount))
    invoke SetTimer, [xsi].hWnd, TIMER_STOP, 100, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  TimerBoxes
; Purpose:    Callback procedure of EnumThreadWindows: answer the open message boxes with No or Cancel.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> Application.
; Return:     eax = TRUE.

TimerBoxes proc WIN_STD_CALL_CONV uses xbx xsi hWindow:HWND, pApp:POINTER
  local cClass[16]:CHR

  mov xsi, pApp
  assume xsi:ptr $Obj(Application)
  mov xbx, hWindow
  invoke GetClassName, xbx, addr cClass, lengthof(cClass)
  invoke StrComp, addr cClass, $OfsCStr("#32770")
  .if eax == 0
    mov xcx, [xsi].pModal
    .if xcx != NULL
      mov xcx, [xcx].$Obj(DialogModal).hWnd
    .endif
    .if xbx != xcx && xbx != [xsi].hWnd && xbx != [xsi].Equalizer.hWnd && \
        xbx != [xsi].OutputDlg.hWnd && xbx != [xsi].History.hWnd
      invoke IsWindowVisible, xbx
      .if eax != FALSE
        inc dBoxes
        invoke GetDlgItem, xbx, IDNO
        .if xax != 0
          invoke PostMessage, xbx, WM_COMMAND, IDNO, 0
        .else
          invoke PostMessage, xbx, WM_CLOSE, 0, 0
        .endif
      .endif
    .endif
  .endif
  assume xsi:NOTHING
  mov eax, TRUE
  ret
TimerBoxes endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.TimerClose
; Purpose:    Close Radio as soon as the TV has stopped and no question is open.
; Arguments:  None.
; Return:     Nothing.

Method Application.TimerClose, uses xbx xsi
  SetObject xsi
  .if [xsi].Cast.dSelected != FALSE && [xsi].Cast.pJob != NULL && [xsi].Cast.Keep.cOwn[0] != 0
    invoke GetTickCount
    sub eax, [xsi].dCloseTick
    .if eax < CLOSE_TIME                                ;After sleep the network may still be off
      ExitMethod
    .endif
  .endif
  invoke EndMenu
  m2z dBoxes
  mov ebx, $32($invoke(GetCurrentThreadId))
  invoke EnumThreadWindows, ebx, offset TimerBoxes, xsi
  inc [xsi].dCloseTries
  .if dBoxes == 0 || [xsi].dCloseTries > 50
    invoke KillTimer, [xsi].hWnd, TIMER_STOP
    m2z [xsi].dCloseWait
    invoke PostMessage, [xsi].hWnd, WM_CLOSE, 0, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.TimerLoad, TimerSave
; Purpose:    Read or write the last choice. A running timer is not saved.
; Arguments:  None.
; Return:     Nothing.

Method Application.TimerLoad, uses xsi
  SetObject xsi
  mov [xsi].StopTimer.dSetKind, $32($invoke(GetPrivateProfileInt, offset szSettings, $OfsCStr("TimerKind"), STOP_AFTER, addr [xsi].cIniFile))
  .if eax != STOP_AT
    mov [xsi].StopTimer.dSetKind, STOP_AFTER
  .endif
  mov [xsi].StopTimer.dSetMinutes, $32($invoke(GetPrivateProfileInt, offset szSettings, $OfsCStr("TimerMinutes"), 30, addr [xsi].cIniFile))
  .if eax == 0 || eax > STOP_MAX
    mov [xsi].StopTimer.dSetMinutes, 30
  .endif
  mov [xsi].StopTimer.dSetAt, $32($invoke(GetPrivateProfileInt, offset szSettings, $OfsCStr("TimerAt"), 23*60, addr [xsi].cIniFile))
  .if eax > 24*60 - 1
    mov [xsi].StopTimer.dSetAt, 23*60
  .endif
  invoke GetPrivateProfileInt, offset szSettings, $OfsCStr("TimerClose"), 0, addr [xsi].cIniFile
  .if eax != 0
    mov eax, TRUE
  .endif
  mov [xsi].StopTimer.dSetClose, eax
MethodEnd

Method Application.TimerSave, uses xsi
  SetObject xsi
  OCall xsi.WriteSetting, $OfsCStr("TimerKind"), [xsi].StopTimer.dSetKind
  OCall xsi.WriteSetting, $OfsCStr("TimerMinutes"), [xsi].StopTimer.dSetMinutes
  OCall xsi.WriteSetting, $OfsCStr("TimerAt"), [xsi].StopTimer.dSetAt
  OCall xsi.WriteSetting, $OfsCStr("TimerClose"), [xsi].StopTimer.dSetClose
MethodEnd
