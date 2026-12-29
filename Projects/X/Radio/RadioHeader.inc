; ==================================================================================================
; Title:      RadioHeader.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Colors of the column titles of the three lists.
; Notes:      - The header of a ListView stays as it is. Only its drawing is replaced: the header asks
;               the ListView with NM_CUSTOMDRAW, and ListProc answers. The pressed state comes from
;               the header, but it doesn't tell which column is under the mouse, see HeaderHot.
;             - HeaderProc collects the drawing in a bitmap, so nothing flickers.
;             - In a high contrast theme Windows draws the header with the colors of the theme.
; ==================================================================================================


;Colors of the column titles
RH_CLR_BACK       equ   $RGB(220,228,236)               ;Background
RH_CLR_HOT        equ   $RGB(204,216,228)               ;Column under the mouse
RH_CLR_DOWN       equ   $RGB(188,202,216)               ;Pressed column
RH_CLR_LINE       equ   $RGB(180,192,204)               ;Separators and bottom line
RH_CLR_TEXT       equ   $RGB(27,36,48)                  ;Text and sort arrow

RH_LEFT           equ   6                               ;Left of the text, as in the rows: not scaled
;Pixels at 96 DPI
RH_MARGIN         equ   6                               ;Right of the text and of the arrow
RH_ARROW          equ   4                               ;Height of the arrow, half of its width

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  HighContrast
; Purpose:    Return if a high contrast theme is active.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

HighContrast proc
  local Info:HIGHCONTRAST

  mov Info.cbSize, sizeof(Info)
  m2z Info.dwFlags
  invoke SystemParametersInfo, SPI_GETHIGHCONTRAST, sizeof(Info), addr Info, 0
  mov eax, Info.dwFlags
  and eax, HCF_HIGHCONTRASTON
  ret
HighContrast endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HeaderFill
; Purpose:    Fill a part of the header and draw its bottom line.
; Arguments:  Arg1: Device context HANDLE.
;             Arg2: -> RECT.
;             Arg3: Background color.
;             Arg4: Width of the line.
; Return:     Nothing.

HeaderFill proc uses xbx hDC:HDC, pRect:PRECT, dColor:DWORD, dLine:DWORD
  local Rct:RECT

  mov xbx, $invoke(GetStockObject, DC_BRUSH)
  invoke SetDCBrushColor, hDC, dColor
  invoke FillRect, hDC, pRect, xbx
  mov xcx, pRect
  s2s Rct, RECT ptr [xcx], xax, xdx, xcx, xmm0, xmm1
  mov eax, Rct.bottom
  sub eax, dLine
  mov Rct.top, eax
  invoke SetDCBrushColor, hDC, RH_CLR_LINE
  invoke FillRect, hDC, addr Rct, xbx
  ret
HeaderFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HeaderHot
; Purpose:    Return if the mouse is over a column title.
; Arguments:  Arg1: Header HANDLE.
;             Arg2: -> RECT of the title.
; Return:     eax = TRUE or FALSE.

HeaderHot proc hHeader:HWND, pRect:PRECT
  local Pnt:POINT

  invoke GetCapture
  .if xax == 0
    invoke GetCursorPos, addr Pnt
    .if eax != FALSE
      invoke WindowFromPoint, Pnt
      .if xax == hHeader
        invoke ScreenToClient, hHeader, addr Pnt
        invoke PtInRect, pRect, Pnt
        ret
      .endif
    .endif
  .endif
  xor eax, eax
  ret
HeaderHot endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HeaderDraw
; Purpose:    Answer NM_CUSTOMDRAW: draw a column title.
; Arguments:  Arg1: -> NMCUSTOMDRAW.
; Return:     eax = CDRF_xxx.

