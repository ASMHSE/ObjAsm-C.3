; ==================================================================================================
; Title:      ADE_ClientWnd.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


; ==================================================================================================
; ClientWnd implementation
; ==================================================================================================

CW_THAW_TIMER       equ   7A31h                         ;Timer ID: deferred CwUnlock (Editor.Init)

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  CwLock
; Purpose:    Stop drawing the MDI client. Locks nest: only the first one sends WM_SETREDRAW FALSE
;             and only the last CwUnlock draws the client again.
; Arguments:  Arg1: -> ClientWnd.
; Return:     Nothing.

CwLock proc uses xsi pClient:POINTER
  mov xsi, pClient
  .if [xsi].$Obj(ClientWnd).dFreezeCount == 0
    invoke SendMessage, [xsi].$Obj(ClientWnd).hWnd, WM_SETREDRAW, FALSE, 0
  .endif
  inc [xsi].$Obj(ClientWnd).dFreezeCount
  ret
CwLock endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CwUnlock
; Purpose:    End a CwLock. The last one draws the client and all children once.
; Arguments:  Arg1: -> ClientWnd.
; Return:     Nothing.

CwUnlock proc uses xsi pClient:POINTER
  mov xsi, pClient
  .if [xsi].$Obj(ClientWnd).dFreezeCount != 0
    dec [xsi].$Obj(ClientWnd).dFreezeCount
    .if ZERO?
      invoke SendMessage, [xsi].$Obj(ClientWnd).hWnd, WM_SETREDRAW, TRUE, 0
      invoke RedrawWindow, [xsi].$Obj(ClientWnd).hWnd, NULL, 0, \
                           RDW_ERASE or RDW_FRAME or RDW_INVALIDATE or RDW_ALLCHILDREN or RDW_UPDATENOW
    .endif
  .endif
  ret
CwUnlock endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CwFreeze
; Purpose:    CwLock, but only if the active child is maximized and another child becomes active.
;             Switching between maximized children restores the old one and maximizes the new one,
;             which flickers.
; Arguments:  Arg1: -> ClientWnd.
;             Arg2: HWND of the child that becomes active or 0.
; Return:     eax = TRUE if locked => CwUnlock must be called.
; Note:       Nothing is done if the client is already locked (e.g. by WorkspaceOpen).

CwFreeze proc uses xsi pClient:POINTER, hNewChild:HWND
  local dMaximized:DWORD

  mov xsi, pClient
  xor eax, eax
  .if [xsi].$Obj(ClientWnd).dFreezeCount == 0
    invoke IsWindowVisible, [xsi].$Obj(ClientWnd).hWnd
    .if eax != FALSE
      mov dMaximized, FALSE
      invoke SendMessage, [xsi].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, addr dMaximized
      .if xax == 0 || xax == hNewChild || dMaximized == FALSE
        xor eax, eax                                    ;Nothing changes or nothing is maximized
      .else
        invoke CwLock, xsi
        mov eax, TRUE
      .endif
    .endif
  .endif
  ret
CwFreeze endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CwFrozenCall
; Purpose:    Pass an MDI message to the original MDI client procedure, frozen if needed (CwFreeze).
; Arguments:  Arg1: -> ClientWnd.
;             Arg2: Message.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     xax = Result of the message.

CwFrozenCall proc uses xbx xsi pClient:POINTER, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local dFrozen:DWORD

  mov xsi, pClient
  xor eax, eax
  .if uMsg == WM_MDIACTIVATE
    mov xax, wParam                                     ;Activating the active child changes nothing
  .endif
  invoke CwFreeze, xsi, xax
  mov dFrozen, eax
  invoke CallWindowProc, [xsi].$Obj(ClientWnd).pPrevWndProc, [xsi].$Obj(ClientWnd).hWnd, \
                         uMsg, wParam, lParam
  mov xbx, xax
  .if dFrozen != FALSE
    invoke CwUnlock, xsi
  .endif
  mov xax, xbx
  ret
CwFrozenCall endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CwPlaceIcons
; Purpose:    Align the minimized windows with the lower edge of the MDI client. Windows places them
;             first and shows or hides the horizontal scrollbar afterwards, so they lie behind it or
;             not in one row.
; Arguments:  Arg1: -> ClientWnd.
; Return:     Nothing.

