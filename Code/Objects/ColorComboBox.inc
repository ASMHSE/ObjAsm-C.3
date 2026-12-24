; ==================================================================================================
; Title:      ColorComboBox.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of drop-down color combo box objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - SetLabel, GetLabel and CCBM_SETLABEL added to translate the popup button text.
;               - The popup widens to show the whole button text.
;               - WM_SETTEXT closes an open popup.
; ==================================================================================================


DEF_COLORCOMBOBOX   textequ <DEF_BUTTON>
PDEF_COLORCOMBOBOX  textequ <PDEF_BUTTON>

;Notification codes sent to the parent window with WM_COMMAND (HIWORD(wParam))
CCBN_SELCHANGE    equ   1                               ;The user picked a color
CCBN_DROPDOWN     equ   7                               ;The drop-down is about to open
CCBN_CLOSEUP      equ   8                               ;The drop-down was closed

;Messages
CCBM_GETCUSTCOLORS  equ   WM_USER + 110                 ;Return -> 16 COLORREF custom colors
CCBM_SETCUSTCOLORS  equ   WM_USER + 111                 ;lParam -> 16 COLORREF, NULL = shared array
CCBM_SETLABEL       equ   WM_USER + 116                 ;wParam = CCB_LABEL_xxx, lParam -> text

;Label indices used by SetLabel, GetLabel and CCBM_SETLABEL
CCB_LABEL_MORE    equ   0                               ;Text of the popup button = window caption

CCB_COLS          equ   8                               ;Palette columns
CCB_ROWS          equ   6                               ;Palette rows
CCB_CELLS         equ   CCB_COLS*CCB_ROWS               ;Number of palette cells
CCB_ITEM_NONE     equ   -1                              ;No item is hot
CCB_ITEM_MORE     equ   CCB_CELLS                       ;Item index of the "More colors..." button

CCB_CELL_SIZE     equ   16                              ;Swatch size at 96 DPI
CCB_CELL_STEP     equ   18                              ;Swatch + gap at 96 DPI
CCB_MARGIN        equ   6                               ;Popup margin at 96 DPI
CCB_BUTTON_HEIGHT equ   24                              ;"More colors..." button height at 96 DPI
CCB_TEXT_PADDING  equ   8                               ;Space beside the button text at 96 DPI

CCBF_BTN_DOWN     equ   BIT00                           ;Left mouse button is down in the popup


; --------------------------------------------------------------------------------------------------
; Object:     ColorComboBox
; Purpose:    Implement a drop-down color combo box. The face shows the current color and a combo box
;             arrow. Clicking it opens a popup with a color palette and a button that opens the
;             Windows color dialog (ChooseColor).
; Layout:
;
;      Face (closed)
;    ------------------
;   | ############ | v |
;    ------------------
;      Popup (dropped)
;    ------------------
;   | ## ## ## ## ##.. |
;   | ## ## ## ## ##.. |   8 x 6 palette
;   | ...              |
;   |  More colors...  |   Button => ChooseColor
;    ------------------
;
; Notes:      - The window caption is used as the text of the popup button. If it is empty,
;               "More colors..." is shown.
;             - Translation: set the button text after Init with the SetLabel method, or with
;               CCBM_SETLABEL (wParam = CCB_LABEL_MORE, lParam -> text) if only the window HANDLE is
;               known, e.g. for a control of a dialog resource. Both return TRUE, or FALSE if the
;               index is not valid. The text is copied, so a LoadString buffer can be reused at once.
;               NULL or an empty text restores the default English text. An open popup is closed.
;               DEF_COLORCOMBOBOX.pTitle, the caption in a dialog resource and SetWindowText set the
;               same text. Windows translates the color dialog.
;             - The popup widens to show the whole button text. The palette is centered.
;             - The parent receives WM_COMMAND with CCBN_SELCHANGE, CCBN_DROPDOWN and CCBN_CLOSEUP.
;             - BM_GETCOLOR / BM_SETCOLOR (lParam = COLORREF) read and set the color.
;             - Keyboard: F4, Alt+Down, Space or Down open the popup. While it is open, the arrow
;               keys move the selection, Enter or Space pick it, Esc or Tab close the popup.
;             - The 16 custom colors of the ChooseColor dialog are shared by all instances.
;               CCBM_SETCUSTCOLORS (lParam -> COLORREF[16]) points an instance to an array owned
;               by the application, e.g. to save it, or to give a group of controls its own set.
;               lParam = NULL goes back to the shared array. CCBM_GETCUSTCOLORS returns the
;               array in use.
;             - Per-monitor DPI aware: the face, the popup and the font are scaled with the DPI of
;               the monitor the control is on (GetDpiForWindow, loaded dynamically, Windows 10
;               1607+). The parent is responsible for the size and position of the control.
;             - ComDlg32 library must be loaded (ChooseColor).

