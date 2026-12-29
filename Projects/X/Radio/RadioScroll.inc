; ==================================================================================================
; Title:      RadioScroll.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio: wide scroll bars for the touch mode.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Windows has only one width for the scroll bars of all programs. So the lists keep their
;               own bar, but it is hidden behind an other window that is wide enough for a finger. The
;               list still knows its range and page, and everything that scrolls it works as before.
;             - BAR_LIST: only one of the three lists is visible, they share a bar. It is a control of the
;               dialog. A window region cuts this place out of the list. The bar is the last control,
;               because the Dynamic Layout counts them in their order.
;             - BAR_DROP: for the open list of a combobox. That one is not a control, so the bar is a
;               popup window over it. As long as it is open, the list receives all mouse messages.
;             - BAR_OUT, BAR_SONGS and BAR_ABOUT: like BAR_LIST, but in a dialog. The last one belongs to the
;               TextView. It counts pixels, not rows, and a finger can also move its text.
;             - BarHost looks after each message of a list if its position has changed. So the bar follows
;               a finger, the wheel, the keys and the program in the same way.
; ==================================================================================================


BAR_THUMB         equ   48                              ;Smallest thumb
BAR_EDGE          equ   4                               ;Space at both sides of the thumb

;Parts
BP_NONE           equ   0
BP_UP             equ   1
BP_DOWN           equ   2
BP_PAGE_UP        equ   3
BP_PAGE_DOWN      equ   4
BP_THUMB          equ   5

BAR struct
  hBar            HWND      ?
  hHost           HWND      ?                           ;List, 0 = the bar is hidden
  Rct             RECT      <>                          ;In the dialog or on the screen
  sdPos           SDWORD    ?                           ;Rows: first visible one
  sdRest          SDWORD    ?                           ;  last value of sdPos
  sdPage          SDWORD    ?                           ;  visible ones
BAR ends

.data
align @WordSize
Bars              BAR       BAR_COUNT dup({})
dBarPart          DWORD     BP_NONE                     ;Pressed part
sdBarY            SDWORD    0                           ;Last position of the finger or the mouse
sdBarGrab         SDWORD    0                           ;Finger - top of the thumb

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  BarThumb
; Purpose:    Calculate the thumb.
; Arguments:  Arg1: -> BAR.
;             Arg2: -> RECT that receives left = height of an arrow, top = top of the thumb,
;                   right = way of the thumb, bottom = height of the thumb.
; Return:     Nothing.

BarThumb proc uses xbx xdi xsi pBar:POINTER, pThumb:PRECT
  mov xbx, pBar
  mov xdi, pThumb
  mov esi, [xbx].BAR.Rct.bottom
  sub esi, [xbx].BAR.Rct.top
  mov ecx, $32($invoke(TouchPix, BAR_WIDTH))
  lea eax, [ecx + 2*ecx]
  .if SDWORD ptr eax > esi                              ;Very low list
    xor ecx, ecx
  .endif
  mov [xdi].RECT.left, ecx
  sub esi, ecx
  sub esi, ecx                                          ;esi = track
  mov eax, [xbx].BAR.sdRest
  add eax, [xbx].BAR.sdPage
  invoke MulDiv, esi, [xbx].BAR.sdPage, eax
  mov [xdi].RECT.bottom, eax
  invoke TouchPix, BAR_THUMB
  .if SDWORD ptr eax > [xdi].RECT.bottom
    mov [xdi].RECT.bottom, eax
  .endif
  mov eax, [xdi].RECT.bottom
  .if SDWORD ptr eax > esi
    mov [xdi].RECT.bottom, esi
  .endif
  sub esi, [xdi].RECT.bottom
  mov [xdi].RECT.right, esi
  invoke MulDiv, esi, [xbx].BAR.sdPos, [xbx].BAR.sdRest
  add eax, [xdi].RECT.left
  mov [xdi].RECT.top, eax
  ret
BarThumb endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarHit
; Purpose:    Return the part at sdBarY.
; Arguments:  Arg1: -> BAR.
; Return:     eax = BP_xxx.

