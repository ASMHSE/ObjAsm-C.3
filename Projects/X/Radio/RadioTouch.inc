; ==================================================================================================
; Title:      RadioTouch.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio, application object: touch mode.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The touch mode is an other layout of the same window with large controls, rows and menus.
;               Menu Options, "Touch mode". The normal mode does not use this file, except for SetTouch.
;             - TouchCtls has the positions at 96 DPI. TouchApply puts them in Bases in place of the ones
;               of the dialog template, so Layout and the Dynamic Layout work as in the normal mode.
;             - If the monitor is too low even for the smallest list, everything gets smaller: dLayDpi is
;               less than the DPI of the window, see FitHeight. dTouchDpi is the same value for the
;               procedures that draw. It is zero in the normal mode, see Radio_Globals.inc.
;             - Windows sends mouse messages for a finger that nobody handles. That is right for the
;               lists, the menus and the normal buttons. A held finger becomes a right click, so the
;               buttons minus and plus and the slider use WM_POINTERxxx. These messages end there,
;               otherwise Windows would send the mouse messages, too.
;             - Position, size and column widths belong to the mode. They have their own keys in Radio.ini.
; ==================================================================================================


TOUCH_CX          equ   640                             ;Client area at 96 DPI
TOUCH_CY          equ   840
TOUCH_BELOW       equ   700                             ;What is lower moves with the end of the lists
TOUCH_PLAY        equ   768                             ;  and with the gap over this row
TOUCH_CUT_LIST    equ   230                             ;Limits of the cuts: the lists,
TOUCH_CUT_GAP     equ   12                              ;  the gap over the Play button
TOUCH_CUT_HEAD    equ   48                              ;  and the display
TOUCH_ROW         equ   52                              ;Rows of the lists
TOUCH_HEADER      equ   44                              ;Column titles
TOUCH_COL         equ   60                              ;Column with the Play button
TOUCH_COL_FORMAT  equ   150                             ;The same for the new stations, with the format
TOUCH_FIELD       equ   48                              ;Filter
TOUCH_KNOB        equ   34                              ;Handle of the slider
TOUCH_DROP        equ   8                               ;Rows of an open combobox

;Fonts
TF_14             equ   0
TF_15             equ   1
TF_16             equ   2
TF_17             equ   3
TF_17B            equ   4                               ;Semibold
TF_18B            equ   5
TF_COUNT          equ   6

;Shapes, see TouchShape
SH_PLAY           equ   0
SH_STOP           equ   1
SH_CLEAR          equ   2
SH_DOWN           equ   3
SH_KNOB           equ   4
SH_UP             equ   5
SH_ZOOM           equ   4                               ;They are drawn larger, for smooth edges

;Colors: normal and COLOR_xxx for a high contrast theme
TC_BACK           equ   0
TC_FIELD          equ   1
TC_LINE           equ   2
TC_TEXT           equ   3
TC_FOCUS          equ   4
TC_DOWN           equ   5
TC_SHAPE          equ   6
TC_PLAYING        equ   7
TC_TRACK          equ   8
TC_RING           equ   9
TC_ROW            equ   10
TC_COMBO          equ   11

TOUCH_CTL struct
  dID             DWORD     ?
  Rct             RECT      <>                          ;Left, top, width, height
  dFont           DWORD     ?
TOUCH_CTL ends

.const
TouchCtls         TOUCH_CTL {IDC_DISPLAY,      { 0,   0, 640, 172}, TF_14}
                  TOUCH_CTL {IDC_LBL_COUNTRY,  {16, 184, 176,  20}, TF_14}
                  TOUCH_CTL {IDC_COUNTRY,      {16, 206, 176, 434}, TF_17}
                  TOUCH_CTL {IDC_LBL_STYLE,    {204, 184, 176, 20}, TF_14}
                  TOUCH_CTL {IDC_STYLE,        {204, 206, 176, 434}, TF_17}
                  TOUCH_CTL {IDC_LBL_NAME,     {392, 184, 232, 20}, TF_14}
                  TOUCH_CTL {IDC_NAME,         {392, 206, 232, 48}, TF_17}
                  TOUCH_CTL {IDC_STATIONS,     {16, 266, 608, 468}, TF_17}
                  TOUCH_CTL {IDC_TXT_COUNT,    {264, 735, 360, 20}, TF_14}
                  TOUCH_CTL {IDC_TXT_RESULTS,  {16, 266, 608,  44}, TF_15}
                  TOUCH_CTL {IDC_RESULTS,      {16, 314, 608, 382}, TF_17}
                  TOUCH_CTL {IDC_BTN_ADD,      {16, 704, 196,  48}, TF_16}
                  TOUCH_CTL {IDC_BTN_MORE,     {222, 704, 196, 48}, TF_16}
                  TOUCH_CTL {IDC_BTN_BACK,     {428, 704, 196, 48}, TF_16}
                  TOUCH_CTL {IDC_TXT_FOUND,    {16, 266, 608,  44}, TF_15}
                  TOUCH_CTL {IDC_FOUND,        {16, 314, 608, 382}, TF_17}
                  TOUCH_CTL {IDC_BTN_USE,      {16, 704, 196,  48}, TF_16}
                  TOUCH_CTL {IDC_BTN_NONE,     {428, 704, 196, 48}, TF_16}
                  TOUCH_CTL {IDC_BTN_PLAY,     {16, 768, 132,  56}, TF_18B}
                  TOUCH_CTL {IDC_BTN_MUTE,     {162, 768, 56,  56}, TF_14}
                  TOUCH_CTL {IDC_BTN_VOL_DOWN, {226, 768, 56,  56}, TF_14}
                  TOUCH_CTL {IDC_VOLUME,       {290, 768, 214, 56}, TF_14}
                  TOUCH_CTL {IDC_BTN_VOL_UP,   {512, 768, 56,  56}, TF_14}
                  TOUCH_CTL {IDC_TXT_VOLUME,   {576, 784, 48,  26}, TF_17}
                  TOUCH_CTL {IDC_LBL_VOLUME,   { 0, 768,   0,   0}, TF_14}  ;Not visible, but Alt+V works
                  TOUCH_CTL {0,                { 0,   0,   0,   0}, TF_14}

TouchHeights      dd    14, 15, 16, 17, 17, 18
TouchColors       dd    $RGB(220,228,236), COLOR_BTNFACE
                  dd    $RGB(255,255,255), COLOR_WINDOW
                  dd    $RGB(133,147,161), COLOR_WINDOWTEXT
                  dd    $RGB(27,36,48),    COLOR_WINDOWTEXT
                  dd    $RGB(0,120,215),   COLOR_HIGHLIGHT
                  dd    $RGB(188,202,216), COLOR_BTNFACE
                  dd    $RGB(95,113,131),  COLOR_WINDOWTEXT
                  dd    $RGB(11,111,101),  COLOR_WINDOWTEXT
                  dd    $RGB(180,192,204), COLOR_GRAYTEXT
                  dd    $RGB(255,255,255), COLOR_WINDOW
                  dd    $RGB(227,232,237), COLOR_GRAYTEXT
                  dd    $RGB(228,232,236), COLOR_WINDOW

;Who gets the additional space of a larger window, if it is different from LayoutRules
TouchRules        LAYOUT_RULE {IDC_VOLUME,       {  0, 100, 100,   0}}
                  LAYOUT_RULE {IDC_BTN_MUTE,     {  0, 100,   0,   0}}
                  LAYOUT_RULE {IDC_BTN_VOL_DOWN, {  0, 100,   0,   0}}
                  LAYOUT_RULE {0,                {  0,   0,   0,   0}}
;Columns in 1/10000 of the space without the last one, in the order of the lists. All three of LV_FOUND
TouchWidths       dd    4600, 2740, 2660, 0
                  dd    3333, 3333, 3334, 0
                  dd    4800, 2700, 2500, 0

;In RadioScroll.inc
BAR_WIDTH         equ   36                              ;Pixels at 96 DPI. The arrows are as high
DlgLayoutProc     proto :HWND, :LPARAM                  ;In RadioTouchDlg.inc
BarInit           proto :HWND

.data
align @WordSize
hTouchFonts       HFONT     TF_COUNT dup(0)
hMouseFont        HFONT     0                           ;See MouseFont
dTouchFinger      DWORD     0                           ;Its number
dTouchOver        DWORD     0                           ;TRUE = the finger is over the button
sdTouchGrab       SDWORD    0                           ;Slider: finger - middle of the handle
dNameFull         DWORD     FALSE                       ;TRUE = the name field shows its button
cTouchKey         CHR       32 dup(0)
align @WordSize
pTouchFeedback    POINTER   0                           ;Windows 8 and later

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  TouchPix
; Purpose:    Convert a length at 96 DPI for the touch mode.
; Arguments:  Arg1: Length.
; Return:     eax = Pixels.

TouchPix proc dLength:DWORD
  invoke MulDiv, dLength, dTouchDpi, 96
  ret
TouchPix endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchColor
; Purpose:    Return a color of the touch mode.
; Arguments:  Arg1: TC_xxx.
; Return:     eax = Color.

TouchColor proc uses xbx dIndex:DWORD
  mov ebx, dIndex
  invoke HighContrast
  lea xcx, TouchColors
  .if eax != FALSE
    mov eax, [xcx + 8*xbx + 4]
    invoke GetSysColor, eax
  .else
    mov eax, [xcx + 8*xbx]
  .endif
  ret
TouchColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchFill
; Purpose:    Fill a rectangle and draw a frame inside of it.
; Arguments:  Arg1: DC.
;             Arg2: -> RECT.
;             Arg3: TC_xxx of the background, -1 = none.
;             Arg4: TC_xxx of the frame.
;             Arg5: Width of the frame in pixels, may be 0.
; Return:     Nothing.

TouchFill proc uses xbx xdi hDC:HDC, pRect:PRECT, dBack:DWORD, dFrame:DWORD, dWidth:DWORD
  local Rct:RECT

  mov xbx, $invoke(GetStockObject, DC_BRUSH)
  mov xcx, pRect
  s2s Rct, RECT ptr [xcx], xax, xdx, xcx, xmm0, xmm1
  .if dBack != -1
    mov edi, $32($invoke(TouchColor, dBack))
    invoke SetDCBrushColor, hDC, edi
    invoke FillRect, hDC, addr Rct, xbx
  .endif
  .if dWidth != 0
    mov edi, $32($invoke(TouchColor, dFrame))
    invoke SetDCBrushColor, hDC, edi
    mov edi, dWidth
    .while edi != 0
      invoke FrameRect, hDC, addr Rct, xbx
      invoke InflateRect, addr Rct, -1, -1
      dec edi
    .endw
  .endif
  ret
TouchFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchShape
; Purpose:    Draw a shape with smooth edges over the present background.
; Arguments:  Arg1: DC.
;             Arg2: Left side.
;             Arg3: Top.
;             Arg4: Width and height. The shape is on a grid of 20 units.
;             Arg5: SH_xxx.
;             Arg6: TC_xxx.
; Return:     Nothing.

