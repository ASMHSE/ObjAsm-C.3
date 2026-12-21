; ==================================================================================================
; Title:      ADE_Contrast.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Assembler Development Environment - Windows high contrast support.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             While high contrast is on (SPI_GETHIGHCONTRAST, HCF_HIGHCONTRASTON):
;               - Windows draws the frames of the main window, the MDI children and the message
;                 boxes: ADE installs no NC theme (AdeNcTheme returns NULL).
;               - The editors (text, selection bar, status panel, bookmarks, change markers,
;                 alignment lines, line marks), the popups (tips, member list) and the Solution
;                 Manager take the system colors (EditorResources.HcApply,
;                 SolutionManager.SetColors). Font emphasis (bold, italic) stays.
;             The colors of ADE.ini are kept (EditorResources.CfgColors, SolutionManager.Cfg*)
;             and come back when high contrast is switched off.
;             Application.OnSettingChange (SPI_SETHIGHCONTRAST) and Application.OnSysColorChange
;             (e.g. another high contrast theme) call AppHighContrastApply.
;             Mapping of the editor elements to the system colors in high contrast:
;               Text, keywords, numbers, operators  COLOR_WINDOWTEXT on COLOR_WINDOW
;               Strings                             COLOR_HOTLIGHT   on COLOR_WINDOW
;               Comments, alignment lines           COLOR_GRAYTEXT   on COLOR_WINDOW
;               Selection, bookmarks                COLOR_HIGHLIGHTTEXT on COLOR_HIGHLIGHT
;               Highlight (search hits)             COLOR_WINDOW     on COLOR_HOTLIGHT
;               Selection bar, status panel         COLOR_BTNTEXT    on COLOR_BTNFACE
;               Change markers                      COLOR_HOTLIGHT (not saved), COLOR_GRAYTEXT
;               Line marks                          no tint (the stripes stay)
; ==================================================================================================

.data
dAdeHighContrast    DWORD     FALSE                     ;TRUE while high contrast is on
dAdeHcFrames        DWORD     FALSE                     ;High contrast state the frames are set for
dAdeHcDepth         DWORD     0                         ;Nesting of the logged handlers (log only)
dAdeHcBusy          DWORD     FALSE                     ;TRUE while AppHighContrastFrames runs
dAdeHcArmed         DWORD     FALSE                     ;IDT_HCFRAMES is running
dAdeNativeFrames    DWORD     FALSE                     ;Windows frames until ADE is restarted
dAdeHcEraseLog      DWORD     0                         ;Log: erase calls still to be written
.code

;Frames after a high contrast switch: Windows changes the visual style (WM_THEMECHANGED) seconds
;  after SPI_SETHIGHCONTRAST. A frame switched before that is broken by it (native caption over
;  the custom frame, black border). AppHighContrastApply arms IDT_HCFRAMES with HC_FRAMES_WAIT,
;  each WM_THEMECHANGED of Windows arms it again with HC_FRAMES_SETTLE: the frames are switched
;  when the visual style is settled.
HC_FRAMES_WAIT      equ       5000                      ;[ms] No WM_THEMECHANGED at all
HC_FRAMES_SETTLE    equ       1500                      ;[ms] After the last WM_THEMECHANGED
.data
.code

; --------------------------------------------------------------------------------------------------
; Debug log of the high contrast handling (ADE_DPI_LOG = TRUE, same file ADE_Dpi.log).
; HcLog "Tag", Value1, Value2   writes: tick count, nesting depth, HC state, tag, values.
; HcEnter / HcLeave adjust the nesting depth (re-entry is visible in the log).

if ADE_DPI_LOG
AdeHcLog proc pTag:POINTER, xVal1:XWORD, xVal2:XWORD
  local dTick:DWORD

  mov dTick, $32($invoke(GetTickCount))
  invoke wsprintfA, addr cAdeDpiLogLine, \
         $OfsCStrA("HC %10u d=%u hc=%u fr=%u %-28s %08X %08X", 13, 10), \
         dTick, dAdeHcDepth, dAdeHighContrast, dAdeHcFrames, pTag, xVal1, xVal2
  invoke AdeDpiLogWrite
  ret
AdeHcLog endp

HcLog macro Tag:req, Val1:=<0>, Val2:=<0>
  invoke AdeHcLog, $OfsCStrA(Tag), Val1, Val2
endm

