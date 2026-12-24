; ==================================================================================================
; Title:      NetComHttpServer_Settings.inc
; Author:     G. Friedrich
; Version:    See NetComHttpServer.asm
; Purpose:    Settings of the server, stored in an INI file next to the executable, and the
;             dialog to change them.
; ==================================================================================================


SET_MAX_NAME          equ   65                          ;CHRs incl. ZTC (limit of a common name)

SETTINGS struct
  bHttp               DWORD       ?                     ;HTTP enabled
  dHttpPort           DWORD       ?
  bHttps              DWORD       ?                     ;HTTPS enabled
  dHttpsPort          DWORD       ?
  bLocalOnly          DWORD       ?                     ;Only this PC can connect
  dTimeout            DWORD       ?                     ;Close idle connections after n seconds
  bAutoStart          DWORD       ?                     ;Start the server with the application
  bLogin              DWORD       ?                     ;Login required
  cFolder             CHR         MAX_PATH dup(?)       ;Relative to the executable or absolute
  cCertName           CHR         SET_MAX_NAME dup(?)   ;Certificate for this name, "" = test certificate
  cUser               CHR         LOGIN_USER_LEN dup(?)
  cLogin              CHR         LOGIN_TEXT_LEN dup(?) ;Salt and hash, see LoginCreate. "" = none
SETTINGS ends
PSETTINGS typedef ptr SETTINGS

SET_MIN_TIMEOUT       equ   5
SET_MAX_TIMEOUT       equ   400                         ;Limit of NetComSupervisor (DWORD, 100 ns)

Object SettingsDlg,, DialogModal
  RedefineMethod    CtlsSet
  RedefineMethod    Init,             POINTER, HWND
  RedefineMethod    OnCommand,        WPARAM, LPARAM
  StaticMethod      CtlsRead
  StaticMethod      PickFolder
  StaticMethod      ReadLogin

  DefineVariable    Work,             SETTINGS,     {}      ;Working copy
  DefineVariable    bAccepted,        DWORD,        FALSE   ;Closed with OK
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.data?
  Settings            SETTINGS    <>                    ;Active settings
  cIniFile            CHR         MAX_PATH dup(?)
  cAppFolder          CHR         MAX_PATH dup(?)       ;Folder of the executable, without "\"

.const
  CStr szIniSection, "Settings"
  CStrW wCueTestCert, "(test certificate)"              ;EM_SETCUEBANNER needs WIDE strings
  CStrW wCueUnchanged, "(not changed)"

.code

IniRead macro Field:req, Key:req
  invoke GetPrivateProfileInt, offset szIniSection, $OfsCStr(Key), Settings.Field, offset cIniFile
  mov Settings.Field, eax
endm

IniReadText macro Field:req, Key:req, Default:req
  invoke GetPrivateProfileString, offset szIniSection, $OfsCStr(Key), $OfsCStr(Default), \
                                  offset Settings.Field, lengthof SETTINGS.Field, offset cIniFile
endm

IniWriteText macro Field:req, Key:req
  invoke WritePrivateProfileString, offset szIniSection, $OfsCStr(Key), offset Settings.Field, \
                                    offset cIniFile
endm

IniWrite macro Field:req, Key:req
  invoke udword2dec, addr cBuffer, Settings.Field
  invoke WritePrivateProfileString, offset szIniSection, $OfsCStr(Key), addr cBuffer, offset cIniFile
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  SettingsLoad
; Purpose:    Loads the settings. Values missing in the INI file get their default.
; Arguments:  None.
; Return:     Nothing.

SettingsLoad proc
  invoke GetModuleFileName, NULL, offset cIniFile, MAX_PATH - 5
  invoke StrCopy, offset cAppFolder, offset cIniFile
  invoke PathRemoveFileSpec, offset cAppFolder
  invoke PathRenameExtension, offset cIniFile, $OfsCStr(".ini")

  mov Settings.bHttp, TRUE
  mov Settings.dHttpPort, 8080
  mov Settings.bHttps, TRUE
  mov Settings.dHttpsPort, 8443
  mov Settings.bLocalOnly, TRUE
  mov Settings.dTimeout, 30
  mov Settings.bAutoStart, TRUE
  mov Settings.bLogin, FALSE
  IniRead bHttp,      "HTTP"
  IniRead dHttpPort,  "HTTPPort"
  IniRead bHttps,     "HTTPS"
  IniRead dHttpsPort, "HTTPSPort"
  IniRead bLocalOnly, "LocalOnly"
  IniRead dTimeout,   "IdleTimeout"
  IniRead bAutoStart, "AutoStart"
  IniRead bLogin,     "Login"
  IniReadText cFolder,   "Folder", "www"
  IniReadText cCertName, "CertificateName", ""
  IniReadText cUser,     "User", ""
  IniReadText cLogin,    "PasswordHash", ""

  .if Settings.dTimeout < SET_MIN_TIMEOUT
    mov Settings.dTimeout, SET_MIN_TIMEOUT
  .elseif Settings.dTimeout > SET_MAX_TIMEOUT
    mov Settings.dTimeout, SET_MAX_TIMEOUT
  .endif
  ret
SettingsLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SettingsSave
; Purpose:    Writes the settings into the INI file.
; Arguments:  None.
; Return:     Nothing.

SettingsSave proc
  local cBuffer[UDWORD2DEC_MAX_CHARS + 1]:CHR

  IniWrite bHttp,      "HTTP"
  IniWrite dHttpPort,  "HTTPPort"
  IniWrite bHttps,     "HTTPS"
  IniWrite dHttpsPort, "HTTPSPort"
  IniWrite bLocalOnly, "LocalOnly"
  IniWrite dTimeout,   "IdleTimeout"
  IniWrite bAutoStart, "AutoStart"
  IniWrite bLogin,     "Login"
  IniWriteText cFolder,   "Folder"
  IniWriteText cCertName, "CertificateName"
  IniWriteText cUser,     "User"
  IniWriteText cLogin,    "PasswordHash"
  ret
SettingsSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SettingsGetFolder
; Purpose:    Returns the full path of a web folder.
; Arguments:  Arg1: -> Buffer (MAX_PATH characters).
;             Arg2: -> Folder, relative to the executable or absolute.
; Return:     eax = TRUE if it exists, otherwise FALSE.

SettingsGetFolder proc pBuffer:PSTRING, pFolder:PSTRING
  mov xax, pBuffer
  mov CHR ptr [xax], 0
  mov xax, pFolder
  .if CHR ptr [xax] == 0
    xor eax, eax
    ret
  .endif
  invoke PathCombine, pBuffer, offset cAppFolder, pFolder
  .if xax != NULL
    invoke PathIsDirectory, pBuffer
    .if eax != FALSE
      mov eax, TRUE
    .endif
  .endif
  ret
SettingsGetFolder endp


; ==================================================================================================
;    SettingsDlg implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     SettingsDlg.Init
; Purpose:    Initializes the dialog with a copy of the active settings.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     Nothing.

Method SettingsDlg.Init, uses xsi, pOwner:POINTER, hParent:HWND
  SetObject xsi
  ACall xsi.Init, pOwner, hParent, IDD_SETTINGS
  invoke MemClone, addr [xsi].Work, offset Settings, sizeof SETTINGS
  mov [xsi].bAccepted, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SettingsDlg.CtlsSet
; Purpose:    Shows the settings.
; Arguments:  None.
; Return:     Nothing.

Method SettingsDlg.CtlsSet, uses xsi
  SetObject xsi
  invoke CheckDlgButton, [xsi].hWnd, IDC_SET_HTTP, [xsi].Work.bHttp
  invoke SetDlgItemInt, [xsi].hWnd, IDC_SET_HTTPPORT, [xsi].Work.dHttpPort, FALSE
  invoke CheckDlgButton, [xsi].hWnd, IDC_SET_HTTPS, [xsi].Work.bHttps
  invoke SetDlgItemInt, [xsi].hWnd, IDC_SET_HTTPSPORT, [xsi].Work.dHttpsPort, FALSE
  invoke SetDlgItemText, [xsi].hWnd, IDC_SET_FOLDER, addr [xsi].Work.cFolder
  invoke CheckDlgButton, [xsi].hWnd, IDC_SET_LOCAL, [xsi].Work.bLocalOnly
  invoke SetDlgItemInt, [xsi].hWnd, IDC_SET_TIMEOUT, [xsi].Work.dTimeout, FALSE
  invoke CheckDlgButton, [xsi].hWnd, IDC_SET_AUTOSTART, [xsi].Work.bAutoStart
  invoke SetDlgItemText, [xsi].hWnd, IDC_SET_CERTNAME, addr [xsi].Work.cCertName
  invoke CheckDlgButton, [xsi].hWnd, IDC_SET_LOGIN, [xsi].Work.bLogin
  invoke SetDlgItemText, [xsi].hWnd, IDC_SET_USER, addr [xsi].Work.cUser
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_CERTNAME, EM_SETLIMITTEXT, SET_MAX_NAME - 1, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_USER, EM_SETLIMITTEXT, LOGIN_USER_LEN - 1, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_PASSWORD, EM_SETLIMITTEXT, LOGIN_PASS_LEN - 1, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_CERTNAME, EM_SETCUEBANNER, TRUE, \
                             offset wCueTestCert
  .if [xsi].Work.cLogin != 0
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_PASSWORD, EM_SETCUEBANNER, TRUE, \
                               offset wCueUnchanged
  .endif
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_FOLDER, EM_SETLIMITTEXT, MAX_PATH - 1, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_HTTPPORT, EM_SETLIMITTEXT, 5, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_HTTPSPORT, EM_SETLIMITTEXT, 5, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_SET_TIMEOUT, EM_SETLIMITTEXT, 3, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SettingsDlg.CtlsRead
; Purpose:    Reads and checks the controls.
; Arguments:  None.
; Return:     eax = TRUE if all values are valid. Otherwise a message is shown and the control with
;                   the wrong value gets the focus.