TouchShape proc uses xbx xdi hDC:HDC, sdLeft:SDWORD, sdTop:SDWORD, dSize:DWORD, dKind:DWORD, dColor:DWORD
  local hZoomDC:HDC, hBmp:HBITMAP, hPrevBmp:HANDLE, hPen:HANDLE, hPrevPen:HANDLE, hPrevBrush:HANDLE
  local Points[3]:POINT, Log:LOGBRUSH, dClr:DWORD, dPos1:DWORD, dPos2:DWORD, dPos3:DWORD, dPos4:DWORD, dPen:DWORD
  local dRing:DWORD, dLine:DWORD

  mov dClr, $32($invoke(TouchColor, dColor))
  mov ebx, dSize
  imul ebx, ebx, SH_ZOOM
  mov hZoomDC, $invoke(CreateCompatibleDC, hDC)
  mov hBmp, $invoke(CreateCompatibleBitmap, hDC, ebx, ebx)
  mov hPrevBmp, $invoke(SelectObject, hZoomDC, hBmp)
  invoke SetStretchBltMode, hZoomDC, COLORONCOLOR
  invoke StretchBlt, hZoomDC, 0, 0, ebx, ebx, hDC, sdLeft, sdTop, dSize, dSize, SRCCOPY

  mov hPrevBrush, $invoke(SelectObject, hZoomDC, $invoke(GetStockObject, DC_BRUSH))
  mov hPrevPen, $invoke(SelectObject, hZoomDC, $invoke(GetStockObject, NULL_PEN))
  invoke SetDCBrushColor, hZoomDC, dClr
  mov hPen, 0
  .if dKind == SH_PLAY                                  ;5,3  5,17  17,10
    mov Points[0*sizeof(POINT)].x, $32($invoke(MulDiv, ebx, 5, 20))
    mov Points[1*sizeof(POINT)].x, eax
    mov Points[0*sizeof(POINT)].y, $32($invoke(MulDiv, ebx, 3, 20))
    mov Points[1*sizeof(POINT)].y, $32($invoke(MulDiv, ebx, 17, 20))
    mov Points[2*sizeof(POINT)].x, eax
    mov Points[2*sizeof(POINT)].y, $32($invoke(MulDiv, ebx, 10, 20))
    invoke Polygon, hZoomDC, addr Points, 3
  .elseif dKind == SH_STOP
    mov dPos1, $32($invoke(MulDiv, ebx, 4, 20))
    mov dPos2, $32($invoke(MulDiv, ebx, 16, 20))
    mov dPen, $32($invoke(MulDiv, ebx, 2, 20))
    invoke RoundRect, hZoomDC, dPos1, dPos1, dPos2, dPos2, dPen, dPen
  .elseif dKind == SH_KNOB
    mov dLine, $32($invoke(TouchColor, TC_SHAPE))       ;Thin outline, ring, handle
    invoke SetDCBrushColor, hZoomDC, dLine
    invoke Ellipse, hZoomDC, 0, 0, ebx, ebx
    mov dPos1, $32($invoke(MulDiv, ebx, 1, TOUCH_KNOB))
    mov edi, ebx
    sub edi, eax
    mov dRing, $32($invoke(TouchColor, TC_RING))
    invoke SetDCBrushColor, hZoomDC, dRing
    invoke Ellipse, hZoomDC, dPos1, dPos1, edi, edi
    mov dPos1, $32($invoke(MulDiv, ebx, 5, TOUCH_KNOB))
    mov edi, ebx
    sub edi, eax
    invoke SetDCBrushColor, hZoomDC, dClr
    invoke Ellipse, hZoomDC, dPos1, dPos1, edi, edi
  .else
    mov dPen, $32($invoke(MulDiv, ebx, 2, 20))
    mov Log.lbStyle, BS_SOLID
    m2m Log.lbColor, dClr, eax
    m2z Log.lbHatch
    mov hPen, $invoke(ExtCreatePen, PS_GEOMETRIC or PS_SOLID or PS_ENDCAP_ROUND or PS_JOIN_ROUND, dPen, addr Log, 0, NULL)
    invoke SelectObject, hZoomDC, hPen
    .if dKind == SH_CLEAR
      mov dPos1, $32($invoke(MulDiv, ebx, 5, 20))
      mov dPos2, $32($invoke(MulDiv, ebx, 15, 20))
      invoke MoveToEx, hZoomDC, dPos1, dPos1, NULL
      invoke LineTo, hZoomDC, dPos2, dPos2
      invoke MoveToEx, hZoomDC, dPos1, dPos2, NULL
      invoke LineTo, hZoomDC, dPos2, dPos1
    .else                                               ;4,7  10,13  16,7
      mov dPos1, $32($invoke(MulDiv, ebx, 4, 20))
      mov dPos2, $32($invoke(MulDiv, ebx, 7, 20))
      mov dPos3, $32($invoke(MulDiv, ebx, 10, 20))
      mov dPos4, $32($invoke(MulDiv, ebx, 13, 20))
      .if dKind == SH_UP
        xchg eax, dPos2
        mov dPos4, eax
      .endif
      invoke MoveToEx, hZoomDC, dPos1, dPos2, NULL
      invoke LineTo, hZoomDC, dPos3, dPos4
      mov dPos1, $32($invoke(MulDiv, ebx, 16, 20))
      invoke LineTo, hZoomDC, dPos1, dPos2
    .endif
  .endif

  invoke SetStretchBltMode, hDC, HALFTONE
  invoke SetBrushOrgEx, hDC, 0, 0, NULL
  invoke StretchBlt, hDC, sdLeft, sdTop, dSize, dSize, hZoomDC, 0, 0, ebx, ebx, SRCCOPY
  invoke SelectObject, hZoomDC, hPrevPen
  invoke SelectObject, hZoomDC, hPrevBrush
  .if hPen != 0
    invoke DeleteObject, hPen
  .endif
  invoke SelectObject, hZoomDC, hPrevBmp
  invoke DeleteObject, hBmp
  invoke DeleteDC, hZoomDC
  ret
TouchShape endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchFontsDrop
; Purpose:    Release fonts that no control uses any more.
; Arguments:  Arg1: -> Fonts.
; Return:     Nothing.

TouchFontsDrop proc uses xbx xdi pFonts:POINTER
  mov xdi, pFonts
  xor ebx, ebx
  .while ebx < TF_COUNT
    .if HFONT ptr [xdi + sizeof(HFONT)*xbx] != 0
      invoke DeleteObject, HFONT ptr [xdi + sizeof(HFONT)*xbx]
      m2z HFONT ptr [xdi + sizeof(HFONT)*xbx]
    .endif
    inc ebx
  .endw
  ret
TouchFontsDrop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchRows
; Purpose:    Set the height of the rows of a list. An image list without images does it.
; Arguments:  Arg1: ListView HANDLE.
;             Arg2: Height in pixels, 0 = normal.
; Return:     Nothing.

TouchRows proc uses xbx hList:HWND, dHeight:DWORD
  xor ebx, ebx
  .if dHeight != 0
    mov xbx, $invoke(ImageList_Create, 1, dHeight, ILC_COLOR, 1, 1)
    invoke ImageList_SetIconSize, xbx, 0, dHeight
  .endif
  .if xbx == 0
    mov xbx, $invoke(ImageList_Create, 1, 1, ILC_COLOR, 1, 1)  ;Without images the rows would keep their height
    invoke ImageList_SetIconSize, xbx, 0, 1             ;Width 0: the text keeps its position
    mov xax, xbx
    xor ebx, ebx
    invoke SendMessage, hList, LVM_SETIMAGELIST, LVSIL_SMALL, xax
    .if xax != 0
      invoke ImageList_Destroy, xax
    .endif
  .endif
  invoke SendMessage, hList, LVM_SETIMAGELIST, LVSIL_SMALL, xbx
  .if xax != 0
    invoke ImageList_Destroy, xax
  .endif
  ret
TouchRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchFeedback
; Purpose:    Switch the marks that Windows draws under a finger off or on for a control.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: TRUE = off.
; Return:     Nothing.

TouchFeedback proc uses xbx xdi hCtl:HWND, dOff:DWORD
  local dValue:DWORD, dSize:DWORD, pValue:POINTER

  invoke GetModuleHandle, $OfsCStr("user32.dll")
  mov xcx, xax
  invoke GetProcAddress, xcx, $OfsCStrA("SetWindowFeedbackSetting")  ;Windows 8
  mov pTouchFeedback, xax                               ;Global, xsp changes before the call
  .if xax != NULL
    m2z dValue
    m2z dSize
    m2z pValue
    .if dOff != FALSE
      mov dSize, sizeof(DWORD)
      lea xax, dValue
      mov pValue, xax
    .endif
    mov ebx, 1                                          ;FEEDBACK_TOUCH_CONTACTVISUALIZATION
    .while ebx <= 11
      if TARGET_BITNESS eq 64
        mov rcx, hCtl
        mov edx, ebx
        xor r8d, r8d
        mov r9d, dSize
        mov rax, pValue
        sub rsp, 48                                     ;Keeps the stack aligned
        mov [rsp + 32], rax
        call pTouchFeedback
        add rsp, 48
      else
        push pValue
        push dSize
        push 0
        push ebx
        push hCtl
        call pTouchFeedback
      endif
      .if ebx == 1
        mov ebx, 6                                      ;2 to 6 are for a pen
      .endif
      inc ebx
    .endw
  .endif
  ret
TouchFeedback endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchKey
; Purpose:    Return the name of a setting that each mode has for itself.
; Arguments:  Arg1: -> Key of the normal mode.
; Return:     xax -> Key. It is valid until the next call.

TouchKey proc pKey:PSTRING
  mov xax, pKey
  .if dTouchDpi != 0
    invoke StrCopy, addr cTouchKey, $OfsCStr("Touch")
    invoke StrCCat, addr cTouchKey, pKey, lengthof(cTouchKey)
    lea xax, cTouchKey
  .endif
  ret
TouchKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchColumns
; Purpose:    Calculate the columns of the station list or of the new stations. The last one is fixed.
; Arguments:  Arg1: -> LIST_VIEW.
;             Arg2: Width of the list.
;             Arg3: -> Widths in pixels.
; Return:     Nothing.

TouchColumns proc uses xbx xdi xsi pList:POINTER, dWidth:DWORD, pWidths:POINTER
  mov xsi, pList
  mov xdi, pWidths
  mov eax, $32($invoke(TouchLast, xsi))
  mov [xdi + 3*sizeof(DWORD)], eax
  mov ebx, dWidth
  sub ebx, eax
  .if SDWORD ptr ebx < 0
    xor ebx, ebx
  .endif
  mov dWidth, ebx
  mov [xdi], $32($invoke(MulDiv, dWidth, [xsi].LIST_VIEW.dWidths, COL_WHOLE))
  sub ebx, eax
  mov [xdi + sizeof(DWORD)], $32($invoke(MulDiv, dWidth, [xsi].LIST_VIEW.dWidths[sizeof(DWORD)], COL_WHOLE))
  sub ebx, eax
  mov [xdi + 2*sizeof(DWORD)], ebx
  ret
