; ==================================================================================================
; Title:      RadioHistory.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm dialog of Radio with the songs that were played, and their file.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Radio_Songs.txt is beside Radio.ini: UTF-16 text, one line per song, the newest one
;               is the last. Fields: time, artist, song, station, separated by tabs.
;             - Lines that are not right are ignored. If there are any, the file is copied to
;               Radio_Songs.bak before it is written again.
;             - The file is written after each song: first to Radio_Songs.tmp, which then replaces it.
; ==================================================================================================


HIST_MAX          equ   500                             ;Songs kept
HIST_TIME_CHARS   equ   20
HIST_MAX_FILE     equ   4*1024*1024                     ;BYTEs

HIST_ITEM struct
  cTime           CHR   HIST_TIME_CHARS dup(?)          ;yyyy-mm-dd hh:mm
  cArtist         CHR   MAX_TITLE_CHARS dup(?)
  cSong           CHR   MAX_TITLE_CHARS dup(?)
  cStation        CHR   MAX_NAME_CHARS dup(?)
HIST_ITEM ends
PHIST_ITEM typedef ptr HIST_ITEM


; --------------------------------------------------------------------------------------------------
; Object:     RadioHistory
; Purpose:    Modeless dialog "Recently played". Usage: Init, LoadFile, Append, Open, Done.

Object RadioHistory,, DialogModeless
  StaticMethod      Append,         PSTRING, PSTRING, PSTRING   ;-> Artist, song, station
  StaticMethod      Clear
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  StaticMethod      GetRow,         DWORD                       ;Row
  StaticMethod      GetSelected
  RedefineMethod    Init,           POINTER, HWND, PSTRING, POINTER  ;-> Owner, parent, -> INI path, -> HWND
  StaticMethod      LoadFile
  StaticMethod      NewItem
  RedefineMethod    OnCommand,      WPARAM, LPARAM
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  StaticMethod      Open
  StaticMethod      SaveFile
  StaticMethod      SetColumns
  StaticMethod      ShowState

  VirtualEvent      OnDpiChanged,   WM_DPICHANGED
  VirtualEvent      OnLayout,       WM_APP_LAYOUT
  VirtualEvent      OnNotify,       WM_NOTIFY

  DefineVariable    pItems,         PHIST_ITEM, NULL            ;-> Array of HIST_MAX items, oldest first
  DefineVariable    dCount,         DWORD,      0
  DefineVariable    dNoSave,        DWORD,      FALSE           ;TRUE = the file exists but is not readable
  DefineVariable    hList,          HWND,       0
  DefineVariable    pIniFile,       PSTRING,    NULL
  DefineVariable    cFile,          CHR,        MAX_PATH dup(0)
  DefineVariable    cTempFile,      CHR,        MAX_PATH dup(0)
  DefineVariable    cBackFile,      CHR,        MAX_PATH dup(0)
  DefineVariable    cShow,          CHR,        64 dup(0)       ;Time for the list
ObjectEnd


HistNumber        proto :PSTRING, :DWORD
HistTimeOk        proto :PSTRING
PlaceBeside       proto :HWND, :HWND                      ;See RadioOutputDlg.inc
SelectItem        proto :HWND, :DWORD                     ;See Radio_Main.inc

.const
HistWidths        dd    18, 28, 34, 20                          ;Percent
HistRows          dw    IDC_SONG_COPY, IDC_SONG_SEARCH, IDC_SONG_CLEAR, 0, 0  ;See AppTrRow
CStr szHistForm,  "0000-00-00 00:00"                    ;0 = digit

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  HistNumber
; Purpose:    Convert digits.
; Arguments:  Arg1: -> Text.
;             Arg2: Number of digits.
; Return:     eax = number.

HistNumber proc uses xbx pText:PSTRING, dDigits:DWORD
  mov xbx, pText
  xor eax, eax
  mov ecx, dDigits
  .while ecx != 0
    movzx edx, CHR ptr [xbx]
    imul eax, eax, 10
    lea eax, [eax + edx - "0"]
    add xbx, sizeof(CHR)
    dec ecx
  .endw
  ret
HistNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HistTimeOk
; Purpose:    Check the form of a time.
; Arguments:  Arg1: -> Text.
; Return:     eax = TRUE if it is right.

