; ==================================================================================================
; Title:      Rebar.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Purpose:    ObjAsm support of Rebar controls based on common controls Version 5.81.
; Notes:      Version C.1.2, December 2026
;               - Per monitor DPI: the gripper, border, chevron, docking and floating margins
;                 (RB_xxx) are 96 dpi values scaled with the DPI of the Rebar (dDpi). The floating
;                 BandFrame uses the caption height of that DPI. On WM_DPICHANGED_AFTERPARENT the
;                 toolbar bands are resized (UpdateBand).
;             Version C.1.1, November 2026
;               - Double-click on the gripper of a band whose child is a customizable toolbar
;                 (CCS_ADJUSTABLE) opens the toolbar customization dialog (OnLButtonDblClk).
;               - UpdateBand added; band resized after a toolbar customization.
;               - Closing a floating BandFrame docks the toolbar back instead of destroying it.
;               - BandFrame uses a small tool window caption with a close button.
;               - Margin around the toolbar in a floating BandFrame (RB_FLOATPADDING).
;               - BandFrame passes non-caption clicks to DefWindowProc.
;               - Robustness fixes in ChevronMenu and OnMouseMove.
;             Version C.1.0, October 2017
;               - Initial release.
; ==================================================================================================


PNMREBARCHEVRON typedef ptr NMREBARCHEVRON

; --------------------------------------------------------------------------------------------------
; Object:     RbIptor
; Purpose:    Implement message interceptor used internally by the Rebar object.

Object RbIptor, RbIptorID, MsgInterceptor
  RedefineMethod    WndProc,            DWORD, WPARAM, LPARAM

  VirtualEvent      OnParentNotify,     WM_PARENTNOTIFY
  VirtualEvent      OnNotify,           WM_NOTIFY

  DefineVariable    dChevronPressed,    DWORD,      FALSE

ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     Rebar
; Purpose:    Implement a thin wrapper around the ReBarWindow32 GDI control.
;             The Rebar object uses internally 2 other objects: RbIptor, derived from MsgInterceptor
;             and BandFrame, derived from WinControl.
;             The first object is responsible to intercept notification messages sent to the parent
;             of the Rebar control while the second provides a Window frame when the toolbar
;             contained in the Rebar control is detached, dragging it away from the Rebar control.

Object Rebar, RebarID, WinControl                             ;Class "ReBarWindow32"
  DynamicMethod     ChevronMenu,        PNMREBARCHEVRON       ;-> NMREBARCHEVRON
  RedefineMethod    Done
  VirtualMethod     GetBandIndex,       HWND                  ;Child window handle
  RedefineMethod    Init,               POINTER, HWND         ;-> Owner, hParent
  VirtualMethod     InsertBand,         HWND, DWORD, DWORD
  VirtualMethod     RemoveBand,         DWORD
  VirtualMethod     UpdateBand,         HWND                  ;Child (toolbar) window handle
  RedefineMethod    WndProc,            DWORD, WPARAM, LPARAM

  VirtualEvent      OnMouseMove,        WM_MOUSEMOVE
  VirtualEvent      OnLButtonDblClk,    WM_LBUTTONDBLCLK
  VirtualEvent      OnDpiChanged,       WM_DPICHANGED_AFTERPARENT

  DefineVariable    dDpi,               DWORD,      96        ;DPI of the Rebar
  DefineVariable    hDraggedBandWnd,    HWND,       0         ;Temp var: handle of dragged band Wnd
  DefineVariable    hCursorSize,        HCURSOR,    0
  DefineVariable    hCursorArrow,       HCURSOR,    0
  DefineVariable    hParent,            HWND,       0
  DefineVariable    pMsgIptor,          $ObjPtr(RbIptor),  NULL
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     BandFrame
; Purpose:    Provide a Window frame when the toolbar contained in the Rebar control is detached,
;             dragging it away from the Rebar control.

Object BandFrame, BandFrameID, WinPrimer
  RedefineMethod    Init,               POINTER, HWND, POINTER, HWND, DWORD, DWORD
  VirtualMethod     WndProc,            DWORD, WPARAM, LPARAM
  StaticMethod      Startup

  VirtualEvent      OnNCLButtonDown,    WM_NCLBUTTONDOWN
  VirtualEvent      OnLButtonUp,        WM_LBUTTONUP, WM_NCLBUTTONUP
  VirtualEvent      OnMouseMove,        WM_MOUSEMOVE
  VirtualEvent      OnClose,            WM_CLOSE
  VirtualEvent      OnDestroy,          WM_DESTROY

  DefineVariable    dIsMoving,          DWORD,      FALSE
  DefineVariable    pSrcRebar,          HWND,       0
  DefineVariable    hChildWnd,          HWND,       0
  DefineVariable    ChildSize,          POINT,      {}
  DefineVariable    StartMovingPnt,     POINT,      {}
