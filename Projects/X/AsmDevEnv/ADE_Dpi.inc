; ==================================================================================================
; Title:      ADE_Dpi.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Assembler Development Environment - per monitor DPI support (PerMonitorV2).
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             ADE runs with the PerMonitorV2 awareness of the ObjAsm manifest
;             (Resources\MFT\SxS_Win64_Invoker.xml). All windows of ADE live in the main window,
;             so ADE keeps ONE current DPI, dAdeDpi, the DPI of the main window. Fonts, image lists
;             and pixel metrics are created for it. When the main window moves to a monitor with
;             another scaling (WM_DPICHANGED) or starts there, Application.DpiApply rebuilds them.
;             In a per monitor aware process GetDeviceCaps(LOGPIXELSY) of the screen,
;             GetSystemMetrics and SystemParametersInfo deliver the values of the SYSTEM DPI.
;             Use dAdeDpi, AdeScale, AdeMetric and AdeGetNCM instead.
;             The user32 functions of Windows 10 1607+ are loaded dynamically. Without them
;             dAdeDpi stays at the system DPI.
;             Pixel values of the program (constants, toolbar icons 16 x 16) are values at 96 dpi
;             (100%) and are scaled with AdeScale.
; ==================================================================================================

ADE_DPI_DEFAULT     equ   96                            ;100%
APP_ICON_SIZE       equ   16                            ;Menu and toolbar icons at 100%

ifndef WM_DPICHANGED
  WM_DPICHANGED equ 02E0h
endif

AdeGetDpiForWindowProc          typedef proto :HWND
PAdeGetDpiForWindowProc         typedef ptr AdeGetDpiForWindowProc
AdeGetSystemMetricsForDpiProc   typedef proto :SDWORD, :DWORD
PAdeGetSystemMetricsForDpiProc  typedef ptr AdeGetSystemMetricsForDpiProc
AdeSysParamsInfoForDpiProc      typedef proto :DWORD, :DWORD, :POINTER, :DWORD, :DWORD
PAdeSysParamsInfoForDpiProc     typedef ptr AdeSysParamsInfoForDpiProc

.data
dAdeDpi                         DWORD                           ADE_DPI_DEFAULT ;Current DPI of ADE
dAdeDpiPrev                     DWORD                           ADE_DPI_DEFAULT ;DPI before DpiApply
dAdeSysDpi                      DWORD                           ADE_DPI_DEFAULT ;System DPI
AdeApi_pGetDpiForWindow         PAdeGetDpiForWindowProc         NULL
AdeApi_pGetSystemMetricsForDpi  PAdeGetSystemMetricsForDpiProc  NULL
AdeApi_pSysParamsInfoForDpi     PAdeSysParamsInfoForDpiProc     NULL
hAdeStatusFont                  HFONT                           0   ;Statusbar font (not system DPI)
hAdeToolbarFont                 HFONT                           0   ;Toolbar font of dAdeDpi
dAdeDpiBusy                     DWORD                           FALSE ;Application.OnDpiChanged runs
;GetProcAddress always expects ANSI strings, also in a UNICODE build
szAdeGetDpiForWindow            db "GetDpiForWindow", 0
szAdeGetSystemMetricsForDpi     db "GetSystemMetricsForDpi", 0
szAdeSysParamsInfoForDpi        db "SystemParametersInfoForDpi", 0
ErScaleMetrics proto :POINTER                            ;ADE_EditorResources.inc

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeDpiInit
; Purpose:    Load the DPI functions and set dAdeDpi to the system DPI. Called once, before any
;             font or image list is created (Application.Init).
; Arguments:  None.
; Return:     Nothing.

AdeDpiInit proc uses xbx
  local dDpi:DWORD

  invoke GetModuleHandle, $OfsCStr("user32.dll")
  .if xax != 0
    mov xbx, xax
    invoke GetProcAddress, xbx, addr szAdeGetDpiForWindow
    mov AdeApi_pGetDpiForWindow, xax
    invoke GetProcAddress, xbx, addr szAdeGetSystemMetricsForDpi
    mov AdeApi_pGetSystemMetricsForDpi, xax
    invoke GetProcAddress, xbx, addr szAdeSysParamsInfoForDpi
    mov AdeApi_pSysParamsInfoForDpi, xax
  .endif

  mov xbx, $invoke(GetDC, 0)
  mov dDpi, $32($invoke(GetDeviceCaps, xbx, LOGPIXELSY))
  invoke ReleaseDC, 0, xbx
  mov eax, dDpi
  .if eax == 0
    mov eax, ADE_DPI_DEFAULT
  .endif
  mov dAdeSysDpi, eax
  mov dAdeDpi, eax                                      ;Until the main window exists
  mov dAdeDpiPrev, eax
  ret
AdeDpiInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeDpiOfWnd
; Purpose:    Return the DPI of a window.
; Arguments:  Arg1: Window HANDLE.
; Return:     eax = DPI (96 = 100%). Without GetDpiForWindow the system DPI.

AdeDpiOfWnd proc hWnd:HWND
  .if AdeApi_pGetDpiForWindow != NULL && hWnd != 0
    invoke AdeApi_pGetDpiForWindow, hWnd
    .if eax != 0
      ret
    .endif
  .endif
  mov eax, dAdeSysDpi
  ret
AdeDpiOfWnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeScale
; Purpose:    Scale a pixel value of 96 dpi (100%) to dAdeDpi.
; Arguments:  Arg1: Value at 96 dpi.
; Return:     eax = Scaled value.

AdeScale proc dValue:DWORD
  invoke MulDiv, dValue, dAdeDpi, ADE_DPI_DEFAULT
  ret
AdeScale endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeMetric
; Purpose:    GetSystemMetrics for dAdeDpi.
; Arguments:  Arg1: SM_xxx index.
; Return:     eax = Metric value.

AdeMetric proc dIndex:DWORD
  .if AdeApi_pGetSystemMetricsForDpi != NULL
    invoke AdeApi_pGetSystemMetricsForDpi, dIndex, dAdeDpi
  .else
    invoke GetSystemMetrics, dIndex
  .endif
  ret
AdeMetric endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeLoadCursor
; Purpose:    Load a cursor resource in the cursor size of dAdeDpi.
; Arguments:  Arg1: -> Resource name.
; Return:     xax = HCURSOR (not shared: DestroyCursor) or 0.
; Note:       LoadCursor delivers the size of the system DPI only. The .cur files contain images for
;             32, 40, 48, 56, 64, 80, 96 and 128 pixels; LoadImage selects the best one.

AdeLoadCursor proc pResName:POINTER
  local dSize:DWORD

  mov dSize, $32($invoke(AdeMetric, SM_CXCURSOR))
  invoke LoadImage, hInstance, pResName, IMAGE_CURSOR, dSize, dSize, LR_DEFAULTCOLOR
  ret
AdeLoadCursor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeGetNCM
; Purpose:    SystemParametersInfo(SPI_GETNONCLIENTMETRICS) for dAdeDpi.
; Arguments:  Arg1: -> NONCLIENTMETRICS.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       Without SystemParametersInfoForDpi the font heights of the system DPI are scaled.

AdeGetNCM proc uses xbx pNCM:POINTER
  mov xbx, pNCM
  mov [xbx].NONCLIENTMETRICS.cbSize, sizeof(NONCLIENTMETRICS)
  .if AdeApi_pSysParamsInfoForDpi != NULL
    invoke AdeApi_pSysParamsInfoForDpi, SPI_GETNONCLIENTMETRICS, sizeof(NONCLIENTMETRICS), \
                                        xbx, 0, dAdeDpi
  .else
    invoke SystemParametersInfo, SPI_GETNONCLIENTMETRICS, sizeof(NONCLIENTMETRICS), xbx, 0
    .if eax != FALSE
      mov eax, dAdeDpi
      .if eax != dAdeSysDpi
        invoke MulDiv, [xbx].NONCLIENTMETRICS.lfCaptionFont.lfHeight, dAdeDpi, dAdeSysDpi
        mov [xbx].NONCLIENTMETRICS.lfCaptionFont.lfHeight, eax
        invoke MulDiv, [xbx].NONCLIENTMETRICS.lfSmCaptionFont.lfHeight, dAdeDpi, dAdeSysDpi
        mov [xbx].NONCLIENTMETRICS.lfSmCaptionFont.lfHeight, eax
        invoke MulDiv, [xbx].NONCLIENTMETRICS.lfMenuFont.lfHeight, dAdeDpi, dAdeSysDpi
        mov [xbx].NONCLIENTMETRICS.lfMenuFont.lfHeight, eax
        invoke MulDiv, [xbx].NONCLIENTMETRICS.lfStatusFont.lfHeight, dAdeDpi, dAdeSysDpi
        mov [xbx].NONCLIENTMETRICS.lfStatusFont.lfHeight, eax
        invoke MulDiv, [xbx].NONCLIENTMETRICS.lfMessageFont.lfHeight, dAdeDpi, dAdeSysDpi
        mov [xbx].NONCLIENTMETRICS.lfMessageFont.lfHeight, eax
      .endif
      mov eax, TRUE
    .endif
  .endif
  ret