HistTimeOk proc pText:PSTRING
  mov xcx, pText
  lea xdx, szHistForm
  .while TRUE
    movzx eax, CHR ptr [xcx]
    .if CHR ptr [xdx] == "0"
      .if eax < "0" || eax > "9"
        xor eax, eax
        ret
      .endif
    .elseif ax != CHR ptr [xdx]
      xor eax, eax
      ret
    .elseif eax == 0
      inc eax
      ret
    .endif
    add xcx, sizeof(CHR)
    add xdx, sizeof(CHR)
  .endw
HistTimeOk endp

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.Append
; Purpose:    Add a song and write the file.
; Arguments:  Arg1: -> Artist.
;             Arg2: -> Song.
;             Arg3: -> Station.
; Return:     Nothing.
; Note:       Nothing is added if there is no song, if it is only the name of the station or if it
;             is the last one again.

Method RadioHistory.Append, uses xbx xdi xsi, pArtist:PSTRING, pSong:PSTRING, pStation:PSTRING
  local Time:SYSTEMTIME, LvItem:LVITEM, Rct:RECT, dSelected:DWORD

  SetObject xsi
  .if [xsi].pItems == NULL
    ExitMethod
  .endif
  invoke TitleIsSong, pArtist, pSong, pStation
  .if eax == FALSE
    ExitMethod
  .endif
  OCall xsi.GetRow, 0
  .if xax != NULL
    mov xbx, xax
    invoke StrIComp, addr [xbx].HIST_ITEM.cSong, pSong
    .if eax == 0
      invoke StrIComp, addr [xbx].HIST_ITEM.cArtist, pArtist
      .if eax == 0
        invoke StrIComp, addr [xbx].HIST_ITEM.cStation, pStation
        .if eax == 0
          ExitMethod
        .endif
      .endif
    .endif
  .endif

  OCall xsi.NewItem
  mov xbx, xax
  invoke GetLocalTime, addr Time
  movzx eax, Time.wYear
  movzx ecx, Time.wMonth
  movzx edx, Time.wDay
  invoke wsprintf, addr [xbx].HIST_ITEM.cTime, $OfsCStr("%04u-%02u-%02u "), eax, ecx, edx
  movzx eax, Time.wHour
  movzx ecx, Time.wMinute
  lea xdi, [xbx].HIST_ITEM.cTime[11*sizeof(CHR)]
  invoke wsprintf, xdi, $OfsCStr("%02u:%02u"), eax, ecx
  invoke StrCCopy, addr [xbx].HIST_ITEM.cArtist, pArtist, MAX_TITLE_CHARS - 1
  invoke StrCCopy, addr [xbx].HIST_ITEM.cSong, pSong, MAX_TITLE_CHARS - 1
  invoke StrCCopy, addr [xbx].HIST_ITEM.cStation, pStation, MAX_NAME_CHARS - 1
  invoke TitleClean, addr [xbx].HIST_ITEM.cStation
  OCall xsi.SaveFile

  .if [xsi].hList != 0                                  ;The same song stays selected
    mov dSelected, $32($invoke(SendMessage, [xsi].hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED))
    mov edi, $32($invoke(SendMessage, [xsi].hList, LVM_GETTOPINDEX, 0, 0))
    mov ebx, [xsi].dCount
    invoke SendMessage, [xsi].hList, LVM_SETITEMCOUNT, xbx, LVSICF_NOSCROLL
    mov LvItem.stateMask, LVIS_SELECTED or LVIS_FOCUSED
    m2z LvItem.state
    invoke SendMessage, [xsi].hList, LVM_SETITEMSTATE, -1, addr LvItem
    mov ebx, dSelected
    inc ebx
    .if ebx != 0 && ebx < [xsi].dCount
      mov LvItem.state, LVIS_SELECTED or LVIS_FOCUSED
      invoke SendMessage, [xsi].hList, LVM_SETITEMSTATE, xbx, addr LvItem
    .endif
    .if edi != 0                                        ;The user looks at older ones
      mov Rct.left, LVIR_BOUNDS
      invoke SendMessage, [xsi].hList, LVM_GETITEMRECT, xdi, addr Rct
      mov ebx, Rct.bottom
      sub ebx, Rct.top
      invoke SendMessage, [xsi].hList, LVM_SCROLL, 0, xbx
    .endif
    invoke InvalidateRect, [xsi].hList, NULL, FALSE
    OCall xsi.ShowState
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.Clear
; Purpose:    Delete all songs, after a question.
; Arguments:  None.
; Return:     Nothing.

