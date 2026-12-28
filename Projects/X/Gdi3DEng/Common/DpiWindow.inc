; ==================================================================================================
; Title:      DpiWindow.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    Procedures for a main window that follows the scaling of its monitor (per monitor DPI
;             awareness, version 2). Shared by Canyon3D, DiskView3D, Hover3D and Maze3D.
; Notes:      Version 1.0.0, December 2026
;               - First release.
;             - The program needs the manifest MFT\Manifest_Invoker_PMv2.rc.
;             - 96 DPI = 100 %. All sizes given to these procedures are pixels at 96 DPI.
;             - Use in the main window:
;                 - After CreateWindowEx, before ShowWindow: DpiFitWindow.
;                 - WM_GETMINMAXINFO: DpiMinSize.
;                 - WM_DPICHANGED: DpiFollow.
;                 - Full screen: DpiRestoreWindow in place of SetWindowPlacement.
; ==================================================================================================


% include &ObjPath&DpiSupport.inc

DPI_TEXT_LINES      equ   45                            ;Picture height/45 = text unit, 16 at 720 pixels
DPI_TEXT_MIN        equ   12                            ;Smallest text unit that can be read
DPI_FRAME_X         equ   16                            ;Width of the window frame, both sides
DPI_FRAME_Y         equ   59                            ;Height of the frame, the title and the menu

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  DpiFitWindow
; Purpose:    Give a new window its start size, in the middle of its monitor.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Width of the client area.
;             Arg3: Height of the client area.
; Return:     Nothing.
; Note:       A window that is too large for the monitor gets the size of the work area.

DpiFitWindow proc uses xbx xdi hWnd:HWND, dSizeX:DWORD, dSizeY:DWORD
  local RctWindow:RECT, RctClient:RECT, Mi:MONITORINFO, hMonitor:HANDLE, dDpi:DWORD
  local sdWidth:SDWORD, sdHeight:SDWORD, sdLeft:SDWORD, sdTop:SDWORD

  mov dDpi, $32($invoke(DpiGetForWindow, hWnd))
  invoke GetWindowRect, hWnd, addr RctWindow
  invoke GetClientRect, hWnd, addr RctClient
  mov hMonitor, $invoke(MonitorFromWindow, hWnd, MONITOR_DEFAULTTONEAREST)
  mov Mi.cbSize, sizeof MONITORINFO
  invoke GetMonitorInfo, hMonitor, addr Mi

  ;Client area + frame, title and menu, which already have the DPI of the window
  mov ebx, $32($invoke(DpiScale, dSizeX, dDpi))
  add ebx, RctWindow.right
  sub ebx, RctWindow.left
  sub ebx, RctClient.right
  mov edi, $32($invoke(DpiScale, dSizeY, dDpi))
  add edi, RctWindow.bottom
  sub edi, RctWindow.top
  sub edi, RctClient.bottom
  mov eax, Mi.rcWork.right
  sub eax, Mi.rcWork.left
  .if SDWORD ptr ebx > eax
    mov ebx, eax
  .endif
  mov eax, Mi.rcWork.bottom
  sub eax, Mi.rcWork.top
  .if SDWORD ptr edi > eax
    mov edi, eax
  .endif
  mov sdWidth, ebx
  mov sdHeight, edi

  ;Middle of the monitor, but not behind the taskbar
  mov eax, Mi.rcMonitor.left
  add eax, Mi.rcMonitor.right
  sub eax, ebx
  sar eax, 1
  mov ecx, Mi.rcWork.right
  sub ecx, ebx
  .if SDWORD ptr eax > ecx
    mov eax, ecx
  .endif
  .if SDWORD ptr eax < Mi.rcWork.left
    mov eax, Mi.rcWork.left
  .endif
  mov sdLeft, eax
  mov eax, Mi.rcMonitor.top
  add eax, Mi.rcMonitor.bottom
  sub eax, edi
  sar eax, 1
  mov ecx, Mi.rcWork.bottom
  sub ecx, edi
  .if SDWORD ptr eax > ecx
    mov eax, ecx
  .endif
  .if SDWORD ptr eax < Mi.rcWork.top
    mov eax, Mi.rcWork.top
  .endif
  mov sdTop, eax
  invoke SetWindowPos, hWnd, NULL, sdLeft, sdTop, sdWidth, sdHeight, \
                       SWP_NOZORDER or SWP_NOOWNERZORDER or SWP_NOACTIVATE
  ret
DpiFitWindow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiFollow
; Purpose:    WM_DPICHANGED: change the size of the window.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: lParam of the message, -> RECT with the place that Windows suggests.
;             Arg3: TRUE: the window fills the screen and shall do it on the new monitor too.
; Return:     Nothing.