BarHit proc pBar:POINTER
  local Thumb:RECT

  invoke BarThumb, pBar, addr Thumb
  mov xcx, pBar
  mov edx, [xcx].BAR.Rct.bottom
  sub edx, [xcx].BAR.Rct.top                            ;edx = height
  mov ecx, sdBarY
  .if SDWORD ptr ecx < 0 || SDWORD ptr ecx >= edx
    mov eax, BP_NONE
    ret
  .endif
  sub edx, Thumb.left
  .if SDWORD ptr ecx < Thumb.left
    mov eax, BP_UP
  .elseif SDWORD ptr ecx >= edx
    mov eax, BP_DOWN
  .elseif SDWORD ptr ecx < Thumb.top
    mov eax, BP_PAGE_UP
  .else
    sub ecx, Thumb.top
    mov eax, BP_PAGE_DOWN
    .if SDWORD ptr ecx < Thumb.bottom
      mov eax, BP_THUMB
    .endif
  .endif
  ret
BarHit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarScroll
; Purpose:    Scroll the list. BarHost moves the thumb.
; Arguments:  Arg1: -> BAR.
;             Arg2: First visible row. It may be out of the range.
; Return:     Nothing.

BarScroll proc uses xbx xdi pBar:POINTER, sdRow:SDWORD
  mov xbx, pBar
  mov edi, sdRow
  .if SDWORD ptr edi > [xbx].BAR.sdRest
    mov edi, [xbx].BAR.sdRest
  .endif
  .if SDWORD ptr edi < 0
    xor edi, edi
  .endif
  .if edi != [xbx].BAR.sdPos
    lea xax, Bars[BAR_DROP*sizeof(BAR)]
    lea xcx, Bars[BAR_ABOUT*sizeof(BAR)]
    .if xax == xbx
      invoke SendMessage, [xbx].BAR.hHost, LB_SETTOPINDEX, xdi, 0
    .elseif xcx == xbx
      shl edi, 16
      or edi, SB_THUMBTRACK
      invoke SendMessage, [xbx].BAR.hHost, WM_VSCROLL, xdi, 0
    .else
      invoke ViewTop, [xbx].BAR.hHost, edi
    .endif
  .endif
  ret
BarScroll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarStep
; Purpose:    Scroll by a row or a page while the finger is on the pressed part.
; Arguments:  Arg1: -> BAR.
; Return:     Nothing.

BarStep proc uses xbx xdi pBar:POINTER
  local dLine:DWORD

  mov xbx, pBar
  mov dLine, 1
  lea xax, Bars[BAR_ABOUT*sizeof(BAR)]
  .if xax == xbx
    mov dLine, $32($invoke(TouchPix, 24))
  .endif
  invoke BarHit, xbx
  .if eax == dBarPart                                   ;A page ends when the thumb is at the finger
    mov edi, [xbx].BAR.sdPos
    .if eax == BP_UP
      sub edi, dLine
    .elseif eax == BP_DOWN
      add edi, dLine
    .elseif eax == BP_PAGE_UP
      sub edi, [xbx].BAR.sdPage
    .elseif eax == BP_PAGE_DOWN
      add edi, [xbx].BAR.sdPage
    .endif
    invoke BarScroll, xbx, edi
  .endif
  ret
BarStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarInput
; Purpose:    A finger or the mouse presses the bar, moves or leaves it.
; Arguments:  Arg1: -> BAR.
;             Arg2: WM_LBUTTONDOWN, WM_MOUSEMOVE or WM_LBUTTONUP.
;             Arg3: Vertical position in the bar.
; Return:     Nothing.

BarInput proc uses xbx pBar:POINTER, uMsg:UINT, sdPosY:SDWORD
  local Thumb:RECT

  mov xbx, pBar
  .if uMsg == WM_LBUTTONUP
    .if dBarPart != BP_NONE
      mov dBarPart, BP_NONE
      invoke KillTimer, [xbx].BAR.hBar, 1
      invoke InvalidateRect, [xbx].BAR.hBar, NULL, FALSE
    .endif
    ret
  .endif
  m2m sdBarY, sdPosY, eax
  invoke BarThumb, xbx, addr Thumb
  .if uMsg == WM_LBUTTONDOWN
    mov dBarPart, $32($invoke(BarHit, xbx))
    mov eax, sdBarY
    sub eax, Thumb.top
    mov sdBarGrab, eax
    .if dBarPart != BP_THUMB
      invoke BarStep, xbx
      invoke SetTimer, [xbx].BAR.hBar, 1, VOL_WAIT, NULL
    .endif
    invoke InvalidateRect, [xbx].BAR.hBar, NULL, FALSE
  .elseif dBarPart == BP_THUMB && Thumb.right != 0
    mov eax, sdBarY
    sub eax, sdBarGrab
    sub eax, Thumb.left
    invoke MulDiv, eax, [xbx].BAR.sdRest, Thumb.right
    invoke BarScroll, xbx, eax
  .endif
  ret
