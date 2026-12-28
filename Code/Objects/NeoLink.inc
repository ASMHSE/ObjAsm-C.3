; ==================================================================================================
; Title:      NeoLink.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoLink objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoLinkClass, "OAC_NeoLink"
else
  externdef szNeoLinkClass:CHR                              ;Defined in the object library
endif

DEF_NEOLINK           textequ <DEF_NEOCONTROL>

NEO_NOLINK            equ   -1

NEO_LINK struct                                         ;Link of a NeoLink
  dStart      DWORD     ?                               ;First character in the plain text
  dEnd        DWORD     ?                               ;Character after the link
  Item        LITEM     {}                              ;State, ID and URL
NEO_LINK ends

NEO_LINK_BOX struct                                     ;Text that is painted in one go
  Rct         RECT      {}                              ;Client coordinates
  dStart      DWORD     ?                               ;First character in the plain text
  dLength     DWORD     ?
  dLink       DWORD     ?                               ;Link index or NEO_NOLINK
NEO_LINK_BOX ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoLink
; Purpose:    Implement a text with links.
; Notes:      - The text contains tags like the SysLink control of Windows, any number of them:
;               Read the <a href="https://...">manual</a> or <a id="more">more</a>.
;             - The parent gets WM_NOTIFY with NM_CLICK or NM_RETURN and a NMLINK structure. It opens the page,
;               the control does not do it.
;             - Messages: LM_xxx. Styles: LWS_NOPREFIX, LWS_IGNORERETURN, LWS_RIGHT.
;             - With WS_TABSTOP the Tab key visits each link, Enter or Space opens it.
;             - Long lines are broken, LM_GETIDEALSIZE returns the height for a width.
;             - Dialog resource: CONTROL "<a>Text</a>", ID, "OAC_NeoLink", WS_TABSTOP, x, y, w, h

Object NeoLink, NeoLinkID, NeoControl
  VirtualMethod     Parse
  VirtualMethod     ParseTag,         PWCHAR, POINTER
  VirtualMethod     Reset
  VirtualMethod     LinkAt,           DWORD, PDWORD
  VirtualMethod     BreakLines,       DWORD, PPOINT
  VirtualMethod     EndLine,          DWORD, SDWORD
  VirtualMethod     UpdateBoxes
  VirtualMethod     SetFocusLink,     DWORD
  VirtualMethod     NextLink,         DWORD, DWORD
  VirtualMethod     SendLink,         DWORD, DWORD
  VirtualMethod     FindLink,         POINTER
  RedefineMethod    Done
  RedefineMethod    DoAccess,         DWORD, SDWORD
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  VirtualMethod     GetLinkRect,      DWORD, PRECT
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    Paint,            PRECT
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnSetText,        WPARAM, LPARAM
  RedefineMethod    OnSetFont,        WPARAM, LPARAM
  RedefineMethod    OnSize,           WPARAM, LPARAM
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  RedefineMethod    OnThemeChanged,   WPARAM, LPARAM
  RedefineMethod    OnSetFocus,       WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnHitTest,      LM_HITTEST
  VirtualEvent      OnGetIdeal,     LM_GETIDEALSIZE
  VirtualEvent      OnGetItem,      LM_GETITEM
  VirtualEvent      OnSetItem,      LM_SETITEM

  Embed             Links,          DataCollection      ;NEO_LINK items
  Embed             Boxes,          DataCollection      ;NEO_LINK_BOX items
  DefineVariable    pPlain,         PWCHAR,     NULL    ;-> Text without tags
  DefineVariable    dChars,         DWORD,      0       ;Number of characters of it
  DefineVariable    dValid,         DWORD,      FALSE   ;The boxes match the size
  DefineVariable    dFocusLink,     DWORD,      NEO_NOLINK;Link with the keyboard focus
  DefineVariable    dByMouse,       DWORD,      FALSE   ;The link was chosen with the mouse
  DefineVariable    dAscent,        DWORD,      0       ;Base line of the font

  RedefineVariable  pClassName,     offset szNeoLinkClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_LINK_RING         equ   3                           ;Space for the focus ring

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.BreakLines
; Purpose:    Break the text into lines and compute the place of each part.
; Arguments:  Arg1: Width of the control.
;             Arg2: -> POINT that receives the needed size.
; Return:     Nothing.