TouchColumns endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchLast
; Purpose:    Return the width of the last column if it is a fixed one.
; Arguments:  Arg1: -> LIST_VIEW.
; Return:     eax = Pixels, 0 = all columns can be changed.

TouchLast proc pList:POINTER
  xor eax, eax
  mov xcx, pList
  .if dTouchDpi != 0 && [xcx].LIST_VIEW.dKind != LV_FOUND
    mov edx, TOUCH_COL
    .if [xcx].LIST_VIEW.dKind == LV_RESULTS
      mov edx, TOUCH_COL_FORMAT
    .endif
    invoke TouchPix, edx
  .endif
  ret
TouchLast endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MouseFont
; Purpose:    Return the font of the dialog for the present DPI.
; Arguments:  Arg1: Dialog HANDLE.
; Return:     xax = Font. It belongs to the dialog or to this procedure.

MouseFont proc uses xbx xdi hDlg:HWND
  local Info:LOGFONT

  mov xbx, $invoke(SendMessage, hDlg, WM_GETFONT, 0, 0)
  invoke GetObject, xbx, sizeof(Info), addr Info
  .if eax != 0
    mov edi, $32($invoke(DpiGetForWindow, hDlg))
    mov edi, $32($invoke(MulDiv, 9, edi, 72))
    neg edi
    .if edi != Info.lfHeight                            ;The DPI has changed in the touch mode
      mov Info.lfHeight, edi
      .if hMouseFont != 0
        invoke DeleteObject, hMouseFont
      .endif
      invoke CreateFontIndirect, addr Info
      mov hMouseFont, xax
      mov xbx, xax
    .endif
  .endif
  mov xax, xbx
  ret
MouseFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchWiden
; Purpose:    Make the window wide enough for the large menu bar. In a narrow window it gets two lines and
;             Layout would measure a wrong frame.
; Arguments:  Arg1: Window HANDLE.
; Return:     Nothing.

TouchWiden proc uses xbx hWnd:HWND
  local Wnd:RECT, Rct:RECT

  invoke GetWindowRect, hWnd, addr Wnd
  invoke GetClientRect, hWnd, addr Rct
  mov ebx, $32($invoke(DpiGetForWindow, hWnd))
  invoke MulDiv, TOUCH_CX, ebx, 96
  .if SDWORD ptr eax > Rct.right
    mov ebx, eax
    sub ebx, Rct.right
    add ebx, Wnd.right
    sub ebx, Wnd.left
    mov eax, Wnd.bottom
    sub eax, Wnd.top
    mov Rct.bottom, eax
    invoke SetWindowPos, hWnd, 0, 0, 0, ebx, Rct.bottom, SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE or \
                         SWP_NOREDRAW
  .endif
  ret
TouchWiden endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchFind
; Purpose:    Find the position of a control in the touch mode.
; Arguments:  Arg1: Control ID.
; Return:     xax -> TOUCH_CTL or NULL.

TouchFind proc dID:DWORD
  lea xax, TouchCtls
  mov ecx, dID
  .while [xax].TOUCH_CTL.dID != 0
    .if ecx == [xax].TOUCH_CTL.dID
      ret
    .endif
    add xax, sizeof(TOUCH_CTL)
  .endw
  xor eax, eax
  ret
TouchFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComboProc
; Purpose:    Subclass procedure of a combobox in touch mode: draw the closed field.
; Arguments:  See SUBCLASSPROC.
; Return:     xax = Depends on the message.

ComboProc proc uses xbx xdi hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  local PS:PAINTSTRUCT, Rct:RECT, hMemDC:HDC, hBmp:HBITMAP, hOldBmp:HANDLE, hOldFont:HANDLE
  local dClr:DWORD, dSize:DWORD, dPosY:DWORD, cText[128]:CHR

  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset ComboProc, uID
  .elseif uMsg == CB_SETCURSEL || uMsg == WM_SETFOCUS || uMsg == WM_KILLFOCUS
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    mov xbx, xax
    invoke InvalidateRect, hWnd, NULL, FALSE
    mov xax, xbx
    ret
  .elseif uMsg == WM_ERASEBKGND
    mov eax, TRUE
    ret
  .elseif uMsg == WM_PAINT
    invoke BeginPaint, hWnd, addr PS
    invoke GetClientRect, hWnd, addr Rct
    mov hMemDC, $invoke(CreateCompatibleDC, PS.hdc)
    mov hBmp, $invoke(CreateCompatibleBitmap, PS.hdc, Rct.right, Rct.bottom)
    mov hOldBmp, $invoke(SelectObject, hMemDC, hBmp)
    mov ebx, TC_LINE
    mov edi, 1
    invoke GetFocus
    .if xax == hWnd
      mov ebx, TC_FOCUS
      mov edi, $32($invoke(TouchPix, 2))
    .endif
    invoke TouchFill, hMemDC, addr Rct, TC_COMBO, ebx, edi

    mov dSize, $32($invoke(TouchPix, 16))
    mov eax, Rct.bottom
    sub eax, dSize
    sar eax, 1
    mov dPosY, eax
    mov ebx, $32($invoke(TouchPix, 12))
    mov edi, Rct.right
    sub edi, ebx
    sub edi, dSize
    invoke TouchShape, hMemDC, edi, dPosY, dSize, SH_DOWN, TC_TEXT
    mov Rct.left, ebx
    sub edi, 4
    mov Rct.right, edi

    invoke GetWindowText, hWnd, addr cText, lengthof(cText)
    invoke SendMessage, hWnd, WM_GETFONT, 0, 0
    mov hOldFont, $invoke(SelectObject, hMemDC, xax)
    invoke SetBkMode, hMemDC, TRANSPARENT
    mov dClr, $32($invoke(TouchColor, TC_TEXT))
    invoke SetTextColor, hMemDC, dClr
    invoke DrawText, hMemDC, addr cText, -1, addr Rct, \
                     DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
    invoke SelectObject, hMemDC, hOldFont
    invoke GetClientRect, hWnd, addr Rct
    invoke BitBlt, PS.hdc, 0, 0, Rct.right, Rct.bottom, hMemDC, 0, 0, SRCCOPY
    invoke SelectObject, hMemDC, hOldBmp
    invoke DeleteObject, hBmp
    invoke DeleteDC, hMemDC
    invoke EndPaint, hWnd, addr PS
    xor eax, eax
    ret
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
ComboProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComboDraw
; Purpose:    Draw a row of an open combobox in touch mode.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

ComboDraw proc uses xbx pDraw:POINTER
  local Rct:RECT, dBack:DWORD, dText:DWORD, cText[128]:CHR

  mov xbx, pDraw
  .if !([xbx].DRAWITEMSTRUCT.itemState & ODS_COMBOBOXEDIT) && [xbx].DRAWITEMSTRUCT.itemID != -1
    mov dBack, COLOR_WINDOW
    mov dText, COLOR_WINDOWTEXT
    .if [xbx].DRAWITEMSTRUCT.itemState & ODS_SELECTED
      mov dBack, COLOR_HIGHLIGHT
      mov dText, COLOR_HIGHLIGHTTEXT
    .endif
    s2s Rct, [xbx].DRAWITEMSTRUCT.rcItem, xax, xcx, xdx, xmm0, xmm1
    mov dBack, $32($invoke(GetSysColor, dBack))
    mov dText, $32($invoke(GetSysColor, dText))
    invoke SetDCBrushColor, [xbx].DRAWITEMSTRUCT.hDC, dBack
    invoke GetStockObject, DC_BRUSH
    invoke FillRect, [xbx].DRAWITEMSTRUCT.hDC, addr Rct, xax
    m2z cText[0]
    invoke SendMessage, [xbx].DRAWITEMSTRUCT.hwndItem, CB_GETLBTEXT, [xbx].DRAWITEMSTRUCT.itemID, addr cText
    invoke TouchPix, 12
    add Rct.left, eax
    invoke SetBkMode, [xbx].DRAWITEMSTRUCT.hDC, TRANSPARENT
    invoke SetTextColor, [xbx].DRAWITEMSTRUCT.hDC, dText
    invoke DrawText, [xbx].DRAWITEMSTRUCT.hDC, addr cText, -1, addr Rct, \
                     DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  .elseif [xbx].DRAWITEMSTRUCT.itemState & ODS_COMBOBOXEDIT
    invoke InvalidateRect, [xbx].DRAWITEMSTRUCT.hwndItem, NULL, FALSE  ;ComboProc draws it
  .endif
  ret
ComboDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ComboAgain
; Purpose:    Create a combobox again. Windows accepts the style for large rows only at this moment.
; Arguments:  Arg1: Combobox HANDLE.
;             Arg2: TRUE = touch mode.
; Return:     xax = New HANDLE, the old one if it failed. Texts, selection and place are the same.

ComboAgain proc uses xbx xdi xsi hOld:HWND, dOn:DWORD
  local hNew:HWND, hDlg:HWND, dStyle:DWORD, dExStyle:DWORD, dID:DWORD, dCount:DWORD, xValue:XWORD
  local cText[256]:CHR, Info:COMBOBOXINFO

  mov hDlg, $invoke(GetParent, hOld)
  mov dID, $32($invoke(GetDlgCtrlID, hOld))
  mov dExStyle, $32($invoke(GetWindowLong, hOld, GWL_EXSTYLE))
  invoke GetWindowLong, hOld, GWL_STYLE
  and eax, not (CBS_OWNERDRAWFIXED or CBS_HASSTRINGS)
  or eax, WS_VSCROLL                                    ;Windows has moved this style to the list
  .if dOn != FALSE
    or eax, CBS_OWNERDRAWFIXED or CBS_HASSTRINGS
  .endif
  mov dStyle, eax
  mov edi, dID
  invoke CreateWindowEx, dExStyle, $OfsCStr("ComboBox"), NULL, dStyle, 0, 0, 100, 200, hDlg, xdi, hInstance, NULL
  mov hNew, xax
  .if xax == 0
    mov xax, hOld
    ret
  .endif
  mov dCount, $32($invoke(SendMessage, hOld, CB_GETCOUNT, 0, 0))
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount                        ;They are already sorted
    invoke SendMessage, hOld, CB_GETLBTEXTLEN, xbx, 0
    .if eax < lengthof(cText)
      invoke SendMessage, hOld, CB_GETLBTEXT, xbx, addr cText
      mov xValue, $invoke(SendMessage, hOld, CB_GETITEMDATA, xbx, 0)
      invoke SendMessage, hNew, CB_INSERTSTRING, -1, addr cText
      mov edi, eax
      invoke SendMessage, hNew, CB_SETITEMDATA, xdi, xValue
    .endif
    inc ebx
  .endw
  mov ebx, $32($invoke(SendMessage, hOld, CB_GETCURSEL, 0, 0))
  .if ebx != -1
    invoke SendMessage, hNew, CB_SETCURSEL, xbx, 0
  .endif
  .if dOn != FALSE
    invoke SetWindowSubclass, hNew, offset ComboProc, 1, 0
    invoke SendMessage, hNew, CB_SETMINVISIBLE, TOUCH_DROP, 0
    mov Info.cbSize, sizeof(Info)
    invoke GetComboBoxInfo, hNew, addr Info
    invoke BarAttach, Info.hwndList, BAR_DROP
  .endif
  invoke SetWindowPos, hNew, hOld, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE or SWP_NOREDRAW
  invoke GetFocus
  .if xax == hOld
    invoke SetFocus, hNew
  .endif
  invoke DestroyWindow, hOld
  mov xax, hNew
  ret
