; ==================================================================================================
; Title:      FlipBox.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support for FlipBox objects for Splitter controls.
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             DPI: the FlipBox lives on the desktop, so the ScrollBar control would draw its arrows
;               in the DPI of the primary monitor. The 2 buttons are now painted by the object
;               itself (OnPaint) with the scrollbar theme of the splitter DPI (OpenThemeDataForDpi)
;               and fill the whole window. Fallback: OpenThemeData, then DrawFrameControl.
; ==================================================================================================


;FlipBox button IDs
FBB_BACK            equ   BIT00
FBB_FRWD            equ   BIT01
FBB_BOTH            equ   FBB_BACK or FBB_FRWD

;FlipBox flags
FBF_BACK_ENABLED    equ   FBB_BACK
FBF_FRWD_ENABLED    equ   FBB_FRWD
FBF_BOTH_ENABLED    equ   FBF_BACK_ENABLED or FBF_FRWD_ENABLED
FBF_VERTICAL        equ   0
FBF_HORIZONTAL      equ   BIT02


;FlipBox parent notification flags
FBN_BACK_PRESSED    equ   FBB_BACK                      ;Only FBN_BACK_PRESSED, FBN_FRWD_PRESSED
FBN_FRWD_PRESSED    equ   FBB_FRWD                      ;  or none at the same time
FBN_SHFT_PRESSED    equ   BIT02                         ;SHIFT key pressed
FBN_CTRL_PRESSED    equ   BIT03                         ;CONTROL key pressed
FBN_HIDE_CTRL       equ   BIT04                         ;Hide the FlipBox

DEF_FLIPBOX struc
  xCtlID          XWORD     ?                           ;Contol ID
  dFlags          DWORD     ?                           ;FBF_VERTICAL, FBF_HORIZONTAL
DEF_FLIPBOX ends
PDEF_FLIPBOX typedef ptr DEF_FLIPBOX


; --------------------------------------------------------------------------------------------------
; Object:     FlipBox
; Purpose:    Implement a FlipBox GDI object. Based on a subclassed ScrollBar.

Object FlipBox, FlipBoxID, WinControl
  VirtualMethod     CaptureMouse,   DWORD
  RedefineMethod    Done
  VirtualMethod     EnableButton,   DWORD
  RedefineMethod    Init,           POINTER, HWND, PDEF_FLIPBOX
  RedefineMethod    Load,           $ObjPtr(Stream), PDESER_INFO
  RedefineMethod    Store,          $ObjPtr(Stream)
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnMouseMove,    WM_MOUSEMOVE
  VirtualEvent      OnLButtonDown,  WM_LBUTTONDOWN, WM_LBUTTONDBLCLK
  VirtualEvent      OnPaint,        WM_PAINT
  VirtualEvent      OnEraseBkgnd,   WM_ERASEBKGND

  DefineVariable    dFlags,         DWORD,    FBF_VERTICAL
  DefineVariable    dHotBtn,        DWORD,    0       ;FBB_BACK, FBB_FRWD or 0
  DefineVariable    hParent,        HWND,     0
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Dynamic access to GetDpiForWindow (user32) and the theme API (uxtheme).

FbGetDpiForWindowProc       typedef proto :HWND
PFbGetDpiForWindowProc      typedef ptr FbGetDpiForWindowProc
FbOpenThemeDataProc         typedef proto :HWND, :POINTER
PFbOpenThemeDataProc        typedef ptr FbOpenThemeDataProc
FbOpenThemeDataForDpiProc   typedef proto :HWND, :POINTER, :DWORD
PFbOpenThemeDataForDpiProc  typedef ptr FbOpenThemeDataForDpiProc
FbCloseThemeDataProc        typedef proto :HANDLE
PFbCloseThemeDataProc       typedef ptr FbCloseThemeDataProc
FbDrawThemeBackgroundProc   typedef proto :HANDLE, :HDC, :DWORD, :DWORD, :ptr RECT, :ptr RECT
PFbDrawThemeBackgroundProc  typedef ptr FbDrawThemeBackgroundProc

