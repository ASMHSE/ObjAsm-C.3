; ==================================================================================================
; Title:      NeoTray.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoTray objects: icon in the notification area of the taskbar.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoTrayClass, "OAC_NeoTray"
else
  externdef szNeoTrayClass:CHR                          ;Defined in the object library
endif

;Options
NTO_MINIMIZE          equ   BIT00                       ;Minimize hides the window, only the icon stays
NTO_CLOSE             equ   BIT01                       ;The close button does the same

;Notifications, WM_NOTIFY with NMHDR to the window of the program. Return TRUE = nothing more to do
NTN_CLICK             equ   -2151                       ;Click or Enter. Otherwise a hidden window comes back
NTN_DBLCLICK          equ   -2152
NTN_CONTEXT           equ   -2153                       ;Right click. Otherwise the menu is shown
NTN_NOTIFYCLICK       equ   -2154                       ;Click on a notification. Otherwise as NTN_CLICK
NTN_HIDE              equ   -2155                       ;The window is hidden now, only the icon stays
NTN_RESTORE           equ   -2156                       ;The window is visible again

NEO_TRAY_TIP          equ   128


; --------------------------------------------------------------------------------------------------
; Object:     NeoTray
; Purpose:    Implement an icon in the notification area of the taskbar, with menu, notifications and a text
;             as icon. The program can hide its window there.
; Notes:      - Init needs the window of the program, that gets WM_COMMAND and WM_NOTIFY. Several icons for one
;               window are possible, each one is an own object with an own ID.
;             - Show shows the icon, Hide removes it. SetIcon and SetTip change it. If the explorer starts
;               again, the icon is added again.
;             - SetText shows a short text instead of an icon, e.g. the CPU load. Up to 3 characters are
;               readable. The size depends on the DPI of the taskbar. Use CLR_DEFAULT to get the text
;               color of the taskbar.
;             - SetMenu sets the menu of the right click, shown by NeoPopupMenu in the colors of the theme. The
;               command goes to the window with WM_COMMAND. Update check marks before with NTN_CONTEXT.
;             - ShowNotification shows a message beside the taskbar. Windows decides if and how long it
;               is visible.
;             - SetOptions: NTO_MINIMIZE and NTO_CLOSE hide the window instead of minimizing or closing it, as
;               long as the icon is visible. Only SC_MINIMIZE and SC_CLOSE of the window are changed, so
;               WM_CLOSE and DestroyWindow still end the program. Use WM_CLOSE for the command Exit, not
;               SC_CLOSE.
;             - A program that starts with the icon only: do not show its window, then call HideWindow.
;             - The program needs Comctl32.lib and Shell32.lib.

Object NeoTray, NeoTrayID, WinPrimer
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND, DWORD
  VirtualMethod     Hide
  VirtualMethod     HideWindow
  VirtualMethod     RestoreWindow
  VirtualMethod     SetIcon,        HICON
  VirtualMethod     SetMenu,        HMENU
  VirtualMethod     SetOptions,     DWORD
  VirtualMethod     SetText,        PSTRING, COLORREF
  VirtualMethod     SetTip,         PSTRING
  VirtualMethod     Show
  VirtualMethod     ShowMenu,       SDWORD, SDWORD
  VirtualMethod     ShowNotification, PSTRING, PSTRING, DWORD
  StaticMethod      Startup
  StaticMethod      SubclassProc,   DWORD, WPARAM, LPARAM, UINT_PTR, DWORD_PTR
  StaticMethod      WndProc,        DWORD, WPARAM, LPARAM

  Private
  StaticMethod      CreateTextIcon
  StaticMethod      Notify,         DWORD
  StaticMethod      OnTray,         WPARAM, LPARAM
  StaticMethod      SendIcon,       DWORD
  PrivateEnd

  DefineVariable    pTheme,         $ObjPtr(NeoTheme), NULL ;NULL = shared theme of the application
  DefineVariable    hParent,        HWND,       0
  DefineVariable    dTrayID,        DWORD,      0
  DefineVariable    dOptions,       DWORD,      0       ;NTO_xxx
  DefineVariable    dVisible,       DWORD,      FALSE   ;The icon is shown
  DefineVariable    dHidden,        DWORD,      FALSE   ;The window is hidden
  DefineVariable    dRestartMsg,    DWORD,      0       ;TaskbarCreated
  DefineVariable    hIcon,          HICON,      0       ;Belongs to the caller
  DefineVariable    hTextIcon,      HICON,      0       ;Belongs to the object
  DefineVariable    hMenu,          HMENU,      0       ;Belongs to the caller
  DefineVariable    dTextColor,     COLORREF,   0
  DefineVariable    cText,          CHR,        8 dup(0) ;Text instead of an icon
  DefineVariable    cTip,           CHR,        NEO_TRAY_TIP dup(0)
