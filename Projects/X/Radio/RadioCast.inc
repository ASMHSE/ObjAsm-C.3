; ==================================================================================================
; Title:      RadioCast.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm object to play a station on a TV or speaker with Google Cast.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The device fetches the station from the internet by itself. Radio only tells it what to
;               play, so there is no sound on the PC, no spectrum and no equalizer.
;             - All methods are called by the GUI thread and do not wait, except Done and Finish.
;               The work is done by threads, see RadioCastNet.inc. They post WM_CAST_xxx.
;             - Only the session started by Radio is ended. The device gets the volume and the mute state
;               back that it had before Radio used it. If another app takes over the device, this is
;               done once and right then, but not if somebody else has changed the volume.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     RadioCast
; Purpose:    Google Cast devices. Usage: Init, LoadConfig, Search, Select, Play, Stop, Release, Done.

Object RadioCast,, Primer
  StaticMethod      AddAddress,     PSTRING                     ;-> "a.b.c.d"
  StaticMethod      Check,          POINTER                     ;-> CAST_CHECK, result of the test
  StaticMethod      Connect
  RedefineMethod    Done
  StaticMethod      Find,           PSTRING                     ;-> ID
  StaticMethod      GetName
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, notification window
  StaticMethod      LoadConfig,     PSTRING                     ;-> INI file
  StaticMethod      OnFound,        PCAST_SEARCH
  StaticMethod      OnNews,         PCAST_NEWS
  StaticMethod      Play,           PSTRING, PSTRING            ;-> Name, -> URL
  StaticMethod      PlayForce,      PSTRING                     ;-> Session that may be ended
  StaticMethod      Release
  StaticMethod      SaveConfig,     PSTRING                     ;-> INI file
  StaticMethod      Search
  StaticMethod      Select,         DWORD                       ;Index
  StaticMethod      SendPlay
  StaticMethod      SetLevel,       DWORD                       ;0..100
  StaticMethod      SetMute,        DWORD                       ;TRUE = silent
  StaticMethod      Finish,       DWORD                       ;Longest time in ms
  StaticMethod      Stop
  StaticMethod      Wake

  DefineVariable    hNotify,        HWND,       0
  DefineVariable    dSelected,      DWORD,      FALSE           ;TRUE = play on the device, not on the PC
  DefineVariable    dIndex,         DWORD,      0               ;Selected device, if dSelected
  DefineVariable    dCount,         DWORD,      0
  DefineVariable    Items,          CAST_DEVICE, CAST_MAX_DEVICES dup({})
  DefineVariable    dSearching,     DWORD,      FALSE
  DefineVariable    dSearched,      DWORD,      FALSE           ;TRUE = there was a search
  DefineVariable    pJob,           POINTER,    NULL            ;-> CAST_JOB of the connection
  DefineVariable    hThread,        HANDLE,     0               ;Its thread
  DefineVariable    hOld,           HANDLE,     0               ;Thread that is ending
  DefineVariable    dSession,       DWORD,      0               ;Number of the connection
  DefineVariable    dRequest,       DWORD,      0               ;Number of the last Play or Stop
  DefineVariable    dPlay,          DWORD,      CP_NONE         ;State reported by the device
  DefineVariable    dRetry,         DWORD,      FALSE           ;TRUE = trying to connect again
  DefineVariable    dKnown,         DWORD,      FALSE           ;TRUE = connected
  DefineVariable    sdLevel,        SDWORD,     -1              ;Volume of the device, -1 = not known
  DefineVariable    sdWanted,       SDWORD,     -1              ;Volume set by the user, -1 = reached
  DefineVariable    dLevelNo,       DWORD,      0               ;Number of the last SetLevel
  DefineVariable    dFine,          DWORD,      FALSE           ;TRUE = SetLevel is called for a step of 1 %
  DefineVariable    dKeepWant,      DWORD,      FALSE           ;TRUE = keep sdWanted if the device rounds it
  DefineVariable    sdKeepAt,       SDWORD,     -1              ;  to this level
  DefineVariable    dMute,          DWORD,      FALSE           ;Of Radio, also if no device is selected
  DefineVariable    dMuteNo,        DWORD,      0               ;Number of the last SetMute
  DefineVariable    dFixed,         DWORD,      FALSE
  DefineVariable    Keep,           CAST_KEEP,  {}
  DefineVariable    PlayData,       CAST_PLAY,  {}              ;What is or will be played
