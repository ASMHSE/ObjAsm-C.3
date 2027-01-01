; ==================================================================================================
; Title:      ADE_EditorView_1.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


;EditorView flags
EVF_CARET_CREATED           equ   BIT00
EVF_CARET_VISIBLE           equ   BIT01
EVF_LBUTTON_DOWN_SELBAR     equ   BIT02
EVF_LBUTTON_DOWN_TEXTBOX    equ   BIT03
EVF_AUTOSCROLL              equ   BIT04     ;Auto scroll timer is running
EVF_ALT_CLICK               equ   BIT05     ;<ALT>+Click => suppress the menu activation
EVF_ALT_DRAG                equ   BIT06     ;<ALT>+Button down, mouse captured
EVF_ALT_DRAGGING            equ   BIT07     ;<ALT>+Drag has left the anchor line => column of cursors

EV_TIMER_AUTOSCROLL         equ   1         ;Timer ID
EV_AUTOSCROLL_INTERVAL      equ   50        ;Auto scroll timer interval in ms

;Stop the auto scroll timer of the EditorView (xsi)
AutoScrollStop macro
  .ifBitSet [xsi].dFlags, EVF_AUTOSCROLL
    BitClr [xsi].dFlags, EVF_AUTOSCROLL
    invoke KillTimer, [xsi].hWnd, EV_TIMER_AUTOSCROLL
  .endif
endm

EVF_TEXT_DRAG_PENDING       equ   BIT08     ;Button down in the selection, not yet moved
EVF_TEXT_DRAGGING           equ   BIT09     ;The selection is dragged
EVF_TOUCH_HANDLES           equ   BIT10     ;Selection handles are shown (ADE_Touch.inc)
EVF_HANDLE_DRAG             equ   BIT11     ;A selection handle is dragged

EV_TIMER_TEXTDRAG           equ   2         ;Text drag: CONTROL, ESC and auto scroll
EV_TEXTDRAG_INTERVAL        equ   50

.data?
hEvDragCopyCursor   HCURSOR   ?                         ;Arrow with "+" (loaded on first use)
dEvDragCopyDpi      DWORD     ?                         ;dAdeDpi of hEvDragCopyCursor
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  EvLocCmp
; Purpose:    Compare two text locations.
; Arguments:  Arg1: -> LOCATION A.
;             Arg2: -> LOCATION B.
; Return:     eax = -1 if A < B, 0 if A = B, 1 if A > B.

EvLocCmp proc pA:POINTER, pB:POINTER
  mov xcx, pA
  mov xdx, pB
  mov eax, [xcx].LOCATION.dLineIndex
  .if eax < [xdx].LOCATION.dLineIndex
    mov eax, -1
  .elseif eax > [xdx].LOCATION.dLineIndex
    mov eax, 1
  .else
    mov eax, [xcx].LOCATION.dCharIndex
    .if eax < [xdx].LOCATION.dCharIndex
      mov eax, -1
    .elseif eax > [xdx].LOCATION.dCharIndex
      mov eax, 1
    .else
      xor eax, eax
    .endif
  .endif
  ret
EvLocCmp endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvTdMouseLoc
; Purpose:    Text location under a client point, limited to the shown text and the line length.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> POINT (client coordinates).
;             Arg3: -> LOCATION receiving the result.
; Return:     Nothing.

EvTdMouseLoc proc uses xbx xdi xsi pView:POINTER, pPoint:POINTER, pLoc:POINTER
  local Index:POINT, dColumn:DWORD, dLineIndex:DWORD

  mov xsi, pView
  OCall xsi::EditorView.ClientPos2TextIndex, addr Index, pPoint
  .if SDWORD ptr Index.y < 0
    mov Index.y, 0
  .endif
  mov eax, [xsi].$Obj(EditorView).dLineMaxFullVis
  .if eax != 0
    dec eax
    .if SDWORD ptr Index.y > SDWORD ptr eax
      mov Index.y, eax
    .endif
  .endif
  .if SDWORD ptr Index.x < 0
    mov Index.x, 0
  .endif
  OCall xsi::EditorView.VertIndex2EditorLine, Index.y
  mov dLineIndex, edx
  .if xax == NULL
    mov xax, xcx                                        ;Below the text => last EditorLine
  .endif
  mov xdi, xax
  mov eax, [xsi].$Obj(EditorView).FirstVisChar.dCharIndex
  add eax, Index.x
  .if [xsi].$Obj(EditorView).pWrapTab != NULL
    invoke EvWrapColumn, xsi, Index.y, Index.x
  .endif
  mov dColumn, eax
  OCall xdi::EditorLine.Col2Index, dColumn, TRUE        ;Limited to the line length
  mov xcx, pLoc
  mov [xcx].LOCATION.dCharIndex, eax
  m2m [xcx].LOCATION.dLineIndex, dLineIndex, edx
  ret
EvTdMouseLoc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvTdSelRange
; Purpose:    Get the ordered selection of an Editor if it can be dragged: a normal selection
;             (no block mode, no full line selection of the selection bar).
; Arguments:  Arg1: -> Editor.
;             Arg2: -> LOCATION receiving the begin.
;             Arg3: -> LOCATION receiving the end.
; Return:     eax = TRUE if there is such a selection.

EvTdSelRange proc uses xbx xdi pEditor:POINTER, pBeg:POINTER, pEnd:POINTER
  mov xbx, pEditor
  .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
    xor eax, eax
    ret
  .endif
  mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
  mov xdx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
  .if xcx == NULL || xdx == NULL
    xor eax, eax
    ret
  .endif
  .if [xcx].LOCATION.dCharIndex == -1 || [xdx].LOCATION.dCharIndex == -1
    xor eax, eax
    ret
  .endif
  mov xax, pBeg
  m2m [xax].LOCATION.dCharIndex, [xcx].LOCATION.dCharIndex, edi
  m2m [xax].LOCATION.dLineIndex, [xcx].LOCATION.dLineIndex, edi
  mov xax, pEnd
  m2m [xax].LOCATION.dCharIndex, [xdx].LOCATION.dCharIndex, edi
  m2m [xax].LOCATION.dLineIndex, [xdx].LOCATION.dLineIndex, edi
  invoke EvLocCmp, pBeg, pEnd
  .if SDWORD ptr eax > 0                                ;Selected backwards => swap
    mov xcx, pBeg
    mov xdx, pEnd
    mov eax, [xcx].LOCATION.dCharIndex
    xchg eax, [xdx].LOCATION.dCharIndex
    mov [xcx].LOCATION.dCharIndex, eax
    mov eax, [xcx].LOCATION.dLineIndex
    xchg eax, [xdx].LOCATION.dLineIndex
    mov [xcx].LOCATION.dLineIndex, eax
  .elseif eax == 0
    xor eax, eax                                        ;Empty selection
    ret
  .endif
  mov eax, TRUE
  ret
EvTdSelRange endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvTdCursor
; Purpose:    Show the drag cursor: arrow (move) or arrow with "+" (CONTROL = copy).
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

EvTdCursor proc uses xsi pView:POINTER
  mov xsi, pView
  mov [xsi].$Obj(EditorView).dTextDragCopy, FALSE
  invoke GetKeyState, VK_CONTROL
  .if ax & 8000h
    mov [xsi].$Obj(EditorView).dTextDragCopy, TRUE
    mov eax, dAdeDpi
    .if hEvDragCopyCursor == 0 || eax != dEvDragCopyDpi  ;First use or DPI changed
      .if hEvDragCopyCursor != 0
        invoke DestroyCursor, hEvDragCopyCursor         ;Not on the screen (DragCopy is set below)
      .endif
      mov hEvDragCopyCursor, $invoke(AdeLoadCursor, $OfsCStr("CURSOR_DRAGCOPY"))
      m2m dEvDragCopyDpi, dAdeDpi, eax
    .endif
    mov xax, hEvDragCopyCursor
  .else
    xor eax, eax
  .endif
  .if xax == 0
    invoke LoadCursor, 0, IDC_ARROW
  .endif
  invoke SetCursor, xax
  ret
EvTdCursor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvTdEnd
; Purpose:    End a text drag operation (without dropping).
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

EvTdEnd proc uses xsi pView:POINTER
  mov xsi, pView
  .ifBitSet [xsi].$Obj(EditorView).dFlags, EVF_TEXT_DRAGGING
    invoke KillTimer, [xsi].$Obj(EditorView).hWnd, EV_TIMER_TEXTDRAG
  .endif
  BitClr [xsi].$Obj(EditorView).dFlags, EVF_TEXT_DRAG_PENDING or EVF_TEXT_DRAGGING
  ret
EvTdEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvTdShowDropCaret
; Purpose:    Place the caret at the current drop location.
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

EvTdShowDropCaret proc uses xsi pView:POINTER
  mov xsi, pView
  m2m [xsi].$Obj(EditorView).CaretLocation.dCharIndex, [xsi].$Obj(EditorView).TextDragDrop.dCharIndex, eax
  m2m [xsi].$Obj(EditorView).CaretLocation.dLineIndex, [xsi].$Obj(EditorView).TextDragDrop.dLineIndex, eax
  OCall xsi::EditorView.CaretSet
  OCall xsi::EditorView.CaretShow
  ret
EvTdShowDropCaret endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvTdTimer
; Purpose:    Text drag timer: ESC cancels, CONTROL changes the cursor without a mouse move, and
;             the view scrolls when the mouse is above or below the text.
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

EvTdTimer proc uses xbx xsi pView:POINTER
  local CursorPos:POINT, dScrolled:DWORD

  mov xsi, pView
  .ifBitClr [xsi].$Obj(EditorView).dFlags, EVF_TEXT_DRAGGING
    invoke KillTimer, [xsi].$Obj(EditorView).hWnd, EV_TIMER_TEXTDRAG
    ret
  .endif
  invoke GetAsyncKeyState, VK_ESCAPE
  .if ax & 8000h
    ;Cancel: the caret goes back to the clicked location, the selection stays
    invoke EvTdEnd, xsi
    invoke ReleaseCapture
    m2m [xsi].$Obj(EditorView).TextDragDrop.dCharIndex, [xsi].$Obj(EditorView).TextDragClick.dCharIndex, eax
    m2m [xsi].$Obj(EditorView).TextDragDrop.dLineIndex, [xsi].$Obj(EditorView).TextDragClick.dLineIndex, eax
    invoke EvTdShowDropCaret, xsi
    invoke LoadCursor, 0, IDC_IBEAM
    invoke SetCursor, xax
    ret
  .endif

  ;Auto scroll
  invoke GetCursorPos, addr CursorPos
  invoke ScreenToClient, [xsi].$Obj(EditorView).hWnd, addr CursorPos
  mov dScrolled, 0
  mov eax, CursorPos.y
  .if SDWORD ptr eax < [xsi].$Obj(EditorView).TextRect.top
    OCall xsi::EditorView.ScrollVisPageUp, 1
    mov dScrolled, eax
  .elseif SDWORD ptr eax >= [xsi].$Obj(EditorView).TextRect.bottom
    OCall xsi::EditorView.ScrollVisPageDown, 1
    mov dScrolled, eax
  .endif
  .if dScrolled != 0
    invoke RedrawWindow, [xsi].$Obj(EditorView).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW
    lea xax, [xsi].$Obj(EditorView).TextDragDrop
    invoke EvTdMouseLoc, xsi, addr CursorPos, xax
    invoke EvTdShowDropCaret, xsi
  .endif
  invoke EvTdCursor, xsi
  ret
EvTdTimer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvTdDrop
; Purpose:    Drop the dragged selection at TextDragDrop: moved, or copied with CONTROL. The
;             dropped text is selected afterwards. The operation is one undo step.
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

;Location after the deletion of the range Beg..End that lies before it
EvTdShift macro Loc:req
  mov eax, Loc.dLineIndex
  .if eax == SelEnd.dLineIndex
    mov eax, Loc.dCharIndex
    sub eax, SelEnd.dCharIndex
    add eax, SelBeg.dCharIndex
    mov Loc.dCharIndex, eax
    m2m Loc.dLineIndex, SelBeg.dLineIndex, eax
  .else
    sub eax, dLines
    mov Loc.dLineIndex, eax
  .endif
endm