ObjectEnd


; ==================================================================================================

if IMPLEMENT

% include &ObjPath&DpiSupport.inc

WM_NEO_TRAY           equ   WM_USER + 220               ;Messages of the icon

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.CreateTextIcon
; Purpose:    Create an icon with the text of SetText.
; Arguments:  None.
; Return:     Nothing.

Method NeoTray.CreateTextIcon, uses xbx xdi xsi
  local BmpInfo:BITMAPINFO, pBits:POINTER, hDC:HDC, hColor:HBITMAP, hMask:HBITMAP, hPrevBmp:HBITMAP
  local LogFnt:LOGFONT, hFont:HFONT, hPrevFont:HFONT, TextSize:POINT, Info:ICONINFO, dSize:DWORD
  local dDpi:DWORD, dColor:COLORREF, dLight:DWORD, dBytes:DWORD, hKey:HKEY, dLength:DWORD, Rct:RECT

  SetObject xsi
  ;Size of the icon on the monitor of the taskbar
  invoke FindWindow, $OfsCStr("Shell_TrayWnd"), NULL
  .if xax == 0
    mov xax, [xsi].hWnd
  .endif
  invoke DpiGetForWindow, xax
  mov dDpi, eax
  invoke DpiGetSystemMetric, SM_CXSMICON, dDpi
  mov dSize, eax

  ;Color of the taskbar text
  m2m dColor, [xsi].dTextColor, eax
  .if eax == CLR_DEFAULT
    m2z dLight
    invoke RegOpenKeyEx, HKEY_CURRENT_USER, \
                         $OfsCStr("Software\Microsoft\Windows\CurrentVersion\Themes\Personalize"), \
                         0, KEY_QUERY_VALUE, addr hKey
    .if eax == ERROR_SUCCESS
      mov dBytes, sizeof(DWORD)
      invoke RegQueryValueEx, hKey, $OfsCStr("SystemUsesLightTheme"), NULL, NULL, addr dLight, addr dBytes
      invoke RegCloseKey, hKey
    .endif
    mov dColor, 0FFFFFFh
    .if dLight != 0
      m2z dColor
    .endif
  .endif

  ;White text on black: the brightness is the opacity
  invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
  mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BmpInfo.bmiHeader.biWidth, dSize, eax
  neg eax
  mov BmpInfo.bmiHeader.biHeight, eax                   ;Top down
  mov BmpInfo.bmiHeader.biPlanes, 1
  mov BmpInfo.bmiHeader.biBitCount, 32
  mov hDC, $invoke(CreateCompatibleDC, 0)
  mov hColor, $invoke(CreateDIBSection, hDC, addr BmpInfo, DIB_RGB_COLORS, addr pBits, 0, 0)
  .if hColor != 0
    mov hPrevBmp, $invoke(SelectObject, hDC, hColor)
    invoke SetBkMode, hDC, TRANSPARENT
    invoke SetTextColor, hDC, 0FFFFFFh
    invoke DpiGetMessageFont, addr LogFnt, dDpi
    mov LogFnt.lfWeight, FW_SEMIBOLD
    mov LogFnt.lfQuality, ANTIALIASED_QUALITY
    mov LogFnt.lfWidth, 0
    mov dLength, $32($invoke(StrLength, addr [xsi].cText))

    ;Biggest font that fits
    mov ebx, dSize
    .while TRUE
      mov eax, ebx
      neg eax
      mov LogFnt.lfHeight, eax
      mov hFont, $invoke(CreateFontIndirect, addr LogFnt)
      mov hPrevFont, $invoke(SelectObject, hDC, hFont)
      invoke GetTextExtentPoint32, hDC, addr [xsi].cText, dLength, addr TextSize
      mov eax, TextSize.x
      .break .if eax <= dSize || ebx <= 6
      invoke SelectObject, hDC, hPrevFont
      invoke DeleteObject, hFont
      dec ebx
    .endw
    ;The font box may be higher than the icon, digits still fit
    mov eax, dSize
    sub eax, TextSize.x
    sar eax, 1
    mov Rct.left, eax
    mov eax, dSize
    sub eax, TextSize.y
    sar eax, 1
    mov Rct.top, eax
    invoke TextOut, hDC, Rct.left, Rct.top, addr [xsi].cText, dLength
    invoke GdiFlush
    invoke SelectObject, hDC, hPrevFont
    invoke DeleteObject, hFont
    invoke SelectObject, hDC, hPrevBmp

    ;COLORREF => BGR
    mov eax, dColor
    bswap eax
    shr eax, 8
    mov edx, eax
    mov xdi, pBits
    mov eax, dSize
    imul eax, eax
    mov ecx, eax
    .while ecx != 0
      mov eax, [xdi]
      and eax, 0FF00h                                   ;Green, there is no ClearType
      shl eax, 16
      or eax, edx
      mov [xdi], eax
      add xdi, 4
      dec ecx
    .endw

    mov ebx, dSize
    mov hMask, $invoke(CreateBitmap, ebx, ebx, 1, 1, NULL)
    mov Info.fIcon, TRUE
    m2z Info.xHotspot
    m2z Info.yHotspot
    m2m Info.hbmMask, hMask, xax
    m2m Info.hbmColor, hColor, xax
    mov xbx, $invoke(CreateIconIndirect, addr Info)
    invoke DeleteObject, hMask
    invoke DeleteObject, hColor
    mov xdi, [xsi].hTextIcon
    mov [xsi].hTextIcon, xbx
    .if [xsi].dVisible != FALSE
      OCall xsi.SendIcon, NIM_MODIFY
    .endif
    .if xdi != 0
      invoke DestroyIcon, xdi                           ;Not used any more
    .endif
  .endif
  invoke DeleteDC, hDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.Done
