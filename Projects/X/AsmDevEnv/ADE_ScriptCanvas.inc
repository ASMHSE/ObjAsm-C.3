; ==================================================================================================
; Title:      ADE_ScriptCanvas.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - Lua "Canvas": a window a script draws into
;             and receives mouse, keyboard and timer events from.
; Notes:      - One canvas at a time. It is modal: the main window is disabled while it is open.
;             - The script draws into a back buffer (memory DC) and shows it with Canvas.Update.
;               Coordinates and sizes are in 96 DPI units ("logical pixels"); the back buffer
;               scales them to the screen DPI (MM_ANISOTROPIC). Mouse positions are converted back.
;             - Events are queued by the window procedure and fetched by the script with
;               Canvas.WaitEvent, which runs a message loop while it waits. The window procedure
;               never calls Lua, so a Lua error can not occur inside it.
;             - Colors are 0xRRGGBB. A canvas left open by the script is closed when it ends.
;
; Lua interface (table Canvas):
;   Open(title, w, h [, resizable])       Close()               IsOpen()
;   Update()                              WaitEvent([ms])       SetTimer(ms)
;   SetTitle(text)    Size() -> w, h      GetDpi() -> dpi       Cursor(name)     Capture(on)
;   Clear(color)      FillRect(x, y, w, h, color)               Rect(x, y, w, h, color [, width])
;   Line(x1, y1, x2, y2, color [, width]) Ellipse(x, y, w, h, color [, fill [, width]])
;   Gradient(x, y, w, h, color1, color2 [, vertical])
;   Font(name, size [, bold [, italic]])  TextSize(text) -> w, h
;   Text(x, y, w, h, text, color [, align])                     align: "l", "c", "r"
;   Pixels(x, y, w, h, tPixels [, sw, sh])                      sw * sh colors, rows top down
;   Screen(sx, sy, sw, sh, x, y, w, h)    GetScreenPixel(x, y) -> color   GetCursorPos() -> x, y
;   Edit(x, y, w, h [, text]) -> id       GetText(id)           SetText(id, text)   Focus(id)
;
; Events (tables): type = "mousedown", "mouseup", "dblclick" (x, y, button 1/2/3),
;   "mousemove" (x, y, buttons: 1 left, 2 right, 4 middle), "wheel" (x, y, delta), "leave",
;   "keydown" (key = virtual key code), "char" (code, text), "timer", "resize" (w, h),
;   "edit" (id, enter = true if Enter was pressed, false if the field lost the focus), "close".
;   Touch: "pan" (x, y, dx, dy), "zoom" (x, y, permille = change since the last zoom event,
;   1000 = none), "tap2" (x, y: two-finger tap).
;   All events have ctrl, shift and alt. WaitEvent(ms) returns nil after ms without an event.
; ==================================================================================================


CVS_MAX_EDITS       equ   32
CVS_QUEUE_SIZE      equ   256                           ;Power of 2
CVS_TIMER_ID        equ   1
CVS_EDIT_ID         equ   1000                          ;Control ID of edit n = CVS_EDIT_ID + n
CVS_STOP_FLAG       equ   BIT00                         ;= SEF_SCRIPT_STOP (ADE_ScriptEngine.inc)

CVSEV_MOUSEDOWN     equ   1
CVSEV_MOUSEUP       equ   2
CVSEV_MOUSEMOVE     equ   3
CVSEV_DBLCLICK      equ   4
CVSEV_WHEEL         equ   5
CVSEV_KEYDOWN       equ   6
CVSEV_CHAR          equ   7
CVSEV_TIMER         equ   8
CVSEV_CLOSE         equ   9
CVSEV_RESIZE        equ   10
CVSEV_LEAVE         equ   11
CVSEV_EDIT          equ   12
CVSEV_PAN           equ   13                            ;Touch (ADE_Touch.inc): dx, dy
CVSEV_ZOOM          equ   14                            ;Touch: permille
CVSEV_TAP2          equ   15                            ;Touch: two-finger tap

CVSEVENT struct
  dType             DWORD     ?
  sdPosX            SDWORD    ?
  sdPosY            SDWORD    ?
  dButton           DWORD     ?
  sdValue           SDWORD    ?                         ;Key, char, wheel delta or edit ID
  dMods             DWORD     ?                         ;BIT00 Ctrl, BIT01 Shift, BIT02 Alt, BIT03 Enter
CVSEVENT ends

;Push a 32 bit signed value as lua_Integer (sign extended on 64 bit)
CvsPushInt macro pL:req, Val:req
  mov eax, Val
  if TARGET_BITNESS eq 64
    movsxd rax, eax
  endif
  invoke lua_pushinteger, pL, xax
endm

;luaL_optinteger with a 32 bit signed default value
CvsOptInt macro pL:req, dArg:req, Val:req
  mov eax, Val
  if TARGET_BITNESS eq 64
    movsxd rax, eax
  endif
  invoke luaL_optinteger, pL, dArg, xax
endm

.const
CStrA szCvsEvMousedown, "mousedown"
CStrA szCvsEvMouseup, "mouseup"
CStrA szCvsEvMousemove, "mousemove"
CStrA szCvsEvDblclick, "dblclick"
CStrA szCvsEvWheel, "wheel"
CStrA szCvsEvKeydown, "keydown"
CStrA szCvsEvChar, "char"
CStrA szCvsEvTimer, "timer"
CStrA szCvsEvClose, "close"
CStrA szCvsEvResize, "resize"
CStrA szCvsEvLeave, "leave"
CStrA szCvsEvEdit, "edit"
CStrA szCvsEvPan, "pan"
CStrA szCvsEvZoom, "zoom"
CStrA szCvsEvTap2, "tap2"
CvsTypeNames        POINTER   NULL
                    POINTER   offset szCvsEvMousedown
                    POINTER   offset szCvsEvMouseup
                    POINTER   offset szCvsEvMousemove
                    POINTER   offset szCvsEvDblclick
                    POINTER   offset szCvsEvWheel
                    POINTER   offset szCvsEvKeydown
                    POINTER   offset szCvsEvChar
                    POINTER   offset szCvsEvTimer
                    POINTER   offset szCvsEvClose
                    POINTER   offset szCvsEvResize
                    POINTER   offset szCvsEvLeave
                    POINTER   offset szCvsEvEdit
                    POINTER   offset szCvsEvPan
                    POINTER   offset szCvsEvZoom
                    POINTER   offset szCvsEvTap2

CStrA szCvsNotOpen,     "Canvas is not open"
CStrA szCvsBadEdit,     "Canvas: invalid edit id"
CStrA szCvsTooMany,     "Canvas: too many edit fields"
CStr  szCvsClass,       "ADE_Canvas"

.data?
hCvsWnd             HWND      ?
hCvsDC              HDC       ?                         ;Back buffer, 96 DPI units
hCvsBmp             HBITMAP   ?
hCvsPrvBmp          HBITMAP   ?
hCvsFont            HFONT     ?                         ;Current text font of the back buffer
hCvsPrvFont         HFONT     ?
hCvsEditFont        HFONT     ?
hCvsCursor          HCURSOR   ?
dCvsDevW            DWORD     ?                         ;Back buffer size in pixels
dCvsDevH            DWORD     ?
dCvsDpi             DWORD     ?
dCvsHead            DWORD     ?
dCvsCount           DWORD     ?
dCvsTracking        DWORD     ?                         ;TrackMouseEvent is active
dCvsShown           DWORD     ?
dCvsResizable       DWORD     ?
dCvsClassReady      DWORD     ?
dCvsEditCount       DWORD     ?
hCvsEdits           HWND      CVS_MAX_EDITS dup(?)
pCvsEditProc        POINTER   ?
CvsQueue            CVSEVENT  CVS_QUEUE_SIZE dup(<>)
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsColor
; Purpose:    Convert 0xRRGGBB to a COLORREF (0x00BBGGRR).
; Arguments:  Arg1: 0xRRGGBB.
; Return:     eax = COLORREF.

CvsColor proc dRgb:DWORD
  mov eax, dRgb
  mov ecx, eax
  and eax, 0000FF00h
  mov edx, ecx
  shr edx, 16
  and edx, 0FFh
  or eax, edx
  and ecx, 0FFh
  shl ecx, 16
  or eax, ecx
  ret
CvsColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsToLog
; Purpose:    Convert pixels to 96 DPI units (rounded down).
; Arguments:  Arg1: Pixels.
; Return:     eax = Units.

CvsToLog proc sdDev:SDWORD
  mov eax, sdDev
  mov ecx, 96
  imul ecx
  mov ecx, dCvsDpi
  .if ecx == 0
    mov ecx, 96
  .endif
  idiv ecx
  ret
CvsToLog endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsSetMapping
; Purpose:    Set the 96 DPI mapping of the back buffer.
; Arguments:  None.
; Return:     Nothing.

CvsSetMapping proc
  invoke SetMapMode, hCvsDC, MM_ANISOTROPIC
  invoke SetWindowExtEx, hCvsDC, 96, 96, NULL
  invoke SetViewportExtEx, hCvsDC, dCvsDpi, dCvsDpi, NULL
  ret
CvsSetMapping endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsPush
; Purpose:    Append an event to the queue. Consecutive mouse moves and timers are merged.
; Arguments:  Arg1: CVSEV_xxx.
;             Arg2, Arg3: Position (96 DPI units).
;             Arg4: Button(s).
;             Arg5: Value (key, char, wheel delta, edit ID).
;             Arg6: TRUE => Enter flag (edit event).
; Return:     Nothing.

CvsPush proc uses xbx dType:DWORD, sdPosX:SDWORD, sdPosY:SDWORD, dButton:DWORD, sdValue:SDWORD, \
                      dEnter:DWORD
  local dMods:DWORD

  mov dMods, 0
  invoke GetKeyState, VK_CONTROL
  .ifBitSet eax, BIT15
    BitSet dMods, BIT00
  .endif
  invoke GetKeyState, VK_SHIFT
  .ifBitSet eax, BIT15
    BitSet dMods, BIT01
  .endif
  invoke GetKeyState, VK_MENU
  .ifBitSet eax, BIT15
    BitSet dMods, BIT02
  .endif
  .if dEnter != FALSE
    BitSet dMods, BIT03
  .endif

  ;Merge with the last queued event of the same kind
  .if dCvsCount != 0 && (dType == CVSEV_MOUSEMOVE || dType == CVSEV_TIMER)
    mov eax, dCvsHead
    add eax, dCvsCount
    dec eax
    and eax, CVS_QUEUE_SIZE - 1
    imul eax, eax, sizeof(CVSEVENT)
    lea xbx, CvsQueue
    add xbx, xax
    mov ecx, dType
    .if [xbx].CVSEVENT.dType == ecx
      jmp @@Fill
    .endif
  .endif
  .if dCvsCount >= CVS_QUEUE_SIZE
    ret                                                 ;Full: the event is dropped
  .endif
  mov eax, dCvsHead
  add eax, dCvsCount
  and eax, CVS_QUEUE_SIZE - 1
  imul eax, eax, sizeof(CVSEVENT)
  lea xbx, CvsQueue
  add xbx, xax
  inc dCvsCount
@@Fill:
  m2m [xbx].CVSEVENT.dType, dType, eax
  m2m [xbx].CVSEVENT.sdPosX, sdPosX, eax
  m2m [xbx].CVSEVENT.sdPosY, sdPosY, eax
  m2m [xbx].CVSEVENT.dButton, dButton, eax
  m2m [xbx].CVSEVENT.sdValue, sdValue, eax
  m2m [xbx].CVSEVENT.dMods, dMods, eax
  ret
CvsPush endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsPushMouse
; Purpose:    Queue a mouse event from a client coordinate lParam.
; Arguments:  Arg1: CVSEV_xxx.
;             Arg2: lParam (client coordinates in pixels).
;             Arg3: Button(s).
; Return:     Nothing.

CvsPushMouse proc dType:DWORD, lParam:LPARAM, dButton:DWORD
  local sdPosX:SDWORD, sdPosY:SDWORD

  mov xax, lParam
  movsx ecx, ax
  mov sdPosX, ecx
  shr eax, 16
  movsx ecx, ax
  mov sdPosY, ecx
  mov sdPosX, $32($invoke(CvsToLog, sdPosX))
  mov sdPosY, $32($invoke(CvsToLog, sdPosY))
  invoke CvsPush, dType, sdPosX, sdPosY, dButton, 0, FALSE
  ret
CvsPushMouse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsCreateBuffer
; Purpose:    Create (or resize) the back buffer. The old content is kept.
; Arguments:  Arg1, Arg2: Size in pixels.
; Return:     Nothing.

CvsCreateBuffer proc uses xbx xdi dDevW:DWORD, dDevH:DWORD
  local hWndDC:HDC, hNewDC:HDC, hNewBmp:HBITMAP, Rct:RECT

  .if dDevW == 0
    inc dDevW
  .endif
  .if dDevH == 0
    inc dDevH
  .endif
  mov hWndDC, $invoke(GetDC, hCvsWnd)
  mov hNewDC, $invoke(CreateCompatibleDC, hWndDC)
  mov hNewBmp, $invoke(CreateCompatibleBitmap, hWndDC, dDevW, dDevH)
  invoke ReleaseDC, hCvsWnd, hWndDC
  mov xbx, $invoke(SelectObject, hNewDC, hNewBmp)       ;xbx = Previous bitmap of the new DC
  invoke PatBlt, hNewDC, 0, 0, dDevW, dDevH, WHITENESS
  .if hCvsDC != 0
    ;Keep the content, release the old buffer
    invoke SetMapMode, hCvsDC, MM_TEXT
    invoke BitBlt, hNewDC, 0, 0, dCvsDevW, dCvsDevH, hCvsDC, 0, 0, SRCCOPY
    invoke SelectObject, hCvsDC, hCvsPrvFont
    invoke SelectObject, hCvsDC, hCvsPrvBmp
    invoke DeleteObject, hCvsBmp
    invoke DeleteDC, hCvsDC
  .endif
  m2m hCvsDC, hNewDC, xax
  m2m hCvsBmp, hNewBmp, xax
  mov hCvsPrvBmp, xbx
  m2m dCvsDevW, dDevW, eax
  m2m dCvsDevH, dDevH, eax
  invoke CvsSetMapping
  invoke SetBkMode, hCvsDC, TRANSPARENT
  invoke SetStretchBltMode, hCvsDC, HALFTONE
  invoke SetBrushOrgEx, hCvsDC, 0, 0, NULL
  mov hCvsPrvFont, $invoke(SelectObject, hCvsDC, hCvsFont)
  ret
CvsCreateBuffer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsEditTab
; Purpose:    Move the focus to the next (or previous with Shift) edit field.
; Arguments:  Arg1: Edit HANDLE.
; Return:     Nothing.

CvsEditTab proc uses xbx hEdit:HWND
  invoke GetDlgCtrlID, hEdit
  sub eax, CVS_EDIT_ID + 1                              ;0 based index
  mov ebx, eax
  invoke GetKeyState, VK_SHIFT
  .ifBitSet eax, BIT15
    .if ebx == 0
      mov ebx, dCvsEditCount
    .endif
    dec ebx
  .else
    inc ebx
    .if ebx >= dCvsEditCount
      xor ebx, ebx
    .endif
  .endif
  lea xax, hCvsEdits
  mov xcx, [xax + sizeof(HWND)*xbx]
  invoke SetFocus, xcx
  invoke SendMessage, xcx, EM_SETSEL, 0, -1
  ret
CvsEditTab endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsEditProc
; Purpose:    Subclass of the edit fields: Enter, Esc and Tab.
; Arguments:  Window procedure arguments.
; Return:     Depends on the message.

CvsEditProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local dID:DWORD

  .if uMsg == WM_KEYDOWN
    .if wParam == VK_RETURN
      invoke GetDlgCtrlID, hWnd
      sub eax, CVS_EDIT_ID
      mov dID, eax
      invoke CvsPush, CVSEV_EDIT, 0, 0, 0, dID, TRUE
      invoke SendMessage, hWnd, EM_SETSEL, 0, -1
      xor eax, eax
      ret
    .elseif wParam == VK_ESCAPE
      invoke CvsPush, CVSEV_KEYDOWN, 0, 0, 0, VK_ESCAPE, FALSE
      xor eax, eax
      ret
    .elseif wParam == VK_TAB
      invoke CvsEditTab, hWnd
      xor eax, eax
      ret
    .endif
  .elseif uMsg == WM_CHAR
    .if wParam == 13 || wParam == 27 || wParam == 9
      xor eax, eax                                      ;No beep
      ret
    .endif
  .endif
  invoke CallWindowProc, pCvsEditProc, hWnd, uMsg, wParam, lParam
  ret
CvsEditProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsWndProc
; Purpose:    Window procedure of the canvas. It only queues events, it never calls Lua.
; Arguments:  Window procedure arguments.
; Return:     Depends on the message.

CvsWndProc proc uses xbx hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, Pt:POINT, TME:TRACKMOUSEEVENT, dButton:DWORD, sdValue:SDWORD
  local sdPosX:SDWORD, sdPosY:SDWORD

  mov eax, uMsg
  .if eax == WM_PAINT
    invoke BeginPaint, hWnd, addr PS
    .if hCvsDC != 0
      invoke SetMapMode, hCvsDC, MM_TEXT
      invoke BitBlt, PS.hdc, 0, 0, dCvsDevW, dCvsDevH, hCvsDC, 0, 0, SRCCOPY
      invoke CvsSetMapping
    .endif
    invoke EndPaint, hWnd, addr PS
    xor eax, eax
    ret

  .elseif eax == WM_ERASEBKGND
    mov eax, 1
    ret

  .elseif eax == WM_LBUTTONDOWN || eax == WM_RBUTTONDOWN || eax == WM_MBUTTONDOWN
    mov dButton, 1
    .if eax == WM_RBUTTONDOWN
      mov dButton, 2
    .elseif eax == WM_MBUTTONDOWN
      mov dButton, 3
    .endif
    invoke SetFocus, hWnd                               ;An edit field loses the focus
    invoke CvsPushMouse, CVSEV_MOUSEDOWN, lParam, dButton
    xor eax, eax
    ret

  .elseif eax == WM_LBUTTONUP || eax == WM_RBUTTONUP || eax == WM_MBUTTONUP
    mov dButton, 1
    .if eax == WM_RBUTTONUP
      mov dButton, 2
    .elseif eax == WM_MBUTTONUP
      mov dButton, 3
    .endif
    invoke CvsPushMouse, CVSEV_MOUSEUP, lParam, dButton
    xor eax, eax
    ret

  .elseif eax == WM_LBUTTONDBLCLK || eax == WM_RBUTTONDBLCLK || eax == WM_MBUTTONDBLCLK
    mov dButton, 1
    .if eax == WM_RBUTTONDBLCLK
      mov dButton, 2
    .elseif eax == WM_MBUTTONDBLCLK
      mov dButton, 3
    .endif
    invoke CvsPushMouse, CVSEV_DBLCLICK, lParam, dButton
    xor eax, eax
    ret

  .elseif eax == WM_MOUSEMOVE
    .if dCvsTracking == FALSE
      mov TME.cbSize, sizeof(TRACKMOUSEEVENT)
      mov TME.dwFlags, TME_LEAVE
      m2m TME.hwndTrack, hWnd, xax
      mov TME.dwHoverTime, 0
      invoke TrackMouseEvent, addr TME
      mov dCvsTracking, TRUE
    .endif
    mov dButton, 0
    mov xax, wParam
    .ifBitSet eax, MK_LBUTTON
      BitSet dButton, 1
    .endif
    .ifBitSet eax, MK_RBUTTON
      BitSet dButton, 2
    .endif
    .ifBitSet eax, MK_MBUTTON
      BitSet dButton, 4
    .endif
    invoke CvsPushMouse, CVSEV_MOUSEMOVE, lParam, dButton
    xor eax, eax
    ret

  .elseif eax == WM_MOUSELEAVE
    mov dCvsTracking, FALSE
    invoke CvsPush, CVSEV_LEAVE, 0, 0, 0, 0, FALSE
    xor eax, eax
    ret

  .elseif eax == WM_GESTURE || eax == WM_GESTURENOTIFY
    invoke TouchCanvasMsg, hWnd, uMsg, wParam, lParam   ;ADE_Touch.inc
    .if eax == FALSE
      invoke DefWindowProc, hWnd, uMsg, wParam, lParam
    .else
      xor eax, eax
    .endif
    ret

  .elseif eax == WM_MOUSEWHEEL
    mov xax, wParam
    shr eax, 16
    movsx eax, ax
    mov sdValue, eax                                    ;Wheel delta (120 per notch)
    mov xax, lParam
    movsx ecx, ax
    mov Pt.x, ecx
    shr eax, 16
    movsx ecx, ax
    mov Pt.y, ecx
    invoke ScreenToClient, hWnd, addr Pt                ;lParam is in screen coordinates
    mov sdPosX, $32($invoke(CvsToLog, Pt.x))
    mov sdPosY, $32($invoke(CvsToLog, Pt.y))
    invoke CvsPush, CVSEV_WHEEL, sdPosX, sdPosY, 0, sdValue, FALSE
    xor eax, eax
    ret

  .elseif eax == WM_KEYDOWN || eax == WM_SYSKEYDOWN
    mov xax, wParam
    .if uMsg == WM_SYSKEYDOWN && eax == VK_F4
      invoke DefWindowProc, hWnd, uMsg, wParam, lParam  ;Alt+F4 => WM_CLOSE
      ret
    .endif
    mov sdValue, eax
    invoke CvsPush, CVSEV_KEYDOWN, 0, 0, 0, sdValue, FALSE
    xor eax, eax
    ret

  .elseif eax == WM_CHAR
    mov xax, wParam
    mov sdValue, eax
    invoke CvsPush, CVSEV_CHAR, 0, 0, 0, sdValue, FALSE
    xor eax, eax
    ret

  .elseif eax == WM_TIMER
    invoke CvsPush, CVSEV_TIMER, 0, 0, 0, 0, FALSE
    xor eax, eax
    ret

  .elseif eax == WM_CLOSE
    invoke CvsPush, CVSEV_CLOSE, 0, 0, 0, 0, FALSE      ;The script closes the canvas
    xor eax, eax
    ret

  .elseif eax == WM_SETCURSOR
    mov xax, lParam
    .if ax == HTCLIENT && hCvsCursor != 0
      invoke SetCursor, hCvsCursor
      mov eax, TRUE
      ret
    .endif

  .elseif eax == WM_SIZE
    .if dCvsResizable != FALSE && wParam != SIZE_MINIMIZED && hCvsDC != 0
      mov xax, lParam
      movzx ecx, ax
      mov sdPosX, ecx
      shr eax, 16
      movzx ecx, ax
      mov sdPosY, ecx
      invoke CvsCreateBuffer, sdPosX, sdPosY
      mov sdPosX, $32($invoke(CvsToLog, sdPosX))
      mov sdPosY, $32($invoke(CvsToLog, sdPosY))
      invoke CvsPush, CVSEV_RESIZE, sdPosX, sdPosY, 0, 0, FALSE
    .endif
    xor eax, eax
    ret

  .elseif eax == WM_COMMAND
    mov xax, wParam
    mov ecx, eax
    shr ecx, 16
    .if cx == EN_KILLFOCUS
      movzx eax, ax
      sub eax, CVS_EDIT_ID
      mov sdValue, eax
      invoke CvsPush, CVSEV_EDIT, 0, 0, 0, sdValue, FALSE
    .endif
    xor eax, eax
    ret
  .endif
  invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  ret
CvsWndProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsDestroy
; Purpose:    Close the canvas and release everything. Called by Canvas.Close and when the
;             script ends.
; Arguments:  None.
; Return:     Nothing.

