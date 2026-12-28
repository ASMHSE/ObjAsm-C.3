; ==================================================================================================
; Title:      NeoTooltip.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoTooltip objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoTooltipClass, "OAC_NeoTooltip"
else
  externdef szNeoTooltipClass:CHR                           ;Defined in the object library
endif

NEO_TIP_TOOL struct                                     ;Tool of a NeoTooltip
  dFlags      DWORD     ?                               ;TTF_xxx
  hWnd        HWND      ?                               ;Window that contains the tool
  xID         XWORD     ?                               ;ID or window HANDLE of the tool
  Rct         RECT      {}                              ;Client coordinates, not with TTF_IDISHWND
  pText       PSTRING   ?                               ;-> Copy of the text or LPSTR_TEXTCALLBACK
  lParam      LPARAM    ?
NEO_TIP_TOOL ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoTooltip
; Purpose:    Implement a window that shows a text while the mouse rests on a control or an area.
; Notes:      - Create one for each window: OCall Tip::NeoTooltip.Init, xsi, [xsi].hWnd, 0. AddWndTip and
;               AddRectTip add the texts. The tool and the program must belong to the same thread.
;             - Messages and notifications like the tooltip of Windows, tooltips_class32: TTM_xxx, TTN_xxx,
;               with the characters (ANSI or WIDE) of the build. TTF_SUBCLASS, TTF_CENTERTIP, TTF_TRACK and
;               LPSTR_TEXTCALLBACK work. Own colors and TTS_BALLOON have no effect, the theme counts.
;             - A line break in the text starts a new line. TTM_SETMAXTIPWIDTH breaks long lines.
;             - Finalize it before the window with the tools or after it, both work.
;             - The program needs Comctl32.lib.

Object NeoTooltip, NeoTooltipID, NeoControl
  RedefineMethod    Init,             POINTER, HWND, DWORD
  RedefineMethod    InitRes,          HWND
  RedefineMethod    Done
  VirtualMethod     AddWndTip,        HWND, PSTRING
  VirtualMethod     AddRectTip,       HWND, PRECT, DWORD, PSTRING
  VirtualMethod     DelTip,           HWND, XWORD
  VirtualMethod     FindTool,         HWND, XWORD
  VirtualMethod     GetTool,          POINTER
  VirtualMethod     RemoveTool,       DWORD
  VirtualMethod     GetToolWnd,       POINTER
  VirtualMethod     SetTipText,       POINTER, PSTRING, HANDLE
  VirtualMethod     GetTipText,       POINTER, PSTRING, DWORD
  VirtualMethod     Notify,           POINTER, DWORD, POINTER
  VirtualMethod     ToolAt,           HWND, SDWORD, SDWORD
  VirtualMethod     ToolAtMouse
  VirtualMethod     Relay,            HWND, DWORD, LPARAM
  VirtualMethod     Hide
  VirtualMethod     Measure,          PPOINT, DWORD
  VirtualMethod     GetTextFlags
  VirtualMethod     GetTitleFont
  VirtualMethod     FreeTitleFont
  VirtualMethod     Show,             POINTER
  VirtualMethod     SetDelay,         DWORD, SDWORD
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    Paint,            PRECT
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    OnNcHitTest,      WPARAM, LPARAM
  RedefineMethod    OnDestroy,        WPARAM, LPARAM
  VirtualMethod     CopyToolInfo,   POINTER, POINTER
  VirtualMethod     FillToolInfo,     POINTER, POINTER
  StaticMethod      Startup
  StaticMethod      SubclassProc,   DWORD, WPARAM, LPARAM, UINT_PTR, DWORD_PTR
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnActivateTip,  TTM_ACTIVATE
  VirtualEvent      OnSetDelay,     TTM_SETDELAYTIME
  VirtualEvent      OnGetDelay,     TTM_GETDELAYTIME
  VirtualEvent      OnAddTool,      TTM_ADDTOOL
  VirtualEvent      OnDelTool,      TTM_DELTOOL
  VirtualEvent      OnNewRect,      TTM_NEWTOOLRECT
  VirtualEvent      OnRelay,        TTM_RELAYEVENT
  VirtualEvent      OnGetInfo,      TTM_GETTOOLINFO
  VirtualEvent      OnSetInfo,      TTM_SETTOOLINFO
  VirtualEvent      OnUpdateText,   TTM_UPDATETIPTEXT
  VirtualEvent      OnGetTipText,   TTM_GETTEXT
  VirtualEvent      OnGetCount,     TTM_GETTOOLCOUNT
  VirtualEvent      OnEnumTools,    TTM_ENUMTOOLS
  VirtualEvent      OnGetCurrent,   TTM_GETCURRENTTOOL
  VirtualEvent      OnSetMaxWidth,  TTM_SETMAXTIPWIDTH
  VirtualEvent      OnGetMaxWidth,  TTM_GETMAXTIPWIDTH
  VirtualEvent      OnPop,          TTM_POP
  VirtualEvent      OnPopup,        TTM_POPUP
  VirtualEvent      OnGetBubble,    TTM_GETBUBBLESIZE
  VirtualEvent      OnAdjustRect,   TTM_ADJUSTRECT
  VirtualEvent      OnGetBkColor,   TTM_GETTIPBKCOLOR
  VirtualEvent      OnGetTextColor, TTM_GETTIPTEXTCOLOR
  VirtualEvent      OnHitTest,      TTM_HITTEST
  VirtualEvent      OnSetTitle,     TTM_SETTITLE
  VirtualEvent      OnTrackActivate,TTM_TRACKACTIVATE
  VirtualEvent      OnTrackPos,     TTM_TRACKPOSITION
  VirtualEvent      OnUpdateTip,    TTM_UPDATE

  Embed             Tools,          DataCollection      ;NEO_TIP_TOOL items
  DefineVariable    pCurTool,       POINTER,    NULL    ;-> NEO_TIP_TOOL under the mouse
  DefineVariable    dVisible,       DWORD,      FALSE
  DefineVariable    dActive,        DWORD,      TRUE    ;TTM_ACTIVATE
  DefineVariable    dMuted,         DWORD,      FALSE   ;Nothing is shown for this tool
  DefineVariable    dTracking,      DWORD,      FALSE   ;TTM_TRACKACTIVATE
  DefineVariable    TrackPos,       POINT,      {}
  DefineVariable    LastPos,        POINT,      {}      ;Mouse, screen coordinates
  DefineVariable    dHideTick,      DWORD,      0       ;[ms] When it was hidden
  DefineVariable    dInitial,       DWORD,      0       ;[ms]
  DefineVariable    dReshow,        DWORD,      0       ;[ms]
  DefineVariable    dAutoPop,       DWORD,      0       ;[ms]
  DefineVariable    dMaxWidth,      DWORD,      -1
  DefineVariable    pTitle,         PSTRING,    NULL
  DefineVariable    hTitleIcon,     HICON,      0
  DefineVariable    hTitleFont,     HFONT,      0
  DefineVariable    dTitleDpi,      DWORD,      0       ;DPI of hTitleFont
  DefineVariable    dTitleHeight,   DWORD,      0

  RedefineVariable  dBackColor,     NTC_FACE
  RedefineVariable  pClassName,     offset szNeoTooltipClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_TIP_TIMER_SHOW    equ   1
