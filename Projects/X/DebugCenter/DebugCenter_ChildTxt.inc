; ==================================================================================================
; Title:      DebugCenter_ChildTxt.inc
; Author:     G. Friedrich
; Version:    See DebugCenter.asm
; Purpose:    ObjAsm DebugCenter text MDI child window.
; ==================================================================================================

EDTSTYLE    equ     WS_CHILD or WS_VISIBLE or WS_TABSTOP or \
                    WS_VSCROLL or WS_HSCROLL or ES_AUTOVSCROLL or ES_AUTOHSCROLL or \
                    ES_MULTILINE or ES_WANTRETURN or ES_NOHIDESEL or \
                    ES_DISABLENOSCROLL

IDC_RICHEDIT        equ     100

CStr szDbgMdiChildTxtClass, "OAC_DbgMdiChildTxt"                ;Debug Center Child
CStr szPropREdtIptor,       "OAP_REdtIptor"

CALC_KEY_TIMEOUT  equ   1000

; --------------------------------------------------------------------------------------------------

Object REdtIptor, REDT_IPTOR_ID, MsgInterceptor
  VirtualMethod     OpenSciCalc
  VirtualMethod     SendToCalc
  RedefineMethod    WndProc,          DWORD, WPARAM, LPARAM

  VirtualEvent      OnDropFiles,      WM_DROPFILES
  VirtualEvent      OnKeyDown,        WM_KEYDOWN
  VirtualEvent      OnNotify,         WM_NOTIFY
  VirtualEvent      OnLButtonDown,    WM_LBUTTONDOWN
  VirtualEvent      OnLButtonUp,      WM_LBUTTONUP
  VirtualEvent      OnMouseMove,      WM_MOUSEMOVE
  VirtualEvent      OnRButtonDown,    WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,      WM_RBUTTONUP

  DefineVariable    hCalcWnd,         HWND,       0             ;Calculator window handle
  DefineVariable    hCalcEditWnd,     HWND,       0             ;Calculator Edit window handle
  DefineVariable    hCalcPrc,         HANDLE,     0             ;Calculator process handle
  DefineVariable    pFindDialog,      $ObjPtr(DialogFindText), NULL
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object DbgMdiChildTxt, DBG_MDI_CHILD_TXT_ID, DbgMdiChild
  RedefineMethod    ClpBrdClear
  RedefineMethod    ClpBrdCopy
  RedefineMethod    ClpBrdCut
  RedefineMethod    ClpBrdPaste
  RedefineMethod    ClpBrdSetBtns
  RedefineMethod    DpiApply
  RedefineMethod    Erase
  RedefineMethod    Done
  RedefineMethod    Init,             POINTER, PSTRINGW, HFONT, DWORD
  RedefineMethod    OnMdiActivate,    WPARAM, LPARAM
  RedefineMethod    OnSize,           WPARAM, LPARAM
  RedefineMethod    Open,             PSTRING
  RedefineMethod    PrnDrawPage,      POINTER, HDC, DWORD       ;-> PRINTJOB, DC, Page index
  RedefineMethod    PrnHasSelection
  RedefineMethod    PrnLayout,        POINTER, DWORD            ;-> PRINTJOB, Selection only
  RedefineMethod    SaveAs,           PSTRING, PSTRING          ;-> Filter, -> Def. extension
  RedefineMethod    SaveTo,           PSTRING
  VirtualMethod     SelectAll
  StaticMethod      Startup
  StaticMethod      ScrollEdit,       DWORD, HWND, DWORD        ;WM_xSCROLL, Scrollbar, SB_xxx
  RedefineMethod    UpdateStatusbar
  RedefineMethod    ViewUpdate
  RedefineMethod    ZoomIn
  RedefineMethod    ZoomOut

  VirtualEvent      OnCreate,         WM_CREATE
  VirtualEvent      OnHScroll,        WM_HSCROLL
  VirtualEvent      OnNotify,         WM_NOTIFY
  VirtualEvent      OnVScroll,        WM_VSCROLL

  DefineVariable    dViewBusy,        DWORD,              FALSE
  DefineVariable    hEdit,            HWND,               0
  DefineVariable    pEdtIptor,        $ObjPtr(REdtIptor), NULL
ObjectEnd