FB_SBP_ARROWBTN             equ   1                     ;= SBP_ARROWBTN, vsstyle.inc not needed

.data
FbApi_dLoaded               DWORD                       FALSE
FbApi_pGetDpiForWindow      PFbGetDpiForWindowProc      NULL
FbApi_pOpenThemeData        PFbOpenThemeDataProc        NULL
FbApi_pOpenThemeDataForDpi  PFbOpenThemeDataForDpiProc  NULL
FbApi_pCloseThemeData       PFbCloseThemeDataProc       NULL
FbApi_pDrawThemeBackground  PFbDrawThemeBackgroundProc  NULL
;GetProcAddress always expects ANSI strings
szFbGetDpiForWindow         db "GetDpiForWindow", 0
szFbOpenThemeData           db "OpenThemeData", 0
szFbOpenThemeDataForDpi     db "OpenThemeDataForDpi", 0
szFbCloseThemeData          db "CloseThemeData", 0
szFbDrawThemeBackground     db "DrawThemeBackground", 0
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  FlipBoxApiLoad
; Purpose:    Load the dynamic API pointers once.
; Arguments:  None.
; Return:     Nothing.

FlipBoxApiLoad proc uses xbx
  .if FbApi_dLoaded == FALSE
    mov FbApi_dLoaded, TRUE
    invoke GetModuleHandle, $OfsCStr("user32.dll")
    .if xax != 0
      invoke GetProcAddress, xax, addr szFbGetDpiForWindow
      mov FbApi_pGetDpiForWindow, xax
    .endif
    invoke GetModuleHandle, $OfsCStr("uxtheme.dll")
    .if xax == 0
      invoke LoadLibrary, $OfsCStr("uxtheme.dll")
    .endif
    .if xax != 0
      mov xbx, xax
      invoke GetProcAddress, xbx, addr szFbOpenThemeData
      mov FbApi_pOpenThemeData, xax
      invoke GetProcAddress, xbx, addr szFbOpenThemeDataForDpi
      mov FbApi_pOpenThemeDataForDpi, xax
      invoke GetProcAddress, xbx, addr szFbCloseThemeData
      mov FbApi_pCloseThemeData, xax
      invoke GetProcAddress, xbx, addr szFbDrawThemeBackground
      mov FbApi_pDrawThemeBackground, xax
      .if FbApi_pCloseThemeData == NULL || FbApi_pDrawThemeBackground == NULL
        mov FbApi_pOpenThemeData, NULL                  ;Incomplete => classic drawing
        mov FbApi_pOpenThemeDataForDpi, NULL
      .endif
    .endif
  .endif
  ret
FlipBoxApiLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FlipBoxDrawBtn
; Purpose:    Draw one arrow button of the FlipBox.
; Arguments:  Arg1: DC HANDLE.
;             Arg2: Theme HANDLE or 0 (classic drawing).
;             Arg3: -> Button RECT.
;             Arg4: Arrow: 0 = up, 1 = down, 2 = left, 3 = right.
;             Arg5: State: 0 = normal, 1 = hot, 3 = disabled.
; Return:     Nothing.

FlipBoxDrawBtn proc hDC:HDC, hTheme:HANDLE, pRect:ptr RECT, dArrow:DWORD, dState:DWORD
  .if hTheme != 0
    ;ABS_UPNORMAL = 1, ABS_DOWNNORMAL = 5, ABS_LEFTNORMAL = 9, ABS_RIGHTNORMAL = 13
    mov eax, dArrow
    shl eax, 2
    add eax, dState
    inc eax
    invoke FbApi_pDrawThemeBackground, hTheme, hDC, FB_SBP_ARROWBTN, eax, pRect, NULL
  .else
    mov eax, dArrow                                     ;DFCS_SCROLLUP = 0 ... DFCS_SCROLLRIGHT = 3
    .if dState == 3
      or eax, DFCS_INACTIVE
    .elseif dState == 1
      or eax, DFCS_HOT
    .endif
    invoke DrawFrameControl, hDC, pRect, DFC_SCROLL, eax
  .endif
  ret