ObjectEnd


; ==================================================================================================

if IMPLEMENT

% include &ObjPath&DpiSupport.inc

;Metrics at 96 dpi
RB_DOCKINGBORDER    equ     10
RB_GRIPPERWIDTH     equ     09
RB_CHEVRONWIDTH     equ     15
RB_CHEVRONGAP       equ     04      ;Gap between the last button anf the start of the Chevron button
RB_BORDERWIDTH      equ     05
RB_FLOATPADDING     equ     06      ;Space around a toolbar in a floating BandFrame


CStr szRbMsgIptorProp, "OAP_RbMsgIptor"
CStr szBandFrameClass, "OAC_BandFrame"

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.ChevronMenu
; Purpose:    Draw a popup menu with the hidden toolbar buttons. XMenu must be active!
; Arguments:  Arg1: -> NMREBARCHEVRON.
; Return:     Nothing.
; Note:       This method must be overwritten to provide other functionality, like support for
;             other embedded controls different from a toolbar.

Method Rebar.ChevronMenu, uses xbx xdi xsi, pNMREBARCHEVRON:PNMREBARCHEVRON
  local BandRect:RECT, dButtonCnt:DWORD, dButtonIdx:DWORD, sdTotalLenght:SDWORD
  local cBuffer[256]:CHR, cButtonText[256]:CHR, cMenuText[256]:CHR
  local tbbi:TBBUTTONINFO, rbi:REBARBANDINFO
  local dMenuItemState:DWORD, BtnRct:RECT, dMenuItemCnt:DWORD

;  DbgText "Rebar.ChevronMenu"
  SetObject xsi
  mov xbx, pNMREBARCHEVRON
  invoke SendMessage, [xsi].hWnd, RB_GETRECT, [xbx].NMREBARCHEVRON.uBand, addr BandRect
  m2m sdTotalLenght, BandRect.right, eax
  mov eax, BandRect.left
  sub sdTotalLenght, eax
  invoke DpiScale, RB_GRIPPERWIDTH + RB_CHEVRONWIDTH + RB_CHEVRONGAP, [xsi].dDpi
  sub sdTotalLenght, eax
  invoke DpiScale, RB_CHEVRONWIDTH, [xsi].dDpi
  sub BandRect.right, eax
  invoke ClientToScreen, [xsi].hWnd, addr BandRect.right

  mov rbi.cbSize, sizeof(REBARBANDINFO)
  mov rbi.fMask, RBBIM_CHILD
  invoke SendMessage, [xsi].hWnd, RB_GETBANDINFO, [xbx].NMREBARCHEVRON.uBand, addr rbi
  invoke GetClassName, rbi.hwndChild, addr cBuffer, lengthof cBuffer
  invoke StrIComp, addr cBuffer, $OfsCStr("ToolbarWindow32")
  .if eax == 0                                        ;It is a toolbar!
    invoke SendMessage, rbi.REBARBANDINFO.hwndChild, TB_BUTTONCOUNT, 0, 0
    mov dButtonCnt, eax
    invoke CreatePopupMenu
    mov xdi, xax                                        ;Full HMENU
    mov tbbi.cbSize, sizeof(TBBUTTONINFO)
    mov tbbi.dwMask, TBIF_IMAGE or TBIF_STATE or TBIF_TEXT or TBIF_BYINDEX or \
                     TBIF_COMMAND or TBIF_SIZE or TBIF_STYLE
    lea xax, cButtonText
    mov tbbi.pszText, xax
    mov tbbi.cchText, lengthof cButtonText
    xor ebx, ebx
    mov dMenuItemCnt, ebx
    .while ebx < dButtonCnt
      mov dButtonIdx, ebx
      mov xax, tbbi.pszText
      m2z CHR ptr [xax]
      invoke SendMessage, rbi.hwndChild, TB_GETBUTTONINFO, dButtonIdx, addr tbbi
      .ifBitClr tbbi.fsState, TBSTATE_HIDDEN
        mov dMenuItemState, MF_STRING
        invoke SendMessage, rbi.hwndChild, TB_GETRECT, tbbi.idCommand, addr BtnRct
        mov eax, BtnRct.right
        .if eax >= sdTotalLenght
          lea xbx, cMenuText
          .ifBitSet tbbi.fsStyle, BTNS_SEP
            cmp dMenuItemCnt, 0                         ;Skip if first Menu Item
            je @F                                       ;   is a separator
            mov DCHR ptr [xbx], MENU_CHAR_SEPARATOR
          .elseIfBitSet tbbi.fsStyle, BTNS_CHECKGROUP   ;if any of these 2 bits are set
            .ifBitSet tbbi.fsStyle, BTNS_GROUP
              mov DCHR ptr [xbx], MENU_CHAR_RADIO
            .else
              mov DCHR ptr [xbx], MENU_CHAR_CHECK
            .endif
          .else
            invoke dword2dec, xbx, tbbi.iImage
          .endif
          invoke StrCatChar, xbx, MENU_CHAR_LITERAL
          invoke StrCCat, xbx, tbbi.pszText, lengthof cMenuText - 1
          .ifBitClr tbbi.fsState, TBSTATE_ENABLED
            or dMenuItemState, MF_GRAYED
          .endif
          .ifBitSet tbbi.fsState, TBSTATE_CHECKED
            or dMenuItemState, MF_CHECKED
          .endif
          invoke AppendMenu, xdi, dMenuItemState, tbbi.idCommand, xbx
          inc dMenuItemCnt
        .endif
      .endif
    @@:
      mov ebx, dButtonIdx
      inc ebx
    .endw
    invoke TrackPopupMenu, xdi, TPM_LEFTALIGN or TPM_LEFTBUTTON, \
                           BandRect.right, BandRect.bottom, \
                           0, [xsi].hParent, NULL
    invoke DestroyMenu, xdi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.Done
