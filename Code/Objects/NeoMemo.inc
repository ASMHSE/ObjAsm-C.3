; ==================================================================================================
; Title:      NeoMemo.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoMemo objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoMemoClass, "OAC_NeoMemo"
else
  externdef szNeoMemoClass:CHR                              ;Defined in the object library
endif


; --------------------------------------------------------------------------------------------------
; Object:     NeoMemo
; Purpose:    Implement an input field with more than one line.
; Notes:      - It works like the edit control of Windows with ES_MULTILINE. Everything that is not mentioned
;               here is the same as in NeoEdit.
;             - Long lines are broken between the words. With ES_AUTOHSCROLL they are not broken, the text
;               follows the caret to the side.
;             - The scrollbar is a NeoScrollBar. It is only visible if it is needed. There is no horizontal one.
;             - Line breaks are CR LF. A single CR or LF in WM_SETTEXT is shown as a line break too.
;             - Enter in a dialog presses the default button, Ctrl + Enter is a line break. With ES_WANTRETURN
;               Enter is a line break. Ctrl + Tab is a tab. Tab stops are 8 characters wide.
;             - More messages: EM_GETLINECOUNT, EM_LINEINDEX, EM_LINELENGTH, EM_LINEFROMCHAR, EM_GETLINE,
;               EM_LINESCROLL, EM_SCROLL, EM_GETFIRSTVISIBLELINE, EM_POSFROMCHAR, EM_CHARFROMPOS,
;               EM_GETTHUMB, EM_SETTABSTOPS, EM_SETRECT, EM_SETRECTNP. The rectangle is valid until the
;               size of the control changes, NULL gives the normal one. There is no password.
;             - The parent gets EN_VSCROLL if the user scrolls the text.
;             - A finger scrolls the text, it doesn't select.
;             - All lines are calculated again after each change, this limits the size of the text.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoMemo", WS_TABSTOP, x, y, w, h

NEO_MEMO_TABS         equ   32                          ;Largest number of tab stops

Object NeoMemo, NeoMemoID, NeoEdit
  VirtualMethod     AddLine,          DWORD
  VirtualMethod     BreakLines
  VirtualMethod     GetFit,           HDC, DWORD, DWORD, SDWORD
  VirtualMethod     GetWidth,         HDC, DWORD, DWORD
  VirtualMethod     GetCaretLine
  VirtualMethod     GetLineOf,        DWORD
  VirtualMethod     GetLineStart,     DWORD
  VirtualMethod     GetLineEnd,       DWORD
  VirtualMethod     GetLineX,         DWORD, DWORD
  VirtualMethod     GetLineChar,      DWORD, SDWORD
  VirtualMethod     GetPageSize
  VirtualMethod     IsWrapped
  VirtualMethod     MeasureTabs
  VirtualMethod     UpdateLines
  VirtualMethod     SetTopLine,       SDWORD
  VirtualMethod     PlaceCaret
  VirtualMethod     MoveCaret,        SDWORD, DWORD
  RedefineMethod    Changed
  RedefineMethod    Done
  RedefineMethod    GetCharAt,        SDWORD
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    GetNextPos,       DWORD, DWORD
  RedefineMethod    GetPrevPos,       DWORD, DWORD
  RedefineMethod    GetTextRect,      PRECT
  RedefineMethod    Layout
  RedefineMethod    OnChar,           WPARAM, LPARAM
  RedefineMethod    OnCharFrom,       WPARAM, LPARAM
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,     WPARAM, LPARAM
  RedefineMethod    OnKeyDown,        WPARAM, LPARAM
  RedefineMethod    OnLineCount,      WPARAM, LPARAM
  RedefineMethod    OnLineFirst,      WPARAM, LPARAM
  RedefineMethod    OnLineFrom,       WPARAM, LPARAM
  RedefineMethod    OnLineGet,        WPARAM, LPARAM
  RedefineMethod    OnLineIndex,      WPARAM, LPARAM
  RedefineMethod    OnLineLength,     WPARAM, LPARAM
  RedefineMethod    OnMouseWheel,     WPARAM, LPARAM
  RedefineMethod    OnPosFrom,        WPARAM, LPARAM
  VirtualMethod     UserScroll,       SDWORD
  RedefineMethod    PaintText,        DWORD
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PasteText
  RedefineMethod    SetPassword,      DWORD
  RedefineMethod    SetSel,           DWORD, DWORD
  RedefineMethod    UpdateCaret
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnVScroll,      WM_VSCROLL, EM_SCROLL
  VirtualEvent      OnGetThumb,     EM_GETTHUMB
  VirtualEvent      OnLineScroll,   EM_LINESCROLL
  VirtualEvent      OnSetRect,      EM_SETRECT
  VirtualEvent      OnSetRectNp,    EM_SETRECTNP
  VirtualEvent      OnSetTabs,      EM_SETTABSTOPS

  Embed             ScrollBar,      NeoScrollBar
  DefineVariable    pLines,         POINTER,    NULL    ;DWORDs, character position of each line
  DefineVariable    dLines,         DWORD,      0
  DefineVariable    dLineCapacity,  DWORD,      0
  DefineVariable    dLineHeight,    DWORD,      0
  DefineVariable    dTopLine,       DWORD,      0       ;First visible line
  DefineVariable    dBarWidth,      DWORD,      0       ;0 = no scrollbar
  DefineVariable    dAtLineEnd,     DWORD,      FALSE   ;Caret: end of a wrapped line, not the next one
  DefineVariable    sdGoalX,        SDWORD,     -1      ;Distance from the left side for up and down
  DefineVariable    sdMouseX,       SDWORD,     0
  DefineVariable    sdMouseY,       SDWORD,     0
  DefineVariable    sdDragY,        SDWORD,     0       ;Touch: position at the start
  DefineVariable    dDragTop,       DWORD,      0       ;Touch: dTopLine at the start
  DefineVariable    sdWheel,        SDWORD,     0       ;Rest of the wheel movement
  DefineVariable    dUserRect,      DWORD,      FALSE   ;EM_SETRECT, until the size changes
  DefineVariable    UserRect,       RECT,       {}
  DefineVariable    UserSize,       POINT,      {}      ;Client area when it was set
  DefineVariable    dTabStops,      DWORD,      0       ;EM_SETTABSTOPS, 0 = 8 characters
  DefineVariable    sdTabUnits,     SDWORD,     NEO_MEMO_TABS dup(0) ;Dialog units
  DefineVariable    sdTabPixels,    SDWORD,     NEO_MEMO_TABS dup(0)

  RedefineVariable  pClassName,     offset szNeoMemoClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_MEMO_FIT          equ   2048                        ;Characters that are measured at once
NEO_MEMO_TIMER_ID     equ   1

CStr szNeoMemoLetters, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
NEO_MEMO_TIMER        equ   60                          ;[ms] Scrolling while the mouse is outside

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.AddLine
; Purpose:    Append a line to the list of lines.
; Arguments:  Arg1: Character position where it starts.
; Return:     Nothing.

