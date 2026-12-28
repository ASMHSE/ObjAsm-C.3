; ==================================================================================================
; Title:      NeoEdit.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoEdit objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoEditClass, "OAC_NeoEdit"
else
  externdef szNeoEditClass:CHR                              ;Defined in the object library
endif

DEF_NEOEDIT           textequ <DEF_NEOCONTROL>

ifndef EM_SETCUEBANNER
  EM_SETCUEBANNER     equ   1501h
endif
ifndef EM_GETCUEBANNER
  EM_GETCUEBANNER     equ   1502h
endif
ifndef EM_SHOWBALLOONTIP
  EM_SHOWBALLOONTIP   equ   1503h
endif
ifndef EM_HIDEBALLOONTIP
  EM_HIDEBALLOONTIP   equ   1504h
endif

NEO_EDIT_TIP struct                                     ;EDITBALLOONTIP of commctrl.h, always WIDE
  cbStruct      DWORD     ?
  pszTitle      PSTRINGW  ?
  pszText       PSTRINGW  ?
  ttiIcon       SDWORD    ?                             ;TTI_xxx
NEO_EDIT_TIP ends
PNEO_EDIT_TIP typedef ptr NEO_EDIT_TIP

;State (NeoEdit.dEditState)
NES_TYPING            equ   BIT00                       ;The next character belongs to the same undo step
NES_CANUNDO           equ   BIT01
NES_MODIFIED          equ   BIT02
NES_WORDS             equ   BIT03                       ;The mouse selects whole words
NES_CARET             equ   BIT04                       ;The caret exists

NEO_EDIT_RING         equ   3                           ;Space for the focus ring at 96 DPI
NEO_EDIT_PADDING      equ   8                           ;Space beside the text at 96 DPI
NEO_EDIT_EDGE         equ   2                           ;Part of it that EM_SETMARGINS doesn't change

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  NEO_CF_TEXT         equ   CF_UNICODETEXT
else
  NEO_CF_TEXT         equ   CF_TEXT
endif


; --------------------------------------------------------------------------------------------------
; Object:     NeoEdit
; Purpose:    Implement an input field with one line.
; Notes:      - It works like the edit control of Windows. Styles: ES_PASSWORD, ES_READONLY, ES_NUMBER.
;             - Messages: WM_SETTEXT, WM_GETTEXT, EM_GETSEL, EM_SETSEL, EM_REPLACESEL, EM_LIMITTEXT,
;               EM_GETLIMITTEXT, EM_SETREADONLY, EM_CANUNDO, EM_UNDO, EM_EMPTYUNDOBUFFER,
;               EM_GETMODIFY, EM_SETMODIFY, EM_SCROLLCARET, EM_SETCUEBANNER, WM_CUT, WM_COPY,
;               WM_PASTE, WM_CLEAR, WM_UNDO, EM_GETCUEBANNER, EM_GETMARGINS, EM_SETMARGINS,
;               EM_GETPASSWORDCHAR, EM_SETPASSWORDCHAR, EM_GETRECT, EM_SHOWBALLOONTIP,
;               EM_HIDEBALLOONTIP, EM_POSFROMCHAR, EM_CHARFROMPOS, EM_GETLINE, EM_GETLINECOUNT,
;               EM_LINEINDEX, EM_LINELENGTH, EM_LINEFROMCHAR, EM_GETFIRSTVISIBLELINE (here the first
;               visible character, like in Windows).
;             - EM_SETMARGINS is in pixels, like in Windows. The distance to the frame is a bit larger.
;             - EM_SHOWBALLOONTIP needs the object NeoTooltip in the program. The tip closes with the next
;               change of the text and if the field loses the focus.
;             - The parent gets WM_COMMAND with EN_SETFOCUS, EN_KILLFOCUS, EN_CHANGE and EN_MAXTEXT.
;             - The initial text is DEF_NEOEDIT.pTitle. EM_SETCUEBANNER sets a hint that is visible as
;               long as the field is empty.
;             - Put a NeoLabel before it, that is its name for screen readers.
;             - Undo has one step, a second undo restores the text again. The characters that are typed
;               one after the other are one step.
;             - All changes of the text by the user go through ReplaceSel.
;             - Not supported: more lines and writing from right to left.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoEdit", WS_TABSTOP, x, y, w, h

Object NeoEdit, NeoEditID, NeoControl
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Layout
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM
  RedefineMethod    OnSetFocus,     WPARAM, LPARAM
  RedefineMethod    OnSetText,      WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    SetAccessText,  PSTRINGW
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     Changed
  VirtualMethod     CopySel
  VirtualMethod     GetCharAt,      SDWORD
  VirtualMethod     GetCharPos,     DWORD
  VirtualMethod     GetNextPos,     DWORD, DWORD
  VirtualMethod     GetPrevPos,     DWORD, DWORD
  VirtualMethod     GetSel,         POINTER, POINTER
  VirtualMethod     GetShownText
  VirtualMethod     GetTextRect,    PRECT
  VirtualMethod     HideTip
  VirtualMethod     PaintText,      DWORD
  VirtualMethod     PasteText
  VirtualMethod     ReplaceSel,     PSTRING, DWORD, DWORD
  VirtualMethod     SetCapacity,    DWORD
  VirtualMethod     SetPassword,    DWORD
  VirtualMethod     SetSel,         DWORD, DWORD
  VirtualMethod     SetValue,       PSTRING
  VirtualMethod     ShowMenu,       SDWORD, SDWORD
  VirtualMethod     ShowTip,        PNEO_EDIT_TIP
  VirtualMethod     Undo
  VirtualMethod     UpdateCaret

  VirtualEvent      OnChar,         WM_CHAR
  VirtualEvent      OnCharFrom,     EM_CHARFROMPOS
  VirtualEvent      OnClear,        WM_CLEAR
  VirtualEvent      OnCopy,         WM_COPY
  VirtualEvent      OnCut,          WM_CUT
  VirtualEvent      OnEditCanUndo,  EM_CANUNDO
  VirtualEvent      OnEditClrUndo,  EM_EMPTYUNDOBUFFER
  VirtualEvent      OnEditGetCue,   EM_GETCUEBANNER
  VirtualEvent      OnEditGetLimit, EM_GETLIMITTEXT
  VirtualEvent      OnEditGetMargin,EM_GETMARGINS
  VirtualEvent      OnEditGetMod,   EM_GETMODIFY
  VirtualEvent      OnEditGetPwd,   EM_GETPASSWORDCHAR
  VirtualEvent      OnEditGetRect,  EM_GETRECT
  VirtualEvent      OnEditGetSel,   EM_GETSEL
  VirtualEvent      OnEditHideTip,  EM_HIDEBALLOONTIP
  VirtualEvent      OnEditReadOnly, EM_SETREADONLY
  VirtualEvent      OnEditReplace,  EM_REPLACESEL
  VirtualEvent      OnEditSetCue,   EM_SETCUEBANNER
  VirtualEvent      OnEditSetLimit, EM_LIMITTEXT
  VirtualEvent      OnEditSetMargin,EM_SETMARGINS
  VirtualEvent      OnEditSetMod,   EM_SETMODIFY
  VirtualEvent      OnEditSetPwd,   EM_SETPASSWORDCHAR
  VirtualEvent      OnEditSetSel,   EM_SETSEL
  VirtualEvent      OnEditShow,     EM_SCROLLCARET
  VirtualEvent      OnEditShowTip,  EM_SHOWBALLOONTIP
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnGetText,      WM_GETTEXT
  VirtualEvent      OnGetTextLen,   WM_GETTEXTLENGTH
  VirtualEvent      OnImeStart,     WM_IME_STARTCOMPOSITION
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnLineCount,    EM_GETLINECOUNT
  VirtualEvent      OnLineFirst,    EM_GETFIRSTVISIBLELINE
  VirtualEvent      OnLineFrom,     EM_LINEFROMCHAR
  VirtualEvent      OnLineGet,      EM_GETLINE
  VirtualEvent      OnLineIndex,    EM_LINEINDEX
  VirtualEvent      OnLineLength,   EM_LINELENGTH
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnPaste,        WM_PASTE
  VirtualEvent      OnPosFrom,      EM_POSFROMCHAR
  RedefineMethod    OnContextMenu,  WPARAM, LPARAM
  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnUndo,         WM_UNDO, EM_UNDO

  DefineVariable    pText,          PSTRING,    NULL
  DefineVariable    dLength,        DWORD,      0       ;Characters without the terminating zero
  DefineVariable    dCapacity,      DWORD,      0       ;Characters with the terminating zero
  DefineVariable    pUndoText,      PSTRING,    NULL
  DefineVariable    dUndoLength,    DWORD,      0
  DefineVariable    dUndoCapacity,  DWORD,      0
  DefineVariable    dUndoCaret,     DWORD,      0
  DefineVariable    dUndoAnchor,    DWORD,      0
  DefineVariable    pShown,         PSTRING,    NULL    ;Dots of a password
  DefineVariable    pCue,           PSTRING,    NULL    ;Hint
  DefineVariable    dLimit,         DWORD,      32766
  DefineVariable    dCaret,         DWORD,      0       ;Character positions of the selection. The
  DefineVariable    dAnchor,        DWORD,      0       ;  caret moves, the anchor stays
  DefineVariable    sdScroll,       SDWORD,     0       ;[pixel] Text that is hidden at the left side
  DefineVariable    dEditState,     DWORD,      0       ;NES_xxx
  DefineVariable    dLastClick,     DWORD,      0       ;Last click, to find 2 and 3 clicks
  DefineVariable    dClickCount,    DWORD,      0
  DefineVariable    sdClickX,       SDWORD,     0
  DefineVariable    dWordStart,     DWORD,      0       ;Word of the double click
  DefineVariable    dWordEnd,       DWORD,      0
  DefineVariable    dPassword,      DWORD,      0       ;EM_SETPASSWORDCHAR, 0 = default character
  DefineVariable    sdMarginL,      SDWORD,     -1      ;EM_SETMARGINS [pixel], -1 = default
  DefineVariable    sdMarginR,      SDWORD,     -1
  DefineVariable    hTip,           HWND,       0       ;EM_SHOWBALLOONTIP

  RedefineVariable  pClassName,     offset szNeoEditClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

