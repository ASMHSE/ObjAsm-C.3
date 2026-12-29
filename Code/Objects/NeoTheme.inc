; ==================================================================================================
; Title:      NeoTheme.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoTheme objects: colors, fonts and touch mode of the NeoUX controls.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


;Theme modes (NeoTheme.SetMode)
NTM_AUTO              equ   0                           ;Follow the Windows setting of the apps
NTM_LIGHT             equ   1
NTM_DARK              equ   2

;Touch modes (NeoTheme.SetTouchMode)
NTT_AUTO              equ   0                           ;On if a touch screen is present
NTT_ON                equ   1
NTT_OFF               equ   2

;Theme state (NeoTheme.dState)
NTS_DARK              equ   BIT00                       ;Dark palette in use
NTS_HIGHCONTRAST      equ   BIT01                       ;System colors in use
NTS_TOUCH             equ   BIT02                       ;Touch metrics in use
NTS_CAPTION           equ   BIT04                       ;The caption has the NTC_CAPTION colors. For programs,
                                                        ;set after Refresh
NTS_STRIPE            equ   BIT05                       ;Active window: stripe at the top and bold title
NTS_FOCUSMARK         equ   16                          ;Position of the used NFM_xxx

;Alert captions (NeoWindow.SetCaptionAlert, NeoTheme.SetBoxAlert)
NCA_NONE              equ   0                           ;SetBoxAlert: normal caption
NCA_PLAIN             equ   BIT00                       ;Only the color
NCA_STRIPES           equ   BIT01                       ;Slanted stripes beside the title
NCA_ARROWS            equ   BIT02                       ;Arrows beside the title
NCA_BLINK             equ   BIT03                       ;Blinks NCA_TIMES times, then the caption is steady
NCA_ENDLESS           equ   BIT04                       ;With NCA_BLINK: until a click or a new activation
NCA_PHASE             equ   BIT30                       ;Internal: second color set
NCA_RUNNING           equ   BIT31                       ;Internal: the timer is running
NCA_TIMES             equ   3
NCA_PERIOD            equ   800                         ;[ms] of a phase, far below 3 flashes a second

;Marks of the control with the keyboard (NeoTheme.SetFocusMark). High contrast always uses the ring
NFM_AUTO              equ   0                           ;Glow
NFM_RING              equ   1                           ;Ring of 2 pixels with a gap
NFM_GLOW              equ   2                           ;Accent colored border that fades into the background
NFM_DOTS              equ   3                           ;Dotted line
NFM_COUNT             equ   4

;Color indices (NeoTheme.GetColor)
NTC_WINDOW            equ   0                           ;Window background
NTC_WINDOWTEXT        equ   1                           ;Text on the window background
NTC_FACE              equ   2                           ;Control face
NTC_FACE_HOT          equ   3
NTC_FACE_PRESSED      equ   4
NTC_FACE_DISABLED     equ   5
NTC_TEXT              equ   6                           ;Text on the control face
NTC_TEXT_HOT          equ   7
NTC_TEXT_PRESSED      equ   8
NTC_TEXT_DISABLED     equ   9
NTC_BORDER            equ   10
NTC_BORDER_HOT        equ   11
NTC_BORDER_DISABLED   equ   12
NTC_ACCENT            equ   13                          ;Face of a default button
NTC_ACCENT_HOT        equ   14
NTC_ACCENT_PRESSED    equ   15
NTC_ACCENT_TEXT       equ   16                          ;Text on the 3 accent colors
NTC_FOCUS             equ   17                          ;Focus ring
NTC_TRACK             equ   18                          ;Scrollbar background
NTC_THUMB             equ   19                          ;Scrollbar thumb and arrows
NTC_THUMB_HOT         equ   20
NTC_THUMB_PRESSED     equ   21
NTC_SELECTION         equ   22                          ;Selected item without the keyboard focus
NTC_COUNT             equ   23