Object ColorComboBox, ColorComboBoxID, Button
  RedefineMethod    Init,           POINTER, HWND, PDEF_COLORCOMBOBOX
  VirtualMethod     CloseDropDown
  VirtualMethod     DropDown
  VirtualMethod     GetDpi
  VirtualMethod     GetLabel,       DWORD
  VirtualMethod     GetTextWidth,   PSTRING
  VirtualMethod     HitTest,        SDWORD, SDWORD
  VirtualMethod     MoveHotItem,    DWORD
  VirtualMethod     PaintPopup,     HDC
  VirtualMethod     PickColor,      COLORREF
  VirtualMethod     PickItem,       SDWORD
  VirtualMethod     SendNotification, DWORD
  VirtualMethod     SetHotItem,     SDWORD
  VirtualMethod     SetLabel,       DWORD, PSTRING
  VirtualMethod     ShowColorDialog
  VirtualMethod     UpdateDpi
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  RedefineMethod    OnEnable,       WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM
  RedefineMethod    OnLButtonDown,  WPARAM, LPARAM
  RedefineMethod    OnLButtonUp,    WPARAM, LPARAM
  RedefineMethod    OnPaint,        WPARAM, LPARAM
  RedefineMethod    OnSetFont,      WPARAM, LPARAM
  RedefineMethod    OnSetText,      WPARAM, LPARAM
  StaticMethod      PopupProc,      DWORD, WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnDpiChanged,   WM_DPICHANGED_AFTERPARENT
  VirtualEvent      OnGetColor,     BM_GETCOLOR
  VirtualEvent      OnGetCustColors,  CCBM_GETCUSTCOLORS
  VirtualEvent      OnSetColor,     BM_SETCOLOR
  VirtualEvent      OnSetCustColors,  CCBM_SETCUSTCOLORS
  VirtualEvent      OnSetLabel,     CCBM_SETLABEL
  VirtualEvent      OnSize,         WM_SIZE
  VirtualEvent      OnSysKeyDown,   WM_SYSKEYDOWN

  DefineVariable    Color,          COLORREF,   $RGB(000,000,255)
  DefineVariable    dDialogFlags,   DWORD,      CC_RGBINIT or CC_ANYCOLOR ;ChooseColor flags
  DefineVariable    pCustColors,    POINTER,    NULL    ;-> 16 custom colors, NULL = shared
  DefineVariable    hPopup,         HWND,       0       ;Popup window, 0 = closed
  DefineVariable    sdHotItem,      SDWORD,     CCB_ITEM_NONE
  DefineVariable    dPopupFlags,    DWORD,      0
  DefineVariable    dCellSize,      DWORD,      CCB_CELL_SIZE
  DefineVariable    dCellStep,      DWORD,      CCB_CELL_STEP
  DefineVariable    PopupRect,      RECT,       {}      ;Popup client RECT
  DefineVariable    GridRect,       RECT,       {}      ;Palette RECT in popup coordinates
  DefineVariable    MoreRect,       RECT,       {}      ;Button RECT in popup coordinates
  DefineVariable    dDpi,           DWORD,      0       ;DPI of the control, 0 = not set yet
  DefineVariable    hOwnFont,       HFONT,      0       ;DPI scaled default font
  DefineVariable    hUserFont,      HFONT,      0       ;Font set with WM_SETFONT
ObjectEnd


; ==================================================================================================

if IMPLEMENT

CStr szColorComboBoxClass, "ColorComboBoxClass"
CStr szColorComboBoxPopupClass, "ColorComboBoxPopupClass"
CStr szColorComboBoxMore, "More colors..."

.const
;Palette taken from ColorSquare.jpg (8 columns x 6 rows)
CCB_Palette label COLORREF
  COLORREF $RGB(255,255,255), $RGB(255,192,192), $RGB(255,224,192), $RGB(255,255,192)
  COLORREF $RGB(192,255,192), $RGB(192,255,255), $RGB(192,192,255), $RGB(255,192,255)
  COLORREF $RGB(224,224,224), $RGB(255,128,128), $RGB(255,192,128), $RGB(255,255,128)
  COLORREF $RGB(128,255,128), $RGB(128,255,255), $RGB(128,128,255), $RGB(255,128,255)
  COLORREF $RGB(192,192,192), $RGB(255,000,000), $RGB(255,128,000), $RGB(255,255,000)
  COLORREF $RGB(000,255,000), $RGB(000,255,255), $RGB(000,000,255), $RGB(255,000,255)
  COLORREF $RGB(128,128,128), $RGB(192,000,000), $RGB(192,096,000), $RGB(192,192,000)
  COLORREF $RGB(000,192,000), $RGB(000,192,192), $RGB(000,000,192), $RGB(192,000,192)
  COLORREF $RGB(064,064,064), $RGB(128,000,000), $RGB(128,064,000), $RGB(128,128,000)
  COLORREF $RGB(000,128,000), $RGB(000,128,128), $RGB(000,000,128), $RGB(128,000,128)
  COLORREF $RGB(000,000,000), $RGB(064,000,000), $RGB(064,032,000), $RGB(064,064,000)
  COLORREF $RGB(000,064,000), $RGB(000,064,064), $RGB(000,000,064), $RGB(064,000,064)

.data
CCB_CustColors  COLORREF  16 dup(00FFFFFFh)             ;ChooseColor custom colors shared by all instances

;Dynamically loaded functions (shared by all instances, set once by ColorComboBox.Startup)
CcbGetDpiForWindowProc          typedef proto :HWND
PCcbGetDpiForWindowProc         typedef ptr CcbGetDpiForWindowProc
CcbGetSystemMetricsForDpiProc   typedef proto :SDWORD, :DWORD
PCcbGetSystemMetricsForDpiProc  typedef ptr CcbGetSystemMetricsForDpiProc

.data?
CcbApi_pGetDpiForWindow         PCcbGetDpiForWindowProc         ?
CcbApi_pGetSystemMetricsForDpi  PCcbGetSystemMetricsForDpiProc  ?

;GetModuleHandleA and GetProcAddress expect ANSI strings in any build.
.const
szCcbUser32                     db "user32.dll", 0
szCcbGetDpiForWindow            db "GetDpiForWindow", 0
szCcbGetSystemMetricsForDpi     db "GetSystemMetricsForDpi", 0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  CcbGetSysDpi
; Purpose:    Return the system DPI (the DPI at sign-in for DPI aware processes).
; Arguments:  None.
; Return:     eax = DPI.

CcbGetSysDpi proc
  local hDC:HDC, dDpi:DWORD

  mov hDC, $invoke(GetDC, NULL)
  invoke GetDeviceCaps, hDC, LOGPIXELSY
  mov dDpi, eax
  invoke ReleaseDC, NULL, hDC
  mov eax, dDpi
  .if eax == 0
    mov eax, 96
  .endif
  ret
CcbGetSysDpi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcbGetDpi
; Purpose:    Return the DPI of the monitor a window is on.
; Arguments:  Arg1: Window HANDLE.
; Return:     eax = DPI.

CcbGetDpi proc hWnd:HWND
  mov xax, CcbApi_pGetDpiForWindow
  .if xax != NULL
    invoke CcbApi_pGetDpiForWindow, hWnd
    .if eax != 0
      ret
    .endif
  .endif
  invoke CcbGetSysDpi
  ret
CcbGetDpi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcbGetSysMetric
; Purpose:    Return a system metric scaled to a DPI.
; Arguments:  Arg1: SM_xxx index.
;             Arg2: DPI.
; Return:     eax = Metric value.

CcbGetSysMetric proc sdIndex:SDWORD, dDpi:DWORD
  local dValue:DWORD

  mov xax, CcbApi_pGetSystemMetricsForDpi
  .if xax != NULL
    invoke CcbApi_pGetSystemMetricsForDpi, sdIndex, dDpi
  .else
    mov dValue, $32($invoke(GetSystemMetrics, sdIndex))
    invoke CcbGetSysDpi
    invoke MulDiv, dValue, dDpi, eax
  .endif
  ret