;Commands of the context menu
NEC_UNDO              equ   1
NEC_CUT               equ   2
NEC_COPY              equ   3
NEC_PASTE             equ   4
NEC_DELETE            equ   5
NEC_SELECTALL         equ   6

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  NEO_PASSWORD_CHAR   equ   25CFh                       ;Black circle
else
  NEO_PASSWORD_CHAR   equ   '*'
endif

NeoImmGetContextProc      typedef proto :HWND
PNeoImmGetContextProc     typedef ptr NeoImmGetContextProc
NeoImmReleaseContextProc  typedef proto :HWND, :HANDLE
PNeoImmReleaseContextProc typedef ptr NeoImmReleaseContextProc
NeoImmSetWindowProc       typedef proto :HANDLE, :POINTER
PNeoImmSetWindowProc      typedef ptr NeoImmSetWindowProc

NEO_COMPOSITION struct                                  ;COMPOSITIONFORM of imm.h
  dwStyle       DWORD     ?
  ptCurrentPos  POINT     {}
  rcArea        RECT      {}
NEO_COMPOSITION ends

.const
;LoadLibraryA and GetProcAddress expect ANSI strings in any build.
szNeoImm32            db "imm32.dll", 0
szNeoImmGetContext    db "ImmGetContext", 0
szNeoImmRelContext    db "ImmReleaseContext", 0
szNeoImmSetWindow     db "ImmSetCompositionWindow", 0

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.Changed
; Purpose:    The text has changed: show the caret, notify screen readers and the parent.
; Arguments:  None.
; Return:     Nothing.

Method NeoEdit.Changed, uses xsi
  SetObject xsi
  OCall xsi.HideTip
  OCall xsi.UpdateCaret
  OCall xsi.NotifyAccess
  OCall xsi.SendCommand, EN_CHANGE                      ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.CopySel
; Purpose:    Copy the selected text to the clipboard. A password is not copied.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

Method NeoEdit.CopySel, uses xbx xdi xsi
  local dStart:DWORD, dEnd:DWORD, dResult:DWORD

  SetObject xsi
  m2z dResult
  OCall xsi.GetSel, addr dStart, addr dEnd
  mov ebx, dEnd
  sub ebx, dStart
  .if ebx != 0 && !([xsi].dStyle & ES_PASSWORD)
    invoke OpenClipboard, [xsi].hWnd
    .if eax != FALSE
      invoke EmptyClipboard
      lea eax, [sizeof(CHR)*ebx + sizeof(CHR)]
      invoke GlobalAlloc, GMEM_MOVEABLE or GMEM_ZEROINIT, eax
      .if xax != 0
        mov xdi, xax
        invoke GlobalLock, xdi
        .if xax != NULL
          mov edx, dStart
          mov xcx, [xsi].pText
          lea xdx, [xcx + sizeof(CHR)*xdx]
          shl ebx, sizeof(CHR) - 1
          invoke MemClone, xax, xdx, ebx
          invoke GlobalUnlock, xdi
          invoke SetClipboardData, NEO_CF_TEXT, xdi     ;Now it belongs to Windows
        .endif
        .if xax != 0
          mov dResult, TRUE
        .else
          invoke GlobalFree, xdi
        .endif
      .endif
      invoke CloseClipboard
    .endif
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Not used.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoEdit.DoAccess,, dAction:DWORD, sdValue:SDWORD
  mov eax, NAR_INVALID
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.Done
; Purpose:    Finalize the NeoEdit object.
; Arguments:  None.
; Return:     Nothing.

Method NeoEdit.Done, uses xsi
  SetObject xsi
  .if [xsi].pText != NULL && ([xsi].dStyle & ES_PASSWORD)
    mov eax, [xsi].dCapacity
    shl eax, sizeof(CHR) - 1
    invoke MemZero, [xsi].pText, eax
    .if [xsi].pUndoText != NULL
      mov eax, [xsi].dUndoCapacity
      shl eax, sizeof(CHR) - 1
      invoke MemZero, [xsi].pUndoText, eax
    .endif
  .endif
  MemFree [xsi].pText, MEM_SAFE_FREE
  MemFree [xsi].pUndoText, MEM_SAFE_FREE
  MemFree [xsi].pShown, MEM_SAFE_FREE
  invoke StrDispose, [xsi].pCue
  m2z [xsi].pText
  m2z [xsi].pUndoText
  m2z [xsi].pShown
  m2z [xsi].pCue
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoEdit.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_EditControlTypeId
  mov [xbx].dPatterns, NAP_VALUE
  .ifBitSet [xsi].dStyle, ES_READONLY
    BitSet [xbx].dFlags, NAF_READONLY
  .endif
  .ifBitSet [xsi].dStyle, ES_PASSWORD
    BitSet [xbx].dFlags, NAF_PASSWORD
  .endif
  .if [xbx].pName != NULL
    ;The label before the field is its name
    OCall xsi.GetLabelName, [xbx].pName
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetCharAt
; Purpose:    Return the character position next to a position in pixels.
; Arguments:  Arg1: X position in client coordinates.
; Return:     eax = Position, 0 = before the first character.

Method NeoEdit.GetCharAt, uses xbx xdi xsi, sdX:SDWORD
  local Rct:RECT, sdPos:SDWORD, dMiddle:DWORD

  SetObject xsi
  OCall xsi.GetTextRect, addr Rct
  mov eax, sdX
  sub eax, Rct.left
  add eax, [xsi].sdScroll
  mov sdPos, eax
  xor ebx, ebx                                          ;Find the last position <= sdPos
  mov edi, [xsi].dLength
  .while ebx < edi
    lea eax, [ebx + edi + 1]
    shr eax, 1
    mov dMiddle, eax
    OCall xsi.GetCharPos, eax
    mov ecx, eax
    mov eax, dMiddle
    .if SDWORD ptr ecx <= sdPos
      mov ebx, eax
    .else
      dec eax
      mov edi, eax
    .endif
  .endw
  ;The nearer side of the character
  OCall xsi.GetNextPos, ebx, FALSE
  .if eax != ebx
    mov edi, eax
    mov Rct.left, $32($OCall(xsi.GetCharPos, ebx))
    OCall xsi.GetCharPos, edi
    add eax, Rct.left
    shr eax, 1                                          ;Middle
    .if SDWORD ptr eax <= sdPos
      mov ebx, edi
    .endif
  .endif
  ;Not between the 2 halves of a character
  .if ebx != 0
    OCall xsi.GetPrevPos, ebx, FALSE
    OCall xsi.GetNextPos, eax, FALSE
    mov ebx, eax
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetCharPos
; Purpose:    Return the distance of a character from the start of the text.
; Arguments:  Arg1: Character position.
; Return:     eax = Pixels.