BarInput endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarPaint
; Purpose:    Draw a bar.
; Arguments:  Arg1: -> BAR.
; Return:     Nothing.

BarPaint proc uses xbx xdi pBar:POINTER
  local PS:PAINTSTRUCT, Rct:RECT, Part:RECT, Thumb:RECT, hMemDC:HDC, hBmp:HBITMAP, hOldBmp:HANDLE, dSize:DWORD

  mov xbx, pBar
  invoke BeginPaint, [xbx].BAR.hBar, addr PS
  invoke GetClientRect, [xbx].BAR.hBar, addr Rct
  mov hMemDC, $invoke(CreateCompatibleDC, PS.hdc)
  mov hBmp, $invoke(CreateCompatibleBitmap, PS.hdc, Rct.right, Rct.bottom)
  mov hOldBmp, $invoke(SelectObject, hMemDC, hBmp)
  invoke TouchFill, hMemDC, addr Rct, TC_COMBO, 0, 0
  invoke BarThumb, xbx, addr Thumb

  mov Part.left, $32($invoke(TouchPix, BAR_EDGE))
  mov ecx, Rct.right
  sub ecx, eax
  mov Part.right, ecx
  mov eax, Thumb.top
  mov Part.top, eax
  add eax, Thumb.bottom
  mov Part.bottom, eax
  mov edi, TC_LINE
  .if dBarPart == BP_THUMB
    mov edi, TC_SHAPE
  .endif
  invoke TouchFill, hMemDC, addr Part, edi, 0, 0

  .if Thumb.left != 0
    mov dSize, $32($invoke(TouchPix, 16))
    m2z Part.left
    m2m Part.right, Rct.right, eax
    m2z Part.top
    m2m Part.bottom, Thumb.left, eax
    .if dBarPart == BP_UP
      invoke TouchFill, hMemDC, addr Part, TC_DOWN, 0, 0
    .endif
    mov eax, Rct.bottom
    mov Part.bottom, eax
    sub eax, Thumb.left
    mov Part.top, eax
    .if dBarPart == BP_DOWN
      invoke TouchFill, hMemDC, addr Part, TC_DOWN, 0, 0
    .endif
    mov edi, Thumb.left
    sub edi, dSize
    shr edi, 1
    invoke TouchShape, hMemDC, edi, edi, dSize, SH_UP, TC_TEXT
    add Part.top, edi
    invoke TouchShape, hMemDC, edi, Part.top, dSize, SH_DOWN, TC_TEXT
  .endif
  invoke BitBlt, PS.hdc, 0, 0, Rct.right, Rct.bottom, hMemDC, 0, 0, SRCCOPY
  invoke SelectObject, hMemDC, hOldBmp
  invoke DeleteObject, hBmp
  invoke DeleteDC, hMemDC
  invoke EndPaint, [xbx].BAR.hBar, addr PS
  ret
BarPaint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarProc
; Purpose:    Subclass procedure of a bar.
; Arguments:  See SUBCLASSPROC. dData -> BAR.
; Return:     xax = Depends on the message.