; Purpose:    Remove the icon and finalize the object. A hidden window stays hidden.
; Arguments:  None.
; Return:     Nothing.

Method NeoTray.Done, uses xsi
  SetObject xsi
  OCall xsi.Hide
  OCall xsi.SetOptions, 0
  .if [xsi].hWnd != 0
    invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, NULL
    invoke DestroyWindow, [xsi].hWnd
  .endif
  .if [xsi].hTextIcon != 0
    invoke DestroyIcon, [xsi].hTextIcon
    m2z [xsi].hTextIcon
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.Hide
; Purpose:    Remove the icon. A hidden window comes back, otherwise it could not be reached.
; Arguments:  None.
; Return:     Nothing.

Method NeoTray.Hide, uses xsi
  SetObject xsi
  .if [xsi].dVisible != FALSE
    OCall xsi.SendIcon, NIM_DELETE
    m2z [xsi].dVisible
    .if [xsi].dHidden != FALSE
      invoke IsWindow, [xsi].hParent
      .if eax != FALSE
        OCall xsi.RestoreWindow
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.HideWindow
; Purpose:    Hide the window of the program, only the icon stays.
; Arguments:  None.
; Return:     Nothing.

Method NeoTray.HideWindow, uses xsi
  SetObject xsi
  .if [xsi].dVisible != FALSE && [xsi].dHidden == FALSE
    mov [xsi].dHidden, TRUE
    invoke ShowWindow, [xsi].hParent, SW_HIDE
    OCall xsi.Notify, NTN_HIDE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.Init
; Purpose:    Create the hidden window that gets the messages of the icon.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window HANDLE of the program.
;             Arg3: ID of the icon.
; Return:     Nothing.

Method NeoTray.Init, uses xsi, pOwner:POINTER, hProgWnd:HWND, dID:DWORD
  SetObject xsi
  m2m [xsi].hParent, hProgWnd, xax
  m2m [xsi].dTrayID, dID, eax
  ;Not a message-only window, that would not get TaskbarCreated
  invoke CreateWindowEx, WS_EX_TOOLWINDOW, offset szNeoTrayClass, NULL, WS_POPUP, \
                         0, 0, 0, 0, 0, 0, hInstance, NULL
  ACall xsi.Init, pOwner, xax
  invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, xsi
  mov [xsi].dRestartMsg, $32($invoke(RegisterWindowMessage, $OfsCStr("TaskbarCreated")))
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.Notify
; Purpose:    Send a notification to the window of the program.
; Arguments:  Arg1: NTN_xxx.
; Return:     eax = Result.

