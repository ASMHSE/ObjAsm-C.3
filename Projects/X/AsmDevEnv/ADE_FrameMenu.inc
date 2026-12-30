; ==================================================================================================
; Title:      ADE_FrameMenu.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    ObjAsm Assembler Development Environment: menu bar in the caption.
; Notes:      Version 1.0.0, December 2026
;               - Initial release. See ADE_Frame.inc.
; ==================================================================================================

.code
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
        addr [xsi].$Obj(Application).IconImageList, xbx, IDLANG_ENGLISH
  ;The list of the windows in the Window menu
  m2m [xsi].$Obj(Application).Menu.hMdiClientWnd, hClient, xax
  m2m [xsi].$Obj(Application).Menu.hMdiWindowMenu, [xsi].$Obj(Application).hMenuChildWnd, xax
  OCall xsi::Application.SetMenuCaption, TRUE
  ret
AppMenuInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMenuGet
; Purpose:    Current menu of the main window.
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

; ==================================================================================================
;    Light and dark
; ==================================================================================================

.data
hAdeThemeBrush      HBRUSH    0                         ;Window color of the theme
.const
CStr szAdeSection,  "Application"
CStr szAdeKeyDark,  "Dark"
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AppThemeApply
; Purpose:    Use the light or dark colors (dAdeDark) everywhere. The colors of the editors are those of
;             ADE.ini in both cases.
; Arguments:  None.
; Return:     Nothing.

AppThemeApply proc uses xbx xsi
  lea xsi, $ObjTmpl(Application)
  mov ebx, NTM_LIGHT
  .if dAdeDark != FALSE
    mov ebx, NTM_DARK
  .endif
  OCall $ObjTmpl(NeoTheme)::NeoTheme.SetMode, ebx
  mov xbx, hAdeThemeBrush
  OCall $ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_WINDOW
  mov hAdeThemeBrush, $invoke(CreateSolidBrush, eax)
  .if [xsi].$Obj(Application).SlnMgr.hWnd != 0
    invoke SetClassLongPtr, [xsi].$Obj(Application).SlnMgr.hWnd, GCLP_HBRBACKGROUND, hAdeThemeBrush
  .endif
  .if xbx != 0
    invoke DeleteObject, xbx
  .endif
  .if [xsi].$Obj(Application).SlnMgr.hWnd != 0
    OCall [xsi].$Obj(Application).SlnMgr::SolutionManager.SetColors
  .endif
  invoke GitColors                                      ;ADE_GitHub.inc
  .if hDbgWin != 0
    invoke DbgWinTheme
  .endif
  .if [xsi].$Obj(Application).FindDlg.hWnd != 0
    OCall $ObjTmpl(NeoTheme)::NeoTheme.ApplyFrame, [xsi].$Obj(Application).FindDlg.hWnd
    invoke RedrawWindow, [xsi].$Obj(Application).FindDlg.hWnd, NULL, 0, \
                         RDW_INVALIDATE or RDW_ERASE or RDW_ALLCHILDREN
  .endif
  invoke RedrawWindow, [xsi].$Obj(Application).hWnd, NULL, 0, \
                       RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or RDW_ALLCHILDREN
  ret
AppThemeApply endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppThemeInit
; Purpose:    Light or dark at the start: ADE.ini [Application] Dark.
; Arguments:  None.
; Return:     Nothing.

AppThemeInit proc
  invoke GetPrivateProfileInt, addr szAdeSection, addr szAdeKeyDark, 0, $ObjTmpl(Application).pIniFile
  .if eax != 0
    mov eax, TRUE
  .endif
  mov dAdeDark, eax
  invoke AppThemeApply
  ret
AppThemeInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppThemeToggle
; Purpose:    Change between light and dark (caption button of the main and of the debugger window).
; Arguments:  None.
; Return:     Nothing.

AppThemeToggle proc
  local cNum[16]:CHR

  xor dAdeDark, TRUE
  .if $ObjTmpl(Application).pIniFile != NULL
    invoke wsprintf, addr cNum, $OfsCStr("%d"), dAdeDark
    invoke WritePrivateProfileString, addr szAdeSection, addr szAdeKeyDark, addr cNum, $ObjTmpl(Application).pIniFile
  .endif
  invoke AppThemeApply
  ret
AppThemeToggle endp
