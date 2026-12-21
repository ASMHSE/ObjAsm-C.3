; ==================================================================================================
; Title:      DebugCenter_Dpi.inc
; Author:     G. Friedrich
; Version:    See DebugCenter.asm
; Purpose:    ObjAsm DebugCenter per monitor DPI support (PerMonitorV2), same method as ADE_Dpi.inc.
; Notes:      - Application.dDpi is the DPI of the main window. Icons, toolbars, statusbar, fonts and
;               the MDI children are made for it. When the main window moves to a monitor with
;               another scaling (WM_DPICHANGED), Application.DpiApply rebuilds them.
;             - Pixel values of the program are values at 96 dpi (100%) and scaled with DpiScale.
;             - The text windows use the RichEdit zoom for the DPI. Their font always has the size
;               of the system DPI, which RichEdit uses to calculate the point size. So saved RTF
;               files have the same font size on every monitor.
;             - Bitmaps are shown 1:1 in pixels at 100% zoom, independent of the DPI.
; ==================================================================================================


% include &ObjPath&DpiSupport.inc

APP_ICON_SIZE       equ   16                            ;Menu and toolbar icons at 96 dpi
APP_MAG_DISTANCE    equ   10                            ;Magnetism distance at 96 dpi
APP_SB_PARTS        equ   3                             ;Parts of AppStatusbar

.const
;Icons of pIconImageList (menus and toolbars). The order gives the IDB_xxx indices.
CStr szAppIco00, "ICON_APP"
CStr szAppIco01, "ICON_APP_CHILD_TXT"
CStr szAppIco02, "ICON_APP_CHILD_BMP"
CStr szAppIco03, "ICON_APP_CHILD_CHT"
CStr szAppIco04, "ICON_FILE_OPEN"
CStr szAppIco05, "ICON_FILE_SAVE"
CStr szAppIco06, "ICON_FILE_SAVEAS"
CStr szAppIco07, "ICON_FILE_CLOSE"
CStr szAppIco08, "ICON_FILE_PAGESETUP"
CStr szAppIco09, "ICON_FILE_PRINTERSETUP"
CStr szAppIco10, "ICON_FILE_PRINT"
CStr szAppIco11, "ICON_FILE_PIN"
CStr szAppIco12, "ICON_FILE_SETUP"
CStr szAppIco13, "ICON_FILE_EXIT"
CStr szAppIco14, "ICON_EDIT_CUT"
CStr szAppIco15, "ICON_EDIT_COPY"
CStr szAppIco16, "ICON_EDIT_PASTE"
CStr szAppIco17, "ICON_EDIT_CLEAR"
CStr szAppIco18, "ICON_EDIT_ERASE"
CStr szAppIco19, "ICON_EDIT_ERASEALL"
CStr szAppIco20, "ICON_EDIT_FIND"
CStr szAppIco21, "ICON_EDIT_CALC"
CStr szAppIco22, "ICON_WINDOW_CASCADE"
CStr szAppIco23, "ICON_WINDOW_TILE_HOR"
CStr szAppIco24, "ICON_WINDOW_TILE_VER"
CStr szAppIco25, "ICON_WINDOW_ARRANGE"
CStr szAppIco26, "ICON_WINDOW_NEXT"
CStr szAppIco27, "ICON_WINDOW_PREV"
CStr szAppIco28, "ICON_WINDOW_ZOOMIN"
CStr szAppIco29, "ICON_WINDOW_ZOOMOUT"
CStr szAppIco30, "ICON_WINDOW_CLOSEALL"
CStr szAppIco31, "ICON_HELP_HELP"
CStr szAppIco32, "ICON_HELP_ABOUT"

AppIconNames    POINTER   offset szAppIco00, offset szAppIco01, offset szAppIco02, offset szAppIco03
                POINTER   offset szAppIco04, offset szAppIco05, offset szAppIco06, offset szAppIco07
                POINTER   offset szAppIco08, offset szAppIco09, offset szAppIco10, offset szAppIco11
                POINTER   offset szAppIco12, offset szAppIco13, offset szAppIco14, offset szAppIco15
                POINTER   offset szAppIco16, offset szAppIco17, offset szAppIco18, offset szAppIco19
                POINTER   offset szAppIco20, offset szAppIco21, offset szAppIco22, offset szAppIco23
                POINTER   offset szAppIco24, offset szAppIco25, offset szAppIco26, offset szAppIco27
                POINTER   offset szAppIco28, offset szAppIco29, offset szAppIco30, offset szAppIco31
                POINTER   offset szAppIco32
