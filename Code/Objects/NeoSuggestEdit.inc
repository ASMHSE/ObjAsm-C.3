; ==================================================================================================
; Title:      NeoSuggestEdit.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoSuggestEdit objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoSuggestEditClass, "OAC_NeoSuggestEdit"
else
  externdef szNeoSuggestEditClass:CHR                   ;Defined in the object library
endif

DEF_NEOSUGGESTEDIT    textequ <DEF_NEOCONTROL>

;Styles
NSES_PREFIX           equ   1000h                       ;Only texts that start with the typed text

;Messages
NSEM_ADD              equ   WM_USER + 250               ;lParam -> Text to suggest
NSEM_RESET            equ   WM_USER + 251               ;Remove all texts
NSEM_GETCOUNT         equ   WM_USER + 252               ;Return: number of all texts
NSEM_SETROWS          equ   WM_USER + 253               ;wParam = largest number of visible rows

;Notifications with WM_COMMAND, besides those of NeoEdit
NSEN_QUERY            equ   1                           ;The text was changed. The parent can change the
                                                        ;  suggestions now, before they are shown
NSEN_PICK             equ   2                           ;The user has taken a suggestion


; --------------------------------------------------------------------------------------------------
; Object:     NeoSuggestList
; Purpose:    Implement the list of a NeoSuggestEdit. The matching part of each text is bold.

Object NeoSuggestList, NeoSuggestListID, NeoDropList
  RedefineMethod    PaintImage,     DWORD, PRECT
  RedefineMethod    PaintItemText,  PSTRING, PRECT
ObjectEnd


; --------------------------------------------------------------------------------------------------
; Object:     NeoSuggestEdit
; Purpose:    Implement an input field that suggests texts while the user is typing.
; Notes:      - It is a NeoEdit with a list below it. NSEM_ADD adds a text, it is copied. Upper and
;             lower case are
;               the same. Texts that start with the typed text come first, then those that contain
;             it.
;             - For a long or changing list, e.g. file names, the parent handles NSEN_QUERY: it
;             reads the text
;               and calls NSEM_RESET and NSEM_ADD.
;             - Keyboard: Down opens the list and selects, Enter takes the text, Esc brings the
;             typed text back.
;               Any other text can be typed too.
;             - The parent gets EN_CHANGE for every change and NSEN_PICK if a suggestion was taken.
;             - The X at the right side deletes the text.
;             - WM_SETTEXT doesn't open the list.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoSuggestEdit", WS_TABSTOP, x, y, w, h

Object NeoSuggestEdit, NeoSuggestEditID, NeoEdit
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetTextRect,    PRECT
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnEnable,       WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM
  RedefineMethod    OnMouseWheel,   WPARAM, LPARAM
  RedefineMethod    OnSetCursor,    WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    ReplaceSel,     PSTRING, DWORD, DWORD
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     AddText,        PSTRING
  VirtualMethod     CloseUp
  VirtualMethod     FindText,       PSTRING, PSTRING
  VirtualMethod     PutText,        PSTRING
  VirtualMethod     Suggest

  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnPopupEnd,     WM_NEO_POPUPEND
  VirtualEvent      OnSugAdd,       NSEM_ADD
  VirtualEvent      OnSugCount,     NSEM_GETCOUNT
  VirtualEvent      OnSugReset,     NSEM_RESET
  VirtualEvent      OnSugRows,      NSEM_SETROWS

  Embed             Popup,          NeoPopup
  Embed             List,           NeoSuggestList
  Embed             Texts,          DataCollection      ;Copies of all texts
  DefineVariable    pTyped,         PSTRING,    NULL    ;What the user has typed
  DefineVariable    dMaxRows,       DWORD,      8
  DefineVariable    dSilent,        DWORD,      FALSE   ;The control changes the text itself

  RedefineVariable  pClassName,     offset szNeoSuggestEditClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NSE_CLEAR             equ   24                          ;Width of the X at 96 DPI
NSE_LIMIT             equ   100                         ;Largest number of suggestions
NSE_PART_CLEAR        equ   2

.code
; Methods of NeoSuggestList

; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestList.PaintImage
; Purpose:    There are no images.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT.
; Return:     eax = Zero, the width.