Method NeoMemo.AddLine, uses xbx xsi, dStart:DWORD
  SetObject xsi
  mov ebx, [xsi].dLines
  .if ebx >= [xsi].dLineCapacity
    lea eax, [2*ebx + 32]
    mov ebx, eax
    shl eax, 2
    .if [xsi].pLines == NULL
      MemAlloc eax
    .else
      MemReAlloc [xsi].pLines, eax
    .endif
    .if xax == NULL
      ExitMethod
    .endif
    mov [xsi].pLines, xax
    mov [xsi].dLineCapacity, ebx
    mov ebx, [xsi].dLines
  .endif
  mov xcx, [xsi].pLines
  m2m DWORD ptr [xcx + sizeof(DWORD)*xbx], dStart, eax
  inc [xsi].dLines
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.BreakLines
; Purpose:    Find the start of each line.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.BreakLines, uses xbx xdi xsi
  local Rct:RECT, sdWidth:SDWORD, dParaEnd:DWORD, dWrap:DWORD, hDC:HDC, hPrevFont:HFONT
  local TM:TEXTMETRIC, dFit:DWORD

  SetObject xsi
  OCall xsi.GetTextRect, addr Rct
  mov eax, Rct.right
  sub eax, Rct.left
  sMax eax, 1, eax
  mov sdWidth, eax
  mov dWrap, $32($OCall(xsi.IsWrapped))
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  m2m [xsi].dLineHeight, TM.tmHeight, eax
  m2z [xsi].dLines
  OCall xsi.AddLine, 0

  mov xdi, [xsi].pText
  xor ebx, ebx
  .while ebx < [xsi].dLength
    mov eax, ebx                                        ;Find the end of the paragraph
    .while eax < [xsi].dLength && CHR ptr [xdi + sizeof(CHR)*xax] != 13 && CHR ptr [xdi + sizeof(CHR)*xax] != 10
      inc eax
    .endw
    mov dParaEnd, eax
    .if dWrap != FALSE
      .while ebx < dParaEnd
        mov eax, dParaEnd
        sub eax, ebx
        mov dFit, eax
        OCall xsi.GetFit, hDC, ebx, dFit, sdWidth
        add eax, ebx
        .break .if eax >= dParaEnd
        mov dFit, eax
        .if CHR ptr [xdi + sizeof(CHR)*xax] == ' ' || CHR ptr [xdi + sizeof(CHR)*xax] == 9
          ;Blanks at the end stay in this line
          .while eax < dParaEnd && (CHR ptr [xdi + sizeof(CHR)*xax] == ' ' || CHR ptr [xdi + sizeof(CHR)*xax] == 9)
            inc eax
          .endw
          .break .if eax >= dParaEnd
        .else
          .while eax > ebx && CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)] > ' '
            dec eax
          .endw
          .if eax == ebx                                ;The word is longer than the line
            mov eax, dFit
            if TARGET_STR_TYPE eq STR_TYPE_WIDE
              movzx ecx, CHRW ptr [xdi + sizeof(CHRW)*xax]
              .if ecx >= 0DC00h && ecx < 0E000h         ;2nd half of a character
                dec eax
                .if eax == ebx
                  add eax, 2
                .endif
              .endif
            endif
          .endif
        .endif
        mov ebx, eax
        OCall xsi.AddLine, ebx
      .endw
    .endif
    mov ebx, dParaEnd
    .if ebx < [xsi].dLength
      .if CHR ptr [xdi + sizeof(CHR)*xbx] == 13 && CHR ptr [xdi + sizeof(CHR)*xbx + sizeof(CHR)] == 10
        inc ebx
      .endif
      inc ebx
      OCall xsi.AddLine, ebx
    .endif
  .endw
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.Changed
; Purpose:    The text was changed: calculate the lines.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.Changed, uses xsi
  SetObject xsi
  m2z [xsi].dAtLineEnd
  mov [xsi].sdGoalX, -1
  OCall xsi.UpdateLines
  ACall xsi.Changed                                     ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.Done, uses xsi
  SetObject xsi
  OCall [xsi].ScrollBar::NeoScrollBar.Done
  MemFree [xsi].pLines, MEM_SAFE_FREE
  m2z [xsi].pLines
  m2z [xsi].dLines
  m2z [xsi].dLineCapacity
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetCaretLine
; Purpose:    Return the line with the caret.
; Arguments:  None.
; Return:     eax = Line.

Method NeoMemo.GetCaretLine, uses xsi
  SetObject xsi
  OCall xsi.GetLineOf, [xsi].dCaret
  .if [xsi].dAtLineEnd != FALSE && eax != 0
    dec eax                                             ;End key: the end of the line before
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetCharAt
; Purpose:    Return the character position next to the mouse, sdMouseY is its y position.
; Arguments:  Arg1: X position in client coordinates.
; Return:     eax = Character position.

Method NeoMemo.GetCharAt, uses xbx xsi, sdX:SDWORD
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetTextRect, addr Rct
  mov ebx, [xsi].dTopLine
  mov eax, [xsi].sdMouseY
  .if SDWORD ptr eax < Rct.top
    dec ebx
  .elseif SDWORD ptr eax >= Rct.bottom
    OCall xsi.GetPageSize
    add ebx, eax
  .elseif [xsi].dLineHeight != 0
    sub eax, Rct.top
    xor edx, edx
    div [xsi].dLineHeight
    add ebx, eax
  .endif
  mov eax, [xsi].dLines
  dec eax
  sMin ebx, eax, ebx
  sMax ebx, 0, ebx
  mov eax, sdX
  sub eax, Rct.left
  add eax, [xsi].sdScroll
  mov sdX, eax
  OCall xsi.GetLineChar, ebx, sdX
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetFit
; Purpose:    Return how many characters fit in a width.
; Arguments:  Arg1: Device context HANDLE with the font.
;             Arg2: Character position of the first one.
;             Arg3: Number of characters.
;             Arg4: Width in pixels.
; Return:     eax = Number of characters, at least 1.

Method NeoMemo.GetFit, uses xbx xdi xsi, hDC:HDC, dStart:DWORD, dCount:DWORD, sdWidth:SDWORD
  local TextSize:POINT, dFit:DWORD, dMiddle:DWORD

  SetObject xsi
  .if dCount > NEO_MEMO_FIT
    mov dCount, NEO_MEMO_FIT
  .endif
  mov eax, dStart
  mov xcx, [xsi].pText
  lea xdi, [xcx + sizeof(CHR)*xax]
  m2z dFit
  invoke GetTextExtentExPoint, hDC, xdi, dCount, sdWidth, addr dFit, NULL, addr TextSize
  ;A tab is wider than GetTextExtentExPoint says
  xor ebx, ebx
  .while ebx < dFit && CHR ptr [xdi + sizeof(CHR)*xbx] != 9
    inc ebx
  .endw
  .if ebx < dFit                                        ;Find the last position <= sdWidth
    mov edi, dFit
    .while ebx < edi
      lea eax, [ebx + edi + 1]
      shr eax, 1
      mov dMiddle, eax
      OCall xsi.GetWidth, hDC, dStart, dMiddle
      .if SDWORD ptr eax <= sdWidth
        mov ebx, dMiddle
      .else
        mov edi, dMiddle
        dec edi
      .endif
    .endw
    mov dFit, ebx
  .endif
  mov eax, dFit
  .if eax == 0
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetIdealSize
; Purpose:    Return a good size.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoMemo.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  mov [xbx].POINT.x, $32($OCall(xsi.Scale, 240))
  mov [xbx].POINT.y, $32($OCall(xsi.Scale, 100))
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetLineChar
; Purpose:    Return the character position next to a distance from the start of a line.
; Arguments:  Arg1: Line.
;             Arg2: Distance in pixels.
; Return:     eax = Character position.