CvsDestroy proc
  .if hCvsWnd != 0
    invoke KillTimer, hCvsWnd, CVS_TIMER_ID
    invoke GetCapture
    .if xax == hCvsWnd
      invoke ReleaseCapture
    .endif
    invoke EnableWindow, $ObjTmpl(Application).hWnd, TRUE  ;Before destroying: it gets activated
    invoke DestroyWindow, hCvsWnd
    mov hCvsWnd, 0
    ;The active Editor gets the focus back
    mov xax, $ObjTmpl(Application).pClientWnd
    invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    .if xax != 0
      invoke SetFocus, xax
    .endif
  .endif
  .if hCvsDC != 0
    invoke SelectObject, hCvsDC, hCvsPrvFont
    invoke SelectObject, hCvsDC, hCvsPrvBmp
    invoke DeleteObject, hCvsBmp
    invoke DeleteDC, hCvsDC
    mov hCvsDC, 0
  .endif
  .if hCvsFont != 0
    invoke DeleteObject, hCvsFont
    mov hCvsFont, 0
  .endif
  .if hCvsEditFont != 0
    invoke DeleteObject, hCvsEditFont
    mov hCvsEditFont, 0
  .endif
  mov dCvsCount, 0
  mov dCvsHead, 0
  mov dCvsEditCount, 0
  mov dCvsShown, FALSE
  mov dCvsTracking, FALSE
  ret
CvsDestroy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsCheck
; Purpose:    Raise a Lua error if the canvas is not open.
; Arguments:  Arg1: -> lua_State
; Return:     Nothing (no return if not open).

CvsCheck proc pLuaState:ptr lua_State
  .if hCvsWnd == 0
    invoke luaL_error, pLuaState, addr szCvsNotOpen     ;This proc does not return
  .endif
  ret
CvsCheck endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsShow
; Purpose:    Show the canvas the first time (after the script has drawn into it).
; Arguments:  None.
; Return:     Nothing.

CvsShow proc
  .if dCvsShown == FALSE && hCvsWnd != 0
    mov dCvsShown, TRUE
    invoke ShowWindow, hCvsWnd, SW_SHOW
    invoke SetForegroundWindow, hCvsWnd
    invoke SetFocus, hCvsWnd
  .endif
  ret
CvsShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CvsNewFont
; Purpose:    Create a font. The size is in 96 DPI units.
; Arguments:  Arg1: -> WIDE face name.
;             Arg2: Size (character height).
;             Arg3: Bold flag.
;             Arg4: Italic flag.
;             Arg5: TRUE => size in pixels of the screen (edit fields), FALSE => back buffer units.
; Return:     xax = HFONT.

CvsNewFont proc pFace:POINTER, dSize:DWORD, dBold:DWORD, dItalic:DWORD, dScale:DWORD
  local sdHeight:SDWORD, dWeight:DWORD

  mov eax, dSize
  .if dScale != FALSE
    mov eax, $32($invoke(MulDiv, dSize, dCvsDpi, 96))
  .endif
  neg eax
  mov sdHeight, eax
  mov dWeight, FW_NORMAL
  .if dBold != FALSE
    mov dWeight, FW_BOLD
  .endif
  invoke CreateFont, sdHeight, 0, 0, 0, dWeight, dItalic, 0, 0, DEFAULT_CHARSET, \
                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                     DEFAULT_PITCH, pFace
  ret
CvsNewFont endp

; ==================================================================================================
;    Lua functions
; ==================================================================================================

; Canvas.Open(title, w, h [, resizable])
CanvasOpen proc uses xbx xdi xsi pLuaState:ptr lua_State
  local WC:WNDCLASSEX, Rct:RECT, OwnRect:RECT, dStyle:DWORD
  local dCliW:DWORD, dCliH:DWORD, sdPosX:SDWORD, sdPosY:SDWORD, dWndW:DWORD, dWndH:DWORD

  invoke CvsDestroy                                     ;Only one canvas
  invoke luaL_checkinteger, pLuaState, 2
  mov dCliW, eax
  invoke luaL_checkinteger, pLuaState, 3
  mov dCliH, eax
  invoke lua_toboolean, pLuaState, 4
  mov dCvsResizable, eax
  invoke ScriptGetWide, pLuaState, 1                    ;Title, MemFree below
  mov xsi, xax

  .if dCvsClassReady == FALSE
    invoke MemZero, addr WC, sizeof(WNDCLASSEX)
    mov WC.cbSize, sizeof(WNDCLASSEX)
    mov WC.style, CS_DBLCLKS
    mov xax, offset CvsWndProc
    mov WC.lpfnWndProc, xax
    m2m WC.hInstance, hInstance, xax
    mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
    mov xax, offset szCvsClass
    mov WC.lpszClassName, xax
    invoke RegisterClassEx, addr WC
    mov dCvsClassReady, TRUE
  .endif

  m2m dCvsDpi, dAdeDpi, eax                             ;DPI of ADE (ADE_Dpi.inc)

  ;Window size for the requested client size, centered on the main window
  mov dStyle, WS_OVERLAPPED or WS_CAPTION or WS_SYSMENU or WS_CLIPCHILDREN
  .if dCvsResizable != FALSE
    or dStyle, WS_THICKFRAME or WS_MAXIMIZEBOX
  .endif
  mov Rct.left, 0
  mov Rct.top, 0
  mov Rct.right, $32($invoke(MulDiv, dCliW, dCvsDpi, 96))
  mov Rct.bottom, $32($invoke(MulDiv, dCliH, dCvsDpi, 96))
  invoke AdjustWindowRectEx, addr Rct, dStyle, FALSE, 0
  mov eax, Rct.right
  sub eax, Rct.left
  mov dWndW, eax
  mov eax, Rct.bottom
  sub eax, Rct.top
  mov dWndH, eax
  invoke GetWindowRect, $ObjTmpl(Application).hWnd, addr OwnRect
  mov eax, OwnRect.right
  sub eax, OwnRect.left
  sub eax, dWndW
  sar eax, 1
  add eax, OwnRect.left
  mov sdPosX, eax
  mov eax, OwnRect.bottom
  sub eax, OwnRect.top
  sub eax, dWndH
  sar eax, 1
  add eax, OwnRect.top
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov sdPosY, eax

  mov hCvsCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  mov dCvsCount, 0
  mov dCvsHead, 0
  mov dCvsEditCount, 0
  mov dCvsTracking, FALSE
  mov dCvsShown, FALSE
  mov hCvsFont, $invoke(CvsNewFont, $OfsCStr("Segoe UI"), 12, FALSE, FALSE, FALSE)
  mov hCvsEditFont, $invoke(CvsNewFont, $OfsCStr("Segoe UI"), 12, FALSE, FALSE, TRUE)

  invoke CreateWindowEx, 0, offset szCvsClass, xsi, dStyle, sdPosX, sdPosY, dWndW, dWndH, \
                         $ObjTmpl(Application).hWnd, NULL, hInstance, NULL
  mov hCvsWnd, xax
  MemFree xsi
  .if hCvsWnd == 0
    invoke DeleteObject, hCvsFont
    invoke DeleteObject, hCvsEditFont
    mov hCvsFont, 0
    mov hCvsEditFont, 0
    invoke luaL_error, pLuaState, addr szCvsNotOpen     ;This proc does not return
  .endif
  invoke GetClientRect, hCvsWnd, addr Rct
  invoke CvsCreateBuffer, Rct.right, Rct.bottom
  invoke EnableWindow, $ObjTmpl(Application).hWnd, FALSE   ;Modal
  xor eax, eax
  ret
CanvasOpen endp

; Canvas.Close()
CanvasClose proc pLuaState:ptr lua_State
  ANNOTATION use:pLuaState
  invoke CvsDestroy
  xor eax, eax
  ret
CanvasClose endp

; Canvas.IsOpen() -> boolean
CanvasIsOpen proc pLuaState:ptr lua_State
  xor eax, eax
  .if hCvsWnd != 0
    inc eax
  .endif
  invoke lua_pushboolean, pLuaState, eax
  mov eax, 1
  ret
CanvasIsOpen endp

; Canvas.Update(): show what was drawn
CanvasUpdate proc pLuaState:ptr lua_State
  invoke CvsCheck, pLuaState
  invoke InvalidateRect, hCvsWnd, NULL, FALSE
  invoke CvsShow
  invoke UpdateWindow, hCvsWnd
  xor eax, eax
  ret
CanvasUpdate endp