Method NeoLink.BreakLines, uses xbx xdi xsi, dWidth:DWORD, pSize:PPOINT
  local hDC:HDC, hPrevFont:HFONT, TMetrics:TEXTMETRIC, Extent:SIZE_, dRing:DWORD, sdX:SDWORD, sdY:SDWORD
  local dPos:DWORD, dWordEnd:DWORD, dNext:DWORD, dEnd:DWORD, dLink:DWORD, dLine:DWORD, sdRight:SDWORD
  local pBox:POINTER

  SetObject xsi
  OCall [xsi].Boxes::DataCollection.DisposeAll
  mov xbx, pSize
  m2z [xbx].POINT.x
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TMetrics
  m2m [xsi].dAscent, TMetrics.tmAscent, eax
  mov dRing, $32($OCall(xsi.Scale, NEO_LINK_RING))
  mov sdX, eax
  mov sdY, eax
  mov ecx, dWidth
  sub ecx, eax
  mov sdRight, ecx
  m2z dPos
  m2z dLine
  m2z pBox

  .while TRUE
    mov eax, dPos
    .break .if eax >= [xsi].dChars
    mov xdi, [xsi].pPlain
    lea xdi, [xdi + 2*xax]                              ;xdi -> Word
    ;New line
    .if WCHAR ptr [xdi] == 13
      inc dPos
      .continue
    .elseif WCHAR ptr [xdi] == 10
      inc dPos
      OCall xsi.EndLine, dLine, sdRight
      m2m dLine, [xsi].Boxes.dCount, eax
      m2m sdX, dRing, eax
      mov eax, TMetrics.tmHeight
      add sdY, eax
      m2z pBox
      .continue
    .endif

    ;Word and the spaces after it
    mov ebx, dPos
    .while ebx < [xsi].dChars && WCHAR ptr [xdi] > ' '
      inc ebx
      add xdi, 2
    .endw
    mov dWordEnd, ebx
    .while ebx < [xsi].dChars && WCHAR ptr [xdi] == ' '
      inc ebx
      add xdi, 2
    .endw
    .if ebx == dPos
      inc ebx                                           ;Other control character, e.g. a tab
    .endif
    mov dNext, ebx
    mov eax, dPos
    mov xdi, [xsi].pPlain
    lea xdi, [xdi + 2*xax]
    mov ebx, dWordEnd
    sub ebx, eax
    invoke GetTextExtentPoint32W, hDC, xdi, ebx, addr Extent
    mov eax, sdX
    add eax, Extent.cx_
    mov ecx, dRing
    .if SDWORD ptr eax > sdRight && SDWORD ptr ecx < sdX
      OCall xsi.EndLine, dLine, sdRight
      m2m dLine, [xsi].Boxes.dCount, eax
      m2m sdX, dRing, eax
      mov eax, TMetrics.tmHeight
      add sdY, eax
      m2z pBox
    .endif

    ;The word can begin or end within a link
    .while TRUE
      mov eax, dPos
      .break .if eax >= dNext
      mov dLink, $32($OCall(xsi.LinkAt, dPos, addr dEnd))
      mov eax, dNext
      .if eax < dEnd
        mov dEnd, eax
      .endif
      mov xbx, pBox
      .if xbx != NULL
        mov eax, dLink
        .if eax != [xbx].NEO_LINK_BOX.dLink
          xor ebx, ebx
        .endif
      .endif
      .if xbx == NULL
        MemAlloc sizeof(NEO_LINK_BOX)
        .break .if xax == NULL
        mov xbx, xax
        mov pBox, xax
        assume xbx:ptr NEO_LINK_BOX
        m2m [xbx].dLink, dLink, eax
        m2m [xbx].dStart, dPos, eax
        m2m [xbx].Rct.left, sdX, eax
        mov eax, sdY
        mov [xbx].Rct.top, eax
        add eax, TMetrics.tmHeight
        mov [xbx].Rct.bottom, eax
        OCall [xsi].Boxes::DataCollection.Insert, xbx
      .endif
      mov eax, dEnd
      mov dPos, eax
      sub eax, [xbx].dStart
      mov [xbx].dLength, eax
      mov ecx, [xbx].dStart
      mov xdi, [xsi].pPlain
      lea xdi, [xdi + 2*xcx]
      invoke GetTextExtentPoint32W, hDC, xdi, [xbx].dLength, addr Extent
      mov eax, [xbx].Rct.left
      add eax, Extent.cx_
      mov [xbx].Rct.right, eax
      mov sdX, eax
      add eax, dRing
      mov xcx, pSize
      .if SDWORD ptr eax > [xcx].POINT.x
        mov [xcx].POINT.x, eax
      .endif
      assume xbx:NOTHING
    .endw
    m2m dPos, dNext, eax
  .endw
  OCall xsi.EndLine, dLine, sdRight
  mov eax, sdY
  add eax, TMetrics.tmHeight
  add eax, dRing
  mov xcx, pSize
  mov [xcx].POINT.y, eax
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  m2z [xsi].dValid
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.DoAccess
; Purpose:    Do an action for a screen reader.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Value.
; Return:     eax = NAR_xxx.

Method NeoLink.DoAccess,, dAction:DWORD, sdValue:SDWORD
  SetObject xcx
  mov edx, sdValue
  mov eax, NAR_INVALID
  .if dAction == NAX_INVOKE && edx != 0
    dec edx
    OCall xcx.SendLink, edx, NM_CLICK                   ;It can destroy the object
    mov eax, NAR_OK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.Done