CwPlaceIcons proc uses xbx xdi pClient:POINTER
  local CRect:RECT, WRect:RECT, sdTop:SDWORD

  mov xcx, pClient
  mov xdi, [xcx].$Obj(ClientWnd).hWnd
  invoke GetClientRect, xdi, addr CRect
  invoke GetWindow, xdi, GW_CHILD
  .while xax != 0
    mov xbx, xax
    invoke IsIconic, xbx
    .if eax != FALSE
      invoke GetWindowRect, xbx, addr WRect
      invoke MapWindowPoints, 0, xdi, addr WRect, 2
      mov eax, WRect.bottom
      sub eax, CRect.bottom
      .if eax != 0 && SDWORD ptr eax > -40 && SDWORD ptr eax < 40  ;Not if the user has moved it
        mov ecx, WRect.top
        sub ecx, eax
        mov sdTop, ecx
        invoke SetWindowPos, xbx, 0, WRect.left, sdTop, 0, 0, \
                             SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
      .endif
    .endif
    invoke GetWindow, xbx, GW_HWNDNEXT
  .endw
  ret
CwPlaceIcons endp

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.OnMdiActivate / OnMdiCreate / OnMdiDestroy / OnMdiNext
; Purpose:    Event procedures for WM_MDIACTIVATE, WM_MDICREATE, WM_MDIDESTROY and WM_MDINEXT. All
;             ways to change the active child end here: Ctrl+Tab, the Window menu, the window list,
;             closing a child and the SendMessage calls of ADE.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the message.

Method ClientWnd.OnMdiActivate,, wParam:WPARAM, lParam:LPARAM
  invoke CwFrozenCall, pSelf, WM_MDIACTIVATE, wParam, lParam
MethodEnd

Method ClientWnd.OnMdiCreate,, wParam:WPARAM, lParam:LPARAM
  invoke CwFrozenCall, pSelf, WM_MDICREATE, wParam, lParam
MethodEnd

Method ClientWnd.OnMdiDestroy,, wParam:WPARAM, lParam:LPARAM
  invoke CwFrozenCall, pSelf, WM_MDIDESTROY, wParam, lParam
MethodEnd

Method ClientWnd.OnMdiNext,, wParam:WPARAM, lParam:LPARAM
  invoke CwFrozenCall, pSelf, WM_MDINEXT, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.OnTimer
; Purpose:    Event procedure for WM_TIMER. CW_THAW_TIMER ends the locks of Editor.Init: when it
;             fires, the new Editor has been shown by its caller and everything is drawn once.
;             A timer can't get lost like a posted message removed by a PeekMessage loop.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ClientWnd.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == CW_THAW_TIMER
    invoke KillTimer, [xsi].hWnd, CW_THAW_TIMER
    .while [xsi].dThawPending != 0
      dec [xsi].dThawPending
      invoke CwUnlock, xsi
    .endw
    xor eax, eax
  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_TIMER, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.Deserialize
; Purpose:    Restore serialized members to its original values.
; Arguments:  Arg1: -> DESER_INFO.
; Return:     Nothing.

Method ClientWnd.Deserialize, uses xbx xsi, pDeserInfo:PDESER_INFO
  SetObject xsi
  ;Deserialization work here
  ACall xsi.Deserialize, pDeserInfo
  ;...

  ;Loop child windows in Z order (from top to bottom)
  .if [xsi].dChildCount != 0
    invoke GetTopWindow, [xsi].hWnd
    .while xax != 0
      mov xbx, xax
      invoke SendMessage, xbx, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        OCall xax::ChildWnd.Deserialize, pDeserInfo
      .endif
      invoke GetWindow, xbx, GW_HWNDNEXT
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.Done
; Purpose:    Finalize the ClientWnd object.
; Arguments:  None.
; Return:     Nothing.

Method ClientWnd.Done, uses xsi
  SetObject xsi
  invoke DeleteObject, [xsi].hBackgroundBrush
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.Init
; Purpose:    Initialize the MdiCodeClientWnd object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method ClientWnd.Init, uses xsi, pOwner:POINTER
  local hBmp:HBITMAP

  SetObject xsi
  ACall xsi.Init, pOwner
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE      ;No sunken edge
  and eax, not WS_EX_CLIENTEDGE
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE, xax
  mov hBmp, $invoke(LoadBitmap, hInstance, $OfsCStr("BMP_BACKGROUND"))
  mov [xsi].hBackgroundBrush, $invoke(CreatePatternBrush, hBmp)
  invoke DeleteObject, hBmp
  invoke DragAcceptFiles, [xsi].hWnd, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.Load
; Purpose:    Load and initialize the ClientWnd instance from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     Nothing.