DpiFollow proc uses xbx hWnd:HWND, pPlace:POINTER, bFull:DWORD
  local Mi:MONITORINFO, hMonitor:HANDLE, sdWidth:SDWORD, sdHeight:SDWORD

  mov xbx, pPlace
  .if bFull != FALSE
    mov hMonitor, $invoke(MonitorFromRect, xbx, MONITOR_DEFAULTTONEAREST)
    mov Mi.cbSize, sizeof MONITORINFO
    invoke GetMonitorInfo, hMonitor, addr Mi
    lea xbx, Mi.rcMonitor
  .endif
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov sdWidth, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov sdHeight, eax
  invoke SetWindowPos, hWnd, NULL, [xbx].RECT.left, [xbx].RECT.top, sdWidth, sdHeight, \
                       SWP_NOZORDER or SWP_NOOWNERZORDER or SWP_NOACTIVATE
  ret
DpiFollow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiMinSize
; Purpose:    WM_GETMINMAXINFO: set the smallest size of the window.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: lParam of the message, -> MINMAXINFO.
;             Arg3: Width of the window.
;             Arg4: Height of the window.
; Return:     Nothing.
; Note:       The window always fits into the work area of the monitor.

DpiMinSize proc uses xbx xdi hWnd:HWND, pMinMax:POINTER, dSizeX:DWORD, dSizeY:DWORD
  local Mi:MONITORINFO, hMonitor:HANDLE, dDpi:DWORD

  mov dDpi, $32($invoke(DpiGetForWindow, hWnd))
  mov ebx, $32($invoke(DpiScale, dSizeX, dDpi))
  mov edi, $32($invoke(DpiScale, dSizeY, dDpi))
  mov hMonitor, $invoke(MonitorFromWindow, hWnd, MONITOR_DEFAULTTONEAREST)
  mov Mi.cbSize, sizeof MONITORINFO
  invoke GetMonitorInfo, hMonitor, addr Mi
  .if eax != FALSE
    mov eax, Mi.rcWork.right
    sub eax, Mi.rcWork.left
    .if SDWORD ptr ebx > eax
      mov ebx, eax
    .endif
    mov eax, Mi.rcWork.bottom
    sub eax, Mi.rcWork.top
    .if SDWORD ptr edi > eax
      mov edi, eax
    .endif
  .endif
  mov xcx, pMinMax
  mov [xcx].MINMAXINFO.ptMinTrackSize.x, ebx
  mov [xcx].MINMAXINFO.ptMinTrackSize.y, edi
  ret
DpiMinSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiRestoreWindow
; Purpose:    Give a window its old place after full screen.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> WINDOWPLACEMENT.
;             Arg3: DPI of the window when the place was saved.
; Return:     Nothing.
; Note:       The window may have moved to another monitor meanwhile. The caller must ignore the size
;             suggested by WM_DPICHANGED during this call.

DpiRestoreWindow proc uses xbx xdi hWnd:HWND, pPlacement:POINTER, dOldDpi:DWORD
  mov xbx, pPlacement
  invoke SetWindowPlacement, hWnd, xbx
  mov edi, $32($invoke(DpiGetForWindow, hWnd))
  .if edi != dOldDpi                                    ;The scaling of the monitor was changed
    mov eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.right
    sub eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.left
    invoke MulDiv, eax, edi, dOldDpi
    add eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.left
    mov [xbx].WINDOWPLACEMENT.rcNormalPosition.right, eax
    mov eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.bottom
    sub eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.top
    invoke MulDiv, eax, edi, dOldDpi
    add eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.top
    mov [xbx].WINDOWPLACEMENT.rcNormalPosition.bottom, eax
    invoke SetWindowPlacement, hWnd, xbx
  .endif
  ret
DpiRestoreWindow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiTextUnit
; Purpose:    Calculate the unit for the size of the texts: 16 at a picture height of 720 pixels.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Width of the picture in pixels.
;             Arg3: Height of the picture in pixels.
;             Arg4: Smallest width of the window, see DpiMinSize.
;             Arg5: Smallest height of the window.
; Return:     eax = unit.
; Note:       The texts grow with the picture. In a small window they keep a size that can be read,
;             which follows the DPI as long as the layout has a place.

DpiTextUnit proc uses xbx xdi hWnd:HWND, dSizeX:DWORD, dSizeY:DWORD, dMinX:DWORD, dMinY:DWORD
  mov ebx, $32($invoke(DpiGetForWindow, hWnd))
  mov edi, $32($invoke(DpiScale, DPI_TEXT_MIN, ebx))
  mov ebx, dMinX
  sub ebx, DPI_FRAME_X
  invoke MulDiv, dSizeX, DPI_TEXT_MIN, ebx
  .if edi > eax
    mov edi, eax
  .endif
  mov ebx, dMinY
  sub ebx, DPI_FRAME_Y
  invoke MulDiv, dSizeY, DPI_TEXT_MIN, ebx
  .if edi > eax
    mov edi, eax
  .endif
  .if edi < DPI_TEXT_MIN
    mov edi, DPI_TEXT_MIN
  .endif
  mov eax, dSizeY
  xor edx, edx
  mov ecx, DPI_TEXT_LINES
  div ecx
  .if eax < edi
    mov eax, edi
  .endif
  ret
DpiTextUnit endp