Method NeoSuggestList.PaintImage,, dIndex:DWORD, pRect:PRECT
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestList.PaintItemText
; Purpose:    Paint a text, the matching part is bold.
; Arguments:  Arg1: -> Text.
;             Arg2: -> RECT.
; Return:     Nothing.

Method NeoSuggestList.PaintItemText, uses xbx xdi xsi, pString:PSTRING, pRect:PRECT
  local Rct:RECT, dPos:DWORD, dCount:DWORD, dPart:DWORD, hFont:HFONT, PartSize:POINT
  local sdTop:SDWORD

  SetObject xsi
  mov xbx, [xsi].pOwner
  m2z dCount
  m2z dPos
  .if [xbx].$Obj(NeoSuggestEdit).pTyped != NULL
    mov dCount, $32($invoke(StrLength, [xbx].$Obj(NeoSuggestEdit).pTyped))
    .if eax != 0
      OCall xbx::NeoSuggestEdit.FindText, pString, [xbx].$Obj(NeoSuggestEdit).pTyped
      mov dPos, eax
      .if eax == -1
        m2z dPos
        m2z dCount
      .endif
    .endif
  .endif

  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov xdi, pString
  xor ebx, ebx                                          ;0 = before, 1 = matching part, 2 = behind
  .while ebx < 3
    mov eax, dPos
    .if ebx == 1
      mov eax, dCount
    .elseif ebx == 2
      mov eax, -1
    .endif
    mov dPart, eax
    .if eax != 0
      m2z hFont
      .if ebx == 1
        OCall [xsi].pTheme::NeoTheme.GetBoldFont, [xsi].dDpi
        mov hFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
      .endif
      .if ebx != 2
        invoke GetTextExtentPoint32, [xsi].Canvas.hDC, xdi, dPart, addr PartSize
        mov eax, Rct.top
        add eax, Rct.bottom
        sub eax, PartSize.y
        sar eax, 1
        mov sdTop, eax
        invoke ExtTextOut, [xsi].Canvas.hDC, Rct.left, sdTop, ETO_CLIPPED, addr Rct, xdi, dPart, NULL
      .else
        invoke DrawText, [xsi].Canvas.hDC, xdi, dPart, addr Rct, \
                         DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
      .endif
      .if hFont != 0
        invoke SelectObject, [xsi].Canvas.hDC, hFont
      .endif
      .break .if ebx == 2
      mov eax, PartSize.x
      add Rct.left, eax
      mov eax, dPart
      lea xdi, [xdi + sizeof(CHR)*xax]
    .endif
    inc ebx
  .endw
MethodEnd


; Methods of NeoSuggestEdit

; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.AddText
; Purpose:    Add a text to the suggestions.
; Arguments:  Arg1: -> Text, it is copied.
; Return:     Nothing.

Method NeoSuggestEdit.AddText, uses xbx xsi, pString:PSTRING
  local pCopy:POINTER

  SetObject xsi
  .if pString != NULL
    invoke StrLength, pString
    lea ebx, [sizeof(CHR)*eax + sizeof(CHR)]
    MemAlloc xbx
    .if xax != NULL
      mov pCopy, xax
      invoke MemClone, pCopy, pString, ebx
      OCall [xsi].Texts::DataCollection.Insert, pCopy
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.CloseUp
; Purpose:    Close the list.
; Arguments:  None.
; Return:     Nothing.

Method NeoSuggestEdit.CloseUp, uses xsi
  SetObject xsi
  .if [xsi].Popup.dOpen != FALSE
    OCall [xsi].Popup::NeoPopup.Close
    OCall xsi.NotifyAccess
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoSuggestEdit.Done, uses xsi
  SetObject xsi
  OCall [xsi].List::NeoSuggestList.Done
  OCall [xsi].Popup::NeoPopup.Done
  OCall [xsi].Texts::DataCollection.Done
  invoke StrDispose, [xsi].pTyped
  m2z [xsi].pTyped
  ACall xsi.Done
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.FindText
; Purpose:    Search a text in another one. Upper and lower case are the same.
; Arguments:  Arg1: -> Text.
;             Arg2: -> Text to search.
; Return:     eax = Position or -1.

