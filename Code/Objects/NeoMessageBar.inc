; ==================================================================================================
; Title:      NeoMessageBar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoMessageBar objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoMessageBarClass, "OAC_NeoMessageBar"
else
  externdef szNeoMessageBarClass:CHR                    ;Defined in the object library
endif

DEF_NEOMESSAGEBAR     textequ <DEF_NEOCONTROL>

;Styles
NMBS_TOP              equ   BIT00                       ;At the top of the parent window, over its whole width
NMBS_BOTTOM           equ   BIT01                       ;At the bottom

NEO_MESSAGE struct
  dKind       DWORD     ?                               ;NMK_xxx
  dTime       DWORD     ?                               ;[ms] It disappears after this time, 0 = never
  pHead       PSTRING   ?                               ;-> Bold first line or NULL
  pText       PSTRING   ?                               ;-> Text
  pAction     PSTRING   ?                               ;-> Text of the button or NULL
  dCtlID      DWORD     ?                               ;NeoToast: ID for WM_COMMAND
  dUnused     DWORD     ?
NEO_MESSAGE ends
PNEO_MESSAGE typedef ptr NEO_MESSAGE

;Messages
NMBM_SHOW             equ   WM_USER + 230               ;lParam -> NEO_MESSAGE
NMBM_HIDE             equ   WM_USER + 231

;Notifications with WM_COMMAND
NMBN_ACTION           equ   0                           ;The button was clicked
NMBN_CLOSED           equ   1                           ;Closed with X or after its time

NMB_PART_ACTION       equ   1
NMB_PART_CLOSE        equ   2
NMB_PART_BODY         equ   3                           ;Only NeoToast

NMB_TIMER             equ   1


; --------------------------------------------------------------------------------------------------
; Object:     NeoMessageBar
; Purpose:    Implement a strip with a message that doesn't stop the work: icon, text, a button and
;             X.
; Notes:      - It is hidden at first. NMBM_SHOW shows a message and replaces the one before,
;             NMBM_HIDE hides it.
;               The texts are copied.
;             - NMBS_TOP and NMBS_BOTTOM: it covers the top or the bottom of the parent window and
;             gets as high as
;               the text needs. Without them the program gives place and size.
;             - The button hides the message as well. The parent gets WM_COMMAND with NMBN_ACTION
;             for the button and
;               NMBN_CLOSED for X or the end of the time. The time stops while the mouse or the
;             focus is on it.
;             - Keyboard: Tab goes to it. Enter or the space bar = button, Del = X.
;             - Screen readers read the message when it appears.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoMessageBar", 1 | NOT WS_VISIBLE |
;             WS_TABSTOP, 0, 0, 0, 0

Object NeoMessageBar, NeoMessageBarID, NeoControl
  VirtualMethod     Arrange,        DWORD, DWORD
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  VirtualMethod     GetBackground
  VirtualMethod     Hide
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  VirtualMethod     Place
  VirtualMethod     Show,           PNEO_MESSAGE
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnMsgHide,      NMBM_HIDE
  VirtualEvent      OnMsgShow,      NMBM_SHOW
  VirtualEvent      OnMsgTimer,     WM_TIMER

  Private
  StaticMethod      DrawLine,       PSTRING, HFONT, PRECT, DWORD
  StaticMethod      FreeTexts
  StaticMethod      GetFonts,       ptr HFONT, ptr HFONT
  StaticMethod      MeasureText,    PSTRING, HFONT, DWORD, PPOINT
  PrivateEnd

  DefineVariable    dKind,          DWORD,      NMK_NONE
  DefineVariable    sdTimeLeft,     SDWORD,     0       ;[ms]
  DefineVariable    pHead,          PSTRING,    NULL
  DefineVariable    pText,          PSTRING,    NULL
  DefineVariable    pAction,        PSTRING,    NULL
  DefineVariable    IconRect,       RECT,       {}      ;Results of Arrange
  DefineVariable    HeadRect,       RECT,       {}
  DefineVariable    TextRect,       RECT,       {}
  DefineVariable    ActionRect,     RECT,       {}
  DefineVariable    CloseRect,      RECT,       {}

  RedefineVariable  pClassName,     offset szNeoMessageBarClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NMB_PADDING           equ   12                          ;Metrics at 96 DPI
