; ==================================================================================================
; Title:      NeoGrid.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoGrid objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoGridClass, "OAC_NeoGrid"
else
  externdef szNeoGridClass:CHR                          ;Defined in the object library
endif

DEF_NEOGRID           textequ <DEF_NEOCONTROL>

;Styles. These bits have no meaning in a list with columns
NGDS_READONLY         equ   LVS_AUTOARRANGE             ;Nothing can be changed
NGDS_APPEND           equ   LVS_ALIGNLEFT               ;Down, Enter, Tab and pasting add rows at the end

;Types of a column (NEO_GRID_COL.dType)
NGCT_TEXT             equ   0
NGCT_NUMBER           equ   1                           ;Right aligned, only numbers can be entered
NGCT_CHECK            equ   2                           ;Check box, the text is 1 or 0
NGCT_LIST             equ   3                           ;One of the texts in pItems
NGCT_BUTTON           equ   4                           ;Text with a button, NGDN_BUTTON
NGCT_COUNT            equ   5

;Flags of a column (NEO_GRID_COL.dFlags)
NGCF_READONLY         equ   BIT00
NGCF_INTEGER          equ   BIT01                       ;NGCT_NUMBER: no fraction
NGCF_CELLTYPE         equ   BIT02                       ;Each cell can have its own type, NGDN_CELLTYPE

NEO_GRID_COL struct
  dType       DWORD     ?                               ;NGCT_xxx
  dFlags      DWORD     ?                               ;NGCF_xxx
  sdMin       SDWORD    ?                               ;NGCT_NUMBER: limits, not used if both are equal
  sdMax       SDWORD    ?                               ;Text: largest number of characters, 0 = no limit
  pItems      PSTRING   ?                               ;NGCT_LIST: -> "Text|Text|Text"
NEO_GRID_COL ends
PNEO_GRID_COL typedef ptr NEO_GRID_COL

NEO_GRID_RANGE struct                                   ;Selected cells, including the last ones
  dTop        DWORD     ?                               ;Rows
  dBottom     DWORD     ?
  dLeft       DWORD     ?                               ;Visible positions of the columns
  dRight      DWORD     ?
NEO_GRID_RANGE ends
PNEO_GRID_RANGE typedef ptr NEO_GRID_RANGE

;Messages, besides LVM_xxx, WM_COPY, WM_CUT, WM_PASTE, WM_CLEAR and WM_UNDO
NGDM_SETCOLTYPE       equ   WM_USER + 60                ;wParam = column, lParam -> NEO_GRID_COL, it is copied
NGDM_GETCOLTYPE       equ   WM_USER + 61                ;wParam = column, lParam -> NEO_GRID_COL
NGDM_SETCELL          equ   WM_USER + 62                ;wParam = column, lParam = row
NGDM_GETCELL          equ   WM_USER + 63                ;lParam -> POINT: x = column, y = row. FALSE = no cell
NGDM_SETRANGE         equ   WM_USER + 64                ;lParam -> NEO_GRID_RANGE
NGDM_GETRANGE         equ   WM_USER + 65                ;lParam -> NEO_GRID_RANGE. FALSE = no cell
NGDM_EDIT             equ   WM_USER + 66                ;Change the current cell
NGDM_ENDEDIT          equ   WM_USER + 67                ;wParam = TRUE: take the text
NGDM_SORT             equ   WM_USER + 68                ;wParam = column, lParam = TRUE: descending

WM_NEO_GRIDDROP       equ   WM_USER + 69                ;Private message, wParam = NGE_xxx

;Notifications with WM_NOTIFY, lParam -> NEO_GRID_NOTIFY
NGDN_FIRST            equ   -2790
NGDN_CHANGING         equ   NGDN_FIRST - 0              ;pText -> new text, the parent can change it.
                                                        ;  Return: TRUE = refused
NGDN_CHANGED          equ   NGDN_FIRST - 1              ;LVS_OWNERDATA: the parent stores the text now
NGDN_SELCHANGED       equ   NGDN_FIRST - 2              ;Other current cell or range, pText = NULL
NGDN_BUTTON           equ   NGDN_FIRST - 3              ;Button of a cell, pText = NULL
NGDN_EDITING          equ   NGDN_FIRST - 4              ;The text field or the list of a cell opens now.
                                                        ;  pText -> text of the field, the parent can
                                                        ;  change it. Return: TRUE = refused
NGDN_CELLTYPE         equ   NGDN_FIRST - 5              ;lParam -> NEO_GRID_CELLTYPE, only for columns
                                                        ;  with NGCF_CELLTYPE

NEO_GRID_NOTIFY struct
  hdr         NMHDR     {}
  dRow        DWORD     ?
  dColumn     DWORD     ?
  pText       PSTRING   ?                               ;-> CHR[NEO_TEXT_MAX]
NEO_GRID_NOTIFY ends
PNEO_GRID_NOTIFY typedef ptr NEO_GRID_NOTIFY

NEO_GRID_CELLTYPE struct
  hdr         NMHDR     {}
  dRow        DWORD     ?
  dColumn     DWORD     ?
  Col         NEO_GRID_COL {}                           ;In: type of the column, the parent can change it
NEO_GRID_CELLTYPE ends
PNEO_GRID_CELLTYPE typedef ptr NEO_GRID_CELLTYPE


; --------------------------------------------------------------------------------------------------
; Object:     NeoGrid
; Purpose:    Implement a table whose cells can be changed.
; Notes:      - It is a NeoListView with columns. Rows, columns, texts, images, sorting and
;             LVS_OWNERDATA work
;               with LVM_xxx and LVN_xxx. LVM_SETITEMTEXT doesn't send NGDN_xxx and can't be undone.
;             - Cells are selected, not rows: LVIS_SELECTED isn't used, NM_CUSTOMDRAW isn't sent
;             for the items.
;               The current cell is the end of the range that the user moves.
;             - Keyboard: arrows, Home, End, Page up and down, with Ctrl to the end, with Shift for
;             a range.
;               Tab and Enter go to the next cell, Ctrl+Tab leaves the control. Typing replaces the
;             text, F2
;               changes it, Esc cancels. Space switches a check box, Alt+Down opens a list or
;             presses the button.
;               Del, Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+Z. A second Ctrl+Z brings the change back.
;             - The clipboard has text with tabs between the columns, like spreadsheets use it. A
;             single text
;               fills the whole range.
;             - A number that isn't valid is not taken. Point and comma are possible before the
;             fraction.
;             - Set the types after the columns were inserted.
;             - NGDN_CHANGING: if the parent refuses a typed text, the text field stays open after
;             Enter, Tab,
;               Up, Down, a click into the grid and while another program is active. If another
;             control gets the
;               focus or the grid scrolls, the field closes and the cell keeps its old text.
;             - NGCF_CELLTYPE: the parent is asked with NGDN_CELLTYPE for the type of a cell when it
;             is painted,
;               changed or read by a screen reader, so the answer must be quick. NGCF_READONLY locks
;             the cell
;               for typing, pasting and deleting too. pItems isn't copied, the text must stay valid.
;               Sorting uses the type of the column. After other data changed the answer, call
;             InvalidateRect.
;             - NGDN_EDITING is only sent for the text field and the list, not for check boxes and
;             pasting.
;             - NGDS_APPEND doesn't work with LVS_OWNERDATA.
;             - Changing a text needs NeoEdit in the program, NGCT_LIST needs NeoComboBox.
;             - Part n of the control is a cell: row * columns + position + 1.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoGrid", LVS_REPORT | WS_TABSTOP, x, y, w, h

Object NeoGrid, NeoGridID, NeoListView
  RedefineMethod    BeginEdit,      DWORD
  RedefineMethod    ChangeState,    DWORD, DWORD, DWORD
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    EditDone,       PSTRING
  RedefineMethod    EndEdit,        DWORD
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetFormat,      DWORD
  RedefineMethod    OnChar,         WPARAM, LPARAM
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnDeleteAll,    WPARAM, LPARAM
  RedefineMethod    OnDeleteColumn, WPARAM, LPARAM
  RedefineMethod    OnDeleteItem,   WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM
  RedefineMethod    OnInsertColumn, WPARAM, LPARAM
  RedefineMethod    OnInsertItem,   WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  RedefineMethod    OnLButtonDown,  WPARAM, LPARAM
  RedefineMethod    OnRButtonDown,  WPARAM, LPARAM
  RedefineMethod    OnSetCount,     WPARAM, LPARAM
  RedefineMethod    PaintItem,      DWORD, DWORD
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    SelectAll,      DWORD, DWORD
  RedefineMethod    Sort,           POINTER, LPARAM, DWORD
  RedefineMethod    Startup
  RedefineMethod    TakeStyle,      DWORD
  RedefineMethod    TellFocus
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     AddRow
  VirtualMethod     AddUndo,        DWORD, DWORD, PSTRING
  VirtualMethod     CanAddRow
  VirtualMethod     CellAt,         SDWORD, SDWORD, PPOINT, DWORD
  VirtualMethod     ChangeCell,     DWORD, DWORD, PSTRING
  VirtualMethod     CheckText,      DWORD, DWORD, PSTRING
  VirtualMethod     ClearRange
  VirtualMethod     ClearUndo
  VirtualMethod     CommitKey,      DWORD
  VirtualMethod     CopyRange
  VirtualMethod     EditCell,       PSTRING
  StaticMethod      EditKeyProc,    DWORD, WPARAM, LPARAM, UINT_PTR, DWORD_PTR
  StaticMethod      DropProc,       DWORD, WPARAM, LPARAM, UINT_PTR, DWORD_PTR
  VirtualMethod     EndDrop,        DWORD
  VirtualMethod     FreeColumn,     DWORD
  VirtualMethod     GetCellColumn,  DWORD, DWORD
  VirtualMethod     GetGridColumn,  DWORD
  VirtualMethod     GetListItem,    DWORD, DWORD, DWORD, PSTRING
  VirtualMethod     GetPosition,    DWORD
  VirtualMethod     GetRange,       PNEO_GRID_RANGE
  VirtualMethod     GetText,        DWORD, DWORD, PSTRING
  VirtualMethod     IsLastCell,     DWORD
  VirtualMethod     IsReadOnly,     DWORD, DWORD
  VirtualMethod     LeaveEdit
  VirtualMethod     LeaveGrid,      DWORD
  VirtualMethod     OpenDrop,       PRECT, PSTRING, PSTRING
  VirtualMethod     PasteText
  VirtualMethod     PutBlock,       PSTRING
  VirtualMethod     SetCell,        DWORD, DWORD, DWORD
  VirtualMethod     ShowCell,       DWORD, DWORD
  VirtualMethod     StepCell,       DWORD, DWORD
  VirtualMethod     TakeEdit
  VirtualMethod     TellCell,       DWORD, DWORD, DWORD, PSTRING
  VirtualMethod     ToggleCells
  VirtualMethod     Undo
  VirtualMethod     UseCell

  VirtualEvent      OnClear,        WM_CLEAR
  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnCopy,         WM_COPY
  VirtualEvent      OnCut,          WM_CUT
  VirtualEvent      OnDropEnd,      WM_NEO_GRIDDROP
  VirtualEvent      OnGridEdit,     NGDM_EDIT
  VirtualEvent      OnGridEndEdit,  NGDM_ENDEDIT
  VirtualEvent      OnGridGetCell,  NGDM_GETCELL
  VirtualEvent      OnGridGetRange, NGDM_GETRANGE
  VirtualEvent      OnGridGetType,  NGDM_GETCOLTYPE
  VirtualEvent      OnGridSetCell,  NGDM_SETCELL
  VirtualEvent      OnGridSetRange, NGDM_SETRANGE
  VirtualEvent      OnGridSetType,  NGDM_SETCOLTYPE
  VirtualEvent      OnGridSort,     NGDM_SORT
  VirtualEvent      OnPaste,        WM_PASTE
  VirtualEvent      OnSysKeyDown,   WM_SYSKEYDOWN
  VirtualEvent      OnUndo,         WM_UNDO

  Embed             Cols,           DataCollection      ;NEO_GRID_COL
  Embed             Undos,          DataCollection      ;NEO_GRID_UNDO of the last action
  DefineVariable    dCol,           DWORD,      0       ;Visible position of the current cell, dFocus = row
  DefineVariable    dMarkCol,       DWORD,      0       ;Other end of the range, dMark = row
  DefineVariable    dEditCol,       DWORD,      0       ;Column of the text control, dEditItem = row
  DefineVariable    dTaking,        DWORD,      FALSE   ;TakeEdit is running
  DefineVariable    dCloseEdit,     DWORD,      FALSE   ;Close the text control after TakeEdit
  DefineVariable    dKeepEdit,      DWORD,      FALSE   ;A refused text doesn't close the text control
  DefineVariable    CellCol,        NEO_GRID_COL, {}    ;Type of the last cell with NGCF_CELLTYPE
  DefineVariable    PressCell,      POINT,      {}      ;Column and row below the pressed mouse
  DefineVariable    dLastSign,      DWORD,      FALSE   ;TRUE = last click on arrow or button
  DefineVariable    hDrop,          HWND,       0       ;Control of NGCT_LIST
  DefineVariable    dDropRow,       DWORD,      0
  DefineVariable    dDropCol,       DWORD,      0
  DefineVariable    dAppending,     DWORD,      FALSE   ;The control inserts a row itself
  DefineVariable    dSortCol,       DWORD,      0       ;Used by NgdCompare
  DefineVariable    dSortDown,      DWORD,      FALSE

  RedefineVariable  pClassName,     offset szNeoGridClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_GRID_UNDO struct
  dRow        DWORD     ?
  dColumn     DWORD     ?
  pText       PSTRING   ?                               ;Text before the change
