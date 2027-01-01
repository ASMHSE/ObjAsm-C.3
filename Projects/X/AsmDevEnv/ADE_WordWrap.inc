; ==================================================================================================
; Title:      ADE_WordWrap.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
;             Word wrap of the editors (View > Word wrap, ADE.ini [Application] WordWrap).
; Notes:      - A wrapped EditorView has a table with one WRAP_LINE per EditorLine (pWrapTab). The
;               table only exists while the View is wrapped, so "pWrapTab != NULL" is the switch that
;               all other code checks. Without word wrap nothing else of this file is used.
;             - "Row" = screen row. The top row of the View is row dWrapFirstRow of the line
;               FirstVisChar.dLineIndex. It belongs to this line only as long as dWrapRowLine has
;               the same index, otherwise the View starts at the first row of the line. So all code
;               that only sets FirstVisChar.dLineIndex continues to work.
;             - FirstVisChar.dCharIndex (first visible column) is always 0 here. It is set to the
;               begin of a row while this row is drawn.
;             - dFirstVisLineCount and Editor.dVisLineCount still count text lines.
;             - After a text change, EditorVisCountsUpdate calls EvWrapEditorSync: only the lines
;               with ELF_WRAP_DIRTY and the new lines are measured again. A new width or TAB width
;               measures all lines (EvWrapLayout).
;             - The row breaks are calculated by WrapNextRow etc. (ADE_Helper.inc).
;             - Caret between two rows: the char index of a row end is also the begin of the next row.
;               It always belongs to the next row. So <END> and a click right of a row that continues
;               go to the last char of the row, normally the blank where the line was broken.
;             - dLockedCharIndex (kept column of <UP>/<DOWN>) is a column of the row, not of the line.
; ==================================================================================================


WRAP_LINE struc
  pLine             POINTER   NULL                      ;-> EditorLine, only compared with the Lines
  dTop              DWORD     0                         ;Number of rows above this line
  dRows             DWORD     0                         ;Number of rows, also if the line is hidden
WRAP_LINE ends

EVWS_TOP            equ   BIT00                         ;EvWrapCaretShow: caret above the View
EVWS_BOTTOM         equ   BIT01                         ;EvWrapCaretShow: caret below the View
WRAP_PREFETCH       equ   16                            ;EvWrapTableSync: lines read ahead

CStr szKeyWordWrap, "WordWrap"

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapFree
; Purpose:    Free the table of a View. It is not wrapped any more.
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

EvWrapFree proc uses xsi pView:POINTER
  mov xsi, pView
  .if [xsi].$Obj(EditorView).pWrapTab != NULL
    MemFree [xsi].$Obj(EditorView).pWrapTab
    mov [xsi].$Obj(EditorView).pWrapTab, NULL
  .endif
  xor eax, eax
  mov [xsi].$Obj(EditorView).dWrapCount, eax
  mov [xsi].$Obj(EditorView).dWrapLimit, eax
  mov [xsi].$Obj(EditorView).dWrapTotal, eax
  mov [xsi].$Obj(EditorView).dWrapTop, eax
  mov [xsi].$Obj(EditorView).dWrapFirstRow, eax
  mov [xsi].$Obj(EditorView).dWrapAnchor, eax
  mov [xsi].$Obj(EditorView).dWrapRowLine, -1
  ret
EvWrapFree endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapTableSync
; Purpose:    Bring the table of a View up to date with the Lines of the Editor. The unchanged lines
;             at the begin and at the end are kept, only the lines between them are measured, and
;             those with ELF_WRAP_DIRTY.
; Arguments:  Arg1: -> EditorView.
;             Arg2: TRUE = measure all lines (new table, width or TAB width).
;             Arg3: TRUE = remove ELF_WRAP_DIRTY, no other View needs it any more.
; Return:     eax = TRUE if succeeded. Otherwise there is no memory and the View is not wrapped.