Method NeoMemo.GetLineChar, uses xbx xdi xsi, dLine:DWORD, sdPos:SDWORD
  local dMiddle:DWORD, sdBefore:SDWORD, dLast:DWORD, dStart:DWORD

  SetObject xsi
  mov ebx, $32($OCall(xsi.GetLineStart, dLine))
  mov dStart, ebx
  mov dLast, $32($OCall(xsi.GetLineEnd, dLine))
  mov edi, eax
  mov eax, dLine
  inc eax
  .if eax < [xsi].dLines
    OCall xsi.GetLineStart, eax
    .if eax == edi && eax != ebx                        ;Wrapped: this position belongs to the next line
      mov edi, $32($OCall(xsi.GetPrevPos, edi, FALSE))
      mov dLast, edi
    .endif
  .endif
  .while ebx < edi                                      ;Find the last position <= sdPos
    lea eax, [ebx + edi + 1]
    shr eax, 1
    mov dMiddle, eax
    OCall xsi.GetLineX, dLine, dMiddle
    .if SDWORD ptr eax <= sdPos
      mov ebx, dMiddle
    .else
      mov edi, dMiddle
      dec edi
    .endif
  .endw
  .if ebx < dLast                                       ;The nearer side of the character
    mov edi, $32($OCall(xsi.GetNextPos, ebx, FALSE))
    mov sdBefore, $32($OCall(xsi.GetLineX, dLine, ebx))
    OCall xsi.GetLineX, dLine, edi
    add eax, sdBefore
    sar eax, 1                                          ;Middle
    .if SDWORD ptr eax <= sdPos
      mov ebx, edi
    .endif
  .endif
  .if ebx > dStart                                      ;Not between the 2 halves of a character
    OCall xsi.GetPrevPos, ebx, FALSE
    OCall xsi.GetNextPos, eax, FALSE
    mov ebx, eax
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetLineEnd
; Purpose:    Return where a line ends, without the line break.
; Arguments:  Arg1: Line.
; Return:     eax = Character position.

Method NeoMemo.GetLineEnd, uses xbx xdi xsi, dLine:DWORD
  SetObject xsi
  mov ebx, $32($OCall(xsi.GetLineStart, dLine))
  mov eax, dLine
  inc eax
  .if eax < [xsi].dLines
    OCall xsi.GetLineStart, eax
    mov xdi, [xsi].pText
    .if eax > ebx && CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)] == 10
      dec eax
    .endif
    .if eax > ebx && CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)] == 13
      dec eax
    .endif
  .else
    mov eax, [xsi].dLength
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetLineOf
; Purpose:    Return the line of a character.
; Arguments:  Arg1: Character position.
; Return:     eax = Line.

Method NeoMemo.GetLineOf, uses xbx xdi, dIndex:DWORD
  SetObject xcx
  xor ebx, ebx
  mov edi, [xcx].dLines
  mov xcx, [xcx].pLines
  mov edx, dIndex
  .if edi != 0
    dec edi
    .while ebx < edi
      lea eax, [ebx + edi + 1]
      shr eax, 1
      .if DWORD ptr [xcx + sizeof(DWORD)*xax] <= edx
        mov ebx, eax
      .else
        dec eax
        mov edi, eax
      .endif
    .endw
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetLineStart
; Purpose:    Return where a line starts.
; Arguments:  Arg1: Line.
; Return:     eax = Character position.

Method NeoMemo.GetLineStart,, dLine:DWORD
  SetObject xcx
  mov eax, dLine
  .if eax < [xcx].dLines
    mov xdx, [xcx].pLines
    mov eax, DWORD ptr [xdx + sizeof(DWORD)*xax]
  .else
    mov eax, [xcx].dLength
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetLineX
; Purpose:    Return the distance of a character from the start of its line.
; Arguments:  Arg1: Line.
;             Arg2: Character position.
; Return:     eax = Pixels.

Method NeoMemo.GetLineX, uses xbx xdi xsi, dLine:DWORD, dIndex:DWORD
  local hDC:HDC, hPrevFont:HFONT

  SetObject xsi
  mov edi, $32($OCall(xsi.GetLineStart, dLine))
  xor ebx, ebx
  .if edi < dIndex
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    OCall xsi.OnGetFont, 0, 0
    mov hPrevFont, $invoke(SelectObject, hDC, xax)
    mov ebx, dIndex
    sub ebx, edi
    mov ebx, $32($OCall(xsi.GetWidth, hDC, edi, ebx))
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, [xsi].hWnd, hDC
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetNextPos
; Purpose:    Return the position after the next character or word.
; Arguments:  Arg1: Character position.
;             Arg2: TRUE = next word.
; Return:     eax = Character position.

Method NeoMemo.GetNextPos, uses xbx xdi xsi, dIndex:DWORD, dUnit:DWORD
  SetObject xsi
  ACall xsi.GetNextPos, dIndex, dUnit
  .if eax == dIndex && dUnit != 0                       ;Line break or tab
    ACall xsi.GetNextPos, dIndex, FALSE
  .endif
  mov xdi, [xsi].pText
  .if eax != 0 && eax < [xsi].dLength
    .if CHR ptr [xdi + sizeof(CHR)*xax] == 10 && CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)] == 13
      inc eax                                           ;Not between CR and LF
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetPageSize
; Purpose:    Return how many lines are visible.
; Arguments:  None.
; Return:     eax = Lines, at least 1.

Method NeoMemo.GetPageSize, uses xsi
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetTextRect, addr Rct
  mov eax, Rct.bottom
  sub eax, Rct.top
  .if SDWORD ptr eax > 0 && [xsi].dLineHeight != 0
    xor edx, edx
    div [xsi].dLineHeight
  .else
    xor eax, eax
  .endif
  .if eax == 0
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetPrevPos
; Purpose:    Return the position before the previous character or word.
; Arguments:  Arg1: Character position.
;             Arg2: TRUE = previous word.
; Return:     eax = Character position.

