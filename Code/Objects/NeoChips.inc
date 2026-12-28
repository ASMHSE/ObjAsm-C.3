; ==================================================================================================
; Title:      NeoChips.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoChips objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoChipsClass, "OAC_NeoChips"
else
  externdef szNeoChipsClass:CHR                         ;Defined in the object library
endif

DEF_NEOCHIPS          textequ <DEF_NEOCONTROL>

;Styles, besides NSES_PREFIX and ES_READONLY
NCHS_SEMICOLON        equ   2                           ;Only ; separates, a chip can contain a comma
NCHS_DUPLICATES       equ   4                           ;The same text can be there several times
NCHS_LISTONLY         equ   40h                         ;Only the texts of NSEM_ADD are allowed

;Messages, besides those of NeoSuggestEdit
NCHM_ADD              equ   WM_USER + 260               ;lParam -> text. Return: index or NEO_NOITEM
NCHM_DELETE           equ   WM_USER + 261               ;wParam = index. Return: number of chips
NCHM_RESET            equ   WM_USER + 262               ;Remove all chips and the text
NCHM_GETCOUNT         equ   WM_USER + 263
NCHM_GETTEXT          equ   WM_USER + 264               ;wParam = index, lParam -> CHR[NEO_TEXT_MAX].
                                                        ;  Return: length

;Notifications
NCHN_CHANGE           equ   3                           ;WM_COMMAND: the user has added or removed a chip
NCHN_ADDING           equ   -2810                       ;WM_NOTIFY, NEO_CHIP_ADDING. Return TRUE to
                                                        ;  refuse the text

ifndef NEO_TEXT_MAX
NEO_TEXT_MAX          equ   260                         ;Same as in NeoScrollView
endif

NEO_CHIP_ADDING struct
  Hdr         NMHDR     {}
  pText       PSTRING   ?                               ;-> Text, it can't be changed
NEO_CHIP_ADDING ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoChips
; Purpose:    Implement an input field that makes a chip with an X of each entry, e.g. for keywords
;             or receivers.
; Notes:      - It is a NeoSuggestEdit: NSEM_ADD adds a text that is suggested while the user is
;             typing.
;             - Enter, a comma, a semicolon or leaving the field makes a chip of the text. A pasted
;             list makes several.
;             - The window text is the whole list, separated by "; ". WM_SETTEXT sets the chips.
;             The messages EM_xxx
;               belong to the text that is being typed.
;             - The parent gets NCHN_CHANGE. NCHN_ADDING asks it before a chip is added.
;             - If there is not enough room, the chips go to the next row. More rows than visible
;             are scrolled with
;               the wheel.
;             - Keyboard: Left or Backspace before the text goes to the last chip, Left and Right
;             go on, Del and
;               Backspace remove it, F2 changes it. A double click changes it too.
;             - EM_SETCUEBANNER sets a hint that is visible without chips.
;             - Dialog resource: CONTROL "red; green", ID, "OAC_NeoChips", WS_TABSTOP, x, y, w, h

Object NeoChips, NeoChipsID, NeoSuggestEdit
  RedefineMethod    Done
  RedefineMethod    GetTextRect,    PRECT
  RedefineMethod    Layout
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnChar,         WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM
  RedefineMethod    OnGetText,      WPARAM, LPARAM
  RedefineMethod    OnGetTextLen,   WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM
  RedefineMethod    OnMouseWheel,   WPARAM, LPARAM
  RedefineMethod    OnSetCursor,    WPARAM, LPARAM
  RedefineMethod    OnSetFocus,     WPARAM, LPARAM
  RedefineMethod    OnSetFont,      WPARAM, LPARAM
  RedefineMethod    OnSetText,      WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    PasteText
  RedefineMethod    SendCommand,    DWORD
  RedefineMethod    Startup
  RedefineMethod    UpdateCaret
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     AddChip,        PSTRING, DWORD
  VirtualMethod     AddList,        PSTRING, DWORD, PSTRING
  VirtualMethod     Arrange
  VirtualMethod     Commit
  VirtualMethod     DeleteChip,     DWORD
  VirtualMethod     EditChip,       DWORD
  VirtualMethod     FindChip,       PSTRING
  VirtualMethod     GetChipHeight
  VirtualMethod     GetChipRect,    DWORD, PRECT
  VirtualMethod     GetList,        PSTRING, DWORD
  VirtualMethod     GetRowRect,     DWORD, PRECT
  VirtualMethod     IsSeparator,    DWORD
  VirtualMethod     SelectChip,     DWORD
  VirtualMethod     ShowRow,        DWORD

  VirtualEvent      OnChipAdd,      NCHM_ADD
  VirtualEvent      OnChipCount,    NCHM_GETCOUNT
  VirtualEvent      OnChipDelete,   NCHM_DELETE
  VirtualEvent      OnChipReset,    NCHM_RESET
  VirtualEvent      OnChipText,     NCHM_GETTEXT

  Embed             Chips,          DataCollection      ;NEO_ITEM, dState = row
  DefineVariable    dChip,          DWORD,      NEO_NOITEM ;Chip with the keyboard
  DefineVariable    dChipHeight,    DWORD,      0       ;Used by the last Arrange
  DefineVariable    sdTextX,        SDWORD,     0       ;Left side of the text field
  DefineVariable    dTextRow,       DWORD,      0       ;It is always in the last row
  DefineVariable    dTopRow,        DWORD,      0       ;First visible row
  DefineVariable    dVisible,       DWORD,      1       ;Number of visible rows
  DefineVariable    sdWheel,        SDWORD,     0       ;Rest of the wheel movement

  RedefineVariable  pClassName,     offset szNeoChipsClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NCH_HEIGHT            equ   22                          ;Metrics at 96 DPI