FlipBoxDrawBtn endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FlipBoxHitTest
; Purpose:    Return the button under the cursor.
; Arguments:  Arg1: -> FlipBox.
; Return:     eax = FBB_BACK, FBB_FRWD or 0 (outside).

FlipBoxHitTest proc uses xsi pFlipBox:POINTER
  local WndRect:RECT, CursorPos:POINT

  mov xsi, pFlipBox
  invoke GetWindowRect, [xsi].$Obj(FlipBox).hWnd, addr WndRect
  invoke GetCursorPos, addr CursorPos
  invoke PtInRect, addr WndRect, CursorPos
  .if eax != FALSE
    .ifBitSet [xsi].$Obj(FlipBox).dFlags, FBF_HORIZONTAL
      mov eax, WndRect.right
      add eax, WndRect.left
      sar eax, 1                                        ;Middle
      mov ecx, CursorPos.x
    .else
      mov eax, WndRect.bottom
      add eax, WndRect.top
      sar eax, 1                                        ;Middle
      mov ecx, CursorPos.y
    .endif
    .if SDWORD ptr eax > SDWORD ptr ecx                 ;Same rule as OnLButtonDown
      mov eax, FBB_BACK
    .else
      mov eax, FBB_FRWD
    .endif
    ret
  .endif
  xor eax, eax
  ret
FlipBoxHitTest endp

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.CaptureMouse
; Purpose:    Sets the mouse capture.
; Arguments:  Arg1: Action = TRUE/FALSE.
; Return:     Nothing.

Method FlipBox.CaptureMouse,, dAction:DWORD
  SetObject xcx
  .if dAction == FALSE
    invoke ReleaseCapture
  .else
    invoke SetCapture, [xcx].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.Done
; Purpose:    Finalize the FlipBox object.
; Arguments:  None.
; Return:     Nothing.

Method FlipBox.Done, uses xsi
  SetObject xsi
  Unsubclass FlipBox                                ;Uses xsi
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.EnableButton
; Purpose:    Enables or disables a button of the FlipBox.
; Arguments:  Arg1: Button flags (FBB_xxx).
; Return:     Nothing.

Method FlipBox.EnableButton, uses xsi, dBtnState:DWORD
;  DbgText "FlipBox.EnableButton"
  SetObject xsi
  ;The buttons are painted by OnPaint, the ScrollBar arrows are no longer used
  and [xsi].dFlags, not FBF_BOTH_ENABLED
  mov eax, dBtnState
  and eax, FBF_BOTH_ENABLED
  or [xsi].dFlags, eax
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.Init
; Purpose:    Initialize the FlipBox object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_FLIPBOX initialization structure.
; Return:     Nothing.

Method FlipBox.Init, uses xbx xdi xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_FLIPBOX
  local SysSize:POINT

  SetObject xsi
  m2m [xsi].hParent, hParent, xax
  mov SysSize.x, $32($invoke(GetSystemMetrics, SM_CXHSCROLL))     ;Get ScrollBar system metrics
  mov SysSize.y, $32($invoke(GetSystemMetrics, SM_CYHSCROLL))

  mov xdi, $invoke(GetDesktopWindow)

  mov xbx, pDefStruc
  assume xbx:PDEF_FLIPBOX
  mov edx, [xbx].dFlags
  or [xsi].dFlags, edx
  .ifBitSet [xsi].dFlags, FBF_HORIZONTAL
    shl SysSize.x, 1
    mov eax, WS_CHILD
  .else
    shl SysSize.y, 1
    mov eax, WS_CHILD or SBS_VERT
  .endif

  invoke CreateWindowEx, WS_EX_TOOLWINDOW, $OfsCStr("ScrollBar"), NULL, eax, \
                         0, 0, SysSize.x, SysSize.y, \
                         xdi, [xbx].xCtlID, hInstance, 0
  assume xbx:NOTHING
  ACall xsi.Init, pOwner, xax
  Subclass FlipBox                             ;Uses xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.Load
