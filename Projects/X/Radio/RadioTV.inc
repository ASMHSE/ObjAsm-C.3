; ==================================================================================================
; Title:      RadioTV.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio, application object: playback on a TV or speaker with Google Cast.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - While a device is selected, Player.dState has the state of the device. So the menus and
;               the Play button work as with the sound of the PC.
;             - RadioSongs reads the titles as soon as the TV plays steadily. SongsUpdate decides if they are
;               read. Radio shows them and keeps them in the list of the played songs.
;             - The TV does not show them. The player of the Chromecast shows the text that came with the
;               station. QUEUE_UPDATE was tried (December 2026): no error, but the screen stayed the same.
;               Only loading the station again changes it, with a gap of about 26 s.
; ==================================================================================================


SONG_STEADY       equ   4000                            ;ms: the TV must play so long before the titles are read
SONG_BLAME        equ   15000                           ;If the TV has a problem so soon after the second connection,
                                                        ;  the station may not like it
SONG_DELAY        equ   8000                            ;The TV has a buffer, so it plays later. The device does not
                                                        ;  tell how much, this is a usual value

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.CastDetails
; Purpose:    Return the style and the country of the current station.
; Arguments:  Arg1: -> Buffer for MAX_NAME_CHARS characters or NULL: "Style, middle dot, country".
;             Arg2: -> Buffer for 4 characters or NULL: country code, may be empty.
; Return:     Nothing.

Method Application.CastDetails, uses xbx xdi xsi, pText:PSTRING, pCode:PSTRING
  local cCountry[MAX_COUNTRY_CHARS]:CHR, cStyle[MAX_STYLE_CHARS]:CHR, cDot[4]:CHR

  SetObject xsi
  m2z cCountry[0]
  m2z cStyle[0]
  mov xbx, [xsi].pPreview
  .if xbx != NULL
    .if [xbx].FOUND_STATION.cCountry != 0
      invoke CountryName, addr [xbx].FOUND_STATION.cCountry, addr cCountry
    .endif
    invoke StrCCopy, addr cStyle, addr [xbx].FOUND_STATION.cStyle, MAX_STYLE_CHARS - 1
  .elseif [xsi].dUseList != FALSE && [xsi].dUseOther == FALSE && [xsi].sdLast != -1
    OCall xsi.GetStation, [xsi].sdLast
    .if xax != NULL
      mov xbx, xax
      invoke StrCopy, addr cCountry, addr [xbx].STATION.cCountry
      invoke StrCopy, addr cStyle, addr [xbx].STATION.cStyle
    .endif
  .endif
  .if pCode != NULL
    invoke CountryCode, addr cCountry, pCode
  .endif
  .if pText != NULL
    invoke AppTrCopy, pText, addr cStyle                ;The user reads them on the TV
    .if cStyle[0] != 0 && cCountry[0] != 0
      mov cDot[0], " "
      mov cDot[2], 0B7h                                 ;Middle dot
      mov cDot[4], " "
      m2z cDot[6]
      invoke StrCat, pText, addr cDot
    .endif
    invoke AppTrStr, addr cCountry
    invoke StrCat, pText, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CastStatus
; Purpose:    Show what the TV is doing.
; Arguments:  None.
; Return:     Nothing.

Method Application.CastStatus, uses xbx xsi
  local pName:PSTRING, cText[2*MAX_NAME_CHARS]:CHR

  SetObject xsi
  .if [xsi].Player.dState == RPS_STOPPED
    ExitMethod                                          ;The reason of the stop remains visible
  .endif
  mov eax, [xsi].Cast.dPlay
  .if [xsi].Cast.dRetry != FALSE
    lea xbx, $OfsCStr("Connecting to %s again...")
  .elseif eax == CP_STARTING
    lea xbx, $OfsCStr("Starting the player on %s...")
  .elseif eax == CP_LOADING
    lea xbx, $OfsCStr("Loading on %s...")
  .elseif eax == CP_BUFFERING
    lea xbx, $OfsCStr("Buffering on %s")
  .elseif eax == CP_PLAYING
    lea xbx, $OfsCStr("Playing on %s")
  .elseif eax == CP_PAUSED
    lea xbx, $OfsCStr("Paused on %s")
  .else
    lea xbx, $OfsCStr("Connecting to %s...")
  .endif
  mov pName, $OCall([xsi].Cast::RadioCast.GetName)
  mov pName, $invoke(AppTrName, pName)
  mov pTrFormat, $invoke(AppTrStr, xbx)
  invoke wsprintf, addr cText, pTrFormat, pName
  .if [xsi].dNewSaved == 1
    invoke StrCat, addr cText, $invoke(AppTrStr, $OfsCStr("   New address saved"))
  .elseif [xsi].dNewSaved == 2
    invoke StrCat, addr cText, $invoke(AppTrStr, $OfsCStr("   New address NOT saved"))
  .endif
  OCall [xsi].Display::RadioDisplay.SetStatus, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CastStopped
