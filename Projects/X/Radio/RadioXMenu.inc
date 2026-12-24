; ==================================================================================================
; Title:      RadioXMenu.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm RadioXMenu object: XMenu with the icons of Radio.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The menus are in Radio.rc, in the syntax of XMenu: icon index, "|", text, "~", shortcut.
;               The icon index is the position in the image list, see LoadIcons.
;             - The state of the items is set by Application.OnInitMenuPopup.
;             - Differences to XMenu:
;                 - Texts and icons can change when a menu opens (Play or Stop), see SetItem.
;                 - Alt and a letter that is not in the menu bar goes to the application first.
;                 - WM_DRAWITEM of the controls goes to the main window with its own lParam. XMenu C.1.3
;                   passes a wrong pointer (the content of xbx).
;                 - Separators without a text are lower.
;                 - Screen readers get the text without the syntax of XMenu, see SetTexts.
;                 - The texts are translated when a menu opens, see Translate.
;                 - Access letters that are not Latin work, too.
;                 - The icons are loaded in the size for the DPI. Dark menus, for example in a high
;                   contrast theme, get icons with light shapes.
; ==================================================================================================


RXM_ICONS         equ   24                              ;Icons of each set
RXM_ICON_SIZE     equ   16                              ;Pixels at 96 DPI
RXM_SEPARATOR     equ   9                               ;Height at 96 DPI
RXM_TIMER         equ   100                             ;Timer ID, the main window has 1 to 6
RXM_PAINT_TIME    equ   150                             ;ms
RXM_PAINTS        equ   3                               ;Together longer than the fade effect of Windows
RXM_FIRST_ID      equ   1000                            ;All menu items have IDs from here
RXM_KEYS          equ   128

;Icon indices used by the program. The others are only in Radio.rc
RXI_PLAY          equ   0
RXI_STOP          equ   1
RXI_FIND_STATIONS equ   3
RXI_COMPACT       equ   17
RXI_FULL          equ   18
RXI_TIMER         equ   20
RXI_SOUND         equ   9                               ;Loudspeaker, also the icon of "Output"
RXI_MUTE          equ   22

% include &ObjPath&DpiSupport.inc

; --------------------------------------------------------------------------------------------------
; Object:     RadioXMenu
; Purpose:    Menu bar and context menus of the main window.

Object RadioXMenu,, XMenu
  RedefineMethod    Done
  StaticMethod      LoadIcons
  StaticMethod      SetItem,          HMENU, DWORD, PSTRING, PSTRING, DWORD ;Menu, ID, -> text, -> shortcut, icon
  StaticMethod      SetKind,          HMENU, DWORD, DWORD             ;Menu, ID, MENU_TYPE_xxx
  StaticMethod      SetTexts,         HMENU, DWORD                    ;Menu, TRUE = syntax of XMenu
  StaticMethod      Prepare,          HMENU                             ;Convert and translate the popup menus
  StaticMethod      PrepareAll
  StaticMethod      SetBar                                            ;Translate the menu bar
  StaticMethod      Translate,        HMENU
  StaticMethod      SetAllTexts                                       ;In the syntax of XMenu
  StaticMethod      Setup,            POINTER, HWND                   ;-> Owner, main window

  RedefineMethod    OnDpiChanged,     WPARAM, LPARAM
  RedefineMethod    OnDrawItem,       WPARAM, LPARAM
  RedefineMethod    OnInitMenuPopup,  WPARAM, LPARAM
  VirtualEvent      OnEnterIdle,      WM_ENTERIDLE                      ;Paints a new popup menu again
  VirtualEvent      OnTimer,          WM_TIMER
  RedefineMethod    OnMenuChar,       WPARAM, LPARAM
  RedefineMethod    OnSettingChange,  WPARAM, LPARAM
  RedefineMethod    OnSysColorChange, WPARAM, LPARAM

  DefineVariable    hContext,         HMENU,      0     ;Context menus. XMenu keeps data for each item, so
                                                        ;  they are loaded only once
  DefineVariable    hPainted,         HWND,       0                     ;Last popup window that was painted again
  DefineVariable    dPaints,          DWORD,      0                     ;Number of times, see OnTimer
  DefineVariable    wTexts,           WORD,       RXM_KEYS dup(0) ;Number of the text and of the shortcut
  DefineVariable    wKeys,            WORD,       RXM_KEYS dup(0) ;  of each ID, 0FFFFh = not translated
  Embed             Icons,            MaskedImageList