Method NeoTray.Notify, uses xsi, dCode:DWORD
  local Header:NMHDR

  SetObject xsi
  m2m Header.hwndFrom, [xsi].hWnd, xax
  mov eax, [xsi].dTrayID
  mov Header.idFrom, xax
  m2m Header.code, dCode, eax
  invoke SendMessage, [xsi].hParent, WM_NOTIFY, Header.idFrom, addr Header
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.OnTray
; Purpose:    Process a message of the icon.
; Arguments:  Arg1: Position on the screen.
;             Arg2: Message and ID of the icon.
; Return:     Nothing.

Method NeoTray.OnTray, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx ebx, lParam.DOUBLEWORD.LoWrd
  .if ebx == NIN_SELECT || ebx == NIN_SELECT + 1 || ebx == NIN_BALLOONUSERCLICK ;+ 1 = NIN_KEYSELECT
    xor eax, eax
    .if ebx == NIN_BALLOONUSERCLICK
      OCall xsi.Notify, NTN_NOTIFYCLICK
    .endif
    .if eax == FALSE
      OCall xsi.Notify, NTN_CLICK
    .endif
    .if eax == FALSE && [xsi].dHidden != FALSE
      OCall xsi.RestoreWindow
    .endif
  .elseif ebx == WM_LBUTTONDBLCLK
    OCall xsi.Notify, NTN_DBLCLICK
  .elseif ebx == WM_CONTEXTMENU
    OCall xsi.Notify, NTN_CONTEXT
    .if eax == FALSE
      movsx ecx, SWORD ptr wParam
      movsx ebx, SWORD ptr wParam[2]
      mov eax, ecx
      OCall xsi.ShowMenu, eax, ebx                      ;Last call, the command can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.RestoreWindow
; Purpose:    Show the window of the program again and activate it.
; Arguments:  None.
; Return:     Nothing.

Method NeoTray.RestoreWindow, uses xsi
  SetObject xsi
  m2z [xsi].dHidden
  invoke ShowWindow, [xsi].hParent, SW_SHOW
  invoke IsIconic, [xsi].hParent
  .if eax != FALSE
    invoke ShowWindow, [xsi].hParent, SW_RESTORE
  .endif
  invoke SetForegroundWindow, [xsi].hParent
  invoke GetForegroundWindow
  .if xax != [xsi].hParent
    ;Windows can refuse it, e.g. after a click on a notification: put it at least above the other windows
    invoke GetWindowLongPtr, [xsi].hParent, GWL_EXSTYLE
    .ifBitClr eax, WS_EX_TOPMOST
      invoke SetWindowPos, [xsi].hParent, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE
      invoke SetWindowPos, [xsi].hParent, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE
    .endif
  .endif
  OCall xsi.Notify, NTN_RESTORE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.SendIcon
; Purpose:    Add, change or remove the icon.
; Arguments:  Arg1: NIM_xxx.
; Return:     eax = TRUE if succeeded.

Method NeoTray.SendIcon, uses xbx xsi, dMessage:DWORD
  local Data:NOTIFYICONDATA

  SetObject xsi
  invoke MemZero, addr Data, sizeof(NOTIFYICONDATA)
  mov Data.cbSize, sizeof(NOTIFYICONDATA)
  m2m Data.hWnd, [xsi].hWnd, xax
  m2m Data.uID, [xsi].dTrayID, eax
  mov Data.uFlags, NIF_MESSAGE or NIF_ICON or NIF_TIP or 80h ;NIF_SHOWTIP
  mov Data.uCallbackMessage, WM_NEO_TRAY
  mov xax, [xsi].hTextIcon
  .if xax == 0
    mov xax, [xsi].hIcon
  .endif
  mov Data.hIcon, xax
  invoke StrCCopy, addr Data.szTip, addr [xsi].cTip, NEO_TRAY_TIP - 1
  mov ebx, $32($invoke(Shell_NotifyIcon, dMessage, addr Data))
  .if ebx != FALSE && dMessage == NIM_ADD
    mov Data.uVersion, 4                                ;NOTIFYICON_VERSION_4
    invoke Shell_NotifyIcon, NIM_SETVERSION, addr Data
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.SetIcon
; Purpose:    Show another icon. A text of SetText is removed.
; Arguments:  Arg1: Icon HANDLE, it belongs to the caller.
; Return:     Nothing.