;Colors of the caption, not part of the palettes of SetPalettes. They are the same as the color behind the
;arrow. A caption for an error or a warning has its own (NeoWindow.GetColor), and a program can set others
;(NTS_CAPTION).
NTC_CAPTION           equ   23                          ;-> NTC_WINDOW
NTC_CAPTION_TEXT      equ   24                          ;-> NTC_WINDOWTEXT
NTC_CAPTION_DISABLED  equ   25                          ;-> NTC_TEXT_DISABLED
NTC_CAPTION_HOT       equ   26                          ;-> NTC_FACE_HOT
NTC_CAPTION_HOTTEXT   equ   27                          ;-> NTC_TEXT_HOT
NTC_CAPTION_PRESSED   equ   28                          ;-> NTC_FACE_PRESSED
NTC_CAPTION_PRESTEXT  equ   29                          ;-> NTC_TEXT_PRESSED
NTC_CAPTION_SELECT    equ   30                          ;-> NTC_ACCENT
NTC_CAPTION_SELTEXT   equ   31                          ;-> NTC_ACCENT_TEXT
NTC_CAPTION_CHECK     equ   32                          ;-> NTC_SELECTION
NTC_CAPTION_INACTIVE  equ   33                          ;-> NTC_WINDOW
NTC_ALL               equ   34

NEO_FONT struct                                         ;Item of NeoTheme.Fonts
  dDpi      DWORD     ?
  hFont     HFONT     ?
  dWeight   DWORD     ?                                 ;FW_xxx, zero = weight of the message font
NEO_FONT ends
PNEO_FONT typedef ptr NEO_FONT

;Kinds of messages (NeoTheme.GetMessageColor, NeoWindow.DrawMessageIcon)
NMK_NONE              equ   0
NMK_INFO              equ   1
NMK_SUCCESS           equ   2
NMK_WARNING           equ   3
NMK_ERROR             equ   4
NMK_QUESTION          equ   5


; --------------------------------------------------------------------------------------------------
; Object:     NeoTheme
; Purpose:    Provide the colors, the fonts and the touch mode for a group of NeoUX controls.
; Notes:      - NeoTheme is a Collection. Its items are the attached windows: pointers to WinPrimer
;               descendants. The theme doesn't own them, it only repaints them after a change. Every
;               NeoControl attaches itself. A main window that paints with the theme colors can be
;               attached too (Insert) and must be removed (Delete) before it is destroyed.
;             - There is a shared theme for the whole application, $ObjTmpl(NeoTheme). SysInit
;               initializes it and SysDone finalizes it. All controls use it, unless another theme is
;               set with NeoControl.SetTheme.
;             - High contrast always wins: while it is on, all colors are system colors.
;             - The theme needs no calls from the application when Windows changes a setting. The
;               controls get the messages from their parent (WinPrimer forwards them) and call
;               Refresh, which repaints only if something has really changed.
;             - SetPalettes replaces the color tables. They have NTC_COUNT COLORREFs, stay the
;               property of the caller and must exist as long as the theme uses them.
;             - Fonts holds one message font for each DPI in use. The fonts belong to the theme.
;               Ask for the font each time you paint, don't store it.

Object NeoTheme, NeoThemeID, Collection
  RedefineMethod    DestroyItem,    POINTER
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, DWORD, DWORD, DWORD ;As Collection.Init

  VirtualMethod     ApplyFrame,     HWND
  VirtualMethod     GetBoldFont,    DWORD
  VirtualMethod     GetBorderColor, DWORD
  VirtualMethod     GetColor,       DWORD
  VirtualMethod     GetFont,        DWORD
  VirtualMethod     GetMessageColor,DWORD, DWORD
  VirtualMethod     Refresh
  VirtualMethod     Repaint
  VirtualMethod     SetMode,        DWORD
  VirtualMethod     GetFocusMark
  VirtualMethod     MixColors,      COLORREF, COLORREF, DWORD
  VirtualMethod     SetBoxAlert,    DWORD, DWORD
  VirtualMethod     SetFocusMark,   DWORD
  VirtualMethod     SetFrameColor,  HWND, COLORREF
  VirtualMethod     SetPalettes,    POINTER, POINTER
  VirtualMethod     SetTouchMode,   DWORD
  StaticMethod      Shutdown
  StaticMethod      Startup

  Private
  StaticMethod      FindFont,       DWORD, DWORD
  StaticMethod      FlushFonts
  StaticMethod      ReadBorderColor
  PrivateEnd

  DefineVariable    dMode,          DWORD,      NTM_AUTO
  DefineVariable    dTouchMode,     DWORD,      NTT_AUTO
  DefineVariable    dState,         DWORD,      0       ;NTS_xxx
  DefineVariable    pLightPalette,  POINTER,    NULL    ;-> NTC_COUNT COLORREFs, NULL = built-in
  DefineVariable    pDarkPalette,   POINTER,    NULL
  DefineVariable    dFocusMark,     DWORD,      NFM_AUTO
  DefineVariable    dErrorAlert,    DWORD,      NCA_NONE  ;Caption of message boxes, SetBoxAlert
  DefineVariable    dWarnAlert,     DWORD,      NCA_NONE
  DefineVariable    Colors,         COLORREF,   NTC_ALL dup(0)
  DefineVariable    dBorderColor,   COLORREF,   0       ;Border of an active window, CLR_INVALID = none
  DefineVariable    MsgFont,        LOGFONT,    {}      ;Message font at 96 DPI
  Embed             Fonts,          DataCollection      ;NEO_FONT items