CcbGetSysMetric endp

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.CloseDropDown
; Purpose:    Close the popup if it is open.
; Arguments:  None.
; Return:     Nothing.

Method ColorComboBox.CloseDropDown, uses xsi
  local hPopup:HWND

  SetObject xsi
  mov xax, [xsi].hPopup
  .if xax != 0
    mov hPopup, xax
    mov [xsi].hPopup, 0                                 ;Clear first to stop reentrance
    mov [xsi].sdHotItem, CCB_ITEM_NONE
    mov [xsi].dPopupFlags, 0
    invoke GetCapture
    .if xax == hPopup
      invoke ReleaseCapture
    .endif
    invoke DestroyWindow, hPopup
    invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
    OCall xsi.SendNotification, CCBN_CLOSEUP
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.DropDown
; Purpose:    Compute the popup layout and show it below (or above) the control.
; Arguments:  None.
; Return:     Nothing.

Method ColorComboBox.DropDown, uses xbx xdi xsi
  local dDpi:DWORD, dMargin:DWORD, dBtnHeight:DWORD
  local dGridWidth:DWORD, dGridHeight:DWORD, dWidth:DWORD, dHeight:DWORD
  local sdPosX:SDWORD, sdPosY:SDWORD, CtlRect:RECT, MonInfo:MONITORINFO

  SetObject xsi
  .if [xsi].hPopup == 0
    .ifBitClr [xsi].dFlags, BTF_DISABLED
      invoke SetFocus, [xsi].hWnd                       ;Keyboard input stays on the control
      OCall xsi.SendNotification, CCBN_DROPDOWN

      ;Scale the metrics to the DPI of the monitor the control is on
      OCall xsi.UpdateDpi
      m2m dDpi, [xsi].dDpi, eax
      mov [xsi].dCellSize, $32($invoke(MulDiv, CCB_CELL_SIZE, dDpi, 96))
      mov [xsi].dCellStep, $32($invoke(MulDiv, CCB_CELL_STEP, dDpi, 96))
      mov dMargin, $32($invoke(MulDiv, CCB_MARGIN, dDpi, 96))
      mov dBtnHeight, $32($invoke(MulDiv, CCB_BUTTON_HEIGHT, dDpi, 96))

      ;Grid size = n * Step - Gap
      mov ebx, [xsi].dCellStep
      sub ebx, [xsi].dCellSize                          ;ebx = gap
      mov eax, [xsi].dCellStep
      mov ecx, CCB_COLS
      mul ecx
      sub eax, ebx
      mov dGridWidth, eax
      mov eax, [xsi].dCellStep
      mov ecx, CCB_ROWS
      mul ecx
      sub eax, ebx
      mov dGridHeight, eax

      ;Popup width = max(grid, button text + 2 * padding) + 2 * margin, >= control width
      OCall xsi.GetLabel, CCB_LABEL_MORE
      mov xdi, xax
      OCall xsi.GetTextWidth, xdi
      mov ebx, eax
      invoke MulDiv, 2*CCB_TEXT_PADDING, dDpi, 96
      add eax, ebx
      .if eax < dGridWidth
        mov eax, dGridWidth
      .endif
      mov ecx, dMargin
      lea eax, [eax + 2*ecx]
      mov dWidth, eax
      invoke GetWindowRect, [xsi].hWnd, addr CtlRect
      mov eax, CtlRect.right
      sub eax, CtlRect.left
      .if eax > dWidth
        mov dWidth, eax
      .endif

      ;Palette RECT, centered horizontally
      mov eax, dWidth
      sub eax, dGridWidth
      shr eax, 1
      mov [xsi].GridRect.left, eax
      add eax, dGridWidth
      mov [xsi].GridRect.right, eax
      mov eax, dMargin
      mov [xsi].GridRect.top, eax
      add eax, dGridHeight
      mov [xsi].GridRect.bottom, eax

      ;Button RECT below the palette
      mov eax, dMargin
      mov [xsi].MoreRect.left, eax
      mov eax, dWidth
      sub eax, dMargin
      mov [xsi].MoreRect.right, eax
      mov eax, [xsi].GridRect.bottom
      add eax, dMargin
      mov [xsi].MoreRect.top, eax
      add eax, dBtnHeight
      mov [xsi].MoreRect.bottom, eax
      add eax, dMargin
      mov dHeight, eax

      mov [xsi].PopupRect.left, 0
      mov [xsi].PopupRect.top, 0
      m2m [xsi].PopupRect.right, dWidth, eax
      m2m [xsi].PopupRect.bottom, dHeight, eax

      ;Place it below the control; above it if there is no room in the work area
      mov MonInfo.cbSize, sizeof(MONITORINFO)
      invoke MonitorFromWindow, [xsi].hWnd, MONITOR_DEFAULTTONEAREST
      mov xdi, xax
      invoke GetMonitorInfo, xdi, addr MonInfo
      m2m sdPosX, CtlRect.left, eax
      m2m sdPosY, CtlRect.bottom, eax
      mov eax, sdPosY
      add eax, dHeight
      .if SDWORD ptr eax > MonInfo.rcWork.bottom
        mov eax, CtlRect.top
        sub eax, dHeight
        mov sdPosY, eax
      .endif
      mov eax, sdPosX
      add eax, dWidth
      .if SDWORD ptr eax > MonInfo.rcWork.right
        mov eax, MonInfo.rcWork.right
        sub eax, dWidth
        mov sdPosX, eax
      .endif
      mov eax, sdPosX
      .if SDWORD ptr eax < MonInfo.rcWork.left
        m2m sdPosX, MonInfo.rcWork.left, eax
      .endif

      ;Start with the current color as hot item, if it is in the palette
      mov [xsi].sdHotItem, CCB_ITEM_NONE
      lea xdi, CCB_Palette
      mov eax, [xsi].Color
      xor ebx, ebx
      .while ebx < CCB_CELLS
        .if eax == [xdi + sizeof(COLORREF)*xbx]
          mov [xsi].sdHotItem, ebx
          .break
        .endif
        inc ebx
      .endw

      BitClr [xsi].dFlags, BTF_HOVERED or BTF_PRESSED
      mov [xsi].dPopupFlags, 0
      invoke GetAncestor, [xsi].hWnd, GA_ROOT
      mov xdi, xax                                      ;Owner window
      invoke CreateWindowEx, WS_EX_TOOLWINDOW or WS_EX_TOPMOST or WS_EX_NOACTIVATE, \
                             offset szColorComboBoxPopupClass, NULL, WS_POPUP, \
                             sdPosX, sdPosY, dWidth, dHeight, xdi, 0, hInstance, pSelf
      .if xax != 0
        mov [xsi].hPopup, xax
        invoke ShowWindow, xax, SW_SHOWNOACTIVATE
        invoke SetCapture, [xsi].hPopup                 ;Catch clicks outside the popup
        invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.GetDpi