Method NeoSuggestEdit.FindText, uses xbx xdi, pString:PSTRING, pSearch:PSTRING
  local dCount:DWORD, dLast:DWORD

  mov dCount, $32($invoke(StrLength, pSearch))
  mov ebx, $32($invoke(StrLength, pString))
  sub ebx, dCount
  .if SDWORD ptr ebx >= 0
    mov dLast, ebx
    xor ebx, ebx
    .while ebx <= dLast
      mov xdi, pString
      lea xdi, [xdi + sizeof(CHR)*xbx]
      invoke CompareString, LOCALE_USER_DEFAULT, NORM_IGNORECASE, xdi, dCount, pSearch, dCount
      .if eax == CSTR_EQUAL
        mov eax, ebx
        ExitMethod
      .endif
      inc ebx
    .endw
  .endif
  mov eax, -1
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoSuggestEdit.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  BitSet [xbx].NEO_ACCESS_INFO.dPatterns, NAP_EXPAND
  .if [xsi].Popup.dOpen != FALSE
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_EXPANDED
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.GetTextRect
; Purpose:    Return the area of the text. There is space for the X.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoSuggestEdit.GetTextRect, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  ACall xsi.GetTextRect, xbx
  OCall xsi.Scale, NSE_CLEAR - 8                        ;8 pixels are already free
  sub [xbx].RECT.right, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx ebx, wParam.DOUBLEWORD.HiWrd
  mov xdi, [xsi].hWnd
  .if ebx == LBN_SELCHANGE || ebx == LBN_DBLCLK         ;Keyboard or click
    .if ebx == LBN_DBLCLK
      OCall xsi.CloseUp
    .endif
    OCall [xsi].List::NeoSuggestList.GetItem, [xsi].List.dCurSel
    .if xax != NULL
      add xax, sizeof(NEO_ITEM)
      OCall xsi.PutText, xax
      invoke IsWindow, xdi                              ;The parent can destroy the object
      .if eax != FALSE && ebx == LBN_DBLCLK
        OCall xsi.SendCommand, NSEN_PICK                ;Last call, it can destroy the object
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Def:DEF_NEOCONTROL

  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  OCall [xsi].Texts::DataCollection.Init, xsi, 32, 32, COL_MAX_CAPACITY
  OCall [xsi].Popup::NeoPopup.Init, xsi, [xsi].hWnd
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov Def.dStyle, LBS_NOTIFY
  OCall [xsi].List::NeoSuggestList.Init, xsi, [xsi].Popup.hWnd, addr Def
  m2m [xsi].Popup.hContent, [xsi].List.hWnd, xax
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnEnable
; Purpose:    Event procedure for WM_ENABLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnEnable, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp
  ACall xsi.OnEnable, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoSuggestEdit.OnGetDlgCode, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($ACall(xsi.OnGetDlgCode, wParam, lParam))
  mov xcx, lParam
  .if xcx != NULL && [xsi].Popup.dOpen != FALSE
    .if [xcx].MSG.message == WM_KEYDOWN
      ;Enter goes to the dialog if no suggestion is selected
      .if [xcx].MSG.wParam == VK_ESCAPE || \
          ([xcx].MSG.wParam == VK_RETURN && [xsi].List.dCurSel != NEO_NOITEM)
        or ebx, DLGC_WANTMESSAGE
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnKeyDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  .if [xsi].Popup.dOpen != FALSE
    .if ebx == VK_RETURN
      OCall xsi.CloseUp
      .if [xsi].List.dCurSel != NEO_NOITEM
        OCall xsi.SendCommand, NSEN_PICK                ;Last call, it can destroy the object
      .endif
    .elseif ebx == VK_ESCAPE
      OCall xsi.CloseUp
      .if [xsi].List.dCurSel != NEO_NOITEM
        OCall xsi.PutText, [xsi].pTyped                 ;Last call, it can destroy the object
      .endif
    .elseif ebx == VK_UP || ebx == VK_DOWN || ebx == VK_PRIOR || ebx == VK_NEXT
      OCall [xsi].List::NeoSuggestList.OnKeyDown, wParam, lParam ;=> OnCommand
    .else
      ACall xsi.OnKeyDown, wParam, lParam
    .endif
  .elseif ebx == VK_DOWN && !([xsi].dStyle & ES_READONLY)
    OCall xsi.Suggest
  .else
    ACall xsi.OnKeyDown, wParam, lParam
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp
  ACall xsi.OnKillFocus, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSuggestEdit.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].Popup.dOpen != FALSE
    OCall [xsi].List::NeoSuggestList.OnMouseWheel, wParam, lParam
    xor eax, eax
  .else
    ACall xsi.OnMouseWheel, wParam, lParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnPopupEnd
; Purpose:    Event procedure for WM_NEO_POPUPEND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnPopupEnd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CloseUp
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSuggestEdit.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  invoke GetCursorPos, addr Pnt
  invoke ScreenToClient, [xsi].hWnd, addr Pnt
  OCall xsi.PartAt, Pnt.x, Pnt.y
  .if eax == NSE_PART_CLEAR
    OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
  .else
    ACall xsi.OnSetCursor, wParam, lParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnSugAdd
; Purpose:    Event procedure for NSEM_ADD message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnSugAdd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.AddText, PSTRING ptr lParam
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnSugCount
; Purpose:    Event procedure for NSEM_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of texts.

Method NeoSuggestEdit.OnSugCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Texts.dCount
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnSugReset
; Purpose:    Event procedure for NSEM_RESET message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnSugReset,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall [xcx].Texts::DataCollection.DisposeAll
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.OnSugRows
; Purpose:    Event procedure for NSEM_SETROWS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSuggestEdit.OnSugRows,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  .if eax != 0
    mov [xcx].dMaxRows, eax
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.Paint
; Purpose:    Paint the field and the X.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoSuggestEdit.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax                    ;NeoEdit changes the other one
  ACall xsi.Paint, xbx
  .if [xsi].dLength != 0 && !([xsi].dStyle & ES_READONLY) && !([xsi].dCtlState & NEOS_DISABLED)
    OCall xsi.Scale, NEO_POPUP_RING + 1
    sub Rct.right, eax
    OCall xsi.Scale, NSE_CLEAR
    mov ecx, Rct.right
    sub ecx, eax
    mov Rct.left, ecx
    mov eax, NTC_BORDER
    .if [xsi].dHotPart == NSE_PART_CLEAR
      mov eax, NTC_TEXT
    .endif
    OCall xsi.GetColor, eax
    mov edi, eax
    OCall xsi.DrawSymbol, addr Rct, NEO_SYM_CLOSE, edi
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     eax = 1 for the text, 2 for the X, NEO_PART_NONE.

Method NeoSuggestEdit.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  mov ebx, $32($ACall(xsi.PartAt, sdX, sdY))
  .if ebx != NEO_PART_NONE && [xsi].dLength != 0 && !([xsi].dStyle & ES_READONLY)
    invoke GetClientRect, [xsi].hWnd, addr Rct
    OCall xsi.Scale, NEO_POPUP_RING + NSE_CLEAR
    mov ecx, Rct.right
    sub ecx, eax
    .if SDWORD ptr ecx <= sdX
      mov ebx, NSE_PART_CLEAR
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.PartDrag
; Purpose:    The mouse moves with a pressed part.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     Nothing.

Method NeoSuggestEdit.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].dPressedPart != NSE_PART_CLEAR
    ACall xsi.PartDrag, sdX, sdY
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.PartPress
; Purpose:    A part was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X in client coordinates.
;             Arg3: Y in client coordinates.
; Return:     Nothing.

Method NeoSuggestEdit.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.CloseUp
  .if dPart != NSE_PART_CLEAR
    ACall xsi.PartPress, dPart, sdX, sdY
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.PartRelease
; Purpose:    A part was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on the part.
; Return:     Nothing.

Method NeoSuggestEdit.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if dPart == NSE_PART_CLEAR
    .if dInside != FALSE
      OCall xsi.PutText, NULL                           ;Last call, it can destroy the object
    .endif
  .else
    ACall xsi.PartRelease, dPart, dInside
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.PutText
; Purpose:    Replace the text as if the user had typed it, but without suggestions.
; Arguments:  Arg1: -> Text or NULL.
; Return:     Nothing.

Method NeoSuggestEdit.PutText, uses xbx xsi, pString:PSTRING
  local hOwn:HWND

  SetObject xsi
  m2m hOwn, [xsi].hWnd, xax
  xor ebx, ebx
  .if pString != NULL
    mov ebx, $32($invoke(StrLength, pString))
  .endif
  mov [xsi].dSilent, TRUE
  OCall xsi.SetSel, 0, -1
  OCall xsi.ReplaceSel, pString, ebx, FALSE
  invoke IsWindow, hOwn                                 ;The parent can destroy the object
  .if eax != FALSE
    m2z [xsi].dSilent
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.ReplaceSel
; Purpose:    Replace the selected text. All changes by the user come here.
; Arguments:  Arg1: -> New text or NULL.
;             Arg2: Number of characters.
;             Arg3: TRUE = typing.
; Return:     Nothing.