; Canvas.WaitEvent([ms]) -> event table or nil (timeout)
CanvasWaitEvent proc uses xbx xdi xsi pLuaState:ptr lua_State
  local MsgInfo:MSG, dStart:DWORD, dTimeout:DWORD, dWait:DWORD, Ev:CVSEVENT, cText[8]:CHRA
  local wChar:WORD, dLen:DWORD

  invoke luaL_optinteger, pLuaState, 1, -1
  mov dTimeout, eax
  invoke CvsShow
  mov dStart, $32($invoke(GetTickCount))
  .while TRUE
    .if dCvsCount != 0
      ;Pop the oldest event
      mov eax, dCvsHead
      imul eax, eax, sizeof(CVSEVENT)
      lea xsi, CvsQueue
      add xsi, xax
      invoke MemClone, addr Ev, xsi, sizeof(CVSEVENT)
      mov eax, dCvsHead
      inc eax
      and eax, CVS_QUEUE_SIZE - 1
      mov dCvsHead, eax
      dec dCvsCount
      jmp @@Return
    .endif
    .if hCvsWnd == 0
      jmp @@Closed
    .endif
    .ifBitSet $ObjTmpl(Application).ScriptHost.dFlags, CVS_STOP_FLAG
      jmp @@Closed                                      ;The script is being stopped
    .endif
    ;Wait for messages
    mov dWait, INFINITE
    .if dTimeout != -1
      invoke GetTickCount
      sub eax, dStart
      .if eax >= dTimeout
        invoke lua_pushnil, pLuaState                   ;Timeout
        mov eax, 1
        ret
      .endif
      mov ecx, dTimeout
      sub ecx, eax
      mov dWait, ecx
    .endif
    invoke MsgWaitForMultipleObjectsEx, 0, NULL, dWait, QS_ALLINPUT, MWMO_INPUTAVAILABLE
    .while TRUE
      invoke PeekMessage, addr MsgInfo, 0, 0, 0, PM_REMOVE
      .break .if eax == 0
      .if MsgInfo.message == WM_QUIT
        invoke PostQuitMessage, DWORD ptr MsgInfo.wParam             ;For the main message loop
        jmp @@Closed
      .endif
      invoke TranslateMessage, addr MsgInfo
      invoke DispatchMessage, addr MsgInfo
    .endw
  .endw

@@Closed:
  invoke MemZero, addr Ev, sizeof(CVSEVENT)
  mov Ev.dType, CVSEV_CLOSE

@@Return:
  mov xbx, pLuaState
  invoke lua_createtable, xbx, 0, 10
  mov eax, Ev.dType
  lea xcx, CvsTypeNames
  mov xax, [xcx + sizeof(POINTER)*xax]
  invoke lua_pushstring, xbx, xax
  invoke lua_setfield, xbx, -2, $OfsCStrA("type")
  CvsPushInt xbx, Ev.sdPosX
  invoke lua_setfield, xbx, -2, $OfsCStrA("x")
  CvsPushInt xbx, Ev.sdPosY
  invoke lua_setfield, xbx, -2, $OfsCStrA("y")
  .if Ev.dType == CVSEV_MOUSEMOVE
    CvsPushInt xbx, Ev.dButton
    invoke lua_setfield, xbx, -2, $OfsCStrA("buttons")
  .else
    CvsPushInt xbx, Ev.dButton
    invoke lua_setfield, xbx, -2, $OfsCStrA("button")
  .endif
  mov eax, Ev.dType
  .if eax == CVSEV_KEYDOWN
    CvsPushInt xbx, Ev.sdValue
    invoke lua_setfield, xbx, -2, $OfsCStrA("key")
  .elseif eax == CVSEV_CHAR
    CvsPushInt xbx, Ev.sdValue
    invoke lua_setfield, xbx, -2, $OfsCStrA("code")
    mov eax, Ev.sdValue
    mov wChar, ax
    invoke WideCharToMultiByte, CP_UTF8, 0, addr wChar, 1, addr cText, lengthof cText, NULL, NULL
    mov dLen, eax
    mov eax, dLen
    invoke lua_pushlstring, xbx, addr cText, xax
    invoke lua_setfield, xbx, -2, $OfsCStrA("text")
  .elseif eax == CVSEV_WHEEL
    CvsPushInt xbx, Ev.sdValue
    invoke lua_setfield, xbx, -2, $OfsCStrA("delta")
  .elseif eax == CVSEV_EDIT
    CvsPushInt xbx, Ev.sdValue
    invoke lua_setfield, xbx, -2, $OfsCStrA("id")
    xor eax, eax
    .ifBitSet Ev.dMods, BIT03
      inc eax
    .endif
    invoke lua_pushboolean, xbx, eax
    invoke lua_setfield, xbx, -2, $OfsCStrA("enter")
  .elseif eax == CVSEV_PAN
    CvsPushInt xbx, Ev.sdValue
    invoke lua_setfield, xbx, -2, $OfsCStrA("dx")
    CvsPushInt xbx, Ev.dButton
    invoke lua_setfield, xbx, -2, $OfsCStrA("dy")
  .elseif eax == CVSEV_ZOOM
    CvsPushInt xbx, Ev.sdValue
    invoke lua_setfield, xbx, -2, $OfsCStrA("permille")
  .elseif eax == CVSEV_RESIZE
    CvsPushInt xbx, Ev.sdPosX
    invoke lua_setfield, xbx, -2, $OfsCStrA("w")
    CvsPushInt xbx, Ev.sdPosY
    invoke lua_setfield, xbx, -2, $OfsCStrA("h")
  .endif
  mov eax, Ev.dMods
  and eax, BIT00
  invoke lua_pushboolean, xbx, eax
  invoke lua_setfield, xbx, -2, $OfsCStrA("ctrl")
  mov eax, Ev.dMods
  and eax, BIT01
  invoke lua_pushboolean, xbx, eax
  invoke lua_setfield, xbx, -2, $OfsCStrA("shift")
  mov eax, Ev.dMods
  and eax, BIT02
  invoke lua_pushboolean, xbx, eax
  invoke lua_setfield, xbx, -2, $OfsCStrA("alt")
  mov eax, 1
  ret
CanvasWaitEvent endp

; Canvas.SetTimer(ms): 0 stops the timer
CanvasSetTimer proc pLuaState:ptr lua_State
  local dMs:DWORD

  invoke CvsCheck, pLuaState
  invoke luaL_checkinteger, pLuaState, 1
  mov dMs, eax
  invoke KillTimer, hCvsWnd, CVS_TIMER_ID
  .if dMs != 0
    invoke SetTimer, hCvsWnd, CVS_TIMER_ID, dMs, NULL
  .endif
  xor eax, eax
  ret
CanvasSetTimer endp

; Canvas.SetTitle(text)
CanvasSetTitle proc uses xbx pLuaState:ptr lua_State
  invoke CvsCheck, pLuaState
  invoke ScriptGetWide, pLuaState, 1
  mov xbx, xax
  invoke SetWindowText, hCvsWnd, xbx
  MemFree xbx
  xor eax, eax
  ret
CanvasSetTitle endp

; Canvas.Size() -> w, h (96 DPI units)
CanvasSize proc pLuaState:ptr lua_State
  local Rct:RECT

  invoke CvsCheck, pLuaState
  invoke GetClientRect, hCvsWnd, addr Rct
  mov Rct.right, $32($invoke(CvsToLog, Rct.right))
  mov Rct.bottom, $32($invoke(CvsToLog, Rct.bottom))
  CvsPushInt pLuaState, Rct.right
  CvsPushInt pLuaState, Rct.bottom
  mov eax, 2
  ret
CanvasSize endp

; Canvas.GetDpi() -> dpi of the screen (96 = 100 %)
CanvasGetDpi proc pLuaState:ptr lua_State
  mov eax, dCvsDpi
  .if eax == 0
    mov eax, dAdeDpi                                    ;DPI of ADE (ADE_Dpi.inc)
  .endif
  invoke lua_pushinteger, pLuaState, xax
  mov eax, 1
  ret
CanvasGetDpi endp