NEO_GRID_UNDO ends
PNEO_GRID_UNDO typedef ptr NEO_GRID_UNDO

;End of the list of a cell (EndDrop)
NGE_CANCEL            equ   0
NGE_ACCEPT            equ   1
NGE_NEXT              equ   2                           ;And go to the next cell
NGE_BACK              equ   3

;Pressed mouse (dPressMode)
NGP_NONE              equ   0
NGP_DRAG              equ   1

NGD_FRAME             equ   2                           ;Frame of the current cell at 96 DPI
NGD_SIGN              equ   20                          ;Width of the arrow and of the button at 96 DPI

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  NGD_CF_TEXT         equ   CF_UNICODETEXT
else
  NGD_CF_TEXT         equ   CF_TEXT
endif

CStr szNeoGridCombo,  "OAC_NeoComboBox"

.const
align 8
r8NgdTen              REAL8     10.0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  NgdParse
; Purpose:    Read a number.
; Arguments:  Arg1: -> Text.
;             Arg2: -> REAL8.
;             Arg3: TRUE = no fraction.
; Return:     eax = TRUE if the whole text is a number.

NgdParse proc uses xbx xdi, pText:PSTRING, pValue:POINTER, dInteger:DWORD
  local r8Value:REAL8, r8Scale:REAL8, dDigit:DWORD, dDigits:DWORD, dMinus:DWORD, dPoint:DWORD

  mov xbx, pText
  fldz
  fstp r8Value
  fld1
  fstp r8Scale
  m2z dDigits
  m2z dMinus
  m2z dPoint
  .if CHR ptr [xbx] == '-'
    inc dMinus
    add xbx, sizeof(CHR)
  .elseif CHR ptr [xbx] == '+'
    add xbx, sizeof(CHR)
  .endif
  .while CHR ptr [xbx] != 0
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      movzx eax, CHRW ptr [xbx]
    else
      movzx eax, CHRA ptr [xbx]
    endif
    add xbx, sizeof(CHR)
    .if eax >= '0' && eax <= '9'
      sub eax, '0'
      mov dDigit, eax
      inc dDigits
      .if dPoint == FALSE
        fld r8Value
        fmul r8NgdTen
        fiadd dDigit
      .else
        fld r8Scale
        fdiv r8NgdTen
        fst r8Scale
        fimul dDigit
        fadd r8Value
      .endif
      fstp r8Value
    .elseif (eax == '.' || eax == ',') && dPoint == FALSE && dInteger == FALSE
      inc dPoint
    .else
      xor eax, eax
      ret
    .endif
  .endw
  fld r8Value
  .if dMinus != FALSE
    fchs
  .endif
  mov xdi, pValue
  fstp REAL8 ptr [xdi]
  xor eax, eax
  .if dDigits != 0
    inc eax
  .endif
  ret
NgdParse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NgdCompare
; Purpose:    Compare two rows for NGDM_SORT.
; Arguments:  Arg1: Row 1.
;             Arg2: Row 2.
;             Arg3: -> NeoGrid.
; Return:     eax < 0, 0 or > 0.

NgdCompare proc uses xbx xdi xsi, xRow1:LPARAM, xRow2:LPARAM, xGrid:LPARAM
  local cText1[NEO_TEXT_MAX]:CHR, cText2[NEO_TEXT_MAX]:CHR, r8Value1:REAL8, r8Value2:REAL8
  local dValid:DWORD

  mov xsi, xGrid
  OCall xsi::NeoGrid.GetText, DWORD ptr xRow1, [xsi].$Obj(NeoGrid).dSortCol, addr cText1
  OCall xsi::NeoGrid.GetText, DWORD ptr xRow2, [xsi].$Obj(NeoGrid).dSortCol, addr cText2
  xor ebx, ebx
  xor edi, edi
  OCall xsi::NeoGrid.GetGridColumn, [xsi].$Obj(NeoGrid).dSortCol
  .if xax != NULL
    mov ebx, [xax].NEO_GRID_COL.dType
  .endif
  .if ebx == NGCT_NUMBER
    invoke NgdParse, addr cText1, addr r8Value1, FALSE
    mov dValid, eax
    invoke NgdParse, addr cText2, addr r8Value2, FALSE
    sub dValid, eax
    .if dValid != 0
      mov edi, dValid                                   ;Empty cells first
    .elseif eax != FALSE
      fld r8Value2
      fld r8Value1
      fcomip st(0), st(1)
      fstp st(0)
      .if !ZERO?
        mov edi, 1
        .if CARRY?
          mov edi, -1
        .endif
      .endif
    .endif
  .else
    invoke lstrcmpi, addr cText1, addr cText2
    mov edi, eax
  .endif
  .if [xsi].$Obj(NeoGrid).dSortDown != FALSE
    neg edi
  .endif
  mov eax, edi
  ret
NgdCompare endp

; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.AddRow
; Purpose:    Add an empty row at the end.
; Arguments:  None.
; Return:     eax = Row or -1.

Method NeoGrid.AddRow, uses xsi
  local Item:LVITEM

  SetObject xsi
  invoke MemZero, addr Item, sizeof(LVITEM)
  m2m Item.iItem, [xsi].dCount, eax
  mov [xsi].dAppending, TRUE                            ;The undo list stays valid
  OCall xsi.OnInsertItem, 0, addr Item
  mov [xsi].dAppending, FALSE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.AddUndo
; Purpose:    Keep the text of a cell for Undo.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> Text.
; Return:     Nothing.

Method NeoGrid.AddUndo, uses xbx xsi, dRow:DWORD, dColumn:DWORD, pText:PSTRING
  SetObject xsi
  MemAlloc sizeof(NEO_GRID_UNDO), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    m2m [xbx].NEO_GRID_UNDO.dRow, dRow, eax
    m2m [xbx].NEO_GRID_UNDO.dColumn, dColumn, eax
    invoke StrNew, pText
    mov [xbx].NEO_GRID_UNDO.pText, xax
    OCall [xsi].Undos::DataCollection.Insert, xbx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.BeginEdit
; Purpose:    Change the current cell of a row.
; Arguments:  Arg1: Row.
; Return:     xax = Window HANDLE or 0.

Method NeoGrid.BeginEdit, uses xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].dCount
    .if eax != [xsi].dFocus
      OCall xsi.SetCell, eax, [xsi].dCol, FALSE
    .endif
    OCall xsi.EditCell, NULL
  .endif
  mov xax, [xsi].hEdit
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.CanAddRow
; Purpose:    Test if the user can add a row.
; Arguments:  None.
; Return:     eax = TRUE or FALSE. The last row must have a text.

Method NeoGrid.CanAddRow, uses xbx xdi xsi
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov eax, [xsi].dStyle
  and eax, NGDS_APPEND or NGDS_READONLY or LVS_OWNERDATA
  .if eax != NGDS_APPEND || [xsi].Header.Items.dCount == 0
    xor eax, eax
    ExitMethod
  .endif
  mov edi, [xsi].dCount
  .if edi != 0
    dec edi
    xor ebx, ebx
    .while ebx < [xsi].Header.Items.dCount
      OCall xsi.GetText, edi, ebx, addr cText
      .if cText[0] != 0
        OCall xsi.GetCellColumn, edi, ebx
        .if xax == NULL || [xax].NEO_GRID_COL.dType != NGCT_CHECK || cText[0] != '0'
          mov eax, TRUE
          ExitMethod
        .endif
      .endif
      inc ebx
    .endw
    xor eax, eax
    ExitMethod
  .endif
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.CellAt
; Purpose:    Find the cell at a position.
; Arguments:  Arg1: X position, client coordinates.
;             Arg2: Y position.
;             Arg3: -> POINT for column and row, -1 = none.
;             Arg4: TRUE = the nearest cell if there is none.
; Return:     eax = TRUE if there is a cell.

Method NeoGrid.CellAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, pCell:PPOINT, dNearest:DWORD
  local Rct:RECT, dPos:DWORD

  SetObject xsi
  mov xbx, pCell
  mov [xbx].POINT.x, -1
  mov [xbx].POINT.y, -1
  OCall xsi.Update
  .if [xsi].dRowHeight == 0 || [xsi].dCount == 0
    xor eax, eax
    ExitMethod
  .endif
  mov eax, sdY
  mov ecx, sdX
  .if dNearest == FALSE
    .if SDWORD ptr eax < [xsi].View.top || SDWORD ptr eax >= [xsi].View.bottom || \
        SDWORD ptr ecx < [xsi].View.left || SDWORD ptr ecx >= [xsi].View.right
      xor eax, eax
      ExitMethod
    .endif
  .endif

  ;Row
  sub eax, [xsi].View.top
  cdq
  .if edx != 0                                          ;Above: round to the row before
    sub eax, [xsi].dRowHeight
    inc eax
  .endif
  cdq
  idiv [xsi].dRowHeight
  add eax, [xsi].dTopRow
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  .if eax >= [xsi].dCount
    .if dNearest == FALSE
      xor eax, eax
      ExitMethod
    .endif
    mov eax, [xsi].dCount
    dec eax
  .endif
  mov [xbx].POINT.y, eax

  ;Column
  m2z dPos
  .while TRUE
    OCall [xsi].Header::NeoHeader.GetIndex, dPos
    .break .if eax == -1
    mov edi, eax
    OCall xsi.GetColumnRect, 0, edi, addr Rct
    mov eax, sdX
    .if SDWORD ptr eax < Rct.right && (SDWORD ptr eax >= Rct.left || dNearest != FALSE)
      mov [xbx].POINT.x, edi
      mov eax, TRUE
      ExitMethod
    .endif
    .if dNearest != FALSE
      mov [xbx].POINT.x, edi                            ;Right of the last column
    .endif
    inc dPos
  .endw
  xor eax, eax
  .if [xbx].POINT.x != -1
    inc eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.ChangeCell
; Purpose:    Change a cell for the user. The parent is asked and informed.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> New text.
; Return:     eax = FALSE if the text is not possible here.

Method NeoGrid.ChangeCell, uses xbx xdi xsi, dRow:DWORD, dColumn:DWORD, pText:PSTRING
  local cText[NEO_TEXT_MAX]:CHR, cOld[NEO_TEXT_MAX]:CHR

  SetObject xsi
  invoke StrCCopy, addr cText, pText, NEO_TEXT_MAX - 1
  OCall xsi.IsReadOnly, dRow, dColumn
  .if eax != FALSE
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.CheckText, dRow, dColumn, addr cText
  .if eax == FALSE
    ExitMethod
  .endif
  OCall xsi.GetText, dRow, dColumn, addr cOld
  .if cOld[0] == 0                                      ;An empty check box is not checked
    OCall xsi.CheckText, dRow, dColumn, addr cOld
  .endif
  invoke StrComp, addr cText, addr cOld
  .if eax != 0
    OCall xsi.TellCell, NGDN_CHANGING, dRow, dColumn, addr cText
    .if eax != FALSE
      xor eax, eax
      ExitMethod
    .endif
    OCall xsi.AddUndo, dRow, dColumn, addr cOld
    OCall xsi.SetCellText, dRow, dColumn, addr cText    ;Nothing happens with LVS_OWNERDATA
    OCall xsi.Invalidate
    OCall xsi.TellCell, NGDN_CHANGED, dRow, dColumn, addr cText
  .endif
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.ChangeState
; Purpose:    Change the state of a row. Rows are not selected.
; Arguments:  Arg1: Row.
;             Arg2: New state, LVIS_xxx.
;             Arg3: Bits to change.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.ChangeState, uses xsi, dIndex:DWORD, dNewState:DWORD, dMask:DWORD
  SetObject xsi
  and dMask, not LVIS_SELECTED
  ACall xsi.ChangeState, dIndex, dNewState, dMask
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.CheckText
; Purpose:    Test a text for the type of a cell and bring it into its usual form.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> CHR[NEO_TEXT_MAX].
; Return:     eax = TRUE if the text is possible.