ComboAgain endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NameProc
; Purpose:    Subclass procedure of the field for the station name. In touch mode the text is in the
;             middle of the higher field and there is a button to clear it. Both are outside of the client
;             area, so Windows does the rest.
; Arguments:  See SUBCLASSPROC. dData = TRUE: a field of a dialog, without this button.
; Return:     xax = Depends on the message.

NameProc proc uses xbx xdi hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  local Rct:RECT, Inner:RECT, hDC:HDC, Metrics:TEXTMETRIC, hOldFont:HANDLE, dSide:DWORD, dSize:DWORD

  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset NameProc, uID
  .elseif dTouchDpi != 0
    .if uMsg == WM_NCCALCSIZE
      mov hDC, $invoke(GetDC, hWnd)
      invoke SendMessage, hWnd, WM_GETFONT, 0, 0
      mov hOldFont, $invoke(SelectObject, hDC, xax)
      invoke GetTextMetrics, hDC, addr Metrics
      invoke SelectObject, hDC, hOldFont
      invoke ReleaseDC, hWnd, hDC
      mov edi, $32($invoke(TouchPix, 12))
      mov dSide, edi
      invoke GetWindowTextLength, hWnd
      .if eax != 0 && dData == FALSE
        mov dSide, $32($invoke(TouchPix, TOUCH_FIELD))
      .endif
      mov xbx, lParam                                   ;-> RECT or -> NCCALCSIZE_PARAMS
      add [xbx].RECT.left, edi
      mov eax, dSide
      sub [xbx].RECT.right, eax
      mov eax, [xbx].RECT.bottom
      sub eax, [xbx].RECT.top
      sub eax, Metrics.tmHeight
      sar eax, 1
      .if SDWORD ptr eax > 0
        add [xbx].RECT.top, eax
        mov eax, [xbx].RECT.top
        add eax, Metrics.tmHeight
        mov [xbx].RECT.bottom, eax
      .endif
      xor eax, eax
      ret

    .elseif uMsg == WM_NCPAINT
      mov hDC, $invoke(GetWindowDC, hWnd)
      invoke GetWindowRect, hWnd, addr Rct
      invoke GetClientRect, hWnd, addr Inner
      invoke MapWindowPoints, hWnd, HWND_DESKTOP, addr Inner, 2
      mov ebx, Rct.left
      neg ebx
      mov edi, Rct.top
      neg edi
      invoke OffsetRect, addr Inner, ebx, edi
      invoke OffsetRect, addr Rct, ebx, edi
      invoke ExcludeClipRect, hDC, Inner.left, Inner.top, Inner.right, Inner.bottom
      mov ebx, TC_LINE
      mov edi, 1
      invoke GetFocus
      .if xax == hWnd
        mov ebx, TC_FOCUS
        mov edi, $32($invoke(TouchPix, 2))
      .endif
      invoke TouchFill, hDC, addr Rct, TC_FIELD, ebx, edi
      invoke GetWindowTextLength, hWnd
      .if eax != 0 && dData == FALSE
        mov dSize, $32($invoke(TouchPix, 20))
        mov ebx, $32($invoke(TouchPix, TOUCH_FIELD))
        add ebx, dSize
        shr ebx, 1
        mov eax, Rct.right
        sub eax, ebx
        mov ebx, eax
        mov edi, Rct.bottom
        sub edi, dSize
        sar edi, 1
        invoke TouchShape, hDC, ebx, edi, dSize, SH_CLEAR, TC_SHAPE
      .endif
      invoke ReleaseDC, hWnd, hDC
      xor eax, eax
      ret

    .elseif uMsg == WM_NCHITTEST
      invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
      .if eax != HTCLIENT
        mov eax, HTBORDER
      .endif
      ret

    .elseif uMsg == WM_NCLBUTTONDOWN || uMsg == WM_NCLBUTTONDBLCLK
      invoke GetWindowRect, hWnd, addr Rct
      mov edi, Rct.right
      invoke TouchPix, TOUCH_FIELD
      sub edi, eax
      mov eax, DWORD ptr lParam
      movsx ebx, ax
      .if SDWORD ptr ebx >= edi
        invoke GetWindowTextLength, hWnd
        .if eax != 0 && dData == FALSE
          invoke SetWindowText, hWnd, $OfsCStr("")
        .endif
      .endif
      invoke SetFocus, hWnd
      xor eax, eax
      ret

    .elseif uMsg == WM_SETFOCUS || uMsg == WM_KILLFOCUS
      invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
      mov xbx, xax
      invoke RedrawWindow, hWnd, NULL, 0, RDW_FRAME or RDW_INVALIDATE
      mov xax, xbx
      ret
    .endif
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
NameProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NameFrame
; Purpose:    Show or hide the button of the name field after a change of the text.
; Arguments:  Arg1: Edit control HANDLE.
; Return:     Nothing.

NameFrame proc uses xbx hEdit:HWND
  .if dTouchDpi != 0
    invoke GetWindowTextLength, hEdit
    xor ebx, ebx
    .if eax != 0
      inc ebx
    .endif
    .if ebx != dNameFull
      mov dNameFull, ebx
      invoke SetWindowPos, hEdit, 0, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                           SWP_NOACTIVATE or SWP_FRAMECHANGED
      invoke RedrawWindow, hEdit, NULL, 0, RDW_FRAME or RDW_INVALIDATE or RDW_ERASE
    .endif
  .endif
  ret
NameFrame endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SliderKnob
; Purpose:    Return the place of the handle in touch mode.
; Arguments:  Arg1: Slider HANDLE.
;             Arg2: -> DWORD that receives the way of the handle in pixels.
; Return:     eax = Left side of the handle, top of a vertical slider. ecx = range of the values.

SliderKnob proc uses xbx xdi xsi hSlider:HWND, pWay:POINTER
  local Rct:RECT

  invoke GetClientRect, hSlider, addr Rct
  mov edi, Rct.right
  .if SDWORD ptr edi < Rct.bottom
    mov edi, Rct.bottom
  .endif
  invoke TouchPix, TOUCH_KNOB
  sub edi, eax
  .if SDWORD ptr edi < 1
    mov edi, 1
  .endif
  mov xax, pWay
  mov DWORD ptr [xax], edi
  mov ebx, $32($invoke(SendMessage, hSlider, TBM_GETPOS, 0, 0))
  mov esi, $32($invoke(SendMessage, hSlider, TBM_GETRANGEMAX, 0, 0))
  invoke SendMessage, hSlider, TBM_GETRANGEMIN, 0, 0
  sub esi, eax
  sub ebx, eax
  invoke MulDiv, ebx, edi, esi
  mov ecx, esi
  ret
SliderKnob endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SliderTell
; Purpose:    Send a message of the slider to its dialog.
; Arguments:  Arg1: Slider HANDLE.
;             Arg2: TB_xxx, position in the high WORD.
; Return:     Nothing.

SliderTell proc uses xbx xdi hSlider:HWND, dCode:DWORD
  mov xbx, $invoke(GetParent, hSlider)
  mov edi, WM_HSCROLL
  invoke GetWindowLong, hSlider, GWL_STYLE
  .if eax & TBS_VERT
    mov edi, WM_VSCROLL
  .endif
  invoke SendMessage, xbx, edi, dCode, hSlider
  ret
SliderTell endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SliderDrag
; Purpose:    Move the handle to the finger or the mouse and tell it to the dialog.
; Arguments:  Arg1: Slider HANDLE.
;             Arg2: Position in the slider, in its direction.
;             Arg3: TRUE = begin. On the handle: it does not jump to the finger.
; Return:     Nothing.

SliderDrag proc uses xbx xdi hSlider:HWND, sdPos:SDWORD, dBegin:DWORD
  local dWay:DWORD, dKnob:DWORD, dRange:DWORD

  mov dKnob, $32($invoke(TouchPix, TOUCH_KNOB))
  mov ebx, $32($invoke(SliderKnob, hSlider, addr dWay))
  mov dRange, ecx
  mov ecx, dKnob
  shr ecx, 1
  .if dBegin != FALSE
    mov eax, sdPos
    sub eax, ebx
    mov edx, eax
    sub eax, ecx
    .if SDWORD ptr edx < 0 || SDWORD ptr edx > dKnob
      xor eax, eax
    .endif
    mov sdTouchGrab, eax
  .endif
  mov edi, sdPos
  sub edi, sdTouchGrab
  sub edi, ecx
  .if SDWORD ptr edi < 0
    xor edi, edi
  .elseif SDWORD ptr edi > dWay
    mov edi, dWay
  .endif
  mov ebx, $32($invoke(MulDiv, edi, dRange, dWay))
  invoke SendMessage, hSlider, TBM_GETRANGEMIN, 0, 0
  add ebx, eax
  invoke SendMessage, hSlider, TBM_GETPOS, 0, 0
  .if eax != ebx
    if TARGET_BITNESS eq 64
      movsxd rbx, ebx
    endif
    invoke SendMessage, hSlider, TBM_SETPOS, TRUE, xbx
    shl ebx, 16
    or ebx, TB_THUMBTRACK
    invoke SliderTell, hSlider, ebx
  .endif
  ret
SliderDrag endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SliderProc
; Purpose:    Subclass procedure of the volume slider and those of the dialogs: large handle in touch
;             mode. The middle of a vertical slider has a mark.
; Arguments:  See SUBCLASSPROC.
; Return:     xax = Depends on the message.