Method NeoTray.SetIcon, uses xbx xsi, hNewIcon:HICON
  SetObject xsi
  m2m [xsi].hIcon, hNewIcon, xax
  mov xbx, [xsi].hTextIcon
  m2z [xsi].hTextIcon
  mov CHR ptr [xsi].cText, 0
  .if [xsi].dVisible != FALSE
    OCall xsi.SendIcon, NIM_MODIFY
  .endif
  .if xbx != 0
    invoke DestroyIcon, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.SetMenu
; Purpose:    Set the menu of the right click.
; Arguments:  Arg1: Menu HANDLE of a popup menu or 0. It belongs to the caller.
; Return:     Nothing.

Method NeoTray.SetMenu,, hNewMenu:HMENU
  SetObject xcx
  m2m [xcx].hMenu, hNewMenu, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.SetOptions
; Purpose:    Hide the window instead of minimizing or closing it.
; Arguments:  Arg1: NTO_xxx.
; Return:     Nothing.

Method NeoTray.SetOptions, uses xsi, dNewOptions:DWORD
  SetObject xsi
  m2m [xsi].dOptions, dNewOptions, eax
  invoke IsWindow, [xsi].hParent
  .if eax != FALSE
    .if [xsi].dOptions != 0
      invoke SetWindowSubclass, [xsi].hParent, $MethodAddr(NeoTray.SubclassProc), xsi, xsi
    .else
      invoke RemoveWindowSubclass, [xsi].hParent, $MethodAddr(NeoTray.SubclassProc), xsi
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.SetText
; Purpose:    Show a short text instead of an icon.
; Arguments:  Arg1: -> Text, up to 7 characters. NULL = show the icon again.
;             Arg2: Color or CLR_DEFAULT.
; Return:     Nothing.

Method NeoTray.SetText, uses xsi, pText:PSTRING, dColor:COLORREF
  SetObject xsi
  mov xax, pText
  .if xax == NULL || CHR ptr [xax] == 0
    OCall xsi.SetIcon, [xsi].hIcon
  .else
    invoke StrCCopy, addr [xsi].cText, pText, 7
    m2m [xsi].dTextColor, dColor, eax
    OCall xsi.CreateTextIcon
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.SetTip
; Purpose:    Set the text of the tooltip.
; Arguments:  Arg1: -> Text, up to 127 characters. It is copied.
; Return:     Nothing.

Method NeoTray.SetTip, uses xsi, pText:PSTRING
  SetObject xsi
  mov CHR ptr [xsi].cTip, 0
  .if pText != NULL
    invoke StrCCopy, addr [xsi].cTip, pText, NEO_TRAY_TIP - 1
  .endif
  .if [xsi].dVisible != FALSE
    OCall xsi.SendIcon, NIM_MODIFY
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.Show
; Purpose:    Show the icon.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

Method NeoTray.Show, uses xsi
  SetObject xsi
  mov eax, TRUE
  .if [xsi].dVisible == FALSE
    OCall xsi.SendIcon, NIM_ADD
    mov [xsi].dVisible, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.ShowMenu
; Purpose:    Show the menu and send the command to the window.
; Arguments:  Arg1: X position on the screen.
;             Arg2: Y position on the screen.
; Return:     Nothing. The object can be destroyed.

Method NeoTray.ShowMenu, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local hTarget:HWND

  SetObject xsi
  .if [xsi].hMenu != 0
    m2m hTarget, [xsi].hParent, xax
    mov xbx, [xsi].pTheme
    .if xbx == NULL
      lea xbx, $ObjTmpl(NeoTheme)
    .endif
    invoke SetForegroundWindow, [xsi].hWnd              ;Otherwise a click beside it does not close the menu
    DCall [xsi].hWnd::NeoPopupMenu.Track, xbx, [xsi].hMenu, sdX, sdY
    mov ebx, eax
    invoke PostMessage, [xsi].hWnd, WM_NULL, 0, 0
    .if ebx != 0
      and ebx, 0FFFFh
      invoke PostMessage, hTarget, WM_COMMAND, xbx, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.ShowNotification