Method NeoGrid.CheckText, uses xbx xdi xsi, dRow:DWORD, dColumn:DWORD, pText:PSTRING
  local r8Value:REAL8, dIndex:DWORD, cItem[NEO_TEXT_MAX]:CHR

  SetObject xsi
  OCall xsi.GetCellColumn, dRow, dColumn
  .if xax == NULL
    mov eax, TRUE                                       ;Text without limits
    ExitMethod
  .endif
  mov xbx, xax
  assume xbx:ptr NEO_GRID_COL
  mov xdi, pText
  mov eax, [xbx].dType
  .if eax == NGCT_CHECK
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      movzx eax, CHRW ptr [xdi]
    else
      movzx eax, CHRA ptr [xdi]
    endif
    .if eax == 0 || eax == '0' || eax == 'f' || eax == 'F' || eax == 'n' || eax == 'N'
      mov eax, '0'
    .else
      mov eax, '1'
    .endif
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov CHRW ptr [xdi], ax
    else
      mov CHRA ptr [xdi], al
    endif
    mov CHR ptr [xdi + sizeof(CHR)], 0
  .elseif eax == NGCT_NUMBER
    ;Without the spaces at both ends
    mov xcx, xdi
    .while CHR ptr [xcx] == ' '
      add xcx, sizeof(CHR)
    .endw
    .if xcx != xdi
      mov xdx, xdi
      .repeat
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          movzx eax, CHRW ptr [xcx]
          mov CHRW ptr [xdx], ax
        else
          movzx eax, CHRA ptr [xcx]
          mov CHRA ptr [xdx], al
        endif
        add xcx, sizeof(CHR)
        add xdx, sizeof(CHR)
      .until eax == 0
    .endif
    invoke StrLength, xdi
    .while eax != 0 && CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)] == ' '
      dec eax
      mov CHR ptr [xdi + sizeof(CHR)*xax], 0
    .endw
    .if CHR ptr [xdi] != 0
      mov eax, [xbx].dFlags
      and eax, NGCF_INTEGER
      mov dIndex, eax
      invoke NgdParse, xdi, addr r8Value, dIndex
      .if eax == FALSE
        ExitMethod
      .endif
      mov eax, [xbx].sdMin
      .if eax != [xbx].sdMax
        fld r8Value
        fild [xbx].sdMin
        fcomip st(0), st(1)                             ;Smallest value > value
        fstp st(0)
        .if !ZERO? && !CARRY?
          xor eax, eax
          ExitMethod
        .endif
        fld r8Value
        fild [xbx].sdMax
        fcomip st(0), st(1)                             ;Largest value < value
        fstp st(0)
        .if CARRY?
          xor eax, eax
          ExitMethod
        .endif
      .endif
    .endif
  .elseif eax == NGCT_LIST
    .if CHR ptr [xdi] != 0
      m2z dIndex
      .while TRUE
        OCall xsi.GetListItem, dRow, dColumn, dIndex, addr cItem
        .break .if eax == FALSE
        invoke lstrcmpi, xdi, addr cItem
        .if eax == 0
          invoke StrCopy, xdi, addr cItem
          mov eax, TRUE
          ExitMethod
        .endif
        inc dIndex
      .endw
      xor eax, eax
      ExitMethod
    .endif
  .else
    mov eax, [xbx].sdMax
    .if eax != 0 && eax < NEO_TEXT_MAX
      mov CHR ptr [xdi + sizeof(CHR)*xax], 0
    .endif
  .endif
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.ClearRange
; Purpose:    Remove the texts of the selected cells.
; Arguments:  None.
; Return:     Nothing.

Method NeoGrid.ClearRange, uses xbx xdi xsi
  local Range:NEO_GRID_RANGE, cEmpty[2]:CHR, dFailed:DWORD, dColumn:DWORD

  SetObject xsi
  OCall xsi.GetRange, addr Range
  .if eax != FALSE
    OCall xsi.ClearUndo
    mov cEmpty[0], 0
    m2z dFailed
    mov ebx, Range.dTop
    .while ebx <= Range.dBottom && ebx < [xsi].dCount
      mov edi, Range.dLeft
      .while edi <= Range.dRight
        OCall [xsi].Header::NeoHeader.GetIndex, edi
        mov dColumn, eax
        OCall xsi.ChangeCell, ebx, dColumn, addr cEmpty
        .if eax == FALSE
          inc dFailed
        .endif
        inc edi
      .endw
      inc ebx
    .endw
    .if dFailed != 0
      invoke MessageBeep, MB_OK
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.ClearUndo
; Purpose:    Forget the last action.
; Arguments:  None.
; Return:     Nothing.

Method NeoGrid.ClearUndo, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].Undos.dCount
  .while ebx != 0
    dec ebx
    OCall [xsi].Undos::DataCollection.ItemAt, ebx
    invoke StrDispose, [xax].NEO_GRID_UNDO.pText
    OCall [xsi].Undos::DataCollection.DisposeAt, ebx
  .endw
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.CommitKey
; Purpose:    A key in the text control ends the input and goes to another cell.
; Arguments:  Arg1: VK_RETURN, VK_TAB, VK_UP or VK_DOWN.
; Return:     Nothing.

Method NeoGrid.CommitKey, uses xbx xsi, dKey:DWORD
  SetObject xsi
  OCall xsi.GetModifiers
  and eax, NVK_SHIFT
  mov ebx, eax
  OCall xsi.LeaveEdit
  .if eax != FALSE
    OCall xsi.StepCell, dKey, ebx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.CopyRange
; Purpose:    Copy the selected cells to the clipboard.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.CopyRange, uses xbx xdi xsi
  local Range:NEO_GRID_RANGE, cText[NEO_TEXT_MAX]:CHR, dSize:DWORD, hMem:HANDLE, dPass:DWORD
  local dColumn:DWORD, dPos:DWORD, dDone:DWORD

  SetObject xsi
  m2z dDone
  OCall xsi.GetRange, addr Range
  .if eax != FALSE
    m2z hMem
    m2z dPass
    .while dPass < 2                                    ;First the size, then the text
      mov dSize, 1
      xor edi, edi
      .if dPass == 1
        mov xdi, $invoke(GlobalLock, hMem)
      .endif
      mov ebx, Range.dTop
      .while ebx <= Range.dBottom && ebx < [xsi].dCount
        m2m dPos, Range.dLeft, eax
        .while TRUE
          mov eax, dPos
          .break .if eax > Range.dRight
          OCall [xsi].Header::NeoHeader.GetIndex, dPos
          mov dColumn, eax
          OCall xsi.GetText, ebx, dColumn, addr cText
          ;Tabs and line ends would be other cells
          lea xcx, cText
          .while CHR ptr [xcx] != 0
            .if CHR ptr [xcx] == 9 || CHR ptr [xcx] == 10 || CHR ptr [xcx] == 13
              mov CHR ptr [xcx], ' '
            .endif
            add xcx, sizeof(CHR)
          .endw
          mov eax, dPos
          .if eax < Range.dRight
            mov CHR ptr [xcx], 9
            add xcx, sizeof(CHR)
          .else
            mov eax, Range.dBottom
            .if eax != Range.dTop
              mov CHR ptr [xcx], 13
              mov CHR ptr [xcx + sizeof(CHR)], 10
              add xcx, 2*sizeof(CHR)
            .endif
          .endif
          mov CHR ptr [xcx], 0
          .if dPass == 0
            invoke StrLength, addr cText
            add dSize, eax
          .else
            mov xdi, $invoke(StrECopy, xdi, addr cText)
          .endif
          inc dPos
        .endw
        inc ebx
      .endw
      .if dPass == 0
        mov eax, dSize
        shl eax, sizeof(CHR) - 1
        mov hMem, $invoke(GlobalAlloc, GMEM_MOVEABLE or GMEM_ZEROINIT, eax)
        .break .if xax == 0
      .else
        invoke GlobalUnlock, hMem
      .endif
      inc dPass
    .endw
    .if hMem != 0
      invoke OpenClipboard, [xsi].hWnd
      .if eax != FALSE
        invoke EmptyClipboard
        invoke SetClipboardData, NGD_CF_TEXT, hMem      ;Now it belongs to Windows
        .if xax != 0
          m2z hMem
          inc dDone
        .endif
        invoke CloseClipboard
      .endif
      .if hMem != 0
        invoke GlobalFree, hMem
      .endif
    .endif
  .endif
  mov eax, dDone
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.DoAccess
; Purpose:    An action of a screen reader.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Value or part.
; Return:     eax = NAR_xxx.

Method NeoGrid.DoAccess, uses xbx xdi xsi, dAction:DWORD, sdValue:SDWORD
  local Range:NEO_GRID_RANGE

  SetObject xsi
  mov ebx, sdValue
  mov ecx, [xsi].Header.Items.dCount
  .if ecx == 0
    xor eax, eax
    .if dAction != NAX_NEXTSEL
      mov eax, NAR_INVALID
    .endif
    ExitMethod
  .endif
  .if dAction == NAX_NEXTSEL                            ;Next selected part after this one
    OCall xsi.GetRange, addr Range
    .if eax != FALSE
      mov eax, ebx
      xor edx, edx
      div [xsi].Header.Items.dCount                     ;eax = row, edx = position
      .if eax < Range.dTop
        mov eax, Range.dTop
        mov edx, Range.dLeft
      .elseif edx < Range.dLeft
        mov edx, Range.dLeft
      .elseif edx > Range.dRight
        inc eax
        mov edx, Range.dLeft
      .endif
      .if eax <= Range.dBottom
        mov edi, edx
        mul [xsi].Header.Items.dCount
        lea eax, [eax + edi + 1]
        ExitMethod
      .endif
    .endif
    xor eax, eax
    ExitMethod
  .endif
  dec ebx
  mov eax, ebx
  xor edx, edx
  div [xsi].Header.Items.dCount
  mov ebx, eax
  mov edi, edx
  .if ebx >= [xsi].dCount
    mov eax, NAR_INVALID
    ExitMethod
  .endif
  mov eax, dAction
  .if eax == NAX_SELECT
    OCall xsi.SetCell, ebx, edi, FALSE
  .elseif eax == NAX_ADDSEL
    OCall xsi.SetCell, ebx, edi, TRUE
  .elseif eax == NAX_SHOW
    OCall xsi.ShowCell, ebx, edi
  .elseif eax == NAX_TOGGLE
    OCall xsi.SetCell, ebx, edi, FALSE
    OCall xsi.ToggleCells
  .else
    mov eax, NAR_INVALID
    ExitMethod
  .endif
  mov eax, NAR_OK
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoGrid.Done, uses xbx xsi
  SetObject xsi
  OCall xsi.ClearUndo
  mov ebx, [xsi].Cols.dCount
  .while ebx != 0
    dec ebx
    OCall xsi.FreeColumn, ebx
  .endw
  OCall [xsi].Undos::DataCollection.Done
  OCall [xsi].Cols::DataCollection.Done
  ACall xsi.Done
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.DropProc
; Purpose:    Subclass procedure of the control for NGCT_LIST. pSelf is its window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Arg4: Subclass ID.
;             Arg5: -> NeoGrid.
; Return:     xax = Result of the message.

Method NeoGrid.DropProc, uses xbx xdi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, \
                         xID:UINT_PTR, xRefData:DWORD_PTR
  mov xbx, xRefData
  mov eax, uMsg
  mov edi, -1
  .if eax == WM_NCDESTROY
    invoke RemoveWindowSubclass, pSelf, $MethodAddr(NeoGrid.DropProc), xID
  .elseif eax == WM_GETDLGCODE
    mov eax, DLGC_WANTALLKEYS                           ;Enter, Tab and Esc too
    ExitMethod
  .elseif eax == WM_KILLFOCUS || (eax == WM_KEYDOWN && wParam == VK_RETURN)
    mov edi, NGE_ACCEPT
  .elseif eax == WM_KEYDOWN && wParam == VK_ESCAPE
    mov edi, NGE_CANCEL
  .elseif eax == WM_KEYDOWN && wParam == VK_TAB
    mov edi, NGE_NEXT
    invoke GetKeyState, VK_SHIFT
    .if eax & 8000h
      mov edi, NGE_BACK
    .endif
  .endif
  .if edi != -1
    invoke PostMessage, [xbx].$Obj(NeoGrid).hWnd, WM_NEO_GRIDDROP, edi, 0
  .endif
  invoke DefSubclassProc, pSelf, uMsg, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.EditCell
; Purpose:    Change the current cell.
; Arguments:  Arg1: -> Text that replaces the old one or NULL.
; Return:     Nothing.

Method NeoGrid.EditCell, uses xbx xdi xsi, pStart:PSTRING
  local Rct:RECT, Client:RECT, dType:DWORD, dLimit:DWORD, dRefused:DWORD, hGrid:HWND, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  OCall xsi.EndEdit, TRUE
  .if [xsi].hEdit != 0                                  ;The parent is just asked about the last text
    ExitMethod
  .endif
  .if [xsi].dCount == 0
    OCall xsi.CanAddRow
    .if eax != FALSE
      OCall xsi.AddRow
      OCall xsi.SetCell, 0, [xsi].dCol, FALSE
    .endif
  .endif
  mov ebx, [xsi].dFocus
  .if ebx < [xsi].dCount
    mov edi, $32($OCall([xsi].Header::NeoHeader.GetIndex, [xsi].dCol))
    .if edi != -1
      OCall xsi.IsReadOnly, ebx, edi
      .if eax != FALSE
        invoke MessageBeep, MB_OK
        ExitMethod
      .endif
      m2z dType
      m2z dLimit
      OCall xsi.GetCellColumn, ebx, edi
      .if xax != NULL
        m2m dType, [xax].NEO_GRID_COL.dType, ecx
        m2m dLimit, [xax].NEO_GRID_COL.sdMax, ecx
      .endif
      .if dType == NGCT_CHECK
        ExitMethod
      .endif
      OCall xsi.SetCell, ebx, [xsi].dCol, FALSE         ;Only this cell, visible
      OCall xsi.GetText, ebx, edi, addr cText
      .if dType != NGCT_LIST && pStart != NULL
        invoke StrCCopy, addr cText, pStart, NEO_TEXT_MAX - 1
      .endif
      m2m hGrid, [xsi].hWnd, xax
      OCall xsi.TellCell, NGDN_EDITING, ebx, edi, addr cText
      mov dRefused, eax
      invoke IsWindow, hGrid
      .if eax == FALSE
        ExitMethod
      .endif
      .if dRefused != FALSE
        invoke MessageBeep, MB_OK
        ExitMethod
      .endif
      .if ebx >= [xsi].dCount || ebx != [xsi].dFocus || [xsi].hEdit != 0 || [xsi].hDrop != 0
        ExitMethod                                      ;The parent changed the rows or the cell
      .endif
      OCall xsi.GetColumnRect, ebx, edi, addr Rct
      OCall xsi.Scale, 1
      sub Rct.right, eax                                ;Not over the lines
      sub Rct.bottom, eax
      sMin Rct.right, [xsi].View.right, eax
      mov Rct.right, eax
      sMax Rct.left, [xsi].View.left, eax
      mov Rct.left, eax
      OCall xsi.Scale, NEO_VIEW_RING                    ;The focus ring is outside of the cell
      sub Rct.left, eax
      sub Rct.top, eax
      add Rct.right, eax
      add Rct.bottom, eax
      .if dType == NGCT_LIST
        m2m [xsi].dDropRow, ebx, eax
        m2m [xsi].dDropCol, edi, eax
        OCall xsi.OpenDrop, addr Rct, addr cText, pStart
      .else
        mov [xsi].dEditCol, edi
        OCall xsi.EditLabel, addr Rct, addr cText
        .if xax != 0
          mov xbx, xax
          m2m [xsi].dEditItem, [xsi].dFocus, eax
          invoke SetWindowSubclass, xbx, $MethodAddr(NeoGrid.EditKeyProc), 2, xsi
          mov eax, NEO_TEXT_MAX - 1
          .if dType != NGCT_NUMBER && dLimit != 0 && dLimit < eax
            mov eax, dLimit
          .endif
          mov edi, eax
          invoke SendMessage, xbx, EM_LIMITTEXT, xdi, 0
          .if pStart != NULL
            invoke SendMessage, xbx, EM_SETSEL, NEO_TEXT_MAX, NEO_TEXT_MAX
          .endif
        .endif
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.EditDone
; Purpose:    The text control is closed.
; Arguments:  Arg1: -> New text or NULL.
; Return:     Nothing.