ObjectEnd


; ==================================================================================================

if IMPLEMENT

% include &ObjPath&DpiSupport.inc

NEO_DWMWA_DARK_MODE   equ   20                          ;DWMWA_USE_IMMERSIVE_DARK_MODE
NEO_DWMWA_BORDER      equ   34                          ;DWMWA_BORDER_COLOR, Windows 11

NEO_BORDER_LIGHT      equ   $RGB(170,170,170)           ;Border of an inactive window
NEO_BORDER_DARK       equ   $RGB(085,085,085)
NEO_BUILD_WIN11       equ   22000

NeoDwmSetAttributeProc  typedef proto :HWND, :DWORD, :POINTER, :DWORD
PNeoDwmSetAttributeProc typedef ptr NeoDwmSetAttributeProc

.const
align 4
NeoLightPalette label COLORREF
  COLORREF $RGB(249,249,249), $RGB(027,027,027)         ;WINDOW, WINDOWTEXT
  COLORREF $RGB(255,255,255), $RGB(243,243,243)         ;FACE, FACE_HOT
  COLORREF $RGB(230,230,230), $RGB(245,245,245)         ;FACE_PRESSED, FACE_DISABLED
  COLORREF $RGB(027,027,027), $RGB(027,027,027)         ;TEXT, TEXT_HOT
  COLORREF $RGB(070,070,070), $RGB(150,150,150)         ;TEXT_PRESSED, TEXT_DISABLED
  COLORREF $RGB(140,140,140), $RGB(100,100,100)         ;BORDER, BORDER_HOT
  COLORREF $RGB(215,215,215)                            ;BORDER_DISABLED
  COLORREF $RGB(000,095,184), $RGB(020,110,195)         ;ACCENT, ACCENT_HOT
  COLORREF $RGB(000,078,152), $RGB(255,255,255)         ;ACCENT_PRESSED, ACCENT_TEXT
  COLORREF $RGB(027,027,027)                            ;FOCUS
  COLORREF $RGB(238,238,238), $RGB(135,135,135)         ;TRACK, THUMB
  COLORREF $RGB(105,105,105), $RGB(075,075,075)         ;THUMB_HOT, THUMB_PRESSED
  COLORREF $RGB(218,218,218)                            ;SELECTION

NeoDarkPalette label COLORREF
  COLORREF $RGB(032,032,032), $RGB(255,255,255)
  COLORREF $RGB(045,045,045), $RGB(056,056,056)
  COLORREF $RGB(039,039,039), $RGB(040,040,040)
  COLORREF $RGB(255,255,255), $RGB(255,255,255)
  COLORREF $RGB(200,200,200), $RGB(115,115,115)
  COLORREF $RGB(130,130,130), $RGB(165,165,165)
  COLORREF $RGB(060,060,060)
  COLORREF $RGB(096,205,255), $RGB(086,185,230)
  COLORREF $RGB(076,164,204), $RGB(000,000,000)
  COLORREF $RGB(255,255,255)
  COLORREF $RGB(044,044,044), $RGB(150,150,150)
  COLORREF $RGB(185,185,185), $RGB(120,120,120)
  COLORREF $RGB(075,075,075)

;Colors of NTC_CAPTION to NTC_CAPTION_INACTIVE
NeoMoreColors label DWORD
  DWORD NTC_WINDOW
  DWORD NTC_WINDOWTEXT, NTC_TEXT_DISABLED, NTC_FACE_HOT, NTC_TEXT_HOT
  DWORD NTC_FACE_PRESSED, NTC_TEXT_PRESSED, NTC_ACCENT, NTC_ACCENT_TEXT
  DWORD NTC_SELECTION
  DWORD NTC_WINDOW

