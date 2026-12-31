; ==================================================================================================
; Title:      RibbonApp_Theme.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application: light and dark colors.
; Notes:      - The ribbon has a dark mode since Windows 10 version 1809, but its properties are not
;               documented: UI_PKEY_DarkModeRibbon and UI_PKEY_ApplicationButtonColor. On older
;               systems the ribbon refuses them and everything stays light.
;             - The RichEdit control draws text without an own color always with the system color
;               COLOR_WINDOWTEXT, also on a dark background. Therefore its import of GetSysColor is
;               replaced by TextSysColor. The document is not changed. If this is not possible, the
;               text keeps its light background.
;             - The edit fields of the ribbon are RichEdit controls too and must keep their colors.
;               That's why TextSysColor returns the dark colors only while the text is painted.
; ==================================================================================================


DARK_BACKGROUND               equ   00202020h           ;Colors of the views
DARK_TEXT                     equ   00E6E6E6h

DWMWA_DARK_MODE_1809          equ   19                  ;Before Windows 10 version 2004

.const
align @WordSize
DEFINE_UIPROPERTYKEY UI_PKEY_ApplicationButtonColor,  VT_UI4,   2003
DEFINE_UIPROPERTYKEY UI_PKEY_DarkModeRibbon,          VT_BOOL,  2004

r8HslOffset   REAL8   257.7                             ;Brightness of the ribbon colors:
r8HslFactor   REAL8   149.9                             ;  257.7 + 149.9*ln(Luminance)
r8HlsMax      REAL8   240.0                             ;Range of ColorRGBToHLS

.data
dThemeIsDark  DWORD   FALSE                             ;Used by ThemeSysColor
dTextPainting DWORD   FALSE                             ;Used by TextSysColor

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ThemeSysColor
; Purpose:    Same as GetSysColor, but with the dark colors for windows and their text.
; Arguments:  Arg1: COLOR_xxx.
; Return:     eax = COLORREF.

ThemeSysColor proc dIndex:DWORD
  .if dThemeIsDark != FALSE && dIndex == COLOR_WINDOW
    mov eax, DARK_BACKGROUND
  .elseif dThemeIsDark != FALSE && dIndex == COLOR_WINDOWTEXT
    mov eax, DARK_TEXT
  .else
    invoke GetSysColor, dIndex
  .endif
  ret
ThemeSysColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TextSysColor
; Purpose:    Replacement of GetSysColor for all RichEdit controls of this process.
; Arguments:  Arg1: COLOR_xxx.
; Return:     eax = COLORREF.

TextSysColor proc dIndex:DWORD
  .if dTextPainting != FALSE
    invoke ThemeSysColor, dIndex
  .else
    invoke GetSysColor, dIndex
  .endif
  ret
TextSysColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TextSubclassProc
; Purpose:    Subclass procedure of the text control. Marks the time while it is painted.
; Arguments:  See SUBCLASSPROC.
; Return:     xax = Result of the message.

TextSubclassProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, \
                      xSubclassID:XWORD, xRefData:XWORD
  .if uMsg == WM_PAINT
    mov dTextPainting, TRUE
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    m2z dTextPainting
  .else
    .if uMsg == WM_NCDESTROY
      invoke RemoveWindowSubclass, hWnd, offset TextSubclassProc, xSubclassID
    .endif
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  .endif
  ret
TextSubclassProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ReplaceDelayImport
; Purpose:    Replace a function in the delay load import table of a module of this process.
; Arguments:  Arg1: Module HANDLE.
;             Arg2: -> ANSI function name.
;             Arg3: -> New function.
; Return:     eax = TRUE if succeeded, FALSE if the module doesn't import this function.