; Purpose:    Finalize the NeoLink object.
; Arguments:  None.
; Return:     Nothing.

Method NeoLink.Done, uses xsi
  SetObject xsi
  OCall xsi.Reset
  OCall [xsi].Links::DataCollection.Done
  OCall [xsi].Boxes::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.EndLine
; Purpose:    Move a line to the right side if the style is LWS_RIGHT.
; Arguments:  Arg1: Index of the first box of the line.
;             Arg2: Right side.
; Return:     Nothing.

Method NeoLink.EndLine, uses xbx xdi xsi, dFirst:DWORD, sdRight:SDWORD
  SetObject xsi
  .if [xsi].dStyle & LWS_RIGHT
    mov ebx, [xsi].Boxes.dCount
    .if ebx > dFirst
      dec ebx
      OCall [xsi].Boxes::DataCollection.ItemAt, ebx
      mov edi, sdRight
      sub edi, [xax].NEO_LINK_BOX.Rct.right
      .if SDWORD ptr edi > 0
        .while SDWORD ptr ebx >= dFirst
          OCall [xsi].Boxes::DataCollection.ItemAt, ebx
          add [xax].NEO_LINK_BOX.Rct.left, edi
          add [xax].NEO_LINK_BOX.Rct.right, edi
          dec ebx
        .endw
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.FindLink
; Purpose:    Find the link that a LITEM structure means.
; Arguments:  Arg1: -> LITEM, mask LIF_ITEMINDEX or LIF_ITEMID.
; Return:     xax -> NEO_LINK or NULL.

Method NeoLink.FindLink, uses xbx xdi xsi, pItem:POINTER
  SetObject xsi
  mov xbx, pItem
  xor eax, eax
  .ifBitSet [xbx].LITEM.mask_, LIF_ITEMINDEX
    mov ecx, [xbx].LITEM.iLink
    .if ecx < [xsi].Links.dCount
      mov edx, ecx
      OCall [xsi].Links::DataCollection.ItemAt, edx
    .endif
  .elseif [xbx].LITEM.mask_ & LIF_ITEMID
    xor edi, edi
    .while edi < [xsi].Links.dCount
      OCall [xsi].Links::DataCollection.ItemAt, edi
      lea xdx, [xax].NEO_LINK.Item.szID                 ;In 32 bit "addr" overwrites eax
      invoke StrICompW, xdx, addr [xbx].LITEM.szID
      .if eax == 0
        OCall [xsi].Links::DataCollection.ItemAt, edi
        ExitMethod
      .endif
      inc edi
    .endw
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.GetAccess
; Purpose:    Describe the text and its links for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoLink.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_TextControlTypeId
  m2m [xbx].dParts, [xsi].Links.dCount, eax
  mov edi, [xbx].dPart
  mov ecx, [xsi].dFocusLink
  inc ecx
  .if edi == 0
    mov [xbx].dPatterns, NAP_PARTS
    or [xbx].dFlags, NAF_NOSELECT or NAF_NAME           ;The window text contains the tags
    mov [xbx].sdValue, ecx
    .if ecx != 0
      BitClr [xbx].dFlags, NAF_FOCUSED                  ;The link has the focus
    .endif
    .if [xbx].pName != NULL && [xsi].pPlain != NULL
      invoke StrCCopyW, [xbx].pName, [xsi].pPlain, 255
    .endif
  .else
    mov [xbx].dType, UIA_HyperlinkControlTypeId
    mov [xbx].dPatterns, NAP_INVOKE
    .if edi != ecx
      BitClr [xbx].dFlags, NAF_FOCUSED
    .endif
    dec edi
    .if edi < [xsi].Links.dCount
      OCall xsi.UpdateBoxes
      OCall xsi.GetLinkRect, edi, addr [xbx].Bounds
      OCall [xsi].Links::DataCollection.ItemAt, edi
      mov xdi, xax
      .if !([xdi].NEO_LINK.Item.state & LIS_ENABLED)
        BitClr [xbx].dFlags, NAF_ENABLED or NAF_FOCUSABLE
      .endif
      .if [xbx].pName != NULL
        mov ecx, [xdi].NEO_LINK.dEnd
        sub ecx, [xdi].NEO_LINK.dStart
        uMin ecx, 255, ecx
        shl ecx, 1
        mov eax, [xdi].NEO_LINK.dStart
        mov xdx, [xsi].pPlain
        lea xdx, [xdx + 2*xax]
        mov xax, [xbx].pName
        mov WCHAR ptr [xax + xcx], 0
        mov edi, ecx
        invoke MemClone, xax, xdx, edi
      .endif
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.GetIdealSize
; Purpose:    Return the size of the text without line breaks.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoLink.GetIdealSize,, pSize:PPOINT
  SetObject xcx
  OCall xcx.BreakLines, 7FFFh, pSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.GetLinkRect