SliderProc proc uses xbx xdi hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  local PS:PAINTSTRUCT, Rct:RECT, Pnt:POINT, hMemDC:HDC, hBmp:HBITMAP, hOldBmp:HANDLE, hOldPen:HANDLE
  local hOldBrush:HANDLE, dClr:DWORD, dWay:DWORD, dKnob:DWORD, dThick:DWORD, dVert:DWORD, Mark:RECT

  mov dVert, $32($invoke(GetWindowLong, hWnd, GWL_STYLE))
  and dVert, TBS_VERT
  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset SliderProc, uID
  .elseif dTouchDpi != 0
    .if uMsg == TP_QUERYSTATUS
      mov eax, TP_NO_GESTURES
      ret

    .elseif uMsg == WM_LBUTTONDOWN || uMsg == WM_LBUTTONDBLCLK
      invoke SetFocus, hWnd
      invoke SetCapture, hWnd
      mov eax, DWORD ptr lParam
      .if dVert != 0
        shr eax, 16
      .endif
      movsx ebx, ax
      invoke SliderDrag, hWnd, ebx, TRUE
      xor eax, eax
      ret
    .elseif uMsg == WM_MOUSEMOVE
      invoke GetCapture
      .if xax == hWnd
        mov eax, DWORD ptr lParam
        .if dVert != 0
          shr eax, 16
        .endif
        movsx ebx, ax
        invoke SliderDrag, hWnd, ebx, FALSE
      .endif
      xor eax, eax
      ret
    .elseif uMsg == WM_LBUTTONUP
      invoke GetCapture
      .if xax == hWnd
        invoke ReleaseCapture
        invoke SliderTell, hWnd, TB_ENDTRACK
      .endif
      xor eax, eax
      ret

    .elseif uMsg == TP_POINTERDOWN || uMsg == TP_POINTERUPDATE || uMsg == TP_POINTERUP || uMsg == TP_POINTERLOST
      mov xax, wParam
      movzx edi, ax                                     ;Number of the finger
      .if uMsg == TP_POINTERDOWN && hTouchHeld == 0
        m2m hTouchHeld, hWnd, xax
        mov dTouchFinger, edi
        invoke SetFocus, hWnd
      .endif
      mov xax, hTouchHeld
      .if xax == hWnd && edi == dTouchFinger
        .if uMsg != TP_POINTERLOST
          mov eax, DWORD ptr lParam
          movsx ecx, ax
          sar eax, 16
          mov Pnt.x, ecx
          mov Pnt.y, eax
          invoke ScreenToClient, hWnd, addr Pnt
          xor ebx, ebx
          .if uMsg == TP_POINTERDOWN
            inc ebx
          .endif
          mov eax, Pnt.x
          .if dVert != 0
            mov eax, Pnt.y
          .endif
          mov edi, eax
          invoke SliderDrag, hWnd, edi, ebx
        .endif
        .if uMsg == TP_POINTERUP || uMsg == TP_POINTERLOST
          mov hTouchHeld, 0
          invoke SliderTell, hWnd, TB_ENDTRACK
        .endif
      .endif
      xor eax, eax
      ret

    .elseif uMsg == TBM_SETPOS || uMsg == WM_SETFOCUS || uMsg == WM_KILLFOCUS || uMsg == WM_KEYDOWN || \
            uMsg == WM_MOUSEWHEEL || uMsg == WM_ENABLE || uMsg == WM_UPDATEUISTATE
      invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
      mov xbx, xax
      invoke InvalidateRect, hWnd, NULL, FALSE
      mov xax, xbx
      ret
    .elseif uMsg == WM_ERASEBKGND
      mov eax, TRUE
      ret

    .elseif uMsg == WM_PAINT
      invoke BeginPaint, hWnd, addr PS
      invoke GetClientRect, hWnd, addr Rct
      mov hMemDC, $invoke(CreateCompatibleDC, PS.hdc)
      mov hBmp, $invoke(CreateCompatibleBitmap, PS.hdc, Rct.right, Rct.bottom)
      mov hOldBmp, $invoke(SelectObject, hMemDC, hBmp)
      invoke GetSysColorBrush, COLOR_BTNFACE
      invoke FillRect, hMemDC, addr Rct, xax
      mov dKnob, $32($invoke(TouchPix, TOUCH_KNOB))
      mov dThick, $32($invoke(TouchPix, 8))
      mov dClr, $32($invoke(TouchColor, TC_TRACK))
      invoke SetDCBrushColor, hMemDC, dClr
      mov hOldBrush, $invoke(SelectObject, hMemDC, $invoke(GetStockObject, DC_BRUSH))
      mov hOldPen, $invoke(SelectObject, hMemDC, $invoke(GetStockObject, NULL_PEN))
      mov eax, Rct.bottom
      .if dVert != 0
        mov ebx, eax
        shr ebx, 1
        mov Mark.top, ebx                               ;0 dB
        inc ebx
        mov Mark.bottom, ebx
        mov Mark.left, $32($invoke(TouchPix, 10))
        mov ecx, Rct.right
        sub ecx, eax
        mov Mark.right, ecx
        invoke TouchFill, hMemDC, addr Mark, TC_SHAPE, 0, 0
        invoke SetDCBrushColor, hMemDC, dClr
        mov eax, Rct.right
      .endif
      sub eax, dThick
      sar eax, 1
      mov ebx, eax
      mov edi, ebx
      add edi, dThick
      inc edi                                           ;Without a pen it is one pixel smaller
      inc Rct.right
      inc Rct.bottom
      .if dVert != 0
        invoke RoundRect, hMemDC, ebx, 0, edi, Rct.bottom, dThick, dThick
      .else
        invoke RoundRect, hMemDC, 0, ebx, Rct.right, edi, dThick, dThick
      .endif
      dec Rct.right
      dec Rct.bottom
      invoke SelectObject, hMemDC, hOldPen
      invoke SelectObject, hMemDC, hOldBrush
      mov ebx, $32($invoke(SliderKnob, hWnd, addr dWay))
      mov edi, Rct.bottom
      .if dVert != 0
        mov edi, Rct.right
      .endif
      sub edi, dKnob
      sar edi, 1
      .if dVert != 0
        xchg ebx, edi
      .endif
      mov dThick, TC_FOCUS
      invoke IsWindowEnabled, hWnd
      .if eax == FALSE
        mov dThick, TC_TRACK
      .endif
      invoke TouchShape, hMemDC, ebx, edi, dKnob, SH_KNOB, dThick
      invoke GetFocus
      .if xax == hWnd
        invoke SendMessage, hWnd, WM_QUERYUISTATE, 0, 0
        .if !(eax & UISF_HIDEFOCUS)
          invoke SetTextColor, hMemDC, 0
          invoke SetBkColor, hMemDC, $RGB(255,255,255)
          invoke DrawFocusRect, hMemDC, addr Rct
        .endif
      .endif
      invoke BitBlt, PS.hdc, 0, 0, Rct.right, Rct.bottom, hMemDC, 0, 0, SRCCOPY
      invoke SelectObject, hMemDC, hOldBmp
      invoke DeleteObject, hBmp
      invoke DeleteDC, hMemDC
      invoke EndPaint, hWnd, addr PS
      xor eax, eax
      ret
    .endif
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
SliderProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHold
; Purpose:    A finger on the button minus or plus. Called by VolumeProc for WM_POINTERxxx.
; Arguments:  Arg1: Button HANDLE.
;             Arg2: Message.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     eax = TRUE: the button was pressed now, change the volume and start the timer.

TouchHold proc uses xbx xdi hButton:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT, Pnt:POINT, dStart:DWORD

  m2z dStart
  mov xax, wParam
  movzx edi, ax
  .if uMsg == TP_POINTERDOWN && hTouchHeld == 0
    m2m hTouchHeld, hButton, xax
    mov dTouchFinger, edi
    invoke SetFocus, hButton
    mov dTouchOver, FALSE
    mov dStart, TRUE
  .endif
  mov xax, hTouchHeld
  .if xax == hButton && edi == dTouchFinger
    xor ebx, ebx                                        ;ebx = TRUE: over the button
    .if uMsg == TP_POINTERDOWN || uMsg == TP_POINTERUPDATE
      mov eax, DWORD ptr lParam
      movsx ecx, ax
      sar eax, 16
      mov Pnt.x, ecx
      mov Pnt.y, eax
      invoke GetWindowRect, hButton, addr Rct
      invoke PtInRect, addr Rct, Pnt
      .if eax != FALSE
        inc ebx
      .endif
    .else
      mov hTouchHeld, 0
      invoke KillTimer, hButton, VOL_TIMER_WAIT
      invoke KillTimer, hButton, VOL_TIMER_REPEAT
    .endif
    .if ebx != dTouchOver
      mov dTouchOver, ebx
      invoke SendMessage, hButton, BM_SETSTATE, xbx, 0
    .endif
  .endif
  mov eax, dStart
  ret
TouchHold endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PlayDraw
; Purpose:    Draw the Play button in touch mode: symbol and text.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> NMCUSTOMDRAW.
; Return:     eax = TRUE if drawn, the result is in DWLP_MSGRESULT.