NMB_GAP               equ   10
NMB_TOP               equ   9
NMB_ICON              equ   16
NMB_CLOSE             equ   28
NMB_CLOSE_TOUCH       equ   40
NMB_ACTION            equ   24
NMB_ACTION_TOUCH      equ   36
NMB_TICK              equ   100                         ;[ms]

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.Arrange
; Purpose:    Calculate the places of all parts.
; Arguments:  Arg1: Width in pixels.
;             Arg2: Height in pixels, 0 = only measure.
; Return:     eax = Height that the message needs.

Method NeoMessageBar.Arrange, uses xbx xdi xsi, dWidth:DWORD, dHeight:DWORD
  local hFont:HFONT, hBold:HFONT, sdLeft:SDWORD, sdRight:SDWORD, sdNeed:SDWORD, Part:POINT
  local sdClose:SDWORD, sdAction:SDWORD, sdLine:SDWORD

  SetObject xsi
  OCall xsi.GetFonts, addr hFont, addr hBold
  mov sdClose, NMB_CLOSE
  mov sdAction, NMB_ACTION
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov sdClose, NMB_CLOSE_TOUCH
    mov sdAction, NMB_ACTION_TOUCH
  .endif
  mov sdClose, $32($OCall(xsi.Scale, sdClose))
  mov sdAction, $32($OCall(xsi.Scale, sdAction))
  invoke MemZero, addr [xsi].IconRect, 5*sizeof(RECT)

  ;X at the right side, the button before it
  mov ebx, $32($OCall(xsi.Scale, 4))
  mov eax, dWidth
  sub eax, ebx
  mov [xsi].CloseRect.right, eax
  sub eax, sdClose
  mov [xsi].CloseRect.left, eax
  sub eax, ebx
  mov sdRight, eax
  .if [xsi].pAction != NULL
    OCall xsi.MeasureText, [xsi].pAction, hFont, 0, addr Part
    OCall xsi.Scale, 2*NMB_PADDING
    add eax, Part.x
    mov ecx, sdRight
    mov [xsi].ActionRect.right, ecx
    sub ecx, eax
    mov [xsi].ActionRect.left, ecx
    mov ebx, $32($OCall(xsi.Scale, NMB_GAP))
    mov eax, [xsi].ActionRect.left
    sub eax, ebx
    mov sdRight, eax
  .endif

  ;Icon
  mov sdLeft, $32($OCall(xsi.Scale, NMB_PADDING))
  .if [xsi].dKind != NMK_NONE
    mov ebx, $32($OCall(xsi.Scale, NMB_ICON))
    mov eax, sdLeft
    mov [xsi].IconRect.left, eax
    add eax, ebx
    mov [xsi].IconRect.right, eax
    mov sdLeft, eax
    OCall xsi.Scale, NMB_GAP
    add sdLeft, eax
  .endif

  ;Texts
  mov edi, $32($OCall(xsi.Scale, NMB_TOP))              ;edi = y position
  mov ebx, sdRight
  sub ebx, sdLeft                                       ;ebx = width of the text
  .if SDWORD ptr ebx < 16
    mov ebx, 16
  .endif
  m2z sdLine
  .if [xsi].pHead != NULL
    OCall xsi.MeasureText, [xsi].pHead, hBold, ebx, addr Part
    m2m [xsi].HeadRect.left, sdLeft, eax
    add eax, ebx
    mov [xsi].HeadRect.right, eax
    mov [xsi].HeadRect.top, edi
    add edi, Part.y
    mov [xsi].HeadRect.bottom, edi
    OCall xsi.Scale, 2
    add edi, eax
  .endif
  .if [xsi].pText != NULL
    OCall xsi.MeasureText, [xsi].pText, hFont, ebx, addr Part
    m2m [xsi].TextRect.left, sdLeft, eax
    add eax, ebx
    mov [xsi].TextRect.right, eax
    mov [xsi].TextRect.top, edi
    add edi, Part.y
    mov [xsi].TextRect.bottom, edi
  .endif
  OCall xsi.MeasureText, $OfsCStr("X"), hFont, 0, addr Part
  m2m sdLine, Part.y, eax
  OCall xsi.Scale, NMB_TOP
  add eax, edi
  mov sdNeed, eax
  OCall xsi.Scale, 8
  add eax, sdClose
  sMax eax, sdNeed, ecx
  mov sdNeed, ecx

  ;Center everything
  .if dHeight != 0
    OCall xsi.Scale, NMB_TOP
    add edi, eax
    mov eax, dHeight
    sub eax, edi
    sar eax, 1                                          ;eax = move the texts down by this
    .if SDWORD ptr eax > 0
      add [xsi].HeadRect.top, eax
      add [xsi].HeadRect.bottom, eax
      add [xsi].TextRect.top, eax
      add [xsi].TextRect.bottom, eax
    .endif
    mov ebx, [xsi].HeadRect.top
    .if [xsi].pHead == NULL
      mov ebx, [xsi].TextRect.top
    .endif
    mov eax, [xsi].IconRect.right
    sub eax, [xsi].IconRect.left
    mov ecx, sdLine
    sub ecx, eax
    sar ecx, 1
    add ebx, ecx
    mov [xsi].IconRect.top, ebx                         ;Icon beside the first line
    add ebx, eax
    mov [xsi].IconRect.bottom, ebx
    mov eax, dHeight
    sub eax, sdClose
    sar eax, 1
    mov [xsi].CloseRect.top, eax
    add eax, sdClose
    mov [xsi].CloseRect.bottom, eax
    .if [xsi].pAction != NULL
      mov eax, dHeight
      sub eax, sdAction
      sar eax, 1
      mov [xsi].ActionRect.top, eax
      add eax, sdAction
      mov [xsi].ActionRect.bottom, eax
    .endif
  .endif
  mov eax, sdNeed
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Not used.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoMessageBar.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_INVOKE
    invoke PostMessage, [xsi].hWnd, WM_KEYDOWN, VK_RETURN, 0 ;The caller must not wait for the parent
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBar.Done, uses xsi
  SetObject xsi
  OCall xsi.FreeTexts
  ACall xsi.Done
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.DrawLine
; Purpose:    Draw a text.
; Arguments:  Arg1: -> Text or NULL.
;             Arg2: Font HANDLE.
;             Arg3: -> RECT.
;             Arg4: DT_xxx.
; Return:     Nothing.

