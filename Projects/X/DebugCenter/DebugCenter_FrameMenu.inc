; ==================================================================================================
; Title:      DebugCenter_FrameMenu.inc
; Author:     G. Friedrich
; Version:    See DebugCenter.asm
; Purpose:    ObjAsm DebugCenter: menu bar in the caption, light and dark, message boxes.
; ==================================================================================================

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  DcScale
; Purpose:    Scale a value of 96 DPI to the DPI of the main window.
; Arguments:  Arg1: Value.
; Return:     eax = Scaled value.

DcScale proc dValue:DWORD
  invoke MulDiv, dValue, $ObjTmpl(Application).dDpi, 96
  ret
DcScale endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMsgBox
; Purpose:    MessageBox with the look of NeoUX.
; Arguments:  Arg1: Parent window HANDLE.
;             Arg2: -> Text.
;             Arg3: -> Title.
;             Arg4: MB_xxx.
; Return:     eax = IDOK, IDYES etc.

AppMsgBox proc hWnd:HWND, pText:PSTRING, pTitle:PSTRING, dFlags:DWORD
  DCall NULL::NeoMessageBox.Ask, hWnd, pText, pTitle, dFlags
  ret
AppMsgBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMenuInit
; Purpose:    Create the menu object and put the menu bar into the caption.
; Arguments:  Arg1: -> Application.
;             Arg2: MDI client window HANDLE.
; Return:     Nothing.

AppMenuInit proc uses xbx xsi pApp:POINTER, hClient:HWND
  mov xsi, pApp
  mov xbx, $MethodAddr(Application.StatusbarHelp)
  OCall [xsi].$Obj(Application).Menu::NeoMenu.Init, xsi, [xsi].$Obj(Application).hWnd, 0, 0, \
        [xsi].$Obj(Application).pIconImageList, xbx, IDLANG_ENGLISH
  ;The list of the windows in the Window menu
  m2m [xsi].$Obj(Application).Menu.hMdiClientWnd, hClient, xax
  m2m [xsi].$Obj(Application).Menu.hMdiWindowMenu, [xsi].$Obj(Application).hMenuChildWnd, xax
  OCall xsi::Application.SetMenuCaption, TRUE
  ret
AppMenuInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMenuGet
; Purpose:    Current menu of the main window. GetMenu doesn't know it, because it is in the caption.
; Arguments:  None.
; Return:     xax = Menu HANDLE.

AppMenuGet proc
  mov xax, $ObjTmpl(Application).Menu.hMenu
  ret
AppMenuGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMenuSet
; Purpose:    Change the menu of the main window.
; Arguments:  Arg1: Menu HANDLE.
; Return:     Nothing.

AppMenuSet proc uses xbx hMenu:HMENU
  lea xbx, $ObjTmpl(Application).Menu
  mov xax, hMenu
  .if xax != [xbx].$Obj(NeoMenu).hMenu
    OCall [xbx].$Obj(NeoMenu).MenuItemColl::Collection.DisposeAll
    m2m [xbx].$Obj(NeoMenu).hMenu, hMenu, xax
    OCall xbx::NeoMenu.Convert, hMenu, TRUE
    OCall xbx::NeoMenu.ApplyTheme
    invoke SendMessage, $ObjTmpl(Application).hWnd, WM_NEO_LAYOUT, 0, 0
  .endif
  ret
AppMenuSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMenuTrack
; Purpose:    Show a popup menu with the look of the other menus.
; Arguments:  Arg1: Popup menu HANDLE.
;             Arg2: TPM_xxx.
;             Arg3: X position in screen coordinates.
;             Arg4: Y position in screen coordinates.
; Return:     Nothing. The command is posted to the main window.

AppMenuTrack proc uses xbx hMenu:HMENU, dFlags:DWORD, sdPosX:SDWORD, sdPosY:SDWORD
  OCall $ObjTmpl(Application).Menu::NeoMenu.Convert, hMenu, FALSE
  mov ebx, dFlags
  or ebx, TPM_RIGHTBUTTON or TPM_RETURNCMD
  invoke TrackPopupMenu, hMenu, ebx, sdPosX, sdPosY, 0, $ObjTmpl(Application).hWnd, NULL
  mov ebx, eax
  OCall $ObjTmpl(Application).Menu::NeoMenu.SendHelp, NULL  ;Clear the help text
  invoke PostMessage, $ObjTmpl(Application).hWnd, WM_NULL, 0, 0
  .if ebx != 0
    invoke PostMessage, $ObjTmpl(Application).hWnd, WM_COMMAND, xbx, 0
  .endif
  ret
AppMenuTrack endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DcMenuTrack
; Purpose:    Show a temporary popup menu and destroy it.
; Arguments:  Arg1: Popup menu HANDLE.
;             Arg2: X position in screen coordinates.
;             Arg3: Y position in screen coordinates.
; Return:     eax = Command or 0.

DcMenuTrack proc uses xbx xdi xsi hMenu:HMENU, sdPosX:SDWORD, sdPosY:SDWORD
  local MII:MENUITEMINFO, dCommand:DWORD

  lea xdi, $ObjTmpl(Application).Menu                   ;xdi -> NeoMenu
  OCall xdi::NeoMenu.Convert, hMenu, FALSE
  invoke TrackPopupMenu, hMenu, TPM_LEFTALIGN or TPM_TOPALIGN or TPM_RIGHTBUTTON or TPM_RETURNCMD, \
                         sdPosX, sdPosY, 0, $ObjTmpl(Application).hWnd, NULL
  mov dCommand, eax
  OCall xdi::NeoMenu.SendHelp, NULL

  ;Free the items of NeoMenu before the menu is destroyed
  mov ebx, $32($invoke(GetMenuItemCount, hMenu))
  mov MII.cbSize, sizeof(MENUITEMINFO)
  .while SDWORD ptr ebx > 0
    dec ebx
    mov MII.fMask, MIIM_DATA
    m2z MII.dwItemData
    invoke GetMenuItemInfo, hMenu, ebx, TRUE, addr MII
    .if eax != FALSE && MII.dwItemData != 0
      mov xsi, MII.dwItemData
      ItemDataToObj xsi
      OCall [xdi].$Obj(NeoMenu).MenuItemColl::Collection.Dispose, xsi
    .endif
  .endw
  invoke DestroyMenu, hMenu
  mov eax, dCommand
  ret
DcMenuTrack endp

; ==================================================================================================
;    Light and dark
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  AppThemeApply
; Purpose:    Use the light or dark colors everywhere. The debug windows keep the background color that
;             the debugged program has set.
; Arguments:  None.
; Return:     Nothing.

AppThemeApply proc uses xbx
  mov ebx, NTM_LIGHT
  .if $ObjTmpl(Application).dDark != FALSE
    mov ebx, NTM_DARK
  .endif
  OCall $ObjTmpl(NeoTheme)::NeoTheme.SetMode, ebx
  .if hDcFindDlg != 0
    OCall $ObjTmpl(NeoTheme)::NeoTheme.ApplyFrame, hDcFindDlg
    invoke RedrawWindow, hDcFindDlg, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_ALLCHILDREN
  .endif
  invoke RedrawWindow, $ObjTmpl(Application).hWnd, NULL, 0, \
                       RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or RDW_ALLCHILDREN
  ret
AppThemeApply endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppThemeToggle
; Purpose:    Change between light and dark (caption button of the main window).
; Arguments:  None.
; Return:     Nothing.

AppThemeToggle proc
  xor $ObjTmpl(Application).dDark, TRUE
  invoke AppThemeApply
  ret
AppThemeToggle endp