; Purpose:    Return the area around all parts of a link.
; Arguments:  Arg1: Link index.
;             Arg2: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoLink.GetLinkRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  SetObject xsi
  mov xdi, pRect
  invoke MemZero, xdi, sizeof(RECT)
  xor ebx, ebx
  .while ebx < [xsi].Boxes.dCount
    OCall [xsi].Boxes::DataCollection.ItemAt, ebx
    mov ecx, [xax].NEO_LINK_BOX.dLink
    .if ecx == dIndex
      invoke UnionRect, xdi, xdi, addr [xax].NEO_LINK_BOX.Rct
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.LinkAt
; Purpose:    Find the link of a character.
; Arguments:  Arg1: Position in the plain text.
;             Arg2: -> DWORD that receives the position where this link or the text before a link ends.
; Return:     eax = Link index or NEO_NOLINK.

Method NeoLink.LinkAt, uses xbx xdi xsi, dPos:DWORD, pEnd:PDWORD
  SetObject xsi
  mov xdi, pEnd
  m2m DWORD ptr [xdi], [xsi].dChars, eax
  xor ebx, ebx
  .while ebx < [xsi].Links.dCount
    OCall [xsi].Links::DataCollection.ItemAt, ebx
    mov ecx, dPos
    .if ecx < [xax].NEO_LINK.dStart
      m2m DWORD ptr [xdi], [xax].NEO_LINK.dStart, ecx
      .break
    .elseif ecx < [xax].NEO_LINK.dEnd
      m2m DWORD ptr [xdi], [xax].NEO_LINK.dEnd, ecx
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  mov eax, NEO_NOLINK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.NextLink
; Purpose:    Find the next link that is not disabled.
; Arguments:  Arg1: Link index or NEO_NOLINK = from outside.
;             Arg2: TRUE = backwards.
; Return:     eax = Link index or NEO_NOLINK.

Method NeoLink.NextLink, uses xbx xsi, dIndex:DWORD, dBack:DWORD
  SetObject xsi
  mov ebx, dIndex
  .if ebx == NEO_NOLINK && dBack != FALSE
    mov ebx, [xsi].Links.dCount
  .endif
  .while TRUE
    .if dBack != FALSE
      dec ebx
    .else
      inc ebx
    .endif
    .if ebx >= [xsi].Links.dCount                       ;Unsigned: -1 ends it too
      mov ebx, NEO_NOLINK
      .break
    .endif
    OCall [xsi].Links::DataCollection.ItemAt, ebx
    .break .if [xax].NEO_LINK.Item.state & LIS_ENABLED
  .endw
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoLink.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Links::DataCollection.Init, xsi, 4, 4, COL_MAX_CAPACITY
  OCall [xsi].Boxes::DataCollection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  ACall xsi.OnCreate, wParam, lParam
  OCall xsi.Parse
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoLink.OnDpiParent,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2z [xcx].dValid
  ACall xcx.OnDpiParent, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. Tab goes to the next link first.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoLink.OnGetDlgCode, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor edi, edi
  mov xbx, lParam
  .if xbx != NULL && [xbx].MSG.message == WM_KEYDOWN
    .if [xbx].MSG.wParam == VK_TAB
      invoke GetKeyState, VK_SHIFT
      and eax, 8000h
      OCall xsi.NextLink, [xsi].dFocusLink, eax
      .if eax != NEO_NOLINK
        mov edi, DLGC_WANTMESSAGE
      .endif
    .elseif [xbx].MSG.wParam == VK_RETURN && [xsi].dFocusLink != NEO_NOLINK && \
            !([xsi].dStyle & LWS_IGNORERETURN)
      mov edi, DLGC_WANTMESSAGE
    .endif
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnGetIdeal
; Purpose:    Event procedure for LM_GETIDEALSIZE message. The first parameter is the largest width.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Height.

Method NeoLink.OnGetIdeal,, wParam:WPARAM, lParam:LPARAM
  local Dim:POINT

  SetObject xcx
  mov edx, DWORD ptr wParam
  .if edx == 0
    mov edx, 7FFFh
  .endif
  OCall xcx.BreakLines, edx, addr Dim
  mov xdx, lParam
  .if xdx != NULL
    m2m [xdx].SIZE_.cx_, Dim.x, eax
    m2m [xdx].SIZE_.cy, Dim.y, eax
  .endif
  mov eax, Dim.y
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnGetItem
; Purpose:    Event procedure for LM_GETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the link exists.