;High contrast. The text always comes from the same pair as the background behind it.
NeoSysColors label DWORD
  DWORD COLOR_WINDOW, COLOR_WINDOWTEXT
  DWORD COLOR_BTNFACE, COLOR_HIGHLIGHT
  DWORD COLOR_HIGHLIGHT, COLOR_BTNFACE
  DWORD COLOR_BTNTEXT, COLOR_HIGHLIGHTTEXT
  DWORD COLOR_HIGHLIGHTTEXT, COLOR_GRAYTEXT
  DWORD COLOR_BTNTEXT, COLOR_HIGHLIGHT
  DWORD COLOR_GRAYTEXT
  DWORD COLOR_HIGHLIGHT, COLOR_HIGHLIGHT
  DWORD COLOR_HIGHLIGHT, COLOR_HIGHLIGHTTEXT
  DWORD COLOR_WINDOWTEXT
  DWORD COLOR_BTNFACE, COLOR_BTNTEXT
  DWORD COLOR_HIGHLIGHT, COLOR_HIGHLIGHT
  DWORD COLOR_HIGHLIGHT

;Messages: background and icon of NMK_NONE to NMK_QUESTION
NeoLightMessages label COLORREF
  COLORREF $RGB(243,243,243), $RGB(100,100,100)
  COLORREF $RGB(229,241,251), $RGB(000,095,184)
  COLORREF $RGB(223,246,221), $RGB(015,123,015)
  COLORREF $RGB(255,244,206), $RGB(157,093,000)
  COLORREF $RGB(253,231,233), $RGB(196,043,028)
  COLORREF $RGB(229,241,251), $RGB(000,095,184)

NeoDarkMessages label COLORREF
  COLORREF $RGB(045,045,045), $RGB(165,165,165)
  COLORREF $RGB(028,052,071), $RGB(096,205,255)
  COLORREF $RGB(036,058,034), $RGB(108,203,095)
  COLORREF $RGB(067,053,025), $RGB(252,225,000)
  COLORREF $RGB(068,039,038), $RGB(255,153,164)
  COLORREF $RGB(028,052,071), $RGB(096,205,255)

;GetModuleHandleA, LoadLibraryA and GetProcAddress expect ANSI strings in any build.
szNeoDwmApi           db "dwmapi.dll", 0
szNeoDwmSetAttribute  db "DwmSetWindowAttribute", 0

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.ApplyFrame
; Purpose:    Switch the caption of a top level window that Windows draws to dark or light.
; Arguments:  Arg1: Window HANDLE.
; Return:     Nothing.
; Note:       Windows 10 2004 and later. Older versions ignore it.

Method NeoTheme.ApplyFrame, uses xsi, hWnd:HWND
  local dDark:DWORD, pDwmSetAttribute:PNeoDwmSetAttributeProc

  SetObject xsi
  mov dDark, FALSE
  mov eax, [xsi].dState
  and eax, NTS_DARK or NTS_HIGHCONTRAST
  .if eax == NTS_DARK
    mov dDark, TRUE
  .endif
  invoke LoadLibraryA, offset szNeoDwmApi
  .if xax != 0
    invoke GetProcAddress, xax, offset szNeoDwmSetAttribute
    .if xax != NULL
      mov pDwmSetAttribute, xax
      invoke pDwmSetAttribute, hWnd, NEO_DWMWA_DARK_MODE, addr dDark, sizeof(dDark)
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.DestroyItem
; Purpose:    Do nothing. The attached windows don't belong to the theme.
; Arguments:  Arg1: -> WinPrimer descendant.
; Return:     Nothing.

Method NeoTheme.DestroyItem,, pItem:POINTER
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.Done
; Purpose:    Finalize the NeoTheme object.
; Arguments:  None.
; Return:     Nothing.

Method NeoTheme.Done, uses xsi
  SetObject xsi
  OCall xsi.FlushFonts
  OCall [xsi].Fonts::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.FlushFonts
; Purpose:    Delete all fonts.
; Arguments:  None.
; Return:     Nothing.

Method NeoTheme.FlushFonts, uses xbx xsi
  SetObject xsi
  .ColForEach [xsi].Fonts, ebx
    invoke DeleteObject, [xax].NEO_FONT.hFont
  .ColNext
  OCall [xsi].Fonts::DataCollection.DisposeAll
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.GetBorderColor
; Purpose:    Return the color of the border line that Windows 10 draws around a window. A window that
;             has client area up to its upper edge has to paint this part of the line itself.
; Arguments:  Arg1: TRUE = active window.
; Return:     eax = COLORREF, CLR_INVALID if Windows draws the whole line (Windows 11).

