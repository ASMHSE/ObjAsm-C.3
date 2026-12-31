; ==================================================================================================
; Title:      DebugCenter_ChildFrame.inc
; Author:     G. Friedrich
; Version:    See DebugCenter.asm
; Purpose:    ObjAsm DebugCenter: frame, caption and scrollbars of the MDI children with NeoUX.
; Notes:      - DcChildFrame paints the caption inside of the client area. It is attached to a MDI child
;               with a subclass procedure, which passes only the messages of the frame. The content of
;               the child begins below it, see DbgMdiChild.GetContent.
;             - A maximized child has no caption. Its buttons are at the right end of the toolbars, see
;               DcMdiButtons.
;             - DcView is an empty child window for the content. NeoScrollBars are placed beside it.
; ==================================================================================================


DcChildFrameID      equ   0
DCF_SUBCLASS_ID     equ   3
DCF_BAR             equ   16                            ;Width of a NeoScrollBar, 96 DPI
DCF_BORDER          equ   4                             ;Width of the sizing border, 96 DPI
DCF_WM_DRAWCAPTION  equ   0AEh                          ;Undocumented: Windows paints its own caption
DCF_WM_DRAWFRAME    equ   0AFh

Object DcChildFrame, DcChildFrameID, NeoWindow
  RedefineMethod    DefProc,        DWORD, WPARAM, LPARAM
  StaticMethod      PaintBorder
  StaticMethod      QuietProc,      DWORD, WPARAM, LPARAM
  StaticMethod      StateUpdate
ObjectEnd

CStr szDcViewClass, "OAC_DcView"
wDcNoTheme  CHRW  0                                     ;Empty string: no visual style

.code
; --------------------------------------------------------------------------------------------------
; Method:     DcChildFrame.DefProc
; Purpose:    Default processing of a window message: the MDI child.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result, depends on the message.

Method DcChildFrame.DefProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke DefSubclassProc, [xcx].hWnd, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DcChildFrame.QuietProc
; Purpose:    Default processing of WM_SETTEXT and WM_SETICON. Windows paints its own caption at once,
;             but not if the window seems to be hidden.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result, depends on the message.

Method DcChildFrame.QuietProc, uses xbx xdi xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($invoke(GetWindowLongPtr, [xsi].hWnd, GWL_STYLE))
  .ifBitSet ebx, WS_VISIBLE
    mov eax, ebx
    and eax, not WS_VISIBLE
    invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
  .endif
  invoke DefSubclassProc, [xsi].hWnd, uMsg, wParam, lParam
  mov xdi, xax
  .ifBitSet ebx, WS_VISIBLE
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
    or eax, WS_VISIBLE
    invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
    OCall xsi.InvalidateCaption
  .endif
  mov xax, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DcChildFrame.PaintBorder
; Purpose:    Paint the left, right and lower border. The upper line or stripe is a part of the caption,
;             which ends at the client area. It is continued here up to both corners.
; Arguments:  None.
; Return:     Nothing.