Method RadioHistory.Clear, uses xbx xsi
  local cText[256]:CHR

  SetObject xsi
  .if [xsi].dCount == 0
    ExitMethod
  .endif
  mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Delete all %u songs from this list?"))
  invoke wsprintf, addr cText, pTrFormat, [xsi].dCount
  invoke EnableWindow, [xsi].hParent, FALSE             ;The program must not end now
  invoke AppTrBox, [xsi].hWnd, addr cText, $OfsCStr("Recently Played"), \
                     MB_YESNO or MB_ICONQUESTION or MB_DEFBUTTON2
  mov ebx, eax
  invoke EnableWindow, [xsi].hParent, TRUE
  .if ebx == IDYES
    m2z [xsi].dCount
    OCall xsi.SaveFile
    .if eax == FALSE
      invoke AppTrBox, [xsi].hWnd, $OfsCStr("Radio_Songs.txt could not be written."), \
                         $OfsCStr("Recently Played"), MB_OK or MB_ICONERROR
    .endif
    invoke SendMessage, [xsi].hList, LVM_SETITEMCOUNT, 0, 0
    invoke SetFocus, [xsi].hList
    OCall xsi.ShowState
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.CtlsSet
; Purpose:    Prepare the controls.
; Arguments:  None.
; Return:     Nothing.

Method RadioHistory.CtlsSet, uses xbx xdi xsi
  local LvCol:LVCOLUMN

  SetObject xsi
  invoke DlgTouch, [xsi].hWnd, DT_SONGS
  invoke AppTrDialog, [xsi].hWnd, offset HistRows
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_SONG_LIST)
  mov [xsi].hList, xbx
  invoke SetWindowTheme, xbx, $OfsCStr("Explorer"), NULL
  invoke SendMessage, xbx, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, \
                      LVS_EX_FULLROWSELECT or LVS_EX_DOUBLEBUFFER or LVS_EX_LABELTIP
  mov LvCol.mask_, LVCF_TEXT or LVCF_WIDTH
  mov LvCol.cx_, 100
  invoke AppTrStr, $OfsCStr("Time")
  mov LvCol.pszText, xax
  invoke SendMessage, xbx, LVM_INSERTCOLUMN, 0, addr LvCol
  invoke AppTrStr, $OfsCStr("Artist")
  mov LvCol.pszText, xax
  invoke SendMessage, xbx, LVM_INSERTCOLUMN, 1, addr LvCol
  invoke AppTrStr, $OfsCStr("Song")
  mov LvCol.pszText, xax
  invoke SendMessage, xbx, LVM_INSERTCOLUMN, 2, addr LvCol
  invoke AppTrStr, $OfsCStr("Station")
  mov LvCol.pszText, xax
  invoke SendMessage, xbx, LVM_INSERTCOLUMN, 3, addr LvCol
  mov edi, [xsi].dCount
  invoke SendMessage, xbx, LVM_SETITEMCOUNT, xdi, 0
  .if [xsi].dCount != 0
    invoke SelectItem, xbx, 0
  .endif
  OCall xsi.SetColumns
  OCall xsi.ShowState
  invoke PlaceBeside, [xsi].hWnd, [xsi].hParent
  invoke SetFocus, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method RadioHistory.Done, uses xsi
  SetObject xsi
  ACall xsi.Done
  .if [xsi].pItems != NULL
    MemFree [xsi].pItems
    m2z [xsi].pItems
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.GetRow
; Purpose:    Return the song of a row. The newest one is in row 0.
; Arguments:  Arg1: Row or -1.
; Return:     xax -> HIST_ITEM or NULL.

Method RadioHistory.GetRow, uses xsi, dRow:DWORD
  SetObject xsi
  mov eax, [xsi].dCount
  .if dRow < eax
    dec eax
    sub eax, dRow
    imul eax, eax, sizeof(HIST_ITEM)
    add xax, [xsi].pItems
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.GetSelected
; Purpose:    Return the selected song.
; Arguments:  None.
; Return:     xax -> HIST_ITEM or NULL.

Method RadioHistory.GetSelected, uses xbx xsi
  SetObject xsi
  mov ebx, $32($invoke(SendMessage, [xsi].hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED))
  OCall xsi.GetRow, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.Init