; Purpose:    Load and initialize the Splitter instance from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

Method FlipBox.Load, uses xbx xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo                   ;Load pSelf, ..., hWnd
  mov xcx, pDeserInfo                                   ;WinPrimer returns the previous hWnd
  mov xbx, [xcx].DESER_INFO.pDesLUT
  OCall xbx::DesLUT.Insert, xax, [xsi].hWnd

  mov [xsi].dFlags, $32($OCall(pStream::Stream.BinRead32))
  OCall pStream::Stream.BinReadX                       ;Previous hParent
  OCall xbx::DesLUT.Find, xax
  .if eax == OBJ_OK
    mov [xsi].hParent, xcx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.Store
; Purpose:    Store the streamable instance in a stream object. Descendant objects should redefine
;             this method and store new members.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method FlipBox.Store, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream                              ;Store pSelf, ..., hWnd

  OCall pStream::Stream.BinWrite32, [xsi].dFlags
  OCall pStream::Stream.BinWriteX, [xsi].hParent
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax: Zero if handled.

Method FlipBox.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local CursorPos:POINT, WndRect:RECT, NotifHdr:NMHDR

;  DbgText "FlipBox.OnLButtonDown"
  SetObject xsi
  invoke GetCursorPos, addr CursorPos
  invoke GetWindowRect, [xsi].hWnd, addr WndRect
  .ifBitSet [xsi].dFlags, FBF_HORIZONTAL
    mov eax, WndRect.right
    add eax, WndRect.left
    shr eax, 1
    .if eax > CursorPos.x
      mov edx, FBN_BACK_PRESSED
      test [xsi].dFlags, FBF_BACK_ENABLED
    .else
      mov edx, FBN_FRWD_PRESSED
      test [xsi].dFlags, FBF_FRWD_ENABLED
    .endif
  .else
    mov eax, WndRect.bottom
    add eax, WndRect.top
    shr eax, 1
    .if eax > CursorPos.y
      mov edx, FBN_BACK_PRESSED
      test [xsi].dFlags, FBF_BACK_ENABLED
    .else
      mov edx, FBN_FRWD_PRESSED
      test [xsi].dFlags, FBF_FRWD_ENABLED
    .endif
  .endif
  .if !ZERO?
    mov NotifHdr.code, edx
    .ifBitSet wParam, MK_SHIFT
      BitSet NotifHdr.code, FBN_SHFT_PRESSED
    .endif
    .ifBitSet wParam, MK_CONTROL
      BitSet NotifHdr.code, FBN_CTRL_PRESSED
    .endif
    mrm NotifHdr.hwndFrom, [xsi].hWnd, xax
    invoke GetMenu, xax
    mov NotifHdr.idFrom, xax
    OCall xsi.CaptureMouse, FALSE
    invoke SendMessage, [xsi].hParent, WM_NOTIFY, NotifHdr.idFrom, addr NotifHdr
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax: Zero if handled.

Method FlipBox.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  local WndRect:RECT, CursorPos:POINT, NotifHdr:NMHDR