Method SettingsDlg.CtlsRead, uses xbx xsi
  local cPath[MAX_PATH]:CHR, pText:PSTRING, bValid:DWORD

  SetObject xsi
  mov [xsi].Work.bHttp, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_SET_HTTP))
  mov [xsi].Work.bHttps, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_SET_HTTPS))
  mov [xsi].Work.bLocalOnly, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_SET_LOCAL))
  mov [xsi].Work.bAutoStart, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_SET_AUTOSTART))
  mov [xsi].Work.dHttpPort, $32($invoke(GetDlgItemInt, [xsi].hWnd, IDC_SET_HTTPPORT, NULL, FALSE))
  mov [xsi].Work.dHttpsPort, $32($invoke(GetDlgItemInt, [xsi].hWnd, IDC_SET_HTTPSPORT, NULL, FALSE))
  mov [xsi].Work.dTimeout, $32($invoke(GetDlgItemInt, [xsi].hWnd, IDC_SET_TIMEOUT, NULL, FALSE))
  mov [xsi].Work.bLogin, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_SET_LOGIN))
  invoke GetDlgItemText, [xsi].hWnd, IDC_SET_FOLDER, addr [xsi].Work.cFolder, MAX_PATH
  invoke GetDlgItemText, [xsi].hWnd, IDC_SET_CERTNAME, addr [xsi].Work.cCertName, SET_MAX_NAME
  invoke GetDlgItemText, [xsi].hWnd, IDC_SET_USER, addr [xsi].Work.cUser, LOGIN_USER_LEN

  xor ebx, ebx                                          ;ebx = ID of the wrong control
  mov eax, [xsi].Work.dHttpPort
  .if eax == 0 || eax > 65535
    mov ebx, IDC_SET_HTTPPORT
    c2m pText, $OfsCStr("The port must be a number from 1 to 65535."), xax
  .elseif eax == [xsi].Work.dHttpsPort
    mov ebx, IDC_SET_HTTPSPORT
    c2m pText, $OfsCStr("HTTP and HTTPS need different ports."), xax
  .endif
  mov eax, [xsi].Work.dHttpsPort
  .if ebx == 0 && (eax == 0 || eax > 65535)
    mov ebx, IDC_SET_HTTPSPORT
    c2m pText, $OfsCStr("The port must be a number from 1 to 65535."), xax
  .endif
  mov eax, [xsi].Work.bHttp
  or eax, [xsi].Work.bHttps
  .if ebx == 0 && eax == 0
    mov ebx, IDC_SET_HTTP
    c2m pText, $OfsCStr("Select HTTP, HTTPS or both."), xax
  .endif
  mov eax, [xsi].Work.dTimeout
  .if ebx == 0 && (eax < SET_MIN_TIMEOUT || eax > SET_MAX_TIMEOUT)
    mov ebx, IDC_SET_TIMEOUT
    c2m pText, $OfsCStr("The time must be from 5 to 400 seconds."), xax
  .endif
  .if ebx == 0
    invoke SettingsGetFolder, addr cPath, addr [xsi].Work.cFolder
    .if eax == FALSE
      mov ebx, IDC_SET_FOLDER
      c2m pText, $OfsCStr("This folder doesn't exist."), xax
    .endif
  .endif

  .if ebx == 0
    OCall xsi.ReadLogin
    mov ebx, eax
    mov pText, xdx
  .endif

  mov bValid, TRUE
  .if ebx == 0
    .if [xsi].Work.bLocalOnly == FALSE && [xsi].Work.bLogin == FALSE
      invoke MessageBox, [xsi].hWnd, \
             $OfsCStr("Everybody who can reach this PC over the network can read the web folder, ", \
                      "because no login is required. Continue?"), \
             offset szAppTitle, MB_YESNO or MB_ICONEXCLAMATION or MB_DEFBUTTON2
      .if eax != IDYES
        mov bValid, FALSE
      .endif
    .endif
  .else
    mov bValid, FALSE
    invoke MessageBox, [xsi].hWnd, pText, offset szAppTitle, MB_OK or MB_ICONEXCLAMATION
    invoke GetDlgItem, [xsi].hWnd, ebx
    invoke SetFocus, xax
  .endif
  mov eax, bValid
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SettingsDlg.ReadLogin
; Purpose:    Checks user and password. A new password is stored as hash in Work.cLogin.
; Arguments:  None.
; Return:     eax = 0 if succeeded, otherwise the ID of the control with the wrong value.
;             xdx -> Message.