BarProc proc uses xbx xdi hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  local Pnt:POINT

  mov xbx, dData
  mov eax, uMsg
  .if eax == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset BarProc, uID
    m2z [xbx].BAR.hBar
  .elseif [xbx].BAR.hHost != 0
    .if eax == WM_PAINT
      invoke BarPaint, xbx
      xor eax, eax
      ret
    .elseif eax == WM_ERASEBKGND
      mov eax, TRUE
      ret
    .elseif eax == TP_QUERYSTATUS
      mov eax, TP_NO_GESTURES
      ret
    .elseif eax == WM_MOUSEACTIVATE
      mov eax, MA_NOACTIVATE
      ret
    .elseif eax == WM_MOUSEWHEEL
      invoke SendMessage, [xbx].BAR.hHost, uMsg, wParam, lParam
      ret
    .elseif eax == WM_TIMER
      invoke SetTimer, hWnd, 1, VOL_REPEAT, NULL
      invoke BarStep, xbx
      xor eax, eax
      ret

    .elseif eax == WM_LBUTTONDOWN || eax == WM_LBUTTONDBLCLK
      invoke SetCapture, hWnd
      movsx edi, WORD ptr lParam[2]
      invoke BarInput, xbx, WM_LBUTTONDOWN, edi
      xor eax, eax
      ret
    .elseif eax == WM_MOUSEMOVE
      movsx edi, WORD ptr lParam[2]
      invoke BarInput, xbx, WM_MOUSEMOVE, edi
      xor eax, eax
      ret
    .elseif eax == WM_LBUTTONUP
      invoke ReleaseCapture
      xor eax, eax
      ret
    .elseif eax == WM_CAPTURECHANGED
      invoke BarInput, xbx, WM_LBUTTONUP, 0

    .elseif eax == TP_POINTERDOWN || eax == TP_POINTERUPDATE || eax == TP_POINTERUP || eax == TP_POINTERLOST
      movzx edi, WORD ptr wParam                        ;Number of the finger
      .if eax == TP_POINTERDOWN && hTouchHeld == 0
        m2m hTouchHeld, hWnd, xax
        mov dTouchFinger, edi
      .endif
      mov xax, hTouchHeld
      .if xax == hWnd && edi == dTouchFinger
        movsx eax, WORD ptr lParam[2]
        mov Pnt.y, eax
        m2z Pnt.x
        invoke ScreenToClient, hWnd, addr Pnt
        mov edi, WM_MOUSEMOVE
        .if uMsg == TP_POINTERDOWN
          mov edi, WM_LBUTTONDOWN
        .elseif uMsg != TP_POINTERUPDATE
          mov edi, WM_LBUTTONUP
          mov hTouchHeld, 0
        .endif
        invoke BarInput, xbx, edi, Pnt.y
      .endif
      xor eax, eax
      ret
    .endif
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
BarProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarSync
; Purpose:    Show, move, draw or hide the bar of a list if something has changed.
; Arguments:  Arg1: -> BAR.
;             Arg2: List HANDLE.
; Return:     Nothing.

BarSync proc uses xbx xdi pBar:POINTER, hList:HWND
  local Rct:RECT, Client:RECT, Info:SCROLLINFO, hRgn:HRGN, hDlg:HWND, dBorder:DWORD, dStyle:DWORD, dShow:DWORD

  mov xbx, pBar
  .if [xbx].BAR.hBar == 0
    ret
  .endif
  m2z dShow
  mov dStyle, $32($invoke(GetWindowLong, hList, GWL_STYLE))
  and eax, WS_VISIBLE or WS_VSCROLL
  .if dTouchDpi != 0 && eax == WS_VISIBLE or WS_VSCROLL
    mov Info.cbSize, sizeof(Info)
    mov Info.fMask, SIF_RANGE or SIF_PAGE or SIF_POS
    invoke GetScrollInfo, hList, SB_VERT, addr Info
    mov edi, Info.nMax
    sub edi, Info.nMin
    inc edi
    sub edi, Info.nPage                                 ;edi = last position
    .if eax != FALSE && SDWORD ptr edi > 0
      inc dShow
    .endif
  .endif
  mov xax, hList
  .if dShow == FALSE
    .if xax == [xbx].BAR.hHost
      invoke BarInput, xbx, WM_LBUTTONUP, 0
      mov xax, [xbx].BAR.hBar
      .if xax == hTouchHeld
        mov hTouchHeld, 0
      .endif
      m2z [xbx].BAR.hHost                               ;First, SetWindowRgn sends messages
      invoke ShowWindow, [xbx].BAR.hBar, SW_HIDE
      lea xax, Bars[BAR_DROP*sizeof(BAR)]
      .if xax != xbx
        invoke SetWindowRgn, hList, NULL, TRUE
      .endif
    .endif
    ret
  .endif

  ;Position
  invoke GetWindowRect, hList, addr Rct
  invoke GetClientRect, hList, addr Client
  invoke MapWindowPoints, hList, HWND_DESKTOP, addr Client, 2
  mov eax, Client.left
  sub eax, Rct.left
  mov dBorder, eax
  sub Rct.right, eax
  m2m Rct.left, Client.right, eax
  m2m Rct.top, Client.top, eax
  m2m Rct.bottom, Client.bottom, eax
  lea xax, Bars[BAR_DROP*sizeof(BAR)]
  .if xax != xbx
    mov hDlg, $invoke(GetParent, hList)
    invoke MapWindowPoints, HWND_DESKTOP, hDlg, addr Rct, 2
  .endif
  invoke EqualRect, addr Rct, addr [xbx].BAR.Rct
  mov xcx, hList
  .if eax == FALSE || xcx != [xbx].BAR.hHost
    mov [xbx].BAR.hHost, xcx
    s2s [xbx].BAR.Rct, Rct, xax, xcx, xdx, xmm0, xmm1
    m2m [xbx].BAR.sdRest, edi, eax
    lea xax, Bars[BAR_DROP*sizeof(BAR)]
    .if xax != xbx
      mov eax, Rct.left
      sub Rct.right, eax                                ;Width
      invoke GetClientRect, hList, addr Client
      mov eax, dBorder
      add Client.right, eax
      add Client.bottom, eax
      mov eax, Client.right
      mov Client.left, eax
      add eax, Rct.right
      mov Client.right, eax
      mov hRgn, $invoke(CreateRectRgn, Client.left, dBorder, Client.right, Client.bottom)
      invoke GetWindowRect, hList, addr Client
      mov eax, Client.left
      sub Client.right, eax
      mov eax, Client.top
      sub Client.bottom, eax
      mov xdi, $invoke(CreateRectRgn, 0, 0, Client.right, Client.bottom)
      invoke CombineRgn, xdi, xdi, hRgn, RGN_DIFF
      invoke DeleteObject, hRgn
      invoke SetWindowRgn, hList, xdi, TRUE             ;Now it belongs to Windows
      mov xax, hList                                    ;Its messages may have changed the bar
      .if xax != [xbx].BAR.hHost
        ret
      .endif
      mov xdi, HWND_BOTTOM
    .else
      mov xdi, HWND_TOPMOST
    .endif
    s2s Rct, [xbx].BAR.Rct, xax, xcx, xdx, xmm0, xmm1
    mov eax, Rct.left
    sub Rct.right, eax
    mov eax, Rct.top
    sub Rct.bottom, eax
    invoke SetWindowPos, [xbx].BAR.hBar, xdi, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                         SWP_NOACTIVATE or SWP_SHOWWINDOW or SWP_NOCOPYBITS
    mov edi, [xbx].BAR.sdRest
    mov [xbx].BAR.sdPos, -1                             ;Draw it
  .endif

  mov eax, Info.nPos
  mov ecx, Info.nPage
  .if eax != [xbx].BAR.sdPos || ecx != [xbx].BAR.sdPage || edi != [xbx].BAR.sdRest
    mov [xbx].BAR.sdPos, eax
    mov [xbx].BAR.sdPage, ecx
    mov [xbx].BAR.sdRest, edi
    invoke InvalidateRect, [xbx].BAR.hBar, NULL, FALSE
  .endif
  ret
BarSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarHost
; Purpose:    Subclass procedure of the lists: make space for the bar and keep it up to date.
; Arguments:  See SUBCLASSPROC. dData -> BAR.
; Return:     xax = Depends on the message.

BarHost proc uses xbx xdi hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  local Rct:RECT

  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset BarHost, uID
    mov xbx, dData
    mov xax, hWnd
    .if xax == [xbx].BAR.hHost
      m2z [xbx].BAR.hHost
      invoke ShowWindow, [xbx].BAR.hBar, SW_HIDE
    .endif
  .elseif uMsg == WM_NCCALCSIZE && dTouchDpi != 0
    mov xcx, lParam                                     ;-> RECT or -> NCCALCSIZE_PARAMS
    s2s Rct, RECT ptr [xcx], xax, xdx, xcx, xmm0, xmm1
    mov xdi, $invoke(DefSubclassProc, hWnd, uMsg, wParam, lParam)
    mov xbx, lParam
    mov ecx, [xbx].RECT.left
    sub ecx, Rct.left                                   ;ecx = border
    mov eax, Rct.right
    sub eax, ecx
    mov Rct.right, eax
    sub eax, [xbx].RECT.right
    .if SDWORD ptr eax > 4                              ;Windows has made space for its bar
      invoke TouchPix, BAR_WIDTH
      sub Rct.right, eax
      m2m [xbx].RECT.right, Rct.right, eax
    .endif
    mov xax, xdi
    ret
  .elseif uID == BAR_ABOUT + 2 && dTouchDpi != 0 && (uMsg == TP_POINTERDOWN || uMsg == TP_POINTERUPDATE || \
          uMsg == TP_POINTERUP || uMsg == TP_POINTERLOST)
    mov xbx, dData                                      ;The text follows the finger
    movzx eax, WORD ptr wParam
    movsx edi, WORD ptr lParam[2]
    mov xcx, [xbx].BAR.hHost
    .if uMsg == TP_POINTERDOWN && xcx != 0 && hTouchHeld == 0
      mov hTouchHeld, xcx
      mov dTouchFinger, eax
      add edi, [xbx].BAR.sdPos
      mov sdBarGrab, edi
    .elseif xcx != 0 && xcx == hTouchHeld && eax == dTouchFinger
      .if uMsg == TP_POINTERUPDATE
        mov eax, sdBarGrab
        sub eax, edi
        invoke BarScroll, xbx, eax
      .else
        mov hTouchHeld, 0
      .endif
    .endif
    xor eax, eax
    ret
  .else
    mov eax, uMsg
    .if uID == BAR_DROP + 2 && (eax == WM_LBUTTONDOWN || eax == WM_LBUTTONDBLCLK || eax == WM_MOUSEMOVE || \
        eax == WM_LBUTTONUP)
      mov xbx, dData                                    ;The open list has the capture
      mov xax, hWnd
      .if xax == [xbx].BAR.hHost
        invoke GetClientRect, hWnd, addr Rct
        movsx ecx, WORD ptr lParam[0]
        movsx edi, WORD ptr lParam[2]
        mov eax, [xbx].BAR.Rct.right
        sub eax, [xbx].BAR.Rct.left
        add eax, Rct.right
        .if dBarPart != BP_NONE || \
            (SDWORD ptr ecx >= Rct.right && SDWORD ptr ecx < eax && SDWORD ptr edi >= 0 && edi < Rct.bottom)
          mov eax, uMsg
          .if eax == WM_LBUTTONDBLCLK
            mov eax, WM_LBUTTONDOWN
          .endif
          invoke BarInput, xbx, eax, edi
          xor eax, eax
          ret
        .endif
      .endif
    .endif
    mov xdi, $invoke(DefSubclassProc, hWnd, uMsg, wParam, lParam)
    invoke BarSync, dData, hWnd
    mov xax, xdi
    ret
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
BarHost endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarCreate
; Purpose:    Create a bar. It is hidden until BarSync shows it.
; Arguments:  Arg1: -> BAR.
;             Arg2: Dialog HANDLE.
; Return:     Nothing.

