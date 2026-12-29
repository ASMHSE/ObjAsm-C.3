; ==================================================================================================
; Title:      RadioEqualizer.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm equalizer dialog of Radio.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The dialog is modeless, so the user can change the station while it is open. The object
;               exists as long as the application, it also has the settings while the dialog is closed.
;             - Settings in Radio.ini: Equalizer (0 or 1), EqPreset (name), EqCustom (10 values in dB).
; ==================================================================================================


EQ_CUSTOM         equ   8                               ;Index behind the presets
MAX_EQTEXT_CHARS  equ   320

; --------------------------------------------------------------------------------------------------
; Object:     RadioEqualizer
; Purpose:    Equalizer dialog and its settings. Usage: Init, LoadConfig, Open, SaveConfig, Done.

Object RadioEqualizer,, DialogModeless
  StaticMethod      Apply
  RedefineMethod    CtlsSet
  RedefineMethod    Init,           POINTER, HWND, POINTER, POINTER  ;-> Owner, parent, -> player, -> HWND
  StaticMethod      LoadConfig,     PSTRING, PSTRING            ;-> INI file, -> section
  RedefineMethod    OnCommand,      WPARAM, LPARAM
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  StaticMethod      Open
  StaticMethod      Place
  StaticMethod      SaveConfig,     PSTRING, PSTRING            ;-> INI file, -> section
  StaticMethod      SetPreset,      DWORD                       ;Index
  StaticMethod      ShowBand,       DWORD                       ;Band
  StaticMethod      ShowStatus

  VirtualEvent      OnDpiChanged,   WM_DPICHANGED
  VirtualEvent      OnLayout,       WM_APP_LAYOUT
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnVScroll,      WM_VSCROLL

  DefineVariable    pPlayer,        POINTER,    NULL            ;-> RadioPlayer
  DefineVariable    pCast,          POINTER,    NULL            ;-> RadioCast
  DefineVariable    dOn,            DWORD,      FALSE
  DefineVariable    dPreset,        DWORD,      0
  DefineVariable    sdGains,        SDWORD,     EQ_BANDS dup(0) ;Shown values in dB
  DefineVariable    sdCustom,       SDWORD,     EQ_BANDS dup(0) ;Values of the user
ObjectEnd


.const
;Name of each preset, zero terminated ANSI, and its values in dB
EqNames           db    "Flat", 0, \
                        "Rock", 0, \
                        "Pop", 0, \
                        "Jazz", 0, \
                        "Classical", 0, \
                        "Voice", 0, \
                        "Bass boost", 0, \
                        "Treble boost", 0, \
                        "Custom", 0, 0
EqPresets         sdword  0,  0,  0,  0,  0,  0,  0,  0,  0,  0
                  sdword  5,  4,  2, -1, -2, -1,  1,  3,  4,  5
                  sdword -1,  1,  3,  4,  3,  1,  0, -1, -1, -1
                  sdword  3,  2,  1,  2, -1, -1,  0,  1,  2,  3
                  sdword  4,  3,  2,  1, -1, -1,  0,  2,  3,  3
                  sdword -6, -4, -1,  1,  3,  4,  4,  2, -1, -3
                  sdword  7,  6,  4,  2,  0,  0,  0,  0,  0,  0
                  sdword  0,  0,  0,  0,  0,  1,  3,  5,  6,  7
r4Twenty          REAL4 20.0
EqRows            dw    IDC_EQ_ON, IDC_EQ_LABEL, IDC_EQ_PRESET or ROW_ELASTIC, IDC_EQ_RESET, 0, 0  ;See AppTrRow

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  EqName
; Purpose:    Return the name of a preset.
; Arguments:  Arg1: Index.
;             Arg2: -> Buffer for 32 characters.
; Return:     eax = Characters, 0 if there is no such preset.

EqName proc uses xbx xdi dIndex:DWORD, pBuffer:PSTRING
  lea xbx, EqNames
  mov edi, dIndex
  .while edi != 0 && BYTE ptr [xbx] != 0
    invoke StrLengthA, xbx
    lea xbx, [xbx + xax + 1]
    dec edi
  .endw
  .if BYTE ptr [xbx] == 0
    mov xcx, pBuffer
    m2z CHR ptr [xcx]
    xor eax, eax
  .else
    invoke MultiByteToWideChar, 1252, 0, xbx, -1, pBuffer, 32
    dec eax
  .endif
  ret