NEO_TIP_TIMER_POP     equ   2
NEO_TIP_TIMER_CHECK   equ   3
NEO_TIP_CHAIN         equ   500                         ;[ms] The next tool uses the reshow time
NEO_TIP_PADX          equ   8
NEO_TIP_PADY          equ   5
NEO_TIP_ICON          equ   16
NEO_TIP_ICONGAP       equ   6
NEO_TIP_CURSOR        equ   20                          ;Distance to the hot spot of the mouse

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.AddRectTip
; Purpose:    Show a text for an area of a window.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> RECT, client coordinates.
;             Arg3: ID of the area.
;             Arg4: -> Text or LPSTR_TEXTCALLBACK.
; Return:     eax = TRUE if it was added.

Method NeoTooltip.AddRectTip, uses xsi, hTool:HWND, pRect:PRECT, dID:DWORD, pText:PSTRING
  local TInfo:TOOLINFO

  SetObject xsi
  invoke MemZero, addr TInfo, sizeof(TOOLINFO)
  mov TInfo.cbSize, sizeof(TOOLINFO)
  mov TInfo.uFlags, TTF_SUBCLASS
  m2m TInfo.hwnd, hTool, xax
  mov eax, dID
  mov TInfo.uId, xax
  invoke MemClone, addr TInfo.rect, pRect, sizeof(RECT)
  m2m TInfo.lpszText, pText, xax
  OCall xsi.OnAddTool, 0, addr TInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.AddWndTip
; Purpose:    Show a text for a control.
; Arguments:  Arg1: Window HANDLE of the control.
;             Arg2: -> Text or LPSTR_TEXTCALLBACK.
; Return:     eax = TRUE if it was added.

Method NeoTooltip.AddWndTip, uses xsi, hTool:HWND, pText:PSTRING
  local TInfo:TOOLINFO

  SetObject xsi
  invoke MemZero, addr TInfo, sizeof(TOOLINFO)
  mov TInfo.cbSize, sizeof(TOOLINFO)
  mov TInfo.uFlags, TTF_SUBCLASS or TTF_IDISHWND
  mov TInfo.hwnd, $invoke(GetParent, hTool)
  m2m TInfo.uId, hTool, xax
  m2m TInfo.lpszText, pText, xax
  OCall xsi.OnAddTool, 0, addr TInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.DelTip
; Purpose:    Remove a tool.
; Arguments:  Arg1: Window HANDLE that contains the tool.
;             Arg2: ID of the area or window HANDLE of the control.
; Return:     Nothing.

Method NeoTooltip.DelTip, uses xsi, hTool:HWND, xToolID:XWORD
  SetObject xsi
  OCall xsi.FindTool, hTool, xToolID
  .if eax != -1
    OCall xsi.RemoveTool, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Done
; Purpose:    Finalize the NeoTooltip object.
; Arguments:  None.
; Return:     Nothing.

Method NeoTooltip.Done, uses xsi
  SetObject xsi
  .if [xsi].hWnd != 0
    invoke DestroyWindow, [xsi].hWnd                    ;OnNcDestroy resets hWnd
  .endif
  .while [xsi].Tools.dCount != 0
    OCall xsi.RemoveTool, 0
  .endw
  OCall [xsi].Tools::DataCollection.Done
  .if [xsi].pTitle != NULL
    invoke StrDispose, [xsi].pTitle
    m2z [xsi].pTitle
  .endif
  OCall xsi.FreeTitleFont
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.FillToolInfo
; Purpose:    Fill a TOOLINFO structure. The text is copied if there is a buffer.
; Arguments:  Arg1: -> NEO_TIP_TOOL.
;             Arg2: -> TOOLINFO.
; Return:     Nothing.

Method NeoTooltip.FillToolInfo, uses xbx xdi, pTool:POINTER, pInfo:POINTER
  mov xdi, pTool
  mov xbx, pInfo
  m2m [xbx].TOOLINFO.uFlags, [xdi].NEO_TIP_TOOL.dFlags, eax
  m2m [xbx].TOOLINFO.hwnd, [xdi].NEO_TIP_TOOL.hWnd, xax
  m2m [xbx].TOOLINFO.uId, [xdi].NEO_TIP_TOOL.xID, xax
  CloneRect [xbx].TOOLINFO.rect, [xdi].NEO_TIP_TOOL.Rct, xax
  .if [xbx].TOOLINFO.cbSize >= TOOLINFO.lParam + sizeof(LPARAM)
    m2m [xbx].TOOLINFO.lParam, [xdi].NEO_TIP_TOOL.lParam, xax
  .endif
  mov xax, [xbx].TOOLINFO.lpszText
  mov xdx, [xdi].NEO_TIP_TOOL.pText
  .if xax != NULL && xax != LPSTR_TEXTCALLBACK
    .if xdx == LPSTR_TEXTCALLBACK
      mov [xbx].TOOLINFO.lpszText, xdx
    .elseif xdx != NULL
      invoke StrCCopy, xax, xdx, 79                     ;Limit of Windows
    .else
      mov CHR ptr [xax], 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.FindTool
; Purpose:    Find a tool.
; Arguments:  Arg1: Window HANDLE that contains the tool.
;             Arg2: ID of the area or window HANDLE of the control.
; Return:     eax = Index or -1.

Method NeoTooltip.FindTool, uses xbx xsi, hTool:HWND, xToolID:XWORD
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Tools.dCount
    OCall [xsi].Tools::DataCollection.ItemAt, ebx
    mov xcx, hTool
    mov xdx, xToolID
    .if xdx == [xax].NEO_TIP_TOOL.xID && xcx == [xax].NEO_TIP_TOOL.hWnd
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.FreeTitleFont
; Purpose:    Delete the bold font of the title.
; Arguments:  None.
; Return:     Nothing.