; ==================================================================================================
;    DbgMdiChildTxt implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ClpBrdClear
; Purpose:    Delete the selection to the clipboard.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.ClpBrdClear, uses xsi
  SetObject xsi
  ;Remember the current RichEdit zoom factor
  invoke TxtZoomGet, [xsi].hEdit
  .if eax != 0
    mov [xsi].dZoomFactor, eax
  .endif
  invoke SendMessage, [xsi].hEdit, WM_CLEAR, 0, 0
  ACall ClpBrdClear
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ClpBrdCopy
; Purpose:    Copy the selection to the clipboard.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.ClpBrdCopy
  SetObject xcx
  invoke SendMessage, [xcx].hEdit, WM_COPY, 0, 0
  ACall ClpBrdCopy
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ClpBrdCut
; Purpose:    Cut the selection to the clipboard.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.ClpBrdCut
  SetObject xcx
  invoke SendMessage, [xcx].hEdit, WM_CUT, 0, 0
  ACall ClpBrdCut
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ClpBrdPaste
; Purpose:    Paste the selection to the clipboard.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.ClpBrdPaste
  SetObject xcx
  invoke SendMessage, [xcx].hEdit, WM_PASTE, 0, 0
  ACall ClpBrdPaste
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ClpBrdSetBtns
; Purpose:    Set the cut, copy & paste clipboard buttons.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.ClpBrdSetBtns, uses xbx xdi xsi
  local dBegPos:DWORD, dEndPos:DWORD, hMenu:HMENU, dActivate:DWORD

  SetObject xsi
  invoke SendMessage, [xsi].hEdit, EM_GETSEL, addr dBegPos, addr dEndPos
  mov xcx, [xsi].pOwner
  mov xdi, [xcx].$Obj(DbgMdiClient).pOwner
  mov hMenu, $invoke(AppMenuGet)           ;Get the current menu
  mov eax, dEndPos
  .if eax == dBegPos
    mov xbx, [xdi].$Obj(Application).pToolbarEdit
    invoke SendMessage, [xbx].$Obj(DcToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_CUT, FALSE
    invoke SendMessage, [xbx].$Obj(DcToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COPY, FALSE
    mov xbx, hMenu
    invoke EnableMenuItem, xbx, IDM_EDIT_CUT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_COPY, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_CLEAR, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_CALC, MF_BYCOMMAND or MF_GRAYED
    mov xbx, $ObjTmpl(Application).hMenuContext
    invoke EnableMenuItem, xbx, IDM_EDIT_CUT, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_COPY, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_CLEAR, MF_BYCOMMAND or MF_GRAYED
    invoke EnableMenuItem, xbx, IDM_EDIT_CALC, MF_BYCOMMAND or MF_GRAYED
  .else
    mov xbx, [xdi].$Obj(Application).pToolbarEdit
    invoke SendMessage, [xbx].$Obj(DcToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_CUT, TRUE
    invoke SendMessage, [xbx].$Obj(DcToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COPY, TRUE
    mov xbx, hMenu
    invoke EnableMenuItem, xbx, IDM_EDIT_CUT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_COPY, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_CLEAR, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_CALC, MF_BYCOMMAND or MF_ENABLED
    mov xbx, $ObjTmpl(Application).hMenuContext
    invoke EnableMenuItem, xbx, IDM_EDIT_CUT, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_COPY, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_CLEAR, MF_BYCOMMAND or MF_ENABLED
    invoke EnableMenuItem, xbx, IDM_EDIT_CALC, MF_BYCOMMAND or MF_ENABLED
  .endif

  mov dActivate, TRUE
  .if !$invoke(IsClipboardFormatAvailable, CF_TEXT)
    dec dActivate
  .endif

  mov xbx, [xdi].$Obj(Application).pToolbarEdit
  invoke SendMessage, [xbx].$Obj(DcToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_PASTE, dActivate
  .if dActivate
    mov edi, MF_BYCOMMAND or MF_ENABLED
  .else
    mov edi, MF_BYCOMMAND or MF_GRAYED
  .endif
  invoke EnableMenuItem, hMenu, IDM_EDIT_PASTE, edi
  invoke EnableMenuItem, $ObjTmpl(Application).hMenuContext, IDM_EDIT_PASTE, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.Done
; Purpose:    Finalize the DbgMdiChildTxt object.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.Done, uses xsi
  SetObject xsi
  Destroy [xsi].pEdtIptor
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.DpiApply
; Purpose:    Adapt the text size and the window to a DPI change of the main window.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.DpiApply, uses xsi
  local dValue:DWORD

  SetObject xsi
  ;The current zoom still contains the previous DPI
  mov eax, $ObjTmpl(Application).dDpi
  mov dValue, eax
  m2m $ObjTmpl(Application).dDpi, $ObjTmpl(Application).dPrevDpi, ecx
  invoke TxtZoomGet, [xsi].hEdit
  mov ecx, dValue
  mov $ObjTmpl(Application).dDpi, ecx
  .if eax != 0
    invoke TxtZoomSet, [xsi].hEdit, eax
  .endif
  ACall xsi.DpiApply
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.Erase
; Purpose:    Erase the content of the window.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.Erase, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hEdit, EM_SETSEL, 0, -1
  OCall xsi.ClpBrdClear
  invoke TxtZoomSet, [xsi].hEdit, [xsi].dZoomFactor
  OCall xsi.UpdateStatusbar
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  DbgMdiChildTxt_WordBreak_Callback
; Purpose:    Callback proc to to break a line of text.
; Arguments:  Arg1: -> Wide character Buffer.
;             Arg2: Current character index.
;             Arg3: Number of BYTEs in the buffer.
;             Arg4: Action to be taken [WB_LEFT..WB_RIGHTBREAK].
; Return:     Nothing.
; Link:       https://docs.microsoft.com/en-us/windows/win32/controls/use-word-and-line-break-information
; Notes:      The char buffer passed to this callback has a very limitid size (usually 20 BYTE).
;             The content of the buffer are always WIDE charaters.
;             It is possible that the callback will be called many times until the goal is achieved.
;             This happens, for example, if an index = 0 is returned, which means that the word break
;             is not found.
;             Thanks to this behavior and the lack of an lParam to store additional information,
;             the implementation has to work on its own, which is somewhat difficult to code.
;             From my observations, only WB_MOVEWORDLEFT and WB_MOVEWORDRIGHT are used.

.const
RE_WordBreakLUT label CHRA                              ;Word break character lookup table
  ;     NUL  SOH  STX  ETX  EDT  ENQ  ACK  BEL  BS   TAB  LF   VF   FF   CR   SO   SI
  CHRA 000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h,001h,001h,001h,000h,000h
  ;     DLE  DC1  DC2  DC3  DC4  NAK  SYN  ETB  CAN  BM   SUB  ESC  FS   GS   RS   US
  CHRA 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
  ;     SPC   !    "    #    $    %    &    '    (    )    *    +    ,    -    .    /
  CHRA 001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,000h,001h  ;#, $
  ;      0    1    2    3    4    5    6    7    8    9    :    ;    <    =    >    ?
  CHRA 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h,001h,001h,001h,001h  ;0..9, ?
  ;      @    A    B    C    D    E    F    G    H    I    J    K    L    M    N    O
  CHRA 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h  ;@, A..O
  ;      P    Q    R    S    T    U    V    W    X    Y    Z    [    \    ]    ^    _
  CHRA 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h,001h,001h,000h  ;P..Z, _
  ;      `    a    b    c    d    e    f    g    h    i    j    k    l    m    n    o
  CHRA 001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h  ;a..o
  ;      p    q    r    s    t    u    v    w    x    y    z    {    |    }    ~
  CHRA 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h,001h,001h,000h  ;p..z

.code
DbgMdiChildTxt_WordBreak_Callback proc uses xbx xsi pCharBuffer:POINTER, \
                                           dCharIndex:DWORD, dByteCount:DWORD, dCode:DWORD
  .if dCode == WB_LEFT                                  ;0
    xor eax, eax
  .elseif dCode == WB_RIGHT                             ;1
    xor eax, eax
  .elseif dCode == WB_ISDELIMITER                       ;2
    xor eax, eax
  .elseif dCode == WB_CLASSIFY                          ;3
    xor eax, eax
  .elseif dCode == WB_MOVEWORDLEFT                      ;4 = WB_MOVEWORDPREV
    mov eax, dCharIndex
    mov xsi, pCharBuffer
    dec eax
    mov xbx, offset RE_WordBreakLUT

    ;If we start with a non-break char
    movzx xdx, CHRW ptr [xsi + sizeof(CHRW)*xax]
    .if ((xdx >= 128) || ((xdx < 128) && (CHRA ptr [xbx + xdx] == 0)))
      ;Search first break char
      .while eax != 0
        movzx xdx, CHRW ptr [xsi + sizeof(CHRW)*xax]
        .if ((xdx < 128) && (CHRA ptr [xbx + xdx] == 1))
          inc eax
          .break
        .endif
        dec eax
      .endw
    .else
      ;Search first non-break char
      .while eax != 0
        movzx xdx, CHRW ptr [xsi + sizeof(CHRW)*xax]
        .if ((xdx >= 128) || ((xdx < 128) && (CHRA ptr [xbx + xdx] == 0)))
          inc eax
          .break
        .endif
        dec eax
      .endw
    .endif

  .elseif dCode == WB_MOVEWORDRIGHT                     ;5 = WB_MOVEWORDNEXT
    mov eax, dCharIndex
    mov xsi, pCharBuffer
    mov ecx, dByteCount
    mov xbx, offset RE_WordBreakLUT
    shr ecx, 1                                          ;ecx = # of chars

    ;If we start with a non-break char
    movzx xdx, CHRW ptr [xsi + sizeof(CHRW)*xax]
    .if ((xdx >= 128) || ((xdx < 128) && (CHRA ptr [xbx + xdx] == 0)))
    ;Search first break char
      .while eax != ecx
        movzx xdx, CHRW ptr [xsi + sizeof(CHRW)*xax]
        .break .if ((xdx < 128) && (CHRA ptr [xbx + xdx] == 1))
        inc eax
      .endw
    .else
      ;Search first non-break char
      .while eax != ecx
        movzx xdx, CHRW ptr [xsi + sizeof(CHRW)*xax]
        .break .if ((xdx >= 128) || ((xdx < 128) && (CHRA ptr [xbx + xdx] == 0)))
        inc eax
      .endw
    .endif
  .elseif dCode == WB_LEFTBREAK                         ;6 = WB_PREVBREAK
    xor eax, eax
  .elseif dCode == WB_RIGHTBREAK                        ;7 = WB_NEXTBREAK
    xor eax, eax
  .else
    xor eax, eax
  .endif
  ret
DbgMdiChildTxt_WordBreak_Callback endp

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.Init
; Purpose:    Initialize the DbgMdiChildTxt object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> Title string.
;             Arg3: Font HANDLE to use.
;             Arg4: Background RGB color value.
; Return:     Nothing.

Method DbgMdiChildTxt.Init, uses xbx xdi xsi, pOwner:POINTER, pTitle:PSTRINGW, hFont:HFONT, dBackColor:DWORD
  local cMsg[1024]:CHR

  SetObject xsi
  ACall xsi.Init, pOwner, NULL                          ;hWnd is set in WndProc

  mov xdi, pOwner
  invoke CreateMDIWindow, offset szDbgMdiChildTxtClass, pTitle, 0, \
                          CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                          [xdi].$Obj(DbgMdiClient).hWnd, hInstance, pSelf
  .if xax != 0
    invoke SendMessage, [xsi].hEdit, EM_SETBKGNDCOLOR, 0, dBackColor
    invoke SendMessage, [xsi].hEdit, WM_SETFONT, hFont, FALSE

    ;Set our new WordBreak procedure
    invoke SendMessage, [xsi].hEdit, EM_SETWORDBREAKPROC, 0, offset DbgMdiChildTxt_WordBreak_Callback

    ;Manage the main Menu
    inc [xdi].$Obj(DbgMdiClient).dChildCount
    mov xbx, [xdi].$Obj(DbgMdiClient).pOwner
    .if [xdi].$Obj(DbgMdiClient).dChildCount == 1       ;First child window ?
      invoke SendMessage, [xbx].$Obj(Application).hWnd, WM_CANCELMODE, 0, 0 ;Close any opened submenu
      invoke AppMenuSet, [xbx].$Obj(Application).hMenuChild
      OCall xbx::Application.EnableActions, TRUE
      OCall xbx::Application.ManageOptions, DBG_MDI_CHILD_TXT_ID
    .endif

    ;Install Magnetism
    mov [xsi].pMagnetism, $New(Magnetism)
    OCall [xsi].pMagnetism::Magnetism.Init, xsi, [xsi].hWnd, APP_MAG_DISTANCE
    c2m [xsi].pIconName, offset szAppIco01, xax
    OCall xsi.IconUpdate
    OCall xsi.FrameInit                                 ;Neo caption

    invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  .else
    mov edx, $ObjTmpl(Application).dLanguage
    add edx, 125
    invoke LoadString, hInstance, edx, addr cMsg, lengthof cMsg - 1
    invoke AppMsgBox, [xbx].$Obj(Application).hWnd, addr cMsg, offset szError, \
                       MB_OK or MB_ICONERROR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

ES_EX_ZOOMABLE equ 0010h

Method DbgMdiChildTxt.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ;The control is larger than the view. Its own scrollbars are outside of it and can't be seen,
  ;  NeoScrollBars show their positions
  OCall xsi.ViewCreate
  invoke CreateWindowEx, WS_EX_LEFT or WS_EX_ACCEPTFILES or \
                  ES_NOHIDESEL or ES_EX_ZOOMABLE, \
                  offset szRichEdit20, NULL, EDTSTYLE, \
                  0, 0, CW_USEDEFAULT, CW_USEDEFAULT, [xsi].hView, IDC_RICHEDIT, hInstance, NULL
  mov [xsi].hEdit, xax
  invoke SendMessage, [xsi].hEdit, EM_SETEVENTMASK, 0, ENM_SELCHANGE
  invoke TxtZoomSet, [xsi].hEdit, $ObjTmpl(Application).dTxtZoomFactor

  mov [xsi].pEdtIptor, $New(REdtIptor)
  OCall xax::REdtIptor.Init, xsi, [xsi].hEdit, offset szPropREdtIptor

  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.OnMdiActivate
; Purpose:    Event procedure for WM_MDIACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DbgMdiChildTxt.OnMdiActivate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local pChild:POINTER

  ;Close Find text dialog if switched to another child
  SetObject xsi
  .if wParam != 0
    mov pChild, $invoke(SendMessage, wParam, WM_GETOBJECTINSTANCE, 0, 0)
    invoke GetObjectID, xax
    .if eax == DBG_MDI_CHILD_TXT_ID
      mov xcx, pChild
      mov xax, [xcx].$Obj(DbgMdiChildTxt).pEdtIptor
      .if [xax].$Obj(REdtIptor).pFindDialog != NULL
        mov xcx, [xax].$Obj(REdtIptor).pFindDialog
        invoke SendMessage, [xcx].$Obj(DialogFindText).hWnd, WM_CLOSE, 0, 0
      .endif
    .endif
  .endif

  ACall xsi.OnMdiActivate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DbgMdiChildTxt.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, lParam
  .if [xax].NMHDR.code == EN_SELCHANGE
    mov xdx, [xax].NMHDR.idFrom
    .if xdx == IDC_RICHEDIT
      mov xcx, [xsi].pOwner
      invoke SendMessage, [xcx].$Obj(DbgMdiClient).hWnd, WM_MDIGETACTIVE, 0, 0
      .if xax == [xsi].hWnd
        OCall xsi.ClpBrdSetBtns
        xor eax, eax
        ExitMethod
      .endif
    .endif
  .endif
  mov eax, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method DbgMdiChildTxt.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != SIZE_MINIMIZED
    OCall xsi.ViewUpdate
  .endif
  invoke DefMDIChildProc, [xsi].hWnd, WM_SIZE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.Open
; Purpose:    Load the content of a txt file.
; Arguments:  Arg1: -> File Name.
; Return:     Nothing.

REOpenText proc pStream:$ObjPtr(Stream), pBuffer:POINTER, dNumBytes:DWORD, pBytesTransferred:POINTER
  OCall pStream::DiskStream.BinRead, pBuffer, dNumBytes
  mov xcx, pBytesTransferred
  mov [xcx], eax
  xor eax, eax
  ret
REOpenText endp

Method DbgMdiChildTxt.Open, uses xsi, pFileName:PSTRING
  local pStream:$ObjPtr(Stream), EdtStrm:EDITSTREAM, cMsg[1024]:CHR

  SetObject xsi
  mov pStream, $New(DiskStream)
  OCall pStream::DiskStream.Init, xsi, pFileName, -1, -1, NULL, -1, -1, 0
  m2m EdtStrm.dwCookie, pStream, xax
  m2z EdtStrm.dwError
  c2m EdtStrm.pfnCallback, offset REOpenText, xax
  invoke SendMessage, [xsi].hEdit, EM_STREAMIN, SF_RTF, addr EdtStrm
  .if EdtStrm.dwError != 0
    mov edx, $ObjTmpl(Application).dLanguage
    add edx, 121
    invoke LoadString, hInstance, edx, addr cMsg, lengthof cMsg - 1
    invoke AppMsgBox, [xsi].hWnd, addr cMsg, offset szDebugCenter, \
                       MB_OK or MB_ICONERROR
  .endif
  Destroy pStream
  ACall xsi.Open, pFileName                             ;Remenber this file name
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.PrnDrawPage
; Purpose:    Draw the text lines of a page with their line numbers.
; Arguments:  Arg1: -> PRINTJOB.
;             Arg2: DC.
;             Arg3: Page index (0-based).
; Return:     Nothing.

Method DbgMdiChildTxt.PrnDrawPage, uses xbx xdi xsi, pJob:POINTER, hDC:HDC, dPage:DWORD
  local dLine:DWORD, dLast:DWORD, dPosY:DWORD, dTextX:DWORD, dNumX:DWORD, dLength:DWORD
  local dLineNum:DWORD, dLineIdx:DWORD, pTabs:POINTER, cNum[16]:CHR, cLine[1024]:CHR

  SetObject xsi
  mov xdi, pJob
  mov eax, dPage
  mul [xdi].PRINTJOB.dLinesPerPage
  mov dLine, eax                                        ;Relative to dFirstLine
  add eax, [xdi].PRINTJOB.dLinesPerPage
  .if eax > [xdi].PRINTJOB.dLineCount
    mov eax, [xdi].PRINTJOB.dLineCount
  .endif
  mov dLast, eax
  m2m dPosY, [xdi].PRINTJOB.BodyRect.top, eax
  mov eax, [xdi].PRINTJOB.BodyRect.left
  add eax, [xdi].PRINTJOB.dNumWidth
  mov dTextX, eax
  sub eax, [xdi].PRINTJOB.dCharWidth
  mov dNumX, eax
  lea xax, [xdi].PRINTJOB.dTabPixels
  mov pTabs, xax

  .while TRUE
    mov eax, dLine
    .break .if eax >= dLast
    add eax, [xdi].PRINTJOB.dFirstLine
    mov dLineIdx, eax

    ;Line number (gray, right aligned)
    inc eax
    mov dLineNum, eax
    lea xbx, cNum                                       ;WriteF needs a non-volatile register
    WriteF xbx, "各D", dLineNum
    invoke SetTextColor, hDC, $RGB(128,128,128)
    invoke SetTextAlign, hDC, TA_RIGHT or TA_TOP
    invoke StrLength, addr cNum
    mov dLength, eax
    invoke TextOut, hDC, dNumX, dPosY, addr cNum, dLength

    ;Text
    invoke SetTextColor, hDC, $RGB(0,0,0)
    invoke SetTextAlign, hDC, TA_LEFT or TA_TOP
    mov WORD ptr cLine, lengthof cLine - 1              ;Buffer size for EM_GETLINE
    invoke SendMessage, [xsi].hEdit, EM_GETLINE, dLineIdx, addr cLine
    lea xdx, cLine
    .while eax != 0                                     ;Strip the line break
      movzx ecx, CHR ptr [xdx + sizeof(CHR)*xax - sizeof(CHR)]
      .break .if ecx != 13 && ecx != 10
      dec eax
    .endw
    .if eax != 0
      mov dLength, eax
      invoke TabbedTextOut, hDC, dTextX, dPosY, addr cLine, dLength, 1, pTabs, dTextX
    .endif

    mov eax, [xdi].PRINTJOB.dLineHeight
    add dPosY, eax
    inc dLine
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.PrnHasSelection
; Purpose:    Check if text is selected.
; Arguments:  None.
; Return:     eax = TRUE if text is selected.

Method DbgMdiChildTxt.PrnHasSelection
  local ChrRange:CHARRANGE

  SetObject xcx
  invoke SendMessage, [xcx].hEdit, EM_EXGETSEL, 0, addr ChrRange
  xor eax, eax
  mov ecx, ChrRange.cpMin
  .if ecx != ChrRange.cpMax
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.PrnLayout
; Purpose:    Compute the lines and pages to print. A selection that ends at the beginning of a
;             line does not include that line. Selected lines keep their line numbers.
; Arguments:  Arg1: -> PRINTJOB.
;             Arg2: TRUE to print the selected lines only.
; Return:     Nothing.

Method DbgMdiChildTxt.PrnLayout, uses xbx xdi xsi, pJob:POINTER, dSelOnly:DWORD
  local ChrRange:CHARRANGE, dFirst:DWORD, dDivisor:DWORD

  SetObject xsi
  mov xdi, pJob

  ;Lines
  invoke SendMessage, [xsi].hEdit, EM_GETLINECOUNT, 0, 0
  mov [xdi].PRINTJOB.dLineCount, eax
  m2z [xdi].PRINTJOB.dFirstLine
  .if dSelOnly != FALSE
    invoke SendMessage, [xsi].hEdit, EM_EXGETSEL, 0, addr ChrRange
    mov eax, ChrRange.cpMin
    .if eax != ChrRange.cpMax
      invoke SendMessage, [xsi].hEdit, EM_EXLINEFROMCHAR, 0, ChrRange.cpMin
      mov dFirst, eax
      invoke SendMessage, [xsi].hEdit, EM_EXLINEFROMCHAR, 0, ChrRange.cpMax
      mov ebx, eax                                      ;ebx = last line
      .if ebx > dFirst
        invoke SendMessage, [xsi].hEdit, EM_LINEINDEX, xbx, 0
        .if eax == ChrRange.cpMax
          dec ebx                                       ;Ends at a line start
        .endif
      .endif
      m2m [xdi].PRINTJOB.dFirstLine, dFirst, eax
      sub ebx, eax
      inc ebx
      mov [xdi].PRINTJOB.dLineCount, ebx
      mov [xdi].PRINTJOB.dSelection, TRUE
    .endif
  .endif

  ;TAB stops
  mov eax, [xdi].PRINTJOB.dCharWidth
  mov ecx, PRN_TAB_CHARS
  mul ecx
  mov [xdi].PRINTJOB.dTabPixels, eax

  ;Line number column: digits of the last line number + 2 chars gap
  mov dDivisor, 10
  mov eax, [xdi].PRINTJOB.dFirstLine
  add eax, [xdi].PRINTJOB.dLineCount
  mov ecx, 1
  .while eax >= 10
    xor edx, edx
    div dDivisor
    inc ecx
  .endw
  add ecx, 2
  mov eax, [xdi].PRINTJOB.dCharWidth
  mul ecx
  mov [xdi].PRINTJOB.dNumWidth, eax

  ;Pages
  mov eax, [xdi].PRINTJOB.BodyRect.bottom
  sub eax, [xdi].PRINTJOB.BodyRect.top
  xor edx, edx
  div [xdi].PRINTJOB.dLineHeight
  .if eax == 0
    inc eax
  .endif
  mov [xdi].PRINTJOB.dLinesPerPage, eax
  mov ecx, eax
  mov eax, [xdi].PRINTJOB.dLineCount
  add eax, ecx
  dec eax
  xor edx, edx
  div ecx
  mov [xdi].PRINTJOB.dPageCount, eax                    ;0 => 1 page (PrnJobInit)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.SaveAs
; Purpose:    Save the content of the RichEdit control to a specified file.
; Arguments:  Arg1: Dummy value 1.
;             Arg2: Dummy value 2.
; Return:     Nothing.

Method DbgMdiChildTxt.SaveAs,, pDummy1:PSTRING, pDummy2:PSTRING
  ACall SaveAs, offset szRtfFilter, offset szRtfExt
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.SaveTo
; Purpose:    Save the content of the RichEdit control to a specified file.
; Arguments:  Arg1: -> File path and name.
; Return:     Nothing.

RESaveText proc pStream:$ObjPtr(Stream), pBuffer:POINTER, dNumBytes:DWORD, pBytesTransferred:POINTER
  OCall pStream::DiskStream.BinWrite, pBuffer, dNumBytes
  mov xcx, pBytesTransferred
  mov [xcx], eax
  xor eax, eax
  ret
RESaveText endp

Method DbgMdiChildTxt.SaveTo, uses xsi, pFileName:PSTRING
  local pStream:$ObjPtr(Stream), EdtStrm:EDITSTREAM, cMsg[1024]:CHR

  SetObject xsi
  mov pStream, $New(DiskStream)
  OCall pStream::DiskStream.Init, xsi, pFileName, -1, -1, NULL, -1, -1, 0
  m2m EdtStrm.dwCookie, pStream, xax
  m2z EdtStrm.dwError
  m2m EdtStrm.pfnCallback, offset RESaveText, xax
  invoke SendMessage, [xsi].hEdit, EM_STREAMOUT, SF_RTF, addr EdtStrm
  .if EdtStrm.dwError != 0
    mov edx, $ObjTmpl(Application).dLanguage
    add edx, 122
    invoke LoadString, hInstance, edx, addr cMsg, lengthof cMsg - 1
    invoke AppMsgBox, [xsi].hWnd, addr cMsg, offset szDebugCenter, \
                       MB_OK or MB_ICONERROR
  .endif
  Destroy pStream
  ACall xsi.SaveTo, pFileName                           ;Save FileName
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.SelectAll
; Purpose:    Select the complete text in the RichEdit control.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.SelectAll
  SetObject xcx
  invoke SendMessage, [xcx].hEdit, EM_SETSEL, 0, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.Startup
; Purpose:    Register the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov WC.style, CS_HREDRAW or CS_VREDRAW or CS_BYTEALIGNWINDOW or CS_BYTEALIGNCLIENT
  m2m WC.lpfnWndProc, $MethodAddr(DbgMdiChildTxt.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xax
  m2z WC.hbrBackground
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szDbgMdiChildTxtClass, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP_CHILD_TXT"))
  m2z WC.hIconSm
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.UpdateStatusbar
; Purpose:    Draw new information on the Statusbar.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.UpdateStatusbar, uses xbx xdi xsi
  local dFirstCharIndex:DWORD, dLastCharIndex:DWORD, dSelCount:DWORD
  local dLineNumberFirst:DWORD, dLineCharPos:DWORD, dFirstLineCharIndex:DWORD
  local dLineCount:DWORD, cTextBuffer[1024]:CHR, wResText[1024]:CHRW

;  DbgText "DbgMdiChildTxt.UpdateStatusbar"
  SetObject xsi
  mov xax, [xsi].pOwner
  invoke SendMessage, [xax].$Obj(DbgMdiClient).hWnd, WM_MDIGETACTIVE, 0, 0
  .if xax == [xsi].hWnd                                 ;Only if this window is the active one
    mov xcx, [xsi].pOwner
    mov xbx, [xcx].$Obj(DbgMdiClient).pOwner            ;xbx -> Application

    invoke SendMessage, [xsi].hEdit, EM_GETSEL, addr dFirstCharIndex, addr dLastCharIndex
    mov eax, dLastCharIndex
    sub eax, dFirstCharIndex
    mov dSelCount, eax
    invoke SendMessage, [xsi].hEdit, EM_LINEFROMCHAR, dFirstCharIndex, 0
    mov dLineNumberFirst, eax
    invoke SendMessage, [xsi].hEdit, EM_LINEFROMCHAR, dLastCharIndex, 0
    sub eax, dLineNumberFirst
    inc eax
    mov dLineCount, eax

    .if dSelCount == 0
      OCall [xbx].$Obj(Application).pStatusbar::DcStatusbar.SetPartText, 2, NULL, SBT_SUNKEN
    .else
      lea xdi, cTextBuffer
      mov edx, [xbx].$Obj(Application).dLanguage
      add edx, 142                                      ;"Selection"
      invoke LoadStringW, hInstance, edx, addr wResText, lengthof wResText
      WriteF xdi, "吁U: ", addr wResText
      mov edx, [xbx].$Obj(Application).dLanguage
      .if dSelCount == 1
        add edx, 143                                    ;"character"
        invoke LoadStringW, hInstance, edx, addr wResText, lengthof wResText
        WriteF xdi, "1 吁U", addr wResText
      .else
        add edx, 144                                    ;"characters"
        invoke LoadStringW, hInstance, edx, addr wResText, lengthof wResText
        WriteF xdi, "各D 吁U", dSelCount, addr wResText
      .endif
      WriteF xdi, ", "
      mov edx, [xbx].$Obj(Application).dLanguage
      .if dLineCount == 1
        add edx, 145                                    ;"line"
        invoke LoadStringW, hInstance, edx, addr wResText, lengthof wResText
        WriteF xdi, "1 吁U", addr wResText
      .else
        add edx, 146                                    ;"lines"
        invoke LoadStringW, hInstance, edx, addr wResText, lengthof wResText
        WriteF xdi, "各D 吁U", dLineCount, addr wResText
      .endif
      OCall [xbx].$Obj(Application).pStatusbar::DcStatusbar.SetPartText, 2, addr cTextBuffer, SBT_SUNKEN
    .endif

    lea xdi, cTextBuffer
    invoke GetWindowText, [xsi].hWnd, xdi, lengthof(cTextBuffer)
    lea xdi, [xdi + sizeof(CHR)*xax]
    invoke SendMessage, [xsi].hEdit, EM_LINEINDEX, dLineNumberFirst, 0
    mov dFirstLineCharIndex, eax
    mov ecx, dFirstCharIndex
    sub ecx, eax
    mov dLineCharPos, ecx
    mov edx, [xbx].$Obj(Application).dLanguage
    add edx, 140                                        ;"Caret at line"
    invoke LoadStringW, hInstance, edx, addr wResText, lengthof wResText
    inc dLineNumberFirst                                ;First line index is 0 => 1
    WriteF xdi, ": 吁U 各D, ", addr wResText, dLineNumberFirst
    mov edx, [xbx].$Obj(Application).dLanguage
    add edx, 141                                        ;"position"
    invoke LoadStringW, hInstance, edx, addr wResText, lengthof wResText
    mov eax, dFirstLineCharIndex
    sub dFirstCharIndex, eax
    WriteF xdi, "吁U 各D", addr wResText, dFirstCharIndex
    OCall [xbx].$Obj(Application).pStatusbar::DcStatusbar.SetPartText, 1, addr cTextBuffer, SBT_SUNKEN
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.OnHScroll, DbgMdiChildTxt.OnVScroll
; Purpose:    Event procedures for WM_HSCROLL and WM_VSCROLL: a NeoScrollBar was used.
; Arguments:  Arg1: First message parameter: SB_xxx.
;             Arg2: Second message parameter: Scrollbar HANDLE.
; Return:     Zero.

Method DbgMdiChildTxt.OnHScroll,, wParam:WPARAM, lParam:LPARAM
  OCall pSelf.ScrollEdit, WM_HSCROLL, lParam, DWORD ptr wParam
  xor eax, eax
MethodEnd

Method DbgMdiChildTxt.OnVScroll,, wParam:WPARAM, lParam:LPARAM
  OCall pSelf.ScrollEdit, WM_VSCROLL, lParam, DWORD ptr wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ScrollEdit
; Purpose:    Scroll the text.
; Arguments:  Arg1: WM_HSCROLL or WM_VSCROLL.
;             Arg2: NeoScrollBar HANDLE.
;             Arg3: SB_xxx.
; Return:     Nothing.

Method DbgMdiChildTxt.ScrollEdit, uses xbx xsi, uMsg:DWORD, hBar:HWND, dCode:DWORD
  local ScrollInfo:SCROLLINFO

  SetObject xsi
  movzx ebx, WORD ptr dCode
  .if hBar != 0 && (ebx == SB_THUMBTRACK || ebx == SB_THUMBPOSITION)
    mov ScrollInfo.cbSize, sizeof(SCROLLINFO)
    mov ScrollInfo.fMask, SIF_TRACKPOS
    m2z ScrollInfo.nTrackPos
    invoke GetScrollInfo, hBar, SB_CTL, addr ScrollInfo
    mov eax, ScrollInfo.nTrackPos
    shl eax, 16                                         ;The range of a RichEdit has 16 bits
    or ebx, eax
  .endif
  invoke SendMessage, [xsi].hEdit, uMsg, ebx, 0
  invoke UpdateWindow, [xsi].hEdit
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ViewUpdate
; Purpose:    Place the RichEdit control and show the positions of its scrollbars.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.ViewUpdate, uses xbx xdi xsi
  local VInfo:SCROLLINFO, HInfo:SCROLLINFO, VRect:RECT, WRect:RECT, CRect:RECT
  local sdWidth:SDWORD, sdHeight:SDWORD

  SetObject xsi
  .if [xsi].hEdit != 0 && [xsi].hView != 0 && [xsi].dViewBusy == FALSE
    mov [xsi].dViewBusy, TRUE
    mov VInfo.cbSize, sizeof(SCROLLINFO)
    mov VInfo.fMask, SIF_ALL
    invoke GetScrollInfo, [xsi].hEdit, SB_VERT, addr VInfo
    xor ebx, ebx
    .if eax != FALSE
      mov eax, VInfo.nMax
      sub eax, VInfo.nMin
      .if SDWORD ptr eax >= VInfo.nPage && VInfo.nPage != 0
        inc ebx
      .endif
    .endif
    mov HInfo.cbSize, sizeof(SCROLLINFO)
    mov HInfo.fMask, SIF_ALL
    invoke GetScrollInfo, [xsi].hEdit, SB_HORZ, addr HInfo
    xor edi, edi
    .if eax != FALSE
      mov eax, HInfo.nMax
      sub eax, HInfo.nMin
      .if SDWORD ptr eax >= HInfo.nPage && HInfo.nPage != 0
        inc edi
      .endif
    .endif
    OCall xsi.ViewLayout, ebx, edi

    ;Size of the view plus the hidden scrollbars
    invoke GetClientRect, [xsi].hView, addr VRect
    invoke GetWindowRect, [xsi].hEdit, addr WRect
    invoke GetClientRect, [xsi].hEdit, addr CRect
    mov eax, WRect.right
    sub eax, WRect.left
    mov sdWidth, eax
    sub eax, CRect.right
    add eax, VRect.right
    mov edx, WRect.bottom
    sub edx, WRect.top
    mov sdHeight, edx
    sub edx, CRect.bottom
    add edx, VRect.bottom
    .if eax != sdWidth || edx != sdHeight
      mov sdWidth, eax
      mov sdHeight, edx
      invoke SetWindowPos, [xsi].hEdit, 0, 0, 0, sdWidth, sdHeight, SWP_NOZORDER or SWP_NOACTIVATE
    .endif

    mov VInfo.fMask, SIF_RANGE or SIF_PAGE or SIF_POS
    invoke SetScrollInfo, [xsi].hBarVert, SB_CTL, addr VInfo, TRUE
    mov HInfo.fMask, SIF_RANGE or SIF_PAGE or SIF_POS
    invoke SetScrollInfo, [xsi].hBarHorz, SB_CTL, addr HInfo, TRUE
    mov [xsi].dViewBusy, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ZoomIn
; Purpose:    Increase the output size.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.ZoomIn, uses xsi
  local dZoomFactor:DWORD

  SetObject xsi
  invoke TxtZoomGet, [xsi].hEdit
  .if eax != 0
    mov dZoomFactor, eax
    .if dZoomFactor <= (ZOOM_MAX - ZOOM_STEP)
      add dZoomFactor, ZOOM_STEP
    .else
      mov dZoomFactor, ZOOM_MAX
    .endif
    invoke TxtZoomSet, [xsi].hEdit, dZoomFactor
    .if eax != FALSE
      m2m [xsi].dZoomFactor, dZoomFactor, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DbgMdiChildTxt.ZoomOut
; Purpose:    Decrease the output size.
; Arguments:  None.
; Return:     Nothing.

Method DbgMdiChildTxt.ZoomOut, uses xsi
  local dZoomFactor:DWORD

  SetObject xsi
  invoke TxtZoomGet, [xsi].hEdit
  .if eax != 0
    mov dZoomFactor, eax
    .if dZoomFactor >= (ZOOM_MIN + ZOOM_STEP)
      sub dZoomFactor, ZOOM_STEP
    .else
      mov dZoomFactor, ZOOM_MIN
    .endif
    invoke TxtZoomSet, [xsi].hEdit, dZoomFactor
    .if eax != FALSE
      m2m [xsi].dZoomFactor, dZoomFactor, eax
    .endif
  .endif
MethodEnd


; ==================================================================================================
;    REdtIptor implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.WndProc
; Purpose:    Processing of window messages. Before invoking it, the window must be subclassed.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Window handle is passed in pSelf.
; Return:     eax = Result of the message processing and depends on the message.

Method REdtIptor.WndProc, uses xbx xdi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg
  invoke GetProp, pSelf, offset szPropREdtIptor
  .if uMsg == WM_PAINT
    mov xbx, xax
    OCall xbx::REdtIptor.Dispatch, pSelf, uMsg, wParam, lParam
    mov xdi, xax
    OCall [xbx].$Obj(REdtIptor).pOwner::DbgMdiChildTxt.ViewUpdate ;The text or its position has changed
    mov xax, xdi
  .else
    OCall xax::REdtIptor.Dispatch, pSelf, uMsg, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OnDropFiles
; Purpose:    Event procedure for WM_DROPFILES message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method REdtIptor.OnDropFiles, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cMsg[1024]:CHR

  SetObject xsi
  .if $invoke(DragQueryFile, wParam, -1, NULL, 0) > 1
    mov edx, $ObjTmpl(Application).dLanguage
    add edx, 120
    invoke LoadString, hInstance, edx, addr cMsg, lengthof cMsg - 1
    invoke AppMsgBox, $ObjTmpl(Application).hWnd, addr cMsg, offset szDebugCenter, \
                       MB_OK or MB_ICONEXCLAMATION
  .endif
  invoke DragQueryFile, wParam, 0, NULL, 0
  inc eax                                               ;Include ZTC
  mov ebx, eax
  xor edi, edi
  MemAlloc eax
  .if xax != NULL
    mov xdi, xax
    invoke DragQueryFile, wParam, 0, xdi, ebx
    invoke StrRScan, xdi, "."
    .if xax != NULL
      invoke StrIComp, xax, offset szRtfExt
      .if eax == 0
        OCall [xsi].pOwner::DbgMdiChildTxt.Open, xdi
        jmp @@Exit
      .endif
    .endif
    mov edx, $ObjTmpl(Application).dLanguage
    add edx, 121
    invoke LoadString, hInstance, edx, addr cMsg, lengthof cMsg - 1
    invoke AppMsgBox, [xsi].hWnd, addr cMsg, \
                       offset szDebugCenter, MB_OK or MB_ICONERROR
  .else
    mov edx, $ObjTmpl(Application).dLanguage
    add edx, 126
    invoke LoadString, hInstance, edx, addr cMsg, lengthof cMsg - 1
    invoke AppMsgBox, [xsi].hWnd, addr cMsg, \
                       offset szDebugCenter, MB_OK or MB_ICONERROR
  .endif

@@Exit:
  .if xdi != NULL
    MemFree xdi
  .endif
  invoke DragFinish, wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method REdtIptor.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_KEYDOWN, wParam, lParam
  OCall [xsi].pOwner::DbgMdiChildTxt.UpdateStatusbar
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method REdtIptor.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, lParam
  .if [xax].NMHDR.code == DLGDESTROYED
    mov xdx, [xax].NMHDR.idFrom
    .if xdx == [xsi].pFindDialog
      Destroy [xsi].pFindDialog
      xor eax, eax
      mov [xsi].pFindDialog, xax                        ;Mark as destroyed
      DbgText "FindDialog destroyed"
      ExitMethod
    .endif
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_NOTIFY, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method REdtIptor.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_LBUTTONDOWN, wParam, lParam
  OCall [xsi].pOwner::DbgMdiChildTxt.UpdateStatusbar
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method REdtIptor.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_LBUTTONUP, wParam, lParam
  OCall [xsi].pOwner::DbgMdiChildTxt.UpdateStatusbar
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method REdtIptor.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_MOUSEMOVE, wParam, lParam
  .ifBitSet wParam, MK_LBUTTON
    OCall [xsi].pOwner::DbgMdiChildTxt.UpdateStatusbar
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OnRButtonDown
; Purpose:    Event procedure for WM_RBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method REdtIptor.OnRButtonDown,, wParam:WPARAM, lParam:LPARAM
  SetObject xdx
  mov xax, [xdx].pOwner                                 ;xax -> DbgMdiChildTxt
  mov xcx, [xax].$Obj(DbgMdiChildTxt).pOwner            ;xcx -> DbgMdiClient
  invoke SendMessage, [xcx].$Obj(DbgMdiClient).hWnd, WM_MDIACTIVATE, \
                      [xax].$Obj(DbgMdiChildTxt).hWnd, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method REdtIptor.OnRButtonUp,, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  invoke GetCursorPos, addr Pnt
  invoke GetSubMenu, $ObjTmpl(Application).hMenuContext, 0
  invoke AppMenuTrack, xax, TPM_LEFTALIGN, Pnt.x, Pnt.y
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.OpenSciCalc
; Purpose:    Open the "calculator.exe".
; Arguments:  None.
; Return:     eax = TRUE if successful, otherwise FALSE.

GetCalcWndHandle proc hWnd:HWND, pSelf:$ObjPtr(REdtIptor)
  local cBuffer[MAX_PATH]:CHR

  invoke GetClassName, hWnd, addr cBuffer, lengthof cBuffer
  .if $invoke(StrComp, offset szCalcClass, addr cBuffer) == 0
    SetObject xcx, REdtIptor, pSelf
    m2m [xcx].hCalcWnd, hWnd, xax                       ;Store the window handle
    ReleaseObject
    xor eax, eax                                        ;Stop enumeration
  .else
    xor eax, eax
    inc eax                                             ;Get next window handle
  .endif
  ret
GetCalcWndHandle endp

GetCalcEditWndHandle proc hWnd:HWND, pSelf:$ObjPtr(REdtIptor)
  local cBuffer[MAX_PATH]:CHR

  invoke GetClassName, hWnd, addr cBuffer, lengthof cBuffer
  .if $invoke(StrComp, offset szEditClass, addr cBuffer) == 0
    SetObject xcx, REdtIptor, pSelf
    m2m [xcx].hCalcEditWnd, hWnd, xax                   ;Store the window handle
    ReleaseObject
    xor eax, eax                                        ;Stop enumeration
  .else
    xor eax, eax
    inc eax                                             ;Get next window handle
  .endif
  ret
GetCalcEditWndHandle endp

Method REdtIptor.OpenSciCalc, uses xbx xsi
  local cBuffer[MAX_PATH]:CHR, pIDL:$ObjPtr(IDL)
  local PInfo:PROCESS_INFORMATION, SInfo:STARTUPINFO
  local cMessage[MAX_PATH]:CHR, pIniFile:$ObjPtr(IniFile)

  SetObject xsi
  invoke IsWindow, [xsi].hCalcWnd                       ;Is it a valid window handle?
  .if eax == FALSE
    lea xbx, cBuffer
    New IDL
    .if xax != NULL
      mov pIDL, xax
      OCall xax::IDL.Init, xsi
      OCall pIDL::IDL.SetSpecialFolder, CSIDL_WINDOWS
      OCall pIDL::IDL.GetPath, xbx
      Destroy pIDL
      ;Open Win.ini
      invoke StrCCat, xbx, $OfsCStr("\Win.ini"), lengthof cBuffer - 1
      New IniFile
      .if xax != NULL
        mov pIniFile, xax
        OCall xax::IniFile.Init, xsi, xbx
        ;Switch to Sci mode
        OCall pIniFile::IniFile.SetDWord, $OfsCStr("SciCalc"), $OfsCStr("layout"), 0
        Destroy pIniFile
      .endif
    .endif

    New IDL
    .if xax != NULL
      mov pIDL, xax
      OCall xax::IDL.Init, xsi
      OCall pIDL::IDL.SetSpecialFolder, CSIDL_SYSTEM
      OCall pIDL::IDL.GetPath, xbx
      Destroy pIDL
      invoke StrCCat, xbx, offset szCalcPath, lengthof cBuffer - 1
    .endif

    xor ecx, ecx
    mov SInfo.cb, sizeof(SInfo)
    mov SInfo.lpDesktop, xcx
    mov SInfo.lpTitle, xcx
    mov SInfo.dwFlags, ecx
    mov SInfo.cbReserved2, cx
    mov SInfo.lpReserved2, xcx
    invoke CreateProcess, xbx, 0, 0, 0, TRUE, 0, 0, 0, addr SInfo, addr PInfo
    .if eax == FALSE || PInfo.hProcess == 0           ;Faild
      invoke StrCopy, addr cMessage, $OfsCStr("Can't start '")
      invoke StrCCat, addr cMessage, xbx, lengthof cMessage - 1
      invoke StrCCat, addr cMessage, $OfsCStr($Esc("' \:")), sizeof(cMessage) - 1
      invoke AppMsgBox, [xsi].hWnd, addr cMessage, offset szError, MB_OK or MB_ICONERROR
      xor eax, eax
      mov [xsi].hCalcWnd, xax
      mov [xsi].hCalcPrc, xax
    .else
      invoke WaitForInputIdle, PInfo.PROCESS_INFORMATION.hProcess, 5000
      .if eax == 0
        m2m [xsi].hCalcPrc, PInfo.PROCESS_INFORMATION.hProcess, xax   ;Store the window handle
        invoke EnumThreadWindows, PInfo.PROCESS_INFORMATION.dwThreadId, offset GetCalcWndHandle, xsi
        invoke EnumWindows, offset GetCalcEditWndHandle, xsi
        mov eax, TRUE                                 ;Return value
      .elseif eax == WAIT_TIMEOUT
        invoke StrCopy, addr cMessage, $OfsCStr("Waiting for '")
        invoke StrCCat, addr cMessage, xbx, lengthof cMessage - 1
        invoke StrCCat, addr cMessage, $OfsCStr($Esc("' timeout \:")), lengthof cMessage - 1
        invoke AppMsgBox, [xsi].hWnd, addr cMessage, offset szError, MB_OK or MB_ICONERROR
        xor eax, eax
        mov [xsi].hCalcWnd, xax
        mov [xsi].hCalcEditWnd, xax
        mov [xsi].hCalcPrc, xax
      .else
        invoke StrCopy, addr cMessage, $OfsCStr("'")
        invoke StrCCat, addr cMessage, xbx, lengthof cMessage - 1
        invoke StrCCat, addr cMessage, $OfsCStr($Esc("' didn't start correctly \:")), \
                        lengthof cMessage - 1
        invoke AppMsgBox, [xsi].hWnd, addr cMessage, offset szError, MB_OK or MB_ICONERROR
        xor eax, eax
        mov [xsi].hCalcWnd, xax
        mov [xsi].hCalcEditWnd, xax
        mov [xsi].hCalcPrc, xax
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     REdtIptor.SendToCalc
; Purpose:    Send the selected text to the Calc.exe application.
; Arguments:  None.
; Return:     Nothing.

SendChar macro Char:req
  .if $invoke(WaitForInputIdle, [xsi].hCalcPrc, CALC_KEY_TIMEOUT) != 0
    jmp @@Exit
  .endif
  invoke PostMessage, [xsi].hCalcWnd, WM_KEYDOWN, Char, 00000000000000000000000000000001b
  invoke Sleep, 10
  .if $invoke(WaitForInputIdle, [xsi].hCalcPrc, CALC_KEY_TIMEOUT) != 0
    jmp @@Exit
  .endif
  invoke PostMessage, [xsi].hCalcWnd, WM_KEYUP, Char, 11000000000000000000000000000001b
  invoke Sleep, 10
endm

Method REdtIptor.SendToCalc, uses xbx xdi xsi
  local dSelBeg:DWORD, dSelEnd:DWORD, dCharCount:DWORD, pBuffer:POINTER, dFlags:DWORD

  SetObject xsi
  .if $OCall(xsi.OpenSciCalc) != FALSE                  ;Open a Calc.exe instance in Sci mode
    mov xcx, [xsi].pOwner                               ;  to receive keyboard strokes
    mov xdi, [xcx].$Obj(DbgMdiChildTxt).hEdit
    invoke CallWindowProc, [xsi].pPrevWndProc, xdi, EM_GETSEL, addr dSelBeg, addr dSelEnd
    mov eax, dSelEnd
    sub eax, dSelBeg
    mov dCharCount, eax
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      add eax, eax
    endif
    mov ebx, eax
    add eax, sizeof(CHR)
    mov pBuffer, $MemAlloc(eax)
    invoke CallWindowProc, [xsi].pPrevWndProc, xdi, EM_GETSELTEXT, 0, pBuffer

    ;To avoid a text copy operation when the focus get back to DebugCenter
    ;we deselect the text that was just copied.

    if TARGET_BITNESS eq 32
      invoke CallWindowProc, [xsi].pPrevWndProc, edi, EM_SETSEL, dSelBeg, dSelBeg
    else
      mov eax, dSelBeg
      invoke CallWindowProc, [xsi].pPrevWndProc, xdi, EM_SETSEL, rax, rax
    endif
    invoke SetForegroundWindow, [xsi].hCalcWnd

    add xbx, pBuffer                                    ;xbx -> end of string
    sub xbx, sizeof(CHR)                                ;Skip ZTC and get the last character
    .while xbx >= pBuffer
      .if CHR ptr [xbx] == " "
        sub xbx, sizeof(CHR)
      .elseif CHR ptr [xbx] == "h"
        SendChar VK_F5                                  ;Switch calculator to hexadecimal
        SendChar VK_F12                                 ;Switch calculator to QWORD
        .break
      .elseif CHR ptr [xbx] == "y"
        SendChar VK_F8                                  ;Switch calculator to binary
        SendChar VK_F12                                 ;Switch calculator to QWORD
        .break
      .else
        SendChar VK_F6                                  ;Switch calculator to decimal
        .break
      .endif
    .endw

    xor eax, eax
    mov dFlags, eax                                     ;1 if 1st char different from "0"
    mov xdi, pBuffer
    .while dCharCount > 0
      movzx xbx, CHR ptr [xdi]                          ;xdi -> char buffer
      add xdi, sizeof(CHR)
      .if dFlags == 0                                   ;Don't send unnecessary "0" chars
        .if bl != "0"
          inc dFlags
        .endif
      .endif
      .if dFlags != 0
        .if bl == "."
          SendChar 00BEh
        .elseif (bl >= "0") && (bl <= "9")
          SendChar ebx
        .elseif (bl >= "A") && (bl <= "F")
          SendChar ebx
        .elseif (bl >= "a") && (bl <= "f")
          sub xbx, 20h
          SendChar ebx
        .endif
      .endif
      dec dCharCount
    .endw

    .if dFlags == 0                                     ;if nothing was sent
      SendChar "0"                                      ;  send a "0"
    .endif

@@Exit:
    MemFree pBuffer
  .endif
MethodEnd