Method NeoEdit.GetCharPos, uses xbx xsi, dIndex:DWORD
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT

  SetObject xsi
  m2z TextSize.x
  .if dIndex != 0
    mov xbx, $OCall(xsi.GetShownText)
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    OCall xsi.OnGetFont, 0, 0
    mov hPrevFont, $invoke(SelectObject, hDC, xax)
    invoke GetTextExtentPoint32, hDC, xbx, dIndex, addr TextSize
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, [xsi].hWnd, hDC
  .endif
  mov eax, TextSize.x
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetIdealSize
; Purpose:    Return a size with room for about 25 characters.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoEdit.GetIdealSize, uses xbx xsi, pSize:PPOINT
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov xbx, pSize
  mov [xbx].POINT.x, $32($OCall(xsi.Scale, 200))
  mov eax, NEO_TARGET_MOUSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NEO_TARGET_TOUCH
  .endif
  mov [xbx].POINT.y, $32($OCall(xsi.Scale, eax))
  OCall xsi.Scale, 2*(NEO_EDIT_RING + 1) + 4
  add eax, TM.tmHeight
  .if SDWORD ptr eax > [xbx].POINT.y
    mov [xbx].POINT.y, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetNextPos
; Purpose:    Return the position after the next character or word.
; Arguments:  Arg1: Character position.
;             Arg2: TRUE = next word.
; Return:     eax = Character position.

Method NeoEdit.GetNextPos, uses xbx xdi xsi, dIndex:DWORD, dUnit:DWORD
  SetObject xsi
  mov ebx, dIndex
  mov xdi, [xsi].pText
  .if ebx < [xsi].dLength
    .if dUnit == FALSE || ([xsi].dStyle & ES_PASSWORD)
      .if dUnit != FALSE
        mov ebx, [xsi].dLength                          ;Don't show where the words are
      .else
        inc ebx
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          movzx eax, CHRW ptr [xdi + sizeof(CHRW)*xbx]
          .if eax >= 0DC00h && eax < 0E000h             ;2nd half of a character
            inc ebx
          .endif
        endif
      .endif
    .else
      .while CHR ptr [xdi + sizeof(CHR)*xbx] > ' '
        inc ebx
      .endw
      .while CHR ptr [xdi + sizeof(CHR)*xbx] == ' '
        inc ebx
      .endw
    .endif
  .endif
  mov eax, ebx
  .if eax > [xsi].dLength
    mov eax, [xsi].dLength
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetPrevPos
; Purpose:    Return the position before the previous character or word.
; Arguments:  Arg1: Character position.
;             Arg2: TRUE = previous word.
; Return:     eax = Character position.

Method NeoEdit.GetPrevPos, uses xbx xdi xsi, dIndex:DWORD, dUnit:DWORD
  SetObject xsi
  mov ebx, dIndex
  mov xdi, [xsi].pText
  .if ebx != 0
    .if dUnit == FALSE
      dec ebx
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        movzx eax, CHRW ptr [xdi + sizeof(CHRW)*xbx]
        .if eax >= 0DC00h && eax < 0E000h && ebx != 0   ;2nd half of a character
          dec ebx
        .endif
      endif
    .elseif [xsi].dStyle & ES_PASSWORD
      xor ebx, ebx                                      ;Don't show where the words are
    .else
      .while ebx != 0 && CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)] == ' '
        dec ebx
      .endw
      .while ebx != 0 && CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)] > ' '
        dec ebx
      .endw
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetSel
; Purpose:    Return the selection in ascending order.
; Arguments:  Arg1: -> DWORD, start.
;             Arg2: -> DWORD, end.
; Return:     Nothing.

Method NeoEdit.GetSel, uses xbx, pStart:POINTER, pEnd:POINTER
  SetObject xcx
  mov eax, [xcx].dAnchor
  mov edx, [xcx].dCaret
  .if eax > edx
    xchg eax, edx
  .endif
  mov xbx, pStart
  mov DWORD ptr [xbx], eax
  mov xbx, pEnd
  mov DWORD ptr [xbx], edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetShownText
; Purpose:    Return the text as it is painted: a password is shown as dots.
; Arguments:  None.
; Return:     xax -> Text, dLength characters.

Method NeoEdit.GetShownText, uses xdi xsi
  SetObject xsi
  .ifBitSet [xsi].dStyle, ES_PASSWORD
    .if [xsi].pShown == NULL
      mov eax, [xsi].dCapacity
      shl eax, sizeof(CHR) - 1
      MemAlloc eax
      mov [xsi].pShown, xax
      .if xax != NULL
        mov xdi, xax
        mov ecx, [xsi].dCapacity
        mov eax, [xsi].dPassword
        .if eax == 0
          mov eax, NEO_PASSWORD_CHAR
        .endif
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          rep stosw
        else
          rep stosb
        endif
      .endif
    .endif
    mov xax, [xsi].pShown
  .else
    mov xax, [xsi].pText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.GetTextRect
; Purpose:    Return the area of the text.
; Arguments:  Arg1: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoEdit.GetTextRect, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  OCall xsi.Scale, NEO_EDIT_RING + 1
  add [xbx].RECT.top, eax
  sub [xbx].RECT.bottom, eax
  OCall xsi.OnEditGetMargin, 0, 0
  movzx ecx, ax
  add [xbx].RECT.left, ecx
  shr eax, 16
  sub [xbx].RECT.right, eax
  OCall xsi.Scale, NEO_EDIT_RING + NEO_EDIT_EDGE
  add [xbx].RECT.left, eax
  sub [xbx].RECT.right, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.HideTip
; Purpose:    Close the tip of EM_SHOWBALLOONTIP.
; Arguments:  None.
; Return:     Nothing.


Method NeoEdit.HideTip, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].hTip
  .if xbx != 0
    m2z [xsi].hTip
    invoke DestroyWindow, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.Layout
; Purpose:    Adapt the caret to size, DPI and font.
; Arguments:  None.
; Return:     Nothing.

Method NeoEdit.Layout, uses xsi
  SetObject xsi
  .if [xsi].pText != NULL
    m2z [xsi].sdScroll
    OCall xsi.UpdateCaret
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnChar
; Purpose:    Event procedure for WM_CHAR message.
; Arguments:  Arg1: First message parameter, character.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnChar, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local cChar[4]:CHR, dStart:DWORD, dEnd:DWORD

  SetObject xsi
  movzx ebx, wParam.DOUBLEWORD.LoWrd
  .if ebx == 1                                          ;Ctrl + A
    OCall xsi.SetSel, 0, -1
  .elseif ebx == 3                                      ;Ctrl + C
    OCall xsi.CopySel
  .elseif ebx == 22                                     ;Ctrl + V
    OCall xsi.PasteText
  .elseif ebx == 24                                     ;Ctrl + X
    OCall xsi.OnCut, 0, 0
  .elseif ebx == 26                                     ;Ctrl + Z
    OCall xsi.Undo
  .elseif [xsi].dStyle & ES_READONLY
    invoke MessageBeep, MB_OK
  .elseif ebx == VK_BACK || ebx == 127                  ;127 = Ctrl + Backspace
    OCall xsi.GetSel, addr dStart, addr dEnd
    mov eax, dStart
    .if eax == dEnd
      xor ecx, ecx
      .if ebx == 127
        inc ecx
      .endif
      mov dEnd, ecx
      OCall xsi.GetPrevPos, eax, dEnd
      mov [xsi].dAnchor, eax
    .endif
    OCall xsi.ReplaceSel, NULL, 0, FALSE
  .elseif ebx >= ' '
    .ifBitSet [xsi].dStyle, ES_NUMBER
      .if ebx < '0' || ebx > '9'
        invoke MessageBeep, MB_OK
        xor eax, eax
        ExitMethod
      .endif
    .endif
    mov DWORD ptr cChar, ebx                            ;Character and terminating zero
    OCall xsi.ReplaceSel, addr cChar, 1, TRUE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnCharFrom
; Purpose:    Event procedure for EM_CHARFROMPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Character position.


Method NeoEdit.OnCharFrom, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movsx eax, lParam.DOUBLEWORD.LoWrd
  OCall xsi.GetCharAt, eax
  movzx eax, ax                                         ;Line 0 in the high word
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnClear
; Purpose:    Event procedure for WM_CLEAR message. Delete the selected text.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnClear,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .ifBitClr [xcx].dStyle, ES_READONLY
    OCall xcx.ReplaceSel, NULL, 0, FALSE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, position on the screen or -1.
; Return:     eax = Zero.

Method NeoEdit.OnContextMenu, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, Rct:RECT

  SetObject xsi
  .if DWORD ptr lParam == -1                            ;Keyboard
    OCall xsi.GetTextRect, addr Rct
    mov eax, Rct.left
    mov Pnt.x, eax
    mov eax, Rct.bottom
    mov Pnt.y, eax
    invoke ClientToScreen, [xsi].hWnd, addr Pnt
  .else
    PntS2Pnt Pnt, lParam
  .endif
  OCall xsi.ShowMenu, Pnt.x, Pnt.y
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnCopy
; Purpose:    Event procedure for WM_COPY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoEdit.OnCopy,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CopySel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> CREATESTRUCT.
; Return:     eax = Zero.

