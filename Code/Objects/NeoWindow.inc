; ==================================================================================================
; Title:      NeoWindow.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoWindow objects: common ancestor of all NeoUX windows and controls.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Independent of Window.inc.
; ==================================================================================================


;Messages between a NeoWindow, its menu and its controls
WM_NEO_FRAME          equ   0BFF0h                      ;Returns TRUE if the window paints its frame
WM_NEO_BARHEIGHT      equ   0BFF1h                      ;wParam = width. Returns the menu bar height
                                                        ;lParam -> RECT in the caption, returns the
                                                        ;    width that all items need in one row
WM_NEO_BARPAINT       equ   0BFF2h                      ;wParam = DC HANDLE, lParam -> menu bar RECT
WM_NEO_FOCUS          equ   0BFF3h                      ;wParam = control that got the focus
WM_NEO_LAYOUT         equ   0BFF4h                      ;The menu bar height may have changed

ifndef WM_DPICHANGED
  WM_DPICHANGED       equ   02E0h
endif
ifndef WM_DPICHANGED_AFTERPARENT
  WM_DPICHANGED_AFTERPARENT equ 02E3h
endif

WM_NEO_CAPCOLOR       equ   0BFF6h                      ;wParam = NTC_CAPTION_xxx. Returns the COLORREF with
                                                        ;    0FF000000h if the caption has an alert color

;Columns of the alert colors (NeoWindow.GetAlertColor)
NAC_BACK              equ   0
NAC_TEXT              equ   1
NAC_MARK              equ   2                           ;Stripes and arrows
NAC_FRAME             equ   3
NAC_HOT               equ   4                           ;Buttons
NAC_HOTTEXT           equ   5
NAC_PRESSED           equ   6
NAC_PRESTEXT          equ   7
NAC_COUNT             equ   8
NAC_DISABLED          equ   8                           ;Calculated

;Extra buttons of the caption, NeoWindow.AddCaptionButton
NEO_HTBUTTON          equ   100h                        ;Hit test code of the first button
NWG_THEME             equ   1                           ;Symbols: half filled circle
NWG_PIN               equ   2                           ;Pin
NWG_HELP              equ   3                           ;Question mark
NWG_MORE              equ   4                           ;Three dots
NWG_LAST              equ   4
NCB_CHECKED           equ   BIT00                       ;State of a button
NCB_DISABLED          equ   BIT01

NEO_CAPTION_ITEM struct
  dCommand    DWORD     ?                               ;ID, sent with WM_COMMAND
  dState      DWORD     ?                               ;NCB_xxx
  xSymbol     XWORD     ?                               ;NWG_xxx or HICON
  cTip        CHR       ?                               ;Text of the tooltip, zero terminated
NEO_CAPTION_ITEM ends

;Window state (NeoWindow.dWndState)
NWS_FRAME             equ   BIT00                       ;The window paints its caption
NWS_ACTIVE            equ   BIT01
NWS_TRACKING          equ   BIT02                       ;TrackMouseEvent is armed for the caption
NWS_LAYOUT            equ   BIT03                       ;Layout is running
NWS_MENUCAPTION       equ   BIT04                       ;SetMenuCaption: the menu bar is in the caption
NWS_SIZEGRIP          equ   BIT05                       ;SetSizeGrip: size grip in the lower right corner

;Arrow directions (NeoWindow.DrawArrow)
NEO_ARROW_UP          equ   0
NEO_ARROW_DOWN        equ   1
NEO_ARROW_LEFT        equ   2
NEO_ARROW_RIGHT       equ   3

;Symbols (NeoWindow.DrawSymbol)
NEO_SYM_CLOSE         equ   0
NEO_SYM_ADD           equ   1
NEO_SYM_LIST          equ   2
NEO_SYM_DOT           equ   3
NEO_SYM_INFO          equ   4
NEO_SYM_SUCCESS       equ   5
NEO_SYM_WARNING       equ   6
NEO_SYM_ERROR         equ   7

;Metrics at 96 DPI
NEO_CAPTION           equ   32                          ;Caption height
NEO_CAPTION_TOUCH     equ   40                          ;Caption height in touch mode
NEO_CAPTION_BUTTON    equ   46                          ;Width of a caption button
NEO_CAPTION_ICON      equ   16
NEO_SIZE_GRIP         equ   16                          ;Size grip of a window
NEO_CAPTION_STRIPE    equ   3                           ;Height of the stripe of the active window
NEO_CAPTION_GAP       equ   8
NEO_CAPTION_DRAG      equ   80                          ;Space to move the window beside the menu bar
NEO_CAPTION_EDGE      equ   2                           ;Space above and below a toolbar in the caption
NEO_ALERT_FRAME       equ   2                           ;Frame of a window with an alert caption
NEO_ALERT_TIMER       equ   0BFFEh                      ;Timer ID, it has an own callback


; --------------------------------------------------------------------------------------------------
; Object:     NeoWindow
; Purpose:    Implement a window that paints everything in one back buffer: theme, DPI, painting and,
;             for a top level window, the caption.
; Notes:      - The object POINTER is stored in the GWLP_USERDATA slot. Pass it to CreateWindowEx in
;               lpParam and use $MethodAddr(Descendant.WndProc) as window procedure.
;             - Caption. A top level window with WS_CAPTION has no caption from Windows: everything
;               that is visible inside its border is client area. Caption, icon, title, buttons and the
;               menu bar are painted by Render, together with the content. Windows still does moving,
;               sizing, snapping, the system menu and the shadow, because HitTest tells it where the
;               parts are. The invisible sizing border at the left, right and bottom side stays.
;             - SetMenuCaption puts the menu bar into the caption, between icon and title. If the window is
;               too narrow for the menu bar, it gets its own row below the caption again.
;             - SetCaptionBar puts a toolbar into the caption, behind the menu bar if that is there too. The
;               toolbar is a child of the window. If it is higher than the caption, the caption grows. If
;               the window is too narrow, it gets its own row below caption and menu bar. The caption beside
;               it still moves the window. Create it with CCS_NORESIZE, CCS_NOPARENTALIGN and
;               CCS_NODIVIDER. Send WM_NEO_LAYOUT after buttons were added or removed.
;             - AddCaptionButton puts own buttons into the caption, left of the minimize button. A click
;               sends WM_COMMAND with the ID of the button, like a menu item. SetCaptionButton shows a button
;               as checked or disabled. The symbols NWG_xxx are painted with the colors of the theme, an icon
;               is painted as it is. If the window is too narrow for them, the buttons are hidden, so
;               the commands should be in the menu too. The tooltips need the object NeoTooltip.
;             - SetCaptionAlert gives the window a caption for an error or a warning: red or yellow, with
;               stripes or arrows beside the title, a frame in the same color, and blinking. A click into the
;               window stops the blinking. High contrast keeps its colors and never blinks, and there is no
;               blinking either if the animations of Windows are switched off. The state must not be shown
;               by the color alone, so choose a title that tells it. Menu bar, toolbar and buttons in the
;               caption use the colors too.
;             - GetWorkRect returns the area below the caption, the menu bar and that toolbar. Arrange the controls
;               there, in Layout. Layout is called when the size, the DPI or the menu bar changes.
;               After NeoTheme.SetTouchMode send WM_NEO_LAYOUT.
;             - Painting. Redefine Paint. The background is already painted. Drawing goes to Canvas,
;               a PixelCanvas, or with GDI to Canvas.hDC. Only the parts (caption, content) that are
;               touched by UpdateRect are painted again.
;             - Present is the only method that writes to the screen, with one BitBlt.
;             - Use a WNDCLASSEX without a background brush, and WS_CLIPCHILDREN.
;             - The window doesn't support WS_VSCROLL and WS_HSCROLL. Use NeoScrollBar.
;             - The control that had the focus gets it back when the window is activated again.

Object NeoWindow, NeoWindowID, WinPrimer
  RedefineMethod    Done
  VirtualMethod     DefProc,        DWORD, WPARAM, LPARAM
  VirtualMethod     WndProc,        DWORD, WPARAM, LPARAM

  ;For descendants
  VirtualMethod     HitTest,        SDWORD, SDWORD
  VirtualMethod     Layout
  VirtualMethod     Paint,          PRECT               ;-> Work RECT
  VirtualMethod     PaintCaption,   PRECT               ;-> Caption RECT
  VirtualMethod     Present,        HDC

  VirtualMethod     PaintCaptionSymbol, PRECT, XWORD, COLORREF

  ;Tools
  VirtualMethod     AddCaptionButton, DWORD, XWORD, PSTRING
  VirtualMethod     DelCaptionButton, DWORD
  VirtualMethod     DrawArrow,      PRECT, DWORD, COLORREF
  VirtualMethod     DrawMessageIcon,PRECT, DWORD
  VirtualMethod     DrawSymbol,     PRECT, DWORD, COLORREF
  VirtualMethod     FillBox,        PRECT, DWORD, COLORREF
  VirtualMethod     GetAlertColor,  DWORD
  VirtualMethod     GetCaptionBack
  VirtualMethod     GetColor,       DWORD
  VirtualMethod     GetWorkRect,    PRECT
  VirtualMethod     Invalidate
  VirtualMethod     PaintEdge,      PRECT, DWORD
  VirtualMethod     PaintGrip,      PRECT
  VirtualMethod     Render,         HDC
  VirtualMethod     Scale,          SDWORD
  VirtualMethod     SetCaptionAlert,DWORD, DWORD
  VirtualMethod     SetCaptionBar,  HWND
  VirtualMethod     SetCaptionButton, DWORD, DWORD
  VirtualMethod     SetSizeGrip,    DWORD
  VirtualMethod     StopAlert
  VirtualMethod     UpdateAlert
  VirtualMethod     IsSizable
  VirtualMethod     SetMenuCaption, DWORD
  VirtualMethod     SetTheme,       $ObjPtr(NeoTheme)
  VirtualMethod     UpdateBarColor

  ;Events
  VirtualEvent      OnActivate,     WM_ACTIVATE
  VirtualEvent      OnContextMenu,  WM_CONTEXTMENU
  VirtualEvent      OnCreate,       WM_CREATE
  VirtualEvent      OnDestroy,      WM_DESTROY
  VirtualEvent      OnDwmColor,     WM_DWMCOLORIZATIONCOLORCHANGED
  VirtualEvent      OnDpiChanged,   WM_DPICHANGED
  VirtualEvent      OnDpiParent,    WM_DPICHANGED_AFTERPARENT
  VirtualEvent      OnEraseBkgnd,   WM_ERASEBKGND
  VirtualEvent      OnNcActivate,   WM_NCACTIVATE
  VirtualEvent      OnNcCalcSize,   WM_NCCALCSIZE
  VirtualEvent      OnNcCreate,     WM_NCCREATE
  VirtualEvent      OnNcHitTest,    WM_NCHITTEST
  VirtualEvent      OnNcLButtonDbl, WM_NCLBUTTONDBLCLK
  VirtualEvent      OnNcLButtonDown,WM_NCLBUTTONDOWN
  VirtualEvent      OnNcLButtonUp,  WM_NCLBUTTONUP
  VirtualEvent      OnNcMouseLeave, WM_NCMOUSELEAVE
  VirtualEvent      OnNcMouseMove,  WM_NCMOUSEMOVE
  VirtualEvent      OnNcRButtonDown,WM_NCRBUTTONDOWN
  VirtualEvent      OnNcRButtonUp,  WM_NCRBUTTONUP
  VirtualEvent      OnNeoCapColor,  WM_NEO_CAPCOLOR
  VirtualEvent      OnNeoFocus,     WM_NEO_FOCUS
  VirtualEvent      OnNeoFrame,     WM_NEO_FRAME
  VirtualEvent      OnNeoLayout,    WM_NEO_LAYOUT
  VirtualEvent      OnPaint,        WM_PAINT
  VirtualEvent      OnPrintClient,  WM_PRINTCLIENT
  VirtualEvent      OnSetFocus,     WM_SETFOCUS
  VirtualEvent      OnSetIcon,      WM_SETICON
  VirtualEvent      OnSetText,      WM_SETTEXT
  VirtualEvent      OnSize,         WM_SIZE
  VirtualEvent      OnSysCommand,   WM_SYSCOMMAND
  RedefineMethod    OnSettingChange,WPARAM, LPARAM
  RedefineMethod    OnSysColorChange, WPARAM, LPARAM
  RedefineMethod    OnThemeChanged, WPARAM, LPARAM

  Private
  StaticMethod      FindCaptionItem, DWORD
  StaticMethod      GetButtonRect,  DWORD, PRECT
  StaticMethod      GetCaptionIcon
  StaticMethod      GetCaptionItem, DWORD
  StaticMethod      GetCaptionSpace, PRECT
  StaticMethod      InvalidateCaption
  StaticMethod      IsButton,       DWORD
  StaticMethod      PaintAlertMarks, PRECT, DWORD
  StaticMethod      PaintAlertTitle, PRECT
  StaticMethod      PaintButton,    DWORD
  StaticMethod      PlaceBar,       PRECT, DWORD
  StaticMethod      PlaceTitle,     PSTRING, PRECT
  StaticMethod      SaveFocus,      HWND
  StaticMethod      ShowButtonTip,  DWORD
  StaticMethod      UpdateLayout
  PrivateEnd

  DefineVariable    pTheme,         $ObjPtr(NeoTheme), NULL
  DefineVariable    dDpi,           DWORD,      96      ;DPI of the monitor the window is on
  DefineVariable    dBackColor,     DWORD,      NTC_WINDOW  ;Background, NTC_xxx
  DefineVariable    dWndState,      DWORD,      0       ;NWS_xxx
  DefineVariable    dCaptionHeight, DWORD,      0       ;0 = no caption
  DefineVariable    dBarHeight,     DWORD,      0       ;Height of the menu bar
  DefineVariable    MenuRect,       RECT,       {}      ;Menu bar in the caption, empty = own row
  DefineVariable    hCaptionBar,    HWND,       0       ;SetCaptionBar
  DefineVariable    BarSize,        POINT,      {}      ;Size of hCaptionBar
  DefineVariable    dBarRight,      DWORD,      0       ;End of the toolbar in the caption, 0 = own row
  DefineVariable    dBarRow,        DWORD,      0       ;Height of the own row of the toolbar
  DefineVariable    pBarHost,       POINTER,    NULL    ;Toolbar in a caption: -> its NeoWindow
  DefineVariable    dAlertKind,     DWORD,      NMK_NONE  ;SetCaptionAlert
  DefineVariable    dAlertFlags,    DWORD,      0       ;NCA_xxx
  DefineVariable    dAlertStep,     DWORD,      0       ;Phases since the start of the blinking
  DefineVariable    pButtons,       $ObjPtr(DataCollection), NULL ;NEO_CAPTION_ITEM, extra buttons
  DefineVariable    hButtonTip,     HWND,       0       ;Tooltip of the extra buttons
  DefineVariable    dHotItem,       DWORD,      0       ;HTxxx of the hovered caption button
  DefineVariable    dPushedItem,    DWORD,      0       ;HTxxx of the pressed caption button
  DefineVariable    dFrameTheme,    DWORD,      -1      ;NTS_xxx of the last NeoTheme.ApplyFrame
  DefineVariable    hFocusCtrl,     HWND,       0       ;Control that gets the focus back
  DefineVariable    UpdateRect,     RECT,       {}      ;Area to paint
  Embed             Canvas,         PixelCanvas         ;Back buffer