; Canvas.Cursor(name): "arrow", "hand", "cross", "ibeam", "wait", "size", "sizewe", "sizens"
CanvasCursor proc uses xbx pLuaState:ptr lua_State
  invoke CvsCheck, pLuaState
  invoke luaL_checklstring, pLuaState, 1, NULL
  mov xbx, xax
  invoke StrICompA, xbx, $OfsCStrA("hand")
  .if eax == 0
    mov xdx, IDC_HAND
    jmp @@Set
  .endif
  invoke StrICompA, xbx, $OfsCStrA("cross")
  .if eax == 0
    mov xdx, IDC_CROSS
    jmp @@Set
  .endif
  invoke StrICompA, xbx, $OfsCStrA("ibeam")
  .if eax == 0
    mov xdx, IDC_IBEAM
    jmp @@Set
  .endif
  invoke StrICompA, xbx, $OfsCStrA("wait")
  .if eax == 0
    mov xdx, IDC_WAIT
    jmp @@Set
  .endif
  invoke StrICompA, xbx, $OfsCStrA("size")
  .if eax == 0
    mov xdx, IDC_SIZEALL
    jmp @@Set
  .endif
  invoke StrICompA, xbx, $OfsCStrA("sizewe")
  .if eax == 0
    mov xdx, IDC_SIZEWE
    jmp @@Set
  .endif
  invoke StrICompA, xbx, $OfsCStrA("sizens")
  .if eax == 0
    mov xdx, IDC_SIZENS
    jmp @@Set
  .endif
  mov xdx, IDC_ARROW
@@Set:
  mov xbx, xdx
  mov hCvsCursor, $invoke(LoadCursor, 0, xbx)
  invoke SetCursor, hCvsCursor
  xor eax, eax
  ret
CanvasCursor endp

; Canvas.Capture(on): mouse events also outside of the canvas (dragging)
CanvasCapture proc pLuaState:ptr lua_State
  invoke CvsCheck, pLuaState
  invoke lua_toboolean, pLuaState, 1
  .if eax != FALSE
    invoke SetCapture, hCvsWnd
  .else
    invoke GetCapture
    .if xax == hCvsWnd
      invoke ReleaseCapture
    .endif
  .endif
  xor eax, eax
  ret
CanvasCapture endp

; Canvas.Clear(color)
CanvasClear proc pLuaState:ptr lua_State
  local hBrush:HBRUSH, Rct:RECT, dColor:DWORD

  invoke CvsCheck, pLuaState
  invoke luaL_checkinteger, pLuaState, 1
  mov dColor, $32($invoke(CvsColor, eax))
  mov hBrush, $invoke(CreateSolidBrush, dColor)
  invoke SetMapMode, hCvsDC, MM_TEXT
  mov Rct.left, 0
  mov Rct.top, 0
  m2m Rct.right, dCvsDevW, eax
  m2m Rct.bottom, dCvsDevH, eax
  invoke FillRect, hCvsDC, addr Rct, hBrush
  invoke CvsSetMapping
  invoke DeleteObject, hBrush
  xor eax, eax
  ret
CanvasClear endp

; Reads x, y, w, h from the arguments 1..4 into a RECT (right/bottom = x + w, y + h)
CvsArgRect proc pLuaState:ptr lua_State, pRect:ptr RECT, dFirst:DWORD
  local sdVal:SDWORD

  invoke luaL_checkinteger, pLuaState, dFirst
  mov xcx, pRect
  mov [xcx].RECT.left, eax
  mov eax, dFirst
  inc eax
  mov sdVal, eax
  invoke luaL_checkinteger, pLuaState, sdVal
  mov xcx, pRect
  mov [xcx].RECT.top, eax
  inc sdVal
  invoke luaL_checkinteger, pLuaState, sdVal
  mov xcx, pRect
  add eax, [xcx].RECT.left
  mov [xcx].RECT.right, eax
  inc sdVal
  invoke luaL_checkinteger, pLuaState, sdVal
  mov xcx, pRect
  add eax, [xcx].RECT.top
  mov [xcx].RECT.bottom, eax
  ret
CvsArgRect endp

; Canvas.FillRect(x, y, w, h, color)
CanvasFillRect proc pLuaState:ptr lua_State
  local Rct:RECT, hBrush:HBRUSH, dColor:DWORD

  invoke CvsCheck, pLuaState
  invoke CvsArgRect, pLuaState, addr Rct, 1
  invoke luaL_checkinteger, pLuaState, 5
  mov dColor, $32($invoke(CvsColor, eax))
  mov hBrush, $invoke(CreateSolidBrush, dColor)
  invoke FillRect, hCvsDC, addr Rct, hBrush
  invoke DeleteObject, hBrush
  xor eax, eax
  ret
CanvasFillRect endp

; Pen of color argument dArg (-1 => no pen) and width argument dArg + 1 (default 1)
CvsArgPen proc pLuaState:ptr lua_State, dArg:DWORD
  local dColor:DWORD, dWidth:DWORD, dNext:DWORD

  invoke luaL_checkinteger, pLuaState, dArg
  .if SDWORD ptr eax < 0
    invoke GetStockObject, NULL_PEN
    ret
  .endif
  mov dColor, $32($invoke(CvsColor, eax))
  mov eax, dArg
  inc eax
  mov dNext, eax
  invoke luaL_optinteger, pLuaState, dNext, 1
  mov dWidth, eax
  invoke CreatePen, PS_SOLID, dWidth, dColor
  ret
CvsArgPen endp

; Canvas.Rect(x, y, w, h, color [, width])
CanvasRect proc uses xbx pLuaState:ptr lua_State
  local Rct:RECT, hPrvPen:HPEN, hPrvBrush:HBRUSH

  invoke CvsCheck, pLuaState
  invoke CvsArgRect, pLuaState, addr Rct, 1
  mov xbx, $invoke(CvsArgPen, pLuaState, 5)
  mov hPrvPen, $invoke(SelectObject, hCvsDC, xbx)
  mov hPrvBrush, $invoke(SelectObject, hCvsDC, $invoke(GetStockObject, NULL_BRUSH))
  invoke Rectangle, hCvsDC, Rct.left, Rct.top, Rct.right, Rct.bottom
  invoke SelectObject, hCvsDC, hPrvBrush
  invoke SelectObject, hCvsDC, hPrvPen
  invoke DeleteObject, xbx                              ;Stock objects are ignored
  xor eax, eax
  ret
CanvasRect endp

; Canvas.Line(x1, y1, x2, y2, color [, width])
CanvasLine proc uses xbx pLuaState:ptr lua_State
  local sdX1:SDWORD, sdY1:SDWORD, sdX2:SDWORD, sdY2:SDWORD, hPrvPen:HPEN

  invoke CvsCheck, pLuaState
  invoke luaL_checkinteger, pLuaState, 1
  mov sdX1, eax
  invoke luaL_checkinteger, pLuaState, 2
  mov sdY1, eax
  invoke luaL_checkinteger, pLuaState, 3
  mov sdX2, eax
  invoke luaL_checkinteger, pLuaState, 4
  mov sdY2, eax
  mov xbx, $invoke(CvsArgPen, pLuaState, 5)
  mov hPrvPen, $invoke(SelectObject, hCvsDC, xbx)
  invoke MoveToEx, hCvsDC, sdX1, sdY1, NULL
  invoke LineTo, hCvsDC, sdX2, sdY2
  invoke SelectObject, hCvsDC, hPrvPen
  invoke DeleteObject, xbx
  xor eax, eax
  ret
CanvasLine endp

; Canvas.Ellipse(x, y, w, h, color [, fill [, width]]): color -1 => no outline, fill nil => hollow
CanvasEllipse proc uses xbx xdi pLuaState:ptr lua_State
  local Rct:RECT, hPrvPen:HPEN, hPrvBrush:HBRUSH, dFill:DWORD, dWidth:DWORD, dColor:DWORD

  invoke CvsCheck, pLuaState
  invoke CvsArgRect, pLuaState, addr Rct, 1
  invoke luaL_optinteger, pLuaState, 7, 1
  mov dWidth, eax
  invoke luaL_checkinteger, pLuaState, 5
  .if SDWORD ptr eax < 0
    mov xbx, $invoke(GetStockObject, NULL_PEN)
  .else
    mov dColor, $32($invoke(CvsColor, eax))
    mov xbx, $invoke(CreatePen, PS_SOLID, dWidth, dColor)
  .endif
  invoke lua_type, pLuaState, 6
  .if eax == LUA_TNUMBER
    invoke luaL_checkinteger, pLuaState, 6
    mov dFill, $32($invoke(CvsColor, eax))
    mov xdi, $invoke(CreateSolidBrush, dFill)
  .else
    mov xdi, $invoke(GetStockObject, NULL_BRUSH)
  .endif
  mov hPrvPen, $invoke(SelectObject, hCvsDC, xbx)
  mov hPrvBrush, $invoke(SelectObject, hCvsDC, xdi)
  invoke Ellipse, hCvsDC, Rct.left, Rct.top, Rct.right, Rct.bottom
  invoke SelectObject, hCvsDC, hPrvBrush
  invoke SelectObject, hCvsDC, hPrvPen
  invoke DeleteObject, xbx
  invoke DeleteObject, xdi
  xor eax, eax
  ret