ReplaceDelayImport proc uses xbx xdi xsi hModule:HANDLE, pFuncName:PSTRINGA, pNewFunc:POINTER
  local dOldProtect:DWORD, fDone:DWORD

  m2z fDone
  mov xbx, hModule
  mov ecx, [xbx].IMAGE_DOS_HEADER.e_lfanew
  mov ecx, [xbx + xcx].IMAGE_NT_HEADERS.OptionalHeader.DataDirectory[ \
           IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT*sizeof(IMAGE_DATA_DIRECTORY)].VirtualAddress
  .if ecx != 0
    lea xdi, [xbx + xcx]                                ;xdi -> IMAGE_DELAYLOAD_DESCRIPTOR
    .while [xdi].IMAGE_DELAYLOAD_DESCRIPTOR.DllNameRVA != 0
      xor esi, esi                                      ;xsi = Offset in both tables
      .while TRUE
        mov ecx, [xdi].IMAGE_DELAYLOAD_DESCRIPTOR.ImportNameTableRVA
        add xcx, xbx
        mov xax, [xcx + xsi]                            ;RVA of the name or ordinal
        .break .if xax == 0
        test xax, xax
        .if !SIGN?                                      ;The highest bit marks an ordinal
          lea xcx, [xbx + xax].IMAGE_IMPORT_BY_NAME.Name_
          invoke lstrcmpA, xcx, pFuncName
          .if eax == 0
            mov ecx, [xdi].IMAGE_DELAYLOAD_DESCRIPTOR.ImportAddressTableRVA
            add xcx, xbx
            add xsi, xcx                                ;xsi -> Address of the function
            invoke VirtualProtect, xsi, sizeof(POINTER), PAGE_READWRITE, addr dOldProtect
            .if eax != FALSE
              m2m POINTER ptr [xsi], pNewFunc, xax
              invoke VirtualProtect, xsi, sizeof(POINTER), dOldProtect, addr dOldProtect
              mov fDone, TRUE
            .endif
            mov eax, fDone
            ret
          .endif
        .endif
        add xsi, sizeof(POINTER)
      .endw
      add xdi, sizeof(IMAGE_DELAYLOAD_DESCRIPTOR)
    .endw
  .endif
  mov eax, fDone
  ret
ReplaceDelayImport endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ColorToRibbonHSB
; Purpose:    Convert a color to the format of the ribbon colors.
; Arguments:  Arg1: COLORREF.
; Return:     eax = Hue, saturation and brightness in the bytes 0, 1 and 2.

ColorToRibbonHSB proc uses xbx dColor:DWORD
  local wHue:WORD, wLum:WORD, wSat:WORD, sdBright:SDWORD, dLum:DWORD

  invoke ColorRGBToHLS, dColor, addr wHue, addr wLum, addr wSat
  m2z sdBright
  movzx eax, wLum
  mov dLum, eax
  .if eax != 0
    fld r8HslFactor
    fldln2
    fild dLum
    fdiv r8HlsMax
    fyl2x                                               ;ln(Luminance)
    fmul
    fadd r8HslOffset
    fistp sdBright
  .endif
  .if sdBright < 0
    m2z sdBright
  .elseif sdBright > 255
    mov sdBright, 255
  .endif

  mov ebx, sdBright
  shl ebx, 8
  movzx eax, wSat
  mov ecx, 255
  mul ecx
  mov ecx, 240
  div ecx
  mov bl, al
  shl ebx, 8
  movzx eax, wHue
  mov ecx, 255
  mul ecx
  mov ecx, 240
  div ecx
  mov bl, al
  mov eax, ebx
  ret
ColorToRibbonHSB endp


; ==================================================================================================
;    Application implementation: colors
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.ThemeLoad
; Purpose:    Read the chosen theme from the registry.
; Arguments:  None.
; Return:     Nothing.

Method Application.ThemeLoad, uses xsi
  local dTheme:DWORD, dSize:DWORD

  SetObject xsi
  mov dSize, sizeof(dTheme)
  invoke RegGetValue, HKEY_CURRENT_USER, offset szRegKey, offset szRegTheme, RRF_RT_REG_DWORD, \
                      NULL, addr dTheme, addr dSize
  .if eax == ERROR_SUCCESS && dTheme <= THEME_SYSTEM
    m2m [xsi].dTheme, dTheme, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ThemeSet
; Purpose:    Choose a theme.
; Arguments:  Arg1: THEME_xxx.
; Return:     Nothing.

Method Application.ThemeSet, uses xbx xsi, dTheme:DWORD
  SetObject xsi
  m2m [xsi].dTheme, dTheme, eax
  invoke RegSetKeyValue, HKEY_CURRENT_USER, offset szRegKey, offset szRegTheme, REG_DWORD, \
                         addr [xsi].dTheme, sizeof(DWORD)
  OCall xsi.ThemeApply
  mov ebx, IDM_THEMELIGHT
  .repeat
    OCall xsi.Invalidate, ebx, UI_INVALIDATIONS_VALUE, NULL
    inc ebx
  .until ebx > IDM_THEMESYSTEM
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ThemeIsDark
; Purpose:    Find out if dark colors must be used now.
; Arguments:  None.
; Return:     eax = TRUE for dark, FALSE for light colors.