ObjectEnd

RxText            proto :POINTER, :POINTER

.code
; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.Done
; Purpose:    Finalize the object. The main window does not exist any more.
; Arguments:  None.
; Return:     Nothing.

Method RadioXMenu.Done, uses xsi
  SetObject xsi
  .if [xsi].hWnd != 0                                   ;Setup was called
    ACall xsi.Done
    OCall [xsi].Icons::MaskedImageList.Done
    .if [xsi].hContext != 0
      invoke DestroyMenu, [xsi].hContext
      mov [xsi].hContext, 0
    .endif
    mov [xsi].hWnd, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.LoadIcons
; Purpose:    Load the icons for the DPI of the window and the color of the menus.
; Arguments:  None.
; Return:     Nothing.

Method RadioXMenu.LoadIcons, uses xbx xdi xsi
  local dSize:DWORD

  SetObject xsi
  mov ebx, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov dSize, $32($invoke(MulDiv, RXM_ICON_SIZE, ebx, 96))
  invoke ImageList_SetIconSize, [xsi].Icons.hImageList, dSize, dSize  ;Removes all images
  invoke GetSysColor, COLOR_MENU
  movzx ecx, al                                         ;Brightness: 30% red, 59% green, 11% blue
  imul ecx, ecx, 30
  movzx edx, ah
  imul edx, edx, 59
  add ecx, edx
  shr eax, 16
  movzx eax, al
  imul eax, eax, 11
  add ecx, eax
  mov edi, IDI_MENU
  .if ecx < 128*100
    mov edi, IDI_MENU_LIGHT
  .endif
  xor ebx, ebx
  .while ebx < RXM_ICONS
    OCall [xsi].Icons::MaskedImageList.IconLoadResource, xdi
    inc edi
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED: XMenu reads the size of the new icons.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = result of the main window.

Method RadioXMenu.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.LoadIcons
  OCall xsi.SetAllTexts                                 ;XMenu reads them again
  ACall xsi.OnDpiChanged, wParam, lParam
  OCall xsi.PrepareAll
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.OnDrawItem
; Purpose:    Event procedure for WM_DRAWITEM: only the menus belong to XMenu.
; Arguments:  Arg1: Control ID, zero = menu.
;             Arg2: -> DRAWITEMSTRUCT.
; Return:     xax = result.

Method RadioXMenu.OnDrawItem, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == 0
    ACall xsi.OnDrawItem, wParam, lParam
  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_DRAWITEM, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.OnInitMenuPopup
; Purpose:    Event procedure for WM_INITMENUPOPUP. The application may change texts and icons with
;             SetItem, so the items must exist before and are measured afterwards.
; Arguments:  Arg1: Popup menu HANDLE.
;             Arg2: HIWORD = TRUE: system menu.
; Return:     xax = result of the main window.