Method NeoLink.OnGetItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.FindLink, xbx
  .if xax != NULL
    lea xdi, [xax].NEO_LINK.Item
    m2m [xbx].LITEM.iLink, [xdi].LITEM.iLink, eax
    .ifBitSet [xbx].LITEM.mask_, LIF_STATE
      mov ecx, [xdi].LITEM.state
      mov eax, [xsi].dFocusLink
      .if eax == [xdi].LITEM.iLink
        or ecx, LIS_FOCUSED
      .endif
      and ecx, [xbx].LITEM.stateMask
      mov [xbx].LITEM.state, ecx
    .endif
    .ifBitSet [xbx].LITEM.mask_, LIF_ITEMID
      invoke StrCCopyW, addr [xbx].LITEM.szID, addr [xdi].LITEM.szID, MAX_LINKID_TEXT - 1
    .endif
    .ifBitSet [xbx].LITEM.mask_, LIF_URL
      invoke StrCCopyW, addr [xbx].LITEM.szUrl, addr [xdi].LITEM.szUrl, L_MAX_URL_LENGTH - 1
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnHitTest
; Purpose:    Event procedure for LM_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if there is a link.

Method NeoLink.OnHitTest, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.PartAt, [xbx].LHITTESTINFO.pt.x, [xbx].LHITTESTINFO.pt.y
  mov edi, eax
  .if edi != 0
    dec edi
    mov [xbx].LHITTESTINFO.item.iLink, edi
    OCall [xsi].Links::DataCollection.ItemAt, edi
    invoke StrCCopyW, addr [xbx].LHITTESTINFO.item.szID, addr [xax].NEO_LINK.Item.szID, \
                      MAX_LINKID_TEXT - 1
    mov edi, TRUE
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoLink.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dByMouse != FALSE
    m2z [xsi].dByMouse
    OCall xsi.Invalidate
  .endif
  .if wParam == VK_TAB
    invoke GetKeyState, VK_SHIFT
    and eax, 8000h
    OCall xsi.NextLink, [xsi].dFocusLink, eax
    .if eax != NEO_NOLINK
      OCall xsi.SetFocusLink, eax
    .endif
  .elseif (wParam == VK_RETURN || wParam == VK_SPACE) && [xsi].dFocusLink != NEO_NOLINK
    OCall xsi.SendLink, [xsi].dFocusLink, NM_RETURN     ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message. Show a hand over a link.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.

Method NeoLink.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  movzx eax, lParam.DOUBLEWORD.LoWrd
  .if eax == HTCLIENT
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    OCall xsi.PartAt, Pnt.x, Pnt.y
    .if eax != NEO_PART_NONE
      invoke LoadCursor, 0, IDC_HAND
      invoke SetCursor, xax
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SETCURSOR, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message. With Shift + Tab the last link gets the focus.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoLink.OnSetFocus, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  invoke GetKeyState, VK_TAB
  .if SWORD ptr ax < 0
    m2z [xsi].dByMouse
    invoke GetKeyState, VK_SHIFT
    xor ebx, ebx
    .if SWORD ptr ax < 0
      inc ebx
    .endif
    OCall xsi.NextLink, NEO_NOLINK, ebx
    OCall xsi.SetFocusLink, eax
  .elseif [xsi].dFocusLink == NEO_NOLINK
    OCall xsi.NextLink, NEO_NOLINK, FALSE
    OCall xsi.SetFocusLink, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoLink.OnSetFont,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2z [xcx].dValid
  ACall xcx.OnSetFont, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnSetItem
; Purpose:    Event procedure for LM_SETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the link exists.

Method NeoLink.OnSetItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.FindLink, xbx
  .if xax != NULL
    lea xdi, [xax].NEO_LINK.Item
    .ifBitSet [xbx].LITEM.mask_, LIF_STATE
      mov ecx, [xbx].LITEM.stateMask
      mov eax, [xbx].LITEM.state
      and eax, ecx
      not ecx
      and ecx, [xdi].LITEM.state
      or ecx, eax
      and ecx, not LIS_FOCUSED
      mov [xdi].LITEM.state, ecx
      .if [xbx].LITEM.stateMask & LIS_FOCUSED
        .if [xbx].LITEM.state & LIS_FOCUSED
          OCall xsi.SetFocusLink, [xdi].LITEM.iLink
        .else
          mov eax, [xsi].dFocusLink
          .if eax == [xdi].LITEM.iLink
            OCall xsi.SetFocusLink, NEO_NOLINK
          .endif
        .endif
      .endif
    .endif
    .if ([xbx].LITEM.mask_ & LIF_ITEMID) && ([xbx].LITEM.mask_ & LIF_ITEMINDEX)
      invoke StrCCopyW, addr [xdi].LITEM.szID, addr [xbx].LITEM.szID, MAX_LINKID_TEXT - 1
    .endif
    .ifBitSet [xbx].LITEM.mask_, LIF_URL
      invoke StrCCopyW, addr [xdi].LITEM.szUrl, addr [xbx].LITEM.szUrl, L_MAX_URL_LENGTH - 1
    .endif
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = TRUE if the text was set.