ObjectEnd


CStr szCaSection,   "Cast"
CStr szCaManual,    "address:"                          ;ID of a device typed by the user

.code
; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.AddAddress
; Purpose:    Add a device that the search does not find.
; Arguments:  Arg1: -> IPv4 address of the local network.
; Return:     eax = Index, -1 = not valid or no room.

Method RadioCast.AddAddress, uses xbx xdi xsi, pText:PSTRING
  local cText[32]:CHR, cID[MAX_CAST_ID]:CHR

  SetObject xsi
  invoke StrCCopy, addr cText, pText, 31
  invoke StrLRTrim, addr cText, addr cText
  mov ebx, $32($invoke(CaParseAddr, addr cText))
  invoke CaIsLocal, ebx
  .if eax == FALSE
    dec eax
    ExitMethod
  .endif
  ;Already known?
  xor edi, edi
  lea xcx, [xsi].Items
  .while edi < [xsi].dCount
    .if [xcx].CAST_DEVICE.dAddr == ebx
      mov eax, edi
      ExitMethod
    .endif
    add xcx, sizeof(CAST_DEVICE)
    inc edi
  .endw
  invoke StrCopy, addr cID, offset szCaManual
  invoke StrCat, addr cID, addr cText
  OCall xsi.Find, addr cID
  mov edi, eax
  .if eax != -1
    imul eax, eax, sizeof(CAST_DEVICE)
    lea xcx, [xsi].Items[xax]
    mov [xcx].CAST_DEVICE.dAddr, ebx
    mov [xcx].CAST_DEVICE.dPort, CAST_PORT
    mov [xcx].CAST_DEVICE.dFound, TRUE
    lea xbx, [xcx].CAST_DEVICE.cName
    invoke wsprintf, xbx, $OfsCStr("TV at %s"), addr cText
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Check
; Purpose:    Process the result of the test of a station.
; Arguments:  Arg1: -> CAST_CHECK. It is released.
; Return:     eax = -1: stale, BASS_OK: the device gets the order, otherwise the reason of the failure.

Method RadioCast.Check, uses xbx xdi xsi, pCheck:POINTER
  SetObject xsi
  mov xdi, pCheck
  mov ebx, [xdi].CAST_CHECK.dError
  mov eax, [xdi].CAST_CHECK.Play.dRequest
  .if eax != [xsi].dRequest || [xsi].dSelected == FALSE
    mov ebx, -1
  .elseif ebx == BASS_OK
    invoke MemClone, addr [xsi].PlayData, addr [xdi].CAST_CHECK.Play, sizeof(CAST_PLAY)
    OCall xsi.SendPlay
  .endif
  MemFree pCheck
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Connect
; Purpose:    Connect to the selected device. This does not disturb what it is showing.
; Arguments:  None.
; Return:     eax = TRUE if there is a connection or an attempt.