Method NeoTooltip.FreeTitleFont, uses xsi
  SetObject xsi
  .if [xsi].hTitleFont != 0
    invoke DeleteObject, [xsi].hTitleFont
    m2z [xsi].hTitleFont
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.GetAccess
; Purpose:    Describe the window for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoTooltip.GetAccess, uses xbx, pInfo:PNEO_ACCESS_INFO
  SetObject xcx
  mov xbx, pInfo
  ACall xcx.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_ToolTipControlTypeId
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.GetTextFlags
; Purpose:    Return the flags for DrawText.
; Arguments:  None.
; Return:     eax = DT_xxx.

Method NeoTooltip.GetTextFlags
  SetObject xcx
  mov eax, DT_WORDBREAK or DT_EXPANDTABS or DT_HIDEPREFIX
  .ifBitSet [xcx].dStyle, TTS_NOPREFIX
    mov eax, DT_WORDBREAK or DT_EXPANDTABS or DT_NOPREFIX
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.GetTipText
; Purpose:    Return the text of a tool. The program is asked for it if necessary.
; Arguments:  Arg1: -> NEO_TIP_TOOL.
;             Arg2: -> Buffer.
;             Arg3: Size of the buffer in characters.
; Return:     Nothing.

Method NeoTooltip.GetTipText, uses xbx xdi xsi, pTool:POINTER, pBuffer:PSTRING, dChars:DWORD
  local DInfo:NMTTDISPINFO

  SetObject xsi
  mov xbx, pTool
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  dec dChars
  mov xax, [xbx].NEO_TIP_TOOL.pText
  .if xax == LPSTR_TEXTCALLBACK
    invoke MemZero, addr DInfo, sizeof(NMTTDISPINFO)
    lea xax, DInfo.szText
    mov DInfo.lpszText, xax
    m2m DInfo.uFlags, [xbx].NEO_TIP_TOOL.dFlags, eax
    m2m DInfo.lParam, [xbx].NEO_TIP_TOOL.lParam, xax
    OCall xsi.Notify, xbx, TTN_GETDISPINFO, addr DInfo
    mov xax, DInfo.lpszText
    .if xax != NULL && xax < 10000h
      invoke LoadString, DInfo.hinst, eax, xdi, dChars
    .elseif xax != NULL
      invoke StrCCopy, xdi, xax, dChars
    .endif
    .if DInfo.uFlags & TTF_DI_SETITEM                   ;Don't ask again
      OCall xsi.SetTipText, xbx, xdi, 0
    .endif
  .elseif xax != NULL
    invoke StrCCopy, xdi, xax, dChars
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.GetTitleFont
; Purpose:    Return the bold font of the title.
; Arguments:  None.
; Return:     xax = Font HANDLE.

Method NeoTooltip.GetTitleFont, uses xsi
  local LFont:LOGFONT

  SetObject xsi
  mov eax, [xsi].dDpi
  .if [xsi].hTitleFont == 0 || eax != [xsi].dTitleDpi
    OCall xsi.FreeTitleFont
    m2m [xsi].dTitleDpi, [xsi].dDpi, eax
    OCall xsi.OnGetFont, 0, 0
    mov xdx, xax
    invoke GetObject, xdx, sizeof(LOGFONT), addr LFont
    mov LFont.lfWeight, FW_BOLD
    mov [xsi].hTitleFont, $invoke(CreateFontIndirect, addr LFont)
  .endif
  mov xax, [xsi].hTitleFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.GetTool
; Purpose:    Find the tool of a TOOLINFO structure.
; Arguments:  Arg1: -> TOOLINFO.
; Return:     xax -> NEO_TIP_TOOL or NULL.

Method NeoTooltip.GetTool, uses xsi, pInfo:POINTER
  SetObject xsi
  mov xdx, pInfo
  xor eax, eax
  .if xdx != NULL
    mov xax, [xdx].TOOLINFO.uId
    mov xdx, [xdx].TOOLINFO.hwnd
    OCall xsi.FindTool, xdx, xax
    .if eax == -1
      xor eax, eax
    .else
      OCall [xsi].Tools::DataCollection.ItemAt, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.GetToolWnd
; Purpose:    Return the window that gets the mouse messages of a tool.
; Arguments:  Arg1: -> NEO_TIP_TOOL.
; Return:     xax = Window HANDLE.

Method NeoTooltip.GetToolWnd,, pTool:POINTER
  mov xdx, pTool
  mov xax, [xdx].NEO_TIP_TOOL.hWnd
  .if [xdx].NEO_TIP_TOOL.dFlags & TTF_IDISHWND
    mov xax, [xdx].NEO_TIP_TOOL.xID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Hide
; Purpose:    Hide the text.
; Arguments:  None.
; Return:     Nothing.

Method NeoTooltip.Hide, uses xsi
  local Header:NMHDR

  SetObject xsi
  .if [xsi].hWnd != 0
    invoke KillTimer, [xsi].hWnd, NEO_TIP_TIMER_SHOW
    .if [xsi].dVisible != FALSE
      m2z [xsi].dVisible
      invoke KillTimer, [xsi].hWnd, NEO_TIP_TIMER_POP
      invoke KillTimer, [xsi].hWnd, NEO_TIP_TIMER_CHECK
      invoke ShowWindow, [xsi].hWnd, SW_HIDE
      mov [xsi].dHideTick, $32($invoke(GetTickCount))
      .if [xsi].pCurTool != NULL
        OCall xsi.Notify, [xsi].pCurTool, TTN_POP, addr Header
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Init
; Purpose:    Create the hidden window.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window HANDLE of the owner.
;             Arg3: Style: TTS_ALWAYSTIP, TTS_NOPREFIX.
; Return:     Nothing.

Method NeoTooltip.Init, uses xsi, pOwner:POINTER, hOwnerWnd:HWND, dTipStyle:DWORD
  SetObject xsi
  OCall [xsi].Tools::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  OCall xsi.SetDelay, TTDT_AUTOMATIC, -1
  mov eax, dTipStyle
  or eax, WS_POPUP
  invoke CreateWindowEx, WS_EX_TOPMOST or WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE, \
                         [xsi].pClassName, NULL, eax, 0, 0, 0, 0, hOwnerWnd, 0, hInstance, pSelf
  DCall xsi::NeoWindow.Init, pOwner, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.InitRes