NCH_HEIGHT_TOUCH      equ   34
NCH_GAP               equ   4                           ;Between chips and rows
NCH_PADDING           equ   8                           ;Before the text
NCH_CLOSE             equ   22                          ;Width of the X
NCH_CLOSE_TOUCH       equ   32
NCH_FIELD             equ   70                          ;Smallest width of the text field
NCH_PART_CHIP         equ   1000h                       ;Part of a chip - index
NCH_PART_CLOSE        equ   2000h                       ;Part of the X of a chip - index

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.AddChip
; Purpose:    Add a chip at the end.
; Arguments:  Arg1: -> Text, spaces at both ends are removed.
;             Arg2: TRUE = it comes from the user, the parent is asked.
; Return:     eax = Index, or NEO_NOITEM if the text was refused.

Method NeoChips.AddChip, uses xbx xdi xsi, pString:PSTRING, dUser:DWORD
  local cText[NEO_TEXT_MAX]:CHR, Adding:NEO_CHIP_ADDING

  SetObject xsi
  mov xbx, pString
  .while CHR ptr [xbx] == ' '
    add xbx, sizeof(CHR)
  .endw
  invoke StrCCopy, addr cText, xbx, NEO_TEXT_MAX - 1
  mov ebx, $32($invoke(StrLength, addr cText))
  lea xdi, cText
  .while ebx != 0 && CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)] == ' '
    dec ebx
    mov CHR ptr [xdi + sizeof(CHR)*xbx], 0
  .endw
  .if ebx == 0
    mov eax, NEO_NOITEM
    ExitMethod
  .endif

  .if [xsi].dStyle & NCHS_LISTONLY
    ;Take the spelling of the list
    .ColForEach [xsi].Texts, ebx
      mov xdi, xax
      invoke CompareString, LOCALE_USER_DEFAULT, NORM_IGNORECASE, xdi, -1, addr cText, -1
      .if eax == CSTR_EQUAL
        invoke StrCCopy, addr cText, xdi, NEO_TEXT_MAX - 1
        mov ebx, -1
        .break
      .endif
    .ColNext
    .if ebx != -1 && dUser != FALSE
      mov eax, NEO_NOITEM
      ExitMethod
    .endif
  .endif
  .if !([xsi].dStyle & NCHS_DUPLICATES)
    OCall xsi.FindChip, addr cText
    .if eax != NEO_NOITEM
      ExitMethod                                        ;It is already there
    .endif
  .endif
  .if dUser != FALSE
    mov xbx, [xsi].hWnd
    lea xax, cText
    mov Adding.pText, xax
    mov edi, $32($OCall(xsi.SendNotify, addr Adding, NCHN_ADDING))
    invoke IsWindow, xbx                                ;The parent can destroy the object
    .if eax == FALSE || edi != FALSE
      mov eax, NEO_NOITEM
      ExitMethod
    .endif
  .endif

  mov ebx, $32($invoke(StrSize, addr cText))
  lea edi, [ebx + sizeof(NEO_ITEM)]
  MemAlloc edi, MEM_INIT_ZERO
  .if xax != NULL
    mov xdi, xax
    invoke StrCopy, addr [xdi + sizeof(NEO_ITEM)], addr cText
    OCall [xsi].Chips::DataCollection.Insert, xdi
    mov eax, [xsi].Chips.dCount
    dec eax
  .else
    mov eax, NEO_NOITEM
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.AddList
; Purpose:    Add a chip for each text of a list.
; Arguments:  Arg1: -> Texts with separators.
;             Arg2: TRUE = it comes from the user.
;             Arg3: -> CHR[NEO_TEXT_MAX] for the last text that was refused, or NULL.
; Return:     eax = Number of new chips.

Method NeoChips.AddList, uses xbx xdi xsi, pList:PSTRING, dUser:DWORD, pRefused:PSTRING
  local cText[NEO_TEXT_MAX]:CHR, dCount:DWORD, dChar:DWORD, dBefore:DWORD, dLong:DWORD, hOwn:HWND

  SetObject xsi
  m2z dCount
  m2m hOwn, [xsi].hWnd, xax
  mov xbx, pList
  .if xbx != NULL
    .repeat
      ;Next text
      lea xdi, cText
      xor edx, edx
      m2z dLong
      .while TRUE
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          movzx eax, CHRW ptr [xbx]
        else
          movzx eax, CHRA ptr [xbx]
        endif
        add xbx, sizeof(CHR)
        mov dChar, eax
        .break .if eax == 0
        .break .if eax < ' ' || eax == ';'
        .if eax == ',' && !([xsi].dStyle & NCHS_SEMICOLON)
          .break
        .endif
        .if edx < NEO_TEXT_MAX - 1
          if TARGET_STR_TYPE eq STR_TYPE_WIDE
            mov CHRW ptr [xdi], ax
          else
            mov CHRA ptr [xdi], al
          endif
          add xdi, sizeof(CHR)
          inc edx
        .else
          inc dLong
        .endif
      .endw
      mov CHR ptr [xdi], 0
      ;Only blanks: no entry
      lea xdi, cText
      .while CHR ptr [xdi] == ' '
        add xdi, sizeof(CHR)
      .endw
      .if CHR ptr [xdi] == 0
        mov cText[0], 0
      .endif
      .if dLong != 0 && pRefused != NULL
        invoke StrCopy, pRefused, addr cText            ;Too long, the user sees what is left of it
      .elseif cText[0] != 0
        m2m dBefore, [xsi].Chips.dCount, eax
        OCall xsi.AddChip, addr cText, dUser
        mov edi, eax
        invoke IsWindow, hOwn
        .break .if eax == FALSE
        mov eax, [xsi].Chips.dCount
        .if eax != dBefore
          inc dCount
        .elseif edi == NEO_NOITEM && pRefused != NULL
          invoke StrCopy, pRefused, addr cText
        .endif
      .endif
    .until dChar == 0
  .endif
  mov eax, dCount
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.Arrange
; Purpose:    Find the place of each chip and of the text field.
; Arguments:  None.
; Return:     Nothing.