Method RadioXMenu.OnInitMenuPopup, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Info:MENUITEMINFO, dCount:DWORD, dHeight:DWORD, xResult:XWORD

  SetObject xsi
  mov eax, DWORD ptr lParam
  shr eax, 16
  .if eax != 0
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_INITMENUPOPUP, wParam, lParam
    ExitMethod
  .endif
  m2z [xsi].hPainted                                    ;Windows uses a window for several menus
  OCall xsi.Convert, wParam, FALSE
  OCall xsi.Translate, wParam
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_INITMENUPOPUP, wParam, lParam
  mov xResult, xax
  OCall xsi.Convert, wParam, FALSE                      ;Only measures

  mov ebx, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov dHeight, $32($invoke(MulDiv, RXM_SEPARATOR, ebx, 96))
  mov dCount, $32($invoke(GetMenuItemCount, wParam))
  mov Info.cbSize, sizeof(Info)
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount
    mov Info.fMask, MIIM_FTYPE or MIIM_DATA or MIIM_BITMAP
    invoke GetMenuItemInfo, wParam, ebx, TRUE, addr Info
    mov xdi, Info.dwItemData
    .if eax != FALSE && xdi != NULL
      .if [xdi].$Obj(XMenuItem).dType == MENU_TYPE_SEPARATOR
        m2m [xdi].$Obj(XMenuItem).dHeight, dHeight, eax
      .endif
      invoke SetMenuItemInfo, wParam, ebx, TRUE, addr Info  ;Windows forgets the old size
    .endif
    inc ebx
  .endw
  OCall xsi.SetTexts, wParam, FALSE
  mov xax, xResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.OnMenuChar
; Purpose:    Event procedure for WM_MENUCHAR. XMenu rejects all letters that are in no menu. The
;             application has shortcuts with such letters.
; Arguments:  Arg1: Character and kind of the menu.
;             Arg2: Menu HANDLE.
; Return:     xax = MNC_xxx in the high word.

Method RadioXMenu.OnMenuChar, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Info:MENUITEMINFO, dCount:DWORD, dChar:DWORD

  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_MENUCHAR, wParam, lParam
  .if !(eax & 0FFFF0000h)
    mov xax, wParam
    .if ax >= 128 && !(eax & (MF_SYSMENU shl 16))       ;XMenu only knows Latin letters without accents
      movzx eax, ax
      invoke CharUpper, xax
      mov dChar, eax
      mov Info.cbSize, sizeof(Info)
      mov dCount, $32($invoke(GetMenuItemCount, lParam))
      xor ebx, ebx
      .while SDWORD ptr ebx < dCount
        mov Info.fMask, MIIM_DATA
        m2z Info.dwItemData
        invoke GetMenuItemInfo, lParam, ebx, TRUE, addr Info
        mov xdi, Info.dwItemData
        .if xdi != NULL && [xdi].$Obj(XMenuItem).pMenuStr != NULL
          invoke StrLScan, [xdi].$Obj(XMenuItem).pMenuStr, "&"
          .if xax != NULL
            movzx eax, CHR ptr [xax + sizeof(CHR)]
            invoke CharUpper, xax
            .if eax == dChar
              mov eax, ebx
              or eax, MNC_EXECUTE shl 16
              ExitMethod
            .endif
          .endif
        .endif
        inc ebx
      .endw
    .endif
    ACall xsi.OnMenuChar, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.OnSettingChange
; Purpose:    Event procedure for WM_SETTINGCHANGE.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = result of the main window.

Method RadioXMenu.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetAllTexts                                 ;XMenu may read them again
  ACall xsi.OnSettingChange, wParam, lParam
  OCall xsi.PrepareAll
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.OnSysColorChange
; Purpose:    Event procedure for WM_SYSCOLORCHANGE.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = result of the main window.

Method RadioXMenu.OnSysColorChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.LoadIcons
  ACall xsi.OnSysColorChange, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.SetItem
; Purpose:    Change text, shortcut and icon of an item. Call it only while its menu opens.
; Arguments:  Arg1: Popup menu HANDLE.
;             Arg2: Command ID. Nothing happens if this menu does not have it.
;             Arg3: -> English text.
;             Arg4: -> English shortcut or NULL.
;             Arg5: Icon index.
; Return:     Nothing.

