; ==================================================================================================
; Title:      NeoMenu.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoMenu objects: menus in the colors of a NeoTheme.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Based on XMenu C.1.3, but independent of it. Both can be used in
;                 the same program.
;             Version C.1.1, December 2026
;               - FlashMenuBar works for a menu bar in the caption of a NeoWindow too. The text gets a
;                 color that is readable on the flash color.
;               - Done doesn't wait until all remaining flashes are shown.
;             Required files:
;               - DlgTmpl.inc
;               - NeoWindow.inc
;               - DialogModalIndirect.inc
; ==================================================================================================


NEO_MENU_TYPE_MAINBAR       equ   0
NEO_MENU_TYPE_NORMAL        equ   1
NEO_MENU_TYPE_SUBMENU       equ   2
NEO_MENU_TYPE_CHECK         equ   3
NEO_MENU_TYPE_RADIO         equ   4
NEO_MENU_TYPE_SEPARATOR     equ   5
NEO_MENU_TYPE_SIDEBAR       equ   6

NEO_MENU_NO_IMAGE           equ   -1

NEO_MENU_CX_WIN             equ   13     ;Windows automatically adds this value to the width.
NEO_MENU_CX_GAP             equ   1      ;Number of pixels between icon/button and text.
NEO_MENU_BAR_LEFT_MARGIN    equ   1      ;Menu bar: left margin before the text.
NEO_MENU_BAR_RIGHT_MARGIN   equ   1      ;Menu bar: right margin after the text.
NEO_MENU_POPUP_LEFT_MARGIN  equ   2      ;Popup: left margin before the text.
NEO_MENU_POPUP_RIGHT_MARGIN equ   5      ;Popup: right margin after the text.
NEO_MENU_CX_SCUT            equ   20     ;Minimal number of pixels between text and shortcut.
NEO_MENU_CX_SEP_MARGIN      equ   1      ;Number of pixels between border and separator start.
NEO_MENU_SIDEBAR_WIDTH      equ   18     ;Sidebar width.
NEO_MENU_ICON_BORDER        equ   2      ;Number of pixels between border and icon.
NEO_MENU_CHAR_SIDEBAR       equ   "*"    ;Character that identifies a sidebar.
NEO_MENU_CHAR_LITERAL       equ   "|"    ;Literal marker character.
NEO_MENU_CHAR_RESOURCE      equ   "$"    ;Resource redirector character.
NEO_MENU_CHAR_RADIO         equ   "o"    ;Character that identifies a radiobutton.
NEO_MENU_CHAR_CHECK         equ   "#"    ;Character that identifies a checkbox.
NEO_MENU_CHAR_SHORTCUT      equ   "~"    ;Separates the shortcut from the text (Windows: 08).
NEO_MENU_CHAR_TAB           equ   9      ;The same in standard resource scripts, written as \t.
NEO_MENU_CHAR_SEPARATOR     equ   "-"    ;Character that identifies a separator line.
NEO_MENU_WINDOW_LIST        equ   50010  ;MDI menu separator text.
NEO_MENU_WINDOW_MORE        equ   50009  ;MDI menu item (...), dialog to select a child.
NEO_MENU_BAR_PADDING        equ   8       ;Menu bar item of a NeoWindow: space beside the text
NEO_MENU_BAR_INSET          equ   4                     ;Space above a hot item in the caption

NEO_MENU_IMAGE              equ   16     ;Image column without an ImageList, at 96 DPI
NEO_MENU_SEPARATOR          equ   9      ;Separator without a text, at 96 DPI
NEO_MENU_TOUCH              equ   12     ;Extra height in touch mode, at 96 DPI

NEO_MARK_CHECK              equ   0      ;NeoMenu.DrawMark
NEO_MARK_RADIO              equ   1
NEO_MARK_ARROW              equ   2

ifndef WM_DPICHANGED
  WM_DPICHANGED             equ   02E0h
endif

NeoHelpCallbackPto typedef proto :POINTER, :PSTRING     ;pSelf, pHelpStr
PDRAWITEMSTRUCT typedef ptr DRAWITEMSTRUCT

; --------------------------------------------------------------------------------------------------
; Object:     NeoMdiMenu
; Purpose:    Implement the MDI menu items used by NeoMenu.
;             It is used to intercept some messages of the MDI client window to draw the child menu
;             items in the "Window" popup menu.

Object NeoMdiMenu, NeoMdiMenuID, MsgInterceptor
  RedefineMethod    Init,               POINTER, HWND, HMENU, PSTRING
  RedefineMethod    WndProc,            DWORD, WPARAM, LPARAM

  VirtualEvent      OnMdiSetMenu,       WM_MDISETMENU

  DefineVariable    hWindowMenu,        HMENU,      0                 ;Window menu HANDLE
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoMenuSelectDlg
; Purpose:    Implement MDI selection modal dialog used by NeoMenu.

Object NeoMenuSelectDlg, NeoMenuSelectDlgID, DialogModalIndirect
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    OnCommand,          WPARAM, LPARAM

  DefineVariable    hListBox,           HWND,       0
  DefineVariable    hActiveWnd,         HWND,       0
ObjectEnd

ifndef MSAA_MENU_SIG
MSAA_MENU_SIG         equ   0AA0DF00Dh                  ;Tells MSAA and UI Automation that owner-drawn
                                                        ;  items start with a NEO_MSAA_MENUINFO
endif

ifndef NEO_MSAA_MENUINFO
NEO_MSAA_MENUINFO struct                                ;MSAAMENUINFO of oleacc.h
  dSignature  DWORD     ?                               ;MSAA_MENU_SIG
  dLength     DWORD     ?                               ;Characters without the zero
  pText       PSTRINGW  ?
NEO_MSAA_MENUINFO ends
endif

;The data of a menu item is a POINTER to the member Msaa of its NeoMenuItem, not to the object
ItemDataToObj macro Reg:req
  sub Reg, $Obj(NeoMenuItem).Msaa
endm


; --------------------------------------------------------------------------------------------------
; Object:     NeoMenuItem
; Purpose:    Implement a menu item used internally by the NeoMenu object.

Object NeoMenuItem, NeoMenuItemID, Primer
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER, HMENU, DWORD, DWORD, \
                                        PSTRING, PSTRING, PSTRING, DWORD

  DefineVariable    dID,                DWORD,      0                 ;Menu item ID
  DefineVariable    hMenu,              HMENU,      0                 ;Parent Menu handle
  DefineVariable    dType,              DWORD,      NEO_MENU_TYPE_NORMAL ;Menu item type
  DefineVariable    dIconIndex,         DWORD,      NEO_MENU_NO_IMAGE ;Icon index
  DefineVariable    pMenuStr,           PSTRING,    NULL              ;Menu item text without shortcut
  DefineVariable    pSCutStr,           PSTRING,    NULL              ;Shortcut text
  DefineVariable    pHelpStr,           PSTRING,    NULL              ;Menu item help text
  DefineVariable    dMaxTextWidth,      DWORD,      0                 ;Max. text width of the popup
  DefineVariable    dMaxSCutWidth,      DWORD,      0                 ;Max. shortcut width of the popup
  DefineVariable    dHeight,            DWORD,      0                 ;Menu item height
  DefineVariable    BarRect,            RECT,       {}                ;Position in the client area
  DefineVariable    Msaa,               NEO_MSAA_MENUINFO, {}         ;Text for screen readers
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoMenu
; Purpose:    Implement a menu object with extended drawing capabilities. Menu bar and popup menus
;             follow the light, dark and high contrast colors and the touch mode of a NeoTheme.
; Notes:      - The shared theme $ObjTmpl(NeoTheme) is used, unless another one is set with SetTheme.
;             - The theme repaints its attached windows after a change. The menu compares the colors
;               in WM_PAINT and repaints itself if necessary, so its window must be attached to the
;               theme (NeoTheme.Insert) or the application calls ApplyTheme.
;             - Init: pImgList can be NULL for a menu without images.
;             - Check and radio items show a mark only if they are checked, like Windows does.
;             - Windows draws the border of the popup menus.
;             - Menu bar: in a NeoWindow that paints its frame, the menu bar is part of the client
;               area. NeoMenu takes the menu from the window, NeoWindow asks for its height
;               (WM_NEO_BARHEIGHT) and lets it paint (WM_NEO_BARPAINT). In all other windows, also in
;               MDI frames, Windows places the menu bar.
;
;             The default drawing is a icon followed by the menu text and an optional shortcut.
;             If needed, a different layout can be achieved redefining the following dynamic methods
;               - DrawMenuBarBkgnd
;               - DrawMenuBarIcon
;               - DrawMenuBarText
;               - DrawPopupBkgnd
;               - DrawPopupCheck
;               - DrawPopupIcon
;               - DrawPopupSeparator
;               - DrawPopupText
;             It is possible to change the language by calling the ChangeLanguage method.
;             NeoMenu uses a MaskedImageList that holds all displayed icons and a res. string
;             table. The menu item strings in this table should be organized in language groups, so
;             that adding an offset to a string ID, the corresponding string in another language can
;             be obtained.
;             The resource menu item should have the following syntax:
;
;             Icon Index Marker Text or String Index [ Marker Help text or String Index ]
;
;             The marker can be one of the following characters:
;               |    Literal marker character. The following text is treated in literal form.
;               $    Resource redirector character. The following text is treated as an index into
;                    the string resource.
;
; Example:
;
;    MDIMENUCHILD MENUEX DISCARDABLE
;    begin
;      POPUP "$00",          IDM_FILE,               MFT_STRING, MFS_ENABLED
;      begin
;        MENUITEM "03$01",   IDM_FILE_NEW,           MFT_STRING, MFS_ENABLED
;        MENUITEM "04$02",   IDM_FILE_CLOSE,         MFT_STRING, MFS_ENABLED
;        MENUITEM "-$03",    IDM_FILE_SEPARATOR_1,   MFT_STRING, MFS_ENABLED
;        MENUITEM "05$04",   IDM_FILE_EXIT,          MFT_STRING, MFS_ENABLED
;      end
;    end
;
;    STRINGTABLE
;    IDLANG_ENGLISH + 00, "&File|File commands"
;    IDLANG_ENGLISH + 01, "&New~Ctrl+N|Creates a new window"
;    IDLANG_ENGLISH + 02, "&Close~Ctrl+F4|Closes the active window"
;    IDLANG_ENGLISH + 03, "Application"
;    IDLANG_ENGLISH + 04, "E&xit...~Ctrl+X|Exits application"
;
;
;          If the resource string contains a literal marker, the following text is used to display
;          a help line, e.g.: in the Statusbar.
;          NeoMenu works internally with NeoMdiMenu and NeoMenuItem objects, defined here
;
; Note:
;     - This object needs UNIQUE menu item IDs to work properly. Even separators require unique IDs!
;     - The "~" character is used in a menu string to separate the text from the shortcut
;       (a tab character, \t in a script, does the same)
;     - Some characters used in place of the Icon index cause special behaviours:
;         "-" displays a menu separator
;         "o" displays a radiobutton
;         "#" displays a checkbox
;         "*" displays a sidebar bitmap, whose resource ID is placed as the help text.
;             An optional larger bitmap with the same name + "_HD" is used at scalings over 100%.

Object NeoMenu, NeoMenuID, MsgInterceptor
  VirtualMethod     ApplyTheme
  VirtualMethod     ChangeLanguage,     HMENU, DWORD    ;Menu handle, new LangID
  VirtualMethod     Convert,            HMENU, DWORD    ;Menu handle, main menu flag
  RedefineMethod    Done
  DynamicMethod     DrawMenuBarBkgnd,   PDRAWITEMSTRUCT
  DynamicMethod     DrawMenuBarIcon,    PDRAWITEMSTRUCT
  DynamicMethod     DrawMenuBarText,    PDRAWITEMSTRUCT
  DynamicMethod     DrawPopupBkgnd,     PDRAWITEMSTRUCT
  DynamicMethod     DrawPopupCheck,     PDRAWITEMSTRUCT
  DynamicMethod     DrawPopupIcon,      PDRAWITEMSTRUCT
  DynamicMethod     DrawPopupRadio,     PDRAWITEMSTRUCT
  DynamicMethod     DrawPopupSeparator, PDRAWITEMSTRUCT
  DynamicMethod     DrawPopupText,      PDRAWITEMSTRUCT
  DynamicMethod     DrawSidebarBkgnd,   PDRAWITEMSTRUCT
  DynamicMethod     DrawSidebarText,    PDRAWITEMSTRUCT
  VirtualMethod     FlashMenuBar,       RGBQUAD, DWORD
  RedefineMethod    Init,               POINTER, HWND, HWND, HMENU, \
                                        $ObjPtr(MaskedImageList), POINTER, DWORD
  VirtualMethod     IsMenuBarSubMenu,   HMENU
  VirtualMethod     SendHelp,           PSTRING
  VirtualMethod     SetMenuBarBkColor,  RGBQUAD
  VirtualMethod     SetTheme,           $ObjPtr(NeoTheme)
  VirtualMethod     UpdateFonts
  VirtualMethod     WindowMenuCreate,   HMENU
  VirtualMethod     WindowMenuRemove,   HMENU
  RedefineMethod    WndProc,            DWORD, WPARAM, LPARAM

  VirtualEvent      OnActivate,         WM_ACTIVATE
  VirtualEvent      OnBarHeight,        WM_NEO_BARHEIGHT
  VirtualEvent      OnBarPaint,         WM_NEO_BARPAINT
  VirtualEvent      OnCommand,          WM_COMMAND
  VirtualEvent      OnDpiChanged,       WM_DPICHANGED
  VirtualEvent      OnDrawItem,         WM_DRAWITEM
  VirtualEvent      OnInitMenuPopup,    WM_INITMENUPOPUP
  VirtualEvent      OnLButtonDown,      WM_LBUTTONDOWN
  VirtualEvent      OnMeasureItem,      WM_MEASUREITEM
  VirtualEvent      OnMenuChar,         WM_MENUCHAR
  VirtualEvent      OnMenuSelect,       WM_MENUSELECT
  VirtualEvent      OnMouseLeave,       WM_MOUSELEAVE
  VirtualEvent      OnMouseMove,        WM_MOUSEMOVE
  VirtualEvent      OnNcActivate,       WM_NCACTIVATE
  VirtualEvent      OnNcPaint,          WM_NCPAINT
  VirtualEvent      OnPaint,            WM_PAINT
  VirtualEvent      OnSettingChange,    WM_SETTINGCHANGE
  VirtualEvent      OnSysColorChange,   WM_SYSCOLORCHANGE
  VirtualEvent      OnSysCommand,       WM_SYSCOMMAND

  ;Menu bar in the client area of a NeoWindow
  VirtualMethod     BarFind,            DWORD
  VirtualMethod     BarHit,             SDWORD, SDWORD
  VirtualMethod     BarInvalidate
  VirtualMethod     BarItem,            DWORD
  VirtualMethod     BarKeys
  VirtualMethod     BarLayout,          SDWORD, SDWORD
  VirtualMethod     BarOpen,            DWORD, DWORD
  VirtualMethod     BarSetHot,          SDWORD
  VirtualMethod     BarStep,            SDWORD, SDWORD

  Private
  StaticMethod      DrawBarLine
  StaticMethod      DrawMark,           PDRAWITEMSTRUCT, DWORD
  StaticMethod      FillColor,          HDC, PRECT, DWORD
  StaticMethod      GetBarColor,        DWORD
  StaticMethod      GetItemColors,      DWORD
  PrivateEnd

  DefineVariable    hMenu,              HMENU,      0
  DefineVariable    hMdiWindowMenu,     HMENU,      0
  DefineVariable    hMdiClientWnd,      HWND,       0
  DefineVariable    pHelpCallback,      POINTER,    NULL
  DefineVariable    hFontSep,           HFONT,      0
  DefineVariable    hFontTxtNorm,       HFONT,      0
  DefineVariable    hFontTxtBold,       HFONT,      0
  DefineVariable    MenuBarBkColor,     RGBQUAD,    {}
  DefineVariable    hMenuBarBrush,      HBRUSH,     0   ;Menu bar background (SetMenuInfo)
  DefineVariable    dLanguage,          DWORD,      0
  DefineVariable    ImageSize,          POINT,      {}
  DefineVariable    pImgList,           $ObjPtr(MaskedImageList),  NULL
  DefineVariable    pNeoMdiMenu,        $ObjPtr(NeoMdiMenu),       NULL
  DefineVariable    dFlags,             DWORD,      0
  DefineVariable    dFlashOn,           DWORD,      FALSE ;FlashMenuBar shows its color now
  DefineVariable    dFlashStop,         DWORD,      FALSE ;FlashMenuBar has to end
  DefineVariable    dItemExtra,         DWORD,      0   ;Extra height of popup items (touch)
  DefineVariable    pTheme,             $ObjPtr(NeoTheme),         NULL
  DefineVariable    dThemeState,        DWORD,      0   ;NTS_xxx of the last ApplyTheme
  DefineVariable    dBarColor,          COLORREF,   0   ;Theme color of the menu bar
  DefineVariable    dPopupColor,        COLORREF,   0   ;Background of the popup menus
  DefineVariable    hPopupBrush,        HBRUSH,     0
  DefineVariable    dClientBar,         DWORD,      FALSE ;The menu bar is in the client area
  DefineVariable    BarRect,            RECT,       {}
  DefineVariable    dBarRow,            DWORD,      0   ;Height of the caption if the bar is there
  DefineVariable    BarMouse,           POINT,      {}  ;Last mouse position while a popup is open
  DefineVariable    sdBarHot,           SDWORD,     -1  ;Highlighted item
  DefineVariable    sdBarOpen,          SDWORD,     -1  ;Item with an open popup menu
  DefineVariable    sdBarNext,          SDWORD,     -1  ;Item to open next
  DefineVariable    dBarSelect,         DWORD,      FALSE ;Select the first item of the next popup
  DefineVariable    dBarKeys,           DWORD,      FALSE ;BarKeys is running
  DefineVariable    hBarPopup,          HMENU,      0   ;Open popup menu
  DefineVariable    hSelMenu,           HMENU,      0   ;Menu of the selected item
  DefineVariable    dSelPopup,          DWORD,      FALSE ;The selected item has a submenu

  Embed             MenuItemColl,       Collection
  Embed             Images,             MaskedImageList ;Empty list, used if there is no other one
  Embed             Canvas,             PixelCanvas     ;Marks and arrows