Method NeoMessageBar.DrawLine, uses xbx xsi, pString:PSTRING, hFont:HFONT, pRect:PRECT, dFlags:DWORD
  SetObject xsi
  .if pString != NULL
    mov xbx, $invoke(SelectObject, [xsi].Canvas.hDC, hFont)
    invoke DrawText, [xsi].Canvas.hDC, pString, -1, pRect, dFlags
    invoke SelectObject, [xsi].Canvas.hDC, xbx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.FreeTexts
; Purpose:    Release the texts of the message.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBar.FreeTexts, uses xsi
  SetObject xsi
  invoke StrDispose, [xsi].pHead
  m2z [xsi].pHead
  invoke StrDispose, [xsi].pText
  m2z [xsi].pText
  invoke StrDispose, [xsi].pAction
  m2z [xsi].pAction
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.GetAccess
; Purpose:    Describe the control for screen readers. The name is the message.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoMessageBar.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  local cText[256]:CHR

  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_TextControlTypeId
  .if [xsi].pAction != NULL
    mov [xbx].NEO_ACCESS_INFO.dType, UIA_ButtonControlTypeId
    mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_INVOKE
  .endif
  .if [xbx].NEO_ACCESS_INFO.pName != NULL
    mov cText, 0
    .if [xsi].pHead != NULL
      invoke StrCCat, addr cText, [xsi].pHead, lengthof cText - 1
      invoke StrCCat, addr cText, $OfsCStr(". "), lengthof cText - 1
    .endif
    .if [xsi].pText != NULL
      invoke StrCCat, addr cText, [xsi].pText, lengthof cText - 1
    .endif
    .if [xsi].pAction != NULL
      invoke StrCCat, addr cText, $OfsCStr(" "), lengthof cText - 1
      invoke StrCCat, addr cText, [xsi].pAction, lengthof cText - 1
    .endif
    OCall xsi.CopyAccessText, [xbx].NEO_ACCESS_INFO.pName, addr cText
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_NAME
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.GetBackground
; Purpose:    Return the color of the background.
; Arguments:  None.
; Return:     eax = COLORREF.