; Purpose:    Return the DPI of the monitor the control is on.
; Arguments:  None.
; Return:     eax = DPI.

Method ColorComboBox.GetDpi, uses xsi
  SetObject xsi
  OCall xsi.UpdateDpi
  mov eax, [xsi].dDpi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.GetLabel
; Purpose:    Return the text of a label.
; Arguments:  Arg1: Label index (CCB_LABEL_MORE).
; Return:     xax -> Text in use (own copy or default text), NULL if the index is not valid.
; Note:       The POINTER is valid until the label is changed.

Method ColorComboBox.GetLabel, uses xsi, dIndex:DWORD
  SetObject xsi
  .if dIndex == CCB_LABEL_MORE
    mov xax, [xsi].pTextBuffer
    .if (xax == NULL) || (CHR ptr [xax] == 0)
      mov xax, offset szColorComboBoxMore
    .endif
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.GetTextWidth
; Purpose:    Measure a text with the font of the control, which is already DPI scaled.
; Arguments:  Arg1: -> Text.
; Return:     eax = Width in pixels.

Method ColorComboBox.GetTextWidth, uses xsi, pText:PSTRING
  local TextExtent:POINT, dChars:DWORD

  SetObject xsi
  m2z TextExtent.x
  mov dChars, $32($invoke(StrLength, pText))
  invoke GetTextExtentPoint32, [xsi].hMemDC, pText, dChars, addr TextExtent
  mov eax, TextExtent.x
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.HitTest
; Purpose:    Find the popup item at a position.
; Arguments:  Arg1: X position in popup client coordinates.
;             Arg2: Y position in popup client coordinates.
; Return:     eax = Cell index, CCB_ITEM_MORE or CCB_ITEM_NONE.

Method ColorComboBox.HitTest, uses xbx xsi, sdPosX:SDWORD, sdPosY:SDWORD
  local Pnt:POINT, dCol:DWORD

  SetObject xsi
  m2m Pnt.x, sdPosX, eax
  m2m Pnt.y, sdPosY, eax
  .if $invoke(PtInRect, addr [xsi].MoreRect, Pnt) != FALSE
    mov eax, CCB_ITEM_MORE
  .else
    ;Half of the gap on each side belongs to the nearest cell
    mov ebx, [xsi].dCellStep
    sub ebx, [xsi].dCellSize
    shr ebx, 1                                          ;ebx = half gap
    mov eax, sdPosX
    sub eax, [xsi].GridRect.left
    add eax, ebx
    .if SDWORD ptr eax < 0
      mov eax, CCB_ITEM_NONE
      jmp @@Exit
    .endif
    xor edx, edx
    div [xsi].dCellStep
    .if eax >= CCB_COLS
      mov eax, CCB_ITEM_NONE
      jmp @@Exit
    .endif
    mov dCol, eax

    mov eax, sdPosY
    sub eax, [xsi].GridRect.top
    add eax, ebx
    .if SDWORD ptr eax < 0
      mov eax, CCB_ITEM_NONE
      jmp @@Exit
    .endif
    xor edx, edx
    div [xsi].dCellStep
    .if eax >= CCB_ROWS
      mov eax, CCB_ITEM_NONE
      jmp @@Exit
    .endif
    mov ecx, CCB_COLS
    mul ecx
    add eax, dCol                                       ;eax = Row * CCB_COLS + Col
  .endif
@@Exit:
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.Init
; Purpose:    Initialize the ColorComboBox object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_COLORCOMBOBOX definition structure.
; Return:     Nothing.

Method ColorComboBox.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_COLORCOMBOBOX
  SetObject xsi
  mov xbx, pDefStruc
  assume xbx:PDEF_COLORCOMBOBOX
  mov eax, [xbx].dStyle
  or eax, WS_CHILD or WS_VISIBLE or WS_TABSTOP
  invoke CreateWindowEx, [xbx].dExStyle, offset(szColorComboBoxClass), [xbx].pTitle, \
                         eax, [xbx].sdPosX, [xbx].sdPosY, [xbx].dWidth, [xbx].dHeight, \
                         hParent, [xbx].xCtlID, hInstance, pSelf
  assume xbx:NOTHING

  ACall xsi.Init, pOwner, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.MoveHotItem
; Purpose:    Move the hot item with the arrow keys. The button counts as item CCB_ITEM_MORE.
; Arguments:  Arg1: Virtual key code.
; Return:     Nothing.

Method ColorComboBox.MoveHotItem, uses xsi, dVKey:DWORD
  SetObject xsi
  mov eax, [xsi].sdHotItem
  .if eax == CCB_ITEM_NONE
    xor eax, eax                                        ;Start at the first cell
  .elseif dVKey == VK_LEFT
    .if eax == 0
      mov eax, CCB_ITEM_MORE
    .else
      dec eax
    .endif
  .elseif dVKey == VK_RIGHT
    .if eax == CCB_ITEM_MORE
      xor eax, eax
    .else
      inc eax
    .endif
  .elseif dVKey == VK_UP
    .if eax == CCB_ITEM_MORE
      mov eax, CCB_CELLS - CCB_COLS                     ;First cell of the last row
    .elseif eax < CCB_COLS
      mov eax, CCB_ITEM_MORE
    .else
      sub eax, CCB_COLS
    .endif
  .elseif dVKey == VK_DOWN
    .if eax == CCB_ITEM_MORE
      xor eax, eax
    .elseif eax >= CCB_CELLS - CCB_COLS
      mov eax, CCB_ITEM_MORE
    .else
      add eax, CCB_COLS
    .endif
  .endif
  OCall xsi.SetHotItem, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero to continue creation of the window, else -1.