Method Application.ThemeIsDark, uses xsi
  local Contrast:HIGHCONTRAST, dLight:DWORD, dSize:DWORD

  SetObject xsi
  invoke MemZero, addr Contrast, sizeof(Contrast)
  mov Contrast.cbSize, sizeof(Contrast)
  invoke SystemParametersInfo, SPI_GETHIGHCONTRAST, sizeof(Contrast), addr Contrast, 0
  .if Contrast.dwFlags & HCF_HIGHCONTRASTON             ;The user needs the system colors
    xor eax, eax
  .elseif [xsi].dTheme == THEME_SYSTEM
    mov dLight, TRUE
    mov dSize, sizeof(dLight)
    invoke RegGetValue, HKEY_CURRENT_USER, \
                        $OfsCStr("Software\Microsoft\Windows\CurrentVersion\Themes\Personalize"), \
                        $OfsCStr("AppsUseLightTheme"), RRF_RT_REG_DWORD, NULL, addr dLight, addr dSize
    .if eax != ERROR_SUCCESS
      mov dLight, TRUE
    .endif
    xor eax, eax
    cmp dLight, FALSE
    sete al
  .else
    mov eax, [xsi].dTheme                               ;THEME_LIGHT = FALSE, THEME_DARK = TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ThemeApply
; Purpose:    Set the colors of the ribbon, the caption and the views.
; Arguments:  None.
; Return:     Nothing.

Method Application.ThemeApply, uses xbx xsi
  local fDark:DWORD, dAccent:DWORD, dOpaque:DWORD

  SetObject xsi
  mov fDark, $32($OCall(xsi.ThemeIsDark))

  OCall [xsi].pUIApplication::AppRibbon.SetDarkMode, fDark
  .if FAILED(eax)                                       ;Not supported by this Windows version
    m2z fDark
  .endif

  ;Show the application button in the accent color of Windows. Every switch of the mode resets it.
  ;In the dark mode it keeps its default, otherwise the ribbon draws white text in white edit fields
  .if fDark == FALSE
    invoke DwmGetColorizationColor, addr dAccent, addr dOpaque
    .if SUCCEEDED(eax)
      mov eax, dAccent                                  ;AARRGGBB
      bswap eax
      shr eax, 8                                        ;00BBGGRR
      invoke ColorToRibbonHSB, eax
      OCall [xsi].pUIApplication::AppRibbon.SetButtonColor, eax
    .endif
  .endif

  invoke DwmSetWindowAttribute, [xsi].hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, addr fDark, sizeof(fDark)
  .if FAILED(eax)
    invoke DwmSetWindowAttribute, [xsi].hWnd, DWMWA_DARK_MODE_1809, addr fDark, sizeof(fDark)
  .endif
  invoke IsWindowVisible, [xsi].hWnd
  .if eax != FALSE                                      ;The ribbon repaints the caption only when
    xor ebx, ebx                                        ;  the active state changes
    invoke GetActiveWindow
    .if xax == [xsi].hWnd
      inc ebx
    .endif
    mov eax, ebx
    xor eax, 1
    invoke SendMessage, [xsi].hWnd, WM_NCACTIVATE, xax, 0
    invoke SendMessage, [xsi].hWnd, WM_NCACTIVATE, xbx, 0
  .endif

  .if [xsi].fTextColors == FALSE                        ;Black text needs a light background
    m2z fDark
  .endif
  m2m dThemeIsDark, fDark, eax
  .if eax != FALSE                                      ;Scroll bar
    invoke SetWindowTheme, [xsi].hText, $OfsCStrW("DarkMode_Explorer"), NULL
  .else
    invoke SetWindowTheme, [xsi].hText, $OfsCStrW("Explorer"), NULL
  .endif
  invoke ThemeSysColor, COLOR_WINDOW
  invoke SendMessage, [xsi].hText, EM_SETBKGNDCOLOR, 0, xax
  invoke InvalidateRect, [xsi].hText, NULL, TRUE
  OCall xsi.DrawInvalidate
  OCall xsi.DrawUpdateColor, IDM_LINECOLOR              ;Automatic colors have changed
  OCall xsi.DrawUpdateColor, IDM_BACKCOLOR
  OCall xsi.Invalidate, UI_ALL_COMMANDS, UI_INVALIDATIONS_STATE, NULL  ;Redraw disabled images
MethodEnd