Method NeoTheme.GetBorderColor,, dActive:DWORD
  SetObject xcx
  mov eax, [xcx].dBorderColor
  .if eax != CLR_INVALID && dActive == FALSE
    .ifBitSet [xcx].dState, NTS_HIGHCONTRAST
      invoke GetSysColor, COLOR_INACTIVEBORDER
    .elseIfBitSet [xcx].dState, NTS_DARK
      mov eax, NEO_BORDER_DARK
    .else
      mov eax, NEO_BORDER_LIGHT
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.GetColor
; Purpose:    Return a color of the theme.
; Arguments:  Arg1: NTC_xxx.
; Return:     eax = COLORREF.

Method NeoTheme.GetColor,, dIndex:DWORD
  SetObject xcx
  ?mov edx, dIndex
  .if edx < NTC_ALL
    mov eax, [xcx + sizeof(COLORREF)*xdx].Colors
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.FindFont
; Purpose:    Return a font for a DPI, it is created if it is not there yet.
; Arguments:  Arg1: DPI.
;             Arg2: Weight, FW_xxx, or zero for the weight of the message font of Windows.
; Return:     xax = Font HANDLE. It belongs to the theme.

Method NeoTheme.FindFont, uses xbx xdi xsi, dDpi:DWORD, dWeight:DWORD
  local LogFnt:LOGFONT

  SetObject xsi
  .ColForEach [xsi].Fonts, ebx
    mov ecx, dDpi
    mov edx, dWeight
    .if [xax].NEO_FONT.dDpi == ecx && [xax].NEO_FONT.dWeight == edx
      mov xax, [xax].NEO_FONT.hFont
      ExitMethod
    .endif
  .ColNext

  invoke DpiGetMessageFont, addr LogFnt, dDpi
  .if dWeight != 0
    m2m LogFnt.lfWeight, dWeight, eax
  .endif
  invoke CreateFontIndirect, addr LogFnt
  .if xax != 0
    mov xbx, xax
    MemAlloc sizeof(NEO_FONT)
    .if xax != NULL
      mov xdi, xax
      mov [xdi].NEO_FONT.hFont, xbx
      m2m [xdi].NEO_FONT.dDpi, dDpi, eax
      m2m [xdi].NEO_FONT.dWeight, dWeight, eax
      OCall [xsi].Fonts::DataCollection.Insert, xdi
      mov xax, xbx
    .else
      invoke DeleteObject, xbx
      invoke GetStockObject, DEFAULT_GUI_FONT
    .endif
  .else
    invoke GetStockObject, DEFAULT_GUI_FONT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.GetBoldFont
; Purpose:    Return the message font of Windows for a DPI, bold.
; Arguments:  Arg1: DPI.
; Return:     xax = Font HANDLE. It belongs to the theme.

Method NeoTheme.GetBoldFont,, dDpi:DWORD
  SetObject xcx
  OCall xcx.FindFont, dDpi, FW_BOLD
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.GetFocusMark
; Purpose:    Return the mark of the focus that is used now.
; Arguments:  None.
; Return:     eax = NFM_RING, NFM_GLOW or NFM_DOTS.

Method NeoTheme.GetFocusMark
  SetObject xcx
  mov eax, [xcx].dState
  shr eax, NTS_FOCUSMARK
  and eax, 3
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.GetFont
; Purpose:    Return the message font of Windows for a DPI.
; Arguments:  Arg1: DPI.
; Return:     xax = Font HANDLE. It belongs to the theme.

Method NeoTheme.GetFont,, dDpi:DWORD
  SetObject xcx
  OCall xcx.FindFont, dDpi, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.GetMessageColor
; Purpose:    Return a color for a message. High contrast has no own colors for them.
; Arguments:  Arg1: NMK_xxx.
;             Arg2: FALSE = background, TRUE = icon.
; Return:     eax = COLORREF.

Method NeoTheme.GetMessageColor,, dKind:DWORD, dIcon:DWORD
  SetObject xcx
  .ifBitSet [xcx].dState, NTS_HIGHCONTRAST
    mov eax, [xcx + NTC_WINDOW*sizeof(COLORREF)].Colors
    .if dIcon != FALSE
      mov eax, [xcx + NTC_WINDOWTEXT*sizeof(COLORREF)].Colors
    .endif
  .else
    lea xdx, NeoLightMessages
    .ifBitSet [xcx].dState, NTS_DARK
      lea xdx, NeoDarkMessages
    .endif
    mov eax, dKind
    .if eax > NMK_QUESTION
      xor eax, eax
    .endif
    add eax, eax
    .if dIcon != FALSE
      inc eax
    .endif
    mov eax, [xdx + sizeof(COLORREF)*xax]
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.Init
; Purpose:    Initialize the NeoTheme object and read the settings of Windows.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Initial number of windows.
;             Arg3: Growth step.
;             Arg4: Maximal number of windows, 0 = no limit.
; Return:     Nothing.