;Layout of the main window: client size, rebar, statusbar and MDI client in client coordinates
AdeHcLogRect proc hParent:HWND, hChild:HWND, pRect:POINTER
  mov xax, pRect
  m2z [xax].RECT.left
  m2z [xax].RECT.top
  m2z [xax].RECT.right
  m2z [xax].RECT.bottom
  .if hChild != 0
    invoke GetWindowRect, hChild, pRect
    invoke MapWindowPoints, 0, hParent, pRect, 2
  .endif
  ret
AdeHcLogRect endp

;State of one window: visible, style, extended style, window region type, theme class
AdeHcLogWnd proc pName:POINTER, hWnd:HWND
  local dVis:DWORD, dStyle:DWORD, dExStyle:DWORD, hRgn:HRGN, dRgn:DWORD

  mov dVis, $32($invoke(IsWindowVisible, hWnd))
  mov dStyle, $32($invoke(GetWindowLongPtr, hWnd, GWL_STYLE))
  mov dExStyle, $32($invoke(GetWindowLongPtr, hWnd, GWL_EXSTYLE))
  mov hRgn, $invoke(CreateRectRgn, 0, 0, 0, 0)
  mov dRgn, $32($invoke(GetWindowRgn, hWnd, hRgn))
  invoke DeleteObject, hRgn
  invoke wsprintfA, addr cAdeDpiLogLine, \
         $OfsCStrA("HC   wnd %-10s h=%08X vis=%u st=%08X ex=%08X rgn=%u", 13, 10), \
         pName, hWnd, dVis, dStyle, dExStyle, dRgn
  invoke AdeDpiLogWrite
  ret
AdeHcLogWnd endp

;Direct children of a window in Z order (top first): class, visible, rectangle in client coords
AdeHcLogChildren proc uses xbx hParent:HWND
  local Rct:RECT, cClass[64]:CHRA, dVis:DWORD, dExStyle:DWORD

  invoke GetWindow, hParent, GW_CHILD
  mov xbx, xax
  .while xbx != 0
    mov cClass, 0
    invoke GetClassNameA, xbx, addr cClass, lengthof cClass
    mov dVis, $32($invoke(IsWindowVisible, xbx))
    mov dExStyle, $32($invoke(GetWindowLongPtr, xbx, GWL_EXSTYLE))
    invoke GetWindowRect, xbx, addr Rct
    invoke MapWindowPoints, 0, hParent, addr Rct, 2
    invoke wsprintfA, addr cAdeDpiLogLine, \
           $OfsCStrA("HC   child %08X %-24s vis=%u ex=%08X (%d,%d,%d,%d)", 13, 10), \
           xbx, addr cClass, dVis, dExStyle, Rct.left, Rct.top, Rct.right, Rct.bottom
    invoke AdeDpiLogWrite
    invoke GetWindow, xbx, GW_HWNDNEXT
    mov xbx, xax
  .endw
  ret
AdeHcLogChildren endp

AdeHcLogLayout proc uses xsi pApp:POINTER, pTag:POINTER
  local CRct:RECT, RbRct:RECT, SbRct:RECT, MdRct:RECT, hMdi:HWND

  mov xsi, pApp
  invoke GetClientRect, [xsi].$Obj(Application).hWnd, addr CRct
  invoke AdeHcLogRect, [xsi].$Obj(Application).hWnd, [xsi].$Obj(Application).RBar.hWnd, addr RbRct
  invoke AdeHcLogRect, [xsi].$Obj(Application).hWnd, [xsi].$Obj(Application).SBar.hWnd, addr SbRct
  m2z hMdi
  mov xax, [xsi].$Obj(Application).pClientWnd
  .if xax != NULL
    m2m hMdi, [xax].$Obj(ClientWnd).hWnd, xcx
  .endif
  invoke AdeHcLogRect, [xsi].$Obj(Application).hWnd, hMdi, addr MdRct
  invoke wsprintfA, addr cAdeDpiLogLine, \
         $OfsCStrA("HC layout %-14s C=(%d,%d) RB=(%d,%d,%d,%d) SB=(%d,%d,%d,%d) MDI=(%d,%d,%d,%d)", 13, 10), \
         pTag, CRct.right, CRct.bottom, RbRct.left, RbRct.top, RbRct.right, RbRct.bottom, \
         SbRct.left, SbRct.top, SbRct.right, SbRct.bottom, MdRct.left, MdRct.top, MdRct.right, MdRct.bottom
  invoke AdeDpiLogWrite
  invoke AdeHcLogWnd, $OfsCStrA("main"), [xsi].$Obj(Application).hWnd
  invoke AdeHcLogWnd, $OfsCStrA("rebar"), [xsi].$Obj(Application).RBar.hWnd
  invoke AdeHcLogWnd, $OfsCStrA("statusbar"), [xsi].$Obj(Application).SBar.hWnd
  invoke AdeHcLogWnd, $OfsCStrA("tb file"), [xsi].$Obj(Application).TbFile.hWnd
  invoke AdeHcLogChildren, [xsi].$Obj(Application).hWnd
  mov dAdeHcEraseLog, 0                                 ;No erase/prepaint log any more
  ret