EvWrapTableSync proc uses xbx xdi xsi pView:POINTER, dAll:DWORD, dClear:DWORD
  local dCount:DWORD, dOld:DWORD, dPrefix:DWORD, dSuffix:DWORD, dMin:DWORD, dTop:DWORD
  local dTabWidth:DWORD, dCols:DWORD, pItems:POINTER, pNew:POINTER, dLimit:DWORD, dAnchor:DWORD

  mov xsi, pView
  mov dAnchor, FALSE
  .if dAll == FALSE && [xsi].$Obj(EditorView).dCharMaxPartVis != 0
    ;The number of lines can have one digit more or less now => other row width
    invoke EvWrapCalcCols, xsi
    .if eax != [xsi].$Obj(EditorView).dWrapCols
      mov [xsi].$Obj(EditorView).dWrapCols, eax
      mov [xsi].$Obj(EditorView).dLockedCharIndex, -1   ;It was a column of the old rows
      mov dAll, TRUE
      mov dAnchor, TRUE
    .endif
  .endif
  mov xbx, [xsi].$Obj(EditorView).pEditor
  m2m dCount, [xbx].$Obj(Editor).Lines.dCount, eax
  m2m pItems, [xbx].$Obj(Editor).Lines.pItems, xax
  m2m dCols, [xsi].$Obj(EditorView).dWrapCols, eax
  m2m dTabWidth, [xsi].$Obj(EditorView).dWrapTabWidth, eax
  m2m dOld, [xsi].$Obj(EditorView).dWrapCount, eax
  mov dPrefix, 0
  mov dSuffix, 0

  .if dAll != FALSE
    mov dOld, 0
  .else
    ;Unchanged lines at the begin
    mov eax, dOld
    .if eax > dCount
      mov eax, dCount
    .endif
    mov dMin, eax
    mov xdi, pItems
    mov xdx, [xsi].$Obj(EditorView).pWrapTab
    xor ecx, ecx
    .while ecx < dMin
      mov xax, [xdi]
      .break .if xax != [xdx].WRAP_LINE.pLine
      add xdi, sizeof(POINTER)
      add xdx, sizeof(WRAP_LINE)
      inc ecx
    .endw
    mov dPrefix, ecx

    ;Unchanged lines at the end
    mov eax, dMin
    sub eax, ecx
    mov dMin, eax
    .if eax != 0
      mov eax, dCount
      dec eax
      mov xdi, pItems
      lea xdi, [xdi + sizeof(POINTER)*xax]
      mov eax, dOld
      dec eax
      imul eax, eax, sizeof(WRAP_LINE)
      mov xdx, [xsi].$Obj(EditorView).pWrapTab
      add xdx, xax
      xor ecx, ecx
      .while ecx < dMin
        mov xax, [xdi]
        .break .if xax != [xdx].WRAP_LINE.pLine
        sub xdi, sizeof(POINTER)
        sub xdx, sizeof(WRAP_LINE)
        inc ecx
      .endw
      mov dSuffix, ecx
    .endif
  .endif

  ;Make room for the changed part
  mov eax, dCount
  .if eax > [xsi].$Obj(EditorView).dWrapLimit || [xsi].$Obj(EditorView).pWrapTab == NULL
    mov ecx, eax
    shr ecx, 3
    lea eax, [eax + ecx + 64]                           ;Some spare entries for new lines
    mov dLimit, eax
    mov ecx, sizeof(WRAP_LINE)
    mul ecx
    .if edx != 0
      invoke EvWrapFree, xsi
      xor eax, eax
      ret
    .endif
    mov edi, eax
    MemAlloc xdi
    .if xax == NULL
      invoke EvWrapFree, xsi
      xor eax, eax
      ret
    .endif
    mov pNew, xax
    .if [xsi].$Obj(EditorView).pWrapTab != NULL
      mov edi, dPrefix
      imul edi, edi, sizeof(WRAP_LINE)
      .if edi != 0
        invoke MemClone, pNew, [xsi].$Obj(EditorView).pWrapTab, edi
      .endif
      mov edi, dSuffix
      imul edi, edi, sizeof(WRAP_LINE)
      .if edi != 0
        mov eax, dOld
        sub eax, dSuffix
        imul eax, eax, sizeof(WRAP_LINE)
        mov xcx, [xsi].$Obj(EditorView).pWrapTab
        add xcx, xax
        mov pItems, xcx                                 ;Reused: source
        mov eax, dCount
        sub eax, dSuffix
        imul eax, eax, sizeof(WRAP_LINE)
        add xax, pNew
        invoke MemClone, xax, pItems, edi
        m2m pItems, [xbx].$Obj(Editor).Lines.pItems, xax
      .endif
      MemFree [xsi].$Obj(EditorView).pWrapTab
    .endif
    m2m [xsi].$Obj(EditorView).pWrapTab, pNew, xax
    m2m [xsi].$Obj(EditorView).dWrapLimit, dLimit, eax
  .elseif eax != dOld && dSuffix != 0
    mov edi, dSuffix
    imul edi, edi, sizeof(WRAP_LINE)
    mov eax, dOld
    sub eax, dSuffix
    imul eax, eax, sizeof(WRAP_LINE)
    mov xcx, [xsi].$Obj(EditorView).pWrapTab
    add xcx, xax
    mov pNew, xcx                                       ;Reused: source
    mov eax, dCount
    sub eax, dSuffix
    imul eax, eax, sizeof(WRAP_LINE)
    add xax, [xsi].$Obj(EditorView).pWrapTab
    invoke MemShift, xax, pNew, edi                     ;The ranges overlap
  .endif
  m2m [xsi].$Obj(EditorView).dWrapCount, dCount, eax

  ;Enter the changed part, 0 rows = not measured
  mov ecx, dPrefix
  mov edx, dCount
  sub edx, dSuffix
  mov eax, ecx
  imul eax, eax, sizeof(WRAP_LINE)
  mov xdi, [xsi].$Obj(EditorView).pWrapTab
  add xdi, xax
  mov xbx, pItems
  .while ecx < edx
    mov xax, [xbx + sizeof(POINTER)*xcx]
    mov [xdi].WRAP_LINE.pLine, xax
    mov [xdi].WRAP_LINE.dRows, 0
    add xdi, sizeof(WRAP_LINE)
    inc ecx
  .endw

  ;Measure the new and the edited lines, add up the rows
  mov dTop, 0
  mov xdi, [xsi].$Obj(EditorView).pWrapTab
  xor ebx, ebx
  .while ebx < dCount
    lea eax, [ebx + WRAP_PREFETCH]
    .if eax < dCount
      ;The EditorLines are spread over the memory, waiting for them takes most of the time here
      mov xdx, [xdi + WRAP_PREFETCH*sizeof(WRAP_LINE)].WRAP_LINE.pLine
      prefetcht0 [xdx].$Obj(EditorLine).dFlags
    .endif
    mov xdx, [xdi].WRAP_LINE.pLine
    mov ecx, [xdx].$Obj(EditorLine).dFlags
    and ecx, ELF_WRAP_DIRTY
    .if ecx != 0 || [xdi].WRAP_LINE.dRows == 0
      invoke WrapRowCount, [xdx].$Obj(EditorLine).pBuffer, [xdx].$Obj(EditorLine).dLength, dCols, dTabWidth
      mov [xdi].WRAP_LINE.dRows, eax
      mov xdx, [xdi].WRAP_LINE.pLine
      .if dClear != FALSE
        BitClr [xdx].$Obj(EditorLine).dFlags, ELF_WRAP_DIRTY
      .endif
    .endif
    mov eax, dTop
    mov [xdi].WRAP_LINE.dTop, eax
    .ifBitClr [xdx].$Obj(EditorLine).dFlags, ELF_HIDDEN
      add eax, [xdi].WRAP_LINE.dRows
      mov dTop, eax
    .endif
    add xdi, sizeof(WRAP_LINE)
    inc ebx
  .endw
  m2m [xsi].$Obj(EditorView).dWrapTotal, dTop, eax
  .if dAnchor != FALSE
    invoke EvWrapAnchorTop, xsi                         ;Keep the text at the top
  .endif
  mov eax, TRUE
  ret
EvWrapTableSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapEditorSync
; Purpose:    Bring the tables of all Views of an Editor up to date after a change of the text or of
;             the hidden lines. Called by EditorVisCountsUpdate while word wrap is switched on.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

EvWrapEditorSync proc uses xbx xdi xsi pEditor:POINTER
  mov xbx, pEditor
  xor esi, esi                                          ;xsi -> Last wrapped View
  .ColForEach [xbx].$Obj(Editor).Displays, edi
    lea xcx, [xax].$Obj(EditorDisplay).View
    .if [xcx].$Obj(EditorView).pWrapTab != NULL
      mov xsi, xcx
    .endif
  .ColNext
  .if xsi != NULL
    .ColForEach [xbx].$Obj(Editor).Displays, edi
      lea xcx, [xax].$Obj(EditorDisplay).View
      .if [xcx].$Obj(EditorView).pWrapTab != NULL && xcx != xsi
        invoke EvWrapTableSync, xcx, FALSE, FALSE
      .endif
    .ColNext
    invoke EvWrapTableSync, xsi, FALSE, TRUE            ;The last one removes the marks
  .endif
  ret
EvWrapEditorSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapRowText
; Purpose:    Get the text range of a row of a line.
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: Line index (valid).
;             Arg3: Row of the line.
; Return:     eax = Char index of the row begin.
;             edx = Column of the row begin.
;             ecx = Char index of the row end.