; Purpose:    Initialize the object. The dialog is not shown yet.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> Path of Radio.ini.
;             Arg4: -> HWND of the active modeless dialog, see WinApp.
; Return:     Nothing.

Method RadioHistory.Init, uses xbx xsi, pOwner:POINTER, hParentWnd:HWND, pIni:PSTRING, pActDlg:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner, hParentWnd, IDD_DLG_SONGS, pActDlg
  m2m [xsi].pIniFile, pIni, xax
  invoke StrCCopy, addr [xsi].cFile, pIni, MAX_PATH - 20
  invoke StrRScan, addr [xsi].cFile, "\"
  .if xax != NULL
    m2z CHR ptr [xax + sizeof(CHR)]
    invoke StrCopy, addr [xsi].cTempFile, addr [xsi].cFile
    invoke StrCopy, addr [xsi].cBackFile, addr [xsi].cFile
    invoke StrCat, addr [xsi].cFile, $OfsCStr("Radio_Songs.txt")
    invoke StrCat, addr [xsi].cTempFile, $OfsCStr("Radio_Songs.tmp")
    invoke StrCat, addr [xsi].cBackFile, $OfsCStr("Radio_Songs.bak")
  .endif
  MemAlloc HIST_MAX*sizeof(HIST_ITEM)
  mov [xsi].pItems, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.LoadFile
; Purpose:    Read the file.
; Arguments:  None.
; Return:     Nothing.

Method RadioHistory.LoadFile, uses xbx xdi xsi
  local hFile:HANDLE, dSize:DWORD, dRead:DWORD, dBad:DWORD, pData:POINTER, pEnd:POINTER, pNext:POINTER
  local cField[MAX_TITLE_CHARS]:CHR

  SetObject xsi
  .if [xsi].pItems == NULL
    ExitMethod
  .endif
  m2z dBad
  mov hFile, $invoke(CreateFile, addr [xsi].cFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, \
                                 FILE_ATTRIBUTE_NORMAL, 0)
  .if xax == INVALID_HANDLE_VALUE
    invoke GetLastError
    .if eax != ERROR_FILE_NOT_FOUND
      mov [xsi].dNoSave, TRUE                           ;Do not destroy it
    .endif
    ExitMethod
  .endif
  mov dSize, $32($invoke(GetFileSize, hFile, NULL))
  .if eax > HIST_MAX_FILE
    mov dBad, TRUE
  .elseif eax != 0
    add eax, 4*sizeof(CHR)
    MemAlloc eax, MEM_INIT_ZERO
    mov pData, xax
    .if xax == NULL
      mov [xsi].dNoSave, TRUE
    .else
      m2z dRead
      invoke ReadFile, hFile, pData, dSize, addr dRead, NULL
      .if eax == FALSE
        mov [xsi].dNoSave, TRUE
      .endif
      mov xbx, pData
      mov eax, dRead
      and eax, not 1
      add xax, xbx
      mov pEnd, xax
      .if CHRW ptr [xbx] == 0FEFFh
        add xbx, sizeof(CHR)
      .else
        mov dBad, TRUE
        mov pEnd, xbx                                   ;Not our file
      .endif
      .while xbx < pEnd
        ;One line, a zero is not allowed in it
        mov xdi, xbx
        .while xdi < pEnd && CHR ptr [xdi] != 13 && CHR ptr [xdi] != 10
          .if CHR ptr [xdi] == 0
            mov CHR ptr [xdi], 1
          .endif
          add xdi, sizeof(CHR)
        .endw
        m2z CHR ptr [xdi]
        add xdi, sizeof(CHR)
        mov pNext, xdi
        .if CHR ptr [xbx] != 0
          invoke TitleField, xbx, 9, 4, NULL
          mov edi, eax                                  ;TRUE = too many fields
          invoke TitleField, xbx, 9, 3, addr cField
          .if eax == FALSE || edi != FALSE
            mov dBad, TRUE
          .else
            invoke TitleField, xbx, 9, 0, addr cField
            invoke HistTimeOk, addr cField
            mov edi, eax
            invoke TitleField, xbx, 9, 2, addr cField
            invoke TitleClean, addr cField
            .if edi == FALSE || cField[0] == 0
              mov dBad, TRUE
            .else
              OCall xsi.NewItem
              mov xdi, xax
              invoke StrCopy, addr [xdi].HIST_ITEM.cSong, addr cField
              invoke TitleField, xbx, 9, 0, addr cField
              invoke StrCopy, addr [xdi].HIST_ITEM.cTime, addr cField
              invoke TitleField, xbx, 9, 1, addr cField
              invoke TitleClean, addr cField
              invoke StrCopy, addr [xdi].HIST_ITEM.cArtist, addr cField
              invoke TitleField, xbx, 9, 3, addr cField
              invoke TitleClean, addr cField
              invoke StrCCopy, addr [xdi].HIST_ITEM.cStation, addr cField, MAX_NAME_CHARS - 1
            .endif
          .endif
        .endif
        mov xbx, pNext
      .endw
      MemFree pData
    .endif
  .endif
  invoke CloseHandle, hFile
  .if dBad != FALSE
    invoke CopyFile, addr [xsi].cFile, addr [xsi].cBackFile, FALSE
    .if eax == FALSE
      mov [xsi].dNoSave, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.NewItem