Method NeoEdit.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetCapacity, 64
  ACall xsi.OnCreate, wParam, lParam
  mov xax, lParam
  mov xax, [xax].CREATESTRUCT.lpszName
  .if xax != NULL
    OCall xsi.SetValue, xax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnCut
; Purpose:    Event procedure for WM_CUT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnCut, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitClr [xsi].dStyle, ES_READONLY
    OCall xsi.CopySel
    .if eax != FALSE
      OCall xsi.ReplaceSel, NULL, 0, FALSE
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoEdit.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.HideTip
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditCanUndo
; Purpose:    Event procedure for EM_CANUNDO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if Undo is possible.

Method NeoEdit.OnEditCanUndo,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .ifBitSet [xcx].dEditState, NES_CANUNDO
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditClrUndo
; Purpose:    Event procedure for EM_EMPTYUNDOBUFFER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnEditClrUndo,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  BitClr [xcx].dEditState, NES_CANUNDO or NES_TYPING
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditGetCue
; Purpose:    Event procedure for EM_GETCUEBANNER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if there is a hint. It is always WIDE.


Method NeoEdit.OnEditGetCue, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr lParam
  xor eax, eax
  .if wParam != 0 && SDWORD ptr ebx > 0
    mov xcx, wParam
    mov CHRW ptr [xcx], 0
    .if [xsi].pCue != NULL
      dec ebx
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        invoke StrCCopyW, PSTRINGW ptr wParam, [xsi].pCue, ebx
      else
        invoke MultiByteToWideChar, CP_ACP, 0, [xsi].pCue, -1, PSTRINGW ptr wParam, DWORD ptr lParam
        mov xcx, wParam
        mov CHRW ptr [xcx + sizeof(CHRW)*xbx], 0
      endif
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditGetLimit
; Purpose:    Event procedure for EM_GETLIMITTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Largest number of characters.

Method NeoEdit.OnEditGetLimit,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dLimit
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditGetMargin
; Purpose:    Event procedure for EM_GETMARGINS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Left margin, high word = right margin.


Method NeoEdit.OnEditGetMargin, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Scale, NEO_EDIT_PADDING - NEO_EDIT_EDGE
  mov ebx, eax
  .if [xsi].sdMarginL != -1
    mov eax, [xsi].sdMarginL
  .endif
  .if [xsi].sdMarginR != -1
    mov ebx, [xsi].sdMarginR
  .endif
  shl ebx, 16
  movzx eax, ax
  or eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditGetMod
; Purpose:    Event procedure for EM_GETMODIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the text was changed.

Method NeoEdit.OnEditGetMod,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .ifBitSet [xcx].dEditState, NES_MODIFIED
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditGetPwd
; Purpose:    Event procedure for EM_GETPASSWORDCHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Character, 0 if the text is visible.


Method NeoEdit.OnEditGetPwd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .ifBitSet [xcx].dStyle, ES_PASSWORD
    mov eax, [xcx].dPassword
    .if eax == 0
      mov eax, NEO_PASSWORD_CHAR
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditGetRect
; Purpose:    Event procedure for EM_GETRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.


Method NeoEdit.OnEditGetRect, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if lParam != 0
    OCall xsi.GetTextRect, PRECT ptr lParam
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditGetSel
; Purpose:    Event procedure for EM_GETSEL message.
; Arguments:  Arg1: First message parameter, -> DWORD for the start or NULL.
;             Arg2: Second message parameter, -> DWORD for the end or NULL.
; Return:     eax = Start (LOWORD) and end (HIWORD).

Method NeoEdit.OnEditGetSel,, wParam:WPARAM, lParam:LPARAM
  local dStart:DWORD, dEnd:DWORD

  SetObject xcx
  OCall xcx.GetSel, addr dStart, addr dEnd
  mov xcx, wParam
  .if xcx != NULL
    m2m DWORD ptr [xcx], dStart, eax
  .endif
  mov xcx, lParam
  .if xcx != NULL
    m2m DWORD ptr [xcx], dEnd, eax
  .endif
  mov eax, dEnd
  shl eax, 16
  mov ecx, dStart
  and ecx, 0FFFFh
  or eax, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditHideTip
; Purpose:    Event procedure for EM_HIDEBALLOONTIP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.


Method NeoEdit.OnEditHideTip, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.HideTip
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditReadOnly
; Purpose:    Event procedure for EM_SETREADONLY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoEdit.OnEditReadOnly, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != FALSE
    BitSet [xsi].dStyle, ES_READONLY
  .else
    BitClr [xsi].dStyle, ES_READONLY
  .endif
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditReplace
; Purpose:    Event procedure for EM_REPLACESEL message.
; Arguments:  Arg1: First message parameter, TRUE = can be undone.
;             Arg2: Second message parameter, -> text.
; Return:     eax = Zero.

Method NeoEdit.OnEditReplace, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if lParam != 0
    invoke StrLength, PSTRING ptr lParam
    mov ebx, eax
    OCall xsi.ReplaceSel, PSTRING ptr lParam, ebx, FALSE
    .if wParam == FALSE                                 ;No undo
      BitClr [xsi].dEditState, NES_CANUNDO
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditSetCue
; Purpose:    Event procedure for EM_SETCUEBANNER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> WIDE string.
; Return:     eax = TRUE.

Method NeoEdit.OnEditSetCue, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke StrDispose, [xsi].pCue
  m2z [xsi].pCue
  .if lParam != 0
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov [xsi].pCue, $invoke(StrNew, PSTRING ptr lParam)
    else
      invoke StrW2NewStrA, PSTRINGW ptr lParam
      mov [xsi].pCue, xax
    endif
  .endif
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditSetLimit
; Purpose:    Event procedure for EM_LIMITTEXT message.
; Arguments:  Arg1: First message parameter, number of characters, 0 = no limit.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnEditSetLimit,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  .if eax == 0 || eax > 7FFFFFFEh
    mov eax, 7FFFFFFEh
  .endif
  mov [xcx].dLimit, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditSetMargin
; Purpose:    Event procedure for EM_SETMARGINS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoEdit.OnEditSetMargin, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ecx, DWORD ptr wParam
  .if cx == EC_USEFONTINFO
    mov [xsi].sdMarginL, -1
    mov [xsi].sdMarginR, -1
  .else
    .if ecx & EC_LEFTMARGIN
      movzx eax, lParam.DOUBLEWORD.LoWrd
      .if eax == EC_USEFONTINFO
        mov eax, -1
      .endif
      mov [xsi].sdMarginL, eax
    .endif
    .if ecx & EC_RIGHTMARGIN
      movzx eax, lParam.DOUBLEWORD.HiWrd
      .if eax == EC_USEFONTINFO
        mov eax, -1
      .endif
      mov [xsi].sdMarginR, eax
    .endif
  .endif
  OCall xsi.Layout
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditSetMod
; Purpose:    Event procedure for EM_SETMODIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnEditSetMod,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .if wParam != FALSE
    BitSet [xcx].dEditState, NES_MODIFIED
  .else
    BitClr [xcx].dEditState, NES_MODIFIED
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditSetPwd
; Purpose:    Event procedure for EM_SETPASSWORDCHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.


Method NeoEdit.OnEditSetPwd, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetPassword, DWORD ptr wParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditSetSel
; Purpose:    Event procedure for EM_SETSEL message.
; Arguments:  Arg1: First message parameter, start. -1 = remove the selection.
;             Arg2: Second message parameter, end. -1 = end of the text.
; Return:     eax = Zero.

Method NeoEdit.OnEditSetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .if DWORD ptr wParam == -1                            ;Remove the selection
    mov eax, [xcx].dCaret
    OCall xcx.SetSel, eax, eax
  .else
    OCall xcx.SetSel, DWORD ptr wParam, DWORD ptr lParam
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditShow
; Purpose:    Event procedure for EM_SCROLLCARET message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnEditShow,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.UpdateCaret
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnEditShowTip
; Purpose:    Event procedure for EM_SHOWBALLOONTIP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoEdit.OnEditShowTip, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if lParam != 0
    OCall xsi.ShowTip, PNEO_EDIT_TIP ptr lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoEdit.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS or DLGC_WANTCHARS or DLGC_HASSETSEL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnGetText
; Purpose:    Event procedure for WM_GETTEXT message.
; Arguments:  Arg1: First message parameter, size of the buffer in characters.
;             Arg2: Second message parameter, -> buffer.
; Return:     eax = Number of characters.