EvWrapRowText proc uses xbx xsi pView:POINTER, dLineIndex:DWORD, dRow:DWORD
  mov xsi, pView
  mov eax, dLineIndex
  imul eax, eax, sizeof(WRAP_LINE)
  add xax, [xsi].$Obj(EditorView).pWrapTab
  mov xbx, [xax].WRAP_LINE.pLine
  invoke WrapRow2Index, [xbx].$Obj(EditorLine).pBuffer, [xbx].$Obj(EditorLine).dLength, dRow, \
                        [xsi].$Obj(EditorView).dWrapCols, [xsi].$Obj(EditorView).dWrapTabWidth
  ret
EvWrapRowText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapSync
; Purpose:    Bring the counts, the table and the top row of a wrapped View up to date.
; Arguments:  Arg1: -> EditorView.
; Return:     eax = Top row of the View (also in dWrapTop).

EvWrapSync proc uses xbx xsi pView:POINTER
  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pEditor
  invoke EditorVisCountsUpdate, xbx
  .if [xsi].$Obj(EditorView).pWrapTab != NULL
    mov eax, [xbx].$Obj(Editor).Lines.dCount
    .if eax != [xsi].$Obj(EditorView).dWrapCount
      invoke EvWrapTableSync, xsi, FALSE, FALSE
    .endif
  .endif
  mov eax, [xsi].$Obj(EditorView).dWrapCount
  .if eax == 0
    mov [xsi].$Obj(EditorView).dWrapTop, eax
    ret
  .endif

  mov [xsi].$Obj(EditorView).FirstVisChar.dCharIndex, 0
  mov edx, [xsi].$Obj(EditorView).FirstVisChar.dLineIndex
  .if edx != [xsi].$Obj(EditorView).dWrapRowLine
    mov [xsi].$Obj(EditorView).dWrapRowLine, edx        ;Scrolled by other code => first row
    mov [xsi].$Obj(EditorView).dWrapFirstRow, 0
    mov [xsi].$Obj(EditorView).dWrapAnchor, 0
  .endif
  .if edx >= eax
    mov edx, eax
    dec edx
  .endif
  mov ebx, edx
  imul ebx, ebx, sizeof(WRAP_LINE)
  add xbx, [xsi].$Obj(EditorView).pWrapTab              ;xbx -> WRAP_LINE
  mov eax, [xbx].WRAP_LINE.dRows
  .if [xsi].$Obj(EditorView).dWrapFirstRow >= eax
    dec eax                                             ;The line got shorter
    mov [xsi].$Obj(EditorView).dWrapFirstRow, eax
    invoke EvWrapRowText, xsi, edx, eax
    mov [xsi].$Obj(EditorView).dWrapAnchor, eax
  .endif
  mov eax, [xbx].WRAP_LINE.dTop
  add eax, [xsi].$Obj(EditorView).dWrapFirstRow
  mov [xsi].$Obj(EditorView).dWrapTop, eax
  ret
EvWrapSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapFind
; Purpose:    Find the line of a row of the document.
; Arguments:  Arg1: -> EditorView (wrapped, in sync).
;             Arg2: Row, limited to the existing rows.
; Return:     eax = Line index.
;             edx = Row of this line.

EvWrapFind proc uses xbx xdi xsi pView:POINTER, dRow:DWORD
  mov xsi, pView
  mov ecx, [xsi].$Obj(EditorView).dWrapTotal
  .if ecx == 0
    xor eax, eax
    xor edx, edx
    ret
  .endif
  mov eax, dRow
  .if SDWORD ptr eax < 0
    xor eax, eax
  .elseif eax >= ecx
    mov eax, ecx
    dec eax
  .endif
  mov dRow, eax

  ;The last line that does not begin below the row. Hidden lines begin at the same row as the
  ;  next visible one, so they are never found.
  xor ebx, ebx
  mov edi, [xsi].$Obj(EditorView).dWrapCount
  mov xsi, [xsi].$Obj(EditorView).pWrapTab
  .while TRUE
    mov ecx, edi
    sub ecx, ebx
    .break .if ecx <= 1
    shr ecx, 1
    add ecx, ebx                                        ;ecx = Middle
    mov eax, ecx
    imul eax, eax, sizeof(WRAP_LINE)
    mov edx, dRow
    .if [xsi + xax].WRAP_LINE.dTop <= edx
      mov ebx, ecx
    .else
      mov edi, ecx
    .endif
  .endw
  mov eax, ebx
  imul eax, eax, sizeof(WRAP_LINE)
  mov edx, dRow
  sub edx, [xsi + xax].WRAP_LINE.dTop
  mov eax, ebx
  ret
EvWrapFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapSetTop
; Purpose:    Set the top row of a View. Nothing is drawn.
; Arguments:  Arg1: -> EditorView (wrapped, in sync).
;             Arg2: Row.
; Return:     Nothing.

EvWrapSetTop proc uses xsi pView:POINTER, dRow:DWORD
  mov xsi, pView
  invoke EvWrapFind, xsi, dRow
  mov [xsi].$Obj(EditorView).FirstVisChar.dLineIndex, eax
  mov [xsi].$Obj(EditorView).dWrapRowLine, eax
  mov [xsi].$Obj(EditorView).dWrapFirstRow, edx
  m2m [xsi].$Obj(EditorView).dWrapTop, dRow, ecx
  invoke EvWrapRowText, xsi, eax, [xsi].$Obj(EditorView).dWrapFirstRow
  mov [xsi].$Obj(EditorView).dWrapAnchor, eax
  ret
EvWrapSetTop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapScroll
; Purpose:    Scroll a wrapped View with saturation. The last row stays at the bottom of the View.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Number of rows, > 0: down, < 0: up.
; Return:     eax = Number of scrolled rows.

EvWrapScroll proc uses xbx xsi pView:POINTER, sdRows:SDWORD
  mov xsi, pView
  invoke EvWrapSync, xsi
  .if [xsi].$Obj(EditorView).pWrapTab == NULL
    xor eax, eax
    ret
  .endif
  mov ebx, eax                                          ;ebx = Old top row
  mov edx, sdRows
  .if SDWORD ptr edx >= 0
    mov ecx, [xsi].$Obj(EditorView).dWrapTotal
    sub ecx, [xsi].$Obj(EditorView).dLineMaxFullVis
    .if SDWORD ptr ecx <= SDWORD ptr eax
      xor eax, eax
      ret
    .endif
    sub ecx, eax                                        ;Rows that can still be scrolled
    .if edx > ecx
      mov edx, ecx
    .endif
    add eax, edx
  .else
    neg edx
    .if edx > eax
      mov edx, eax
    .endif
    sub eax, edx
  .endif
  .if eax == ebx
    xor eax, eax
    ret
  .endif

  mov sdRows, eax
  sub sdRows, ebx
  invoke EvWrapSetTop, xsi, eax
  OCall xsi::EditorView.GetCodeData, [xsi].$Obj(EditorView).FirstVisChar.dLineIndex
  OCall xsi::EditorView.SetGuiLayout
  OCall xsi::EditorView.ScrollContent, 0, sdRows
  mov xax, [xsi].$Obj(EditorView).pOwner
  .if [xax].$Obj(EditorDisplay).dThumbTracking == FALSE   ;Don't move a dragged thumb
    invoke SetScrollPos, [xax].$Obj(EditorDisplay).ScrollBarVert.hWnd, SB_CTL, [xsi].$Obj(EditorView).dWrapTop, TRUE
  .endif
  mov eax, sdRows
  .if SDWORD ptr eax < 0
    neg eax
  .endif
  ret