; Purpose:    Finalize the Rebar object, freeing allocated resources.
; Arguments:  None.
; Return:     Nothing.

Method Rebar.Done, uses xsi
  SetObject xsi
  Unsubclass Rebar                                      ;Uses xsi
  Destroy [xsi].pMsgIptor
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.GetBandIndex
; Purpose:    Get the band number of a specified hWnd.
; Arguments:  Arg1: Band window handle.
; Return:     eax = Band index. -1 if not found.

Method Rebar.GetBandIndex, uses xbx xsi, hBandWnd:HWND
  local RbInfo:REBARBANDINFO

;  DbgText "Rebar.GetBandIndex"
  SetObject xsi
  invoke SendMessage, [xsi].hWnd, RB_GETBANDCOUNT, NULL, NULL
  mov ebx, eax

  mov RbInfo.cbSize, sizeof(REBARBANDINFO)
  mov RbInfo.fMask, RBBIM_CHILD
  .while ebx
    dec ebx
    invoke SendMessage, [xsi].hWnd, RB_GETBANDINFO, ebx, addr RbInfo
    mov xax, RbInfo.hwndChild
    .if xax == hBandWnd
      mov eax, ebx                                      ;Return window index
      ExitMethod
    .endif
  .endw
  mov eax, -1                                           ;No window found => return -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.Init
; Purpose:    Initialize the Rebar object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     Nothing.

Method Rebar.Init, uses xsi, pOwner:POINTER, hParent:HWND
  local Rct:RECT

;  DbgText "Rebar.Init"
  SetObject xsi
  m2m [xsi].hParent, hParent, xax
  mov [xsi].hCursorSize, $invoke(LoadCursor, 0, IDC_SIZEWE)   ;Temporary cursor.
  mov [xsi].hCursorArrow, $invoke(LoadCursor, 0, IDC_ARROW)

  invoke GetClientRect, hParent, addr Rct

  WndStyle equ WS_VISIBLE or WS_BORDER or WS_CHILD or WS_CLIPCHILDREN or \
               WS_CLIPSIBLINGS or CCS_NODIVIDER or CCS_NOPARENTALIGN  or \
               RBS_VARHEIGHT or RBS_BANDBORDERS or RBS_DBLCLKTOGGLE;or CCS_VERT

  invoke CreateWindowEx, NULL, $OfsCStr("ReBarWindow32"), NULL, WndStyle, \
                         0, 0, Rct.right, 20, hParent, NULL, hInstance, NULL
  ACall xsi.Init, pOwner, xax
  mov [xsi].dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  Subclass Rebar                                        ;Uses xsi

  ;Create MsgInterceptor of parent window to catch the WM_NOTIFY message
  mov [xsi].pMsgIptor, $New(RbIptor)
  OCall xax::RbIptor.Init, xsi, hParent, offset szRbMsgIptorProp
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.InsertBand
; Purpose:    Insert a child band in the Rebar.
; Arguments:  Arg1: Inserted Child Window handle.
;             Arg2: Width of the inserted child window (pixels).
;             Arg3: Height of the inserted child window (pixels).
; Return:     Nothing.