; Purpose:    Initialize the object of a window created with the window class.
; Arguments:  Arg1: Window HANDLE.
; Return:     Nothing.

Method NeoTooltip.InitRes, uses xsi, hTip:HWND
  SetObject xsi
  OCall [xsi].Tools::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  OCall xsi.SetDelay, TTDT_AUTOMATIC, -1
  ACall xsi.InitRes, hTip
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Measure
; Purpose:    Compute the size of the window.
; Arguments:  Arg1: -> POINT that receives width and height.
;             Arg2: Largest width.
; Return:     Nothing.

Method NeoTooltip.Measure, uses xbx xdi xsi, pSize:PPOINT, dLimit:DWORD
  local hDC:HDC, hPrevFont:HFONT, Rct:RECT, cText[1024]:CHR, dGap:DWORD

  SetObject xsi
  mov xdi, pSize
  mov dGap, $32($OCall(xsi.Scale, 2*NEO_TIP_PADX))
  mov ebx, dLimit
  sub ebx, eax
  invoke MemZero, addr Rct, sizeof(RECT)
  mov Rct.right, ebx
  invoke GetWindowText, [xsi].hWnd, addr cText, lengthof cText
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  mov ebx, $32($OCall(xsi.GetTextFlags))
  or ebx, DT_CALCRECT
  invoke DrawText, hDC, addr cText, -1, addr Rct, ebx
  mov eax, Rct.right
  add eax, dGap
  mov [xdi].POINT.x, eax
  mov ebx, $32($OCall(xsi.Scale, 2*NEO_TIP_PADY))
  add ebx, Rct.bottom
  mov [xdi].POINT.y, ebx
  m2z [xsi].dTitleHeight
  .if [xsi].pTitle != NULL
    OCall xsi.GetTitleFont
    invoke SelectObject, hDC, xax
    invoke MemZero, addr Rct, sizeof(RECT)
    invoke DrawText, hDC, [xsi].pTitle, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
    mov ebx, Rct.right
    add ebx, dGap
    .if [xsi].hTitleIcon != 0
      OCall xsi.Scale, NEO_TIP_ICON
      sMax eax, Rct.bottom, ecx
      mov Rct.bottom, ecx
      OCall xsi.Scale, NEO_TIP_ICON + NEO_TIP_ICONGAP
      add ebx, eax
    .endif
    sMax [xdi].POINT.x, ebx, eax
    mov [xdi].POINT.x, eax
    OCall xsi.Scale, 3
    add eax, Rct.bottom
    mov [xsi].dTitleHeight, eax
    add [xdi].POINT.y, eax
  .endif
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Notify
; Purpose:    Send a WM_NOTIFY message to the window that contains the tool.
; Arguments:  Arg1: -> NEO_TIP_TOOL.
;             Arg2: TTN_xxx.
;             Arg3: -> NMHDR to fill.
; Return:     xax = Result of the message.

Method NeoTooltip.Notify, uses xbx xdi, pTool:POINTER, dCode:DWORD, pHeader:POINTER
  SetObject xcx
  mov xbx, pTool
  mov xdi, pHeader
  m2m [xdi].NMHDR.hwndFrom, [xcx].hWnd, xax
  m2m [xdi].NMHDR.idFrom, [xbx].NEO_TIP_TOOL.xID, xax
  mov eax, dCode
  mov [xdi].NMHDR.code, eax
  invoke SendMessage, [xbx].NEO_TIP_TOOL.hWnd, WM_NOTIFY, [xdi].NMHDR.idFrom, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnActivateTip
; Purpose:    Event procedure for TTM_ACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnActivateTip,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].dActive, DWORD ptr wParam, eax
  .if eax == FALSE
    OCall xcx.Hide
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnAddTool
; Purpose:    Event procedure for TTM_ADDTOOL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the tool was added.

Method NeoTooltip.OnAddTool, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  .if xbx != NULL
    MemAlloc sizeof(NEO_TIP_TOOL), MEM_INIT_ZERO
    .if xax != NULL
      mov xdi, xax
      m2m [xdi].NEO_TIP_TOOL.hWnd, [xbx].TOOLINFO.hwnd, xax
      m2m [xdi].NEO_TIP_TOOL.xID, [xbx].TOOLINFO.uId, xax
      OCall xsi.CopyToolInfo, xdi, xbx
      OCall xsi.SetTipText, xdi, [xbx].TOOLINFO.lpszText, [xbx].TOOLINFO.hinst
      OCall [xsi].Tools::DataCollection.Insert, xdi
      .ifBitSet [xdi].NEO_TIP_TOOL.dFlags, TTF_SUBCLASS
        OCall xsi.GetToolWnd, xdi
        mov xdi, xax
        invoke SetWindowSubclass, xdi, $MethodAddr(NeoTooltip.SubclassProc), xsi, xsi
      .endif
      mov eax, TRUE
    .endif
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnAdjustRect
; Purpose:    Event procedure for TTM_ADJUSTRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE. wParam = TRUE: area of the text => window, FALSE: window => text.


Method NeoTooltip.OnAdjustRect, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  .if xbx == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov edi, $32($OCall(xsi.Scale, NEO_TIP_PADX))
  OCall xsi.Scale, NEO_TIP_PADY
  .if wParam != FALSE
    neg edi
    neg eax
  .endif
  add [xbx].RECT.left, edi
  sub [xbx].RECT.right, edi
  add [xbx].RECT.top, eax
  sub [xbx].RECT.bottom, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnDelTool
; Purpose:    Event procedure for TTM_DELTOOL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnDelTool,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, lParam
  .if xax != NULL
    mov xdx, [xax].TOOLINFO.hwnd
    mov xax, [xax].TOOLINFO.uId
    OCall xcx.DelTip, xdx, xax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message. Leave the windows with tools.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].pCurTool                                    ;No notifications any more
  OCall xsi.Hide
  .while [xsi].Tools.dCount != 0
    OCall xsi.RemoveTool, 0
  .endw
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnEnumTools
; Purpose:    Event procedure for TTM_ENUMTOOLS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the tool exists.

Method NeoTooltip.OnEnumTools, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ecx, DWORD ptr wParam
  xor eax, eax
  .if ecx < [xsi].Tools.dCount
    mov edx, ecx
    OCall [xsi].Tools::DataCollection.ItemAt, edx
    OCall xsi.FillToolInfo, xax, lParam
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetBkColor
; Purpose:    Event procedure for TTM_GETTIPBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = COLORREF. It comes from the theme and can't be set.


