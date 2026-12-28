; ==================================================================================================
; Title:      DiskView3D_Menu.inc
; Author:     G. Friedrich
; Version:    See DiskView3D.asm
; Purpose:    ObjAsm DiskMenu object: XMenu with the icons of DiskView3D.
; Notes:      - The menus are in DiskView3D.rc, in the syntax of XMenu. The number before "|" is the
;               position of the icon in the image list, see LoadIcons.
;             - The state of the items is set by Application.ShowChecks and Application.Popup.
;             - Differences to XMenu:
;                 - A checked item keeps its icon, which gets a colored background.
;                 - Separators are lower.
;                 - The icons are loaded in the size for the DPI. Dark menus, for example in a high
;                   contrast theme, get icons with light shapes.
; ==================================================================================================


DISK_ICONS          equ   22                            ;Icons of each set
DISK_ICON_SIZE      equ   16                            ;Pixels at 96 DPI
DISK_SEPARATOR      equ   9                             ;Height at 96 DPI

% include &ObjPath&DpiSupport.inc

Object DiskMenu,, XMenu
  RedefineMethod    Convert,          HMENU, DWORD
  StaticMethod      ConvertAll
  RedefineMethod    Done
  RedefineMethod    DrawPopupIcon,    PDRAWITEMSTRUCT
  StaticMethod      LoadIcons
  RedefineMethod    OnDpiChanged,     WPARAM, LPARAM
  RedefineMethod    OnSettingChange,  WPARAM, LPARAM
  RedefineMethod    OnSysColorChange, WPARAM, LPARAM
  StaticMethod      Setup,            POINTER, HWND     ;-> Owner, main window

  DefineVariable    hContext,         HMENU,      0     ;Menus for the right mouse button. XMenu keeps data
                                                        ;  for each item, so they are loaded only once
  Embed             Icons,            MaskedImageList
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Method:     DiskMenu.Convert
; Purpose:    Convert a menu and make its separators lower.
; Arguments:  Arg1: Menu HANDLE.
;             Arg2: TRUE = menu bar.
; Return:     Nothing.

Method DiskMenu.Convert, uses xbx xdi xsi, hSomeMenu:HMENU, dIsMenuBar:DWORD
  local Info:MENUITEMINFO, dCount:DWORD, dHeight:DWORD

  SetObject xsi
  ACall xsi.Convert, hSomeMenu, dIsMenuBar
  mov ebx, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov dHeight, $32($invoke(MulDiv, DISK_SEPARATOR, ebx, 96)) ;96 DPI = 100 %
  mov dCount, $32($invoke(GetMenuItemCount, hSomeMenu))
  mov Info.cbSize, sizeof(Info)
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount
    mov Info.fMask, MIIM_DATA
    m2z Info.dwItemData
    invoke GetMenuItemInfo, hSomeMenu, ebx, TRUE, addr Info
    mov xdi, Info.dwItemData
    .if xdi != NULL && [xdi].$Obj(XMenuItem).dType == MENU_TYPE_SEPARATOR
      m2m [xdi].$Obj(XMenuItem).dHeight, dHeight, eax
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskMenu.ConvertAll
; Purpose:    Convert the menus of the menu bar and those for the right mouse button.
; Arguments:  None.
; Return:     Nothing.
; Note:       This is not left to the first opening of a menu, because Windows sometimes shows a menu
;             blank that changes while it opens.

Method DiskMenu.ConvertAll, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].hMenu
  .while xdi != 0
    xor ebx, ebx
    .while TRUE
      invoke GetSubMenu, xdi, ebx
      .break .if xax == 0
      OCall xsi.Convert, xax, FALSE
      inc ebx
    .endw
    .break .if xdi == [xsi].hContext
    mov xdi, [xsi].hContext
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskMenu.Done
; Purpose:    Finalize the object. The main window does not exist any more.
; Arguments:  None.
; Return:     Nothing.