Method NeoGrid.EditDone, uses xbx xsi, pText:PSTRING
  SetObject xsi
  mov ebx, [xsi].dEditItem
  mov [xsi].dEditItem, -1
  .if ebx < [xsi].dCount && pText != NULL
    OCall xsi.ClearUndo
    OCall xsi.ChangeCell, ebx, [xsi].dEditCol, pText
    .if eax == FALSE
      invoke MessageBeep, MB_OK                         ;The old text stays
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.EditKeyProc
; Purpose:    Subclass procedure of the text control. pSelf is its window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Arg4: Subclass ID.
;             Arg5: -> NeoGrid.
; Return:     xax = Result of the message.

Method NeoGrid.EditKeyProc, uses xbx xdi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, \
                            xID:UINT_PTR, xRefData:DWORD_PTR
  mov xbx, xRefData
  mov eax, uMsg
  .if eax == WM_NCDESTROY
    invoke RemoveWindowSubclass, pSelf, $MethodAddr(NeoGrid.EditKeyProc), xID
  .elseif eax == WM_KEYDOWN
    .if wParam == VK_RETURN || wParam == VK_TAB || wParam == VK_UP || wParam == VK_DOWN
      OCall xbx::NeoGrid.CommitKey, DWORD ptr wParam
      xor eax, eax
      ExitMethod
    .endif
  .elseif eax == WM_KILLFOCUS && wParam == 0            ;Another program: a refused text can wait
    mov xdi, [xbx].$Obj(NeoGrid).hWnd
    mov [xbx].$Obj(NeoGrid).dKeepEdit, TRUE
    invoke DefSubclassProc, pSelf, uMsg, wParam, lParam
    invoke IsWindow, xdi
    .if eax != FALSE
      m2z [xbx].$Obj(NeoGrid).dKeepEdit
    .endif
    xor eax, eax
    ExitMethod
  .endif
  invoke DefSubclassProc, pSelf, uMsg, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.EndDrop
; Purpose:    Close the control of NGCT_LIST.
; Arguments:  Arg1: NGE_xxx.
; Return:     Nothing.

Method NeoGrid.EndDrop, uses xbx xdi xsi, dMode:DWORD
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xdi, [xsi].hDrop
  .if xdi != 0
    m2z [xsi].hDrop                                     ;The loss of the focus comes here too
    invoke SendMessage, xdi, CB_GETCURSEL, 0, 0
    mov ebx, eax
    mov cText[0], 0
    .if ebx != -1
      OCall xsi.GetListItem, [xsi].dDropRow, [xsi].dDropCol, ebx, addr cText
    .endif
    invoke GetFocus
    .if xax == xdi
      invoke SetFocus, [xsi].hWnd
    .endif
    invoke DestroyWindow, xdi
    OCall xsi.Invalidate
    mov eax, [xsi].dDropRow
    .if dMode != NGE_CANCEL && ebx != -1 && eax < [xsi].dCount
      OCall xsi.ClearUndo
      mov xbx, [xsi].hWnd
      OCall xsi.ChangeCell, [xsi].dDropRow, [xsi].dDropCol, addr cText
      invoke IsWindow, xbx
      .if eax == FALSE
        ExitMethod
      .endif
    .endif
    .if dMode == NGE_NEXT || dMode == NGE_BACK
      mov eax, dMode
      sub eax, NGE_NEXT                                 ;TRUE = back
      OCall xsi.StepCell, VK_TAB, eax
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.EndEdit
; Purpose:    Close the text control.
; Arguments:  Arg1: TRUE = take the text, FALSE = discard it.
; Return:     Nothing. The text control stays open if dKeepEdit is set and the text is refused.

Method NeoGrid.EndEdit, uses xsi, dAccept:DWORD
  SetObject xsi
  .if [xsi].dTaking != FALSE                            ;The parent works with NGDN_CHANGING
    .if dAccept == FALSE
      mov [xsi].dCloseEdit, TRUE
    .endif
  .elseif dAccept != FALSE && [xsi].hEdit != 0 && [xsi].dEditing == FALSE
    OCall xsi.TakeEdit
    .if eax == FALSE && [xsi].dKeepEdit == FALSE
      ACall xsi.EndEdit, FALSE                          ;The old text stays
    .endif
  .else
    ACall xsi.EndEdit, dAccept
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.FreeColumn
; Purpose:    Remove the type of a column.
; Arguments:  Arg1: Column.
; Return:     Nothing.