Method RadioCast.Connect, uses xbx xdi xsi
  SetObject xsi
  .if [xsi].pJob != NULL
    mov eax, TRUE
    ExitMethod
  .endif
  mov [xsi].sdLevel, -1
  mov [xsi].sdWanted, -1
  m2z [xsi].dFixed
  m2z [xsi].dKnown
  m2z [xsi].dRetry
  mov [xsi].dPlay, CP_NONE
  MemAlloc sizeof(CAST_JOB), MEM_INIT_ZERO
  mov xbx, xax
  .if xbx == NULL
    ExitMethod
  .endif
  assume xbx:ptr CAST_JOB
  invoke InitializeCriticalSection, addr [xbx].Lock_
  mov [xbx].hWake, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
  mov [xbx].hSockEvent, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
  mov [xbx].dRefs, 2
  mov [xbx].sdLevelCmd, -1
  mov [xbx].sdMuteCmd, -1
  m2m [xbx].dMuteWant, [xsi].dMute, eax
  m2m [xbx].dMuteNo, [xsi].dMuteNo, eax
  m2m [xbx].dLevelNo, [xsi].dLevelNo, eax
  mov [xbx].sdTarget, -1
  mov [xbx].sdMine, -1
  inc [xsi].dSession
  m2m [xbx].dSession, [xsi].dSession, eax
  m2m [xbx].hNotify, [xsi].hNotify, xax
  mov eax, [xsi].dIndex
  imul eax, eax, sizeof(CAST_DEVICE)
  lea xdi, [xsi].Items[xax]
  invoke MemClone, addr [xbx].Device, xdi, sizeof(CAST_DEVICE)
  invoke MemClone, addr [xbx].Keep, addr [xsi].Keep, sizeof(CAST_KEEP)
  m2m [xbx].hPrev, [xsi].hOld, xax                      ;The thread closes it
  m2z [xsi].hOld
  mov [xsi].pJob, xbx
  invoke CreateThread, NULL, 0, offset CaThread, xbx, 0, NULL
  mov [xsi].hThread, xax
  .if xax == 0
    m2z [xsi].pJob
    m2m [xsi].hOld, [xbx].hPrev, xax
    mov [xbx].dRefs, 1
    invoke CaRelease, xbx
    xor eax, eax
  .else
    mov eax, TRUE
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Done
; Purpose:    Finalize the object. Wait until the device has been released.
; Arguments:  None.
; Return:     Nothing.

Method RadioCast.Done, uses xsi
  SetObject xsi
  OCall xsi.Finish, 9000
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Find
; Purpose:    Return the entry of a device. It is added if there is none.
; Arguments:  Arg1: -> ID.
; Return:     eax = Index, -1 = no room.

Method RadioCast.Find, uses xbx xdi xsi, pID:PSTRING
  SetObject xsi
  xor ebx, ebx
  lea xdi, [xsi].Items
  .while ebx < [xsi].dCount
    invoke StrComp, addr [xdi].CAST_DEVICE.cID, pID
    .if eax == 0
      mov eax, ebx
      ExitMethod
    .endif
    add xdi, sizeof(CAST_DEVICE)
    inc ebx
  .endw
  mov eax, -1
  .if ebx < CAST_MAX_DEVICES
    invoke MemZero, xdi, sizeof(CAST_DEVICE)
    invoke StrCCopy, addr [xdi].CAST_DEVICE.cID, pID, MAX_CAST_ID - 1
    mov [xdi].CAST_DEVICE.dPort, CAST_PORT
    inc [xsi].dCount
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.GetName
; Purpose:    Return the name of the selected device.
; Arguments:  None.
; Return:     xax -> Name.

Method RadioCast.GetName, uses xsi
  SetObject xsi
  mov eax, [xsi].dIndex
  imul eax, eax, sizeof(CAST_DEVICE)
  lea xax, [xsi].Items[xax].cName
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window that receives WM_CAST_xxx.
; Return:     Nothing.

Method RadioCast.Init, uses xsi, pOwner:POINTER, hNotifyWnd:HWND
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].hNotify, hNotifyWnd, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioCast.LoadConfig, RadioCast.SaveConfig
; Purpose:    Read or write the last device: Device=0|ID|name, 1 = it is selected. Its address is not
;             saved: the search finds it.
; Arguments:  Arg1: -> INI file name.
; Return:     Nothing.