Method ColorComboBox.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local hDC:HDC

  SetObject xsi
  mov xax, lParam
  mov xcx, [xax].CREATESTRUCT.lpszName
  .if xcx != NULL
    mov [xsi].pTextBuffer, $invoke(StrNew, xcx)
  .endif
  invoke GetClientRect, [xsi].hWnd, addr [xsi].FaceRect

  mov hDC, $invoke(GetDC, [xsi].hWnd)
  mov [xsi].hMemDC, $invoke(CreateCompatibleDC, hDC)
  invoke CreateCompatibleBitmap, hDC, [xsi].FaceRect.right, [xsi].FaceRect.bottom
  mov [xsi].hMemBmp, xax
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov [xsi].hPrevBmp, $invoke(SelectObject, [xsi].hMemDC, [xsi].hMemBmp)
  OCall xsi.UpdateDpi                                   ;Creates the DPI scaled default font
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseDropDown
  invoke DeleteObject, $invoke(SelectObject, [xsi].hMemDC, [xsi].hPrevBmp)
  invoke DeleteDC, [xsi].hMemDC
  .if [xsi].hOwnFont != 0
    invoke DeleteObject, [xsi].hOwnFont
    mov [xsi].hOwnFont, 0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message (per-monitor v2 processes).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseDropDown
  OCall xsi.UpdateDpi
  invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnEnable
; Purpose:    Event procedure for WM_ENABLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnEnable, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseDropDown
  ACall xsi.OnEnable, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnGetColor
; Purpose:    Event procedure for BM_GETCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Current color.

Method ColorComboBox.OnGetColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Color
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnGetCustColors
; Purpose:    Event procedure for CCBM_GETCUSTCOLORS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax -> 16 COLORREF custom colors used by the ChooseColor dialog.

Method ColorComboBox.OnGetCustColors,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].pCustColors
  .if xax == NULL
    lea xax, CCB_CustColors
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Input the control wants to process.

Method ColorComboBox.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .if [xcx].hPopup != 0
    mov eax, DLGC_WANTALLKEYS or DLGC_WANTARROWS        ;Keep Enter, Esc and Tab while open
  .else
    mov eax, DLGC_WANTARROWS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitClr [xsi].dFlags, BTF_DISABLED
    mov xax, wParam
    .if [xsi].hPopup != 0
      .if (eax == VK_ESCAPE) || (eax == VK_TAB) || (eax == VK_F4)
        OCall xsi.CloseDropDown
      .elseif (eax == VK_RETURN) || (eax == VK_SPACE)
        OCall xsi.PickItem, [xsi].sdHotItem
      .elseif (eax == VK_LEFT) || (eax == VK_RIGHT) || (eax == VK_UP) || (eax == VK_DOWN)
        OCall xsi.MoveHotItem, eax
      .endif
    .else
      .if (eax == VK_F4) || (eax == VK_SPACE) || (eax == VK_DOWN)
        OCall xsi.DropDown
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseDropDown
  ACall xsi.OnKillFocus, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitClr [xsi].dFlags, BTF_DISABLED
    .if [xsi].hPopup == 0
      OCall xsi.DropDown
    .else
      OCall xsi.CloseDropDown
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message. The popup handles the mouse while open.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnLButtonUp,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, Rct:RECT, BtnRect:RECT, dState:DWORD, dInset:DWORD

  SetObject xsi
  OCall xsi.UpdateDpi                                   ;The control may be on another monitor

  ;Background and sunken edge
  .ifBitSet [xsi].dFlags, BTF_DISABLED
    invoke GetSysColorBrush, COLOR_BTNFACE
  .else
    invoke GetSysColorBrush, COLOR_WINDOW
  .endif
  invoke FillRect, [xsi].hMemDC, addr [xsi].FaceRect, xax
  invoke MemClone, addr Rct, addr [xsi].FaceRect, sizeof(RECT)
  invoke DrawEdge, [xsi].hMemDC, addr Rct, EDGE_SUNKEN, BF_RECT or BF_ADJUST

  ;Drop-down arrow on the right
  invoke MemClone, addr BtnRect, addr Rct, sizeof(RECT)
  invoke CcbGetSysMetric, SM_CXVSCROLL, [xsi].dDpi
  mov ecx, BtnRect.right
  sub ecx, eax
  mov BtnRect.left, ecx
  mov Rct.right, ecx
  mov dState, DFCS_SCROLLCOMBOBOX
  .ifBitSet [xsi].dFlags, BTF_DISABLED
    or dState, DFCS_INACTIVE
  .elseif [xsi].hPopup != 0
    or dState, DFCS_PUSHED
  .elseIfBitSet [xsi].dFlags, BTF_HOVERED
    or dState, DFCS_HOT
  .endif
  invoke DrawFrameControl, [xsi].hMemDC, addr BtnRect, DFC_SCROLL, dState

  ;Color swatch
  mov dInset, $32($invoke(MulDiv, 3, [xsi].dDpi, 96))
  mov eax, dInset
  add Rct.left, eax
  add Rct.top, eax
  sub Rct.right, eax
  sub Rct.bottom, eax
  .ifBitSet [xsi].dFlags, BTF_DISABLED
    invoke GetSysColorBrush, COLOR_BTNSHADOW
  .else
    invoke SetDCBrushColor, [xsi].hMemDC, [xsi].Color
    invoke GetStockObject, DC_BRUSH
    invoke FillRect, [xsi].hMemDC, addr Rct, xax
    invoke GetSysColorBrush, COLOR_WINDOWTEXT
  .endif
  invoke FrameRect, [xsi].hMemDC, addr Rct, xax

  ;Focus rectangle around the swatch
  .ifBitSet [xsi].dFlags, BTF_FOCUSED
    .if [xsi].hPopup == 0
      mov eax, dInset
      dec eax                                           ;1 pixel inside the edge
      sub Rct.left, eax
      sub Rct.top, eax
      add Rct.right, eax
      add Rct.bottom, eax
      invoke DrawFocusRect, [xsi].hMemDC, addr Rct
    .endif
  .endif

  ;Copy the memory DC to the window
  invoke BeginPaint, [xsi].hWnd, addr PS
  invoke BitBlt, PS.hdc, 0, 0, [xsi].FaceRect.right, [xsi].FaceRect.bottom, \
                 [xsi].hMemDC, 0, 0, SRCCOPY
  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnSetColor
; Purpose:    Event procedure for BM_SETCOLOR message. No notification is sent.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter = COLORREF.
; Return:     eax = Zero.