Method NeoLink.OnSetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetText, wParam, lParam
  mov xbx, xax
  OCall xsi.Parse
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoLink.OnSize,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2z [xcx].dValid
  ACall xcx.OnSize, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.OnThemeChanged
; Purpose:    Event procedure for WM_THEMECHANGED message. The font can be a new one.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoLink.OnThemeChanged,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2z [xcx].dValid
  ACall xcx.OnThemeChanged, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.Paint
; Purpose:    Paint text and links.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoLink.Paint, uses xbx xdi xsi, pRect:PRECT
  local dIndex:DWORD, hPrevFont:HFONT, Rct:RECT, dColor:COLORREF, dPixel:DWORD, dState:DWORD

  SetObject xsi
  OCall xsi.UpdateBoxes
  mov dPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  m2z dIndex
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].Boxes.dCount
    OCall [xsi].Boxes::DataCollection.ItemAt, eax
    mov xbx, xax
    assume xbx:ptr NEO_LINK_BOX
    mov edi, NTC_WINDOWTEXT
    m2z dState
    .if [xbx].dLink != NEO_NOLINK
      OCall [xsi].Links::DataCollection.ItemAt, [xbx].dLink
      m2m dState, [xax].NEO_LINK.Item.state, ecx
      mov edi, NTC_ACCENT
      mov eax, [xbx].dLink
      inc eax
      .if eax == [xsi].dHotPart || eax == [xsi].dPressedPart
        mov edi, NTC_ACCENT_HOT
      .endif
      .if !(dState & LIS_ENABLED)
        mov edi, NTC_TEXT_DISABLED
      .endif
      mov eax, [xbx].dLink
      mov ecx, [xsi].dCtlState
      and ecx, NEOS_FOCUSED or NEOS_HIDEFOCUS
      .if eax == [xsi].dFocusLink && ecx == NEOS_FOCUSED && [xsi].dByMouse == FALSE
        CloneRect Rct, [xbx].Rct, xax
        mov eax, dPixel
        shl eax, 1
        sub Rct.left, eax
        add Rct.right, eax
        OCall xsi.GetFocusColor
        OCall xsi.FillBox, addr Rct, 3, eax
        mov eax, dPixel
        add Rct.left, eax
        add Rct.top, eax
        sub Rct.right, eax
        sub Rct.bottom, eax
        OCall xsi.GetColor, [xsi].dBackColor
        OCall xsi.FillBox, addr Rct, 2, eax
      .endif
    .endif
    .ifBitSet [xsi].dCtlState, NEOS_DISABLED
      mov edi, NTC_TEXT_DISABLED
    .endif
    mov dColor, $32($OCall(xsi.GetColor, edi))
    mov xdx, [xsi].pTheme
    mov ecx, [xdx].$Obj(NeoTheme).dState
    .if edi == NTC_ACCENT && (dState & LIS_VISITED) && !(ecx & NTS_HIGHCONTRAST)
      mov dColor, $RGB(116,077,169)
      .if ecx & NTS_DARK
        mov dColor, $RGB(190,160,240)
      .endif
    .endif
    invoke SetTextColor, [xsi].Canvas.hDC, dColor
    mov eax, [xbx].dStart
    mov xdi, [xsi].pPlain
    lea xdi, [xdi + 2*xax]
    invoke TextOutW, [xsi].Canvas.hDC, [xbx].Rct.left, [xbx].Rct.top, xdi, [xbx].dLength
    invoke GdiFlush
    .if [xbx].dLink != NEO_NOLINK
      CloneRect Rct, [xbx].Rct, xax
      mov eax, Rct.top
      add eax, [xsi].dAscent
      add eax, dPixel
      mov Rct.top, eax
      add eax, dPixel
      mov Rct.bottom, eax
      OCall xsi.FillBox, addr Rct, 0, dColor
    .endif
    assume xbx:NOTHING
    inc dIndex
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.Parse
; Purpose:    Split the window text into plain text and links.
; Arguments:  None.
; Return:     Nothing.