Method NeoTheme.Init, uses xsi, pOwner:POINTER, dLimit:DWORD, dDelta:DWORD, dMaxCapacity:DWORD
  SetObject xsi
  ACall xsi.Init, pOwner, dLimit, dDelta, dMaxCapacity
  OCall [xsi].Fonts::DataCollection.Init, xsi, 4, 4, 0
  mov [xsi].dMode, NTM_AUTO
  mov [xsi].dTouchMode, NTT_AUTO
  c2m [xsi].pLightPalette, offset NeoLightPalette, xax
  c2m [xsi].pDarkPalette, offset NeoDarkPalette, xax
  OCall xsi.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.MixColors
; Purpose:    Mix two colors.
; Arguments:  Arg1: First color.
;             Arg2: Second color.
;             Arg3: Part of the second color, 0 to 256.
; Return:     eax = Color.

Method NeoTheme.MixColors, uses xbx xdi, Color1:COLORREF, Color2:COLORREF, dPart:DWORD
  local dResult:DWORD

  m2z dResult
  mov edi, 3
  .repeat
    mov eax, Color2
    and eax, 0FFh
    mov ebx, Color1
    and ebx, 0FFh
    sub eax, ebx
    imul eax, dPart
    sar eax, 8
    add eax, ebx                                        ;0 to 255
    or dResult, eax
    ror dResult, 8
    shr Color1, 8
    shr Color2, 8
    dec edi
  .until ZERO?
  shr dResult, 8
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.ReadBorderColor
; Purpose:    Read the border color of the active window: the color of the window frames, mixed with
;             gray in the proportion that Windows has stored.
; Arguments:  None.
; Return:     eax = COLORREF, CLR_INVALID if Windows draws the whole line (Windows 11).

Method NeoTheme.ReadBorderColor, uses xbx xdi xsi
  local dBuild:DWORD, hKey:HKEY, dColor:DWORD, dBalance:DWORD, dBytes:DWORD, dRest:DWORD

  SetObject xsi
  invoke GetWinVersion, NULL, NULL, addr dBuild
  movzx eax, WORD ptr dBuild                            ;The upper 4 bits are flags
  .if eax >= NEO_BUILD_WIN11
    mov eax, CLR_INVALID
    ExitMethod
  .endif
  .ifBitSet [xsi].dState, NTS_HIGHCONTRAST
    invoke GetSysColor, COLOR_ACTIVEBORDER
    ExitMethod
  .endif

  mov dColor, 00707070h
  mov dBalance, 100
  invoke RegOpenKeyEx, HKEY_CURRENT_USER, $OfsCStr("Software\Microsoft\Windows\DWM"), 0, \
                       KEY_QUERY_VALUE, addr hKey
  .if eax == ERROR_SUCCESS
    mov dBytes, sizeof(DWORD)
    invoke RegQueryValueEx, hKey, $OfsCStr("ColorizationColor"), NULL, NULL, addr dColor, addr dBytes
    mov dBytes, sizeof(DWORD)
    invoke RegQueryValueEx, hKey, $OfsCStr("ColorizationColorBalance"), NULL, NULL, \
                            addr dBalance, addr dBytes
    invoke RegCloseKey, hKey
  .endif
  .if dBalance > 100                                    ;Seen if the color comes from the background
    mov dBalance, 80
  .endif
  mov eax, 100
  sub eax, dBalance
  imul eax, eax, 217                                    ;Gray (217,217,217)
  mov dRest, eax

  ;0RRGGBBh => COLORREF
  xor edi, edi
  mov ebx, 3
  .while ebx != 0
    movzx eax, BYTE ptr dColor
    shr dColor, 8
    mul dBalance
    add eax, dRest
    add eax, 50                                         ;Round it like Windows does
    xor edx, edx
    mov ecx, 100
    div ecx
    shl edi, 8
    or edi, eax
    dec ebx
  .endw
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.Refresh
; Purpose:    Read the settings of Windows again. If the colors, the message font or the touch mode
;             are different, repaint the attached windows.
; Arguments:  None.
; Return:     eax = TRUE if something has changed.