Method NeoMemo.GetPrevPos, uses xbx xdi xsi, dIndex:DWORD, dUnit:DWORD
  SetObject xsi
  ACall xsi.GetPrevPos, dIndex, dUnit
  .if eax == dIndex && dUnit != 0                       ;Line break or tab
    ACall xsi.GetPrevPos, dIndex, FALSE
  .endif
  mov xdi, [xsi].pText
  .if eax != 0 && eax < [xsi].dLength
    .if CHR ptr [xdi + sizeof(CHR)*xax] == 10 && CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)] == 13
      dec eax                                           ;Not between CR and LF
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetTextRect
; Purpose:    Return the place for the text.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoMemo.GetTextRect, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  .if [xsi].dUserRect != FALSE
    mov eax, [xbx].RECT.right
    mov ecx, [xbx].RECT.bottom
    .if eax == [xsi].UserSize.x && ecx == [xsi].UserSize.y
      CloneRect RECT ptr [xbx], [xsi].UserRect, xax
      mov eax, [xsi].dBarWidth
      sub [xbx].RECT.right, eax
      ExitMethod
    .endif
    mov [xsi].dUserRect, FALSE
  .endif
  OCall xsi.Scale, NEO_EDIT_RING + 5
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
  mov eax, [xsi].dBarWidth
  sub [xbx].RECT.right, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.GetWidth
; Purpose:    Return the width of a part of the text. Tab stops start at its first character.
; Arguments:  Arg1: Device context HANDLE with the font.
;             Arg2: Character position of the first one.
;             Arg3: Number of characters.
; Return:     eax = Pixels.

Method NeoMemo.GetWidth, uses xdi xsi, hDC:HDC, dStart:DWORD, dCount:DWORD
  local TextSize:POINT

  SetObject xsi
  mov eax, dStart
  mov xcx, [xsi].pText
  lea xdi, [xcx + sizeof(CHR)*xax]
  xor eax, eax
  .while eax < dCount && CHR ptr [xdi + sizeof(CHR)*xax] != 9
    inc eax
  .endw
  .if eax < dCount
    invoke GetTabbedTextExtent, hDC, xdi, dCount, [xsi].dTabStops, addr [xsi].sdTabPixels
    and eax, 0FFFFh
  .else
    m2z TextSize.x
    invoke GetTextExtentPoint32, hDC, xdi, dCount, addr TextSize
    mov eax, TextSize.x
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.IsWrapped
; Purpose:    Check if long lines are broken.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoMemo.IsWrapped,
  SetObject xcx
  xor eax, eax
  .ifBitClr [xcx].dStyle, ES_AUTOHSCROLL
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.Layout
; Purpose:    Adapt the lines to size, DPI and font.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.Layout, uses xsi
  SetObject xsi
  .if [xsi].pText != NULL
    OCall xsi.UpdateLines
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.MeasureTabs
; Purpose:    Calculate the tab stops for the font.
; Arguments:  None.
; Return:     Nothing.


Method NeoMemo.MeasureTabs, uses xbx xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT

  SetObject xsi
  .if [xsi].dTabStops != 0
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    OCall xsi.OnGetFont, 0, 0
    mov hPrevFont, $invoke(SelectObject, hDC, xax)
    invoke GetTextExtentPoint32, hDC, offset szNeoMemoLetters, 52, addr TextSize
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, [xsi].hWnd, hDC
    xor ebx, ebx
    .while ebx < [xsi].dTabStops
      ;A dialog unit is a quarter of the average character width
      invoke MulDiv, [xsi].sdTabUnits[4*xbx], TextSize.x, 4*52
      mov [xsi].sdTabPixels[4*xbx], eax
      inc ebx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.MoveCaret
; Purpose:    Move the caret to another line, at the same distance from the left side.
; Arguments:  Arg1: Line, is corrected if there is no such one.
;             Arg2: Not 0 = keep the start of the selection.
; Return:     Nothing.

Method NeoMemo.MoveCaret, uses xbx xdi xsi, sdLine:SDWORD, dExtend:DWORD
  SetObject xsi
  mov edi, [xsi].sdGoalX
  .if edi == -1
    OCall xsi.GetCaretLine
    mov edi, $32($OCall(xsi.GetLineX, eax, [xsi].dCaret))
  .endif
  mov eax, sdLine
  mov ebx, [xsi].dLines
  dec ebx
  sMin eax, ebx, eax
  sMax eax, 0, eax
  mov ebx, $32($OCall(xsi.GetLineChar, eax, edi))
  mov eax, ebx
  .if dExtend != 0
    mov eax, [xsi].dAnchor
  .endif
  OCall xsi.SetSel, eax, ebx
  mov [xsi].sdGoalX, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnChar
; Purpose:    Event procedure for WM_CHAR message. Enter and Tab are part of the text.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMemo.OnChar, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local cBreak[3]:CHR

  SetObject xsi
  movzx ebx, wParam.DOUBLEWORD.LoWrd
  .if ebx == 9
    invoke GetKeyState, VK_CONTROL
    .if eax & 8000h                                     ;Done by OnKeyDown
      xor eax, eax
      ExitMethod
    .endif
  .endif
  .if (ebx == 13 || ebx == 10 || ebx == 9) && !([xsi].dStyle & ES_READONLY)
    mov CHR ptr cBreak, 13
    mov CHR ptr cBreak[sizeof(CHR)], 10
    mov CHR ptr cBreak[2*sizeof(CHR)], 0
    .if ebx == 9
      mov CHR ptr cBreak, 9
      OCall xsi.ReplaceSel, addr cBreak, 1, TRUE        ;Last call, it can destroy the object
    .else
      OCall xsi.ReplaceSel, addr cBreak, 2, TRUE        ;Last call, it can destroy the object
    .endif
    xor eax, eax
  .else
    ACall xsi.OnChar, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnCharFrom
; Purpose:    Event procedure for EM_CHARFROMPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, position in client coordinates.
; Return:     eax = Character position (LOWORD) and line (HIWORD).

Method NeoMemo.OnCharFrom, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr Rct
  movsx ecx, lParam.DOUBLEWORD.LoWrd
  movsx edx, lParam.DOUBLEWORD.HiWrd
  mov eax, Rct.right
  sub eax, [xsi].dBarWidth
  .if SDWORD ptr ecx < 0 || SDWORD ptr edx < 0 || SDWORD ptr ecx >= eax || SDWORD ptr edx >= Rct.bottom
    mov eax, -1
    ExitMethod
  .endif
  mov ebx, [xsi].sdMouseY
  movsx eax, lParam.DOUBLEWORD.HiWrd
  mov [xsi].sdMouseY, eax
  movsx eax, lParam.DOUBLEWORD.LoWrd
  mov edi, $32($OCall(xsi.GetCharAt, eax))
  mov [xsi].sdMouseY, ebx
  OCall xsi.GetLineOf, edi
  shl eax, 16
  and edi, 0FFFFh
  or eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMemo.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Def:DEF_NEOCONTROL

  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  BitClr [xsi].dStyle, ES_PASSWORD
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  or eax, WS_CLIPCHILDREN
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov Def.dStyle, SBS_VERT
  OCall [xsi].ScrollBar::NeoScrollBar.Init, xsi, [xsi].hWnd, addr Def
  invoke ShowWindow, [xsi].ScrollBar.hWnd, SW_HIDE
  OCall xsi.Layout
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. In a dialog Enter belongs to the text with
;             ES_WANTRETURN or with Ctrl, Tab only with Ctrl.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> MSG or NULL.
; Return:     eax = DLGC_xxx.