Method RadioCast.LoadConfig, uses xbx xdi xsi, pFile:PSTRING
  local cText[MAX_CAST_ID + MAX_CAST_NAME + 8]:CHR

  SetObject xsi
  invoke GetPrivateProfileString, offset szCaSection, $OfsCStr("Device"), $OfsCStr(""), addr cText, \
                                  lengthof(cText), pFile
  .if (cText[0] == "0" || cText[0] == "1") && cText[sizeof(CHR)] == "|"
    lea xbx, cText[2*sizeof(CHR)]
    invoke StrLScan, xbx, "|"
    .if xax != NULL && xax != xbx
      m2z CHR ptr [xax]
      lea xdi, [xax + sizeof(CHR)]                      ;xdi -> name
      invoke StrLength, xbx
      .if eax < MAX_CAST_ID && CHR ptr [xdi] != 0
        OCall xsi.Find, xbx
        mov [xsi].dIndex, eax
        imul eax, eax, sizeof(CAST_DEVICE)
        invoke StrCCopy, addr [xsi].Items[xax].cName, xdi, MAX_CAST_NAME - 1
        .if cText[0] == "1"
          mov [xsi].dSelected, TRUE
        .endif
        invoke StrLength, offset szCaManual
        mov edi, eax
        invoke StrCComp, xbx, offset szCaManual, edi
        .if eax == 0
          lea xcx, [xbx + xdi*sizeof(CHR)]
          invoke CaParseAddr, xcx
          mov ecx, [xsi].dIndex
          imul ecx, ecx, sizeof(CAST_DEVICE)
          mov [xsi].Items[xcx].dAddr, eax
        .endif
      .endif
    .endif
  .endif
MethodEnd

Method RadioCast.SaveConfig, uses xbx xsi, pFile:PSTRING
  local cText[MAX_CAST_ID + MAX_CAST_NAME + 8]:CHR

  SetObject xsi
  .if [xsi].dCount != 0
    mov eax, [xsi].dIndex
    imul eax, eax, sizeof(CAST_DEVICE)
    lea xbx, [xsi].Items[xax]
    invoke wsprintf, addr cText, $OfsCStr("%u|%s|%s"), [xsi].dSelected, addr [xbx].CAST_DEVICE.cID, \
                     addr [xbx].CAST_DEVICE.cName
    invoke WritePrivateProfileString, offset szCaSection, $OfsCStr("Device"), addr cText, pFile
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.OnFound
; Purpose:    Process WM_CAST_FOUND: the search has ended.
; Arguments:  Arg1: -> CAST_SEARCH. It is released.
; Return:     Nothing.

Method RadioCast.OnFound, uses xbx xdi xsi, pResult:PCAST_SEARCH
  local dLeft:DWORD

  SetObject xsi
  m2z [xsi].dSearching
  mov [xsi].dSearched, TRUE
  mov ebx, [xsi].dCount
  lea xdi, [xsi].Items
  .while ebx != 0
    m2z [xdi].CAST_DEVICE.dFound
    add xdi, sizeof(CAST_DEVICE)
    dec ebx
  .endw
  mov xdi, pResult
  m2m dLeft, [xdi].CAST_SEARCH.dCount, eax
  add xdi, offset CAST_SEARCH.Items
  .while dLeft != 0
    OCall xsi.Find, addr [xdi].CAST_DEVICE.cID
    .if eax != -1
      imul eax, eax, sizeof(CAST_DEVICE)
      invoke MemClone, addr [xsi].Items[xax], xdi, sizeof(CAST_DEVICE)
    .endif
    add xdi, sizeof(CAST_DEVICE)
    dec dLeft
  .endw
  MemFree pResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.OnNews
; Purpose:    Process WM_CAST_NEWS: keep the state of the device.
; Arguments:  Arg1: -> CAST_NEWS. The caller releases it.
; Return:     eax = FALSE if it comes from an older connection.