Method NeoChips.Arrange, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, Rct:RECT, dIndex:DWORD, dRow:DWORD, sdX:SDWORD
  local sdExtra:SDWORD, sdGap:SDWORD, dLength:DWORD, sdField:SDWORD

  SetObject xsi
  mov [xsi].dChipHeight, $32($OCall(xsi.GetChipHeight))
  OCall xsi.GetRowRect, 0, addr Rct
  mov sdGap, $32($OCall(xsi.Scale, NCH_GAP))
  mov sdField, $32($OCall(xsi.Scale, NCH_FIELD))
  mov eax, NCH_PADDING + NCH_CLOSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NCH_PADDING + NCH_CLOSE_TOUCH
  .endif
  OCall xsi.Scale, eax
  add eax, 4                                            ;Borders and rounding
  mov sdExtra, eax

  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  m2z dRow
  m2m sdX, Rct.left, eax
  .ColForEach [xsi].Chips, dIndex
    mov xbx, xax
    lea xdi, [xbx + sizeof(NEO_ITEM)]
    mov dLength, $32($invoke(StrLength, xdi))
    invoke GetTextExtentPoint32, hDC, xdi, dLength, addr TextSize
    mov eax, TextSize.x
    add eax, sdExtra
    mov ecx, Rct.right
    sub ecx, Rct.left
    sMin eax, ecx, eax
    mov [xbx].NEO_ITEM.sdSize, eax
    add eax, sdX
    mov ecx, sdX
    .if SDWORD ptr eax > Rct.right && SDWORD ptr ecx > Rct.left
      inc dRow
      m2m sdX, Rct.left, eax
    .endif
    m2m [xbx].NEO_ITEM.sdPos, sdX, eax
    add eax, [xbx].NEO_ITEM.sdSize
    add eax, sdGap
    mov sdX, eax
    m2m [xbx].NEO_ITEM.dState, dRow, eax
  .ColNext
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC

  ;Text field
  mov eax, Rct.right
  sub eax, sdX
  mov ecx, sdX
  .if SDWORD ptr eax < sdField && SDWORD ptr ecx > Rct.left
    inc dRow
    m2m sdX, Rct.left, eax
  .endif
  m2m [xsi].sdTextX, sdX, eax
  m2m [xsi].dTextRow, dRow, eax

  ;Visible rows
  invoke GetClientRect, [xsi].hWnd, addr Rct
  OCall xsi.Scale, 2*(NEO_EDIT_RING + 2)
  mov ebx, Rct.bottom
  sub ebx, eax
  mov eax, sdGap
  add ebx, eax
  mov ecx, [xsi].dChipHeight
  add ecx, eax
  mov eax, ebx
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  xor edx, edx
  div ecx
  .if eax == 0
    inc eax
  .endif
  mov [xsi].dVisible, eax
  OCall xsi.ShowRow, [xsi].dTopRow
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.Commit
; Purpose:    Make chips of the typed text.
; Arguments:  None.
; Return:     Nothing.

Method NeoChips.Commit, uses xbx xsi
  local cRefused[NEO_TEXT_MAX]:CHR, pCopy:PSTRING, hOwn:HWND

  SetObject xsi
  .if [xsi].dLength == 0 || ([xsi].dStyle & ES_READONLY)
    ExitMethod
  .endif
  m2m hOwn, [xsi].hWnd, xax
  mov cRefused[0], 0
  OCall xsi.CloseUp
  mov pCopy, $invoke(StrNew, [xsi].pText)
  .if xax != NULL
    OCall xsi.AddList, pCopy, TRUE, addr cRefused
    mov ebx, eax
    invoke StrDispose, pCopy
    invoke IsWindow, hOwn                               ;The parent can destroy the object
    .if eax == FALSE
      ExitMethod
    .endif
    OCall xsi.PutText, addr cRefused                    ;The user can correct it
    invoke IsWindow, hOwn
    .if eax == FALSE
      ExitMethod
    .endif
    .if cRefused[0] != 0
      invoke MessageBeep, MB_OK
    .endif
    OCall xsi.Arrange
    OCall xsi.ShowRow, [xsi].dTextRow
    OCall xsi.UpdateCaret
    .if ebx != 0
      OCall xsi.NotifyAccess
      OCall xsi.SendCommand, NCHN_CHANGE                ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.DeleteChip