Method NeoMemo.OnGetDlgCode, uses xbx, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov ebx, DLGC_WANTARROWS or DLGC_WANTCHARS or DLGC_HASSETSEL
  mov xdx, lParam
  .if xdx != NULL && [xdx].MSG.message == WM_KEYDOWN
    .if [xdx].MSG.wParam == VK_RETURN && ([xcx].dStyle & ES_WANTRETURN)
      or ebx, DLGC_WANTMESSAGE
    .elseif [xdx].MSG.wParam == VK_RETURN || [xdx].MSG.wParam == VK_TAB
      invoke GetKeyState, VK_CONTROL
      .if eax & 8000h
        or ebx, DLGC_WANTMESSAGE
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnGetThumb
; Purpose:    Event procedure for EM_GETTHUMB message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Position of the scrollbar.


Method NeoMemo.OnGetThumb,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dTopLine
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMemo.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dShift:DWORD, dCtrl:DWORD, dPageSize:DWORD, dLine:DWORD

  SetObject xsi
  invoke GetKeyState, VK_SHIFT
  and eax, 8000h
  mov dShift, eax
  invoke GetKeyState, VK_CONTROL
  and eax, 8000h
  mov dCtrl, eax
  mov dPageSize, $32($OCall(xsi.GetPageSize))
  mov dLine, $32($OCall(xsi.GetCaretLine))
  mov edi, DWORD ptr wParam
  .if edi == VK_UP
    mov ebx, dLine
    dec ebx
    OCall xsi.MoveCaret, ebx, dShift
  .elseif edi == VK_DOWN
    mov ebx, dLine
    inc ebx
    OCall xsi.MoveCaret, ebx, dShift
  .elseif edi == VK_PRIOR
    mov ebx, [xsi].dTopLine
    sub ebx, dPageSize
    OCall xsi.SetTopLine, ebx
    mov ebx, dLine
    sub ebx, dPageSize
    OCall xsi.MoveCaret, ebx, dShift
  .elseif edi == VK_NEXT
    mov ebx, [xsi].dTopLine
    add ebx, dPageSize
    OCall xsi.SetTopLine, ebx
    mov ebx, dLine
    add ebx, dPageSize
    OCall xsi.MoveCaret, ebx, dShift
  .elseif edi == VK_TAB && dCtrl != 0 && dShift == 0 && !([xsi].dStyle & ES_READONLY)
    ;Windows sends no WM_CHAR for Ctrl+Tab
    OCall xsi.ReplaceSel, $OfsCStr(9), 1, TRUE          ;Last call, it can destroy the object
  .elseif (edi == VK_HOME || edi == VK_END) && dCtrl == 0
    .if edi == VK_HOME
      mov ebx, $32($OCall(xsi.GetLineStart, dLine))
    .else
      mov ebx, $32($OCall(xsi.GetLineEnd, dLine))
    .endif
    mov eax, ebx
    .if dShift != 0
      mov eax, [xsi].dAnchor
    .endif
    OCall xsi.SetSel, eax, ebx
    .if edi == VK_END
      OCall xsi.GetLineOf, ebx
      .if eax != dLine                                  ;Wrapped line
        mov [xsi].dAtLineEnd, TRUE
        OCall xsi.UpdateCaret
      .endif
    .endif
  .else
    ACall xsi.OnKeyDown, wParam, lParam                 ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnLineCount
; Purpose:    Event procedure for EM_GETLINECOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of lines, also the wrapped ones.

Method NeoMemo.OnLineCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dLines
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnLineFirst
; Purpose:    Event procedure for EM_GETFIRSTVISIBLELINE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Line.

Method NeoMemo.OnLineFirst,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dTopLine
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnLineFrom
; Purpose:    Event procedure for EM_LINEFROMCHAR message.
; Arguments:  Arg1: First message parameter, character position. -1 = selection.
;             Arg2: Second message parameter.
; Return:     eax = Line.

Method NeoMemo.OnLineFrom, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dStart:DWORD, dEnd:DWORD

  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == -1
    OCall xsi.GetSel, addr dStart, addr dEnd
    mov eax, dStart
  .endif
  OCall xsi.GetLineOf, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnLineGet
; Purpose:    Event procedure for EM_GETLINE message.
; Arguments:  Arg1: First message parameter, line.
;             Arg2: Second message parameter, -> Buffer. Its first WORD is its size in characters.
; Return:     eax = Number of characters. There is no terminating zero.

Method NeoMemo.OnLineGet, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  mov ecx, DWORD ptr wParam
  .if ecx < [xsi].dLines && lParam != 0
    mov ebx, $32($OCall(xsi.GetLineStart, DWORD ptr wParam))
    OCall xsi.GetLineEnd, DWORD ptr wParam
    sub eax, ebx
    mov xcx, lParam
    movzx edi, WORD ptr [xcx]                           ;Size of the buffer
    .if edi > eax
      mov edi, eax
    .endif
    .if edi != 0
      mov xcx, [xsi].pText
      lea xdx, [xcx + sizeof(CHR)*xbx]
      mov ebx, edi
      shl ebx, sizeof(CHR) - 1
      invoke MemClone, lParam, xdx, ebx
    .endif
    mov eax, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnLineIndex
; Purpose:    Event procedure for EM_LINEINDEX message.
; Arguments:  Arg1: First message parameter, line. -1 = line with the caret.
;             Arg2: Second message parameter.
; Return:     eax = Character position, -1 = there is no such line.

Method NeoMemo.OnLineIndex, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == -1
    OCall xsi.GetCaretLine
  .endif
  .if eax < [xsi].dLines
    OCall xsi.GetLineStart, eax
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnLineLength
; Purpose:    Event procedure for EM_LINELENGTH message.
; Arguments:  Arg1: First message parameter, position of a character in the line. -1 = caret.
;             Arg2: Second message parameter.
; Return:     eax = Characters without the line break.

Method NeoMemo.OnLineLength, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dStart:DWORD, dEnd:DWORD

  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == -1                                         ;Without the selected characters
    OCall xsi.GetSel, addr dStart, addr dEnd
    mov ebx, $32($OCall(xsi.GetLineOf, dStart))
    mov edi, $32($OCall(xsi.GetLineStart, ebx))
    mov ebx, $32($OCall(xsi.GetLineOf, dEnd))
    OCall xsi.GetLineEnd, ebx
    sub eax, edi
    add eax, dStart
    sub eax, dEnd
    ExitMethod
  .endif
  mov ebx, $32($OCall(xsi.GetLineOf, eax))
  mov edi, $32($OCall(xsi.GetLineEnd, ebx))
  OCall xsi.GetLineStart, ebx
  sub edi, eax
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnLineScroll
; Purpose:    Event procedure for EM_LINESCROLL message.
; Arguments:  Arg1: First message parameter, not used.
;             Arg2: Second message parameter, number of lines.
; Return:     eax = TRUE.

Method NeoMemo.OnLineScroll,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.UserScroll, SDWORD ptr lParam               ;Last call, it can destroy the object
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMemo.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  sar eax, 16
  lea eax, [eax + 2*eax]                                ;3 lines
  add eax, [xsi].sdWheel
  cdq
  mov ecx, WHEEL_DELTA
  idiv ecx
  mov [xsi].sdWheel, edx
  neg eax
  OCall xsi.UserScroll, eax                             ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnPosFrom
; Purpose:    Event procedure for EM_POSFROMCHAR message.
; Arguments:  Arg1: First message parameter, character position.
;             Arg2: Second message parameter.
; Return:     eax = X (LOWORD) and y position (HIWORD) in client coordinates.

Method NeoMemo.OnPosFrom, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  mov eax, -1
  mov ecx, DWORD ptr wParam
  .if ecx < [xsi].dLength
    OCall xsi.GetTextRect, addr Rct
    mov ebx, $32($OCall(xsi.GetLineOf, DWORD ptr wParam))
    OCall xsi.GetLineX, ebx, DWORD ptr wParam
    sub eax, [xsi].sdScroll
    add eax, Rct.left
    movzx ecx, ax
    mov eax, ebx
    sub eax, [xsi].dTopLine
    imul eax, [xsi].dLineHeight
    add eax, Rct.top
    shl eax, 16
    or eax, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnSetRect
; Purpose:    Event procedure for EM_SETRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoMemo.OnSetRect, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  mov [xsi].dUserRect, FALSE
  mov xbx, lParam
  .if xbx != NULL
    invoke GetClientRect, [xsi].hWnd, addr Rct
    m2m [xsi].UserSize.x, Rct.right, eax
    m2m [xsi].UserSize.y, Rct.bottom, eax
    OCall xsi.Scale, NEO_EDIT_RING + 1
    mov edi, eax
    CloneRect [xsi].UserRect, RECT ptr [xbx], xax
    .if wParam == 1                                     ;Relative to the normal area
      OCall xsi.GetTextRect, addr Rct
      mov eax, Rct.left
      add [xsi].UserRect.left, eax
      mov eax, Rct.top
      add [xsi].UserRect.top, eax
      mov eax, Rct.right
      add eax, [xsi].dBarWidth
      add [xsi].UserRect.right, eax
      mov eax, Rct.bottom
      add [xsi].UserRect.bottom, eax
    .endif
    ;Not on the frame
    sMax [xsi].UserRect.left, edi, eax
    mov [xsi].UserRect.left, eax
    sMax [xsi].UserRect.top, edi, eax
    mov [xsi].UserRect.top, eax
    mov ecx, [xsi].UserSize.x
    sub ecx, edi
    sMin ecx, [xsi].UserRect.right, ecx
    mov [xsi].UserRect.right, ecx
    mov ecx, [xsi].UserSize.y
    sub ecx, edi
    sMin ecx, [xsi].UserRect.bottom, ecx
    mov [xsi].UserRect.bottom, ecx
    mov eax, [xsi].UserRect.left
    .if SDWORD ptr eax < [xsi].UserRect.right && SDWORD ptr ecx > [xsi].UserRect.top
      mov [xsi].dUserRect, TRUE
    .endif
  .endif
  OCall xsi.Layout
  OCall xsi.UpdateCaret
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnSetRectNp
; Purpose:    Event procedure for EM_SETRECTNP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoMemo.OnSetRectNp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.OnSetRect, wParam, lParam                   ;It is painted later in any case
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnSetTabs
; Purpose:    Event procedure for EM_SETTABSTOPS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.


Method NeoMemo.OnSetTabs, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  uMin ebx, NEO_MEMO_TABS, ebx
  .if lParam == 0
    xor ebx, ebx
  .endif
  mov [xsi].dTabStops, ebx
  .if ebx != 0
    shl ebx, 2
    invoke MemClone, addr [xsi].sdTabUnits, lParam, ebx
  .endif
  OCall xsi.Layout
  OCall xsi.UpdateCaret
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnTimer
; Purpose:    Event procedure for WM_TIMER message. The mouse is outside while it selects.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMemo.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dPressedPart == NEO_PART_NONE
    invoke KillTimer, [xsi].hWnd, NEO_MEMO_TIMER_ID
  .else
    OCall xsi.PartDrag, [xsi].sdMouseX, [xsi].sdMouseY
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.OnVScroll
; Purpose:    Event procedure for WM_VSCROLL and EM_SCROLL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Lines (LOWORD), HIWORD = TRUE.

Method NeoMemo.OnVScroll, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local ScrInfo:SCROLLINFO

  SetObject xsi
  xor ebx, ebx
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax == SB_LINEUP
    dec ebx
  .elseif eax == SB_LINEDOWN
    inc ebx
  .elseif eax == SB_PAGEUP
    OCall xsi.GetPageSize
    sub ebx, eax
  .elseif eax == SB_PAGEDOWN
    OCall xsi.GetPageSize
    add ebx, eax
  .elseif eax == SB_THUMBTRACK || eax == SB_THUMBPOSITION
    mov ScrInfo.cbSize, sizeof(SCROLLINFO)
    mov ScrInfo.fMask, SIF_TRACKPOS
    invoke GetScrollInfo, [xsi].ScrollBar.hWnd, SB_CTL, addr ScrInfo
    mov ebx, ScrInfo.nTrackPos
    sub ebx, [xsi].dTopLine
  .endif
  OCall xsi.UserScroll, ebx                             ;Last call, it can destroy the object
  and eax, 0FFFFh
  or eax, 10000h
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.PaintText
; Purpose:    Paint the visible lines and their selection.
; Arguments:  Arg1: NTC_xxx of the text.
; Return:     Nothing.