Method NeoLink.Parse, uses xbx xdi xsi
  local pRaw:PWCHAR, pLink:POINTER, dChars:DWORD

  SetObject xsi
  OCall xsi.Reset
  m2z pLink
  invoke GetWindowTextLengthW, [xsi].hWnd
  .if eax != 0
    inc eax
    mov dChars, eax
    shl eax, 1
    mov ebx, eax
    MemAlloc ebx
    mov pRaw, xax
    MemAlloc ebx
    mov [xsi].pPlain, xax
    .if pRaw != NULL && xax != NULL
      mov xdi, xax
      invoke GetWindowTextW, [xsi].hWnd, pRaw, dChars
      mov xbx, pRaw
      .while WCHAR ptr [xbx] != 0
        movzx eax, WCHAR ptr [xbx]
        .if eax == '<'
          movzx ecx, WCHAR ptr [xbx + 2]
          movzx edx, WCHAR ptr [xbx + 4]
          or ecx, 20h                                   ;Lower case
          .if pLink == NULL && ecx == 'a' && (edx == ' ' || edx == '>')
            add xbx, 4
            MemAlloc sizeof(NEO_LINK), MEM_INIT_ZERO
            .break .if xax == NULL
            mov pLink, xax
            mov ecx, [xsi].dChars
            mov [xax].NEO_LINK.dStart, ecx
            mov [xax].NEO_LINK.dEnd, ecx
            mov [xax].NEO_LINK.Item.state, LIS_ENABLED
            m2m [xax].NEO_LINK.Item.iLink, [xsi].Links.dCount, ecx
            OCall [xsi].Links::DataCollection.Insert, xax
            mov xbx, $OCall(xsi.ParseTag, xbx, pLink)
            .continue
          .endif
          or edx, 20h
          .if pLink != NULL && WCHAR ptr [xbx + 2] == '/' && edx == 'a' && WCHAR ptr [xbx + 6] == '>'
            mov xax, pLink
            m2m [xax].NEO_LINK.dEnd, [xsi].dChars, ecx
            m2z pLink
            add xbx, 8
            .continue
          .endif
        .elseif eax == '&' && !([xsi].dStyle & LWS_NOPREFIX)
          add xbx, 2                                    ;Access key
          movzx eax, WCHAR ptr [xbx]
          .break .if eax == 0
        .endif
        mov eax, DWORD ptr [xbx]
        mov WCHAR ptr [xdi], ax
        add xbx, 2
        add xdi, 2
        inc [xsi].dChars
      .endw
      mov WCHAR ptr [xdi], 0
      .if pLink != NULL                                 ;</a> is missing
        mov xax, pLink
        m2m [xax].NEO_LINK.dEnd, [xsi].dChars, ecx
      .endif
    .endif
    .if pRaw != NULL
      MemFree pRaw
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.ParseTag
; Purpose:    Read the attributes href and id of a link.
; Arguments:  Arg1: -> Text after "<a".
;             Arg2: -> NEO_LINK.
; Return:     xax -> Text after ">".

Method NeoLink.ParseTag, uses xbx xdi xsi, pText:PWCHAR, pLink:POINTER
  local dName:DWORD, dLimit:DWORD, dQuote:DWORD

  mov xbx, pText
  .while TRUE
    movzx eax, WCHAR ptr [xbx]
    .break .if eax == 0
    .if eax == '>'
      add xbx, 2
      .break
    .endif
    .if eax <= ' '
      add xbx, 2
      .continue
    .endif

    ;Name, up to 4 letters: href or id
    m2z dName
    .while eax != 0 && eax > ' ' && eax != '=' && eax != '>'
      or eax, 20h
      mov ecx, dName
      shl ecx, 8
      or ecx, eax
      mov dName, ecx
      add xbx, 2
      movzx eax, WCHAR ptr [xbx]
    .endw
    .while eax == ' '
      add xbx, 2
      movzx eax, WCHAR ptr [xbx]
    .endw
    .continue .if eax != '='
    add xbx, 2
    movzx eax, WCHAR ptr [xbx]
    .while eax == ' '
      add xbx, 2
      movzx eax, WCHAR ptr [xbx]
    .endw

    ;Value
    m2z dQuote
    .if eax == '"' || eax == "'"
      mov dQuote, eax
      add xbx, 2
    .endif
    xor edi, edi
    m2z dLimit
    mov xdx, pLink
    .if dName == 'href'
      lea xdi, [xdx].NEO_LINK.Item.szUrl
      mov dLimit, L_MAX_URL_LENGTH - 1
    .elseif dName == 'id'
      lea xdi, [xdx].NEO_LINK.Item.szID
      mov dLimit, MAX_LINKID_TEXT - 1
    .endif
    .while TRUE
      movzx eax, WCHAR ptr [xbx]
      .break .if eax == 0
      .if dQuote == 0
        .break .if eax <= ' ' || eax == '>'
      .else
        .if eax == dQuote
          add xbx, 2
          .break
        .endif
      .endif
      .if dLimit != 0
        mov WCHAR ptr [xdi], ax                         ;The buffer is zeroed
        add xdi, 2
        dec dLimit
      .endif
      add xbx, 2
    .endw
  .endw
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.PartAt
; Purpose:    Find the link at a position. A finger does not have to hit it exactly.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Link index + 1 or NEO_PART_NONE.