BarCreate proc uses xbx xdi pBar:POINTER, hDlg:HWND
  local dStyle:DWORD

  mov xbx, pBar
  mov dStyle, WS_CHILD or SS_NOTIFY
  xor edi, edi
  lea xax, Bars[BAR_DROP*sizeof(BAR)]
  .if xax == xbx
    mov dStyle, WS_POPUP or SS_NOTIFY                   ;No owner: Windows would raise the main window together
    mov hDlg, 0                                         ;  with the bar, so that it covers the list
    mov edi, WS_EX_TOPMOST or WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE
  .endif
  invoke CreateWindowEx, edi, $OfsCStr("Static"), NULL, dStyle, 0, 0, 0, 0, hDlg, 0, hInstance, NULL
  mov [xbx].BAR.hBar, xax
  invoke SetWindowSubclass, xax, offset BarProc, 1, xbx
  invoke TouchFeedback, [xbx].BAR.hBar, TRUE
  ret
BarCreate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarAttach
; Purpose:    Prepare a list for the wide bar. In the normal mode it stays as it is.
; Arguments:  Arg1: List HANDLE.
;             Arg2: BAR_xxx.
; Return:     Nothing.

BarAttach proc uses xbx xdi hList:HWND, dBar:DWORD
  mov edi, dBar
  imul eax, edi, sizeof(BAR)
  lea xbx, Bars
  add xbx, xax
  .if edi >= BAR_OUT && [xbx].BAR.hBar == 0             ;The bar ends with its dialog
    invoke GetParent, hList
    invoke BarCreate, xbx, xax
  .endif
  add edi, 2                                            ;ListProc has 1
  invoke SetWindowSubclass, hList, offset BarHost, xdi, xbx
  ret
BarAttach endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BarInit
; Purpose:    Create both bars. Called by TouchApply, when the controls of the dialog are counted.
; Arguments:  Arg1: Dialog HANDLE.
; Return:     Nothing.

BarInit proc uses xbx hDlg:HWND
  lea xbx, Bars
  .if [xbx].BAR.hBar == 0
    invoke BarCreate, xbx, hDlg
    add xbx, sizeof(BAR)                                ;BAR_DROP
    invoke BarCreate, xbx, hDlg
  .endif
  ret
BarInit endp