ObjectEnd


; ==================================================================================================

if IMPLEMENT

% include &ObjPath&DpiSupport.inc

NEO_MENU_LISTBOX_ID         equ   100

NMF_FLASHING                equ   BIT00                 ;NeoMenu.dFlags

.const
DIALOGEX NEOMENUSELECTION, 0, 0, 250, 250, 0, 2, \
              WS_CHILD or DS_MODALFRAME or DS_3DLOOK or DS_CENTER or DS_CENTERMOUSE or \
              WS_CAPTION or WS_SYSMENU or WS_POPUP or DS_SETFONT, 0, 0, \
              NULL, "Select a Window", "Segoe UI", 9

DEFPUSHBUTTON "OK", IDOK, 195,232,50,14, WS_TABSTOP
CONTROL       NULL, NEO_MENU_LISTBOX_ID, "ListBox", \
              WS_TABSTOP or WS_VSCROLL or WS_HSCROLL or \
              LBS_NOTIFY or LBS_HASSTRINGS or LBS_SORT or LBS_NOINTEGRALHEIGHT, \
              2,2,246,226, WS_EX_STATICEDGE

CStr szPropNeoMenu, "OAP_NeoMenu"                       ;Used for NeoMenu and NeoMdiMenu
if DEBUGGING
  CStr cNeoResStrNotFound, "Resource string not found"
endif

.code
; ==================================================================================================
;    NeoMenuItem implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenuItem.Done
; Purpose:    Finalize NeoMenuItem object.
; Arguments:  None.
; Return:     Nothing.

Method NeoMenuItem.Done, uses xbx xdi xsi
  local MenuInfo:MENUITEMINFO

  SetObject xsi
  ;Break the menu link. Items can have the same ID, e.g. separators, so go by position
  lea xdi, [xsi].Msaa                                   ;See ItemDataToObj
  mov ebx, $32($invoke(GetMenuItemCount, [xsi].hMenu))
  .while SDWORD ptr ebx > 0
    dec ebx
    mov MenuInfo.cbSize, sizeof(MenuInfo)
    mov MenuInfo.fMask, MIIM_FTYPE or MIIM_DATA
    invoke GetMenuItemInfo, [xsi].hMenu, ebx, TRUE, addr MenuInfo
    .if eax != FALSE && MenuInfo.dwItemData == xdi
      m2z MenuInfo.dwItemData                           ;Delete link to MenuItem
      BitClr MenuInfo.fType, (MFT_OWNERDRAW or MFT_MENUBARBREAK) ;Reset only these flags
      invoke SetMenuItemInfo, [xsi].hMenu, ebx, TRUE, addr MenuInfo
      .break
    .endif
  .endw

  ;Free item resources
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    .if [xsi].Msaa.pText != NULL
      MemFree [xsi].Msaa.pText
    .endif
  endif
  invoke StrDispose, [xsi].pMenuStr                     ;Dispose menu text
  invoke StrDispose, [xsi].pSCutStr                     ;Dispose shortcut text
  invoke StrDispose, [xsi].pHelpStr                     ;Dispose help text

  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenuItem.Init
; Purpose:    Initialize NeoMenuItem object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent menu handle.
;             Arg3: Control ID.
;             Arg4: Menuitem type.
;             Arg5: -> Menu text.
;             Arg6: -> Shortcut text.
;             Arg7: -> Help text.
;             Arg8: -> Source text.
;             Arg9: Image index into image list.
; Return:     Nothing.

Method NeoMenuItem.Init,, pOwner:POINTER, hMenu:HMENU, dID:DWORD, dType:DWORD, \
                        pMenuStr:PSTRING, pSCutStr:PSTRING, pHelpStr:PSTRING, \
                        dIconIndex:DWORD
  local pText:PSTRINGW, dSize:DWORD

  SetObject xcx
  m2m [xcx].hMenu, hMenu, xax                           ;Parent menu handle
  m2m [xcx].dID, dID, eax
  m2m [xcx].dType, dType, eax
  m2m [xcx].pMenuStr, pMenuStr, xax
  m2m [xcx].pSCutStr, pSCutStr, xax
  m2m [xcx].pHelpStr, pHelpStr, xax
  m2m [xcx].dIconIndex, dIconIndex, eax
  ACall xcx.Init, pOwner

  ;Windows can't read the text of owner-drawn items, so screen readers get it here
  .if pMenuStr != NULL
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov xax, pMenuStr
    else
      invoke lstrlenA, pMenuStr
      lea eax, [2*eax + 2]
      mov dSize, eax
      MemAlloc dSize
    endif
    mov pText, xax
    .if xax != NULL
      if TARGET_STR_TYPE eq STR_TYPE_ANSI
        shr dSize, 1
        invoke MultiByteToWideChar, CP_ACP, 0, pMenuStr, -1, pText, dSize
      endif
      invoke lstrlenW, pText
      SetObject xcx
      mov [xcx].Msaa.dLength, eax
      m2m [xcx].Msaa.pText, pText, xax
      mov [xcx].Msaa.dSignature, MSAA_MENU_SIG
    .endif
  .endif
MethodEnd


; ==================================================================================================
;    NeoMenu implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.ApplyTheme
; Purpose:    Take the colors and the touch mode of the theme and repaint the menu bar.
; Arguments:  None.
; Return:     Nothing.