EvWrapScroll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapLocRow
; Purpose:    Get the row of a location. A location between two rows belongs to the second one.
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: Line index.
;             Arg3: Char index.
; Return:     eax = Row of the document or -1 if the line is hidden or does not exist.
;             ecx = Column of the row begin.

EvWrapLocRow proc uses xbx xdi xsi pView:POINTER, dLineIndex:DWORD, dCharIndex:DWORD
  mov xsi, pView
  invoke EvWrapSync, xsi
  mov eax, dLineIndex
  .if eax >= [xsi].$Obj(EditorView).dWrapCount
    mov eax, -1
    xor ecx, ecx
    ret
  .endif
  imul eax, eax, sizeof(WRAP_LINE)
  mov xbx, [xsi].$Obj(EditorView).pWrapTab
  add xbx, xax
  mov xdi, [xbx].WRAP_LINE.pLine
  .ifBitSet [xdi].$Obj(EditorLine).dFlags, ELF_HIDDEN
    mov eax, -1
    xor ecx, ecx
    ret
  .endif
  .if [xbx].WRAP_LINE.dRows == 1
    xor eax, eax
    xor ecx, ecx
  .else
    invoke WrapIndex2Row, [xdi].$Obj(EditorLine).pBuffer, [xdi].$Obj(EditorLine).dLength, \
                          dCharIndex, [xsi].$Obj(EditorView).dWrapCols, \
                          [xsi].$Obj(EditorView).dWrapTabWidth
  .endif
  add eax, [xbx].WRAP_LINE.dTop
  ret
EvWrapLocRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapCaretRow
; Purpose:    Get the row of the caret.
; Arguments:  Arg1: -> EditorView (wrapped).
; Return:     eax = Row of the document or -1 if the line is hidden or does not exist.
;             ecx = Column of the row begin.

EvWrapCaretRow proc pView:POINTER
  mov xax, pView
  invoke EvWrapLocRow, xax, [xax].$Obj(EditorView).CaretLocation.dLineIndex, \
                       [xax].$Obj(EditorView).CaretLocation.dCharIndex
  ret
EvWrapCaretRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapScrollCaret
; Purpose:    Scroll a wrapped View and place the caret again. Many callers of the
;             ScrollCaretInViewXxx methods set the caret before they scroll.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Number of rows, > 0: down, < 0: up.
; Return:     eax = Number of scrolled rows.

EvWrapScrollCaret proc uses xbx pView:POINTER, sdRows:SDWORD
  invoke EvWrapScroll, pView, sdRows
  mov ebx, eax
  .if eax != 0
    OCall pView::EditorView.CaretSet
  .endif
  mov eax, ebx
  ret
EvWrapScrollCaret endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapCaretShow
; Purpose:    Scroll a wrapped View vertically so that the row of the caret becomes visible.
; Arguments:  Arg1: -> EditorView.
;             Arg2: EVWS_xxx, the sides to check.
; Return:     eax = Number of scrolled rows.

EvWrapCaretShow proc uses xsi pView:POINTER, dSides:DWORD
  mov xsi, pView
  invoke EvWrapCaretRow, xsi
  .if eax != -1
    mov edx, [xsi].$Obj(EditorView).dWrapTop
    .if eax < edx
      .ifBitSet dSides, EVWS_TOP
        sub eax, edx
        invoke EvWrapScrollCaret, xsi, eax
        ret
      .endif
    .else
      .ifBitSet dSides, EVWS_BOTTOM
        mov ecx, [xsi].$Obj(EditorView).dLineMaxFullVis
        .if ecx != 0
          add edx, ecx
          dec edx                                       ;Last fully visible row
          .if eax > edx
            sub eax, edx
            invoke EvWrapScrollCaret, xsi, eax
            ret
          .endif
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  ret
EvWrapCaretShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapCaretIndex
; Purpose:    EditorView.CaretVertIndex of a wrapped View.
; Arguments:  Arg1: -> EditorView.
; Return:     eax = Vertical index or -1 if the caret is off view.

EvWrapCaretIndex proc uses xsi pView:POINTER
  mov xsi, pView
  invoke EvWrapCaretRow, xsi
  .if eax != -1
    sub eax, [xsi].$Obj(EditorView).dWrapTop
    .if SDWORD ptr eax < 0 || SDWORD ptr eax >= [xsi].$Obj(EditorView).dLineMaxFullVis
      mov eax, -1
    .endif
  .endif
  ret
EvWrapCaretIndex endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapVert2Line
; Purpose:    EditorView.VertIndex2EditorLine of a wrapped View.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Vertical index.
; Return:     xax -> EditorLine or NULL if the index is below the last row.
;             xcx -> Last valid EditorLine.
;             edx = Last valid line index.

EvWrapVert2Line proc uses xbx xsi pView:POINTER, dVertIndex:DWORD
  mov xsi, pView
  invoke EvWrapSync, xsi
  mov ebx, dVertIndex
  .if SDWORD ptr ebx < 0
    xor ebx, ebx
  .endif
  add ebx, eax                                          ;ebx = Row of the document
  invoke EvWrapFind, xsi, ebx
  mov edx, eax
  imul eax, eax, sizeof(WRAP_LINE)
  mov xcx, [xsi].$Obj(EditorView).pWrapTab
  mov xcx, [xcx + xax].WRAP_LINE.pLine
  mov xax, xcx
  .if ebx >= [xsi].$Obj(EditorView).dWrapTotal
    xor eax, eax
  .endif
  ret
EvWrapVert2Line endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapVert2Row
; Purpose:    Get the row of the line at a vertical index.
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: Vertical index.
; Return:     eax = Line index.
;             edx = Row of this line.

EvWrapVert2Row proc pView:POINTER, dVertIndex:DWORD
  invoke EvWrapSync, pView
  mov ecx, dVertIndex
  .if SDWORD ptr ecx < 0
    xor ecx, ecx
  .endif
  add eax, ecx
  invoke EvWrapFind, pView, eax
  ret
EvWrapVert2Row endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapRowColumn
; Purpose:    Convert a column of a row into the column of its line (WrapRowColumn).
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: Line index.
;             Arg3: Row of this line.
;             Arg4: Column of the row.
; Return:     eax = Column of the line.

