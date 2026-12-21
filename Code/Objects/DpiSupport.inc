; ==================================================================================================
; Title:      DpiSupport.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm per monitor DPI helper procedures shared by the GUI objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Usage: include this file inside the "if IMPLEMENT" block of an object file:
;                 % include &ObjPath&DpiSupport.inc
;             The procedures are PRIVATE, so every object library module gets its own copy and the
;             linker never sees duplicate symbols. The guard keeps a single copy when several
;             objects are compiled from source into the same module (MakeObjects).
;             GetDpiForWindow, GetSystemMetricsForDpi and SystemParametersInfoForDpi (Windows 10
;             1607+) are loaded dynamically. Without them the system DPI is used, which is also
;             the DPI of every window of a process that is not per monitor DPI aware.
;             "96 dpi values" are logical pixels at 100% scaling (USER_DEFAULT_SCREEN_DPI).
;             A child control learns about a DPI change from WM_DPICHANGED_AFTERPARENT (per monitor
;             v2 processes), a top level window from WM_DPICHANGED.
; ==================================================================================================


ifndef DPI_SUPPORT_IMPLEMENTED
DPI_SUPPORT_IMPLEMENTED equ 1

DPI_DEFAULT                     equ   96                ;100% scaling

DpiGetDpiForWindowProc          typedef proto :HWND
PDpiGetDpiForWindowProc         typedef ptr DpiGetDpiForWindowProc
DpiGetSystemMetricsForDpiProc   typedef proto :SDWORD, :DWORD
PDpiGetSystemMetricsForDpiProc  typedef ptr DpiGetSystemMetricsForDpiProc
DpiSysParamsInfoForDpiProc      typedef proto :DWORD, :DWORD, :POINTER, :DWORD, :DWORD
PDpiSysParamsInfoForDpiProc     typedef ptr DpiSysParamsInfoForDpiProc

.data
DpiApi_dLoaded                  DWORD                           FALSE
DpiApi_pGetDpiForWindow         PDpiGetDpiForWindowProc         NULL
DpiApi_pGetSystemMetricsForDpi  PDpiGetSystemMetricsForDpiProc  NULL
DpiApi_pSysParamsInfoForDpi     PDpiSysParamsInfoForDpiProc     NULL

;GetModuleHandleA and GetProcAddress expect ANSI strings in any build.
.const
szDpiUser32                     db "user32.dll", 0
szDpiGetDpiForWindow            db "GetDpiForWindow", 0
szDpiGetSystemMetricsForDpi     db "GetSystemMetricsForDpi", 0
szDpiSysParamsInfoForDpiW       db "SystemParametersInfoForDpi", 0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  DpiApiLoad
; Purpose:    Load the per monitor DPI functions of user32.dll once.
; Arguments:  None.
; Return:     Nothing.

DpiApiLoad proc private uses xbx
  .if DpiApi_dLoaded == FALSE
    mov DpiApi_dLoaded, TRUE
    invoke GetModuleHandleA, offset szDpiUser32
    .if xax != 0
      mov xbx, xax
      invoke GetProcAddress, xbx, offset szDpiGetDpiForWindow
      mov DpiApi_pGetDpiForWindow, xax
      invoke GetProcAddress, xbx, offset szDpiGetSystemMetricsForDpi
      mov DpiApi_pGetSystemMetricsForDpi, xax
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        ;SystemParametersInfoForDpi has only a wide version. The LOGFONTs it returns are LOGFONTW.
        invoke GetProcAddress, xbx, offset szDpiSysParamsInfoForDpiW
        mov DpiApi_pSysParamsInfoForDpi, xax
      endif
    .endif
  .endif
  ret
DpiApiLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiGetSystem
; Purpose:    Return the system DPI (DPI of the primary monitor at sign-in for DPI aware processes,
;             96 for DPI unaware processes).
; Arguments:  None.
; Return:     eax = DPI.

DpiGetSystem proc private uses xbx
  local dDpi:DWORD

  mov xbx, $invoke(GetDC, NULL)
  invoke GetDeviceCaps, xbx, LOGPIXELSY
  mov dDpi, eax
  invoke ReleaseDC, NULL, xbx
  mov eax, dDpi
  .if eax == 0
    mov eax, DPI_DEFAULT
  .endif
  ret
DpiGetSystem endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiGetForWindow
; Purpose:    Return the DPI of a window (the DPI of the monitor it is on for per monitor DPI aware
;             windows).
; Arguments:  Arg1: Window HANDLE. NULL returns the system DPI.
; Return:     eax = DPI.

DpiGetForWindow proc private hWnd:HWND
  invoke DpiApiLoad
  .if DpiApi_pGetDpiForWindow != NULL && hWnd != 0
    invoke DpiApi_pGetDpiForWindow, hWnd
    .if eax != 0
      ret
    .endif
  .endif
  invoke DpiGetSystem
  ret
DpiGetForWindow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiScale
; Purpose:    Scale a 96 dpi value to a DPI (rounded, the sign is kept).
; Arguments:  Arg1: Value at 96 dpi.
;             Arg2: Target DPI.
; Return:     eax = Scaled value.

DpiScale proc private sdValue:SDWORD, dDpi:DWORD
  invoke MulDiv, sdValue, dDpi, DPI_DEFAULT
  ret