AdeGetNCM endp

; ==================================================================================================
;    Application helpers (called by Application.Init, Application.OnCreate and
;    Application.DpiApply)
; ==================================================================================================

.const
;Icons of IconImageList (menus and toolbars). The order gives the IDB_xxx indices.
CStr szAppIco00, "ICON_APP"
CStr szAppIco01, "ICON_APP_CHILD"
CStr szAppIco02, "ICON_FILE_NEW"
CStr szAppIco03, "ICON_FILE_OPEN"
CStr szAppIco04, "ICON_FILE_SAVE"
CStr szAppIco05, "ICON_FILE_SAVEAS"
CStr szAppIco06, "ICON_FILE_SAVEALL"
CStr szAppIco07, "ICON_FILE_CLOSE"
CStr szAppIco08, "ICON_FILE_CLOSEALL"
CStr szAppIco09, "ICON_FILE_PAGESETUP"
CStr szAppIco10, "ICON_FILE_PRINTERSETUP"
CStr szAppIco11, "ICON_FILE_PRINT"
CStr szAppIco12, "ICON_FILE_PIN"
CStr szAppIco13, "ICON_FILE_SETUP"
CStr szAppIco14, "ICON_FILE_EXIT"
CStr szAppIco15, "ICON_EDIT_CUT"
CStr szAppIco16, "ICON_EDIT_COPY"
CStr szAppIco17, "ICON_EDIT_PASTE"
CStr szAppIco18, "ICON_EDIT_CLEAR"
CStr szAppIco19, "ICON_EDIT_FIND"
CStr szAppIco20, "ICON_WINDOW_CASCADE"
CStr szAppIco21, "ICON_WINDOW_TILE_HOR"
CStr szAppIco22, "ICON_WINDOW_TILE_VER"
CStr szAppIco23, "ICON_WINDOW_ARRANGE"
CStr szAppIco24, "ICON_WINDOW_NEXT"
CStr szAppIco25, "ICON_WINDOW_PREV"
CStr szAppIco26, "ICON_WINDOW_ZOOMIN"
CStr szAppIco27, "ICON_WINDOW_ZOOMOUT"
CStr szAppIco28, "ICON_HELP_HELP"
CStr szAppIco29, "ICON_HELP_ABOUT"
CStr szAppIco30, "ICON_EDIT_UNDO"
CStr szAppIco31, "ICON_EDIT_REDO"
CStr szAppIco32, "ICON_EDIT_INDENT"
CStr szAppIco33, "ICON_EDIT_OUTDENT"
CStr szAppIco34, "ICON_EDIT_COMMENT"
CStr szAppIco35, "ICON_EDIT_UNCOMMENT"
CStr szAppIco36, "ICON_VIEW_OUTPUT"
CStr szAppIco37, "ICON_EDIT_ALIGN_ADD"
CStr szAppIco38, "ICON_EDIT_ALIGN_DEL"
CStr szAppIco39, "ICON_HELP_SYSINFO"