Method RadioXMenu.SetItem, uses xbx xsi, hPopup:HMENU, dCommand:DWORD, pText:PSTRING, pShortcut:PSTRING, dIcon:DWORD
  local Info:MENUITEMINFO

  mov Info.cbSize, sizeof(Info)
  mov Info.fMask, MIIM_DATA
  m2z Info.dwItemData
  invoke GetMenuItemInfo, hPopup, dCommand, FALSE, addr Info
  mov xbx, Info.dwItemData
  .if eax != FALSE && xbx != NULL
    invoke StrDispose, [xbx].$Obj(XMenuItem).pMenuStr
    invoke StrDispose, [xbx].$Obj(XMenuItem).pSCutStr
    m2z [xbx].$Obj(XMenuItem).pSCutStr
    invoke AppTrStr, pText
    invoke StrNew, xax
    mov [xbx].$Obj(XMenuItem).pMenuStr, xax
    .if pShortcut != NULL
      invoke AppTrStr, pShortcut
      invoke StrNew, xax
      mov [xbx].$Obj(XMenuItem).pSCutStr, xax
    .endif
    m2m [xbx].$Obj(XMenuItem).dIconIndex, dIcon, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.SetKind
; Purpose:    Show an item with its icon or with a check box. Call it only while its menu opens.
; Arguments:  Arg1: Popup menu HANDLE.
;             Arg2: Command ID. Nothing happens if this menu does not have it.
;             Arg3: MENU_TYPE_NORMAL or MENU_TYPE_CHECK.
; Return:     Nothing.

Method RadioXMenu.SetKind,, hPopup:HMENU, dCommand:DWORD, dKind:DWORD
  local Info:MENUITEMINFO

  mov Info.cbSize, sizeof(Info)
  mov Info.fMask, MIIM_DATA
  m2z Info.dwItemData
  invoke GetMenuItemInfo, hPopup, dCommand, FALSE, addr Info
  .if eax != FALSE && Info.dwItemData != NULL
    mov xcx, Info.dwItemData
    m2m [xcx].$Obj(XMenuItem).dType, dKind, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.SetAllTexts
; Purpose:    Give all items the text in the syntax of XMenu.
; Arguments:  None.
; Return:     Nothing.

Method RadioXMenu.SetAllTexts, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].hMenu
  .while xdi != 0
    xor ebx, ebx
    .while TRUE
      invoke GetSubMenu, xdi, ebx
      .break .if xax == 0
      OCall xsi.SetTexts, xax, TRUE
      inc ebx
    .endw
    .break .if xdi == [xsi].hContext
    mov xdi, [xsi].hContext
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.SetTexts
; Purpose:    Set the texts that Windows keeps for the items. XMenu does not draw them, but it reads them
;             when it converts a menu, and screen readers read them all the time.
; Arguments:  Arg1: Popup menu HANDLE.
;             Arg2: TRUE = syntax of XMenu, FALSE = plain text.
; Return:     Nothing.

Method RadioXMenu.SetTexts, uses xbx xdi xsi, hPopup:HMENU, dSyntax:DWORD
  local Info:MENUITEMINFO, dCount:DWORD, cText[256]:CHR

  SetObject xsi
  mov dCount, $32($invoke(GetMenuItemCount, hPopup))
  mov Info.cbSize, sizeof(Info)
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount
    mov Info.fMask, MIIM_DATA
    invoke GetMenuItemInfo, hPopup, ebx, TRUE, addr Info
    mov xdi, Info.dwItemData
    .if eax != FALSE && xdi != NULL && [xdi].$Obj(XMenuItem).dType != MENU_TYPE_SEPARATOR
      m2z cText[0]
      .if dSyntax != FALSE
        .if [xdi].$Obj(XMenuItem).dType == MENU_TYPE_CHECK
          invoke StrCopy, addr cText, $OfsCStr("#|")
        .elseif [xdi].$Obj(XMenuItem).dType == MENU_TYPE_RADIO
          invoke StrCopy, addr cText, $OfsCStr("o|")
        .else
          invoke wsprintf, addr cText, $OfsCStr("%u|"), [xdi].$Obj(XMenuItem).dIconIndex
        .endif
      .endif
      invoke StrCCat, addr cText, [xdi].$Obj(XMenuItem).pMenuStr, lengthof(cText)
      .if [xdi].$Obj(XMenuItem).pSCutStr != NULL
        .if dSyntax != FALSE
          invoke StrCCat, addr cText, $OfsCStr("~"), lengthof(cText)
        .else
          invoke StrCCat, addr cText, $OfsCStr(9), lengthof(cText)
        .endif
        invoke StrCCat, addr cText, [xdi].$Obj(XMenuItem).pSCutStr, lengthof(cText)
      .endif
      mov Info.fMask, MIIM_STRING
      lea xax, cText
      mov Info.dwTypeData, xax
      invoke SetMenuItemInfo, hPopup, ebx, TRUE, addr Info
      .if dSyntax != FALSE                              ;Submenus set their plain texts when they open
        invoke GetSubMenu, hPopup, ebx
        .if xax != 0
          OCall xsi.SetTexts, xax, TRUE
        .endif
      .endif
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  RxText
; Purpose:    Translate a text of an item.
; Arguments:  Arg1: -> PSTRING of the item.
;             Arg2: -> WORD with the number of the text, 0 = not known yet, the text is still English.
; Return:     Nothing.