Method NeoEdit.OnGetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor ebx, ebx
  .if DWORD ptr wParam != 0 && [xsi].pText != NULL
    mov ebx, DWORD ptr wParam
    dec ebx
    .if ebx > [xsi].dLength
      mov ebx, [xsi].dLength
    .endif
    invoke StrCCopy, PSTRING ptr lParam, [xsi].pText, ebx
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnGetTextLen
; Purpose:    Event procedure for WM_GETTEXTLENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoEdit.OnGetTextLen,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dLength
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnImeStart
; Purpose:    Event procedure for WM_IME_STARTCOMPOSITION message. Asian keyboards open their input window
;             at the caret.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of DefWindowProc.

Method NeoEdit.OnImeStart, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local pGetContext:PNeoImmGetContextProc, pReleaseContext:PNeoImmReleaseContextProc
  local pSetWindow:PNeoImmSetWindowProc, Form:NEO_COMPOSITION, hModule:HANDLE

  SetObject xsi
  invoke LoadLibraryA, offset szNeoImm32
  .if xax != 0
    mov hModule, xax
    mov pGetContext, $invoke(GetProcAddress, hModule, offset szNeoImmGetContext)
    mov pReleaseContext, $invoke(GetProcAddress, hModule, offset szNeoImmRelContext)
    mov pSetWindow, $invoke(GetProcAddress, hModule, offset szNeoImmSetWindow)
    .if pGetContext != NULL && pReleaseContext != NULL && pSetWindow != NULL
      invoke pGetContext, [xsi].hWnd
      .if xax != 0
        mov xbx, xax
        invoke MemZero, addr Form, sizeof(NEO_COMPOSITION)
        mov Form.dwStyle, 2                             ;CFS_POINT
        invoke GetCaretPos, addr Form.ptCurrentPos
        invoke pSetWindow, xbx, addr Form
        invoke pReleaseContext, [xsi].hWnd, xbx
      .endif
    .endif
    invoke FreeLibrary, hModule
  .endif
  OCall xsi.DefProc, WM_IME_STARTCOMPOSITION, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dShift:DWORD, dCtrl:DWORD, dStart:DWORD, dEnd:DWORD

  SetObject xsi
  invoke GetKeyState, VK_SHIFT
  and eax, 8000h
  mov dShift, eax
  invoke GetKeyState, VK_CONTROL
  and eax, 8000h
  mov dCtrl, eax
  OCall xsi.GetSel, addr dStart, addr dEnd
  mov ebx, [xsi].dCaret
  mov edi, DWORD ptr wParam
  .if edi == VK_UP || edi == VK_DOWN
    invoke GetProp, [xsi].hWnd, $OfsCStr("OAP_NeoUpDown")
    .if xax != 0
      invoke SendMessage, xax, WM_KEYDOWN, xdi, 0       ;Last call, it can destroy the object
      xor eax, eax
      ExitMethod
    .endif
  .endif

  .if edi == VK_DELETE
    .if [xsi].dStyle & ES_READONLY
      ;Nothing to do
    .elseif dShift != 0 && dCtrl == 0
      OCall xsi.OnCut, 0, 0
    .else
      mov eax, dStart
      .if eax == dEnd
        OCall xsi.GetNextPos, eax, dCtrl
        mov [xsi].dAnchor, eax
      .endif
      OCall xsi.ReplaceSel, NULL, 0, FALSE
    .endif
    xor eax, eax
    ExitMethod
  .elseif edi == VK_INSERT
    .if dCtrl != 0
      OCall xsi.CopySel
    .elseif dShift != 0
      OCall xsi.PasteText
    .endif
    xor eax, eax
    ExitMethod
  .elseif edi == VK_HOME || edi == VK_UP
    xor ebx, ebx
  .elseif edi == VK_END || edi == VK_DOWN
    mov ebx, [xsi].dLength
  .elseif edi == VK_LEFT
    mov eax, dStart
    .if dShift == 0 && dCtrl == 0 && eax != dEnd
      mov ebx, eax                                      ;Start of the selection
    .else
      mov ebx, $32($OCall(xsi.GetPrevPos, ebx, dCtrl))
    .endif
  .elseif edi == VK_RIGHT
    mov eax, dStart
    .if dShift == 0 && dCtrl == 0 && eax != dEnd
      mov ebx, dEnd                                     ;End of the selection
    .else
      mov ebx, $32($OCall(xsi.GetNextPos, ebx, dCtrl))
    .endif
  .else
    xor eax, eax
    ExitMethod
  .endif

  mov eax, ebx
  .if dShift != 0
    mov eax, [xsi].dAnchor
  .endif
  OCall xsi.SetSel, eax, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.HideTip
  ACall xsi.OnKillFocus, wParam, lParam
  BitClr [xsi].dEditState, NES_CARET or NES_TYPING
  invoke DestroyCaret
  OCall xsi.SendCommand, EN_KILLFOCUS                   ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnLineCount
; Purpose:    Event procedure for EM_GETLINECOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = 1.


Method NeoEdit.OnLineCount,, wParam:WPARAM, lParam:LPARAM
  mov eax, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnLineFirst
; Purpose:    Event procedure for EM_GETFIRSTVISIBLELINE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = First visible character.


Method NeoEdit.OnLineFirst, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetTextRect, addr Rct
  OCall xsi.GetCharAt, Rct.left
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnLineFrom
; Purpose:    Event procedure for EM_LINEFROMCHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoEdit.OnLineFrom,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnLineGet
; Purpose:    Event procedure for EM_GETLINE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of copied characters, without a terminating zero.


Method NeoEdit.OnLineGet, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xdx, lParam
  movzx ebx, WORD ptr [xdx]                             ;Size of the buffer
  .if ebx > [xsi].dLength
    mov ebx, [xsi].dLength
  .endif
  .if ebx != 0
    lea eax, [sizeof(CHR)*ebx]
    invoke MemClone, lParam, [xsi].pText, eax
    mov eax, [xsi].dLength
    .if ebx > eax
      mov ebx, eax
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnLineIndex
; Purpose:    Event procedure for EM_LINEINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoEdit.OnLineIndex,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnLineLength
; Purpose:    Event procedure for EM_LINELENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Length of the text.


Method NeoEdit.OnLineLength,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dLength
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message. It is for the NeoUpDown of the field.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnMouseWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetProp, [xsi].hWnd, $OfsCStr("OAP_NeoUpDown")
  .if xax != 0
    mov ebx, VK_DOWN
    .if SWORD ptr wParam.DOUBLEWORD.HiWrd > 0
      mov ebx, VK_UP
    .endif
    invoke SendMessage, xax, WM_KEYDOWN, xbx, 0         ;Last call, it can destroy the object
    xor eax, eax
  .else
    OCall xsi.DefProc, WM_MOUSEWHEEL, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnPaste
; Purpose:    Event procedure for WM_PASTE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnPaste,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.PasteText
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnPosFrom
; Purpose:    Event procedure for EM_POSFROMCHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Position in client coordinates, -1 if the index is wrong.


Method NeoEdit.OnPosFrom, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT, hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  mov eax, -1
  mov ecx, DWORD ptr wParam
  .if ecx < [xsi].dLength
    OCall xsi.GetTextRect, addr Rct
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    OCall xsi.OnGetFont, 0, 0
    mov hPrevFont, $invoke(SelectObject, hDC, xax)
    invoke GetTextMetrics, hDC, addr TM
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, [xsi].hWnd, hDC
    OCall xsi.GetCharPos, DWORD ptr wParam
    sub eax, [xsi].sdScroll
    add eax, Rct.left
    movzx ebx, ax
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, TM.tmHeight
    sar eax, 1
    shl eax, 16
    or eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.

Method NeoEdit.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr lParam
  and eax, 0FFFFh
  .if eax == HTCLIENT && !([xsi].dCtlState & NEOS_DISABLED)
    invoke LoadCursor, 0, IDC_IBEAM
    invoke SetCursor, xax
    mov eax, TRUE
  .else
    OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoEdit.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  OCall xsi.UpdateCaret                                 ;Creates the caret
  OCall xsi.SendCommand, EN_SETFOCUS                    ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> text.
; Return:     eax = TRUE.

Method NeoEdit.OnSetText,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetValue, PSTRING ptr lParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.OnUndo
; Purpose:    Event procedure for WM_UNDO and EM_UNDO messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoEdit.OnUndo,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Undo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.Paint
; Purpose:    Paint frame, text and selection.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoEdit.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, dClrText:DWORD

  SetObject xsi
  mov xbx, pRect
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))

  ;Frame
  OCall xsi.PaintFocus, xbx
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, -NEO_EDIT_RING))
  GrowRect Rct, ebx
  mov eax, NTC_BORDER
  mov dClrText, NTC_TEXT
  mov edi, NTC_FACE
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_BORDER_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
    mov edi, NTC_FACE_DISABLED
  .elseif [xsi].dHotPart != NEO_PART_NONE
    mov eax, NTC_BORDER_HOT
  .endif
  .ifBitSet [xsi].dStyle, ES_READONLY
    mov edi, NTC_FACE_DISABLED
  .endif
  OCall xsi.GetFrameColor, eax
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, edi
  mov ebx, dRadius
  sub ebx, dPixel
  OCall xsi.FillBox, addr Rct, ebx, eax
  OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN

  .if [xsi].pText != NULL
    OCall xsi.PaintText, dClrText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.PaintText