Method DcChildFrame.PaintBorder, uses xbx xdi xsi
  local WRect:RECT, Rct:RECT, hDC:HDC, sdBorder:SDWORD, dLine:COLORREF, dFace:COLORREF
  local dTopColor:COLORREF, sdTopHeight:SDWORD

  SetObject xsi
  invoke IsIconic, [xsi].hWnd
  .if eax == FALSE
    invoke IsZoomed, [xsi].hWnd
  .endif
  .if eax == FALSE
    mov sdBorder, $32($invoke(DpiScale, DCF_BORDER, [xsi].dDpi))
    mov dFace, $32($OCall(xsi.GetColor, NTC_WINDOW))
    mov eax, [xsi].dWndState
    and eax, NWS_ACTIVE
    OCall [xsi].pTheme::NeoTheme.GetBorderColor, eax
    .if eax == CLR_INVALID
      OCall xsi.GetColor, NTC_BORDER
    .endif
    mov dLine, eax
    mov dTopColor, eax
    mov sdTopHeight, 1
    mov xdx, [xsi].pTheme
    .if ([xsi].dWndState & NWS_ACTIVE) && ([xdx].$Obj(NeoTheme).dState & NTS_STRIPE)
      mov sdTopHeight, $32($OCall(xsi.Scale, NEO_CAPTION_STRIPE))
      mov dTopColor, $32($OCall(xsi.GetColor, NTC_ACCENT))
    .endif
    invoke GetWindowRect, [xsi].hWnd, addr WRect
    mov eax, WRect.left
    sub WRect.right, eax
    mov eax, WRect.top
    sub WRect.bottom, eax                               ;Width and height
    mov hDC, $invoke(GetWindowDC, [xsi].hWnd)
    .if xax != 0
      mov xdi, $invoke(GetStockObject, DC_BRUSH)
      xor ebx, ebx
      .while ebx < 6
        m2z Rct.left
        m2z Rct.top
        m2m Rct.right, WRect.right, eax
        m2m Rct.bottom, WRect.bottom, eax
        mov ecx, sdBorder
        .if ebx >= 3
          mov ecx, 1
        .endif
        .if ebx == 0 || ebx == 3
          mov Rct.right, ecx
        .elseif ebx == 1 || ebx == 4
          mov eax, WRect.right
          sub eax, ecx
          mov Rct.left, eax
        .else
          mov eax, WRect.bottom
          sub eax, ecx
          mov Rct.top, eax
        .endif
        mov eax, dFace
        .if ebx >= 3
          mov eax, dLine
        .endif
        invoke SetDCBrushColor, hDC, eax
        invoke FillRect, hDC, addr Rct, xdi
        inc ebx
      .endw

      ;Upper corners
      invoke SetDCBrushColor, hDC, dTopColor
      m2z Rct.left
      m2z Rct.top
      m2m Rct.right, sdBorder, eax
      m2m Rct.bottom, sdTopHeight, eax
      invoke FillRect, hDC, addr Rct, xdi
      mov eax, WRect.right
      mov Rct.right, eax
      sub eax, sdBorder
      mov Rct.left, eax
      invoke FillRect, hDC, addr Rct, xdi
      invoke ReleaseDC, [xsi].hWnd, hDC
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DcChildFrame.StateUpdate
; Purpose:    Calculate the caption for the state and the DPI of the window. A maximized child has none.
; Arguments:  None.
; Return:     Nothing.

Method DcChildFrame.StateUpdate, uses xsi
  SetObject xsi
  m2m [xsi].dDpi, $ObjTmpl(Application).dDpi, eax
  invoke IsZoomed, [xsi].hWnd
  .if eax != FALSE
    BitClr [xsi].dWndState, NWS_FRAME
    m2z [xsi].dCaptionHeight
  .else
    BitSet [xsi].dWndState, NWS_FRAME
  .endif
  OCall xsi.SetCaptionBar, 0                            ;Updates the layout
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  DcChildFrameProc
; Purpose:    Subclass procedure of a MDI child.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
;             Arg5: Subclass ID.
;             Arg6: -> DcChildFrame.
; Return:     xax = Result, depends on the message.