Method NeoMenu.ApplyTheme, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pTheme
  m2m [xsi].dThemeState, [xbx].$Obj(NeoTheme).dState, eax

  OCall xsi.UpdateFonts                                 ;The font can be another one

  ;Touch: larger popup items
  mov [xsi].dItemExtra, 0
  .ifBitSet [xsi].dThemeState, NTS_TOUCH
    invoke DpiGetForWindow, [xsi].hWnd
    invoke DpiScale, NEO_MENU_TOUCH, eax
    mov [xsi].dItemExtra, eax
  .endif

  ;The popup menus get the brush in OnInitMenuPopup
  OCall xbx::NeoTheme.GetColor, NTC_FACE
  mov [xsi].dPopupColor, eax
  invoke CreateSolidBrush, eax
  mov xdx, [xsi].hPopupBrush
  mov [xsi].hPopupBrush, xax
  .if xdx != 0
    invoke DeleteObject, xdx
  .endif

  OCall xbx::NeoTheme.GetColor, NTC_WINDOW
  mov [xsi].dBarColor, eax
  mov ebx, eax
  OCall xsi.SetMenuBarBkColor, ebx
  .if [xsi].dClientBar != FALSE
    invoke SendMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0 ;The height may be different
  .else
    invoke DrawMenuBar, [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarFind
; Purpose:    Find the menu bar item of an access key.
; Arguments:  Arg1: Character.
; Return:     eax = Item index or -1.

Method NeoMenu.BarFind, uses xsi, dChar:DWORD
  SetObject xsi
  OCall xsi.OnMenuChar, dChar, [xsi].hMenu              ;Same search as in a popup menu
  mov ecx, eax
  shr ecx, 16
  .if ecx == MNC_EXECUTE
    movzx eax, ax
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarHit
; Purpose:    Find the menu bar item at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Item index or -1.

Method NeoMenu.BarHit, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local sdItemCount:SDWORD, Pnt:POINT, Rct:RECT

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  mov sdItemCount, $32($invoke(GetMenuItemCount, [xsi].hMenu))
  xor ebx, ebx
  .while SDWORD ptr ebx < sdItemCount
    OCall xsi.BarItem, ebx
    .if xax != NULL
      CloneRect Rct, [xax].$Obj(NeoMenuItem).BarRect, xcx
      invoke IsPntInRect, addr Pnt, addr Rct
      .if eax != FALSE
        mov eax, ebx
        ExitMethod
      .endif
    .endif
    inc ebx
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarInvalidate
; Purpose:    Request a repaint of the menu bar.
; Arguments:  None.
; Return:     Nothing.

Method NeoMenu.BarInvalidate, uses xsi
  SetObject xsi
  .if [xsi].dClientBar != FALSE
    invoke InvalidateRect, [xsi].hWnd, addr [xsi].BarRect, FALSE
  .else
    invoke DrawMenuBar, [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarItem
; Purpose:    Return the object of a menu bar item.
; Arguments:  Arg1: Item index.
; Return:     xax -> NeoMenuItem or NULL.

Method NeoMenu.BarItem, uses xsi, dIndex:DWORD
  local MenuInfo:MENUITEMINFO

  SetObject xsi
  mov MenuInfo.cbSize, sizeof(MenuInfo)
  mov MenuInfo.fMask, MIIM_DATA
  m2z MenuInfo.dwItemData
  invoke GetMenuItemInfo, [xsi].hMenu, dIndex, MF_BYPOSITION, addr MenuInfo
  mov xax, MenuInfo.dwItemData
  .if xax != NULL
    ItemDataToObj xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarKeys
; Purpose:    Keyboard control of the menu bar after Alt or F10. It ends with Esc, Alt, F10, a mouse
;             click or if the window becomes inactive.
; Arguments:  None.
; Return:     Nothing.

Method NeoMenu.BarKeys, uses xbx xdi xsi
  local Msg:MSG, dOpen:DWORD

  SetObject xsi
  .if [xsi].dBarKeys == FALSE
    mov [xsi].dBarKeys, TRUE
    mov dOpen, -1
    OCall xsi.BarStep, -1, 1
    mov [xsi].sdBarHot, eax
    OCall xsi.BarInvalidate
    lea xdi, Msg
    .while [xsi].dBarKeys != FALSE
      invoke GetMessage, xdi, 0, 0, 0
      .if SDWORD ptr eax <= 0
        invoke PostQuitMessage, DWORD ptr Msg.wParam
        .break
      .endif
      mov eax, Msg.message
      .if eax == WM_KEYDOWN || eax == WM_SYSKEYDOWN
        mov ecx, DWORD ptr Msg.wParam
        .if ecx == VK_RIGHT || ecx == VK_LEFT
          mov ebx, 1
          .if ecx == VK_LEFT
            mov ebx, -1
          .endif
          OCall xsi.BarStep, [xsi].sdBarHot, ebx
          mov [xsi].sdBarHot, eax
          OCall xsi.BarInvalidate
        .elseif ecx == VK_DOWN || ecx == VK_UP || ecx == VK_RETURN
          m2m dOpen, [xsi].sdBarHot, eax
          .break
        .elseif ecx == VK_ESCAPE || ecx == VK_MENU || ecx == VK_F10
          .break
        .else
          invoke TranslateMessage, xdi                  ;=> WM_CHAR
        .endif
      .elseif eax == WM_CHAR || eax == WM_SYSCHAR
        OCall xsi.BarFind, DWORD ptr Msg.wParam
        mov dOpen, eax
        .break .if eax != -1
        invoke MessageBeep, 0
      .elseif eax == WM_LBUTTONDOWN || eax == WM_RBUTTONDOWN || eax == WM_MBUTTONDOWN || \
              eax == WM_NCLBUTTONDOWN || eax == WM_NCRBUTTONDOWN
        mov [xsi].dBarKeys, FALSE
        mov [xsi].sdBarHot, -1
        OCall xsi.BarInvalidate
        invoke DispatchMessage, xdi
      .else
        invoke TranslateMessage, xdi
        invoke DispatchMessage, xdi
      .endif
      invoke GetActiveWindow
      .break .if xax != [xsi].hWnd
    .endw
    mov [xsi].dBarKeys, FALSE
    mov [xsi].sdBarHot, -1
    OCall xsi.BarInvalidate
    .if dOpen != -1
      OCall xsi.BarOpen, dOpen, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarLayout
; Purpose:    Calculate the positions of the menu bar items. A new row starts if there is no room.
; Arguments:  Arg1: Available width.
;             Arg2: Y position of the menu bar.
; Return:     eax = Height of the menu bar.

Method NeoMenu.BarLayout, uses xbx xdi xsi, sdWidth:SDWORD, sdTop:SDWORD
  local sdItemCount:SDWORD, sdPosX:SDWORD, sdPosY:SDWORD, dRow:DWORD, dPad:DWORD, dDpi:DWORD

  SetObject xsi
  mov dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov dPad, $32($invoke(DpiScale, NEO_MENU_BAR_PADDING, dDpi))
  invoke DpiGetSystemMetric, SM_CYMENU, dDpi
  inc eax
  add eax, [xsi].dItemExtra
  .if [xsi].dBarRow != 0
    mov eax, [xsi].dBarRow
  .endif
  mov dRow, eax
  m2z sdPosX
  m2m sdPosY, sdTop, eax
  mov sdItemCount, $32($invoke(GetMenuItemCount, [xsi].hMenu))
  xor ebx, ebx
  .while SDWORD ptr ebx < sdItemCount
    OCall xsi.BarItem, ebx
    .if xax != NULL
      mov xdi, xax
      mov eax, dPad
      shl eax, 1
      add eax, [xdi].$Obj(NeoMenuItem).dMaxTextWidth
      mov ecx, sdPosX
      add ecx, eax
      .if SDWORD ptr ecx > sdWidth && sdPosX != 0
        m2z sdPosX
        mov ecx, dRow
        add sdPosY, ecx
      .endif
      mov ecx, sdPosX
      add sdPosX, eax
      add ecx, [xsi].BarRect.left
      mov [xdi].$Obj(NeoMenuItem).BarRect.left, ecx
      add ecx, eax
      mov [xdi].$Obj(NeoMenuItem).BarRect.right, ecx
      mov ecx, sdPosY
      mov [xdi].$Obj(NeoMenuItem).BarRect.top, ecx
      add ecx, dRow
      mov [xdi].$Obj(NeoMenuItem).BarRect.bottom, ecx
    .endif
    inc ebx
  .endw
  mov eax, sdPosY
  add eax, dRow
  sub eax, sdTop
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarOpen
; Purpose:    Show the popup menu of a menu bar item. The mouse and the arrow keys can change to
;             another item, see NeoMenuBarHook.
; Arguments:  Arg1: Item index.
;             Arg2: TRUE = opened with the keyboard, select the first item.
; Return:     Nothing.

.data
pNeoMenuBar   POINTER   NULL                            ;-> NeoMenu that shows a popup of its bar
.code

; Procedure:  NeoMenuBarHook (Callback)
; Purpose:    WH_MSGFILTER hook. It gets the messages of the menu loop of Windows.
; Return:     xax = TRUE if the message is handled.

NeoMenuBarHook proc uses xbx xdi xsi sdCode:SDWORD, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  mov xsi, pNeoMenuBar
  .if sdCode == MSGF_MENU && xsi != NULL
    mov xbx, lParam
    mov edi, [xbx].MSG.message
    .if edi == WM_MOUSEMOVE || edi == WM_LBUTTONDOWN || edi == WM_LBUTTONDBLCLK
      m2m Pnt.x, [xbx].MSG.pt.x, eax
      m2m Pnt.y, [xbx].MSG.pt.y, eax
      mov ecx, Pnt.x
      mov edx, Pnt.y
      .if edi != WM_MOUSEMOVE || ecx != [xsi].$Obj(NeoMenu).BarMouse.x || \
                                 edx != [xsi].$Obj(NeoMenu).BarMouse.y  ;Ignore if it didn't move
        mov [xsi].$Obj(NeoMenu).BarMouse.x, ecx
        mov [xsi].$Obj(NeoMenu).BarMouse.y, edx
        invoke WindowFromPoint, Pnt
        .if xax == [xsi].$Obj(NeoMenu).hWnd
          invoke ScreenToClient, [xsi].$Obj(NeoMenu).hWnd, addr Pnt
          OCall xsi::NeoMenu.BarHit, Pnt.x, Pnt.y
          .if edi == WM_MOUSEMOVE
            .if eax != -1 && eax != [xsi].$Obj(NeoMenu).sdBarOpen
              mov [xsi].$Obj(NeoMenu).sdBarNext, eax
              mov [xsi].$Obj(NeoMenu).dBarSelect, FALSE
              invoke EndMenu
              mov eax, TRUE
              ret
            .endif
          .elseif eax != -1                             ;Click on the open item closes it
            invoke EndMenu
            mov eax, TRUE
            ret
          .endif
        .endif
      .endif
    .elseif edi == WM_KEYDOWN
      mov eax, DWORD ptr [xbx].MSG.wParam
      xor ebx, ebx
      .if eax == VK_RIGHT && [xsi].$Obj(NeoMenu).dSelPopup == FALSE
        mov ebx, 1
      .elseif eax == VK_LEFT
        mov xdx, [xsi].$Obj(NeoMenu).hSelMenu
        .if xdx == NULL || xdx == [xsi].$Obj(NeoMenu).hBarPopup
          mov ebx, -1
        .endif
      .endif
      .if ebx != 0
        OCall xsi::NeoMenu.BarStep, [xsi].$Obj(NeoMenu).sdBarOpen, ebx
        .if eax != [xsi].$Obj(NeoMenu).sdBarOpen
          mov [xsi].$Obj(NeoMenu).sdBarNext, eax
          mov [xsi].$Obj(NeoMenu).dBarSelect, TRUE
          invoke EndMenu
        .endif
        mov eax, TRUE
        ret
      .endif
    .endif
  .endif
  invoke CallNextHookEx, 0, sdCode, wParam, lParam
  ret
NeoMenuBarHook endp

Method NeoMenu.BarOpen, uses xbx xdi xsi, dIndex:DWORD, dKeyboard:DWORD
  local Params:TPMPARAMS, Pnt:POINT, hHook:HANDLE, dState:DWORD, sdPosY:SDWORD

  SetObject xsi
  mov ebx, dIndex
  .if [xsi].sdBarOpen == -1
    m2m [xsi].dBarSelect, dKeyboard, eax
    invoke GetCursorPos, addr [xsi].BarMouse
    .repeat
      OCall xsi.BarItem, ebx
      .break .if xax == NULL
      mov xdi, xax
      mov dState, $32($invoke(GetMenuState, [xsi].hMenu, ebx, MF_BYPOSITION))
      .break .if dState & (MF_GRAYED or MF_DISABLED)
      mov [xsi].hBarPopup, $invoke(GetSubMenu, [xsi].hMenu, ebx)
      .if xax == 0                                      ;Item without a popup menu
        invoke PostMessage, [xsi].hWnd, WM_COMMAND, [xdi].$Obj(NeoMenuItem).dID, 0
        .break
      .endif

      mov [xsi].sdBarOpen, ebx
      mov [xsi].sdBarNext, -1
      m2z [xsi].hSelMenu
      m2z [xsi].dSelPopup
      OCall xsi.BarInvalidate
      invoke UpdateWindow, [xsi].hWnd

      ;Below the item. Windows moves the popup if there is no room, but not over the item
      mov Params.cbSize, sizeof(TPMPARAMS)
      CloneRect Params.rcExclude, [xdi].$Obj(NeoMenuItem).BarRect, xax
      m2m Pnt.x, Params.rcExclude.left, eax
      m2m Pnt.y, Params.rcExclude.bottom, eax
      invoke MapWindowPoints, [xsi].hWnd, NULL, addr Params.rcExclude, 2
      invoke ClientToScreen, [xsi].hWnd, addr Pnt
      m2m sdPosY, Pnt.y, eax

      mov pNeoMenuBar, xsi
      invoke GetCurrentThreadId
      mov hHook, $invoke(SetWindowsHookEx, WH_MSGFILTER, offset NeoMenuBarHook, NULL, eax)
      .if [xsi].dBarSelect != FALSE
        invoke PostMessage, [xsi].hWnd, WM_KEYDOWN, VK_DOWN, 0
      .endif
      invoke TrackPopupMenuEx, [xsi].hBarPopup, \
                               TPM_LEFTALIGN or TPM_TOPALIGN or TPM_VERTICAL or TPM_LEFTBUTTON, \
                               Pnt.x, sdPosY, [xsi].hWnd, addr Params
      invoke UnhookWindowsHookEx, hHook
      m2z pNeoMenuBar

      mov ebx, [xsi].sdBarNext
      mov [xsi].sdBarOpen, -1
    .until ebx == -1
    m2z [xsi].hBarPopup

    ;The mouse may be over another item now
    invoke GetCursorPos, addr Pnt
    invoke WindowFromPoint, Pnt
    mov ebx, -1
    .if xax == [xsi].hWnd
      invoke ScreenToClient, [xsi].hWnd, addr Pnt
      OCall xsi.BarHit, Pnt.x, Pnt.y
      mov ebx, eax
    .endif
    OCall xsi.BarSetHot, ebx
    OCall xsi.BarInvalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarSetHot
; Purpose:    Highlight the menu bar item under the mouse.
; Arguments:  Arg1: Item index or -1.
; Return:     Nothing.

Method NeoMenu.BarSetHot, uses xsi, sdIndex:SDWORD
  local TME:TRACKMOUSEEVENT

  SetObject xsi
  mov eax, sdIndex
  .if eax != [xsi].sdBarHot
    mov [xsi].sdBarHot, eax
    OCall xsi.BarInvalidate
    .if sdIndex != -1
      mov TME.cbSize, sizeof(TRACKMOUSEEVENT)
      mov TME.dwFlags, TME_LEAVE
      m2m TME.hwndTrack, [xsi].hWnd, xax
      m2z TME.dwHoverTime
      invoke TrackMouseEvent, addr TME
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.BarStep
; Purpose:    Find the next or the previous enabled menu bar item.
; Arguments:  Arg1: Item index or -1.
;             Arg2: 1 = next, -1 = previous.
; Return:     eax = Item index.

Method NeoMenu.BarStep, uses xbx xdi xsi, sdIndex:SDWORD, sdStep:SDWORD
  local sdItemCount:SDWORD

  SetObject xsi
  mov sdItemCount, $32($invoke(GetMenuItemCount, [xsi].hMenu))
  mov edi, eax                                          ;Try each item once
  mov ebx, sdIndex
  .while SDWORD ptr edi > 0
    add ebx, sdStep
    .if SDWORD ptr ebx < 0
      mov ebx, sdItemCount
      dec ebx
    .elseif SDWORD ptr ebx >= sdItemCount
      xor ebx, ebx
    .endif
    invoke GetMenuState, [xsi].hMenu, ebx, MF_BYPOSITION
    .break .if !(eax & (MF_GRAYED or MF_DISABLED))
    dec edi
  .endw
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.ChangeLanguage
; Purpose:    Setup NeoMenu for a new language.
; Arguments:  Arg1: Main menu handle.
;             Arg2: Language ID.
; Return:     Nothing.

Method NeoMenu.ChangeLanguage, uses xsi, hMenu:HMENU, dLanguage:DWORD
  SetObject xsi
  mov eax, dLanguage
  .if eax != [xsi].dLanguage
    mov [xsi].dLanguage, eax
    ;Restore original menu
    OCall [xsi].MenuItemColl::Collection.DisposeAll
    .if [xsi].dClientBar == FALSE
      invoke SetMenu, [xsi].hWnd, [xsi].hMenu
    .endif

    ;Convert main menu
    mrm [xsi].hMenu, hMenu, xax
    OCall xsi.Convert, xax, TRUE

    ;Convert Window menu
    .if [xsi].hMdiWindowMenu != 0
      OCall xsi.WindowMenuRemove, [xsi].hMdiWindowMenu
      OCall xsi.Convert, [xsi].hMdiWindowMenu, FALSE
    .endif
    .if [xsi].dClientBar != FALSE
      invoke SendMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
    .else
      invoke DrawMenuBar, [xsi].hWnd                    ;Redraw MenuBar
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.Convert
; Purpose:    Convert a menu to ownerdraw. For each menuitem a new NeoMenuItem is created and added to
;             an internal collection.
; Arguments:  Arg1: HANDLE of the menu to transform.
;             Arg2: MenuBar flag.
; Return:     Nothing.
; Note:       Windows keeps the size of an item. Setting its bitmap again makes Windows measure it for
;             the current touch mode.

Method NeoMenu.Convert, uses xbx xdi xsi, hMenu:HMENU, dIsMenuBar:DWORD
  local sdItemCount:SDWORD, sdItemIndex:SDWORD, MenuInfo:MENUITEMINFO, cBuffer[256]:CHR
  local dType:DWORD, dLiteral:DWORD, dIconIndex:DWORD, dResID:DWORD
  local pMenuStr:PSTRING, pSCutStr:PSTRING, pHelpStr:PSTRING
  local hDC:HDC, Rect:RECT, hPrevFont:HFONT, dMenubarBreak:DWORD
  local sdMaxRegTextWidth:SDWORD, sdMaxWndTextWidth:SDWORD, sdMaxSCutWidth:SDWORD
  local dTotalHeight:DWORD, dLineHeight:DWORD, dSepHeight:DWORD, dDpi:DWORD
  local pLiteral:POINTER, pChar:POINTER

  SetObject xsi
  mov dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov dSepHeight, $32($invoke(DpiScale, NEO_MENU_SEPARATOR, dDpi))
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFontTxtNorm)
  invoke GetMenuItemCount, hMenu                        ;If hMenu = NULL => returns -1
  mov sdItemCount, eax
  mov MenuInfo.cbSize, sizeof(MenuInfo)
  xor ebx, ebx
  dec ebx
  mov sdMaxRegTextWidth, ebx                            ;Set to -1
  mov sdMaxWndTextWidth, ebx                            ;Set to -1
  mov sdMaxSCutWidth, ebx                               ;Set to -1
  inc ebx
  mov dTotalHeight, ebx                                 ;Set total height to zero
  mov dMenubarBreak, ebx                                ;Reset counter
  mov sdItemIndex, ebx

  .while TRUE
    mov eax, sdItemIndex
    .break .if eax >= sdItemCount
    lea xdi, MenuInfo
    mov MenuInfo.dwTypeData, $addr(cBuffer)             ;Set -> cBuffer
    mov MenuInfo.fMask, MIIM_FTYPE or MIIM_STRING or MIIM_ID or MIIM_SUBMENU or MIIM_DATA or \
                        MIIM_BITMAP or MIIM_STATE       ;fState: MFS_DEFAULT => bold text width
    mov MenuInfo.cch, lengthof cBuffer                  ;Set length of cBuffer in each loop!
    invoke GetMenuItemInfo, hMenu, sdItemIndex, MF_BYPOSITION, xdi
    .if MenuInfo.cch != 0                               ;Skip items that can't be converted
      .if MenuInfo.dwItemData == NULL                   ;Check if menuitem wasn't prev. converted
        ;Determine position of first separator character
        invoke StrLScan, addr cBuffer, NEO_MENU_CHAR_LITERAL   ;Literal indicator char
        mov pLiteral, xax
        invoke StrLScan, addr cBuffer, NEO_MENU_CHAR_RESOURCE  ;Resource redirector char
        .if xax == NULL
          m2m pChar, pLiteral, xdx
        .else
          .if pLiteral != NULL
            mov pChar, $uMin(xax, pLiteral)
          .else
            mov pChar, xax
          .endif
        .endif

        mov dLiteral, TRUE
        .if pChar != NULL
          mov xax, pChar
          .if CHR ptr [xax] == NEO_MENU_CHAR_RESOURCE
            m2z dLiteral
          .endif
          m2z CHR ptr [xax]
        .endif

        ;Identify item type
        .if dIsMenuBar != FALSE
          mov dType, NEO_MENU_TYPE_MAINBAR
        .elseif MenuInfo.hSubMenu != 0
          mov dType, NEO_MENU_TYPE_SUBMENU
        .else
          .if pChar == NULL
             mov dType, NEO_MENU_TYPE_NORMAL
          .else
            lea xbx, cBuffer
            invoke StrLTrim, xbx, xbx
            mov $SubReg(xax, sizeof(CHR)), [xbx]
            .if $SubReg(xax, sizeof(CHR)) == NEO_MENU_CHAR_CHECK
              mov dType, NEO_MENU_TYPE_CHECK
            .elseif $SubReg(xax, sizeof(CHR)) == NEO_MENU_CHAR_RADIO
              mov dType, NEO_MENU_TYPE_RADIO
            .elseif $SubReg(xax, sizeof(CHR)) == NEO_MENU_CHAR_SEPARATOR
              mov dType, NEO_MENU_TYPE_SEPARATOR
            .elseif $SubReg(xax, sizeof(CHR)) == NEO_MENU_CHAR_SIDEBAR
              mov dType, NEO_MENU_TYPE_SIDEBAR
              inc dMenubarBreak
            .else
              mov dType, NEO_MENU_TYPE_NORMAL
            .endif
          .endif
        .endif

        ;Extract icon index
        mov dIconIndex, NEO_MENU_NO_IMAGE
        .if (pChar != NULL) && ((dType == NEO_MENU_TYPE_MAINBAR) || \
            (dType == NEO_MENU_TYPE_NORMAL) || (dType == NEO_MENU_TYPE_SUBMENU))
          .if $invoke(StrLength, addr cBuffer) != 0
            invoke dec2dword, addr cBuffer
            mov dIconIndex, eax
          .endif
        .endif

        ;Get menu text & help
        m2z dResID
        .if pChar == NULL
          mov pChar, $addr(cBuffer)
        .else
          add pChar, sizeof(CHR)
        .endif

        .if dLiteral == FALSE
          invoke dec2dword, pChar
          add eax, [xsi].dLanguage
          mov dResID, eax
          mov pChar, $addr(cBuffer)
          invoke LoadString, hInstance, dResID, pChar, lengthof(cBuffer) - 1
          if DEBUGGING
          .if eax == 0
            invoke StrCopy, pChar, offset cNeoResStrNotFound
          .endif
          endif
        .endif

        ;Get help string or help resource ID
        invoke StrLScan, pChar, NEO_MENU_CHAR_RESOURCE      ;Resource redirector char
        .if xax == NULL
          invoke StrLScan, pChar, NEO_MENU_CHAR_LITERAL     ;Literal indicator char
          .if xax == NULL
            m2z pHelpStr
          .else
            m2z CHR ptr [xax]                           ;Set ZTC for menu text
            add xax, sizeof(CHR)
            mov pHelpStr, $invoke(StrNew, xax)
            m2z dResID
          .endif
        .else
          m2z CHR ptr [xax]                             ;Set ZTC
          add xax, sizeof(CHR)
          invoke dec2dword, xax
          add eax, [xsi].dLanguage
          mov dResID, eax
        .endif

        ;Get menu text & shortcut
        invoke StrLScan, pChar, NEO_MENU_CHAR_SHORTCUT
        .if xax == NULL
          invoke StrLScan, pChar, NEO_MENU_CHAR_TAB
        .endif
        .if xax == NULL
          m2z pSCutStr
        .else
          m2z CHR ptr [xax]                             ;Set ZTC
          add xax, sizeof(CHR)
          mov pSCutStr, $invoke(StrNew, xax)
        .endif
        mov pMenuStr, $invoke(StrNew, pChar)

        ;Get help from resource ID
        .if dResID != 0
          invoke LoadString, hInstance, dResID, addr cBuffer, lengthof(cBuffer) - 1
          .if eax == 0
            if DEBUGGING
              invoke StrNew, offset cNeoResStrNotFound
            else
              xor eax, eax
            endif
          .else
            invoke StrNew, addr cBuffer
          .endif
          mov pHelpStr, xax
        .endif

        ;Create NeoMenuItem & initialize it
        New NeoMenuItem
        .if xax != NULL
          lea xcx, [xax].$Obj(NeoMenuItem).Msaa
          mov MenuInfo.dwItemData, xcx                  ;See ItemDataToObj
          OCall [xsi].MenuItemColl::Collection.Insert, xax
          OCall xax::NeoMenuItem.Init, xsi, hMenu, MenuInfo.wID, dType, \
                                          pMenuStr, pSCutStr, pHelpStr, dIconIndex

          ;Modify menu
          BitSet MenuInfo.fType, MFT_OWNERDRAW          ;Set always the OwnerDraw flag
          .if dMenubarBreak == 1
            inc dMenubarBreak
          .elseif dMenubarBreak == 2                    ;if dMenubarBreak > 2 also ignored
            BitSet MenuInfo.fType, MFT_MENUBARBREAK     ;Set Menubar break flag
            inc dMenubarBreak
          .endif
          ;Set MIIM_BITMAP to retrigger WM_MEASUREITEM messages
          mov MenuInfo.fMask, MIIM_FTYPE or MIIM_DATA or MIIM_BITMAP
          invoke SetMenuItemInfo, hMenu, sdItemIndex, MF_BYPOSITION, xdi  ;Store new menu info
        .endif
      .endif

      ;Calculate MenuItem metrics of all items in a menu
      ;Calculate height
      invoke DpiGetSystemMetric, SM_CYMENU, dDpi
      inc eax
      mov ecx, [xsi].ImageSize.y
      add ecx, 2*NEO_MENU_ICON_BORDER
      .if ecx > eax
        mov eax, ecx
      .endif
      mov dLineHeight, eax

      ;Calculate width
      xor eax, eax
      mov xbx, MenuInfo.dwItemData                      ;Restore NeoMenuItem
      ItemDataToObj xbx
      mov Rect.left, eax
      mov Rect.top, eax
      mov Rect.right, eax
      mov Rect.bottom, eax

      mov eax, [xbx].$Obj(NeoMenuItem).dType
      .if eax == NEO_MENU_TYPE_MAINBAR
        invoke SelectObject, hDC, [xsi].hFontTxtNorm
        invoke DrawText, hDC, [xbx].$Obj(NeoMenuItem).pMenuStr, -1, \
                         addr Rect, DT_CALCRECT or DT_SINGLELINE
        m2m [xbx].$Obj(NeoMenuItem).dMaxTextWidth, Rect.right, eax
        m2z [xbx].$Obj(NeoMenuItem).dMaxSCutWidth
        m2m [xbx].$Obj(NeoMenuItem).dHeight, Rect.bottom, eax

      .elseif eax == NEO_MENU_TYPE_SEPARATOR
        mov xax, [xbx].$Obj(NeoMenuItem).pMenuStr
        .if xax != NULL && CHR ptr [xax] != 0
          invoke SelectObject, hDC, [xsi].hFontSep
          invoke DrawText, hDC, [xbx].$Obj(NeoMenuItem).pMenuStr, -1, \
                           addr Rect, DT_CALCRECT or DT_SINGLELINE
          mov eax, Rect.right
          .if SDWORD ptr eax > sdMaxRegTextWidth
            mov sdMaxRegTextWidth, eax
          .endif
          mov eax, dLineHeight
        .else
          mov eax, dSepHeight                           ;Only a line
        .endif
        mov [xbx].$Obj(NeoMenuItem).dHeight, eax
        add dTotalHeight, eax

      .elseif eax == NEO_MENU_TYPE_SIDEBAR
        ;No action

      .else
        .ifBitSet MenuInfo.fState, MFS_DEFAULT
          mov xax, [xsi].hFontTxtBold
        .else
          mov xax, [xsi].hFontTxtNorm
        .endif
        invoke SelectObject, hDC, xax
        .if [xbx].$Obj(NeoMenuItem).pMenuStr == NULL
          xor eax, eax
        .else
          invoke DrawText, hDC, [xbx].$Obj(NeoMenuItem).pMenuStr, -1, \
                           addr Rect, DT_CALCRECT or DT_LEFT or DT_SINGLELINE
          mov [xbx].$Obj(NeoMenuItem).dHeight, eax
          mov eax, Rect.right
        .endif

        mov ecx, [xbx].$Obj(NeoMenuItem).dID
        .if ecx < 50000 || ecx > 50009
          .if SDWORD ptr eax > sdMaxRegTextWidth
            mov sdMaxRegTextWidth, eax                  ;Store max regular text width
          .endif
        .else
          .if SDWORD ptr eax > sdMaxWndTextWidth
            mov sdMaxWndTextWidth, eax                  ;Store max window text width
          .endif
        .endif

        mov xax, [xbx].$Obj(NeoMenuItem).pSCutStr
        .if xax == NULL
          xor eax, eax
        .else
          invoke DrawText, hDC, [xbx].$Obj(NeoMenuItem).pSCutStr, -1, \
                           addr Rect, DT_CALCRECT or DT_RIGHT or DT_SINGLELINE
          mov eax, Rect.right
        .endif
        .if eax > sdMaxSCutWidth
          mov sdMaxSCutWidth, eax                       ;Store max ShortCut width
        .endif
        mov eax, dLineHeight
        add eax, [xsi].dItemExtra                       ;Touch: larger targets
        mov [xbx].$Obj(NeoMenuItem).dHeight, eax
        add dTotalHeight, eax
      .endif
    .endif
    inc sdItemIndex
  .endw

  ;Store MenuItem metrics on all NeoMenuItems except MenuBar items
  .if dIsMenuBar == FALSE
    xor ebx, ebx
    .while SDWORD ptr ebx < sdItemCount                 ;-1 if failed
      mov MenuInfo.fMask, MIIM_FTYPE or MIIM_DATA or MIIM_BITMAP
      m2z MenuInfo.dwItemData
      invoke GetMenuItemInfo, hMenu, ebx, MF_BYPOSITION, addr MenuInfo
      mov xax, MenuInfo.dwItemData
      .if xax != NULL
        ItemDataToObj xax
        mov ecx, [xax].$Obj(NeoMenuItem).dType
        .if ecx == NEO_MENU_TYPE_SIDEBAR
          m2m [xax].$Obj(NeoMenuItem).dHeight, dTotalHeight, ecx
        .else
          ;Popup item
          .if [xax].$Obj(NeoMenuItem).dID < 50000 || [xax].$Obj(NeoMenuItem).dID > 50009
            ;Regular popup item
            .if sdMaxRegTextWidth > 0
              mov ecx, sdMaxWndTextWidth
              .if sdMaxSCutWidth > 0
                sub ecx, sdMaxSCutWidth
                sub ecx, NEO_MENU_CX_SCUT
              .endif
              .if ecx < sdMaxRegTextWidth
                mov ecx, sdMaxRegTextWidth
              .endif
            .else
              xor ecx, ecx
            .endif
            mov [xax].$Obj(NeoMenuItem).dMaxTextWidth, ecx
            .if sdMaxSCutWidth > 0
              mov ecx, sdMaxSCutWidth
            .else
              xor ecx, ecx
            .endif
            mov [xax].$Obj(NeoMenuItem).dMaxSCutWidth, ecx
          .else
            ;Window popup item
            .if sdMaxWndTextWidth > 0
              mov ecx, sdMaxWndTextWidth
            .else
              xor ecx, ecx
            .endif
            mov [xax].$Obj(NeoMenuItem).dMaxTextWidth, ecx
            mov [xax].$Obj(NeoMenuItem).dMaxSCutWidth, 0
          .endif
        .endif
        invoke SetMenuItemInfo, hMenu, ebx, MF_BYPOSITION, addr MenuInfo  ;Measure it again
      .endif
      inc ebx
    .endw
  .endif

  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.Done
; Purpose:    Finalize NeoMenu object.
; Arguments:  None.
; Return:     Nothing.

Method NeoMenu.Done, uses xsi
  SetObject xsi
  mov [xsi].dFlashStop, TRUE
  .while ([xsi].dFlags & NMF_FLASHING)
    invoke Sleep, 10
  .endw
  m2z [xsi].dFlashStop

  invoke DeleteObject, [xsi].hFontSep
  invoke DeleteObject, [xsi].hFontTxtNorm
  invoke DeleteObject, [xsi].hFontTxtBold
  .if [xsi].hMenuBarBrush != 0
    invoke DeleteObject, [xsi].hMenuBarBrush
    m2z [xsi].hMenuBarBrush
  .endif
  .if [xsi].hPopupBrush != 0
    invoke DeleteObject, [xsi].hPopupBrush
    m2z [xsi].hPopupBrush
  .endif
  Destroy [xsi].pNeoMdiMenu                               ;Safe Kill
  OCall [xsi].MenuItemColl::Collection.Done
  .if [xsi].Images.hImageList != 0
    OCall [xsi].Images::MaskedImageList.Done
  .endif
  OCall [xsi].Canvas::PixelCanvas.Done
  .if [xsi].dClientBar != FALSE
    invoke DestroyMenu, [xsi].hMenu                     ;The window doesn't own it any more
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawBarLine
; Purpose:    Paint the line that Windows leaves between the menu bar and the client area.
; Arguments:  None.
; Return:     Nothing.

Method NeoMenu.DrawBarLine, uses xbx xsi
  local WRect:RECT, CRect:RECT, Pt:POINT

  SetObject xsi
  mov xbx, $invoke(GetMenu, [xsi].hWnd)
  invoke IsIconic, [xsi].hWnd
  .if xbx != 0 && eax == FALSE
    invoke GetWindowRect, [xsi].hWnd, addr WRect
    invoke GetClientRect, [xsi].hWnd, addr CRect
    m2z Pt.x
    m2z Pt.y
    invoke ClientToScreen, [xsi].hWnd, addr Pt
    mov eax, Pt.x
    sub eax, WRect.left
    add CRect.left, eax
    add CRect.right, eax
    mov eax, Pt.y
    sub eax, WRect.top
    mov CRect.bottom, eax
    dec eax
    mov CRect.top, eax
    mov xbx, $invoke(GetWindowDC, [xsi].hWnd)
    .if xbx != 0
      invoke FillRect, xbx, addr CRect, [xsi].hMenuBarBrush
      invoke ReleaseDC, [xsi].hWnd, xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawMark
; Purpose:    Draw a check mark, a radio mark or the arrow of a submenu.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
;             Arg2: NEO_MARK_xxx.
; Return:     Nothing.

Method NeoMenu.DrawMark, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT, dMark:DWORD
  local Points[3]:PXC_POINT, r4Unit:REAL4, r4Center:REAL4, r4Line:REAL4
  local dDpi:DWORD, dSize:DWORD, sdPosX:SDWORD, sdPosY:SDWORD, dBack:COLORREF, dColor:COLORREF

  SetObject xsi
  mov xdi, pDIS
  mov dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  invoke DpiScale, NEO_MENU_IMAGE, dDpi
  mov ebx, eax
  mov eax, [xdi].DRAWITEMSTRUCT.rcItem.bottom
  sub eax, [xdi].DRAWITEMSTRUCT.rcItem.top
  .if eax < ebx
    mov ebx, eax
  .endif
  mov dSize, ebx
  .if ebx != 0
    ;Position: centered in the image column or at the right border
    sub eax, ebx
    shr eax, 1
    add eax, [xdi].DRAWITEMSTRUCT.rcItem.top
    mov sdPosY, eax
    .if dMark == NEO_MARK_ARROW
      mov eax, [xdi].DRAWITEMSTRUCT.rcItem.right
      sub eax, ebx
    .else
      mov eax, [xsi].ImageSize.x
      sub eax, ebx
      sar eax, 1
      add eax, [xdi].DRAWITEMSTRUCT.rcItem.left
      add eax, NEO_MENU_ICON_BORDER
    .endif
    mov sdPosX, eax

    OCall xsi.GetItemColors, [xdi].DRAWITEMSTRUCT.itemState
    mov dColor, edx
    OCall [xsi].pTheme::NeoTheme.GetColor, eax
    or eax, 0FF000000h
    mov dBack, eax
    OCall [xsi].pTheme::NeoTheme.GetColor, dColor
    or eax, 0FF000000h
    mov dColor, eax

    .if ebx != [xsi].Canvas.dWidth
      OCall [xsi].Canvas::PixelCanvas.Init, xsi, ebx, ebx
    .endif
    OCall [xsi].Canvas::PixelCanvas.FillArea, NULL, dBack, PXC_OP_COPY

    fild dDpi
    fmul $CReal4(0.010416667)                           ;1/96
    fstp r4Unit
    fild dSize
    fmul $CReal4(0.5)
    fsub $CReal4(0.5)                                   ;PixelCanvas: x.0 = center of a pixel
    fstp r4Center
    lea xbx, Points
    fld r4Unit                                          ;st(0) = 1 pixel at 96 DPI
    .if dMark == NEO_MARK_CHECK                         ;(-4, 0), (-1, 3), (4, -3)
      fld $CReal4(-4.0)
      fmul st(0), st(1)
      fadd r4Center
      fstp [xbx + 0*sizeof(PXC_POINT)].PXC_POINT.x
      fld r4Center
      fstp [xbx + 0*sizeof(PXC_POINT)].PXC_POINT.y
      fld r4Center
      fsub st(0), st(1)
      fstp [xbx + 1*sizeof(PXC_POINT)].PXC_POINT.x
      fld $CReal4(3.0)
      fmul st(0), st(1)
      fadd r4Center
      fstp [xbx + 1*sizeof(PXC_POINT)].PXC_POINT.y
      fld $CReal4(4.0)
      fmul st(0), st(1)
      fadd r4Center
      fstp [xbx + 2*sizeof(PXC_POINT)].PXC_POINT.x
      fld $CReal4(-3.0)
      fmul st(0), st(1)
      fadd r4Center
      fstp [xbx + 2*sizeof(PXC_POINT)].PXC_POINT.y
    .elseif dMark == NEO_MARK_ARROW                     ;(-2, -4), (2, 0), (-2, 4)
      fld $CReal4(-2.0)
      fmul st(0), st(1)
      fadd r4Center
      fst  [xbx + 0*sizeof(PXC_POINT)].PXC_POINT.x
      fstp [xbx + 2*sizeof(PXC_POINT)].PXC_POINT.x
      fld $CReal4(-4.0)
      fmul st(0), st(1)
      fadd r4Center
      fstp [xbx + 0*sizeof(PXC_POINT)].PXC_POINT.y
      fld $CReal4(2.0)
      fmul st(0), st(1)
      fadd r4Center
      fstp [xbx + 1*sizeof(PXC_POINT)].PXC_POINT.x
      fld r4Center
      fstp [xbx + 1*sizeof(PXC_POINT)].PXC_POINT.y
      fld $CReal4(4.0)
      fmul st(0), st(1)
      fadd r4Center
      fstp [xbx + 2*sizeof(PXC_POINT)].PXC_POINT.y
    .endif
    .if dMark == NEO_MARK_RADIO                         ;Dot: a very short line with round ends
      fmul $CReal4(6.0)
      fstp r4Line
      fld r4Center
      fadd $CReal4(0.01)
      fstp r4Unit
      OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4Center, r4Center, \
                                                      r4Unit, r4Center, r4Line, dColor
    .else
      fmul $CReal4(1.5)
      fstp r4Line
      OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Points, 3, r4Line, dColor
    .endif
    invoke BitBlt, [xdi].DRAWITEMSTRUCT.hDC, sdPosX, sdPosY, dSize, dSize, \
                   [xsi].Canvas.hDC, 0, 0, SRCCOPY
    invoke GdiFlush                                     ;PixelCanvas accesses the bitmap directly
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawMenuBarBkgnd
; Purpose:    Draw the background of a menu bar item.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawMenuBarBkgnd, uses xdi xsi, pDIS:PDRAWITEMSTRUCT
  local Rct:RECT

  SetObject xsi
  mov xdi, pDIS
  .if [xdi].DRAWITEMSTRUCT.itemState & (ODS_HOTLIGHT or ODS_SELECTED)
    CloneRect Rct, [xdi].DRAWITEMSTRUCT.rcItem, xax
    .if [xsi].dBarRow != 0                              ;The caption is higher than a menu bar
      invoke DpiGetForWindow, [xsi].hWnd
      invoke DpiScale, NEO_MENU_BAR_INSET, eax
      add Rct.top, eax
      sub Rct.bottom, eax
    .endif
    mov eax, NTC_ACCENT
    .if [xsi].dBarRow != 0
      mov eax, NTC_CAPTION_SELECT
    .endif
    OCall xsi.FillColor, [xdi].DRAWITEMSTRUCT.hDC, addr Rct, eax
  .else
    .if [xsi].dBarRow != 0 && [xsi].dFlashOn == FALSE
      mov eax, NTC_CAPTION
      .ifBitSet [xdi].DRAWITEMSTRUCT.itemState, ODS_INACTIVE
        mov eax, NTC_CAPTION_INACTIVE
      .endif
      OCall xsi.FillColor, [xdi].DRAWITEMSTRUCT.hDC, addr [xdi].DRAWITEMSTRUCT.rcItem, eax
    .else
      invoke FillRect, [xdi].DRAWITEMSTRUCT.hDC, addr [xdi].DRAWITEMSTRUCT.rcItem, [xsi].hMenuBarBrush
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawMenuBarIcon
; Purpose:    Draw a MenuBar menu icon.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.
; Note:       Currently not used!

Method NeoMenu.DrawMenuBarIcon,, pDIS:PDRAWITEMSTRUCT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawMenuBarText
; Purpose:    Draw the text of a menu bar item.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawMenuBarText, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT
  local Rct:RECT, dPrevDC:DWORD, dFlags:DWORD, dColor:DWORD

  SetObject xsi
  mov xdi, pDIS
  mov xbx, [xdi].DRAWITEMSTRUCT.itemData                ;xbx -> NeoMenuItem
  ItemDataToObj xbx
  .if [xbx].$Obj(NeoMenuItem).pMenuStr != NULL
    mov dColor, NTC_WINDOWTEXT
    mov eax, [xdi].DRAWITEMSTRUCT.itemState
    .if eax & (ODS_HOTLIGHT or ODS_SELECTED)
      mov dColor, NTC_ACCENT_TEXT
    .elseif eax & (ODS_INACTIVE or ODS_GRAYED)
      mov dColor, NTC_TEXT_DISABLED
    .endif
    .if [xsi].dBarRow != 0
      .if dColor == NTC_WINDOWTEXT
        mov dColor, NTC_CAPTION_TEXT
      .elseif dColor == NTC_TEXT_DISABLED
        mov dColor, NTC_CAPTION_DISABLED
      .else
        mov dColor, NTC_CAPTION_SELTEXT
      .endif
    .endif
    mov dFlags, DT_CENTER or DT_VCENTER or DT_SINGLELINE
    .ifBitSet [xdi].DRAWITEMSTRUCT.itemState, ODS_NOACCEL
      or dFlags, DT_HIDEPREFIX
    .endif
    CloneRect Rct, [xdi].DRAWITEMSTRUCT.rcItem, xax
    add Rct.left, NEO_MENU_BAR_LEFT_MARGIN
    sub Rct.right, NEO_MENU_BAR_RIGHT_MARGIN
    mov dPrevDC, $32($invoke(SaveDC, [xdi].DRAWITEMSTRUCT.hDC))
    invoke SelectObject, [xdi].DRAWITEMSTRUCT.hDC, [xsi].hFontTxtNorm
    invoke SetBkMode, [xdi].DRAWITEMSTRUCT.hDC, TRANSPARENT
    OCall xsi.GetBarColor, dColor
    .if [xsi].dFlashOn != FALSE && !([xdi].DRAWITEMSTRUCT.itemState & (ODS_HOTLIGHT or ODS_SELECTED))
      ;Black or white on the flash color. Brightness = (299*R + 587*G + 114*B)/1000
      movzx eax, BYTE ptr [xsi].MenuBarBkColor
      imul ecx, eax, 299
      movzx eax, BYTE ptr [xsi].MenuBarBkColor[1]
      imul eax, eax, 587
      add ecx, eax
      movzx eax, BYTE ptr [xsi].MenuBarBkColor[2]
      imul eax, eax, 114
      add ecx, eax
      xor eax, eax
      .if ecx < 128*1000
        mov eax, 00FFFFFFh
      .endif
    .endif
    invoke SetTextColor, [xdi].DRAWITEMSTRUCT.hDC, eax
    invoke DrawText, [xdi].DRAWITEMSTRUCT.hDC, [xbx].$Obj(NeoMenuItem).pMenuStr, -1, addr Rct, dFlags
    invoke RestoreDC, [xdi].DRAWITEMSTRUCT.hDC, dPrevDC
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawPopupBkgnd
; Purpose:    Draw the background of a popup item.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawPopupBkgnd, uses xdi xsi, pDIS:PDRAWITEMSTRUCT
  SetObject xsi
  mov xdi, pDIS
  OCall xsi.GetItemColors, [xdi].DRAWITEMSTRUCT.itemState
  OCall xsi.FillColor, [xdi].DRAWITEMSTRUCT.hDC, addr [xdi].DRAWITEMSTRUCT.rcItem, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawPopupCheck
; Purpose:    Draw the mark of a check item.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawPopupCheck,, pDIS:PDRAWITEMSTRUCT
  SetObject xcx
  ?mov xdx, pDIS
  .ifBitSet [xdx].DRAWITEMSTRUCT.itemState, ODS_CHECKED
    OCall xcx.DrawMark, xdx, NEO_MARK_CHECK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawPopupIcon
; Purpose:    Draw a popup menu icon with the ImageList.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawPopupIcon, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT
  local Rect:RECT, BackColor:COLORREF, TextColor:COLORREF

  SetObject xsi
  mov xdi, pDIS
  mov xbx, [xdi].DRAWITEMSTRUCT.itemData
  ItemDataToObj xbx
  CloneRect Rect, [xdi].DRAWITEMSTRUCT.rcItem
  .if [xbx].$Obj(NeoMenuItem).dIconIndex != NEO_MENU_NO_IMAGE
    mov eax, Rect.bottom
    sub eax, Rect.top
    sub eax, [xsi].ImageSize.y
    shr eax, 1
    add Rect.top, eax
    mov eax, Rect.top
    add eax, [xsi].ImageSize.y
    mov Rect.bottom, eax
    add Rect.left, NEO_MENU_ICON_BORDER
    mov eax, Rect.left
    add eax, [xsi].ImageSize.x
    mov Rect.right, eax
    .ifBitSet [xdi].DRAWITEMSTRUCT.itemState, ODS_GRAYED
      ;Disabled
      mov BackColor, $32($OCall([xsi].pTheme::NeoTheme.GetColor, NTC_FACE))
      mov TextColor, $32($OCall([xsi].pTheme::NeoTheme.GetColor, NTC_TEXT))
      mov xcx, [xsi].pImgList
      DCall xcx::MaskedImageList.DrawGray, [xbx].$Obj(NeoMenuItem).dIconIndex, [xdi].DRAWITEMSTRUCT.hDC, \
                                           Rect.left, Rect.top, BackColor, TextColor
    .elseif !([xdi].DRAWITEMSTRUCT.itemState & ODS_SELECTED)
      mov BackColor, $32($OCall([xsi].pTheme::NeoTheme.GetColor, NTC_FACE))
      mov TextColor, $32($OCall([xsi].pTheme::NeoTheme.GetColor, NTC_TEXT))
      mov xcx, [xsi].pImgList
      DCall xcx::MaskedImageList.DrawBright, [xbx].$Obj(NeoMenuItem).dIconIndex, [xdi].DRAWITEMSTRUCT.hDC, \
                                             Rect.left, Rect.top, BackColor, TextColor
    .else
      OCall [xsi].pImgList::MaskedImageList.Draw, [xbx].$Obj(NeoMenuItem).dIconIndex, \
                                                  [xdi].DRAWITEMSTRUCT.hDC, \
                                                  Rect.left, Rect.top
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawPopupRadio
; Purpose:    Draw the mark of a radio item.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawPopupRadio,, pDIS:PDRAWITEMSTRUCT
  SetObject xcx
  ?mov xdx, pDIS
  .ifBitSet [xdx].DRAWITEMSTRUCT.itemState, ODS_CHECKED
    OCall xcx.DrawMark, xdx, NEO_MARK_RADIO
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawPopupSeparator
; Purpose:    Draw a separator line with an optional text.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawPopupSeparator, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT
  local Rct:RECT, TextRect:RECT, dPrevDC:DWORD

  SetObject xsi
  mov xdi, pDIS
  mov xbx, [xdi].DRAWITEMSTRUCT.itemData                ;xbx -> NeoMenuItem
  ItemDataToObj xbx
  OCall xsi.FillColor, [xdi].DRAWITEMSTRUCT.hDC, addr [xdi].DRAWITEMSTRUCT.rcItem, NTC_FACE
  CloneRect Rct, [xdi].DRAWITEMSTRUCT.rcItem, xax
  mov eax, Rct.top
  add eax, Rct.bottom
  sar eax, 1
  mov Rct.top, eax
  inc eax
  mov Rct.bottom, eax
  add Rct.left, NEO_MENU_CX_SEP_MARGIN
  sub Rct.right, NEO_MENU_CX_SEP_MARGIN
  OCall xsi.FillColor, [xdi].DRAWITEMSTRUCT.hDC, addr Rct, NTC_BORDER_DISABLED

  mov xax, [xbx].$Obj(NeoMenuItem).pMenuStr
  .if xax != NULL && CHR ptr [xax] != 0
    mov dPrevDC, $32($invoke(SaveDC, [xdi].DRAWITEMSTRUCT.hDC))
    invoke SelectObject, [xdi].DRAWITEMSTRUCT.hDC, [xsi].hFontSep
    invoke SetBkMode, [xdi].DRAWITEMSTRUCT.hDC, TRANSPARENT
    ;Interrupt the line
    invoke MemZero, addr TextRect, sizeof(RECT)
    invoke DrawText, [xdi].DRAWITEMSTRUCT.hDC, [xbx].$Obj(NeoMenuItem).pMenuStr, -1, \
                     addr TextRect, DT_CALCRECT or DT_SINGLELINE
    mov ecx, TextRect.right
    add ecx, 2*NEO_MENU_CX_SCUT/4                           ;Room at both sides
    mov eax, Rct.left
    add eax, Rct.right
    sub eax, ecx
    sar eax, 1
    mov Rct.left, eax
    add eax, ecx
    mov Rct.right, eax
    OCall xsi.FillColor, [xdi].DRAWITEMSTRUCT.hDC, addr Rct, NTC_FACE
    OCall [xsi].pTheme::NeoTheme.GetColor, NTC_TEXT_DISABLED
    invoke SetTextColor, [xdi].DRAWITEMSTRUCT.hDC, eax
    invoke DrawText, [xdi].DRAWITEMSTRUCT.hDC, [xbx].$Obj(NeoMenuItem).pMenuStr, -1, \
                     addr [xdi].DRAWITEMSTRUCT.rcItem, DT_CENTER or DT_SINGLELINE or DT_VCENTER
    invoke RestoreDC, [xdi].DRAWITEMSTRUCT.hDC, dPrevDC
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawPopupText
; Purpose:    Draw the text and the shortcut of a popup item.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawPopupText, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT
  local Rct:RECT, dPrevDC:DWORD, dFlags:DWORD

  SetObject xsi
  mov xdi, pDIS
  mov xbx, [xdi].DRAWITEMSTRUCT.itemData                ;xbx -> NeoMenuItem
  ItemDataToObj xbx
  mov dPrevDC, $32($invoke(SaveDC, [xdi].DRAWITEMSTRUCT.hDC))
  .ifBitSet [xdi].DRAWITEMSTRUCT.itemState, ODS_DEFAULT
    mov xax, [xsi].hFontTxtBold
  .else
    mov xax, [xsi].hFontTxtNorm
  .endif
  invoke SelectObject, [xdi].DRAWITEMSTRUCT.hDC, xax
  invoke SetBkMode, [xdi].DRAWITEMSTRUCT.hDC, TRANSPARENT
  OCall xsi.GetItemColors, [xdi].DRAWITEMSTRUCT.itemState
  OCall [xsi].pTheme::NeoTheme.GetColor, edx
  invoke SetTextColor, [xdi].DRAWITEMSTRUCT.hDC, eax

  CloneRect Rct, [xdi].DRAWITEMSTRUCT.rcItem, xax
  mov eax, [xsi].ImageSize.x
  add eax, 2*NEO_MENU_ICON_BORDER + NEO_MENU_CX_GAP + NEO_MENU_POPUP_LEFT_MARGIN
  add Rct.left, eax
  mov dFlags, DT_LEFT or DT_VCENTER or DT_SINGLELINE
  .ifBitSet [xdi].DRAWITEMSTRUCT.itemState, ODS_NOACCEL
    or dFlags, DT_HIDEPREFIX
  .endif
  .if [xbx].$Obj(NeoMenuItem).pMenuStr != NULL
    invoke DrawText, [xdi].DRAWITEMSTRUCT.hDC, [xbx].$Obj(NeoMenuItem).pMenuStr, -1, addr Rct, dFlags
  .endif
  .if [xbx].$Obj(NeoMenuItem).pSCutStr != NULL
    sub Rct.right, NEO_MENU_POPUP_RIGHT_MARGIN
    invoke DrawText, [xdi].DRAWITEMSTRUCT.hDC, [xbx].$Obj(NeoMenuItem).pSCutStr, -1, \
                     addr Rct, DT_RIGHT or DT_VCENTER or DT_SINGLELINE
  .endif
  invoke RestoreDC, [xdi].DRAWITEMSTRUCT.hDC, dPrevDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawSidebarBkgnd
; Purpose:    Draw a Sidebar background.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawSidebarBkgnd, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT
  local hMemDC:HDC, hMemPrvBmp:HBITMAP, hBmp:HBITMAP, BmpInfo:BITMAP
  local dWidth:DWORD, dBmpWidth:DWORD, dBmpHeight:DWORD, dPrevMode:DWORD, PrevOrg:POINT
  local cResName[128]:CHR

  SetObject xsi
  mov xdi, pDIS
  mov xbx, [xdi].DRAWITEMSTRUCT.itemData
  ItemDataToObj xbx
  .if [xbx].$Obj(NeoMenuItem).pHelpStr != NULL
    invoke DpiGetForWindow, [xsi].hWnd
    mov dWidth, $32($invoke(DpiScale, NEO_MENU_SIDEBAR_WIDTH, eax))
    mov hBmp, 0
    .if dWidth != NEO_MENU_SIDEBAR_WIDTH
      ;Scaled sidebar: use the large bitmap if the program has one
      invoke StrCCopy, addr cResName, [xbx].$Obj(NeoMenuItem).pHelpStr, lengthof(cResName) - 4
      invoke StrCat, addr cResName, $OfsCStr("_HD")
      mov hBmp, $invoke(LoadBitmap, hInstance, addr cResName)
    .endif
    .if hBmp == 0
      mov hBmp, $invoke(LoadBitmap, hInstance, [xbx].$Obj(NeoMenuItem).pHelpStr)
      ASSERT xax, "NeoMenu.DrawSidebarBkgnd failed to load bitmap"
    .endif
    .if hBmp != 0
      mov hMemDC, $invoke(CreateCompatibleDC, [xdi].DRAWITEMSTRUCT.hDC)
      mov hMemPrvBmp, $invoke(SelectObject, hMemDC, hBmp)
      invoke GetObject, hBmp, sizeof(BmpInfo), addr BmpInfo
      .if dWidth == NEO_MENU_SIDEBAR_WIDTH
        ;Copy the pixels 1:1
        mov dBmpWidth, NEO_MENU_SIDEBAR_WIDTH
        m2m dBmpHeight, BmpInfo.bmHeight, eax
      .else
        ;Keep the proportions of the bitmap
        m2m dBmpWidth, BmpInfo.bmWidth, eax
        mov dBmpHeight, $32($invoke(MulDiv, BmpInfo.bmHeight, dWidth, BmpInfo.bmWidth))
        mov dPrevMode, $32($invoke(SetStretchBltMode, [xdi].DRAWITEMSTRUCT.hDC, HALFTONE))
        invoke SetBrushOrgEx, [xdi].DRAWITEMSTRUCT.hDC, 0, 0, addr PrevOrg  ;Required by HALFTONE
      .endif

      ;Bitmap at the bottom of the menu
      mov ebx, [xbx].$Obj(NeoMenuItem).dHeight
      sub ebx, dBmpHeight                               ;ebx = height above the bitmap
      mov eax, [xdi].DRAWITEMSTRUCT.rcItem.top
      add eax, ebx
      invoke StretchBlt, [xdi].DRAWITEMSTRUCT.hDC, \
               [xdi].DRAWITEMSTRUCT.rcItem.left, eax, dWidth, dBmpHeight, \
               hMemDC, 0, 0, dBmpWidth, BmpInfo.bmHeight, SRCCOPY
      ;Fill the space above with the first row of the bitmap
      .if SDWORD ptr ebx > 0
        invoke StretchBlt, [xdi].DRAWITEMSTRUCT.hDC, \
                 [xdi].DRAWITEMSTRUCT.rcItem.left, [xdi].DRAWITEMSTRUCT.rcItem.top, \
                 dWidth, ebx, \
                 hMemDC, 0, 0, dBmpWidth, 1, SRCCOPY
      .endif

      .if dWidth != NEO_MENU_SIDEBAR_WIDTH
        invoke SetBrushOrgEx, [xdi].DRAWITEMSTRUCT.hDC, PrevOrg.x, PrevOrg.y, NULL
        invoke SetStretchBltMode, [xdi].DRAWITEMSTRUCT.hDC, dPrevMode
      .endif
      invoke DeleteObject, $invoke(SelectObject, hMemDC, hMemPrvBmp)
      invoke DeleteDC, hMemDC
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.DrawSidebarText
; Purpose:    Draw a Sidebar text.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoMenu.DrawSidebarText,, pDIS:PDRAWITEMSTRUCT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.FillColor
; Purpose:    Fill a RECT with a color of the theme.
; Arguments:  Arg1: Device context HANDLE.
;             Arg2: -> RECT.
;             Arg3: NTC_xxx.
; Return:     Nothing.

Method NeoMenu.FillColor, uses xbx, hDC:HDC, pRect:PRECT, dIndex:DWORD
  SetObject xcx
  OCall xcx.GetBarColor, dIndex
  mov ebx, $32($invoke(SetDCBrushColor, hDC, eax))
  invoke FillRect, hDC, pRect, $invoke(GetStockObject, DC_BRUSH)
  invoke SetDCBrushColor, hDC, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.FlashMenuBar
; Purpose:    Async flash the MenuBar to capture the users attention.
; Arguments:  Arg1: Flash color.
;             Arg2: Number of repetitions
; Return:     Nothing.

NEO_FLASH_PARAMS struc
  pNeoMenu        POINTER   ?
  BkColor1      RGBQUAD   {}
  BkColor2      RGBQUAD   {}
  dRepetitions  DWORD     ?
NEO_FLASH_PARAMS ends

NeoMenuFlashProc proc uses xbx xdi xsi, pParams:ptr NEO_FLASH_PARAMS
  mov xsi, pParams
  mov xdi, [xsi].NEO_FLASH_PARAMS.pNeoMenu
  mov ebx, [xsi].NEO_FLASH_PARAMS.dRepetitions
  .while ebx != 0 && [xdi].$Obj(NeoMenu).dFlashStop == FALSE
    OCall xdi::NeoMenu.SetMenuBarBkColor, [xsi].NEO_FLASH_PARAMS.BkColor1
    mov [xdi].$Obj(NeoMenu).dFlashOn, TRUE
    OCall xdi::NeoMenu.BarInvalidate
    invoke Sleep, 100
    m2z [xdi].$Obj(NeoMenu).dFlashOn
    OCall xdi::NeoMenu.SetMenuBarBkColor, [xsi].NEO_FLASH_PARAMS.BkColor2
    OCall xdi::NeoMenu.BarInvalidate
    invoke Sleep, 150
    dec ebx
  .endw
  MemFree xsi
  BitClr [xdi].$Obj(NeoMenu).dFlags, NMF_FLASHING
  ret
NeoMenuFlashProc endp

Method NeoMenu.FlashMenuBar, uses xbx xsi, BkColor:RGBQUAD, dRepetitions:DWORD
  SetObject xsi
  .ifBitClr [xsi].dFlags, NMF_FLASHING                  ;Don't accept new commands while flashing
    BitSet [xsi].dFlags, NMF_FLASHING
    MemAlloc sizeof(NEO_FLASH_PARAMS)
    mov xbx, xax
    mov [xbx].NEO_FLASH_PARAMS.pNeoMenu, xsi
    m2m [xbx].NEO_FLASH_PARAMS.BkColor1, BkColor, eax
    m2m [xbx].NEO_FLASH_PARAMS.BkColor2, [xsi].MenuBarBkColor, ecx
    m2m [xbx].NEO_FLASH_PARAMS.dRepetitions, dRepetitions, eax
    invoke CreateThread, NULL, 4096, offset NeoMenuFlashProc, xbx, 0, NULL
    invoke CloseHandle, xax                             ;Decrement Reference Count
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.GetBarColor
; Purpose:    Return a color. The colors of the caption come from the window, it can have an alert
;             caption.
; Arguments:  Arg1: NTC_xxx.
; Return:     eax = COLORREF.

Method NeoMenu.GetBarColor, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  mov ebx, dIndex
  .if [xsi].hWnd != 0 && ebx >= NTC_CAPTION && (ebx <= NTC_CAPTION_CHECK || ebx == NTC_CAPTION_INACTIVE)
    invoke SendMessage, [xsi].hWnd, WM_NEO_CAPCOLOR, xbx, 0
    .if eax != 0
      and eax, 00FFFFFFh
      ExitMethod
    .endif
  .endif
  OCall [xsi].pTheme::NeoTheme.GetColor, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.GetItemColors
; Purpose:    Choose the colors of a popup item.
; Arguments:  Arg1: ODS_xxx.
; Return:     eax = NTC_xxx of the background, edx = NTC_xxx of the text.

Method NeoMenu.GetItemColors,, dItemState:DWORD
  mov ecx, dItemState
  mov eax, NTC_FACE
  mov edx, NTC_TEXT
  .if ecx & (ODS_GRAYED or ODS_DISABLED)
    mov edx, NTC_TEXT_DISABLED
    .if ecx & ODS_SELECTED
      mov eax, NTC_FACE_DISABLED
    .endif
  .elseif ecx & ODS_SELECTED
    mov eax, NTC_ACCENT
    mov edx, NTC_ACCENT_TEXT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.Init
; Purpose:    Initialize NeoMenu object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Main Window HANDLE in a SDI application or the Frame Window in a MDI application.
;             Arg3: If exist, a HANDLE of its MDI Client Window (MdiApp), otherwise 0.
;             Arg4: If exist, a HANDLE of a "window" menu, otherwise 0.
;             Arg5: -> MaskedImageList with the item icons or NULL.
;             Arg6: -> help callback procedure or NULL.
;             Arg7: Menu language identifier.
; Return:     Nothing.

Method NeoMenu.Init, uses xsi, pOwner:POINTER, hWnd:HWND, \
                           hMdiClientWnd:HWND, hMdiWindowMenu:HMENU, \
                           pImgList:$ObjPtr(MaskedImageList), \
                           pHelpCallback:POINTER, dLanguage:DWORD
  local dSize:DWORD

  SetObject xsi
  c2m [xsi].pTheme, offset $ObjTmpl(NeoTheme), xax      ;MsgInterceptor.Init subclasses the window
  .if pImgList == NULL
    invoke DpiGetForWindow, hWnd
    mov dSize, $32($invoke(DpiScale, NEO_MENU_IMAGE, eax))
    OCall [xsi].Images::MaskedImageList.Init, xsi, dSize, dSize, 1
    lea xax, [xsi].Images
    mov pImgList, xax
  .endif

  ACall xsi.Init, pOwner, hWnd, offset szPropNeoMenu
  m2m [xsi].hMdiClientWnd, hMdiClientWnd, xax
  m2m [xsi].hMdiWindowMenu, hMdiWindowMenu, xax
  m2m [xsi].pImgList, pImgList, xax
  m2m [xsi].pHelpCallback, pHelpCallback, xax
  m2m [xsi].dLanguage, dLanguage, eax
  mov [xsi].hMenu, $invoke(GetMenu, [xsi].hWnd)         ;Get menu of the main Window

  ;A NeoWindow has its menu bar in the client area. A MDI frame needs the menu bar of Windows
  .if hMdiClientWnd == NULL
    invoke SendMessage, hWnd, WM_NEO_FRAME, 0, 0
    .if eax == TRUE
      mov [xsi].dClientBar, eax
      invoke SetMenu, hWnd, NULL
    .endif
  .endif

  ;If a Client window is present then create a NeoMdiMenu object
  .if hMdiClientWnd != NULL
    New NeoMdiMenu
    mov [xsi].pNeoMdiMenu, xax
    OCall [xsi].pNeoMdiMenu::NeoMdiMenu.Init, xsi, hMdiClientWnd, hMdiWindowMenu, offset szPropNeoMenu
  .endif

  ;Initialize variables and resources
  OCall [xsi].MenuItemColl::Collection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  OCall pImgList::MaskedImageList.GetSize, addr [xsi].ImageSize
  OCall xsi.UpdateFonts                                 ;Create fonts
  OCall xsi.Convert, [xsi].hMenu, TRUE                  ;Convert main menu
  OCall xsi.ApplyTheme
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.IsMenuBarSubMenu
; Purpose:    Determine if a specified menu handle corresponds to the main MenuBar.
; Arguments:  Arg1: SubMenu handle.
; Return:     eax = TRUE / FALSE.

Method NeoMenu.IsMenuBarSubMenu, uses xbx, hSubMenu:HMENU
  local hMainMenu:HMENU

  SetObject xcx
  m2m hMainMenu, [xcx].hMenu, xax
  xor ebx, ebx
  .repeat
    invoke GetSubMenu, hMainMenu, ebx
    inc ebx
  .until xax == hSubMenu || xax == 0
  .if eax != FALSE
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnActivate
; Purpose:    Event procedure for WM_ACTIVATE message. An inactive window has no keyboard control.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the previous window procedure.

Method NeoMenu.OnActivate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if ax == WA_INACTIVE && [xsi].dBarKeys != FALSE
    mov [xsi].dBarKeys, FALSE
    invoke PostMessage, [xsi].hWnd, WM_NULL, 0, 0       ;Wake up the loop of BarKeys
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_ACTIVATE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnBarHeight
; Purpose:    Event procedure for WM_NEO_BARHEIGHT message of NeoWindow.
; Arguments:  Arg1: Width of the window.
;             Arg2: -> RECT for the menu bar in the caption or NULL.
; Return:     eax = Height of the menu bar, or its width in one row if Arg2 is used.

Method NeoMenu.OnBarHeight, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if [xsi].dClientBar != FALSE
    mov xbx, lParam
    .if xbx == NULL
      m2z [xsi].dBarRow
      m2z [xsi].BarRect.left
      OCall xsi.BarLayout, DWORD ptr wParam, [xsi].BarRect.top
    .else
      CloneRect [xsi].BarRect, RECT ptr [xbx], xax
      mov eax, [xsi].BarRect.bottom
      sub eax, [xsi].BarRect.top
      mov [xsi].dBarRow, eax
      OCall xsi.BarLayout, 7FFFh, [xsi].BarRect.top
      invoke GetMenuItemCount, [xsi].hMenu
      .if SDWORD ptr eax > 0
        dec eax
        OCall xsi.BarItem, eax
        .if xax != NULL
          mov eax, [xax].$Obj(NeoMenuItem).BarRect.right
          sub eax, [xsi].BarRect.left
        .endif
      .else
        xor eax, eax
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnBarPaint
; Purpose:    Event procedure for WM_NEO_BARPAINT message of NeoWindow. The items are painted by the
;             same methods that Windows calls for its own menu bar.
; Arguments:  Arg1: DC HANDLE.
;             Arg2: -> RECT of the menu bar.
; Return:     eax = Zero.

Method NeoMenu.OnBarPaint, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local DIS:DRAWITEMSTRUCT, sdItemCount:SDWORD

  SetObject xsi
  mov xbx, lParam
  CloneRect [xsi].BarRect, RECT ptr [xbx], xax
  mov eax, [xsi].BarRect.right
  sub eax, [xsi].BarRect.left
  OCall xsi.BarLayout, eax, [xsi].BarRect.top
  .if [xsi].dBarRow != 0
    mov ebx, NTC_CAPTION
    invoke GetActiveWindow
    .if xax != [xsi].hWnd && [xsi].sdBarOpen == -1
      mov ebx, NTC_CAPTION_INACTIVE
    .endif
    OCall xsi.FillColor, wParam, lParam, ebx
  .else
    invoke FillRect, wParam, lParam, [xsi].hMenuBarBrush
  .endif

  invoke MemZero, addr DIS, sizeof(DRAWITEMSTRUCT)
  mov DIS.CtlType, ODT_MENU
  mov DIS.itemAction, ODA_DRAWENTIRE
  m2m DIS.hwndItem, [xsi].hMenu, xax
  m2m DIS.hDC, wParam, xax
  mov sdItemCount, $32($invoke(GetMenuItemCount, [xsi].hMenu))
  xor ebx, ebx
  .while SDWORD ptr ebx < sdItemCount
    OCall xsi.BarItem, ebx
    .if xax != NULL
      mov xdi, xax
      lea xax, [xdi].$Obj(NeoMenuItem).Msaa
      mov DIS.itemData, xax
      m2m DIS.itemID, [xdi].$Obj(NeoMenuItem).dID, eax
      CloneRect DIS.rcItem, [xdi].$Obj(NeoMenuItem).BarRect, xax
      m2z DIS.itemState
      invoke GetMenuState, [xsi].hMenu, ebx, MF_BYPOSITION
      .if eax & (MF_GRAYED or MF_DISABLED)
        or DIS.itemState, ODS_GRAYED
      .endif
      .if ebx == [xsi].sdBarOpen
        or DIS.itemState, ODS_SELECTED
      .elseif ebx == [xsi].sdBarHot && [xsi].sdBarOpen == -1
        or DIS.itemState, ODS_HOTLIGHT
      .endif
      invoke GetActiveWindow
      .if xax != [xsi].hWnd && [xsi].sdBarOpen == -1
        or DIS.itemState, ODS_INACTIVE
      .endif
      invoke SendMessage, [xsi].hWnd, WM_QUERYUISTATE, 0, 0
      .if (eax & UISF_HIDEACCEL) && [xsi].dBarKeys == FALSE
        or DIS.itemState, ODS_NOACCEL
      .endif
      OCall xsi.DrawMenuBarBkgnd, addr DIS
      OCall xsi.DrawMenuBarIcon, addr DIS
      OCall xsi.DrawMenuBarText, addr DIS
    .endif
    inc ebx
  .endw
  invoke GdiFlush
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method NeoMenu.OnCommand, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cBuffer[256]:CHR, MenuInfo:MENUITEMINFO, hChildWnd:HWND, pMenuText:PSTRING
  local MSD:$Obj(NeoMenuSelectDlg)

  SetObject xsi
  mov xdi, $LoWord(wParam)
  .if ([xsi].hMdiClientWnd != 0) && ([xsi].hMdiWindowMenu != 0) && (edi >= 50000) && (edi <= 50008)
    mov hChildWnd, $invoke(GetDlgItem, [xsi].hMdiClientWnd, edi)
    .if hChildWnd == 0                                  ;No such ID: search the text
      mov MenuInfo.cbSize, sizeof(MenuInfo)
      mov MenuInfo.fMask, MIIM_DATA
      m2z MenuInfo.dwItemData
      invoke GetMenuItemInfo, [xsi].hMdiWindowMenu, edi, MF_BYCOMMAND, addr MenuInfo
      .if eax != FALSE && MenuInfo.dwItemData != NULL
        mov xax, MenuInfo.dwItemData
        ItemDataToObj xax
        m2m pMenuText, [xax].$Obj(NeoMenuItem).pMenuStr, xcx
        add pMenuText, 3*sizeof(CHR)                      ;Skip accelerator string, ie: "&1 "
        mov hChildWnd, $invoke(GetWindow, [xsi].hMdiClientWnd, GW_CHILD)
        .while hChildWnd != 0
          invoke GetWindowText, hChildWnd, addr cBuffer, lengthof cBuffer
          invoke StrComp, addr cBuffer, pMenuText
          .break .if eax == 0
          mov hChildWnd, $invoke(GetWindow, hChildWnd, GW_HWNDNEXT)
        .endw
      .endif
    .endif
    .if hChildWnd != 0
      invoke SendMessage, [xsi].hMdiClientWnd, WM_MDIACTIVATE, hChildWnd, 0
    .endif

  .elseif ([xsi].hMdiClientWnd != 0) && ([xsi].hMdiWindowMenu != 0) && (edi == NEO_MENU_WINDOW_MORE)
    mov xdi, $New(MSD::NeoMenuSelectDlg)
    OCall xdi::NeoMenuSelectDlg.Init, xsi, [xsi].hWnd, offset NEOMENUSELECTION
    OCall xdi::NeoMenuSelectDlg.Show
    OCall xdi::NeoMenuSelectDlg.Done

  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_COMMAND, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message (per monitor DPI aware process).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result of the previous window procedure.
; Note:       The window procedure runs first: it may rebuild the image list in the new size.
;             Then the image size is read again and the menu is measured again with the fonts
;             and metrics of the new DPI.

Method NeoMenu.OnDpiChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].Images.hImageList != 0
    movzx eax, wParam.DOUBLEWORD.LoWrd
    mov ebx, $32($invoke(DpiScale, NEO_MENU_IMAGE, eax))
    invoke ImageList_SetIconSize, [xsi].Images.hImageList, ebx, ebx
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_DPICHANGED, wParam, lParam
  mov xbx, xax
  .if [xsi].pImgList != NULL
    OCall [xsi].pImgList::MaskedImageList.GetSize, addr [xsi].ImageSize
  .endif
  OCall xsi.UpdateFonts
  OCall [xsi].MenuItemColl::Collection.DisposeAll       ;Remove all information
  OCall xsi.Convert, [xsi].hMenu, TRUE                  ;Convert main menu
  OCall xsi.ApplyTheme                                  ;dItemExtra depends on the DPI, DrawMenuBar
  ;A window that paints its own frame must paint it again around the new menu bar
  invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_FRAME or RDW_INVALIDATE or RDW_UPDATENOW
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnDrawItem
; Purpose:    Event procedure for WM_DRAWITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = If message was handled, returns TRUE.
; Note:       Windows draws the arrow of a submenu item afterwards, in a color that can't be read on a
;             dark background. So the arrow is drawn here and the item is taken out of the DC.