Method NeoMessageBar.GetBackground
  SetObject xcx
  mov edx, [xcx].dKind
  OCall [xcx].pTheme::NeoTheme.GetMessageColor, edx, FALSE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.GetFonts
; Purpose:    Return the fonts of text and first line.
; Arguments:  Arg1: -> Font HANDLE of the text.
;             Arg2: -> Font HANDLE of the first line.
; Return:     Nothing.

Method NeoMessageBar.GetFonts, uses xbx xsi, pFont:ptr HFONT, pBold:ptr HFONT
  SetObject xsi
  OCall xsi.OnGetFont, 0, 0
  mov xbx, pFont
  mov [xbx], xax
  mov ebx, [xsi].dDpi
  OCall [xsi].pTheme::NeoTheme.GetBoldFont, ebx
  mov xbx, pBold
  mov [xbx], xax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.Hide
; Purpose:    Hide the message. The parent is not notified.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBar.Hide, uses xbx xsi
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, NMB_TIMER
  invoke GetFocus
  .if xax == [xsi].hWnd
    mov xbx, $invoke(GetParent, [xsi].hWnd)
    invoke GetNextDlgTabItem, xbx, [xsi].hWnd, FALSE
    .if xax != 0
      invoke SetFocus, xax
    .endif
  .endif
  invoke ShowWindow, [xsi].hWnd, SW_HIDE                ;Last call, a NeoToast is destroyed
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.Layout
; Purpose:    Go to the border of the parent window and place all parts.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBar.Layout, uses xsi
  local Rct:RECT

  SetObject xsi
  OCall xsi.Place
  invoke GetClientRect, [xsi].hWnd, addr Rct
  OCall xsi.Arrange, Rct.right, Rct.bottom
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.MeasureText
; Purpose:    Return the size of a text.
; Arguments:  Arg1: -> Text.
;             Arg2: Font HANDLE.
;             Arg3: Width in pixels, 0 = one line.
;             Arg4: -> POINT that receives width and height.
; Return:     Nothing.

Method NeoMessageBar.MeasureText, uses xbx xdi xsi, pString:PSTRING, hFont:HFONT, dWidth:DWORD, pSize:PPOINT
  local hDC:HDC, Rct:RECT

  SetObject xsi
  m2z Rct.left
  m2z Rct.top
  m2z Rct.bottom
  m2m Rct.right, dWidth, eax
  mov edi, DT_CALCRECT or DT_NOPREFIX or DT_WORDBREAK
  .if eax == 0
    mov edi, DT_CALCRECT or DT_NOPREFIX or DT_SINGLELINE
  .endif
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  mov xbx, $invoke(SelectObject, hDC, hFont)
  invoke DrawText, hDC, pString, -1, addr Rct, edi
  invoke SelectObject, hDC, xbx
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov xcx, pSize
  m2m [xcx].POINT.x, Rct.right, eax
  m2m [xcx].POINT.y, Rct.bottom, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoMessageBar.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if [xcx].pAction != NULL
    mov eax, DLGC_BUTTON or DLGC_WANTMESSAGE            ;Enter presses its button
    mov xdx, lParam
    .if xdx != 0
      .if [xdx].MSG.message != WM_KEYDOWN || [xdx].MSG.wParam != VK_RETURN
        mov eax, DLGC_BUTTON
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMessageBar.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == VK_RETURN || wParam == VK_SPACE
    .if [xsi].pAction != NULL
      OCall xsi.PartRelease, NMB_PART_ACTION, TRUE      ;Last call, it can destroy the object
    .endif
  .elseif wParam == VK_DELETE
    OCall xsi.PartRelease, NMB_PART_CLOSE, TRUE         ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.OnMsgHide
; Purpose:    Event procedure for NMBM_HIDE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMessageBar.OnMsgHide,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Hide                                        ;Last call, it can destroy the object
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.OnMsgShow
; Purpose:    Event procedure for NMBM_SHOW message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMessageBar.OnMsgShow,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Show, lParam
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.OnMsgTimer
; Purpose:    Event procedure for WM_TIMER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMessageBar.OnMsgTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NMB_TIMER && !([xsi].dCtlState & (NEOS_HOT or NEOS_FOCUSED))
    sub [xsi].sdTimeLeft, NMB_TICK
    .if [xsi].sdTimeLeft <= 0
      OCall xsi.PartRelease, NMB_PART_CLOSE, TRUE       ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.Paint