EqName endp

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.Apply
; Purpose:    Pass the settings to the player.
; Arguments:  None.
; Return:     Nothing.

Method RadioEqualizer.Apply, uses xsi
  SetObject xsi
  mov xcx, [xsi].pPlayer
  OCall xcx::RadioPlayer.EqSet, addr [xsi].sdGains, [xsi].dOn
  OCall xsi.ShowStatus
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.CtlsSet
; Purpose:    Prepare the controls.
; Arguments:  None.
; Return:     Nothing.

Method RadioEqualizer.CtlsSet, uses xbx xdi xsi
  local cName[32]:CHR

  SetObject xsi
  invoke DlgTouch, [xsi].hWnd, DT_EQ
  invoke AppTrDialog, [xsi].hWnd, offset EqRows
  mov xdi, $invoke(GetDlgItem, [xsi].hWnd, IDC_EQ_PRESET)
  xor ebx, ebx
  .while ebx <= EQ_CUSTOM
    invoke EqName, ebx, addr cName
    invoke AppTrStr, addr cName
    invoke SendMessage, xdi, CB_ADDSTRING, 0, xax
    inc ebx
  .endw
  invoke CheckDlgButton, [xsi].hWnd, IDC_EQ_ON, [xsi].dOn

  xor ebx, ebx
  .while ebx < EQ_BANDS
    lea eax, [ebx + IDC_EQ_SLIDER]
    mov xdi, $invoke(GetDlgItem, [xsi].hWnd, eax)
    invoke SendMessage, xdi, TBM_SETRANGEMIN, FALSE, -EQ_MAX
    invoke SendMessage, xdi, TBM_SETRANGEMAX, FALSE, EQ_MAX
    invoke SendMessage, xdi, TBM_SETTICFREQ, EQ_MAX/2, 0
    invoke SendMessage, xdi, TBM_SETPAGESIZE, 0, 3
    inc ebx
  .endw
  OCall xsi.SetPreset, [xsi].dPreset
  OCall xsi.Place
  mov xcx, [xsi].pPlayer
  OCall xcx::RadioPlayer.SetShortBuffer, TRUE
  invoke GetDlgItem, [xsi].hWnd, IDC_EQ_ON
  invoke SetFocus, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.Init
; Purpose:    Initialize the object. The dialog is not shown yet.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> RadioPlayer.
;             Arg4: -> HWND of the active modeless dialog, see WinApp.
; Return:     Nothing.

Method RadioEqualizer.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND, pRadioPlayer:POINTER, pActDlg:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner, hParentWnd, IDD_DLG_EQ, pActDlg
  m2m [xsi].pPlayer, pRadioPlayer, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.LoadConfig
; Purpose:    Read the settings. Missing or wrong values give: off, preset Flat, 0 dB.
; Arguments:  Arg1: -> INI file name.
;             Arg2: -> Section name.
; Return:     Nothing.