AdeHcLogLayout endp


;Erase/prepaint calls: hDC, window of the DC, window the call is for, clip box
AdeHcLogErase proc pTag:POINTER, hDC:HDC, hFor:HWND
  local Rct:RECT, hFromDC:HWND

  .if dAdeHcEraseLog == 0
    ret
  .endif
  dec dAdeHcEraseLog
  mov hFromDC, $invoke(WindowFromDC, hDC)
  invoke GetClipBox, hDC, addr Rct
  invoke wsprintfA, addr cAdeDpiLogLine, \
         $OfsCStrA("HC   %-10s dc=%08X dcwnd=%08X for=%08X clip=(%d,%d,%d,%d)", 13, 10), \
         pTag, hDC, hFromDC, hFor, Rct.left, Rct.top, Rct.right, Rct.bottom
  invoke AdeDpiLogWrite
  ret
AdeHcLogErase endp

HcLayout macro Tag:req
  invoke AdeHcLogLayout, xsi, $OfsCStrA(Tag)
endm
HcEnter macro
  inc dAdeHcDepth
endm
HcLeave macro
  dec dAdeHcDepth
endm
else
HcLog macro Tag:req, Val1, Val2
endm
HcLayout macro Tag:req
endm
HcEnter macro
endm
HcLeave macro
endm
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeHighContrastQuery
; Purpose:    Read the high contrast state of Windows into dAdeHighContrast.
; Arguments:  None.
; Return:     eax = TRUE if high contrast is on, otherwise FALSE.

AdeHighContrastQuery proc
  local Hc:HIGHCONTRAST

  mov Hc.cbSize, sizeof(HIGHCONTRAST)
  mov Hc.dwFlags, 0
  mov Hc.lpszDefaultScheme, NULL
  invoke SystemParametersInfo, SPI_GETHIGHCONTRAST, sizeof(HIGHCONTRAST), addr Hc, 0
  xor ecx, ecx
  .if eax != FALSE
    mov eax, Hc.dwFlags
    and eax, HCF_HIGHCONTRASTON
    .if eax != 0
      inc ecx
    .endif
  .endif
  mov dAdeHighContrast, ecx
  .if ecx != FALSE
    mov dAdeNativeFrames, TRUE                          ;Sticky: see AdeNcTheme
  .endif
  mov eax, ecx
  ret
AdeHighContrastQuery endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeNcTheme
; Purpose:    Frame theme to install: in high contrast Windows draws the frame.
; Arguments:  Arg1: -> NC_THEME or NULL.
; Return:     xax -> NC_THEME or NULL.
; Note:       Once high contrast was on in this session (dAdeNativeFrames), Windows draws the
;             frames until ADE is restarted. Installing the custom frame again on a visible
;             window (Window.SetNCTheme after NCRestoreSystemFrame) left the DWM caption over it,
;             a window region that cut off the statusbar and unpainted strips (20.12.2026).
;             Removing it works.

AdeNcTheme proc pTheme:POINTER
  .if dAdeNativeFrames != FALSE
    xor eax, eax
  .else
    mov xax, pTheme
  .endif
  ret
AdeNcTheme endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMsgBoxThemesSet
; Purpose:    Frame themes and flashing of the message boxes (MsgBox_TX), none in high contrast.
; Arguments:  None.
; Return:     Nothing.

AppMsgBoxThemesSet proc
  .if dAdeNativeFrames != FALSE
    invoke SetMsgBoxThemes, NULL, NULL, NULL            ;Also stops the flashing
  .else
    invoke SetMsgBoxThemes, NULL, offset NCBlinkWarningTheme, offset NCMBBlinkErrorTheme
    invoke SetMsgBoxFlash, MBXNC_WARNING, 800, NCFP_BLINK, NCFP_BLINK_BITS
    invoke SetMsgBoxFlash, MBXNC_ERROR, 250, NCFP_HEARTBEAT, NCFP_HEARTBEAT_BITS
  .endif
  ret
AppMsgBoxThemesSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMenuBarColor
; Purpose:    Menu bar background in the current COLOR_MENUBAR. XMenu.OnSysColorChange reads the
;             color when WM_SYSCOLORCHANGE arrives, in the middle of a high contrast switch, and
;             its brush is deleted right after SetMenuInfo. The empty part of the menu bar stayed
;             white in high contrast (20.12.2026). The system color brush follows every later
;             color change by itself and must not be deleted.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppMenuBarColor proc uses xsi pApp:POINTER
  local MenuInfo:MENUINFO

  mov xsi, pApp
  invoke GetSysColor, COLOR_MENUBAR
  mov DWORD ptr [xsi].$Obj(Application).Menu.MenuBarBkColor, eax ;Used by XMenu (items)
  mov MenuInfo.cbSize, sizeof(MENUINFO)
  mov MenuInfo.fMask, MIM_BACKGROUND
  mov MenuInfo.hbrBack, $invoke(GetSysColorBrush, COLOR_MENUBAR)
  invoke GetMenu, [xsi].$Obj(Application).hWnd
  .if xax != 0
    invoke SetMenuInfo, xax, addr MenuInfo
  .endif
  ret
AppMenuBarColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMdiChildHc
; Purpose:    EnumChildWindows callback: frame theme of an MDI child for the high contrast state.
; Arguments:  Arg1: Child window HANDLE.
;             Arg2: MDI client window HANDLE.
; Return:     eax = TRUE (continue the enumeration).

AppMdiChildHc proc uses xbx hWnd:HWND, hClient:XWORD
  local pNewTheme:POINTER

  invoke GetParent, hWnd
  .if xax == hClient                                    ;Only the MDI children
    invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      invoke GetObjectID, xbx
      .if eax == ADE_EditorID
        mov xax, [xbx].$Obj(ChildWnd).pNcTheme          ;E.g. error frame of the output pane
        .if xax == NULL
          lea xax, NcMdiChildTheme
        .endif
        invoke AdeNcTheme, xax
        mov pNewTheme, xax
        HcLog "  child SetNCTheme >", hWnd, [xbx].$Obj(Window).pNCTheme
        OCall xbx::Window.SetNCTheme, pNewTheme
        invoke SetWindowPos, hWnd, 0, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                             SWP_NOACTIVATE or SWP_FRAMECHANGED
        HcLog "  child SetNCTheme <", hWnd, [xbx].$Obj(Window).pNCTheme
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret
AppMdiChildHc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppHighContrastFrames
; Purpose:    IDT_HCFRAMES (Application.OnTimer): frames of the main window, the MDI children and
;             the message boxes for the high contrast state.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.
; Note:       SetNCTheme sends WM_THEMECHANGED to the window itself (SetWindowTheme).
;             Application.OnThemeChanged passes it only to DefWindowProc while dAdeHcBusy is TRUE.