Method RadioCast.OnNews, uses xbx xsi, pNews:PCAST_NEWS
  SetObject xsi
  mov xbx, pNews
  mov eax, [xbx].CAST_NEWS.dSession
  .if eax != [xsi].dSession || [xsi].pJob == NULL
    xor eax, eax
    ExitMethod
  .endif
  invoke MemClone, addr [xsi].Keep, addr [xbx].CAST_NEWS.Keep, sizeof(CAST_KEEP)
  m2z [xsi].dRetry
  .if [xbx].CAST_NEWS.dKind == CN_RETRY
    mov [xsi].dRetry, TRUE
  .endif
  m2m [xsi].sdLevel, [xbx].CAST_NEWS.sdLevel, eax
  mov eax, [xbx].CAST_NEWS.dMuteNo
  .if eax == [xsi].dMuteNo                              ;Otherwise the last SetMute is on its way
    m2m [xsi].dMute, [xbx].CAST_NEWS.dMuted, eax
  .endif
  m2m [xsi].dFixed, [xbx].CAST_NEWS.dFixed, eax
  m2z [xsi].dKnown
  .if [xsi].sdLevel != -1
    mov [xsi].dKnown, TRUE
  .endif
  mov eax, [xbx].CAST_NEWS.dLevelNo
  .if eax == [xsi].dLevelNo && [xbx].CAST_NEWS.dLevelBusy == FALSE  ;Otherwise the last SetLevel is on its way
    ;Some devices round to steps of 5 %. The next step of 1 % must start at the wanted volume, otherwise
    ;  the volume would never change. Any other change of the level comes from somebody else
    xor edx, edx                                        ;edx = TRUE: keep it
    mov eax, [xsi].sdLevel
    .if [xsi].dKeepWant != FALSE && [xsi].sdWanted != -1 && eax != -1 && \
        ([xsi].sdKeepAt == -1 || eax == [xsi].sdKeepAt)
      mov ecx, eax
      sub ecx, [xsi].sdWanted
      .if ecx != 0 && SDWORD ptr ecx > -5 && SDWORD ptr ecx < 5
        mov [xsi].sdKeepAt, eax
        inc edx
      .endif
    .endif
    .if edx == FALSE
      mov [xsi].sdWanted, -1
    .endif
  .endif
  mov eax, [xbx].CAST_NEWS.dRequest
  .if eax == [xsi].PlayData.dRequest
    m2m [xsi].dPlay, [xbx].CAST_NEWS.dPlay, ecx
  .endif
  mov eax, [xsi].dIndex
  imul eax, eax, sizeof(CAST_DEVICE)
  .if [xbx].CAST_NEWS.dAddr != 0
    m2m [xsi].Items[xax].dAddr, [xbx].CAST_NEWS.dAddr, ecx
    m2m [xsi].Items[xax].dPort, [xbx].CAST_NEWS.dPort, ecx
  .endif
  .if [xbx].CAST_NEWS.dKind == CN_LOST                  ;The thread has ended
    mov [xsi].dPlay, CP_NONE
    invoke CloseHandle, [xsi].hThread
    m2z [xsi].hThread
    invoke CaRelease, [xsi].pJob
    m2z [xsi].pJob
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Play
; Purpose:    Play a station on the selected device. First its format is found out.
; Arguments:  Arg1: -> Name of the station.
;             Arg2: -> URL.
; Return:     eax = TRUE or FALSE.

Method RadioCast.Play, uses xbx xsi, pName:PSTRING, pURL:PSTRING
  SetObject xsi
  inc [xsi].dRequest
  mov [xsi].dPlay, CP_NONE
  OCall xsi.Connect
  .if eax == FALSE
    ExitMethod
  .endif
  MemAlloc sizeof(CAST_CHECK), MEM_INIT_ZERO
  mov xbx, xax
  .if xbx == NULL
    ExitMethod
  .endif
  m2m [xbx].CAST_CHECK.hNotify, [xsi].hNotify, xax
  m2m [xbx].CAST_CHECK.Play.dRequest, [xsi].dRequest, eax
  invoke StrCCopy, addr [xbx].CAST_CHECK.Play.cURL, pURL, MAX_URL_CHARS - 1
  invoke StrCCopy, addr [xbx].CAST_CHECK.Play.cTitle, pName, MAX_NAME_CHARS - 1
  invoke CreateThread, NULL, 0, offset CaCheckThread, xbx, 0, NULL
  .if xax == 0
    MemFree xbx
    xor eax, eax
  .else
    invoke CloseHandle, xax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.PlayForce