DcChildFrameProc proc uses xbx xdi xsi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, xID:XWORD, pFrame:POINTER
  ANNOTATION use:xID

  mov xsi, pFrame
  mov edi, uMsg
  .if edi == WM_NCCALCSIZE
    invoke IsZoomed, hWnd
    .if eax != FALSE
      invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    .else
      invoke IsIconic, hWnd
      .if eax == FALSE
        invoke DpiScale, DCF_BORDER, $ObjTmpl(Application).dDpi
        mov xcx, lParam                                 ;The first member is always the client RECT
        add [xcx].RECT.left, eax
        sub [xcx].RECT.right, eax
        sub [xcx].RECT.bottom, eax
      .endif
      xor eax, eax
    .endif
  .elseif edi == WM_NCPAINT
    invoke IsZoomed, hWnd
    .if eax != FALSE
      invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    .else
      OCall xsi::DcChildFrame.PaintBorder
      xor eax, eax
    .endif
  .elseif edi == DCF_WM_DRAWCAPTION || edi == DCF_WM_DRAWFRAME
    xor eax, eax
  .elseif edi == WM_NCHITTEST
    OCall xsi::DcChildFrame.OnNcHitTest, wParam, lParam
  .elseif edi == WM_NCACTIVATE
    .ifBitSet [xsi].$Obj(DcChildFrame).dWndState, NWS_FRAME
      OCall xsi::DcChildFrame.OnNcActivate, wParam, lParam
      mov xbx, xax
      OCall xsi::DcChildFrame.PaintBorder
      mov xax, xbx
    .else                                               ;Maximized: keep the state for later
      BitClr [xsi].$Obj(DcChildFrame).dWndState, NWS_ACTIVE
      .if wParam != FALSE
        BitSet [xsi].$Obj(DcChildFrame).dWndState, NWS_ACTIVE
      .endif
      invoke DefSubclassProc, hWnd, uMsg, wParam, -1
    .endif
  .elseif edi == WM_NCMOUSEMOVE
    OCall xsi::DcChildFrame.OnNcMouseMove, wParam, lParam
  .elseif edi == WM_NCMOUSELEAVE
    OCall xsi::DcChildFrame.OnNcMouseLeave, wParam, lParam
  .elseif edi == WM_NCLBUTTONDOWN
    OCall xsi::DcChildFrame.OnNcLButtonDown, wParam, lParam
  .elseif edi == WM_NCLBUTTONDBLCLK
    OCall xsi::DcChildFrame.OnNcLButtonDbl, wParam, lParam
  .elseif edi == WM_NCLBUTTONUP
    OCall xsi::DcChildFrame.OnNcLButtonUp, wParam, lParam
  .elseif edi == WM_NCRBUTTONDOWN
    OCall xsi::DcChildFrame.OnNcRButtonDown, wParam, lParam
  .elseif edi == WM_NCRBUTTONUP && (wParam == HTCAPTION || wParam == HTSYSMENU)
    OCall xsi::DcChildFrame.OnContextMenu, hWnd, lParam
  .elseif edi == WM_SETTEXT || edi == WM_SETICON
    OCall xsi::DcChildFrame.QuietProc, uMsg, wParam, lParam
  .elseif edi == WM_ERASEBKGND
    mov eax, TRUE
  .elseif edi == WM_PAINT
    OCall xsi::DcChildFrame.OnPaint, wParam, lParam
  .elseif edi == WM_PRINTCLIENT
    OCall xsi::DcChildFrame.OnPrintClient, wParam, lParam
  .elseif edi == WM_SYSCOMMAND
    ;The minimize button of a minimized window restores it
    mov xax, wParam
    and eax, 0FFF0h
    .if eax == SC_MINIMIZE
      invoke IsIconic, hWnd
      .if eax != FALSE
        mov wParam, SC_RESTORE
      .endif
    .endif
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  .elseif edi == WM_SIZE
    OCall xsi::DcChildFrame.StateUpdate
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  .elseif edi == WM_WINDOWPOSCHANGED
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    mov xbx, xax
    invoke IsZoomed, hWnd
    .if eax != FALSE
      mov eax, TRUE
    .endif
    .if eax != $ObjTmpl(Application).dMdiButtons
      invoke PostMessage, $ObjTmpl(Application).hWnd, WM_DC_MDIBUTTONS, 0, 0
    .endif
    mov xax, xbx
  .elseif edi == WM_NCDESTROY
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    mov xbx, xax
    invoke RemoveWindowSubclass, hWnd, offset DcChildFrameProc, DCF_SUBCLASS_ID
    Destroy xsi
    invoke PostMessage, $ObjTmpl(Application).hWnd, WM_DC_MDIBUTTONS, 0, 0
    mov xax, xbx
  .else
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  .endif
  ret
DcChildFrameProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DcChildFrameAttach
; Purpose:    Give a MDI child the caption of a NeoWindow.
; Arguments:  Arg1: Window HANDLE.
; Return:     xax -> DcChildFrame or NULL.

DcChildFrameAttach proc uses xsi hWnd:HWND
  mov xsi, $New(DcChildFrame)
  .if xsi != NULL
    OCall xsi::DcChildFrame.Init, NULL, hWnd
    OCall xsi::DcChildFrame.SetTheme, NULL
    invoke GetWindowLongPtr, hWnd, GWL_STYLE
    or eax, WS_CLIPCHILDREN
    invoke SetWindowLongPtr, hWnd, GWL_STYLE, xax
    ;The visual style of Windows cuts off the upper corners of a MDI child with a window region
    invoke SetWindowTheme, hWnd, offset wDcNoTheme, offset wDcNoTheme
    invoke SetWindowRgn, hWnd, NULL, FALSE
    invoke SetWindowSubclass, hWnd, offset DcChildFrameProc, DCF_SUBCLASS_ID, xsi
    OCall xsi::DcChildFrame.StateUpdate
    invoke SetWindowPos, hWnd, NULL, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                         SWP_NOACTIVATE or SWP_FRAMECHANGED
  .endif
  mov xax, xsi
  ret
DcChildFrameAttach endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DcViewProc
; Purpose:    Window procedure of the view, a child window with the content of a MDI child. The painting
;             and the mouse belong to the MDI child.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     xax = Result, depends on the message.

DcViewProc proc uses xbx xdi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, hParent:HWND

  mov hParent, $invoke(GetParent, hWnd)
  .if uMsg == WM_PAINT
    invoke BeginPaint, hWnd, addr PS
    mov xbx, $invoke(SendMessage, hParent, WM_GETOBJECTINSTANCE, 0, 0)
    .if xbx != NULL
      OCall xbx::DbgMdiChild.PaintView, PS.hdc
    .endif
    invoke EndPaint, hWnd, addr PS
    xor eax, eax
  .elseif uMsg == WM_ERASEBKGND
    mov eax, TRUE
  .elseif uMsg == WM_LBUTTONDOWN || uMsg == WM_RBUTTONDOWN || uMsg == WM_RBUTTONUP || uMsg == WM_NOTIFY
    .if uMsg == WM_LBUTTONDOWN
      mov xdi, $invoke(GetParent, hParent)
      invoke SendMessage, xdi, WM_MDIACTIVATE, hParent, 0
    .endif
    invoke SendMessage, hParent, uMsg, wParam, lParam
  .else
    invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  .endif
  ret
DcViewProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DcViewStartup
; Purpose:    Register the class of the view.
; Arguments:  None.
; Return:     Nothing.

DcViewStartup proc
  local WC:WNDCLASSEX

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof(WNDCLASSEX)
  c2m WC.lpfnWndProc, offset DcViewProc, xax
  m2m WC.hInstance, hInstance, xax
  c2m WC.lpszClassName, offset szDcViewClass, xax
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  invoke RegisterClassEx, addr WC
  ret
DcViewStartup endp

; ==================================================================================================
;    DbgMdiChild implementation: content and scrollbars
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.FrameInit
; Purpose:    Add the caption.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChild.FrameInit, uses xsi
  SetObject xsi
  mov [xsi].pChildFrame, $invoke(DcChildFrameAttach, [xsi].hWnd)
  OCall xsi.FrameRefresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.FrameRefresh
; Purpose:    Calculate the caption and place the content again.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChild.FrameRefresh, uses xbx xsi
  local CRect:RECT

  SetObject xsi
  .if [xsi].pChildFrame != NULL
    OCall [xsi].pChildFrame::DcChildFrame.StateUpdate
  .endif
  invoke IsIconic, [xsi].hWnd
  .if eax == FALSE
    mov ebx, SIZE_RESTORED
    invoke IsZoomed, [xsi].hWnd
    .if eax != FALSE
      mov ebx, SIZE_MAXIMIZED
    .endif
    invoke GetClientRect, [xsi].hWnd, addr CRect
    mov eax, CRect.bottom
    shl eax, 16
    or eax, CRect.right
    invoke SendMessage, [xsi].hWnd, WM_SIZE, ebx, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.GetContent