PlayDraw proc uses xbx xdi hDlg:HWND, pNotify:POINTER
  local Rct:RECT, Calc:RECT, hOldFont:HANDLE, dClr:DWORD, dBack:DWORD, dSize:DWORD, dGap:DWORD, dKind:DWORD
  local dTop:DWORD, dRoom:DWORD, dFormat:DWORD, cText[64]:CHR

  mov xbx, pNotify
  .if [xbx].NMCUSTOMDRAW.dwDrawStage != CDDS_PREPAINT
    xor eax, eax
    ret
  .endif
  invoke GetClientRect, [xbx].NMHDR.hwndFrom, addr Rct
  mov dBack, TC_BACK
  .if [xbx].NMCUSTOMDRAW.uItemState & CDIS_SELECTED
    mov dBack, TC_DOWN
  .endif
  mov edi, $32($invoke(TouchPix, 2))
  invoke TouchFill, [xbx].NMCUSTOMDRAW.hdc, addr Rct, dBack, TC_FOCUS, edi

  invoke GetWindowText, [xbx].NMHDR.hwndFrom, addr cText, lengthof(cText)
  mov dKind, SH_PLAY
  invoke AppTrStr, $OfsCStr("&Stop")
  invoke StrComp, addr cText, xax
  .if eax == 0
    mov dKind, SH_STOP
  .endif
  mov dSize, $32($invoke(TouchPix, 18))
  mov dGap, $32($invoke(TouchPix, 8))
  mov edi, $32($invoke(TouchPix, 6))
  mov eax, Rct.right
  sub eax, edi
  sub eax, edi
  sub eax, dSize
  sub eax, dGap
  mov dRoom, eax

  mov dFormat, DT_SINGLELINE or DT_VCENTER
  invoke SendMessage, [xbx].NMHDR.hwndFrom, WM_QUERYUISTATE, 0, 0
  .if eax & UISF_HIDEACCEL
    or dFormat, DT_HIDEPREFIX
  .endif
  mov hOldFont, $invoke(SelectObject, [xbx].NMCUSTOMDRAW.hdc, hTouchFonts[TF_18B*sizeof(HFONT)])
  invoke SetRectEmpty, addr Calc
  invoke DrawText, [xbx].NMCUSTOMDRAW.hdc, addr cText, -1, addr Calc, DT_SINGLELINE or DT_CALCRECT
  mov eax, Calc.right
  .if SDWORD ptr eax > dRoom                            ;Long words
    invoke SelectObject, [xbx].NMCUSTOMDRAW.hdc, hTouchFonts[TF_15*sizeof(HFONT)]
    invoke SetRectEmpty, addr Calc
    invoke DrawText, [xbx].NMCUSTOMDRAW.hdc, addr cText, -1, addr Calc, DT_SINGLELINE or DT_CALCRECT
    mov eax, Calc.right
    .if SDWORD ptr eax > dRoom
      mov eax, dRoom
      or dFormat, DT_END_ELLIPSIS
    .endif
  .endif
  add eax, dSize
  add eax, dGap
  mov edi, Rct.right
  sub edi, eax
  sar edi, 1                                            ;edi = left side of the symbol
  mov eax, Rct.bottom
  sub eax, dSize
  sar eax, 1
  mov dTop, eax
  invoke TouchShape, [xbx].NMCUSTOMDRAW.hdc, edi, dTop, dSize, dKind, TC_TEXT
  add edi, dSize
  add edi, dGap
  mov Rct.left, edi
  invoke TouchPix, 4
  sub Rct.right, eax
  invoke SetBkMode, [xbx].NMCUSTOMDRAW.hdc, TRANSPARENT
  mov dClr, $32($invoke(TouchColor, TC_TEXT))
  invoke SetTextColor, [xbx].NMCUSTOMDRAW.hdc, dClr
  invoke DrawText, [xbx].NMCUSTOMDRAW.hdc, addr cText, -1, addr Rct, dFormat
  invoke SelectObject, [xbx].NMCUSTOMDRAW.hdc, hOldFont

  invoke SendMessage, [xbx].NMHDR.hwndFrom, WM_QUERYUISTATE, 0, 0
  .if ([xbx].NMCUSTOMDRAW.uItemState & CDIS_FOCUS) && !(eax & UISF_HIDEFOCUS)
    invoke GetClientRect, [xbx].NMHDR.hwndFrom, addr Rct
    invoke InflateRect, addr Rct, -4, -4
    invoke SetTextColor, [xbx].NMCUSTOMDRAW.hdc, 0
    invoke SetBkColor, [xbx].NMCUSTOMDRAW.hdc, $RGB(255,255,255)
    invoke DrawFocusRect, [xbx].NMCUSTOMDRAW.hdc, addr Rct
  .endif
  invoke SetWindowLongPtr, hDlg, DWLP_MSGRESULT, CDRF_SKIPDEFAULT
  mov eax, TRUE
  ret
PlayDraw endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchPlaying
; Purpose:    Return if a row is the station that plays.
; Arguments:  Arg1: LV_xxx.
;             Arg2: Row.
; Return:     eax = TRUE or FALSE.

Method Application.TouchPlaying, uses xsi, dKind:DWORD, dRow:DWORD
  SetObject xsi
  .if [xsi].Player.dState == RPS_STOPPED && [xsi].Finder.dActive == FALSE
    xor eax, eax
  .elseif dKind == LV_STATIONS
    OCall xsi.RowStation, dRow
    .if eax != -1 && eax == [xsi].sdLast && [xsi].dPreview == FALSE
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .elseif dKind == LV_RESULTS && [xsi].pPreview != NULL
    invoke ResultItem, [xsi].hResults, dRow
    .if xax != NULL && xax == [xsi].pPreview
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchMark
; Purpose:    Draw the lists again if another station plays. Called after each message.
; Arguments:  None.
; Return:     Nothing.

Method Application.TouchMark, uses xsi
  SetObject xsi
  .if [xsi].dTouch != FALSE
    mov eax, -2                                         ;Nothing plays
    xor ecx, ecx
    .if [xsi].Player.dState != RPS_STOPPED || [xsi].Finder.dActive != FALSE
      mov eax, [xsi].sdLast
      .if [xsi].dPreview != FALSE
        mov eax, -3
        mov xcx, [xsi].pPreview
      .endif
    .endif
    .if eax != [xsi].sdMark || xcx != [xsi].pMark
      mov [xsi].sdMark, eax
      mov [xsi].pMark, xcx
      invoke InvalidateRect, [xsi].hList, NULL, FALSE
      invoke InvalidateRect, [xsi].hResults, NULL, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchFormat
; Purpose:    Draw the format of a new station at the left side of the last column.
; Arguments:  Arg1: -> NMCUSTOMDRAW.
;             Arg2: Row.
;             Arg3: -> RECT of the column.
; Return:     Nothing.

Method Application.TouchFormat, uses xbx xsi, pDraw:POINTER, dRow:DWORD, pRect:PRECT
  local Rct:RECT, Item:LVITEM, dClr:DWORD, cText[64]:CHR

  SetObject xsi
  mov xbx, pDraw
  mov xcx, pRect
  s2s Rct, RECT ptr [xcx], xax, xdx, xcx, xmm0, xmm1
  add Rct.left, 6
  invoke TouchPix, TOUCH_COL
  sub Rct.right, eax
  m2z cText[0]
  mov Item.iSubItem, 3
  mov Item.cchTextMax, lengthof(cText)
  lea xax, cText
  mov Item.pszText, xax
  invoke SendMessage, [xsi].hResults, LVM_GETITEMTEXT, dRow, addr Item
  invoke SelectObject, [xbx].NMCUSTOMDRAW.hdc, hTouchFonts[TF_16*sizeof(HFONT)]
  invoke SetBkMode, [xbx].NMCUSTOMDRAW.hdc, TRANSPARENT
  mov dClr, $32($invoke(GetSysColor, COLOR_WINDOWTEXT))
  invoke SetTextColor, [xbx].NMCUSTOMDRAW.hdc, dClr
  invoke DrawText, [xbx].NMCUSTOMDRAW.hdc, addr cText, -1, addr Rct, \
                   DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchList
; Purpose:    Answer NM_CUSTOMDRAW of a list in touch mode.
; Arguments:  Arg1: -> NMLVCUSTOMDRAW.
;             Arg2: LV_xxx.
; Return:     eax = TRUE, the result is in DWLP_MSGRESULT.

Method Application.TouchList, uses xbx xdi xsi, pNotify:POINTER, dKind:DWORD
  local Rct:RECT, dRow:DWORD, dSize:DWORD, dPlays:DWORD, dClr:DWORD, sdX:SDWORD, sdY:SDWORD

  SetObject xsi
  mov xbx, pNotify
  mov xax, [xbx].NMCUSTOMDRAW.dwItemSpec
  mov dRow, eax
  mov edi, CDRF_DODEFAULT
  mov eax, [xbx].NMCUSTOMDRAW.dwDrawStage
  .if eax == CDDS_PREPAINT
    mov edi, CDRF_NOTIFYITEMDRAW
  .elseif eax == CDDS_ITEMPREPAINT
    mov edi, CDRF_NOTIFYSUBITEMDRAW or CDRF_NOTIFYPOSTPAINT
  .elseif eax == CDDS_ITEMPOSTPAINT
    mov Rct.left, LVIR_BOUNDS
    invoke SendMessage, [xbx].NMHDR.hwndFrom, LVM_GETITEMRECT, dRow, addr Rct
    .if eax != FALSE
      mov eax, Rct.bottom
      dec eax
      mov Rct.top, eax
      invoke TouchFill, [xbx].NMCUSTOMDRAW.hdc, addr Rct, TC_ROW, TC_ROW, 0
    .endif
  .elseif eax == CDDS_ITEMPREPAINT or CDDS_SUBITEM
    mov dPlays, $32($OCall(xsi.TouchPlaying, dKind, dRow))
    .if [xbx].NMLVCUSTOMDRAW.iSubItem == 3
      mov edi, CDRF_SKIPDEFAULT
      mov Rct.left, LVIR_BOUNDS
      mov Rct.top, 3
      invoke SendMessage, [xbx].NMHDR.hwndFrom, LVM_GETSUBITEMRECT, dRow, addr Rct
      .if eax != FALSE
        .if dKind == LV_RESULTS                         ;Format, then the button
          OCall xsi.TouchFormat, xbx, dRow, addr Rct
          invoke TouchPix, TOUCH_COL
          mov ecx, Rct.right
          sub ecx, eax
          mov Rct.left, ecx
        .endif
        mov dSize, $32($invoke(TouchPix, 24))
        mov eax, Rct.left
        add eax, Rct.right
        sub eax, dSize
        sar eax, 1
        mov sdX, eax
        mov eax, Rct.top
        add eax, Rct.bottom
        sub eax, dSize
        sar eax, 1
        mov sdY, eax
        .if dPlays != FALSE
          invoke TouchShape, [xbx].NMCUSTOMDRAW.hdc, sdX, sdY, dSize, SH_STOP, TC_PLAYING
        .else
          invoke TouchShape, [xbx].NMCUSTOMDRAW.hdc, sdX, sdY, dSize, SH_PLAY, TC_SHAPE
        .endif
      .endif
    .else
      mov ecx, TF_16
      .if [xbx].NMLVCUSTOMDRAW.iSubItem == 0
        mov ecx, TF_17
        .if dPlays != FALSE
          mov ecx, TF_17B
        .endif
      .endif
      lea xax, hTouchFonts
      mov xax, [xax + sizeof(HFONT)*xcx]
      invoke SelectObject, [xbx].NMCUSTOMDRAW.hdc, xax
      mov edi, CDRF_NEWFONT
    .endif
  .endif
  invoke SetWindowLongPtr, [xsi].hWnd, DWLP_MSGRESULT, xdi
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchNotify
; Purpose:    Handle a notification in touch mode before OnNotify does it.
; Arguments:  Arg1: -> NMHDR.
; Return:     eax = TRUE if handled.