RxText proc uses xbx xdi ppText:POINTER, pNumber:POINTER
  mov xbx, ppText
  mov xdi, pNumber
  .if PSTRING ptr [xbx] != NULL
    .if WORD ptr [xdi] == 0
      invoke AppTrFind, 0, PSTRING ptr [xbx]
      mov [xdi], ax                                     ;-1 = 0FFFFh
    .endif
    .if WORD ptr [xdi] != 0FFFFh
      movzx eax, WORD ptr [xdi]
      invoke AppTrGet, dTrLang, eax
      invoke StrNew, xax
      mov xdi, xax
      invoke StrDispose, PSTRING ptr [xbx]
      mov [xbx], xdi
    .endif
  .endif
  ret
RxText endp

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.Translate
; Purpose:    Give the items of a menu the texts of the present language. The application can change
;             them afterwards with SetItem.
; Arguments:  Arg1: Menu HANDLE. XMenu must have converted it.
; Return:     Nothing.

Method RadioXMenu.Translate, uses xbx xdi xsi, hSomeMenu:HMENU
  local Info:MENUITEMINFO, dCount:DWORD, dID:DWORD

  SetObject xsi
  mov dCount, $32($invoke(GetMenuItemCount, hSomeMenu))
  mov Info.cbSize, sizeof(Info)
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount
    mov Info.fMask, MIIM_DATA or MIIM_ID
    m2z Info.dwItemData
    invoke GetMenuItemInfo, hSomeMenu, ebx, TRUE, addr Info
    mov xdi, Info.dwItemData
    mov ecx, Info.wID
    sub ecx, RXM_FIRST_ID
    .if eax != FALSE && xdi != NULL && ecx < RXM_KEYS
      .if [xdi].$Obj(XMenuItem).dType != MENU_TYPE_SEPARATOR
        mov dID, ecx
        lea xdx, [xsi].wTexts[sizeof(WORD)*xcx]
        lea xax, [xdi].$Obj(XMenuItem).pMenuStr
        invoke RxText, xax, xdx
        mov ecx, dID
        lea xdx, [xsi].wKeys[sizeof(WORD)*xcx]
        lea xax, [xdi].$Obj(XMenuItem).pSCutStr
        invoke RxText, xax, xdx
      .endif
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.SetBar
; Purpose:    Translate the menu bar and give its items the right width.
; Arguments:  None.
; Return:     Nothing.

Method RadioXMenu.SetBar, uses xbx xsi
  local Info:MENUITEMINFO, dCount:DWORD

  SetObject xsi
  OCall xsi.Translate, [xsi].hMenu
  OCall xsi.Convert, [xsi].hMenu, TRUE                  ;Only measures
  mov dCount, $32($invoke(GetMenuItemCount, [xsi].hMenu))
  mov Info.cbSize, sizeof(Info)
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount
    mov Info.fMask, MIIM_FTYPE or MIIM_DATA or MIIM_BITMAP
    invoke GetMenuItemInfo, [xsi].hMenu, ebx, TRUE, addr Info
    .if eax != FALSE
      invoke SetMenuItemInfo, [xsi].hMenu, ebx, TRUE, addr Info  ;Windows forgets the old size
    .endif
    inc ebx
  .endw
  OCall xsi.SetTexts, [xsi].hMenu, FALSE
  invoke DrawMenuBar, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.Setup