APP_ICON_COUNT  equ       33                            ;Entries of AppIconNames

.data?
;Copy of AppStatusbar with the part widths scaled to the DPI (Statusbar keeps the pointer)
AppStatusbarScaled  BYTE  (sizeof(DEF_STATUSBAR) + APP_SB_PARTS*sizeof(DEF_STATUSBAR_PART)) dup (?)

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  AppIconsLoad
; Purpose:    (Re)load the menu and toolbar icons in the size of the DPI. The image list keeps its
;             HANDLE, so the toolbars and XMenu keep using it.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppIconsLoad proc uses xbx xdi xsi pApp:POINTER
  local dSize:DWORD, pName:POINTER

  mov xsi, pApp
  mov xbx, [xsi].$Obj(Application).pIconImageList
  mov dSize, $32($invoke(DpiScale, APP_ICON_SIZE, [xsi].$Obj(Application).dDpi))
  invoke ImageList_SetIconSize, [xbx].$Obj(MaskedImageList).hImageList, dSize, dSize  ;Removes all
  xor edi, edi
  .while edi < APP_ICON_COUNT
    lea xcx, AppIconNames
    mov xax, [xcx + sizeof(POINTER)*xdi]
    mov pName, xax
    OCall xbx::MaskedImageList.IconLoadResource, pName  ;LoadImage takes the best icon size
    inc edi
  .endw
  ret
AppIconsLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppStatusbarScale
; Purpose:    Fill AppStatusbarScaled with the part widths of AppStatusbar scaled to the DPI.
; Arguments:  Arg1: DPI.
; Return:     Nothing.
; Note:       Widths up to 2 have a special meaning (-2 = disappears) and are kept.

AppStatusbarScale proc uses xbx xdi dDpi:DWORD
  invoke MemClone, addr AppStatusbarScaled, addr AppStatusbar, \
                   sizeof(DEF_STATUSBAR) + APP_SB_PARTS*sizeof(DEF_STATUSBAR_PART)
  lea xbx, AppStatusbarScaled
  add xbx, sizeof(DEF_STATUSBAR)
  mov edi, APP_SB_PARTS
  .while edi != 0
    mov eax, [xbx].DEF_STATUSBAR_PART.dMaxWidth
    .if SDWORD ptr eax > 2
      invoke DpiScale, eax, dDpi
      mov [xbx].DEF_STATUSBAR_PART.dMaxWidth, eax
    .endif
    mov eax, [xbx].DEF_STATUSBAR_PART.dMinWidth
    .if SDWORD ptr eax > 2
      invoke DpiScale, eax, dDpi
      mov [xbx].DEF_STATUSBAR_PART.dMinWidth, eax
    .endif
    add xbx, sizeof(DEF_STATUSBAR_PART)
    dec edi
  .endw
  ret
AppStatusbarScale endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppToolbarDpi
; Purpose:    Adapt a toolbar and its rebar band to the new icon size (AppIconsLoad).
; Arguments:  Arg1: -> Application.
;             Arg2: -> Toolbar.
; Return:     Nothing.

AppToolbarDpi proc uses xbx xdi xsi pApp:POINTER, pToolbar:POINTER
  local dIcon:DWORD, dPadding:DWORD

  mov xsi, pApp
  mov xax, pToolbar
  mov xbx, [xax].$Obj(Toolbar).hWnd
  mov xdi, [xsi].$Obj(Application).pIconImageList
  ;The minimum button height follows the font
  invoke SendMessage, xbx, WM_SETFONT, [xsi].$Obj(Application).hUiFont, FALSE
  invoke SendMessage, xbx, TB_SETIMAGELIST, 0, [xdi].$Obj(MaskedImageList).hImageList
  mov dIcon, $32($invoke(DpiScale, APP_ICON_SIZE, [xsi].$Obj(Application).dDpi))
  mov ecx, eax
  shl ecx, 16
  or eax, ecx                                           ;MAKELONG(cx, cy)
  invoke SendMessage, xbx, TB_SETBITMAPSIZE, 0, xax
  mov dPadding, $32($invoke(SendMessage, xbx, TB_GETPADDING, 0, 0))
  movzx eax, WORD ptr dPadding                          ;Horizontal padding
  add eax, dIcon
  movzx ecx, WORD ptr dPadding + 2                      ;Vertical padding
  add ecx, dIcon
  shl ecx, 16
  or eax, ecx
  invoke SendMessage, xbx, TB_SETBUTTONSIZE, 0, xax
  OCall [xsi].$Obj(Application).pRebar::Rebar.UpdateBand, xbx
  ret