Method NeoTooltip.OnGetBkColor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetColor, NTC_FACE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetBubble
; Purpose:    Event procedure for TTM_GETBUBBLESIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = LOWORD: width, HIWORD: height.

Method NeoTooltip.OnGetBubble, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Dim:POINT, cText[1024]:CHR, dLimit:DWORD

  SetObject xsi
  OCall xsi.GetTool, lParam
  .if xax != NULL
    mov xbx, xax
    OCall xsi.GetTipText, xbx, addr cText, lengthof cText
    invoke SetWindowText, [xsi].hWnd, addr cText
    mov eax, [xsi].dMaxWidth
    uMin eax, 7FFFh, eax
    mov dLimit, eax
    OCall xsi.Measure, addr Dim, dLimit
    mov eax, Dim.y
    shl eax, 16
    or eax, Dim.x
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetCount
; Purpose:    Event procedure for TTM_GETTOOLCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of tools.

Method NeoTooltip.OnGetCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Tools.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetCurrent
; Purpose:    Event procedure for TTM_GETCURRENTTOOL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if a text is visible.

Method NeoTooltip.OnGetCurrent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if [xsi].pCurTool != NULL && [xsi].dVisible != FALSE
    .if lParam != NULL
      OCall xsi.FillToolInfo, [xsi].pCurTool, lParam
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetDelay
; Purpose:    Event procedure for TTM_GETDELAYTIME message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = [ms] Time.

Method NeoTooltip.OnGetDelay,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dInitial
  .if wParam == TTDT_AUTOPOP
    mov eax, [xcx].dAutoPop
  .elseif wParam == TTDT_RESHOW
    mov eax, [xcx].dReshow
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetInfo
; Purpose:    Event procedure for TTM_GETTOOLINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the tool exists.

Method NeoTooltip.OnGetInfo, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetTool, lParam
  .if xax != NULL
    OCall xsi.FillToolInfo, xax, lParam
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetMaxWidth
; Purpose:    Event procedure for TTM_GETMAXTIPWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width.

Method NeoTooltip.OnGetMaxWidth,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dMaxWidth
  if TARGET_BITNESS eq 64
    cdqe                                                ;-1 is possible
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetTextColor
; Purpose:    Event procedure for TTM_GETTIPTEXTCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = COLORREF. It comes from the theme and can't be set.


Method NeoTooltip.OnGetTextColor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetColor, NTC_TEXT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnGetTipText
; Purpose:    Event procedure for TTM_GETTEXT message. The first parameter is the size of the buffer, 0 = 80.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnGetTipText, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetTool, lParam
  .if xax != NULL
    mov edx, DWORD ptr wParam
    .if edx == 0
      mov edx, 80
    .endif
    mov ebx, edx
    mov xdx, lParam
    mov xdi, [xdx].TOOLINFO.lpszText
    OCall xsi.GetTipText, xax, xdi, ebx
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnHitTest
; Purpose:    Event procedure for TTM_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if a tool is at the position.


Method NeoTooltip.OnHitTest, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.ToolAt, [xbx].TTHITTESTINFO.hwnd, [xbx].TTHITTESTINFO.pt.x, [xbx].TTHITTESTINFO.pt.y
  .if xax != NULL
    lea xbx, [xbx].TTHITTESTINFO.ti
    OCall xsi.FillToolInfo, xax, xbx
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnNcHitTest
; Purpose:    Event procedure for WM_NCHITTEST message. The mouse goes through.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = HTTRANSPARENT.

Method NeoTooltip.OnNcHitTest,, wParam:WPARAM, lParam:LPARAM
  mov xax, HTTRANSPARENT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnNewRect
; Purpose:    Event procedure for TTM_NEWTOOLRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnNewRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetTool, lParam
  .if xax != NULL
    mov xbx, lParam
    CloneRect [xax].NEO_TIP_TOOL.Rct, [xbx].TOOLINFO.rect, xcx
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnPop
; Purpose:    Event procedure for TTM_POP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnPop,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Hide
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnPopup
; Purpose:    Event procedure for TTM_POPUP message. Show the text of the tool under the mouse now.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnPopup, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ToolAtMouse
  .if xax != NULL
    OCall xsi.Show, xax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnRelay
; Purpose:    Event procedure for TTM_RELAYEVENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnRelay, uses xbx, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xbx, lParam
  .if xbx != NULL
    OCall xcx.Relay, [xbx].MSG.hwnd, [xbx].MSG.message, [xbx].MSG.lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnSetDelay
; Purpose:    Event procedure for TTM_SETDELAYTIME message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnSetDelay,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  movsx eax, SWORD ptr lParam
  OCall xcx.SetDelay, DWORD ptr wParam, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnSetInfo
; Purpose:    Event procedure for TTM_SETTOOLINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnSetInfo, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetTool, lParam
  .if xax != NULL
    mov xbx, xax
    OCall xsi.CopyToolInfo, xbx, lParam
    OCall xsi.OnUpdateText, 0, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnSetMaxWidth
; Purpose:    Event procedure for TTM_SETMAXTIPWIDTH message. -1 = the monitor is the limit.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous width.

Method NeoTooltip.OnSetMaxWidth,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dMaxWidth
  m2m [xcx].dMaxWidth, DWORD ptr lParam, edx
  if TARGET_BITNESS eq 64
    cdqe                                                ;-1 is possible
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnSetTitle
; Purpose:    Event procedure for TTM_SETTITLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoTooltip.OnSetTitle, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].pTitle != NULL
    invoke StrDispose, [xsi].pTitle
    m2z [xsi].pTitle
  .endif
  mov xax, lParam
  .if xax != NULL && CHR ptr [xax] != 0
    mov [xsi].pTitle, $invoke(StrNew, xax)
  .endif
  mov xax, wParam
  .if xax >= TTI_INFO && xax <= TTI_ERROR_LARGE
    .if xax == TTI_WARNING || xax == TTI_WARNING_LARGE
      invoke LoadIcon, 0, IDI_WARNING
    .elseif xax == TTI_ERROR || xax == TTI_ERROR_LARGE
      invoke LoadIcon, 0, IDI_ERROR
    .else
      invoke LoadIcon, 0, IDI_INFORMATION
    .endif
  .endif
  mov [xsi].hTitleIcon, xax                             ;Icon of the program or zero
  .if [xsi].dVisible != FALSE
    OCall xsi.Show, [xsi].pCurTool
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.CopyToolInfo
; Purpose:    Copy flags, area and value of a TOOLINFO structure.
; Arguments:  Arg1: -> NEO_TIP_TOOL.
;             Arg2: -> TOOLINFO.
; Return:     Nothing.