; Purpose:    Paint the text and its selection.
; Arguments:  Arg1: NTC_xxx of the text.
; Return:     Nothing.

Method NeoEdit.PaintText, uses xbx xdi xsi, dClrText:DWORD
  local Rct:RECT, Area:RECT, hPrevFont:HFONT, TM:TEXTMETRIC, dStart:DWORD, dEnd:DWORD
  local sdX:SDWORD, sdY:SDWORD, pShownText:PSTRING

  SetObject xsi
  OCall xsi.GetTextRect, addr Area
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke GetTextMetrics, [xsi].Canvas.hDC, addr TM
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  mov eax, Area.top
  add eax, Area.bottom
  sub eax, TM.tmHeight
  sar eax, 1
  mov sdY, eax
  mov eax, Area.left
  sub eax, [xsi].sdScroll
  mov sdX, eax
  invoke SaveDC, [xsi].Canvas.hDC
  OCall xsi.Scale, 1                                    ;The caret after the last character
  mov ecx, eax
  add ecx, Area.right
  mov Rct.right, ecx
  invoke IntersectClipRect, [xsi].Canvas.hDC, Area.left, Area.top, Rct.right, Area.bottom

  .if [xsi].dLength == 0
    .if [xsi].pCue != NULL
      OCall xsi.GetColor, NTC_TEXT_DISABLED
      invoke SetTextColor, [xsi].Canvas.hDC, eax
      mov ebx, $32($invoke(StrLength, [xsi].pCue))
      invoke TextOut, [xsi].Canvas.hDC, sdX, sdY, [xsi].pCue, ebx
    .endif
  .else
    mov pShownText, $OCall(xsi.GetShownText)
    OCall xsi.GetColor, dClrText
    invoke SetTextColor, [xsi].Canvas.hDC, eax
    invoke TextOut, [xsi].Canvas.hDC, sdX, sdY, pShownText, [xsi].dLength

    ;Selection: the same text again in other colors, only visible inside of the selection
    OCall xsi.GetSel, addr dStart, addr dEnd
    mov eax, dStart
    .if eax != dEnd && ([xsi].dCtlState & NEOS_FOCUSED)
      OCall xsi.GetCharPos, dStart
      add eax, sdX
      sMax eax, Area.left, eax
      mov Rct.left, eax
      OCall xsi.GetCharPos, dEnd
      add eax, sdX
      sMin eax, Area.right, eax
      mov Rct.right, eax
      m2m Rct.top, sdY, eax
      add eax, TM.tmHeight
      mov Rct.bottom, eax
      mov eax, Rct.right
      .if SDWORD ptr eax > Rct.left
        invoke GdiFlush
        OCall xsi.GetColor, NTC_ACCENT
        OCall xsi.FillBox, addr Rct, 0, eax
        invoke IntersectClipRect, [xsi].Canvas.hDC, Rct.left, Rct.top, Rct.right, Rct.bottom
        OCall xsi.GetColor, NTC_ACCENT_TEXT
        invoke SetTextColor, [xsi].Canvas.hDC, eax
        invoke TextOut, [xsi].Canvas.hDC, sdX, sdY, pShownText, [xsi].dLength
      .endif
    .endif
  .endif
  invoke RestoreDC, [xsi].Canvas.hDC, -1
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.PartDrag
; Purpose:    The mouse moves the end of the selection.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoEdit.PartDrag, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].dClickCount < 3
    mov ebx, $32($OCall(xsi.GetCharAt, sdX))
    .ifBitSet [xsi].dEditState, NES_WORDS
      .if ebx < [xsi].dWordStart
        OCall xsi.GetNextPos, ebx, FALSE
        OCall xsi.GetPrevPos, eax, TRUE
        OCall xsi.SetSel, [xsi].dWordEnd, eax
      .else
        .if ebx <= [xsi].dWordEnd
          mov ebx, [xsi].dWordEnd
        .else
          mov ebx, $32($OCall(xsi.GetNextPos, ebx, TRUE))
        .endif
        OCall xsi.SetSel, [xsi].dWordStart, ebx
      .endif
    .else
      OCall xsi.SetSel, [xsi].dAnchor, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.PartPress
; Purpose:    Set the caret. 2 clicks select a word, 3 clicks everything.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoEdit.PartPress, uses xbx xdi xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  BitClr [xsi].dEditState, NES_WORDS

  ;Count the clicks
  mov ebx, $32($invoke(GetMessageTime))
  mov edi, ebx
  sub edi, [xsi].dLastClick
  mov [xsi].dLastClick, ebx
  mov ebx, sdX
  sub ebx, [xsi].sdClickX
  m2m [xsi].sdClickX, sdX, eax
  invoke GetDoubleClickTime
  .if edi > eax || SDWORD ptr ebx > 4 || SDWORD ptr ebx < -4
    m2z [xsi].dClickCount
  .endif
  inc [xsi].dClickCount

  mov ebx, $32($OCall(xsi.GetCharAt, sdX))
  .if [xsi].dClickCount == 1
    invoke GetKeyState, VK_SHIFT
    mov ecx, ebx
    .if eax & 8000h
      mov ecx, [xsi].dAnchor
    .endif
    mov eax, ecx
    OCall xsi.SetSel, eax, ebx
  .elseif [xsi].dClickCount == 2
    OCall xsi.GetNextPos, ebx, FALSE
    mov edi, $32($OCall(xsi.GetPrevPos, eax, TRUE))
    mov [xsi].dWordStart, edi
    mov ebx, $32($OCall(xsi.GetNextPos, edi, TRUE))
    mov [xsi].dWordEnd, ebx
    BitSet [xsi].dEditState, NES_WORDS
    OCall xsi.SetSel, edi, ebx
  .else
    OCall xsi.SetSel, 0, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.PasteText
; Purpose:    Insert the first line of the text in the clipboard.
; Arguments:  None.
; Return:     Nothing.

Method NeoEdit.PasteText, uses xbx xdi xsi
  local hData:HANDLE, pCopy:PSTRING, dCount:DWORD

  SetObject xsi
  .ifBitClr [xsi].dStyle, ES_READONLY
    mov pCopy, NULL
    m2z dCount
    invoke OpenClipboard, [xsi].hWnd
    .if eax != FALSE
      mov hData, $invoke(GetClipboardData, NEO_CF_TEXT)
      .if xax != 0
        mov xdi, $invoke(GlobalLock, hData)
        .if xax != NULL
          ;Up to the end of the line
          xor ebx, ebx
          .while CHR ptr [xdi + sizeof(CHR)*xbx] >= ' ' || CHR ptr [xdi + sizeof(CHR)*xbx] == 9
            inc ebx
          .endw
          lea eax, [sizeof(CHR)*ebx + sizeof(CHR)]
          MemAlloc eax, MEM_INIT_ZERO
          mov pCopy, xax
          .if xax != NULL
            mov xcx, xax
            xor edx, edx
            .while edx < ebx
              if TARGET_STR_TYPE eq STR_TYPE_WIDE
                movzx eax, CHRW ptr [xdi + sizeof(CHRW)*xdx]
              else
                movzx eax, CHRA ptr [xdi + xdx]
              endif
              inc edx
              .if [xsi].dStyle & ES_NUMBER
                .if eax < '0' || eax > '9'
                  .continue
                .endif
              .elseif eax == 9
                mov eax, ' '                            ;Tab
              .endif
              if TARGET_STR_TYPE eq STR_TYPE_WIDE
                mov CHRW ptr [xcx], ax
              else
                mov CHRA ptr [xcx], al
              endif
              add xcx, sizeof(CHR)
              inc dCount
            .endw
          .endif
          invoke GlobalUnlock, hData
        .endif
      .endif
      invoke CloseClipboard
    .endif
    .if dCount != 0
      mov xbx, pCopy
      OCall xsi.ReplaceSel, xbx, dCount, FALSE
    .endif
    MemFree pCopy, MEM_SAFE_FREE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.ReplaceSel
; Purpose:    Replace the selected text. This can be undone.
; Arguments:  Arg1: -> New text or NULL.
;             Arg2: Number of characters.
;             Arg3: TRUE = a typed character, it joins the undo step of the last one.
; Return:     Nothing.