; Purpose:    The user removes a chip.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoChips.DeleteChip, uses xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].Chips.dCount && !([xsi].dStyle & ES_READONLY)
    OCall [xsi].Chips::DataCollection.DisposeAt, eax
    mov eax, [xsi].dChip
    .if eax != NEO_NOITEM && eax >= [xsi].Chips.dCount
      dec [xsi].dChip                                   ;0 becomes NEO_NOITEM
    .endif
    OCall xsi.Arrange
    OCall xsi.UpdateCaret
    OCall xsi.NotifyAccess
    OCall xsi.SendCommand, NCHN_CHANGE                  ;Last call, it can destroy the object
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoChips.Done, uses xsi
  SetObject xsi
  OCall [xsi].Chips::DataCollection.Done
  ACall xsi.Done
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.EditChip
; Purpose:    Put the text of a chip into the text field and remove the chip.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoChips.EditChip, uses xbx xsi, dIndex:DWORD
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].Chips.dCount && !([xsi].dStyle & ES_READONLY)
    OCall [xsi].Chips::DataCollection.ItemAt, eax
    invoke StrCCopy, addr cText, addr [xax + sizeof(NEO_ITEM)], NEO_TEXT_MAX - 1
    mov xbx, [xsi].hWnd
    OCall xsi.Commit                                    ;What was typed before
    invoke IsWindow, xbx
    .if eax != FALSE
      OCall xsi.PutText, addr cText
      invoke IsWindow, xbx
      .if eax != FALSE
        mov [xsi].dChip, NEO_NOITEM
        OCall xsi.DeleteChip, dIndex                    ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.FindChip
; Purpose:    Search a chip. Upper and lower case are the same.
; Arguments:  Arg1: -> Text.
; Return:     eax = Index or NEO_NOITEM.

Method NeoChips.FindChip, uses xbx xdi xsi, pString:PSTRING
  SetObject xsi
  .ColForEach [xsi].Chips, ebx
    lea xdi, [xax + sizeof(NEO_ITEM)]
    invoke CompareString, LOCALE_USER_DEFAULT, NORM_IGNORECASE, xdi, -1, pString, -1
    .if eax == CSTR_EQUAL
      mov eax, ebx
      ExitMethod
    .endif
  .ColNext
  mov eax, NEO_NOITEM
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.GetChipHeight
; Purpose:    Return the height of a row.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoChips.GetChipHeight, uses xbx xsi
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov ebx, NCH_HEIGHT
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov ebx, NCH_HEIGHT_TOUCH
  .endif
  mov ebx, $32($OCall(xsi.Scale, ebx))
  OCall xsi.Scale, 4
  add eax, TM.tmHeight
  uMax eax, ebx, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.GetChipRect
; Purpose:    Return the area of a chip.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if it is visible.

Method NeoChips.GetChipRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  mov edx, dIndex
  .if edx >= [xsi].Chips.dCount
    invoke MemZero, xbx, sizeof(RECT)
    xor eax, eax
    ExitMethod
  .endif
  OCall [xsi].Chips::DataCollection.ItemAt, edx
  mov xdi, xax
  OCall xsi.GetRowRect, [xdi].NEO_ITEM.dState, xbx
  m2m [xbx].RECT.left, [xdi].NEO_ITEM.sdPos, eax
  add eax, [xdi].NEO_ITEM.sdSize
  mov [xbx].RECT.right, eax
  mov eax, [xdi].NEO_ITEM.dState
  sub eax, [xsi].dTopRow
  .if eax < [xsi].dVisible                              ;Rows before are very large numbers
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.GetList
; Purpose:    Return the texts of all chips and the typed text, separated by "; ".
; Arguments:  Arg1: -> Buffer or NULL.
;             Arg2: Size of the buffer in characters.
; Return:     eax = Number of characters, without a buffer of the whole list.

Method NeoChips.GetList, uses xbx xdi xsi, pBuffer:PSTRING, dSize:DWORD
  local dIndex:DWORD, dTotal:DWORD, dLast:DWORD

  SetObject xsi
  m2z dTotal
  m2z dIndex
  mov xdi, pBuffer
  .while TRUE
    ;xbx -> next text
    mov eax, dIndex
    .if eax < [xsi].Chips.dCount
      OCall [xsi].Chips::DataCollection.ItemAt, eax
      lea xbx, [xax + sizeof(NEO_ITEM)]
    .elseif eax == [xsi].Chips.dCount && [xsi].dLength != 0
      mov xbx, [xsi].pText
    .else
      .break
    .endif
    m2z dLast
    .if dIndex != 0
      mov dLast, 2                                      ;Separator first
    .endif
    .while TRUE
      .if dLast == 2
        mov eax, ';'
        dec dLast
      .elseif dLast == 1
        mov eax, ' '
        dec dLast
      .else
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          movzx eax, CHRW ptr [xbx]
        else
          movzx eax, CHRA ptr [xbx]
        endif
        .break .if eax == 0
        add xbx, sizeof(CHR)
      .endif
      mov ecx, dTotal
      inc ecx
      .if xdi != NULL
        .break .if ecx >= dSize
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          mov CHRW ptr [xdi], ax
        else
          mov CHRA ptr [xdi], al
        endif
        add xdi, sizeof(CHR)
      .endif
      mov dTotal, ecx
    .endw
    inc dIndex
  .endw
  .if xdi != NULL && dSize != 0
    mov CHR ptr [xdi], 0
  .endif
  mov eax, dTotal
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.GetRowRect
; Purpose:    Return the area of a row.
; Arguments:  Arg1: Row.
;             Arg2: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoChips.GetRowRect, uses xbx xdi xsi, dRow:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  mov edi, $32($OCall(xsi.Scale, NEO_EDIT_RING + 2))
  add [xbx].RECT.top, edi
  sub [xbx].RECT.bottom, edi
  mov edi, $32($OCall(xsi.Scale, NEO_EDIT_RING + 4))
  add [xbx].RECT.left, edi
  sub [xbx].RECT.right, edi
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov edi, [xsi].dChipHeight
  sub eax, edi
  .if [xsi].dVisible == 1 && SDWORD ptr eax > 0         ;Room for one row: it is in the center
    sar eax, 1
    add [xbx].RECT.top, eax
  .endif
  OCall xsi.Scale, NCH_GAP
  add eax, edi
  mov ecx, dRow
  sub ecx, [xsi].dTopRow
  imul eax, ecx
  add eax, [xbx].RECT.top
  mov [xbx].RECT.top, eax
  add eax, edi
  mov [xbx].RECT.bottom, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.GetTextRect