; Purpose:    Return the place for a new song. If the list is full, the oldest one is removed.
; Arguments:  None.
; Return:     xax -> HIST_ITEM.

Method RadioHistory.NewItem, uses xbx xsi
  SetObject xsi
  .if [xsi].dCount == HIST_MAX
    mov xbx, [xsi].pItems
    invoke MemShift, xbx, addr [xbx + sizeof(HIST_ITEM)], (HIST_MAX - 1)*sizeof(HIST_ITEM)
    dec [xsi].dCount
  .endif
  mov eax, [xsi].dCount
  inc [xsi].dCount
  imul eax, eax, sizeof(HIST_ITEM)
  add xax, [xsi].pItems
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.OnCommand
; Purpose:    Event procedure for WM_COMMAND.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method RadioHistory.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  movzx ebx, ax
  .if ebx == IDCANCEL                                   ;Close, Esc
    OCall xsi.DestroyDialog, 0
  .elseif ebx == IDC_SONG_CLEAR
    OCall xsi.Clear
  .elseif ebx == IDC_SONG_COPY || ebx == IDC_SONG_SEARCH
    OCall xsi.GetSelected
    .if xax != NULL
      .if ebx == IDC_SONG_COPY
        mov xbx, xax
        invoke SongCopy, [xsi].hWnd, addr [xbx].HIST_ITEM.cArtist, addr [xbx].HIST_ITEM.cSong
      .else
        mov xbx, xax
        invoke SongSearch, [xsi].hWnd, addr [xbx].HIST_ITEM.cArtist, addr [xbx].HIST_ITEM.cSong, \
                           [xsi].pIniFile
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.OnDestroy
; Purpose:    Event procedure for WM_DESTROY.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method RadioHistory.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].hList
  ACall xsi.OnDestroy, wParam, lParam
  m2z [xsi].hPrvActiveDlg                               ;Ready for the next Open
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioHistory.OnDpiChanged, RadioHistory.OnLayout
; Purpose:    Event procedures for WM_DPICHANGED and WM_APP_LAYOUT. The dialog manager scales the
;             controls after WM_DPICHANGED, the columns follow later.
; Arguments:  Not used.
; Return:     eax = Zero.

Method RadioHistory.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

Method RadioHistory.OnLayout, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke AppTrRows, [xsi].hWnd, offset HistRows
  OCall xsi.SetColumns
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_ALLCHILDREN
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.OnNotify
; Purpose:    Event procedure for WM_NOTIFY.
; Arguments:  Arg1: First message parameter.
;             Arg2: -> NMHDR.
; Return:     eax = Zero.