Method NeoGrid.FreeColumn, uses xsi, dColumn:DWORD
  SetObject xsi
  OCall xsi.GetGridColumn, dColumn
  .if xax != NULL
    .if [xax].NEO_GRID_COL.pItems != NULL
      invoke StrDispose, [xax].NEO_GRID_COL.pItems
    .endif
    OCall [xsi].Cols::DataCollection.DisposeAt, dColumn
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.GetAccess
; Purpose:    Describe the control or a cell for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoGrid.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local Range:NEO_GRID_RANGE, Rct:RECT, dRow:DWORD, dPos:DWORD, dColumn:DWORD, Item:HDITEM
  local cText[NEO_TEXT_MAX]:CHR, cName[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  mov edi, [xsi].Header.Items.dCount
  .if [xbx].dPart == 0
    ACall xsi.GetAccess, xbx
    mov eax, [xsi].dCount
    mul edi
    .if edx != 0 || SDWORD ptr eax < 0
      mov eax, 7FFFFFFFh
    .endif
    mov [xbx].dParts, eax
    or [xbx].dFlags, NAF_MULTISELECT
    m2z [xbx].sdValue
    mov eax, [xsi].dFocus
    .if eax < [xsi].dCount && edi != 0
      mul edi
      add eax, [xsi].dCol
      inc eax
      mov [xbx].sdValue, eax
    .endif
  .elseif edi != 0
    DCall xsi::NeoControl.GetAccess, xbx
    mov eax, [xbx].dPart
    dec eax
    xor edx, edx
    div edi
    mov dRow, eax
    mov dPos, edx
    .if eax >= [xsi].dCount
      ExitMethod
    .endif
    OCall [xsi].Header::NeoHeader.GetIndex, dPos
    mov dColumn, eax
    mov [xbx].dType, UIA_DataItemControlTypeId
    mov [xbx].dPatterns, NAP_SELECT
    mov eax, dRow
    mov ecx, dPos
    .if eax != [xsi].dFocus || ecx != [xsi].dCol
      and [xbx].dFlags, not NAF_FOCUSED
    .endif
    OCall xsi.GetRange, addr Range
    mov eax, dRow
    mov ecx, dPos
    .if eax >= Range.dTop && eax <= Range.dBottom && ecx >= Range.dLeft && ecx <= Range.dRight
      mov [xbx].sdValue, BST_CHECKED
    .endif
    OCall xsi.IsReadOnly, dRow, dColumn
    .if eax != FALSE
      or [xbx].dFlags, NAF_READONLY
    .endif
    OCall xsi.Update
    OCall xsi.GetColumnRect, dRow, dColumn, addr Rct
    invoke IntersectRect, addr [xbx].Bounds, addr Rct, addr [xsi].View
    .if eax == FALSE
      or [xbx].dFlags, NAF_OFFSCREEN
    .endif
    OCall xsi.GetText, dRow, dColumn, addr cText
    OCall xsi.GetCellColumn, dRow, dColumn
    .if xax != NULL && [xax].NEO_GRID_COL.dType == NGCT_CHECK
      or [xbx].dPatterns, NAP_TOGGLE
      .if cText[0] == '1'
        mov [xbx].sdMin, BST_CHECKED
      .endif
      mov cText[0], 0
    .endif
    .if [xbx].pName != NULL
      ;Header and text
      mov cName[0], 0
      invoke MemZero, addr Item, sizeof(HDITEM)
      mov Item.mask_, HDI_TEXT
      lea xax, cName
      mov Item.pszText, xax
      mov Item.cchTextMax, 100
      invoke SendMessage, [xsi].Header.hWnd, HDM_GETITEM, dColumn, addr Item
      .if cText[0] != 0
        .if cName[0] != 0
          invoke StrCCat, addr cName, $OfsCStr(": "), NEO_TEXT_MAX - 1
        .endif
        invoke StrCCat, addr cName, addr cText, 250
      .endif
      lea xdi, cName
      DCall NULL::NeoControl.CopyAccessText, [xbx].pName, xdi
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.GetCellColumn
; Purpose:    Get the type of a cell. The parent is asked if the column has NGCF_CELLTYPE.
; Arguments:  Arg1: Row.
;             Arg2: Column.
; Return:     xax -> NEO_GRID_COL or NULL. It is valid until the next call.

Method NeoGrid.GetCellColumn, uses xbx xsi, dRow:DWORD, dColumn:DWORD
  local Info:NEO_GRID_CELLTYPE

  SetObject xsi
  OCall xsi.GetGridColumn, dColumn
  mov ecx, dRow
  .if xax != NULL && ([xax].NEO_GRID_COL.dFlags & NGCF_CELLTYPE) && ecx < [xsi].dCount
    mov xbx, xax
    invoke MemClone, addr Info.Col, xbx, sizeof(NEO_GRID_COL)
    m2m Info.dRow, dRow, eax
    m2m Info.dColumn, dColumn, eax
    OCall xsi.SendNotify, addr Info, NGDN_CELLTYPE
    invoke MemClone, addr [xsi].CellCol, addr Info.Col, sizeof(NEO_GRID_COL)
    lea xax, [xsi].CellCol
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.GetFormat
; Purpose:    Get the alignment of a column.
; Arguments:  Arg1: Column.
; Return:     eax = DT_xxx.

Method NeoGrid.GetFormat, uses xsi, dSub:DWORD
  SetObject xsi
  OCall xsi.GetGridColumn, dSub
  .if xax != NULL && [xax].NEO_GRID_COL.dType == NGCT_NUMBER
    mov eax, DT_RIGHT
  .else
    ACall xsi.GetFormat, dSub
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.GetGridColumn
; Purpose:    Get the type of a column.
; Arguments:  Arg1: Column.
; Return:     xax -> NEO_GRID_COL or NULL.

Method NeoGrid.GetGridColumn,, dColumn:DWORD
  SetObject xcx
  mov edx, dColumn
  xor eax, eax
  .if edx < [xcx].Cols.dCount
    OCall [xcx].Cols::DataCollection.ItemAt, edx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.GetListItem
; Purpose:    Get a text of a cell with NGCT_LIST.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: Index of the text.
;             Arg4: -> CHR[NEO_TEXT_MAX].
; Return:     eax = FALSE if there is no such text.

Method NeoGrid.GetListItem, uses xbx xdi xsi, dRow:DWORD, dColumn:DWORD, dIndex:DWORD, \
                                         pBuffer:PSTRING
  SetObject xsi
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  OCall xsi.GetCellColumn, dRow, dColumn
  .if xax != NULL
    mov xbx, [xax].NEO_GRID_COL.pItems
    .if xbx != NULL && CHR ptr [xbx] != 0
      .while dIndex != 0
        .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != '|'
          add xbx, sizeof(CHR)
        .endw
        .if CHR ptr [xbx] == 0
          xor eax, eax
          ExitMethod
        .endif
        add xbx, sizeof(CHR)
        dec dIndex
      .endw
      mov ecx, NEO_TEXT_MAX - 1
      .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != '|' && ecx != 0
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          mov ax, [xbx]
          mov [xdi], ax
        else
          mov al, [xbx]
          mov [xdi], al
        endif
        add xbx, sizeof(CHR)
        add xdi, sizeof(CHR)
        dec ecx
      .endw
      mov CHR ptr [xdi], 0
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.GetPosition
; Purpose:    Get the visible position of a column.
; Arguments:  Arg1: Column.
; Return:     eax = Position or -1.

Method NeoGrid.GetPosition,, dColumn:DWORD
  SetObject xcx
  OCall [xcx].Header::NeoHeader.GetItem, dColumn
  .if xax != NULL
    mov eax, [xax].NEO_HEADER_ITEM.dOrder
  .else
    mov eax, -1
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.GetRange
; Purpose:    Get the selected cells.
; Arguments:  Arg1: -> NEO_GRID_RANGE.
; Return:     eax = FALSE if there is no cell.

Method NeoGrid.GetRange, uses xbx xdi xsi, pRange:PNEO_GRID_RANGE
  SetObject xsi
  mov xbx, pRange
  assume xbx:ptr NEO_GRID_RANGE
  invoke MemZero, xbx, sizeof(NEO_GRID_RANGE)
  mov edi, [xsi].Header.Items.dCount
  mov eax, [xsi].dFocus
  .if eax >= [xsi].dCount || edi == 0
    xor eax, eax
    ExitMethod
  .endif
  mov ecx, [xsi].dMark
  .if ecx >= [xsi].dCount
    mov ecx, eax
  .endif
  .if eax > ecx
    xchg eax, ecx
  .endif
  mov [xbx].dTop, eax
  mov [xbx].dBottom, ecx
  dec edi                                               ;Columns can have been deleted
  uMin [xsi].dCol, edi, eax
  uMin [xsi].dMarkCol, edi, ecx
  .if eax > ecx
    xchg eax, ecx
  .endif
  mov [xbx].dLeft, eax
  mov [xbx].dRight, ecx
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.GetText
; Purpose:    Get the text of a cell.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> CHR[NEO_TEXT_MAX].
; Return:     Nothing.

Method NeoGrid.GetText, uses xsi, dRow:DWORD, dColumn:DWORD, pBuffer:PSTRING
  local Item:LVITEM

  SetObject xsi
  OCall xsi.GetDisp, dRow, dColumn, LVIF_TEXT, addr Item, pBuffer
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.IsLastCell
; Purpose:    Test if Tab leaves the control.
; Arguments:  Arg1: TRUE = Shift+Tab.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.IsLastCell, uses xsi, dBack:DWORD
  SetObject xsi
  mov eax, [xsi].dFocus
  .if eax >= [xsi].dCount
    mov eax, TRUE
  .elseif dBack != FALSE
    or eax, [xsi].dCol
    .if eax == 0
      inc eax
    .else
      xor eax, eax
    .endif
  .else
    inc eax
    mov ecx, [xsi].dCol
    inc ecx
    .if eax >= [xsi].dCount && ecx >= [xsi].Header.Items.dCount
      OCall xsi.CanAddRow
      xor eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.IsReadOnly
; Purpose:    Test if the user can change a cell.
; Arguments:  Arg1: Row.
;             Arg2: Column.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.IsReadOnly, uses xsi, dRow:DWORD, dColumn:DWORD
  SetObject xsi
  xor eax, eax
  .if ([xsi].dStyle & NGDS_READONLY) || ([xsi].dCtlState & NEOS_DISABLED)
    inc eax
  .else
    OCall xsi.GetCellColumn, dRow, dColumn
    .if xax != NULL
      mov eax, [xax].NEO_GRID_COL.dFlags
      and eax, NGCF_READONLY
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.LeaveEdit
; Purpose:    The user wants to go on: take the text of the text control and close it.
; Arguments:  None.
; Return:     eax = FALSE if the text is refused, the text control stays open then, or if the grid
;             was destroyed.

Method NeoGrid.LeaveEdit, uses xbx xdi xsi
  SetObject xsi
  mov xbx, [xsi].hWnd
  mov edi, $32($OCall(xsi.TakeEdit))
  invoke IsWindow, xbx
  .if eax != FALSE
    .if edi == FALSE && [xsi].hEdit != 0
      invoke SetFocus, [xsi].hEdit                      ;The parent can have shown a message
      invoke SendMessage, [xsi].hEdit, EM_SETSEL, 0, -1
    .endif
    mov eax, edi
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.LeaveGrid
; Purpose:    Give the focus to the next control.
; Arguments:  Arg1: TRUE = to the previous one.
; Return:     Nothing.

Method NeoGrid.LeaveGrid, uses xbx xsi, dBack:DWORD
  SetObject xsi
  mov xbx, $invoke(GetAncestor, [xsi].hWnd, GA_ROOT)
  invoke GetNextDlgTabItem, xbx, [xsi].hWnd, dBack
  .if xax != 0 && xax != [xsi].hWnd
    invoke SetFocus, xax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnChar
; Purpose:    Event procedure for WM_CHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnChar, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cChar[4]:CHR

  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax >= ' ' && eax != 127
    movzx eax, wParam.DOUBLEWORD.LoWrd
    mov DWORD ptr cChar, eax                            ;Character and terminating zero
    OCall [xsi].Header::NeoHeader.GetIndex, [xsi].dCol
    mov ebx, eax
    xor edi, edi
    OCall xsi.GetCellColumn, [xsi].dFocus, ebx
    .if xax != NULL
      mov edi, [xax].NEO_GRID_COL.dType
    .endif
    .if edi != NGCT_CHECK                               ;OnKeyDown handles Space
      OCall xsi.EditCell, addr cChar
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnClear
; Purpose:    Event procedure for WM_CLEAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnClear,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.ClearRange
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, lParam
  mov ecx, DWORD ptr wParam
  shr ecx, 16
  .if xax != 0 && xax == [xsi].hDrop && ecx == CBN_CLOSEUP
    invoke PostMessage, [xsi].hWnd, WM_NEO_GRIDDROP, NGE_ACCEPT, 0
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnCopy
; Purpose:    Event procedure for WM_COPY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnCopy,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CopyRange
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Cols::DataCollection.Init, xsi, 8, 16, COL_MAX_CAPACITY
  OCall [xsi].Undos::DataCollection.Init, xsi, 8, 256, COL_MAX_CAPACITY
  mov [xsi].dExStyle, LVS_EX_FULLROWSELECT or LVS_EX_GRIDLINES
  ACall xsi.OnCreate, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnCut
; Purpose:    Event procedure for WM_CUT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnCut, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CopyRange
  .if eax != FALSE                                      ;Otherwise the texts would be lost
    OCall xsi.ClearRange
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnDeleteAll
; Purpose:    Event procedure for LVM_DELETEALLITEMS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.OnDeleteAll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndDrop, NGE_CANCEL
  OCall xsi.ClearUndo
  ACall xsi.OnDeleteAll, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnDeleteColumn
; Purpose:    Event procedure for LVM_DELETECOLUMN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.OnDeleteColumn, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.EndDrop, NGE_CANCEL
  ACall xsi.OnDeleteColumn, wParam, lParam
  mov ebx, eax
  .if ebx != FALSE
    OCall xsi.ClearUndo
    OCall xsi.FreeColumn, DWORD ptr wParam
    mov ecx, [xsi].Header.Items.dCount
    .if ecx != 0
      dec ecx
    .endif
    uMin [xsi].dCol, ecx, eax
    mov [xsi].dCol, eax
    uMin [xsi].dMarkCol, ecx, eax
    mov [xsi].dMarkCol, eax
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnDeleteItem
; Purpose:    Event procedure for LVM_DELETEITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.OnDeleteItem, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.EndDrop, NGE_CANCEL
  OCall xsi.ClearUndo
  ACall xsi.OnDeleteItem, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnDropEnd
; Purpose:    Event procedure for WM_NEO_GRIDDROP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnDropEnd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.EndDrop, DWORD ptr wParam                   ;Last call, it can destroy the object
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = DLGC_xxx.

Method NeoGrid.OnGetDlgCode, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DLGC_WANTARROWS or DLGC_WANTCHARS
  mov xax, lParam
  .if xax != NULL && [xax].MSG.message == WM_KEYDOWN
    .if [xax].MSG.wParam == VK_RETURN
      or ebx, DLGC_WANTMESSAGE
    .elseif [xax].MSG.wParam == VK_TAB
      OCall xsi.GetModifiers
      .if !(eax & NVK_CONTROL)
        and eax, NVK_SHIFT
        OCall xsi.IsLastCell, eax
        .if eax == FALSE
          or ebx, DLGC_WANTMESSAGE
        .endif
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridEdit
; Purpose:    Event procedure for NGDM_EDIT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Window HANDLE of the text control or 0.

Method NeoGrid.OnGridEdit, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EditCell, NULL
  mov xax, [xsi].hEdit
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridEndEdit
; Purpose:    Event procedure for NGDM_ENDEDIT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnGridEndEdit, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hDrop != 0
    mov eax, NGE_CANCEL
    .if wParam != FALSE
      mov eax, NGE_ACCEPT
    .endif
    OCall xsi.EndDrop, eax
  .else
    OCall xsi.EndEdit, DWORD ptr wParam
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridGetCell
; Purpose:    Event procedure for NGDM_GETCELL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE if there is no cell.

Method NeoGrid.OnGridGetCell, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall [xsi].Header::NeoHeader.GetIndex, [xsi].dCol
  mov [xbx].POINT.x, eax
  mov ecx, [xsi].dFocus
  mov [xbx].POINT.y, ecx
  .if eax != -1 && ecx < [xsi].dCount
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridGetRange
; Purpose:    Event procedure for NGDM_GETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE if there is no cell.

Method NeoGrid.OnGridGetRange,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetRange, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridGetType
; Purpose:    Event procedure for NGDM_GETCOLTYPE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE if the column has no type.

Method NeoGrid.OnGridGetType,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetGridColumn, DWORD ptr wParam
  .if xax != NULL
    invoke MemClone, lParam, xax, sizeof(NEO_GRID_COL)
    mov eax, TRUE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridSetCell
; Purpose:    Event procedure for NGDM_SETCELL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.OnGridSetCell, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetPosition, DWORD ptr wParam
  mov ecx, DWORD ptr lParam
  .if eax != -1 && ecx < [xsi].dCount
    mov DWORD ptr wParam, eax
    OCall xsi.SetCell, DWORD ptr lParam, DWORD ptr wParam, FALSE
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridSetRange
; Purpose:    Event procedure for NGDM_SETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnGridSetRange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.SetCell, [xbx].NEO_GRID_RANGE.dTop, [xbx].NEO_GRID_RANGE.dLeft, FALSE
  OCall xsi.SetCell, [xbx].NEO_GRID_RANGE.dBottom, [xbx].NEO_GRID_RANGE.dRight, TRUE
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridSetType
; Purpose:    Event procedure for NGDM_SETCOLTYPE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.OnGridSetType, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov edi, DWORD ptr wParam
  .if edi >= [xsi].Header.Items.dCount
    xor eax, eax
    ExitMethod
  .endif
  .while edi >= [xsi].Cols.dCount
    MemAlloc sizeof(NEO_GRID_COL), MEM_INIT_ZERO
    .if xax == NULL
      ExitMethod
    .endif
    OCall [xsi].Cols::DataCollection.Insert, xax
  .endw
  mov xbx, $OCall(xsi.GetGridColumn, edi)
  .if [xbx].NEO_GRID_COL.pItems != NULL
    invoke StrDispose, [xbx].NEO_GRID_COL.pItems
  .endif
  invoke MemClone, xbx, lParam, sizeof(NEO_GRID_COL)
  .if [xbx].NEO_GRID_COL.dType != NGCT_LIST
    m2z [xbx].NEO_GRID_COL.pItems
  .elseif [xbx].NEO_GRID_COL.pItems != NULL
    invoke StrNew, [xbx].NEO_GRID_COL.pItems
    mov [xbx].NEO_GRID_COL.pItems, xax
  .endif
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnGridSort
; Purpose:    Event procedure for NGDM_SORT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.OnGridSort, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Item:HDITEM

  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax >= [xsi].Header.Items.dCount
    xor eax, eax
    ExitMethod
  .endif
  mov [xsi].dSortCol, eax
  m2m [xsi].dSortDown, DWORD ptr lParam, eax
  OCall xsi.Sort, offset NgdCompare, xsi, TRUE
  mov edi, eax
  .if edi != FALSE
    ;Arrow in the header
    xor ebx, ebx
    .while ebx < [xsi].Header.Items.dCount
      invoke MemZero, addr Item, sizeof(HDITEM)
      mov Item.mask_, HDI_FORMAT
      invoke SendMessage, [xsi].Header.hWnd, HDM_GETITEM, ebx, addr Item
      mov eax, Item.fmt
      mov ecx, eax
      and eax, not (HDF_SORTUP or HDF_SORTDOWN)
      .if ebx == [xsi].dSortCol
        .if [xsi].dSortDown != FALSE
          or eax, HDF_SORTDOWN
        .else
          or eax, HDF_SORTUP
        .endif
      .endif
      .if eax != ecx
        mov Item.fmt, eax
        invoke SendMessage, [xsi].Header.hWnd, HDM_SETITEM, ebx, addr Item
      .endif
      inc ebx
    .endw
  .endif
  mov eax, edi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnInsertColumn
; Purpose:    Event procedure for LVM_INSERTCOLUMN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoGrid.OnInsertColumn, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.EndDrop, NGE_CANCEL
  ACall xsi.OnInsertColumn, wParam, lParam
  mov ebx, eax
  .if ebx != -1
    OCall xsi.ClearUndo
    .if ebx < [xsi].Cols.dCount
      MemAlloc sizeof(NEO_GRID_COL), MEM_INIT_ZERO
      .if xax != NULL
        OCall [xsi].Cols::DataCollection.InsertAt, ebx, xax
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnInsertItem
; Purpose:    Event procedure for LVM_INSERTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoGrid.OnInsertItem, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dAppending == FALSE
    OCall xsi.EndDrop, NGE_CANCEL
    OCall xsi.ClearUndo
  .endif
  ACall xsi.OnInsertItem, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Info:NMLVKEYDOWN, dKeys:DWORD, dLastRow:DWORD, dLastCol:DWORD, dKey:DWORD

  SetObject xsi
  mov eax, DWORD ptr wParam
  mov dKey, eax
  mov Info.wVKey, ax
  m2z Info.flags
  OCall xsi.SendNotify, addr Info, LVN_KEYDOWN
  mov dKeys, $32($OCall(xsi.GetModifiers))
  mov eax, dKey

  .if dKeys & NVK_CONTROL
    .if eax == 'C' || eax == VK_INSERT
      OCall xsi.CopyRange
      xor eax, eax
      ExitMethod
    .elseif eax == 'X'
      OCall xsi.OnCut, 0, 0
      ExitMethod
    .elseif eax == 'V'
      OCall xsi.PasteText
      xor eax, eax
      ExitMethod
    .elseif eax == 'Z'
      OCall xsi.Undo
      xor eax, eax
      ExitMethod
    .elseif eax == 'A'
      OCall xsi.SelectAll, LVIS_SELECTED, LVIS_SELECTED
      xor eax, eax
      ExitMethod
    .elseif eax == VK_TAB
      mov eax, dKeys
      and eax, NVK_SHIFT
      OCall xsi.LeaveGrid, eax
      xor eax, eax
      ExitMethod
    .elseif eax == VK_ADD
      ACall xsi.OnKeyDown, wParam, lParam               ;Widths of the columns
      ExitMethod
    .endif
  .elseif dKeys & NVK_SHIFT
    .if eax == VK_INSERT
      OCall xsi.PasteText
      xor eax, eax
      ExitMethod
    .elseif eax == VK_DELETE
      OCall xsi.OnCut, 0, 0
      ExitMethod
    .endif
  .endif

  .if eax == VK_RETURN || eax == VK_TAB
    mov ebx, dKeys
    and ebx, NVK_SHIFT
    OCall xsi.StepCell, dKey, ebx
  .elseif eax == VK_F2
    OCall xsi.EditCell, NULL
  .elseif eax == VK_F4
    OCall xsi.UseCell
  .elseif eax == VK_DELETE
    OCall xsi.ClearRange
  .elseif eax == VK_BACK
    m2z dLastRow
    OCall xsi.EditCell, addr dLastRow                   ;Empty text
  .elseif eax == VK_SPACE
    OCall xsi.ToggleCells
  .elseif eax == VK_DOWN && [xsi].dCount == 0
    OCall xsi.StepCell, VK_DOWN, FALSE
  .elseif [xsi].dCount != 0 && [xsi].Header.Items.dCount != 0
    mov ecx, [xsi].dCount
    dec ecx
    mov dLastRow, ecx
    mov ecx, [xsi].Header.Items.dCount
    dec ecx
    mov dLastCol, ecx
    uMin [xsi].dFocus, dLastRow, ebx
    uMin [xsi].dCol, dLastCol, edi
    mov ecx, dKeys
    and ecx, NVK_CONTROL
    .if eax == VK_LEFT
      .if ecx != 0
        xor edi, edi
      .elseif edi != 0
        dec edi
      .endif
    .elseif eax == VK_RIGHT
      .if ecx != 0
        mov edi, dLastCol
      .elseif edi < dLastCol
        inc edi
      .endif
    .elseif eax == VK_UP
      .if ecx != 0
        xor ebx, ebx
      .elseif ebx != 0
        dec ebx
      .endif
    .elseif eax == VK_DOWN
      .if ecx != 0
        mov ebx, dLastRow
      .elseif ebx < dLastRow
        inc ebx
      .elseif !(dKeys & NVK_SHIFT)
        OCall xsi.StepCell, VK_DOWN, FALSE              ;A new row
        xor eax, eax
        ExitMethod
      .endif
    .elseif eax == VK_HOME
      xor edi, edi
      .if ecx != 0
        xor ebx, ebx
      .endif
    .elseif eax == VK_END
      mov edi, dLastCol
      .if ecx != 0
        mov ebx, dLastRow
      .endif
    .elseif eax == VK_PRIOR
      OCall xsi.GetPageRows
      .if eax > ebx
        xor ebx, ebx
      .else
        sub ebx, eax
      .endif
    .elseif eax == VK_NEXT
      OCall xsi.GetPageRows
      add ebx, eax
      .if ebx > dLastRow
        mov ebx, dLastRow
      .endif
    .else
      xor eax, eax
      ExitMethod
    .endif
    mov eax, dKeys
    and eax, NVK_SHIFT
    mov dKey, eax
    OCall xsi.SetCell, ebx, edi, dKey
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.LeaveEdit
  .if eax != FALSE
    ACall xsi.OnLButtonDown, wParam, lParam
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnPaste
; Purpose:    Event procedure for WM_PASTE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnPaste,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.PasteText
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnRButtonDown
; Purpose:    Event procedure for WM_RBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnRButtonDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, Cell:POINT, Range:NEO_GRID_RANGE

  SetObject xsi
  OCall xsi.LeaveEdit
  .if eax == FALSE
    ExitMethod
  .endif
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED
    invoke SetFocus, [xsi].hWnd
    PntS2Pnt Pnt, lParam
    OCall xsi.CellAt, Pnt.x, Pnt.y, addr Cell, FALSE
    .if eax != FALSE
      mov edi, $32($OCall(xsi.GetPosition, Cell.x))
      mov ebx, Cell.y
      OCall xsi.GetRange, addr Range
      .if ebx < Range.dTop || ebx > Range.dBottom || edi < Range.dLeft || edi > Range.dRight
        OCall xsi.SetCell, ebx, edi, FALSE              ;The range stays for a menu
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnSetCount
; Purpose:    Event procedure for LVM_SETITEMCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.OnSetCount, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.EndDrop, NGE_CANCEL
  OCall xsi.ClearUndo
  ACall xsi.OnSetCount, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoGrid.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == VK_DOWN || wParam == VK_UP
    OCall xsi.DefProc, WM_SYSKEYDOWN, wParam, lParam    ;Otherwise Alt opens the menu
    OCall xsi.UseCell                                   ;Last call, it can destroy the object
    xor eax, eax
  .else
    OCall xsi.DefProc, WM_SYSKEYDOWN, wParam, lParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OnUndo
; Purpose:    Event procedure for WM_UNDO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.OnUndo,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Undo
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.OpenDrop
; Purpose:    Show the control for a cell with NGCT_LIST.
; Arguments:  Arg1: -> RECT, client coordinates.
;             Arg2: -> Present text.
;             Arg3: -> First typed character or NULL.
; Return:     Nothing.

Method NeoGrid.OpenDrop, uses xbx xdi xsi, pRect:PRECT, pText:PSTRING, pStart:PSTRING
  local Rct:RECT, cItem[NEO_TEXT_MAX]:CHR

  SetObject xsi
  OCall xsi.EndDrop, NGE_ACCEPT
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov eax, Rct.left
  sub Rct.right, eax
  mov eax, Rct.top
  sub Rct.bottom, eax
  invoke CreateWindowEx, 0, offset szNeoGridCombo, NULL, WS_CHILD or WS_VISIBLE or CBS_DROPDOWNLIST, \
                         Rct.left, Rct.top, Rct.right, Rct.bottom, [xsi].hWnd, 2, hInstance, NULL
  .if xax != 0                                          ;0 = the program doesn't have this control
    mov xdi, xax
    mov [xsi].hDrop, xdi
    OCall xsi.OnGetFont, 0, 0
    invoke SendMessage, xdi, WM_SETFONT, xax, FALSE
    xor ebx, ebx
    .while TRUE
      OCall xsi.GetListItem, [xsi].dDropRow, [xsi].dDropCol, ebx, addr cItem
      .break .if eax == FALSE
      invoke SendMessage, xdi, CB_ADDSTRING, 0, addr cItem
      invoke lstrcmpi, addr cItem, pText
      .if eax == 0
        invoke SendMessage, xdi, CB_SETCURSEL, ebx, 0
      .endif
      inc ebx
    .endw
    invoke SetWindowSubclass, xdi, $MethodAddr(NeoGrid.DropProc), 1, xsi
    invoke SetFocus, xdi
    invoke SendMessage, xdi, WM_KEYDOWN, VK_F4, 0
    mov xbx, pStart
    .if xbx != NULL && CHR ptr [xbx] != 0
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        movzx eax, CHRW ptr [xbx]
      else
        movzx eax, CHRA ptr [xbx]
      endif
      invoke SendMessage, xdi, WM_CHAR, xax, 0
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.PaintItem
; Purpose:    Paint the cells of a row.
; Arguments:  Arg1: Row.
;             Arg2: Not used.
; Return:     Nothing.

Method NeoGrid.PaintItem, uses xbx xdi xsi, dIndex:DWORD, dCustom:DWORD
  local Range:NEO_GRID_RANGE, Rct:RECT, Box:RECT, Item:LVITEM, dSub:DWORD, dPos:DWORD
  local dCurrent:DWORD, dMarked:DWORD, dType:DWORD, dOwnType:DWORD, dActive:DWORD, dClrText:COLORREF
  local sdPad:SDWORD, sdPixel:SDWORD, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  OCall xsi.GetRange, addr Range
  mov dActive, eax
  mov sdPad, $32($OCall(xsi.Scale, NEO_VIEW_PADDING))
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  m2z dSub
  .while TRUE
    mov eax, dSub
    .break .if eax >= [xsi].Header.Items.dCount
    OCall xsi.GetColumnRect, dIndex, dSub, addr Rct
    mov eax, Rct.left
    mov ecx, Rct.right
    .if SDWORD ptr eax < [xsi].View.right && SDWORD ptr ecx > [xsi].View.left && SDWORD ptr eax < ecx
      mov eax, sdPixel
      sub Rct.right, eax                                ;The lines
      sub Rct.bottom, eax
      mov dPos, $32($OCall(xsi.GetPosition, dSub))
      m2z dCurrent
      m2z dMarked
      m2z dType
      m2z dOwnType
      mov eax, dIndex
      mov ecx, dPos
      .if dActive != FALSE && eax >= Range.dTop && eax <= Range.dBottom && \
          ecx >= Range.dLeft && ecx <= Range.dRight
        .if eax == [xsi].dFocus && ecx == [xsi].dCol
          inc dCurrent
        .else
          inc dMarked
        .endif
      .endif
      OCall xsi.GetCellColumn, dIndex, dSub
      .if xax != NULL
        m2m dType, [xax].NEO_GRID_COL.dType, ecx
        lea xcx, [xsi].CellCol
        .if xax == xcx
          inc dOwnType
        .endif
      .endif

      ;Background and frame
      invoke GdiFlush
      mov edi, NTC_TEXT
      .if [xsi].dCtlState & NEOS_DISABLED
        mov edi, NTC_TEXT_DISABLED
      .elseif dMarked != FALSE
        mov edi, NTC_TEXT_PRESSED
      .endif
      .if dMarked != FALSE
        OCall xsi.GetColor, NTC_SELECTION
        OCall xsi.FillBox, addr Rct, 0, eax
      .elseif dCurrent != FALSE && !([xsi].dCtlState & NEOS_DISABLED)
        mov eax, NTC_BORDER
        .if ([xsi].dCtlState & NEOS_FOCUSED) || [xsi].hEdit != 0 || [xsi].hDrop != 0
          mov eax, NTC_ACCENT
        .endif
        OCall xsi.GetColor, eax
        OCall xsi.FillBox, addr Rct, 0, eax
        CloneRect Box, Rct, xax
        mov ebx, $32($OCall(xsi.Scale, -NGD_FRAME))
        GrowRect Box, ebx
        mov eax, [xsi].dClrBack
        .if eax == NEO_CLR_DEFAULT
          OCall xsi.GetColor, NTC_FACE
        .endif
        OCall xsi.FillBox, addr Box, 0, eax
      .endif
      OCall xsi.GetColor, edi
      .if edi == NTC_TEXT && [xsi].dClrText != NEO_CLR_DEFAULT
        mov eax, [xsi].dClrText
      .endif
      mov dClrText, eax

      ;Content
      mov edi, LVIF_TEXT
      .if dSub == 0 || ([xsi].dExStyle & LVS_EX_SUBITEMIMAGES)
        or edi, LVIF_IMAGE
      .endif
      OCall xsi.GetDisp, dIndex, dSub, edi, addr Item, addr cText
      .if dType == NGCT_CHECK
        mov ebx, $32($OCall(xsi.Scale, NEO_VIEW_CHECK))
        mov eax, Rct.left
        add eax, Rct.right
        sub eax, ebx
        sar eax, 1
        mov Box.left, eax
        add eax, ebx
        mov Box.right, eax
        mov eax, Rct.top
        add eax, Rct.bottom
        sub eax, ebx
        sar eax, 1
        mov Box.top, eax
        add eax, ebx
        mov Box.bottom, eax
        xor ebx, ebx
        .if cText[0] == '1'
          inc ebx
        .endif
        OCall xsi.PaintCheck, addr Box, ebx, 0
      .else
        ;Arrow or button of the current cell and of the cell below the mouse
        .if dType == NGCT_LIST || dType == NGCT_BUTTON
          mov ecx, dCurrent
          .if ecx == FALSE && [xsi].dPanning == FALSE
            mov eax, dIndex
            mul [xsi].Header.Items.dCount
            add eax, dPos
            inc eax
            .if eax == [xsi].dHotPart
              inc ecx
            .endif
          .endif
          .if ecx != FALSE
            CloneRect Box, Rct, xax
            mov ebx, $32($OCall(xsi.Scale, NGD_SIGN))
            mov eax, Rct.right
            sub eax, ebx
            mov Box.left, eax
            mov Rct.right, eax
            mov eax, sdPad                              ;The text ends at the sign
            add Rct.right, eax
            .if dType == NGCT_LIST
              OCall xsi.DrawArrow, addr Box, NEO_ARROW_DOWN, dClrText
            .else
              invoke SetTextColor, [xsi].Canvas.hDC, dClrText
              invoke DrawText, [xsi].Canvas.hDC, $OfsCStr("..."), 3, addr Box, \
                               DT_SINGLELINE or DT_CENTER or DT_VCENTER or DT_NOPREFIX
            .endif
          .endif
        .endif
        mov eax, sdPad
        add Rct.left, eax
        sub Rct.right, eax
        .if (edi & LVIF_IMAGE) && Item.iImage >= 0 && [xsi].hImgSmall != 0
          CloneRect Box, Rct, xax
          mov eax, Rct.left
          add eax, [xsi].SmallSize.x
          mov Box.right, eax
          add eax, sdPad
          mov Rct.left, eax
          OCall xsi.PaintImage, [xsi].hImgSmall, Item.iImage, addr Box, ILD_TRANSPARENT
        .endif
        mov eax, Rct.left
        .if SDWORD ptr eax < Rct.right && cText[0] != 0
          invoke SetTextColor, [xsi].Canvas.hDC, dClrText
          .if dOwnType == FALSE
            OCall xsi.GetFormat, dSub
          .elseif dType == NGCT_NUMBER
            mov eax, DT_RIGHT
          .else
            DCall xsi::NeoListView.GetFormat, dSub      ;Alignment of the header
          .endif
          or eax, DT_SINGLELINE or DT_VCENTER or DT_END_ELLIPSIS or DT_NOPREFIX
          mov edi, eax
          invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Rct, edi
        .endif
      .endif
    .endif
    inc dSub
  .endw
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.PartAt
; Purpose:    Get the part at a position.
; Arguments:  Arg1: X position, client coordinates.
;             Arg2: Y position.
; Return:     eax = Cell or NEO_PART_NONE.

Method NeoGrid.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Cell:POINT

  SetObject xsi
  OCall xsi.CellAt, sdX, sdY, addr Cell, FALSE
  .if eax != FALSE
    OCall xsi.GetPosition, Cell.x
    mov ecx, eax
    mov eax, Cell.y
    mul [xsi].Header.Items.dCount
    lea eax, [eax + ecx + 1]
  .else
    mov eax, [xsi].dCount                               ;The free area
    mul [xsi].Header.Items.dCount
    inc eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.PartDrag
; Purpose:    The pressed mouse moves: change the range, a finger scrolls.
; Arguments:  Arg1: X position, client coordinates.
;             Arg2: Y position.
; Return:     Nothing.

Method NeoGrid.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Cell:POINT

  SetObject xsi
  OCall xsi.IsTouchInput
  .if eax != FALSE
    OCall xsi.PanMove, sdX, sdY
  .elseif [xsi].PressCell.y != -1
    .if [xsi].dPressMode != NGP_DRAG
      OCall xsi.IsDragged, sdX, sdY, 4
      .if eax != FALSE
        mov [xsi].dPressMode, NGP_DRAG
      .endif
    .endif
    .if [xsi].dPressMode == NGP_DRAG
      OCall xsi.CellAt, sdX, sdY, addr Cell, TRUE
      .if eax != FALSE
        OCall xsi.GetPosition, Cell.x
        mov ecx, Cell.y
        .if eax != [xsi].dCol || ecx != [xsi].dFocus
          mov Cell.x, eax
          OCall xsi.SetCell, Cell.y, Cell.x, TRUE
        .endif
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.PartPress
; Purpose:    A cell is pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position, client coordinates.
;             Arg3: Y position.
; Return:     Nothing.

Method NeoGrid.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.PanStart, sdX, sdY
  mov [xsi].dPressMode, NGP_NONE
  OCall xsi.CellAt, sdX, sdY, addr [xsi].PressCell, FALSE
  .if eax != FALSE
    OCall xsi.IsTouchInput
    .if eax == FALSE
      mov ebx, $32($OCall(xsi.GetPosition, [xsi].PressCell.x))
      OCall xsi.GetModifiers
      and eax, NVK_SHIFT
      mov dPart, eax
      OCall xsi.SetCell, [xsi].PressCell.y, ebx, dPart
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.PartRelease
; Purpose:    A cell is released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still there.
; Return:     Nothing.

Method NeoGrid.PartRelease, uses xbx xdi xsi, dPart:DWORD, dInside:DWORD
  local Rct:RECT, dType:DWORD, dRow:DWORD, dSign:DWORD, dUsed:DWORD, dDouble:DWORD, sdX:SDWORD, sdY:SDWORD

  SetObject xsi
  m2m sdX, [xsi].sdDragX, eax
  m2m sdY, [xsi].sdDragY, eax
  m2m dRow, [xsi].PressCell.y, eax
  .if [xsi].dPanning != FALSE
    mov [xsi].dPanning, FALSE
    OCall xsi.Invalidate
  .elseif dInside != FALSE && [xsi].dPressMode != NGP_DRAG
    mov dDouble, $32($OCall(xsi.IsDoubleClick, dPart))
    mov edi, [xsi].PressCell.x
    .if dRow != -1 && edi != -1
      OCall xsi.IsTouchInput
      .if eax != FALSE
        OCall xsi.GetPosition, edi
        OCall xsi.SetCell, dRow, eax, FALSE
      .endif
      m2z dType
      OCall xsi.GetCellColumn, dRow, edi
      .if xax != NULL
        m2m dType, [xax].NEO_GRID_COL.dType, ecx
      .endif
      ;Arrow or button at the right side
      OCall xsi.GetColumnRect, dRow, edi, addr Rct
      m2z dSign
      OCall xsi.Scale, NGD_SIGN + 2
      mov ecx, Rct.right
      sub ecx, eax
      .if SDWORD ptr ecx <= sdX
        inc dSign
      .endif
      ;The second click of a double click counts too, if the first one was beside the arrow
      m2m dUsed, [xsi].dLastSign, eax
      m2m [xsi].dLastSign, dSign, eax
    .endif
    mov xbx, [xsi].hWnd
    mov eax, NM_CLICK
    .if dDouble != FALSE
      mov eax, NM_DBLCLK
    .endif
    OCall xsi.Activate, eax, dRow, sdX, sdY
    invoke IsWindow, xbx
    .if eax != FALSE && dRow != -1 && edi != -1
      .if dType == NGCT_CHECK
        ;The middle of the cell
        mov eax, Rct.left
        add eax, Rct.right
        sar eax, 1
        sub eax, sdX
        cdq
        xor eax, edx
        sub eax, edx                                    ;Distance
        mov ebx, eax
        OCall xsi.Scale, NEO_VIEW_CHECK
        .if ebx <= eax
          OCall xsi.ToggleCells                         ;Last call, it can destroy the object
        .endif
      .elseif dSign != FALSE && (dType == NGCT_LIST || dType == NGCT_BUTTON)
        .if dDouble == FALSE || dUsed == FALSE
          .if dDouble != FALSE
            m2m [xsi].dClickPart, dPart, eax            ;The third click belongs to this one
          .endif
          OCall xsi.UseCell                             ;Last call, it can destroy the object
        .endif
      .elseif dDouble != FALSE
        OCall xsi.EditCell, NULL
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.PasteText
; Purpose:    Put the text of the clipboard into the cells.
; Arguments:  None.
; Return:     Nothing.

Method NeoGrid.PasteText, uses xbx xdi xsi
  local hData:HANDLE

  SetObject xsi
  xor ebx, ebx
  invoke OpenClipboard, [xsi].hWnd
  .if eax != FALSE
    mov hData, $invoke(GetClipboardData, NGD_CF_TEXT)
    .if xax != 0
      mov xdi, $invoke(GlobalLock, hData)
      .if xdi != NULL
        mov xbx, $invoke(StrNew, xdi)
        invoke GlobalUnlock, hData
      .endif
    .endif
    invoke CloseClipboard
  .endif
  .if xbx != NULL
    OCall xsi.PutBlock, xbx
    invoke StrDispose, xbx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.PutBlock
; Purpose:    Put a text with tabs and line ends into the cells, starting at the first selected one.
; Arguments:  Arg1: -> Text.
; Return:     Nothing.

Method NeoGrid.PutBlock, uses xbx xdi xsi, pBlock:PSTRING
  local Range:NEO_GRID_RANGE, cText[NEO_TEXT_MAX]:CHR, dRow:DWORD, dPos:DWORD, dFailed:DWORD
  local dSingle:DWORD, dQuote:DWORD, dEnd:DWORD, dRight:DWORD, dColumn:DWORD

  SetObject xsi
  .if [xsi].dStyle & NGDS_READONLY
    invoke MessageBeep, MB_OK
    ExitMethod
  .endif
  OCall xsi.ClearUndo
  .if [xsi].dCount == 0
    OCall xsi.CanAddRow
    .if eax != FALSE
      OCall xsi.AddRow
      OCall xsi.ChangeState, 0, LVIS_FOCUSED, LVIS_FOCUSED
    .endif
  .endif
  OCall xsi.GetRange, addr Range
  .if eax == FALSE
    ExitMethod
  .endif
  m2z dFailed
  m2z dSingle
  m2m dRow, Range.dTop, eax
  m2m dPos, Range.dLeft, eax
  m2m dRight, Range.dLeft, eax
  mov xbx, pBlock
  .while CHR ptr [xbx] != 0
    ;One cell
    lea xdi, cText
    m2z dQuote
    .if CHR ptr [xbx] == '"'                            ;Text with line ends from a spreadsheet
      inc dQuote
      add xbx, sizeof(CHR)
    .endif
    .while TRUE
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        movzx eax, CHRW ptr [xbx]
      else
        movzx eax, CHRA ptr [xbx]
      endif
      .break .if eax == 0
      .if dQuote != FALSE
        .if eax == '"'
          add xbx, sizeof(CHR)
          .if CHR ptr [xbx] != '"'
            m2z dQuote
            .continue
          .endif
        .elseif eax == 13
          add xbx, sizeof(CHR)
          .continue
        .elseif eax < ' '
          mov eax, ' '
        .endif
      .else
        .break .if eax == 9 || eax == 10 || eax == 13
      .endif
      add xbx, sizeof(CHR)
      lea xcx, cText[sizeof(CHR)*(NEO_TEXT_MAX - 1)]
      .if xdi < xcx
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          mov CHRW ptr [xdi], ax
        else
          mov CHRA ptr [xdi], al
        endif
        add xdi, sizeof(CHR)
      .endif
    .endw
    mov CHR ptr [xdi], 0
    mov dEnd, eax                                       ;9 = another cell of this row
    .if eax != 0
      add xbx, sizeof(CHR)
      .if eax == 13 && CHR ptr [xbx] == 10
        add xbx, sizeof(CHR)
      .endif
    .endif

    ;Single text for all selected cells
    mov eax, dRow
    mov ecx, dPos
    .if dEnd != 9 && CHR ptr [xbx] == 0 && eax == Range.dTop && ecx == Range.dLeft
      inc dSingle
      .break
    .endif

    mov eax, dRow
    .if eax >= [xsi].dCount
      mov eax, [xsi].dStyle
      and eax, NGDS_APPEND or LVS_OWNERDATA
      .if eax != NGDS_APPEND || [xsi].Undos.dCount == 0
        inc dFailed
        .break
      .endif
      OCall xsi.AddRow
      .break .if eax == -1
      mov dRow, eax
    .endif
    mov eax, dPos
    .if eax < [xsi].Header.Items.dCount
      .if eax > dRight
        mov dRight, eax
      .endif
      OCall [xsi].Header::NeoHeader.GetIndex, dPos
      mov dColumn, eax
      OCall xsi.ChangeCell, dRow, dColumn, addr cText
      .if eax == FALSE
        inc dFailed
      .endif
    .else
      inc dFailed
    .endif
    inc dPos
    .if dEnd != 9
      .break .if CHR ptr [xbx] == 0
      inc dRow
      m2m dPos, Range.dLeft, eax
    .endif
  .endw

  .if dSingle != FALSE
    mov ebx, Range.dTop
    .while ebx <= Range.dBottom && ebx < [xsi].dCount
      mov edi, Range.dLeft
      .while edi <= Range.dRight
        OCall [xsi].Header::NeoHeader.GetIndex, edi
        mov dColumn, eax
        OCall xsi.ChangeCell, ebx, dColumn, addr cText
        .if eax == FALSE
          inc dFailed
        .endif
        inc edi
      .endw
      inc ebx
    .endw
  .else
    ;The changed cells are selected
    mov eax, dRow
    .if eax >= [xsi].dCount
      mov eax, [xsi].dCount
      dec eax
    .endif
    mov dRow, eax
    OCall xsi.SetCell, dRow, dRight, FALSE
    OCall xsi.SetCell, Range.dTop, Range.dLeft, TRUE
  .endif
  .if dFailed != 0
    invoke MessageBeep, MB_OK
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.SelectAll
; Purpose:    Select all cells or only the current one. Other states of the rows change as in
;             NeoListView.
; Arguments:  Arg1: New state, LVIS_xxx.
;             Arg2: Bits to change.
; Return:     Nothing.

Method NeoGrid.SelectAll, uses xbx xdi xsi, dNewState:DWORD, dMask:DWORD
  SetObject xsi
  .if dMask & LVIS_SELECTED
    mov ebx, [xsi].dCount
    mov edi, [xsi].Header.Items.dCount
    .if ebx != 0 && edi != 0
      .if dNewState & LVIS_SELECTED
        ;The view doesn't move
        dec ebx
        dec edi
        mov [xsi].dMark, ebx
        mov [xsi].dMarkCol, edi
        m2z [xsi].dCol
        OCall xsi.ChangeState, 0, LVIS_FOCUSED, LVIS_FOCUSED
      .else
        m2m [xsi].dMark, [xsi].dFocus, eax
        m2m [xsi].dMarkCol, [xsi].dCol, eax
      .endif
      OCall xsi.Invalidate
      OCall xsi.TellFocus
      OCall [xsi].Header::NeoHeader.GetIndex, [xsi].dCol
      OCall xsi.TellCell, NGDN_SELCHANGED, [xsi].dFocus, eax, NULL
    .endif
  .else
    ACall xsi.SelectAll, dNewState, dMask
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.SetCell
; Purpose:    Go to a cell.
; Arguments:  Arg1: Row.
;             Arg2: Visible position of the column.
;             Arg3: TRUE = the start of the range stays.
; Return:     Nothing.

Method NeoGrid.SetCell, uses xbx xdi xsi, dRow:DWORD, dPos:DWORD, dExtend:DWORD
  local dOldRow:DWORD, dOldCol:DWORD, dOldMark:DWORD, dOldMarkCol:DWORD

  SetObject xsi
  m2m dOldRow, [xsi].dFocus, eax
  m2m dOldCol, [xsi].dCol, eax
  m2m dOldMark, [xsi].dMark, eax
  m2m dOldMarkCol, [xsi].dMarkCol, eax
  mov ebx, dRow
  mov edi, dPos
  .if ebx < [xsi].dCount && edi < [xsi].Header.Items.dCount
    mov eax, [xsi].dMark
    .if eax >= [xsi].dCount
      m2m [xsi].dMark, [xsi].dFocus, eax
      m2m [xsi].dMarkCol, [xsi].dCol, eax
    .endif
    .if dExtend == FALSE
      mov [xsi].dMark, ebx
      mov [xsi].dMarkCol, edi
    .endif
    mov [xsi].dCol, edi
    .if ebx != [xsi].dFocus
      OCall xsi.ChangeState, ebx, LVIS_FOCUSED, LVIS_FOCUSED
    .endif
    OCall xsi.ShowCell, ebx, edi
    OCall xsi.Invalidate
    mov eax, dOldMark
    mov ecx, dOldMarkCol
    .if ebx != dOldRow || edi != dOldCol || eax != [xsi].dMark || ecx != [xsi].dMarkCol
      OCall xsi.TellFocus
      OCall [xsi].Header::NeoHeader.GetIndex, edi
      OCall xsi.TellCell, NGDN_SELCHANGED, ebx, eax, NULL
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.ShowCell
; Purpose:    Scroll until a cell is visible.
; Arguments:  Arg1: Row.
;             Arg2: Visible position of the column.
; Return:     Nothing.

Method NeoGrid.ShowCell, uses xbx xdi xsi, dRow:DWORD, dPos:DWORD
  local Rct:RECT

  SetObject xsi
  OCall xsi.ShowRow, dRow
  OCall [xsi].Header::NeoHeader.GetIndex, dPos
  .if eax != -1
    mov ebx, eax
    OCall xsi.GetColumnRect, 0, ebx, addr Rct
    mov ebx, Rct.left
    sub ebx, [xsi].View.left                            ;< 0: hidden at the left side
    mov edi, Rct.right
    sub edi, [xsi].View.right                           ;> 0: hidden at the right side
    .if SDWORD ptr ebx > 0 && SDWORD ptr edi > 0
      sMin ebx, edi, ebx                                ;The left side stays visible
    .elseif SDWORD ptr ebx > 0
      xor ebx, ebx
    .endif
    .if ebx != 0
      add ebx, [xsi].sdLeft
      OCall xsi.SetLeft, ebx
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.Sort
; Purpose:    Sort the rows.
; Arguments:  Arg1: -> Compare procedure.
;             Arg2: Parameter.
;             Arg3: TRUE = compare with the indices.
; Return:     eax = TRUE or FALSE.

Method NeoGrid.Sort, uses xbx xsi, pProc:POINTER, xValue:LPARAM, dByIndex:DWORD
  SetObject xsi
  OCall xsi.EndDrop, NGE_CANCEL
  OCall xsi.ClearUndo
  ACall xsi.Sort, pProc, xValue, dByIndex
  mov ebx, eax
  mov eax, [xsi].dFocus
  .if ebx != FALSE && eax < [xsi].dCount                ;The same row stays the current one
    mov [xsi].dMark, eax
    m2m [xsi].dMarkCol, [xsi].dCol, eax
    OCall [xsi].Header::NeoHeader.GetIndex, [xsi].dCol
    OCall xsi.TellCell, NGDN_SELCHANGED, [xsi].dFocus, eax, NULL
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoGrid.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoGridClass, $MethodAddr(NeoGrid.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoGrid.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoGridID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd
; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.StepCell
; Purpose:    Go to the next cell.
; Arguments:  Arg1: VK_RETURN, VK_DOWN, VK_UP or VK_TAB.
;             Arg2: TRUE = Shift is pressed, to the previous cell.
; Return:     Nothing.

Method NeoGrid.StepCell, uses xbx xdi xsi, dKey:DWORD, dBack:DWORD
  SetObject xsi
  mov ebx, [xsi].dFocus
  mov edi, [xsi].dCol
  mov eax, dKey
  .if ebx >= [xsi].dCount                               ;No row at all
    xor ebx, ebx
  .elseif eax == VK_TAB
    OCall xsi.IsLastCell, dBack
    .if eax != FALSE
      OCall xsi.LeaveGrid, dBack
      ExitMethod
    .endif
    .if dBack != FALSE
      .if edi == 0
        mov edi, [xsi].Header.Items.dCount
        dec ebx
      .endif
      dec edi
    .else
      inc edi
      .if edi >= [xsi].Header.Items.dCount
        xor edi, edi
        inc ebx
      .endif
    .endif
  .elseif eax == VK_UP || (eax == VK_RETURN && dBack != FALSE)
    .if ebx != 0
      dec ebx
    .endif
  .else
    inc ebx
  .endif
  .if ebx >= [xsi].dCount
    OCall xsi.CanAddRow
    .if eax != FALSE
      OCall xsi.AddRow
    .endif
    .if [xsi].dCount == 0
      ExitMethod
    .endif
    .if ebx >= [xsi].dCount
      dec ebx
    .endif
  .endif
  OCall xsi.SetCell, ebx, edi, FALSE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.TakeStyle
; Purpose:    Take over the window style. The control always has columns.
; Arguments:  Arg1: Window style.
; Return:     Nothing.

Method NeoGrid.TakeStyle, uses xsi, dNewStyle:DWORD
  SetObject xsi
  mov eax, dNewStyle
  and eax, not (LVS_TYPEMASK or LVS_EDITLABELS or LVS_SINGLESEL or LVS_SORTASCENDING or LVS_SORTDESCENDING)
  or eax, LVS_REPORT
  ACall xsi.TakeStyle, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.TakeEdit
; Purpose:    Store the text of the text control and close it.
; Arguments:  None.
; Return:     eax = FALSE if the text is refused, the text control stays open then.

Method NeoGrid.TakeEdit, uses xbx xdi xsi
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  .if [xsi].hEdit == 0 || [xsi].dEditing != FALSE
    mov eax, TRUE
    ExitMethod
  .endif
  .if [xsi].dTaking != FALSE
    xor eax, eax
    ExitMethod
  .endif
  mov edi, TRUE
  mov eax, [xsi].dEditItem
  .if eax < [xsi].dCount
    mov xbx, [xsi].hWnd
    mov [xsi].dTaking, TRUE                             ;A message of the parent takes the focus away
    m2z [xsi].dCloseEdit
    invoke GetWindowText, [xsi].hEdit, addr cText, NEO_TEXT_MAX
    OCall xsi.ClearUndo
    mov edi, $32($OCall(xsi.ChangeCell, [xsi].dEditItem, [xsi].dEditCol, addr cText))
    invoke IsWindow, xbx
    .if eax == FALSE
      mov eax, TRUE
      ExitMethod
    .endif
    m2z [xsi].dTaking
    .if edi == FALSE
      invoke MessageBeep, MB_OK
      mov edi, [xsi].dCloseEdit                         ;The parent removed the row, for example
    .endif
  .endif
  .if edi != FALSE
    OCall xsi.EndEdit, FALSE
  .endif
  mov eax, edi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.TellCell
; Purpose:    Inform the parent.
; Arguments:  Arg1: NGDN_xxx.
;             Arg2: Row.
;             Arg3: Column.
;             Arg4: -> Text or NULL.
; Return:     eax = Answer of the parent.

Method NeoGrid.TellCell, uses xsi, dCode:DWORD, dRow:DWORD, dColumn:DWORD, pText:PSTRING
  local Info:NEO_GRID_NOTIFY

  SetObject xsi
  m2m Info.dRow, dRow, eax
  m2m Info.dColumn, dColumn, eax
  m2m Info.pText, pText, xax
  OCall xsi.SendNotify, addr Info, dCode                ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.TellFocus
; Purpose:    Inform screen readers about the current cell.
; Arguments:  None.
; Return:     Nothing.

Method NeoGrid.TellFocus, uses xbx xsi
  SetObject xsi
  mov eax, [xsi].dFocus
  .if eax < [xsi].dCount && [xsi].Header.Items.dCount != 0
    mul [xsi].Header.Items.dCount
    add eax, [xsi].dCol
    inc eax
    mov ebx, eax                                        ;Part
    invoke NotifyWinEvent, EVENT_OBJECT_SELECTION, [xsi].hWnd, OBJID_CLIENT, 0
    mov eax, [xsi].dCtlState
    and eax, NEOS_FOCUSED
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, ebx, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.ToggleCells
; Purpose:    Switch the check box of the current cell. All selected check boxes get the same state.
; Arguments:  None.
; Return:     Nothing.

Method NeoGrid.ToggleCells, uses xbx xdi xsi
  local Range:NEO_GRID_RANGE, dColumn:DWORD, cText[NEO_TEXT_MAX]:CHR, dFailed:DWORD

  SetObject xsi
  OCall [xsi].Header::NeoHeader.GetIndex, [xsi].dCol
  mov dColumn, eax
  OCall xsi.GetCellColumn, [xsi].dFocus, dColumn
  .if xax != NULL && [xax].NEO_GRID_COL.dType == NGCT_CHECK
    OCall xsi.GetRange, addr Range
    .if eax != FALSE
      OCall xsi.GetText, [xsi].dFocus, dColumn, addr cText
      .if cText[0] == '1'
        mov cText[0], '0'
      .else
        mov cText[0], '1'
      .endif
      mov cText[sizeof(CHR)], 0
      OCall xsi.ClearUndo
      m2z dFailed
      mov ebx, Range.dTop
      .while ebx <= Range.dBottom && ebx < [xsi].dCount
        mov edi, Range.dLeft
        .while edi <= Range.dRight
          OCall [xsi].Header::NeoHeader.GetIndex, edi
          mov dColumn, eax
          OCall xsi.GetCellColumn, ebx, dColumn
          .if xax != NULL && [xax].NEO_GRID_COL.dType == NGCT_CHECK
            OCall xsi.ChangeCell, ebx, dColumn, addr cText
            .if eax == FALSE
              inc dFailed
            .endif
          .endif
          inc edi
        .endw
        inc ebx
      .endw
      .if dFailed != 0
        invoke MessageBeep, MB_OK
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.Undo
; Purpose:    Take back the last action. The next call does it again.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.
; Note:       Rows that were added by pasting stay, they are only emptied.

Method NeoGrid.Undo, uses xbx xdi xsi
  local cText[NEO_TEXT_MAX]:CHR, dIndex:DWORD, pOld:PSTRING

  SetObject xsi
  .if [xsi].Undos.dCount == 0
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  m2z dIndex
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].Undos.dCount
    mov xbx, $OCall([xsi].Undos::DataCollection.ItemAt, dIndex)
    assume xbx:ptr NEO_GRID_UNDO
    OCall xsi.GetText, [xbx].dRow, [xbx].dColumn, addr cText
    m2m pOld, [xbx].pText, xax
    invoke StrNew, addr cText
    mov [xbx].pText, xax
    OCall xsi.SetCellText, [xbx].dRow, [xbx].dColumn, pOld
    OCall xsi.TellCell, NGDN_CHANGED, [xbx].dRow, [xbx].dColumn, pOld
    invoke StrDispose, pOld
    inc dIndex
  .endw
  OCall xsi.Invalidate
  mov xbx, $OCall([xsi].Undos::DataCollection.ItemAt, 0)
  mov edi, $32($OCall(xsi.GetPosition, [xbx].dColumn))
  OCall xsi.SetCell, [xbx].dRow, edi, FALSE
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoGrid.UseCell
; Purpose:    Open the list or press the button of the current cell. Other cells are changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoGrid.UseCell, uses xbx xsi
  SetObject xsi
  mov ebx, $32($OCall([xsi].Header::NeoHeader.GetIndex, [xsi].dCol))
  mov eax, [xsi].dFocus
  .if ebx != -1 && eax < [xsi].dCount
    OCall xsi.GetCellColumn, [xsi].dFocus, ebx
    .if xax != NULL && [xax].NEO_GRID_COL.dType == NGCT_BUTTON
      OCall xsi.TellCell, NGDN_BUTTON, [xsi].dFocus, ebx, NULL ;Last call, it can destroy the object
    .else
      OCall xsi.EditCell, NULL
    .endif
  .endif
MethodEnd

endif