AppIconNames    POINTER   offset szAppIco00, offset szAppIco01, offset szAppIco02, offset szAppIco03
                POINTER   offset szAppIco04, offset szAppIco05, offset szAppIco06, offset szAppIco07
                POINTER   offset szAppIco08, offset szAppIco09, offset szAppIco10, offset szAppIco11
                POINTER   offset szAppIco12, offset szAppIco13, offset szAppIco14, offset szAppIco15
                POINTER   offset szAppIco16, offset szAppIco17, offset szAppIco18, offset szAppIco19
                POINTER   offset szAppIco20, offset szAppIco21, offset szAppIco22, offset szAppIco23
                POINTER   offset szAppIco24, offset szAppIco25, offset szAppIco26, offset szAppIco27
                POINTER   offset szAppIco28, offset szAppIco29, offset szAppIco30, offset szAppIco31
                POINTER   offset szAppIco32, offset szAppIco33, offset szAppIco34, offset szAppIco35
                POINTER   offset szAppIco36, offset szAppIco37, offset szAppIco38, offset szAppIco39
APP_ICON_COUNT  equ       40                ;Entries of AppIconNames

.data?
;Copy of AppStatusbar with the part widths scaled to dAdeDpi (Statusbar keeps the pointer)
AppStatusbarScaled  BYTE  (sizeof(DEF_STATUSBAR) + APP_SB_PARTS*sizeof(DEF_STATUSBAR_PART)) dup (?)

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  AppIconsLoad
; Purpose:    (Re)load the menu and toolbar icons in the size of dAdeDpi. The image list keeps its
;             HANDLE (ImageList_SetIconSize), so the toolbars and XMenu keep using it.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppIconsLoad proc uses xbx xdi xsi pApp:POINTER
  local pName:POINTER

  mov xsi, pApp
  lea xbx, [xsi].$Obj(Application).IconImageList
  invoke AdeScale, APP_ICON_SIZE
  invoke ImageList_SetIconSize, [xbx].$Obj(MaskedImageList).hImageList, eax, eax  ;Removes all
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
; Procedure:  AppRebarBkgnd
; Purpose:    Paint the background of the rebar into a DC, so that a toolbar gets exactly the
;             same background as the band it sits on.
; Arguments:  Arg1: -> Application.
;             Arg2: DC HANDLE.
;             Arg3: Window HANDLE whose client coordinates the DC uses (toolbar or main window).
; Return:     Nothing.
; Note:       The clip box is first filled with COLOR_BTNFACE (areas outside the rebar, or a rebar
;             that does not erase), then the rebar paints its own part via WM_ERASEBKGND with the
;             viewport origin moved to rebar coordinates.

AppRebarBkgnd proc uses xbx xsi pApp:POINTER, hDC:HDC, hWndFrom:HWND
  local Rct:RECT, Pt:POINT, OldOrg:POINT

  mov xsi, pApp
  invoke GetClipBox, hDC, addr Rct
  invoke GetSysColorBrush, COLOR_BTNFACE
  invoke FillRect, hDC, addr Rct, xax
  mov xbx, [xsi].$Obj(Application).RBar.hWnd
  .if xbx != 0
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
; Procedure:  AppToolbarsDpi
; Purpose:    Adapt the toolbars and their rebar bands to the new icon size (AppIconsLoad).
; Arguments:  Arg1: -> Application.
; Return:     Nothing.
; Note:       The band values are set like Rebar.InsertBand does it.