DpiScale endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiRescale
; Purpose:    Convert a value from one DPI to another (rounded, the sign is kept).
; Arguments:  Arg1: Value at the source DPI.
;             Arg2: Source DPI.
;             Arg3: Target DPI.
; Return:     eax = Converted value.

DpiRescale proc private sdValue:SDWORD, dFromDpi:DWORD, dToDpi:DWORD
  mov eax, sdValue
  mov ecx, dFromDpi
  .if ecx != 0 && ecx != dToDpi
    invoke MulDiv, sdValue, dToDpi, dFromDpi
  .endif
  ret
DpiRescale endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiFontHeight
; Purpose:    Return the LOGFONT.lfHeight of a font size in points at a DPI.
; Arguments:  Arg1: Font size in points.
;             Arg2: DPI.
; Return:     eax = Negative character height in pixels.

DpiFontHeight proc private dPoints:DWORD, dDpi:DWORD
  invoke MulDiv, dPoints, dDpi, -72
  ret
DpiFontHeight endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiGetSystemMetric
; Purpose:    GetSystemMetrics for a DPI.
; Arguments:  Arg1: SM_xxx index.
;             Arg2: DPI.
; Return:     eax = Metric value.

DpiGetSystemMetric proc private sdIndex:SDWORD, dDpi:DWORD
  local dValue:DWORD

  invoke DpiApiLoad
  .if DpiApi_pGetSystemMetricsForDpi != NULL
    invoke DpiApi_pGetSystemMetricsForDpi, sdIndex, dDpi
  .else
    mov dValue, $32($invoke(GetSystemMetrics, sdIndex))
    invoke DpiGetSystem
    invoke DpiRescale, dValue, eax, dDpi
  .endif
  ret
DpiGetSystemMetric endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiGetMessageFont
; Purpose:    Return the LOGFONT of the system message font (the font of dialogs and controls) for
;             a DPI.
; Arguments:  Arg1: -> LOGFONT.
;             Arg2: DPI.
; Return:     Nothing.

DpiGetMessageFont proc private uses xbx xdi pLogFont:POINTER, dDpi:DWORD
  local NCM:NONCLIENTMETRICS

  invoke DpiApiLoad
  lea xbx, NCM
  mov [xbx].NONCLIENTMETRICS.cbSize, sizeof(NONCLIENTMETRICS)
  xor edi, edi                                          ;edi = TRUE if the font has the DPI
  .if DpiApi_pSysParamsInfoForDpi != NULL
    invoke DpiApi_pSysParamsInfoForDpi, SPI_GETNONCLIENTMETRICS, sizeof(NONCLIENTMETRICS), xbx, \
                                        0, dDpi
    mov edi, eax
  .endif
  .if edi == FALSE
    invoke SystemParametersInfo, SPI_GETNONCLIENTMETRICS, sizeof(NONCLIENTMETRICS), xbx, 0
    .if eax != FALSE
      invoke DpiGetSystem
      invoke DpiRescale, [xbx].NONCLIENTMETRICS.lfMessageFont.lfHeight, eax, dDpi
      mov [xbx].NONCLIENTMETRICS.lfMessageFont.lfHeight, eax
      m2z [xbx].NONCLIENTMETRICS.lfMessageFont.lfWidth
    .else
      ;Last resort: DEFAULT_GUI_FONT, which has the size of the system DPI
      invoke GetStockObject, DEFAULT_GUI_FONT
      mov xdi, xax                                      ;32 bit: addr [xbx] uses eax
      invoke GetObject, xdi, sizeof(LOGFONT), addr [xbx].NONCLIENTMETRICS.lfMessageFont
      invoke DpiGetSystem
      invoke DpiRescale, [xbx].NONCLIENTMETRICS.lfMessageFont.lfHeight, eax, dDpi
      mov [xbx].NONCLIENTMETRICS.lfMessageFont.lfHeight, eax
      m2z [xbx].NONCLIENTMETRICS.lfMessageFont.lfWidth
    .endif
  .endif
  invoke MemClone, pLogFont, addr [xbx].NONCLIENTMETRICS.lfMessageFont, sizeof(LOGFONT)
  ret
DpiGetMessageFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DpiCreateFontLike
; Purpose:    Create a copy of a font with the character size converted to another DPI.
; Arguments:  Arg1: Source font HANDLE. NULL = DEFAULT_GUI_FONT.
;             Arg2: DPI the source font was made for.
;             Arg3: Target DPI.
; Return:     xax = New font HANDLE (DeleteObject) or NULL.

DpiCreateFontLike proc private hFont:HFONT, dFromDpi:DWORD, dToDpi:DWORD
  local LogFnt:LOGFONT

  .if hFont == NULL
    mov hFont, $invoke(GetStockObject, DEFAULT_GUI_FONT)
  .endif
  invoke GetObject, hFont, sizeof(LOGFONT), addr LogFnt
  .if eax == 0
    xor eax, eax
    ret
  .endif
  invoke DpiRescale, LogFnt.lfHeight, dFromDpi, dToDpi
  mov LogFnt.lfHeight, eax
  invoke DpiRescale, LogFnt.lfWidth, dFromDpi, dToDpi
  mov LogFnt.lfWidth, eax
  invoke CreateFontIndirect, addr LogFnt
  ret
DpiCreateFontLike endp

endif