; Purpose:    Return the area of the typed text.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoChips.GetTextRect, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  OCall xsi.GetRowRect, [xsi].dTextRow, xbx
  OCall xsi.Scale, 4
  add eax, [xsi].sdTextX
  mov [xbx].RECT.left, eax
  mov eax, [xsi].dTextRow
  sub eax, [xsi].dTopRow
  .if eax >= [xsi].dVisible                             ;Not visible, the caret neither
    mov [xbx].RECT.top, -1000
    mov [xbx].RECT.bottom, -980
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.IsSeparator
; Purpose:    Check if a character ends a text.
; Arguments:  Arg1: Character.
; Return:     eax = TRUE if it does.

Method NeoChips.IsSeparator,, dChar:DWORD
  SetObject xcx
  mov eax, dChar
  .if eax == ';' || (eax == ',' && !([xcx].dStyle & NCHS_SEMICOLON))
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.Layout
; Purpose:    Arrange the chips in the new size.
; Arguments:  None.
; Return:     Nothing.

Method NeoChips.Layout, uses xsi
  SetObject xsi
  .if [xsi].pText != NULL
    OCall xsi.Arrange
    xor eax, eax                                        ;Without the focus the first chips are visible
    .ifBitSet [xsi].dCtlState, NEOS_FOCUSED
      mov eax, [xsi].dTextRow
    .endif
    OCall xsi.ShowRow, eax
  .endif
  ACall xsi.Layout
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnChar
; Purpose:    Event procedure for WM_CHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoChips.OnChar, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dChip != NEO_NOITEM && wParam >= ' ' && wParam != 127
    OCall xsi.SelectChip, NEO_NOITEM
  .endif
  .if [xsi].dChip == NEO_NOITEM || wParam != VK_BACK    ;The key has removed a chip
    ACall xsi.OnChar, wParam, lParam                    ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnChipAdd
; Purpose:    Event procedure for NCHM_ADD message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or NEO_NOITEM.

Method NeoChips.OnChipAdd, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, NEO_NOITEM
  .if lParam != NULL
    mov ebx, $32($OCall(xsi.AddChip, PSTRING ptr lParam, FALSE))
    OCall xsi.Layout
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnChipCount
; Purpose:    Event procedure for NCHM_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of chips.

Method NeoChips.OnChipCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Chips.dCount
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnChipDelete
; Purpose:    Event procedure for NCHM_DELETE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of chips or NEO_NOITEM.

Method NeoChips.OnChipDelete, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax < [xsi].Chips.dCount
    OCall [xsi].Chips::DataCollection.DisposeAt, eax
    mov [xsi].dChip, NEO_NOITEM
    OCall xsi.Layout
    mov eax, [xsi].Chips.dCount
  .else
    mov eax, NEO_NOITEM
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnChipReset
; Purpose:    Event procedure for NCHM_RESET message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoChips.OnChipReset,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.OnSetText, 0, 0
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnChipText
; Purpose:    Event procedure for NCHM_GETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoChips.OnChipText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov edx, DWORD ptr wParam
  xor eax, eax
  .if edx < [xsi].Chips.dCount
    OCall [xsi].Chips::DataCollection.ItemAt, edx
    lea xbx, [xax + sizeof(NEO_ITEM)]
    invoke StrCCopy, PSTRING ptr lParam, xbx, NEO_TEXT_MAX - 1
    invoke StrLength, xbx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoChips.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Chips::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  ACall xsi.OnCreate, wParam, lParam
  mov xax, lParam
  OCall xsi.OnSetText, 0, [xax].CREATESTRUCT.lpszName
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoChips.OnGetDlgCode, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($ACall(xsi.OnGetDlgCode, wParam, lParam))
  mov xcx, lParam
  .if xcx != NULL && [xsi].dLength != 0
    .if [xcx].MSG.message == WM_KEYDOWN && [xcx].MSG.wParam == VK_RETURN
      or ebx, DLGC_WANTMESSAGE                          ;The text becomes a chip first
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnGetText
; Purpose:    Event procedure for WM_GETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoChips.OnGetText,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if DWORD ptr wParam != 0
    OCall xcx.GetList, PSTRING ptr lParam, DWORD ptr wParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnGetTextLen
; Purpose:    Event procedure for WM_GETTEXTLENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoChips.OnGetTextLen,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetList, NULL, 0
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoChips.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov edi, DWORD ptr wParam
  mov ebx, [xsi].dChip
  .if ebx != NEO_NOITEM
    .if edi == VK_LEFT
      .if ebx != 0
        dec ebx
        OCall xsi.SelectChip, ebx
      .endif
    .elseif edi == VK_HOME
      OCall xsi.SelectChip, 0
    .elseif edi == VK_RIGHT
      inc ebx
      OCall xsi.SelectChip, ebx                         ;Behind the last one is the text
    .elseif edi == VK_END
      OCall xsi.SelectChip, NEO_NOITEM
    .elseif edi == VK_DELETE
      OCall xsi.DeleteChip, ebx                         ;Last call, it can destroy the object
    .elseif edi == VK_BACK
      .if ebx != 0
        dec [xsi].dChip                                 ;Go on with the one before
      .endif
      OCall xsi.DeleteChip, ebx                         ;Last call, it can destroy the object
    .elseif edi == VK_F2
      OCall xsi.EditChip, ebx                           ;Last call, it can destroy the object
    .elseif edi == VK_DOWN || edi == VK_UP
      OCall xsi.SelectChip, NEO_NOITEM
    .endif
    xor eax, eax
    ExitMethod
  .endif

  .if edi == VK_RETURN
    .if [xsi].Popup.dOpen != FALSE && [xsi].List.dCurSel != NEO_NOITEM
      ACall xsi.OnKeyDown, wParam, lParam               ;=> NSEN_PICK
    .else
      OCall xsi.Commit                                  ;Last call, it can destroy the object
    .endif
  .elseif (edi == VK_LEFT || edi == VK_BACK) && [xsi].dCaret == 0 && [xsi].dAnchor == 0 && \
          [xsi].Chips.dCount != 0
    OCall xsi.CloseUp
    mov ebx, [xsi].Chips.dCount
    dec ebx
    OCall xsi.SelectChip, ebx
  .else
    ACall xsi.OnKeyDown, wParam, lParam                 ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoChips.OnKillFocus, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dChip, NEO_NOITEM
  mov xbx, [xsi].hWnd
  OCall xsi.Commit
  invoke IsWindow, xbx                                  ;The parent can destroy the object
  .if eax != FALSE
    OCall xsi.ShowRow, 0
    ACall xsi.OnKillFocus, wParam, lParam               ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the message.

Method NeoChips.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, [xsi].dTextRow
  .if [xsi].Popup.dOpen == FALSE && eax >= [xsi].dVisible
    movsx eax, wParam.DOUBLEWORD.HiWrd
    mov ecx, [xsi].sdWheel
    xor ecx, eax
    .if SDWORD ptr ecx < 0
      m2z [xsi].sdWheel                                 ;Another direction
    .endif
    add eax, [xsi].sdWheel
    cdq
    mov ecx, WHEEL_DELTA
    idiv ecx
    mov [xsi].sdWheel, edx
    mov ecx, [xsi].dTopRow
    sub ecx, eax
    .if SDWORD ptr ecx < 0
      xor ecx, ecx
    .endif
    mov eax, [xsi].dTextRow
    sub eax, [xsi].dVisible
    inc eax
    .if eax > ecx
      mov eax, ecx
    .endif
    mov [xsi].dTopRow, eax
    OCall xsi.UpdateCaret
    xor eax, eax
  .else
    ACall xsi.OnMouseWheel, wParam, lParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the message.

Method NeoChips.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  invoke GetCursorPos, addr Pnt
  invoke ScreenToClient, [xsi].hWnd, addr Pnt
  OCall xsi.PartAt, Pnt.x, Pnt.y
  .if eax >= NCH_PART_CHIP
    OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
  .else
    ACall xsi.OnSetCursor, wParam, lParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = 0.