Method NeoEdit.ReplaceSel, uses xbx xdi xsi, pNew:PSTRING, dCount:DWORD, dTyping:DWORD
  local dStart:DWORD, dEnd:DWORD, dFull:DWORD, dBytes:DWORD

  SetObject xsi
  m2z dFull
  OCall xsi.GetSel, addr dStart, addr dEnd
  mov ebx, [xsi].dLength
  sub ebx, dEnd
  add ebx, dStart                                       ;Length without the selection
  mov eax, [xsi].dLimit
  sub eax, ebx
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  .if dCount > eax
    mov dCount, eax
    mov dFull, TRUE
  .endif

  mov eax, dStart
  .if eax != dEnd || dCount != 0
    ;Undo: keep a copy of the text
    .if dTyping == FALSE || eax != dEnd || !([xsi].dEditState & NES_TYPING)
      BitClr [xsi].dEditState, NES_CANUNDO
      mov edi, [xsi].dLength
      inc edi
      .if edi > [xsi].dUndoCapacity
        MemFree [xsi].pUndoText, MEM_SAFE_FREE
        m2z [xsi].dUndoCapacity
        lea eax, [sizeof(CHR)*edi]
        MemAlloc eax
        mov [xsi].pUndoText, xax
        .if xax != NULL
          mov [xsi].dUndoCapacity, edi
        .endif
      .endif
      .if [xsi].pUndoText != NULL
        shl edi, sizeof(CHR) - 1
        invoke MemClone, [xsi].pUndoText, [xsi].pText, edi
        m2m [xsi].dUndoLength, [xsi].dLength, eax
        m2m [xsi].dUndoCaret, [xsi].dCaret, eax
        m2m [xsi].dUndoAnchor, [xsi].dAnchor, eax
        BitSet [xsi].dEditState, NES_CANUNDO
      .endif
    .endif
    BitClr [xsi].dEditState, NES_TYPING
    .if dTyping != FALSE
      BitSet [xsi].dEditState, NES_TYPING
    .endif

    mov eax, ebx
    add eax, dCount
    inc eax
    OCall xsi.SetCapacity, eax
    .if eax != FALSE
      ;Move the text behind the selection, then insert the new one
      mov eax, [xsi].dLength
      sub eax, dEnd
      inc eax                                           ;Terminating zero
      shl eax, sizeof(CHR) - 1
      mov dBytes, eax                                   ;Bytes to move
      mov xdi, [xsi].pText
      mov eax, dStart
      add eax, dCount
      mov edx, dEnd
      lea xcx, [xdi + sizeof(CHR)*xax]
      lea xdx, [xdi + sizeof(CHR)*xdx]
      invoke MemShift, xcx, xdx, dBytes
      .if dCount != 0
        mov eax, dStart
        lea xcx, [xdi + sizeof(CHR)*xax]
        mov edi, dCount
        shl edi, sizeof(CHR) - 1
        invoke MemClone, xcx, pNew, edi
      .endif
      add ebx, dCount
      mov [xsi].dLength, ebx
      mov eax, dStart
      add eax, dCount
      mov [xsi].dCaret, eax
      mov [xsi].dAnchor, eax
      BitSet [xsi].dEditState, NES_MODIFIED
      OCall xsi.Changed                                 ;Last call, it can destroy the object
    .endif
  .elseif dFull != FALSE
    invoke MessageBeep, MB_OK
    OCall xsi.SendCommand, EN_MAXTEXT                   ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.SetCapacity
; Purpose:    Make room for the text. It never gets smaller.
; Arguments:  Arg1: Number of characters with the terminating zero.
; Return:     eax = TRUE if succeeded.

Method NeoEdit.SetCapacity, uses xbx xsi, dChars:DWORD
  SetObject xsi
  mov ebx, dChars
  .if ebx > [xsi].dCapacity
    add ebx, 63
    and ebx, not 63
    lea eax, [sizeof(CHR)*ebx]
    .if [xsi].pText == NULL
      MemAlloc eax, MEM_INIT_ZERO
    .else
      MemReAlloc [xsi].pText, eax
    .endif
    .if xax == NULL
      ExitMethod
    .endif
    mov [xsi].pText, xax
    mov [xsi].dCapacity, ebx
    MemFree [xsi].pShown, MEM_SAFE_FREE
    m2z [xsi].pShown
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.SetPassword
; Purpose:    Hide the text or make it visible.
; Arguments:  Arg1: Character that is shown instead of the text, 0 = show the text.
; Return:     Nothing.


Method NeoEdit.SetPassword, uses xbx xsi, dChar:DWORD
  SetObject xsi
  BitClr [xsi].dStyle, ES_PASSWORD
  mov eax, dChar
  mov [xsi].dPassword, eax
  .if eax != 0
    BitSet [xsi].dStyle, ES_PASSWORD
  .endif
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  mov ebx, eax
  BitClr ebx, ES_PASSWORD
  .if dChar != 0
    BitSet ebx, ES_PASSWORD
  .endif
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xbx
  .if [xsi].pShown != NULL
    invoke MemZero, [xsi].pShown, [xsi].dCapacity
    MemFree [xsi].pShown
    m2z [xsi].pShown
  .endif
  OCall xsi.UpdateCaret
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.SetSel
; Purpose:    Select a part of the text and show the caret.
; Arguments:  Arg1: Character position where the selection starts.
;             Arg2: Character position of the caret. -1 = end of the text.
; Return:     Nothing.

Method NeoEdit.SetSel, uses xsi, dStart:DWORD, dEnd:DWORD
  SetObject xsi
  mov eax, dStart
  .if eax > [xsi].dLength
    mov eax, [xsi].dLength
  .endif
  mov ecx, dEnd
  .if ecx > [xsi].dLength
    mov ecx, [xsi].dLength
  .endif
  mov [xsi].dAnchor, eax
  mov [xsi].dCaret, ecx
  BitClr [xsi].dEditState, NES_TYPING
  OCall xsi.UpdateCaret
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.SetAccessText
; Purpose:    A screen reader sets the text. The same rules apply as for typing.
; Arguments:  Arg1: -> Text, WIDE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoEdit.SetAccessText, uses xbx xsi, pNewText:PSTRINGW
  SetObject xsi
  mov xbx, pNewText
  .if xbx != NULL
    invoke StrLengthW, xbx
    .if eax > [xsi].dLimit
      mov eax, NAR_INVALID
      ExitMethod
    .endif
    .ifBitSet [xsi].dStyle, ES_NUMBER
      .while CHRW ptr [xbx] != 0
        .if CHRW ptr [xbx] < "0" || CHRW ptr [xbx] > "9"
          mov eax, NAR_INVALID
          ExitMethod
        .endif
        add xbx, sizeof(CHRW)
      .endw
    .endif
  .endif
  ACall xsi.SetAccessText, pNewText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.SetValue
; Purpose:    Set the text. This can't be undone.
; Arguments:  Arg1: -> Text or NULL.
; Return:     Nothing.

Method NeoEdit.SetValue, uses xbx xsi, pValue:PSTRING
  SetObject xsi
  xor ebx, ebx
  .if pValue != NULL
    mov ebx, $32($invoke(StrLength, pValue))
  .endif
  lea eax, [ebx + 1]
  OCall xsi.SetCapacity, eax
  .if eax != FALSE
    mov [xsi].dLength, ebx
    .if ebx != 0
      lea eax, [sizeof(CHR)*ebx]
      invoke MemClone, [xsi].pText, pValue, eax
    .endif
    mov xax, [xsi].pText
    mov CHR ptr [xax + sizeof(CHR)*xbx], 0
    m2z [xsi].dCaret
    m2z [xsi].dAnchor
    m2z [xsi].sdScroll
    BitClr [xsi].dEditState, NES_CANUNDO or NES_TYPING or NES_MODIFIED
    OCall xsi.Changed                                   ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.ShowMenu
; Purpose:    Show the context menu.
; Arguments:  Arg1: X position on the screen.
;             Arg2: Y position on the screen.
; Return:     Nothing.