; Purpose:    Paint the message.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoMessageBar.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, hFont:HFONT, hBold:HFONT, dRadius:DWORD, dClrFace:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.GetFonts, addr hFont, addr hBold

  ;Background with a thin line around it
  mov eax, NTC_BORDER_DISABLED
  .if [xsi].dCtlState & NEOS_FOCUSED
    OCall xsi.GetFocusColor
  .else
    OCall xsi.GetColor, eax
  .endif
  mov edi, eax
  OCall xsi.FillBox, addr Rct, 0, edi
  mov ebx, 1
  .if [xsi].dCtlState & NEOS_FOCUSED
    inc ebx
  .endif
  OCall xsi.Scale, ebx
  neg eax
  mov ebx, eax
  GrowRect Rct, ebx
  OCall xsi.GetBackground
  mov edi, eax
  OCall xsi.FillBox, addr Rct, 0, edi

  .if [xsi].dKind != NMK_NONE
    OCall xsi.DrawMessageIcon, addr [xsi].IconRect, [xsi].dKind
  .endif

  ;Button
  .if [xsi].pAction != NULL
    CloneRect Rct, [xsi].ActionRect, xax
    mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
    OCall xsi.GetColor, NTC_BORDER
    mov edi, eax
    OCall xsi.FillBox, addr Rct, dRadius, edi
    OCall xsi.Scale, 1
    sub dRadius, eax
    neg eax
    mov ebx, eax
    GrowRect Rct, ebx
    mov dClrFace, NTC_FACE
    .if [xsi].dHotPart == NMB_PART_ACTION
      mov dClrFace, NTC_FACE_HOT
      .if [xsi].dPressedPart == NMB_PART_ACTION
        mov dClrFace, NTC_FACE_PRESSED
      .endif
    .endif
    OCall xsi.GetColor, dClrFace
    mov edi, eax
    OCall xsi.FillBox, addr Rct, dRadius, edi
  .endif

  ;X
  OCall xsi.GetColor, NTC_WINDOWTEXT
  mov ebx, eax
  .if [xsi].dHotPart == NMB_PART_CLOSE
    CloneRect Rct, [xsi].CloseRect, xax
    mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
    OCall xsi.GetColor, NTC_FACE_HOT
    mov edi, eax
    OCall xsi.FillBox, addr Rct, dRadius, edi
    OCall xsi.GetColor, NTC_TEXT_HOT
    mov ebx, eax
  .endif
  OCall xsi.DrawSymbol, addr [xsi].CloseRect, NEO_SYM_CLOSE, ebx

  ;Texts
  invoke GdiFlush
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  OCall xsi.GetColor, NTC_WINDOWTEXT
  mov edi, eax
  invoke SetTextColor, [xsi].Canvas.hDC, edi
  OCall xsi.DrawLine, [xsi].pHead, hBold, addr [xsi].HeadRect, DT_WORDBREAK or DT_NOPREFIX
  OCall xsi.DrawLine, [xsi].pText, hFont, addr [xsi].TextRect, DT_WORDBREAK or DT_NOPREFIX
  mov ecx, NTC_TEXT
  .if [xsi].dHotPart == NMB_PART_ACTION
    mov ecx, NTC_TEXT_HOT
  .endif
  mov eax, ecx
  OCall xsi.GetColor, eax
  mov edi, eax
  invoke SetTextColor, [xsi].Canvas.hDC, edi
  OCall xsi.DrawLine, [xsi].pAction, hFont, addr [xsi].ActionRect, \
                      DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX
  invoke GdiFlush
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     eax = NMB_PART_xxx or NEO_PART_NONE.

Method NeoMessageBar.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Pnt:POINT

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  invoke IsPntInRect, addr Pnt, addr [xsi].CloseRect
  .if eax != FALSE
    mov eax, NMB_PART_CLOSE
    ExitMethod
  .endif
  invoke IsPntInRect, addr Pnt, addr [xsi].ActionRect
  .if eax != FALSE
    mov eax, NMB_PART_ACTION
  .else
    mov eax, NEO_PART_NONE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.PartRelease