Method NeoSuggestEdit.ReplaceSel, uses xbx xsi, pNew:PSTRING, dCount:DWORD, dTyping:DWORD
  SetObject xsi
  mov xbx, [xsi].hWnd
  ACall xsi.ReplaceSel, pNew, dCount, dTyping
  invoke IsWindow, xbx                                  ;The parent can destroy the object
  .if eax != FALSE && [xsi].dSilent == FALSE && ([xsi].dCtlState & NEOS_FOCUSED)
    .if [xsi].dLength != 0
      OCall xsi.Suggest                                 ;Last call, it can destroy the object
    .else
      OCall xsi.CloseUp
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.Suggest
; Purpose:    Find the texts that match and show them. Without a typed text all are shown.
; Arguments:  None.
; Return:     Nothing.

Method NeoSuggestEdit.Suggest, uses xbx xdi xsi
  local Rct:RECT, dPass:DWORD, dIndex:DWORD, dFound:DWORD, dRing:DWORD, pItem:POINTER

  SetObject xsi
  mov xbx, [xsi].hWnd
  OCall xsi.SendCommand, NSEN_QUERY
  invoke IsWindow, xbx                                  ;The parent can destroy the object
  .if eax == FALSE
    ExitMethod
  .endif

  invoke StrDispose, [xsi].pTyped
  mov [xsi].pTyped, $invoke(StrNew, [xsi].pText)
  OCall [xsi].List::NeoSuggestList.ResetItems
  m2z dFound
  m2z dPass
  .while dPass < 2                                      ;Start of the text, then other places
    .ColForEach [xsi].Texts, dIndex
      mov pItem, xax
      xor ebx, ebx
      .if [xsi].dLength != 0
        OCall xsi.FindText, pItem, [xsi].pTyped
        mov ebx, eax
      .endif
      .if (dPass == 0 && ebx == 0) || (dPass == 1 && SDWORD ptr ebx > 0)
        .if dFound < NSE_LIMIT
          OCall [xsi].List::NeoSuggestList.InsertItem, -1, pItem, 0
          inc dFound
        .endif
      .endif
    .ColNext
    .break .if [xsi].dStyle & NSES_PREFIX
    inc dPass
  .endw

  ;Nothing to suggest, or only the text that is already there
  .if dFound == 1 && [xsi].dLength != 0
    OCall [xsi].List::NeoSuggestList.FindExact, NEO_NOITEM, [xsi].pTyped
    .if eax != NEO_NOITEM
      m2z dFound
    .endif
  .endif
  .if dFound == 0
    OCall xsi.CloseUp
    ExitMethod
  .endif

  mov xax, [xsi].pTheme
  .if xax != [xsi].Popup.pTheme
    OCall [xsi].Popup::NeoPopup.SetTheme, xax
    OCall [xsi].List::NeoSuggestList.SetTheme, [xsi].pTheme
  .endif
  invoke GetWindowRect, [xsi].hWnd, addr Rct
  mov dRing, $32($OCall(xsi.Scale, NEO_POPUP_RING))
  mov ebx, eax
  neg ebx
  GrowRect Rct, ebx
  mov ebx, dFound
  .if ebx > [xsi].dMaxRows
    mov ebx, [xsi].dMaxRows
  .endif
  OCall [xsi].List::NeoSuggestList.GetItemHeight
  mul ebx
  mov ebx, eax
  OCall xsi.Scale, NEO_POPUP_RING + 1
  sub eax, dRing
  shl eax, 1                                            ;Border of the list
  add ebx, eax
  mov edi, Rct.right
  sub edi, Rct.left
  OCall [xsi].Popup::NeoPopup.Open, addr Rct, edi, ebx  ;An open one changes its size
  OCall [xsi].List::NeoSuggestList.Invalidate
  OCall xsi.NotifyAccess
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoSuggestEdit.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoSuggestEditClass, $MethodAddr(NeoSuggestEdit.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSuggestEdit.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSuggestEdit.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoSuggestEditID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