Method NeoTheme.Refresh, uses xbx xdi xsi
  local Hc:HIGHCONTRAST, LogFnt:LOGFONT, dNewState:DWORD, dChanged:DWORD

  SetObject xsi
  m2z dNewState
  m2z dChanged

  ;High contrast
  mov Hc.cbSize, sizeof(HIGHCONTRAST)
  m2z Hc.dwFlags
  m2z Hc.lpszDefaultScheme
  invoke SystemParametersInfo, SPI_GETHIGHCONTRAST, sizeof(HIGHCONTRAST), addr Hc, 0
  .if eax != FALSE
    .ifBitSet Hc.dwFlags, HCF_HIGHCONTRASTON
      or dNewState, NTS_HIGHCONTRAST
    .endif
  .endif

  .ifBitClr dNewState, NTS_HIGHCONTRAST
    or dNewState, NTS_STRIPE
  .endif

  ;Mark of the focus
  mov eax, [xsi].dFocusMark
  .if dNewState & NTS_HIGHCONTRAST
    mov eax, NFM_RING
  .elseif eax == NFM_AUTO
    mov eax, NFM_GLOW
  .endif
  shl eax, NTS_FOCUSMARK
  or dNewState, eax

  ;Light or dark
  .if [xsi].dMode == NTM_DARK
    or dNewState, NTS_DARK
  .elseif [xsi].dMode == NTM_AUTO
    invoke AppsUseLightTheme
    .if eax == FALSE
      or dNewState, NTS_DARK
    .endif
  .endif

  ;Touch
  .if [xsi].dTouchMode == NTT_ON
    or dNewState, NTS_TOUCH
  .elseif [xsi].dTouchMode == NTT_AUTO
    invoke GetSystemMetrics, SM_DIGITIZER
    mov ecx, eax
    and ecx, NID_INTEGRATED_TOUCH or NID_EXTERNAL_TOUCH
    .if (eax & NID_READY) && ecx != 0
      or dNewState, NTS_TOUCH
    .endif
  .endif

  mov eax, dNewState
  .if eax != [xsi].dState
    mov [xsi].dState, eax
    mov dChanged, TRUE
  .endif

  ;Colors
  .ifBitSet dNewState, NTS_HIGHCONTRAST
    lea xdi, NeoSysColors
  .elseIfBitSet dNewState, NTS_DARK
    mov xdi, [xsi].pDarkPalette
  .else
    mov xdi, [xsi].pLightPalette
  .endif
  xor ebx, ebx
  .while ebx < NTC_COUNT
    mov eax, [xdi + sizeof(DWORD)*xbx]
    .ifBitSet dNewState, NTS_HIGHCONTRAST
      invoke GetSysColor, eax
    .endif
    .if eax != [xsi + sizeof(COLORREF)*xbx].Colors
      mov [xsi + sizeof(COLORREF)*xbx].Colors, eax
      mov dChanged, TRUE
    .endif
    inc ebx
  .endw

  ;Colors of the caption: the same as another color
  xor ebx, ebx
  .while ebx < NTC_ALL - NTC_COUNT
    lea xcx, NeoMoreColors
    mov eax, [xcx + sizeof(DWORD)*xbx]
    mov eax, [xsi + sizeof(COLORREF)*xax].Colors
    .if eax != [xsi + sizeof(COLORREF)*xbx + sizeof(COLORREF)*NTC_COUNT].Colors
      mov [xsi + sizeof(COLORREF)*xbx + sizeof(COLORREF)*NTC_COUNT].Colors, eax
      mov dChanged, TRUE
    .endif
    inc ebx
  .endw

  ;Border of the windows
  OCall xsi.ReadBorderColor
  .if eax != [xsi].dBorderColor
    mov [xsi].dBorderColor, eax
    mov dChanged, TRUE
  .endif

  ;Message font
  invoke MemZero, addr LogFnt, sizeof(LOGFONT)
  invoke DpiGetMessageFont, addr LogFnt, DPI_DEFAULT
  invoke MemComp, addr LogFnt, addr [xsi].MsgFont, sizeof(LOGFONT)
  .if eax != 0
    invoke MemClone, addr [xsi].MsgFont, addr LogFnt, sizeof(LOGFONT)
    OCall xsi.FlushFonts
    mov dChanged, TRUE
  .endif

  .if dChanged != FALSE
    OCall xsi.Repaint
  .endif
  mov eax, dChanged
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.Repaint
; Purpose:    Repaint all attached windows.
; Arguments:  None.
; Return:     Nothing.