Method ClientWnd.Load, uses xbx xdi xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  mov xbx, pDeserInfo
  ACall xsi.Load, pStream, pDeserInfo                 ;Returns hWnd
  OCall [xbx].DESER_INFO.pDesLUT::DesLUT.Insert, xax, [xsi].hWnd

  mov edi, $32($OCall(pStream::Stream.BinRead32))     ;edi = ChildCount

  ;Reload child MDI windows
  .while edi != 0
    OCall pStream::Stream.Get, pDeserInfo             ;[xsi].dChildCount is incr. with each Get
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.OnDropFiles
; Purpose:    Event procedure for WM_DROPFILES message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method ClientWnd.OnDropFiles, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local pFileName:PSTRINGW

  ANNOTATION use:wParam lParam

  SetObject xsi
  mov xbx, $invoke(DragQueryFileW, wParam, -1, NULL, 0)
  .while xbx > 0
    dec xbx
    invoke DragQueryFileW, wParam, ebx, NULL, 0
    inc eax                                             ;Include ZTC
    mov edi, eax
    mov pFileName, $invoke(StrAllocW, eax)
    invoke DragQueryFileW, wParam, ebx, xax, edi
    OCall [xsi].pOwner::Application.LaunchEditor, pFileName, SW_SHOW
    invoke StrDispose, pFileName
  .endw
  invoke DragFinish, wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.OnEraseBkgnd
; Purpose:    Event procedure for WM_ERASEBKGND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Non zero => we do the job.

Method ClientWnd.OnEraseBkgnd,, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  mov eax, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ClientWnd.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, Rct:RECT

  ANNOTATION use:wParam lParam

  SetObject xsi
  invoke BeginPaint, [xsi].hWnd, addr PS
  invoke GetClientRect, [xsi].hWnd, addr Rct
  invoke FillRect, PS.hdc, addr Rct, [xsi].hBackgroundBrush
  invoke EndPaint, [xsi].hWnd, addr PS
  invoke CallWindowProc, [xsi].$Obj(ClientWnd).pPrevWndProc, \
                         [xsi].$Obj(ClientWnd).hWnd, \
                         WM_PAINT, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.Store
; Purpose:    Store ClientWnd instance in a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method ClientWnd.Store, uses xbx xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream                              ;Store pSelf ... hWnd
  OCall pStream::Stream.BinWrite32, [xsi].dChildCount

  ;Store child windows in Z order from bottom to top

  .if [xsi].dChildCount != 0
    ;Move to the bottom of the window z order
    invoke GetBottomWindow, [xsi].hWnd

    .while xax != 0
      mov xbx, xax
      invoke SendMessage, xbx, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        OCall pStream::Stream.Put, xax
      .endif
      invoke GetWindow, xbx, GW_HWNDPREV
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.UpdateEditors
; Purpose:    Update all open Editor instances.
; Arguments:  None.
; Return:     Nothing.

UpdateEditor proc uses xbx xdi xsi hWnd:HWND, hMdiActiveWnd:HWND
  local pDisplay:$ObjPtr(EditorDisplay)
  
  invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    mov xbx, xax
    invoke GetObjectID, xax
    .if eax == ADE_EditorID
      .ColForEach [xbx].$Obj(Editor).Displays, esi
        mov pDisplay, xax
        lea xdi, [xax].$Obj(EditorDisplay).View
        OCall xdi::EditorView.SetGuiLayout
        ;The selection bar width changed with the zoom: the StatusPanel and the horizontal
        ;  scrollbar follow it (EditorDisplay layout), then everything is repainted
        OCall pDisplay::EditorDisplay.SetGuiLayout
        mov xcx, pDisplay
        invoke RedrawWindow, [xcx].$Obj(EditorDisplay).hWnd, NULL, 0, \
                             RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
        mov xax, hWnd
        .if xax == hMdiActiveWnd
          OCall xdi::EditorView.CaretDestroy
          OCall xdi::EditorView.CaretNew
          OCall xdi::EditorView.CaretSet
          OCall xdi::EditorView.CaretShow
        .endif
      .ColNext
    .endif
  .endif
  mov eax, TRUE                                         ;Continue enumeration
  ret
UpdateEditor endp

Method ClientWnd.UpdateEditors, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hWnd, WM_MDIGETACTIVE, 0, 0
  invoke EnumChildWindows, [xsi].hWnd, offset UpdateEditor, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.WindowProc
; Purpose:    Processing of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Window HANDLE is passed in pSelf.
; Return:     eax = Result of the message processing and depends on the message ID.

Method ClientWnd.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg,, "ClientWnd"
  GetSubclassingInst MdiClientWnd, pSelf
  OCall xax::MdiClientWnd.Dispatch, pSelf, uMsg, wParam, lParam
MethodEnd