; Purpose:    Show a message beside the taskbar.
; Arguments:  Arg1: -> Title, up to 63 characters.
;             Arg2: -> Text, up to 255 characters.
;             Arg3: NIIF_NONE, NIIF_INFO, NIIF_WARNING, NIIF_ERROR, also NIIF_NOSOUND.
; Return:     eax = TRUE if succeeded. Windows can still suppress it.

Method NeoTray.ShowNotification, uses xsi, pTitle:PSTRING, pText:PSTRING, dFlags:DWORD
  local Data:NOTIFYICONDATA

  SetObject xsi
  xor eax, eax
  .if [xsi].dVisible != FALSE
    invoke MemZero, addr Data, sizeof(NOTIFYICONDATA)
    mov Data.cbSize, sizeof(NOTIFYICONDATA)
    m2m Data.hWnd, [xsi].hWnd, xax
    m2m Data.uID, [xsi].dTrayID, eax
    mov Data.uFlags, NIF_INFO
    m2m Data.dwInfoFlags, dFlags, eax
    invoke StrCCopy, addr Data.szInfoTitle, pTitle, 63
    invoke StrCCopy, addr Data.szInfo, pText, 255
    invoke Shell_NotifyIcon, NIM_MODIFY, addr Data
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoTray.Startup
  local WC:WNDCLASSEX

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov xax, $MethodAddr(NeoTray.WndProc)
  mov WC.lpfnWndProc, xax
  m2m WC.hInstance, hInstance, xax
  c2m WC.lpszClassName, offset szNeoTrayClass, xax
  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.SubclassProc
; Purpose:    Subclass procedure of the window of the program. pSelf is its HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Arg4: Subclass ID.
;             Arg5: -> NeoTray.
; Return:     xax = Result of the message.

Method NeoTray.SubclassProc, uses xsi, dMessage:DWORD, wParam:WPARAM, lParam:LPARAM, \
                             xSubclassID:UINT_PTR, pTray:DWORD_PTR
  mov xsi, pTray
  .if dMessage == WM_SYSCOMMAND
    mov eax, DWORD ptr wParam
    and eax, 0FFF0h
    xor ecx, ecx
    .if eax == SC_MINIMIZE
      mov ecx, NTO_MINIMIZE
    .elseif eax == SC_CLOSE
      mov ecx, NTO_CLOSE
    .endif
    and ecx, [xsi].$Obj(NeoTray).dOptions
    .if ecx != 0 && [xsi].$Obj(NeoTray).dVisible != FALSE
      OCall xsi::NeoTray.HideWindow
      xor eax, eax
      ExitMethod
    .endif
  .elseif dMessage == WM_NCDESTROY
    invoke RemoveWindowSubclass, HWND ptr pSelf, $MethodAddr(NeoTray.SubclassProc), xSubclassID
  .endif
  invoke DefSubclassProc, HWND ptr pSelf, dMessage, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTray.WndProc
; Purpose:    Window procedure of the hidden window. pSelf is its HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoTray.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  mov xsi, $invoke(GetWindowLongPtr, HWND ptr pSelf, GWLP_USERDATA)
  .if xsi != NULL
    mov eax, uMsg
    .if eax == WM_NEO_TRAY
      OCall xsi::NeoTray.OnTray, wParam, lParam
      xor eax, eax
      ExitMethod
    .elseif eax == [xsi].$Obj(NeoTray).dRestartMsg && eax != 0
      .if [xsi].$Obj(NeoTray).dVisible != FALSE         ;The explorer has started again
        OCall xsi::NeoTray.SendIcon, NIM_ADD
      .endif
      xor eax, eax
      ExitMethod
    .elseif eax == WM_SETTINGCHANGE || eax == WM_DISPLAYCHANGE
      .if [xsi].$Obj(NeoTray).hTextIcon != 0            ;Color or size of the taskbar can be new
        OCall xsi::NeoTray.CreateTextIcon
      .endif
    .endif
  .endif
  invoke DefWindowProc, HWND ptr pSelf, uMsg, wParam, lParam
MethodEnd

endif