Method RadioEqualizer.LoadConfig, uses xbx xdi xsi, pFile:PSTRING, pSection:PSTRING
  local cText[MAX_EQTEXT_CHARS]:CHR, cName[32]:CHR, dMinus:DWORD

  SetObject xsi
  invoke GetPrivateProfileInt, pSection, $OfsCStr("Equalizer"), 0, pFile
  xor ecx, ecx
  .if eax == 1
    inc ecx
  .endif
  mov [xsi].dOn, ecx

  ;Values of the user: "3,-2,0,..."
  invoke GetPrivateProfileString, pSection, $OfsCStr("EqCustom"), $OfsCStr(""), addr cText, \
                                  lengthof(cText), pFile
  lea xbx, cText
  xor edi, edi
  .while edi < EQ_BANDS
    .while CHR ptr [xbx] == " "
      add xbx, sizeof(CHR)
    .endw
    mov dMinus, FALSE
    .if CHR ptr [xbx] == "-"
      mov dMinus, TRUE
      add xbx, sizeof(CHR)
    .elseif CHR ptr [xbx] == "+"
      add xbx, sizeof(CHR)
    .endif
    xor eax, eax
    .while CHR ptr [xbx] >= "0" && CHR ptr [xbx] <= "9"
      .if eax <= EQ_MAX
        imul eax, eax, 10
        movzx ecx, CHR ptr [xbx]
        lea eax, [eax + ecx - "0"]
      .endif
      add xbx, sizeof(CHR)
    .endw
    .if eax > EQ_MAX
      mov eax, EQ_MAX
    .endif
    .if dMinus != FALSE
      neg eax
    .endif
    mov [xsi].sdCustom[xdi*sizeof(SDWORD)], eax
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ","   ;Skip the rest
      add xbx, sizeof(CHR)
    .endw
    .if CHR ptr [xbx] == ","
      add xbx, sizeof(CHR)
    .endif
    inc edi
  .endw

  invoke GetPrivateProfileString, pSection, $OfsCStr("EqPreset"), $OfsCStr(""), addr cText, \
                                  lengthof(cText), pFile
  xor edi, edi
  xor ebx, ebx
  .while ebx <= EQ_CUSTOM
    invoke EqName, ebx, addr cName
    invoke lstrcmpi, addr cName, addr cText
    .if eax == 0
      mov edi, ebx
      .break
    .endif
    inc ebx
  .endw
  OCall xsi.SetPreset, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.OnCommand
; Purpose:    Event procedure for WM_COMMAND.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if processed.

Method RadioEqualizer.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  mov ecx, eax
  shr ecx, 16
  movzx eax, ax
  .if eax == IDCANCEL                                   ;Close, Esc
    OCall xsi.DestroyDialog, 0
  .elseif eax == IDC_EQ_ON && ecx == BN_CLICKED
    mov [xsi].dOn, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_EQ_ON))
    OCall xsi.Apply
  .elseif eax == IDC_EQ_RESET && ecx == BN_CLICKED
    OCall xsi.SetPreset, 0
  .elseif eax == IDC_EQ_PRESET && ecx == CBN_SELCHANGE
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_EQ_PRESET, CB_GETCURSEL, 0, 0
    .if eax <= EQ_CUSTOM
      OCall xsi.SetPreset, eax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.OnDestroy
; Purpose:    Event procedure for WM_DESTROY.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method RadioEqualizer.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xcx, [xsi].pPlayer
  OCall xcx::RadioPlayer.SetShortBuffer, FALSE
  ACall xsi.OnDestroy, wParam, lParam
  m2z [xsi].hPrvActiveDlg                               ;Ready for the next Open
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.OnVScroll
; Purpose:    Event procedure for WM_VSCROLL: a slider was moved. The top of a slider is its minimum, so
;             the position is the negative gain.
; Arguments:  Arg1: First message parameter.
;             Arg2: Slider HANDLE.
; Return:     eax = Zero.

Method RadioEqualizer.OnVScroll, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetDlgCtrlID, lParam
  sub eax, IDC_EQ_SLIDER
  .if eax < EQ_BANDS
    mov ebx, eax
    invoke SendMessage, lParam, TBM_GETPOS, 0, 0
    neg eax
    mov edi, eax
    .if eax != [xsi].sdGains[xbx*sizeof(SDWORD)]
      mov [xsi].sdGains[xbx*sizeof(SDWORD)], edi
      invoke MemClone, addr [xsi].sdCustom, addr [xsi].sdGains, EQ_BANDS*sizeof(SDWORD)
      .if [xsi].dPreset != EQ_CUSTOM
        mov [xsi].dPreset, EQ_CUSTOM
        invoke SendDlgItemMessage, [xsi].hWnd, IDC_EQ_PRESET, CB_SETCURSEL, EQ_CUSTOM, 0
      .endif
      OCall xsi.ShowBand, ebx
      OCall xsi.Apply
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioEqualizer.OnDpiChanged, RadioEqualizer.OnLayout
; Purpose:    Event procedures for WM_DPICHANGED and WM_APP_LAYOUT. The dialog manager scales the
;             controls after WM_DPICHANGED, the rest follows later.
; Arguments:  Not used.
; Return:     eax = Zero.

Method RadioEqualizer.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