Method NeoTooltip.CopyToolInfo, uses xbx xdi, pTool:POINTER, pInfo:POINTER
  mov xdi, pTool
  mov xbx, pInfo
  m2m [xdi].NEO_TIP_TOOL.dFlags, [xbx].TOOLINFO.uFlags, eax
  CloneRect [xdi].NEO_TIP_TOOL.Rct, [xbx].TOOLINFO.rect, xax
  .if [xbx].TOOLINFO.cbSize >= TOOLINFO.lParam + sizeof(LPARAM)
    m2m [xdi].NEO_TIP_TOOL.lParam, [xbx].TOOLINFO.lParam, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnTimer
; Purpose:    Event procedure for WM_TIMER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NEO_TIP_TIMER_SHOW
    invoke KillTimer, [xsi].hWnd, NEO_TIP_TIMER_SHOW
    OCall xsi.ToolAtMouse
    .if xax != NULL && xax == [xsi].pCurTool && [xsi].dActive != FALSE
      invoke GetActiveWindow
      .if xax != 0 || ([xsi].dStyle & TTS_ALWAYSTIP)
        OCall xsi.Show, [xsi].pCurTool
      .endif
    .elseif xax == NULL
      mov [xsi].pCurTool, xax
    .endif
  .elseif wParam == NEO_TIP_TIMER_POP
    OCall xsi.Hide
    m2z [xsi].dHideTick
    mov [xsi].dMuted, TRUE                              ;Until the mouse leaves the tool
  .elseif wParam == NEO_TIP_TIMER_CHECK
    OCall xsi.ToolAtMouse
    .if xax != [xsi].pCurTool
      OCall xsi.Hide
      m2z [xsi].pCurTool
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnTrackActivate
; Purpose:    Event procedure for TTM_TRACKACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnTrackActivate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetTool, lParam
  .if xax != NULL
    mov xbx, xax
    OCall xsi.Hide
    m2z [xsi].dTracking
    m2z [xsi].pCurTool
    .if wParam != FALSE
      mov [xsi].dTracking, TRUE
      OCall xsi.Show, xbx
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnTrackPos
; Purpose:    Event procedure for TTM_TRACKPOSITION message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnTrackPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  PntS2Pnt [xcx].TrackPos, lParam
  .if [xcx].dTracking != FALSE && [xcx].dVisible != FALSE
    OCall xcx.Show, [xcx].pCurTool
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnUpdateText
; Purpose:    Event procedure for TTM_UPDATETIPTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnUpdateText, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetTool, lParam
  .if xax != NULL
    mov xbx, xax
    mov xax, lParam
    mov xdx, [xax].TOOLINFO.lpszText
    mov xax, [xax].TOOLINFO.hinst
    mov xdi, xdx
    OCall xsi.SetTipText, xbx, xdi, xax
    .if xbx == [xsi].pCurTool && [xsi].dVisible != FALSE
      OCall xsi.Show, xbx
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.OnUpdateTip
; Purpose:    Event procedure for TTM_UPDATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTooltip.OnUpdateTip,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Paint
; Purpose:    Paint frame, title and text.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoTooltip.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dPixel:DWORD, hPrevFont:HFONT, dIcon:DWORD, dColor:COLORREF

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.GetColor, NTC_BORDER
  OCall xsi.FillBox, addr Rct, 0, eax
  mov ebx, $32($OCall(xsi.Scale, 1))
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, NTC_FACE
  OCall xsi.FillBox, addr Rct, 0, eax
  neg ebx
  GrowRect Rct, ebx
  mov ebx, $32($OCall(xsi.Scale, NEO_TIP_PADX))
  add Rct.left, ebx
  mov ebx, $32($OCall(xsi.Scale, NEO_TIP_PADY))
  add Rct.top, ebx
  mov dColor, $32($OCall(xsi.GetColor, NTC_TEXT))
  .if [xsi].pTitle != NULL
    invoke GdiFlush
    mov edi, Rct.left
    .if [xsi].hTitleIcon != 0
      mov dIcon, $32($OCall(xsi.Scale, NEO_TIP_ICON))
      invoke DrawIconEx, [xsi].Canvas.hDC, Rct.left, Rct.top, [xsi].hTitleIcon, dIcon, dIcon, \
                         0, 0, DI_NORMAL
      mov ebx, $32($OCall(xsi.Scale, NEO_TIP_ICON + NEO_TIP_ICONGAP))
      add Rct.left, ebx
    .endif
    OCall xsi.GetTitleFont
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
    invoke SetTextColor, [xsi].Canvas.hDC, dColor
    invoke DrawText, [xsi].Canvas.hDC, [xsi].pTitle, -1, addr Rct, \
                     DT_SINGLELINE or DT_NOPREFIX or DT_END_ELLIPSIS
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    invoke GdiFlush
    mov Rct.left, edi
    mov eax, [xsi].dTitleHeight
    add Rct.top, eax
  .endif
  mov ebx, $32($OCall(xsi.Scale, NEO_TIP_PADX))
  sub Rct.right, ebx
  mov ebx, $32($OCall(xsi.GetTextFlags))
  OCall xsi.DrawLabel, addr Rct, dColor, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.PartAt
; Purpose:    It has no part that can be pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NEO_PART_NONE.

Method NeoTooltip.PartAt,, sdX:SDWORD, sdY:SDWORD
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Relay
; Purpose:    Process a mouse message of a window with tools.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Message.
;             Arg3: Second message parameter.
; Return:     Nothing.