EvWrapRowColumn proc uses xbx xsi pView:POINTER, dLineIndex:DWORD, dRow:DWORD, sdColumn:SDWORD
  mov xsi, pView
  mov ebx, dLineIndex
  .if ebx >= [xsi].$Obj(EditorView).dWrapCount
    xor eax, eax
    ret
  .endif
  imul ebx, ebx, sizeof(WRAP_LINE)
  add xbx, [xsi].$Obj(EditorView).pWrapTab
  mov xbx, [xbx].WRAP_LINE.pLine                        ;xbx -> EditorLine
  invoke WrapRowColumn, [xbx].$Obj(EditorLine).pBuffer, [xbx].$Obj(EditorLine).dLength, dRow, \
                        sdColumn, [xsi].$Obj(EditorView).dWrapCols, \
                        [xsi].$Obj(EditorView).dWrapTabWidth
  ret
EvWrapRowColumn endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapCellColumn
; Purpose:    Get the column of the line for the char cell at a position of a wrapped View.
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: Vertical index.
;             Arg3: Column of the View.
; Return:     eax = Column of the line or -1 if the position is right of a row that continues.

EvWrapCellColumn proc uses xbx xdi xsi pView:POINTER, dVertIndex:DWORD, dColumn:DWORD
  mov xsi, pView
  invoke EvWrapVert2Row, xsi, dVertIndex
  mov ebx, eax
  mov eax, edx
  invoke EvWrapRowText, xsi, ebx, eax
  mov edi, edx
  add edi, dColumn                                      ;edi = Column of the line
  imul ebx, ebx, sizeof(WRAP_LINE)
  add xbx, [xsi].$Obj(EditorView).pWrapTab
  mov xbx, [xbx].WRAP_LINE.pLine                        ;xbx -> EditorLine
  .if ecx < [xbx].$Obj(EditorLine).dLength
    mov eax, ecx
    invoke TextIndex2Col, [xbx].$Obj(EditorLine).pBuffer, [xbx].$Obj(EditorLine).dLength, eax, \
                          [xsi].$Obj(EditorView).dWrapTabWidth
    .if edi >= eax
      mov edi, -1
    .endif
  .endif
  mov eax, edi
  ret
EvWrapCellColumn endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapColumn
; Purpose:    Convert a position of a wrapped View into the column of its line. A position right of
;             a row that continues is moved to the last char of this row.
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: Vertical index.
;             Arg3: Column of the View.
; Return:     eax = Column of the line.

EvWrapColumn proc uses xbx pView:POINTER, dVertIndex:DWORD, sdColumn:SDWORD
  invoke EvWrapVert2Row, pView, dVertIndex
  mov ebx, eax
  mov eax, edx
  invoke EvWrapRowColumn, pView, ebx, eax, sdColumn
  ret
EvWrapColumn endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapCaretMove
; Purpose:    Move the caret by rows, limited to the text. The column inside the row is kept in
;             dLockedCharIndex.
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: Number of rows, > 0: down, < 0: up.
; Return:     eax != 0 if the View was scrolled.

EvWrapCaretMove proc uses xbx xdi xsi pView:POINTER, sdRows:SDWORD
  mov xsi, pView
  invoke EvWrapCaretRow, xsi
  .if eax == -1
    xor eax, eax
    ret
  .endif
  mov ebx, eax                                          ;ebx = Row of the document
  mov edi, ecx                                          ;edi = Column of the row begin
  .if [xsi].$Obj(EditorView).dLockedCharIndex == -1
    OCall xsi::EditorView.CaretColumn
    sub eax, edi
    mov [xsi].$Obj(EditorView).dLockedCharIndex, eax    ;Keep the column of the current row
  .endif
  add ebx, sdRows
  .if SDWORD ptr ebx < 0
    xor ebx, ebx
  .endif
  invoke EvWrapFind, xsi, ebx                           ;Limits the row
  mov ebx, eax                                          ;ebx = Line index
  mov edi, edx                                          ;edi = Row of this line
  mov [xsi].$Obj(EditorView).CaretLocation.dLineIndex, ebx
  invoke EvWrapRowColumn, xsi, ebx, edi, [xsi].$Obj(EditorView).dLockedCharIndex
  mov edi, eax
  mov xax, [xsi].$Obj(EditorView).pEditor
  OCall [xax].$Obj(Editor).Lines::Collection.ItemAt, ebx
  OCall xax::EditorLine.Col2Index, edi, TRUE
  mov [xsi].$Obj(EditorView).CaretLocation.dCharIndex, eax
  invoke EvWrapCaretShow, xsi, EVWS_TOP or EVWS_BOTTOM
  mov ebx, eax
  .if eax == 0
    OCall xsi::EditorView.CaretSet
  .endif
  mov eax, ebx
  ret
EvWrapCaretMove endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapLineStep
; Purpose:    Move the caret to the next or previous visible text line. dLockedCharIndex is a column
;             of the line here (multiple cursors, EditorView.CursorsKeyStep).
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: TRUE = down, FALSE = up.
; Return:     eax != 0 if the View was scrolled.

EvWrapLineStep proc uses xbx xsi pView:POINTER, dDown:DWORD
  local dCurLineIndex:DWORD

  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pEditor
  m2m dCurLineIndex, [xsi].$Obj(EditorView).CaretLocation.dLineIndex, eax
  .if dDown != FALSE
    MoveToNextVisEditorLine xbx, dCurLineIndex
  .else
    MoveToPrevVisEditorLine xbx, dCurLineIndex
  .endif
  .if xax != NULL
    m2m [xsi].$Obj(EditorView).CaretLocation.dLineIndex, dCurLineIndex, eax
  .endif
  OCall xsi::EditorView.CaretAdjustHorz, [xsi].$Obj(EditorView).CaretLocation.dLineIndex
  invoke EvWrapCaretShow, xsi, EVWS_TOP or EVWS_BOTTOM
  mov ebx, eax
  .if eax == 0
    OCall xsi::EditorView.CaretSet
  .endif
  mov eax, ebx
  ret
EvWrapLineStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapHomeEnd
; Purpose:    <HOME> and <END> inside a row (WrapHomeEnd).
; Arguments:  Arg1: -> EditorView (wrapped).
;             Arg2: FALSE = <HOME>, TRUE = <END>.
; Return:     eax = TRUE if the caret location was changed, FALSE if the key acts on the whole line.

EvWrapHomeEnd proc uses xbx xsi pView:POINTER, dEnd:DWORD
  mov xsi, pView
  mov xcx, [xsi].$Obj(EditorView).pEditor
  mov eax, [xsi].$Obj(EditorView).CaretLocation.dLineIndex
  .if eax >= [xcx].$Obj(Editor).Lines.dCount
    xor eax, eax
    ret
  .endif
  OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, eax
  mov xbx, xax
  invoke WrapHomeEnd, [xbx].$Obj(EditorLine).pBuffer, [xbx].$Obj(EditorLine).dLength, \
                      [xsi].$Obj(EditorView).CaretLocation.dCharIndex, dEnd, \
                      [xsi].$Obj(EditorView).dWrapCols, [xsi].$Obj(EditorView).dWrapTabWidth
  .if eax == -1
    xor eax, eax
  .else
    mov [xsi].$Obj(EditorView).CaretLocation.dCharIndex, eax
    mov eax, TRUE
  .endif
  ret
EvWrapHomeEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvVisTop / EvVisCount
; Purpose:    Top position and total of a View in the unit of the vertical scrollbar: screen rows with
;             word wrap, otherwise visible lines. The counts must be up to date (GetCodeData).
; Arguments:  Arg1: -> EditorView.
; Return:     eax = Top position / total.

EvVisTop proc pView:POINTER
  mov xcx, pView
  mov eax, [xcx].$Obj(EditorView).dFirstVisLineCount
  .if [xcx].$Obj(EditorView).pWrapTab != NULL
    mov eax, [xcx].$Obj(EditorView).dWrapTop
  .endif
  ret
EvVisTop endp

EvVisCount proc pView:POINTER
  mov xcx, pView
  mov xdx, [xcx].$Obj(EditorView).pEditor
  mov eax, [xdx].$Obj(Editor).dVisLineCount
  .if [xcx].$Obj(EditorView).pWrapTab != NULL
    mov eax, [xcx].$Obj(EditorView).dWrapTotal
  .endif
  ret
EvVisCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapLineTop
; Purpose:    Get the number of rows above a line.
; Arguments:  Arg1: -> EditorView (wrapped, in sync).
;             Arg2: Line index.
; Return:     eax = Row of the document.

EvWrapLineTop proc pView:POINTER, dLineIndex:DWORD
  mov xcx, pView
  mov eax, dLineIndex
  .if eax < [xcx].$Obj(EditorView).dWrapCount
    imul eax, eax, sizeof(WRAP_LINE)
    add xax, [xcx].$Obj(EditorView).pWrapTab
    mov eax, [xax].WRAP_LINE.dTop
  .else
    mov eax, [xcx].$Obj(EditorView).dWrapTotal
  .endif
  ret
EvWrapLineTop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapWanted
; Purpose:    Check if a View has to be wrapped. The block mode needs unwrapped lines, and the lines
;             of the output pane are not wrapped.
; Arguments:  Arg1: -> EditorView.
; Return:     eax = TRUE or FALSE.