Method ColorComboBox.OnSetColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].Color, DWORD ptr lParam, edx
  invoke RedrawWindow, [xcx].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnSetCustColors
; Purpose:    Event procedure for CCBM_SETCUSTCOLORS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter = -> 16 COLORREF or NULL for the shared array.
; Return:     eax = Zero.
; Note:       The array must stay valid as long as the control uses it.

Method ColorComboBox.OnSetCustColors,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].pCustColors, lParam, xdx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message. The font belongs to the caller.
; Arguments:  Arg1: First message parameter = Font HANDLE, NULL = DPI scaled default font.
;             Arg2: Second message parameter = Redraw flag.
; Return:     eax = Zero.

Method ColorComboBox.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  mov [xsi].hUserFont, xax
  .if xax != 0
    invoke SelectObject, [xsi].hMemDC, [xsi].hUserFont
    .if [xsi].hOwnFont != 0
      invoke DeleteObject, [xsi].hOwnFont
      mov [xsi].hOwnFont, 0
    .endif
  .else
    mov [xsi].dDpi, 0                                   ;Force the creation of the default font
    OCall xsi.UpdateDpi
  .endif
  .if lParam != FALSE
    invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnSetLabel
; Purpose:    Event procedure for CCBM_SETLABEL message.
; Arguments:  Arg1: First message parameter = Label index (CCB_LABEL_xxx).
;             Arg2: Second message parameter = -> Text or NULL for the default text.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method ColorComboBox.OnSetLabel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetLabel, DWORD ptr wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message. The caption is the text of the popup button.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter = -> Text.
; Return:     eax = TRUE.

Method ColorComboBox.OnSetText, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseDropDown                               ;Its layout depends on the text width
  ACall xsi.OnSetText, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnSize
; Purpose:    Event procedure for WM_SIZE message. Resize the memory bitmap.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ColorComboBox.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  local hDC:HDC

  SetObject xsi
  OCall xsi.CloseDropDown
  .if [xsi].hMemDC != 0
    invoke GetClientRect, [xsi].hWnd, addr [xsi].FaceRect
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    invoke CreateCompatibleBitmap, hDC, [xsi].FaceRect.right, [xsi].FaceRect.bottom
    mov [xsi].hMemBmp, xax
    invoke ReleaseDC, [xsi].hWnd, hDC
    invoke DeleteObject, $invoke(SelectObject, [xsi].hMemDC, [xsi].hMemBmp)
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message. Alt+Down / Alt+Up toggle the popup.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ColorComboBox.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if (eax == VK_DOWN) || (eax == VK_UP)
    .ifBitClr [xsi].dFlags, BTF_DISABLED
      .if [xsi].hPopup == 0
        OCall xsi.DropDown
      .else
        OCall xsi.CloseDropDown
      .endif
    .endif
    xor eax, eax
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYDOWN, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.PaintPopup
; Purpose:    Draw the popup content.
; Arguments:  Arg1: Target DC.
; Return:     Nothing.

Method ColorComboBox.PaintPopup, uses xbx xdi xsi, hDC:HDC
  local Rct:RECT, dColor:COLORREF, dState:DWORD, hBrush:HBRUSH
  local hPrevFont:HFONT, dPrevBkMode:DWORD, dPrevColor:COLORREF

  SetObject xsi

  ;Background and border
  invoke GetSysColorBrush, COLOR_MENU
  invoke FillRect, hDC, addr [xsi].PopupRect, xax
  invoke GetSysColorBrush, COLOR_BTNSHADOW
  invoke FrameRect, hDC, addr [xsi].PopupRect, xax

  ;Palette cells
  xor ebx, ebx                                          ;ebx = cell index
  .while ebx < CCB_CELLS
    mov eax, ebx
    xor edx, edx
    mov ecx, CCB_COLS
    div ecx                                             ;eax = row, edx = column
    mov edi, eax
    mov eax, edx
    mul [xsi].dCellStep
    add eax, [xsi].GridRect.left
    mov Rct.left, eax
    add eax, [xsi].dCellSize
    mov Rct.right, eax
    mov eax, edi
    mul [xsi].dCellStep
    add eax, [xsi].GridRect.top
    mov Rct.top, eax
    add eax, [xsi].dCellSize
    mov Rct.bottom, eax

    lea xcx, CCB_Palette
    mov eax, [xcx + sizeof(COLORREF)*xbx]
    mov dColor, eax
    invoke SetDCBrushColor, hDC, dColor
    invoke GetStockObject, DC_BRUSH
    invoke FillRect, hDC, addr Rct, xax
    invoke GetSysColorBrush, COLOR_BTNSHADOW
    invoke FrameRect, hDC, addr Rct, xax

    ;Mark the hot cell, else the cell of the current color
    xor eax, eax
    .if ebx == [xsi].sdHotItem
      invoke GetSysColorBrush, COLOR_HIGHLIGHT
    .else
      mov ecx, dColor
      .if ecx == [xsi].Color
        invoke GetSysColorBrush, COLOR_WINDOWTEXT
      .endif
    .endif
    .if xax != 0
      mov hBrush, xax
      GrowRect Rct, 2
      invoke FrameRect, hDC, addr Rct, hBrush
      GrowRect Rct, -1
      invoke FrameRect, hDC, addr Rct, hBrush
    .endif
    inc ebx
  .endw

  ;"More colors..." button
  invoke MemClone, addr Rct, addr [xsi].MoreRect, sizeof(RECT)
  mov dState, DFCS_BUTTONPUSH
  .if [xsi].sdHotItem == CCB_ITEM_MORE
    .ifBitSet [xsi].dPopupFlags, CCBF_BTN_DOWN
      or dState, DFCS_PUSHED
    .else
      or dState, DFCS_HOT
    .endif
  .endif
  invoke DrawFrameControl, hDC, addr Rct, DFC_BUTTON, dState

  invoke GetCurrentObject, [xsi].hMemDC, OBJ_FONT       ;Same font as the control
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  mov dPrevBkMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  invoke GetSysColor, COLOR_BTNTEXT
  mov dPrevColor, $32($invoke(SetTextColor, hDC, eax))
  .ifBitSet dState, DFCS_PUSHED
    MoveRect Rct, 1
  .endif
  OCall xsi.GetLabel, CCB_LABEL_MORE
  mov xdi, xax
  invoke DrawTextEx, hDC, xdi, -1, addr Rct, DT_CENTER or DT_VCENTER or DT_SINGLELINE, NULL
  .if [xsi].sdHotItem == CCB_ITEM_MORE
    GrowRect Rct, -3
    invoke DrawFocusRect, hDC, addr Rct
  .endif
  invoke SetTextColor, hDC, dPrevColor
  invoke SetBkMode, hDC, dPrevBkMode
  invoke SelectObject, hDC, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.PickColor