Method NeoMenu.OnDrawItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == 0                                       ;Zero if message was sent by a menu
    mov xbx, lParam
    mov xdx, [xbx].DRAWITEMSTRUCT.itemData              ;-> NeoMenuItem
    ItemDataToObj xdx
    mov edi, [xdx].$Obj(NeoMenuItem).dType
    .if edi == NEO_MENU_TYPE_MAINBAR
      .ifBitSet [xbx].DRAWITEMSTRUCT.itemState, ODS_HOTLIGHT
        OCall xsi.SendHelp, [xdx].$Obj(NeoMenuItem).pHelpStr
      .else
        .ifBitClr [xbx].DRAWITEMSTRUCT.itemState, ODS_HOTLIGHT or ODS_SELECTED
          OCall xsi.SendHelp, NULL
        .endif
      .endif
      OCall xsi.DrawMenuBarBkgnd, xbx
      OCall xsi.DrawMenuBarIcon, xbx
      OCall xsi.DrawMenuBarText, xbx
    .elseif edi == NEO_MENU_TYPE_NORMAL || edi == NEO_MENU_TYPE_SUBMENU
      OCall xsi.DrawPopupBkgnd, xbx
      OCall xsi.DrawPopupIcon, xbx
      OCall xsi.DrawPopupText, xbx
      .if edi == NEO_MENU_TYPE_SUBMENU
        OCall xsi.DrawMark, xbx, NEO_MARK_ARROW
        invoke ExcludeClipRect, [xbx].DRAWITEMSTRUCT.hDC, \
                                [xbx].DRAWITEMSTRUCT.rcItem.left, [xbx].DRAWITEMSTRUCT.rcItem.top, \
                                [xbx].DRAWITEMSTRUCT.rcItem.right, [xbx].DRAWITEMSTRUCT.rcItem.bottom
      .endif
    .elseif edi == NEO_MENU_TYPE_SEPARATOR
      OCall xsi.DrawPopupSeparator, xbx
    .elseif edi == NEO_MENU_TYPE_SIDEBAR
      OCall xsi.DrawSidebarBkgnd, xbx
      OCall xsi.DrawSidebarText, xbx
    .elseif edi == NEO_MENU_TYPE_CHECK
      OCall xsi.DrawPopupBkgnd, xbx
      OCall xsi.DrawPopupCheck, xbx
      OCall xsi.DrawPopupText, xbx
    .elseif edi == NEO_MENU_TYPE_RADIO
      OCall xsi.DrawPopupBkgnd, xbx
      OCall xsi.DrawPopupRadio, xbx
      OCall xsi.DrawPopupText, xbx
    .else
      invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_DRAWITEM, wParam, xbx
      ExitMethod
    .endif
    mov eax, TRUE
  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_DRAWITEM, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnInitMenuPopup
; Purpose:    Event procedure for WM_INITMENUPOPUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = If message was handled, returns zero.
; Note:       Since MS forgot to mark the MDI system menu of a maximized MDI child as system menu,
;             we write a workaround to fix it.

Method NeoMenu.OnInitMenuPopup, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dMdiMaxState:DWORD, MenuInfo:MENUINFO

  SetObject xsi
  mov xax, wParam
  .if xax == [xsi].hMdiWindowMenu
    OCall xsi.WindowMenuRemove, [xsi].hMdiWindowMenu
    ;Now the Child Window menu items are added to the MDI Window Menu set with the WM_MDISETMENU
    invoke SendMessage, [xsi].hMdiClientWnd, WM_MDIREFRESHMENU, wParam, lParam
    OCall xsi.WindowMenuCreate, [xsi].hMdiWindowMenu
  .endif
  invoke GetSystemMenu, [xsi].hWnd, FALSE               ;Shown with TrackPopupMenuEx: no SysMenu mark
  .if xax != wParam && lParam.DOUBLEWORD.HiWrd == FALSE ;Don't touch SysMenu
    mov MenuInfo.cbSize, sizeof(MenuInfo)
    mov MenuInfo.fMask, MIM_BACKGROUND
    m2m MenuInfo.hbrBack, [xsi].hPopupBrush, xax
    invoke SetMenuInfo, wParam, addr MenuInfo
    .if $OCall(xsi.IsMenuBarSubMenu, wParam) != FALSE
      ;For maximized MDI childs... ignore this menu!
      .if (lParam.DOUBLEWORD.LoWrd == 0) && [xsi].hMdiClientWnd != 0
        invoke SendMessage, [xsi].hMdiClientWnd, WM_MDIGETACTIVE, 0, addr dMdiMaxState
        .if dMdiMaxState != FALSE
          jmp @F
        .endif
      .endif
    .endif
    OCall xsi.Convert, wParam, FALSE
  @@:
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_INITMENUPOPUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, client position.
; Return:     xax = Zero if handled.