; Purpose:    Get the client area below the caption.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method DbgMdiChild.GetContent, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  mov xax, [xsi].pChildFrame
  .if xax != NULL
    mov eax, [xax].$Obj(DcChildFrame).dCaptionHeight
    .if SDWORD ptr eax > [xbx].RECT.bottom
      mov eax, [xbx].RECT.bottom
    .endif
    mov [xbx].RECT.top, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.PaintView
; Purpose:    Paint the content into the DC of the view.
; Arguments:  Arg1: DC HANDLE.
; Return:     Nothing.

Method DbgMdiChild.PaintView,, hDC:HDC
  ANNOTATION use:hDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.ViewCreate
; Purpose:    Create the view and its scrollbars.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChild.ViewCreate, uses xsi
  SetObject xsi
  mov [xsi].hView, $invoke(CreateWindowEx, 0, offset szDcViewClass, NULL, \
                           WS_CHILD or WS_VISIBLE or WS_CLIPCHILDREN or WS_CLIPSIBLINGS, \
                           0, 0, 10, 10, [xsi].hWnd, 0, hInstance, NULL)
  mov [xsi].hBarVert, $invoke(CreateWindowEx, 0, offset szNeoScrollBarClass, NULL, \
                              WS_CHILD or WS_CLIPSIBLINGS or SBS_VERT, \
                              0, 0, 10, 10, [xsi].hWnd, 0, hInstance, NULL)
  mov [xsi].hBarHorz, $invoke(CreateWindowEx, 0, offset szNeoScrollBarClass, NULL, \
                              WS_CHILD or WS_CLIPSIBLINGS or SBS_HORZ, \
                              0, 0, 10, 10, [xsi].hWnd, 0, hInstance, NULL)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.ViewLayout
; Purpose:    Place the view and show or hide the scrollbars.
; Arguments:  Arg1: TRUE = vertical scrollbar.
;             Arg2: TRUE = horizontal scrollbar.
; Return:     Nothing.

Method DbgMdiChild.ViewLayout, uses xbx xsi, dVert:DWORD, dHorz:DWORD
  local Rct:RECT, sdBarV:SDWORD, sdBarH:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD

  SetObject xsi
  .if [xsi].hView != 0
    OCall xsi.GetContent, addr Rct
    invoke DcScale, DCF_BAR
    mov ebx, eax
    m2z sdBarV
    m2z sdBarH
    .if dVert != FALSE
      mov sdBarV, ebx
    .endif
    .if dHorz != FALSE
      mov sdBarH, ebx
    .endif
    mov eax, Rct.right
    sub eax, sdBarV
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov sdWidth, eax
    mov eax, Rct.bottom
    sub eax, Rct.top
    sub eax, sdBarH
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov sdHeight, eax
    add eax, Rct.top
    mov Rct.bottom, eax

    invoke SetWindowPos, [xsi].hView, 0, 0, Rct.top, sdWidth, sdHeight, \
                         SWP_NOZORDER or SWP_NOACTIVATE
    mov ebx, SWP_NOZORDER or SWP_NOACTIVATE or SWP_HIDEWINDOW
    .if dVert != FALSE
      mov ebx, SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
    .endif
    invoke SetWindowPos, [xsi].hBarVert, 0, sdWidth, Rct.top, sdBarV, sdHeight, ebx
    mov ebx, SWP_NOZORDER or SWP_NOACTIVATE or SWP_HIDEWINDOW
    .if dHorz != FALSE
      mov ebx, SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
    .endif
    invoke SetWindowPos, [xsi].hBarHorz, 0, 0, Rct.bottom, sdWidth, sdBarH, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChild.ViewUpdate
; Purpose:    The content or the size has changed.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChild.ViewUpdate
MethodEnd