Method Rebar.InsertBand, uses xsi, hChild:HWND, dChildWidth:DWORD, dChildHeight:DWORD
  local RbInfo:REBARBANDINFO

;  DbgText "Rebar.InsertBand"
  SetObject xsi
  mov RbInfo.cbSize, sizeof(REBARBANDINFO)
  mov RbInfo.fMask, RBBIM_STYLE or RBBIM_IDEALSIZE or RBBIM_SIZE or \
                    RBBIM_CHILD or RBBIM_CHILDSIZE or RBBIM_LPARAM
  mov RbInfo.fStyle, RBBS_CHILDEDGE or RBBS_GRIPPERALWAYS or RBBS_USECHEVRON
  m2m RbInfo.hwndChild, hChild, xdx

  mov eax, dChildWidth
  mov RbInfo.lParam, xax                                ;Store child width here
    invoke DpiScale, RB_GRIPPERWIDTH + RB_BORDERWIDTH + 2, [xsi].dDpi
    add eax, dChildWidth
    mov RbInfo.cx_, eax                                   ;Complete bandwidth
    m2z RbInfo.cxMinChild
    mov RbInfo.cxIdeal, eax
    invoke DpiScale, RB_CHEVRONWIDTH + 1, [xsi].dDpi
    sub RbInfo.cxIdeal, eax
  m2m RbInfo.cyChild, dChildHeight, edx
  mov RbInfo.cyMaxChild, 0FFFFFFFFh                     ;No limit
  m2m RbInfo.cyMinChild, dChildHeight, edx              ;Store child height here
  invoke SendMessage, [xsi].hWnd, RB_INSERTBAND, 0, addr RbInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message. The band sizes of toolbars are
;             recalculated for the new DPI.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Return value of the control.

Method Rebar.OnDpiChanged, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local xResult:XWORD, RbInfo:REBARBANDINFO, cBuffer[64]:CHR

  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_DPICHANGED_AFTERPARENT, wParam, lParam
  mov xResult, xax
  invoke DpiGetForWindow, [xsi].hWnd
  .if eax != [xsi].dDpi
    mov [xsi].dDpi, eax
    mov edi, $32($invoke(SendMessage, [xsi].hWnd, RB_GETBANDCOUNT, 0, 0))
    xor ebx, ebx
    .while ebx < edi
      mov RbInfo.cbSize, sizeof(REBARBANDINFO)
      mov RbInfo.fMask, RBBIM_CHILD
      invoke SendMessage, [xsi].hWnd, RB_GETBANDINFO, ebx, addr RbInfo
      .if eax != FALSE && RbInfo.hwndChild != 0
        invoke GetClassName, RbInfo.hwndChild, addr cBuffer, lengthof cBuffer
        invoke StrIComp, addr cBuffer, $OfsCStr("ToolbarWindow32")
        .if eax == 0
          OCall xsi.UpdateBand, RbInfo.hwndChild
        .endif
      .endif
      inc ebx
    .endw
  .endif
  mov xax, xResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.OnLButtonDblClk