; Purpose:    Play although an other app uses the device. The user has agreed.
; Arguments:  Arg1: -> Session of this app. If an other one is running now, the user is asked again.
; Return:     Nothing.

Method RadioCast.PlayForce, uses xsi, pSession:PSTRING
  SetObject xsi
  invoke StrCCopy, addr [xsi].PlayData.cForce, pSession, MAX_SESSION_CHARS - 1
  OCall xsi.SendPlay
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Release
; Purpose:    End the connection: the thread stops the own session, restores the volume and ends.
; Arguments:  None.
; Return:     Nothing.

Method RadioCast.Release, uses xbx xsi
  SetObject xsi
  inc [xsi].dRequest
  .if [xsi].pJob == NULL && ([xsi].Keep.cOwn[0] != 0 || [xsi].Keep.dUsed != FALSE || [xsi].Keep.dMuteSet != FALSE)
                                                        ;The connection was lost: stop and restore the device
    OCall xsi.Connect
  .endif
  mov xbx, [xsi].pJob
  .if xbx != NULL
    invoke EnterCriticalSection, addr [xbx].CAST_JOB.Lock_
    mov [xbx].CAST_JOB.dQuit, TRUE
    invoke LeaveCriticalSection, addr [xbx].CAST_JOB.Lock_
    invoke SetEvent, [xbx].CAST_JOB.hWake
    invoke CaRelease, xbx
    m2z [xsi].pJob
    m2m [xsi].hOld, [xsi].hThread, xax                  ;It waits for an older one, see Connect
    m2z [xsi].hThread
  .endif
  m2z [xsi].Keep.cOwn[0]
  m2z [xsi].Keep.dUsed
  m2z [xsi].Keep.cLevel[0]
  m2z [xsi].Keep.dMuteSet
  mov [xsi].dPlay, CP_NONE
  mov [xsi].sdLevel, -1
  mov [xsi].sdWanted, -1
  m2z [xsi].dFixed
  m2z [xsi].dKnown
  m2z [xsi].dRetry
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Search
; Purpose:    Look for devices in the background. WM_CAST_FOUND follows.
; Arguments:  None.
; Return:     Nothing.

Method RadioCast.Search, uses xbx xsi
  SetObject xsi
  .if [xsi].dSearching == FALSE
    MemAlloc sizeof(CAST_SEARCH), MEM_INIT_ZERO
    mov xbx, xax
    .if xbx != NULL
      m2m [xbx].CAST_SEARCH.hNotify, [xsi].hNotify, xax
      mov [xsi].dSearching, TRUE
      invoke CreateThread, NULL, 0, offset CaSearchThread, xbx, 0, NULL
      .if xax == 0
        m2z [xsi].dSearching
        MemFree xbx
      .else
        invoke CloseHandle, xax
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Select
; Purpose:    Select a device for the playback and connect to it.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method RadioCast.Select, uses xsi, dItem:DWORD
  SetObject xsi
  OCall xsi.Release
  m2m [xsi].dIndex, dItem, eax
  mov [xsi].dSelected, TRUE
  OCall xsi.Connect
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.SendPlay
; Purpose:    Give PlayData to the thread.
; Arguments:  None.
; Return:     Nothing.

Method RadioCast.SendPlay, uses xbx xsi
  SetObject xsi
  OCall xsi.Connect
  mov xbx, [xsi].pJob
  .if xbx != NULL
    invoke EnterCriticalSection, addr [xbx].CAST_JOB.Lock_
    invoke MemClone, addr [xbx].CAST_JOB.PlayCmd, addr [xsi].PlayData, sizeof(CAST_PLAY)
    mov [xbx].CAST_JOB.dPlayCmd, TRUE
    m2z [xbx].CAST_JOB.dStopCmd
    invoke LeaveCriticalSection, addr [xbx].CAST_JOB.Lock_
    invoke SetEvent, [xbx].CAST_JOB.hWake
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.SetLevel
; Purpose:    Set the volume of the device. The thread follows in steps of up to 5 %.
; Arguments:  Arg1: Volume [0..100].
; Return:     Nothing.