CanvasEllipse endp

; Canvas.Gradient(x, y, w, h, color1, color2 [, vertical])
CanvasGradient proc pLuaState:ptr lua_State
  local Rct:RECT, Vtx[2]:TRIVERTEX, GRct:GRADIENT_RECT, dC1:DWORD, dC2:DWORD, dMode:DWORD

  invoke CvsCheck, pLuaState
  invoke CvsArgRect, pLuaState, addr Rct, 1
  invoke luaL_checkinteger, pLuaState, 5
  mov dC1, eax
  invoke luaL_checkinteger, pLuaState, 6
  mov dC2, eax
  mov dMode, GRADIENT_FILL_RECT_H
  invoke lua_toboolean, pLuaState, 7
  .if eax != FALSE
    mov dMode, GRADIENT_FILL_RECT_V
  .endif
  ;0xRRGGBB => COLOR16 (value * 256)
  m2m Vtx[0].x, Rct.left, eax
  m2m Vtx[0].y, Rct.top, eax
  mov eax, dC1
  shr eax, 8
  and eax, 0FF00h
  mov Vtx[0].Red, ax
  mov eax, dC1
  and eax, 0FF00h
  mov Vtx[0].Green, ax
  mov eax, dC1
  shl eax, 8
  and eax, 0FF00h
  mov Vtx[0].Blue, ax
  mov Vtx[0].Alpha, 0
  m2m Vtx[sizeof(TRIVERTEX)].x, Rct.right, eax
  m2m Vtx[sizeof(TRIVERTEX)].y, Rct.bottom, eax
  mov eax, dC2
  shr eax, 8
  and eax, 0FF00h
  mov Vtx[sizeof(TRIVERTEX)].Red, ax
  mov eax, dC2
  and eax, 0FF00h
  mov Vtx[sizeof(TRIVERTEX)].Green, ax
  mov eax, dC2
  shl eax, 8
  and eax, 0FF00h
  mov Vtx[sizeof(TRIVERTEX)].Blue, ax
  mov Vtx[sizeof(TRIVERTEX)].Alpha, 0
  mov GRct.UpperLeft, 0
  mov GRct.LowerRight, 1
  invoke GradientFill, hCvsDC, addr Vtx, 2, addr GRct, 1, dMode
  xor eax, eax
  ret
CanvasGradient endp

; Canvas.Font(name, size [, bold [, italic]])
CanvasFont proc uses xbx pLuaState:ptr lua_State
  local dSize:DWORD, dBold:DWORD, dItalic:DWORD, hNew:HFONT

  invoke CvsCheck, pLuaState
  invoke luaL_checkinteger, pLuaState, 2
  mov dSize, eax
  invoke lua_toboolean, pLuaState, 3
  mov dBold, eax
  invoke lua_toboolean, pLuaState, 4
  mov dItalic, eax
  invoke ScriptGetWide, pLuaState, 1
  mov xbx, xax
  mov hNew, $invoke(CvsNewFont, xbx, dSize, dBold, dItalic, FALSE)
  MemFree xbx
  .if hNew != 0
    invoke SelectObject, hCvsDC, hNew
    invoke DeleteObject, hCvsFont
    m2m hCvsFont, hNew, xax
  .endif
  xor eax, eax
  ret
CanvasFont endp

; Canvas.TextSize(text) -> w, h (96 DPI units)
CanvasTextSize proc uses xbx pLuaState:ptr lua_State
  local Sz:SIZE_, dLen:DWORD

  invoke CvsCheck, pLuaState
  invoke ScriptGetWide, pLuaState, 1
  mov xbx, xax
  invoke StrLength, xbx
  mov dLen, eax
  invoke GetTextExtentPoint32, hCvsDC, xbx, dLen, addr Sz
  MemFree xbx
  CvsPushInt pLuaState, Sz.cx_
  CvsPushInt pLuaState, Sz.cy
  mov eax, 2
  ret
CanvasTextSize endp

; Canvas.Text(x, y, w, h, text, color [, align]): align "l" (default), "c", "r"; w <= 0 => no box
CanvasText proc uses xbx xdi pLuaState:ptr lua_State
  local Rct:RECT, dFlags:DWORD, dColor:DWORD

  invoke CvsCheck, pLuaState
  invoke CvsArgRect, pLuaState, addr Rct, 1
  invoke luaL_checkinteger, pLuaState, 6
  mov dColor, $32($invoke(CvsColor, eax))
  mov dFlags, DT_NOPREFIX or DT_LEFT
  invoke luaL_optlstring, pLuaState, 7, $OfsCStrA("l"), NULL
  movzx eax, BYTE ptr [xax]
  or eax, 20h
  .if eax == "c"
    mov dFlags, DT_NOPREFIX or DT_CENTER
  .elseif eax == "r"
    mov dFlags, DT_NOPREFIX or DT_RIGHT
  .endif
  invoke ScriptGetWide, pLuaState, 5
  mov xbx, xax
  invoke StrLScan, xbx, 10                              ;Several lines?
  .if xax != NULL
    or dFlags, DT_WORDBREAK
  .else
    or dFlags, DT_SINGLELINE or DT_VCENTER
  .endif
  mov eax, Rct.right
  .if SDWORD ptr eax <= Rct.left                        ;No box: text at x, y
    or dFlags, DT_NOCLIP
    and dFlags, not DT_VCENTER
  .endif
  invoke SetTextColor, hCvsDC, dColor
  invoke DrawText, hCvsDC, xbx, -1, addr Rct, dFlags
  MemFree xbx
  xor eax, eax
  ret
CanvasText endp

; Canvas.Pixels(x, y, w, h, tPixels [, sw, sh]): sw * sh colors 0xRRGGBB, rows top down,
;   stretched to w * h
CanvasPixels proc uses xbx xdi xsi pLuaState:ptr lua_State
  local Rct:RECT, dSrcW:DWORD, dSrcH:DWORD, dCount:DWORD, dIndex:DWORD, xIndex:XWORD
  local BMI:BITMAPINFOHEADER, dDstW:DWORD, dDstH:DWORD

  invoke CvsCheck, pLuaState
  invoke CvsArgRect, pLuaState, addr Rct, 1
  invoke luaL_checktype, pLuaState, 5, LUA_TTABLE
  mov eax, Rct.right
  sub eax, Rct.left
  mov dDstW, eax
  mov eax, Rct.bottom
  sub eax, Rct.top
  mov dDstH, eax
  CvsOptInt pLuaState, 6, dDstW
  mov dSrcW, eax
  CvsOptInt pLuaState, 7, dDstH
  mov dSrcH, eax
  .if SDWORD ptr dSrcW <= 0 || SDWORD ptr dSrcH <= 0
    xor eax, eax
    ret
  .endif
  mov eax, dSrcW
  mul dSrcH
  mov dCount, eax
  shl eax, 2
  MemAlloc eax
  .if xax == NULL
    invoke luaL_error, pLuaState, addr szOutOfMemory    ;This proc does not return
  .endif
  mov xdi, xax
  ;0x00RRGGBB as DWORD = B, G, R, 0 in memory = a 32 bit DIB pixel
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    inc eax
    mov xIndex, xax
    invoke lua_rawgeti, pLuaState, 5, xIndex
    invoke lua_tointegerx, pLuaState, -1, NULL
    mov ecx, dIndex
    and eax, 00FFFFFFh
    mov [xdi + sizeof(DWORD)*xcx], eax
    invoke lua_settop, pLuaState, -2
    inc dIndex
  .endw
  invoke MemZero, addr BMI, sizeof(BITMAPINFOHEADER)
  mov BMI.biSize, sizeof(BITMAPINFOHEADER)
  m2m BMI.biWidth, dSrcW, eax
  mov eax, dSrcH
  neg eax                                               ;Top down
  mov BMI.biHeight, eax
  mov BMI.biPlanes, 1
  mov BMI.biBitCount, 32
  mov BMI.biCompression, BI_RGB
  invoke StretchDIBits, hCvsDC, Rct.left, Rct.top, dDstW, dDstH, 0, 0, dSrcW, dSrcH, \
                        xdi, addr BMI, DIB_RGB_COLORS, SRCCOPY
  MemFree xdi
  xor eax, eax
  ret