Method Application.TouchNotify, uses xbx xsi, pNotify:POINTER
  local dKind:DWORD, Rct:RECT

  SetObject xsi
  mov xbx, pNotify
  .if [xbx].NMHDR.idFrom == IDC_BTN_PLAY && [xbx].NMHDR.code == NM_CUSTOMDRAW
    invoke PlayDraw, [xsi].hWnd, xbx
    ExitMethod
  .endif
  .if [xbx].NMHDR.idFrom == IDC_STATIONS
    mov dKind, LV_STATIONS
  .elseif [xbx].NMHDR.idFrom == IDC_RESULTS
    mov dKind, LV_RESULTS
  .elseif [xbx].NMHDR.idFrom == IDC_FOUND
    mov dKind, LV_FOUND
  .else
    xor eax, eax
    ExitMethod
  .endif
  .if [xbx].NMHDR.code == NM_CUSTOMDRAW
    .if dKind == LV_FOUND
      xor eax, eax
      ExitMethod
    .endif
    OCall xsi.TouchList, xbx, dKind
    ExitMethod
  .endif
  .if dKind != LV_FOUND && ([xbx].NMHDR.code == NM_CLICK || [xbx].NMHDR.code == NM_DBLCLK) && \
      [xbx].NMITEMACTIVATE.iItem != -1 && [xbx].NMITEMACTIVATE.iSubItem == 3
    mov Rct.left, LVIR_BOUNDS
    mov Rct.top, 3
    invoke SendMessage, [xbx].NMHDR.hwndFrom, LVM_GETSUBITEMRECT, [xbx].NMITEMACTIVATE.iItem, addr Rct
    invoke TouchPix, TOUCH_COL
    mov ecx, Rct.right
    sub ecx, eax
    .if SDWORD ptr ecx > [xbx].NMITEMACTIVATE.ptAction.x
      xor eax, eax                                      ;On the format
      ExitMethod
    .endif
    .if [xbx].NMHDR.code == NM_CLICK                    ;The second tap of two fast ones does nothing
      OCall xsi.TouchPlaying, dKind, [xbx].NMITEMACTIVATE.iItem
      .if eax != FALSE
        OCall xsi.PlayStop, $OfsCStr("Stopped")
      .elseif dKind == LV_RESULTS
        OCall xsi.MorePlay
      .else
        OCall xsi.PlaySelected
      .endif
    .endif
    mov eax, TRUE
    ExitMethod
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchFonts
; Purpose:    Create the fonts for dTouchDpi and give them to the controls. Called by Layout.
; Arguments:  None.
; Return:     Nothing.

Method Application.TouchFonts, uses xbx xdi xsi
  local hOld[TF_COUNT]:HFONT, dHeight:DWORD, dWeight:DWORD, dRow:DWORD, hHeader:HWND, hFont16:HFONT

  SetObject xsi
  xor ebx, ebx
  .while ebx < TF_COUNT
    lea xcx, hTouchFonts
    mov xax, [xcx + sizeof(HFONT)*xbx]
    mov hOld[sizeof(HFONT)*xbx], xax
    lea xcx, TouchHeights
    mov eax, [xcx + sizeof(DWORD)*xbx]
    neg eax
    mov dHeight, eax
    mov dHeight, $32($invoke(TouchPix, dHeight))
    mov dWeight, FW_NORMAL
    .if ebx >= TF_17B
      mov dWeight, FW_SEMIBOLD
    .endif
    invoke CreateFont, dHeight, 0, 0, 0, dWeight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                       DEFAULT_PITCH or FF_SWISS, $OfsCStr("Segoe UI")
    lea xcx, hTouchFonts
    mov [xcx + sizeof(HFONT)*xbx], xax
    inc ebx
  .endw

  mov dRow, $32($invoke(TouchPix, TOUCH_ROW))
  m2m hFont16, hTouchFonts[TF_16*sizeof(HFONT)], xax
  lea xdi, [xsi].Bases
  xor ebx, ebx
  .while ebx < [xsi].dBases
    invoke TouchFind, [xdi].CTL_BASE.dID
    .if xax != NULL
      mov ecx, [xax].TOUCH_CTL.dFont
      lea xax, hTouchFonts
      mov xax, [xax + sizeof(HFONT)*xcx]
      invoke SendMessage, [xdi].CTL_BASE.hCtl, WM_SETFONT, xax, FALSE
    .endif
    mov eax, [xdi].CTL_BASE.dID
    .if eax == IDC_STATIONS || eax == IDC_RESULTS || eax == IDC_FOUND
      invoke TouchRows, [xdi].CTL_BASE.hCtl, dRow
      mov hHeader, $invoke(SendMessage, [xdi].CTL_BASE.hCtl, LVM_GETHEADER, 0, 0)
      invoke SendMessage, hHeader, WM_SETFONT, hFont16, FALSE
    .elseif eax == IDC_COUNTRY || eax == IDC_STYLE
      mov dHeight, $32($invoke(TouchPix, TOUCH_FIELD))
      invoke SendMessage, [xdi].CTL_BASE.hCtl, CB_SETITEMHEIGHT, 0, dHeight
      mov dHeight, $32($invoke(TouchPix, 176 + BAR_WIDTH))  ;As much space for the names as in the field
      invoke SendMessage, [xdi].CTL_BASE.hCtl, CB_SETDROPPEDWIDTH, dHeight, 0
    .endif
    add xdi, sizeof(CTL_BASE)
    inc ebx
  .endw
  invoke GetCurrentThreadId
  invoke EnumThreadWindows, eax, offset DlgLayoutProc, 0  ;Open dialogs
  invoke TouchFontsDrop, addr hOld
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchApply
; Purpose:    Replace positions, limits, columns and comboboxes for the present mode. Layout must follow.
; Arguments:  None.
; Return:     Nothing.

Method Application.TouchApply, uses xbx xdi xsi
  local dIndex:DWORD, hFont:HFONT

  SetObject xsi
  m2z dTouchDpi
  .if [xsi].dTouch != FALSE
    m2m dTouchDpi, [xsi].dBaseDpi, eax                  ;Layout sets the right one
    invoke BarInit, [xsi].hWnd
  .endif
  .if [xsi].dMouseCy == 0                               ;The values of the dialog template
    m2m [xsi].dMouseCx, [xsi].dBaseCx, eax
    m2m [xsi].dMouseCy, [xsi].dBaseCy, eax
    m2m [xsi].dMouseHead, [xsi].dHeadCy, eax
    m2m [xsi].dMouseBelow, [xsi].dBelowList, eax
    m2m [xsi].dMouseRow, [xsi].dRowPlay, eax
    m2m [xsi].dMouseList, [xsi].dMaxList, eax
    m2m [xsi].dMouseGap, [xsi].dMaxGap, eax
    m2m [xsi].dMouseCut, [xsi].dMaxHead, eax
    m2m [xsi].dMouseList2, [xsi].dMaxList2, eax
    invoke MemClone, addr [xsi].MouseBases, addr [xsi].Bases, sizeof(CTL_BASE)*MAX_CTLS
  .endif

  mov hFont, $invoke(MouseFont, [xsi].hWnd)
  m2z dIndex
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dBases
    imul eax, eax, sizeof(CTL_BASE)
    lea xdi, [xsi + xax].Bases
    lea xbx, [xsi + xax].MouseBases
    assume xdi:ptr CTL_BASE
    .if [xdi].dID == IDC_COUNTRY || [xdi].dID == IDC_STYLE
      mov [xdi].hCtl, $invoke(ComboAgain, [xdi].hCtl, [xsi].dTouch)
    .endif
    .if [xsi].dTouch == FALSE
      s2s [xdi].Rct, [xbx].CTL_BASE.Rct, xax, xcx, xdx, xmm0, xmm1
      m2m [xdi].dField, [xbx].CTL_BASE.dField, eax
      invoke SendMessage, [xdi].hCtl, WM_SETFONT, hFont, FALSE
      .if [xdi].dID == IDC_STATIONS || [xdi].dID == IDC_RESULTS || [xdi].dID == IDC_FOUND
        invoke TouchRows, [xdi].hCtl, 0
        invoke SendMessage, [xdi].hCtl, WM_SETFONT, hFont, FALSE  ;Now it measures its rows
      .endif
    .else
      invoke TouchFind, [xdi].dID
      .if xax != NULL
        mov xbx, xax
        mov [xdi].Rct.left, $32($invoke(MulDiv, [xbx].TOUCH_CTL.Rct.left, [xsi].dBaseDpi, 96))
        mov [xdi].Rct.top, $32($invoke(MulDiv, [xbx].TOUCH_CTL.Rct.top, [xsi].dBaseDpi, 96))
        mov [xdi].Rct.right, $32($invoke(MulDiv, [xbx].TOUCH_CTL.Rct.right, [xsi].dBaseDpi, 96))
        mov [xdi].Rct.bottom, $32($invoke(MulDiv, [xbx].TOUCH_CTL.Rct.bottom, [xsi].dBaseDpi, 96))
      .endif
      .if [xdi].dField != 0
        mov [xdi].dField, $32($invoke(MulDiv, TOUCH_FIELD, [xsi].dBaseDpi, 96))
      .endif
    .endif
    .if [xdi].dID == IDC_STATIONS || [xdi].dID == IDC_RESULTS || [xdi].dID == IDC_FOUND  ;Other scroll bar
      invoke SetWindowPos, [xdi].hCtl, 0, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                           SWP_NOACTIVATE or SWP_FRAMECHANGED or SWP_NOREDRAW
    .endif
    .if [xdi].dID == IDC_VOLUME || [xdi].dID == IDC_BTN_VOL_DOWN || [xdi].dID == IDC_BTN_VOL_UP
      invoke TouchFeedback, [xdi].hCtl, [xsi].dTouch
    .endif
    assume xdi:NOTHING
    inc dIndex
  .endw
  .if [xsi].dTouch == FALSE
    invoke TouchFontsDrop, offset hTouchFonts
    m2m [xsi].dBaseCx, [xsi].dMouseCx, eax
    m2m [xsi].dBaseCy, [xsi].dMouseCy, eax
    m2m [xsi].dHeadCy, [xsi].dMouseHead, eax
    m2m [xsi].dBelowList, [xsi].dMouseBelow, eax
    m2m [xsi].dRowPlay, [xsi].dMouseRow, eax
    m2m [xsi].dMaxList, [xsi].dMouseList, eax
    m2m [xsi].dMaxGap, [xsi].dMouseGap, eax
    m2m [xsi].dMaxHead, [xsi].dMouseCut, eax
    m2m [xsi].dMaxList2, [xsi].dMouseList2, eax
  .else
    mov [xsi].dBaseCx, $32($invoke(MulDiv, TOUCH_CX, [xsi].dBaseDpi, 96))
    mov [xsi].dBaseCy, $32($invoke(MulDiv, TOUCH_CY, [xsi].dBaseDpi, 96))
    mov [xsi].dHeadCy, $32($invoke(MulDiv, 172, [xsi].dBaseDpi, 96))
    mov [xsi].dBelowList, $32($invoke(MulDiv, TOUCH_BELOW, [xsi].dBaseDpi, 96))
    mov [xsi].dRowPlay, $32($invoke(MulDiv, TOUCH_PLAY, [xsi].dBaseDpi, 96))
    mov [xsi].dMaxList, $32($invoke(MulDiv, TOUCH_CUT_LIST, [xsi].dBaseDpi, 96))
    mov [xsi].dMaxGap, $32($invoke(MulDiv, TOUCH_CUT_GAP, [xsi].dBaseDpi, 96))
    mov [xsi].dMaxHead, $32($invoke(MulDiv, TOUCH_CUT_HEAD, [xsi].dBaseDpi, 96))
    m2z [xsi].dMaxList2                                 ;Smaller controls instead, see FitHeight
    OCall xsi.TouchLabels
  .endif
  m2z [xsi].dCutList
  m2z [xsi].dCutGap
  m2z [xsi].dCutHead
  mov [xsi].sdMark, -4                                  ;Draw the lists
  OCall xsi.LayoutRule
  OCall [xsi].Display::RadioDisplay.DropFonts
  m2z [xsi].Display.dFontDpi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutRule
; Purpose:    Tell the Dynamic Layout who gets the additional space.
; Arguments:  None.
; Return:     Nothing.

Method Application.LayoutRule, uses xbx xdi xsi
  local dIndex:DWORD

  SetObject xsi
  lea xdi, [xsi].Bases
  lea xbx, [xsi].Dynamic.Ctls
  m2z dIndex
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dBases
    mov ecx, [xdi].CTL_BASE.dID
    lea xdx, LayoutRules
    .if [xsi].dTouch != FALSE
      lea xax, TouchRules
      .while [xax].LAYOUT_RULE.dID != 0
        .if ecx == [xax].LAYOUT_RULE.dID
          mov xdx, xax
          .break
        .endif
        add xax, sizeof(LAYOUT_RULE)
      .endw
    .endif
    .while [xdx].LAYOUT_RULE.dID != 0
      .if ecx == [xdx].LAYOUT_RULE.dID
        s2s [xbx].DL_CHILD_INFO.ChangeInfo, [xdx].LAYOUT_RULE.Change, xax, xcx, xdx, xmm0, xmm1
        .break
      .endif
      add xdx, sizeof(LAYOUT_RULE)
    .endw
    add xdi, sizeof(CTL_BASE)
    add xbx, sizeof(DL_CHILD_INFO)
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ListsMode
; Purpose:    Read the column widths of the present mode and set the title of the last column.
; Arguments:  None.
; Return:     Nothing.

Method Application.ListsMode, uses xbx xdi xsi
  local LvCol:LVCOLUMN, dKind:DWORD, cText[64]:CHR

  SetObject xsi
  lea xdi, [xsi].Lists
  m2z dKind
  .while dKind < LIST_COUNT
    lea xdx, ListWidths
    .if [xsi].dTouch != FALSE
      lea xdx, TouchWidths
    .endif
    imul ecx, dKind, LIST_COLS*sizeof(DWORD)
    add xdx, xcx
    xor ebx, ebx
    .while ebx < LIST_COLS
      mov eax, [xdx + sizeof(DWORD)*xbx]
      mov [xdi + sizeof(DWORD)*xbx].LIST_VIEW.dWidths, eax
      inc ebx
    .endw
    mov eax, dKind
    lea xcx, ListKeys
    mov xbx, [xcx + sizeof(POINTER)*xax]
    mov xbx, $invoke(TouchKey, xbx)
    invoke GetPrivateProfileString, offset szSettings, xbx, $OfsCStr(""), addr cText, lengthof(cText), \
                                    addr [xsi].cIniFile
    invoke ColumnsRead, xdi, addr cText
    add xdi, sizeof(LIST_VIEW)
    inc dKind
  .endw
  mov LvCol.pszText, $invoke(ListTitle, LV_STATIONS, 3)
  mov LvCol.mask_, LVCF_TEXT
  invoke SendMessage, [xsi].hList, LVM_SETCOLUMN, 3, addr LvCol
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  ListTitle
; Purpose:    Return a column title in the present language.
; Arguments:  Arg1: LV_xxx.
;             Arg2: Column.
; Return:     xax -> Text.

ListTitle proc dKind:DWORD, dColumn:DWORD
  .if dTouchDpi != 0 && dKind == LV_STATIONS && dColumn == 3
    lea xax, $OfsCStr(" ")                              ;The Play buttons
  .else
    imul eax, dKind, LIST_COLS
    add eax, dColumn
    lea xcx, ListTitles
    mov xcx, [xcx + sizeof(POINTER)*xax]
    invoke AppTrStr, xcx
  .endif
  ret
ListTitle endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchLabels
; Purpose:    Adapt the width of the Play button to the language. The volume slider gets the rest.
; Arguments:  None.
; Return:     Nothing.

Method Application.TouchLabels, uses xbx xdi xsi
  local hDC:HDC, hFont:HFONT, hOldFont:HANDLE, Rct:RECT, dMore:DWORD, pText:PSTRING

  SetObject xsi
  mov hDC, $invoke(GetDC, 0)
  invoke CreateFont, -180, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, \
                     CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH or FF_SWISS, $OfsCStr("Segoe UI")
  mov hFont, xax                                        ;Ten times larger = exact
  mov hOldFont, $invoke(SelectObject, hDC, hFont)
  invoke AppTrStr, $OfsCStr("&Play")
  mov pText, xax
  invoke SetRectEmpty, addr Rct
  invoke DrawText, hDC, pText, -1, addr Rct, DT_SINGLELINE or DT_CALCRECT
  mov ebx, Rct.right
  invoke AppTrStr, $OfsCStr("&Stop")
  mov pText, xax
  invoke SetRectEmpty, addr Rct
  invoke DrawText, hDC, pText, -1, addr Rct, DT_SINGLELINE or DT_CALCRECT
  .if SDWORD ptr ebx < Rct.right
    mov ebx, Rct.right
  .endif
  invoke SelectObject, hDC, hOldFont
  invoke DeleteObject, hFont
  invoke ReleaseDC, 0, hDC
  add ebx, 10*(18 + 8 + 28)                             ;Symbol, gap, borders. See PlayDraw
  sub ebx, 10*132
  .if SDWORD ptr ebx < 0
    xor ebx, ebx
  .endif
  mov dMore, $32($invoke(MulDiv, ebx, [xsi].dBaseDpi, 960))

  lea xdi, [xsi].Bases
  assume xdi:ptr CTL_BASE
  xor ebx, ebx
  .while ebx < [xsi].dBases
    .if [xdi].dID == IDC_BTN_PLAY
      invoke MulDiv, 132, [xsi].dBaseDpi, 96
      add eax, dMore
      mov [xdi].Rct.right, eax
    .elseif [xdi].dID == IDC_BTN_MUTE || [xdi].dID == IDC_BTN_VOL_DOWN || [xdi].dID == IDC_VOLUME
      mov ecx, 162
      .if [xdi].dID == IDC_BTN_VOL_DOWN
        mov ecx, 226
      .elseif [xdi].dID == IDC_VOLUME
        mov ecx, 290
      .endif
      invoke MulDiv, ecx, [xsi].dBaseDpi, 96
      add eax, dMore
      mov [xdi].Rct.left, eax
      .if [xdi].dID == IDC_VOLUME
        invoke MulDiv, 214, [xsi].dBaseDpi, 96
        sub eax, dMore
        mov [xdi].Rct.right, eax
      .endif
    .endif
    add xdi, sizeof(CTL_BASE)
    inc ebx
  .endw
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetTouch
; Purpose:    Switch between the normal and the touch mode. Music, filter, selection and sorting stay.
; Arguments:  Arg1: TRUE = touch mode.
; Return:     Nothing.

Method Application.SetTouch, uses xbx xdi xsi, dOn:DWORD
  local dReady:DWORD, dFocusID:DWORD, dTop:DWORD, dTop2:DWORD

  SetObject xsi
  mov eax, dOn
  .if eax == [xsi].dTouch
    ExitMethod
  .endif
  mov dReady, $32($OCall(xsi.IniReady))
  .if eax != FALSE                                      ;Each mode has its own size and lists
    OCall xsi.SavePos
    OCall xsi.ListsSave
  .endif
  mov dFocusID, 0
  invoke GetFocus
  .if xax != 0
    mov xcx, xax
    invoke GetDlgCtrlID, xcx
    mov dFocusID, eax
  .endif
  OCall xsi.DlgsAway
  mov dTop, $32($invoke(SendMessage, [xsi].hList, LVM_GETTOPINDEX, 0, 0))
  mov dTop2, $32($invoke(SendMessage, [xsi].hResults, LVM_GETTOPINDEX, 0, 0))

  inc [xsi].dSizing                                     ;OnSize must not use the new menu bar yet
  invoke IsZoomed, [xsi].hWnd
  .if eax != FALSE
    invoke ShowWindow, [xsi].hWnd, SW_RESTORE
  .endif
  OCall xsi.PosAway
  m2m [xsi].dTouch, dOn, eax
  mov hTouchHeld, 0
  .if [xsi].dTouch != FALSE
    invoke TouchWiden, [xsi].hWnd
  .endif
  OCall [xsi].Menus::RadioXMenu.SetTouch, [xsi].dTouch
  OCall xsi.TouchApply
  m2m [xsi].SizeFull.x, [xsi].dBaseCx, eax
  m2m [xsi].SizeFull.y, [xsi].dBaseCy, eax
  m2m [xsi].dSizeDpi, [xsi].dBaseDpi, eax
  m2z [xsi].dMaxView
  OCall xsi.ListsMode
  .if dReady != FALSE
    OCall xsi.RestoreSize
  .endif
  m2z [xsi].dDpi                                        ;Layout must set all positions
  mov [xsi].dFitLater, TRUE
  dec [xsi].dSizing
  OCall xsi.Layout
  .if [xsi].dTouch == FALSE
    OCall xsi.LayoutAgain                               ;The language may have changed
  .endif
  OCall xsi.PosBack
  .if dReady != FALSE
    OCall xsi.WriteSetting, $OfsCStr("TouchMode"), [xsi].dTouch
  .endif
  .if [xsi].dMaxView != FALSE && [xsi].dCompact == FALSE
    invoke ShowWindow, [xsi].hWnd, SW_SHOWMAXIMIZED
  .endif
  invoke ViewTop, [xsi].hList, dTop
  invoke ViewTop, [xsi].hResults, dTop2

  OCall xsi.DlgsBack
  .if [xsi].dCompact != FALSE
    OCall xsi.FocusView
  .elseif dFocusID != 0
    invoke GetDlgItem, [xsi].hWnd, dFocusID
    .if xax != 0
      invoke SetFocus, xax
    .endif
  .endif
  OCall xsi.LangCue
  OCall [xsi].Display::RadioDisplay.Update
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or RDW_ALLCHILDREN
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TouchInit
; Purpose:    Prepare slider, name field and lists. Called by CtlsSet.
; Arguments:  None.
; Return:     Nothing.

Method Application.TouchInit, uses xsi
  SetObject xsi
  invoke GetDlgItem, [xsi].hWnd, IDC_VOLUME
  invoke SetWindowSubclass, xax, offset SliderProc, 1, 0
  invoke GetDlgItem, [xsi].hWnd, IDC_NAME
  invoke SetWindowSubclass, xax, offset NameProc, 1, 0
  invoke BarAttach, [xsi].hList, BAR_LIST
  invoke GetDlgItem, [xsi].hWnd, IDC_RESULTS
  invoke BarAttach, xax, BAR_LIST
  invoke GetDlgItem, [xsi].hWnd, IDC_FOUND
  invoke BarAttach, xax, BAR_LIST
MethodEnd