Method NeoMenu.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if [xsi].dClientBar != FALSE
    PntS2Pnt Pnt, lParam
    OCall xsi.BarHit, Pnt.x, Pnt.y
    .if eax != -1
      mov edx, eax
      OCall xsi.BarOpen, edx, FALSE
      xor eax, eax
      ExitMethod
    .endif
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_LBUTTONDOWN, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnMeasureItem
; Purpose:    Event procedure for WM_MEASUREITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = If message was handled, returns TRUE.

Method NeoMenu.OnMeasureItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dArrowWidth:DWORD, dDpi:DWORD

  SetObject xsi
  mov xbx, lParam
  .if [xbx].MEASUREITEMSTRUCT.CtlType == ODT_MENU
    mov xdi, [xbx].MEASUREITEMSTRUCT.itemData           ;Get -> NeoMenuItem
    ItemDataToObj xdi
    .if xdi != NULL
      mov dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
      mov eax, [xdi].$Obj(NeoMenuItem).dType
      .if eax == NEO_MENU_TYPE_MAINBAR
        invoke DpiGetSystemMetric, SM_CYMENU, dDpi
        inc eax
        mov [xbx].MEASUREITEMSTRUCT.itemHeight, eax
        mov edx, [xdi].$Obj(NeoMenuItem).dMaxTextWidth
        add edx, NEO_MENU_BAR_LEFT_MARGIN + NEO_MENU_BAR_RIGHT_MARGIN
        mov [xbx].MEASUREITEMSTRUCT.itemWidth, edx

      .elseif eax == NEO_MENU_TYPE_SEPARATOR
        m2m [xbx].MEASUREITEMSTRUCT.itemHeight, [xdi].$Obj(NeoMenuItem).dHeight, edx
        mov edx, [xdi].$Obj(NeoMenuItem).dMaxTextWidth
        sub edx, NEO_MENU_CX_WIN
        mov [xbx].MEASUREITEMSTRUCT.itemWidth, edx

      .elseif eax == NEO_MENU_TYPE_SIDEBAR
        invoke DpiScale, NEO_MENU_SIDEBAR_WIDTH, dDpi
        lea ebx, [eax + 1]
        invoke DpiGetSystemMetric, SM_CXMENUCHECK, dDpi ;size always added
        dec eax
        mov ecx, ebx
        mov xbx, lParam
        .if ecx >= eax
          sub ecx, eax
        .else
          xor ecx, ecx
        .endif
        mov [xbx].MEASUREITEMSTRUCT.itemWidth, ecx

      .else
        ;Regular item
        ;A submenu item needs room for the arrow at its right end. Without it,
        ;the arrow overlaps the text when this item has the widest text of the popup.
        mov dArrowWidth, 0
        .if [xdi].$Obj(NeoMenuItem).dType == NEO_MENU_TYPE_SUBMENU
          invoke DpiGetSystemMetric, SM_CXMENUCHECK, dDpi
          mov dArrowWidth, eax
        .endif
        m2m [xbx].MEASUREITEMSTRUCT.itemHeight, [xdi].$Obj(NeoMenuItem).dHeight, edx

        mov eax, [xsi].ImageSize.x
        add eax, 2*NEO_MENU_ICON_BORDER + NEO_MENU_CX_GAP + NEO_MENU_POPUP_LEFT_MARGIN + NEO_MENU_POPUP_RIGHT_MARGIN
        add eax, [xdi].$Obj(NeoMenuItem).dMaxTextWidth
        .if [xdi].$Obj(NeoMenuItem).dMaxSCutWidth != 0
          add eax, [xdi].$Obj(NeoMenuItem).dMaxSCutWidth
          add eax, NEO_MENU_CX_SCUT
        .endif
        sub eax, NEO_MENU_CX_WIN
        add eax, dArrowWidth
        mov [xbx].MEASUREITEMSTRUCT.itemWidth, eax
      .endif
    .endif
    mov eax, TRUE
  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_MEASUREITEM, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnMenuChar
; Purpose:    Event procedure for WM_MENUCHAR message.
; Arguments:  Arg1: First message parameter. LOWORD(wParam) = ASCII char, HIWORD(wParam)= menu flag
;                   This parameter can be one of the following values:
;                     - MF_POPUP Pop-up menu
;                     - MF_SYSMENU System menu
;             Arg2: Second message parameter. Menu handle.
; Return:     eax = An application that processes this message should return one of the following
;             values in the high-order word of the return value:
;             value    Meaning
;             0 (MNC_IGNORE)  Informs Windows that it should discard the character the user pressed
;                             and create a short beep on the system speaker.
;             1 (MNC_CLOSE)   Informs Windows that it should close the active menu.
;             2 (MNC_EXECUTE) Informs Windows that the low-order word of the return value specifies
;                             the zero-based relative position of a menu item. This item is selected
;                             by Windows. The owner window receives a WM_COMMAND message.
;             3 (MNC_SELECT)  Informs the system that it should select the item specified in the
;                             low-order word of the return value.

Method NeoMenu.OnMenuChar, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdItemCount:SDWORD, MenuInfo:MENUITEMINFO

  SetObject xsi
  .ifBitClr wParam, MF_SYSMENU * 10000h                 ;Ignore SysMenu requests -> CallWindowProc
    invoke GetMenuItemCount, lParam
    mov sdItemCount, eax
    mov MenuInfo.cbSize, sizeof(MenuInfo)
    xor ebx, ebx
    mov MenuInfo.fMask, MIIM_DATA or MIIM_ID
    .while SDWORD ptr ebx < sdItemCount
      invoke GetMenuItemInfo, lParam, ebx, MF_BYPOSITION, addr MenuInfo
      .if MenuInfo.wID != 0                             ;Skip Menuitems with ID = 0 (MDICHILD_SYSMENU)
        mov xdi, MenuInfo.dwItemData
        .if xdi != NULL                                 ;Just in case that MenuInfo.dwItemData = NULL
          ItemDataToObj xdi
          mov xax, [xdi].$Obj(NeoMenuItem).pMenuStr
          .if xax != NULL
            invoke StrLScan, xax, "&"
            .if xax != NULL
              movzx ecx, CHR ptr [xax + sizeof(CHR)]
              .if (cx >= "a") && (cx <= "z")
                BitClr cx, BIT05                        ;Make uppercase
              .endif
              mov xax, wParam
              .if (ax >= "a") && (ax <= "z")
                BitClr ax, BIT05                        ;Make uppercase
              .endif
              .if ax == cx
                mov eax, ebx
                or eax, MNC_EXECUTE * 10000h
                ExitMethod
              .endif
            .endif
          .endif
        .endif
      .endif
      inc ebx
    .endw
    xor eax, eax                                        ;MNC_IGNORE
  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_MENUCHAR, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnMenuSelect
; Purpose:    Event procedure for WM_MENUSELECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = If message was handled, returns zero.

Method NeoMenu.OnMenuSelect, uses xsi, wParam:WPARAM, lParam:LPARAM
  local MenuInfo:MENUITEMINFO, dOnPos:DWORD

  SetObject xsi
  ;Remember the selection for the arrow keys of the menu bar
  m2m [xsi].hSelMenu, lParam, xax
  m2z [xsi].dSelPopup
  .ifBitSet wParam, MF_POPUP shl 16
    mov [xsi].dSelPopup, TRUE
  .endif

  .ifBitSet wParam, MF_OWNERDRAW shl 16
    .if [xsi].pHelpCallback != NULL
      mov MenuInfo.cbSize, sizeof(MenuInfo)
      mov MenuInfo.fMask, MIIM_DATA
      xor edx, edx
      mov xcx, wParam
      mov dx, cx
      shr ecx, 16
      .ifBitSet ecx, MF_POPUP
        mov dOnPos, MF_BYPOSITION
      .else
        mov dOnPos, MF_BYCOMMAND
      .endif
      invoke GetMenuItemInfo, lParam, edx, dOnPos, addr MenuInfo
      .if eax != FALSE && MenuInfo.dwItemData != NULL
        mov xdx, MenuInfo.dwItemData
        ItemDataToObj xdx
        OCall xsi.SendHelp, [xdx].$Obj(NeoMenuItem).pHelpStr
      .endif
    .endif
    xor eax, eax
  .else
    xor eax, eax
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnMouseLeave
; Purpose:    Event procedure for WM_MOUSELEAVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the previous window procedure.

Method NeoMenu.OnMouseLeave, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dClientBar != FALSE && [xsi].dBarKeys == FALSE
    OCall xsi.BarSetHot, -1
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_MOUSELEAVE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, client position.
; Return:     xax = Result of the previous window procedure.

Method NeoMenu.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if [xsi].dClientBar != FALSE && [xsi].sdBarOpen == -1 && [xsi].dBarKeys == FALSE
    PntS2Pnt Pnt, lParam
    OCall xsi.BarHit, Pnt.x, Pnt.y
    mov edx, eax
    OCall xsi.BarSetHot, edx
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_MOUSEMOVE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnNcActivate
; Purpose:    Event procedure for WM_NCACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the previous window procedure.

Method NeoMenu.OnNcActivate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_NCACTIVATE, wParam, lParam
  mov xbx, xax
  OCall xsi.DrawBarLine
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnNcPaint
; Purpose:    Event procedure for WM_NCPAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the previous window procedure.

Method NeoMenu.OnNcPaint, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_NCPAINT, wParam, lParam
  mov xbx, xax
  OCall xsi.DrawBarLine
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnPaint
; Purpose:    Event procedure for WM_PAINT message. The theme repaints its windows after a change.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the previous window procedure.

Method NeoMenu.OnPaint, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].pTheme
  mov eax, [xbx].$Obj(NeoTheme).dState
  mov ecx, [xbx + sizeof(COLORREF)*NTC_WINDOW].$Obj(NeoTheme).Colors
  mov edx, [xbx + sizeof(COLORREF)*NTC_FACE].$Obj(NeoTheme).Colors
  .if eax != [xsi].dThemeState || ecx != [xsi].dBarColor || edx != [xsi].dPopupColor
    OCall xsi.ApplyTheme
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_PAINT, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnSettingChange
; Purpose:    Event procedure for WM_SETTINGCHANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = If message was handled, it returns zero.