; Purpose:    Event procedure for WM_LBUTTONDBLCLK message. A double-click on the gripper (or the
;             caption) of a band with a customizable toolbar (CCS_ADJUSTABLE) opens the toolbar
;             customization dialog, like a double-click on the toolbar itself. Otherwise the
;             default processing applies (RBS_DBLCLKTOGGLE: maximize/minimize the band).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Rebar.OnLButtonDblClk, uses xsi, wParam:WPARAM, lParam:LPARAM
  local RBHTI:RBHITTESTINFO, RbInfo:REBARBANDINFO, cClass[32]:CHR

  SetObject xsi
  PntS2Pnt RBHTI.pt, lParam
  invoke SendMessage, [xsi].hWnd, RB_HITTEST, 0, addr RBHTI
  .if RBHTI.iBand != -1 && (RBHTI.flags == RBHT_GRABBER || RBHTI.flags == RBHT_CAPTION)
    mov RbInfo.cbSize, sizeof(REBARBANDINFO)
    mov RbInfo.fMask, RBBIM_CHILD
    m2z RbInfo.hwndChild
    invoke SendMessage, [xsi].hWnd, RB_GETBANDINFO, RBHTI.iBand, addr RbInfo
    .if eax != FALSE && RbInfo.hwndChild != 0
      invoke GetClassName, RbInfo.hwndChild, addr cClass, lengthof cClass
      invoke StrIComp, addr cClass, $OfsCStr("ToolbarWindow32")
      .if eax == 0
        invoke GetWindowLong, RbInfo.hwndChild, GWL_STYLE
        .ifBitSet eax, CCS_ADJUSTABLE
          ;The first click may have started a band drag: end it before the modal dialog
          m2z [xsi].hDraggedBandWnd
          invoke GetCapture
          .if xax == [xsi].hWnd
            invoke ReleaseCapture
          .endif
          invoke SendMessage, RbInfo.hwndChild, TB_CUSTOMIZE, 0, 0
          xor eax, eax
          ExitMethod
        .endif
      .endif
    .endif
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_LBUTTONDBLCLK, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Rebar.OnMouseMove, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local ClientRect:RECT, Pnt:POINT
  local pBandFrame:$ObjPtr(BandFrame), RbInfo:REBARBANDINFO
  local pCaption:PSTRING, cTextGetRbI[1024]:CHR, TotSize:SIZE_, dChars:DWORD

;  DbgText "Rebar.OnMouseMove"
  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_MOUSEMOVE, wParam, lParam
  invoke GetCapture
  .if (xax == [xsi].hWnd) && ([xsi].hDraggedBandWnd != 0)
    PntS2Pnt Pnt, lParam
    invoke GetClientRect, [xsi].hWnd, addr ClientRect
    invoke DpiScale, RB_DOCKINGBORDER, [xsi].dDpi
    add ClientRect.bottom, eax
    invoke PtInRect, addr ClientRect, Pnt
    .if eax == FALSE
      ;At this point we want to detach the Toolbar from the Rebar
      mov RbInfo.cbSize, sizeof(REBARBANDINFO)
      mov RbInfo.fMask, RBBIM_CHILDSIZE or RBBIM_LPARAM or RBBIM_SIZE or \
                        RBBIM_CHILD or RBBIM_IDEALSIZE
      mov RbInfo.cch, lengthof cTextGetRbI
      lea xax, cTextGetRbI
      mov RbInfo.lpText, xax
      OCall xsi.GetBandIndex, [xsi].hDraggedBandWnd
      .if eax == -1                                     ;Band not found
        m2z [xsi].hDraggedBandWnd
        ExitMethod
      .endif
      mov ebx, eax
      invoke SendMessage, [xsi].hWnd, RB_GETBANDINFO, ebx, addr RbInfo
      OCall xsi.RemoveBand, ebx

      invoke ReleaseCapture

      mov pBandFrame, $New(BandFrame)

      invoke SendMessage, RbInfo.hwndChild, TB_GETMAXSIZE, 0, addr TotSize
      invoke GetParent, [xsi].hWnd
      dec TotSize.cy
      OCall pBandFrame::BandFrame.Init, xsi, xax, xsi, RbInfo.hwndChild, \
                                        TotSize.cx_, TotSize.cy
      mov xax, pBandFrame
      mov xbx, [xax].$Obj(BandFrame).hWnd

      invoke SetParent, RbInfo.hwndChild, xbx
      invoke ShowWindow, RbInfo.hwndChild, SW_SHOW
      invoke SetFocus, xbx
      invoke GetWindowTextLength, RbInfo.hwndChild
      inc eax                                           ;Include the ZTC
      mov dChars, eax                                   ;Buffer size in characters
      lea xdi, [sizeof(CHR)*xax]                        ;Buffer size in bytes
      MemAlloc xdi
      mov pCaption, xax
      invoke GetWindowText, RbInfo.hwndChild, pCaption, dChars
      invoke SetWindowText, xbx, pCaption
      MemFree pCaption

      ;Place the toolbar inside the frame, leaving a margin around it
      invoke DpiScale, RB_FLOATPADDING, [xsi].dDpi
      mov Pnt.x, eax
      invoke SetWindowPos, RbInfo.hwndChild, HWND_TOP, Pnt.x, Pnt.x, \
                           TotSize.cx_, TotSize.cy, 0

      invoke SetCursor, [xsi].hCursorArrow
      invoke GetCursorPos, addr Pnt
      Pnt2Reg32 eax, Pnt

      ;Fire ToolWnd dragging
      invoke PostMessage, xbx, WM_NCLBUTTONDOWN, HTCAPTION, eax
      invoke ShowWindow, xbx, SW_SHOW

    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.RemoveBand