AppToolbarDpi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppBarsDpi
; Purpose:    Adapt the font, the statusbar and the toolbars to the DPI.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppBarsDpi proc uses xbx xsi pApp:POINTER
  local LogFnt:LOGFONT, TM:TEXTMETRIC, hDC:HDC, hPrevFnt:HFONT

  mov xsi, pApp
  mov xbx, [xsi].$Obj(Application).hUiFont              ;Previous font
  invoke DpiGetMessageFont, addr LogFnt, [xsi].$Obj(Application).dDpi
  mov [xsi].$Obj(Application).hUiFont, $invoke(CreateFontIndirect, addr LogFnt)

  invoke AppStatusbarScale, [xsi].$Obj(Application).dDpi
  mov xcx, [xsi].$Obj(Application).pStatusbar
  invoke SendMessage, [xcx].$Obj(Statusbar).hWnd, WM_SETFONT, [xsi].$Obj(Application).hUiFont, TRUE
  ;The control doesn't always adapt its height to a new font: set a minimum height
  mov hDC, $invoke(GetDC, [xsi].$Obj(Application).hWnd)
  mov hPrevFnt, $invoke(SelectObject, hDC, [xsi].$Obj(Application).hUiFont)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFnt
  invoke ReleaseDC, [xsi].$Obj(Application).hWnd, hDC
  invoke DpiScale, 4, [xsi].$Obj(Application).dDpi
  add eax, TM.tmHeight
  mov xcx, [xsi].$Obj(Application).pStatusbar
  invoke SendMessage, [xcx].$Obj(Statusbar).hWnd, SB_SETMINHEIGHT, eax, 0
  mov xcx, [xsi].$Obj(Application).pStatusbar
  invoke SendMessage, [xcx].$Obj(Statusbar).hWnd, WM_SIZE, 0, 0   ;New height
  OCall [xsi].$Obj(Application).pStatusbar::Statusbar.SetPartWidths

  mov xcx, [xsi].$Obj(Application).pRebar
  m2m [xcx].$Obj(Rebar).dDpi, [xsi].$Obj(Application).dDpi, eax   ;Used by Rebar.UpdateBand
  invoke AppToolbarDpi, xsi, [xsi].$Obj(Application).pToolbarWindow
  invoke AppToolbarDpi, xsi, [xsi].$Obj(Application).pToolbarEdit
  invoke AppToolbarDpi, xsi, [xsi].$Obj(Application).pToolbarFile
  .if xbx != 0
    invoke DeleteObject, xbx                            ;No longer used by any control
  .endif
  ret
AppBarsDpi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppRebarBkgnd
; Purpose:    Paint the background of the rebar into a DC, so that a toolbar gets exactly the
;             same background as the band it sits on.
; Arguments:  Arg1: -> Application.
;             Arg2: DC HANDLE.
;             Arg3: Window HANDLE whose client coordinates the DC uses (toolbar or main window).
; Return:     Nothing.

AppRebarBkgnd proc uses xbx xsi pApp:POINTER, hDC:HDC, hWndFrom:HWND
  local Rct:RECT, Pt:POINT, OldOrg:POINT

  mov xsi, pApp
  invoke GetClipBox, hDC, addr Rct
  invoke GetSysColorBrush, COLOR_BTNFACE
  invoke FillRect, hDC, addr Rct, xax
  mov xax, [xsi].$Obj(Application).pRebar
  .if xax != NULL
    mov xbx, [xax].$Obj(Rebar).hWnd
    m2z Pt.x
    m2z Pt.y
    invoke MapWindowPoints, hWndFrom, xbx, addr Pt, 1   ;Origin of hWndFrom in rebar coords
    neg Pt.x
    neg Pt.y
    invoke OffsetViewportOrgEx, hDC, Pt.x, Pt.y, addr OldOrg
    invoke SendMessage, xbx, WM_ERASEBKGND, hDC, 0
    invoke SetViewportOrgEx, hDC, OldOrg.x, OldOrg.y, NULL
  .endif
  ret
AppRebarBkgnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppWndIcon
; Purpose:    Set the caption icon of a window in the size of the DPI.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> Icon resource name.
;             Arg3: Previous icon HANDLE created by this procedure or 0.
;             Arg4: DPI.
; Return:     xax = Icon HANDLE (DestroyIcon).

AppWndIcon proc uses xbx hWnd:HWND, pName:POINTER, hPrevIcon:HICON, dDpi:DWORD
  local dSize:DWORD

  mov dSize, $32($invoke(DpiGetSystemMetric, SM_CXSMICON, dDpi))
  mov xbx, $invoke(LoadImage, hInstance, pName, IMAGE_ICON, dSize, dSize, LR_DEFAULTCOLOR)
  invoke SendMessage, hWnd, WM_SETICON, ICON_SMALL, xbx
  .if hPrevIcon != 0
    invoke DestroyIcon, hPrevIcon
  .endif
  mov xax, xbx
  ret
AppWndIcon endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMagnetismDpi
; Purpose:    Scale the snap distance of a Magnetism object.
; Arguments:  Arg1: -> Magnetism or NULL.
;             Arg2: DPI.
; Return:     Nothing.

AppMagnetismDpi proc pMag:POINTER, dDpi:DWORD
  .if pMag != NULL
    invoke DpiScale, APP_MAG_DISTANCE, dDpi
    mov xcx, pMag
    mov [xcx].$Obj(Magnetism).dIntensity, eax
  .endif
  ret
AppMagnetismDpi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TxtZoomSet
; Purpose:    Set the zoom factor of a RichEdit control. The DPI is part of the RichEdit zoom.
; Arguments:  Arg1: RichEdit HANDLE.
;             Arg2: Zoom factor of the user (ZOOM_BASE = 100%).
; Return:     eax = TRUE if succeeded.

TxtZoomSet proc hEdit:HWND, dZoom:DWORD
  local dValue:DWORD

  invoke DpiGetSystem
  invoke DpiRescale, dZoom, eax, $ObjTmpl(Application).dDpi
  mov dValue, eax
  invoke SendMessage, hEdit, EM_SETZOOM, dValue, ZOOM_BASE
  ret
TxtZoomSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TxtZoomGet
; Purpose:    Get the zoom factor of a RichEdit control without the DPI (see TxtZoomSet). The user
;             can also change it with the CONTROL key and the mouse wheel.
; Arguments:  Arg1: RichEdit HANDLE.
; Return:     eax = Zoom factor of the user (ZOOM_BASE = 100%), 0 if failed.

TxtZoomGet proc hEdit:HWND
  local dNumerator:DWORD, dDenominator:DWORD, dValue:DWORD

  m2z dNumerator
  m2z dDenominator
  invoke SendMessage, hEdit, EM_GETZOOM, addr dNumerator, addr dDenominator
  .if eax != FALSE
    .if dDenominator != 0
      mov dValue, $32($invoke(MulDiv, dNumerator, ZOOM_BASE, dDenominator))
    .else
      mov dValue, ZOOM_BASE                             ;No zoom
    .endif
    invoke DpiGetSystem
    invoke DpiRescale, dValue, $ObjTmpl(Application).dDpi, eax
  .endif
  ret
TxtZoomGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMdiChildDpi
; Purpose:    EnumChildWindows callback of Application.DpiApply.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: MDI client window HANDLE.
; Return:     eax = TRUE to continue.

AppMdiChildDpi proc hWnd:HWND, hClient:XWORD
  invoke GetParent, hWnd
  .if xax == hClient                                    ;Only the MDI children
    invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      OCall xax::DbgMdiChild.DpiApply
    .endif
  .endif
  mov eax, TRUE
  ret
AppMdiChildDpi endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.DpiApply
; Purpose:    Rebuild everything that depends on the DPI for a new DPI of the main window.
; Arguments:  Arg1: New DPI.
; Return:     Nothing.
; Note:       XMenu.OnDpiChanged updates the menu after this method (XMenu subclasses the main
;             window and calls its window procedure first).