Method NeoTooltip.Relay, uses xbx xdi xsi, hTool:HWND, dMessage:DWORD, lParam:LPARAM
  local Pnt:POINT, dDelay:DWORD

  SetObject xsi
  mov eax, dMessage
  .if [xsi].dTracking != FALSE || [xsi].hWnd == 0
    ;The program controls it
  .elseif eax == WM_MOUSEMOVE
    PntS2Pnt Pnt, lParam
    mov xdi, $OCall(xsi.ToolAt, hTool, Pnt.x, Pnt.y)
    invoke GetCursorPos, addr Pnt
    mov ebx, FALSE                                      ;ebx = TRUE: the mouse has moved
    mov eax, Pnt.x
    mov ecx, Pnt.y
    .if eax != [xsi].LastPos.x || ecx != [xsi].LastPos.y
      inc ebx
      mov [xsi].LastPos.x, eax
      mov [xsi].LastPos.y, ecx
    .endif
    .if xdi != [xsi].pCurTool
      OCall xsi.Hide
      m2z [xsi].dMuted
      mov [xsi].pCurTool, xdi
      mov ebx, TRUE
    .endif
    .if xdi != NULL && ebx != FALSE && [xsi].dVisible == FALSE && [xsi].dMuted == FALSE
      mov eax, [xsi].dInitial
      mov dDelay, eax
      invoke GetTickCount
      sub eax, [xsi].dHideTick
      .if eax < NEO_TIP_CHAIN                           ;From tool to tool
        m2m dDelay, [xsi].dReshow, eax
      .endif
      invoke SetTimer, [xsi].hWnd, NEO_TIP_TIMER_SHOW, dDelay, NULL
    .endif
  .elseif (eax >= WM_LBUTTONDOWN && eax <= WM_MOUSEWHEEL) || eax == WM_KEYDOWN || eax == WM_SYSKEYDOWN
    .if eax != WM_LBUTTONUP && eax != WM_RBUTTONUP && eax != WM_MBUTTONUP
      OCall xsi.Hide
      m2z [xsi].dHideTick
      mov [xsi].dMuted, TRUE                            ;Until the mouse leaves the tool
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.RemoveTool
; Purpose:    Remove a tool.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoTooltip.RemoveTool, uses xbx xdi xsi, dIndex:DWORD
  local hToolWnd:HWND

  SetObject xsi
  OCall [xsi].Tools::DataCollection.ItemAt, dIndex
  mov xbx, xax
  .if xbx == [xsi].pCurTool
    OCall xsi.Hide
    m2z [xsi].pCurTool
  .endif
  OCall xsi.GetToolWnd, xbx
  mov hToolWnd, xax
  OCall xsi.SetTipText, xbx, NULL, 0
  OCall [xsi].Tools::DataCollection.DisposeAt, dIndex

  ;Is there another tool in the same window?
  xor edi, edi
  .while edi < [xsi].Tools.dCount
    OCall [xsi].Tools::DataCollection.ItemAt, edi
    .if [xax].NEO_TIP_TOOL.dFlags & TTF_SUBCLASS
      OCall xsi.GetToolWnd, xax
      .break .if xax == hToolWnd
    .endif
    inc edi
  .endw
  .if edi >= [xsi].Tools.dCount
    invoke RemoveWindowSubclass, hToolWnd, $MethodAddr(NeoTooltip.SubclassProc), xsi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.SetDelay
; Purpose:    Set a time.
; Arguments:  Arg1: TTDT_xxx.
;             Arg2: [ms] Time, -1 = default.
; Return:     Nothing.

Method NeoTooltip.SetDelay, uses xbx xsi, dKind:DWORD, sdTime:SDWORD
  SetObject xsi
  mov ebx, sdTime
  .if dKind == TTDT_AUTOMATIC
    .if SDWORD ptr ebx < 0
      invoke GetDoubleClickTime
      mov ebx, eax
    .endif
    mov [xsi].dInitial, ebx
    imul eax, ebx, 10
    mov [xsi].dAutoPop, eax
    mov eax, ebx
    xor edx, edx
    mov ecx, 5
    div ecx
    mov [xsi].dReshow, eax
  .else
    .if SDWORD ptr ebx < 0
      invoke GetDoubleClickTime
      mov ebx, eax
      .if dKind == TTDT_AUTOPOP
        imul ebx, ebx, 10
      .elseif dKind == TTDT_RESHOW
        xor edx, edx
        mov ecx, 5
        div ecx
        mov ebx, eax
      .endif
    .endif
    .if dKind == TTDT_AUTOPOP
      mov [xsi].dAutoPop, ebx
    .elseif dKind == TTDT_RESHOW
      mov [xsi].dReshow, ebx
    .elseif dKind == TTDT_INITIAL
      mov [xsi].dInitial, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.SetTipText
; Purpose:    Set the text of a tool. It is copied.
; Arguments:  Arg1: -> NEO_TIP_TOOL.
;             Arg2: -> Text, ID of a string resource, LPSTR_TEXTCALLBACK or NULL.
;             Arg3: Instance HANDLE of the resource.
; Return:     Nothing.

Method NeoTooltip.SetTipText, uses xbx xsi, pTool:POINTER, pText:PSTRING, hInst:HANDLE
  local cBuffer[512]:CHR

  SetObject xsi
  mov xbx, pTool
  .if [xbx].NEO_TIP_TOOL.pText != NULL && [xbx].NEO_TIP_TOOL.pText != LPSTR_TEXTCALLBACK
    invoke StrDispose, [xbx].NEO_TIP_TOOL.pText
  .endif
  mov xax, pText
  .if xax != NULL && xax != LPSTR_TEXTCALLBACK
    .if xax < 10000h
      mov edx, eax
      invoke LoadString, hInst, edx, addr cBuffer, lengthof cBuffer
      .if eax != 0
        invoke StrNew, addr cBuffer
      .endif
    .else
      invoke StrNew, xax
    .endif
  .endif
  mov [xbx].NEO_TIP_TOOL.pText, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Show
; Purpose:    Show the text of a tool.
; Arguments:  Arg1: -> NEO_TIP_TOOL.
; Return:     Nothing.