; Purpose:    Load the icons and take over the menus of the main window.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Main window HANDLE.
; Return:     Nothing.

Method RadioXMenu.Setup, uses xsi, pOwner:POINTER, hMain:HWND
  SetObject xsi
  m2m [xsi].hWnd, hMain, xax
  OCall [xsi].Icons::MaskedImageList.Init, xsi, RXM_ICON_SIZE, RXM_ICON_SIZE, RXM_ICONS
  OCall xsi.LoadIcons
  mov [xsi].hContext, $invoke(LoadMenu, hInstance, IDM_CONTEXT)
  OCall xsi.Init, pOwner, hMain, 0, 0, addr [xsi].Icons, NULL, 0
  OCall xsi.SetBar
  OCall xsi.PrepareAll
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.PrepareAll
; Purpose:    Prepare the menus of the menu bar and the ones for the right mouse button.
; Arguments:  None.
; Return:     Nothing.

Method RadioXMenu.PrepareAll, uses xsi
  SetObject xsi
  OCall xsi.Prepare, [xsi].hMenu
  .if [xsi].hContext != 0
    OCall xsi.Prepare, [xsi].hContext
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.Prepare
; Purpose:    Convert and translate the popup menus before they open.
; Arguments:  Arg1: Menu HANDLE. Its popup menus are converted, also the ones inside them.
; Return:     Nothing.
; Note:       Without this, the items became owner-drawn only while the menu was opening the first time,
;             and Windows could show it blank.

Method RadioXMenu.Prepare, uses xbx xdi xsi, hSomeMenu:HMENU
  local dCount:DWORD

  SetObject xsi
  mov dCount, $32($invoke(GetMenuItemCount, hSomeMenu))
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount
    mov xdi, $invoke(GetSubMenu, hSomeMenu, ebx)
    .if xdi != 0
      OCall xsi.Convert, xdi, FALSE
      OCall xsi.Translate, xdi
      OCall xsi.Prepare, xdi
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.OnEnterIdle
; Purpose:    Event procedure for WM_ENTERIDLE: a popup menu is open and waits. With the fade effect
;             Windows sometimes does not paint the items, so a new popup menu is painted again: at once
;             and some times until the effect has ended, see OnTimer.
; Arguments:  Arg1: MSGF_MENU or MSGF_DIALOGBOX.
;             Arg2: Window HANDLE of the menu.
; Return:     xax = result of the main window.

Method RadioXMenu.OnEnterIdle, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == MSGF_MENU && lParam != 0
    mov xbx, lParam
    .if xbx != [xsi].hPainted                           ;Windows sends it only when the menu begins to wait
      mov [xsi].hPainted, xbx
      m2z [xsi].dPaints
      invoke InvalidateRect, xbx, NULL, FALSE
      invoke SetTimer, [xsi].hWnd, RXM_TIMER, RXM_PAINT_TIME, NULL
    .endif
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_ENTERIDLE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioXMenu.OnTimer
; Purpose:    Event procedure for WM_TIMER: paint a new popup menu again, see OnEnterIdle.
; Arguments:  Arg1: Timer ID. The other timers belong to the main window.
;             Arg2: Not used.
; Return:     xax = 0 or result of the main window.

Method RadioXMenu.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == RXM_TIMER
    inc [xsi].dPaints
    .if [xsi].hPainted != 0
      invoke IsWindowVisible, [xsi].hPainted
      .if eax != FALSE
        invoke InvalidateRect, [xsi].hPainted, NULL, FALSE
      .else
        mov [xsi].dPaints, RXM_PAINTS                   ;The menu is closed
      .endif
    .endif
    .if [xsi].dPaints >= RXM_PAINTS
      invoke KillTimer, [xsi].hWnd, RXM_TIMER
    .endif
    xor eax, eax
  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_TIMER, wParam, lParam
  .endif
MethodEnd