;  DbgText "FlipBox.OnMouseMove"
  SetObject xsi
  invoke GetWindowRect, [xsi].hWnd, addr WndRect
  invoke GetCursorPos, addr CursorPos
  invoke PtInRect, addr WndRect, CursorPos
  .if eax == FALSE
    ;Mouse left the FlipBox control
    OCall xsi.CaptureMouse, FALSE
    mrm NotifHdr.hwndFrom, [xsi].hWnd, xax
    invoke GetMenu, xax
    mov NotifHdr.idFrom, xax
    mov NotifHdr.code, FBN_HIDE_CTRL
    invoke SendMessage, [xsi].hParent, WM_NOTIFY, NotifHdr.idFrom, addr NotifHdr
    xor eax, eax
  .else
    ;Hot tracking of the buttons (the ScrollBar would draw in the wrong DPI)
    invoke FlipBoxHitTest, xsi
    .if eax != [xsi].dHotBtn
      mov [xsi].dHotBtn, eax
      invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
    .endif
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.OnEraseBkgnd
; Purpose:    Event procedure for WM_ERASEBKGND message. OnPaint covers the whole window.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method FlipBox.OnEraseBkgnd,, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.OnPaint
; Purpose:    Event procedure for WM_PAINT message. Draws the 2 arrow buttons in the DPI of the
;             parent (splitter) window. Each button gets one half of the window.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method FlipBox.OnPaint, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, BackRect:RECT, FrwdRect:RECT, hTheme:HANDLE, dDpi:DWORD
  local dArrowBack:DWORD, dStateBack:DWORD, dStateFrwd:DWORD

  ANNOTATION use:wParam lParam
  SetObject xsi
  invoke FlipBoxApiLoad
  invoke BeginPaint, [xsi].hWnd, addr PS

  ;Button rectangles
  invoke GetClientRect, [xsi].hWnd, addr BackRect
  invoke CopyRect, addr FrwdRect, addr BackRect
  .ifBitSet [xsi].dFlags, FBF_HORIZONTAL
    mov eax, BackRect.right
    shr eax, 1
    mov BackRect.right, eax
    mov FrwdRect.left, eax
    mov dArrowBack, 2                                   ;Left / right
  .else
    mov eax, BackRect.bottom
    shr eax, 1
    mov BackRect.bottom, eax
    mov FrwdRect.top, eax
    mov dArrowBack, 0                                   ;Up / down
  .endif

  ;Button states
  invoke FlipBoxHitTest, xsi
  mov [xsi].dHotBtn, eax
  mov dStateBack, 0
  mov dStateFrwd, 0
  .ifBitClr [xsi].dFlags, FBF_BACK_ENABLED
    mov dStateBack, 3
  .elseif [xsi].dHotBtn == FBB_BACK
    mov dStateBack, 1
  .endif
  .ifBitClr [xsi].dFlags, FBF_FRWD_ENABLED
    mov dStateFrwd, 3
  .elseif [xsi].dHotBtn == FBB_FRWD
    mov dStateFrwd, 1
  .endif

  ;Scrollbar theme in the DPI of the splitter
  mov dDpi, 0
  .if FbApi_pGetDpiForWindow != NULL && [xsi].hParent != 0
    invoke FbApi_pGetDpiForWindow, [xsi].hParent
    mov dDpi, eax
  .endif
  mov hTheme, 0
  .if FbApi_pOpenThemeDataForDpi != NULL && dDpi != 0
    invoke FbApi_pOpenThemeDataForDpi, [xsi].hWnd, $OfsCStrW("SCROLLBAR"), dDpi
    mov hTheme, xax
  .endif
  .if hTheme == 0 && FbApi_pOpenThemeData != NULL
    invoke FbApi_pOpenThemeData, [xsi].hWnd, $OfsCStrW("SCROLLBAR")
    mov hTheme, xax
  .endif

  ;Background (theme parts may be partially transparent)
  invoke GetClientRect, [xsi].hWnd, addr PS.rcPaint
  invoke FillRect, PS.hdc, addr PS.rcPaint, $invoke(GetSysColorBrush, COLOR_BTNFACE)

  invoke FlipBoxDrawBtn, PS.hdc, hTheme, addr BackRect, dArrowBack, dStateBack
  mov eax, dArrowBack
  inc eax
  invoke FlipBoxDrawBtn, PS.hdc, hTheme, addr FrwdRect, eax, dStateFrwd

  .if hTheme != 0
    invoke FbApi_pCloseThemeData, hTheme
  .endif
  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlipBox.WndProc
; Purpose:    Processing of window messages. Before invoking it, the window must be subclassed.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the msg ID.
; Note:       Window HANDLE is passed in pSelf (hidden argument).

Method FlipBox.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg,, "FlipBox"
  GetSubclassingInst FlipBox, pSelf
  OCall xax::FlipBox.Dispatch, pSelf, uMsg, wParam, lParam
MethodEnd

endif