; Purpose:    Set the color chosen by the user and notify the parent with CCBN_SELCHANGE.
; Arguments:  Arg1: New color.
; Return:     Nothing.

Method ColorComboBox.PickColor, uses xsi, NewColor:COLORREF
  SetObject xsi
  m2m [xsi].Color, NewColor, eax
  invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_INVALIDATE
  OCall xsi.SendNotification, CCBN_SELCHANGE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.PickItem
; Purpose:    Execute a popup item: pick a palette color or open the color dialog.
; Arguments:  Arg1: Item index.
; Return:     Nothing.

Method ColorComboBox.PickItem, uses xsi, sdItem:SDWORD
  local dColor:COLORREF

  SetObject xsi
  mov eax, sdItem
  .if eax == CCB_ITEM_MORE
    OCall xsi.CloseDropDown
    OCall xsi.ShowColorDialog
  .elseif eax < CCB_CELLS                               ;Unsigned => CCB_ITEM_NONE is skipped
    lea xcx, CCB_Palette
    mov eax, [xcx + sizeof(COLORREF)*xax]
    mov dColor, eax
    OCall xsi.CloseDropDown
    OCall xsi.PickColor, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.PopupProc
; Purpose:    Window procedure of the popup.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = Result of the message processing.
; Note:       Popup window HANDLE is passed in pSelf (hidden argument).

Method ColorComboBox.PopupProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, PS:PAINTSTRUCT, hDC:HDC, hMemDC:HDC, hMemBmp:HBITMAP, hPrevBmp:HBITMAP

  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xsi, [xax].CREATESTRUCT.lpCreateParams
    m2m [xsi].$Obj(ColorComboBox).hPopup, pSelf, xdx
    invoke SetWindowLongPtr, pSelf, GWLP_USERDATA, xsi
    invoke DefWindowProc, pSelf, uMsg, wParam, lParam
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA
    .if xax == NULL
      invoke DefWindowProc, pSelf, uMsg, wParam, lParam
    .else
      mov xsi, xax
      assume xsi:$ObjPtr(ColorComboBox)
      .if uMsg == WM_PAINT
        mov hDC, $invoke(BeginPaint, pSelf, addr PS)
        mov hMemDC, $invoke(CreateCompatibleDC, hDC)
        mov hMemBmp, $invoke(CreateCompatibleBitmap, hDC, [xsi].PopupRect.right, \
                                                          [xsi].PopupRect.bottom)
        mov hPrevBmp, $invoke(SelectObject, hMemDC, hMemBmp)
        OCall xsi::ColorComboBox.PaintPopup, hMemDC
        invoke BitBlt, hDC, 0, 0, [xsi].PopupRect.right, [xsi].PopupRect.bottom, \
                       hMemDC, 0, 0, SRCCOPY
        invoke SelectObject, hMemDC, hPrevBmp
        invoke DeleteObject, hMemBmp
        invoke DeleteDC, hMemDC
        invoke EndPaint, pSelf, addr PS
        xor eax, eax

      .elseif uMsg == WM_ERASEBKGND
        mov eax, TRUE                                   ;WM_PAINT draws everything

      .elseif uMsg == WM_MOUSEMOVE
        PntS2Pnt Pnt, lParam
        OCall xsi::ColorComboBox.HitTest, Pnt.x, Pnt.y
        .if eax != CCB_ITEM_NONE                        ;Keep the last hot item in the gaps
          OCall xsi::ColorComboBox.SetHotItem, eax
        .endif
        xor eax, eax

      .elseif (uMsg == WM_LBUTTONDOWN) || (uMsg == WM_RBUTTONDOWN)
        PntS2Pnt Pnt, lParam
        .if $invoke(PtInRect, addr [xsi].PopupRect, Pnt) == FALSE
          OCall xsi::ColorComboBox.CloseDropDown        ;Click outside closes the popup
        .elseif uMsg == WM_LBUTTONDOWN
          BitSet [xsi].dPopupFlags, CCBF_BTN_DOWN
          invoke InvalidateRect, pSelf, NULL, FALSE
        .endif
        xor eax, eax

      .elseif uMsg == WM_LBUTTONUP
        BitClr [xsi].dPopupFlags, CCBF_BTN_DOWN
        PntS2Pnt Pnt, lParam
        OCall xsi::ColorComboBox.HitTest, Pnt.x, Pnt.y
        .if eax != CCB_ITEM_NONE
          OCall xsi::ColorComboBox.PickItem, eax
        .else
          invoke InvalidateRect, pSelf, NULL, FALSE
        .endif
        xor eax, eax

      .elseif uMsg == WM_CAPTURECHANGED
        mov xax, lParam
        .if xax != pSelf
          OCall xsi::ColorComboBox.CloseDropDown
        .endif
        xor eax, eax

      .elseif uMsg == WM_MOUSEACTIVATE
        mov eax, MA_NOACTIVATE

      .elseif uMsg == WM_NCDESTROY
        invoke SetWindowLongPtr, pSelf, GWLP_USERDATA, NULL
        xor eax, eax

      .else
        invoke DefWindowProc, pSelf, uMsg, wParam, lParam
      .endif
      assume xsi:NOTHING
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.SendNotification
; Purpose:    Send a WM_COMMAND notification to the parent window.
; Arguments:  Arg1: Notification code (CCBN_xxx).
; Return:     Nothing.