Method NeoTheme.Repaint, uses xbx xsi
  SetObject xsi
  .ColForEach [xsi], ebx
    .if [xax].$Obj(WinPrimer).hWnd != 0
      invoke InvalidateRect, [xax].$Obj(WinPrimer).hWnd, NULL, TRUE
    .endif
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.SetBoxAlert
; Purpose:    Choose the caption of the message boxes (NeoMessageBox) with the icon of an error or
;             a warning.
; Arguments:  Arg1: NCA_xxx for errors, NCA_NONE = normal caption.
;             Arg2: NCA_xxx for warnings.
; Return:     Nothing.

Method NeoTheme.SetBoxAlert,, dError:DWORD, dWarning:DWORD
  SetObject xcx
  m2m [xcx].dErrorAlert, dError, eax
  m2m [xcx].dWarnAlert, dWarning, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.SetFocusMark
; Purpose:    Choose how all controls show that they have the keyboard. High contrast always uses
;             the ring.
; Arguments:  Arg1: NFM_xxx.
; Return:     eax = TRUE if something has changed.

Method NeoTheme.SetFocusMark,, dMark:DWORD
  SetObject xcx
  xor eax, eax
  .if dMark < NFM_COUNT
    mrm [xcx].dFocusMark, dMark, eax
    OCall xcx.Refresh
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.SetFrameColor
; Purpose:    Choose the color of the line that Windows 11 draws around a window. Windows 10 has no
;             setting for it.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: COLORREF, CLR_INVALID = color of Windows.
; Return:     Nothing.

Method NeoTheme.SetFrameColor, uses xsi, hWnd:HWND, dColor:COLORREF
  local pDwmSetAttribute:PNeoDwmSetAttributeProc

  SetObject xsi
  .if [xsi].dBorderColor == CLR_INVALID                 ;Windows 11
    invoke LoadLibraryA, offset szNeoDwmApi
    .if xax != 0
      invoke GetProcAddress, xax, offset szNeoDwmSetAttribute
      .if xax != NULL
        mov pDwmSetAttribute, xax
        invoke pDwmSetAttribute, hWnd, NEO_DWMWA_BORDER, addr dColor, sizeof(dColor)
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.SetMode
; Purpose:    Choose the light or the dark palette or follow Windows.
; Arguments:  Arg1: NTM_xxx.
; Return:     eax = TRUE if something has changed.

Method NeoTheme.SetMode,, dMode:DWORD
  SetObject xcx
  mrm [xcx].dMode, dMode, eax
  OCall xcx.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.SetPalettes
; Purpose:    Replace the color tables.
; Arguments:  Arg1: -> Light palette, NTC_COUNT COLORREFs. NULL = built-in.
;             Arg2: -> Dark palette, NTC_COUNT COLORREFs. NULL = built-in.
; Return:     eax = TRUE if something has changed.

Method NeoTheme.SetPalettes, uses xsi, pLight:POINTER, pDark:POINTER
  SetObject xsi
  mov xax, pLight
  .if xax == NULL
    lea xax, NeoLightPalette
  .endif
  mov [xsi].pLightPalette, xax
  mov xax, pDark
  .if xax == NULL
    lea xax, NeoDarkPalette
  .endif
  mov [xsi].pDarkPalette, xax
  OCall xsi.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.SetTouchMode
; Purpose:    Switch the touch metrics on or off or follow the hardware. The controls report their
;             new size with NeoControl.GetIdealSize, the parent has to arrange them.
; Arguments:  Arg1: NTT_xxx.
; Return:     eax = TRUE if something has changed.

Method NeoTheme.SetTouchMode,, dMode:DWORD
  SetObject xcx
  mrm [xcx].dTouchMode, dMode, eax
  OCall xcx.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.Shutdown
; Purpose:    Finalize the shared theme (SysDone).
; Arguments:  None.
; Return:     Nothing.

Method NeoTheme.Shutdown
  OCall $ObjTmpl(NeoTheme)::NeoTheme.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTheme.Startup
; Purpose:    Initialize the shared theme (SysInit).
; Arguments:  None.
; Return:     Nothing.

Method NeoTheme.Startup
  OCall $ObjTmpl(NeoTheme)::NeoTheme.Init, NULL, 32, 32, 0
MethodEnd

endif