Method NeoChips.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetKeyState, VK_LBUTTON
  .if !(eax & 8000h)                                    ;Nothing moves below a pressed mouse button
    OCall xsi.ShowRow, [xsi].dTextRow
  .endif
  ACall xsi.OnSetFocus, wParam, lParam                  ;Last call, it can destroy the object
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoChips.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.Layout
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoChips.OnSetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hWnd
  OCall [xsi].Chips::DataCollection.DisposeAll
  mov [xsi].dChip, NEO_NOITEM
  m2z [xsi].sdWheel
  OCall xsi.AddList, PSTRING ptr lParam, FALSE, NULL
  mov [xsi].dSilent, TRUE
  OCall xsi.SetValue, NULL
  invoke IsWindow, xbx                                  ;The parent can destroy the object
  .if eax != FALSE
    m2z [xsi].dSilent
    OCall xsi.Layout
  .endif
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.Paint
; Purpose:    Paint the frame, the text and the chips.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoChips.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, hPrevFont:HFONT, dClrText:DWORD, dClrFace:DWORD, dClrLine:DWORD, dRadius:DWORD
  local dPixel:DWORD, pHint:PSTRING, sdClose:SDWORD

  SetObject xsi
  OCall xsi.GetChipHeight
  .if eax != [xsi].dChipHeight                          ;Other font, DPI or touch mode
    invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  .endif
  ;The hint is only for the empty control. NeoEdit paints, there is no X for the whole text
  m2m pHint, [xsi].pCue, xax
  .if [xsi].Chips.dCount != 0
    mov [xsi].pCue, NULL
  .endif
  DCall xsi::NeoEdit.Paint, pRect
  m2m [xsi].pCue, pHint, xax

  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov eax, NCH_CLOSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NCH_CLOSE_TOUCH
  .endif
  mov sdClose, $32($OCall(xsi.Scale, eax))
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  xor ebx, ebx
  .while ebx < [xsi].Chips.dCount
    OCall xsi.GetChipRect, ebx, addr Rct
    .if eax != FALSE
      mov dClrText, NTC_WINDOWTEXT
      mov dClrFace, NTC_WINDOW
      mov dClrLine, NTC_BORDER_DISABLED
      lea eax, [ebx + NCH_PART_CHIP]
      lea ecx, [ebx + NCH_PART_CLOSE]
      .ifBitSet [xsi].dCtlState, NEOS_DISABLED
        mov dClrText, NTC_TEXT_DISABLED
        mov dClrFace, NTC_FACE_DISABLED
      .elseif ebx == [xsi].dChip
        mov dClrText, NTC_ACCENT_TEXT
        mov dClrFace, NTC_ACCENT
        mov dClrLine, NTC_ACCENT
      .elseif eax == [xsi].dHotPart || ecx == [xsi].dHotPart
        mov dClrLine, NTC_BORDER_HOT
      .endif
      OCall xsi.GetColor, dClrLine
      OCall xsi.FillBox, addr Rct, dRadius, eax
      mov edi, dPixel
      neg edi
      GrowRect Rct, edi
      OCall xsi.GetColor, dClrFace
      mov edi, dRadius
      sub edi, dPixel
      OCall xsi.FillBox, addr Rct, edi, eax

      ;Text
      OCall xsi.GetColor, dClrText
      mov dClrText, eax
      invoke SetTextColor, [xsi].Canvas.hDC, dClrText
      OCall xsi.Scale, NCH_PADDING - 1
      add Rct.left, eax
      mov eax, sdClose
      sub Rct.right, eax
      OCall [xsi].Chips::DataCollection.ItemAt, ebx
      lea xdi, [xax + sizeof(NEO_ITEM)]
      invoke DrawText, [xsi].Canvas.hDC, xdi, -1, addr Rct, \
                       DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
      invoke GdiFlush

      ;X, the face shows that the mouse is on it
      .if !([xsi].dStyle & ES_READONLY)
        mov eax, Rct.right
        mov Rct.left, eax
        add eax, sdClose
        mov Rct.right, eax
        lea eax, [ebx + NCH_PART_CLOSE]
        .if eax == [xsi].dHotPart && !([xsi].dCtlState & NEOS_DISABLED)
          OCall xsi.GetColor, NTC_TEXT_HOT
          mov dClrText, eax
          OCall xsi.GetColor, NTC_FACE_HOT
          mov ecx, dRadius
          sub ecx, dPixel
          mov dClrFace, ecx
          OCall xsi.FillBox, addr Rct, dClrFace, eax
        .endif
        OCall xsi.DrawSymbol, addr Rct, NEO_SYM_CLOSE, dClrText
      .endif
    .endif
    inc ebx
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     eax = 1 for the text, NCH_PART_CHIP + index, NCH_PART_CLOSE + index or NEO_PART_NONE.

Method NeoChips.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  DCall xsi::NeoControl.PartAt, sdX, sdY
  .if eax != NEO_PART_NONE
    xor ebx, ebx
    .while ebx < [xsi].Chips.dCount
      OCall xsi.GetChipRect, ebx, addr Rct
      .if eax != FALSE
        mov eax, sdX
        mov ecx, sdY
        .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right && \
            SDWORD ptr ecx >= Rct.top && SDWORD ptr ecx < Rct.bottom
          mov eax, NCH_CLOSE
          mov xcx, [xsi].pTheme
          .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
            mov eax, NCH_CLOSE_TOUCH
          .endif
          OCall xsi.Scale, eax
          mov ecx, Rct.right
          sub ecx, eax
          lea eax, [ebx + NCH_PART_CHIP]
          .if SDWORD ptr ecx <= sdX && !([xsi].dStyle & ES_READONLY)
            lea eax, [ebx + NCH_PART_CLOSE]
          .endif
          ExitMethod
        .endif
      .endif
      inc ebx
    .endw
    mov eax, 1
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.PartDrag
; Purpose:    The mouse moves with a pressed part.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     Nothing.

Method NeoChips.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].dPressedPart < NCH_PART_CHIP
    ACall xsi.PartDrag, sdX, sdY
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.PartPress
; Purpose:    A part was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X in client coordinates.
;             Arg3: Y in client coordinates.
; Return:     Nothing.

Method NeoChips.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov ebx, dPart
  .if ebx < NCH_PART_CHIP
    OCall xsi.ShowRow, [xsi].dTextRow
    OCall xsi.SelectChip, NEO_NOITEM
    ACall xsi.PartPress, dPart, sdX, sdY
  .else
    OCall xsi.CloseUp
    .if ebx < NCH_PART_CLOSE
      OCall xsi.IsDoubleClick, ebx
      sub ebx, NCH_PART_CHIP
      .if eax != FALSE
        invoke ReleaseCapture
        OCall xsi.EditChip, ebx                         ;Last call, it can destroy the object
      .else
        OCall xsi.SelectChip, ebx
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.PartRelease
; Purpose:    A part was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on the part.
; Return:     Nothing.