Method DiskMenu.Done, uses xsi
  SetObject xsi
  .if [xsi].hWnd != 0                                   ;Setup was called
    ACall xsi.Done
    OCall [xsi].Icons::MaskedImageList.Done
    .if [xsi].hContext != 0
      invoke DestroyMenu, [xsi].hContext
      m2z [xsi].hContext
    .endif
    m2z [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskMenu.DrawPopupIcon
; Purpose:    Draw the icon of an item. A checked item gets a colored background with a border.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method DiskMenu.DrawPopupIcon, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT
  local Rct:RECT, hBrush:HBRUSH, dBack:DWORD

  SetObject xsi
  mov xdi, pDIS
  mov xbx, [xdi].DRAWITEMSTRUCT.itemData
  mov eax, [xdi].DRAWITEMSTRUCT.itemState
  and eax, ODS_CHECKED or ODS_GRAYED
  .if eax == ODS_CHECKED && [xbx].$Obj(XMenuItem).dIconIndex != NO_IMAGE
    ;Square around the icon, in the middle of the line
    mov eax, [xdi].DRAWITEMSTRUCT.rcItem.left
    mov Rct.left, eax
    add eax, [xsi].ImageSize.x
    add eax, 2*MENU_ICON_BORDER
    mov Rct.right, eax
    mov eax, [xdi].DRAWITEMSTRUCT.rcItem.top
    add eax, [xdi].DRAWITEMSTRUCT.rcItem.bottom
    sub eax, [xsi].ImageSize.y
    shr eax, 1
    sub eax, MENU_ICON_BORDER
    mov Rct.top, eax
    add eax, [xsi].ImageSize.y
    add eax, 2*MENU_ICON_BORDER
    mov Rct.bottom, eax
    ;Middle between the colors of the menu and of a chosen line
    mov ebx, $32($invoke(GetSysColor, COLOR_HIGHLIGHT))
    shr ebx, 2
    and ebx, 003F3F3Fh                                  ;1/4 of each color
    invoke GetSysColor, COLOR_MENU
    mov ecx, eax
    shr ecx, 2
    and ecx, 003F3F3Fh
    sub eax, ecx                                        ;3/4 of each color
    add eax, ebx
    mov dBack, eax
    mov hBrush, $invoke(CreateSolidBrush, dBack)
    invoke FillRect, [xdi].DRAWITEMSTRUCT.hDC, addr Rct, hBrush
    invoke DeleteObject, hBrush
    invoke GetSysColorBrush, COLOR_HIGHLIGHT
    mov hBrush, xax                                     ;Belongs to Windows: not deleted
    invoke FrameRect, [xdi].DRAWITEMSTRUCT.hDC, addr Rct, hBrush
    add Rct.left, MENU_ICON_BORDER
    add Rct.top, MENU_ICON_BORDER
    mov xbx, [xdi].DRAWITEMSTRUCT.itemData
    OCall [xsi].Icons::MaskedImageList.Draw, [xbx].$Obj(XMenuItem).dIconIndex, [xdi].DRAWITEMSTRUCT.hDC, \
                                             Rct.left, Rct.top
  .else
    ACall xsi.DrawPopupIcon, pDIS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskMenu.LoadIcons
; Purpose:    Load the icons for the DPI of the window and the color of the menus.
; Arguments:  None.
; Return:     Nothing.

Method DiskMenu.LoadIcons, uses xbx xdi xsi
  local dSize:DWORD

  SetObject xsi
  mov ebx, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov dSize, $32($invoke(MulDiv, DISK_ICON_SIZE, ebx, 96))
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
  .if ecx < 128*100                                     ;Darker than half
    mov edi, IDI_MENU_LIGHT
  .endif
  xor ebx, ebx
  .while ebx < DISK_ICONS
    OCall [xsi].Icons::MaskedImageList.IconLoadResource, xdi
    inc edi
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    DiskMenu.OnDpiChanged, DiskMenu.OnSettingChange, DiskMenu.OnSysColorChange
; Purpose:    Event procedures for WM_DPICHANGED, WM_SETTINGCHANGE and WM_SYSCOLORCHANGE: other icons
;             or fonts are needed.
; Arguments:  Arg1: wParam.
;             Arg2: lParam.
; Return:     xax = result of the main window.

Method DiskMenu.OnDpiChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.LoadIcons
  ACall xsi.OnDpiChanged, wParam, lParam                ;Forgets all items
  mov xbx, xax
  OCall xsi.ConvertAll
  mov xax, xbx
MethodEnd

Method DiskMenu.OnSettingChange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSettingChange, wParam, lParam             ;Forgets all items if the fonts changed
  mov xbx, xax
  OCall xsi.ConvertAll
  mov xax, xbx
MethodEnd

Method DiskMenu.OnSysColorChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.LoadIcons
  ACall xsi.OnSysColorChange, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskMenu.Setup
; Purpose:    Load the icons and take over the menus of the main window.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Main window HANDLE.
; Return:     Nothing.

Method DiskMenu.Setup, uses xsi, pOwner:POINTER, hMain:HWND
  SetObject xsi
  m2m [xsi].hWnd, hMain, xax
  OCall [xsi].Icons::MaskedImageList.Init, xsi, DISK_ICON_SIZE, DISK_ICON_SIZE, DISK_ICONS
  OCall xsi.LoadIcons
  mov [xsi].hContext, $invoke(LoadMenu, hInstance, IDM_CONTEXT)
  OCall xsi.Init, pOwner, hMain, 0, 0, addr [xsi].Icons, NULL, 0
  OCall xsi.ConvertAll
MethodEnd