AppToolbarsDpi proc uses xbx xdi xsi pApp:POINTER
  local RbInfo:REBARBANDINFO, TbSize:POINT, dCount:DWORD, dIndex:DWORD, dIcon:DWORD
  local dPadding:DWORD, dGrip:DWORD, dChevron:DWORD, NCM:NONCLIENTMETRICS, hOldFont:HFONT

  mov xsi, pApp
  ;Toolbar font: message font of dAdeDpi, always a real font. WM_SETFONT NULL would give the
  ;  toolbar the large SYSTEM_FONT (taller buttons).
  m2m hOldFont, hAdeToolbarFont, xax
  invoke AdeGetNCM, addr NCM
  .if eax != FALSE
    invoke CreateFontIndirect, addr NCM.lfMessageFont
    .if xax != 0
      mov hAdeToolbarFont, xax
    .endif
  .endif
  mov dIcon, $32($invoke(AdeScale, APP_ICON_SIZE))
  mov dGrip, $32($invoke(AdeScale, RB_GRIPPERWIDTH + RB_BORDERWIDTH + 2))
  mov dChevron, $32($invoke(AdeScale, RB_CHEVRONWIDTH + 1))
  mov dCount, $32($invoke(SendMessage, [xsi].$Obj(Application).RBar.hWnd, RB_GETBANDCOUNT, 0, 0))
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    mov RbInfo.cbSize, sizeof(REBARBANDINFO)
    mov RbInfo.fMask, RBBIM_CHILD
    m2z RbInfo.hwndChild
    invoke SendMessage, [xsi].$Obj(Application).RBar.hWnd, RB_GETBANDINFO, dIndex, addr RbInfo
    mov xdi, RbInfo.hwndChild
    .if eax != FALSE && xdi != 0
      ;Toolbar font of the current DPI (AppStatusbarFont, 0 = default font at the system DPI).
      ;  The toolbar keeps the font of its creation DPI, and its minimum button height follows
      ;  that font: after a DPI change one toolbar stayed taller than the others.
      .if hAdeToolbarFont != 0
        invoke SendMessage, xdi, WM_SETFONT, hAdeToolbarFont, FALSE
      .endif
      ;Toolbar: image list again (new image size), bitmap and button size
      invoke SendMessage, xdi, TB_SETIMAGELIST, 0, [xsi].$Obj(Application).IconImageList.hImageList
      mov eax, dIcon
      mov ecx, eax
      shl ecx, 16
      or eax, ecx                                       ;MAKELONG(cx, cy)
      invoke SendMessage, xdi, TB_SETBITMAPSIZE, 0, xax
      mov dPadding, $32($invoke(SendMessage, xdi, TB_GETPADDING, 0, 0))
      movzx eax, WORD ptr dPadding                      ;Horizontal padding
      add eax, dIcon
      movzx ecx, WORD ptr dPadding + 2                  ;Vertical padding
      add ecx, dIcon
      shl ecx, 16
      or eax, ecx
      invoke SendMessage, xdi, TB_SETBUTTONSIZE, 0, xax
      invoke SendMessage, xdi, TB_AUTOSIZE, 0, 0
      invoke SendMessage, xdi, TB_GETMAXSIZE, 0, addr TbSize

      ;Band
      mov RbInfo.fMask, RBBIM_IDEALSIZE or RBBIM_SIZE or RBBIM_CHILDSIZE or RBBIM_LPARAM
      mov eax, TbSize.x
      mov RbInfo.lParam, xax                            ;Child width
      add eax, dGrip
      mov RbInfo.cx_, eax                               ;Complete band width
      m2z RbInfo.cxMinChild
      sub eax, dChevron
      mov RbInfo.cxIdeal, eax
      m2m RbInfo.cyChild, TbSize.y, edx
      mov RbInfo.cyMaxChild, 0FFFFFFFFh                 ;No limit
      m2m RbInfo.cyMinChild, TbSize.y, edx
      invoke SendMessage, [xsi].$Obj(Application).RBar.hWnd, RB_SETBANDINFO, dIndex, addr RbInfo
    .endif
    inc dIndex
  .endw
  mov xax, hOldFont
  .if xax != 0 && xax != hAdeToolbarFont
    invoke DeleteObject, xax                            ;No longer used by any toolbar
  .endif
  ret
AppToolbarsDpi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppStatusbarScale
; Purpose:    Fill AppStatusbarScaled with the part widths of AppStatusbar scaled to dAdeDpi.
; Arguments:  None.
; Return:     Nothing.
; Note:       Widths up to 2 have a special meaning (-2 = disappears, 2 = minimal) and are kept.

AppStatusbarScale proc uses xbx xdi
  invoke MemClone, addr AppStatusbarScaled, addr AppStatusbar, \
                   sizeof(DEF_STATUSBAR) + APP_SB_PARTS*sizeof(DEF_STATUSBAR_PART)
  lea xbx, AppStatusbarScaled
  mov edi, [xbx].DEF_STATUSBAR.dCount
  add xbx, sizeof(DEF_STATUSBAR)
  .while edi != 0
    mov eax, [xbx].DEF_STATUSBAR_PART.dMaxWidth
    .if SDWORD ptr eax > 2
      invoke AdeScale, eax
      mov [xbx].DEF_STATUSBAR_PART.dMaxWidth, eax
    .endif
    mov eax, [xbx].DEF_STATUSBAR_PART.dMinWidth
    .if SDWORD ptr eax > 2
      invoke AdeScale, eax
      mov [xbx].DEF_STATUSBAR_PART.dMinWidth, eax
    .endif
    add xbx, sizeof(DEF_STATUSBAR_PART)
    dec edi
  .endw
  ret