Method NeoMemo.PaintText, uses xbx xdi xsi, dClrText:DWORD
  local Area:RECT, Rct:RECT, hPrevFont:HFONT, dLine:DWORD, dStart:DWORD, dEnd:DWORD, dFrom:DWORD
  local dTo:DWORD, dCount:DWORD, sdX:SDWORD, sdY:SDWORD, dClrSel:DWORD, dSelected:DWORD

  SetObject xsi
  OCall xsi.GetTextRect, addr Area
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  invoke SaveDC, [xsi].Canvas.hDC
  OCall xsi.Scale, 1                                    ;The caret after the last character
  add eax, Area.right
  mov Rct.right, eax
  invoke IntersectClipRect, [xsi].Canvas.hDC, Area.left, Area.top, Rct.right, Area.bottom
  mov eax, Area.left
  sub eax, [xsi].sdScroll
  mov sdX, eax
  m2m sdY, Area.top, eax

  .if [xsi].dLength == 0
    .if [xsi].pCue != NULL
      OCall xsi.GetColor, NTC_TEXT_DISABLED
      invoke SetTextColor, [xsi].Canvas.hDC, eax
      invoke DrawText, [xsi].Canvas.hDC, [xsi].pCue, -1, addr Area, \
                       DT_LEFT or DT_WORDBREAK or DT_NOPREFIX
    .endif
  .else
    mov dClrText, $32($OCall(xsi.GetColor, dClrText))
    mov dClrSel, $32($OCall(xsi.GetColor, NTC_ACCENT_TEXT))
    OCall xsi.GetSel, addr dStart, addr dEnd
    m2m dLine, [xsi].dTopLine, eax
    .while TRUE
      mov eax, dLine
      .break .if eax >= [xsi].dLines
      mov eax, sdY
      .break .if SDWORD ptr eax >= Area.bottom
      mov ebx, $32($OCall(xsi.GetLineStart, dLine))
      OCall xsi.GetLineEnd, dLine
      sub eax, ebx
      mov dCount, eax
      mov xcx, [xsi].pText
      lea xdi, [xcx + sizeof(CHR)*xbx]
      .if dCount != 0
        invoke SetTextColor, [xsi].Canvas.hDC, dClrText
        invoke TabbedTextOut, [xsi].Canvas.hDC, sdX, sdY, xdi, dCount, [xsi].dTabStops, \
                              addr [xsi].sdTabPixels, sdX
      .endif

      ;Selection: the same text again in other colors, only visible inside of the selection
      .if [xsi].dCtlState & NEOS_FOCUSED
        mov eax, dStart
        .if eax < ebx
          mov eax, ebx
        .endif
        mov dFrom, eax
        m2z dSelected
        mov eax, dLine
        inc eax
        OCall xsi.GetLineStart, eax                     ;Start of the next line
        mov ecx, dEnd
        .if ecx > eax
          mov ecx, eax
        .endif
        mov dTo, ecx
        mov eax, dFrom
        .if eax < ecx
          mov Rct.left, $32($OCall(xsi.GetLineX, dLine, dFrom))
          mov ecx, dCount
          add ecx, ebx                                  ;End without the line break
          .if dTo > ecx
            mov dTo, ecx
            mov dSelected, TRUE                         ;Show the line break as a small box
          .endif
          mov Rct.right, $32($OCall(xsi.GetLineX, dLine, dTo))
          .if dSelected != FALSE
            OCall xsi.Scale, 5
            add Rct.right, eax
          .endif
          mov eax, sdX
          add Rct.left, eax
          add Rct.right, eax
          m2m Rct.top, sdY, eax
          add eax, [xsi].dLineHeight
          mov Rct.bottom, eax
          sMin eax, Area.bottom, eax
          mov Rct.bottom, eax
          mov eax, Rct.left
          sMax eax, Area.left, eax
          mov Rct.left, eax
          mov eax, Rct.right
          sMin eax, Area.right, eax
          mov Rct.right, eax
          .if SDWORD ptr eax > Rct.left
            invoke GdiFlush
            OCall xsi.GetColor, NTC_ACCENT
            OCall xsi.FillBox, addr Rct, 0, eax
            .if dCount != 0
              invoke SaveDC, [xsi].Canvas.hDC
              invoke IntersectClipRect, [xsi].Canvas.hDC, Rct.left, Rct.top, Rct.right, Rct.bottom
              invoke SetTextColor, [xsi].Canvas.hDC, dClrSel
              invoke TabbedTextOut, [xsi].Canvas.hDC, sdX, sdY, xdi, dCount, [xsi].dTabStops, \
                                    addr [xsi].sdTabPixels, sdX
              invoke RestoreDC, [xsi].Canvas.hDC, -1
            .endif
          .endif
        .endif
      .endif
      mov eax, [xsi].dLineHeight
      add sdY, eax
      inc dLine
    .endw
  .endif
  invoke RestoreDC, [xsi].Canvas.hDC, -1
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.PartDrag
; Purpose:    The mouse moves the end of the selection, a finger scrolls.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoMemo.PartDrag, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  m2m [xsi].sdMouseX, sdX, eax
  m2m [xsi].sdMouseY, sdY, eax
  OCall xsi.IsTouchInput
  .if eax != FALSE
    .if [xsi].dLineHeight != 0
      mov eax, sdY
      sub eax, [xsi].sdDragY                            ;Way of the finger
      cdq
      idiv [xsi].dLineHeight
      mov ebx, [xsi].dDragTop
      sub ebx, eax
      OCall xsi.SetTopLine, ebx
    .endif
  .else
    ACall xsi.PartDrag, sdX, sdY
    ;Outside of the text it scrolls, also if the mouse doesn't move
    OCall xsi.GetTextRect, addr Rct
    mov eax, sdY
    .if SDWORD ptr eax < Rct.top || SDWORD ptr eax >= Rct.bottom
      invoke SetTimer, [xsi].hWnd, NEO_MEMO_TIMER_ID, NEO_MEMO_TIMER, NULL
    .else
      invoke KillTimer, [xsi].hWnd, NEO_MEMO_TIMER_ID
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.PartPress
; Purpose:    Set the caret. 2 clicks select a word, 3 clicks a paragraph.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoMemo.PartPress, uses xbx xdi xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov eax, sdY
  sub eax, [xsi].sdMouseY
  .if SDWORD ptr eax > 4 || SDWORD ptr eax < -4
    m2z [xsi].dClickCount                               ;Another line
  .endif
  m2m [xsi].sdMouseY, sdY, eax
  mov [xsi].sdDragY, eax
  m2m [xsi].dDragTop, [xsi].dTopLine, eax
  ACall xsi.PartPress, dPart, sdX, sdY
  .if [xsi].dClickCount >= 3
    mov ebx, [xsi].dWordStart
    mov xdi, [xsi].pText
    .while ebx != 0 && CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)] != 10 && CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)] != 13
      dec ebx
    .endw
    mov ecx, [xsi].dWordStart
    .while ecx < [xsi].dLength && CHR ptr [xdi + sizeof(CHR)*xcx] != 10 && CHR ptr [xdi + sizeof(CHR)*xcx] != 13
      inc ecx
    .endw
    mov eax, ecx
    OCall xsi.SetSel, ebx, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.PasteText
; Purpose:    Insert the text of the clipboard.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.PasteText, uses xbx xdi xsi
  local hData:HANDLE, pCopy:PSTRING, dCount:DWORD, dPrev:DWORD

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
          mov ebx, $32($invoke(StrLength, xdi))
          lea eax, [2*sizeof(CHR)*ebx + 2*sizeof(CHR)]
          MemAlloc eax, MEM_INIT_ZERO                   ;Each character can be a line break
          mov pCopy, xax
          .if xax != NULL
            mov xcx, xax
            m2z dPrev
            .while ebx != 0
              movzx eax, CHR ptr [xdi]
              add xdi, sizeof(CHR)
              dec ebx
              mov edx, dPrev
              mov dPrev, eax
              .if eax == 10 && edx == 13
                .continue                               ;Already done
              .elseif eax == 10 || eax == 13            ;Any line break => CR LF
                mov CHR ptr [xcx], 13
                add xcx, sizeof(CHR)
                inc dCount
                mov eax, 10
              .elseif [xsi].dStyle & ES_NUMBER
                .if eax < '0' || eax > '9'
                  .continue
                .endif
              .elseif eax < ' ' && eax != 9
                .continue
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
; Method:     NeoMemo.PlaceCaret
; Purpose:    Place the caret. It isn't scrolled into the view.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.PlaceCaret, uses xbx xdi xsi
  local Rct:RECT, dLine:DWORD

  SetObject xsi
  .if ([xsi].dCtlState & NEOS_FOCUSED) && [xsi].dLines != 0
    OCall xsi.GetTextRect, addr Rct
    mov dLine, $32($OCall(xsi.GetCaretLine))
    mov ebx, $32($OCall(xsi.GetLineX, dLine, [xsi].dCaret))
    sub ebx, [xsi].sdScroll
    add ebx, Rct.left
    sMin ebx, Rct.right, ebx
    mov eax, dLine
    sub eax, [xsi].dTopLine
    imul eax, [xsi].dLineHeight
    add eax, Rct.top
    mov edi, eax
    add eax, [xsi].dLineHeight
    .if SDWORD ptr edi < Rct.top || SDWORD ptr ebx < Rct.left || SDWORD ptr eax > Rct.bottom
      mov edi, -10000                                   ;Not visible
    .endif
    OCall xsi.Scale, 1
    invoke CreateCaret, [xsi].hWnd, 0, eax, [xsi].dLineHeight
    invoke SetCaretPos, ebx, edi
    invoke ShowCaret, [xsi].hWnd
    BitSet [xsi].dEditState, NES_CARET
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.SetPassword
; Purpose:    There is no password with more than one line.
; Arguments:  Arg1: Not used.
; Return:     Nothing.