ObjectEnd


; ==================================================================================================

if IMPLEMENT

% include &ObjPath&DpiSupport.inc

;Symbols of the extra caption buttons: number of points and points (x, y) of each line, in pixels at
;96 DPI around the center. 0 = end
.const
align 4
;2 lines (x1, y1, x2, y2) of each symbol in pixels at 96 DPI around the center, thickness of the line
NeoSymbols            REAL4 -3.5, -3.5, 3.5, 3.5, -3.5, 3.5, 3.5, -3.5, 1.2
                      REAL4 -5.0, 0.0, 5.0, 0.0, 0.0, -5.0, 0.0, 5.0, 1.2
                      REAL4 -4.0, -2.0, 0.0, 2.0, 0.0, 2.0, 4.0, -2.0, 1.4
                      REAL4 0.0, 0.0, 0.05, 0.0, 0.0, 0.0, 0.05, 0.0, 6.0
                      REAL4 0.0, -3.6, 0.05, -3.6, 0.0, -0.6, 0.0, 3.8, 1.7
                      REAL4 -3.4, 0.3, -1.0, 2.7, -1.0, 2.7, 3.6, -2.5, 1.6
                      REAL4 0.0, -3.8, 0.0, 0.6, 0.0, 3.6, 0.05, 3.6, 1.7
                      REAL4 -2.6, -2.6, 2.6, 2.6, -2.6, 2.6, 2.6, -2.6, 1.6
align 4
NeoCaptionTheme       DWORD 25
                      REAL4 0.00, -4.60, 1.19, -4.44, 2.30, -3.98, 3.25, -3.25
                      REAL4 3.98, -2.30, 4.44, -1.19, 4.60, -0.00, 4.44, 1.19
                      REAL4 3.98, 2.30, 3.25, 3.25, 2.30, 3.98, 1.19, 4.44
                      REAL4 0.00, 4.60, -1.19, 4.44, -2.30, 3.98, -3.25, 3.25
                      REAL4 -3.98, 2.30, -4.44, 1.19, -4.60, 0.00, -4.44, -1.19
                      REAL4 -3.98, -2.30, -3.25, -3.25, -2.30, -3.98, -1.19, -4.44
                      REAL4 -0.00, -4.60
                      DWORD 18
                      REAL4 0.40, -3.60, 2.35, -3.60, 3.35, -2.70, 0.40, -2.70
                      REAL4 0.40, -1.80, 3.91, -1.80, 4.20, -0.90, 0.40, -0.90
                      REAL4 0.40, 0.00, 4.30, 0.00, 4.20, 0.90, 0.40, 0.90
                      REAL4 0.40, 1.80, 3.91, 1.80, 3.35, 2.70, 0.40, 2.70
                      REAL4 0.40, 3.60, 2.35, 3.60
                      DWORD 0
NeoCaptionPin         DWORD 2
                      REAL4 -3.00, -4.50, 3.00, -4.50
                      DWORD 6
                      REAL4 -2.00, -4.50, -2.00, -1.00, -4.00, 0.80, 4.00, 0.80
                      REAL4 2.00, -1.00, 2.00, -4.50
                      DWORD 2
                      REAL4 0.00, 0.80, 0.00, 5.00
                      DWORD 0
NeoCaptionHelp        DWORD 12
                      REAL4 -2.60, -2.60, -2.10, -3.90, -1.10, -4.70, 0.00, -5.00
                      REAL4 1.20, -4.70, 2.20, -3.80, 2.50, -2.60, 2.10, -1.40
                      REAL4 1.10, -0.40, 0.30, 0.50, 0.00, 1.50, 0.00, 2.00
                      DWORD 2
                      REAL4 0.00, 4.40, 0.00, 4.50
                      DWORD 0
NeoCaptionMore        DWORD 2
                      REAL4 -4.00, 0.00, -3.90, 0.00
                      DWORD 2
                      REAL4 0.00, 0.00, 0.10, 0.00
                      DWORD 2
                      REAL4 4.00, 0.00, 4.10, 0.00
                      DWORD 0
NeoCaptionSymbols     POINTER offset NeoCaptionTheme, offset NeoCaptionPin, offset NeoCaptionHelp
                      POINTER offset NeoCaptionMore

align 4
;Colors of an alert caption: BACK, TEXT, MARK, FRAME, HOT, HOTTEXT, PRESSED, PRESTEXT for an active and an
;inactive window and for the second phase of the blinking. From the NC themes of ADE_NCStaticThemes.inc
NeoAlertColors label COLORREF
  COLORREF $RGB(255,185,000), $RGB(020,020,020), $RGB(020,020,020), $RGB(176,088,004)   ;NMK_WARNING
  COLORREF $RGB(255,222,120), $RGB(020,020,020), $RGB(226,158,000), $RGB(020,020,020)
  COLORREF $RGB(112,086,034), $RGB(236,226,206), $RGB(060,048,030), $RGB(086,066,028)
  COLORREF $RGB(140,110,052), $RGB(255,255,255), $RGB(088,066,022), $RGB(255,255,255)
  COLORREF $RGB(240,126,012), $RGB(020,020,020), $RGB(020,020,020), $RGB(176,088,004)
  COLORREF $RGB(255,160,070), $RGB(020,020,020), $RGB(214,104,000), $RGB(020,020,020)
  COLORREF $RGB(163,032,032), $RGB(255,255,255), $RGB(240,230,228), $RGB(110,021,021)   ;NMK_ERROR
  COLORREF $RGB(196,068,068), $RGB(255,255,255), $RGB(126,020,020), $RGB(255,255,255)
  COLORREF $RGB(110,058,058), $RGB(234,218,218), $RGB(196,176,172), $RGB(078,040,040)
  COLORREF $RGB(138,080,080), $RGB(255,255,255), $RGB(086,042,042), $RGB(255,255,255)
  COLORREF $RGB(255,090,078), $RGB(042,010,008), $RGB(240,230,228), $RGB(255,107,107)
  COLORREF $RGB(255,130,120), $RGB(042,010,008), $RGB(226,070,060), $RGB(042,010,008)
;NAC_xxx for NTC_CAPTION to NTC_CAPTION_CHECK
NeoAlertMap label BYTE
  BYTE NAC_BACK, NAC_TEXT, NAC_DISABLED, NAC_HOT, NAC_HOTTEXT
  BYTE NAC_PRESSED, NAC_PRESTEXT, NAC_HOT, NAC_HOTTEXT, NAC_PRESSED

.const
;Colors of a bar in the caption, for NTC_WINDOW to NTC_SELECTION
NeoCaptionColors label BYTE
  BYTE NTC_CAPTION, NTC_CAPTION_TEXT, NTC_CAPTION, NTC_CAPTION_HOT
  BYTE NTC_CAPTION_PRESSED, NTC_CAPTION, NTC_CAPTION_TEXT, NTC_CAPTION_HOTTEXT
  BYTE NTC_CAPTION_PRESTEXT, NTC_CAPTION_DISABLED, NTC_BORDER, NTC_BORDER_HOT
  BYTE NTC_CAPTION_DISABLED, NTC_CAPTION_TEXT, NTC_ACCENT_HOT, NTC_ACCENT_PRESSED
  BYTE NTC_ACCENT_TEXT, NTC_FOCUS, NTC_TRACK, NTC_THUMB
  BYTE NTC_THUMB_HOT, NTC_THUMB_PRESSED, NTC_CAPTION_CHECK

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  NeoAlertProc
; Purpose:    TIMERPROC callback: next phase of the blinking. A window can use WM_TIMER for itself.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: WM_TIMER.
;             Arg3: Timer ID.
;             Arg4: Time.
; Return:     Nothing.