; Purpose:    Stop with a text that contains the name of the TV.
; Arguments:  Arg1: -> Format with %s.
; Return:     Nothing.

Method Application.CastStopped, uses xsi, pFormat:PSTRING
  local pName:PSTRING, cText[2*MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov pName, $OCall([xsi].Cast::RadioCast.GetName)
  mov pName, $invoke(AppTrName, pName)
  mov pTrFormat, $invoke(AppTrStr, pFormat)
  invoke wsprintf, addr cText, pTrFormat, pName
  OCall xsi.PlayStop, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GetVolume
; Purpose:    Return the volume of the PC or of the TV, whatever is selected.
; Arguments:  None.
; Return:     eax = 0..100, -1 = not known or fixed.

Method Application.GetVolume, uses xsi
  SetObject xsi
  .if [xsi].Cast.dSelected == FALSE
    mov eax, [xsi].Player.dVolume
  .else
    mov eax, [xsi].Cast.sdWanted
    .if eax == -1
      mov eax, [xsi].Cast.sdLevel
    .endif
    .if [xsi].Cast.dFixed != FALSE
      mov eax, -1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetVolume
; Purpose:    Set the volume of the PC or of the TV. The other one does not change.
; Arguments:  Arg1: Volume [0..100].
; Return:     Nothing.

Method Application.SetVolume, uses xsi, dVolume:DWORD
  SetObject xsi
  .if [xsi].Cast.dSelected == FALSE
    OCall [xsi].Player::RadioPlayer.SetVolume, dVolume
  .else
    OCall [xsi].Cast::RadioCast.SetLevel, dVolume
  .endif
  .if [xsi].dMute != FALSE                              ;Who changes the volume wants to hear it
    OCall xsi.SetMute, FALSE
  .endif
  OCall xsi.SetVolumeText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowVolume
; Purpose:    Show the volume of the PC or of the TV with the slider.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowVolume, uses xbx xdi xsi
  SetObject xsi
  mov xdi, $invoke(GetDlgItem, [xsi].hWnd, IDC_VOLUME)
  OCall xsi.GetVolume
  mov ebx, eax
  xor edx, edx
  .if eax != -1
    inc edx
  .endif
  invoke EnableWindow, xdi, edx
  .if ebx != -1
    invoke SendMessage, xdi, TBM_SETPOS, TRUE, xbx
  .endif
  OCall xsi.SetVolumeText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCastChecked
; Purpose:    Event procedure for WM_CAST_CHECKED: the format of the station is known.
; Arguments:  Arg1: Not used.
;             Arg2: -> CAST_CHECK.
; Return:     eax = Zero.

Method Application.OnCastChecked, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dShowLogo != FALSE
    mov xbx, lParam
    lea xbx, [xbx].CAST_CHECK.Play
    mov [xbx].CAST_PLAY.dDetails, TRUE
    OCall xsi.CastDetails, addr [xbx].CAST_PLAY.cSubtitle, NULL
    OCall [xsi].Logo::RadioLogo.GetLogo, addr [xsi].cPlayName, addr [xsi].cPlayURL, \
          addr [xbx].CAST_PLAY.cImage, addr [xbx].CAST_PLAY.dWidth, addr [xbx].CAST_PLAY.dHeight
  .endif
  OCall [xsi].Cast::RadioCast.Check, lParam
  .if [xsi].Player.dState == RPS_CONNECTING && eax != -1 && eax != BASS_OK
    .if eax == CAST_NOFORMAT
      OCall xsi.CastStopped, $OfsCStr("%s cannot play this station")
    .else                                               ;The station itself does not work: as on the PC
      OCall xsi.OnRadioFailed, [xsi].Player.dRequest, eax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCastFound
; Purpose:    Event procedure for WM_CAST_FOUND: the search has ended.
; Arguments:  Arg1: Not used.
;             Arg2: -> CAST_SEARCH.
; Return:     eax = Zero.

Method Application.OnCastFound, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Cast::RadioCast.OnFound, lParam
  OCall [xsi].OutputDlg::RadioOutputDlg.ShowStatus
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCastNews
; Purpose:    Event procedure for WM_CAST_NEWS: the TV has a new state.
; Arguments:  Arg1: Not used.
;             Arg2: -> CAST_NEWS.
; Return:     eax = Zero.

Method Application.OnCastNews, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local pName:PSTRING, cText[4*MAX_NAME_CHARS]:CHR, dRequest:DWORD, dWasKnown:DWORD, cStation[MAX_NAME_CHARS]:CHR
  local cState[2*MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov xbx, lParam
  m2m dWasKnown, [xsi].Cast.dKnown, eax
  OCall [xsi].Cast::RadioCast.OnNews, xbx
  .if eax == FALSE
    MemFree xbx
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.MuteNews                                    ;Muted with a phone or the remote control
  mov edi, [xbx].CAST_NEWS.dKind
  mov eax, [xbx].CAST_NEWS.dRequest
  .if edi != CN_LOST && edi != CN_RETRY && eax != [xsi].Cast.dRequest
    mov edi, CN_STATE                                   ;About an older station
  .endif
  .if [xsi].Player.dState == RPS_STOPPED
    .if edi == CN_LOST
      .if [xsi].dClosing == FALSE
        .if dWasKnown != FALSE
          OCall xsi.CastStopped, $OfsCStr("The connection to %s has ended")
        .else
          OCall xsi.CastStopped, $OfsCStr("%s does not answer. Is it on?")
        .endif
      .endif
    .endif
  .elseif edi == CN_STATE || edi == CN_RETRY
    .if [xsi].Cast.dPlay >= CP_BUFFERING
      .if [xsi].Player.dState == RPS_CONNECTING && [xsi].Cast.dPlay == CP_PLAYING
        mov [xsi].Player.dState, RPS_PLAYING
        .if [xsi].sdNewItem != -1
          OCall xsi.SaveAddress                         ;It plays: keep it
        .endif
      .endif
    .endif
    OCall xsi.CastStatus
  .elseif edi == CN_TAKEN
    mov pName, $OCall([xsi].Cast::RadioCast.GetName)
    mov pName, $invoke(AppTrName, pName)
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%s is used by %s now"))
    invoke wsprintf, addr cText, pTrFormat, \
                     pName, addr [xbx].CAST_NEWS.cApp
    OCall xsi.PlayStop, addr cText
  .elseif edi == CN_SHARED                              ;The name of the app would only be our own player
    OCall xsi.CastStopped, $OfsCStr("%s is in use")
  .elseif edi == CN_ENDED
    OCall xsi.CastStopped, $OfsCStr("Stopped on %s")
  .elseif edi == CN_NOPLAY
    OCall xsi.CastStopped, $OfsCStr("%s cannot play this station")
  .elseif edi == CN_NOLAUNCH
    OCall xsi.CastStopped, $OfsCStr("The player on %s does not start")
  .elseif edi == CN_LOST
    .if [xsi].Cast.Keep.cOwn[0] != 0                    ;No Stop here: it would connect again
      mov [xsi].Player.dState, RPS_STOPPED
      invoke StrCopy, addr cStation, addr [xsi].Cast.Keep.cOwn
      m2z [xsi].Cast.Keep.cOwn[0]
      OCall xsi.CastStopped, $OfsCStr("Connection to %s lost. It may still play")
      invoke StrCCopy, addr [xsi].Cast.Keep.cOwn, addr cStation, MAX_SESSION_CHARS - 1
    .else
      OCall xsi.CastStopped, $OfsCStr("%s does not answer. Is it on?")
    .endif
  .elseif edi == CN_BUSY && [xsi].dAsking == FALSE
    m2m dRequest, [xsi].Cast.dRequest, eax
    mov pName, $OCall([xsi].Cast::RadioCast.GetName)
    mov pName, $invoke(AppTrName, pName)
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%s is used by %s.", 13, 10, 13, 10, "Play the radio there anyway?"))
    invoke wsprintf, addr cText, pTrFormat, \
                     pName, addr [xbx].CAST_NEWS.cApp
    mov [xsi].dAsking, TRUE
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%s is in use"))
    invoke wsprintf, addr cState, pTrFormat, pName
    OCall [xsi].Display::RadioDisplay.SetStatus, addr cState
    invoke AppTrBox, [xsi].hWnd, addr cText, $OfsCStr("Radio"), MB_YESNO or MB_ICONQUESTION or MB_DEFBUTTON2
    mov edi, eax
    m2z [xsi].dAsking
    mov eax, dRequest
    .if eax == [xsi].Cast.dRequest && [xsi].Player.dState == RPS_CONNECTING && [xsi].dClosing == FALSE
      .if edi == IDYES
        OCall [xsi].Cast::RadioCast.PlayForce, addr [xbx].CAST_NEWS.cSession
      .else
        OCall xsi.CastStopped, $OfsCStr("Not started: %s is in use")
      .endif
    .endif
  .endif
  MemFree xbx
  .if [xsi].dClosing == FALSE
    OCall xsi.SongsUpdate
    OCall xsi.ShowVolume
    OCall [xsi].OutputDlg::RadioOutputDlg.ShowStatus
    OCall [xsi].OutputDlg::RadioOutputDlg.ShowVolume
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCastSelect
; Purpose:    Event procedure for WM_CAST_SELECT: play on a TV or on the PC. The station goes on there.
; Arguments:  Arg1: Index of the TV, -1 = PC.
;             Arg2: Not used.
; Return:     eax = Zero.

Method Application.OnCastSelect, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cName[MAX_NAME_CHARS]:CHR, cURL[MAX_URL_CHARS + 8]:CHR, cText[2*MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov ebx, [xsi].Player.dState                          ;ebx != RPS_STOPPED: continue
  mov edi, [xsi].sdNewItem
  invoke StrCopy, addr cName, addr [xsi].cPlayName
  invoke StrCopy, addr cURL, addr [xsi].cPlayURL
  OCall [xsi].Player::RadioPlayer.Stop
  mov eax, DWORD ptr wParam
  .if eax == -1
    OCall [xsi].Cast::RadioCast.Release
    m2z [xsi].Cast.dSelected
  .else
    OCall [xsi].Cast::RadioCast.Select, eax
  .endif
  OCall xsi.ShowVolume
  .if ebx != RPS_STOPPED && cURL[0] != 0
    OCall xsi.PlayStart, addr cName, addr cURL
    .if [xsi].Player.dState != RPS_STOPPED
      mov [xsi].sdNewItem, edi
    .endif
  .else
    OCall xsi.CastReady
  .endif
  OCall [xsi].Equalizer::RadioEqualizer.ShowStatus
  OCall [xsi].OutputDlg::RadioOutputDlg.ShowStatus
  OCall [xsi].OutputDlg::RadioOutputDlg.ShowVolume
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CastReady
; Purpose:    Show in the status line where Play will play.
; Arguments:  None.
; Return:     Nothing.

Method Application.CastReady, uses xsi
  local pName:PSTRING, cText[2*MAX_NAME_CHARS]:CHR

  SetObject xsi
  .if [xsi].Cast.dSelected != FALSE
    mov pName, $OCall([xsi].Cast::RadioCast.GetName)
    mov pName, $invoke(AppTrName, pName)
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Stopped. Play uses %s"))
    invoke wsprintf, addr cText, pTrFormat, pName
    OCall [xsi].Display::RadioDisplay.SetStatus, addr cText
  .else
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Stopped")
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSongNews
; Purpose:    Event procedure for WM_SONG_NEWS: a title of the station that the TV plays.
; Arguments:  Arg1: Not used.
;             Arg2: -> SONG_NEWS.
; Return:     eax = Zero.

Method Application.OnSongNews, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  mov eax, [xbx].SONG_NEWS.dRequest
  .if eax == [xsi].Songs.dRequest && [xsi].Songs.pJob != NULL
    .if [xbx].SONG_NEWS.dKind == SN_TITLE
      invoke StrCopy, addr [xsi].cSongNext, addr [xbx].SONG_NEWS.cText
      invoke StrCopy, addr [xsi].cSongStation, addr [xbx].SONG_NEWS.cStation
      .if [xsi].dSongFirst != FALSE                     ;It is playing already
        m2z [xsi].dSongFirst
        OCall xsi.SongShow, addr [xsi].cSongNext
      .elseif [xsi].dSongDelay == FALSE                 ;Otherwise the timer takes the newest one
        mov [xsi].dSongDelay, TRUE
        invoke SetTimer, [xsi].hWnd, TIMER_SONG, SONG_DELAY, NULL
      .endif
    .else
      .if [xbx].SONG_NEWS.dKind == SN_NONE
        OCall [xsi].Songs::RadioSongs.Refuse, addr [xsi].Cast.PlayData.cURL
        OCall xsi.SongsEnd, TRUE
      .else                                             ;The worker tries it again
        m2z [xsi].dSongDelay
        mov [xsi].dSongFirst, TRUE
        OCall xsi.SongShow, $OfsCStr("")
      .endif
    .endif
  .endif
  MemFree xbx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SongShow
; Purpose:    Show a title in Radio and add it to the played songs.
; Arguments:  Arg1: -> Title as sent by the station, empty = none.
; Return:     Nothing.

Method Application.SongShow, uses xsi, pText:PSTRING
  local cPerformer[MAX_TITLE_CHARS]:CHR, cName[MAX_TITLE_CHARS]:CHR

  SetObject xsi
  invoke TitleSplit, pText, addr cPerformer, addr cName
  OCall xsi.SetSong, addr cPerformer, addr cName
  .if cName[0] != 0
    invoke TitleIsSong, addr cPerformer, addr cName, addr [xsi].cSongStation
    .if eax != FALSE
      OCall [xsi].History::RadioHistory.Append, addr cPerformer, addr cName, addr [xsi].Display.cStation
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SongsEnd
; Purpose:    Do not read titles any more.
; Arguments:  Arg1: TRUE = the station plays on: remove the song from Radio.
; Return:     Nothing.

Method Application.SongsEnd, uses xbx xsi, dRestore:DWORD
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, TIMER_SONG
  invoke KillTimer, [xsi].hWnd, TIMER_SONGS
  m2z [xsi].dSongDelay
  m2z [xsi].dSongWait
  mov xbx, [xsi].Songs.pJob
  OCall [xsi].Songs::RadioSongs.Stop
  .if xbx != NULL && dRestore != FALSE
    OCall xsi.SetSong, $OfsCStr(""), $OfsCStr("")
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SongsUpdate
; Purpose:    Begin or end to read the titles, depending on the state of the TV and on the setting.
; Arguments:  None.
; Return:     Nothing.

Method Application.SongsUpdate, uses xbx xsi
  SetObject xsi
  xor ebx, ebx                                          ;ebx = TRUE: titles are wanted
  mov eax, [xsi].Cast.PlayData.dRequest
  .if [xsi].Cast.dSelected != FALSE && [xsi].dShowLogo != FALSE && [xsi].dAsleep == FALSE && \
      [xsi].dClosing == FALSE && [xsi].Player.dState == RPS_PLAYING && eax == [xsi].Cast.dRequest && \
      [xsi].Cast.PlayData.dDetails != FALSE && [xsi].Cast.dPlay != CP_PAUSED && [xsi].Cast.dPlay != CP_NONE
    invoke StrComp, addr [xsi].Cast.PlayData.cType, offset szCaHls  ;HLS: no titles between the sound
    .if eax != 0
      inc ebx
    .endif
  .endif
  .if ebx == FALSE
    .if [xsi].Songs.pJob != NULL || [xsi].dSongWait != FALSE
      OCall xsi.SongsEnd, TRUE
    .endif
  .elseif [xsi].Songs.pJob != NULL
    .if [xsi].Cast.dPlay != CP_PLAYING && [xsi].Cast.dRetry == FALSE
      invoke GetTickCount
      sub eax, [xsi].Songs.dStartTick
      .if eax < SONG_BLAME
        OCall [xsi].Songs::RadioSongs.Refuse, addr [xsi].Cast.PlayData.cURL
        OCall xsi.SongsEnd, TRUE
      .endif
    .endif
  .elseif [xsi].Cast.dPlay != CP_PLAYING
    .if [xsi].dSongWait != FALSE
      OCall xsi.SongsEnd, FALSE
    .endif
  .elseif [xsi].dSongWait == FALSE
    OCall [xsi].Songs::RadioSongs.IsRefused, addr [xsi].Cast.PlayData.cURL
    .if eax == FALSE
      mov [xsi].dSongWait, TRUE
      invoke SetTimer, [xsi].hWnd, TIMER_SONGS, SONG_STEADY, NULL
    .endif
  .endif
MethodEnd