AppStatusbarScale endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppStatusbarFont
; Purpose:    Set the statusbar font for dAdeDpi. At the system DPI the control keeps its default
;             font, so nothing changes on a single monitor setup.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppStatusbarFont proc uses xbx xsi pApp:POINTER
  local NCM:NONCLIENTMETRICS

  mov xsi, pApp
  mov xbx, hAdeStatusFont                               ;Previous font
  xor eax, eax
  mov ecx, dAdeDpi
  .if ecx != dAdeSysDpi
    invoke AdeGetNCM, addr NCM
    .if eax != FALSE
      invoke CreateFontIndirect, addr NCM.lfStatusFont
    .endif
  .endif
  mov hAdeStatusFont, xax
  invoke SendMessage, [xsi].$Obj(Application).SBar.hWnd, WM_SETFONT, hAdeStatusFont, TRUE
  .if xbx != 0
    invoke DeleteObject, xbx
  .endif
  ret
AppStatusbarFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMdiChildDpi
; Purpose:    EnumChildWindows callback of AppMdiChildrenDpi.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: MDI client window HANDLE.
; Return:     eax = TRUE to continue.

AppMdiChildDpi proc uses xbx hWnd:HWND, hClient:XWORD
  local Rct:RECT, dWidth:DWORD, dHeight:DWORD

  invoke GetParent, hWnd
  .if xax == hClient                                    ;Only the MDI children
    ;Frame metrics and caption fonts of the new DPI
    invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      OCall xbx::Window.RecalcFrame
    .endif
    ;Position and size of a restored child scale with the DPI
    invoke IsZoomed, hWnd
    mov ebx, eax
    invoke IsIconic, hWnd
    .if eax == FALSE && ebx == FALSE
      invoke GetWindowRect, hWnd, addr Rct
      invoke MapWindowPoints, 0, hClient, addr Rct, 2
      mov eax, Rct.right
      sub eax, Rct.left
      mov dWidth, $32($invoke(MulDiv, eax, dAdeDpi, dAdeDpiPrev))
      mov eax, Rct.bottom
      sub eax, Rct.top
      mov dHeight, $32($invoke(MulDiv, eax, dAdeDpi, dAdeDpiPrev))
      mov Rct.left, $32($invoke(MulDiv, Rct.left, dAdeDpi, dAdeDpiPrev))
      mov Rct.top, $32($invoke(MulDiv, Rct.top, dAdeDpi, dAdeDpiPrev))
      invoke SetWindowPos, hWnd, NULL, Rct.left, Rct.top, dWidth, dHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_FRAMECHANGED
    .endif
  .endif
  mov eax, TRUE
  ret
AppMdiChildDpi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMdiChildrenDpi
; Purpose:    Adapt the MDI child windows to a DPI change (dAdeDpiPrev => dAdeDpi).
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppMdiChildrenDpi proc pApp:POINTER
  local hClient:HWND

  mov xax, pApp
  mov xcx, [xax].$Obj(Application).pClientWnd
  .if xcx != NULL
    m2m hClient, [xcx].$Obj(ClientWnd).hWnd, xdx
    invoke EnumChildWindows, hClient, offset AppMdiChildDpi, hClient
  .endif
  ret
AppMdiChildrenDpi endp

; ==================================================================================================
;    Debug log of the DPI handling (ADE_DPI_LOG = TRUE): ADE_Dpi.log next to ADE.exe
; ==================================================================================================

ADE_DPI_LOG         equ   FALSE                         ;FALSE: no log code at all

if ADE_DPI_LOG
.data?
cAdeDpiLogPath      CHRA  MAX_PATH dup (?)
cAdeDpiLogLine      CHRA  512 dup (?)
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeDpiLogWrite
; Purpose:    Append cAdeDpiLogLine (ANSI, zero terminated) to ADE_Dpi.log.
; Arguments:  None.
; Return:     Nothing.