Method NeoEdit.ShowMenu, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local dStart:DWORD, dEnd:DWORD, dSelFlag:DWORD, dEditFlag:DWORD

  SetObject xsi
  invoke SetFocus, [xsi].hWnd
  mov xdi, $invoke(CreatePopupMenu)
  .if xax != 0
    OCall xsi.GetSel, addr dStart, addr dEnd
    mov dSelFlag, MF_GRAYED                             ;Copy
    mov eax, dStart
    .if eax != dEnd && !([xsi].dStyle & ES_PASSWORD)
      mov dSelFlag, MF_ENABLED
    .endif
    mov dEditFlag, MF_ENABLED                           ;Everything that changes the text
    .ifBitSet [xsi].dStyle, ES_READONLY
      mov dEditFlag, MF_GRAYED
    .endif

    mov ebx, dEditFlag
    .ifBitClr [xsi].dEditState, NES_CANUNDO
      mov ebx, MF_GRAYED
    .endif
    invoke AppendMenu, xdi, ebx, NEC_UNDO, $OfsCStr("&Undo")
    invoke AppendMenu, xdi, MF_SEPARATOR, 0, NULL
    mov ebx, dSelFlag
    or ebx, dEditFlag
    invoke AppendMenu, xdi, ebx, NEC_CUT, $OfsCStr("Cu&t")
    invoke AppendMenu, xdi, dSelFlag, NEC_COPY, $OfsCStr("&Copy")
    invoke IsClipboardFormatAvailable, NEO_CF_TEXT
    mov ebx, dEditFlag
    .if eax == FALSE
      mov ebx, MF_GRAYED
    .endif
    invoke AppendMenu, xdi, ebx, NEC_PASTE, $OfsCStr("&Paste")
    mov ebx, dEditFlag
    mov eax, dStart
    .if eax == dEnd
      mov ebx, MF_GRAYED
    .endif
    invoke AppendMenu, xdi, ebx, NEC_DELETE, $OfsCStr("&Delete")
    invoke AppendMenu, xdi, MF_SEPARATOR, 0, NULL
    mov ebx, MF_ENABLED
    .if [xsi].dLength == 0
      mov ebx, MF_GRAYED
    .endif
    invoke AppendMenu, xdi, ebx, NEC_SELECTALL, $OfsCStr("Select &all")

    mov ebx, $32($DCall([xsi].hWnd::NeoPopupMenu.Track, [xsi].pTheme, xdi, sdX, sdY))
    invoke DestroyMenu, xdi
    .if ebx == NEC_UNDO
      OCall xsi.Undo
    .elseif ebx == NEC_CUT
      OCall xsi.OnCut, 0, 0
    .elseif ebx == NEC_COPY
      OCall xsi.CopySel
    .elseif ebx == NEC_PASTE
      OCall xsi.PasteText
    .elseif ebx == NEC_DELETE
      OCall xsi.OnClear, 0, 0
    .elseif ebx == NEC_SELECTALL
      OCall xsi.SetSel, 0, -1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.ShowTip
; Purpose:    Show a tip at the caret, e.g. about a wrong character.
; Arguments:  Arg1: -> NEO_EDIT_TIP.
; Return:     eax = TRUE if succeeded.


Method NeoEdit.ShowTip, uses xbx xdi xsi, pTip:PNEO_EDIT_TIP
  local TInfo:TOOLINFO, Pnt:POINT, Rct:RECT, pTitle:PSTRING, pInfo:PSTRING

  SetObject xsi
  OCall xsi.HideTip
  mov xbx, pTip
  mov xax, $OfsCStr("OAC_NeoTooltip")
  invoke CreateWindowEx, WS_EX_TOPMOST, xax, NULL, \
                         WS_POPUP or TTS_ALWAYSTIP or TTS_NOPREFIX or TTS_BALLOON, 0, 0, 0, 0, \
                         [xsi].hWnd, 0, hInstance, NULL
  mov [xsi].hTip, xax
  .if xax != 0
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      m2m pTitle, [xbx].NEO_EDIT_TIP.pszTitle, xax
      m2m pInfo, [xbx].NEO_EDIT_TIP.pszText, xax
    else
      mov pTitle, $invoke(StrW2NewStrA, [xbx].NEO_EDIT_TIP.pszTitle)
      mov pInfo, $invoke(StrW2NewStrA, [xbx].NEO_EDIT_TIP.pszText)
    endif
    invoke MemZero, addr TInfo, sizeof(TOOLINFO)
    mov TInfo.cbSize, sizeof(TOOLINFO)
    mov TInfo.uFlags, TTF_TRACK or TTF_ABSOLUTE
    m2m TInfo.hwnd, [xsi].hWnd, xax
    m2m TInfo.lpszText, pInfo, xax
    invoke SendMessage, [xsi].hTip, TTM_SETMAXTIPWIDTH, 0, $32($OCall(xsi.Scale, 300))
    invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr TInfo
    .if pTitle != NULL
      mov eax, [xbx].NEO_EDIT_TIP.ttiIcon
      invoke SendMessage, [xsi].hTip, TTM_SETTITLE, xax, pTitle
    .endif
    OCall xsi.GetTextRect, addr Rct
    invoke GetCaretPos, addr Pnt
    .ifBitClr [xsi].dCtlState, NEOS_FOCUSED
      m2m Pnt.x, Rct.left, eax
    .endif
    m2m Pnt.y, Rct.bottom, eax
    invoke ClientToScreen, [xsi].hWnd, addr Pnt
    movzx eax, WORD ptr Pnt.y
    shl eax, 16
    mov ax, WORD ptr Pnt.x
    invoke SendMessage, [xsi].hTip, TTM_TRACKPOSITION, 0, xax
    invoke SendMessage, [xsi].hTip, TTM_TRACKACTIVATE, TRUE, addr TInfo
    if TARGET_STR_TYPE eq STR_TYPE_ANSI
      invoke StrDispose, pTitle
      invoke StrDispose, pInfo
    endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.Undo
; Purpose:    Undo the last change. A second call restores it.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

Method NeoEdit.Undo, uses xsi
  SetObject xsi
  .if ([xsi].dEditState & NES_CANUNDO) && !([xsi].dStyle & ES_READONLY)
    mov xax, [xsi].pUndoText                            ;Exchange both texts
    xchg xax, [xsi].pText
    mov [xsi].pUndoText, xax
    mov eax, [xsi].dUndoLength
    xchg eax, [xsi].dLength
    mov [xsi].dUndoLength, eax
    mov eax, [xsi].dUndoCapacity
    xchg eax, [xsi].dCapacity
    mov [xsi].dUndoCapacity, eax
    mov eax, [xsi].dUndoCaret
    xchg eax, [xsi].dCaret
    mov [xsi].dUndoCaret, eax
    mov eax, [xsi].dUndoAnchor
    xchg eax, [xsi].dAnchor
    mov [xsi].dUndoAnchor, eax
    MemFree [xsi].pShown, MEM_SAFE_FREE                 ;It has the size of the other text
    m2z [xsi].pShown
    BitClr [xsi].dEditState, NES_TYPING
    BitSet [xsi].dEditState, NES_MODIFIED
    OCall xsi.Changed                                   ;Last call, it can destroy the object
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.UpdateCaret
; Purpose:    Scroll the caret into the view and place it.
; Arguments:  None.
; Return:     Nothing.

Method NeoEdit.UpdateCaret, uses xbx xdi xsi
  local Rct:RECT, sdWidth:SDWORD, sdTotal:SDWORD, hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  OCall xsi.GetTextRect, addr Rct
  mov eax, Rct.right
  sub eax, Rct.left
  mov sdWidth, eax
  .if SDWORD ptr eax > 0
    mov sdTotal, $32($OCall(xsi.GetCharPos, [xsi].dLength))
    mov ebx, $32($OCall(xsi.GetCharPos, [xsi].dCaret))
    mov edi, [xsi].sdScroll
    .if SDWORD ptr ebx < edi                            ;Show some text before the caret too
      mov eax, sdWidth
      shr eax, 2
      mov edi, ebx
      sub edi, eax
    .else
      mov eax, ebx
      sub eax, sdWidth
      .if SDWORD ptr eax > edi
        mov edi, eax
      .endif
    .endif
    mov eax, sdTotal
    sub eax, sdWidth
    .if SDWORD ptr edi > eax                            ;No empty space at the right side
      mov edi, eax
    .endif
    .if SDWORD ptr edi < 0
      xor edi, edi
    .endif
    mov [xsi].sdScroll, edi

    .ifBitSet [xsi].dCtlState, NEOS_FOCUSED
      mov hDC, $invoke(GetDC, [xsi].hWnd)
      OCall xsi.OnGetFont, 0, 0
      mov hPrevFont, $invoke(SelectObject, hDC, xax)
      invoke GetTextMetrics, hDC, addr TM
      invoke SelectObject, hDC, hPrevFont
      invoke ReleaseDC, [xsi].hWnd, hDC
      sub ebx, edi
      add ebx, Rct.left
      mov edi, Rct.top
      add edi, Rct.bottom
      sub edi, TM.tmHeight
      sar edi, 1
      OCall xsi.Scale, 1
      invoke CreateCaret, [xsi].hWnd, 0, eax, TM.tmHeight
      invoke SetCaretPos, ebx, edi
      invoke ShowCaret, [xsi].hWnd
      BitSet [xsi].dEditState, NES_CARET
    .endif
  .endif
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoEdit.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoEditClass, $MethodAddr(NeoEdit.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoEdit.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoEdit.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoEditID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