Method RadioHistory.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Time:SYSTEMTIME, Now:SYSTEMTIME, pTime:PSTRING

  SetObject xsi
  mov xbx, lParam
  .if [xbx].NMHDR.idFrom != IDC_SONG_LIST
    xor eax, eax
    ExitMethod
  .endif
  .if [xbx].NMHDR.code == LVN_GETDISPINFO
    .ifBitSet [xbx].NMLVDISPINFO.item.mask_, LVIF_TEXT
      OCall xsi.GetRow, [xbx].NMLVDISPINFO.item.iItem
      .if xax != NULL
        mov xdi, xax
        mov ecx, [xbx].NMLVDISPINFO.item.iSubItem
        .if ecx == 0                                    ;Today only the time
          m2z Time.wDayOfWeek
          m2z Time.wSecond
          m2z Time.wMilliseconds
          invoke HistNumber, addr [xdi].HIST_ITEM.cTime, 4
          mov Time.wYear, ax
          invoke HistNumber, addr [xdi].HIST_ITEM.cTime[5*sizeof(CHR)], 2
          mov Time.wMonth, ax
          invoke HistNumber, addr [xdi].HIST_ITEM.cTime[8*sizeof(CHR)], 2
          mov Time.wDay, ax
          invoke HistNumber, addr [xdi].HIST_ITEM.cTime[11*sizeof(CHR)], 2
          mov Time.wHour, ax
          invoke HistNumber, addr [xdi].HIST_ITEM.cTime[14*sizeof(CHR)], 2
          mov Time.wMinute, ax
          m2z [xsi].cShow[0]
          invoke GetLocalTime, addr Now
          mov ax, Now.wYear
          mov cx, Now.wMonth
          mov dx, Now.wDay
          .if ax != Time.wYear || cx != Time.wMonth || dx != Time.wDay
            invoke GetDateFormat, LOCALE_USER_DEFAULT, DATE_SHORTDATE, addr Time, NULL, \
                                  addr [xsi].cShow, 32
            .if eax != 0
              invoke StrCat, addr [xsi].cShow, $OfsCStr("  ")
            .endif
          .endif
          invoke StrEnd, addr [xsi].cShow
          mov pTime, xax
          invoke GetTimeFormat, LOCALE_USER_DEFAULT, TIME_NOSECONDS, addr Time, NULL, pTime, 24
          .if eax == 0                                  ;Impossible time in the file
            invoke StrCopy, addr [xsi].cShow, addr [xdi].HIST_ITEM.cTime
          .endif
          lea xax, [xsi].cShow
        .elseif ecx == 1
          lea xax, [xdi].HIST_ITEM.cArtist
        .elseif ecx == 2
          lea xax, [xdi].HIST_ITEM.cSong
        .else
          lea xax, [xdi].HIST_ITEM.cStation
        .endif
        mov [xbx].NMLVDISPINFO.item.pszText, xax
      .endif
    .endif
  .elseif [xbx].NMHDR.code == LVN_ITEMCHANGED || [xbx].NMHDR.code == LVN_ODSTATECHANGED
    OCall xsi.ShowState
  .elseif [xbx].NMHDR.code == LVN_KEYDOWN && [xbx].NMLVKEYDOWN.wVKey == "C"
    invoke GetKeyState, VK_CONTROL
    .if ax & 8000h
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDC_SONG_COPY, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.Open
; Purpose:    Show the dialog or bring it to the front.
; Arguments:  None.
; Return:     Nothing.