Method Application.DpiApply, uses xsi, dNewDpi:DWORD
  SetObject xsi
  mov eax, dNewDpi
  .if eax == 0 || eax == [xsi].dDpi
    ExitMethod
  .endif
  m2m [xsi].dPrevDpi, [xsi].dDpi, ecx
  mov [xsi].dDpi, eax
  invoke AppIconsLoad, xsi
  invoke AppBarsDpi, xsi
  mov [xsi].hIconSmall, $invoke(AppWndIcon, [xsi].hWnd, offset szAppIco00, [xsi].hIconSmall, [xsi].dDpi)
  invoke AppMagnetismDpi, [xsi].pMagnetism, [xsi].dDpi
  mov xax, [xsi].pClientWnd
  .if xax != NULL
    mov xcx, [xax].$Obj(DbgMdiClient).hWnd
    invoke EnumChildWindows, xcx, offset AppMdiChildDpi, xcx
  .endif
  OCall xsi.RecalcFrame
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message. The main window moved to a monitor with
;             another scaling (or the scaling was changed).
; Arguments:  Arg1: First message parameter: LOWORD = new DPI.
;             Arg2: Second message parameter: -> suggested window RECT for the new DPI.
; Return:     eax = Zero if handled.

Method Application.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  ;No nesting: SetWindowPos below can move the window back over the monitor border
  .if [xsi].dDpiBusy == FALSE
    mov [xsi].dDpiBusy, TRUE
    mov xax, wParam
    movzx eax, ax
    OCall xsi.DpiApply, eax
    invoke IsIconic, [xsi].hWnd
    .if eax == FALSE
      ;Suggested rectangle: keeps the window at the same relative position
      mov xax, lParam
      s2s Rct, RECT ptr [xax], xcx, xdx, xmm0, xmm1
      mov eax, Rct.left
      sub Rct.right, eax                                ;Width
      mov eax, Rct.top
      sub Rct.bottom, eax                               ;Height
      invoke SetWindowPos, [xsi].hWnd, NULL, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                           SWP_NOZORDER or SWP_NOACTIVATE
      ;If the size didn't change, WM_SIZE is not sent, but the layout changed
      OCall xsi.OnSize, SIZE_RESTORED, 0
    .endif
    mov [xsi].dDpiBusy, FALSE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.DpiApply
; Purpose:    Adapt the MDI child to a DPI change of the main window (dPrevDpi => dDpi).
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChild.DpiApply, uses xbx xsi
  local WP:WINDOWPLACEMENT

  SetObject xsi
  OCall xsi.IconUpdate
  OCall xsi.RecalcFrame
  ;Position and size of the restored child scale with the DPI
  mov WP.length_, sizeof(WINDOWPLACEMENT)
  invoke GetWindowPlacement, [xsi].hWnd, addr WP
  lea xbx, $ObjTmpl(Application)
  invoke DpiRescale, WP.rcNormalPosition.left, [xbx].$Obj(Application).dPrevDpi, [xbx].$Obj(Application).dDpi
  mov WP.rcNormalPosition.left, eax
  invoke DpiRescale, WP.rcNormalPosition.top, [xbx].$Obj(Application).dPrevDpi, [xbx].$Obj(Application).dDpi
  mov WP.rcNormalPosition.top, eax
  invoke DpiRescale, WP.rcNormalPosition.right, [xbx].$Obj(Application).dPrevDpi, [xbx].$Obj(Application).dDpi
  mov WP.rcNormalPosition.right, eax
  invoke DpiRescale, WP.rcNormalPosition.bottom, [xbx].$Obj(Application).dPrevDpi, [xbx].$Obj(Application).dDpi
  mov WP.rcNormalPosition.bottom, eax
  .if WP.showCmd == SW_SHOWNORMAL
    mov WP.showCmd, SW_SHOWNOACTIVATE                   ;Keep the active child
  .elseif WP.showCmd == SW_SHOWMINIMIZED
    mov WP.showCmd, SW_SHOWMINNOACTIVE
  .endif
  invoke SetWindowPlacement, [xsi].hWnd, addr WP
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.IconUpdate
; Purpose:    Set the caption icon and the snap distance for the DPI of the main window.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChild.IconUpdate, uses xsi
  SetObject xsi
  .if [xsi].pIconName != NULL
    mov [xsi].hIconSmall, $invoke(AppWndIcon, [xsi].hWnd, [xsi].pIconName, [xsi].hIconSmall, \
                                              $ObjTmpl(Application).dDpi)
  .endif
  invoke AppMagnetismDpi, [xsi].pMagnetism, $ObjTmpl(Application).dDpi
MethodEnd