Method RadioCast.SetLevel, uses xbx xsi, dLevel:DWORD
  SetObject xsi
  mov xbx, [xsi].pJob
  .if xbx != NULL && [xsi].dKnown != FALSE && [xsi].dFixed == FALSE && dLevel <= 100
    m2m [xsi].sdWanted, dLevel, eax
    m2m [xsi].dKeepWant, [xsi].dFine, eax
    mov [xsi].sdKeepAt, -1
    inc [xsi].dLevelNo
    invoke EnterCriticalSection, addr [xbx].CAST_JOB.Lock_
    m2m [xbx].CAST_JOB.sdLevelCmd, dLevel, eax
    m2m [xbx].CAST_JOB.dLevelCmdNo, [xsi].dLevelNo, eax
    invoke LeaveCriticalSection, addr [xbx].CAST_JOB.Lock_
    invoke SetEvent, [xbx].CAST_JOB.hWake
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.SetMute
; Purpose:    Mute the device while Radio plays on it, or not. Its volume does not change.
; Arguments:  Arg1: TRUE = silent.
; Return:     Nothing.

Method RadioCast.SetMute, uses xbx xsi, dOn:DWORD
  SetObject xsi
  m2m [xsi].dMute, dOn, eax
  inc [xsi].dMuteNo
  mov xbx, [xsi].pJob
  .if xbx != NULL
    invoke EnterCriticalSection, addr [xbx].CAST_JOB.Lock_
    m2m [xbx].CAST_JOB.sdMuteCmd, [xsi].dMute, eax
    m2m [xbx].CAST_JOB.dMuteCmdNo, [xsi].dMuteNo, eax
    invoke LeaveCriticalSection, addr [xbx].CAST_JOB.Lock_
    invoke SetEvent, [xbx].CAST_JOB.hWake
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Finish
; Purpose:    Release the device and wait for the end of the thread.
; Arguments:  Arg1: Longest time in ms.
; Return:     Nothing.

Method RadioCast.Finish, uses xsi, dTime:DWORD
  SetObject xsi
  OCall xsi.Release
  .if [xsi].hOld != 0
    invoke WaitForSingleObject, [xsi].hOld, dTime
    invoke CloseHandle, [xsi].hOld
    m2z [xsi].hOld
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Stop
; Purpose:    Stop the playback on the device. The connection remains.
; Arguments:  None.
; Return:     Nothing.

Method RadioCast.Stop, uses xbx xsi
  SetObject xsi
  inc [xsi].dRequest
  mov [xsi].dPlay, CP_NONE
  .if [xsi].pJob == NULL && [xsi].Keep.cOwn[0] != 0
    OCall xsi.Connect
  .endif
  mov xbx, [xsi].pJob
  .if xbx != NULL
    invoke EnterCriticalSection, addr [xbx].CAST_JOB.Lock_
    mov [xbx].CAST_JOB.dStopCmd, TRUE
    m2z [xbx].CAST_JOB.dPlayCmd
    invoke LeaveCriticalSection, addr [xbx].CAST_JOB.Lock_
    invoke SetEvent, [xbx].CAST_JOB.hWake
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioCast.Wake
; Purpose:    The PC was asleep: the thread tries to connect for up to CAST_WAKE_TIME.
; Arguments:  None.
; Return:     Nothing.

Method RadioCast.Wake, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pJob
  .if xbx != NULL
    invoke GetTickCount
    mov [xbx].CAST_JOB.dWakeTick, eax
    mov [xbx].CAST_JOB.dAwake, TRUE                     ;After the tick
    invoke SetEvent, [xbx].CAST_JOB.hWake
  .endif
MethodEnd