AdeDpiLogWrite proc uses xbx
  local dWritten:DWORD

  .if cAdeDpiLogPath == 0
    invoke GetModuleFileNameA, 0, addr cAdeDpiLogPath, MAX_PATH - 16
    lea xbx, cAdeDpiLogPath
    xor ecx, ecx                                        ;Position after the last "\"
    xor edx, edx
    .while BYTE ptr [xbx + xdx] != 0
      .if BYTE ptr [xbx + xdx] == 5Ch                   ;"\"
        lea ecx, [edx + 1]
      .endif
      inc edx
    .endw
    add xbx, xcx
    invoke lstrcpyA, xbx, $OfsCStrA("ADE_Dpi.log")
  .endif
  invoke CreateFileA, addr cAdeDpiLogPath, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, \
                      OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL
  .if xax != INVALID_HANDLE_VALUE
    mov xbx, xax
    invoke lstrlenA, addr cAdeDpiLogLine
    invoke WriteFile, xbx, addr cAdeDpiLogLine, eax, addr dWritten, NULL
    invoke CloseHandle, xbx
  .endif
  ret
AdeDpiLogWrite endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeDpiLogState
; Purpose:    Log the DPI and geometry state of the main window.
; Arguments:  Arg1: -> Application.
;             Arg2: -> ANSI tag (step name).
; Return:     Nothing.

AdeDpiLogState proc uses xbx xdi xsi pApp:POINTER, pTag:POINTER
  local WRct:RECT, CRct:RECT, RRct:RECT, hRgn:HRGN, dRgnType:DWORD, dWndDpi:DWORD

  mov xsi, pApp
  mov xdi, [xsi].$Obj(Application).hWnd
  invoke AdeDpiOfWnd, xdi
  mov dWndDpi, eax
  invoke GetWindowRect, xdi, addr WRct
  invoke GetClientRect, xdi, addr CRct
  invoke MemZero, addr RRct, sizeof(RECT)
  mov hRgn, $invoke(CreateRectRgn, 0, 0, 0, 0)
  invoke GetWindowRgn, xdi, hRgn
  mov dRgnType, eax                                     ;0 = no window region
  invoke GetRgnBox, hRgn, addr RRct
  invoke DeleteObject, hRgn
  invoke wsprintfA, addr cAdeDpiLogLine, \
         $OfsCStrA("%-24s ade=%u prev=%u wnd=%u busy=%u W=(%d,%d,%d,%d) C=(%d,%d) Rgn=%u(%d,%d,%d,%d) M=(%d,%d,%d,%d) Theme=%u", 13, 10), \
         pTag, dAdeDpi, dAdeDpiPrev, dWndDpi, dAdeDpiBusy, \
         WRct.left, WRct.top, WRct.right, WRct.bottom, CRct.right, CRct.bottom, \
         dRgnType, RRct.left, RRct.top, RRct.right, RRct.bottom, \
         [xsi].$Obj(Application).NCMargin.left, [xsi].$Obj(Application).NCMargin.top, \
         [xsi].$Obj(Application).NCMargin.right, [xsi].$Obj(Application).NCMargin.bottom, \
         [xsi].$Obj(Application).pNCTheme
  invoke AdeDpiLogWrite
  ret
AdeDpiLogState endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeDpiLogMsg
; Purpose:    Log a WM_DPICHANGED message.
; Arguments:  Arg1: wParam.
;             Arg2: -> Suggested RECT.
; Return:     Nothing.

AdeDpiLogMsg proc uses xbx dWParam:DWORD, pRect:POINTER
  local dLogDpiX:DWORD, dLogDpiY:DWORD

  movzx eax, WORD ptr dWParam
  mov dLogDpiX, eax
  movzx eax, WORD ptr dWParam + 2
  mov dLogDpiY, eax
  mov xbx, pRect
  invoke wsprintfA, addr cAdeDpiLogLine, \
         $OfsCStrA("WM_DPICHANGED            x=%u y=%u suggested=(%d,%d,%d,%d)", 13, 10), \
         dLogDpiX, dLogDpiY, \
         [xbx].RECT.left, [xbx].RECT.top, [xbx].RECT.right, [xbx].RECT.bottom
  invoke AdeDpiLogWrite
  ret
AdeDpiLogMsg endp

DpiLogState macro Tag:req
  invoke AdeDpiLogState, xsi, $OfsCStrA(Tag)
endm
else
DpiLogState macro Tag:req
endm
endif