EvWrapWanted proc pView:POINTER
  xor eax, eax
  .if dAdeWordWrap != FALSE
    mov xcx, pView
    mov xdx, [xcx].$Obj(EditorView).pEditor
    .ifBitClr [xdx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      lea xdx, $ObjTmpl(Application).OutEditorResources
      .if xdx != [xcx].$Obj(EditorView).pResources
        inc eax
      .endif
    .endif
  .endif
  ret
EvWrapWanted endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapAnchorTop
; Purpose:    Set the top row of a View to the row that contains the char dWrapAnchor.
; Arguments:  Arg1: -> EditorView (wrapped).
; Return:     Nothing.

EvWrapAnchorTop proc uses xbx xsi pView:POINTER
  mov xsi, pView
  mov [xsi].$Obj(EditorView).FirstVisChar.dCharIndex, 0
  mov eax, [xsi].$Obj(EditorView).FirstVisChar.dLineIndex
  .if eax == [xsi].$Obj(EditorView).dWrapRowLine && eax < [xsi].$Obj(EditorView).dWrapCount
    imul eax, eax, sizeof(WRAP_LINE)
    add xax, [xsi].$Obj(EditorView).pWrapTab
    mov xbx, [xax].WRAP_LINE.pLine
    invoke WrapIndex2Row, [xbx].$Obj(EditorLine).pBuffer, [xbx].$Obj(EditorLine).dLength, \
                          [xsi].$Obj(EditorView).dWrapAnchor, \
                          [xsi].$Obj(EditorView).dWrapCols, [xsi].$Obj(EditorView).dWrapTabWidth
    mov [xsi].$Obj(EditorView).dWrapFirstRow, eax
  .endif
  ret
EvWrapAnchorTop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapTopCopy
; Purpose:    Copy the top row of a View to another View of the same Editor, which can have another
;             width (split). FirstVisChar was copied before.
; Arguments:  Arg1: -> Destination EditorView.
;             Arg2: -> Source EditorView.
; Return:     Nothing.

EvWrapTopCopy proc pDst:POINTER, pSrc:POINTER
  mov xcx, pSrc
  mov xdx, pDst
  m2m [xdx].$Obj(EditorView).dWrapRowLine, [xcx].$Obj(EditorView).dWrapRowLine, eax
  m2m [xdx].$Obj(EditorView).dWrapFirstRow, [xcx].$Obj(EditorView).dWrapFirstRow, eax
  m2m [xdx].$Obj(EditorView).dWrapAnchor, [xcx].$Obj(EditorView).dWrapAnchor, eax
  .if [xdx].$Obj(EditorView).pWrapTab != NULL           ;Otherwise EvWrapLayout does it
    invoke EvWrapAnchorTop, pDst
  .endif
  ret
EvWrapTopCopy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapNumDigits
; Purpose:    Get the number of chars of a line number in the selection bar.
; Arguments:  Arg1: Line number, already relative to sdLineNumberOffset.
; Return:     eax = Number of digits, plus one for the sign.

EvWrapNumDigits proc sdNumber:SDWORD
  xor ecx, ecx
  mov eax, sdNumber
  .if SDWORD ptr eax < 0
    neg eax
    inc ecx                                             ;Sign character
  .endif
  .while eax != 0
    cdiv 10                                             ;Quotient in edx
    inc ecx
    mov eax, edx
  .endw
  mov eax, ecx
  ret
EvWrapNumDigits endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapCalcCols
; Purpose:    Calculate the row width of a View.
; Arguments:  Arg1: -> EditorView. TextRect.right and dWrapBarRest are set.
; Return:     eax = Row width in columns (at least 1).
; Note:       The selection bar gets wider when longer line numbers come into view. The rows must not
;             change then, so they always leave room for the longest line number of the text.

EvWrapCalcCols proc uses xbx xsi pView:POINTER
  local dLongest:DWORD

  mov xsi, pView
  ;Longest line number of the text: the one of the first or of the last line
  mov eax, 1
  sub eax, [xsi].$Obj(EditorView).sdLineNumberOffset
  mov dLongest, $32($invoke(EvWrapNumDigits, eax))
  mov xcx, [xsi].$Obj(EditorView).pEditor
  mov eax, [xcx].$Obj(Editor).Lines.dCount
  sub eax, [xsi].$Obj(EditorView).sdLineNumberOffset
  invoke EvWrapNumDigits, eax
  .if eax < dLongest
    mov eax, dLongest
  .endif

  ;Width of the selection bar for it, like in EditorView.SetGuiLayout
  mov xbx, [xsi].$Obj(EditorView).pResources
  imul eax, [xbx].$Obj(EditorResources).SelBarTextRegular.FontMetric.x
  add eax, [xsi].$Obj(EditorView).dWrapBarRest
  .if eax < [xbx].$Obj(EditorResources).dSelBarWidthMin
    mov eax, [xbx].$Obj(EditorResources).dSelBarWidthMin
  .endif

  ;Row width. There is always room for the caret behind the last char
  mov ecx, eax
  mov eax, [xsi].$Obj(EditorView).TextRect.right
  sub eax, ecx
  sub eax, 2                                            ;Width of the caret
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  xor edx, edx
  div [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
  .if eax == 0
    inc eax
  .endif
  ret
EvWrapCalcCols endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapLayout
; Purpose:    Create, update or free the table after EditorView.SetGuiLayout has set the sizes. The
;             text at the top of the View stays there.
; Arguments:  Arg1: -> EditorView.
;             Arg2: TRUE = the View has to be wrapped (EvWrapWanted).
;             Arg3: Chars of the longest line number on the screen.
;             Arg4: Width of the selection bar for it in pixels, without the minimum width.
; Return:     Nothing.

EvWrapLayout proc uses xbx xdi xsi pView:POINTER, dWrap:DWORD, dDigits:DWORD, dBarWidth:DWORD
  mov xsi, pView
  .if dWrap == FALSE
    invoke EvWrapFree, xsi
    mov [xsi].$Obj(EditorView).dLockedCharIndex, -1     ;It was a column of a row
    invoke ScrollMarksChanged, [xsi].$Obj(EditorView).pOwner
    ret
  .endif
  .if [xsi].$Obj(EditorView).dCharMaxPartVis == 0       ;No size yet, or minimized
    ret
  .endif

  mov xbx, [xsi].$Obj(EditorView).pResources
  mov eax, dDigits
  imul eax, [xbx].$Obj(EditorResources).SelBarTextRegular.FontMetric.x
  mov ecx, dBarWidth
  sub ecx, eax
  mov [xsi].$Obj(EditorView).dWrapBarRest, ecx
  mov edi, $32($invoke(EvWrapCalcCols, xsi))            ;edi = Columns
  mov ecx, [xbx].$Obj(EditorResources).dTabWidth
  .if ecx == 0
    inc ecx
  .endif
  .if [xsi].$Obj(EditorView).pWrapTab != NULL && edi == [xsi].$Obj(EditorView).dWrapCols && \
      ecx == [xsi].$Obj(EditorView).dWrapTabWidth
    ret                                                 ;Nothing has changed
  .endif

  mov [xsi].$Obj(EditorView).dWrapCols, edi
  mov [xsi].$Obj(EditorView).dWrapTabWidth, ecx
  xor ebx, ebx
  mov xax, [xsi].$Obj(EditorView).pEditor
  .if [xax].$Obj(Editor).Displays.dCount <= 1
    inc ebx                                             ;Otherwise another View may need the marks
  .endif
  invoke EvWrapTableSync, xsi, TRUE, ebx
  .if eax == FALSE
    ret
  .endif
  mov [xsi].$Obj(EditorView).dLockedCharIndex, -1       ;It was a column of the old rows

  invoke EvWrapAnchorTop, xsi                           ;Keep the text at the top
  invoke EvWrapSync, xsi
  invoke ScrollMarksChanged, [xsi].$Obj(EditorView).pOwner
  ret
EvWrapLayout endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapDrawLines
; Purpose:    EditorView.DrawEditorLines of a wrapped View.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> RECT to update (View client coordinates).
; Return:     Nothing.
; Note:       The horizontal origin and the right side of the TextRect are set to the row while it is
;             drawn, so all drawing code of the lines works unchanged.

EvWrapDrawLines proc uses xbx xdi xsi pView:POINTER, pUpdateRect:PRECT
  local RowRect:RECT, PartRect:RECT, RestRect:RECT, sdUpdateTop:SDWORD, sdUpdateBottom:SDWORD
  local hPen:HPEN, hBlankPen:HPEN, hBrush:HBRUSH, pLine:POINTER, dLine:DWORD, dRow:DWORD
  local dRows:DWORD, dBegin:DWORD, dBegCol:DWORD, dEnd:DWORD, dEndCol:DWORD, sdTextRight:SDWORD

  mov xsi, pView
  mov xdi, [xsi].$Obj(EditorView).pResources
  invoke EvWrapSync, xsi
  s2s RowRect, [xsi].$Obj(EditorView).TextRect, xax, xcx, xdx
  mov eax, RowRect.top
  add eax, [xdi].$Obj(EditorResources).dLineHeight
  mov RowRect.bottom, eax
  m2m sdTextRight, [xsi].$Obj(EditorView).TextRect.right, eax

  mov xcx, pUpdateRect
  m2m sdUpdateTop, [xcx].RECT.top, eax
  mov eax, [xcx].RECT.bottom
  .if SDWORD ptr eax > [xsi].$Obj(EditorView).TextRect.bottom
    mov eax, [xsi].$Obj(EditorView).TextRect.bottom
  .endif
  mov sdUpdateBottom, eax

  invoke CreatePen, PS_DOT, 1, [xdi].$Obj(EditorResources).dAlignLinesColor
  mov hPen, xax
  invoke CreatePen, PS_SOLID, 1, [xdi].$Obj(EditorResources).dAlignLinesColor
  mov hBlankPen, xax
  invoke CreateSolidBrush, [xdi].$Obj(EditorResources).dAlignLinesColor
  mov hBrush, xax

  m2m dLine, [xsi].$Obj(EditorView).FirstVisChar.dLineIndex, eax
  m2m dRow, [xsi].$Obj(EditorView).dWrapFirstRow, eax
  .while TRUE
    mov eax, dLine
    .break .if eax >= [xsi].$Obj(EditorView).dWrapCount
    imul eax, eax, sizeof(WRAP_LINE)
    add xax, [xsi].$Obj(EditorView).pWrapTab
    m2m dRows, [xax].WRAP_LINE.dRows, ecx
    mrm pLine, [xax].WRAP_LINE.pLine, xbx
    .ifBitClr [xbx].$Obj(EditorLine).dFlags, ELF_HIDDEN
      mov dBegin, 0
      mov dBegCol, 0
      .if dRow != 0
        invoke EvWrapRowText, xsi, dLine, dRow
        mov dBegin, eax
        mov dBegCol, edx
      .endif
      .while TRUE
        mov eax, dRow
        inc eax
        .if eax < dRows
          invoke WrapNextRow, [xbx].$Obj(EditorLine).pBuffer, [xbx].$Obj(EditorLine).dLength, \
                              dBegin, dBegCol, [xsi].$Obj(EditorView).dWrapCols, \
                              [xsi].$Obj(EditorView).dWrapTabWidth
          mov dEnd, eax
          mov dEndCol, edx
        .endif

        mov [xsi].$Obj(EditorView).dWrapRowEnd, -1      ;Last row
        mov eax, RowRect.bottom
        .if SDWORD ptr eax > sdUpdateTop                ;Rows above the update RECT are skipped
          s2s PartRect, RowRect, xax, xcx, xdx
          mov eax, dRow
          inc eax
          .if eax < dRows
            ;The line continues on the next row: stop at the row end
            mov eax, dEndCol
            sub eax, dBegCol
            imul eax, [xdi].$Obj(EditorResources).EditorTextRegular.FontMetric.x
            add eax, PartRect.left
            .if SDWORD ptr eax < PartRect.right
              mov PartRect.right, eax
            .endif
            m2m [xsi].$Obj(EditorView).dWrapRowEnd, dEnd, eax
          .endif
          m2m [xsi].$Obj(EditorView).dWrapRowBeg, dBegin, eax
          m2m [xsi].$Obj(EditorView).FirstVisChar.dCharIndex, dBegCol, eax
          m2m [xsi].$Obj(EditorView).TextRect.right, PartRect.right, eax

          OCall xbx::EditorLine.Draw, xsi, addr PartRect, [xbx].$Obj(EditorLine).dCommentIn
          mov [xsi].$Obj(EditorView).dWrapRowBeg, 0
          mov [xsi].$Obj(EditorView).dWrapRowEnd, -1
          ;Right of a row that continues
          mov eax, PartRect.right
          .if SDWORD ptr eax < sdTextRight
            s2s RestRect, RowRect, xax, xcx, xdx
            m2m RestRect.left, PartRect.right, eax
            invoke FillRect, [xsi].$Obj(EditorView).hViewDC, addr RestRect, \
                             [xdi].$Obj(EditorResources).EditorBG.hBrush
          .endif
          invoke DrawLineMark, xsi, pLine, addr RowRect
          invoke DrawLineExtras, xsi, pLine, dLine, addr PartRect, hPen, hBlankPen, hBrush
          invoke DrawLineUris, xsi, pLine, addr PartRect
          .if [xsi].$Obj(EditorView).dCursorCount != 0
            invoke GetFocus
            .if xax == [xsi].$Obj(EditorView).hWnd
              invoke DrawExtraCursors, xsi, dLine, addr PartRect
            .endif
          .endif

          mov [xsi].$Obj(EditorView).FirstVisChar.dCharIndex, 0
          m2m [xsi].$Obj(EditorView).TextRect.right, sdTextRight, eax
          .ifBitSet [xdi].$Obj(EditorResources).dFlags, ERF_SHOW_ALIGN_LINES
            invoke DrawAlignCols, xsi, [xsi].$Obj(EditorView).hViewDC, hPen, RowRect.top, RowRect.bottom
          .endif
        .endif

        mov ecx, [xdi].$Obj(EditorResources).dLineHeight
        add RowRect.top, ecx
        add RowRect.bottom, ecx
        mov eax, RowRect.top
        .if SDWORD ptr eax >= sdUpdateBottom
          jmp @@Done                                    ;Below the update RECT
        .endif
        inc dRow
        mov eax, dRow
        .break .if eax >= dRows
        m2m dBegin, dEnd, eax
        m2m dBegCol, dEndCol, eax
      .endw
    .endif
    inc dLine
    mov dRow, 0
  .endw

  ;Below the last line
  m2m RowRect.bottom, [xsi].$Obj(EditorView).TextRect.bottom, eax
  invoke FillRect, [xsi].$Obj(EditorView).hViewDC, addr RowRect, [xdi].$Obj(EditorResources).EditorBG.hBrush
  .ifBitSet [xdi].$Obj(EditorResources).dFlags, ERF_SHOW_ALIGN_LINES
    invoke DrawAlignCols, xsi, [xsi].$Obj(EditorView).hViewDC, hPen, RowRect.top, RowRect.bottom
  .endif

@@Done:
  invoke DeleteObject, hPen
  invoke DeleteObject, hBlankPen
  invoke DeleteObject, hBrush
  ret
EvWrapDrawLines endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapLineRows
; Purpose:    Get the number of rows of a line (selection bar).
; Arguments:  Arg1: -> EditorView (wrapped, in sync).
;             Arg2: Line index.
; Return:     eax = Number of rows.

EvWrapLineRows proc pView:POINTER, dLineIndex:DWORD
  mov xcx, pView
  mov eax, dLineIndex
  .if eax < [xcx].$Obj(EditorView).dWrapCount
    imul eax, eax, sizeof(WRAP_LINE)
    add xax, [xcx].$Obj(EditorView).pWrapTab
    mov eax, [xax].WRAP_LINE.dRows
  .else
    mov eax, 1
  .endif
  ret
EvWrapLineRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvWrapModeChanged
; Purpose:    The block mode of an Editor was switched: wrap or unwrap all its Views.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

EvWrapModeChanged proc uses xbx xdi xsi pEditor:POINTER
  mov xbx, pEditor
  .ColForEach [xbx].$Obj(Editor).Displays, edi
    mov xsi, xax
    OCall [xsi].$Obj(EditorDisplay).View::EditorView.SetGuiLayout
    OCall xsi::EditorDisplay.SetGuiLayout               ;The selection bar width may have changed
    invoke RedrawWindow, [xsi].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
  .ColNext
  ret
EvWrapModeChanged endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WordWrapInit
; Purpose:    Get the switch of ADE.ini [Application] WordWrap. Default: off.
; Arguments:  None.
; Return:     Nothing.

WordWrapInit proc
  invoke GetPrivateProfileInt, addr szAppSection, addr szKeyWordWrap, 0, $ObjTmpl(Application).pIniFile
  .if eax != 0
    mov eax, TRUE
  .endif
  mov dAdeWordWrap, eax
  ret
WordWrapInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WordWrapToggle
; Purpose:    View > Word wrap: switch the word wrap of all editors on or off and store it in ADE.ini.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

WordWrapToggle proc uses xbx pApp:POINTER
  xor dAdeWordWrap, TRUE
  .if $ObjTmpl(Application).pIniFile != NULL
    lea xbx, $OfsCStr("0")
    .if dAdeWordWrap != FALSE
      lea xbx, $OfsCStr("1")
    .endif
    invoke WritePrivateProfileString, addr szAppSection, addr szKeyWordWrap, xbx, $ObjTmpl(Application).pIniFile
  .endif
  mov xbx, pApp
  OCall [xbx].$Obj(Application).pClientWnd::ClientWnd.UpdateEditors
  ret
WordWrapToggle endp