CanvasPixels endp

; Canvas.Screen(sx, sy, sw, sh, x, y, w, h): draw a part of the screen (magnifier)
CanvasScreen proc pLuaState:ptr lua_State
  local Src:RECT, Dst:RECT, hScrDC:HDC, dSrcW:DWORD, dSrcH:DWORD, dDstW:DWORD, dDstH:DWORD

  invoke CvsCheck, pLuaState
  invoke CvsArgRect, pLuaState, addr Src, 1
  invoke CvsArgRect, pLuaState, addr Dst, 5
  mov eax, Src.right
  sub eax, Src.left
  mov dSrcW, eax
  mov eax, Src.bottom
  sub eax, Src.top
  mov dSrcH, eax
  mov eax, Dst.right
  sub eax, Dst.left
  mov dDstW, eax
  mov eax, Dst.bottom
  sub eax, Dst.top
  mov dDstH, eax
  mov hScrDC, $invoke(GetDC, NULL)
  invoke SetStretchBltMode, hCvsDC, COLORONCOLOR        ;Sharp pixels
  invoke StretchBlt, hCvsDC, Dst.left, Dst.top, dDstW, dDstH, hScrDC, Src.left, Src.top, \
                     dSrcW, dSrcH, SRCCOPY or CAPTUREBLT
  invoke SetStretchBltMode, hCvsDC, HALFTONE
  invoke SetBrushOrgEx, hCvsDC, 0, 0, NULL
  invoke ReleaseDC, NULL, hScrDC
  xor eax, eax
  ret
CanvasScreen endp

; Canvas.GetScreenPixel(x, y) -> 0xRRGGBB
CanvasGetScreenPixel proc pLuaState:ptr lua_State
  local hScrDC:HDC, sdPosX:SDWORD, sdPosY:SDWORD, dColor:DWORD

  invoke luaL_checkinteger, pLuaState, 1
  mov sdPosX, eax
  invoke luaL_checkinteger, pLuaState, 2
  mov sdPosY, eax
  mov hScrDC, $invoke(GetDC, NULL)
  invoke GetPixel, hScrDC, sdPosX, sdPosY
  mov dColor, eax
  invoke ReleaseDC, NULL, hScrDC
  mov eax, dColor
  .if eax == CLR_INVALID
    xor eax, eax
  .endif
  invoke CvsColor, eax                                  ;COLORREF <=> 0xRRGGBB is the same swap
  invoke lua_pushinteger, pLuaState, xax
  mov eax, 1
  ret
CanvasGetScreenPixel endp

; Canvas.GetCursorPos() -> x, y (screen pixels)
CanvasGetCursorPos proc pLuaState:ptr lua_State
  local Pt:POINT

  invoke GetCursorPos, addr Pt
  CvsPushInt pLuaState, Pt.x
  CvsPushInt pLuaState, Pt.y
  mov eax, 2
  ret
CanvasGetCursorPos endp

; Canvas.Edit(x, y, w, h [, text]) -> id
CanvasEdit proc uses xbx xdi pLuaState:ptr lua_State
  local Rct:RECT, dCliW:DWORD, dCliH:DWORD, dID:DWORD, sdPosX:SDWORD, sdPosY:SDWORD

  invoke CvsCheck, pLuaState
  .if dCvsEditCount >= CVS_MAX_EDITS
    invoke luaL_error, pLuaState, addr szCvsTooMany     ;This proc does not return
  .endif
  invoke CvsArgRect, pLuaState, addr Rct, 1
  ;96 DPI units => pixels (child windows are not scaled)
  mov sdPosX, $32($invoke(MulDiv, Rct.left, dCvsDpi, 96))
  mov sdPosY, $32($invoke(MulDiv, Rct.top, dCvsDpi, 96))
  mov eax, Rct.right
  sub eax, Rct.left
  mov dCliW, eax
  mov dCliW, $32($invoke(MulDiv, dCliW, dCvsDpi, 96))
  mov eax, Rct.bottom
  sub eax, Rct.top
  mov dCliH, eax
  mov dCliH, $32($invoke(MulDiv, dCliH, dCvsDpi, 96))
  mov eax, dCvsEditCount
  inc eax
  mov dID, eax
  add eax, CVS_EDIT_ID
  mov xdi, xax                                          ;Control ID
  invoke CreateWindowEx, WS_EX_CLIENTEDGE, $OfsCStr("Edit"), NULL, \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or ES_AUTOHSCROLL, \
                         sdPosX, sdPosY, dCliW, dCliH, hCvsWnd, xdi, hInstance, NULL
  mov xbx, xax
  .if xbx == 0
    invoke luaL_error, pLuaState, addr szCvsTooMany     ;This proc does not return
  .endif
  mov eax, dCvsEditCount
  lea xcx, hCvsEdits
  mov [xcx + sizeof(HWND)*xax], xbx
  inc dCvsEditCount
  invoke SendMessage, xbx, WM_SETFONT, hCvsEditFont, FALSE
  invoke SetWindowLongPtr, xbx, GWLP_WNDPROC, offset CvsEditProc
  mov pCvsEditProc, xax                                 ;Same class => same original procedure
  invoke lua_type, pLuaState, 5
  .if eax == LUA_TSTRING
    invoke ScriptGetWide, pLuaState, 5
    mov xdi, xax
    invoke SetWindowText, xbx, xdi
    MemFree xdi
  .endif
  CvsPushInt pLuaState, dID
  mov eax, 1
  ret
CanvasEdit endp

; Edit HANDLE of the id in argument 1 (Lua error if invalid)
CvsArgEdit proc pLuaState:ptr lua_State
  invoke CvsCheck, pLuaState
  invoke luaL_checkinteger, pLuaState, 1
  .if eax == 0 || eax > dCvsEditCount
    invoke luaL_error, pLuaState, addr szCvsBadEdit     ;This proc does not return
  .endif
  dec eax
  lea xcx, hCvsEdits
  mov xax, [xcx + sizeof(HWND)*xax]
  ret
CvsArgEdit endp

; Canvas.GetText(id) -> text
CanvasGetText proc uses xbx xdi pLuaState:ptr lua_State
  local dLen:DWORD

  invoke CvsArgEdit, pLuaState
  mov xbx, xax
  invoke GetWindowTextLength, xbx
  inc eax
  mov dLen, eax
  shl eax, 1
  MemAlloc eax
  .if xax == NULL
    invoke luaL_error, pLuaState, addr szOutOfMemory    ;This proc does not return
  .endif
  mov xdi, xax
  invoke GetWindowText, xbx, xdi, dLen
  invoke ScriptPushWide, pLuaState, xdi
  MemFree xdi
  mov eax, 1
  ret
CanvasGetText endp

; Canvas.SetText(id, text)
CanvasSetText proc uses xbx xdi pLuaState:ptr lua_State
  invoke CvsArgEdit, pLuaState
  mov xbx, xax
  invoke ScriptGetWide, pLuaState, 2
  mov xdi, xax
  invoke SetWindowText, xbx, xdi
  MemFree xdi
  xor eax, eax
  ret
CanvasSetText endp

; Canvas.Focus(id): 0 => the canvas itself
CanvasFocus proc pLuaState:ptr lua_State
  invoke CvsCheck, pLuaState
  invoke luaL_checkinteger, pLuaState, 1
  .if eax == 0
    invoke SetFocus, hCvsWnd
  .else
    invoke CvsArgEdit, pLuaState
    mov xcx, xax
    invoke SetFocus, xcx
  .endif
  xor eax, eax
  ret
CanvasFocus endp