HeaderDraw proc uses xbx xdi pDraw:POINTER
  local Item:HDITEM, Rct:RECT, Points[3]:POINT, cText[64]:CHR, dDpi:DWORD, dLine:DWORD, dMargin:DWORD
  local dArrow:DWORD, hOldPen:HANDLE, hOldBrush:HANDLE

  mov xbx, pDraw
  assume xbx:ptr NMCUSTOMDRAW
  invoke HighContrast
  .if eax != FALSE
    mov eax, CDRF_DODEFAULT
    ret
  .endif
  .if [xbx].dwDrawStage == CDDS_PREPAINT
    mov eax, CDRF_NOTIFYITEMDRAW
    ret
  .elseif [xbx].dwDrawStage != CDDS_ITEMPREPAINT
    mov eax, CDRF_DODEFAULT
    ret
  .endif

  mov dDpi, $32($invoke(DpiGetForWindow, [xbx].hdr.hwndFrom))
  .if dTouchDpi != 0
    m2m dDpi, dTouchDpi, eax
  .endif
  mov dLine, $32($invoke(MulDiv, 1, dDpi, 96))
  mov dMargin, $32($invoke(MulDiv, RH_MARGIN, dDpi, 96))
  mov dArrow, $32($invoke(MulDiv, RH_ARROW, dDpi, 96))
  .if [xbx].uItemState & CDIS_SELECTED
    mov eax, RH_CLR_DOWN
  .else
    invoke HeaderHot, [xbx].hdr.hwndFrom, addr [xbx].rc
    .if eax != FALSE
      mov eax, RH_CLR_HOT
    .else
      mov eax, RH_CLR_BACK
    .endif
  .endif
  invoke HeaderFill, [xbx].hdc, addr [xbx].rc, eax, dLine

  ;Separator at the right side
  mov xdi, $invoke(GetStockObject, DC_BRUSH)
  s2s Rct, [xbx].rc, xax, xcx, xdx, xmm0, xmm1
  mov eax, Rct.right
  sub eax, dLine
  mov Rct.left, eax
  invoke SetDCBrushColor, [xbx].hdc, RH_CLR_LINE
  invoke FillRect, [xbx].hdc, addr Rct, xdi

  mov Item.mask_, HDI_TEXT or HDI_FORMAT
  lea xax, cText
  mov Item.pszText, xax
  mov Item.cchTextMax, lengthof(cText)
  m2z cText[0]
  invoke SendMessage, [xbx].hdr.hwndFrom, HDM_GETITEM, [xbx].dwItemSpec, addr Item

  s2s Rct, [xbx].rc, xax, xcx, xdx, xmm0, xmm1
  add Rct.left, RH_LEFT
  mov eax, dMargin
  sub Rct.right, eax
  mov eax, dLine
  sub Rct.bottom, eax
  .if Item.fmt & (HDF_SORTUP or HDF_SORTDOWN)
    mov ecx, dArrow                                     ;The width is 2 * height + 1
    mov eax, Rct.right
    dec eax
    mov Points[1*sizeof(POINT)].x, eax                  ;Right
    sub eax, ecx
    mov Points[2*sizeof(POINT)].x, eax                  ;Tip
    sub eax, ecx
    mov Points[0*sizeof(POINT)].x, eax                  ;Left
    sub eax, dMargin
    mov Rct.right, eax
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, ecx
    shr eax, 1                                          ;Top of the arrow
    add ecx, eax                                        ;Bottom
    .if Item.fmt & HDF_SORTUP
      xchg eax, ecx
    .endif
    mov Points[0*sizeof(POINT)].y, eax
    mov Points[1*sizeof(POINT)].y, eax
    mov Points[2*sizeof(POINT)].y, ecx
    mov eax, Points[0*sizeof(POINT)].x
    mov ecx, [xbx].rc.left
    .if SDWORD ptr eax > ecx                            ;Otherwise the column is too narrow
      invoke SetDCBrushColor, [xbx].hdc, RH_CLR_TEXT
      invoke SetDCPenColor, [xbx].hdc, RH_CLR_TEXT
      mov hOldBrush, $invoke(SelectObject, [xbx].hdc, xdi)
      invoke GetStockObject, DC_PEN
      mov hOldPen, $invoke(SelectObject, [xbx].hdc, xax)
      invoke Polygon, [xbx].hdc, addr Points, 3
      invoke SelectObject, [xbx].hdc, hOldPen
      invoke SelectObject, [xbx].hdc, hOldBrush
    .endif
  .endif

  mov eax, Rct.right
  .if SDWORD ptr eax > Rct.left
    invoke SetBkMode, [xbx].hdc, TRANSPARENT
    invoke SetTextColor, [xbx].hdc, RH_CLR_TEXT
    invoke DrawText, [xbx].hdc, addr cText, -1, addr Rct, \
                     DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  .endif
  mov eax, CDRF_SKIPDEFAULT
  assume xbx:NOTHING
  ret
HeaderDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HeaderProc
; Purpose:    Subclass procedure of a header: draw it at once.
; Arguments:  See SUBCLASSPROC.
; Return:     xax = Depends on the message.

HeaderProc proc uses xbx xdi hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  local PS:PAINTSTRUCT, Rct:RECT, LastRct:RECT, hMemDC:HDC, hBmp:HBITMAP, hOldBmp:HANDLE

  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset HeaderProc, uID
  .elseif uMsg == HDM_LAYOUT && dTouchDpi != 0          ;Higher in the touch mode
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    mov xdi, xax
    mov ebx, $32($invoke(MulDiv, 44, dTouchDpi, 96))    ;TOUCH_HEADER
    mov xdx, lParam
    mov xcx, [xdx].HDLAYOUT.pwpos
    mov [xcx].WINDOWPOS.cy, ebx
    add ebx, [xcx].WINDOWPOS.y
    mov xcx, [xdx].HDLAYOUT.prc
    mov [xcx].RECT.top, ebx
    mov xax, xdi
    ret
  .elseif uMsg == WM_ERASEBKGND
    invoke HighContrast
    .if eax == FALSE
      invoke GetClientRect, hWnd, addr Rct              ;WM_PAINT draws the rest
      invoke HeaderFill, wParam, addr Rct, RH_CLR_BACK, 1
      mov eax, TRUE
      ret
    .endif
  .elseif uMsg == WM_PAINT
    invoke HighContrast
    .if eax == FALSE
      invoke BeginPaint, hWnd, addr PS
      invoke GetClientRect, hWnd, addr Rct
      mov hMemDC, $invoke(CreateCompatibleDC, PS.hdc)
      mov hBmp, $invoke(CreateCompatibleBitmap, PS.hdc, Rct.right, Rct.bottom)
      mov hOldBmp, $invoke(SelectObject, hMemDC, hBmp)
      invoke DefSubclassProc, hWnd, WM_PRINTCLIENT, hMemDC, PRF_CLIENT

      ;Part at the right of the last column
      m2z LastRct.right
      invoke SendMessage, hWnd, HDM_GETITEMCOUNT, 0, 0
      .if SDWORD ptr eax > 0
        mov ebx, eax
        dec ebx
        invoke SendMessage, hWnd, HDM_GETITEMRECT, xbx, addr LastRct
      .endif
      mov eax, LastRct.right
      .if SDWORD ptr eax < Rct.right
        mov Rct.left, eax
        mov edi, $32($invoke(DpiGetForWindow, hWnd))
        mov ebx, $32($invoke(MulDiv, 1, edi, 96))
        invoke HeaderFill, hMemDC, addr Rct, RH_CLR_BACK, ebx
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
HeaderProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ListProc
; Purpose:    Subclass procedure of a list: draw the column titles.
; Arguments:  See SUBCLASSPROC. dData = header HANDLE.
; Return:     xax = Depends on the message.

ListProc proc hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset ListProc, uID
  .elseif uMsg == WM_NOTIFY
    mov xcx, lParam
    mov xax, [xcx].NMHDR.hwndFrom
    .if xax == dData && [xcx].NMHDR.code == NM_CUSTOMDRAW
      invoke HeaderDraw, xcx
      ret
    .endif
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
ListProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HeaderInit
; Purpose:    Draw the column titles of a list with the colors above.
; Arguments:  Arg1: ListView HANDLE.
; Return:     Nothing.

HeaderInit proc uses xbx hList:HWND
  mov xbx, $invoke(SendMessage, hList, LVM_GETHEADER, 0, 0)
  .if xbx != 0
    invoke SetWindowSubclass, hList, offset ListProc, 1, xbx
    invoke SetWindowSubclass, xbx, offset HeaderProc, 1, 0
  .endif
  ret
HeaderInit endp