Method RadioHistory.Open, uses xsi
  SetObject xsi
  .if [xsi].hWnd == 0
    OCall xsi.Show
  .else
    invoke SetForegroundWindow, [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.SaveFile
; Purpose:    Write the file. Without songs it is deleted.
; Arguments:  None.
; Return:     eax = TRUE if it worked.

Method RadioHistory.SaveFile, uses xbx xdi xsi
  local hFile:HANDLE, pData:POINTER, dBytes:DWORD, dWritten:DWORD, dIndex:DWORD

  SetObject xsi
  .if [xsi].dNoSave != FALSE
    xor eax, eax
    ExitMethod
  .endif
  .if [xsi].dCount == 0
    invoke DeleteFile, addr [xsi].cFile
    .if eax == FALSE
      invoke GetLastError
      xor ecx, ecx
      .if eax == ERROR_FILE_NOT_FOUND
        inc ecx
      .endif
      mov eax, ecx
    .endif
    ExitMethod
  .endif

  mov eax, [xsi].dCount
  imul eax, eax, sizeof(HIST_ITEM)
  add eax, 64
  MemAlloc eax
  .if xax == NULL
    ExitMethod                                          ;eax = FALSE
  .endif
  mov pData, xax
  mov CHR ptr [xax], 0FEFFh
  lea xdi, [xax + sizeof(CHR)]
  mov xbx, [xsi].pItems
  m2z dIndex
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dCount
    invoke StrECopy, xdi, addr [xbx].HIST_ITEM.cTime    ;Without tabs, see TitleClean
    mov CHR ptr [xax], 9
    lea xdi, [xax + sizeof(CHR)]
    invoke StrECopy, xdi, addr [xbx].HIST_ITEM.cArtist
    mov CHR ptr [xax], 9
    lea xdi, [xax + sizeof(CHR)]
    invoke StrECopy, xdi, addr [xbx].HIST_ITEM.cSong
    mov CHR ptr [xax], 9
    lea xdi, [xax + sizeof(CHR)]
    invoke StrECopy, xdi, addr [xbx].HIST_ITEM.cStation
    mov CHR ptr [xax], 13
    mov CHR ptr [xax + sizeof(CHR)], 10
    lea xdi, [xax + 2*sizeof(CHR)]
    add xbx, sizeof(HIST_ITEM)
    inc dIndex
  .endw
  sub xdi, pData
  mov dBytes, edi

  xor ebx, ebx                                          ;ebx = TRUE: written
  m2z dWritten
  mov hFile, $invoke(CreateFile, addr [xsi].cTempFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, \
                                 FILE_ATTRIBUTE_NORMAL, 0)
  .if xax != INVALID_HANDLE_VALUE
    invoke WriteFile, hFile, pData, dBytes, addr dWritten, NULL
    mov ebx, eax
    mov ecx, dWritten
    .if ecx != dBytes
      xor ebx, ebx
    .endif
    invoke CloseHandle, hFile
    .if ebx != FALSE
      invoke MoveFileEx, addr [xsi].cTempFile, addr [xsi].cFile, MOVEFILE_REPLACE_EXISTING
      mov ebx, eax
    .endif
    .if ebx == FALSE
      invoke DeleteFile, addr [xsi].cTempFile
    .endif
  .endif
  MemFree pData
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.SetColumns
; Purpose:    Distribute the width of the list.
; Arguments:  None.
; Return:     Nothing.

Method RadioHistory.SetColumns, uses xbx xdi xsi
  local Rct:RECT, dWidth:DWORD

  SetObject xsi
  .if [xsi].hList != 0
    invoke GetWindowRect, [xsi].hList, addr Rct
    mov edi, Rct.right
    sub edi, Rct.left
    sub edi, 6                                          ;Border and reserve
    mov ebx, $32($invoke(DpiGetForWindow, [xsi].hWnd))
    invoke BarSpace, ebx
    sub edi, eax                                        ;Always room for the scroll bar
    xor ebx, ebx
    .while ebx < lengthof(HistWidths)
      lea xcx, HistWidths
      mov eax, [xcx + sizeof(DWORD)*xbx]
      mul edi
      mov ecx, 100
      div ecx
      mov dWidth, eax
      invoke SendMessage, [xsi].hList, LVM_SETCOLUMNWIDTH, xbx, dWidth
      inc ebx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioHistory.ShowState
; Purpose:    Update the text and the buttons.
; Arguments:  None.
; Return:     Nothing.

Method RadioHistory.ShowState, uses xbx xsi
  local cText[256]:CHR

  SetObject xsi
  .if [xsi].hList == 0
    ExitMethod
  .endif
  .if [xsi].dCount == 0
    invoke AppTrCopy, addr cText, $OfsCStr("No songs yet. Most stations send the titles while they play.")
  .elseif [xsi].dCount == 1
    invoke AppTrCopy, addr cText, $OfsCStr("1 song")
  .else
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%u songs, the newest first"))
    invoke wsprintf, addr cText, pTrFormat, [xsi].dCount
  .endif
  invoke SetDlgItemText, [xsi].hWnd, IDC_SONG_TEXT, addr cText
  OCall xsi.GetSelected
  xor ebx, ebx
  .if xax != NULL
    inc ebx
  .endif
  .if ebx == FALSE
    invoke GetFocus                                     ;A disabled button must not have the focus
    mov xcx, xax
    invoke GetDlgCtrlID, xcx
    .if eax == IDC_SONG_COPY || eax == IDC_SONG_SEARCH
      invoke SetFocus, [xsi].hList
    .endif
  .endif
  invoke GetDlgItem, [xsi].hWnd, IDC_SONG_COPY
  invoke EnableWindow, xax, ebx
  invoke GetDlgItem, [xsi].hWnd, IDC_SONG_SEARCH
  invoke EnableWindow, xax, ebx
  xor ebx, ebx
  .if [xsi].dCount != 0
    inc ebx
  .endif
  invoke GetDlgItem, [xsi].hWnd, IDC_SONG_CLEAR
  invoke EnableWindow, xax, ebx
MethodEnd