; Purpose:    A part was released.
; Arguments:  Arg1: NMB_PART_xxx.
;             Arg2: TRUE = the mouse is still on the part.
; Return:     Nothing.

Method NeoMessageBar.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if dInside != FALSE && dPart != NMB_PART_BODY
    mov ebx, NMBN_CLOSED
    .if dPart == NMB_PART_ACTION
      mov ebx, NMBN_ACTION
    .endif
    OCall xsi.Hide                                      ;First, the parent may show the next message
    OCall xsi.SendCommand, ebx                          ;Last call, it can destroy the object
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.Place
; Purpose:    Go to the border of the parent window (NMBS_TOP, NMBS_BOTTOM).
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBar.Place, uses xbx xdi xsi
  local Work:RECT, Own:RECT, Rct:RECT, hParentWnd:HWND, sdHeight:SDWORD

  SetObject xsi
  .if [xsi].dStyle & (NMBS_TOP or NMBS_BOTTOM)
    mov hParentWnd, $invoke(GetParent, [xsi].hWnd)
    invoke GetClientRect, hParentWnd, addr Work
    invoke SendMessage, hParentWnd, WM_NEO_FRAME, 0, 0  ;Its client area includes the caption
    .if eax == TRUE
      invoke SendMessage, hParentWnd, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        mov xbx, xax
        OCall xbx::NeoWindow.GetWorkRect, addr Work
      .endif
    .endif
    OCall xsi.Arrange, Work.right, 0
    mov sdHeight, eax
    mov ebx, Work.top
    .ifBitSet [xsi].dStyle, NMBS_BOTTOM
      mov ebx, Work.bottom
      sub ebx, eax
    .endif
    invoke SetWindowPos, [xsi].hWnd, HWND_TOP, 0, ebx, Work.right, sdHeight, \
                         SWP_NOACTIVATE or SWP_NOOWNERZORDER

    ;The controls below must not paint over it
    invoke GetWindowRect, [xsi].hWnd, addr Own
    mov xdi, $invoke(GetWindow, [xsi].hWnd, GW_HWNDNEXT)
    .while xdi != 0
      invoke GetWindowRect, xdi, addr Rct
      invoke IntersectRect, addr Rct, addr Rct, addr Own
      .if eax != FALSE
        invoke GetWindowLongPtr, xdi, GWL_STYLE
        .if !(eax & WS_CLIPSIBLINGS)
          or eax, WS_CLIPSIBLINGS
          invoke SetWindowLongPtr, xdi, GWL_STYLE, xax
        .endif
      .endif
      mov xdi, $invoke(GetWindow, xdi, GW_HWNDNEXT)
    .endw
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.Show
; Purpose:    Show a message, it replaces the one before.
; Arguments:  Arg1: -> NEO_MESSAGE.
; Return:     Nothing.

Method NeoMessageBar.Show, uses xbx xsi, pMessage:PNEO_MESSAGE
  SetObject xsi
  mov xbx, pMessage
  OCall xsi.FreeTexts
  m2m [xsi].dKind, [xbx].NEO_MESSAGE.dKind, eax
  m2m [xsi].sdTimeLeft, [xbx].NEO_MESSAGE.dTime, eax
  .if [xbx].NEO_MESSAGE.pHead != NULL
    mov [xsi].pHead, $invoke(StrNew, [xbx].NEO_MESSAGE.pHead)
  .endif
  .if [xbx].NEO_MESSAGE.pText != NULL
    mov [xsi].pText, $invoke(StrNew, [xbx].NEO_MESSAGE.pText)
  .endif
  .if [xbx].NEO_MESSAGE.pAction != NULL
    mov [xsi].pAction, $invoke(StrNew, [xbx].NEO_MESSAGE.pAction)
  .endif
  invoke KillTimer, [xsi].hWnd, NMB_TIMER
  .if [xsi].sdTimeLeft != 0
    invoke SetTimer, [xsi].hWnd, NMB_TIMER, NMB_TICK, NULL
  .endif
  OCall xsi.Layout
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNA
  OCall xsi.Invalidate
  invoke NotifyWinEvent, EVENT_SYSTEM_ALERT, [xsi].hWnd, OBJID_CLIENT, 0
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBar.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoMessageBarClass, $MethodAddr(NeoMessageBar.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBar.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoMessageBar.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoMessageBarID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