; Purpose:    Remove a child object in the Rebar.
; Arguments:  Arg1: HANDLE of the object (WinControl) to remove.
; Return:     Nothing.

Method Rebar.RemoveBand, uses xsi, dBandIndex:DWORD
;  DbgText "Rebar.RemoveBand"
  SetObject xsi
  invoke SendMessage, [xsi].hWnd, RB_SHOWBAND, dBandIndex, FALSE
  invoke SendMessage, [xsi].hWnd, RB_DELETEBAND, dBandIndex, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.UpdateBand
; Purpose:    Adapt the band size to its toolbar, e.g. after a customization.
; Arguments:  Arg1: Toolbar window handle.
; Return:     Nothing.

Method Rebar.UpdateBand, uses xbx xsi, hChild:HWND
  local RbInfo:REBARBANDINFO, MaxSize:POINT

  SetObject xsi
  OCall xsi.GetBandIndex, hChild
  .if eax != -1
    mov ebx, eax
    invoke SendMessage, hChild, TB_AUTOSIZE, 0, 0
    invoke SendMessage, hChild, TB_GETMAXSIZE, 0, addr MaxSize
    mov RbInfo.cbSize, sizeof(REBARBANDINFO)
    mov RbInfo.fMask, RBBIM_IDEALSIZE or RBBIM_SIZE or RBBIM_CHILDSIZE or RBBIM_LPARAM
    mov eax, MaxSize.x                                  ;Same layout as InsertBand
    mov RbInfo.lParam, xax
    invoke DpiScale, RB_GRIPPERWIDTH + RB_BORDERWIDTH + 2, [xsi].dDpi
    add eax, MaxSize.x
    mov RbInfo.cx_, eax                                   ;Complete bandwidth
    m2z RbInfo.cxMinChild
    mov RbInfo.cxIdeal, eax
    invoke DpiScale, RB_CHEVRONWIDTH + 1, [xsi].dDpi
    sub RbInfo.cxIdeal, eax
    m2m RbInfo.cyChild, MaxSize.y, edx
    mov RbInfo.cyMaxChild, 0FFFFFFFFh
    m2m RbInfo.cyMinChild, MaxSize.y, edx
    invoke SendMessage, [xsi].hWnd, RB_SETBANDINFO, ebx, addr RbInfo
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Rebar.WndProc
; Purpose:    Processing of window messages. Before invoking it, the window must be subclassed.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the msg ID.
; Note:       Window handle is passed in pSelf (hidden parameter).

Method Rebar.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg,, "Rebar"
  GetSubclassingInst Rebar, pSelf
  OCall xax::Rebar.Dispatch, pSelf, uMsg, wParam, lParam
MethodEnd



; ==================================================================================================
;    RbIptor implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RbIptor.OnParentNotify
; Purpose:    Event procedure for WM_PARENTNOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = CallWindowProc return value.

Method RbIptor.OnParentNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  local RBHTI:RBHITTESTINFO

  SetObject xsi
  mov xax, wParam
  .if ax == WM_LBUTTONDOWN || ax == WM_RBUTTONDOWN || ax == WM_MBUTTONDOWN
    PntS2Pnt RBHTI.RBHITTESTINFO.pt, lParam
    mov xcx, [xsi].pOwner
    invoke SendMessage, [xcx].$Obj(Rebar).hWnd, RB_HITTEST, 0, addr RBHTI
    .if RBHTI.RBHITTESTINFO.iBand != -1
      .ifBitSet RBHTI.RBHITTESTINFO.flags, RBHT_CHEVRON
        mov [xsi].dChevronPressed, TRUE
      .endif
    .endif
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_PARENTNOTIFY, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RbIptor.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method RbIptor.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local RbInfo:REBARBANDINFO, Rct:RECT