EvTdDrop proc uses xbx xdi xsi pView:POINTER
  local SelBeg:LOCATION, SelEnd:LOCATION, DropLoc:LOCATION, InsLoc:LOCATION
  local pText:POINTER, dGroup:DWORD, dLines:DWORD

  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pEditor
  invoke EvTdSelRange, xbx, addr SelBeg, addr SelEnd
  .if eax == FALSE
    ret
  .endif
  m2m DropLoc.dCharIndex, [xsi].$Obj(EditorView).TextDragDrop.dCharIndex, eax
  m2m DropLoc.dLineIndex, [xsi].$Obj(EditorView).TextDragDrop.dLineIndex, eax

  ;Dropped into the selection itself => nothing to do
  invoke EvLocCmp, addr DropLoc, addr SelBeg
  .if SDWORD ptr eax >= 0
    invoke EvLocCmp, addr DropLoc, addr SelEnd
    .if SDWORD ptr eax <= 0
      ret
    .endif
  .endif

  invoke ScriptLineRangeText, xbx, SelBeg.dLineIndex, SelEnd.dLineIndex, TRUE
  .if xax == NULL
    ret
  .endif
  mov pText, xax
  mov eax, SelEnd.dLineIndex
  sub eax, SelBeg.dLineIndex
  mov dLines, eax

  OCall [xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup
  mov dGroup, eax
  OCall xbx::Editor.CreateSelAction, dGroup             ;Undo restores the selection

  m2m InsLoc.dCharIndex, DropLoc.dCharIndex, eax
  m2m InsLoc.dLineIndex, DropLoc.dLineIndex, eax
  .if [xsi].$Obj(EditorView).dTextDragCopy != FALSE
    invoke TextInsertAt, xbx, addr InsLoc, pText, dGroup
  .else
    invoke EvLocCmp, addr DropLoc, addr SelBeg
    .if SDWORD ptr eax < 0
      ;Before the selection: delete first, the drop location doesn't move
      OCall xbx::Editor.SelectionDelete, dGroup
      invoke TextInsertAt, xbx, addr InsLoc, pText, dGroup
    .else
      ;Behind the selection: insert first, then delete. Both locations move back.
      invoke TextInsertAt, xbx, addr InsLoc, pText, dGroup
      OCall xbx::Editor.SelectionDelete, dGroup
      EvTdShift DropLoc
      EvTdShift InsLoc
    .endif
  .endif
  MemFree pText

  ;Select the dropped text, the caret at its end
  OCall xbx::Editor.SelectionResetAll
  m2m [xbx].$Obj(Editor).SelectionFst.dCharIndex, DropLoc.dCharIndex, eax
  m2m [xbx].$Obj(Editor).SelectionFst.dLineIndex, DropLoc.dLineIndex, eax
  m2m [xbx].$Obj(Editor).SelectionLst.dCharIndex, InsLoc.dCharIndex, eax
  m2m [xbx].$Obj(Editor).SelectionLst.dLineIndex, InsLoc.dLineIndex, eax
  OCall xbx::Editor.SelectionSet
  m2m [xsi].$Obj(EditorView).CaretLocation.dCharIndex, InsLoc.dCharIndex, eax
  m2m [xsi].$Obj(EditorView).CaretLocation.dLineIndex, InsLoc.dLineIndex, eax
  mov [xsi].$Obj(EditorView).dLockedCharIndex, -1
  OCall xsi::EditorView.CaretSet
  OCall xbx::Editor.HilitedWordReset
  OCall xbx::Editor.ManageEditCmds
  invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  ret
EvTdDrop endp


; ==================================================================================================
; EditorView implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretAdjustHorz
; Purpose:    Correct caret horizontal position, e.g. after a vertical move.
; Arguments:  Arg1: EditorLine index.
; Return:     eax = New caret char index.

Method EditorView.CaretAdjustHorz, uses xbx xsi, dEditorLineIndex:DWORD
  local dLimit:DWORD

;  DbgText "EditorView.CaretAdjustHorz"
  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  mov edx, dEditorLineIndex
  .if edx < [xbx].$Obj(Editor).Lines.dCount
    ;dLockedCharIndex holds the caret column (TABs have a different width in each line).
    ;  It is normally set by CaretMoveUp/Down before the line changes.
    .if [xsi].dLockedCharIndex == -1
      OCall xsi.CaretColumn
      mov [xsi].dLockedCharIndex, eax
    .endif
    xor eax, eax
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      inc eax                                           ;INS/OVR mode: limit to the line length
    .endif
    mov dLimit, eax
    mov edx, dEditorLineIndex
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
    OCall xax::EditorLine.Col2Index, [xsi].dLockedCharIndex, dLimit
    mov [xsi].CaretLocation.dCharIndex, eax
  .else
    mov eax, [xsi].CaretLocation.dCharIndex
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretColumn
; Purpose:    Get the column of the caret (TABs expanded).
; Arguments:  None.
; Return:     eax = Caret column.

Method EditorView.CaretColumn, uses xsi
  SetObject xsi
  invoke HorzIndex2Pos, [xsi].pEditor, [xsi].CaretLocation.dCharIndex, [xsi].CaretLocation.dLineIndex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretDestroy
; Purpose:    Hide the caret.
; Arguments:  None.
; Return:     Non zero if succeeded, 0 if failed.

Method EditorView.CaretDestroy, uses xsi
;  DbgText "EditorView.CaretDestroy"
  SetObject xsi
  xor eax, eax
  .ifBitSet [xsi].dFlags, EVF_CARET_CREATED
;    DbgText "Destroy"
    invoke DestroyCaret
    BitClr [xsi].dFlags, EVF_CARET_CREATED or EVF_CARET_VISIBLE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretHide
; Purpose:    Removes the caret from screen.
; Arguments:  None.
; Return:     Non zero if succeeded, 0 if failed.

Method EditorView.CaretHide, uses xsi
;  DbgText "EditorView.CaretHide"
  SetObject xsi
  xor eax, eax
  .ifBitSet [xsi].dFlags, EVF_CARET_CREATED
    .ifBitSet [xsi].dFlags, EVF_CARET_VISIBLE
;      DbgText "Hide"
      invoke HideCaret, [xsi].hWnd
      BitClr [xsi].dFlags, EVF_CARET_VISIBLE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretMoveDown
; Purpose:    Move the caret one line down.
; Arguments:  Arg1: Number of visible lines.
; Return:     eax != 0 if redrawing is needed, otherwise 0.

Method EditorView.CaretMoveDown, uses xbx xdi xsi, dVisLineCount:DWORD
  local dNeedRedrawing:DWORD, dCurLineIndex:DWORD

;  DbgText "EditorView.CaretMoveDown"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapCaretMove, xsi, dVisLineCount          ;Word wrap: by screen rows
    ExitMethod
  .endif
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  mov dNeedRedrawing, 0
  .if [xsi].dLockedCharIndex == -1
    OCall xsi.CaretColumn                               ;Keep the column of the current line
    mov [xsi].dLockedCharIndex, eax
  .endif
  mov edi, dVisLineCount
  test edi, edi
  .while !ZERO?
    m2m dCurLineIndex, [xsi].CaretLocation.dLineIndex, eax
    MoveToNextVisEditorLine xbx, dCurLineIndex
    .break .if xax == NULL
    m2m [xsi].CaretLocation.dLineIndex, dCurLineIndex, eax
    OCall xsi.CaretVertIndex
    .if eax == -1                                       ;End of View
      OCall xsi.ScrollVisLineDown
      add dNeedRedrawing, eax
    .endif
    dec edi
  .endw
  OCall xsi.CaretAdjustHorz, [xsi].CaretLocation.dLineIndex
  OCall xsi.CaretSet
  mov eax, dNeedRedrawing
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretMoveUp
; Purpose:    Move the caret one line up.
; Arguments:  Arg1: Number of visible lines.
; Return:     eax != 0 if redrawing is needed, otherwise 0.
; Note:       The first line is always visible.

Method EditorView.CaretMoveUp, uses xbx xdi xsi, dVisLineCount:DWORD
  local dNeedRedrawing:DWORD, dCurLineIndex:DWORD

;  DbgText "EditorView.CaretMoveUp"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    mov eax, dVisLineCount
    neg eax
    invoke EvWrapCaretMove, xsi, eax                    ;Word wrap: by screen rows
    ExitMethod
  .endif
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  mov dNeedRedrawing, 0
  .if [xsi].dLockedCharIndex == -1
    OCall xsi.CaretColumn                               ;Keep the column of the current line
    mov [xsi].dLockedCharIndex, eax
  .endif
  mov edi, dVisLineCount
  test edi, edi
  .while !ZERO?
    mov eax, [xsi].FirstVisChar.dLineIndex
    .if eax == [xsi].CaretLocation.dLineIndex           ;Top off view
      OCall xsi.ScrollVisLineUp
      add dNeedRedrawing, eax
      sub [xsi].CaretLocation.dLineIndex, eax
    .else
      m2m dCurLineIndex, [xsi].CaretLocation.dLineIndex, eax
      MoveToPrevVisEditorLine xbx, dCurLineIndex
      .break .if xax == NULL
      m2m [xsi].CaretLocation.dLineIndex, dCurLineIndex, eax
    .endif
    dec edi
  .endw
  OCall xsi.CaretAdjustHorz, [xsi].CaretLocation.dLineIndex
  OCall xsi.CaretSet
  mov eax, dNeedRedrawing
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretMoveWordBeg
; Purpose:    Move the caret to the word begin.
; Arguments:  None.
; Return:     eax = 1 if the View must be updated, otherwise 0.

Method EditorView.CaretMoveWordBeg, uses xbx xdi xsi
  local dNeedRedrawing:DWORD

;  DbgText "EditorView.CaretMoveWordBeg"
  SetObject xsi
  mov dNeedRedrawing, 0
  mov xcx, [xsi].pEditor
  mov edx, [xsi].CaretLocation.dLineIndex
  .if edx < [xcx].$Obj(Editor).Lines.dCount
    OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, edx
    mov edi, [xsi].CaretLocation.dCharIndex
    xor edx, edx                                          ;Reset word begin flag

    .while TRUE
      .if edi == 0
        ;We need to go to the previous line
        mov xbx, xax
        OCall xsi.CaretMoveUp, 1
        add dNeedRedrawing, eax
        mov xcx, [xsi].pEditor
        mov edx, [xsi].CaretLocation.dLineIndex
        .if edx < [xcx].$Obj(Editor).Lines.dCount
          OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, edx
          .if xax != xbx
            mov edi, [xax].$Obj(EditorLine).dLength
          .endif
        .endif
        .break
      .endif

      ;Detect previous word begin
      mov xbx, [xax].$Obj(EditorLine).pBuffer
      movzx ecx, CHR ptr [xbx + sizeof(CHR)*xdi - sizeof(CHR)]
      GetCharType ecx, ebx
      .ifAnyBitSet ebx, CHR_BLANK or CHR_QUOTE or CHR_OPERATOR
        .if edx != 0
          .break
        .endif
      .else
        inc edx
      .endif
      dec edi
      .break .if ZERO? && edx != 0
    .endw

    mov [xsi].CaretLocation.dCharIndex, edi
    OCall xsi.CaretSet
  .endif

  xor eax, eax
  cmp dNeedRedrawing, 0
  setnz al
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretMoveWordEnd
; Purpose:    Move the caret to the next word end.
; Arguments:  None.
; Return:     Nothing.

Method EditorView.CaretMoveWordEnd, uses xbx xdi xsi
  local dNeedRedrawing:DWORD

;  DbgText "EditorView.CaretMoveWordEnd"
  SetObject xsi
  mov dNeedRedrawing, 0
  mov xcx, [xsi].pEditor
  mov edx, [xsi].CaretLocation.dLineIndex
  .if edx < [xcx].$Obj(Editor).Lines.dCount
    OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, edx
    mov edi, [xsi].CaretLocation.dCharIndex
    xor edx, edx                                          ;Reset flag
    .if edi == [xax].$Obj(EditorLine).dLength
      mov xbx, xax
      OCall xsi.CaretMoveDown, 1
      add dNeedRedrawing, eax
      mov xcx, [xsi].pEditor
      mov edx, [xsi].CaretLocation.dLineIndex
      .if edx < [xcx].$Obj(Editor).Lines.dCount
        OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, edx
        .if xax != xbx
          xor edi, edi
          jmp @F
        .endif
      .endif
      jmp @@Exit
    .endif

@@:
    .while TRUE
      .break .if edi == [xax].$Obj(EditorLine).dLength

      ;Detect next word end
      mov xbx, [xax].$Obj(EditorLine).pBuffer
      movzx ecx, CHR ptr [xbx + sizeof(CHR)*xdi]
      GetCharType ecx, ebx
      .ifAnyBitSet ebx, CHR_BLANK or CHR_QUOTE or CHR_OPERATOR
        .break .if edx != 0
      .else
        inc edx
      .endif
      inc edi
    .endw

    mov [xsi].CaretLocation.dCharIndex, edi
    OCall xsi.CaretSet
  .endif

@@Exit:
  xor eax, eax
  cmp dNeedRedrawing, 0
  setnz al
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretNew
; Purpose:    Create a new caret. Doesn't destroy the previous caret!
; Arguments:  None.
; Return:     Non zero if succeeded, 0 if failed.

Method EditorView.CaretNew, uses xbx xsi
;  DbgText "EditorView.CaretNew"
  SetObject xsi
  xor eax, eax
  .ifBitClr [xsi].dFlags, EVF_CARET_CREATED
    mov xax, [xsi].pEditor
    mov xdx, [xsi].pResources
    .ifBitSet [xax].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      m2z [xdx].$Obj(EditorResources).CaretBmpOffset.x        ;BLK mode (wide |)
      m2z [xdx].$Obj(EditorResources).CaretBmpOffset.y
      mov eax, 4
      mov ebx, [xdx].$Obj(EditorResources).EditorTextRegular.FontMetric.y
    .else
      .ifBitSet [xax].$Obj(Editor).dFlags, EDF_OVERWRITE_MODE
        m2z [xdx].$Obj(EditorResources).CaretBmpOffset.x      ;OVR mode(_)
        mov eax, [xdx].$Obj(EditorResources).EditorTextRegular.FontMetric.y
        sub eax, 2
        mov [xdx].$Obj(EditorResources).CaretBmpOffset.y, eax
        mov eax, [xdx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
        mov ebx, 2
      .else
        m2z [xdx].$Obj(EditorResources).CaretBmpOffset.x      ;INS mode (|)
        m2z [xdx].$Obj(EditorResources).CaretBmpOffset.y
        mov eax, 2
        mov ebx, [xdx].$Obj(EditorResources).EditorTextRegular.FontMetric.y
      .endif
    .endif
    invoke CreateCaret, [xsi].hWnd, 0, eax, ebx
    BitSet [xsi].dFlags, EVF_CARET_CREATED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretLocationSave
; Purpose:    Save the caret LOCATION.
; Arguments:  Arg1: -> LOCATION storage.
; Return:     Nothing.

Method EditorView.CaretLocationSave,, pStorageLocation:PLOCATION, pSrcLoc:PLOCATION
;;  DbgText "EditorView.CaretLocationSave"
  SetObject xcx
  mov xdx, pSrcLoc
  .if xdx == NULL
    mov eax, [xcx].CaretLocation.dCharIndex
    mov ecx, [xcx].CaretLocation.dLineIndex
  .else
    mov eax, [xdx].LOCATION.dCharIndex
    mov ecx, [xdx].LOCATION.dLineIndex
  .endif
  mov xdx, pStorageLocation
  mov [xdx].LOCATION.dCharIndex, eax
  mov [xdx].LOCATION.dLineIndex, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretLocationLoad
; Purpose:    Load the caret LOCATION stored using CaretLocationSave.
; Arguments:  Arg1: -> Stored LOCATION.
; Return:     Nothing.

Method EditorView.CaretLocationLoad,, pRefLoc:PLOCATION
;  DbgText "EditorView.CaretLocationLoad"
  SetObject xcx
  mov xdx, pRefLoc
  m2m [xcx].CaretLocation.dCharIndex, [xdx].LOCATION.dCharIndex, eax
  m2m [xcx].CaretLocation.dLineIndex, [xdx].LOCATION.dLineIndex, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretSet
; Purpose:    Set the caret at the position defined by LOCATION.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       The caret is only displayed if it is in the TextRect.

HorzIndex2Pos proc uses xbx pEditor:POINTER, dCharIndex:DWORD, dLineIndex:DWORD
  ;pEditor -> Editor (POINTER to match the prototype in ADE_Globals.inc)
  ;Return eax = column of a char index (TABs expanded to the TAB stops)
  mov xbx, pEditor                                      ;xbx -> Editor
  mov edx, dLineIndex
  .if edx < [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
    OCall xax::EditorLine.Index2Col, dCharIndex
  .else
    mov eax, dCharIndex
  .endif
  ret
HorzIndex2Pos endp

Method EditorView.CaretSet, uses xbx xdi xsi
  local CaretPosition:POINT, dRetValue:DWORD, dOwnsCaret:DWORD

;  DbgText "EditorView.CaretSet"
  SetObject xsi
  mov xdi, [xsi].pResources
  mov xbx, [xsi].pEditor
  mov dRetValue, FALSE
  ;The system caret belongs to the focused view. A view without the focus (split view) must
  ;not move it, otherwise the caret of the focused view jumps.
  mov dOwnsCaret, FALSE
  invoke GetFocus
  .if xax == [xsi].hWnd
    mov dOwnsCaret, TRUE
  .endif
  ;Calc caret horiontal position. FirstVisChar.dCharIndex is the first visible column.
  invoke HorzIndex2Pos, xbx, [xsi].CaretLocation.dCharIndex, [xsi].CaretLocation.dLineIndex
  .if [xsi].pWrapTab != NULL
    mov CaretPosition.x, eax
    invoke EvWrapCaretRow, xsi                          ;ecx = Column of the row begin
    mov eax, CaretPosition.x
    sub eax, ecx
  .endif
  sub eax, [xsi].FirstVisChar.dCharIndex
  .if SIGN? || eax > [xsi].dCharMaxPartVis              ;Off view horizontally?
    .if dOwnsCaret != FALSE
      invoke SetCaretPos, -10, -10                      ;Park the caret
    .endif
  .else
    mul [xdi].$Obj(EditorResources).EditorTextRegular.FontMetric.x  ;Convert to pixels
    add eax, [xsi].TextRect.left                        ;Offset by Selectionbar width
    mov CaretPosition.x, eax                            ;Store it

    ;Calc caret vertical position using the CaretLocation.dLineIndex
    OCall xsi.CaretVertIndex
    .if eax == -1                                       ;Off view vertically?
      .if dOwnsCaret != FALSE
        invoke SetCaretPos, -10, -10                    ;Park the caret
      .endif
    .else
      mul [xdi].$Obj(EditorResources).dLineHeight
      add eax, [xsi].TextRect.top
      mov CaretPosition.y, eax

      ;Add offset to the caret position
      mov ecx, CaretPosition.x
      mov edx, CaretPosition.y
      add ecx, [xdi].$Obj(EditorResources).CaretBmpOffset.x
      add edx, [xdi].$Obj(EditorResources).CaretBmpOffset.y
      .if dOwnsCaret != FALSE
        invoke SetCaretPos, ecx, edx
      .endif
      mov dRetValue, TRUE
    .endif
  .endif
@@:
  OCall xsi.StatusInfoUpdate, FALSE                     ;Caret position on the status bar
  OCall $ObjTmpl(Application).Tips::CodeTips.TipUpdate, xsi, 0  ;Follow or close an open code tip
  OCall $ObjTmpl(Application).Compl::CodeComplete.Update, xsi  ;Follow or close the completion list
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretShow
; Purpose:    Show the caret.
; Arguments:  None.
; Return:     Non zero if succeeded, 0 if failed.

Method EditorView.CaretShow, uses xsi
;  DbgText "EditorView.CaretShow"
  SetObject xsi
  xor eax, eax
  .ifBitSet [xsi].dFlags, EVF_CARET_CREATED
    .ifBitClr [xsi].dFlags, EVF_CARET_VISIBLE
;      DbgText "Show"
      invoke ShowCaret, [xsi].hWnd
      BitSet [xsi].dFlags, EVF_CARET_VISIBLE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CaretVertIndex
; Purpose:    Calculate the caret view vertical index.
; Arguments:  None.
; Return:     eax = Vertical index or -1 if the caret is off view or last line was reached.

Method EditorView.CaretVertIndex, uses xbx xsi
  local dCurVisLineIndex:DWORD, dCurLineIndex:DWORD

;  DbgText "EditorView.CaretVertIndex"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapCaretIndex, xsi
    ExitMethod
  .endif
  mov xbx, [xsi].pEditor

  mov eax, [xsi].CaretLocation.dLineIndex
  cmp eax, [xsi].FirstVisChar.dLineIndex
  jb @F                                                 ;Off view (top)
  mov dCurVisLineIndex, 0
  m2m dCurLineIndex, [xsi].FirstVisChar.dLineIndex, edx
  .while TRUE
    mov ecx, [xsi].dLineMaxFullVis
    cmp ecx, dCurVisLineIndex
    jle @F                                              ;Off view (bottom, full line) signed!
    .while TRUE
      mov edx, dCurLineIndex
      cmp edx, [xbx].$Obj(Editor).Lines.dCount
      jae @F                                            ;Last line reached
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
      inc dCurLineIndex
      .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
        inc dCurVisLineIndex
        .break
      .endif
    .endw
    mov edx, dCurLineIndex
    dec edx
    .break .if edx == [xsi].CaretLocation.dLineIndex
  .endw
  mov eax, dCurVisLineIndex
  dec eax
  ret
@@:
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ClpBrdDelete
; Purpose:    Clipboard delete opration.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method EditorView.ClpBrdDelete, uses xbx xsi
  local RefLoc:LOCATION, dActionGroup:DWORD

;  DbgText "EditorView.ClpBrdDelete"
  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
      [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
    mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
    OCall xbx::Editor.CreateSelAction, dActionGroup
    OCall xsi.CaretLocationSave, addr RefLoc, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
    OCall xbx::Editor.SelectionDelete, dActionGroup     ;Do deletion
    OCall xsi.CaretLocationLoad, addr RefLoc            ;Restore caret info
    OCall xsi.CaretSet
    OCall xsi.CaretShow                                 ;Show again after a selection
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ClpBrdCopy
; Purpose:    Clipboard copy operation.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method EditorView.ClpBrdCopy, uses xbx xdi xsi
  local dRetValue:DWORD, hBuffer:HANDLE, pGlobalMem:POINTER, dBufferSize:DWORD
  local dLastLineIndex:DWORD, dHasLineEnd:DWORD, dSelEnd:DWORD, hOwnerWnd:HWND

;  DbgText "EditorView.ClpBrdCopy"
  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  mov dRetValue, FALSE
  .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo == NULL || \
      [xbx].$Obj(Editor).SelectionRange.pEndSelInfo == NULL
    xor eax, eax
    ExitMethod
  .endif
  m2m hOwnerWnd, [xsi].hWnd, xax

  ;Calc the required size
  mov xcx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
  m2m dLastLineIndex, [xcx].LOCATION.dLineIndex, edx
  mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
  mov edi, [xcx].LOCATION.dLineIndex                    ;edi = current line index
  mov dBufferSize, 0
  .repeat
    .break .if edi >= [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
    mov ecx, [xax].$Obj(EditorLine).dLength
    mov edx, [xax].$Obj(EditorLine).Selection.dEndIndex
    .if edx == -1
      lea edx, [ecx + 2]                                ;Line content + CRLF
    .elseif edx > ecx
      mov edx, ecx                                      ;BLK mode: selection beyond the line end
    .endif
    mov ecx, [xax].$Obj(EditorLine).Selection.dBegIndex
    .if ecx > [xax].$Obj(EditorLine).dLength
      mov ecx, [xax].$Obj(EditorLine).dLength
    .endif
    .if edx > ecx
      sub edx, ecx
      add dBufferSize, edx
    .endif
    .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      .if edi < dLastLineIndex
        add dBufferSize, 2                              ;CRLF between block lines
      .endif
    .endif
    inc edi
  .until edi > dLastLineIndex
  inc dBufferSize                                       ;Ending ZTC
if sizeof(CHR) eq 2
  shl dBufferSize, 1
endif

  ;Allocate memory that can be used by the clipboard
  invoke GlobalAlloc, GMEM_MOVEABLE, dBufferSize
  .if xax != NULL
    mov hBuffer, xax
    invoke GlobalLock, xax
    .if xax != NULL
      mov pGlobalMem, xax
      mov xsi, xax                                      ;xsi -> destination (object no longer used)

      mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      mov edi, [xcx].LOCATION.dLineIndex

      ;Do the copy job
      .repeat
        .break .if edi >= [xbx].$Obj(Editor).Lines.dCount
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
        mov dHasLineEnd, FALSE
        mov ecx, [xax].$Obj(EditorLine).dLength
        mov edx, [xax].$Obj(EditorLine).Selection.dEndIndex
        .if edx == -1
          mov dHasLineEnd, TRUE
          mov edx, ecx
        .elseif edx > ecx
          mov edx, ecx                                  ;BLK mode: selection beyond the line end
        .endif
        mov dSelEnd, edx
        mov edx, [xax].$Obj(EditorLine).Selection.dBegIndex
        .if edx > ecx
          mov edx, ecx
        .endif
        .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
          .if edi < dLastLineIndex
            mov dHasLineEnd, TRUE                       ;CRLF between block lines
          .endif
        .endif
        mov xcx, [xax].$Obj(EditorLine).pBuffer
        mov eax, dSelEnd
        .if eax > edx && xcx != NULL
          sub eax, edx
if sizeof(CHR) eq 2
          shl edx, 1
          shl eax, 1
endif
          add xdx, xcx
          invoke MemClone, xsi, xdx, eax
          add xsi, xax
        .endif
        .if dHasLineEnd
          invoke MemClone, xsi, addr cCRLF, 2*sizeof(CHR)
          add xsi, 2*sizeof(CHR)
        .endif
        inc edi
      .until edi > dLastLineIndex
      mov CHR ptr [xsi], 0

      invoke GlobalUnlock, hBuffer
      invoke OpenClipboard, hOwnerWnd
      .if eax != 0
        invoke EmptyClipboard                           ;Take the clipboard ownership
        invoke SetClipboardData, CF_TEXT + (CF_UNICODETEXT - CF_TEXT)*(sizeof(CHR) - sizeof(CHRA)), hBuffer
        .if xax != 0
          mov dRetValue, TRUE                           ;The clipboard owns hBuffer now
        .endif
        invoke CloseClipboard
      .endif
    .endif
    .if dRetValue == FALSE
      invoke GlobalFree, hBuffer
    .endif
  .endif
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ClpBrdCut
; Purpose:    Clipboard cut opration.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method EditorView.ClpBrdCut, uses xsi
;  DbgText "EditorView.ClpBrdCut"
  SetObject xsi
  OCall xsi.ClpBrdCopy
  .if eax != FALSE
    OCall xsi.ClpBrdDelete
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ClpBrdPaste
; Purpose:    Clipboard paste opration.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Link:       https://msdn.microsoft.com/en-us/library/windows/desktop/ms649016(v=vs.85).aspx#_win32_Copying_Information_to_the_Clipboard
; Note:       CF_TEXT = Each line ends with a EOL marker.
;             This marker varies depending on the source of the text. It can be a CR, LF or CRLF.
;             A copy operation from a Chrome-Webpase contains e.g. only LF.
;             A null character signals the end of the data.

Method EditorView.ClpBrdPaste, uses xbx xdi xsi
  local pEditorLine:$ObjPtr(EditorLine), dRetValue:DWORD, RefLoc:LOCATION, dInsLineCount:DWORD
  local pGlobalMem:POINTER, dCharIndex:DWORD, dLineIndex:DWORD, dBreakChar:DWORD, dActionGroup:DWORD
  local hClipData:HANDLE, dCount:DWORD

;  DbgText "EditorView.ClpBrdPaste"
  SetObject xsi
  .if [xsi].dCursorCount != 0
    OCall xsi.MultiPaste                                ;Paste at all cursors
    .if eax != FALSE
      ExitMethod                                        ;eax = TRUE
    .endif
  .endif
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  mov dRetValue, FALSE
  invoke IsClipboardFormatAvailable, CF_TEXT + (CF_UNICODETEXT - CF_TEXT)*(sizeof(CHR) - sizeof(CHRA))
  .if eax != FALSE
    invoke OpenClipboard, [xsi].hWnd
    .if eax != 0
      invoke GetClipboardData, CF_TEXT + (CF_UNICODETEXT - CF_TEXT)*(sizeof(CHR) - sizeof(CHRA))
      .if xax != NULL
        mov hClipData, xax
        invoke GlobalLock, xax
        .if xax != NULL
          mov pGlobalMem, xax

          mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
          OCall xbx::Editor.CreateSelAction, dActionGroup

          .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
              [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
            OCall xsi.CaretLocationSave, addr RefLoc, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
            OCall xbx::Editor.SelectionDelete, dActionGroup     ;Do deletion
            OCall xsi.CaretLocationLoad, addr RefLoc            ;Restore caret info
            OCall xsi.CaretSet
            OCall xsi.CaretShow                                 ;Show again after a selection
          .else
            OCall xbx::Editor.ManageEditCmds
          .endif

          OCall xsi.ScrollCaretInViewTop
          mov xdi, pGlobalMem
          m2m dCharIndex, [xsi].CaretLocation.dCharIndex, ecx
          m2m dLineIndex, [xsi].CaretLocation.dLineIndex, edx
          mov dInsLineCount, 0

          .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
            ;INS/OVR mode: paste complete lines
            mov edx, dLineIndex
            .if edx < [xbx].$Obj(Editor).Lines.dCount
              OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
              mov pEditorLine, xax
              xor ebx, ebx                              ;ebx = char counter (xbx is no longer Editor)
              .repeat
                movzx edx, CHR ptr [xdi + sizeof(CHR)*xbx]  ;Read buffer character
                .break .if edx == 0                     ;ZTC = End of buffer?
                .if edx != CR && edx != LF              ;EOL (CR/LF/CRLF) reached?
                  inc ebx                               ;No
                .else
                  mov dBreakChar, edx
                  .if ebx != 0
                    OCall pEditorLine::EditorLine.CharInsert, dCharIndex, ebx, xdi, dLineIndex, dActionGroup
                  .endif
                  mov edx, dCharIndex
                  add edx, ebx
                  OCall pEditorLine::EditorLine.LineBreak, edx, dLineIndex, dActionGroup
                  .break .if xax == NULL
                  mov pEditorLine, xax                  ;xax -> new splitted off line
                  inc dLineIndex
                  ;LineBreak auto-indents the new line, but pasted text keeps its own indentation
                  mov dCount, ecx                       ;ecx = inserted indentation
                  .if ecx != 0
                    OCall pEditorLine::EditorLine.CharDelete, 0, dCount, dLineIndex, dActionGroup
                  .endif

                  ;Move to next line in the clipboard buffer
                  lea xdi, [xdi + sizeof(CHR)*xbx + sizeof(CHR)]  ;Next char
                  .if dBreakChar == CR && CHR ptr [xdi] == LF
                    add xdi, sizeof CHR                 ;CRLF case
                  .endif

                  ;Increment other counters
                  inc dInsLineCount
                  mov dCharIndex, 0
                  xor ebx, ebx
                .endif
              .until FALSE

              ;Paste the rest
              .if ebx != 0
                OCall pEditorLine::EditorLine.CharInsert, dCharIndex, ebx, xdi, dLineIndex, dActionGroup
                add dCharIndex, ebx
              .endif

              ;Manage the caret
              m2m [xsi].CaretLocation.dCharIndex, dCharIndex, edx
              m2m [xsi].CaretLocation.dLineIndex, dLineIndex, edx
              OCall xsi.CaretSet

              ;Scroll the view to show the last inserted line
              OCall xsi.ScrollCaretInViewBottom
            .endif

          .else
            ;BLK mode insertion: each clipboard line is inserted at the same char index
            ;  of consecutive EditorLines. Missing EditorLines are appended.
            xor ebx, ebx                                ;ebx = char counter (xbx is no longer Editor)
            .repeat
              movzx edx, CHR ptr [xdi + sizeof(CHR)*xbx]  ;Read buffer character
              .if edx != 0 && edx != CR && edx != LF
                inc ebx
              .else
                mov dBreakChar, edx
                .break .if edx == 0 && ebx == 0         ;End of buffer and nothing left

                ;Get the target EditorLine
                mov xcx, [xsi].pEditor
                mov eax, dLineIndex
                .if eax >= [xcx].$Obj(Editor).Lines.dCount
                  OCall xcx::Editor.LineNew, dCharIndex, -1, dActionGroup
                  .break .if xax == NULL
                  mov pEditorLine, xax
                  mov xcx, [xsi].pEditor
                  inc [xcx].$Obj(Editor).dVisLineCount
                  inc dInsLineCount
                .else
                  OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, eax
                  mov pEditorLine, xax
                .endif

                ;Pad the EditorLine with spaces up to the insertion column
                mov xax, pEditorLine
                mov ecx, dCharIndex
                .if ecx > [xax].$Obj(EditorLine).dLength
                  sub ecx, [xax].$Obj(EditorLine).dLength
                  mov dCount, ecx
                  OCall pEditorLine::EditorLine.SpaceFill, dCount, dLineIndex, dActionGroup
                .endif
                .if ebx != 0
                  OCall pEditorLine::EditorLine.CharInsert, dCharIndex, ebx, xdi, dLineIndex, dActionGroup
                .endif
                .break .if dBreakChar == 0              ;Last line without line break

                ;Move to next EditorLine and to the next line in the clipboard buffer
                inc dLineIndex
                lea xdi, [xdi + sizeof(CHR)*xbx + sizeof(CHR)]  ;Next char
                .if dBreakChar == CR && CHR ptr [xdi] == LF
                  add xdi, sizeof CHR                   ;CRLF case
                .endif
                xor ebx, ebx
              .endif
            .until FALSE
            OCall xsi.CaretSet
          .endif

          invoke GlobalUnlock, hClipData
          mov dRetValue, TRUE
        .endif
      .endif
      invoke CloseClipboard
    .endif
  .endif
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ClientPos2TextIndex
; Purpose:    Convert view client coords to char and line indices.
; Arguments:  Arg1: -> Out POINT struct to store the indices. (0,0) is the upper left view corner.
;             Arg2: -> In POINT struct containing the the coordinates in client space.
; Return:     Nothing.
; Note:       There are no restrictions about the indices.
;             Indices can be negative if the client coords are outside the TextRect.

Method EditorView.ClientPos2TextIndex, uses xbx xdi xsi, pIndex:PPOINT, pClientPos:PPOINT
;  DbgText "EditorView.ClientPos2TextIndex"
  SetObject xsi
  mov xdi, pClientPos
  mov xbx, [xsi].pResources

  ;Calc vertical index
  xor edx, edx
  mov eax, [xdi].POINT.y
  sub eax, [xsi].TextRect.top
  .if SIGN?
    dec edx                                             ;Adjust edx if eax is negative
  .endif                                                ;sbb can not be used when eax is negative
  idiv [xbx].$Obj(EditorResources).dLineHeight
  ;Store result
  mov xdx, pIndex
  mov [xdx].POINT.y, eax

  ;Calc horizontal index
  xor edx, edx
  mov eax, [xdi].POINT.x
  sub eax, [xsi].TextRect.left
  .if SIGN?
    dec edx                                             ;Adjust edx if eax is negative
  .endif                                                ;sbb can not be used when eax is negative
  idiv [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
  ;In insert mode, if the remainder is > than 0.5*font width then jump to the right
  mov xcx, [xsi].pOwner
  mov xcx, [xcx].$Obj(EditorDisplay).pOwner
  .ifBitClr [xcx].$Obj(Editor).dFlags, EDF_OVERWRITE_MODE
    sal edx, 1
    .if SDWORD ptr edx > [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
      inc eax
    .endif
  .endif
  ;Store result
  mov xdx, pIndex
  mov [xdx].POINT.x, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawExtraCursors
; Purpose:    Draw the additional text insertion cursors located on an EditorLine.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Line index.
;             Arg3: -> Line RECT.
; Return:     Nothing.

DrawExtraCursors proc uses xbx xdi pView:POINTER, dLineIndex:DWORD, pRect:PRECT
  local dIndex:DWORD, dCharIndex:DWORD, sdX:SDWORD, dTop:DWORD, dHeight:DWORD, dWidth:DWORD

  mov xbx, pView
  mov xdi, [xbx].$Obj(EditorView).pCursors
  .if xdi != NULL
    ;Same shape as the caret (see EditorView.CaretNew): INS mode "|", OVR mode "_"
    mov xcx, pRect
    mov eax, [xcx].RECT.top
    mov xdx, [xbx].$Obj(EditorView).pResources
    mov xcx, [xbx].$Obj(EditorView).pEditor
    .ifBitSet [xcx].$Obj(Editor).dFlags, EDF_OVERWRITE_MODE
      mov ecx, [xdx].$Obj(EditorResources).EditorTextRegular.FontMetric.y
      sub ecx, 2
      add eax, ecx
      mov dTop, eax
      m2m dWidth, [xdx].$Obj(EditorResources).EditorTextRegular.FontMetric.x, eax
      mov dHeight, 2
    .else
      mov dTop, eax
      mov dWidth, 2
      m2m dHeight, [xdx].$Obj(EditorResources).EditorTextRegular.FontMetric.y, eax
    .endif
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= [xbx].$Obj(EditorView).dCursorCount
      mov eax, dLineIndex
      .if [xdi].LOCATION.dLineIndex == eax
        m2m dCharIndex, [xdi].LOCATION.dCharIndex, eax
        invoke HorzIndex2Pos, [xbx].$Obj(EditorView).pEditor, dCharIndex, dLineIndex
        sub eax, [xbx].$Obj(EditorView).FirstVisChar.dCharIndex
        .if !SIGN?
          mov xcx, [xbx].$Obj(EditorView).pResources
          imul eax, [xcx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
          add eax, [xbx].$Obj(EditorView).TextRect.left
          .if SDWORD ptr eax < [xbx].$Obj(EditorView).TextRect.right
            mov sdX, eax
            invoke PatBlt, [xbx].$Obj(EditorView).hViewDC, sdX, dTop, dWidth, dHeight, DSTINVERT
          .endif
        .endif
      .endif
      add xdi, sizeof(LOCATION)
      inc dIndex
    .endw
  .endif
  ret
DrawExtraCursors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineIndentCol
; Purpose:    Return the column of the first non-blank char of an EditorLine.
; Arguments:  Arg1: -> EditorLine.
;             Arg2: TAB width.
; Return:     eax = Indentation column.

LineIndentCol proc uses xsi pLine:POINTER, dTabWidth:DWORD
  mov xdx, pLine
  mov xsi, [xdx].$Obj(EditorLine).pBuffer
  mov ecx, [xdx].$Obj(EditorLine).dLength
  xor eax, eax
  .if xsi != NULL
    .while ecx != 0
      movzx edx, CHR ptr [xsi]
      .if edx == ' '
        inc eax
      .elseif edx == TAB
        xor edx, edx
        div dTabWidth
        inc eax
        mul dTabWidth                                   ;Next TAB stop
      .else
        .break
      .endif
      add xsi, sizeof(CHR)
      dec ecx
    .endw
  .endif
  ret
LineIndentCol endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineIsContinued
; Purpose:    Check if an EditorLine ends with the line continuation char "\".
;             Text in quotes and a trailing ";" comment are ignored.
; Arguments:  Arg1: -> EditorLine.
; Return:     eax = TRUE if the line is continued, otherwise FALSE.

LineIsContinued proc uses xsi pLine:POINTER
  local dQuote:DWORD, dLast:DWORD

  mov dQuote, 0
  mov dLast, 0
  mov xdx, pLine
  mov xsi, [xdx].$Obj(EditorLine).pBuffer
  mov ecx, [xdx].$Obj(EditorLine).dLength
  .if xsi != NULL
    .while ecx != 0
      movzx eax, CHR ptr [xsi]
      .if dQuote != 0
        .if eax == dQuote
          mov dQuote, 0                                 ;End of quoted text
        .endif
        mov dLast, eax
      .elseif eax == '"' || eax == "'"
        mov dQuote, eax                                 ;Begin of quoted text
        mov dLast, eax
      .elseif eax == ';'
        .break                                          ;Comment
      .elseif eax != ' ' && eax != TAB
        mov dLast, eax
      .endif
      add xsi, sizeof(CHR)
      dec ecx
    .endw
  .endif
  xor eax, eax
  .if dLast == '\'
    inc eax
  .endif
  ret
LineIsContinued endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GuideIndentCol
; Purpose:    Return the indentation up to which the indentation guides of a line are drawn.
;             Continuation lines (the previous line ends with "\") use the indentation of the first
;             line of the statement, so that no guides are drawn in their alignment blanks.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Line index.
;             Arg3: TAB width.
;             Arg4: Indentation column of the line.
; Return:     eax = Guide indentation column.

GuideIndentCol proc uses xbx pView:POINTER, dLineIndex:DWORD, dTabWidth:DWORD, dOwnIndent:DWORD
  local dIndex:DWORD, dPrevIndex:DWORD, pPrevLine:POINTER

  mov xcx, pView
  mov xbx, [xcx].$Obj(EditorView).pEditor
  m2m dIndex, dLineIndex, eax
  .while dIndex != 0
    mov eax, dIndex
    dec eax
    mov dPrevIndex, eax
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dPrevIndex
    mov pPrevLine, xax
    invoke LineIsContinued, pPrevLine
    .break .if eax == FALSE
    dec dIndex                                          ;Previous line belongs to the statement
  .endw
  mov eax, dIndex
  .if eax == dLineIndex
    mov eax, dOwnIndent                                 ;Not a continuation line
    ret
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
  mov pPrevLine, xax
  invoke LineIndentCol, pPrevLine, dTabWidth            ;Indentation of the statement
  .if eax > dOwnIndent
    mov eax, dOwnIndent
  .endif
  ret
GuideIndentCol endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineIsBlank
; Purpose:    Check if an EditorLine is empty or holds only spaces and TABs.
; Arguments:  Arg1: -> EditorLine.
; Return:     eax = TRUE if the line is blank, otherwise FALSE.

LineIsBlank proc pLine:POINTER
  mov xdx, pLine
  mov xax, [xdx].$Obj(EditorLine).pBuffer
  mov ecx, [xdx].$Obj(EditorLine).dLength
  .if xax != NULL
    .while ecx != 0
      movzx edx, CHR ptr [xax]
      .if edx != ' ' && edx != TAB
        xor eax, eax
        ret
      .endif
      add xax, sizeof(CHR)
      dec ecx
    .endw
  .endif
  mov eax, TRUE
  ret
LineIsBlank endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BlankGuideIndentCol
; Purpose:    Return the guide indentation of a blank line: the larger guide indentation of the
;             nearest non blank lines above and below, so that the guides are not interrupted.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Line index of the blank line.
;             Arg3: TAB width.
; Return:     eax = Guide indentation column.

BLANK_GUIDE_SEARCH  equ   500                           ;Max. lines searched in each direction

BlankGuideIndentCol proc uses xbx xdi pView:POINTER, dLineIndex:DWORD, dTabWidth:DWORD
  local dIndex:DWORD, dCount:DWORD, dAbove:DWORD, dBelow:DWORD, pCurLine:POINTER, dIndent:DWORD

  mov xcx, pView
  mov xbx, [xcx].$Obj(EditorView).pEditor
  mov dAbove, 0
  mov dBelow, 0

  ;Above
  m2m dIndex, dLineIndex, eax
  mov edi, BLANK_GUIDE_SEARCH
  .while dIndex != 0 && edi != 0
    dec dIndex
    dec edi
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
    mov pCurLine, xax
    invoke LineIsBlank, pCurLine
    .if eax == FALSE
      invoke LineIndentCol, pCurLine, dTabWidth
      mov dIndent, eax
      invoke GuideIndentCol, pView, dIndex, dTabWidth, dIndent
      mov dAbove, eax
      .break
    .endif
  .endw

  ;Below
  m2m dCount, [xbx].$Obj(Editor).Lines.dCount, eax
  m2m dIndex, dLineIndex, eax
  mov edi, BLANK_GUIDE_SEARCH
  .while edi != 0
    inc dIndex
    dec edi
    mov eax, dIndex
    .break .if eax >= dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
    mov pCurLine, xax
    invoke LineIsBlank, pCurLine
    .if eax == FALSE
      invoke LineIndentCol, pCurLine, dTabWidth
      mov dIndent, eax
      invoke GuideIndentCol, pView, dIndex, dTabWidth, dIndent
      mov dBelow, eax
      .break
    .endif
  .endw

  mov eax, dAbove
  .if eax < dBelow
    mov eax, dBelow
  .endif
  ret
BlankGuideIndentCol endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawLineMark
; Purpose:    Blend the color of a line mark ("[xxx Line Marks]") over an EditorLine.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> EditorLine.
;             Arg3: -> Line RECT.
; Return:     Nothing.

DrawLineMark proc uses xbx xsi pView:POINTER, pLine:POINTER, pRect:PRECT
  local sdLeft:SDWORD, sdTop:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD, Blend:BLENDFUNCTION
  local dTint:DWORD

  mov xsi, pView
  mov xax, pLine
  .ifBitSet [xax].$Obj(EditorLine).dDbgMark, BIT01      ;DBGM_CURRENT
    invoke DbgDrawLine, [xsi].$Obj(EditorView).hViewDC, pRect
  .endif
  mov xbx, [xsi].$Obj(EditorView).pResources
  invoke LineMarkFind, xbx, pLine
  .if xax == NULL
    ret
  .endif
  .if [xax].LINEMARK.dAlpha == 0 || [xbx].$Obj(EditorResources).hMarkDC == 0
    ret
  .endif
  mov ecx, [xax].LINEMARK.dAlpha
  mov Blend.SourceConstantAlpha, cl
  m2m dTint, [xax].LINEMARK.dTint, ecx
  invoke SetPixelV, [xbx].$Obj(EditorResources).hMarkDC, 0, 0, dTint
  mov Blend.BlendOp, AC_SRC_OVER
  mov Blend.BlendFlags, 0
  mov Blend.AlphaFormat, 0
  mov xcx, pRect
  mov eax, [xcx].RECT.left
  mov sdLeft, eax
  mov eax, [xcx].RECT.top
  mov sdTop, eax
  mov eax, [xcx].RECT.right
  sub eax, sdLeft
  mov sdWidth, eax
  mov eax, [xcx].RECT.bottom
  sub eax, sdTop
  mov sdHeight, eax
  .if SDWORD ptr sdWidth > 0 && SDWORD ptr sdHeight > 0
    invoke AlphaBlend, [xsi].$Obj(EditorView).hViewDC, sdLeft, sdTop, sdWidth, sdHeight, \
                       [xbx].$Obj(EditorResources).hMarkDC, 0, 0, 1, 1, Blend
  .endif
  ret
DrawLineMark endp

;Convert a column (Reg) to a View x position (Reg).
ColToX macro Reg:req
  sub Reg, sdFirstCol
  imul Reg, dCharWidth
  add Reg, sdLeft
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawAlignCols
; Purpose:    Draw the AlignmentLines at the configured columns (EditorResources.AlignCols) between
;             two y positions of the View.
; Arguments:  Arg1: -> EditorView.
;             Arg2: DC to draw on.
;             Arg3: Pen for the alignment lines (AlignmentLinesColor).
;             Arg4: Top y position.
;             Arg5: Bottom y position (exclusive).
; Return:     Nothing.

DrawAlignCols proc uses xbx xsi pView:POINTER, hDC:HDC, hPen:HPEN, sdTop:SDWORD, sdBottom:SDWORD
  local hPrvPen:HPEN, dCharWidth:DWORD, sdFirstCol:SDWORD, sdLeft:SDWORD, sdRight:SDWORD
  local dIndex:DWORD, sdX:SDWORD

  mov eax, sdTop
  .if SDWORD ptr eax >= sdBottom
    ret                                                 ;Nothing to draw
  .endif
  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pResources
  .if [xbx].$Obj(EditorResources).AlignCols.dCount == 0
    ret                                                 ;No configured columns
  .endif
  m2m dCharWidth, [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x, eax
  m2m sdFirstCol, [xsi].$Obj(EditorView).FirstVisChar.dCharIndex, eax
  m2m sdLeft, [xsi].$Obj(EditorView).TextRect.left, eax
  m2m sdRight, [xsi].$Obj(EditorView).TextRect.right, eax
  mov hPrvPen, $invoke(SelectObject, hDC, hPen)

  mov dIndex, 0
  .while TRUE
    mov edx, dIndex
    .break .if edx >= [xbx].$Obj(EditorResources).AlignCols.dCount
    mov eax, [xbx + sizeof(DWORD)*xdx].$Obj(EditorResources).AlignCols.dCol
    ColToX eax
    .if SDWORD ptr eax >= sdLeft && SDWORD ptr eax < sdRight
      mov sdX, eax
      invoke MoveToEx, hDC, sdX, sdTop, NULL
      invoke LineTo, hDC, sdX, sdBottom
    .endif
    inc dIndex
  .endw

  invoke SelectObject, hDC, hPrvPen
  ret
DrawAlignCols endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawLineExtras
; Purpose:    Draw the helpers of an EditorLine on top of its text:
;             - AlignmentLines: indentation guides at the TAB stops inside the leading blanks and
;               lines at the configured columns (EditorResources.AlignCols).
;             - DrawBlanks: a dot for each space, an arrow for each TAB.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> EditorLine.
;             Arg3: Line index.
;             Arg4: -> Line RECT.
;             Arg5: Dotted pen for the alignment lines (AlignmentLinesColor).
;             Arg6: Solid pen for the TAB arrows (AlignmentLinesColor).
;             Arg7: Brush for the space dots (AlignmentLinesColor).
; Return:     Nothing.

DrawLineExtras proc uses xbx xdi xsi pView:POINTER, pLine:POINTER, dLineIndex:DWORD, pRect:PRECT, \
                    hPen:HPEN, hBlankPen:HPEN, hBrush:HBRUSH
  local hDC:HDC, hPrvPen:HPEN, dFlags:DWORD, dCharWidth:DWORD, dTabWidth:DWORD
  local sdFirstCol:SDWORD, sdLeft:SDWORD, sdRight:SDWORD, dTop:DWORD, dBottom:DWORD, dMidY:DWORD
  local pBuffer:POINTER, dLength:DWORD, dIndex:DWORD, dCol:DWORD, dNextCol:DWORD, dIndentCol:DWORD
  local sdX:SDWORD, sdX2:SDWORD, DotRect:RECT, sdAX:SDWORD, sdAY:SDWORD, dHead:DWORD

  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pResources
  mov eax, [xbx].$Obj(EditorResources).dFlags
  and eax, ERF_SHOW_ALIGN_LINES or ERF_DRAW_BLANKS
  .if eax == 0
    ret                                                 ;Nothing to draw
  .endif
  mov dFlags, eax
  mov xdi, pLine
  m2m pBuffer, [xdi].$Obj(EditorLine).pBuffer, xax
  m2m dLength, [xdi].$Obj(EditorLine).dLength, eax
  m2m hDC, [xsi].$Obj(EditorView).hViewDC, xax
  m2m dCharWidth, [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x, eax
  mov eax, [xbx].$Obj(EditorResources).dTabWidth
  .if eax == 0
    inc eax
  .endif
  mov dTabWidth, eax
  m2m sdFirstCol, [xsi].$Obj(EditorView).FirstVisChar.dCharIndex, eax
  m2m sdLeft, [xsi].$Obj(EditorView).TextRect.left, eax
  m2m sdRight, [xsi].$Obj(EditorView).TextRect.right, eax
  mov xcx, pRect
  m2m dTop, [xcx].RECT.top, eax
  m2m dBottom, [xcx].RECT.bottom, edx
  add eax, edx
  shr eax, 1
  mov dMidY, eax
  mov hPrvPen, $invoke(SelectObject, hDC, hPen)

  ;--- Alignment lines
  .ifBitSet dFlags, ERF_SHOW_ALIGN_LINES
    ;Indentation = columns of the leading blanks
    invoke LineIndentCol, pLine, dTabWidth
    mov dIndentCol, eax
    invoke LineIsBlank, pLine
    .if eax != FALSE
      ;Blank line: continue the guides of the surrounding lines
      invoke BlankGuideIndentCol, pView, dLineIndex, dTabWidth
      mov dIndentCol, eax
    .else
      ;Continuation lines: no guides in the alignment blanks
      invoke GuideIndentCol, pView, dLineIndex, dTabWidth, dIndentCol
      mov dIndentCol, eax
    .endif

    ;Guides at the TAB stops inside the indentation
    m2m dCol, dTabWidth, eax
    .while TRUE
      mov eax, dCol
      .break .if eax >= dIndentCol
      ColToX eax
      .if SDWORD ptr eax >= sdLeft && SDWORD ptr eax < sdRight
        mov sdX, eax
        invoke MoveToEx, hDC, sdX, dTop, NULL
        invoke LineTo, hDC, sdX, dBottom
      .endif
      mov eax, dTabWidth
      add dCol, eax
    .endw

    ;Lines at the configured columns
    .if [xsi].$Obj(EditorView).pWrapTab == NULL         ;Word wrap: done by EvWrapDrawLines
      invoke DrawAlignCols, pView, hDC, hPen, dTop, dBottom
    .endif
  .endif

  ;--- Blanks
  .ifBitSet dFlags, ERF_DRAW_BLANKS
    invoke SelectObject, hDC, hBlankPen                 ;Solid pen for the TAB arrows
    ;Arrow head size: 1/4 of the char width, at least 2 pixels
    mov eax, dCharWidth
    shr eax, 2
    .if eax < 2
      mov eax, 2
    .endif
    mov dHead, eax
    .if pBuffer != NULL
      mov dCol, 0
      mov dIndex, 0
      .while TRUE
        mov edx, dIndex
        .break .if edx >= dLength
        mov eax, dCol
        ColToX eax
        .break .if SDWORD ptr eax >= sdRight            ;Rest of the line is not visible
        mov sdX, eax                                    ;x of the char cell
        mov xax, pBuffer
        mov edx, dIndex
        movzx eax, CHR ptr [xax + sizeof(CHR)*xdx]
        .if eax == ' '
          ;Dot (2x2) in the middle of the char cell
          mov eax, dCharWidth
          shr eax, 1
          add eax, sdX
          .if SDWORD ptr eax > sdLeft
            dec eax
            mov DotRect.left, eax
            add eax, 2
            mov DotRect.right, eax
            mov eax, dMidY
            dec eax
            mov DotRect.top, eax
            add eax, 2
            mov DotRect.bottom, eax
            invoke FillRect, hDC, addr DotRect, hBrush
          .endif
          inc dCol
        .elseif eax == TAB
          ;Small arrow inside the first char cell of the TAB (like a "->" char)
          mov eax, dCol
          xor edx, edx
          div dTabWidth
          inc eax
          mul dTabWidth
          mov dNextCol, eax                             ;Next TAB stop
          mov ecx, dCharWidth
          shr ecx, 2                                    ;1/4 char width margin on both sides
          mov eax, sdX
          add eax, ecx
          mov sdAX, eax                                 ;Arrow start
          mov eax, sdX
          add eax, dCharWidth
          sub eax, ecx
          mov sdX2, eax                                 ;Arrow tip
          mov ecx, sdAX
          .if SDWORD ptr eax > SDWORD ptr ecx && SDWORD ptr ecx >= sdLeft
            invoke MoveToEx, hDC, sdAX, dMidY, NULL
            invoke LineTo, hDC, sdX2, dMidY
            ;Arrow head: two short lines from the tip (the start point is drawn by LineTo)
            mov eax, sdX2
            sub eax, dHead
            mov sdAX, eax
            mov eax, dMidY
            sub eax, dHead
            mov sdAY, eax
            invoke MoveToEx, hDC, sdX2, dMidY, NULL
            invoke LineTo, hDC, sdAX, sdAY
            mov eax, dMidY
            add eax, dHead
            mov sdAY, eax
            invoke MoveToEx, hDC, sdX2, dMidY, NULL
            invoke LineTo, hDC, sdAX, sdAY
          .endif
          m2m dCol, dNextCol, eax
        .else
          inc dCol
        .endif
        inc dIndex
      .endw
    .endif
  .endif

  invoke SelectObject, hDC, hPrvPen
  ret
DrawLineExtras endp

; --------------------------------------------------------------------------------------------------
; URI detection: http://, https://, mailto: and file: are drawn underlined.
; <CTRL>+Click opens the URI with the associated application (ShellExecute).

; --------------------------------------------------------------------------------------------------
; Procedure:  UriMatch
; Purpose:    Compare a URI scheme at a position of a line buffer (case insensitive).
; Arguments:  Arg1: -> Line buffer.
;             Arg2: Line length in chars.
;             Arg3: Char index.
;             Arg4: -> Scheme (lower case, ZTC).
; Return:     eax = Scheme length if found and at least one char follows it, otherwise zero.

UriMatch proc uses xbx xdi xsi pBuffer:POINTER, dLength:DWORD, dIndex:DWORD, pScheme:POINTER
  mov xsi, pScheme
  mov xdi, pBuffer
  mov ebx, dIndex
  .while TRUE
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0
    .if ebx >= dLength
      xor eax, eax
      ret
    .endif
    movzx ecx, CHR ptr [xdi + sizeof(CHR)*xbx]
    .if ecx >= 'A' && ecx <= 'Z'
      or ecx, 20h                                       ;Lower case
    .endif
    .if eax != ecx
      xor eax, eax
      ret
    .endif
    add xsi, sizeof(CHR)
    inc ebx
  .endw
  .if ebx >= dLength                                    ;Nothing behind the scheme
    xor eax, eax
    ret
  .endif
  mov eax, ebx
  sub eax, dIndex
  ret
UriMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UriFind
; Purpose:    Find the next URI in a line buffer.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Char index where the search starts.
; Return:     eax = Char index of the URI begin or -1 if not found.
;             edx = Char index behind the URI end.
; Note:       A URI ends at a blank, a control char or one of " ' < > `. Trailing punctuation
;             (. , ; : ! ?) and closing brackets without an opening one in the URI are not part
;             of the URI.

UriFind proc uses xbx xdi xsi pBuffer:POINTER, dLength:DWORD, dStart:DWORD
  local dSchemeLen:DWORD

  mov xdi, pBuffer
  .if xdi == NULL
    jmp @@None
  .endif
  mov ebx, dStart
  .while ebx < dLength
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xbx]
    or eax, 20h
    .if eax == 'h' || eax == 'm' || eax == 'f'
      ;The scheme must not be the continuation of a word
      .if ebx != 0
        movzx eax, CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)]
        mov ecx, eax
        or ecx, 20h
        .if (eax >= '0' && eax <= '9') || (ecx >= 'a' && ecx <= 'z') || eax == '_'
          jmp @@Next
        .endif
      .endif
      invoke UriMatch, xdi, dLength, ebx, $OfsCStr("https://")
      .if eax == 0
        invoke UriMatch, xdi, dLength, ebx, $OfsCStr("http://")
        .if eax == 0
          invoke UriMatch, xdi, dLength, ebx, $OfsCStr("mailto:")
          .if eax == 0
            invoke UriMatch, xdi, dLength, ebx, $OfsCStr("file:")
          .endif
        .endif
      .endif
      .if eax != 0
        mov dSchemeLen, eax
        lea esi, [ebx + eax]                            ;esi = index behind the scheme
        .while esi < dLength
          movzx eax, CHR ptr [xdi + sizeof(CHR)*xsi]
          .break .if eax <= ' '
          .break .if eax == '"' || eax == "'" || eax == '<' || eax == '>' || eax == '`'
          inc esi
        .endw
        ;Trailing punctuation does not belong to the URI
        .while TRUE
          mov eax, ebx
          add eax, dSchemeLen
          .break .if esi <= eax
          movzx eax, CHR ptr [xdi + sizeof(CHR)*xsi - sizeof(CHR)]
          .if eax == '.' || eax == ',' || eax == ';' || eax == ':' || eax == '!' || eax == '?'
            dec esi
          .elseif eax == ')' || eax == ']' || eax == '}'
            ;A closing bracket belongs to the URI only if the opening one is in it
            .if eax == ')'
              mov ecx, '('
            .elseif eax == ']'
              mov ecx, '['
            .else
              mov ecx, '{'
            .endif
            mov edx, ebx
            .while edx < esi
              movzx eax, CHR ptr [xdi + sizeof(CHR)*xdx]
              .break .if eax == ecx
              inc edx
            .endw
            .break .if edx < esi                        ;Opening bracket found
            dec esi
          .else
            .break
          .endif
        .endw
        mov eax, ebx
        add eax, dSchemeLen
        .if esi > eax
          mov eax, ebx                                  ;eax = URI begin
          mov edx, esi                                  ;edx = URI end
          ret
        .endif
        mov ebx, esi                                    ;Continue behind the scheme
        .continue
      .endif
    .endif
@@Next:
    inc ebx
  .endw
@@None:
  mov eax, -1
  xor edx, edx
  ret
UriFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UriForeColor
; Purpose:    Get the text color at the begin of a URI (comment, quote or regular text).
; Arguments:  Arg1: -> EditorResources.
;             Arg2: -> EditorLine.
;             Arg3: Char index of the URI begin.
; Return:     eax = COLORREF.

UriForeColor proc uses xbx xdi pResources:POINTER, pLine:POINTER, dIndex:DWORD
  mov xcx, pLine
  mov xdx, pResources
  .if [xcx].$Obj(EditorLine).dCommentIn != 0           ;Inside a multiline comment
    mov eax, [xdx].$Obj(EditorResources).EditorTextComment.ForeColor
    ret
  .endif
  mov xdi, [xcx].$Obj(EditorLine).pBuffer
  xor ebx, ebx
  xor ecx, ecx                                          ;ecx = open quote char
  .while ebx < dIndex
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xbx]
    .if ecx != 0
      .if eax == ecx
        xor ecx, ecx                                    ;End of the string
      .endif
    .elseif eax == '"' || eax == "'"
      mov ecx, eax                                      ;Begin of a string
    .elseif eax == ';'
      mov eax, [xdx].$Obj(EditorResources).EditorTextComment.ForeColor
      ret
    .endif
    inc ebx
  .endw
  .if ecx != 0
    mov eax, [xdx].$Obj(EditorResources).EditorTextQuote.ForeColor
  .else
    mov eax, [xdx].$Obj(EditorResources).EditorTextRegular.ForeColor
  .endif
  ret
UriForeColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawLineUris
; Purpose:    Underline the URIs of an EditorLine.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> EditorLine.
;             Arg3: -> Line RECT.
; Return:     Nothing.

DrawLineUris proc uses xbx xdi xsi pView:POINTER, pLine:POINTER, pRect:PRECT
  local hDC:HDC, dCharWidth:DWORD, dTabWidth:DWORD, sdFirstCol:SDWORD, sdLeft:SDWORD, sdRight:SDWORD
  local dIndex:DWORD, dBeg:DWORD, dEnd:DWORD, sdX1:SDWORD, sdX2:SDWORD, sdY:SDWORD
  local hPen:HPEN, hPrvPen:HPEN, TM:TEXTMETRIC

  mov xdi, pLine
  .if [xdi].$Obj(EditorLine).pBuffer == NULL
    ret
  .endif
  .if [xdi].$Obj(EditorLine).dLength < 6                ;"file:x" is the shortest URI
    ret
  .endif
  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pResources
  m2m hDC, [xsi].$Obj(EditorView).hViewDC, xax
  m2m dCharWidth, [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x, eax
  mov eax, [xbx].$Obj(EditorResources).dTabWidth
  .if eax == 0
    inc eax
  .endif
  mov dTabWidth, eax
  m2m sdFirstCol, [xsi].$Obj(EditorView).FirstVisChar.dCharIndex, eax
  m2m sdLeft, [xsi].$Obj(EditorView).TextRect.left, eax
  m2m sdRight, [xsi].$Obj(EditorView).TextRect.right, eax
  mov sdY, -1

  mov dIndex, 0
  .while TRUE
    invoke UriFind, [xdi].$Obj(EditorLine).pBuffer, [xdi].$Obj(EditorLine).dLength, dIndex
    .break .if eax == -1
    mov dBeg, eax
    mov dEnd, edx
    mov dIndex, edx

    ;Horizontal range (TABs expanded)
    invoke TextIndex2Col, [xdi].$Obj(EditorLine).pBuffer, [xdi].$Obj(EditorLine).dLength, dBeg, dTabWidth
    sub eax, sdFirstCol
    imul eax, dCharWidth
    add eax, sdLeft
    mov sdX1, eax
    invoke TextIndex2Col, [xdi].$Obj(EditorLine).pBuffer, [xdi].$Obj(EditorLine).dLength, dEnd, dTabWidth
    sub eax, sdFirstCol
    imul eax, dCharWidth
    add eax, sdLeft
    mov sdX2, eax
    mov eax, sdX1
    .if SDWORD ptr eax < sdLeft
      m2m sdX1, sdLeft, eax
    .endif
    mov eax, sdX2
    .if SDWORD ptr eax > sdRight
      m2m sdX2, sdRight, eax
    .endif

    mov eax, sdX1
    .if SDWORD ptr eax < sdX2
      .if sdY == -1
        ;Underline position: half the descent + 1 below the base line (at least 3 pixels),
        ;  inside the line RECT
        invoke GetTextMetrics, hDC, addr TM
        mov eax, TM.tmDescent
        shr eax, 1
        inc eax
        .if eax < 3
          mov eax, 3
        .endif
        mov xcx, pRect
        add eax, [xcx].RECT.top
        add eax, TM.tmAscent
        mov edx, [xcx].RECT.bottom
        dec edx
        .if SDWORD ptr eax > SDWORD ptr edx
          mov eax, edx
        .endif
        mov sdY, eax
      .endif
      invoke UriForeColor, xbx, xdi, dBeg
      invoke CreatePen, PS_SOLID, 1, eax
      mov hPen, xax
      mov hPrvPen, $invoke(SelectObject, hDC, hPen)
      invoke MoveToEx, hDC, sdX1, sdY, NULL
      invoke LineTo, hDC, sdX2, sdY
      invoke SelectObject, hDC, hPrvPen
      invoke DeleteObject, hPen
    .endif
  .endw
  ret
DrawLineUris endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvUriAtPoint
; Purpose:    Check if a URI is located at a point of the EditorView.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> POINT in client coordinates.
;             Arg3: -> Buffer that receives the URI (ZTC) or NULL.
;             Arg4: Buffer size in chars.
; Return:     eax = TRUE if a URI is at the point, otherwise FALSE.

EvUriAtPoint proc uses xbx xdi xsi pView:POINTER, pClientPos:PPOINT, pOut:POINTER, dOutChars:DWORD
  local dColumn:DWORD, dCharIndex:DWORD, dIndex:DWORD

  mov xsi, pView
  invoke IsPntInRect, pClientPos, addr [xsi].$Obj(EditorView).TextRect
  .if eax == FALSE
    jmp @@No
  .endif
  mov xbx, [xsi].$Obj(EditorView).pResources

  ;Line at the point
  mov xcx, pClientPos
  mov eax, [xcx].POINT.y
  sub eax, [xsi].$Obj(EditorView).TextRect.top
  xor edx, edx
  div [xbx].$Obj(EditorResources).dLineHeight
  OCall xsi::EditorView.VertIndex2EditorLine, eax
  .if xax == NULL
    jmp @@No
  .endif
  mov xdi, xax                                          ;xdi -> EditorLine

  ;Char at the point (the char cell, not the nearest boundary)
  mov xcx, pClientPos
  mov eax, [xcx].POINT.x
  sub eax, [xsi].$Obj(EditorView).TextRect.left
  xor edx, edx
  div [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
  add eax, [xsi].$Obj(EditorView).FirstVisChar.dCharIndex
  mov dColumn, eax
  .if [xsi].$Obj(EditorView).pWrapTab != NULL
    mov xcx, pClientPos
    mov eax, [xcx].POINT.y
    sub eax, [xsi].$Obj(EditorView).TextRect.top
    xor edx, edx
    div [xbx].$Obj(EditorResources).dLineHeight
    invoke EvWrapCellColumn, xsi, eax, dColumn
    .if eax == -1
      jmp @@No                                          ;Right of the row
    .endif
    mov dColumn, eax
  .endif
  OCall xdi::EditorLine.Col2Index, dColumn, TRUE
  mov dCharIndex, eax

  mov dIndex, 0
  .while TRUE
    invoke UriFind, [xdi].$Obj(EditorLine).pBuffer, [xdi].$Obj(EditorLine).dLength, dIndex
    .break .if eax == -1
    mov dIndex, edx
    .if dCharIndex >= eax && dCharIndex < edx
      .if pOut != NULL && dOutChars != 0
        mov ecx, edx
        sub ecx, eax                                    ;ecx = URI length in chars
        mov edx, dOutChars
        dec edx
        .if ecx > edx
          mov ecx, edx                                  ;Truncate
        .endif
        mov xsi, [xdi].$Obj(EditorLine).pBuffer
        lea xsi, [xsi + sizeof(CHR)*xax]
        mov xdx, pOut
        .while ecx != 0
          movzx eax, CHR ptr [xsi]
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          mov [xdx], ax
        else
          mov [xdx], al
        endif
          add xsi, sizeof(CHR)
          add xdx, sizeof(CHR)
          dec ecx
        .endw
        mov CHR ptr [xdx], 0
      .endif
      mov eax, TRUE
      ret
    .endif
  .endw
@@No:
  xor eax, eax
  ret
EvUriAtPoint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvUriOpen
; Purpose:    Open the URI at a point of the EditorView with the associated application.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> POINT in client coordinates.
; Return:     eax = TRUE if a URI is at the point, otherwise FALSE.

EvUriOpen proc uses xsi pView:POINTER, pClientPos:PPOINT
  local cUri[2048]:CHR

  mov xsi, pView
  invoke EvUriAtPoint, xsi, pClientPos, addr cUri, lengthof cUri
  .if eax != FALSE
    invoke ShellExecute, [xsi].$Obj(EditorView).hWnd, $OfsCStr("open"), addr cUri, NULL, NULL, SW_SHOWNORMAL
    .if xax <= 32
      invoke MessageBeep, MB_ICONWARNING                ;No associated application
    .endif
    mov eax, TRUE
  .endif
  ret
EvUriOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EvUriCursorUpdate
; Purpose:    Update the mouse cursor when <CTRL> is pressed or released (hand over a URI).
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

EvUriCursorUpdate proc uses xsi pView:POINTER
  local Pt:POINT

  mov xsi, pView
  invoke GetCapture
  .if xax == NULL
    invoke GetCursorPos, addr Pt
    invoke ScreenToClient, [xsi].$Obj(EditorView).hWnd, addr Pt
    invoke IsPntInRect, addr Pt, addr [xsi].$Obj(EditorView).TextRect
    .if eax != FALSE
      invoke SendMessage, [xsi].$Obj(EditorView).hWnd, WM_SETCURSOR, [xsi].$Obj(EditorView).hWnd, \
                          (WM_MOUSEMOVE shl 16) or HTCLIENT
    .endif
  .endif
  ret
EvUriCursorUpdate endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.DrawEditorLines
; Purpose:    Draw the EditorLines of the View that intersect a RECT into the back buffer.
; Arguments:  Arg1: -> RECT to update (View client coordinates), e.g. PAINTSTRUCT.rcPaint.
; Return:     Nothing.
; Note:       Lines outside of the RECT are not drawn. The multiline comment state at the begin of
;             each line (dCommentIn) is maintained by Editor.FoldingUpdate, which OnPaint calls before,
;             so no line above the View has to be scanned.

Method EditorView.DrawEditorLines, uses xbx xdi xsi, pUpdateRect:PRECT
  local CodeLineRect:RECT, hBrush:HBRUSH, dCommentExitChar:DWORD, dCurrLineIndex:DWORD
  local dUpdateTop:SDWORD, dUpdateBottom:SDWORD
  local hExtraPen:HPEN, hExtraBlankPen:HPEN, hExtraBrush:HBRUSH, pCurLine:POINTER

;  DbgText "EditorView.OnPaint"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapDrawLines, xsi, pUpdateRect
    ExitMethod
  .endif
  mov xdi, [xsi].pResources

  ;Loop setup
  mrm CodeLineRect.top, [xsi].TextRect.top, eax
  add eax, [xdi].$Obj(EditorResources).dLineHeight
  mov CodeLineRect.bottom, eax
  m2m CodeLineRect.left, [xsi].TextRect.left, edx
  m2m CodeLineRect.right, [xsi].TextRect.right, edx

  ;Vertical range to update, limited to the TextRect
  mov xcx, pUpdateRect
  mov eax, [xcx].RECT.top
  mov dUpdateTop, eax
  mov eax, [xcx].RECT.bottom
  .if SDWORD ptr eax > [xsi].TextRect.bottom
    mov eax, [xsi].TextRect.bottom
  .endif
  mov dUpdateBottom, eax

  ;Pens and brush of the line helpers: dotted alignment lines (less prominent), solid TAB arrows
  invoke CreatePen, PS_DOT, 1, [xdi].$Obj(EditorResources).dAlignLinesColor
  mov hExtraPen, xax
  invoke CreatePen, PS_SOLID, 1, [xdi].$Obj(EditorResources).dAlignLinesColor
  mov hExtraBlankPen, xax
  invoke CreateSolidBrush, [xdi].$Obj(EditorResources).dAlignLinesColor
  mov hExtraBrush, xax

  ;Start looping
  mov xbx, [xsi].pEditor
  mrm dCurrLineIndex, [xsi].FirstVisChar.dLineIndex, edx
  .if edx < [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
    .repeat
      mov xcx, xax                                      ;xcx -> EditorLine
      mov eax, CodeLineRect.bottom
      .if SDWORD ptr eax > dUpdateTop                   ;Lines above the update RECT are skipped
        m2m dCommentExitChar, [xcx].$Obj(EditorLine).dCommentIn, edx
        mov pCurLine, xcx
        OCall xcx::EditorLine.Draw, xsi, addr CodeLineRect, dCommentExitChar
        invoke DrawLineMark, xsi, pCurLine, addr CodeLineRect   ;Line Marks of ADE.ini
        invoke DrawLineExtras, xsi, pCurLine, dCurrLineIndex, addr CodeLineRect, hExtraPen, hExtraBlankPen, hExtraBrush
        invoke DrawLineUris, xsi, pCurLine, addr CodeLineRect
        .if [xsi].dCursorCount != 0
          ;Like the caret, the additional cursors are only shown while the View has the focus
          invoke GetFocus
          .if xax == [xsi].hWnd
            invoke DrawExtraCursors, xsi, dCurrLineIndex, addr CodeLineRect
          .endif
        .endif
      .endif

      ;Search for the next visible EditorLine
      .repeat
        inc dCurrLineIndex
        mov eax, [xbx].$Obj(Editor).Lines.dCount
        .if dCurrLineIndex == eax                       ;No more EditorLines
          mov eax, [xsi].TextRect.bottom
          .if CodeLineRect.top < eax
            mov CodeLineRect.bottom, eax
            mov ecx, [xdi].$Obj(EditorResources).dLineHeight
            add CodeLineRect.top, ecx
            invoke FillRect, [xsi].hViewDC, addr CodeLineRect, [xdi].$Obj(EditorResources).EditorBG.hBrush
            ;AlignmentLines: the configured columns continue down to the bottom of the View
            .ifBitSet [xdi].$Obj(EditorResources).dFlags, ERF_SHOW_ALIGN_LINES
              invoke DrawAlignCols, xsi, [xsi].hViewDC, hExtraPen, CodeLineRect.top, CodeLineRect.bottom
            .endif
          .endif
          jmp @@Done                                    ;Free the helper objects
        .endif
        mov edx, dCurrLineIndex
        .break .if edx >= [xbx].$Obj(Editor).Lines.dCount
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
        .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
          .break                                        ;Next visible line found
        .endif
      .until FALSE                                      ;Hidden (folded) lines are skipped
      mov ecx, [xdi].$Obj(EditorResources).dLineHeight
      add CodeLineRect.top, ecx
      add CodeLineRect.bottom, ecx
      mov edx, dUpdateBottom
    .until SDWORD ptr CodeLineRect.top >= SDWORD ptr edx  ;Below the update RECT => done
  .endif
@@Done:
  invoke DeleteObject, hExtraPen
  invoke DeleteObject, hExtraBlankPen
  invoke DeleteObject, hExtraBrush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  GetLineIndState
; Purpose:    Get the state of one change indicator segment from EditorLine flags.
; Arguments:  Arg1: EditorLine flags.
;             Arg2: ELF_DIRTY_LINE_xxx mask.
;             Arg3: ELF_SAVED_LINE_xxx mask.
; Return:     eax = 0: unchanged, 1: changed and saved (green), 2: changed and not saved (yellow).
;             The values are ordered, so the "worst" state of several lines is the maximum.

GetLineIndState proc dFlags:DWORD, dDirtyMask:DWORD, dSavedMask:DWORD
  xor eax, eax
  mov ecx, dFlags
  test ecx, dSavedMask
  .if !ZERO?
    mov eax, 1
  .else
    test ecx, dDirtyMask
    .if !ZERO?
      mov eax, 2
    .endif
  .endif
  ret
GetLineIndState endp

;Load the brush for a change indicator state into xax. Uses xcx.
GetLineIndBrush macro State:req
  ;ChangeColors of the selection bar section; a hidden state is drawn with the background
  mov xcx, [xsi].pResources
  mov eax, State
  .if eax == 1
    mov xax, [xcx].$Obj(EditorResources).hBrushChangeSaved
  .elseif eax == 2
    mov xax, [xcx].$Obj(EditorResources).hBrushChangeDirty
  .else
    xor eax, eax
  .endif
  .if xax == 0
    mov xax, hBrush
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  FoldArrowDraw
; Purpose:    Draw the symbol of a fold: the smooth arrow of the NeoTreeView (Solution Manager), scaled
;             with the zoom. It is drawn 4 times larger, reduced and kept for the next lines.
; Arguments:  Arg1: DC.
;             Arg2: -> RECT, a square.
;             Arg3: 0 = expanded (down), 1 = collapsed (right).
;             Arg4: Color of the arrow.
;             Arg5: Color behind it.
; Return:     Nothing.

FOLD_ARROW struc
  hMemDC            HDC       0
  hBmp              HBITMAP   0
  hPrvBmp           HBITMAP   0
  dExtent           DWORD     0
  dFore             COLORREF  0
  dBack             COLORREF  0
FOLD_ARROW ends

.data
align ALIGN_DATA
FoldArrows          FOLD_ARROW 2 dup(<>)                ;Expanded, collapsed
.code

FoldArrowDraw proc uses xbx xdi xsi hDC:HDC, pRect:PRECT, dKind:DWORD, dFore:COLORREF, dBack:COLORREF
  local hBigDC:HDC, hBigBmp:HBITMAP, hPrvBig:HBITMAP, hPen:HPEN, hPrvPen:HPEN, hBrush:HBRUSH
  local Rct:RECT, Points[3]:POINT, dBig:DWORD, dMid:DWORD, dHalf:DWORD, dQuart:DWORD, dPenWidth:DWORD

  mov eax, dKind
  imul eax, eax, sizeof(FOLD_ARROW)
  lea xsi, FoldArrows
  add xsi, xax
  mov xbx, pRect
  mov edi, [xbx].RECT.right
  sub edi, [xbx].RECT.left
  .if SDWORD ptr edi <= 0
    ret
  .endif

  mov eax, dFore
  mov ecx, dBack
  .if [xsi].FOLD_ARROW.hMemDC == 0 || edi != [xsi].FOLD_ARROW.dExtent || \
      eax != [xsi].FOLD_ARROW.dFore || ecx != [xsi].FOLD_ARROW.dBack
    mov [xsi].FOLD_ARROW.dExtent, edi
    mov [xsi].FOLD_ARROW.dFore, eax
    mov [xsi].FOLD_ARROW.dBack, ecx
    .if [xsi].FOLD_ARROW.hMemDC == 0
      mov [xsi].FOLD_ARROW.hMemDC, $invoke(CreateCompatibleDC, hDC)
    .else
      invoke SelectObject, [xsi].FOLD_ARROW.hMemDC, [xsi].FOLD_ARROW.hPrvBmp
      invoke DeleteObject, [xsi].FOLD_ARROW.hBmp
    .endif
    mov [xsi].FOLD_ARROW.hBmp, $invoke(CreateCompatibleBitmap, hDC, edi, edi)
    mov [xsi].FOLD_ARROW.hPrvBmp, $invoke(SelectObject, [xsi].FOLD_ARROW.hMemDC, [xsi].FOLD_ARROW.hBmp)

    mov eax, edi
    shl eax, 2
    mov dBig, eax
    mov Rct.right, eax
    mov Rct.bottom, eax
    m2z Rct.left
    m2z Rct.top
    mov hBigDC, $invoke(CreateCompatibleDC, hDC)
    mov hBigBmp, $invoke(CreateCompatibleBitmap, hDC, dBig, dBig)
    mov hPrvBig, $invoke(SelectObject, hBigDC, hBigBmp)
    mov hBrush, $invoke(CreateSolidBrush, dBack)
    invoke FillRect, hBigDC, addr Rct, hBrush
    invoke DeleteObject, hBrush

    ;Same proportions as NeoWindow.DrawArrow: 8 x 4 pixels, line of 1.5 pixels. A box has 14 pixels
    ;  without zoom at 96 DPI
    mov eax, dBig
    shr eax, 1
    mov dMid, eax
    invoke MulDiv, dBig, 4, 14
    mov dHalf, eax
    shr eax, 1
    mov dQuart, eax
    invoke MulDiv, dBig, 3, 28
    mov dPenWidth, eax
    invoke CreatePen, PS_SOLID, dPenWidth, dFore
    mov hPen, xax
    mov hPrvPen, $invoke(SelectObject, hBigDC, hPen)
    mov eax, dMid
    mov ecx, dMid
    mov edx, dMid
    .if dKind == 0
      mov Points[1*sizeof(POINT)].x, eax
      sub eax, dHalf
      mov Points[0*sizeof(POINT)].x, eax
      add ecx, dHalf
      mov Points[2*sizeof(POINT)].x, ecx
      sub edx, dQuart
      mov Points[0*sizeof(POINT)].y, edx
      mov Points[2*sizeof(POINT)].y, edx
      add edx, dHalf
      mov Points[1*sizeof(POINT)].y, edx
    .else
      mov Points[1*sizeof(POINT)].y, eax
      sub eax, dHalf
      mov Points[0*sizeof(POINT)].y, eax
      add ecx, dHalf
      mov Points[2*sizeof(POINT)].y, ecx
      sub edx, dQuart
      mov Points[0*sizeof(POINT)].x, edx
      mov Points[2*sizeof(POINT)].x, edx
      add edx, dHalf
      mov Points[1*sizeof(POINT)].x, edx
    .endif
    invoke Polyline, hBigDC, addr Points, 3
    invoke SetStretchBltMode, [xsi].FOLD_ARROW.hMemDC, HALFTONE
    invoke SetBrushOrgEx, [xsi].FOLD_ARROW.hMemDC, 0, 0, NULL
    invoke StretchBlt, [xsi].FOLD_ARROW.hMemDC, 0, 0, edi, edi, hBigDC, 0, 0, dBig, dBig, SRCCOPY
    invoke SelectObject, hBigDC, hPrvPen
    invoke DeleteObject, hPen
    invoke SelectObject, hBigDC, hPrvBig
    invoke DeleteObject, hBigBmp
    invoke DeleteDC, hBigDC
  .endif
  invoke BitBlt, hDC, [xbx].RECT.left, [xbx].RECT.top, edi, edi, [xsi].FOLD_ARROW.hMemDC, 0, 0, SRCCOPY
  ret
FoldArrowDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FoldArrowsDone
; Purpose:    Free the pictures of the fold symbols (end of the application).
; Arguments:  None.
; Return:     Nothing.

FoldArrowsDone proc uses xbx xsi
  lea xsi, FoldArrows
  xor ebx, ebx
  .while ebx < 2
    .if [xsi].FOLD_ARROW.hMemDC != 0
      invoke SelectObject, [xsi].FOLD_ARROW.hMemDC, [xsi].FOLD_ARROW.hPrvBmp
      invoke DeleteObject, [xsi].FOLD_ARROW.hBmp
      invoke DeleteDC, [xsi].FOLD_ARROW.hMemDC
      m2z [xsi].FOLD_ARROW.hMemDC
    .endif
    add xsi, sizeof(FOLD_ARROW)
    inc ebx
  .endw
  ret
FoldArrowsDone endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.DrawSelectionBar
; Purpose:    Draw the complete Selctionbar.
; Arguments:  None.
; Return:     Nothing.

Method EditorView.DrawSelectionBar, uses xbx xdi xsi
  local cLineNumberBuffer[SDWORD2DEC_MAX_CHARS]:CHR, hBrush:HBRUSH
  local LineNumberRect:RECT, dLineHeight:DWORD
  local PrevLineIndicatorRect:RECT, CurrLineIndicatorRect:RECT, NextLineIndicatorRect:RECT
  local LineFoldingRect:RECT, FoldHeadRect:RECT, dFoldHeadSize:DWORD
  local hPrvPen:HPEN, hPrvBrush:HBRUSH
  local dPrevState:DWORD, dCurrState:DWORD, dNextState:DWORD, dHidIndex:DWORD, dHidFlags:DWORD
  local hFoldPen:HPEN, dFoldX:DWORD, dFoldMidY:DWORD, dFoldKind:DWORD, dLineEndY:DWORD, dLineFlags:DWORD
  local BookmarkRect:RECT, BmBoxRect:RECT, dRegForeColor:DWORD
  local hBmPen:HPEN, hBmBrush:HBRUSH, dBmForeColor:DWORD
  local cBmText[2]:CHR, MarkRect:RECT, hMarkBrush:HBRUSH, dRegBackColor:DWORD, hRegFont:HFONT
  local dRowsHeight:DWORD

;  DbgText "EditorView.DrawSelectionBar"
  SetObject xsi
  mov xdi, [xsi].pResources
  mrm dLineHeight, [xdi].$Obj(EditorResources).dLineHeight, eax
  m2m dFoldHeadSize, [xsi].dBoxSize, ecx                ;See SetGuiLayout

  ;Draw selection bar background
  invoke FillRect, [xsi].hViewDC, addr [xsi].SelBarRect, \
                   [xdi].$Obj(EditorResources).SelBarTextRegular.Background.hBrush

  ;Draw line numbers and indicators
  ;Loop setup
  mov edx, [xsi].SelBarRect.left
  mov LineNumberRect.left, edx
  add edx, [xsi].SelBarRect.right
  mov PrevLineIndicatorRect.right, edx
  mov CurrLineIndicatorRect.right, edx
  mov NextLineIndicatorRect.right, edx
  sub edx, [xsi].dMarkWidth
  mov PrevLineIndicatorRect.left, edx
  mov CurrLineIndicatorRect.left, edx
  mov NextLineIndicatorRect.left, edx
  mov LineFoldingRect.right, edx
  sub edx, [xsi].dBoxGap
  mov FoldHeadRect.right, edx
  ;Columns from right to left: indicators, folding, bookmarks, line numbers (see SetGuiLayout)
  mov edx, LineFoldingRect.right
  sub edx, [xsi].dFoldColWidth
  mov LineFoldingRect.left, edx
  mov BookmarkRect.right, edx
  sub edx, [xsi].dBookmarkColWidth
  mov BookmarkRect.left, edx
  mov LineNumberRect.right, edx

  mov ecx, [xsi].SelBarRect.top
  mov LineNumberRect.top, ecx
  mov LineFoldingRect.top, ecx
  mov PrevLineIndicatorRect.top, ecx
  add ecx, LINEINDICATOR_SPACE_TOP
  mov FoldHeadRect.top, ecx
  mov CurrLineIndicatorRect.top, ecx
  mov PrevLineIndicatorRect.bottom, ecx

  mov edx, dLineHeight
  mov LineNumberRect.bottom, edx
  mov LineFoldingRect.bottom, edx
  mov NextLineIndicatorRect.bottom, edx
  sub edx, LINEINDICATOR_SPACE_BOTTOM
  mov NextLineIndicatorRect.top, edx
  mov CurrLineIndicatorRect.bottom, edx

  ;The boxes are vertically centered in the line
  mov eax, dLineHeight
  sub eax, dFoldHeadSize
  sar eax, 1
  add eax, [xsi].SelBarRect.top
  mov FoldHeadRect.top, eax

  mov ecx, dFoldHeadSize
  mov edx, FoldHeadRect.right
  sub edx, ecx
  mov FoldHeadRect.left, edx
  mov edx, FoldHeadRect.top
  add edx, ecx
  mov FoldHeadRect.bottom, edx

  invoke SetTextColor, [xsi].hViewDC, [xdi].$Obj(EditorResources).SelBarTextRegular.ForeColor
  invoke SelectObject, [xsi].hViewDC, [xdi].$Obj(EditorResources).SelBarTextRegular.hFont
  m2m hBrush, [xdi].$Obj(EditorResources).SelBarTextRegular.Background.hBrush, xax
  m2m dRegForeColor, [xdi].$Obj(EditorResources).SelBarTextRegular.ForeColor, eax
  m2m dRegBackColor, [xdi].$Obj(EditorResources).SelBarTextRegular.Background.Color, eax
  m2m hRegFont, [xdi].$Obj(EditorResources).SelBarTextRegular.hFont, xax
  m2m hBmPen, [xdi].$Obj(EditorResources).hBookmarkPen, xax
  m2m hBmBrush, [xdi].$Obj(EditorResources).hBookmarkBrush, xax
  m2m dBmForeColor, [xdi].$Obj(EditorResources).dBookmarkForeColor, eax

  mov xcx, [xsi].pEditor
  mov edx, [xsi].FirstVisChar.dLineIndex
  mov ebx, edx
  .if edx >= [xcx].$Obj(Editor).Lines.dCount
    ExitMethod
  .endif
  OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, edx
  mov xdi, xax                                          ;xdi -> Current EditorLine

  ;Folding scope drawing objects
  mov xcx, [xsi].pResources
  mov eax, [xcx].$Obj(EditorResources).SelBarTextRegular.ForeColor
  invoke CreatePen, PS_SOLID, 1, eax
  mov hFoldPen, xax
  mov hPrvPen, $invoke(SelectObject, [xsi].hViewDC, hFoldPen)
  mov hPrvBrush, $invoke(SelectObject, [xsi].hViewDC, hBrush)
  mov eax, FoldHeadRect.left                            ;Horizontal center of the fold boxes
  add eax, FoldHeadRect.right
  shr eax, 1
  mov dFoldX, eax

  m2m dRowsHeight, dLineHeight, eax
  .if [xsi].pWrapTab != NULL
    ;Word wrap: the first line can begin above the View
    mov eax, [xsi].dWrapFirstRow
    imul eax, dLineHeight
    neg eax
    add LineNumberRect.top, eax
    add LineNumberRect.bottom, eax
    add LineFoldingRect.top, eax
    add LineFoldingRect.bottom, eax
    add FoldHeadRect.top, eax
    add FoldHeadRect.bottom, eax
    add PrevLineIndicatorRect.top, eax
    add PrevLineIndicatorRect.bottom, eax
    add CurrLineIndicatorRect.top, eax
    add CurrLineIndicatorRect.bottom, eax
    add NextLineIndicatorRect.top, eax
    add NextLineIndicatorRect.bottom, eax
  .endif

  ;Start looping
  .while TRUE
    mov eax, LineNumberRect.top
    .break .if SDWORD ptr eax > [xsi].SelBarRect.bottom

    ;Draw line number
    lea edx, [ebx + 1]                                  ;edx = Line Number
    sub edx, [xsi].sdLineNumberOffset                   ;Relative zero
    invoke sdword2dec, addr cLineNumberBuffer, edx
    invoke FillRect, [xsi].hViewDC, addr LineNumberRect, hBrush
    .if [xdi].$Obj(EditorLine).dDbgMark != 0            ;Breakpoint, current line of the debugger
      ;The breakpoint marker has the size of a change marker (current line indicator)
      mov eax, LineNumberRect.left
      mov MarkRect.left, eax
      add eax, CurrLineIndicatorRect.right
      sub eax, CurrLineIndicatorRect.left
      mov MarkRect.right, eax
      m2m MarkRect.top, CurrLineIndicatorRect.top, eax
      m2m MarkRect.bottom, CurrLineIndicatorRect.bottom, eax
      invoke DbgDrawNumber, [xsi].hViewDC, addr MarkRect, [xdi].$Obj(EditorLine).dDbgMark, \
                            dRegBackColor, hRegFont
      .if eax != CLR_INVALID
        invoke SetTextColor, [xsi].hViewDC, eax
      .endif
    .endif
    invoke DrawText, [xsi].hViewDC, addr cLineNumberBuffer, -1, addr LineNumberRect, \
                     DT_SINGLELINE or DT_VCENTER or DT_RIGHT
    .if [xdi].$Obj(EditorLine).dDbgMark != 0
      invoke SetTextColor, [xsi].hViewDC, dRegForeColor
      invoke SelectObject, [xsi].hViewDC, hRegFont
    .endif

    ;Draw the bookmark marker: a box with the key inside
    mov eax, [xdi].$Obj(EditorLine).dBookmark
    .if eax != 0
      invoke BmKeyToIndex, eax
      .if eax != -1
        invoke BmKeyStr, addr cBmText, eax
        ;Same geometry as the fold box: square of dBoxSize after a gap, same vertical position
        mov eax, BookmarkRect.left
        add eax, [xsi].dBoxGap
        mov BmBoxRect.left, eax
        add eax, dFoldHeadSize
        mov BmBoxRect.right, eax
        m2m BmBoxRect.top, FoldHeadRect.top, eax
        m2m BmBoxRect.bottom, FoldHeadRect.bottom, eax
        ;Box with the BookmarkColors of the editor section (hFoldPen and hBrush are selected)
        invoke SelectObject, [xsi].hViewDC, hBmPen
        invoke SelectObject, [xsi].hViewDC, hBmBrush
        invoke Rectangle, [xsi].hViewDC, BmBoxRect.left, BmBoxRect.top, \
                                         BmBoxRect.right, BmBoxRect.bottom
        invoke SelectObject, [xsi].hViewDC, hFoldPen
        invoke SelectObject, [xsi].hViewDC, hBrush
        invoke SetTextColor, [xsi].hViewDC, dBmForeColor
        m2m BmBoxRect.top, LineNumberRect.top, eax      ;Center the key in the line
        m2m BmBoxRect.bottom, LineNumberRect.bottom, eax
        invoke DrawText, [xsi].hViewDC, addr cBmText, 1, addr BmBoxRect, \
                         DT_SINGLELINE or DT_VCENTER or DT_CENTER or DT_NOCLIP
        invoke SetTextColor, [xsi].hViewDC, dRegForeColor
      .endif
    .endif

    ;Get the indicator states of this line
    invoke GetLineIndState, [xdi].$Obj(EditorLine).dFlags, ELF_DIRTY_LINE_PREV, ELF_SAVED_LINE_PREV
    mov dPrevState, eax
    invoke GetLineIndState, [xdi].$Obj(EditorLine).dFlags, ELF_DIRTY_LINE_CURR, ELF_SAVED_LINE_CURR
    mov dCurrState, eax
    invoke GetLineIndState, [xdi].$Obj(EditorLine).dFlags, ELF_DIRTY_LINE_NEXT, ELF_SAVED_LINE_NEXT
    mov dNextState, eax

    ;Merge the states of the hidden (folded) lines that follow this line:
    ;  everything inside the fold is shown on the current segment, the boundary after the last
    ;  hidden line is shown on the next segment.
    mov dHidIndex, ebx
    .while TRUE
      inc dHidIndex
      mov edx, dHidIndex
      mov xcx, [xsi].pEditor
      .break .if edx >= [xcx].$Obj(Editor).Lines.dCount
      OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, edx
      .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
        .break                                          ;Next visible line reached
      .endif
      m2m dHidFlags, [xax].$Obj(EditorLine).dFlags, ecx

      mov eax, dNextState                               ;The previous boundary is now inside the fold
      .if eax > dCurrState
        mov dCurrState, eax
      .endif
      invoke GetLineIndState, dHidFlags, ELF_DIRTY_LINE_PREV, ELF_SAVED_LINE_PREV
      .if eax > dCurrState
        mov dCurrState, eax
      .endif
      invoke GetLineIndState, dHidFlags, ELF_DIRTY_LINE_CURR, ELF_SAVED_LINE_CURR
      .if eax > dCurrState
        mov dCurrState, eax
      .endif
      invoke GetLineIndState, dHidFlags, ELF_DIRTY_LINE_NEXT, ELF_SAVED_LINE_NEXT
      mov dNextState, eax
    .endw

    ;Draw prev line indicator
    GetLineIndBrush dPrevState
    lea xdx, PrevLineIndicatorRect
    invoke FillRect, [xsi].hViewDC, xdx, xax

    ;Draw curr line indicator
    GetLineIndBrush dCurrState
    lea xdx, CurrLineIndicatorRect
    invoke FillRect, [xsi].hViewDC, xdx, xax

    ;Draw next line indicator
    GetLineIndBrush dNextState
    lea xdx, NextLineIndicatorRect
    invoke FillRect, [xsi].hViewDC, xdx, xax

    ;Line mark stripe (Line Marks of ADE.ini) over the whole indicator column of the line
    invoke LineMarkFind, [xsi].pResources, xdi
    .if xax != NULL
      mov xcx, [xax].LINEMARK.hStripeBrush
      .if xcx != 0
        mov hMarkBrush, xcx
        m2m MarkRect.left, CurrLineIndicatorRect.left, eax
        m2m MarkRect.right, CurrLineIndicatorRect.right, eax
        m2m MarkRect.top, PrevLineIndicatorRect.top, eax
        m2m MarkRect.bottom, NextLineIndicatorRect.bottom, eax
        invoke FillRect, [xsi].hViewDC, addr MarkRect, hMarkBrush
      .endif
    .endif

    ;Draw the folding scope
    mov eax, LineFoldingRect.top
    add eax, LineFoldingRect.bottom
    sar eax, 1
    mov dFoldMidY, eax
    m2m dLineFlags, [xdi].$Obj(EditorLine).dFlags, edx
    .ifAnyBitSet dLineFlags, ELF_FOLD_HEAD_EXPAND or ELF_FOLD_HEAD_COLLAPSE
      ;Head line: arrow with scope line above (inside an outer block) and below
      .ifBitSet dLineFlags, ELF_FOLD_LINE
        invoke MoveToEx, [xsi].hViewDC, dFoldX, LineFoldingRect.top, NULL
        invoke LineTo, [xsi].hViewDC, dFoldX, FoldHeadRect.top
      .endif
      .ifAnyBitSet dLineFlags, ELF_FOLD_DOWN or ELF_FOLD_HEAD_EXPAND or ELF_FOLD_SHOW_END
        invoke MoveToEx, [xsi].hViewDC, dFoldX, FoldHeadRect.bottom, NULL
        invoke LineTo, [xsi].hViewDC, dFoldX, LineFoldingRect.bottom
      .endif
      mov dFoldKind, 0
      .ifBitSet dLineFlags, ELF_FOLD_HEAD_COLLAPSE
        mov dFoldKind, 1
      .endif
      invoke FoldArrowDraw, [xsi].hViewDC, addr FoldHeadRect, dFoldKind, dRegForeColor, dRegBackColor

    .elseIfBitSet dLineFlags, ELF_FOLD_LINE
      ;Line inside a block: scope line, down to the middle only on the last line
      mov eax, dFoldMidY
      .ifBitSet dLineFlags, ELF_FOLD_DOWN
        mov eax, LineFoldingRect.bottom
      .endif
      mov dLineEndY, eax
      invoke MoveToEx, [xsi].hViewDC, dFoldX, LineFoldingRect.top, NULL
      invoke LineTo, [xsi].hViewDC, dFoldX, dLineEndY
      .ifBitSet dLineFlags, ELF_FOLD_END
        ;End tick
        invoke MoveToEx, [xsi].hViewDC, dFoldX, dFoldMidY, NULL
        invoke LineTo, [xsi].hViewDC, FoldHeadRect.right, dFoldMidY
      .endif
    .endif

    .if [xsi].pWrapTab != NULL
      ;Word wrap: the scope line continues beside the other rows of the line
      invoke EvWrapLineRows, xsi, ebx
      imul eax, dLineHeight
      mov dRowsHeight, eax
      .if eax != dLineHeight
        xor ecx, ecx
        .ifBitSet dLineFlags, ELF_FOLD_DOWN
          .ifAnyBitSet dLineFlags, ELF_FOLD_LINE or ELF_FOLD_HEAD_EXPAND or ELF_FOLD_HEAD_COLLAPSE
            inc ecx
          .endif
        .endif
        .ifAnyBitSet dLineFlags, ELF_FOLD_HEAD_EXPAND or ELF_FOLD_HEAD_COLLAPSE
          .ifAnyBitSet dLineFlags, ELF_FOLD_HEAD_EXPAND or ELF_FOLD_SHOW_END
            inc ecx
          .endif
        .endif
        .if ecx != 0
          mov eax, LineFoldingRect.top
          add eax, dRowsHeight
          mov dLineEndY, eax
          invoke MoveToEx, [xsi].hViewDC, dFoldX, LineFoldingRect.bottom, NULL
          invoke LineTo, [xsi].hViewDC, dFoldX, dLineEndY
        .endif
      .endif
    .endif

    mov xdi, [xsi].pEditor
    MoveToNextVisEditorLine xdi, ebx
    .break .if xax == NULL
    mov xdi, xax                                          ;xdi -> Current EditorLine

    ;Update all RECTs
    mov eax, dRowsHeight
    add LineNumberRect.top, eax
    add LineNumberRect.bottom, eax
    add LineFoldingRect.top, eax
    add LineFoldingRect.bottom, eax
    add FoldHeadRect.top, eax
    add FoldHeadRect.bottom, eax
    add PrevLineIndicatorRect.top, eax
    add PrevLineIndicatorRect.bottom, eax
    add CurrLineIndicatorRect.top, eax
    add CurrLineIndicatorRect.bottom, eax
    add NextLineIndicatorRect.top, eax
    add NextLineIndicatorRect.bottom, eax
  .endw

  invoke SelectObject, [xsi].hViewDC, hPrvBrush
  invoke SelectObject, [xsi].hViewDC, hPrvPen
  invoke DeleteObject, hFoldPen
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.Done
; Purpose:    Finalize the EditorView object.
; Arguments:  None.
; Return:     Nothing.

Method EditorView.Done, uses xsi
  SetObject xsi
;  DbgText "EditorView.Done"
  OCall $ObjTmpl(Application).Tips::CodeTips.TipViewGone, xsi  ;Close its code tip
  OCall $ObjTmpl(Application).Compl::CodeComplete.ViewGone, xsi  ;Close its completion list
  invoke EvWrapFree, xsi
  .if [xsi].pCursors != NULL
    MemFree [xsi].pCursors
    mov [xsi].pCursors, NULL
  .endif
  invoke SelectObject, [xsi].hViewDC, [xsi].hPrvViewBmp ;xax = hViewBmp
  invoke DeleteObject, xax                              ;Delete memory bitmap
  invoke DeleteDC, [xsi].hViewDC                        ;Delete memory DC
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorVisCountsUpdate
; Purpose:    Recount the visible (not hidden) lines if lines were inserted, removed, hidden or shown.
;             Each EditorLine gets the number of visible lines above it (dVisIndex).
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.
; Note:       Only this pass is proportional to the file size. It runs once after a change, not on
;             each scroll step.

EditorVisCountsUpdate proc uses xbx xdi pEditor:POINTER
  local dCount:DWORD

  mov xbx, pEditor
  .if [xbx].$Obj(Editor).dVisCountsDirty != FALSE
    mov [xbx].$Obj(Editor).dVisCountsDirty, FALSE
    mov dCount, 0
    .ColForEach [xbx].$Obj(Editor).Lines, edi
      mov ecx, dCount
      mov [xax].$Obj(EditorLine).dVisIndex, ecx
      .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
        inc dCount
      .endif
    .ColNext
    m2m [xbx].$Obj(Editor).dVisLineCount, dCount, ecx
    .if dAdeWordWrap != FALSE
      invoke EvWrapEditorSync, xbx
    .endif
  .endif
  ret
EditorVisCountsUpdate endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.GetCodeData
; Purpose:    Get the visible line counts (Editor.dVisLineCount and dFirstVisLineCount).
; Arguments:  Arg1: 1st visible line index.
; Return:     Nothing.
; Note:       O(1), unless the counts must be rebuilt after a change (EditorVisCountsUpdate).

Method EditorView.GetCodeData, uses xbx xsi, dFirstVisLineIndex:DWORD
;  DbgText "EditorView.GetCodeData"
  SetObject xsi
  mov xbx, [xsi].pEditor
  invoke EditorVisCountsUpdate, xbx
  mov edx, dFirstVisLineIndex
  .if edx < [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
    mov eax, [xax].$Obj(EditorLine).dVisIndex
  .else
    mov eax, [xbx].$Obj(Editor).dVisLineCount         ;All visible lines are above
  .endif
  mov [xsi].dFirstVisLineCount, eax
  .if [xsi].pWrapTab != NULL
    invoke EvWrapSync, xsi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.Init
; Purpose:    Initialize the EditorView object.
; Arguments:  Arg1: -> Owner object (EditorDisplay).
;             Arg2: -> RECT.
;             Arg3: -> EditorResources.
; Return:     eax = hWnd or 0 if failed.

Method EditorView.Init, uses xbx xdi xsi, pOwner:POINTER, pRect:PRECT, pResources:$ObjPtr(EditorResources)
;  DbgText "EditorView.Init"
  SetObject xsi
  mov xdx, pOwner
  mov xax, [xdx].$Obj(EditorDisplay).pOwner
  mov [xsi].pEditor, xax                                ;Save this POINTER for quick access
  ACall xsi.Init, xdx, 0
  mrm [xsi].pResources, pResources, xax

  ;Calculate the line height
  mov ecx, [xax].$Obj(EditorResources).dCodeLineSpace
  add ecx, [xax].$Obj(EditorResources).EditorTextRegular.FontMetric.y
  mov [xax].$Obj(EditorResources).dLineHeight, ecx

  ;Set 1st visible line and gatter code information
  mov [xsi].FirstVisChar.dLineIndex, 0
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex  ;Get code initial data

  ;Create the EditorView window
  mov xbx, pRect
  mov xdi, pOwner
  invoke CreateWindowEx, 0, offset szEditorViewClassName, NULL, WS_CHILD, \
                         [xbx].RECT.left, [xbx].RECT.top, [xbx].RECT.right, [xbx].RECT.bottom, \
                         [xdi].$Obj(EditorDisplay).hWnd, 0, hInstance, xsi

  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL          ;Show the window
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnCreate
; Purpose:    Event procedure for WM_CONTEXTMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnContextMenu, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local ClientPoint:POINT, SceenPoint:POINT, hContextMenu:HMENU
  local dCol:DWORD, dAddState:DWORD, dDelState:DWORD

  ANNOTATION use:wParam

;  DbgText "OnContextMenu.Init"
  SetObject xsi
  PntS2Pnt SceenPoint, lParam
  s2s ClientPoint, SceenPoint, xax, xdx
  invoke ScreenToClient, [xsi].hWnd, addr ClientPoint
  mov eax, [xsi].dSelBarWidth
  .if ClientPoint.x >= eax                                ;In TextRect?
    mov xdx, [xsi].pOwner
    mov xcx, [xdx].$Obj(EditorDisplay).pOwner
    mov xdx, [xcx].$Obj(Editor).pOwner
    mov xbx, [xdx].$Obj(ClientWnd).pOwner                 ;xbx -> Application

    mov hContextMenu, $invoke(GetSubMenu, [xbx].$Obj(Application).hMenuContextEditor, 0)

    ;Alignment lines: column boundary nearest to the mouse position (0-based, TABs expanded)
    mov xdi, [xsi].pResources
    mov ecx, [xdi].$Obj(EditorResources).EditorTextRegular.FontMetric.x
    .if ecx == 0
      inc ecx
    .endif
    mov eax, ClientPoint.x
    sub eax, [xsi].TextRect.left
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov edx, ecx
    shr edx, 1
    add eax, edx                                        ;Round to the nearest boundary
    xor edx, edx
    div ecx
    add eax, [xsi].FirstVisChar.dCharIndex
    mov dCol, eax
    mov [xbx].$Obj(Application).pAlignRes, xdi
    mov [xbx].$Obj(Application).dAlignCol, eax
    mov dAddState, MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
    mov dDelState, MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
    OCall xdi::EditorResources.AlignColFind, dCol
    .if eax != -1
      mov dDelState, MF_BYCOMMAND or MF_ENABLED          ;A line is at this column
    .elseif [xdi].$Obj(EditorResources).AlignCols.dCount < ALIGN_COLS_MAX
      mov dAddState, MF_BYCOMMAND or MF_ENABLED
    .endif
    invoke EnableMenuItem, hContextMenu, IDM_ALIGN_ADD, dAddState
    invoke EnableMenuItem, hContextMenu, IDM_ALIGN_DEL, dDelState

    ;Get the Application.hWnd since the NeoMenu is acting as an interceptor on that window
    invoke TrackPopupMenuEx, hContextMenu, TPM_LEFTALIGN or TPM_TOPALIGN or TPM_RIGHTBUTTON, \
                             SceenPoint.x, SceenPoint.y, [xbx].$Obj(Application).hWnd, NULL
    invoke PostMessage, [xbx].$Obj(Application).hWnd, WM_NULL, 0, 0     ;Fix: not popping up right
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero to continue the window creation process and -1 to stop it.

Method EditorView.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnCreate"
  SetObject xsi
  mov xbx, $invoke(GetDC, [xsi].hWnd)
  mov [xsi].hViewDC, $invoke(CreateCompatibleDC, xbx)
  invoke SetBkMode, [xsi].hViewDC, TRANSPARENT
  invoke CreateCompatibleBitmap, xbx, 1, 1
  mov [xsi].hViewBmp, xax
  mov [xsi].hPrvViewBmp, $invoke(SelectObject, [xsi].hViewDC, [xsi].hViewBmp)
  invoke ReleaseDC, [xsi].hWnd, xbx

  ;Set Caret on first line
  mov [xsi].CaretLocation.dCharIndex, 0
  mov [xsi].CaretLocation.dLineIndex, 0

  ;Start selection here too (in case we start a selection change right after the initialization)
  mov xdx, [xsi].pEditor
  mov [xdx].$Obj(Editor).SelectionFst.dCharIndex, 0
  mov [xdx].$Obj(Editor).SelectionFst.dLineIndex, 0
MethodEnd

; EditorView.OnGesture and EditorView.OnGestureNotify: see ADE_Touch.inc

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnKillFocus"
  SetObject xsi
  OCall $ObjTmpl(Application).Tips::CodeTips.TipViewGone, xsi  ;Close its code tip
  OCall $ObjTmpl(Application).Compl::CodeComplete.ViewGone, xsi  ;Close its completion list
  ;Ucomment for Release Version
  OCall xsi.CaretHide
  OCall xsi.CaretDestroy
  .if [xsi].dCursorCount != 0
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE      ;Hide the additional cursors with the caret
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  OutLineLocation
; Purpose:    Find "File(123) :" in a line of the output pane (UASM, RC, ...).
; Arguments:  Arg1: -> EditorLine.
;             Arg2: -> Buffer for the file name (OUT_PATH_CHARS).
; Return:     eax = Line number (1 based) or 0 if the line has no location.

OUT_PATH_CHARS      equ   1024

OutLineLocation proc uses xbx xdi xsi pLine:POINTER, pFile:PSTRING
  local dStart:DWORD, dLength:DWORD, dNumber:DWORD, dDigits:DWORD

  mov xsi, pLine
  mov xdi, [xsi].$Obj(EditorLine).pBuffer
  m2m dLength, [xsi].$Obj(EditorLine).dLength, eax
  .if xdi == NULL || eax == 0
    xor eax, eax
    ret
  .endif
  ;Leading blanks
  xor ebx, ebx
  .while ebx < dLength
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xbx]
    .break .if eax != " " && eax != TAB
    inc ebx
  .endw
  mov dStart, ebx
  ;Each "(" followed by digits, ")", blanks and ":"
  .while ebx < dLength
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xbx]
    .if eax == "(" && ebx > dStart
      mov ecx, ebx
      inc ecx
      mov dNumber, 0
      mov dDigits, 0
      .while ecx < dLength
        movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx]
        .break .if eax < "0" || eax > "9"
        sub eax, "0"
        imul edx, dNumber, 10
        add edx, eax
        mov dNumber, edx
        inc dDigits
        inc ecx
      .endw
      .if dDigits != 0 && ecx < dLength
        movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx]
        .if eax == ")"
          inc ecx
          .while ecx < dLength
            movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx]
            .break .if eax != " " && eax != TAB
            inc ecx
          .endw
          .if ecx < dLength
            movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx]
            .if eax == ":" && dNumber != 0
              ;File name = dStart .. ebx (trailing blanks removed)
              mov ecx, ebx
              .while ecx > dStart
                movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)]
                .break .if eax != " " && eax != TAB
                dec ecx
              .endw
              sub ecx, dStart
              .if ecx != 0 && ecx < OUT_PATH_CHARS
                mov edx, dStart
                lea xax, [xdi + sizeof(CHR)*xdx]
                shl ecx, 1                                ;Bytes
                mov dLength, ecx
                invoke MemClone, pFile, xax, dLength
                mov xcx, pFile
                mov edx, dLength
                mov CHR ptr [xcx + xdx], 0
                mov eax, dNumber
                ret
              .endif
            .endif
          .endif
        .endif
      .endif
    .endif
    inc ebx
  .endw
  xor eax, eax
  ret
OutLineLocation endp

; --------------------------------------------------------------------------------------------------
; Procedure:  OutJumpToLine
; Purpose:    Output pane (content type OUT): open the file of a "File(123) : ..." line at that
;             line. A relative file name refers to the folder in "[...]" of the title line above
;             ("# Build App   [D:\Projects\App]", see Scripts\ADE_BuildLib.lua). File name and folder
;             can start with a variable ("$(ObjAsmDir)\...", "%Name%\..."), see AdePathExpand.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Line index.
; Return:     eax = TRUE if the line has a location (the double click is handled).

OutJumpToLine proc uses xbx xdi xsi pView:POINTER, dLineIndex:DWORD
  local cFile[OUT_PATH_CHARS]:CHR, cPath[OUT_PATH_CHARS + MAX_PATH]:CHR
  local dNumber:DWORD, dIndex:DWORD, pEditor:POINTER

  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pEditor
  mov pEditor, xbx
  .if [xbx].$Obj(Editor).FileTypeInfo.dContentType != ECT_OUT
    xor eax, eax
    ret
  .endif
  mov eax, dLineIndex
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    xor eax, eax
    ret
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
  mov xcx, xax
  invoke OutLineLocation, xcx, addr cFile
  .if eax == 0
    ret
  .endif
  mov dNumber, eax
  invoke AdePathExpand, addr cFile, addr cFile, lengthof cFile  ;$(ObjAsmDir)\..., %Name%\...

  ;Absolute path? ("X:\..." or "\\server\...")
  lea xdi, cPath
  mov CHR ptr [xdi], 0
  xor ecx, ecx
  .if cFile[sizeof(CHR)] == ":"
    inc ecx
  .elseif cFile == "\" && cFile[sizeof(CHR)] == "\"
    inc ecx
  .endif
  .if ecx == 0
    ;Base folder: "[...]" at the end of the nearest title line ("# ") above
    mov eax, dLineIndex
    mov dIndex, eax
    .while TRUE
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
      mov xcx, [xax].$Obj(EditorLine).pBuffer
      mov edx, [xax].$Obj(EditorLine).dLength
      .if xcx != NULL && edx > 2
        .if CHR ptr [xcx] == "#" && CHR ptr [xcx + sizeof(CHR)] == " "
          ;Last "[" and the "]" behind it
          .if CHR ptr [xcx + sizeof(CHR)*xdx - sizeof(CHR)] == "]"
            dec edx                                     ;Index of "]"
            mov eax, edx
            .while eax != 0
              dec eax
              .break .if CHR ptr [xcx + sizeof(CHR)*xax] == "["
            .endw
            .if CHR ptr [xcx + sizeof(CHR)*xax] == "["
              inc eax                                   ;First char of the folder
              sub edx, eax                              ;Chars
              .if edx != 0 && edx < OUT_PATH_CHARS
                lea xsi, [xcx + sizeof(CHR)*xax]          ;xsi is not needed any more
                shl edx, 1
                mov dIndex, edx                         ;Bytes (dIndex is not needed any more)
                invoke MemClone, xdi, xsi, dIndex
                mov edx, dIndex
                mov CHR ptr [xdi + xdx], 0
                invoke StrCat, xdi, $OfsCStr("\")
              .endif
            .endif
          .endif
          .break                                        ;Title line found
        .endif
      .endif
      .break .if dIndex == 0
      dec dIndex
    .endw
  .endif
  invoke StrCat, xdi, addr cFile
  invoke AdePathExpand, xdi, xdi, lengthof cPath        ;Folder "[$(ObjAsmDir)\...]"

  OCall $ObjTmpl(Application)::Application.LaunchEditor, xdi, SW_SHOW
  .if xax != NULL
    mov xbx, xax
    mov eax, dNumber
    dec eax
    mov dIndex, eax
    invoke EditorGotoLine, xbx, dIndex, 0
  .endif
  mov eax, TRUE
  ret
OutJumpToLine endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnLButtonDblClk
; Purpose:    Event procedure for WM_LBUTTONDBLCLK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnLButtonDblClk, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dSelBeg:DWORD, dSelEnd:DWORD, dNeedRedrawing:DWORD, CursorPos:POINT

;  DbgText "EditorView.OnLButtonDblClk"
  SetObject xsi
  ;Selection bar: the 2nd click acts like the 1st one (line selection). The caret was not moved
  ;  there, so a word selection would use the previous caret position.
  PntS2Pnt CursorPos, lParam
  invoke IsPntInRect, addr CursorPos, addr [xsi].TextRect
  .if eax == FALSE
    OCall xsi.OnLButtonDown, wParam, lParam
    xor eax, eax
    ExitMethod
  .endif

  ;Output pane: a double click on "File(123) : ..." opens the file at the line
  invoke OutJumpToLine, xsi, [xsi].CaretLocation.dLineIndex
  .if eax != FALSE
    xor eax, eax
    ExitMethod
  .endif

  ;Remember the double click, a 3rd click selects the whole line (OnLButtonDown)
  invoke GetMessageTime
  mov [xsi].dDblClkTime, eax
  s2s [xsi].DblClkPt, CursorPos, xax, xdx

  mov [xsi].dLockedCharIndex, -1
  mov dNeedRedrawing, 0
  mov xdi, [xsi].pEditor
  mov edx, [xsi].CaretLocation.dLineIndex
  .if edx < [xdi].$Obj(Editor).Lines.dCount
    OCall [xdi].$Obj(Editor).Lines::Collection.ItemAt, edx
    mov xbx, xax
    ;Search for the end of a word
    mov edx, [xsi].CaretLocation.dCharIndex
    .while TRUE
      mov xcx, [xbx].$Obj(EditorLine).pBuffer
      movzx eax, CHR ptr [xcx + sizeof(CHR)*xdx]
      .break .if eax == 0
      GetCharType eax, ecx
      .if !(ecx & CHR_WORD)
        .break
      .endif
      inc edx
    .endw
    mov dSelEnd, edx

    ;Search beginning of word
    mov edx, [xsi].CaretLocation.dCharIndex
    .while edx > 0
      mov xcx, [xbx].$Obj(EditorLine).pBuffer
      movzx eax, CHR ptr [xcx + sizeof(CHR)*xdx - sizeof(CHR)]
      .if eax == '.'
        .break
      .else
        GetCharType eax, ecx
        .if !(ecx & CHR_WORD)
          .break
        .endif
      .endif
      dec edx
    .endw
    mov dSelBeg, edx

    .if edx != dSelEnd
      OCall xdi::Editor.SelectionResetLines
      m2m [xdi].$Obj(Editor).SelectionFst.dCharIndex, dSelBeg, eax
      mrm [xdi].$Obj(Editor).SelectionLst.dCharIndex, dSelEnd, eax
      mov [xsi].CaretLocation.dCharIndex, eax             ;Move caret to the selection end

      mov eax, [xsi].CaretLocation.dLineIndex
      mov [xdi].$Obj(Editor).SelectionFst.dLineIndex, eax
      mov [xdi].$Obj(Editor).SelectionLst.dLineIndex, eax

      OCall xdi::Editor.SelectionSet
      add dNeedRedrawing, eax
      BitSet [xdi].$Obj(Editor).dFlags, EDF_CARET_LOCKED
    .endif

    .if dNeedRedrawing != 0
      invoke RedrawWindow, [xsi].hWnd, addr [xsi].TextRect, 0, RDW_UPDATENOW or RDW_INVALIDATE
    .endif
  .endif

  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  EvTripleClick
; Purpose:    Check if a click is the 3rd click of a triple click and if so, select the whole line.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> POINT, click position in client coordinates.
;             Arg3: -> POINT, click position as text index (ClientPos2TextIndex).
; Return:     eax = TRUE if it was a triple click (handled), otherwise FALSE.

EvTripleClick proc uses xbx xdi xsi pView:$ObjPtr(EditorView), pPoint:ptr POINT, pIndex:ptr POINT
  local dDblTime:DWORD, dLineIndex:DWORD

  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pEditor                ;xbx -> Editor
  m2m dDblTime, [xsi].$Obj(EditorView).dDblClkTime, eax
  mov [xsi].$Obj(EditorView).dDblClkTime, 0             ;Only once, a 4th click is a normal one

  ;<SHIFT> => normal click
  invoke GetKeyState, VK_SHIFT
  .ifBitSet eax, BIT15
    xor eax, eax
    ret
  .endif

  ;Within the double click time?
  invoke GetMessageTime
  sub eax, dDblTime
  mov edi, eax
  invoke GetDoubleClickTime
  .if edi > eax
    xor eax, eax
    ret
  .endif

  ;Within the double click rectangle?
  mov xdx, pPoint
  mov eax, [xdx].POINT.x
  sub eax, [xsi].$Obj(EditorView).DblClkPt.x
  .if SDWORD ptr eax < 0
    neg eax
  .endif
  mov edi, eax
  invoke AdeMetric, SM_CXDOUBLECLK
  shr eax, 1
  .if edi > eax
    xor eax, eax
    ret
  .endif
  mov xdx, pPoint
  mov eax, [xdx].POINT.y
  sub eax, [xsi].$Obj(EditorView).DblClkPt.y
  .if SDWORD ptr eax < 0
    neg eax
  .endif
  mov edi, eax
  invoke AdeMetric, SM_CYDOUBLECLK
  shr eax, 1
  .if edi > eax
    xor eax, eax
    ret
  .endif

  ;Clicked line
  mov xdx, pIndex
  OCall xsi::EditorView.VertIndex2EditorLine, [xdx].POINT.y
  .if xax == NULL
    xor eax, eax
    ret
  .endif
  mov dLineIndex, edx

  ;Select the whole line like a click into the selection bar
  OCall xsi::EditorView.CursorsReset
  BitClr [xsi].$Obj(EditorView).dFlags, EVF_LBUTTON_DOWN_SELBAR or EVF_LBUTTON_DOWN_TEXTBOX
  mov [xsi].$Obj(EditorView).dLockedCharIndex, -1
  OCall xbx::Editor.SelectionResetAll
  mov eax, dLineIndex
  mov [xbx].$Obj(Editor).SelectionFst.dLineIndex, eax
  mov [xbx].$Obj(Editor).SelectionLst.dLineIndex, eax
  mov [xbx].$Obj(Editor).SelectionFst.dCharIndex, 0
  mov [xbx].$Obj(Editor).SelectionLst.dCharIndex, -1
  OCall xbx::Editor.SelectionSet
  ;Caret at the beginning of the line
  m2m [xsi].$Obj(EditorView).CaretLocation.dLineIndex, dLineIndex, eax
  mov [xsi].$Obj(EditorView).CaretLocation.dCharIndex, 0
  .if [xsi].$Obj(EditorView).pWrapTab == NULL           ;Word wrap: don't scroll to the first row
    OCall xsi::EditorView.ScrollCaretInViewLeft
  .endif
  invoke RedrawWindow, [xsi].$Obj(EditorView).hWnd, addr [xsi].$Obj(EditorView).TextRect, 0, \
                       RDW_UPDATENOW or RDW_INVALIDATE
  OCall xsi::EditorView.CaretSet
  OCall xsi::EditorView.CaretShow
  OCall xbx::Editor.ManageEditCmds
  mov eax, TRUE
  ret
EvTripleClick endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnLButtonDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local CursorPos:POINT, Index:POINT, dCurLineIndex:DWORD, OldLoc:LOCATION, dAltClick:DWORD
  local DragBeg:LOCATION, DragEnd:LOCATION
  local dFoldLine:DWORD, dHandle:DWORD
  local dColumn:DWORD, dLimit:DWORD                     ;Column => char index

  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnLButtonDown"
  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor

  invoke SetFocus, [xsi].hWnd
  OCall xbx::Editor.HilitedWordReset

  ;Touch on a selection handle: the other end becomes the anchor and the position is moved to the
  ;  text line (ADE_Touch.inc). Any other click removes the handles.
  invoke TouchHandleGrab, xsi, addr lParam
  mov dHandle, eax

  ;Any click without <ALT> (text, selection bar, fold box, bookmark, URI, triple click, text drag)
  ;ends the multiple cursors. Done here, before the early exits below, and redrawn at once.
  invoke GetKeyState, VK_MENU
  .ifBitClr eax, BIT15
    OCall xsi.CursorsReset
    .if eax != FALSE
      invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
    .endif
  .endif

  PntS2Pnt CursorPos, lParam
  OCall xsi.ClientPos2TextIndex, addr Index, addr CursorPos
  invoke IsPntInRect, addr CursorPos, addr [xsi].TextRect   ;Clicked into TextRect?
  .if eax != FALSE
    ;Left-Clicked in TextRect
    ;<CTRL>+Click on a URI (http:, https:, mailto:, file:) => open it with the associated application
    .ifBitSet wParam, MK_CONTROL
      .ifBitClr wParam, MK_SHIFT
        invoke GetKeyState, VK_MENU
        .ifBitClr eax, BIT15
          invoke EvUriOpen, xsi, addr CursorPos
          .if eax != FALSE
            jmp @@Exit
          .endif
        .endif
      .endif
    .endif

    ;<ALT>+Click (also in BLK mode, without <SHIFT>) adds or removes a text insertion cursor
    m2m OldLoc.dCharIndex, [xsi].CaretLocation.dCharIndex, eax
    m2m OldLoc.dLineIndex, [xsi].CaretLocation.dLineIndex, eax
    mov dAltClick, FALSE
    invoke GetKeyState, VK_MENU
    .ifBitSet eax, BIT15
      invoke GetKeyState, VK_SHIFT
      .ifBitClr eax, BIT15
        mov dAltClick, TRUE
      .endif
    .endif

    ;Triple click (3rd click shortly after a double click, without <ALT>/<SHIFT>) => select the line
    .if dAltClick == FALSE && [xsi].dDblClkTime != 0 && dHandle == 0
      invoke EvTripleClick, xsi, addr CursorPos, addr Index
      .if eax != FALSE
        jmp @@Exit
      .endif
    .endif

    ;Click into the selection (without <ALT>/<SHIFT>) => it may be dragged (EvTdXxx)
    .if dAltClick == FALSE && dHandle == 0
      invoke GetKeyState, VK_SHIFT
      .ifBitClr eax, BIT15
        lea xax, [xsi].TextDragClick
        invoke EvTdMouseLoc, xsi, addr CursorPos, xax
        invoke EvTdSelRange, xbx, addr DragBeg, addr DragEnd
        .if eax != FALSE
          invoke EvLocCmp, addr [xsi].TextDragClick, addr DragBeg
          .if SDWORD ptr eax >= 0
            invoke EvLocCmp, addr [xsi].TextDragClick, addr DragEnd
            .if SDWORD ptr eax < 0
              BitSet [xsi].dFlags, EVF_TEXT_DRAG_PENDING
              s2s [xsi].TextDragPt, CursorPos, xax, xdx
              invoke SetCapture, [xsi].hWnd
              jmp @@Exit
            .endif
          .endif
        .endif
      .endif
    .endif

    BitClr [xsi].dFlags, EVF_LBUTTON_DOWN_SELBAR        ;Clear flag
    BitSet [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX       ;Set flag
    OCall xbx::Editor.SelectionResetLines               ;Clear previous selection

    ;Compute Cursor Index.x and Index.y
    OCall xsi.VertIndex2EditorLine, Index.y
    mov dCurLineIndex, edx
    .if xax == NULL
      ;Limit the y position to the last visible EditorLine
      mov xax, xcx                                      ;xax -> Last visible EditorLine
      sub edx, [xsi].FirstVisChar.dLineIndex            ;edx = Last visible LineIndex
      .if [xsi].pWrapTab == NULL                        ;Word wrap: EvWrapColumn limits the row
        mov Index.y, edx
      .endif
    .endif

    mov xdi, xax

    ;At this point xdi -> current EditorLine and Index.x & Index.y are set.
    ;Index.x is a column of the view => column of the line => char index (TABs expanded).
    ;In INS/OVR mode, the position is limited to the text length.
    mov eax, [xsi].FirstVisChar.dCharIndex              ;First visible column
    add eax, Index.x
    .if [xsi].pWrapTab != NULL
      invoke EvWrapColumn, xsi, Index.y, Index.x
    .endif
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov dColumn, eax
    mov dLimit, FALSE
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      mov dLimit, TRUE
    .endif
    OCall xdi::EditorLine.Col2Index, dColumn, dLimit     ;(no registers: rcx/rdx are args)
    mov [xsi].CaretLocation.dCharIndex, eax

    mov eax, dCurLineIndex
    mov [xsi].CaretLocation.dLineIndex, eax

    .if dAltClick != FALSE
      ;<ALT>+Click: the previous caret becomes an additional cursor (or the clicked one is removed)
      BitClr [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX     ;No drag selection
      BitSet [xsi].dFlags, EVF_ALT_CLICK                ;Releasing <ALT> must not activate the menu
      OCall xbx::Editor.SelectionResetAll
      ;<ALT>+Drag keeps the cursors that existed before. If there were any, the previous caret
      ;belongs to them and is kept too; otherwise it is dropped when the drag leaves the line.
      m2m [xsi].dAltBaseCount, [xsi].dCursorCount, eax
      OCall xsi.CursorToggle, addr OldLoc
      .if [xsi].dAltBaseCount != 0
        m2m [xsi].dAltBaseCount, [xsi].dCursorCount, eax
      .endif
      mov [xsi].dLockedCharIndex, -1
      ;Prepare <ALT>+Drag: moving to other lines creates a cursor on each line
      BitSet [xsi].dFlags, EVF_ALT_DRAG
      BitClr [xsi].dFlags, EVF_ALT_DRAGGING
      m2m [xsi].dAltAnchorLine, dCurLineIndex, eax
      m2m [xsi].dAltLastLine, dCurLineIndex, eax
      m2m [xsi].dAltLastCol, dColumn, eax
      invoke SetCapture, [xsi].hWnd
      OCall xsi.SelectBeginAtCaretLocation
      invoke RedrawWindow, [xsi].hWnd, addr [xsi].TextRect, 0, RDW_UPDATENOW or RDW_INVALIDATE
      OCall xsi.CaretSet
      OCall xsi.CaretShow
      OCall xbx::Editor.ManageEditCmds
      jmp @@Exit
    .endif
    OCall xsi.CursorsReset                              ;A normal click ends the multiple cursors

    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      .if [xsi].pWrapTab == NULL
        OCall xsi.ScrollCaretInViewLeft                 ;E.g. the line is shorter than the scroll
      .endif
    .endif

    .if dHandle != 0
      invoke SetCapture, [xsi].hWnd
      mov eax, BIT07                                    ;Selection handle: like <SHIFT>
    .else
      invoke GetKeyState, VK_SHIFT
    .endif
    .ifBitClr eax, BIT07
      ;<SHIFT> NOT pressed
      invoke SetCapture, [xsi].hWnd
      mov [xsi].dLockedCharIndex, -1                    ;Reset persistant x caret position

      ;Store clicked point information
      s2s [xbx].$Obj(Editor).SelectionFst, [xsi].CaretLocation, xax, xdx
      OCall xbx::Editor.SelectionResetInfo

    .else
      ;<SHIFT> pressed
      ;Store caret information
      s2s [xbx].$Obj(Editor).SelectionLst, [xsi].CaretLocation, xax, xdx
      OCall xbx::Editor.SelectionSet
    .endif
    invoke RedrawWindow, [xsi].hWnd, addr [xsi].TextRect, 0, RDW_UPDATENOW or RDW_INVALIDATE
    OCall xsi.CaretSet
    OCall xsi.CaretShow
    OCall xbx::Editor.ManageEditCmds

  .else
    ;Clicked into SelBarRect
    OCall xbx::Editor.FoldingUpdate
    OCall xsi.SelBarHitTest, addr CursorPos
    .if eax == SBHT_FOLDBOX
      ;Click into the [+]/[-] box => toggle the block of the line
      ;<CTRL>+Click => the block and all blocks inside it get the new state
      mov dFoldLine, edx
      invoke GetKeyState, VK_CONTROL
      .ifBitSet eax, BIT15
        OCall xbx::Editor.FoldToggleTree, dFoldLine
      .else
        OCall xbx::Editor.FoldToggle, dFoldLine
      .endif
      .if eax != FALSE
        OCall xbx::Editor.SelectionResetAll
        OCall xsi.CaretSet
        mov xax, [xsi].pOwner
        invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
      .endif
      jmp @@Exit
    .elseif eax == SBHT_BOOKMARK
      ;Click into the bookmark column => menu to set or remove the bookmark of the line
      ;<CTRL>+Click => breakpoint of the debugger on or off
      mov dFoldLine, edx
      invoke GetKeyState, VK_CONTROL
      .ifBitSet eax, BIT15
        invoke DbgBpToggle, xbx, dFoldLine
      .else
        invoke BmLineMenu, xsi, dFoldLine, addr CursorPos
      .endif
      jmp @@Exit
    .endif

    BitSet [xsi].dFlags, EVF_LBUTTON_DOWN_SELBAR        ;Set flag
    BitClr [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX       ;Clear flag
    OCall xsi.CursorsReset                              ;A line selection ends the multiple cursors

    invoke SetCapture, [xsi].hWnd                       ;Clicked in the RectRect
    mov [xsi].dLockedCharIndex, -1                      ;Reset persistant x caret position

    OCall xbx::Editor.SelectionResetLines               ;Reset selection
    invoke GetKeyState, VK_SHIFT
    .ifBitClr eax, BIT07
      ;<SHIFT> NOT pressed
      ;Make a full line selection
      OCall xsi.VertIndex2EditorLine, Index.y
      mov [xbx].$Obj(Editor).SelectionFst.dLineIndex, edx
      mov [xbx].$Obj(Editor).SelectionLst.dLineIndex, edx
      mov [xbx].$Obj(Editor).SelectionFst.dCharIndex, 0
      mov [xbx].$Obj(Editor).SelectionLst.dCharIndex, -1
      OCall xbx::Editor.SelectionSet
    .else
      ;>SHIFT> pressed
      OCall xsi.VertIndex2EditorLine, Index.y
      .if [xbx].$Obj(Editor).SelectionFst.dLineIndex < edx
        ;After first selection
        mov [xbx].$Obj(Editor).SelectionLst.dLineIndex, edx
      .else
        ;Before first selection
        mov [xbx].$Obj(Editor).SelectionFst.dLineIndex, edx
        mov [xbx].$Obj(Editor).SelectionFst.dCharIndex, 0
      .endif
      mov [xbx].$Obj(Editor).SelectionLst.dCharIndex, -1
      OCall xbx::Editor.SelectionSet
    .endif

    invoke RedrawWindow, [xsi].hWnd, addr [xsi].TextRect, 0, RDW_UPDATENOW or RDW_INVALIDATE
  .endif

@@Exit:
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method EditorView.OnLButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnLButtonUp"
  SetObject xsi
  ACall xsi.OnLButtonUp, wParam, lParam
  mov xbx, [xsi].pEditor
  .ifBitSet [xsi].dFlags, EVF_TEXT_DRAGGING
    invoke EvTdEnd, xsi
    invoke EvTdDrop, xsi                                ;Move, or copy with <CTRL>
  .else
    test [xsi].dFlags, EVF_TEXT_DRAG_PENDING
    .if !ZERO?
      ;Not moved => a normal click into the selection: caret there, selection removed
      invoke EvTdEnd, xsi
      OCall xbx::Editor.SelectionResetAll
      m2m [xsi].CaretLocation.dCharIndex, [xsi].TextDragClick.dCharIndex, eax
      m2m [xsi].CaretLocation.dLineIndex, [xsi].TextDragClick.dLineIndex, eax
      mov [xsi].dLockedCharIndex, -1
      OCall xsi.SelectBeginAtCaretLocation
      OCall xsi.CaretSet
      OCall xsi.CaretShow
      OCall xbx::Editor.ManageEditCmds
      invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE
    .endif
  .endif
  invoke TouchHandlesUpdate, xsi                        ;Selection by touch => handles
  BitClr [xsi].dFlags, EVF_LBUTTON_DOWN_SELBAR
  BitClr [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX
  BitClr [xsi].dFlags, EVF_ALT_DRAG or EVF_ALT_DRAGGING
  AutoScrollStop
  invoke ReleaseCapture
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.
; Note:       WM_MOUSEMOVE and WM_LBUTTONUP are fired when the Editor is maximized with the mouse.

Method EditorView.OnMouseMove, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local CursorPos:POINT, Index:POINT, dNeedRedrawing:DWORD, dCurLineIndex:DWORD
  local dColumn:DWORD, dLimit:DWORD                     ;Column => char index

  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnMouseMove"
  SetObject xsi
  invoke TouchHandleMove, xsi, addr lParam              ;Selection handle: finger => text line
  ACall xsi.OnMouseMove, wParam, lParam
  mov xbx, [xsi].pEditor
  mov dNeedRedrawing, 0
  PntS2Pnt CursorPos, lParam

  ;Text drag (EvTdXxx)
  .ifAnyBitSet [xsi].dFlags, EVF_TEXT_DRAG_PENDING or EVF_TEXT_DRAGGING
    .ifBitClr wParam, MK_LBUTTON
      invoke EvTdEnd, xsi                               ;Button up was missed
      xor eax, eax
      ExitMethod
    .endif
    .ifBitSet [xsi].dFlags, EVF_TEXT_DRAG_PENDING
      ;Start after a move beyond the system drag distance
      mov eax, CursorPos.x
      sub eax, [xsi].TextDragPt.x
      cdq
      xor eax, edx
      sub eax, edx                                      ;|dx|
      mov dColumn, eax                                  ;Reused
      mov eax, CursorPos.y
      sub eax, [xsi].TextDragPt.y
      cdq
      xor eax, edx
      sub eax, edx                                      ;|dy|
      mov dLimit, eax                                   ;Reused
      invoke AdeMetric, SM_CXDRAG
      .if dColumn > eax
        mov dNeedRedrawing, TRUE
      .endif
      invoke AdeMetric, SM_CYDRAG
      .if dLimit > eax
        mov dNeedRedrawing, TRUE
      .endif
      .if dNeedRedrawing != FALSE
        mov dNeedRedrawing, 0
        BitClr [xsi].dFlags, EVF_TEXT_DRAG_PENDING
        BitSet [xsi].dFlags, EVF_TEXT_DRAGGING
        invoke SetTimer, [xsi].hWnd, EV_TIMER_TEXTDRAG, EV_TEXTDRAG_INTERVAL, NULL
      .endif
    .endif
    .ifBitSet [xsi].dFlags, EVF_TEXT_DRAGGING
      lea xax, [xsi].TextDragDrop
      invoke EvTdMouseLoc, xsi, addr CursorPos, xax
      invoke EvTdShowDropCaret, xsi
      invoke EvTdCursor, xsi
    .endif
    xor eax, eax
    ExitMethod
  .endif

  .ifBitSet [xsi].dFlags, EVF_ALT_DRAG
    ;<ALT>+Drag => column of text insertion cursors
    .ifBitSet wParam, MK_LBUTTON
      ;Outside the TextRect => auto scroll (timer driven, also when the mouse doesn't move)
      mov ecx, CursorPos.y
      mov edx, CursorPos.x
      .if SDWORD ptr ecx < [xsi].TextRect.top || SDWORD ptr ecx >= [xsi].TextRect.bottom || \
          SDWORD ptr edx < [xsi].TextRect.left || SDWORD ptr edx >= [xsi].TextRect.right
        .ifBitClr [xsi].dFlags, EVF_AUTOSCROLL
          BitSet [xsi].dFlags, EVF_AUTOSCROLL
          invoke SetTimer, [xsi].hWnd, EV_TIMER_AUTOSCROLL, EV_AUTOSCROLL_INTERVAL, NULL
        .endif
      .else
        AutoScrollStop
      .endif
      OCall xsi.CursorsColumn, addr CursorPos
    .else
      BitClr [xsi].dFlags, EVF_ALT_DRAG or EVF_ALT_DRAGGING   ;Button up was missed
      AutoScrollStop
    .endif
    xor eax, eax
    ExitMethod
  .endif

  .ifAnyBitSet [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX or EVF_LBUTTON_DOWN_SELBAR
    .ifBitSet wParam, MK_LBUTTON
      ;Outside the TextRect => auto scroll (timer driven, also when the mouse doesn't move).
      ;  Dragging in the selection bar only scrolls vertically.
      xor edx, edx
      mov ecx, CursorPos.y
      .if SDWORD ptr ecx < [xsi].TextRect.top || SDWORD ptr ecx >= [xsi].TextRect.bottom
        inc edx
      .endif
      .ifBitSet [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX
        mov ecx, CursorPos.x
        .if SDWORD ptr ecx < [xsi].TextRect.left || SDWORD ptr ecx >= [xsi].TextRect.right
          inc edx
        .endif
      .endif
      .if edx != 0
        .ifBitClr [xsi].dFlags, EVF_AUTOSCROLL
          BitSet [xsi].dFlags, EVF_AUTOSCROLL
          invoke SetTimer, [xsi].hWnd, EV_TIMER_AUTOSCROLL, EV_AUTOSCROLL_INTERVAL, NULL
        .endif
      .else
        AutoScrollStop
      .endif

      ;Limit the position to the shown text. The auto scroll brings in the rest.
      OCall xsi.ClientPos2TextIndex, addr Index, addr CursorPos  ;Indices can be negative!
      .if SDWORD ptr Index.y < 0
        mov Index.y, 0
      .endif
      mov eax, [xsi].dLineMaxFullVis
      .if eax != 0
        dec eax
        .if SDWORD ptr Index.y > SDWORD ptr eax
          mov Index.y, eax
        .endif
      .endif
      .if SDWORD ptr Index.x < 0
        mov Index.x, 0
      .endif
      mov eax, [xsi].dCharMaxFullVis
      .if SDWORD ptr Index.x > SDWORD ptr eax
        mov Index.x, eax
      .endif

      OCall xsi.VertIndex2EditorLine, Index.y
      mov dCurLineIndex, edx
      .if xax == NULL
        mov xax, xcx                                    ;Below the text => last EditorLine
      .endif
      mov xdi, xax                                      ;xdi -> EditorLine

      OCall xbx::Editor.SelectionResetLines             ;Reset previous selected lines
      .ifBitSet [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX
        ;Selecting in the TextRect
        ;View column => column of the line => char index (TABs expanded).
        ;In INS/OVR mode, the position is limited to the text length.
        mov eax, [xsi].FirstVisChar.dCharIndex          ;First visible column
        add eax, Index.x
        .if [xsi].pWrapTab != NULL
          invoke EvWrapColumn, xsi, Index.y, Index.x
        .endif
        .if SDWORD ptr eax < 0
          xor eax, eax
        .endif
        mov dColumn, eax
        mov dLimit, FALSE
        .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
          mov dLimit, TRUE
        .endif
        OCall xdi::EditorLine.Col2Index, dColumn, dLimit
        mov [xbx].$Obj(Editor).SelectionLst.dCharIndex, eax
      .else
        ;Selecting full lines in the selection bar
        mov [xbx].$Obj(Editor).SelectionLst.dCharIndex, -1
      .endif
      m2m [xbx].$Obj(Editor).SelectionLst.dLineIndex, dCurLineIndex, edx
      OCall xbx::Editor.SelectionSet
      add dNeedRedrawing, eax
    .endif
  .endif

  ;Update
  .if dNeedRedrawing != 0
    invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnScrollTimer
; Purpose:    Event procedure for WM_TIMER message.
;             Auto scroll while selecting with the mouse outside the TextRect. The scroll speed
;             grows with the distance of the mouse pointer to the TextRect.
; Arguments:  Arg1: First message parameter (timer ID).
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

;Compute the number of lines/chars to scroll: 1 + Distance/Unit. Returns eax. Uses ecx, edx.
GetAutoScrollCount macro Distance:req, Unit:req
  mov eax, Distance
  mov ecx, Unit
  xor edx, edx
  .if ecx != 0
    div ecx
  .endif
  inc eax
endm

Method EditorView.OnScrollTimer, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local CursorPos:POINT, dScrolled:DWORD, dDistance:DWORD

  ANNOTATION use:lParam

  SetObject xsi
  .if wParam == EV_TIMER_TEXTDRAG
    invoke EvTdTimer, xsi
    xor eax, eax
    ExitMethod
  .endif
  .if wParam != EV_TIMER_AUTOSCROLL
    xor eax, eax
    ExitMethod
  .endif

  ;Stop if the selection has ended (e.g. the mouse button was released outside the window)
  invoke GetKeyState, VK_LBUTTON
  test ax, 8000h
  .if ZERO?
    AutoScrollStop
    xor eax, eax
    ExitMethod
  .endif
  .ifAllBitsClr [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX or EVF_LBUTTON_DOWN_SELBAR or EVF_ALT_DRAG
    AutoScrollStop
    xor eax, eax
    ExitMethod
  .endif

  invoke GetCursorPos, addr CursorPos
  invoke ScreenToClient, [xsi].hWnd, addr CursorPos
  mov xbx, [xsi].pResources
  mov dScrolled, 0

  ;Vertical
  mov eax, CursorPos.y
  .if SDWORD ptr eax < [xsi].TextRect.top
    mov ecx, [xsi].TextRect.top
    sub ecx, eax
    mov dDistance, ecx
    GetAutoScrollCount dDistance, [xbx].$Obj(EditorResources).dLineHeight
    OCall xsi.ScrollVisPageUp, eax
    add dScrolled, eax
  .elseif SDWORD ptr eax >= [xsi].TextRect.bottom
    sub eax, [xsi].TextRect.bottom
    mov dDistance, eax
    GetAutoScrollCount dDistance, [xbx].$Obj(EditorResources).dLineHeight
    OCall xsi.ScrollVisPageDown, eax
    add dScrolled, eax
  .endif

  ;Horizontal, only when selecting in the TextRect or setting a column of cursors
  .ifAnyBitSet [xsi].dFlags, EVF_LBUTTON_DOWN_TEXTBOX or EVF_ALT_DRAG
    mov eax, CursorPos.x
    .if SDWORD ptr eax < [xsi].TextRect.left
      mov ecx, [xsi].TextRect.left
      sub ecx, eax
      mov dDistance, ecx
      GetAutoScrollCount dDistance, [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
      OCall xsi.ScrollPageLeft, eax
      add dScrolled, eax
    .elseif SDWORD ptr eax >= [xsi].TextRect.right
      sub eax, [xsi].TextRect.right
      mov dDistance, eax
      GetAutoScrollCount dDistance, [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
      OCall xsi.ScrollPageRight, eax
      add dScrolled, eax
    .endif
  .endif

  .if dScrolled != 0
    OCall xsi.CaretSet
    ;Extend the selection to the newly shown text
    mov eax, CursorPos.y
    shl eax, 16
    mov ax, WORD ptr CursorPos.x
    OCall xsi.OnMouseMove, MK_LBUTTON, xax
    ;Update everything (text, selection bar and scrollbars)
    mov xax, [xsi].pOwner
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if the message is processed.
; Note:       Precision scrolling (multiples of 120) can be implemented here

Method EditorView.OnMouseWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dNeedRedrawing:DWORD, sdDelta:SDWORD, dWheelLines:DWORD, dZoomCmd:DWORD, hRoot:HWND

  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnMouseWheel"
  SetObject xsi

  ;<CTRL> + wheel (without <SHIFT>) => zoom in/out, the same as the Window menu commands. Like
  ;  other IDEs; touchpads also send their pinch gesture as <CTRL> + wheel.
  ;  <CTRL> + <SHIFT> + wheel stays the horizontal page scroll (below).
  mov xax, wParam
  .if (eax & MK_CONTROL) && !(eax & MK_SHIFT)
    shr eax, 16
    movsx ecx, ax
    .if SDWORD ptr ecx > 0
      mov dZoomCmd, IDM_WINDOW_ZOOMIN
    .elseif SDWORD ptr ecx < 0
      mov dZoomCmd, IDM_WINDOW_ZOOMOUT
    .else
      xor eax, eax
      ExitMethod
    .endif
    mov hRoot, $invoke(GetAncestor, [xsi].hWnd, GA_ROOT) ;Application window
    invoke SendMessage, hRoot, WM_COMMAND, dZoomCmd, 0
    xor eax, eax
    ExitMethod
  .endif
  mov dNeedRedrawing, 0
  mov xax, wParam
  shr eax, 16
  movsx ecx, ax
  mov xax, [xsi].pResources
  .ifBitSet [xax].$Obj(EditorResources).dFlags, ERF_REVERSE_MOUSE_WHEEL_VERT
    neg ecx
  .endif

  .ifBitSet wParam, MK_SHIFT
    ;Horizontal scroll
    mov edx, [xsi].FirstVisChar.dCharIndex
    .ifBitSet wParam, MK_CONTROL
      ;Page scroll
      mov xax, [xsi].pOwner
      .if SDWORD ptr ecx > 0
        sub edx, [xax].$Obj(EditorDisplay).ScrollPage.x
      .else
        add edx, [xax].$Obj(EditorDisplay).ScrollPage.x
      .endif
    .else
      ;Regular scroll = 120 px
      .if SDWORD ptr ecx > 0
        dec edx
      .else
        inc edx
      .endif
    .endif

    mov xcx, [xsi].pOwner
    mov xax, [xcx].$Obj(EditorDisplay).pOwner
    mov ecx, [xax].$Obj(Editor).dMaxLineCharCount
    dec ecx
    .if SDWORD ptr edx > ecx
      mov edx, ecx
    .endif
    .if SDWORD ptr edx < 0
      xor edx, edx
    .endif

    ;Use the scroll methods: they move the screen content and update the scrollbar
    mov eax, [xsi].FirstVisChar.dCharIndex
    .if SDWORD ptr edx > SDWORD ptr eax
      sub edx, eax
      OCall xsi.ScrollPageRight, edx
      add dNeedRedrawing, eax
    .elseif SDWORD ptr edx < SDWORD ptr eax
      sub eax, edx
      OCall xsi.ScrollPageLeft, eax
      add dNeedRedrawing, eax
    .endif

  .else
    ;Vertical scroll
    mov sdDelta, ecx
    invoke GetKeyState, VK_MENU
    mov ecx, sdDelta
    .ifBitSet eax, BIT15
      ;<ALT> + wheel => page scroll
      BitSet [xsi].dFlags, EVF_ALT_CLICK                ;Releasing <ALT> must not activate the menu
      mov xax, [xsi].pOwner
      .if SDWORD ptr ecx > 0
        OCall xsi.ScrollVisPageUp, [xax].$Obj(EditorDisplay).ScrollPage.y    ;Goto previous page with saturation
        add dNeedRedrawing, eax
      .else
        OCall xsi.ScrollVisPageDown, [xax].$Obj(EditorDisplay).ScrollPage.y  ;Goto next page with saturation
        add dNeedRedrawing, eax
      .endif
    .else
      ;Regular scroll: lines per notch from the system setting (default 3). Partial deltas of
      ;  high resolution wheels and touchpads are accumulated (unit: delta * lines).
      mov sdDelta, ecx
      mov dWheelLines, 3
      invoke SystemParametersInfo, SPI_GETWHEELSCROLLLINES, 0, addr dWheelLines, 0
      mov eax, dWheelLines
      .if eax == WHEEL_PAGESCROLL || eax == 0
        ;"One screen at a time" (0 is treated the same way to keep the wheel working)
        mov xax, [xsi].pOwner
        mov eax, [xax].$Obj(EditorDisplay).ScrollPage.y
        mov dWheelLines, eax
      .endif

      ;Direction change => discard the remainder of the other direction
      mov eax, sdDelta
      xor eax, [xsi].sdWheelAccum
      .if SIGN?
        mov [xsi].sdWheelAccum, 0
      .endif
      mov eax, sdDelta
      imul eax, dWheelLines
      add eax, [xsi].sdWheelAccum
      cdq
      mov ecx, WHEEL_DELTA
      idiv ecx                                          ;eax = Lines (signed), edx = remainder
      mov [xsi].sdWheelAccum, edx
      .if SDWORD ptr eax > 0
        OCall xsi.ScrollVisPageUp, eax                  ;Up with saturation
        add dNeedRedrawing, eax
      .elseif SDWORD ptr eax < 0
        neg eax
        OCall xsi.ScrollVisPageDown, eax                ;Down with saturation
        add dNeedRedrawing, eax
      .endif
    .endif
  .endif

  .if dNeedRedrawing != 0
    ;The content was moved by ScrollContent => paint only the exposed parts now
    mov xax, [xsi].pOwner
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_UPDATENOW or RDW_ALLCHILDREN
  .endif

  ;Set the caret only if this is the active MDI child
  mov xbx, [xsi].pEditor
  mov xcx, [xbx].$Obj(Editor).pOwner
  invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  .if xax == [xbx].$Obj(Editor).hWnd
    OCall xsi.CaretSet
  .endif

  mov eax, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnMouseHWheel
; Purpose:    Event procedure for WM_MOUSEHWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method EditorView.OnMouseHWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dNeedRedrawing:DWORD, CtrlKeyState:DWORD

  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnMouseHWheel"
  SetObject xsi
  mov dNeedRedrawing, 0
  ;Contrary to the documentation, the LOWWORD bits are always zero.
  ;To get the state of the CTRL key, we need to use the GetKeyState API.
  invoke GetKeyState, VK_CONTROL
  mov CtrlKeyState, eax

  mov xax, wParam
  shr eax, 16                                         ;Get high word
  movsx ecx, ax
  mov xax, [xsi].pResources
  .ifBitSet [xax].$Obj(EditorResources).dFlags, ERF_REVERSE_MOUSE_WHEEL_HORZ
    neg ecx                                           ;This is to recreate the standard behaviour
  .endif

  mov edx, [xsi].FirstVisChar.dCharIndex
  .ifBitSet CtrlKeyState, BIT15                       ;CTRL Key is pressed
    ;Page scroll
    mov xax, [xsi].pOwner
    .if SDWORD ptr ecx < 0
      OCall xsi.ScrollPageLeft, [xax].$Obj(EditorDisplay).ScrollPage.x
      add dNeedRedrawing, eax
    .else
      OCall xsi.ScrollPageRight, [xax].$Obj(EditorDisplay).ScrollPage.x
      add dNeedRedrawing, eax
    .endif
  .else
    ;Regular scroll = 120 px
    .if SDWORD ptr ecx < 0
      OCall xsi.ScrollLineLeft
      add dNeedRedrawing, eax
    .else
      OCall xsi.ScrollLineRight
      add dNeedRedrawing, eax
    .endif
  .endif

  .if dNeedRedrawing != 0
    ;The content was moved by ScrollContent => paint only the exposed parts now
    mov xax, [xsi].pOwner
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_UPDATENOW or RDW_ALLCHILDREN
  .endif

  ;Set the caret only if this is the active MDI child
  mov xbx, [xsi].pEditor
  mov xcx, [xbx].$Obj(Editor).pOwner
  invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  .if xax == [xbx].$Obj(Editor).hWnd
    OCall xsi.CaretSet
  .endif

  mov eax, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, hDC:HDC, hClipRgn:HRGN, dWidth:DWORD, dHeight:DWORD

  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnPaint"
  SetObject xsi
  mov hDC, $invoke(BeginPaint, [xsi].hWnd, addr PS)     ;Hides the caret automatically

  OCall [xsi].pEditor::Editor.FoldingUpdate            ;Rebuild the folds if the text has changed
  ;Keep the scrollbars in sync with the content (only changed values are set)
  OCall [xsi].pOwner::EditorDisplay.SetupScrollBarVert
  OCall [xsi].pOwner::EditorDisplay.SetupScrollBarHorz

  ;Only the invalid part (e.g. the lines exposed by scrolling) is drawn. The back buffer has the
  ;  same coordinates as the client area. Its content outside of rcPaint is not used.
  mov eax, PS.rcPaint.right
  sub eax, PS.rcPaint.left
  mov dWidth, eax
  mov ecx, PS.rcPaint.bottom
  sub ecx, PS.rcPaint.top
  mov dHeight, ecx
  .if SDWORD ptr eax > 0 && SDWORD ptr ecx > 0
    ;Clip all drawing to rcPaint (selection bar, background fills)
    mov hClipRgn, $invoke(CreateRectRgnIndirect, addr PS.rcPaint)
    invoke SelectClipRgn, [xsi].hViewDC, hClipRgn     ;The DC uses a copy of the region
    invoke DeleteObject, hClipRgn

    OCall xsi.DrawEditorLines, addr PS.rcPaint
    ;The selection bar must be drawn AFTER the EditorLines to avoid clipping of the TextRect
    OCall xsi.DrawSelectionBar

    invoke SelectClipRgn, [xsi].hViewDC, NULL         ;Remove the clipping

    ;Copy the updated part of the bitmap to the screen
    invoke BitBlt, hDC, PS.rcPaint.left, PS.rcPaint.top, dWidth, dHeight, \
                        [xsi].hViewDC, PS.rcPaint.left, PS.rcPaint.top, SRCCOPY
    invoke TouchHandlesDraw, xsi, hDC                   ;Selection handles (ADE_Touch.inc)
  .endif
  m2m [xsi].dPaintedSelBarWidth, [xsi].dSelBarWidth, eax  ;Layout on the screen (see ScrollContent)

  invoke EndPaint, [xsi].hWnd, addr PS                  ;Restores the caret if it was previously
  OCall xsi.StatusInfoUpdate, FALSE                     ;Selection changes always repaint the View
  xor eax, eax                                          ;   hidden by BeginPaint
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnRButtonDown
; Purpose:    Event procedure for WM_RBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnRButtonDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local CursorPos:POINT, Index:POINT, dCurVisIndex:DWORD, dLastVisLineIndex:DWORD

  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnRButtonDown"
  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  PntS2Pnt CursorPos, lParam
  invoke IsPntInRect, addr CursorPos, addr [xsi].SelBarRect  ;Clicked into SelBarRect?
  .if eax != FALSE
    ;Toggle relative line numbering
    .if [xsi].sdLineNumberOffset == 0
      OCall xsi.ClientPos2TextIndex, addr Index, addr CursorPos
      m2m dCurVisIndex, [xsi].FirstVisChar.dLineIndex, ecx
      MoveToNextVisEditorPage xbx, dCurVisIndex, Index.y,, dLastVisLineIndex
      .if [xsi].pWrapTab != NULL
        OCall xsi.VertIndex2EditorLine, Index.y
        mov dCurVisIndex, edx
      .endif
      mov edx, dCurVisIndex
      inc edx
      mov [xsi].sdLineNumberOffset, edx
    .else
      mov [xsi].sdLineNumberOffset, 0
    .endif
    .if [xsi].pWrapTab != NULL
      OCall xsi.SetGuiLayout                            ;Word wrap: the longest number sets the row width
    .endif
    OCall [xsi].pOwner::EditorDisplay.SetGuiLayout      ;LineNumbers length may have changed
    mov xax, [xsi].pOwner
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_UPDATENOW or RDW_INVALIDATE
  .else
  if DEBUGGING
    ;Debug helper (debug builds only)
    invoke GetKeyState, VK_CONTROL
    .ifBitClr eax, BIT07
      ;<CONTROL> NOT pressed
      OCall xsi.ClientPos2TextIndex, addr Index, addr CursorPos
      m2m dCurVisIndex, [xsi].FirstVisChar.dLineIndex, ecx
      MoveToNextVisEditorPage xbx, dCurVisIndex, Index.y,, dLastVisLineIndex
    .else
      ;<CONTROL> pressed => hide the line
      OCall xsi.ClientPos2TextIndex, addr Index, addr CursorPos
      m2m dCurVisIndex, [xsi].FirstVisChar.dLineIndex, ecx
      MoveToNextVisEditorPage xbx, dCurVisIndex, Index.y,, dLastVisLineIndex
      .if [xsi].pWrapTab != NULL
        OCall xsi.VertIndex2EditorLine, Index.y
      .endif
      .if xax != NULL
        .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
          BitSet [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
          dec [xbx].$Obj(Editor).dVisLineCount          ;Keep the visible line count consistent
          mov [xbx].$Obj(Editor).dVisCountsDirty, TRUE
        .endif
        mov xax, [xsi].pOwner
        invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_UPDATENOW or RDW_INVALIDATE
      .endif
    .endif
  endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE => further processing is halted.

Method EditorView.OnSetCursor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local CursorPosition:POINT

  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnSetCursor"
  SetObject xsi
  .ifBitSet [xsi].dFlags, EVF_TEXT_DRAGGING
    invoke EvTdCursor, xsi                              ;Arrow, with "+" when copying
    mov eax, TRUE
    ExitMethod
  .endif
  and lParam, 0FFFF0000h
  .if lParam != 0
    SetObject xsi
    mov xbx, [xsi].pResources
    invoke GetCursorPos, addr CursorPosition
    invoke ScreenToClient, [xsi].hWnd, addr CursorPosition
    invoke IsPntInRect, addr CursorPosition, addr [xsi].TextRect
    .if eax != FALSE
      ;<CTRL> pressed over a URI => hand cursor (<CTRL>+Click opens it)
      invoke GetKeyState, VK_CONTROL
      .ifBitSet eax, BIT15
        invoke EvUriAtPoint, xsi, addr CursorPosition, NULL, 0
        .if eax != FALSE
          invoke LoadCursor, NULL, IDC_HAND
          invoke SetCursor, xax
          mov eax, TRUE
          ExitMethod
        .endif
      .endif
      invoke SetCursor, [xbx].$Obj(EditorResources).hCursorIBeam
    .else
      invoke IsPntInRect, addr CursorPosition, addr [xsi].SelBarRect
      .if eax != FALSE
        ;Fold box and bookmark column are clickable => normal arrow, otherwise line selection
        OCall [xsi].pEditor::Editor.FoldingUpdate
        OCall xsi.SelBarHitTest, addr CursorPosition
        .if eax != SBHT_NONE
          invoke SetCursor, [xbx].$Obj(EditorResources).hCursorArrow
        .else
          invoke SetCursor, [xbx].$Obj(EditorResources).hCursorSelect
        .endif
      .else
        invoke SetCursor, [xbx].$Obj(EditorResources).hCursorArrow
      .endif
    .endif
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnSetFocus, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnSetFocus"
  SetObject xsi
  mov xbx, [xsi].pEditor
  mov [xbx].$Obj(Editor).pFocusedView, xsi
  OCall xsi.CaretNew
  OCall xsi.CaretSet
  .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
      [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
    OCall xsi.CaretHide
  .else
    OCall xsi.CaretShow
  .endif
  .if [xsi].dCursorCount != 0
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE      ;Show the additional cursors again
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter. wParam = SIZE_xxx
;             Arg2: Second message parameter. lParam = POINTS containing client area size.
; Return:     eax = Zero if handled.

Method EditorView.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnSize"
  SetObject xsi
  .if wParam != SIZE_MINIMIZED && lParam != 0           ;x = 0 & y = 0
    OCall xsi.SetGuiLayout
    OCall xsi.CaretSet
    xor eax, eax
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  CountVisLines
; Purpose:    Count the visible (not hidden) lines before a line index.
; Arguments:  Arg1: -> Editor.
;             Arg2: Line index.
; Return:     eax = Number of visible lines with an index < Arg2.

CountVisLines proc uses xbx pEditor:POINTER, dLineIndex:DWORD
  mov xbx, pEditor
  invoke EditorVisCountsUpdate, xbx                     ;Rebuild only after a change
  mov edx, dLineIndex
  .if edx < [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
    mov eax, [xax].$Obj(EditorLine).dVisIndex
  .else
    mov eax, [xbx].$Obj(Editor).dVisLineCount
  .endif
  ret
CountVisLines endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollCaretInViewBottom
; Purpose:    Adjust FirstVisChar.dCharIndex so that the caret becomes visible.
; Arguments:  None.
; Return:     eax = Number of scrolled visible lines.

Method EditorView.ScrollCaretInViewBottom, uses xsi
;  DbgText "EditorView.ScrollCaretInViewBottom
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapCaretShow, xsi, EVWS_BOTTOM
    ExitMethod
  .endif
  ;Compare visible line counts (hidden lines are not shown)
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex
  invoke CountVisLines, [xsi].pEditor, [xsi].CaretLocation.dLineIndex
  mov edx, eax                                          ;edx = Visible lines above the caret
  mov ecx, [xsi].dFirstVisLineCount
  add ecx, [xsi].dLineMaxFullVis
  dec ecx                                               ;Last fully visible line (visible count)
  xor eax, eax                                          ;Return FALSE
  .if SDWORD ptr edx > SDWORD ptr ecx
    sub edx, ecx
    OCall xsi.ScrollVisPageDown, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollCaretInViewLeft
; Purpose:    Adjust FirstVisChar.dCharIndex so that the caret becomes visible.
; Arguments:  None.
; Return:     eax = 1 if the View must be updated, otherwise 0.

Method EditorView.ScrollCaretInViewLeft, uses xsi
;  DbgText "EditorView.ScrollCaretInViewLeft
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapCaretShow, xsi, EVWS_TOP or EVWS_BOTTOM  ;The caret may be on another row now
    ExitMethod
  .endif
  OCall xsi.CaretColumn
  mov ecx, eax
  mov edx, [xsi].FirstVisChar.dCharIndex                ;First visible column
  xor eax, eax                                          ;Return FALSE
  .if ecx < edx
    sub edx, ecx
    OCall xsi.ScrollPageLeft, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollCaretInViewRight
; Purpose:    Adjust FirstVisChar.dCharIndex so that the caret becomes visible.
; Arguments:  None.
; Return:     eax = 1 if the View must be updated, otherwise 0.

Method EditorView.ScrollCaretInViewRight, uses xsi
;  DbgText "EditorView.ScrollCaretInViewRight"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapCaretShow, xsi, EVWS_TOP or EVWS_BOTTOM  ;The caret may be on another row now
    ExitMethod
  .endif
  OCall xsi.CaretColumn
  mov edx, eax
  sub edx, [xsi].FirstVisChar.dCharIndex                ;First visible column
  mov ecx, [xsi].dCharMaxFullVis
  xor eax, eax                                          ;Return FALSE
  .if SDWORD ptr edx >= SDWORD ptr ecx
    sub edx, ecx
    OCall xsi.ScrollPageRight, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollCaretInViewTop
; Purpose:    Adjust FirstVisChar.dCharIndex so that the caret becomes visible.
; Arguments:  None.
; Return:     eax = Number of scrolled visible lines.

Method EditorView.ScrollCaretInViewTop, uses xsi
;  DbgText "EditorView.ScrollCaretInViewTop
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapCaretShow, xsi, EVWS_TOP
    ExitMethod
  .endif
  ;Compare visible line counts (hidden lines are not shown)
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex
  invoke CountVisLines, [xsi].pEditor, [xsi].CaretLocation.dLineIndex
  mov edx, [xsi].dFirstVisLineCount
  mov ecx, eax                                          ;ecx = Visible lines above the caret
  xor eax, eax                                          ;Return FALSE
  .if ecx < edx
    sub edx, ecx
    OCall xsi.ScrollVisPageUp, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollContent
; Purpose:    Move the content shown on the screen after FirstVisChar has been changed by a scroll
;             operation. The unchanged part is moved by the system (BitBlt) and only the exposed
;             area is invalidated, so OnPaint draws only the new lines or columns.
; Arguments:  Arg1: Scrolled columns (> 0: to the right, the text moves left).
;             Arg2: Scrolled visible lines (> 0: down, the text moves up).
; Return:     Nothing.
; Note:       Everything is invalidated if the screen content can not be reused: a pending update
;             region (it would not be moved), a changed selection bar width or a scroll of a
;             complete page or more.

Method EditorView.ScrollContent, uses xbx xsi, sdCols:SDWORD, sdLines:SDWORD
  local sdDelta:SDWORD, UpdRect:RECT

  SetObject xsi
  mov xbx, [xsi].pResources

  invoke GetUpdateRect, [xsi].hWnd, addr UpdRect, FALSE
  .if eax != FALSE
    jmp @@InvalidateAll                                 ;Pending update region
  .endif
  mov eax, [xsi].dSelBarWidth
  .if eax != [xsi].dPaintedSelBarWidth
    ;The layout changed (line number digits) => the StatusPanel width changes too
    OCall [xsi].pOwner::EditorDisplay.SetGuiLayout
    mov xax, [xsi].pOwner
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
    ExitMethod
  .endif

  invoke HideCaret, [xsi].hWnd                          ;Don't move the caret pixels

  ;Vertical: the selection bar and the text move together
  mov eax, sdLines
  .if eax != 0
    .if SDWORD ptr eax < 0
      neg eax
    .endif
    .if eax >= [xsi].dLineMaxPartVis
      invoke ShowCaret, [xsi].hWnd
      jmp @@InvalidateAll
    .endif
    mov eax, sdLines
    imul eax, [xbx].$Obj(EditorResources).dLineHeight
    neg eax
    mov sdDelta, eax
    invoke ScrollWindowEx, [xsi].hWnd, 0, sdDelta, NULL, NULL, NULL, NULL, SW_INVALIDATE
  .endif

  ;Horizontal: only the text moves, the selection bar stays
  mov eax, sdCols
  .if eax != 0
    .if SDWORD ptr eax < 0
      neg eax
    .endif
    .if eax >= [xsi].dCharMaxPartVis
      invoke InvalidateRect, [xsi].hWnd, addr [xsi].TextRect, FALSE
    .else
      mov eax, sdCols
      imul eax, [xbx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
      neg eax
      mov sdDelta, eax
      invoke ScrollWindowEx, [xsi].hWnd, sdDelta, 0, addr [xsi].TextRect, addr [xsi].TextRect, \
                             NULL, NULL, SW_INVALIDATE
    .endif
  .endif

  invoke ShowCaret, [xsi].hWnd
  ExitMethod

@@InvalidateAll:
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollVisLineDown
; Purpose:    Scroll one line down with saturation.
; Arguments:  None.
; Return:     eax = Number of scrolled lines.

Method EditorView.ScrollVisLineDown, uses xbx xdi xsi
;  DbgText "EditorView.ScrollVisLineDown"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapScroll, xsi, 1
    ExitMethod
  .endif
  mov xbx, [xsi].pEditor

  ;Stop when the last line is at the bottom of the View
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex  ;Exact counts
  mov eax, [xbx].$Obj(Editor).dVisLineCount
  sub eax, [xsi].dLineMaxFullVis
  .if SDWORD ptr eax <= SDWORD ptr [xsi].dFirstVisLineCount
    xor eax, eax
    ExitMethod
  .endif
  mov edi, [xsi].FirstVisChar.dLineIndex

  .While TRUE
    inc edi
    .if edi >= [xbx].$Obj(Editor).Lines.dCount
      mov edi, [xsi].FirstVisChar.dLineIndex            ;No visible line below => no scrolling
      .break
    .endif
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
    .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
      .break
    .endif
  .endw

  .if edi != [xsi].FirstVisChar.dLineIndex
    mov ebx, edi
    sub ebx, [xsi].FirstVisChar.dLineIndex
    mov [xsi].FirstVisChar.dLineIndex, edi
    OCall xsi.GetCodeData, edi                          ;Exact dFirstVisLineCount (no drift)
    OCall xsi.SetGuiLayout
    OCall xsi.ScrollContent, 0, 1                       ;One visible line down
    mov xax, [xsi].pOwner
    .if [xax].$Obj(EditorDisplay).dThumbTracking == FALSE  ;Don't move a dragged thumb
      invoke SetScrollPos, [xax].$Obj(EditorDisplay).ScrollBarVert.hWnd, SB_CTL, [xsi].dFirstVisLineCount, TRUE
    .endif
    mov eax, ebx
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollLineLeft
; Purpose:    Scroll one line left with saturation.
; Arguments:  None.
; Return:     eax = 1 if the View must be updated, otherwise 0.

Method EditorView.ScrollLineLeft, uses xsi
;  DbgText "EditorView.ScrollLineLeft"
  SetObject xsi
  xor eax, eax                                          ;Set return value to FALSE
  .if [xsi].FirstVisChar.dCharIndex != 0                ;Always 0 with word wrap
    dec [xsi].FirstVisChar.dCharIndex
    OCall xsi.ScrollContent, -1, 0
    mov xax, [xsi].pOwner
    .if [xax].$Obj(EditorDisplay).dThumbTracking == FALSE  ;Don't move a dragged thumb
      invoke SetScrollPos, [xax].$Obj(EditorDisplay).ScrollBarHorz.hWnd, SB_CTL, [xsi].FirstVisChar.dCharIndex, TRUE
    .endif
    mov eax, 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollLineRight
; Purpose:    Scroll one line right with saturation.
; Arguments:  None.
; Return:     eax = 1 if the View must be updated, otherwise 0.

Method EditorView.ScrollLineRight, uses xsi
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    xor eax, eax                                        ;Word wrap: no horizontal scrolling
    ExitMethod
  .endif
  mov xdx, [xsi].pEditor

  xor eax, eax                                          ;Set return value to FALSE
  mov edx, [xdx].$Obj(Editor).dMaxLineCharCount
  sub edx, 1                                            ;Let last char visible
  .if SDWORD ptr edx > [xsi].FirstVisChar.dCharIndex
    inc [xsi].FirstVisChar.dCharIndex
    OCall xsi.ScrollContent, 1, 0
    mov xcx, [xsi].pOwner
    .if [xcx].$Obj(EditorDisplay).dThumbTracking == FALSE  ;Don't move a dragged thumb
      invoke SetScrollPos, [xcx].$Obj(EditorDisplay).ScrollBarHorz.hWnd, SB_CTL, [xsi].FirstVisChar.dCharIndex, TRUE
    .endif
    mov eax, 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollVisLineUp
; Purpose:    Scroll one line up with saturation.
; Arguments:  None.
; Return:     eax = Number of scrolled lines.

Method EditorView.ScrollVisLineUp, uses xbx xdi xsi
;  DbgText "EditorView.ScrollVisLineUp"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapScroll, xsi, -1
    ExitMethod
  .endif
  mov xbx, [xsi].pEditor
  mov edi, [xsi].FirstVisChar.dLineIndex

  .While TRUE
    dec edi
    .if SIGN?
      inc edi
      .break
    .endif
    .break .if edi >= [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
    .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
      .break
    .endif
  .endw

  .if edi != [xsi].FirstVisChar.dLineIndex
    mov ebx, [xsi].FirstVisChar.dLineIndex
    sub ebx, edi
    mov [xsi].FirstVisChar.dLineIndex, edi
    OCall xsi.GetCodeData, edi                          ;Exact dFirstVisLineCount (no drift)
    OCall xsi.SetGuiLayout
    OCall xsi.ScrollContent, 0, -1                      ;One visible line up
    mov xax, [xsi].pOwner
    .if [xax].$Obj(EditorDisplay).dThumbTracking == FALSE  ;Don't move a dragged thumb
      invoke SetScrollPos, [xax].$Obj(EditorDisplay).ScrollBarVert.hWnd, SB_CTL, [xsi].dFirstVisLineCount, TRUE
    .endif
    mov eax, ebx
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollPageLeft
; Purpose:    Scroll one page left with saturation.
; Arguments:  Arg1: Number of lines in a page. If -1 is passed, it scrolls to the leftmost position.
; Return:     eax = 1 if the View must be updated, otherwise 0.
;             ecx = Index delta.

Method EditorView.ScrollPageLeft, uses xbx xsi, dPageSize:DWORD
;  DbgText "EditorView.ScrollPageLeft"
  xor eax, eax
  xor ecx, ecx
  ?mov edx, dPageSize
  .if edx != 0
    SetObject xsi
    mov eax, [xsi].FirstVisChar.dCharIndex
    .if eax != 0
      .if edx != -1
        sub eax, edx
        .if SDWORD ptr eax < 0
          xor eax, eax
        .endif
      .else
        xor eax, eax
      .endif
      mov ebx, [xsi].FirstVisChar.dCharIndex
      sub ebx, eax
      mov [xsi].FirstVisChar.dCharIndex, eax
      mov eax, ebx
      neg eax
      OCall xsi.ScrollContent, eax, 0                   ;To the left => negative
      mov xax, [xsi].pOwner
      .if [xax].$Obj(EditorDisplay).dThumbTracking == FALSE  ;Don't move a dragged thumb
        invoke SetScrollPos, [xax].$Obj(EditorDisplay).ScrollBarHorz.hWnd, SB_CTL, [xsi].FirstVisChar.dCharIndex, TRUE
      .endif
      mov ecx, ebx
      mov eax, 1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollPageRight
; Purpose:    Scroll one page right with saturation.
; Arguments:  Arg1: Number of lines in a page.
; Return:     eax = 1 if the View must be updated, otherwise 0.
;             ecx = Index delta (signed).

Method EditorView.ScrollPageRight, uses xbx xsi, dPageSize:DWORD
;  DbgText "EditorView.ScrollPageRight"
  xor eax, eax
  xor ecx, ecx
  ?mov edx, dPageSize
  .if edx != 0
    SetObject xsi
    .if [xsi].pWrapTab != NULL
      ExitMethod                                        ;Word wrap: no horizontal scrolling
    .endif
    mov xbx, [xsi].pEditor
    ;Max. position: the last char of the longest line at the left border (as the scrollbar)
    mov ecx, [xbx].$Obj(Editor).dMaxLineCharCount
    .if ecx != 0
      dec ecx
    .endif
    .if edx != -1
      mov eax, [xsi].FirstVisChar.dCharIndex
      add eax, edx
      .if CARRY? || eax > ecx
        mov eax, ecx
      .endif
    .else
      mov eax, ecx
    .endif
    .if eax < [xsi].FirstVisChar.dCharIndex
      mov eax, [xsi].FirstVisChar.dCharIndex            ;Never scroll left here
    .endif
    mov ebx, [xsi].FirstVisChar.dCharIndex
    sub ebx, eax                                        ;Index delta (<= 0)
    .if ebx != 0
      mov [xsi].FirstVisChar.dCharIndex, eax
      mov eax, ebx
      neg eax
      OCall xsi.ScrollContent, eax, 0                   ;To the right => positive
      mov xax, [xsi].pOwner
      .if [xax].$Obj(EditorDisplay).dThumbTracking == FALSE  ;Don't move a dragged thumb
        invoke SetScrollPos, [xax].$Obj(EditorDisplay).ScrollBarHorz.hWnd, SB_CTL, [xsi].FirstVisChar.dCharIndex, TRUE
      .endif
      mov ecx, ebx
      mov eax, 1
    .else
      xor eax, eax
      xor ecx, ecx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  StepVisLines
; Purpose:    Move a line index by a number of visible (not hidden) lines.
; Arguments:  Arg1: -> Editor.
;             Arg2: Start line index.
;             Arg3: Number of visible lines to move (saturated at the first/last visible line).
;             Arg4: TRUE to move down, FALSE to move up.
; Return:     eax = New line index.

StepVisLines proc uses xbx xdi pEditor:POINTER, dLineIndex:DWORD, dSteps:DWORD, dDown:DWORD
  local dIndex:DWORD

  mov xbx, pEditor
  mov edi, dLineIndex                                   ;edi = Last reached visible line
  .while dSteps != 0
    mov dIndex, edi
    .while TRUE
      .if dDown != FALSE
        inc dIndex
        mov eax, dIndex
        .if eax >= [xbx].$Obj(Editor).Lines.dCount
          jmp @@Done                                    ;No visible line below
        .endif
      .else
        .if dIndex == 0
          jmp @@Done                                    ;No visible line above
        .endif
        dec dIndex
      .endif
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
      .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
        .break
      .endif
    .endw
    mov edi, dIndex
    dec dSteps
  .endw
@@Done:
  mov eax, edi
  ret
StepVisLines endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollVisPageDown
; Purpose:    Scroll one page down with saturation.
; Arguments:  Arg1: Number of lines in a page.
; Return:     eax = Number of scrolled visible lines.

Method EditorView.ScrollVisPageDown, uses xbx xsi, dPageSize:DWORD
  local dScrolled:DWORD, dOldCount:DWORD

;  DbgText "EditorView.ScrollVisPageDown"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    mov eax, dPageSize
    .if SDWORD ptr eax < 0                              ;-1 = to the end
      mov eax, 7FFFFFFFh
    .endif
    invoke EvWrapScroll, xsi, eax
    ExitMethod
  .endif
  mov xbx, [xsi].pEditor

  ;Don't scroll beyond the point where the last line is at the bottom of the View
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex  ;Exact counts
  mov eax, [xbx].$Obj(Editor).dVisLineCount
  sub eax, [xsi].dLineMaxFullVis
  .if SDWORD ptr eax <= SDWORD ptr [xsi].dFirstVisLineCount
    xor eax, eax
    ExitMethod
  .endif
  sub eax, [xsi].dFirstVisLineCount                     ;eax = Lines that can still be scrolled
  .if eax < dPageSize                                   ;Also limits -1 (= to the end)
    mov dPageSize, eax
  .endif

  m2m dOldCount, [xsi].dFirstVisLineCount, eax
  invoke StepVisLines, xbx, [xsi].FirstVisChar.dLineIndex, dPageSize, TRUE
  mov [xsi].FirstVisChar.dLineIndex, eax
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex  ;Recount (no drift)
  mov eax, [xsi].dFirstVisLineCount
  sub eax, dOldCount                                    ;Scrolled visible lines
  mov dScrolled, eax
  .if eax != 0
    OCall xsi.SetGuiLayout
    OCall xsi.ScrollContent, 0, dScrolled
    mov xax, [xsi].pOwner
    .if [xax].$Obj(EditorDisplay).dThumbTracking == FALSE  ;Don't move a dragged thumb
      invoke SetScrollPos, [xax].$Obj(EditorDisplay).ScrollBarVert.hWnd, SB_CTL, [xsi].dFirstVisLineCount, TRUE
    .endif
  .endif
  mov eax, dScrolled
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ScrollVisPageUp
; Purpose:    Scroll one page up with saturation.
; Arguments:  Arg1: Number of lines in a page.
; Return:     eax = Number of scrolled visible lines.

Method EditorView.ScrollVisPageUp, uses xbx xsi, dPageSize:DWORD
  local dScrolled:DWORD, dOldCount:DWORD

;  DbgText "EditorView.ScrollVisPageUp"
  SetObject xsi
  .if [xsi].pWrapTab != NULL
    mov eax, dPageSize
    .if SDWORD ptr eax < 0                              ;-1 = to the begin
      mov eax, 7FFFFFFFh
    .endif
    neg eax
    invoke EvWrapScroll, xsi, eax
    ExitMethod
  .endif
  mov xbx, [xsi].pEditor
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex  ;Exact counts
  m2m dOldCount, [xsi].dFirstVisLineCount, eax
  invoke StepVisLines, xbx, [xsi].FirstVisChar.dLineIndex, dPageSize, FALSE   ;-1 => to the top
  mov [xsi].FirstVisChar.dLineIndex, eax
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex  ;Recount (no drift)
  mov eax, dOldCount
  sub eax, [xsi].dFirstVisLineCount                     ;Scrolled visible lines
  mov dScrolled, eax
  .if eax != 0
    OCall xsi.SetGuiLayout
    mov eax, dScrolled
    neg eax
    mov dScrolled, eax                                  ;Up => negative for ScrollContent
    OCall xsi.ScrollContent, 0, dScrolled
    mov eax, dScrolled
    neg eax
    mov dScrolled, eax                                  ;Return value stays positive
    mov xax, [xsi].pOwner
    .if [xax].$Obj(EditorDisplay).dThumbTracking == FALSE  ;Don't move a dragged thumb
      invoke SetScrollPos, [xax].$Obj(EditorDisplay).ScrollBarVert.hWnd, SB_CTL, [xsi].dFirstVisLineCount, TRUE
    .endif
  .endif
  mov eax, dScrolled
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.SelectBeginAtCaretLocation
; Purpose:    Set selection begin at caret location.
; Arguments:  None.
; Return:     Nothing.

Method EditorView.SelectBeginAtCaretLocation, uses xbx xsi
;  DbgText "EditorView.SelectSetBegin"
  SetObject xsi
  mov xcx, [xsi].pOwner
  mov xbx, [xcx].$Obj(EditorDisplay).pOwner
  OCall xbx::Editor.SelectionResetLines

  ;Store clicked point information
  mov eax, [xsi].CaretLocation.dLineIndex
  mov [xbx].$Obj(Editor).SelectionFst.dLineIndex, eax
  mov [xbx].$Obj(Editor).SelectionLst.dLineIndex, eax

  mov eax, [xsi].CaretLocation.dCharIndex
  mov [xbx].$Obj(Editor).SelectionFst.dCharIndex, eax
  mov [xbx].$Obj(Editor).SelectionLst.dCharIndex, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.SelectUpToCaretLocation
; Purpose:    Select text up to the current CaretLocation.
; Arguments:  None.
; Return:     eax = Number of selected lines.

Method EditorView.SelectUpToCaretLocation, uses xbx xsi
;  DbgText "EditorView.SelectUpToCaretLocation"
  SetObject xsi
  mov xbx, [xsi].pEditor
  OCall xbx::Editor.SelectionResetLines
  s2s [xbx].$Obj(Editor).SelectionLst, [xsi].CaretLocation, xax, xcx
  OCall xbx::Editor.SelectionSet
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.SelBarHitTest
; Purpose:    Check if a point of the selection bar is on a clickable element.
; Arguments:  Arg1: -> POINT (client coordinates).
; Return:     eax = SBHT_NONE, SBHT_FOLDBOX ([+]/[-] box of a fold head line) or SBHT_BOOKMARK
;                   (bookmark column).
;             edx = Line index (valid if eax != SBHT_NONE).
; Note:       The fold information must be current (Editor.FoldingUpdate).

Method EditorView.SelBarHitTest, uses xbx xdi xsi, pPoint:PPOINT
  local dRowY:DWORD, dLineIndex:DWORD, dBoxSize:DWORD, sdCursorX:SDWORD, dRight:SDWORD
  local dVertIndex:DWORD, dWrapRow:DWORD

  SetObject xsi
  mov xdi, [xsi].pResources
  mov xcx, pPoint
  m2m sdCursorX, [xcx].POINT.x, eax
  mov eax, [xcx].POINT.y
  sub eax, [xsi].SelBarRect.top
  .if SDWORD ptr eax < 0 || [xdi].$Obj(EditorResources).dLineHeight == 0
    jmp @@None
  .endif
  xor edx, edx
  div [xdi].$Obj(EditorResources).dLineHeight         ;eax = Row, edx = y inside the row
  mov dRowY, edx
  mov dVertIndex, eax
  mov dWrapRow, 0
  .if [xsi].pWrapTab != NULL
    invoke EvWrapVert2Row, xsi, eax
    mov dWrapRow, edx
  .endif
  OCall xsi.VertIndex2EditorLine, dVertIndex
  .if xax == NULL
    jmp @@None
  .endif
  mov xbx, xax                                          ;xbx -> EditorLine
  mov dLineIndex, edx

  m2m dBoxSize, [xsi].dBoxSize, eax                     ;See SetGuiLayout

  ;Fold box (same geometry as DrawSelectionBar)
  mov eax, [xsi].SelBarRect.right
  sub eax, [xsi].dMarkWidth
  mov dRight, eax                                       ;Right side of the folding column
  .ifAnyBitSet [xbx].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND or ELF_FOLD_HEAD_COLLAPSE
    mov eax, dRight
    sub eax, [xsi].dBoxGap                              ;Box right
    mov ecx, eax
    sub ecx, dBoxSize                                   ;Box left
    .if SDWORD ptr sdCursorX >= ecx && SDWORD ptr sdCursorX < eax && dWrapRow == 0
      mov ecx, [xdi].$Obj(EditorResources).dLineHeight
      sub ecx, dBoxSize
      sar ecx, 1                                        ;ecx = Box top inside the line
      mov edx, dRowY
      .if SDWORD ptr edx >= SDWORD ptr ecx
        sub edx, ecx
        .if edx < dBoxSize
          mov eax, SBHT_FOLDBOX
          mov edx, dLineIndex
          ExitMethod
        .endif
      .endif
    .endif
  .endif

  ;Bookmark column
  mov eax, dRight
  sub eax, [xsi].dFoldColWidth                          ;Bookmark column right
  mov ecx, eax
  sub ecx, [xsi].dBookmarkColWidth                      ;Bookmark column left
  .if SDWORD ptr sdCursorX >= ecx && SDWORD ptr sdCursorX < eax
    mov eax, SBHT_BOOKMARK
    mov edx, dLineIndex
    ExitMethod
  .endif

@@None:
  mov eax, SBHT_NONE
  mov edx, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.SetGuiLayout
; Purpose:    Define the position an size of all GUI elements in the EditorView.
; Arguments:  None.
; Return:     Nothing.

Method EditorView.SetGuiLayout, uses xbx xdi xsi
  local ClientRect:RECT, dLineNumWidth:DWORD, dLastVisLineIndex:DWORD, dLineHeight:DWORD
  local dNaturalWidth:DWORD, dWrap:DWORD, dDigits:DWORD, dBarWidth:DWORD

;  DbgText "EditorView.SetGuiLayout"
  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr ClientRect

  ;Define the coords of the main RECTs
  mov ecx, ClientRect.bottom
  mov [xsi].SelBarRect.bottom, ecx
  mov [xsi].TextRect.bottom, ecx

  mov eax, ClientRect.right
  mov [xsi].TextRect.right, eax
  m2z [xsi].SelBarRect.left
  m2z [xsi].TextRect.top

  mov dWrap, FALSE
  .if dAdeWordWrap != FALSE
    invoke EvWrapWanted, xsi
    mov dWrap, eax
  .endif

  ;Calc the SelBar width
  ;1. Get the number of digits of first visible line number
  xor ecx, ecx
  mov eax, [xsi].FirstVisChar.dLineIndex
  inc eax                                               ;To line number
  sub eax, [xsi].sdLineNumberOffset
  .if SIGN?
    neg eax
    inc ecx                                             ;Add space for a sign character
  .endif
  .while eax != 0
    cdiv 10                                             ;Quotient in edx
    inc ecx
    mov eax, edx
  .endw
  mov dLineNumWidth, ecx

  ;2. Get the number of digits of last visible line (ebx)
  mov xax, [xsi].pResources
  mov edi, [xax].$Obj(EditorResources).dLineHeight
  mov dLineHeight, edi
  add edi, [xsi].TextRect.top                           ;Calculated Bottom
  mrm dLastVisLineIndex, [xsi].FirstVisChar.dLineIndex, ebx   ;Start here
  .while TRUE
    inc ebx
    mov xcx, [xsi].pEditor
    .if ebx == [xcx].$Obj(Editor).Lines.dCount
      mov ebx, dLastVisLineIndex
      .break
    .endif
    OCall [xcx].$Obj(Editor).Lines::Collection.ItemAt, ebx
    .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
      mov dLastVisLineIndex, ebx
      add edi, dLineHeight
      .break .if edi >= [xsi].TextRect.bottom
    .endif
  .endw
  xor ecx, ecx
  mov eax, ebx
  inc eax                                               ;To line number
  sub eax, [xsi].sdLineNumberOffset
  .if SIGN?
    neg eax
    inc ecx                                             ;Add space for a sign character
  .endif
  .while eax != 0
    cdiv 10                                             ;Quotient in edx
    inc ecx
    mov eax, edx
  .endw

  ;3. Get the largest
  .if ecx < dLineNumWidth
    mov ecx, dLineNumWidth
  .endif
  mov dDigits, ecx
  inc ecx                                               ;Add left side spacing = 1 char

  ;4. Calculate the width of the selbar
  mov xdi, [xsi].pResources
  ;Get the width in pixels
  mov eax, [xdi].$Obj(EditorResources).SelBarTextRegular.FontMetric.x
  mul ecx
  ;Add the bookmark, folding and change indicator columns. The bookmark and the folding column
  ;  scale with the line height (zoom), so the boxes never overlap the line numbers.
  ;Box size = 3/4 of the line height, gap = 1/4 of the box size. Both are proportional to the
  ;  line height, so the boxes and their spacing scale like the text when zooming.
  mov ecx, [xdi].$Obj(EditorResources).dLineHeight
  lea ecx, [ecx + 2*ecx]
  shr ecx, 2                                            ;ecx = Box size
  .if ecx < 5
    mov ecx, 5
  .endif
  mov [xsi].dBoxSize, ecx
  mov edx, ecx
  shr edx, 2                                            ;edx = Gap between the elements
  .if edx < 2
    mov edx, 2
  .endif
  mov [xsi].dBoxGap, edx
  ;Folding column: gap, box, gap. Bookmark column: gap, box.
  lea edx, [ecx + 2*edx]
  mov [xsi].dFoldColWidth, edx
  add eax, edx
  mov edx, ecx
  add edx, [xsi].dBoxGap
  mov [xsi].dBookmarkColWidth, edx
  add eax, edx
  add eax, [xdi].$Obj(EditorResources).dLineIndicatorWidth
  mov dBarWidth, eax
  mov ecx, dAdeDpi
  .if eax >= [xdi].$Obj(EditorResources).dSelBarWidthMin
    m2m [xsi].dMarkWidth, [xdi].$Obj(EditorResources).dLineIndicatorWidth, edx
    mov [xsi].dMarkDpi, ecx
  .else
    ;Min width reached: the marks keep the width that they had before. If there is none, calculate the
    ;  width that they have at the zoom where the min width is reached.
    .if [xsi].dMarkWidth == 0 || ecx != [xsi].dMarkDpi
      mov [xsi].dMarkDpi, ecx
      shl eax, 10                                       ;ZOOM_FACTOR_INIT = 1024
      mov dNaturalWidth, eax
      invoke AdeScale, 3                                ;ER_LINE_INDICATOR_WIDTH
      mul [xdi].$Obj(EditorResources).dZoomFactor
      invoke MulDiv, eax, [xdi].$Obj(EditorResources).dSelBarWidthMin, dNaturalWidth
      .if SDWORD ptr eax < 2
        mov eax, 2
      .endif
      mov [xsi].dMarkWidth, eax
    .endif
    mov eax, [xdi].$Obj(EditorResources).dSelBarWidthMin
  .endif
  mov [xsi].dSelBarWidth, eax                           ;Store result

  mov [xsi].SelBarRect.right, eax
  mov [xsi].TextRect.left, eax

  .if SDWORD ptr ClientRect.right > 0 && SDWORD ptr ClientRect.bottom > 0
    ;Create a new bitmap for EditorLines only if the size has changed (this method is called on
    ;  each vertical scroll step)
    mov eax, ClientRect.right
    mov ecx, ClientRect.bottom
    .if eax != [xsi].ViewBmpSize.x || ecx != [xsi].ViewBmpSize.y
      mov [xsi].ViewBmpSize.x, eax
      mov [xsi].ViewBmpSize.y, ecx
      invoke CreateCompatibleBitmap, [xsi].hViewDC, ClientRect.right, ClientRect.bottom
      mov [xsi].hViewBmp, xax
      invoke SelectObject, [xsi].hViewDC, xax           ;Use it in the memory DC
      invoke DeleteObject, xax                          ;Discard the old bitmap
    .endif

    ;Calc the max caret indices
    xor edx, edx
    mov eax, [xsi].TextRect.right
    sub eax, [xsi].TextRect.left
    div [xdi].$Obj(EditorResources).EditorTextRegular.FontMetric.x  ;eax = max horizontal index
    mov [xsi].dCharMaxFullVis, eax
    .if edx != 0
      inc eax
    .endif
    mov [xsi].dCharMaxPartVis, eax

    xor edx, edx
    mov eax, [xsi].TextRect.bottom
    sub eax, [xsi].TextRect.top
    div [xdi].$Obj(EditorResources).dLineHeight
    mov [xsi].dLineMaxFullVis, eax
    .if edx != 0
      inc eax
    .endif
    mov [xsi].dLineMaxPartVis, eax
  .else
    mov [xsi].dCharMaxFullVis, 0
    mov [xsi].dLineMaxFullVis, 0
    mov [xsi].dCharMaxPartVis, 0
    mov [xsi].dLineMaxPartVis, 0
  .endif

  .if dWrap != FALSE || [xsi].pWrapTab != NULL
    invoke EvWrapLayout, xsi, dWrap, dDigits, dBarWidth  ;Word wrap (ADE_WordWrap.inc)
  .endif

  ;Update the page sizes used by PgUp/PgDn, Ctrl+wheel and the scrollbars (at least 1)
  mov xcx, [xsi].pOwner
  mov eax, [xsi].dCharMaxFullVis
  .if eax == 0
    inc eax
  .endif
  mov [xcx].$Obj(EditorDisplay).ScrollPage.x, eax
  mov eax, [xsi].dLineMaxFullVis
  .if eax == 0
    inc eax
  .endif
  mov [xcx].$Obj(EditorDisplay).ScrollPage.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.Startup
; Purpose:    Register the EditorView object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method EditorView.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, CS_DBLCLKS
  m2m WC.lpfnWndProc, $MethodAddr(EditorView.WndProc), xdx
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, edx
  m2z WC.hbrBackground
  m2z WC.lpszMenuName
  m2m WC.lpszClassName, offset szEditorViewClassName, xdx
  m2z WC.hIcon
  m2z WC.hCursor
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.VertIndex2EditorLine
; Purpose:    Get the EditorLine object from vertical index.
; Arguments:  Arg1: Vertical index.
; Return:     xax -> EditorLine or NULL if failed.
;             xcx -> Last valid EditorLine.
;             edx = Last valid EditorLineIndex.

Method EditorView.VertIndex2EditorLine, uses xbx xdi xsi, dVertIndex:DWORD
  local dLastIndex:DWORD, pLastEditorLine:$ObjPtr(EditorLine)

  SetObject xsi
  .if [xsi].pWrapTab != NULL
    invoke EvWrapVert2Line, xsi, dVertIndex
    ExitMethod
  .endif
  .if SDWORD ptr dVertIndex < 0
    mov dVertIndex, 0                                   ;Above the view => first visible line
  .endif
  mov edi, [xsi].FirstVisChar.dLineIndex
  mov xbx, [xsi].pEditor
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
  cmp dVertIndex, 0
  .while TRUE
    mov pLastEditorLine, xax                            ;Save last visible EditorLine
    mov dLastIndex, edi                                 ;Save last visible EditorLine index
    .break .if ZERO?
    MoveToNextVisEditorLine xbx, edi                    ;On exit, edi containes the new index
    .break .if xax == NULL
    dec dVertIndex
  .endw
  mov xcx, pLastEditorLine
  mov edx, dLastIndex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.UpdateStatusPanel
; Purpose:    Update the status panel reflecting the most recent changes.
; Arguments:  None.
; Return:     Nothing.

Method EditorView.UpdateStatusPanel, uses xsi
  SetOwner xsi, EditorDisplay
  OCall xsi.DrawStatusPanel
  invoke RedrawWindow, [xsi].hWnd, addr [xsi].StatusPanelRect, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.WindowProc
; Purpose:    Dispatching of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the msg ID.
;             Window HANDLE is passed in pSelf (hidden parameter).

Method EditorView.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam

;  DbgMessage uMsg, "EditorView.WndProc"
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xsi, [xax].CREATESTRUCT.lpCreateParams
    test xsi, xsi
    jz @@DefProc                                        ;Goto handler defined in DispatchEvent
    mrm [xsi].$Obj(Window).hWnd, pSelf, xcx             ;pSelf = hWnd
    invoke SetWindowLongPtr, xcx, GWLP_USERDATA, xsi
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA       ;If GWLP_USERDATA wasn't set,
    test xax, xax                                       ;  it returns NULL
    jz @@DefProc                                        ;Goto handler defined in DispatchEvent
    mov xsi, xax
  .endif
  DispatchEvent <DefWindowProc, pSelf>                  ;xsi -> Object Instance
MethodEnd