NeoAlertProc proc private uses xsi hWnd:HWND, uMsg:DWORD, xTimerID:XWORD, dTime:DWORD
  invoke GetWindowLongPtr, hWnd, GWLP_USERDATA
  .if xax != NULL
    mov xsi, xax
    inc [xsi].$Obj(NeoWindow).dAlertStep
    mov xdx, [xsi].$Obj(NeoWindow).pTheme
    .if ([xsi].$Obj(NeoWindow).dAlertStep >= 2*NCA_TIMES - 1 && \
         !([xsi].$Obj(NeoWindow).dAlertFlags & NCA_ENDLESS)) || \
        ([xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST)
      OCall xsi::NeoWindow.StopAlert
    .else
      xor [xsi].$Obj(NeoWindow).dAlertFlags, NCA_PHASE
      OCall xsi::NeoWindow.UpdateAlert
    .endif
  .else
    invoke KillTimer, hWnd, NEO_ALERT_TIMER
  .endif
  ret
NeoAlertProc endp

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.AddCaptionButton
; Purpose:    Add a button to the caption, left of the minimize button. The first one is on the left.
; Arguments:  Arg1: ID of the button, the window gets it with WM_COMMAND.
;             Arg2: Symbol, NWG_xxx or HICON. The icon belongs to the caller.
;             Arg3: -> Text of the tooltip or NULL.
; Return:     eax = TRUE if succeeded.

Method NeoWindow.AddCaptionButton, uses xbx xdi xsi, dCommand:DWORD, xSymbol:XWORD, pTip:PSTRING
  SetObject xsi
  .if [xsi].pButtons == NULL
    mov xdi, $New(DataCollection)
    .if xax != NULL
      OCall xdi::DataCollection.Init, xsi, 4, 4, 0
      mov [xsi].pButtons, xdi
    .endif
  .endif
  xor eax, eax
  .if [xsi].pButtons != NULL
    .if pTip != NULL
      invoke StrSize, pTip
    .endif
    lea edi, [eax + sizeof(NEO_CAPTION_ITEM)]
    MemAlloc edi, MEM_INIT_ZERO
    .if xax != NULL
      mov xbx, xax
      m2m [xbx].NEO_CAPTION_ITEM.dCommand, dCommand, eax
      m2m [xbx].NEO_CAPTION_ITEM.xSymbol, xSymbol, xax
      .if pTip != NULL
        invoke StrCopy, addr [xbx].NEO_CAPTION_ITEM.cTip, pTip
      .endif
      OCall [xsi].pButtons::DataCollection.Insert, xbx
      OCall xsi.UpdateLayout
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.DefProc
; Purpose:    Default processing of a window message. Redefine it for MDI windows.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result, depends on the message.

Method NeoWindow.DefProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke DefWindowProc, [xcx].hWnd, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.DelCaptionButton
; Purpose:    Remove a button from the caption.
; Arguments:  Arg1: ID of the button.
; Return:     eax = TRUE if succeeded.

Method NeoWindow.DelCaptionButton, uses xbx xsi, dCommand:DWORD
  SetObject xsi
  OCall xsi.FindCaptionItem, dCommand
  .if xax != NULL
    mov xbx, xax
    m2z [xsi].dHotItem                                  ;The other buttons get another number
    m2z [xsi].dPushedItem
    OCall [xsi].pButtons::DataCollection.Dispose, xbx
    OCall xsi.UpdateLayout
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.Done
; Purpose:    Finalize the NeoWindow object.
; Arguments:  None.
; Return:     Nothing.

Method NeoWindow.Done, uses xsi
  SetObject xsi
  .if [xsi].pTheme != NULL
    OCall [xsi].pTheme::NeoTheme.Delete, xsi
    m2z [xsi].pTheme
  .endif
  .if [xsi].pButtons != NULL
    Destroy [xsi].pButtons
    m2z [xsi].pButtons
  .endif
  OCall [xsi].Canvas::PixelCanvas.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.DrawArrow
; Purpose:    Draw a smooth arrow (chevron) in the center of a RECT.
; Arguments:  Arg1: -> RECT.
;             Arg2: NEO_ARROW_xxx.
;             Arg3: Color.
; Return:     Nothing.

Method NeoWindow.DrawArrow, uses xbx xdi xsi, pRect:PRECT, dDirection:DWORD, dColor:COLORREF
  local Points[3]:PXC_POINT, r4CenterX:REAL4, r4CenterY:REAL4, r4Size:REAL4, r4Line:REAL4
  local sdValue:SDWORD

  SetObject xsi
  mov xbx, pRect
  fld $CReal4(0.5)
  mov eax, [xbx].RECT.left
  add eax, [xbx].RECT.right
  dec eax                                               ;PixelCanvas: x.0 = center of a pixel
  mov sdValue, eax
  fild sdValue
  fmul st(0), st(1)
  fstp r4CenterX
  mov eax, [xbx].RECT.top
  add eax, [xbx].RECT.bottom
  dec eax                                               ;PixelCanvas: x.0 = center of a pixel
  mov sdValue, eax
  fild sdValue
  fmul st(0), st(1)
  fstp r4CenterY
  fstp st(0)

  fild [xsi].dDpi                                       ;Arrow: 8 x 4 pixels, line: 1.5 pixels
  fmul $CReal4(0.020833333)                             ;2/96
  fstp r4Size
  fild [xsi].dDpi
  fmul $CReal4(0.015625)                                ;1.5/96
  fstp r4Line

  ;Arrow up: (-2, 1), (0, -1), (2, 1) * r4Size. Down: y negated. Left, right: x and y swapped
  fld r4Size
  .if dDirection == NEO_ARROW_DOWN || dDirection == NEO_ARROW_RIGHT
    fchs
  .endif                                                ;st(0) = Size with sign
  lea xdi, Points
  .if dDirection == NEO_ARROW_UP || dDirection == NEO_ARROW_DOWN
    fld r4CenterX
    fsub r4Size
    fsub r4Size
    fstp [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.x
    fld r4CenterY
    fadd st(0), st(1)
    fst  [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.y
    fstp [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.y
    fld r4CenterX
    fst  [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.x
    fadd r4Size
    fadd r4Size
    fstp [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.x
    fsubr r4CenterY
    fstp [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.y
  .else
    fld r4CenterY
    fsub r4Size
    fsub r4Size
    fstp [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.y
    fld r4CenterX
    fadd st(0), st(1)
    fst  [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.x
    fstp [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.x
    fld r4CenterY
    fst  [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.y
    fadd r4Size
    fadd r4Size
    fstp [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.y
    fsubr r4CenterX
    fstp [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.x
  .endif

  or dColor, 0FF000000h                                 ;Opaque
  OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Points, 3, r4Line, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.DrawMessageIcon
; Purpose:    Draw the icon of a message: a disk with a sign.
; Arguments:  Arg1: -> RECT, a square.
;             Arg2: NMK_xxx.
; Return:     Nothing.

Method NeoWindow.DrawMessageIcon, uses xbx xdi xsi, pRect:PRECT, dKind:DWORD
  local hPrevFont:HFONT, dClrSign:COLORREF, dRadius:DWORD

  SetObject xsi
  mov eax, dKind
  .if eax != NMK_NONE && eax <= NMK_QUESTION
    mov xbx, pRect
    mov eax, [xbx].RECT.right
    sub eax, [xbx].RECT.left
    inc eax
    shr eax, 1
    mov dRadius, eax
    OCall [xsi].pTheme::NeoTheme.GetMessageColor, dKind, TRUE
    mov edi, eax
    OCall xsi.FillBox, xbx, dRadius, edi
    OCall xsi.GetColor, NTC_WINDOW
    mov dClrSign, eax
    .if dKind == NMK_QUESTION
      mov edi, [xsi].dDpi
      OCall [xsi].pTheme::NeoTheme.GetBoldFont, edi
      mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
      invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
      invoke SetTextColor, [xsi].Canvas.hDC, dClrSign
      invoke DrawText, [xsi].Canvas.hDC, $OfsCStr("?"), 1, xbx, \
                       DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX
      invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
      invoke GdiFlush
    .else
      mov edi, dKind
      add edi, NEO_SYM_INFO - NMK_INFO
      OCall xsi.DrawSymbol, xbx, edi, dClrSign
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.DrawSymbol
; Purpose:    Draw a symbol in the center of a rectangle.
; Arguments:  Arg1: -> RECT.
;             Arg2: NEO_SYM_xxx.
;             Arg3: Color.
; Return:     Nothing.

Method NeoWindow.DrawSymbol, uses xbx xdi xsi, pRect:PRECT, dSymbol:DWORD, dColor:COLORREF
  local r4Unit:REAL4, r4MidX:REAL4, r4MidY:REAL4, r4Line:REAL4, sdWork:SDWORD
  local r4X1:REAL4, r4Y1:REAL4, r4X2:REAL4, r4Y2:REAL4

  SetObject xsi
  mov xbx, pRect
  or dColor, 0FF000000h
  fild [xsi].dDpi
  fmul $CReal4(0.010416667)                             ;1/96
  fstp r4Unit
  mov eax, [xbx].RECT.left
  add eax, [xbx].RECT.right
  dec eax                                               ;PixelCanvas: x.0 = center of a pixel
  mov sdWork, eax
  fild sdWork
  fmul $CReal4(0.5)
  fstp r4MidX
  mov eax, [xbx].RECT.top
  add eax, [xbx].RECT.bottom
  dec eax
  mov sdWork, eax
  fild sdWork
  fmul $CReal4(0.5)
  fstp r4MidY
  mov eax, dSymbol
  imul eax, eax, 9*sizeof(REAL4)
  lea xdi, NeoSymbols
  add xdi, xax
  fld REAL4 ptr [xdi + 8*sizeof(REAL4)]
  fmul r4Unit
  fstp r4Line
  mov ebx, 2
  .while ebx != 0
    fld REAL4 ptr [xdi]
    fmul r4Unit
    fadd r4MidX
    fstp r4X1
    fld REAL4 ptr [xdi + sizeof(REAL4)]
    fmul r4Unit
    fadd r4MidY
    fstp r4Y1
    fld REAL4 ptr [xdi + 2*sizeof(REAL4)]
    fmul r4Unit
    fadd r4MidX
    fstp r4X2
    fld REAL4 ptr [xdi + 3*sizeof(REAL4)]
    fmul r4Unit
    fadd r4MidY
    fstp r4Y2
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4X1, r4Y1, r4X2, r4Y2, r4Line, dColor
    add xdi, 4*sizeof(REAL4)
    dec ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.FillBox
; Purpose:    Fill a RECT with smooth round corners.
; Arguments:  Arg1: -> RECT.
;             Arg2: Corner radius in pixels, 0 = square.
;             Arg3: Color.
; Return:     Nothing.

Method NeoWindow.FillBox, uses xbx xsi, pRect:PRECT, dRadius:DWORD, dColor:COLORREF
  local dWidth:DWORD, dHeight:DWORD, Rct:RECT, sdValue:SDWORD
  local r4Left:REAL4, r4Top:REAL4, r4Right:REAL4, r4Bottom:REAL4, r4Line:REAL4

  SetObject xsi
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov dWidth, eax
  mov ecx, [xbx].RECT.bottom
  sub ecx, [xbx].RECT.top
  mov dHeight, ecx
  .if SDWORD ptr eax > 0 && SDWORD ptr ecx > 0
    ;The style limits the corners, but a circle stays a circle
    mov edx, dRadius
    lea edx, [edx + edx + 1]
    .if [xsi].pTheme != NULL && (eax != ecx || edx < eax)
      mov xcx, [xsi].pTheme
      .if [xcx].$Obj(NeoTheme).dRadius < 255
        mov eax, [xcx].$Obj(NeoTheme).dRadius
        OCall xsi.Scale, eax
        uMin eax, dRadius, eax
        mov dRadius, eax
      .endif
    .endif
    .if dRadius == 0
      or dColor, 0FF000000h
      OCall [xsi].Canvas::PixelCanvas.FillArea, xbx, dColor, PXC_OP_COPY
    .else
      ;Two thick smooth lines with round ends are the upper and the lower part, a RECT is the middle
      or dColor, 0FF000000h
      mov eax, dWidth
      mov ecx, dHeight
      sMin eax, ecx, eax
      shr eax, 1
      uMin eax, dRadius, eax
      mov dRadius, eax
      CloneRect Rct, RECT ptr [xbx], xax
      mov eax, dRadius
      add Rct.top, eax
      sub Rct.bottom, eax
      add eax, Rct.left
      mov sdValue, eax
      fild sdValue
      fsub $CReal4(0.5)
      fstp r4Left
      mov eax, Rct.right
      sub eax, dRadius
      mov sdValue, eax
      fild sdValue
      fsub $CReal4(0.5)
      fstp r4Right
      fild Rct.top
      fsub $CReal4(0.5)
      fstp r4Top
      fild Rct.bottom
      fsub $CReal4(0.5)
      fstp r4Bottom
      fild dRadius
      fadd st(0), st(0)
      fstp r4Line
      OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4Left, r4Top, r4Right, r4Top, r4Line, dColor
      mov eax, Rct.bottom
      .if SDWORD ptr eax > Rct.top
        OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4Left, r4Bottom, r4Right, r4Bottom, \
                                                        r4Line, dColor
        OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, dColor, PXC_OP_COPY
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.FindCaptionItem
; Purpose:    Search an extra button of the caption.
; Arguments:  Arg1: ID of the button.
; Return:     xax -> NEO_CAPTION_ITEM or NULL.

Method NeoWindow.FindCaptionItem, uses xbx xsi, dCommand:DWORD
  SetObject xsi
  mov ebx, NEO_HTBUTTON
  .repeat
    OCall xsi.GetCaptionItem, ebx
    .break .if xax == NULL
    mov ecx, dCommand
    .break .if ecx == [xax].NEO_CAPTION_ITEM.dCommand
    inc ebx
  .until FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.GetAlertColor
; Purpose:    Return a color of the alert caption for the present state of the window.
; Arguments:  Arg1: NAC_xxx.
; Return:     eax = COLORREF, CLR_INVALID if there is none: no alert or high contrast.

Method NeoWindow.GetAlertColor, uses xbx xsi, dColumn:DWORD
  SetObject xsi
  mov eax, CLR_INVALID
  mov xdx, [xsi].pTheme
  .if [xsi].dAlertKind != NMK_NONE && !([xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST)
    xor ebx, ebx
    .if [xsi].dAlertFlags & NCA_PHASE
      mov ebx, 2*NAC_COUNT
    .elseif !([xsi].dWndState & NWS_ACTIVE)
      mov ebx, NAC_COUNT
    .endif
    .if [xsi].dAlertKind == NMK_ERROR
      add ebx, 3*NAC_COUNT
    .endif
    lea xax, NeoAlertColors
    lea xbx, [xax + sizeof(COLORREF)*xbx]
    mov ecx, dColumn
    .if ecx == NAC_DISABLED
      mov eax, [xbx + sizeof(COLORREF)*NAC_TEXT]        ;Title of an inactive window
      .if [xsi].dWndState & NWS_ACTIVE
        mov ebx, [xbx + sizeof(COLORREF)*NAC_BACK]
        OCall [xsi].pTheme::NeoTheme.MixColors, eax, ebx, 112
      .endif
    .else
      mov eax, [xbx + sizeof(COLORREF)*xcx]
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.GetButtonRect
; Purpose:    Return the position of a caption button.
; Arguments:  Arg1: HTCLOSE, HTMAXBUTTON, HTMINBUTTON or NEO_HTBUTTON + index of an extra button.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the window has this button.

Method NeoWindow.GetButtonRect, uses xbx xdi xsi, dItem:DWORD, pRect:PRECT
  local CRect:RECT, dWidth:DWORD, dSpace:DWORD

  SetObject xsi
  mov xdi, pRect
  mov ebx, $32($invoke(GetWindowLongPtr, [xsi].hWnd, GWL_STYLE))
  .if dItem >= NEO_HTBUTTON
    OCall xsi.GetCaptionItem, dItem
    .if xax == NULL
      ExitMethod
    .endif
    ;Number of buttons of Windows
    xor ecx, ecx
    .ifBitSet ebx, WS_SYSMENU
      inc ecx
      .ifBitSet ebx, WS_MAXIMIZEBOX
        inc ecx
      .endif
      .ifBitSet ebx, WS_MINIMIZEBOX
        inc ecx
      .endif
    .endif
    mov xdx, [xsi].pButtons
    add ecx, [xdx].$Obj(DataCollection).dCount          ;Position of the first extra button + 1
    mov ebx, ecx
    ;Hide them if the window can't be moved any more
    invoke GetClientRect, [xsi].hWnd, addr CRect
    OCall xsi.Scale, NEO_CAPTION_BUTTON
    mov dWidth, eax
    mul ebx
    mov dSpace, eax
    OCall xsi.Scale, NEO_CAPTION_ICON + 2*NEO_CAPTION_GAP + NEO_CAPTION_DRAG
    add eax, dSpace
    .if SDWORD ptr eax > CRect.right
      xor eax, eax
      ExitMethod
    .endif
    dec ebx
    sub ebx, dItem
    add ebx, NEO_HTBUTTON
    jmp @@Place
  .endif
  .ifBitClr ebx, WS_SYSMENU
    xor eax, eax
    ExitMethod
  .endif
  xor ecx, ecx                                          ;Position from the right side
  .if dItem != HTCLOSE
    inc ecx
    .if dItem == HTMAXBUTTON
      .ifBitClr ebx, WS_MAXIMIZEBOX
        xor eax, eax
        ExitMethod
      .endif
    .else
      .ifBitClr ebx, WS_MINIMIZEBOX
        xor eax, eax
        ExitMethod
      .endif
      .ifBitSet ebx, WS_MAXIMIZEBOX
        inc ecx
      .endif
    .endif
  .endif
  mov ebx, ecx
  invoke GetClientRect, [xsi].hWnd, addr CRect
  OCall xsi.Scale, NEO_CAPTION_BUTTON
  mov dWidth, eax
@@Place:
  mov eax, dWidth
  mul ebx
  mov ecx, CRect.right
  sub ecx, eax
  mov [xdi].RECT.right, ecx
  sub ecx, dWidth
  mov [xdi].RECT.left, ecx
  m2z [xdi].RECT.top
  m2m [xdi].RECT.bottom, [xsi].dCaptionHeight, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.GetCaptionBack
; Purpose:    Return the background of the caption.
; Arguments:  None.
; Return:     eax = NTC_xxx: NTC_CAPTION if the style has an own color for it, otherwise the
;             background of the window.


Method NeoWindow.GetCaptionBack
  SetObject xcx
  mov eax, [xcx].dBackColor
  mov xdx, [xcx].pTheme
  .if xdx != NULL
    mov edx, [xdx].$Obj(NeoTheme).dState
    .if (edx & NTS_CAPTION) || ([xcx].dAlertKind != NMK_NONE && !(edx & NTS_HIGHCONTRAST))
      mov eax, NTC_CAPTION
      .ifBitClr [xcx].dWndState, NWS_ACTIVE
        mov eax, NTC_CAPTION_INACTIVE
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.GetCaptionIcon
; Purpose:    Return the icon of the window.
; Arguments:  None.
; Return:     xax = Icon HANDLE, zero if the window has none.

Method NeoWindow.GetCaptionIcon, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hWnd, WM_GETICON, ICON_SMALL2, 0
  .if xax == 0
    invoke GetClassLongPtr, [xsi].hWnd, GCLP_HICONSM
    .if xax == 0
      invoke GetClassLongPtr, [xsi].hWnd, GCLP_HICON
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.GetCaptionItem
; Purpose:    Return an extra button of the caption.
; Arguments:  Arg1: NEO_HTBUTTON + index.
; Return:     xax -> NEO_CAPTION_ITEM or NULL.

Method NeoWindow.GetCaptionItem,, dItem:DWORD
  SetObject xcx
  xor eax, eax
  mov xdx, [xcx].pButtons
  mov ecx, dItem
  sub ecx, NEO_HTBUTTON
  .if xdx != NULL && ecx < [xdx].$Obj(DataCollection).dCount
    mov eax, ecx
    OCall xdx::DataCollection.ItemAt, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.GetCaptionSpace
; Purpose:    Return the free area of the caption between the icon and the buttons.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoWindow.GetCaptionSpace, uses xbx xsi, pRect:PRECT
  local BtnRect:RECT

  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  m2m [xbx].RECT.bottom, [xsi].dCaptionHeight, eax
  OCall xsi.Scale, NEO_CAPTION_GAP
  mov [xbx].RECT.left, eax
  OCall xsi.GetCaptionIcon
  .if xax != 0
    OCall xsi.Scale, NEO_CAPTION_ICON
    add [xbx].RECT.left, eax
    OCall xsi.Scale, NEO_CAPTION_GAP
    add [xbx].RECT.left, eax
  .endif
  ;Up to the first button
  OCall xsi.GetButtonRect, NEO_HTBUTTON, addr BtnRect
  .if eax == FALSE
    OCall xsi.GetButtonRect, HTMINBUTTON, addr BtnRect
  .endif
  .if eax == FALSE
    OCall xsi.GetButtonRect, HTMAXBUTTON, addr BtnRect
  .endif
  .if eax == FALSE
    OCall xsi.GetButtonRect, HTCLOSE, addr BtnRect
  .endif
  .if eax != FALSE
    m2m [xbx].RECT.right, BtnRect.left, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.GetColor
; Purpose:    Return a color of the theme.
; Arguments:  Arg1: NTC_xxx.
; Return:     eax = COLORREF.

Method NeoWindow.GetColor, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  mov ebx, dIndex
  .if [xsi].dBackColor == NTC_CAPTION || [xsi].dBackColor == NTC_CAPTION_INACTIVE
    .if ebx < NTC_COUNT
      lea xax, NeoCaptionColors                         ;A bar in the caption
      movzx ebx, BYTE ptr [xax + xbx]
      .if ebx == NTC_CAPTION
        mov ebx, [xsi].dBackColor
      .endif
    .endif
    .if [xsi].pBarHost != NULL
      OCall [xsi].pBarHost::NeoWindow.GetColor, ebx     ;The caption can have an alert color
      ExitMethod
    .endif
  .elseif [xsi].dAlertKind != NMK_NONE && ebx >= NTC_CAPTION && \
          (ebx <= NTC_CAPTION_CHECK || ebx == NTC_CAPTION_INACTIVE)
    xor eax, eax                                        ;NAC_BACK
    .if ebx != NTC_CAPTION_INACTIVE
      lea xax, NeoAlertMap
      movzx eax, BYTE ptr [xax + xbx - NTC_CAPTION]
    .endif
    OCall xsi.GetAlertColor, eax
    .if eax != CLR_INVALID
      ExitMethod
    .endif
  .endif
  OCall [xsi].pTheme::NeoTheme.GetColor, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.GetWorkRect
; Purpose:    Return the area of the content: the client area without caption and menu bar.
; Arguments:  Arg1: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoWindow.GetWorkRect, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  mov eax, [xsi].dCaptionHeight
  add eax, [xsi].dBarHeight
  add eax, [xsi].dBarRow
  .if SDWORD ptr eax > [xbx].RECT.bottom
    mov eax, [xbx].RECT.bottom
  .endif
  mov [xbx].RECT.top, eax
  .if [xsi].dAlertKind != NMK_NONE                      ;Frame of an alert caption
    OCall xsi.Scale, NEO_ALERT_FRAME
    add [xbx].RECT.left, eax
    sub [xbx].RECT.right, eax
    sub [xbx].RECT.bottom, eax
    mov ecx, [xbx].RECT.top
    .if SDWORD ptr ecx > [xbx].RECT.bottom
      mov [xbx].RECT.bottom, ecx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.HitTest
; Purpose:    Tell Windows which part of the frame is at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = HTxxx.

Method NeoWindow.HitTest, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local CRect:RECT, BtnRect:RECT, Pnt:POINT, dGrip:DWORD, dButton:DWORD

  SetObject xsi
  mov eax, sdY
  .if [xsi].dCaptionHeight == 0 || SDWORD ptr eax >= [xsi].dCaptionHeight
    mov ebx, HTCLIENT
    .ifBitSet [xsi].dWndState, NWS_SIZEGRIP
      OCall xsi.IsSizable
      .if eax != FALSE
        invoke GetClientRect, [xsi].hWnd, addr CRect
        OCall xsi.Scale, NEO_SIZE_GRIP
        sub CRect.right, eax
        sub CRect.bottom, eax
        mov eax, sdX
        mov ecx, sdY
        .if SDWORD ptr eax >= CRect.right && SDWORD ptr ecx >= CRect.bottom
          mov ebx, HTBOTTOMRIGHT
        .endif
      .endif
    .endif
    mov eax, ebx
    ExitMethod
  .endif

  ;Buttons
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  m2z dButton
  mov ebx, HTCLOSE
  .repeat
    OCall xsi.GetButtonRect, ebx, addr BtnRect
    .if eax != FALSE
      invoke IsPntInRect, addr Pnt, addr BtnRect
      .if eax != FALSE
        mov dButton, ebx
      .endif
    .endif
    .if ebx == HTCLOSE
      mov ebx, HTMAXBUTTON
    .elseif ebx == HTMAXBUTTON
      mov ebx, HTMINBUTTON
    .else
      xor ebx, ebx
    .endif
  .until ebx == 0
  mov ebx, NEO_HTBUTTON
  .repeat
    OCall xsi.GetButtonRect, ebx, addr BtnRect
    .break .if eax == FALSE
    invoke IsPntInRect, addr Pnt, addr BtnRect
    .if eax != FALSE
      mov dButton, ebx
    .endif
    inc ebx
  .until FALSE
  invoke IsPntInRect, addr Pnt, addr [xsi].MenuRect
  .if eax != FALSE
    mov dButton, HTCLIENT                               ;NeoMenu gets the mouse
  .endif

  ;Sizing at the top edge. The other edges are outside of the client area
  m2z dGrip
  invoke IsZoomed, [xsi].hWnd
  .if eax == FALSE
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
    .ifBitSet eax, WS_THICKFRAME
      invoke DpiGetSystemMetric, SM_CYSIZEFRAME, [xsi].dDpi
      mov ebx, eax
      invoke DpiGetSystemMetric, SM_CXPADDEDBORDER, [xsi].dDpi
      add eax, ebx
      .if dButton != 0
        shr eax, 1
      .endif
      mov dGrip, eax
    .endif
  .endif
  mov eax, sdY
  .if SDWORD ptr eax < dGrip
    invoke GetClientRect, [xsi].hWnd, addr CRect
    mov ecx, sdX
    mov edx, CRect.right
    sub edx, dGrip
    .if SDWORD ptr ecx < dGrip
      mov eax, HTTOPLEFT
    .elseif SDWORD ptr ecx >= edx
      mov eax, HTTOPRIGHT
    .else
      mov eax, HTTOP
    .endif
    ExitMethod
  .endif

  mov eax, dButton
  .if eax == 0
    OCall xsi.Scale, NEO_CAPTION_ICON + 2*NEO_CAPTION_GAP
    mov ecx, eax
    mov ebx, HTCAPTION
    .if SDWORD ptr ecx > sdX
      OCall xsi.GetCaptionIcon
      .if xax != 0
        mov ebx, HTSYSMENU
      .endif
    .endif
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.Invalidate
; Purpose:    Request a repaint.
; Arguments:  None.
; Return:     Nothing.

Method NeoWindow.Invalidate
  SetObject xcx
  .if [xcx].hWnd != 0
    invoke InvalidateRect, [xcx].hWnd, NULL, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.InvalidateCaption
; Purpose:    Request a repaint of the caption and the menu bar.
; Arguments:  None.
; Return:     Nothing.

Method NeoWindow.InvalidateCaption, uses xsi
  local Rct:RECT

  SetObject xsi
  .if [xsi].dCaptionHeight != 0
    invoke GetClientRect, [xsi].hWnd, addr Rct
    mov eax, [xsi].dCaptionHeight
    add eax, [xsi].dBarHeight
    mov Rct.bottom, eax
    invoke InvalidateRect, [xsi].hWnd, addr Rct, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.IsButton
; Purpose:    Check if a hit test code belongs to a button of the caption.
; Arguments:  Arg1: HTxxx or NEO_HTBUTTON + index.
; Return:     eax = TRUE or FALSE.

Method NeoWindow.IsButton,, dItem:DWORD
  mov ecx, dItem
  xor eax, eax
  .if ecx == HTCLOSE || ecx == HTMAXBUTTON || ecx == HTMINBUTTON || \
      (ecx >= NEO_HTBUTTON && ecx < NEO_HTBUTTON + 100h)
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.IsSizable
; Purpose:    Check if the user can change the size now.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoWindow.IsSizable, uses xsi
  SetObject xsi
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  .if (eax & WS_THICKFRAME) && !(eax & (WS_MAXIMIZE or WS_MINIMIZE))
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.Layout
; Purpose:    Arrange the controls. Descendants redefine it. It can be called before they exist.
; Arguments:  None.
; Return:     Nothing.

Method NeoWindow.Layout
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnActivate
; Purpose:    Event procedure for WM_ACTIVATE message. Remember the control that has the focus.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of DefProc.

Method NeoWindow.OnActivate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if ax == WA_INACTIVE
    invoke GetFocus
    OCall xsi.SaveFocus, xax
  .endif
  OCall xsi.DefProc, WM_ACTIVATE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message. Show the system menu if the caption was
;             clicked. Windows does it only for a caption that it paints itself.
; Arguments:  Arg1: First message parameter, clicked window.
;             Arg2: Second message parameter, screen position. -1 = keyboard.
; Return:     xax = Zero if handled.

Method NeoWindow.OnContextMenu, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  xor ebx, ebx
  mov xax, wParam
  .if ([xsi].dWndState & NWS_FRAME) && xax == [xsi].hWnd && DWORD ptr lParam != -1
    invoke SendMessage, [xsi].hWnd, WM_NCHITTEST, 0, lParam
    .if eax == HTCAPTION || eax == HTSYSMENU
      inc ebx
    .endif
  .endif
  .if ebx != 0
    invoke GetSystemMenu, [xsi].hWnd, FALSE
    .if xax != 0
      mov xdi, xax
      ;State of the items, as Windows does it
      invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
      mov ebx, eax
      mov eax, MF_GRAYED
      .ifBitSet ebx, WS_MAXIMIZE
        mov eax, MF_ENABLED
      .endif
      invoke EnableMenuItem, xdi, SC_RESTORE, eax
      mov eax, MF_ENABLED
      .ifBitSet ebx, WS_MAXIMIZE
        mov eax, MF_GRAYED
      .endif
      invoke EnableMenuItem, xdi, SC_MOVE, eax
      mov eax, MF_GRAYED
      .if !(ebx & WS_MAXIMIZE) && (ebx & WS_THICKFRAME)
        mov eax, MF_ENABLED
      .endif
      invoke EnableMenuItem, xdi, SC_SIZE, eax
      mov eax, MF_GRAYED
      .if !(ebx & WS_MAXIMIZE) && (ebx & WS_MAXIMIZEBOX)
        mov eax, MF_ENABLED
      .endif
      invoke EnableMenuItem, xdi, SC_MAXIMIZE, eax
      mov eax, MF_GRAYED
      .ifBitSet ebx, WS_MINIMIZEBOX
        mov eax, MF_ENABLED
      .endif
      invoke EnableMenuItem, xdi, SC_MINIMIZE, eax
      PntS2Pnt Pnt, lParam
      DCall [xsi].hWnd::NeoPopupMenu.Track, [xsi].pTheme, xdi, Pnt.x, Pnt.y
      .if eax != 0
        invoke PostMessage, [xsi].hWnd, WM_SYSCOMMAND, xax, 0
      .endif
    .endif
    xor eax, eax
  .else
    OCall xsi.DefProc, WM_CONTEXTMENU, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].pTheme == NULL                              ;SetTheme was not called before
    OCall xsi.SetTheme, NULL
  .else
    OCall [xsi].pTheme::NeoTheme.Insert, xsi
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].pTheme != NULL
    OCall [xsi].pTheme::NeoTheme.Delete, xsi            ;No repaint any more
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message. A top level window moved to a monitor with
;             another DPI or the display scale was changed.
; Arguments:  Arg1: First message parameter: LOWORD = new DPI.
;             Arg2: Second message parameter: -> suggested window RECT.
; Return:     eax = Zero.

Method NeoWindow.OnDpiChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dWidth:DWORD, dHeight:DWORD

  SetObject xsi
  movzx eax, wParam.DOUBLEWORD.LoWrd
  mov [xsi].dDpi, eax
  mov xbx, lParam
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov dWidth, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov dHeight, eax
  invoke SetWindowPos, [xsi].hWnd, NULL, [xbx].RECT.left, [xbx].RECT.top, dWidth, dHeight, \
                       SWP_NOZORDER or SWP_NOACTIVATE or SWP_FRAMECHANGED
  OCall xsi.UpdateLayout
  ;The child windows get the new DPI after this message, then a toolbar has another size
  invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message (child windows of per monitor v2
;             processes).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnDpiParent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke DpiGetForWindow, [xsi].hWnd
  mov [xsi].dDpi, eax
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnDwmColor
; Purpose:    Event procedure for WM_DWMCOLORIZATIONCOLORCHANGED message. New color of the border.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnDwmColor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].pTheme::NeoTheme.Refresh
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnEraseBkgnd
; Purpose:    Event procedure for WM_ERASEBKGND message. Render paints the background.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoWindow.OnEraseBkgnd,, wParam:WPARAM, lParam:LPARAM
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcActivate
; Purpose:    Event procedure for WM_NCACTIVATE message.
; Arguments:  Arg1: TRUE = active.
;             Arg2: Second message parameter.
; Return:     xax = Result of DefProc.

Method NeoWindow.OnNcActivate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitSet [xsi].dWndState, NWS_FRAME
    BitClr [xsi].dWndState, NWS_ACTIVE
    .if wParam != FALSE
      BitSet [xsi].dWndState, NWS_ACTIVE
      .if ([xsi].dAlertFlags & NCA_RUNNING) && [xsi].dAlertStep != 0
        OCall xsi.StopAlert                             ;The user has come to the window
      .endif
    .endif
    .if [xsi].hCaptionBar != 0 && [xsi].dBarRight != 0
      OCall xsi.UpdateBarColor
    .endif
    OCall xsi.InvalidateCaption
    .if [xsi].dAlertKind != NMK_NONE
      OCall xsi.UpdateAlert                             ;The frame changes its color too
    .endif
    OCall xsi.DefProc, WM_NCACTIVATE, wParam, -1        ;-1: don't paint a caption
  .else
    OCall xsi.DefProc, WM_NCACTIVATE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcCalcSize
; Purpose:    Event procedure for WM_NCCALCSIZE message. The client area starts at the top of the
;             window. Windows keeps its invisible sizing border at the other sides.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> window RECT, becomes the client RECT.
; Return:     xax = Zero.
; Note:       A maximized window is larger than the monitor by the size of its border. An auto-hide
;             taskbar needs one free pixel, otherwise it does not come back.

Method NeoWindow.OnNcCalcSize, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdTop:SDWORD, AppBar:APPBARDATA, MonInfo:MONITORINFO

  SetObject xsi
  .ifBitClr [xsi].dWndState, NWS_FRAME
    OCall xsi.DefProc, WM_NCCALCSIZE, wParam, lParam
  .else
    mov xdi, lParam
    m2m sdTop, [xdi].RECT.top, eax
    OCall xsi.DefProc, WM_NCCALCSIZE, wParam, lParam
    invoke IsZoomed, [xsi].hWnd
    .if eax != FALSE
      invoke DpiGetSystemMetric, SM_CYSIZEFRAME, [xsi].dDpi
      add sdTop, eax
      invoke DpiGetSystemMetric, SM_CXPADDEDBORDER, [xsi].dDpi
      add sdTop, eax
      m2m [xdi].RECT.top, sdTop, eax

      invoke MemZero, addr AppBar, sizeof(APPBARDATA)
      mov AppBar.cbSize, sizeof(APPBARDATA)
      invoke SHAppBarMessage, ABM_GETSTATE, addr AppBar
      .ifBitSet eax, ABS_AUTOHIDE
        mov MonInfo.cbSize, sizeof(MONITORINFO)
        invoke MonitorFromWindow, [xsi].hWnd, MONITOR_DEFAULTTONEAREST
        lea xdx, MonInfo
        invoke GetMonitorInfo, xax, xdx
        CloneRect AppBar.rc, MonInfo.rcMonitor, xax
        mov ebx, ABE_LEFT
        .while ebx <= ABE_BOTTOM
          mov AppBar.uEdge, ebx
          invoke SHAppBarMessage, ABM_GETAUTOHIDEBAREX, addr AppBar
          .if xax != 0
            .if ebx == ABE_LEFT
              inc [xdi].RECT.left
            .elseif ebx == ABE_TOP
              inc [xdi].RECT.top
            .elseif ebx == ABE_RIGHT
              dec [xdi].RECT.right
            .else
              dec [xdi].RECT.bottom
            .endif
          .endif
          inc ebx
        .endw
      .endif
    .else
      m2m [xdi].RECT.top, sdTop, eax
    .endif
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcCreate
; Purpose:    Event procedure for WM_NCCREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> CREATESTRUCT.
; Return:     xax = Result of DefProc.

Method NeoWindow.OnNcCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke DpiGetForWindow, [xsi].hWnd
  mov [xsi].dDpi, eax
  mov xbx, lParam
  mov eax, [xbx].CREATESTRUCT.style
  .ifBitClr eax, WS_CHILD
    and eax, WS_CAPTION
    .if eax == WS_CAPTION
      BitSet [xsi].dWndState, NWS_FRAME
    .endif
  .endif
  OCall xsi.DefProc, WM_NCCREATE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcHitTest
; Purpose:    Event procedure for WM_NCHITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, screen position.
; Return:     xax = HTxxx.

Method NeoWindow.OnNcHitTest, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  OCall xsi.DefProc, WM_NCHITTEST, wParam, lParam
  .if eax == HTCLIENT && ([xsi].dWndState & NWS_FRAME)
    PntS2Pnt Pnt, lParam
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    OCall xsi.HitTest, Pnt.x, Pnt.y
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcLButtonDbl, NeoWindow.OnNcLButtonDown
; Purpose:    Event procedures for WM_NCLBUTTONDBLCLK and WM_NCLBUTTONDOWN messages.
; Arguments:  Arg1: First message parameter, HTxxx.
;             Arg2: Second message parameter.
; Return:     xax = Zero if handled.

Method NeoWindow.OnNcLButtonDbl, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsButton, DWORD ptr wParam
  .if eax != FALSE
    OCall xsi.OnNcLButtonDown, wParam, lParam           ;The second click counts too
  .else
    OCall xsi.DefProc, WM_NCLBUTTONDBLCLK, wParam, lParam
  .endif
MethodEnd

Method NeoWindow.OnNcLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsButton, DWORD ptr wParam
  .if eax != FALSE && ([xsi].dWndState & NWS_FRAME)
    mov eax, DWORD ptr wParam
    mov [xsi].dPushedItem, eax                          ;Windows would paint its own button
    mov [xsi].dHotItem, eax
    invoke SendMessage, [xsi].hButtonTip, TTM_POP, 0, 0
    OCall xsi.InvalidateCaption
    xor eax, eax
  .else
    OCall xsi.DefProc, WM_NCLBUTTONDOWN, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcLButtonUp
; Purpose:    Event procedure for WM_NCLBUTTONUP message.
; Arguments:  Arg1: First message parameter, HTxxx.
;             Arg2: Second message parameter.
; Return:     xax = Zero if handled.

Method NeoWindow.OnNcLButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dPushedItem
  .if ebx != 0
    m2z [xsi].dPushedItem
    OCall xsi.InvalidateCaption
    .if ebx == DWORD ptr wParam && ebx >= NEO_HTBUTTON
      OCall xsi.GetCaptionItem, ebx
      .if xax != NULL && !([xax].NEO_CAPTION_ITEM.dState & NCB_DISABLED)
        mov ebx, [xax].NEO_CAPTION_ITEM.dCommand
        invoke PostMessage, [xsi].hWnd, WM_COMMAND, xbx, 0
      .endif
    .elseif ebx == DWORD ptr wParam
      .if ebx == HTCLOSE
        mov ebx, SC_CLOSE
      .elseif ebx == HTMINBUTTON
        mov ebx, SC_MINIMIZE
      .else
        invoke IsZoomed, [xsi].hWnd
        mov ebx, SC_MAXIMIZE
        .if eax != FALSE
          mov ebx, SC_RESTORE
        .endif
      .endif
      invoke PostMessage, [xsi].hWnd, WM_SYSCOMMAND, xbx, lParam
    .endif
    xor eax, eax
  .else
    OCall xsi.DefProc, WM_NCLBUTTONUP, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcMouseLeave
; Purpose:    Event procedure for WM_NCMOUSELEAVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of DefProc.

Method NeoWindow.OnNcMouseLeave, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  BitClr [xsi].dWndState, NWS_TRACKING
  mov eax, [xsi].dHotItem
  or eax, [xsi].dPushedItem
  .if eax != 0
    m2z [xsi].dHotItem
    m2z [xsi].dPushedItem
    OCall xsi.InvalidateCaption
  .endif
  OCall xsi.DefProc, WM_NCMOUSELEAVE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcMouseMove
; Purpose:    Event procedure for WM_NCMOUSEMOVE message.
; Arguments:  Arg1: First message parameter, HTxxx.
;             Arg2: Second message parameter.
; Return:     xax = Zero if handled.

Method NeoWindow.OnNcMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local TME:TRACKMOUSEEVENT

  SetObject xsi
  .ifBitSet [xsi].dWndState, NWS_FRAME
    mov ebx, DWORD ptr wParam
    OCall xsi.IsButton, ebx
    .if eax == FALSE
      xor ebx, ebx
    .endif
    .if [xsi].dPushedItem != 0
      invoke GetKeyState, VK_LBUTTON
      .if SWORD ptr ax >= 0                             ;Released outside of the window
        m2z [xsi].dPushedItem
        OCall xsi.InvalidateCaption
      .endif
    .endif
    .if ebx != [xsi].dHotItem
      mov [xsi].dHotItem, ebx
      OCall xsi.InvalidateCaption
      OCall xsi.ShowButtonTip, ebx
    .endif
    .ifBitClr [xsi].dWndState, NWS_TRACKING
      BitSet [xsi].dWndState, NWS_TRACKING
      mov TME.cbSize, sizeof(TRACKMOUSEEVENT)
      mov TME.dwFlags, TME_LEAVE or TME_NONCLIENT
      m2m TME.hwndTrack, [xsi].hWnd, xax
      m2z TME.dwHoverTime
      invoke TrackMouseEvent, addr TME
    .endif
    .if ebx != 0
      xor eax, eax
      ExitMethod
    .endif
  .endif
  OCall xsi.DefProc, WM_NCMOUSEMOVE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNcRButtonDown, NeoWindow.OnNcRButtonUp
; Purpose:    Event procedures for WM_NCRBUTTONDOWN and WM_NCRBUTTONUP messages. DefWindowProc checks
;             the position itself and doesn't know the caption, so WM_CONTEXTMENU is sent here.
; Arguments:  Arg1: First message parameter, HTxxx.
;             Arg2: Second message parameter, screen position.
; Return:     xax = Zero if handled.

Method NeoWindow.OnNcRButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if ([xsi].dWndState & NWS_FRAME) && (eax == HTCAPTION || eax == HTSYSMENU)
    xor eax, eax
  .else
    OCall xsi.DefProc, WM_NCRBUTTONDOWN, wParam, lParam
  .endif
MethodEnd

Method NeoWindow.OnNcRButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if ([xsi].dWndState & NWS_FRAME) && (eax == HTCAPTION || eax == HTSYSMENU)
    invoke SendMessage, [xsi].hWnd, WM_CONTEXTMENU, [xsi].hWnd, lParam
    xor eax, eax
  .else
    OCall xsi.DefProc, WM_NCRBUTTONUP, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNeoCapColor
; Purpose:    Event procedure for WM_NEO_CAPCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = COLORREF or 0FF000000h, zero = color of the theme.

Method NeoWindow.OnNeoCapColor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  mov xdx, [xsi].pTheme
  .if [xsi].dAlertKind != NMK_NONE && !([xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST)
    mov xax, wParam
    OCall xsi.GetColor, eax
    or eax, 0FF000000h
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNeoFocus
; Purpose:    Event procedure for WM_NEO_FOCUS message. A NeoControl got the focus. If another program
;             minimizes the window, this is the only way to know the control.
; Arguments:  Arg1: Window HANDLE of the control.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnNeoFocus,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SaveFocus, wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNeoFrame
; Purpose:    Event procedure for WM_NEO_FRAME message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the window paints its frame.

Method NeoWindow.OnNeoFrame,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .ifBitSet [xcx].dWndState, NWS_FRAME
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnNeoLayout
; Purpose:    Event procedure for WM_NEO_LAYOUT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnNeoLayout,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.UpdateLayout
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT

  SetObject xsi
  invoke BeginPaint, [xsi].hWnd, addr PS
  .if xax != 0
    CloneRect [xsi].UpdateRect, PS.rcPaint, xax
    OCall xsi.Render, PS.hdc
    invoke EndPaint, [xsi].hWnd, addr PS
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnPrintClient
; Purpose:    Event procedure for WM_PRINTCLIENT message (AnimateWindow, WM_PRINT).
; Arguments:  Arg1: First message parameter, DC HANDLE.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnPrintClient, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr [xsi].UpdateRect
  OCall xsi.Render, wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message. Give the focus back to the last control.
; Arguments:  Arg1: Window HANDLE that lost the focus. It is a control if the window is minimized.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SaveFocus, wParam
  invoke IsIconic, [xsi].hWnd
  .if eax == FALSE && [xsi].hFocusCtrl != 0
    invoke SetFocus, [xsi].hFocusCtrl
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnSetIcon, NeoWindow.OnSetText
; Purpose:    Event procedures for WM_SETICON and WM_SETTEXT messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of DefProc.

Method NeoWindow.OnSetIcon, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.DefProc, WM_SETICON, wParam, lParam
  mov xbx, xax
  .ifBitSet [xsi].dWndState, NWS_MENUCAPTION
    OCall xsi.UpdateLayout                              ;The menu bar is beside the icon
  .else
    OCall xsi.InvalidateCaption
  .endif
  mov xax, xbx
MethodEnd

Method NeoWindow.OnSetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.DefProc, WM_SETTEXT, wParam, lParam
  mov xbx, xax
  OCall xsi.InvalidateCaption
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnSettingChange, NeoWindow.OnSysColorChange, NeoWindow.OnThemeChanged
; Purpose:    Event procedures for WM_SETTINGCHANGE, WM_SYSCOLORCHANGE and WM_THEMECHANGED. They are
;             forwarded to the child windows. The theme repaints only if something has changed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].pTheme::NeoTheme.Refresh
  invoke SendChildrenMessage, [xsi].hWnd, WM_SETTINGCHANGE, wParam, lParam
  xor eax, eax
MethodEnd

Method NeoWindow.OnSysColorChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].pTheme::NeoTheme.Refresh
  invoke SendChildrenMessage, [xsi].hWnd, WM_SYSCOLORCHANGE, wParam, lParam
  xor eax, eax
MethodEnd

Method NeoWindow.OnThemeChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].pTheme::NeoTheme.Refresh
  invoke SendChildrenMessage, [xsi].hWnd, WM_THEMECHANGED, wParam, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoWindow.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != SIZE_MINIMIZED
    OCall xsi.UpdateLayout
    .ifBitSet [xsi].dWndState, NWS_FRAME
      ;Paint window and controls now, not when the message queue is empty
      invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_ALLCHILDREN
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.OnSysCommand
; Purpose:    Event procedure for WM_SYSCOMMAND message.
; Arguments:  Arg1: First message parameter, SC_xxx.
;             Arg2: Second message parameter.
; Return:     xax = Zero if handled.
; Note:       - A minimized window loses the focus before it gets WM_ACTIVATE.
;             - Alt and the access keys of the menu go to the window that has the menu.

Method NeoWindow.OnSysCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  and ebx, 0FFF0h                                       ;The lower 4 bits are used by Windows
  .if ebx == SC_KEYMENU
    invoke GetAncestor, [xsi].hWnd, GA_ROOT
    .if xax != [xsi].hWnd && xax != 0
      invoke SendMessage, xax, WM_SYSCOMMAND, wParam, lParam
      ExitMethod
    .endif
  .elseif ebx == SC_MINIMIZE
    invoke GetFocus
    OCall xsi.SaveFocus, xax
  .endif
  OCall xsi.DefProc, WM_SYSCOMMAND, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.Paint
; Purpose:    Paint the content. Descendants redefine it.
; Arguments:  Arg1: -> Work RECT, see GetWorkRect.
; Return:     Nothing.

Method NeoWindow.Paint,, pRect:PRECT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PaintAlertMarks
; Purpose:    Paint the stripes or arrows of an alert caption.
; Arguments:  Arg1: -> RECT.
;             Arg2: TRUE = left of the title.
; Return:     Nothing.

Method NeoWindow.PaintAlertMarks, uses xbx xdi xsi, pRect:PRECT, dLeft:DWORD
  local Points[3]:PXC_POINT, dColor:COLORREF, sdPen:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD, sdPos:SDWORD
  local sdValue:SDWORD, r4Pen:REAL4, sdStep:SDWORD, sdEnd:SDWORD

  SetObject xsi
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov sdWidth, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov sdHeight, eax
  mov ecx, eax
  shr ecx, 2                                            ;1/8 of the caption
  .if ecx < 3
    mov ecx, 3
  .endif
  mov sdPen, ecx
  .if SDWORD ptr eax <= sdWidth && eax != 0
    OCall xsi.GetAlertColor, NAC_MARK
    .if eax == CLR_INVALID
      mov eax, NTC_CAPTION_TEXT
      .ifBitClr [xsi].dWndState, NWS_ACTIVE
        mov eax, NTC_CAPTION_DISABLED
      .endif
      OCall xsi.GetColor, eax
    .endif
    or eax, 0FF000000h
    mov dColor, eax
    fild sdPen
    fstp r4Pen
    OCall [xsi].Canvas::PixelCanvas.PushClip, xbx       ;Its left top corner is 0, 0 now
    .if eax != FALSE
      lea xdi, Points
      .if [xsi].dAlertFlags & NCA_STRIPES
        ;Lines at 45 degrees, longer than the area. Symmetric to the title
        mov eax, sdPen
        shl eax, 2
        mov sdStep, eax
        mov eax, sdHeight
        add eax, sdPen
        neg eax
        mov sdPos, eax
        .if dLeft != FALSE
          mov eax, sdWidth
          add eax, sdPen
          neg eax
          cdq
          idiv sdStep
          add sdPos, edx                                ;The pattern ends at the title
        .endif
        .while TRUE
          mov eax, sdPos
          mov ecx, sdWidth
          add ecx, sdPen
          .break .if SDWORD ptr eax > ecx
          sub eax, sdPen
          mov sdValue, eax                              ;Lower end
          fild sdValue
          fstp [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.x
          mov eax, sdHeight
          add eax, sdPen
          mov sdValue, eax
          fild sdValue
          fstp [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.y
          mov eax, sdPos
          add eax, sdHeight
          add eax, sdPen
          mov sdValue, eax                              ;Upper end
          fild sdValue
          fstp [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.x
          mov eax, sdPen
          neg eax
          mov sdValue, eax
          fild sdValue
          fstp [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.y
          OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, xdi, 2, r4Pen, dColor
          mov eax, sdStep
          add sdPos, eax
        .endw
      .else
        ;Arrows that point away from the title. sdPos = tip
        mov eax, sdPen
        lea eax, [eax + 2*eax]
        mov sdStep, eax
        mov ebx, sdHeight
        shr ebx, 2
        inc ebx                                         ;ebx = depth of an arrow
        mov eax, sdPen
        shr eax, 1
        mov sdEnd, eax                                  ;Half pen: the ends are round
        .if dLeft != FALSE
          mov eax, sdWidth
          sub eax, ebx
          sub eax, sdEnd
          dec eax
          mov sdPos, eax
          neg sdStep
        .else
          mov eax, sdEnd
          add eax, ebx
          mov sdPos, eax
          neg ebx
        .endif
        .while TRUE
          mov eax, sdPos
          sub eax, sdEnd
          .break .if SDWORD ptr eax < 0
          mov eax, sdPos
          add eax, sdEnd
          .break .if SDWORD ptr eax >= sdWidth
          fild sdPos
          fstp [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.x
          mov eax, sdPos
          add eax, ebx
          mov sdValue, eax
          fild sdValue
          fst  [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.x
          fstp [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.x
          mov eax, sdEnd
          mov sdValue, eax
          fild sdValue
          fstp [xdi + 0*sizeof(PXC_POINT)].PXC_POINT.y
          mov eax, sdHeight
          dec eax
          mov sdValue, eax
          fild sdValue
          fmul $CReal4(0.5)
          fstp [xdi + 1*sizeof(PXC_POINT)].PXC_POINT.y
          sub eax, sdEnd
          mov sdValue, eax
          fild sdValue
          fstp [xdi + 2*sizeof(PXC_POINT)].PXC_POINT.y
          OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, xdi, 3, r4Pen, dColor
          mov eax, sdStep
          add sdPos, eax
        .endw
      .endif
      OCall [xsi].Canvas::PixelCanvas.PopClip
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PaintAlertTitle
; Purpose:    Paint the title of an alert caption in the middle of the free space, with the marks
;             beside it.
; Arguments:  Arg1: -> RECT of the free space. The font and the color of the title are selected
;             already.
; Return:     Nothing.

Method NeoWindow.PaintAlertTitle, uses xbx xdi xsi, pRect:PRECT
  local cText[256]:CHR, dLength:DWORD, TextSize:POINT, Rct:RECT, Mark:RECT, dGap:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dGap, $32($OCall(xsi.Scale, NEO_CAPTION_GAP))
  sub Rct.right, eax
  mov eax, [xsi].MenuRect.right
  .if [xsi].dBarRight != 0
    mov eax, [xsi].dBarRight                            ;The toolbar is behind the menu bar
  .endif
  .if eax != 0
    add eax, dGap
    mov Rct.left, eax
  .endif
  mov dLength, $32($invoke(GetWindowText, [xsi].hWnd, addr cText, lengthof cText))
  m2z TextSize.x
  .if dLength != 0
    invoke GetTextExtentPoint32, [xsi].Canvas.hDC, addr cText, dLength, addr TextSize
  .endif
  CloneRect Mark, Rct, xax
  mov eax, Rct.right
  sub eax, Rct.left
  sub eax, TextSize.x
  .if SDWORD ptr eax > 0
    sar eax, 1
    add Rct.left, eax
    mov ecx, Rct.left
    add ecx, TextSize.x
    mov Rct.right, ecx
  .endif
  invoke DrawText, [xsi].Canvas.hDC, addr cText, dLength, addr Rct, \
                   DT_LEFT or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX or DT_END_ELLIPSIS
  invoke GdiFlush                                       ;PixelCanvas accesses the bitmap directly
  .if [xsi].dAlertFlags & (NCA_STRIPES or NCA_ARROWS)
    mov eax, Mark.bottom                                ;Half as high as the caption
    shr eax, 2
    mov Mark.top, eax
    sub Mark.bottom, eax
    mov edi, Mark.right
    mov eax, Rct.left
    .if TextSize.x != 0
      sub eax, dGap
    .endif
    mov Mark.right, eax
    OCall xsi.PaintAlertMarks, addr Mark, TRUE
    mov Mark.right, edi
    mov eax, Rct.right
    .if TextSize.x != 0
      add eax, dGap
    .endif
    mov Mark.left, eax
    OCall xsi.PaintAlertMarks, addr Mark, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PaintButton
; Purpose:    Paint a caption button.
; Arguments:  Arg1: HTCLOSE, HTMAXBUTTON, HTMINBUTTON or NEO_HTBUTTON + index of an extra button.
; Return:     Nothing.

Method NeoWindow.PaintButton, uses xbx xdi xsi, dItem:DWORD
  local Rct:RECT, Line:RECT, dColor:COLORREF, dBack:COLORREF, dLine:DWORD, dSize:DWORD, dShift:DWORD
  local r4Left:REAL4, r4Top:REAL4, r4Right:REAL4, r4Bottom:REAL4, r4Line:REAL4
  local dFlags:DWORD, xSymbol:XWORD

  SetObject xsi
  OCall xsi.GetButtonRect, dItem, addr Rct
  .if eax == FALSE
    ExitMethod
  .endif
  m2z dFlags
  .if dItem >= NEO_HTBUTTON
    OCall xsi.GetCaptionItem, dItem
    m2m dFlags, [xax].NEO_CAPTION_ITEM.dState, ecx
    m2m xSymbol, [xax].NEO_CAPTION_ITEM.xSymbol, xcx
  .endif

  ;Background
  mov ebx, NTC_CAPTION_TEXT
  .if !([xsi].dWndState & NWS_ACTIVE) || (dFlags & NCB_DISABLED)
    mov ebx, NTC_CAPTION_DISABLED
  .endif
  mov eax, dItem
  .if !(dFlags & NCB_DISABLED) && eax == [xsi].dHotItem && ([xsi].dPushedItem == 0 || eax == [xsi].dPushedItem)
    mov edi, NTC_CAPTION_HOT
    mov ebx, NTC_CAPTION_HOTTEXT
    .if eax == [xsi].dPushedItem
      mov edi, NTC_CAPTION_PRESSED
      mov ebx, NTC_CAPTION_PRESTEXT
    .endif
    OCall xsi.GetColor, edi
    mov dBack, eax
    OCall xsi.GetColor, ebx
    mov dColor, eax
    mov xdx, [xsi].pTheme
    .if dItem == HTCLOSE && [xsi].dAlertKind == NMK_NONE && !([xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST)
      mov dBack, $RGB(196,043,028)
      mov dColor, $RGB(255,255,255)
    .endif
    or dBack, 0FF000000h
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, dBack, PXC_OP_COPY
  .else
    OCall xsi.GetColor, ebx
    mov dColor, eax
  .endif
  mov xdx, [xsi].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
    ;A small raised button
    CloneRect Line, Rct, xax
    mov edi, $32($OCall(xsi.Scale, 6))
    add Line.top, edi
    sub Line.bottom, edi
    mov edi, $32($OCall(xsi.Scale, 9))
    add Line.left, edi
    mov edi, $32($OCall(xsi.Scale, 9))
    sub Line.right, edi
    ;Not higher than wide, for example in the touch size
    mov eax, Line.bottom
    sub eax, Line.top
    mov ecx, Line.right
    sub ecx, Line.left
    sub eax, ecx
    .if SDWORD ptr eax > 0
      shr eax, 1
      add Line.top, eax
      sub Line.bottom, eax
    .endif
    OCall xsi.GetColor, NTC_BUTTON
    OCall xsi.FillBox, addr Line, 0, eax
    mov edi, NEO_EDGE_RAISED
    mov eax, dItem
    .if eax == [xsi].dHotItem && eax == [xsi].dPushedItem
      mov edi, NEO_EDGE_SUNKEN
    .endif
    mov eax, edi
    OCall xsi.PaintEdge, addr Line, eax
    mov edi, NTC_WINDOWTEXT
    .if dFlags & NCB_DISABLED
      mov edi, NTC_TEXT_DISABLED
    .endif
    OCall xsi.GetColor, edi
    mov dColor, eax
  .endif
  or dColor, 0FF000000h

  .if dItem >= NEO_HTBUTTON
    .if dFlags & NCB_CHECKED                            ;Line below the symbol
      CloneRect Line, Rct, xax
      OCall xsi.Scale, NEO_CAPTION_BUTTON/4
      add Line.left, eax
      sub Line.right, eax
      OCall xsi.Scale, 2
      mov ecx, Line.bottom
      sub ecx, eax
      mov Line.bottom, ecx
      sub ecx, eax
      mov Line.top, ecx
      mov eax, NTC_ACCENT
      mov xdx, [xsi].pTheme
      .if ([xdx].$Obj(NeoTheme).dState & NTS_CAPTION) || [xsi].dAlertKind != NMK_NONE
        mov eax, NTC_CAPTION_TEXT
        .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
          mov eax, NTC_ACCENT
        .endif
      .endif
      OCall xsi.GetColor, eax
      or eax, 0FF000000h
      mov dBack, eax
      OCall [xsi].Canvas::PixelCanvas.FillArea, addr Line, dBack, PXC_OP_COPY
    .endif
    OCall xsi.PaintCaptionSymbol, addr Rct, xSymbol, dColor
    ExitMethod
  .endif

  ;Symbol: 10 x 10 pixels at 96 DPI in the center
  OCall xsi.Scale, 10
  mov dSize, eax
  OCall xsi.Scale, 1
  mov dLine, eax
  mov eax, Rct.left
  add eax, Rct.right
  sub eax, dSize
  sar eax, 1
  mov Rct.left, eax
  add eax, dSize
  mov Rct.right, eax
  mov eax, Rct.top
  add eax, Rct.bottom
  sub eax, dSize
  sar eax, 1
  mov Rct.top, eax
  add eax, dSize
  mov Rct.bottom, eax

  .if dItem == HTMINBUTTON
    CloneRect Line, Rct, xax
    mov eax, dSize
    shr eax, 1
    add Line.top, eax
    mov eax, Line.top
    add eax, dLine
    mov Line.bottom, eax
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Line, dColor, PXC_OP_COPY

  .elseif dItem == HTMAXBUTTON
    m2z dShift
    invoke IsZoomed, [xsi].hWnd
    .if eax != FALSE
      ;Restore: the rear box is visible at the top and at the right side
      OCall xsi.Scale, 2
      mov dShift, eax
      CloneRect Line, Rct, xax
      mov eax, dShift
      add Line.left, eax
      mov eax, Line.top
      add eax, dLine
      mov Line.bottom, eax
      OCall [xsi].Canvas::PixelCanvas.FillArea, addr Line, dColor, PXC_OP_COPY
      CloneRect Line, Rct, xax
      mov eax, Line.right
      sub eax, dLine
      mov Line.left, eax
      mov eax, dShift
      sub Line.bottom, eax
      OCall [xsi].Canvas::PixelCanvas.FillArea, addr Line, dColor, PXC_OP_COPY
      mov eax, dShift
      add Rct.top, eax
      sub Rct.right, eax
    .endif
    CloneRect Line, Rct, xax                            ;Top
    mov eax, Line.top
    add eax, dLine
    mov Line.bottom, eax
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Line, dColor, PXC_OP_COPY
    CloneRect Line, Rct, xax                            ;Bottom
    mov eax, Line.bottom
    sub eax, dLine
    mov Line.top, eax
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Line, dColor, PXC_OP_COPY
    CloneRect Line, Rct, xax                            ;Left
    mov eax, Line.left
    add eax, dLine
    mov Line.right, eax
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Line, dColor, PXC_OP_COPY
    CloneRect Line, Rct, xax                            ;Right
    mov eax, Line.right
    sub eax, dLine
    mov Line.left, eax
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Line, dColor, PXC_OP_COPY

  .else
    dec Rct.right                                       ;PixelCanvas: x.0 = center of a pixel
    dec Rct.bottom
    fild Rct.left
    fstp r4Left
    fild Rct.top
    fstp r4Top
    fild Rct.right
    fstp r4Right
    fild Rct.bottom
    fstp r4Bottom
    fild [xsi].dDpi
    fmul $CReal4(0.011458333)                           ;1.1/96
    fstp r4Line
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4Left, r4Top, r4Right, r4Bottom, r4Line, dColor
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4Left, r4Bottom, r4Right, r4Top, r4Line, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PaintCaption
; Purpose:    Paint icon, title and buttons. The background is already painted.
; Arguments:  Arg1: -> Caption RECT.
; Return:     Nothing.

Method NeoWindow.PaintCaption, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, BtnRect:RECT, cText[256]:CHR, hPrevFont:HFONT, dSize:DWORD, sdPosY:SDWORD
  local dColor:COLORREF

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax

  ;Icon
  mov dSize, $32($OCall(xsi.Scale, NEO_CAPTION_ICON))
  OCall xsi.Scale, NEO_CAPTION_GAP
  add Rct.left, eax
  OCall xsi.GetCaptionIcon
  .if xax != 0
    mov xdi, xax
    mov eax, Rct.bottom
    sub eax, dSize
    sar eax, 1
    mov sdPosY, eax
    invoke DrawIconEx, [xsi].Canvas.hDC, Rct.left, sdPosY, xdi, dSize, dSize, 0, 0, DI_NORMAL
    mov eax, dSize
    add Rct.left, eax
    OCall xsi.Scale, NEO_CAPTION_GAP
    add Rct.left, eax
  .endif

  ;Title
  OCall xsi.GetCaptionSpace, addr Rct
  invoke GetWindowText, [xsi].hWnd, addr cText, lengthof cText
  .if eax != 0 || [xsi].dAlertKind != NMK_NONE
    mov eax, NTC_CAPTION_TEXT
    .ifBitClr [xsi].dWndState, NWS_ACTIVE
      mov eax, NTC_CAPTION_DISABLED
    .endif
    OCall xsi.GetColor, eax
    mov dColor, eax
    mov xdx, [xsi].pTheme
    .if ([xsi].dWndState & NWS_ACTIVE) && \
        (([xdx].$Obj(NeoTheme).dState & NTS_STRIPE) || [xsi].dAlertKind != NMK_NONE)
      OCall [xsi].pTheme::NeoTheme.GetBoldFont, [xsi].dDpi
    .else
      OCall [xsi].pTheme::NeoTheme.GetFont, [xsi].dDpi
    .endif
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
    invoke SetTextColor, [xsi].Canvas.hDC, dColor
    .if [xsi].dAlertKind != NMK_NONE
      OCall xsi.PaintAlertTitle, addr Rct
    .else
      mov edi, DT_LEFT
      .if [xsi].MenuRect.right != 0 || [xsi].dBarRight != 0
        OCall xsi.PlaceTitle, addr cText, addr Rct
        mov edi, DT_CENTER
      .endif
      or edi, DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX or DT_END_ELLIPSIS
      invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Rct, edi
    .endif
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  .endif
  invoke GdiFlush                                       ;PixelCanvas accesses the bitmap directly

  OCall xsi.PaintButton, HTMINBUTTON
  OCall xsi.PaintButton, HTMAXBUTTON
  OCall xsi.PaintButton, HTCLOSE
  mov ebx, NEO_HTBUTTON
  .repeat
    OCall xsi.GetCaptionItem, ebx
    .break .if xax == NULL
    OCall xsi.PaintButton, ebx
    inc ebx
  .until FALSE

  ;Border line at the top. Windows draws the other sides, outside of the client area
  invoke IsZoomed, [xsi].hWnd
  mov xdx, [xsi].pTheme
  .if [xsi].dAlertKind != NMK_NONE
    ;Render paints the frame of the alert caption
  .elseif ([xsi].dWndState & NWS_ACTIVE) && ([xdx].$Obj(NeoTheme).dState & NTS_STRIPE)
    ;The stripe of the active window takes its place
    mov xbx, pRect
    CloneRect Rct, RECT ptr [xbx], xax
    mov Rct.bottom, $32($OCall(xsi.Scale, NEO_CAPTION_STRIPE))
    OCall xsi.GetColor, NTC_ACCENT
    OCall xsi.FillBox, addr Rct, 0, eax
  .elseif eax == FALSE
    mov eax, [xsi].dWndState
    and eax, NWS_ACTIVE
    OCall [xsi].pTheme::NeoTheme.GetBorderColor, eax
    .if eax != CLR_INVALID
      or eax, 0FF000000h
      mov dColor, eax
      mov xbx, pRect
      CloneRect Rct, RECT ptr [xbx], xax
      mov Rct.bottom, 1
      OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, dColor, PXC_OP_COPY
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PaintCaptionSymbol
; Purpose:    Paint the symbol of an extra button in the center of a RECT. Redefine it for other symbols.
; Arguments:  Arg1: -> RECT of the button.
;             Arg2: Symbol, NWG_xxx or HICON.
;             Arg3: Color.
; Return:     Nothing.

Method NeoWindow.PaintCaptionSymbol, uses xbx xdi xsi, pRect:PRECT, xSymbol:XWORD, dColor:COLORREF
  local Points[25]:PXC_POINT, r4CenterX:REAL4, r4CenterY:REAL4, r4Scale:REAL4, r4Line:REAL4
  local sdX:SDWORD, sdY:SDWORD, dCount:DWORD

  SetObject xsi
  mov xbx, pRect
  mov eax, [xbx].RECT.left
  add eax, [xbx].RECT.right
  mov sdX, eax
  mov eax, [xbx].RECT.top
  add eax, [xbx].RECT.bottom
  mov sdY, eax
  mov xdi, xSymbol
  .if xdi > NWG_LAST
    OCall xsi.Scale, NEO_CAPTION_ICON
    mov ebx, eax
    sub sdX, eax
    sar sdX, 1
    sub sdY, eax
    sar sdY, 1
    invoke GdiFlush
    invoke DrawIconEx, [xsi].Canvas.hDC, sdX, sdY, xdi, ebx, ebx, 0, 0, DI_NORMAL
    invoke GdiFlush
  .elseif xdi != 0
    lea xax, NeoCaptionSymbols
    mov xbx, [xax + sizeof(POINTER)*xdi - sizeof(POINTER)]
    or dColor, 0FF000000h
    dec sdX                                             ;PixelCanvas: x.0 = center of a pixel
    dec sdY
    fild sdX
    fmul $CReal4(0.5)
    fstp r4CenterX
    fild sdY
    fmul $CReal4(0.5)
    fstp r4CenterY
    fild [xsi].dDpi
    fmul $CReal4(0.010416667)                           ;1/96
    fst r4Scale
    .if xdi == NWG_MORE
      fmul $CReal4(2.0)
    .else
      fmul $CReal4(1.2)
    .endif
    fstp r4Line
    .while DWORD ptr [xbx] != 0
      mov eax, [xbx]
      mov dCount, eax
      add xbx, 4
      lea xdi, Points
      mov ecx, eax
      .while ecx != 0
        fld REAL4 ptr [xbx]
        fmul r4Scale
        fadd r4CenterX
        fstp [xdi].PXC_POINT.x
        fld REAL4 ptr [xbx + 4]
        fmul r4Scale
        fadd r4CenterY
        fstp [xdi].PXC_POINT.y
        add xbx, 8
        add xdi, sizeof(PXC_POINT)
        dec ecx
      .endw
      OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Points, dCount, r4Line, dColor
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PaintEdge
; Purpose:    Paint a raised or sunken edge, 2 lines wide, inside of a RECT. Only for a style with
;             edges, otherwise it does nothing.
; Arguments:  Arg1: -> RECT.
;             Arg2: NEO_EDGE_xxx.
; Return:     Nothing.


Method NeoWindow.PaintEdge, uses xbx xdi xsi, pRect:PRECT, dEdge:DWORD
  local Rct:RECT, Line:RECT, sdPixel:SDWORD, dUpper:DWORD, dLower:DWORD

  SetObject xsi
  mov xdx, [xsi].pTheme
  .if xdx != NULL && ([xdx].$Obj(NeoTheme).dState & NTS_EDGES)
    mov xbx, pRect
    CloneRect Rct, RECT ptr [xbx], xax
    mov sdPixel, $32($OCall(xsi.Scale, 1))
    xor edi, edi
    .while edi < 2
      .if dEdge == NEO_EDGE_RAISED
        mov dUpper, NTC_EDGE_LIGHT
        mov dLower, NTC_EDGE_DARK
        .if edi != 0
          mov dUpper, NTC_BUTTON
          mov dLower, NTC_EDGE_SHADOW
        .endif
      .else
        mov dUpper, NTC_EDGE_SHADOW
        mov dLower, NTC_EDGE_LIGHT
        .if edi != 0
          mov dUpper, NTC_EDGE_DARK
          mov dLower, NTC_BUTTON
        .endif
      .endif
      mov eax, Rct.right
      mov ecx, Rct.bottom
      .break .if SDWORD ptr eax <= Rct.left || SDWORD ptr ecx <= Rct.top
      mov dUpper, $32($OCall(xsi.GetColor, dUpper))
      mov dLower, $32($OCall(xsi.GetColor, dLower))
      CloneRect Line, Rct, xax                          ;Bottom
      mov eax, Rct.bottom
      sub eax, sdPixel
      mov Line.top, eax
      OCall xsi.FillBox, addr Line, 0, dLower
      CloneRect Line, Rct, xax                          ;Right
      mov eax, Rct.right
      sub eax, sdPixel
      mov Line.left, eax
      OCall xsi.FillBox, addr Line, 0, dLower
      mov eax, sdPixel
      sub Rct.right, eax
      sub Rct.bottom, eax
      CloneRect Line, Rct, xax                          ;Top
      mov eax, Rct.top
      add eax, sdPixel
      mov Line.bottom, eax
      OCall xsi.FillBox, addr Line, 0, dUpper
      CloneRect Line, Rct, xax                          ;Left
      mov eax, Rct.left
      add eax, sdPixel
      mov Line.right, eax
      OCall xsi.FillBox, addr Line, 0, dUpper
      mov eax, sdPixel
      add Rct.left, eax
      add Rct.top, eax
      inc edi
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PaintGrip
; Purpose:    Paint the dots that show that the size of the window can be changed.
; Arguments:  Arg1: -> RECT, the dots are in its lower right corner.
; Return:     Nothing.

Method NeoWindow.PaintGrip, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dColor:COLORREF, sdDot:SDWORD, sdRow:SDWORD

  SetObject xsi
  mov sdDot, $32($OCall(xsi.Scale, 1))
  shl sdDot, 1
  mov dColor, $32($OCall(xsi.GetColor, NTC_BORDER))
  m2z sdRow
  .while sdRow < 3                                      ;1, 2 and 3 dots in a row
    xor ebx, ebx
    .while SDWORD ptr ebx <= sdRow
      mov eax, 2
      sub eax, sdRow
      shl eax, 2
      add eax, 3
      mov edi, $32($OCall(xsi.Scale, eax))              ;Distance to the bottom
      mov xdx, pRect
      mov eax, [xdx].RECT.bottom
      sub eax, edi
      mov Rct.bottom, eax
      sub eax, sdDot
      mov Rct.top, eax
      lea eax, [4*ebx + 3]
      mov edi, $32($OCall(xsi.Scale, eax))
      mov xdx, pRect
      mov eax, [xdx].RECT.right
      sub eax, edi
      mov Rct.right, eax
      sub eax, sdDot
      mov Rct.left, eax
      OCall xsi.FillBox, addr Rct, 0, dColor
      inc ebx
    .endw
    inc sdRow
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PlaceBar
; Purpose:    Move the toolbar of the caption.
; Arguments:  Arg1: -> RECT, client coordinates.
;             Arg2: Background, NTC_xxx.
; Return:     Nothing.

Method NeoWindow.PlaceBar, uses xbx xsi, pRect:PRECT, dColor:DWORD
  local dWidth:DWORD, dHeight:DWORD

  SetObject xsi
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov dWidth, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov dHeight, eax
  invoke SetWindowPos, [xsi].hCaptionBar, NULL, [xbx].RECT.left, [xbx].RECT.top, dWidth, dHeight, \
                       SWP_NOZORDER or SWP_NOACTIVATE
  invoke SendMessage, [xsi].hCaptionBar, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != 0
    mov [xax].$Obj(NeoWindow).pBarHost, xsi             ;Its caption can have an alert color
    mov ecx, dColor
    .if ecx != [xax].$Obj(NeoWindow).dBackColor
      mov [xax].$Obj(NeoWindow).dBackColor, ecx
      invoke InvalidateRect, [xsi].hCaptionBar, NULL, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.PlaceTitle
; Purpose:    Find the place of the title beside the menu bar: the middle of the window, or the middle
;             of the free space if the menu bar or the buttons are in the way.
; Arguments:  Arg1: -> Title.
;             Arg2: -> RECT. In: free area of the caption with the menu bar, out: area of the title.
; Return:     Nothing.

Method NeoWindow.PlaceTitle, uses xbx xdi xsi, pTitle:PSTRING, pRect:PRECT
  local CRect:RECT, TextSize:POINT, dLength:DWORD

  SetObject xsi
  mov xbx, pRect
  mov edi, $32($OCall(xsi.Scale, 2*NEO_CAPTION_GAP))
  .if [xsi].dBarRight != 0                              ;The toolbar is behind the menu bar
    add eax, [xsi].dBarRight
  .else
    add eax, [xsi].MenuRect.right
  .endif
  mov [xbx].RECT.left, eax
  sub [xbx].RECT.right, edi
  mov dLength, $32($invoke(StrLength, pTitle))
  invoke GetTextExtentPoint32, [xsi].Canvas.hDC, pTitle, dLength, addr TextSize
  invoke GetClientRect, [xsi].hWnd, addr CRect
  mov eax, CRect.right
  sub eax, TextSize.x
  sar eax, 1
  mov ecx, TextSize.x
  add ecx, eax
  .if SDWORD ptr eax >= [xbx].RECT.left && SDWORD ptr ecx <= [xbx].RECT.right
    mov [xbx].RECT.left, eax
    mov [xbx].RECT.right, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.Present
; Purpose:    Copy the back buffer to the screen. This is the only place that does it.
; Arguments:  Arg1: DC HANDLE.
; Return:     Nothing.

Method NeoWindow.Present, uses xsi, hDC:HDC
  local dWidth:DWORD, dHeight:DWORD

  SetObject xsi
  invoke GdiFlush
  mov eax, [xsi].UpdateRect.right
  sub eax, [xsi].UpdateRect.left
  mov dWidth, eax
  mov eax, [xsi].UpdateRect.bottom
  sub eax, [xsi].UpdateRect.top
  mov dHeight, eax
  invoke BitBlt, hDC, [xsi].UpdateRect.left, [xsi].UpdateRect.top, dWidth, dHeight, \
                 [xsi].Canvas.hDC, [xsi].UpdateRect.left, [xsi].UpdateRect.top, SRCCOPY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.Render
; Purpose:    Paint the parts of the window that are touched by UpdateRect in the back buffer and copy
;             it to a DC.
; Arguments:  Arg1: DC HANDLE.
; Return:     Nothing.

Method NeoWindow.Render, uses xbx xsi, hDC:HDC
  local CRect:RECT, Part:RECT, dColor:COLORREF, dAll:DWORD, dTop:DWORD

  SetObject xsi
  .ifBitSet [xsi].dWndState, NWS_FRAME
    mov xdx, [xsi].pTheme
    mov eax, [xdx].$Obj(NeoTheme).dState
    .if eax != [xsi].dFrameTheme
      mov [xsi].dFrameTheme, eax
      OCall xdx::NeoTheme.ApplyFrame, [xsi].hWnd        ;Color of the border
      .if [xsi].hCaptionBar != 0 && [xsi].dBarRight != 0
        ;The toolbar gets the color of the caption of the new style
        OCall xsi.UpdateBarColor
      .endif
    .endif
  .endif

  invoke GetClientRect, [xsi].hWnd, addr CRect
  .if CRect.right != 0 && CRect.bottom != 0
    m2z dAll
    mov eax, CRect.right
    mov ecx, CRect.bottom
    .if eax != [xsi].Canvas.dWidth || ecx != [xsi].Canvas.dHeight
      OCall [xsi].Canvas::PixelCanvas.Init, xsi, CRect.right, CRect.bottom
      mov dAll, TRUE
    .endif
    .if [xsi].Canvas.hDIBSection != 0
      OCall xsi.GetColor, [xsi].dBackColor
      or eax, 0FF000000h
      mov dColor, eax
      mov eax, [xsi].dCaptionHeight
      add eax, [xsi].dBarHeight
      mov dTop, eax

      ;Caption and menu bar
      .if eax != 0 && (dAll != FALSE || SDWORD ptr eax > [xsi].UpdateRect.top)
        CloneRect Part, CRect, xax
        m2m Part.bottom, dTop, eax
        OCall [xsi].Canvas::PixelCanvas.FillArea, addr Part, dColor, PXC_OP_COPY
        OCall xsi.GetCaptionBack
        .if eax != [xsi].dBackColor
          OCall xsi.GetColor, eax
          mov ebx, eax
          m2m Part.bottom, [xsi].dCaptionHeight, eax
          OCall xsi.FillBox, addr Part, 0, ebx
          m2m Part.bottom, dTop, eax
        .endif
        .if [xsi].dBarHeight != 0
          m2m Part.top, [xsi].dCaptionHeight, eax
          invoke SendMessage, [xsi].hWnd, WM_NEO_BARPAINT, [xsi].Canvas.hDC, addr Part
          m2z Part.top
        .endif
        .if [xsi].MenuRect.right != 0
          invoke SendMessage, [xsi].hWnd, WM_NEO_BARPAINT, [xsi].Canvas.hDC, addr [xsi].MenuRect
        .endif
        m2m Part.bottom, [xsi].dCaptionHeight, eax
        OCall xsi.PaintCaption, addr Part
      .endif

      ;Content
      mov eax, dTop
      .if SDWORD ptr eax < CRect.bottom && (dAll != FALSE || SDWORD ptr eax < [xsi].UpdateRect.bottom)
        CloneRect Part, CRect, xax
        m2m Part.top, dTop, eax
        OCall [xsi].Canvas::PixelCanvas.FillArea, addr Part, dColor, PXC_OP_COPY
        OCall xsi.Paint, addr Part
        .ifBitSet [xsi].dWndState, NWS_SIZEGRIP
          OCall xsi.IsSizable
          .if eax != FALSE
            invoke GdiFlush
            OCall xsi.PaintGrip, addr Part
          .endif
        .endif
      .endif
      .if [xsi].dAlertKind != NMK_NONE && [xsi].dCaptionHeight != 0
        ;Frame
        OCall xsi.GetAlertColor, NAC_FRAME
        .if eax == CLR_INVALID
          OCall xsi.GetColor, NTC_CAPTION_TEXT
        .endif
        mov dColor, eax
        mov ebx, $32($OCall(xsi.Scale, NEO_ALERT_FRAME))
        CloneRect Part, CRect, xax
        mov Part.bottom, ebx
        OCall xsi.FillBox, addr Part, 0, dColor
        m2m Part.bottom, CRect.bottom, eax
        mov Part.right, ebx
        OCall xsi.FillBox, addr Part, 0, dColor
        m2m Part.right, CRect.right, eax
        sub eax, ebx
        mov Part.left, eax
        OCall xsi.FillBox, addr Part, 0, dColor
        m2z Part.left
        mov eax, CRect.bottom
        sub eax, ebx
        mov Part.top, eax
        OCall xsi.FillBox, addr Part, 0, dColor
        invoke GdiFlush
      .endif
      OCall xsi.Present, hDC
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.SaveFocus
; Purpose:    Remember the control that gets the focus back, see OnSetFocus.
; Arguments:  Arg1: Window HANDLE. Ignored if it is not a control of this window.
; Return:     Nothing.

Method NeoWindow.SaveFocus, uses xsi, hControl:HWND
  SetObject xsi
  invoke IsChild, [xsi].hWnd, hControl
  .if eax != FALSE
    m2m [xsi].hFocusCtrl, hControl, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.Scale
; Purpose:    Convert a size at 96 DPI to the DPI of the control.
; Arguments:  Arg1: Size at 96 DPI.
; Return:     eax = Size in pixels.

Method NeoWindow.Scale,, sdValue:SDWORD
  SetObject xdx
  invoke DpiScale, sdValue, [xdx].dDpi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.SetCaptionAlert
; Purpose:    Give the window the caption of an error or a warning, or the normal one. Call it
;             after the window was created.
; Arguments:  Arg1: NMK_ERROR or NMK_WARNING, everything else = normal caption.
;             Arg2: NCA_PLAIN, NCA_STRIPES or NCA_ARROWS, with NCA_BLINK and NCA_ENDLESS.
; Return:     Nothing.

Method NeoWindow.SetCaptionAlert, uses xbx xsi, dKind:DWORD, dFlags:DWORD
  local dAnimate:DWORD

  SetObject xsi
  OCall xsi.StopAlert
  mov eax, dKind
  mov ecx, dFlags
  and ecx, NCA_PLAIN or NCA_STRIPES or NCA_ARROWS or NCA_BLINK or NCA_ENDLESS
  .if eax != NMK_ERROR && eax != NMK_WARNING
    mov eax, NMK_NONE
    xor ecx, ecx
  .endif
  mov [xsi].dAlertKind, eax
  mov [xsi].dAlertFlags, ecx
  .if [xsi].hWnd != 0 && [xsi].pTheme != NULL
    mov xdx, [xsi].pTheme
    .if (ecx & NCA_BLINK) && !([xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST)
      mov dAnimate, TRUE
      invoke SystemParametersInfo, 1042h, 0, addr dAnimate, 0 ;SPI_GETCLIENTAREAANIMATION
      .if dAnimate != FALSE
        m2z [xsi].dAlertStep
        invoke SetTimer, [xsi].hWnd, NEO_ALERT_TIMER, NCA_PERIOD, offset NeoAlertProc
        .if xax != 0
          BitSet [xsi].dAlertFlags, NCA_RUNNING or NCA_PHASE
        .endif
      .endif
    .endif
    .if [xsi].hCaptionBar != 0 && [xsi].dBarRight != 0
      OCall xsi.UpdateBarColor
    .endif
    OCall xsi.UpdateLayout                              ;The frame needs space
    OCall xsi.UpdateAlert
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.SetCaptionBar
; Purpose:    Put a toolbar into the caption.
; Arguments:  Arg1: HANDLE of a NeoToolbar or 0. The former toolbar stays where it is.
; Return:     Nothing.

Method NeoWindow.SetCaptionBar, uses xsi, hBar:HWND
  SetObject xsi
  .if [xsi].hCaptionBar != 0 && hBar == 0
    invoke SendMessage, [xsi].hCaptionBar, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != 0
      mov [xax].$Obj(NeoWindow).dBackColor, NTC_FACE    ;As NeoBar
      m2z [xax].$Obj(NeoWindow).pBarHost
      invoke InvalidateRect, [xsi].hCaptionBar, NULL, FALSE
    .endif
  .endif
  m2m [xsi].hCaptionBar, hBar, xax
  OCall xsi.UpdateLayout
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.SetCaptionButton
; Purpose:    Change the state of an extra button of the caption.
; Arguments:  Arg1: ID of the button.
;             Arg2: NCB_CHECKED, NCB_DISABLED or 0.
; Return:     eax = TRUE if succeeded.

Method NeoWindow.SetCaptionButton, uses xsi, dCommand:DWORD, dState:DWORD
  SetObject xsi
  OCall xsi.FindCaptionItem, dCommand
  .if xax != NULL
    m2m [xax].NEO_CAPTION_ITEM.dState, dState, ecx
    OCall xsi.InvalidateCaption
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.SetMenuCaption
; Purpose:    Show the menu bar in the caption or in its own row. Can be called at any time.
; Arguments:  Arg1: TRUE = in the caption.
; Return:     Nothing.

Method NeoWindow.SetMenuCaption,, dInCaption:DWORD
  SetObject xcx
  BitClr [xcx].dWndState, NWS_MENUCAPTION
  .if dInCaption != FALSE
    BitSet [xcx].dWndState, NWS_MENUCAPTION
  .endif
  .if [xcx].hWnd != 0
    OCall xcx.UpdateLayout
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.SetSizeGrip
; Purpose:    Show a size grip in the lower right corner as long as the user can change the size. A
;             window with a status bar uses SBARS_SIZEGRIP instead.
; Arguments:  Arg1: TRUE or FALSE.
; Return:     Nothing.

Method NeoWindow.SetSizeGrip,, dShow:DWORD
  SetObject xcx
  BitClr [xcx].dWndState, NWS_SIZEGRIP
  .if dShow != FALSE
    BitSet [xcx].dWndState, NWS_SIZEGRIP
  .endif
  .if [xcx].hWnd != 0
    invoke InvalidateRect, [xcx].hWnd, NULL, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.SetTheme
; Purpose:    Use another theme. Can be called before Init.
; Arguments:  Arg1: -> NeoTheme. NULL = shared theme of the application.
; Return:     Nothing.

Method NeoWindow.SetTheme, uses xbx xsi, pNewTheme:$ObjPtr(NeoTheme)
  SetObject xsi
  mov xbx, pNewTheme
  .if xbx == NULL
    lea xbx, $ObjTmpl(NeoTheme)
  .endif
  .if [xsi].hWnd != 0
    .if [xsi].pTheme != NULL
      OCall [xsi].pTheme::NeoTheme.Delete, xsi
    .endif
    OCall xbx::NeoTheme.Insert, xsi
  .endif
  mov [xsi].pTheme, xbx
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.ShowButtonTip
; Purpose:    Tell the tooltip which extra button is under the mouse.
; Arguments:  Arg1: HTxxx or NEO_HTBUTTON + index.
; Return:     Nothing.

Method NeoWindow.ShowButtonTip, uses xbx xsi, dItem:DWORD
  local Info:TOOLINFO, Msg:MSG, Pnt:POINT

  SetObject xsi
  .if dItem >= NEO_HTBUTTON
    OCall xsi.GetCaptionItem, dItem
    mov xbx, xax
    .if xbx != NULL && [xbx].NEO_CAPTION_ITEM.cTip != 0
      .if [xsi].hButtonTip == 0
        invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("OAC_NeoTooltip"), NULL, WS_POPUP or TTS_NOPREFIX, \
                               0, 0, 0, 0, [xsi].hWnd, 0, hInstance, NULL
        mov [xsi].hButtonTip, xax                       ;Closed together with its owner
      .endif
      .if [xsi].hButtonTip != 0
        ;The place depends on the size of the window
        invoke MemZero, addr Info, sizeof(TOOLINFO)
        mov Info.cbSize, sizeof(TOOLINFO)
        m2m Info.hwnd, [xsi].hWnd, xax
        mov eax, dItem
        mov Info.uId, xax
        lea xax, [xbx].NEO_CAPTION_ITEM.cTip
        mov Info.lpszText, xax
        OCall xsi.GetButtonRect, dItem, addr Info.rect
        invoke SendMessage, [xsi].hButtonTip, TTM_DELTOOL, 0, addr Info
        invoke SendMessage, [xsi].hButtonTip, TTM_ADDTOOL, 0, addr Info
      .endif
    .endif
  .endif
  .if [xsi].hButtonTip != 0
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    invoke MemZero, addr Msg, sizeof(MSG)
    m2m Msg.hwnd, [xsi].hWnd, xax
    mov Msg.message, WM_MOUSEMOVE
    movzx ecx, WORD ptr Pnt.x
    mov eax, Pnt.y
    shl eax, 16
    or eax, ecx
    mov Msg.lParam, xax
    invoke SendMessage, [xsi].hButtonTip, TTM_RELAYEVENT, 0, addr Msg
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.StopAlert
; Purpose:    Stop the blinking of an alert caption, it is steady then.
; Arguments:  None.
; Return:     Nothing.

Method NeoWindow.StopAlert, uses xsi
  SetObject xsi
  .if [xsi].dAlertFlags & NCA_RUNNING
    invoke KillTimer, [xsi].hWnd, NEO_ALERT_TIMER
    BitClr [xsi].dAlertFlags, NCA_RUNNING or NCA_PHASE
    OCall xsi.UpdateAlert
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.UpdateAlert
; Purpose:    Repaint everything that has a color of the alert caption.
; Arguments:  None.
; Return:     Nothing.

Method NeoWindow.UpdateAlert, uses xsi
  SetObject xsi
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  .if [xsi].hCaptionBar != 0 && [xsi].dBarRight != 0
    invoke RedrawWindow, [xsi].hCaptionBar, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.UpdateBarColor
; Purpose:    Give the toolbar in the caption the background of the caption.
; Arguments:  None.
; Return:     Nothing.

Method NeoWindow.UpdateBarColor, uses xbx xsi
  SetObject xsi
  invoke SendMessage, [xsi].hCaptionBar, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != 0
    mov xbx, xax
    OCall xsi.GetCaptionBack
    .if eax != [xbx].$Obj(NeoWindow).dBackColor
      mov [xbx].$Obj(NeoWindow).dBackColor, eax
      invoke InvalidateRect, [xsi].hCaptionBar, NULL, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.UpdateLayout
; Purpose:    Calculate the height of caption and menu bar, arrange the controls and repaint.
; Arguments:  None.
; Return:     Nothing.

Method NeoWindow.UpdateLayout, uses xbx xsi
  local CRect:RECT, MRect:RECT, dNeed:DWORD

  SetObject xsi
  .ifBitClr [xsi].dWndState, NWS_LAYOUT
    BitSet [xsi].dWndState, NWS_LAYOUT
    .ifBitSet [xsi].dWndState, NWS_FRAME
      mov eax, NEO_CAPTION
      mov xdx, [xsi].pTheme
      .if xdx != NULL
        .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_TOUCH
          mov eax, NEO_CAPTION_TOUCH
        .endif
      .endif
      OCall xsi.Scale, eax
      mov [xsi].dCaptionHeight, eax
      m2z [xsi].dBarRight
      m2z [xsi].dBarRow
      .if [xsi].hCaptionBar != 0
        invoke SendMessage, [xsi].hCaptionBar, TB_GETMAXSIZE, 0, addr [xsi].BarSize
        OCall xsi.Scale, NEO_CAPTION_STRIPE + NEO_CAPTION_EDGE
        add eax, [xsi].BarSize.y
        mov dNeed, eax
      .endif
      m2z [xsi].dBarHeight
      m2z [xsi].MenuRect.right
      m2z [xsi].MenuRect.bottom
      .ifBitSet [xsi].dWndState, NWS_MENUCAPTION
        OCall xsi.GetCaptionSpace, addr CRect
        mov ebx, $32($invoke(SendMessage, [xsi].hWnd, WM_NEO_BARHEIGHT, 0, addr CRect))
        OCall xsi.Scale, NEO_CAPTION_DRAG
        add eax, CRect.left
        add eax, ebx
        .if ebx != 0 && SDWORD ptr eax <= CRect.right
          CloneRect [xsi].MenuRect, CRect, xax
          add ebx, CRect.left
          mov [xsi].MenuRect.right, ebx
        .endif
      .endif
      .if [xsi].hCaptionBar != 0
        ;Is there space for the toolbar, behind the menu bar?
        OCall xsi.GetCaptionSpace, addr CRect
        .if [xsi].MenuRect.right != 0
          OCall xsi.Scale, NEO_CAPTION_GAP
          add eax, [xsi].MenuRect.right
          mov CRect.left, eax
        .endif
        OCall xsi.Scale, NEO_CAPTION_DRAG
        add eax, CRect.left
        add eax, [xsi].BarSize.x
        .if SDWORD ptr eax <= CRect.right
          mov eax, dNeed
          .if eax > [xsi].dCaptionHeight
            mov [xsi].dCaptionHeight, eax
          .endif
          .if [xsi].MenuRect.right != 0                 ;The items get the new height
            OCall xsi.GetCaptionSpace, addr MRect
            invoke SendMessage, [xsi].hWnd, WM_NEO_BARHEIGHT, 0, addr MRect
            m2m [xsi].MenuRect.bottom, [xsi].dCaptionHeight, eax
          .endif
          mov eax, CRect.left
          add eax, [xsi].BarSize.x
          mov CRect.right, eax
          mov [xsi].dBarRight, eax
          mov eax, [xsi].dCaptionHeight
          sub eax, [xsi].BarSize.y
          inc eax                                       ;The top line is the border of the window
          sar eax, 1
          mov CRect.top, eax
          OCall xsi.Scale, NEO_CAPTION_STRIPE           ;Below the stripe of the active window
          .if SDWORD ptr eax < CRect.top
            mov eax, CRect.top
          .endif
          mov CRect.top, eax
          add eax, [xsi].BarSize.y
          mov CRect.bottom, eax
          OCall xsi.GetCaptionBack
          mov ebx, eax
          OCall xsi.PlaceBar, addr CRect, ebx
        .endif
      .endif
      .if [xsi].MenuRect.right == 0
        invoke GetClientRect, [xsi].hWnd, addr CRect
        invoke SendMessage, [xsi].hWnd, WM_NEO_BARHEIGHT, CRect.right, 0
        mov [xsi].dBarHeight, eax
      .endif
      .if [xsi].hCaptionBar != 0 && [xsi].dBarRight == 0
        invoke GetClientRect, [xsi].hWnd, addr CRect
        mov eax, [xsi].dCaptionHeight
        add eax, [xsi].dBarHeight
        mov CRect.top, eax
        mov ecx, [xsi].BarSize.y
        mov [xsi].dBarRow, ecx
        add eax, ecx
        mov CRect.bottom, eax
        .if [xsi].dAlertKind != NMK_NONE                ;Beside it is the frame
          OCall xsi.Scale, NEO_ALERT_FRAME
          add CRect.left, eax
          sub CRect.right, eax
        .endif
        OCall xsi.PlaceBar, addr CRect, NTC_FACE
      .endif
    .endif
    OCall xsi.Layout
    OCall xsi.Invalidate
    BitClr [xsi].dWndState, NWS_LAYOUT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoWindow.WndProc
; Purpose:    Window procedure.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result, depends on the message.
; Note:       The window HANDLE is passed in pSelf.

Method NeoWindow.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xsi, [xax].CREATESTRUCT.lpCreateParams
    test xsi, xsi
    jz @@DefProc                                        ;Handler defined in DispatchEvent
    mrm [xsi].$Obj(NeoWindow).hWnd, pSelf, xcx          ;pSelf = hWnd
    invoke SetWindowLongPtr, xcx, GWLP_USERDATA, xsi
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA
    test xax, xax
    jz @@DefProc
    mov xsi, xax
    .if [xsi].$Obj(NeoWindow).dAlertFlags & NCA_RUNNING
      ;A click into the window or one of its controls stops the blinking
      mov eax, uMsg
      mov xcx, wParam
      .if eax == WM_LBUTTONDOWN || eax == WM_NCLBUTTONDOWN || \
          (eax == WM_PARENTNOTIFY && cx == WM_LBUTTONDOWN)
        OCall xsi::NeoWindow.StopAlert
      .endif
    .endif
  .endif
  DispatchEvent <DefWindowProc, pSelf>                  ;xsi -> Object Instance
MethodEnd

endif