Method SettingsDlg.ReadLogin, uses xbx xdi xsi
  local cPassword[LOGIN_PASS_LEN]:CHR

  SetObject xsi
  xor edi, edi
  xor ebx, ebx                                          ;xbx -> message
  invoke StrComp, addr [xsi].Work.cUser, offset Settings.cUser
  .if eax != 0
    mov [xsi].Work.cLogin, 0                            ;The hash includes the user
  .endif

  invoke GetDlgItemText, [xsi].hWnd, IDC_SET_PASSWORD, addr cPassword, LOGIN_PASS_LEN
  .if [xsi].Work.bLogin != FALSE || cPassword != 0
    invoke StrLScan, addr [xsi].Work.cUser, ':'
    .if [xsi].Work.cUser == 0 || xax != NULL
      mov edi, IDC_SET_USER
      lea xbx, $CStr("The login needs a user name without colon.")
    .elseif cPassword != 0
      invoke StrLength, addr cPassword
      .if eax < LOGIN_MIN_PASS
        mov edi, IDC_SET_PASSWORD
        lea xbx, $CStr("The password needs at least 12 characters.")
      .else
        invoke LoginCreate, addr [xsi].Work.cLogin, addr [xsi].Work.cUser, addr cPassword
        .if eax == FALSE
          mov [xsi].Work.cLogin, 0
          mov edi, IDC_SET_PASSWORD
          lea xbx, $CStr("The password can't be stored.")
        .endif
      .endif
    .elseif [xsi].Work.cLogin == 0
      mov edi, IDC_SET_PASSWORD
      lea xbx, $CStr("Enter the password of this user.")
    .endif
  .endif
  invoke MemZero, addr cPassword, sizeof cPassword
  mov xdx, xbx
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SettingsDlg.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method SettingsDlg.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if ax == IDOK
    OCall xsi.CtlsRead
    .if eax != FALSE
      mov [xsi].bAccepted, TRUE
      OCall xsi.DestroyDialog, wParam
    .endif
    xor eax, eax
  .elseif ax == IDCANCEL
    OCall xsi.DestroyDialog, wParam
    xor eax, eax
  .elseif ax == IDC_SET_BROWSE
    OCall xsi.PickFolder
    xor eax, eax
  .else
    mov eax, 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SettingsDlg.PickFolder
; Purpose:    Lets the user pick the web folder.
; Arguments:  None.
; Return:     Nothing.

Method SettingsDlg.PickFolder, uses xsi
  local pIFODlg:POINTER, pIShellItem:POINTER, pDirName:POINTER

  SetObject xsi
  invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, \
                           offset IID_IFileOpenDialog, addr pIFODlg
  .if SUCCEEDED(eax)
    ICall pIFODlg::IFileOpenDialog.SetOptions, FOS_PICKFOLDERS or FOS_PATHMUSTEXIST or \
                                               FOS_FORCEFILESYSTEM
    ICall pIFODlg::IFileOpenDialog.Show, [xsi].hWnd
    .if SUCCEEDED(eax)
      m2z pIShellItem
      ICall pIFODlg::IFileOpenDialog.GetResult, addr pIShellItem
      .if SUCCEEDED(eax) && pIShellItem != NULL
        ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDirName
        .if SUCCEEDED(eax)
          invoke SetDlgItemTextW, [xsi].hWnd, IDC_SET_FOLDER, pDirName
          invoke CoTaskMemFree, pDirName
        .endif
        ICall pIShellItem::IShellItem.Release
      .endif
    .endif
    ICall pIFODlg::IFileOpenDialog.Release
  .endif
MethodEnd

endif