Method NeoMemo.SetPassword,, dChar:DWORD
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.SetSel
; Purpose:    Select a part of the text and show the caret.
; Arguments:  Arg1: Character position where the selection starts.
;             Arg2: Character position of the caret. -1 = end of the text.
; Return:     Nothing.

Method NeoMemo.SetSel,, dStart:DWORD, dEnd:DWORD
  SetObject xcx
  m2z [xcx].dAtLineEnd
  mov [xcx].sdGoalX, -1
  ACall xcx.SetSel, dStart, dEnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.SetTopLine
; Purpose:    Scroll the text.
; Arguments:  Arg1: Line that will be the first visible one.
; Return:     Nothing.

Method NeoMemo.SetTopLine, uses xbx xsi, sdLine:SDWORD
  SetObject xsi
  OCall xsi.GetPageSize
  mov ebx, [xsi].dLines
  sub ebx, eax
  mov eax, sdLine
  sMin eax, ebx, eax
  sMax eax, 0, eax
  mov [xsi].dTopLine, eax
  .if [xsi].dBarWidth != 0
    OCall [xsi].ScrollBar::NeoScrollBar.SetPos, eax
  .endif
  OCall xsi.PlaceCaret
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.UpdateCaret
; Purpose:    Scroll the caret into the view and place it.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.UpdateCaret, uses xbx xdi xsi
  local Rct:RECT, sdWidth:SDWORD

  SetObject xsi
  .if [xsi].dLines != 0
    OCall xsi.GetTextRect, addr Rct
    mov eax, Rct.right
    sub eax, Rct.left
    mov sdWidth, eax
    mov edi, $32($OCall(xsi.GetCaretLine))
    ;Left and right
    OCall xsi.IsWrapped
    .if eax != FALSE
      m2z [xsi].sdScroll
    .elseif SDWORD ptr sdWidth > 0
      mov ebx, $32($OCall(xsi.GetLineX, edi, [xsi].dCaret))
      mov ecx, sdWidth
      shr ecx, 2                                        ;Show some text beside the caret too
      mov eax, ebx
      sub eax, [xsi].sdScroll
      .if SDWORD ptr eax < 0
        sub ebx, ecx
        sMax ebx, 0, ebx
        mov [xsi].sdScroll, ebx
      .elseif SDWORD ptr eax > sdWidth
        sub ebx, sdWidth
        add ebx, ecx
        mov [xsi].sdScroll, ebx
      .endif
    .endif
    ;Up and down
    OCall xsi.GetPageSize
    mov ebx, [xsi].dTopLine
    .if edi < ebx
      mov ebx, edi
    .else
      add ebx, eax
      .if edi >= ebx
        mov ebx, edi
        inc ebx
        sub ebx, eax
      .else
        mov ebx, [xsi].dTopLine
      .endif
    .endif
    OCall xsi.SetTopLine, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.UpdateLines
; Purpose:    The text or the size has changed: calculate the lines and arrange the scrollbar.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.UpdateLines, uses xbx xsi
  local Rct:RECT, BarSize:POINT, ScrInfo:SCROLLINFO, sdPosX:SDWORD, sdHeight:SDWORD

  SetObject xsi
  OCall xsi.MeasureTabs
  .if [xsi].ScrollBar.hWnd == 0
    OCall xsi.BreakLines
  .else
    OCall [xsi].ScrollBar::NeoScrollBar.GetIdealSize, addr BarSize
    .if [xsi].dBarWidth != 0
      m2m [xsi].dBarWidth, BarSize.x, eax
    .endif
    OCall xsi.BreakLines
    OCall xsi.GetPageSize
    .if eax < [xsi].dLines
      .if [xsi].dBarWidth == 0
        m2m [xsi].dBarWidth, BarSize.x, eax
        OCall xsi.BreakLines
      .endif
    .elseif [xsi].dBarWidth != 0
      m2z [xsi].dBarWidth
      OCall xsi.BreakLines
    .endif
    .if [xsi].dBarWidth != 0
      invoke GetClientRect, [xsi].hWnd, addr Rct
      mov ebx, $32($OCall(xsi.Scale, NEO_EDIT_RING + 1))
      mov eax, Rct.right
      sub eax, ebx
      sub eax, BarSize.x
      mov sdPosX, eax
      mov eax, Rct.bottom
      sub eax, ebx
      sub eax, ebx
      sMax eax, 0, eax
      mov sdHeight, eax
      invoke SetWindowPos, [xsi].ScrollBar.hWnd, NULL, sdPosX, ebx, BarSize.x, sdHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
      mov ScrInfo.nPage, $32($OCall(xsi.GetPageSize))
      mov ScrInfo.cbSize, sizeof(SCROLLINFO)
      mov ScrInfo.fMask, SIF_RANGE or SIF_PAGE
      m2z ScrInfo.nMin
      mov eax, [xsi].dLines
      dec eax
      mov ScrInfo.nMax, eax
      invoke SetScrollInfo, [xsi].ScrollBar.hWnd, SB_CTL, addr ScrInfo, TRUE
    .else
      invoke ShowWindow, [xsi].ScrollBar.hWnd, SW_HIDE
    .endif
    OCall xsi.SetTopLine, [xsi].dTopLine
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.UserScroll
; Purpose:    The user scrolls the text. The parent gets EN_VSCROLL.
; Arguments:  Arg1: Number of lines, positive = down.
; Return:     eax = Lines that were scrolled.

Method NeoMemo.UserScroll, uses xbx xsi, sdLines:SDWORD
  SetObject xsi
  mov ebx, [xsi].dTopLine
  mov eax, sdLines
  add eax, ebx
  OCall xsi.SetTopLine, eax
  sub ebx, [xsi].dTopLine
  neg ebx
  .if ebx != 0
    OCall xsi.SendCommand, EN_VSCROLL                   ;Last call, it can destroy the object
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoMemo.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoMemoClass, $MethodAddr(NeoMemo.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMemo.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoMemo.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoMemoID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