AppHighContrastFrames proc uses xsi pApp:POINTER
  local hClient:HWND

  mov xsi, pApp
  invoke KillTimer, [xsi].$Obj(Application).hWnd, IDT_HCFRAMES
  mov dAdeHcArmed, FALSE
  mov eax, dAdeHighContrast
  .if eax == dAdeHcFrames
    ret
  .endif
  mov dAdeHcFrames, eax
  invoke AppMenuBarColor, xsi
  invoke DrawMenuBar, [xsi].$Obj(Application).hWnd
  .if dAdeHighContrast == FALSE
    ;Windows frames until restart (AdeNcTheme). Layout and repaint (Application.OnMetricsRefresh)
    .if [xsi].$Obj(Application).dMetricsPosted == FALSE
      mov [xsi].$Obj(Application).dMetricsPosted, TRUE
      invoke PostMessage, [xsi].$Obj(Application).hWnd, WM_ADE_METRICS, 0, 0
    .endif
    ret
  .endif
  HcEnter
  HcLog "AppHighContrastFrames >"
  mov dAdeHcBusy, TRUE
  invoke AdeNcTheme, [xsi].$Obj(Application).pFrameTheme
  OCall xsi::Application.SetNCTheme, xax
  invoke SetWindowPos, [xsi].$Obj(Application).hWnd, 0, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or \
                       SWP_NOZORDER or SWP_NOACTIVATE or SWP_FRAMECHANGED
  invoke GetWindowLongPtr, [xsi].$Obj(Application).hWnd, GWL_STYLE
  HcLog "  main style", xax
  HcLog "  main SetNCTheme", [xsi].$Obj(Application).pNCTheme
  invoke AppMsgBoxThemesSet
  mov xax, [xsi].$Obj(Application).pClientWnd
  .if xax != NULL
    m2m hClient, [xax].$Obj(ClientWnd).hWnd, xcx
    invoke EnumChildWindows, hClient, offset AppMdiChildHc, hClient
  .endif
  mov dAdeHcBusy, FALSE
  HcLog "  mdi children"
  invoke DrawMenuBar, [xsi].$Obj(Application).hWnd
  ;Layout (toolbars, statusbar) for the new frame and a full repaint (Application.OnMetricsRefresh)
  .if [xsi].$Obj(Application).dMetricsPosted == FALSE
    mov [xsi].$Obj(Application).dMetricsPosted, TRUE
    invoke PostMessage, [xsi].$Obj(Application).hWnd, WM_ADE_METRICS, 0, 0
  .endif
  invoke RedrawWindow, [xsi].$Obj(Application).hWnd, NULL, 0, \
                       RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or RDW_ALLCHILDREN
  HcLog "AppHighContrastFrames <"
  HcLeave
  ret
AppHighContrastFrames endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppHighContrastRequest
; Purpose:    Post WM_ADE_HIGHCONTRAST once (Application.OnHighContrast). The broadcasts of
;             Windows (WM_SETTINGCHANGE, WM_SYSCOLORCHANGE) return at once; the work is done after
;             them, once for the whole burst.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppHighContrastRequest proc pApp:POINTER
  mov xcx, pApp
  .if [xcx].$Obj(Application).dHcPosted == FALSE && [xcx].$Obj(Application).hWnd != 0
    mov [xcx].$Obj(Application).dHcPosted, TRUE
    invoke PostMessage, [xcx].$Obj(Application).hWnd, WM_ADE_HIGHCONTRAST, 0, 0
  .endif
  ret
AppHighContrastRequest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppHighContrastApply
; Purpose:    Adapt ADE to the high contrast state in dAdeHighContrast (AdeHighContrastQuery):
;             colors of the editors, the popups and the Solution Manager, then repaint
;             everything. When the state changed, the frames follow later (IDT_HCFRAMES,
;             AppHighContrastFrames).
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppHighContrastApply proc uses xbx xsi pApp:POINTER
  mov xsi, pApp
  .if [xsi].$Obj(Application).hWnd == 0
    ret
  .endif
  HcEnter
  HcLog "AppHighContrastApply >"

  ;Frames later, when the visual style of Windows is settled (AppHighContrastFrames)
  mov eax, dAdeHighContrast
  .if eax != dAdeHcFrames && dAdeHcArmed == FALSE
    mov dAdeHcArmed, TRUE
    invoke SetTimer, [xsi].$Obj(Application).hWnd, IDT_HCFRAMES, HC_FRAMES_WAIT, NULL
    HcLog "  frames timer (wait)"
  .endif

  ;Colors (also for another high contrast theme)
  OCall [xsi].$Obj(Application).AsmEditorResources::EditorResources.HcApply
  OCall [xsi].$Obj(Application).ResEditorResources::EditorResources.HcApply
  OCall [xsi].$Obj(Application).TxtEditorResources::EditorResources.HcApply
  OCall [xsi].$Obj(Application).OutEditorResources::EditorResources.HcApply
  HcLog "  editor resources"
  OCall [xsi].$Obj(Application).SlnMgr::SolutionManager.SetColors
  HcLog "  solution manager"
  mov xax, [xsi].$Obj(Application).pClientWnd
  .if xax != NULL
    OCall xax::ClientWnd.UpdateEditors
  .endif
  HcLog "  UpdateEditors"

  invoke AppMenuBarColor, xsi
  invoke DrawMenuBar, [xsi].$Obj(Application).hWnd
  HcLog "  DrawMenuBar"
  invoke RedrawWindow, [xsi].$Obj(Application).hWnd, NULL, 0, \
                       RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or RDW_ALLCHILDREN
  HcLog "AppHighContrastApply <"
  HcLeave
  ret
AppHighContrastApply endp