Method NeoLink.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT, dIndex:DWORD

  SetObject xsi
  OCall xsi.UpdateBoxes
  xor edi, edi                                          ;Tolerance
  .while TRUE
    m2z dIndex
    .while TRUE
      mov eax, dIndex
      .break .if eax >= [xsi].Boxes.dCount
      OCall [xsi].Boxes::DataCollection.ItemAt, eax
      mov ebx, [xax].NEO_LINK_BOX.dLink
      .if ebx != NEO_NOLINK
        CloneRect Rct, [xax].NEO_LINK_BOX.Rct, xcx
        GrowRect Rct, edi
        mov eax, sdX
        mov ecx, sdY
        .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right && \
            SDWORD ptr ecx >= Rct.top && SDWORD ptr ecx < Rct.bottom
          OCall [xsi].Links::DataCollection.ItemAt, ebx
          .if [xax].NEO_LINK.Item.state & LIS_ENABLED
            lea eax, [ebx + 1]
          .else
            xor eax, eax
          .endif
          ExitMethod
        .endif
      .endif
      inc dIndex
    .endw
    .break .if edi != 0
    OCall xsi.IsTouchInput
    .break .if eax == FALSE
    mov edi, $32($OCall(xsi.Scale, 10))
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.PartPress
; Purpose:    A link was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoLink.PartPress,, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xcx
  mov edx, dPart
  dec edx
  mov [xcx].dByMouse, TRUE                              ;No frame
  OCall xcx.SetFocusLink, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.PartRelease
; Purpose:    A link was clicked if the mouse is still over it.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still over the part.
; Return:     Nothing.

Method NeoLink.PartRelease,, dPart:DWORD, dInside:DWORD
  SetObject xcx
  .if dInside != FALSE
    mov edx, dPart
    dec edx
    OCall xcx.SendLink, edx, NM_CLICK                   ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.Reset
; Purpose:    Delete the links and the plain text.
; Arguments:  None.
; Return:     Nothing.

Method NeoLink.Reset, uses xsi
  SetObject xsi
  OCall [xsi].Links::DataCollection.DisposeAll
  OCall [xsi].Boxes::DataCollection.DisposeAll
  .if [xsi].pPlain != NULL
    MemFree [xsi].pPlain
    m2z [xsi].pPlain
  .endif
  m2z [xsi].dChars
  m2z [xsi].dValid
  mov [xsi].dFocusLink, NEO_NOLINK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.SendLink
; Purpose:    Tell the parent about a click with a WM_NOTIFY message.
; Arguments:  Arg1: Link index.
;             Arg2: NM_CLICK or NM_RETURN.
; Return:     Nothing.

Method NeoLink.SendLink, uses xbx xdi xsi, dIndex:DWORD, dCode:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].Links.dCount
    OCall [xsi].Links::DataCollection.ItemAt, eax
    mov xdi, xax
    MemAlloc sizeof(NMLINK), MEM_INIT_ZERO              ;Too large for the stack
    .if xax != NULL
      mov xbx, xax
      assume xbx:ptr NMLINK
      invoke MemClone, addr [xbx].item, addr [xdi].NEO_LINK.Item, sizeof(LITEM)
      mov [xbx].item.mask_, LIF_ITEMINDEX or LIF_STATE or LIF_ITEMID or LIF_URL
      m2m [xbx].hdr.hwndFrom, [xsi].hWnd, xax
      mov eax, dCode
      mov [xbx].hdr.code, eax
      invoke GetWindowLongPtr, [xsi].hWnd, GWL_ID
      mov [xbx].hdr.idFrom, xax
      mov xdi, $invoke(GetParent, [xsi].hWnd)
      invoke SendMessage, xdi, WM_NOTIFY, [xbx].hdr.idFrom, xbx ;It can destroy the object
      assume xbx:NOTHING
      MemFree xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.SetFocusLink
; Purpose:    Move the keyboard focus to a link.
; Arguments:  Arg1: Link index or NEO_NOLINK.
; Return:     Nothing.

Method NeoLink.SetFocusLink, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  mov ebx, dIndex
  .if ebx != [xsi].dFocusLink
    mov [xsi].dFocusLink, ebx
    OCall xsi.Invalidate
    .if ebx != NEO_NOLINK && ([xsi].dCtlState & NEOS_FOCUSED)
      inc ebx
      invoke NotifyWinEvent, EVENT_OBJECT_FOCUS, [xsi].hWnd, OBJID_CLIENT, ebx
      DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, ebx, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.UpdateBoxes
; Purpose:    Compute the lines again if something has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoLink.UpdateBoxes, uses xsi
  local CRect:RECT, Dim:POINT

  SetObject xsi
  .if [xsi].dValid == FALSE
    invoke GetClientRect, [xsi].hWnd, addr CRect
    OCall xsi.BreakLines, CRect.right, addr Dim
    mov [xsi].dValid, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoLink.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoLinkClass, $MethodAddr(NeoLink.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLink.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoLink.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoLinkID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