;  DbgText "RbIptor.OnNotify"
  SetObject xsi
  mov xdi, lParam
  mov xbx, [xsi].pOwner                                 ;Rebar
  mov xax, [xbx].$Obj(Rebar).hWnd

  .if xax == [xdi].NMHDR.hwndFrom
    .if [xdi].NMHDR.code == RBN_BEGINDRAG
      mov RbInfo.cbSize, sizeof(REBARBANDINFO)
      mov RbInfo.fMask, RBBIM_CHILD
      lea xax, RbInfo
      invoke SendMessage, [xbx].$Obj(Rebar).hWnd, RB_GETBANDINFO, [xdi].NMREBAR.uBand, xax
      m2m [xbx].$Obj(Rebar).hDraggedBandWnd, RbInfo.hwndChild, xdx

    .elseif [xdi].NMHDR.code == RBN_ENDDRAG
      m2z [xbx].$Obj(Rebar).hDraggedBandWnd

    .elseif [xdi].NMHDR.code == RBN_HEIGHTCHANGE
      invoke GetClientRect, [xsi].hWnd, addr Rct
      mov eax, Rct.bottom
      shl eax, 16
      or eax, Rct.right
      invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_SIZE, SIZE_RESTORED, xax

    .elseif [xdi].NMHDR.code == RBN_CHEVRONPUSHED
      .if [xsi].dChevronPressed == FALSE
        OCall [xsi].pOwner::Rebar.ChevronMenu, xdi
      .endif
      m2z [xsi].dChevronPressed
    .endif

    xor eax, eax
  .else
    .if [xdi].NMHDR.code == TBN_TOOLBARCHANGE           ;A toolbar was customized
      OCall xbx::Rebar.UpdateBand, [xdi].NMHDR.hwndFrom ;Ignored if it is not one of our bands
    .endif
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_NOTIFY, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RbIptor.WndProc
; Purpose:    Processing of window messages. Before invoking it, the window must be subclassed.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the message ID.
; Note:       Window handle is passed in pSelf (hidden parameter).

Method RbIptor.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg,, "RbIptor"
  invoke GetProp, pSelf, offset szRbMsgIptorProp
  ASSERT xax, "RbIptor.WndProc failed to retrieve windows property"
  OCall xax::MsgInterceptor.Dispatch, pSelf, uMsg, wParam, lParam
MethodEnd


; ==================================================================================================
;    BandFrame implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     BandFrame.Init
; Purpose:    Initialize the control.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: Source dock window handle.
;             Arg4: Child window handle.
;             Arg5: Child window width.
;             Arg6: Child window height.
; Return:     Nothing.

Method BandFrame.Init, uses xsi, pOwner:POINTER, hParent:HWND, pSrcRebar:POINTER, \
                                 hChildWnd:HWND, dWidth:DWORD, dHeight:DWORD
  local CurPos:POINT

  SetObject xsi
  m2m [xsi].ChildSize.x, dWidth, eax                    ;Save child sizes
  m2m [xsi].ChildSize.y, dHeight, ecx

  ;Move the window half caption height to the left and to the top
  invoke GetCursorPos, addr CurPos
  mov xax, pSrcRebar
  invoke DpiGetSystemMetric, SM_CYCAPTION, [xax].$Obj(Rebar).dDpi
  shr eax, 1
  sub CurPos.x, eax
  sub CurPos.y, eax

  ;Owned popup with a small tool window caption and a close button (closing docks the toolbar back)
  invoke CreateWindowEx, WS_EX_TOOLWINDOW, offset szBandFrameClass, NULL, \
                         WS_POPUP or WS_CAPTION or WS_SYSMENU or WS_VISIBLE, \
                         CurPos.x, CurPos.y, 200, 50, hParent, 0, hInstance, xsi
  ACall xsi.Init, pOwner, xax
  mov xax, pSrcRebar                                    ;Child size plus the margin on both sides
  invoke DpiScale, 2*RB_FLOATPADDING, [xax].$Obj(Rebar).dDpi
  add dWidth, eax
  add dHeight, eax
  invoke SetClientSize, [xsi].hWnd, dWidth, dHeight
  m2m [xsi].pSrcRebar, pSrcRebar, xax
  m2m [xsi].hChildWnd, hChildWnd, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     BandFrame.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method BandFrame.OnDestroy,, wParam:WPARAM, lParam:LPARAM
  Kill pSelf
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     BandFrame.OnLButtonDown
; Purpose:    Event procedure for WM_NCLBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if not handled.

Method BandFrame.OnNCLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if (wParam == HTCAPTION) && ([xsi].dIsMoving == FALSE)
    invoke SetCapture, [xsi].hWnd
    mov [xsi].dIsMoving, TRUE
    PntS2Pnt [xsi].StartMovingPnt, lParam
    invoke SetFocus, [xsi].hWnd
    xor eax, eax
  .else
    ;Borders, system menu, close button, ...
    invoke DefWindowProc, [xsi].hWnd, WM_NCLBUTTONDOWN, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     BandFrame.OnClose