Method NeoChips.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  mov eax, dPart
  .if eax >= NCH_PART_CLOSE
    .if dInside != FALSE
      sub eax, NCH_PART_CLOSE
      mov [xsi].dChip, NEO_NOITEM
      OCall xsi.DeleteChip, eax                         ;Last call, it can destroy the object
    .endif
  .elseif eax < NCH_PART_CHIP
    ACall xsi.PartRelease, dPart, dInside
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.PasteText
; Purpose:    Insert the text of the clipboard. Line ends and tabs separate the entries too, e.g.
;             the cells of a table.
; Arguments:  None.
; Return:     Nothing.

Method NeoChips.PasteText, uses xbx xdi xsi
  local hData:HANDLE, pCopy:PSTRING, dCount:DWORD, dLines:DWORD

  SetObject xsi
  .ifBitSet [xsi].dStyle, ES_READONLY
    ExitMethod
  .endif
  m2z pCopy
  m2z dCount
  m2z dLines
  invoke OpenClipboard, [xsi].hWnd
  .if eax != FALSE
    mov hData, $invoke(GetClipboardData, NEO_CF_TEXT)
    .if xax != 0
      mov xdi, $invoke(GlobalLock, hData)
      .if xdi != NULL
        mov pCopy, $invoke(StrNew, xdi)
        invoke GlobalUnlock, hData
      .endif
    .endif
    invoke CloseClipboard
  .endif
  mov xdi, pCopy
  .if xdi != NULL
    .while TRUE
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        movzx eax, CHRW ptr [xdi]
      else
        movzx eax, CHRA ptr [xdi]
      endif
      .break .if eax == 0
      .if eax < ' '
        mov CHR ptr [xdi], ';'
        inc dLines
      .endif
      add xdi, sizeof(CHR)
      inc dCount
    .endw
    .if dLines == 0
      ACall xsi.PasteText                               ;Last call, it can destroy the object
    .elseif dCount != 0
      OCall xsi.ReplaceSel, pCopy, dCount, FALSE        ;=> Commit. It can destroy the object
    .endif
    invoke StrDispose, pCopy
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.SelectChip
; Purpose:    Move the keyboard to a chip.
; Arguments:  Arg1: Index, NEO_NOITEM or the number of chips for the text.
; Return:     Nothing.

Method NeoChips.SelectChip, uses xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax >= [xsi].Chips.dCount
    mov eax, NEO_NOITEM
  .endif
  .if eax != [xsi].dChip
    mov [xsi].dChip, eax
    mov ecx, [xsi].dTextRow
    .if eax != NEO_NOITEM
      OCall [xsi].Chips::DataCollection.ItemAt, eax
      mov ecx, [xax].NEO_ITEM.dState
    .endif
    mov eax, ecx
    OCall xsi.ShowRow, eax
    OCall xsi.UpdateCaret
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.SendCommand
; Purpose:    Send a notification to the parent. The ones of the text field can change the chips.
; Arguments:  Arg1: Code.
; Return:     Nothing.

Method NeoChips.SendCommand, uses xbx xdi xsi, dCode:DWORD
  SetObject xsi
  .if dCode == NSEN_PICK
    OCall xsi.Commit                                    ;Last call, it can destroy the object
    ExitMethod
  .elseif dCode == EN_CHANGE && [xsi].dSilent == FALSE && [xsi].pText != NULL
    ;A typed or pasted separator
    mov xdi, [xsi].pText
    xor ebx, ebx
    .while ebx < [xsi].dLength
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        movzx eax, CHRW ptr [xdi + sizeof(CHRW)*xbx]
      else
        movzx eax, CHRA ptr [xdi + xbx]
      endif
      OCall xsi.IsSeparator, eax
      .if eax != FALSE
        OCall xsi.Commit                                ;Last call, it can destroy the object
        ExitMethod
      .endif
      inc ebx
    .endw
  .endif
  ACall xsi.SendCommand, dCode                          ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.ShowRow
; Purpose:    Scroll until a row is visible.
; Arguments:  Arg1: Row.
; Return:     Nothing.

Method NeoChips.ShowRow,, dRow:DWORD
  SetObject xcx
  mov eax, dRow
  .if eax < [xcx].dTopRow
    mov [xcx].dTopRow, eax
  .else
    sub eax, [xcx].dVisible
    inc eax
    .if SDWORD ptr eax > 0 && eax > [xcx].dTopRow
      mov [xcx].dTopRow, eax
    .endif
  .endif
  ;No empty rows at the end
  mov eax, [xcx].dTextRow
  sub eax, [xcx].dVisible
  inc eax
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  .if eax < [xcx].dTopRow
    mov [xcx].dTopRow, eax
  .endif
  OCall xcx.Invalidate
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.UpdateCaret
; Purpose:    Place the caret. It is hidden as long as a chip has the keyboard.
; Arguments:  None.
; Return:     Nothing.

Method NeoChips.UpdateCaret, uses xsi
  SetObject xsi
  ACall xsi.UpdateCaret
  .if [xsi].dChip != NEO_NOITEM && ([xsi].dCtlState & NEOS_FOCUSED)
    invoke HideCaret, [xsi].hWnd
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoChips.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoChipsClass, $MethodAddr(NeoChips.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoChips.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoChips.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoChipsID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