Method ColorComboBox.SendNotification, uses xbx xsi, dCode:DWORD
  SetObject xsi
  invoke GetWindowLongPtr, [xsi].hWnd, GWLP_ID
  and eax, 0FFFFh
  mov ecx, dCode
  shl ecx, 16
  or eax, ecx
  mov ebx, eax                                          ;ebx = MAKEWPARAM(ID, dCode)
  invoke GetParent, [xsi].hWnd
  .if xax != 0
    invoke SendMessage, xax, WM_COMMAND, xbx, [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.SetHotItem
; Purpose:    Set the hot popup item and redraw the popup if it changed.
; Arguments:  Arg1: Item index.
; Return:     Nothing.

Method ColorComboBox.SetHotItem, uses xsi, sdItem:SDWORD
  SetObject xsi
  mov eax, sdItem
  .if eax != [xsi].sdHotItem
    mov [xsi].sdHotItem, eax
    .if [xsi].hPopup != 0
      invoke InvalidateRect, [xsi].hPopup, NULL, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.SetLabel
; Purpose:    Set the text of a label, e.g. to translate it. An open popup is closed.
; Arguments:  Arg1: Label index (CCB_LABEL_MORE).
;             Arg2: -> Text. It is copied. NULL or an empty text restores the default text.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       Call it after Init. CCB_LABEL_MORE is stored as the window caption.

Method ColorComboBox.SetLabel, uses xdi xsi, dIndex:DWORD, pText:PSTRING
  local cEmpty:CHR

  SetObject xsi
  mov cEmpty, 0
  mov xdi, pText
  .if xdi == NULL
    lea xdi, cEmpty
  .endif
  .if ([xsi].hWnd != 0) && (dIndex == CCB_LABEL_MORE)
    invoke SendMessage, [xsi].hWnd, WM_SETTEXT, 0, xdi  ;OnSetText closes the popup
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.ShowColorDialog
; Purpose:    Show the Windows color dialog and pick its result.
; Arguments:  None.
; Return:     Nothing.

Method ColorComboBox.ShowColorDialog, uses xsi
  local ChooseClr:CHOOSECOLOR

  SetObject xsi
  mov ChooseClr.lStructSize, sizeof(CHOOSECOLOR)
  invoke GetAncestor, [xsi].hWnd, GA_ROOT
  mov ChooseClr.hwndOwner, xax
  m2z ChooseClr.hInstance
  m2m ChooseClr.rgbResult, [xsi].Color, eax
  mov xax, [xsi].pCustColors
  .if xax == NULL
    lea xax, CCB_CustColors                             ;Shared by all instances
  .endif
  mov ChooseClr.lpCustColors, xax
  m2m ChooseClr.Flags, [xsi].dDialogFlags, eax
  m2z ChooseClr.lCustData
  m2z ChooseClr.lpfnHook
  m2z ChooseClr.lpTemplateName
  invoke ChooseColor, addr ChooseClr
  .if eax != FALSE
    OCall xsi.PickColor, ChooseClr.rgbResult
  .endif
  invoke SetFocus, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.Startup
; Purpose:    Register the ColorComboBox and popup window classes with the OS.
; Arguments:  None.
; Return:     Nothing.

Method ColorComboBox.Startup, uses xbx
  local WC:WNDCLASSEX

  ;Functions that older Windows versions do not have
  invoke GetModuleHandleA, offset szCcbUser32
  .if xax != 0
    mov xbx, xax
    invoke GetProcAddress, xbx, offset szCcbGetDpiForWindow
    mov CcbApi_pGetDpiForWindow, xax
    invoke GetProcAddress, xbx, offset szCcbGetSystemMetricsForDpi
    mov CcbApi_pGetSystemMetricsForDpi, xax
  .endif

  mov WC.cbSize, sizeof(WNDCLASSEX)
  m2z WC.style
  m2m WC.lpfnWndProc, $MethodAddr(ColorComboBox.WndProc), xdx
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xdx
  m2z WC.hbrBackground
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset(szColorComboBoxClass), xdx
  m2z WC.hIcon
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm
  invoke RegisterClassEx, addr WC

  mov WC.style, CS_DROPSHADOW or CS_SAVEBITS
  m2m WC.lpfnWndProc, $MethodAddr(ColorComboBox.PopupProc), xdx
  c2m WC.lpszClassName, offset(szColorComboBoxPopupClass), xdx
  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.UpdateDpi
; Purpose:    Read the DPI of the monitor the control is on. If it changed, recreate the DPI scaled
;             default font (unless a font was set with WM_SETFONT).
; Arguments:  None.
; Return:     Nothing.

Method ColorComboBox.UpdateDpi, uses xsi
  local LogFnt:LOGFONT, hFont:HFONT

  SetObject xsi
  invoke CcbGetDpi, [xsi].hWnd
  .if eax != [xsi].dDpi
    mov [xsi].dDpi, eax
    .if ([xsi].hUserFont == 0) && ([xsi].hMemDC != 0)
      ;DEFAULT_GUI_FONT has the size for the system DPI
      invoke GetStockObject, DEFAULT_GUI_FONT
      mov hFont, xax
      invoke GetObject, hFont, sizeof(LOGFONT), addr LogFnt
      invoke CcbGetSysDpi
      invoke MulDiv, LogFnt.lfHeight, [xsi].dDpi, eax
      mov LogFnt.lfHeight, eax
      m2z LogFnt.lfWidth
      mov hFont, $invoke(CreateFontIndirect, addr LogFnt)
      .if xax != 0
        invoke SelectObject, [xsi].hMemDC, hFont
        .if [xsi].hOwnFont != 0
          invoke DeleteObject, [xsi].hOwnFont
        .endif
        m2m [xsi].hOwnFont, hFont, xax
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ColorComboBox.WndProc
; Purpose:    Processing of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the message ID.
; Note:       Window HANDLE is passed in pSelf (hidden argument).

Method ColorComboBox.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    .if [xax].CREATESTRUCT.lpCreateParams == NULL
      ;If lpCreateParams is NULL, then it is a resource call => Create new object instance
      mov xsi, $New(ColorComboBox)
      OCall xax::ColorComboBox.InitRes, pSelf
    .else
      ;Init call
      mov xsi, [xax].CREATESTRUCT.lpCreateParams
      m2m [xsi].$Obj(ColorComboBox).hWnd, pSelf, xdx
    .endif
    invoke SetWindowLongPtr, pSelf, GWLP_USERDATA, xsi
    OCall xsi::ColorComboBox.Dispatch, pSelf, uMsg, wParam, lParam
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA       ;If GWL_USERDATA wasn't set,
    .if xax == NULL                                     ;GetWindowLong returns NULL
      invoke DefWindowProc, pSelf, uMsg, wParam, lParam
    .else
      OCall xax::ColorComboBox.Dispatch, pSelf, uMsg, wParam, lParam
    .endif
  .endif
MethodEnd

endif