; Purpose:    Event procedure for WM_CLOSE message. If the toolbar is still floating, it is docked
;             back into the Rebar instead of being destroyed together with the frame.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method BandFrame.OnClose, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hChildWnd
  .if xax == [xsi].hWnd
    mov xbx, [xsi].pSrcRebar
    OCall xbx::Rebar.InsertBand, [xsi].hChildWnd, [xsi].ChildSize.x, [xsi].ChildSize.y
  .endif
  invoke DestroyWindow, [xsi].hWnd
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     BandFrame.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONDOWN and WM_NCLBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if not handled.

Method BandFrame.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dIsMoving != FALSE
    invoke ReleaseCapture
    m2z [xsi].dIsMoving
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     BandFrame.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if not handled.

Method BandFrame.OnMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local CurPnt:POINT, Rct:RECT

;  DbgText "BandFrame.OnMouseMove"
  SetObject xsi
  .if [xsi].dIsMoving != FALSE
    invoke GetCursorPos, addr CurPnt
    ;Check if should dock
    mov xbx, [xsi].pSrcRebar
    invoke GetClientRect, [xbx].$Obj(Rebar).hWnd, addr Rct
    .if Rct.bottom == 0                                 ;If no Rebar is attached to the application
      invoke DpiScale, RB_DOCKINGBORDER, [xbx].$Obj(Rebar).dDpi ;then add a docking area of 10 px
      mov Rct.bottom, eax                               ;  height at 96 dpi
    .endif
    invoke ClientToScreen, [xbx].$Obj(Rebar).hWnd, addr Rct.left
    invoke ClientToScreen, [xbx].$Obj(Rebar).hWnd, addr Rct.right

    mov eax, CurPnt.x
    .if (SDWORD ptr eax >= Rct.left) && (SDWORD ptr eax < Rct.right)
      mov eax, CurPnt.y
      .if (SDWORD ptr eax >= Rct.top) && (SDWORD ptr eax < Rct.bottom)
        ;Dock Window ...
        m2z [xsi].dIsMoving
        invoke ReleaseCapture
        OCall xbx::Rebar.InsertBand, [xsi].hChildWnd, [xsi].ChildSize.x, [xsi].ChildSize.y
        invoke PostMessage, [xbx].$Obj(Rebar).hWnd, WM_LBUTTONDOWN, MK_LBUTTON, 0
        invoke PostMessage, [xsi].hWnd, WM_CLOSE, NULL, NULL
        mov eax, TRUE
        ret
      .endif
    .endif

    ;Draw as usual
    invoke GetWindowRect, [xsi].hWnd, addr Rct
    mov eax, Rct.left
    sub Rct.right, eax
    mov eax, Rct.top
    sub Rct.bottom, eax
    mov eax, CurPnt.x
    sub eax, [xsi].StartMovingPnt.x
    add Rct.left, eax
    mov eax, CurPnt.y
    sub eax, [xsi].StartMovingPnt.y
    add Rct.top, eax
    s2s [xsi].StartMovingPnt, CurPnt, xax, xcx
    invoke MoveWindow, [xsi].hWnd, Rct.left, Rct.top, Rct.right, Rct.bottom, TRUE
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     BandFrame.Startup
; Purpose:    Register the BandFrame window class with the operating system.
; Arguments:  None.
; Return:     Nothing.

Method BandFrame.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof(WNDCLASSEX)
  m2z WC.style
  m2m WC.lpfnWndProc, $MethodAddr(BandFrame.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xax
  mov WC.hbrBackground, COLOR_MENU + 1
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szBandFrameClass, xax
  m2z WC.hIcon
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     BandFrame.WndProc
; Purpose:    Processing of window messages. Before invoking it, the window must be subclassed.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the msg ID.
; Note:       Window handle is passed in pSelf (hidden parameter).

Method BandFrame.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg,, "BandFrame Messages"
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xsi, [xax].CREATESTRUCT.lpCreateParams
    test xsi, xsi
    jz @@DefProc                                        ;Goto handler defined in DispatchEvent
    mrm [xsi].$Obj(WinPrimer).hWnd, pSelf, xcx          ;pSelf = hWnd
    invoke SetWindowLongPtr, xcx, GWLP_USERDATA, xsi
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA       ;If GWLP_USERDATA wasn't set,
    test xax, xax
    jz @@DefProc                                        ;Goto handler defined in DispatchEvent
    mov xsi, xax
  .endif
  DispatchEvent <DefWindowProc, pSelf>                  ;xsi -> Object Instance
MethodEnd

endif