Method RadioEqualizer.OnLayout, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke AppTrRows, [xsi].hWnd, offset EqRows
  invoke MarksReset, [xsi].hWnd
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_ALLCHILDREN
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.OnNotify
; Purpose:    Event procedure for WM_NOTIFY: draw the check box.
; Arguments:  Arg1: First message parameter.
;             Arg2: -> NMHDR.
; Return:     eax = FALSE, TRUE if DWLP_MSGRESULT is set.

Method RadioEqualizer.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke MarksCustomDraw, [xsi].hWnd, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.Open
; Purpose:    Show the dialog or bring it to the front.
; Arguments:  None.
; Return:     Nothing.

Method RadioEqualizer.Open, uses xsi
  SetObject xsi
  .if [xsi].hWnd == 0
    OCall xsi.Show
  .else
    invoke SetForegroundWindow, [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.Place
; Purpose:    Place the dialog beside the main window: right, left or, if there is no room, over it.
; Arguments:  None.
; Return:     Nothing.

Method RadioEqualizer.Place, uses xbx xdi xsi
  local Rct:RECT, PRect:RECT, Info:MONITORINFO

  SetObject xsi
  invoke GetWindowRect, [xsi].hWnd, addr Rct
  invoke GetWindowRect, [xsi].hParent, addr PRect
  mov ebx, Rct.right
  sub ebx, Rct.left                                     ;ebx = width
  mov Info.cbSize, sizeof(Info)
  invoke MonitorFromWindow, [xsi].hParent, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr Info
  .if eax != FALSE
    mov edi, PRect.right
    mov eax, edi
    add eax, ebx
    .if SDWORD ptr eax > Info.rcWork.right
      mov edi, PRect.left
      sub edi, ebx
      .if SDWORD ptr edi < Info.rcWork.left
        mov edi, PRect.left
        add edi, PRect.right
        sub edi, ebx
        sar edi, 1
      .endif
    .endif
    invoke MoveWindowVisible, [xsi].hWnd, edi, PRect.top
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.SaveConfig
; Purpose:    Write the settings.
; Arguments:  Arg1: -> INI file name.
;             Arg2: -> Section name.
; Return:     Nothing.

Method RadioEqualizer.SaveConfig, uses xbx xdi xsi, pFile:PSTRING, pSection:PSTRING
  local cText[MAX_EQTEXT_CHARS]:CHR

  SetObject xsi
  invoke wsprintf, addr cText, $OfsCStr("%u"), [xsi].dOn
  invoke WritePrivateProfileString, pSection, $OfsCStr("Equalizer"), addr cText, pFile
  invoke EqName, [xsi].dPreset, addr cText
  invoke WritePrivateProfileString, pSection, $OfsCStr("EqPreset"), addr cText, pFile
  lea xdi, cText
  xor ebx, ebx
  .while ebx < EQ_BANDS
    invoke wsprintf, xdi, $OfsCStr("%i,"), [xsi].sdCustom[xbx*sizeof(SDWORD)]
    lea xdi, [xdi + sizeof(CHR)*xax]
    inc ebx
  .endw
  m2z CHR ptr [xdi - sizeof(CHR)]                       ;The last comma
  invoke WritePrivateProfileString, pSection, $OfsCStr("EqCustom"), addr cText, pFile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.SetPreset
; Purpose:    Select a preset, show and apply its values.
; Arguments:  Arg1: Index, EQ_CUSTOM = values of the user.
; Return:     Nothing.

Method RadioEqualizer.SetPreset, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  mov [xsi].dPreset, eax
  .if eax == EQ_CUSTOM
    lea xbx, [xsi].sdCustom
  .else
    imul eax, eax, EQ_BANDS*sizeof(SDWORD)
    lea xbx, EqPresets
    add xbx, xax
  .endif
  invoke MemClone, addr [xsi].sdGains, xbx, EQ_BANDS*sizeof(SDWORD)
  .if [xsi].hWnd != 0
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_EQ_PRESET, CB_SETCURSEL, [xsi].dPreset, 0
    xor ebx, ebx
    .while ebx < EQ_BANDS
      OCall xsi.ShowBand, ebx
      inc ebx
    .endw
  .endif
  OCall xsi.Apply
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.ShowBand
; Purpose:    Show the value of a band.
; Arguments:  Arg1: Band.
; Return:     Nothing.

Method RadioEqualizer.ShowBand, uses xbx xdi xsi, dBand:DWORD
  local cText[16]:CHR

  SetObject xsi
  mov ebx, dBand
  mov edi, [xsi].sdGains[xbx*sizeof(SDWORD)]
  lea xcx, cText
  .if SDWORD ptr edi > 0
    invoke wsprintf, xcx, $OfsCStr("+%i dB"), edi
  .else
    invoke wsprintf, xcx, $OfsCStr("%i dB"), edi
  .endif
  add ebx, IDC_EQ_VALUE
  invoke SetDlgItemText, [xsi].hWnd, ebx, addr cText
  add ebx, IDC_EQ_SLIDER - IDC_EQ_VALUE
  neg edi
  if TARGET_BITNESS eq 64
    movsxd rdi, edi
  endif
  invoke SendDlgItemMessage, [xsi].hWnd, ebx, TBM_SETPOS, TRUE, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioEqualizer.ShowStatus
; Purpose:    Show what the equalizer does with the present station. Called often, it only changes the
;             text if necessary.
; Arguments:  None.
; Return:     Nothing.

Method RadioEqualizer.ShowStatus, uses xbx xdi xsi
  local cText[MAX_EQTEXT_CHARS]:CHR, cOld[MAX_EQTEXT_CHARS]:CHR, sdLevel:SDWORD

  SetObject xsi
  .if [xsi].hWnd == 0
    ExitMethod
  .endif
  mov xdi, [xsi].pPlayer
  assume xdi:ptr $Obj(RadioPlayer)
  mov xcx, [xsi].pCast
  .if xcx != NULL && [xcx].$Obj(RadioCast).dSelected != FALSE
    invoke AppTrCopy, addr cText, $OfsCStr("The equalizer has no effect on the TV. It only changes the sound of the PC.")
  .elseif [xsi].dOn == FALSE
    invoke AppTrCopy, addr cText, $OfsCStr("The equalizer is off.")
  .elseif [xdi].dEqError != BASS_OK
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("The equalizer does not work with this station (BASS error %i). It plays without it."))
    invoke wsprintf, addr cText, pTrFormat, [xdi].dEqError
  .elseif [xdi].dEqRate == 0
    invoke AppTrCopy, addr cText, $OfsCStr("The equalizer is on. No station is playing.")
  .else
    invoke AppTrCopy, addr cText, $OfsCStr("The equalizer is on.")
    fldlg2                                              ;20*log10(level)
    fld [xdi].rEqLevel
    fyl2x
    fmul r4Twenty
    fistp sdLevel
    .if sdLevel < 0
      neg sdLevel
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr(" Level reduced by %i dB to avoid distortion."))
      invoke StrLength, addr cText
      lea xcx, cText
      lea xbx, [xcx + sizeof(CHR)*xax]
      invoke wsprintf, xbx, pTrFormat, sdLevel
    .endif
    xor ebx, ebx                                        ;First band that is not possible
    .while ebx < EQ_BANDS
      lea xcx, EqBands
      mov eax, [xcx + sizeof(DWORD)*xbx]
      lea eax, [eax + 2*eax]
      .break .if eax > [xdi].dEqRate
      inc ebx
    .endw
    .if ebx < EQ_BANDS
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr(" No effect from %u Hz up with this station."))
      invoke StrLength, addr cText
      lea xcx, cText
      lea xdx, [xcx + sizeof(CHR)*xax]
      lea xcx, EqBands
      mov eax, [xcx + sizeof(DWORD)*xbx]
      mov xbx, xdx
      invoke wsprintf, xbx, pTrFormat, eax
    .endif
  .endif
  assume xdi:NOTHING
  invoke GetDlgItemText, [xsi].hWnd, IDC_EQ_STATUS, addr cOld, lengthof(cOld)
  invoke StrComp, addr cOld, addr cText
  .if eax != 0
    invoke SetDlgItemText, [xsi].hWnd, IDC_EQ_STATUS, addr cText
  .endif
MethodEnd