Method NeoTooltip.Show, uses xbx xdi xsi, pTool:POINTER
  local cText[1024]:CHR, Pnt:POINT, Dim:POINT, MonInfo:MONITORINFO, Rct:RECT, dLimit:DWORD
  local Header:NMHDR, sdBelow:SDWORD, dFlags:DWORD

  SetObject xsi
  mov xbx, pTool
  assume xbx:ptr NEO_TIP_TOOL
  mov [xsi].pCurTool, xbx
  OCall xsi.GetTipText, xbx, addr cText, lengthof cText
  .if CHR ptr cText == 0 && [xsi].pTitle == NULL
    OCall xsi.Hide
    ExitMethod
  .endif
  invoke SetWindowText, [xsi].hWnd, addr cText

  ;The monitor and with it the DPI
  .if [xsi].dTracking != FALSE
    m2m Pnt.x, [xsi].TrackPos.x, eax
    m2m Pnt.y, [xsi].TrackPos.y, eax
  .else
    invoke GetCursorPos, addr Pnt
  .endif
  mov xdi, $invoke(MonitorFromPoint, Pnt, MONITOR_DEFAULTTONEAREST)
  mov MonInfo.cbSize, sizeof(MONITORINFO)
  invoke GetMonitorInfo, xdi, addr MonInfo
  .if [xsi].dVisible == FALSE
    invoke SetWindowPos, [xsi].hWnd, NULL, Pnt.x, Pnt.y, 0, 0, \
                         SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
  .endif
  mov eax, MonInfo.rcWork.right
  sub eax, MonInfo.rcWork.left
  .if [xsi].dMaxWidth != -1
    mov ecx, [xsi].dMaxWidth
    .if ecx < eax
      mov eax, ecx
    .endif
  .endif
  mov dLimit, eax
  OCall xsi.Measure, addr Dim, dLimit

  ;Place: below the mouse or below the middle of the tool
  mov edi, Pnt.y                                        ;Upper side, if there is no place below
  .if [xsi].dTracking == FALSE
    mov sdBelow, $32($OCall(xsi.Scale, NEO_TIP_CURSOR))
    .if [xbx].dFlags & TTF_CENTERTIP
      .if [xbx].dFlags & TTF_IDISHWND
        invoke GetWindowRect, HWND ptr [xbx].xID, addr Rct
      .else
        CloneRect Rct, [xbx].Rct, xax
        invoke MapWindowPoints, [xbx].hWnd, 0, addr Rct, 2
      .endif
      mov edi, Rct.top
      mov eax, Rct.left
      add eax, Rct.right
      sub eax, Dim.x
      sar eax, 1
      mov Pnt.x, eax
      m2m Pnt.y, Rct.bottom, eax
      mov sdBelow, $32($OCall(xsi.Scale, 4))
    .endif
    mov eax, sdBelow
    add Pnt.y, eax
    mov eax, Pnt.y
    add eax, Dim.y
    .if SDWORD ptr eax > MonInfo.rcWork.bottom
      sub edi, Dim.y
      mov eax, $32($OCall(xsi.Scale, 4))
      sub edi, eax
      mov Pnt.y, edi
    .endif
  .endif
  mov eax, MonInfo.rcWork.right
  sub eax, Dim.x
  sMin eax, Pnt.x, eax
  sMax eax, MonInfo.rcWork.left, eax
  mov Pnt.x, eax
  mov eax, MonInfo.rcWork.bottom
  sub eax, Dim.y
  sMin eax, Pnt.y, eax
  sMax eax, MonInfo.rcWork.top, eax
  mov Pnt.y, eax

  invoke SetWindowPos, [xsi].hWnd, HWND_TOPMOST, Pnt.x, Pnt.y, Dim.x, Dim.y, SWP_NOACTIVATE
  OCall xsi.Invalidate
  .if [xsi].dVisible == FALSE
    mov [xsi].dVisible, TRUE
    OCall xsi.Notify, xbx, TTN_SHOW, addr Header        ;The program can move it
    invoke ShowWindow, [xsi].hWnd, SW_SHOWNOACTIVATE
    .if [xsi].dTracking == FALSE
      invoke SetTimer, [xsi].hWnd, NEO_TIP_TIMER_POP, [xsi].dAutoPop, NULL
      invoke SetTimer, [xsi].hWnd, NEO_TIP_TIMER_CHECK, 100, NULL
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.ToolAt
; Purpose:    Find the tool at a position.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     xax -> NEO_TIP_TOOL or NULL.

Method NeoTooltip.ToolAt, uses xbx xdi xsi, hTool:HWND, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Tools.dCount
    OCall [xsi].Tools::DataCollection.ItemAt, ebx
    mov xdi, xax
    OCall xsi.GetToolWnd, xdi
    .if xax == hTool && !([xdi].NEO_TIP_TOOL.dFlags & TTF_TRACK)
      mov eax, sdX
      mov ecx, sdY
      .if ([xdi].NEO_TIP_TOOL.dFlags & TTF_IDISHWND) || \
          (SDWORD ptr eax >= [xdi].NEO_TIP_TOOL.Rct.left && SDWORD ptr eax < [xdi].NEO_TIP_TOOL.Rct.right && \
           SDWORD ptr ecx >= [xdi].NEO_TIP_TOOL.Rct.top && SDWORD ptr ecx < [xdi].NEO_TIP_TOOL.Rct.bottom)
        mov xax, xdi
        ExitMethod
      .endif
    .endif
    inc ebx
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.ToolAtMouse
; Purpose:    Find the tool under the mouse.
; Arguments:  None.
; Return:     xax -> NEO_TIP_TOOL or NULL.

Method NeoTooltip.ToolAtMouse, uses xbx xsi
  local Pnt:POINT

  SetObject xsi
  invoke GetCursorPos, addr Pnt
  mov xbx, $invoke(WindowFromPoint, Pnt)
  invoke ScreenToClient, xbx, addr Pnt
  OCall xsi.ToolAt, xbx, Pnt.x, Pnt.y
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoTooltip.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoTooltipClass, $MethodAddr(NeoTooltip.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.SubclassProc
; Purpose:    Window procedure of the windows with tools. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Arg4: ID.
;             Arg5: -> NeoTooltip.
; Return:     xax = Result of the message.

Method NeoTooltip.SubclassProc, uses xbx xdi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, \
                                xID:UINT_PTR, xRefData:DWORD_PTR
  mov xbx, xRefData
  mov eax, uMsg
  .if eax == WM_NCDESTROY
    ;The tools go with their window
    mov edi, [xbx].$Obj(NeoTooltip).Tools.dCount
    .while edi != 0
      dec edi
      OCall [xbx].$Obj(NeoTooltip).Tools::DataCollection.ItemAt, edi
      OCall xbx::NeoTooltip.GetToolWnd, xax
      .if xax == pSelf
        OCall xbx::NeoTooltip.RemoveTool, edi
      .endif
    .endw
  .elseif (eax >= WM_MOUSEFIRST && eax <= WM_MOUSEWHEEL) || eax == WM_KEYDOWN || eax == WM_SYSKEYDOWN
    OCall xbx::NeoTooltip.Relay, pSelf, uMsg, lParam
  .endif
  invoke DefSubclassProc, pSelf, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTooltip.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoTooltip.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoTooltipID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