Method NeoMenu.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == SPI_SETNONCLIENTMETRICS
    OCall xsi.UpdateFonts
    OCall [xsi].MenuItemColl::Collection.DisposeAll     ;Remove all information
    OCall xsi.Convert, [xsi].hMenu, TRUE                ;Convert main menu
    .if [xsi].dClientBar != FALSE
      invoke SendMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
    .endif
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_SETTINGCHANGE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnSysColorChange
; Purpose:    Event procedure for WM_SYSCOLORCHANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the previous window procedure.

Method NeoMenu.OnSysColorChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].pTheme::NeoTheme.Refresh
  OCall xsi.ApplyTheme
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_SYSCOLORCHANGE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.OnSysCommand
; Purpose:    Event procedure for WM_SYSCOMMAND message. Alt, F10 and the access keys of the menu bar.
; Arguments:  Arg1: First message parameter, SC_xxx.
;             Arg2: Second message parameter, character or zero.
; Return:     xax = Zero if handled.

Method NeoMenu.OnSysCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  and eax, 0FFF0h                                       ;The lower 4 bits are used by Windows
  .if eax == SC_KEYMENU && [xsi].dClientBar != FALSE && lParam != " "  ;Space = system menu
    .if lParam == 0
      OCall xsi.BarKeys
    .else
      OCall xsi.BarFind, DWORD ptr lParam
      .if eax != -1
        mov edx, eax
        OCall xsi.BarOpen, edx, TRUE
      .else
        invoke MessageBeep, 0
      .endif
    .endif
    xor eax, eax
  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_SYSCOMMAND, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.SendHelp
; Purpose:    Invoke HelpCallback procedure.
; Arguments:  Arg1: -> Help string.
; Return:     Nothing.

Method NeoMenu.SendHelp, uses xsi, pHelpStr:PSTRING
  SetObject xsi
  .if [xsi].pHelpCallback != NULL
    invoke NeoHelpCallbackPto ptr [xsi].pHelpCallback, [xsi].pOwner, pHelpStr
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.SetMenuBarBkColor
; Purpose:    Set the drawing background color of the menubar.
; Arguments:  Arg1: RGBQUAD.
; Return:     Nothing.
; Note:       The next change of the theme sets the theme color again.

Method NeoMenu.SetMenuBarBkColor, uses xsi, Color:RGBQUAD
  local MenuInfo:MENUINFO

  SetObject xsi
  m2m [xsi].MenuBarBkColor, Color, eax
  invoke CreateSolidBrush, eax
  mov MenuInfo.cbSize, sizeof(MenuInfo)
  mov MenuInfo.hbrBack, xax
  mov MenuInfo.fMask, MIM_BACKGROUND

  invoke SetMenuInfo, [xsi].hMenu, addr MenuInfo
  ;The menu uses the brush from now on: the previous one is released, the new one is kept
  .if [xsi].hMenuBarBrush != 0
    invoke DeleteObject, [xsi].hMenuBarBrush
  .endif
  m2m [xsi].hMenuBarBrush, MenuInfo.hbrBack, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.SetTheme
; Purpose:    Use another theme.
; Arguments:  Arg1: -> NeoTheme, NULL = the shared theme.
; Return:     Nothing.

Method NeoMenu.SetTheme,, pNewTheme:$ObjPtr(NeoTheme)
  SetObject xcx
  mov xax, pNewTheme
  .if xax == NULL
    lea xax, $ObjTmpl(NeoTheme)
  .endif
  mov [xcx].pTheme, xax
  OCall xcx.ApplyTheme
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    NeoMenu.UpdateFonts
; Purpose:   Create or rebuild the menu fonts.
; Arguments: None.
; Return:    Nothing.

Method NeoMenu.UpdateFonts, uses xsi
  local NCM:NONCLIENTMETRICS, dDpi:DWORD

  SetObject xsi
  mov dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))   ;Also loads the DPI functions
  mov NCM.cbSize, sizeof(NONCLIENTMETRICS)
  .if DpiApi_pSysParamsInfoForDpi != NULL
    invoke DpiApi_pSysParamsInfoForDpi, SPI_GETNONCLIENTMETRICS, NCM.cbSize, addr NCM, 0, dDpi
  .else
    invoke SystemParametersInfo, SPI_GETNONCLIENTMETRICS, NCM.cbSize, addr NCM, FALSE
    invoke DpiGetSystem
    invoke DpiRescale, NCM.lfMenuFont.lfHeight, eax, dDpi
    mov NCM.lfMenuFont.lfHeight, eax
  .endif
  mov NCM.lfMenuFont.lfQuality, CLEARTYPE_QUALITY

  .if [xsi].hFontTxtNorm != 0
    invoke DeleteObject, [xsi].hFontTxtNorm
  .endif
  mov [xsi].hFontTxtNorm, $invoke(CreateFontIndirect, addr NCM.lfMenuFont)

  .if [xsi].hFontTxtBold != 0
    invoke DeleteObject, [xsi].hFontTxtBold
  .endif
  mov NCM.lfMenuFont.lfWeight, FW_BOLD
  mov [xsi].hFontTxtBold, $invoke(CreateFontIndirect, addr NCM.lfMenuFont)

  .if [xsi].hFontSep != 0
    invoke DeleteObject, [xsi].hFontSep
  .endif
  ;Don't shrink the font less than size 8
  invoke DpiFontHeight, 8, dDpi
  mov NCM.lfMenuFont.lfWeight, FW_NORMAL
  mov ecx, NCM.lfMenuFont.lfHeight
  neg ecx
  lea ecx, [2*ecx + ecx]
  shr ecx, 2
  neg ecx
  .if sdword ptr eax < ecx
    mov ecx, eax
  .endif
  mov NCM.lfMenuFont.lfHeight, ecx
  mov [xsi].hFontSep, $invoke(CreateFontIndirect, addr NCM.lfMenuFont)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.WindowMenuCreate
; Purpose:    Convert a Window menu to ownerdraw.
; Arguments:  Arg1: Window menu handle.
; Return:     Nothing.

Method NeoMenu.WindowMenuCreate, uses xbx xdi xsi, hMenu:HMENU
  local dFlag:DWORD, MenuInfo:MENUITEMINFO, cBuffer[256]:CHR, sdItemIndex:SDWORD

  SetObject xsi
  invoke GetMenuItemCount, hMenu                        ;If hMenu = NULL => retuns -1
  .if eax != -1
    mov sdItemIndex, eax                                ;Save count in eax
    mov MenuInfo.cbSize, sizeof(MenuInfo)               ;and exits in the While loop!
    lea xdi, MenuInfo
    m2z dFlag                                           ;If TRUE => exit while loop
    lea xdi, MenuInfo
    .while (sdItemIndex > 0) && (dFlag == FALSE)
      dec sdItemIndex
      mov MenuInfo.dwTypeData, $addr(cBuffer)           ;Set -> cBuffer
      mov MenuInfo.fMask, MIIM_FTYPE or MIIM_STRING or MIIM_DATA or MIIM_ID
      mov MenuInfo.cch, lengthof cBuffer                ;Set size of cBuffer in each loop!
      invoke GetMenuItemInfo, hMenu, sdItemIndex, MF_BYPOSITION, xdi
      .if MenuInfo.dwItemData == NULL                   ;if not converted
        .ifBitSet MenuInfo.fType, MFT_SEPARATOR
          FillString cBuffer, <-|>                      ;Create a separator line
          mov ecx, [xsi].dLanguage
          add ecx, NEO_MENU_WINDOW_LIST
          lea xax, cBuffer
          add xax, 2*sizeof(CHR)
          mov edx, ecx
          invoke LoadString, hInstance, edx, xax, lengthof(cBuffer) - 3
          mov dFlag, TRUE
        .elseif MenuInfo.wID == NEO_MENU_WINDOW_MORE        ;More windows...
          mov edx, [xsi].dLanguage
          add edx, NEO_MENU_WINDOW_MORE
          invoke LoadString, hInstance, edx, addr cBuffer, lengthof(cBuffer) - 1
          .if eax != 0
            FillString cBuffer, <$50009>
          .else
            FillString cBuffer, <...>
          .endif
        .else
          lea xbx, cBuffer
          invoke StrSize, xbx
          mov xdx, xbx
          mov xcx, xdx
          add xcx, sizeof(DCHR)
          invoke MemShift, xcx, xdx, eax
          if TARGET_STR_TYPE eq STR_TYPE_ANSI
            mov ax, "|o"
          else
            mov eax, "|"*65536 + "o"
          endif
          mov [xbx], $SubReg(xax, sizeof(DCHR))
        .endif

        mov MenuInfo.fMask, MIIM_FTYPE or MIIM_STRING
        mov MenuInfo.fType, MFT_STRING                  ;Always MFT_STRING
        mov MenuInfo.dwTypeData, $addr(cBuffer)
        invoke StrLength, xax
        mov MenuInfo.cch, eax
        invoke SetMenuItemInfo, hMenu, sdItemIndex, MF_BYPOSITION, xdi ;Store new menu info
      .endif
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.WindowMenuRemove
; Purpose:    Remove all child window items from a Window menu.
; Arguments:  Arg1: Window menu handle.
; Return:     Nothing.

Method NeoMenu.WindowMenuRemove, uses xdi xsi, hMenu:HMENU
  local dDeleteNextItem:DWORD, MenuInfo:MENUITEMINFO, sdItemIndex:SDWORD

  SetObject xsi
  invoke GetMenuItemCount, hMenu                        ;If hMenu = NULL => retuns -1
  .if eax != -1
    mov sdItemIndex, eax
    mov MenuInfo.cbSize, sizeof(MenuInfo)               ;and exits in the While loop!
    lea xdi, MenuInfo

    ;Remove all converted MenuItems in the ID range 50000..50009 in reverse order
    m2z dDeleteNextItem                                 ;If TRUE => remove next menu item
    .while (sdItemIndex > 0)
      dec sdItemIndex
      mov MenuInfo.fMask, MIIM_DATA or MIIM_ID
      invoke GetMenuItemInfo, hMenu, sdItemIndex, MF_BYPOSITION, xdi
      .if (dDeleteNextItem != FALSE) || (MenuInfo.wID >= 50000) && (MenuInfo.wID <= 50009)
        .if MenuInfo.dwItemData != NULL                 ;if converted
          mov xax, MenuInfo.dwItemData
          ItemDataToObj xax
          OCall [xsi].MenuItemColl::Collection.Dispose, xax
        .endif
        .if MenuInfo.wID == 50000
          mov dDeleteNextItem, TRUE                     ;Remove next (Separator)
        .else
          m2z dDeleteNextItem
        .endif
        invoke RemoveMenu, hMenu, sdItemIndex, MF_BYPOSITION  ;Remove it
      .endif
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenu.WndProc
; Purpose:    Processing of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Window HANDLE passed in pSelf.
; Return:     eax = This value is the result of the message processing and depends on the message ID.

Method NeoMenu.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  invoke GetProp, pSelf, offset szPropNeoMenu
  OCall xax::NeoMenu.Dispatch, pSelf, uMsg, wParam, lParam
MethodEnd


; ==================================================================================================
;    NeoMdiMenu implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     NeoMdiMenu.Init
; Purpose:    Initialize NeoMdiMenu.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Client window HANDLE.
;             Arg3: Window popup menu HANDLE.
;             Arg4: -> Property name.
; Return:     Nothing.

Method NeoMdiMenu.Init,, pOwner:POINTER, hWnd:HWND, hWindowMenu:HMENU, pPropName:PSTRING
  SetObject xcx
  m2m [xcx].hWindowMenu, hWindowMenu, xax
  ACall xcx.Init, pOwner, hWnd, pPropName
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMdiMenu.OnMdiSetMenu
; Purpose:    Event procedure for WM_MDISETMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method NeoMdiMenu.OnMdiSetMenu, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xdi, [xsi].pOwner
  .if wParam != 0
    ;Free resources
    OCall [xdi].$Obj(NeoMenu).MenuItemColl::Collection.DisposeAll

    ;Convert new main menu
    mrm [xdi].$Obj(NeoMenu).hMenu, wParam, xax
    OCall xdi::NeoMenu.Convert, xax, TRUE
  .endif

  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_MDISETMENU, wParam, lParam
  .if wParam != 0
    mov xbx, xax
    OCall xdi::NeoMenu.ApplyTheme                       ;Background of the new menu bar
    mov xax, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMdiMenu.WndProc
; Purpose:    Processing of window messages. Before invoking it, the window must be subclassed.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Window HANDLE passed in pSelf.
; Return:     eax = This value is the result of the message processing and depends on the message ID.

Method NeoMdiMenu.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  invoke GetProp, pSelf, offset szPropNeoMenu
  OCall xax::NeoMdiMenu.Dispatch, pSelf, uMsg, wParam, lParam
MethodEnd


; ==================================================================================================
;    NeoMenuSelectDlg implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenuSelectDlg.CtlsGet
; Purpose:    Set the items in the listview.
; Arguments:  None.
; Return:     Nothing.

Method NeoMenuSelectDlg.CtlsGet, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hListBox, LB_GETCURSEL, 0, 0
  .if eax != LB_ERR
    invoke SendMessage, [xsi].hListBox, LB_GETITEMDATA, eax, 0
    .if eax != 0
      mov xdx, [xsi].pOwner
      invoke SendMessage, [xdx].$Obj(NeoMenu).hMdiClientWnd, WM_MDIACTIVATE, eax, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  NeoMenuSelectEnumProc (Callback)
; Purpose:    Select dialog fill procedure.
; Arguments:  Arg1: Child window handle.
;             Arg2: Parameter passed to the enumeration procedure.
; Return:     eax = TRUE to continue enumerating.

NeoMenuSelectEnumProc proc uses xsi hWnd:HWND, pSelf:$ObjPtr(NeoMenuSelectDlg)
  local cBuffer[256]:CHR, dIndex:DWORD

  ANNOTATION use:pSelf

  SetObject xsi, NeoMenuSelectDlg
  invoke GetParent, hWnd
  mov xcx, [xsi].pOwner
  .if xax == [xcx].$Obj(NeoMenu).hMdiClientWnd
    invoke GetWindowText, hWnd, addr cBuffer, lengthof(cBuffer) - 1
    invoke SendMessage, [xsi].hListBox, LB_ADDSTRING, 0, addr cBuffer   ;Set child caption
    mov dIndex, eax
    invoke SendMessage, [xsi].hListBox, LB_SETITEMDATA, dIndex, hWnd    ;Remember hWnd
    mov xcx, hWnd
    .if xcx == [xsi].hActiveWnd
      invoke SendMessage, [xsi].hListBox, LB_SETCURSEL, dIndex, 0
    .endif
  .endif
  mov eax, TRUE                                         ;TRUE => next window
  ret
NeoMenuSelectEnumProc endp

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenuSelectDlg.CtlsSet
; Purpose:    Read the selected item in the Listview.
; Arguments:  None.
; Return:     Nothing.

Method NeoMenuSelectDlg.CtlsSet, uses xdi xsi
  local cBuffer[256]:CHR

  SetObject xsi
  mov [xsi].hListBox, $invoke(GetDlgItem, [xsi].hWnd, NEO_MENU_LISTBOX_ID)
  mov xdi, [xsi].pOwner
  mov [xsi].hActiveWnd, $invoke(SendMessage, [xdi].$Obj(NeoMenu).hMdiClientWnd, WM_MDIGETACTIVE, 0, NULL)
  invoke EnumChildWindows, [xdi].$Obj(NeoMenu).hMdiClientWnd, offset NeoMenuSelectEnumProc, xsi
  invoke SendMessage, [xsi].hListBox, LB_GETCURSEL, 0, 0
  invoke SendMessage, [xsi].hListBox, LB_SETTOPINDEX, eax, 0

  ;Set the dialog caption according to the language selection
  mov ecx, [xdi].$Obj(NeoMenu).dLanguage
  add ecx, NEO_MENU_WINDOW_MORE
  mov edx, ecx
  invoke LoadString, hInstance, edx, addr cBuffer, lengthof(cBuffer) - 1
  .if eax != 0
    invoke StrLScan, addr cBuffer, NEO_MENU_CHAR_LITERAL
    .if xax != NULL
      add xax, sizeof(CHR)
      invoke SetWindowText, [xsi].hWnd, xax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMenuSelectDlg.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method NeoMenuSelectDlg.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  HiWord wParam
  .if ax == LBN_DBLCLK
    OCall xsi.CtlsGet
    OCall xsi.DestroyDialog, 0
  .else
    ACall xsi.OnCommand, wParam, lParam
  .endif
MethodEnd

endif
