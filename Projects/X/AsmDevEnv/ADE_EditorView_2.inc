; ==================================================================================================
; Title:      ADE_EditorView_2.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnChar
; Purpose:    Event procedure for WM_CHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnChar, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dNeedRedrawing:DWORD, RefLoc:LOCATION, dActionGroup:DWORD

  ANNOTATION use:wParam lParam

;  DbgText "EditorView.OnChar"
  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  invoke TouchHandlesHide, xsi                          ;Keyboard => no selection handles

  mov dNeedRedrawing, 0
  ;<CTRL>+<SPACE> opened the completion list: drop its blank
  .if $ObjTmpl(Application).Compl.dEatSpace != FALSE
    mov $ObjTmpl(Application).Compl.dEatSpace, FALSE
    .if wParam == SPC
      xor eax, eax
      ExitMethod
    .endif
  .endif
  ;Ignore control characters, also DEL (7Fh) that <CTRL>+<BACKSPACE> produces
  .if wParam >= SPC && wParam != 7Fh
    .if wParam == "."
      OCall $ObjTmpl(Application).Compl::CodeComplete.OnDot, xsi  ;Open list: insert the member first
    .endif
    .if [xsi].dCursorCount != 0
      OCall xsi.MultiEdit, MCO_INSERT, addr wParam, 1   ;Type at all cursors
      .if eax == TRUE
        xor eax, eax
        ExitMethod
      .endif
    .endif
    mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
    OCall xbx::Editor.CreateSelAction, dActionGroup

    .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      OCall xsi.CaretLocationSave, addr RefLoc, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      OCall xbx::Editor.SelectionDelete, dActionGroup   ;Do deletion
      OCall xsi.CaretLocationLoad, addr RefLoc          ;Restore caret info
      OCall xsi.CaretSet
      OCall xsi.CaretShow                               ;Show again after a selection
    .endif
    mov edx, [xsi].CaretLocation.dLineIndex
    .if edx < [xbx].$Obj(Editor).Lines.dCount
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
      mov xdi, xax
      mov edx, [xsi].CaretLocation.dCharIndex
      .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_OVERWRITE_MODE
        OCall xdi::EditorLine.CharInsert, edx, 1, addr wParam, [xsi].CaretLocation.dLineIndex, dActionGroup
      .else
        .if [xdi].$Obj(EditorLine).dLength == edx
          OCall xdi::EditorLine.CharInsert, edx, 1, addr wParam, [xsi].CaretLocation.dLineIndex, dActionGroup
        .else
          OCall xdi::EditorLine.CharReplace, edx, 1, addr wParam, [xsi].CaretLocation.dLineIndex, dActionGroup
        .endif
      .endif
      .if eax != 0
        inc [xsi].CaretLocation.dCharIndex
        OCall xsi.CaretSet
        OCall xsi.ScrollCaretInViewRight
        OCall xsi.SelectBeginAtCaretLocation
        inc dNeedRedrawing
        .if wParam == SPC
          invoke AcTry, xsi                             ;Code completion (Autocomplete Rules)
        .endif
        mov xax, wParam
        OCall $ObjTmpl(Application).Tips::CodeTips.TipUpdate, xsi, eax  ;Code tips
        .if wParam == "."
          mov eax, [xsi].CaretLocation.dCharIndex
          dec eax                                       ;Index of the "."
          OCall $ObjTmpl(Application).Compl::CodeComplete.Open, xsi, eax  ;Member completion list
        .else
          OCall $ObjTmpl(Application).Compl::CodeComplete.OnIdent, xsi, 2  ;API list (CC_API_MIN)
        .endif
      .endif
    .endif

    OCall xbx::Editor.ManageEditCmds
    .if dNeedRedrawing != 0
      mov xax, [xsi].pOwner
      invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

CreateExceptionHandler EditorView_OnKeyDown

Method EditorView.OnKeyDown, SEH_FRAME uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dMenuKeyPressed:DWORD, dShiftKeyPressed:DWORD, dControlKeyPressed:DWORD
  local dLength:DWORD, dMaxIndex:DWORD, RefLoc:LOCATION, dActionGroup:DWORD
  local dNeedRedrawing:DWORD, dReturnValue:DWORD, dPrevLineIndex:DWORD, dCurrLineIndex:DWORD
  local dVirtKey:DWORD, dCurrCol:DWORD, dTargetCol:DWORD, dBlanks:DWORD, cBlanks[256]:CHR
  local dReplace:DWORD, dWordBeg:DWORD, pLineBuf:POINTER

  ANNOTATION use:wParam lParam

  SetObject xsi
  mov xbx, [xsi].pEditor
  invoke TouchHandlesHide, xsi                          ;Keyboard => no selection handles

  mov dMenuKeyPressed, 0
  mov dShiftKeyPressed, 0
  mov dControlKeyPressed, 0
  mov dNeedRedrawing, 0
  mov dReturnValue, 0

  ;<CTRL> pressed: the mouse cursor becomes a hand over a URI
  .if wParam == VK_CONTROL
    .ifBitClr lParam, BIT30                             ;Not an autorepeat
      invoke EvUriCursorUpdate, xsi
    .endif
  .endif

  ;Get status of modifier keys
  invoke GetKeyState, VK_MENU
  .ifBitSet eax, BIT07
    mov dMenuKeyPressed, TRUE
  .endif
  invoke GetKeyState, VK_CONTROL
  .ifBitSet eax, BIT07
    mov dControlKeyPressed, TRUE
  .endif
  invoke GetKeyState, VK_SHIFT
  .ifBitSet eax, BIT07
    mov dShiftKeyPressed, TRUE
  .endif

  ;Member completion list: selection, insert, close and <CTRL>+<SPACE>
  mov xax, wParam
  OCall $ObjTmpl(Application).Compl::CodeComplete.OnKey, xsi, eax, dControlKeyPressed
  .if eax != FALSE
    xor eax, eax
    jmp @@EOM
  .endif

  ;Selectable interface tip: selection, insert, close
  mov xax, wParam
  invoke CtIfcKey, xsi, eax
  .if eax != FALSE
    xor eax, eax
    jmp @@EOM
  .endif

  ;Multiple text insertion cursors
  .if [xsi].dCursorCount != 0
    .if wParam == VK_BACK && dControlKeyPressed == FALSE
      OCall xsi.MultiEdit, MCO_BACK, NULL, 0
      .if eax == TRUE
        xor eax, eax
        jmp @@EOM
      .endif
    .elseif wParam == VK_DELETE && dControlKeyPressed == FALSE && dShiftKeyPressed == FALSE
      OCall xsi.MultiEdit, MCO_DELETE, NULL, 0
      .if eax == TRUE
        xor eax, eax
        jmp @@EOM
      .endif
    .elseif wParam == VK_TAB && dControlKeyPressed == FALSE && dShiftKeyPressed == FALSE
      OCall xsi.MultiEdit, MCO_TAB, NULL, 0             ;Blanks up to the next TAB stop
      .if eax == TRUE
        xor eax, eax
        jmp @@EOM
      .endif
    .elseif dControlKeyPressed != FALSE && wParam == 'V'
      ;Handled by ClpBrdPaste
    .elseif wParam == VK_INSERT && dShiftKeyPressed == FALSE
      ;INS/OVR toggle keeps the cursors, but their shape changes
      invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
    .elseif wParam == VK_SHIFT || wParam == VK_CONTROL || wParam == VK_MENU || \
            wParam == VK_CAPITAL || wParam == VK_LWIN || wParam == VK_RWIN
      ;Modifier keys keep the cursors
    .elseif (wParam == VK_UP || wParam == VK_DOWN || wParam == VK_LEFT || wParam == VK_RIGHT) && \
            dShiftKeyPressed == FALSE
      ;Arrow keys (without <SHIFT>) move only the caret, the cursors stay.
      ;<ALT>+<UP>/<DOWN> then adds new cursors from the new caret position, <ESC> removes them.
    .else
      ;Keys that produce a printable char (WM_CHAR follows) keep the cursors.
      ;<CTRL>+<ALT> is AltGr (e.g. "@", "\" on German/Swiss keyboards).
      mov xax, wParam
      mov dVirtKey, eax
      invoke MapVirtualKey, dVirtKey, 2                 ;MAPVK_VK_TO_CHAR
      and eax, 7FFFFFFFh                                ;Remove the dead key flag
      .if eax >= SPC && (dControlKeyPressed == FALSE || dMenuKeyPressed != FALSE)
        ;Typed char => handled in OnChar
      .else
        OCall xsi.CursorsReset                          ;Any other key ends the multiple cursors
        add dNeedRedrawing, eax
      .endif
    .endif
  .endif

  .if wParam == VK_SCROLL ;<SCROLL LOCK>
    ;Do something special

  .elseif dControlKeyPressed != FALSE && wParam == 'C'
    OCall xsi.ClpBrdCopy

  .elseif dControlKeyPressed != FALSE && wParam == 'X'
    OCall xsi.ClpBrdCut
    .if eax != FALSE
      inc dNeedRedrawing
    .endif

  .elseif dControlKeyPressed != FALSE && wParam == 'V'
    OCall xsi.ClpBrdPaste
    .if eax != FALSE
      inc dNeedRedrawing
    .endif

  .elseif wParam == VK_INSERT
    .if dShiftKeyPressed == FALSE
      OCall xsi.ModeToggle, EDF_OVERWRITE_MODE           ;INS/OVR
    .endif
    xor eax, eax
    jmp @@EOM

  .elseif wParam == VK_ESCAPE
    OCall $ObjTmpl(Application).Tips::CodeTips.TipHide      ;Close a code tip
    OCall xbx::Editor.SelectionResetAll
    add dNeedRedrawing, eax
    OCall xsi.CaretShow

  .elseif wParam == VK_UP
    ;If we are leaving a selection upwards, start from the selection begin
    .if dShiftKeyPressed == FALSE && \
        [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      mrm [xsi].CaretLocation.dCharIndex, [xcx].LOCATION.dCharIndex, eax
      mov [xsi].dLockedCharIndex, -1                    ;CaretMoveUp locks the new column
      m2m [xsi].CaretLocation.dLineIndex, [xcx].LOCATION.dLineIndex, eax
    .endif
    OCall xsi.CaretMoveUp, 1
    add dNeedRedrawing, eax                             ;Keep a pending redraw (e.g. CursorsReset)

    .if dShiftKeyPressed != FALSE
      OCall xsi.SelectUpToCaretLocation
      add dNeedRedrawing, eax
    .else
      OCall xbx::Editor.SelectionResetAll
      add dNeedRedrawing, eax
      OCall xsi.SelectBeginAtCaretLocation
      OCall xsi.CaretShow
    .endif

  .elseif wParam == VK_DOWN
    ;If we are leaving a selection downwards, start from the selection end
    .if dShiftKeyPressed == FALSE && \
        [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      mov xcx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
      mrm [xsi].CaretLocation.dCharIndex, [xcx].LOCATION.dCharIndex, eax
      mov [xsi].dLockedCharIndex, -1                    ;CaretMoveDown locks the new column
      m2m [xsi].CaretLocation.dLineIndex, [xcx].LOCATION.dLineIndex, eax
    .endif
    OCall xsi.CaretMoveDown, 1
    add dNeedRedrawing, eax                             ;Keep a pending redraw (e.g. CursorsReset)

    .if dShiftKeyPressed != FALSE
      OCall xsi.SelectUpToCaretLocation
      add dNeedRedrawing, eax
    .else
      OCall xbx::Editor.SelectionResetAll
      add dNeedRedrawing, eax
      OCall xsi.SelectBeginAtCaretLocation
      OCall xsi.CaretShow
    .endif

  .elseif wParam == VK_LEFT
    OCall xbx::Editor.HilitedWordReset
    ;If we are leaving a selection on the left, move caret to the selection begin
    .if dShiftKeyPressed == FALSE && \
        [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      m2m [xsi].CaretLocation.dCharIndex, [xcx].LOCATION.dCharIndex, eax
      m2m [xsi].CaretLocation.dLineIndex, [xcx].LOCATION.dLineIndex, eax
    .endif

    .if dControlKeyPressed == FALSE
      ;<LEFT> pressed
      .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
        ;INS/OVR mode
        .if [xsi].CaretLocation.dCharIndex != 0
          mov [xsi].dLockedCharIndex, -1
          dec [xsi].CaretLocation.dCharIndex
          OCall xsi.ScrollCaretInViewLeft
          add dNeedRedrawing, eax
          OCall xsi.CaretSet
          OCall xsi.CaretShow
        .else
          m2m dCurrLineIndex, [xsi].CaretLocation.dLineIndex, eax
          MoveToPrevVisEditorLine xbx, dCurrLineIndex
          .if xax != NULL
            mov xdi, xax
            OCall xsi.CaretMoveUp, 1
            add dNeedRedrawing, eax
            mov [xsi].dLockedCharIndex, -1
            m2m [xsi].CaretLocation.dCharIndex, [xdi].$Obj(EditorLine).dLength, edx
            OCall xsi.ScrollCaretInViewRight
            add dNeedRedrawing, eax
            OCall xsi.CaretSet
            OCall xsi.CaretShow
          .endif
        .endif
      .else
        ;BLK mode
        .if [xsi].CaretLocation.dCharIndex != 0
          mov [xsi].dLockedCharIndex, -1
          dec [xsi].CaretLocation.dCharIndex
          OCall xsi.ScrollCaretInViewLeft
          add dNeedRedrawing, eax
          OCall xsi.CaretSet
        .endif
      .endif

      .if dShiftKeyPressed != FALSE
        ;<SHIFT><LEFT> pressed
        OCall xsi.SelectUpToCaretLocation
        add dNeedRedrawing, eax
      .else
        ;<LEFT> pressed
        OCall xbx::Editor.SelectionResetAll
        OCall xsi.SelectBeginAtCaretLocation
        inc dNeedRedrawing
      .endif
    .else
      ;<CONTROL><LEFT> pressed
      ;Jump to the end of the current word
      OCall xsi.CaretMoveWordBeg
      add dNeedRedrawing, eax
      ;Keep the caret visible (the word may begin or end outside the view)
      OCall xsi.ScrollCaretInViewLeft
      add dNeedRedrawing, eax
      OCall xsi.ScrollCaretInViewRight
      add dNeedRedrawing, eax
      OCall xsi.CaretSet

      .if dShiftKeyPressed != FALSE
        ;<CONTROL><SHIFT><LEFT> pressed
        OCall xsi.SelectUpToCaretLocation
        add dNeedRedrawing, eax
      .else
        ;<CONTROL><LEFT> pressed
        OCall xbx::Editor.SelectionResetAll
        OCall xsi.SelectBeginAtCaretLocation
        OCall xsi.CaretShow
        inc dNeedRedrawing
      .endif
    .endif

  .elseif wParam == VK_RIGHT
    OCall xbx::Editor.HilitedWordReset
    ;If we are leaving a selection, move caret to the selection end
    .if dShiftKeyPressed == FALSE && \
        [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      mov xcx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
      m2m [xsi].CaretLocation.dCharIndex, [xcx].LOCATION.dCharIndex, eax
      m2m [xsi].CaretLocation.dLineIndex, [xcx].LOCATION.dLineIndex, eax
    .endif

    .if dControlKeyPressed == FALSE
      ;<RIGHT> pressed
      .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
        ;INS/OVR mode
        mov edx, [xsi].CaretLocation.dLineIndex
        .if edx < [xbx].$Obj(Editor).Lines.dCount
          OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
          mov ecx, [xax].$Obj(EditorLine).dLength
          .if [xsi].CaretLocation.LOCATION.dCharIndex < ecx
            mov [xsi].dLockedCharIndex, -1
            inc [xsi].CaretLocation.LOCATION.dCharIndex
            OCall xsi.ScrollCaretInViewRight
            add dNeedRedrawing, eax
            OCall xsi.CaretSet
            OCall xsi.CaretShow
          .else
            mov edx, [xbx].$Obj(Editor).Lines.dCount
            dec edx
            .if edx != [xsi].CaretLocation.dLineIndex
              OCall xsi.CaretMoveDown, 1
              add dNeedRedrawing, eax
              mov [xsi].dLockedCharIndex, -1
              mov [xsi].CaretLocation.dCharIndex, 0
              OCall xsi.ScrollCaretInViewLeft
              add dNeedRedrawing, eax
              OCall xsi.CaretSet
              OCall xsi.CaretShow
            .endif
          .endif
        .endif
      .else
        ;BLK mode
        mov [xsi].dLockedCharIndex, -1
        inc [xsi].CaretLocation.dCharIndex
        OCall xsi.ScrollCaretInViewRight
        add dNeedRedrawing, eax
        OCall xsi.CaretSet
      .endif

      .if dShiftKeyPressed != FALSE
        ;<SHIFT><RIGHT> pressed
        OCall xsi.SelectUpToCaretLocation
        add dNeedRedrawing, eax
        OCall xsi.CaretSet
      .else
        ;<RIGHT> pressed
        OCall xsi.SelectBeginAtCaretLocation
        OCall xbx::Editor.SelectionResetAll
        inc dNeedRedrawing
      .endif
    .else
      ;<CONTROL><RIGHT> pressed
      OCall xsi.CaretMoveWordEnd
      add dNeedRedrawing, eax
      ;Keep the caret visible (the word may begin or end outside the view)
      OCall xsi.ScrollCaretInViewLeft
      add dNeedRedrawing, eax
      OCall xsi.ScrollCaretInViewRight
      add dNeedRedrawing, eax
      OCall xsi.CaretSet

      .if dShiftKeyPressed != FALSE
        ;<CONTROL><SHIFT><RIGHT> pressed
        OCall xsi.SelectUpToCaretLocation
        add dNeedRedrawing, eax
      .else
        ;<CONTROL><RIGHT> pressed
        OCall xbx::Editor.SelectionResetAll
        OCall xsi.SelectBeginAtCaretLocation
        OCall xsi.CaretShow
        inc dNeedRedrawing
      .endif
    .endif

  .elseif wParam == VK_NEXT
    mov xax, [xsi].pOwner
    OCall xsi.CaretMoveDown, [xax].$Obj(EditorDisplay).ScrollPage.y
    add dNeedRedrawing, eax

    .if dShiftKeyPressed != FALSE
      OCall xsi.SelectUpToCaretLocation
      add dNeedRedrawing, eax
    .else
      OCall xbx::Editor.SelectionResetAll
      add dNeedRedrawing, eax
      OCall xsi.SelectBeginAtCaretLocation
      OCall xsi.CaretShow
    .endif

  .elseif wParam == VK_PRIOR
    mov xax, [xsi].pOwner
    OCall xsi.CaretMoveUp, [xax].$Obj(EditorDisplay).ScrollPage.y
    add dNeedRedrawing, eax

    .if dShiftKeyPressed != FALSE
      OCall xsi.SelectUpToCaretLocation
      add dNeedRedrawing, eax
    .else
      OCall xbx::Editor.SelectionResetAll
      add dNeedRedrawing, eax
      OCall xsi.SelectBeginAtCaretLocation
      OCall xsi.CaretShow
    .endif

  .elseif wParam == VK_HOME
    mov [xsi].dLockedCharIndex, -1
    .if dControlKeyPressed != FALSE                     ;Goto 0,0
      OCall xsi.ScrollVisPageUp, -1                     ;Use saturation
      OCall xsi.ScrollPageLeft, -1                      ;Use saturation
      mov [xsi].CaretLocation.dCharIndex, 0
      mov [xsi].CaretLocation.dLineIndex, 0
      OCall xsi.CaretSet
      inc dNeedRedrawing
    .else
      xor eax, eax
      .if [xsi].pWrapTab != NULL
        invoke EvWrapHomeEnd, xsi, FALSE                ;Word wrap: row begin first
      .endif
      mov edx, [xsi].CaretLocation.dLineIndex
      .if eax == FALSE && edx < [xbx].$Obj(Editor).Lines.dCount
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
        ;Search the first non blank char from index 0 up to the current caret index
        ;Set loop limits
        mov xcx, [xax].$Obj(EditorLine).pBuffer
        m2m dLength, [xax].$Obj(EditorLine).dLength, edx
        mov edi, [xsi].CaretLocation.dCharIndex
        .if edi != 0
          mov dMaxIndex, edi
          ;Start looping
          xor edi, edi
          xor ebx, ebx                                  ;Search index = 0
          .while ebx < dLength && ebx < dMaxIndex
            movzx eax, CHR ptr [xcx + sizeof(CHR)*xbx]
            GetCharType eax, edx
            .ifBitSet edx, CHR_BLANK
              inc ebx
            .else
              mov edi, ebx
              .break
            .endif
          .endw
        .endif

        .if edi < [xsi].FirstVisChar.dCharIndex
          mov [xsi].FirstVisChar.dCharIndex, 0          ;Adjust FirstVisChar.dCharIndex
          inc dNeedRedrawing
        .endif
        mov [xsi].CaretLocation.dCharIndex, edi
      .endif
      OCall xsi.CaretSet
      OCall xsi.ScrollCaretInViewLeft
    .endif

    .if dShiftKeyPressed != FALSE
      OCall xsi.SelectUpToCaretLocation
      add dNeedRedrawing, eax
    .else
      mov xcx, [xsi].pOwner
      OCall [xcx].$Obj(EditorDisplay).pOwner::Editor.SelectionResetAll
      add dNeedRedrawing, eax
      OCall xsi.SelectBeginAtCaretLocation
      OCall xsi.CaretShow
    .endif

  .elseif wParam == VK_END
    mov [xsi].dLockedCharIndex, -1
    .if dControlKeyPressed != FALSE
      OCall xsi.ScrollVisPageDown, -1                   ;Use saturation
      OCall xsi.ScrollPageLeft, -1                      ;Use saturation
      mov edx, [xbx].$Obj(Editor).Lines.dCount
      dec edx
      mov [xsi].CaretLocation.dLineIndex, edx
      .if edx < [xbx].$Obj(Editor).Lines.dCount
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
        m2m [xsi].CaretLocation.dCharIndex, [xax].$Obj(EditorLine).dLength, ecx
        OCall xsi.CaretSet
      .endif
      inc dNeedRedrawing
    .else
      ;Search the last char in line
      xor eax, eax
      .if [xsi].pWrapTab != NULL
        invoke EvWrapHomeEnd, xsi, TRUE                 ;Word wrap: row end first
      .endif
      mov edx, [xsi].CaretLocation.dLineIndex
      .if eax == FALSE && edx < [xbx].$Obj(Editor).Lines.dCount
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
        m2m [xsi].CaretLocation.dCharIndex, [xax].$Obj(EditorLine).dLength, edx
        OCall xsi.ScrollCaretInViewRight
        inc dNeedRedrawing
      .endif
      OCall xsi.CaretSet
      OCall xsi.ScrollCaretInViewRight
    .endif

    .if dShiftKeyPressed != FALSE
      OCall xsi.SelectUpToCaretLocation
      add dNeedRedrawing, eax
    .else
      OCall xbx::Editor.SelectionResetAll
      add dNeedRedrawing, eax
      OCall xsi.SelectBeginAtCaretLocation
      OCall xsi.CaretShow
    .endif

  .elseif wParam == VK_DELETE
    mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
    OCall xbx::Editor.CreateSelAction, dActionGroup

    ;Check Selection
    mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
    mov xdx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
    .if xcx == NULL || xdx == NULL
      ;Nothing selected => delete char at caret position
      ;Check if caret is at the line end => join lines
      mov edx, [xsi].CaretLocation.dLineIndex
      .if edx < [xbx].$Obj(Editor).Lines.dCount
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
        mov ecx, [xsi].CaretLocation.dCharIndex
        .if ecx == [xax].$Obj(EditorLine).dLength
          OCall xax::EditorLine.LineJoinNext, [xsi].CaretLocation.dLineIndex, dActionGroup
        .else
          mov edx, [xsi].CaretLocation.dLineIndex
          mov [xbx].$Obj(Editor).SelectionFst.dCharIndex, ecx
          mov [xbx].$Obj(Editor).SelectionFst.dLineIndex, edx
          inc ecx
          mov [xbx].$Obj(Editor).SelectionLst.dCharIndex, ecx
          mov [xbx].$Obj(Editor).SelectionLst.dLineIndex, edx
          OCall xbx::Editor.SelectionSet
        .endif
      .endif
    .endif
    .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      OCall xsi.CaretLocationSave, addr RefLoc, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      OCall xbx::Editor.SelectionDelete, dActionGroup   ;Do deletion
      OCall xsi.CaretLocationLoad, addr RefLoc          ;Restore caret info
      OCall xsi.CaretSet
      OCall xsi.CaretShow                               ;Show again after a selection
    .endif

    OCall xsi.CaretSet                                  ;Set caret
    OCall xsi.SelectBeginAtCaretLocation                ;Set selection begin
    OCall xbx::Editor.ManageEditCmds
    inc dNeedRedrawing

  .elseif wParam == VK_BACK
    mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
    OCall xbx::Editor.CreateSelAction, dActionGroup

    ;Check Selection
    mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
    mov xdx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
    .if xcx == NULL || xdx == NULL
      ;Nothing selected => delete char before caret position
      ;Check if caret is at the line begin => join lines
      .if [xsi].CaretLocation.dCharIndex == 0
        m2m dPrevLineIndex, [xsi].CaretLocation.dLineIndex, eax
        MoveToPrevEditorLine xbx, [xsi].CaretLocation.dLineIndex  ;CaretLocation.dLineIndex is updated
        .if xax == NULL
          m2m [xsi].CaretLocation.dLineIndex, dPrevLineIndex, eax
        .else
          mov edi, [xax].$Obj(EditorLine).dLength
          ;Join the 2 lines
          OCall xax::EditorLine.LineJoinNext, [xsi].CaretLocation.dLineIndex, dActionGroup

          ;Move caret
          mov [xsi].CaretLocation.dCharIndex, edi
        .endif
      .else
        ;Start of the deletion: the char before the caret, with <CTRL> the word before it
        mov eax, [xsi].CaretLocation.dCharIndex
        dec eax
        mov dWordBeg, eax
        .if dControlKeyPressed != FALSE
          OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xsi].CaretLocation.dLineIndex
          .if xax != NULL && [xax].$Obj(EditorLine).pBuffer != NULL
            m2m pLineBuf, [xax].$Obj(EditorLine).pBuffer, xcx
            mov edi, [xax].$Obj(EditorLine).dLength
            .if edi > [xsi].CaretLocation.dCharIndex
              mov edi, [xsi].CaretLocation.dCharIndex   ;edi = scan position
            .endif
            ;Blanks before the word
            .while edi != 0
              mov xcx, pLineBuf
              movzx eax, CHR ptr [xcx + sizeof(CHR)*xdi - sizeof(CHR)]
              .break .if eax != SPC && eax != TAB
              dec edi
            .endw
            .if edi != 0
              mov xcx, pLineBuf
              movzx eax, CHR ptr [xcx + sizeof(CHR)*xdi - sizeof(CHR)]
              invoke SlnIsWordChar, eax
              .if eax != FALSE
                ;The word (letters, digits, "_", "@", "$", "?")
                .while edi != 0
                  mov xcx, pLineBuf
                  movzx eax, CHR ptr [xcx + sizeof(CHR)*xdi - sizeof(CHR)]
                  invoke SlnIsWordChar, eax
                  .break .if eax == FALSE
                  dec edi
                .endw
              .else
                dec edi                                 ;Another char: only this one
              .endif
            .endif
            .if edi < [xsi].CaretLocation.dCharIndex
              mov dWordBeg, edi
            .endif
          .endif
        .endif

        mov edx, [xsi].CaretLocation.dLineIndex
        mov ecx, [xsi].CaretLocation.dCharIndex
        mov [xbx].$Obj(Editor).SelectionFst.dCharIndex, ecx
        mov [xbx].$Obj(Editor).SelectionFst.dLineIndex, edx
        mov ecx, dWordBeg
        mov [xbx].$Obj(Editor).SelectionLst.dCharIndex, ecx
        mov [xbx].$Obj(Editor).SelectionLst.dLineIndex, edx

        ;Do deletion
        OCall xbx::Editor.SelectionSet
        OCall xbx::Editor.SelectionDelete, dActionGroup ;Do deletion
        OCall xsi.CaretShow                             ;Show again after a selection

        ;Move caret
        m2m [xsi].CaretLocation.dCharIndex, dWordBeg, eax
      .endif
    .else
      .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
          [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
        OCall xsi.CaretLocationSave, addr RefLoc, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
        OCall xbx::Editor.SelectionDelete, dActionGroup ;Do deletion
        OCall xsi.CaretLocationLoad, addr RefLoc        ;Restore caret info
        OCall xsi.CaretSet
        OCall xsi.CaretShow                             ;Show again after a selection
      .endif
    .endif

    OCall xsi.CaretSet                                  ;Set caret
    OCall xsi.SelectBeginAtCaretLocation                ;Set selection begin
    OCall xbx::Editor.ManageEditCmds
    inc dNeedRedrawing

  .elseif wParam == VK_TAB && dShiftKeyPressed != FALSE && dControlKeyPressed == FALSE
    ;<SHIFT>+<TAB>: fill with blanks up to the next additional alignment line (AlignmentLines)
    mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
    OCall xbx::Editor.CreateSelAction, dActionGroup
    .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      OCall xsi.CaretLocationSave, addr RefLoc, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      OCall xbx::Editor.SelectionDelete, dActionGroup   ;Do deletion
      OCall xsi.CaretLocationLoad, addr RefLoc          ;Restore caret info
      OCall xsi.CaretSet
      OCall xsi.CaretShow                               ;Show again after a selection
      inc dNeedRedrawing
    .endif
    mov edx, [xsi].CaretLocation.dLineIndex
    .if edx < [xbx].$Obj(Editor).Lines.dCount
      invoke HorzIndex2Pos, xbx, [xsi].CaretLocation.dCharIndex, [xsi].CaretLocation.dLineIndex
      mov dCurrCol, eax                                 ;Caret column (TABs expanded)
      ;Nearest alignment column right of the caret
      mov dTargetCol, -1
      mov xdx, [xsi].pResources
      xor ecx, ecx
      .while ecx < [xdx].$Obj(EditorResources).AlignCols.dCount
        mov eax, [xdx + sizeof(DWORD)*xcx].$Obj(EditorResources).AlignCols.dCol
        .if eax > dCurrCol && eax < dTargetCol
          mov dTargetCol, eax
        .endif
        inc ecx
      .endw
      .if dTargetCol != -1
        mov eax, dTargetCol
        sub eax, dCurrCol
        .if eax > lengthof cBlanks
          mov eax, lengthof cBlanks
        .endif
        mov dBlanks, eax
        lea xdx, cBlanks
        mov ecx, eax
        .while ecx != 0
          mov CHR ptr [xdx], SPC
          add xdx, sizeof(CHR)
          dec ecx
        .endw
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xsi].CaretLocation.dLineIndex
        mov xdi, xax
        OCall xdi::EditorLine.CharInsert, [xsi].CaretLocation.dCharIndex, dBlanks, addr cBlanks, \
                                         [xsi].CaretLocation.dLineIndex, dActionGroup
        .if eax != 0
          mov eax, dBlanks
          add [xsi].CaretLocation.dCharIndex, eax
          OCall xsi.CaretSet
          OCall xsi.ScrollCaretInViewRight
          OCall xsi.SelectBeginAtCaretLocation
          inc dNeedRedrawing
        .endif
      .endif
    .endif
    OCall xbx::Editor.ManageEditCmds

  .elseif wParam == VK_TAB
    ;<TAB>: blanks up to the next TAB stop (a multiple of the TAB width of the template)
    mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
    OCall xbx::Editor.CreateSelAction, dActionGroup
    .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      OCall xsi.CaretLocationSave, addr RefLoc, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      OCall xbx::Editor.SelectionDelete, dActionGroup   ;Do deletion
      OCall xsi.CaretLocationLoad, addr RefLoc          ;Restore caret info
      OCall xsi.CaretSet
      OCall xsi.CaretShow                               ;Show again after a selection
    .endif
    mov edx, [xsi].CaretLocation.dLineIndex
    .if edx < [xbx].$Obj(Editor).Lines.dCount
      invoke HorzIndex2Pos, xbx, [xsi].CaretLocation.dCharIndex, [xsi].CaretLocation.dLineIndex
      mov dCurrCol, eax                                 ;Caret column (TABs expanded)
      invoke EdvTabBlanks, [xsi].pResources, dCurrCol
      mov dBlanks, eax
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xsi].CaretLocation.dLineIndex
      mov xdi, xax
      mov dReplace, FALSE
      .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_OVERWRITE_MODE
        mov eax, [xsi].CaretLocation.dCharIndex
        add eax, dBlanks
        .if eax <= [xdi].$Obj(EditorLine).dLength
          mov dReplace, TRUE                            ;Overwrite inside the line
        .endif
      .endif
      .if dReplace == FALSE
        OCall xdi::EditorLine.CharInsert, [xsi].CaretLocation.dCharIndex, dBlanks, offset EdvBlanks, \
                                         [xsi].CaretLocation.dLineIndex, dActionGroup
      .else
        OCall xdi::EditorLine.CharReplace, [xsi].CaretLocation.dCharIndex, dBlanks, offset EdvBlanks, \
                                          [xsi].CaretLocation.dLineIndex, dActionGroup
      .endif
      .if eax != 0
        mov eax, dBlanks
        add [xsi].CaretLocation.dCharIndex, eax
        OCall xsi.CaretSet
        OCall xsi.ScrollCaretInViewRight
        OCall xsi.SelectBeginAtCaretLocation
        OCall xbx::Editor.ManageEditCmds
        inc dNeedRedrawing
      .endif
    .endif

  .elseif wParam == VK_RETURN
    mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
    OCall xbx::Editor.CreateSelAction, dActionGroup
    .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
        [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
      OCall xsi.CaretLocationSave, addr RefLoc, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      OCall xbx::Editor.SelectionDelete, dActionGroup   ;Do deletion
      OCall xsi.CaretLocationLoad, addr RefLoc          ;Restore caret info
      OCall xsi.CaretSet
      OCall xsi.CaretShow                               ;Show again after a selection
    .endif
    ;Get the caret line only now, since the deletion may have removed or merged lines
    mov edx, [xsi].CaretLocation.dLineIndex
    .if edx < [xbx].$Obj(Editor).Lines.dCount
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
      mov xdi, xax
      OCall xdi::EditorLine.LineBreak, [xsi].CaretLocation.dCharIndex, [xsi].CaretLocation.dLineIndex, dActionGroup
      .if xax != NULL
        mov [xsi].CaretLocation.dCharIndex, ecx         ;Indentation returned by LineBreak
        inc [xsi].CaretLocation.dLineIndex
        OCall xsi.ScrollCaretInViewBottom               ;The new line may be below the view
        OCall xsi.ScrollCaretInViewLeft                 ;The indentation may be left of it
        OCall xsi.ScrollCaretInViewRight                ;  or right of it
        OCall xsi.CaretSet
        OCall xbx::Editor.ManageEditCmds
        inc dNeedRedrawing
      .endif
    .endif

  .elseif wParam == 'B' && dControlKeyPressed != FALSE
    OCall xsi.ModeToggle, EDF_BLOCK_MODE                ;Toggle BLK mode

  .endif

  .if dNeedRedrawing != 0
    mov xax, [xsi].pOwner
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  .endif
  mov eax, dReturnValue
MethodEnd

; ==================================================================================================
;    Multiple text insertion cursors
; ==================================================================================================
; The caret (CaretLocation) is the primary cursor. <ALT>+Click adds the previous caret location
; as an additional cursor (pCursors, dCursorCount). <ALT>+<UP>/<DOWN> adds a cursor on the next
; line in the same column, or removes the last one when going back. The arrow keys (without
; <SHIFT>) move only the caret and keep the cursors. Typing, <BACKSPACE>, <DELETE>, <TAB> and
; Paste act at all cursors as one undo step. <ESC>, any other key, a click without <ALT> or an
; edit that is not done by EditorView.MultiEdit removes the additional cursors.

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CursorsAlloc
; Purpose:    Allocate the memory for the additional cursors if not already done.
; Arguments:  None.
; Return:     xax -> LOCATION array or NULL if failed.

Method EditorView.CursorsAlloc, uses xsi
  SetObject xsi
  mov xax, [xsi].pCursors
  .if xax == NULL
    MemAlloc MC_MAX*sizeof(LOCATION)
    mov [xsi].pCursors, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CursorsReset
; Purpose:    Remove all additional cursors.
; Arguments:  None.
; Return:     eax = TRUE if cursors were removed (the View must be redrawn), otherwise FALSE.

Method EditorView.CursorsReset, uses xsi
  SetObject xsi
  xor eax, eax
  .if [xsi].dCursorCount != 0
    mov [xsi].dCursorCount, 0
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CursorToggle
; Purpose:    Called after an <ALT>+Click has moved the caret. If an additional cursor was clicked,
;             it is removed and the caret returns to its previous location, otherwise the previous
;             caret location becomes an additional cursor.
; Arguments:  Arg1: -> Caret LOCATION before the click.
; Return:     Nothing.

Method EditorView.CursorToggle, uses xbx xdi xsi, pOldLoc:PLOCATION
  local dIndex:DWORD

  SetObject xsi
  mov xbx, pOldLoc
  mov eax, [xbx].LOCATION.dLineIndex
  mov edx, [xbx].LOCATION.dCharIndex
  .if eax == [xsi].CaretLocation.dLineIndex && edx == [xsi].CaretLocation.dCharIndex
    ExitMethod                                          ;Clicked on the caret
  .endif
  OCall xsi.CursorsAlloc
  .if xax == NULL
    ExitMethod
  .endif

  ;Search the clicked location in the additional cursors
  mov xdi, xax
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dCursorCount
    mov eax, [xdi].LOCATION.dLineIndex
    mov edx, [xdi].LOCATION.dCharIndex
    .if eax == [xsi].CaretLocation.dLineIndex && edx == [xsi].CaretLocation.dCharIndex
      ;Found => remove it (the last one takes its place) and restore the caret
      dec [xsi].dCursorCount
      mov eax, [xsi].dCursorCount
      mov xcx, [xsi].pCursors
      mov edx, [xcx + sizeof(LOCATION)*xax].LOCATION.dLineIndex
      mov [xdi].LOCATION.dLineIndex, edx
      mov edx, [xcx + sizeof(LOCATION)*xax].LOCATION.dCharIndex
      mov [xdi].LOCATION.dCharIndex, edx
      m2m [xsi].CaretLocation.dLineIndex, [xbx].LOCATION.dLineIndex, eax
      m2m [xsi].CaretLocation.dCharIndex, [xbx].LOCATION.dCharIndex, eax
      ExitMethod
    .endif
    add xdi, sizeof(LOCATION)
    inc dIndex
  .endw

  ;Not found => add the previous caret location
  mov eax, [xsi].dCursorCount
  .if eax < MC_MAX
    mov xcx, [xsi].pCursors
    mov edx, [xbx].LOCATION.dLineIndex
    mov [xcx + sizeof(LOCATION)*xax].LOCATION.dLineIndex, edx
    mov edx, [xbx].LOCATION.dCharIndex
    mov [xcx + sizeof(LOCATION)*xax].LOCATION.dCharIndex, edx
    inc [xsi].dCursorCount
  .else
    ;No more room => keep the caret where it was
    m2m [xsi].CaretLocation.dLineIndex, [xbx].LOCATION.dLineIndex, eax
    m2m [xsi].CaretLocation.dCharIndex, [xbx].LOCATION.dCharIndex, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CursorsColumn
; Purpose:    <ALT>+Drag: set a text insertion cursor on each line from the anchor line to the mouse
;             line at the mouse column. The caret is placed on the mouse line. The cursors that
;             existed before the drag (dAltBaseCount) are kept; the column is rebuilt behind them
;             each time the mouse moves to another line.
; Arguments:  Arg1: -> Mouse position in client coordinates.
; Return:     Nothing.

Method EditorView.CursorsColumn, uses xbx xdi xsi, pClientPos:PPOINT
  local Index:POINT, dCurLine:DWORD, dColumn:DWORD, dLine:DWORD, dLimit:DWORD
  local dChar:DWORD, dSkip:DWORD

  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  ;In BLK mode the cursors can be placed behind the line end (like the caret)
  mov dLimit, FALSE
  .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
    mov dLimit, TRUE
  .endif

  ;Mouse line and column
  ;Limit the position to the shown text. The auto scroll brings in the rest.
  OCall xsi.ClientPos2TextIndex, addr Index, pClientPos ;Indices can be negative!
  .if SDWORD ptr Index.y < 0
    mov Index.y, 0                                      ;Above the View => first visible line
  .endif
  mov eax, [xsi].dLineMaxFullVis
  .if eax != 0
    dec eax
    .if SDWORD ptr Index.y > SDWORD ptr eax
      mov Index.y, eax                                  ;Below the View => last visible line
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
  mov dCurLine, edx                                     ;Line or last valid line
  mov eax, [xsi].FirstVisChar.dCharIndex                ;First visible column
  add eax, Index.x
  .if [xsi].pWrapTab != NULL
    invoke EvWrapColumn, xsi, Index.y, Index.x          ;The cursors stay on text lines
  .endif
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov dColumn, eax

  ;Changed?
  mov eax, dCurLine
  .if eax == [xsi].dAltLastLine
    mov eax, dColumn
    .if eax == [xsi].dAltLastCol
      ExitMethod
    .endif
  .endif
  m2m [xsi].dAltLastLine, dCurLine, eax
  m2m [xsi].dAltLastCol, dColumn, eax

  ;As long as the mouse stays on the anchor line, it is a normal <ALT>+Click
  .ifBitClr [xsi].dFlags, EVF_ALT_DRAGGING
    mov eax, dCurLine
    .if eax == [xsi].dAltAnchorLine
      ExitMethod
    .endif
    BitSet [xsi].dFlags, EVF_ALT_DRAGGING
  .endif

  OCall xsi.CursorsAlloc
  .if xax == NULL
    ExitMethod
  .endif

  ;One cursor on each visible line from the anchor line up to the line before the mouse line
  m2m [xsi].dCursorCount, [xsi].dAltBaseCount, eax      ;Keep the cursors from before the drag
  m2m dLine, [xsi].dAltAnchorLine, eax
  .while TRUE
    mov eax, dLine
    .break .if eax == dCurLine
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLine
    .if xax != NULL
      mov xdi, xax
      .ifBitClr [xdi].$Obj(EditorLine).dFlags, ELF_HIDDEN
        OCall xdi::EditorLine.Col2Index, dColumn, dLimit  ;Limited to the line length (not BLK)
        ;Skip it if a kept cursor is already there
        mov dChar, eax
        mov dSkip, FALSE
        mov ecx, [xsi].dAltBaseCount
        mov xdx, [xsi].pCursors
        .while ecx != 0
          mov eax, dLine
          .if [xdx].LOCATION.dLineIndex == eax
            mov eax, dChar
            .if [xdx].LOCATION.dCharIndex == eax
              mov dSkip, TRUE
              .break
            .endif
          .endif
          add xdx, sizeof(LOCATION)
          dec ecx
        .endw
        mov eax, dChar
        mov ecx, [xsi].dCursorCount
        .if ecx < MC_MAX && dSkip == FALSE
          mov xdx, [xsi].pCursors
          mov [xdx + sizeof(LOCATION)*xcx].LOCATION.dCharIndex, eax
          mov eax, dLine
          mov [xdx + sizeof(LOCATION)*xcx].LOCATION.dLineIndex, eax
          inc [xsi].dCursorCount
        .endif
      .endif
    .endif
    mov eax, dLine
    .if eax < dCurLine
      inc dLine
    .else
      dec dLine
    .endif
  .endw

  ;Caret on the mouse line
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dCurLine
  .if xax != NULL
    mov xdi, xax
    OCall xdi::EditorLine.Col2Index, dColumn, dLimit
    mov [xsi].CaretLocation.dCharIndex, eax
    m2m [xsi].CaretLocation.dLineIndex, dCurLine, eax
  .endif
  mov [xsi].dLockedCharIndex, -1
  OCall xsi.SelectBeginAtCaretLocation
  invoke RedrawWindow, [xsi].hWnd, addr [xsi].TextRect, 0, RDW_INVALIDATE
  OCall xsi.CaretSet
  OCall xsi.CaretShow
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.CursorsKeyStep
; Purpose:    <ALT>+<UP>/<DOWN>: extend the column of text insertion cursors by one line.
;             Moving away from the line where the sequence started, the caret location becomes an
;             additional cursor and the caret moves to the next visible line. Moving back towards
;             that line removes the last added cursor again.
;             The column (TABs expanded) of the first step is kept, so a short line does not move
;             the following cursors to the left.
; Arguments:  Arg1: TRUE = down, FALSE = up.
; Return:     Nothing.

Method EditorView.CursorsKeyStep, uses xbx xdi xsi, dDown:DWORD
  local OldLoc:LOCATION, dExtend:DWORD, dIndex:DWORD, dNeedRedrawing:DWORD

  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  mov dNeedRedrawing, 0

  ;Continue the previous sequence only if nothing changed in between
  mov eax, [xsi].CaretLocation.dLineIndex
  mov edx, [xsi].CaretLocation.dCharIndex
  mov ecx, [xsi].dCursorCount
  .if [xsi].dAltKeyCol == -1 || eax != [xsi].dAltKeyLine || edx != [xsi].dAltKeyChar || \
      ecx != [xsi].dAltKeyCount
    ;New sequence: anchor = caret line, column = caret column
    m2m [xsi].dAltKeyAnchor, [xsi].CaretLocation.dLineIndex, eax
    OCall xsi.CaretColumn
    mov [xsi].dAltKeyCol, eax
  .endif

  OCall xsi.CursorsAlloc
  .if xax == NULL
    ExitMethod
  .endif

  m2m OldLoc.dLineIndex, [xsi].CaretLocation.dLineIndex, eax
  m2m OldLoc.dCharIndex, [xsi].CaretLocation.dCharIndex, eax

  ;Away from the anchor line (or on it) => extend, otherwise => shrink
  mov dExtend, FALSE
  mov eax, OldLoc.dLineIndex
  .if dDown != FALSE
    .if eax >= [xsi].dAltKeyAnchor
      mov dExtend, TRUE
    .endif
  .else
    .if eax <= [xsi].dAltKeyAnchor
      mov dExtend, TRUE
    .endif
  .endif

  ;Extending needs room for one more cursor
  .if dExtend != FALSE && [xsi].dCursorCount >= MC_MAX
    ExitMethod
  .endif

  ;Move the caret to the next visible line at the kept column (scrolls if needed)
  OCall xbx::Editor.SelectionResetAll
  add dNeedRedrawing, eax
  m2m [xsi].dLockedCharIndex, [xsi].dAltKeyCol, eax
  .if [xsi].pWrapTab != NULL
    invoke EvWrapLineStep, xsi, dDown                   ;Word wrap: by text lines
  .elseif dDown != FALSE
    OCall xsi.CaretMoveDown, 1
  .else
    OCall xsi.CaretMoveUp, 1
  .endif
  add dNeedRedrawing, eax
  mov eax, [xsi].CaretLocation.dLineIndex
  .if eax == OldLoc.dLineIndex
    ;First or last line reached: nothing to do
    m2m [xsi].CaretLocation.dCharIndex, OldLoc.dCharIndex, eax
    jmp @@Show
  .endif

  ;Search an additional cursor on the new caret line
  mov xdi, [xsi].pCursors
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dCursorCount
    mov eax, [xdi].LOCATION.dLineIndex
    .if eax == [xsi].CaretLocation.dLineIndex
      mov edx, [xdi].LOCATION.dCharIndex
      .if dExtend == FALSE
        ;Shrink: the caret takes the place of the last added cursor
        mov [xsi].CaretLocation.dCharIndex, edx
      .endif
      ;Remove it (the last one takes its place). Extending: only if it lies under the caret.
      .if dExtend == FALSE || edx == [xsi].CaretLocation.dCharIndex
        dec [xsi].dCursorCount
        mov eax, [xsi].dCursorCount
        mov xcx, [xsi].pCursors
        mov edx, [xcx + sizeof(LOCATION)*xax].LOCATION.dLineIndex
        mov [xdi].LOCATION.dLineIndex, edx
        mov edx, [xcx + sizeof(LOCATION)*xax].LOCATION.dCharIndex
        mov [xdi].LOCATION.dCharIndex, edx
        .break
      .endif
    .endif
    add xdi, sizeof(LOCATION)
    inc dIndex
  .endw

  .if dExtend != FALSE
    ;The previous caret location becomes an additional cursor
    mov eax, [xsi].dCursorCount
    mov xcx, [xsi].pCursors
    mov edx, OldLoc.dLineIndex
    mov [xcx + sizeof(LOCATION)*xax].LOCATION.dLineIndex, edx
    mov edx, OldLoc.dCharIndex
    mov [xcx + sizeof(LOCATION)*xax].LOCATION.dCharIndex, edx
    inc [xsi].dCursorCount
  .endif
  inc dNeedRedrawing

@@Show:
  ;Remember the state to recognize the next step of this sequence
  m2m [xsi].dAltKeyLine, [xsi].CaretLocation.dLineIndex, eax
  m2m [xsi].dAltKeyChar, [xsi].CaretLocation.dCharIndex, eax
  m2m [xsi].dAltKeyCount, [xsi].dCursorCount, eax
  m2m [xsi].dLockedCharIndex, [xsi].dAltKeyCol, eax
  .if [xsi].pWrapTab != NULL
    mov [xsi].dLockedCharIndex, -1                      ;<UP>/<DOWN> need a column of the row
  .endif

  OCall xsi.ScrollCaretInViewLeft
  add dNeedRedrawing, eax
  OCall xsi.ScrollCaretInViewRight
  add dNeedRedrawing, eax
  OCall xsi.SelectBeginAtCaretLocation
  .if dNeedRedrawing != 0
    invoke RedrawWindow, [xsi].hWnd, addr [xsi].TextRect, 0, RDW_INVALIDATE
  .endif
  OCall xsi.CaretSet
  OCall xsi.CaretShow
  OCall xbx::Editor.ManageEditCmds
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  MCursorSort
; Purpose:    Sort MCURSOR entries by line and char index (insertion sort, few entries).
; Arguments:  Arg1: -> MCURSOR array.
;             Arg2: Number of entries.
; Return:     Nothing.

MCursorSort proc uses xbx xdi xsi pList:POINTER, dCount:DWORD
  local dKeyLine:DWORD, dKeyChar:DWORD, dKeyPrimary:DWORD

  mov ebx, 1
  .while ebx < dCount
    mov eax, ebx
    imul eax, sizeof(MCURSOR)
    mov xsi, pList
    add xsi, xax                                        ;xsi -> entry to insert
    m2m dKeyLine, [xsi].MCURSOR.Loc.dLineIndex, eax
    m2m dKeyChar, [xsi].MCURSOR.Loc.dCharIndex, eax
    m2m dKeyPrimary, [xsi].MCURSOR.dPrimary, eax
    mov xdi, xsi
    .while xdi > pList
      mov xdx, xdi
      sub xdx, sizeof(MCURSOR)                          ;xdx -> previous entry
      mov eax, [xdx].MCURSOR.Loc.dLineIndex
      mov ecx, [xdx].MCURSOR.Loc.dCharIndex
      .break .if eax < dKeyLine
      .if eax == dKeyLine
        .break .if ecx <= dKeyChar
      .endif
      mov [xdi].MCURSOR.Loc.dLineIndex, eax             ;Move the previous entry up
      mov [xdi].MCURSOR.Loc.dCharIndex, ecx
      mov eax, [xdx].MCURSOR.dPrimary
      mov [xdi].MCURSOR.dPrimary, eax
      mov xdi, xdx
    .endw
    m2m [xdi].MCURSOR.Loc.dLineIndex, dKeyLine, eax
    m2m [xdi].MCURSOR.Loc.dCharIndex, dKeyChar, eax
    m2m [xdi].MCURSOR.dPrimary, dKeyPrimary, eax
    inc ebx
  .endw
  ret
MCursorSort endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MCursorDedupe
; Purpose:    Merge equal entries of a sorted MCURSOR array. The primary flag is kept.
; Arguments:  Arg1: -> MCURSOR array.
;             Arg2: Number of entries.
; Return:     eax = New number of entries.

MCursorDedupe proc uses xbx xdi xsi pList:POINTER, dCount:DWORD
  local dNewCount:DWORD

  xor eax, eax
  .if dCount != 0
    mov xdi, pList                                      ;xdi -> last kept entry
    mov xsi, xdi
    add xsi, sizeof(MCURSOR)                            ;xsi -> entry to check
    mov ebx, dCount
    dec ebx
    mov dNewCount, 1
    .while ebx != 0
      mov eax, [xsi].MCURSOR.Loc.dLineIndex
      mov ecx, [xsi].MCURSOR.Loc.dCharIndex
      .if eax == [xdi].MCURSOR.Loc.dLineIndex && ecx == [xdi].MCURSOR.Loc.dCharIndex
        mov eax, [xsi].MCURSOR.dPrimary
        or [xdi].MCURSOR.dPrimary, eax
      .else
        add xdi, sizeof(MCURSOR)
        mov [xdi].MCURSOR.Loc.dLineIndex, eax
        mov [xdi].MCURSOR.Loc.dCharIndex, ecx
        mov eax, [xsi].MCURSOR.dPrimary
        mov [xdi].MCURSOR.dPrimary, eax
        inc dNewCount
      .endif
      add xsi, sizeof(MCURSOR)
      dec ebx
    .endw
    mov eax, dNewCount
  .endif
  ret
MCursorDedupe endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EdvTabBlanks
; Purpose:    Number of blanks from a column to the next TAB stop (multiple of the TAB width).
; Arguments:  Arg1: -> EditorResources (TAB width).
;             Arg2: Column (TABs expanded, 0-based).
; Return:     eax = Number of blanks (1 .. TAB width, at most EDV_BLANKS_MAX).

EDV_BLANKS_MAX      equ   64

.const
EdvBlanks           CHR       EDV_BLANKS_MAX dup (SPC)  ;Blanks inserted by <TAB>
.code

EdvTabBlanks proc pResources:POINTER, dColumn:DWORD
  mov ecx, DefaultTabWidth
  mov xax, pResources
  .if xax != NULL
    mov ecx, [xax].$Obj(EditorResources).dTabWidth
  .endif
  .if ecx == 0
    mov ecx, 1
  .elseif ecx > EDV_BLANKS_MAX
    mov ecx, EDV_BLANKS_MAX
  .endif
  mov eax, dColumn
  xor edx, edx
  div ecx                                               ;edx = column mod TAB width
  mov eax, ecx
  sub eax, edx
  ret
EdvTabBlanks endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.MultiEdit
; Purpose:    Perform an edit operation at the caret and all additional cursors as one undo step.
; Arguments:  Arg1: Operation MCO_xxx.
;             Arg2: -> Chars to insert (MCO_INSERT) or text with one line per cursor (MCO_LINES).
;             Arg3: Number of chars to insert (MCO_INSERT).
; Return:     eax = TRUE if done.
;                   FALSE if not possible (selection). The additional cursors are removed.
;                   -1 if the number of text lines does not match the number of cursors (MCO_LINES).

Method EditorView.MultiEdit, uses xbx xdi xsi, dOperation:DWORD, pText:POINTER, dTextLen:DWORD
  local pList:POINTER, dCount:DWORD, dIndex:DWORD, dActionGroup:DWORD, dRetValue:DWORD
  local pLine:$ObjPtr(EditorLine), dLineIndex:DWORD, dCharIndex:DWORD, dPos:DWORD
  local dLength:DWORD, pChars:POINTER, dReplace:DWORD, sdAcc:SDWORD, dCurLine:DWORD
  local pPos:POINTER, dPad:DWORD, dPadLen:DWORD

  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  mov dRetValue, FALSE

  ;Not with a selection
  .if [xbx].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \
      [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
    jmp @@Reset
  .endif
  .if [xsi].pCursors == NULL
    jmp @@Reset
  .endif

  MemAlloc (MC_MAX+1)*sizeof(MCURSOR)
  .if xax == NULL
    jmp @@Reset
  .endif
  mov pList, xax

  ;Collect the caret and the additional cursors
  mov xdi, xax
  m2m [xdi].MCURSOR.Loc.dLineIndex, [xsi].CaretLocation.dLineIndex, eax
  m2m [xdi].MCURSOR.Loc.dCharIndex, [xsi].CaretLocation.dCharIndex, eax
  mov [xdi].MCURSOR.dPrimary, TRUE
  mov dCount, 1
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dCursorCount
    add xdi, sizeof(MCURSOR)
    mov xcx, [xsi].pCursors
    mov edx, [xcx + sizeof(LOCATION)*xax].LOCATION.dLineIndex
    mov [xdi].MCURSOR.Loc.dLineIndex, edx
    mov edx, [xcx + sizeof(LOCATION)*xax].LOCATION.dCharIndex
    mov [xdi].MCURSOR.Loc.dCharIndex, edx
    mov [xdi].MCURSOR.dPrimary, FALSE
    inc dCount
    inc dIndex
  .endw

  ;Keep the locations inside the text
  mov xdi, pList
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    mov eax, [xbx].$Obj(Editor).Lines.dCount
    dec eax
    .if [xdi].MCURSOR.Loc.dLineIndex > eax
      mov [xdi].MCURSOR.Loc.dLineIndex, eax
    .endif
    m2m dLineIndex, [xdi].MCURSOR.Loc.dLineIndex, eax
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
    .if xax != NULL
      mov ecx, [xax].$Obj(EditorLine).dLength
      .if [xdi].MCURSOR.Loc.dCharIndex > ecx
        ;In BLK mode, cursors behind the line end stay there when text is inserted.
        ;  The line is filled with blanks up to the cursor (see below).
        .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
          .if dOperation == MCO_INSERT || dOperation == MCO_LINES || dOperation == MCO_TAB
            jmp @@NextClamp
          .endif
        .endif
        mov [xdi].MCURSOR.Loc.dCharIndex, ecx
      .endif
    .endif
@@NextClamp:
    add xdi, sizeof(MCURSOR)
    inc dIndex
  .endw

  invoke MCursorSort, pList, dCount
  invoke MCursorDedupe, pList, dCount
  mov dCount, eax

  ;Assign the text to each cursor
  mov xdi, pList
  mov dIndex, 0
  mov dCurLine, -1
  mov sdAcc, 0
  m2m pPos, pText, xax
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    .if dOperation == MCO_LINES
      mov xdx, pPos
      movzx eax, CHR ptr [xdx]
      .if eax == 0
        mov dRetValue, -1                               ;Less lines than cursors
        jmp @@Free
      .endif
      mov [xdi].MCURSOR.pText, xdx
      xor ecx, ecx
      .while TRUE
        movzx eax, CHR ptr [xdx + sizeof(CHR)*xcx]
        .break .if eax == 0 || eax == CR || eax == LF
        inc ecx
      .endw
      mov [xdi].MCURSOR.dTextLen, ecx
      lea xdx, [xdx + sizeof(CHR)*xcx]                  ;xdx -> line end
      .if eax == CR
        add xdx, sizeof(CHR)
        .if CHR ptr [xdx] == LF
          add xdx, sizeof(CHR)                          ;CRLF
        .endif
      .elseif eax == LF
        add xdx, sizeof(CHR)
      .endif
      mov pPos, xdx
    .elseif dOperation == MCO_TAB
      ;Blanks up to the next TAB stop. The blanks of the cursors left of it on the same line
      ;  are added to its column (the list is sorted).
      mov eax, [xdi].MCURSOR.Loc.dLineIndex
      .if eax != dCurLine
        mov dCurLine, eax
        mov sdAcc, 0
      .endif
      invoke HorzIndex2Pos, xbx, [xdi].MCURSOR.Loc.dCharIndex, [xdi].MCURSOR.Loc.dLineIndex
      add eax, sdAcc
      mov dPos, eax                                     ;Column after the blanks of the cursors left of it
      invoke EdvTabBlanks, [xsi].pResources, dPos
      mov [xdi].MCURSOR.dTextLen, eax
      add sdAcc, eax
      lea xax, EdvBlanks
      mov [xdi].MCURSOR.pText, xax
    .else
      m2m [xdi].MCURSOR.pText, pText, xax
      m2m [xdi].MCURSOR.dTextLen, dTextLen, eax
    .endif
    add xdi, sizeof(MCURSOR)
    inc dIndex
  .endw
  .if dOperation == MCO_LINES
    mov xdx, pPos
    .if CHR ptr [xdx] != 0
      mov dRetValue, -1                                 ;More lines than cursors
      jmp @@Free
    .endif
  .endif

  ;One undo group for all cursors. CreateSelAction removes the additional cursors of all Views,
  ;the current ones are in pList and are restored below.
  mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
  OCall xbx::Editor.CreateSelAction, dActionGroup

  ;Edit from the last to the first cursor, so that the indices of the previous ones stay valid
  m2m dIndex, dCount, eax
  .while dIndex != 0
    dec dIndex
    mov eax, dIndex
    imul eax, sizeof(MCURSOR)
    mov xdi, pList
    add xdi, xax                                        ;xdi -> MCURSOR
    mov [xdi].MCURSOR.sdOwn, 0
    mov [xdi].MCURSOR.sdShift, 0
    m2m dLineIndex, [xdi].MCURSOR.Loc.dLineIndex, eax
    m2m dCharIndex, [xdi].MCURSOR.Loc.dCharIndex, eax
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
    .continue .if xax == NULL
    mov pLine, xax
    m2m dLength, [xax].$Obj(EditorLine).dLength, ecx

    .if dOperation == MCO_BACK
      .if dCharIndex != 0
        mov eax, dCharIndex
        dec eax
        mov dPos, eax
        OCall pLine::EditorLine.CharDelete, dPos, 1, dLineIndex, dActionGroup
        .if eax != 0
          mov [xdi].MCURSOR.sdOwn, -1
          mov [xdi].MCURSOR.sdShift, -1
        .endif
      .endif

    .elseif dOperation == MCO_DELETE
      mov eax, dCharIndex
      .if eax < dLength
        OCall pLine::EditorLine.CharDelete, dCharIndex, 1, dLineIndex, dActionGroup
        .if eax != 0
          mov [xdi].MCURSOR.sdShift, -1
        .endif
      .endif

    .else                                               ;MCO_INSERT, MCO_LINES, MCO_TAB
      m2m dPos, [xdi].MCURSOR.dTextLen, eax
      .if eax != 0
        ;BLK mode: cursor behind the line end => fill the line with blanks up to the cursor
        mov eax, dCharIndex
        .if eax > dLength
          sub eax, dLength
          mov dPad, eax
          .while dPad != 0
            mov eax, dPad
            .if eax > EDV_BLANKS_MAX
              mov eax, EDV_BLANKS_MAX
            .endif
            sub dPad, eax
            mov dPadLen, eax
            OCall pLine::EditorLine.CharInsert, dLength, dPadLen, offset EdvBlanks, dLineIndex, dActionGroup
            .break .if eax == 0
            mov xax, pLine
            m2m dLength, [xax].$Obj(EditorLine).dLength, ecx
          .endw
        .endif
        m2m pChars, [xdi].MCURSOR.pText, xax
        mov dReplace, FALSE
        .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_OVERWRITE_MODE
          mov eax, dCharIndex
          add eax, dPos
          .if eax <= dLength
            mov dReplace, TRUE                          ;Overwrite inside the line
          .endif
        .endif
        .if dReplace != FALSE
          OCall pLine::EditorLine.CharReplace, dCharIndex, dPos, pChars, dLineIndex, dActionGroup
          .if eax != 0
            m2m [xdi].MCURSOR.sdOwn, dPos, eax
          .endif
        .else
          OCall pLine::EditorLine.CharInsert, dCharIndex, dPos, pChars, dLineIndex, dActionGroup
          .if eax != 0
            m2m [xdi].MCURSOR.sdOwn, dPos, eax
            m2m [xdi].MCURSOR.sdShift, dPos, eax
          .endif
        .endif
      .endif
    .endif
  .endw

  ;New cursor locations: own change + changes of the previous cursors on the same line
  mov sdAcc, 0
  mov dCurLine, -1
  mov xdi, pList
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    mov eax, [xdi].MCURSOR.Loc.dLineIndex
    .if eax != dCurLine
      mov dCurLine, eax
      mov sdAcc, 0
    .endif
    mov eax, [xdi].MCURSOR.Loc.dCharIndex
    add eax, sdAcc
    add eax, [xdi].MCURSOR.sdOwn
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov [xdi].MCURSOR.Loc.dCharIndex, eax
    mov eax, [xdi].MCURSOR.sdShift
    add sdAcc, eax
    add xdi, sizeof(MCURSOR)
    inc dIndex
  .endw
  invoke MCursorDedupe, pList, dCount                   ;Cursors may have merged
  mov dCount, eax

  ;Write back the caret and the additional cursors
  mov [xsi].dCursorCount, 0
  mov xdi, pList
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    .if [xdi].MCURSOR.dPrimary != FALSE
      m2m [xsi].CaretLocation.dLineIndex, [xdi].MCURSOR.Loc.dLineIndex, eax
      m2m [xsi].CaretLocation.dCharIndex, [xdi].MCURSOR.Loc.dCharIndex, eax
    .else
      mov eax, [xsi].dCursorCount
      .if eax < MC_MAX
        mov xcx, [xsi].pCursors
        mov edx, [xdi].MCURSOR.Loc.dLineIndex
        mov [xcx + sizeof(LOCATION)*xax].LOCATION.dLineIndex, edx
        mov edx, [xdi].MCURSOR.Loc.dCharIndex
        mov [xcx + sizeof(LOCATION)*xax].LOCATION.dCharIndex, edx
        inc [xsi].dCursorCount
      .endif
    .endif
    add xdi, sizeof(MCURSOR)
    inc dIndex
  .endw

  mov [xsi].dLockedCharIndex, -1
  OCall xsi.CaretSet
  .if dOperation == MCO_BACK
    OCall xsi.ScrollCaretInViewLeft
  .else
    OCall xsi.ScrollCaretInViewRight
  .endif
  OCall xsi.CaretSet
  OCall xsi.SelectBeginAtCaretLocation
  OCall xbx::Editor.ManageEditCmds
  mov xax, [xsi].pOwner
  invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  mov dRetValue, TRUE

@@Free:
  MemFree pList
  mov eax, dRetValue
  ExitMethod

@@Reset:
  OCall xsi.CursorsReset
  .if eax != FALSE
    mov xax, [xsi].pOwner
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.MultiPaste
; Purpose:    Paste the clipboard text at the caret and all additional cursors.
;             Text without line break: inserted at each cursor.
;             Text with as many lines as cursors: line n is inserted at cursor n.
; Arguments:  None.
; Return:     eax = TRUE if done, otherwise FALSE. In this case the additional cursors are removed
;                   and a normal paste can be performed.

Method EditorView.MultiPaste, uses xbx xdi xsi
  local hClipData:HANDLE, pText:POINTER, dRetValue:DWORD, dLength:DWORD, dOperation:DWORD

  SetObject xsi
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
          mov pText, xax
          ;Check for a line break
          mov xdi, xax
          mov dOperation, MCO_INSERT
          xor ecx, ecx
          .while TRUE
            movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx]
            .break .if eax == 0
            .if eax == CR || eax == LF
              mov dOperation, MCO_LINES
              .break
            .endif
            inc ecx
          .endw
          mov dLength, ecx
          OCall xsi.MultiEdit, dOperation, pText, dLength
          .if eax == TRUE
            mov dRetValue, TRUE
          .endif
          invoke GlobalUnlock, hClipData
        .endif
      .endif
      invoke CloseClipboard
    .endif
  .endif
  .if dRetValue == FALSE
    OCall xsi.CursorsReset
    .if eax != FALSE
      mov xax, [xsi].pOwner
      invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
    .endif
  .endif
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnKeyUp
; Purpose:    Event procedure for WM_KEYUP message.
;             Releasing <CTRL> restores the mouse cursor over a URI.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == VK_CONTROL
    invoke EvUriCursorUpdate, xsi
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_KEYUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message.
;             <ALT>+<UP>/<DOWN> (without <CTRL>/<SHIFT>) adds or removes text insertion cursors.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dDown:DWORD

  SetObject xsi
  .if wParam == VK_UP || wParam == VK_DOWN
    invoke GetKeyState, VK_MENU
    .ifBitSet eax, BIT15
      invoke GetKeyState, VK_CONTROL
      .ifBitClr eax, BIT15
        invoke GetKeyState, VK_SHIFT
        .ifBitClr eax, BIT15
          BitSet [xsi].dFlags, EVF_ALT_CLICK              ;Releasing <ALT> must not activate the menu
          mov dDown, FALSE
          .if wParam == VK_DOWN
            mov dDown, TRUE
          .endif
          OCall xsi.CursorsKeyStep, dDown
          xor eax, eax
          ExitMethod
        .endif
      .endif
    .endif
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYDOWN, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnSysKeyUp
; Purpose:    Event procedure for WM_SYSKEYUP message.
;             Releasing <ALT> after an <ALT>+Click must not activate the menu bar.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method EditorView.OnSysKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == VK_MENU
    .ifBitSet [xsi].dFlags, EVF_ALT_CLICK
      BitClr [xsi].dFlags, EVF_ALT_CLICK
      xor eax, eax
      ExitMethod
    .endif
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SbLoadText
; Purpose:    Load a status bar text resource in the current language.
; Arguments:  Arg1: -> Editor.
;             Arg2: String resource offset (added to Application.dLangID).
;             Arg3: -> Buffer.
;             Arg4: Buffer size in chars.
; Return:     Nothing.

SbLoadText proc pEditor:POINTER, dOffset:DWORD, pBuffer:POINTER, dChars:DWORD
  local dID:DWORD

  mov xax, pEditor
  mov xax, [xax].$Obj(Editor).pOwner                    ;xax -> ClientWnd
  mov xax, [xax].$Obj(ClientWnd).pOwner                 ;xax -> Application
  mov eax, [xax].$Obj(Application).dLangID
  add eax, dOffset
  mov dID, eax
  invoke LoadString, hInstance, dID, pBuffer, dChars
  .if eax == 0
    mov xcx, pBuffer
    m2z CHR ptr [xcx]                                   ;Not found => empty string
  .endif
  ret
SbLoadText endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.StatusInfoUpdate
; Purpose:    Show the caret position (part 1), the line count (part 2) and the selection (part 3)
;             on the status bar.
;             Lines and columns are 1-based, columns with expanded TABs.
; Arguments:  Arg1: TRUE to update even if the View has not the focus or nothing changed.
; Return:     Nothing.

Method EditorView.StatusInfoUpdate, uses xbx xdi xsi, dForce:DWORD
  local cText[256]:CHR, cWord1[64]:CHR, cWord2[64]:CHR, cWord3[64]:CHR
  local CaretLoc:LOCATION, BegLoc:LOCATION, EndLoc:LOCATION, dHasSel:DWORD
  local dLine:DWORD, dCol:DWORD, dEndLine:DWORD, dEndCol:DWORD
  local dSelLines:DWORD, dSelChars:DWORD, dIndex:DWORD, dLength:DWORD
  local pApp:POINTER, dLineCount:DWORD

  SetObject xsi
  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  .if dForce == FALSE
    invoke GetFocus
    .if xax != [xsi].hWnd
      ExitMethod                                        ;Only the View with the focus
    .endif
  .endif

  ;Current state
  m2m CaretLoc.dLineIndex, [xsi].CaretLocation.dLineIndex, eax
  m2m CaretLoc.dCharIndex, [xsi].CaretLocation.dCharIndex, eax
  mov dHasSel, FALSE
  mov xax, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
  mov xcx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
  .if xax != NULL && xcx != NULL
    mov edx, [xax].LOCATION.dLineIndex
    mov BegLoc.dLineIndex, edx
    mov edx, [xax].LOCATION.dCharIndex
    mov BegLoc.dCharIndex, edx
    mov edx, [xcx].LOCATION.dLineIndex
    mov EndLoc.dLineIndex, edx
    mov edx, [xcx].LOCATION.dCharIndex
    mov EndLoc.dCharIndex, edx
    mov dHasSel, TRUE
  .else
    xor eax, eax
    mov BegLoc.dLineIndex, eax
    mov BegLoc.dCharIndex, eax
    mov EndLoc.dLineIndex, eax
    mov EndLoc.dCharIndex, eax
  .endif

  m2m dLineCount, [xbx].$Obj(Editor).Lines.dCount, eax

  ;Changed since the last update?
  mov eax, dLineCount
  .if dForce == FALSE && [xsi].dStatusValid != FALSE && eax == [xsi].dStatusLines
    mov eax, CaretLoc.dLineIndex
    mov ecx, CaretLoc.dCharIndex
    .if eax == [xsi].StatusCaret.dLineIndex && ecx == [xsi].StatusCaret.dCharIndex
      mov eax, dHasSel
      .if eax == [xsi].dStatusHasSel
        mov eax, BegLoc.dLineIndex
        mov ecx, BegLoc.dCharIndex
        .if eax == [xsi].StatusSelBeg.dLineIndex && ecx == [xsi].StatusSelBeg.dCharIndex
          mov eax, EndLoc.dLineIndex
          mov ecx, EndLoc.dCharIndex
          .if eax == [xsi].StatusSelEnd.dLineIndex && ecx == [xsi].StatusSelEnd.dCharIndex
            ExitMethod                                  ;Nothing changed
          .endif
        .endif
      .endif
    .endif
  .endif
  mov [xsi].dStatusValid, TRUE
  m2m [xsi].dStatusLines, dLineCount, eax
  m2m [xsi].StatusCaret.dLineIndex, CaretLoc.dLineIndex, eax
  m2m [xsi].StatusCaret.dCharIndex, CaretLoc.dCharIndex, eax
  m2m [xsi].dStatusHasSel, dHasSel, eax
  m2m [xsi].StatusSelBeg.dLineIndex, BegLoc.dLineIndex, eax
  m2m [xsi].StatusSelBeg.dCharIndex, BegLoc.dCharIndex, eax
  m2m [xsi].StatusSelEnd.dLineIndex, EndLoc.dLineIndex, eax
  m2m [xsi].StatusSelEnd.dCharIndex, EndLoc.dCharIndex, eax

  mov xax, [xbx].$Obj(Editor).pOwner                    ;xax -> ClientWnd
  mov xax, [xax].$Obj(ClientWnd).pOwner                 ;xax -> Application
  mov pApp, xax

  ;--- Part 1: caret position, e.g. "Ln 12, Col 5"
  invoke HorzIndex2Pos, xbx, CaretLoc.dCharIndex, CaretLoc.dLineIndex
  inc eax
  mov dCol, eax
  mov eax, CaretLoc.dLineIndex
  inc eax
  mov dLine, eax
  invoke SbLoadText, xbx, 140, addr cWord1, lengthof cWord1  ;"Ln"
  invoke SbLoadText, xbx, 141, addr cWord2, lengthof cWord2  ;"Col"
  lea xdi, cText
  WriteF xdi, "吁T 各D, 吁T 各D", addr cWord1, dLine, addr cWord2, dCol
  mov xdi, pApp
  OCall [xdi].$Obj(Application).SBar::AdeStatusbar.SetPartText, 1, addr cText, SBT_SUNKEN

  ;--- Part 2: line count, e.g. "1234 lines"
  .if dLineCount == 1
    mov edx, 145                                        ;"line"
  .else
    mov edx, 146                                        ;"lines"
  .endif
  mov dIndex, edx
  invoke SbLoadText, xbx, dIndex, addr cWord3, lengthof cWord3
  lea xdi, cText
  WriteF xdi, "各D 吁T", dLineCount, addr cWord3
  mov xdi, pApp
  OCall [xdi].$Obj(Application).SBar::AdeStatusbar.SetPartText, 2, addr cText, SBT_SUNKEN

  ;--- Part 3: selection, e.g. "Selection: 3 lines, 45 characters  (12:5 - 14:9)"
  .if dHasSel == FALSE
    mov xdi, pApp
    OCall [xdi].$Obj(Application).SBar::AdeStatusbar.SetPartText, 3, NULL, SBT_SUNKEN
    ExitMethod
  .endif

  ;Keep the locations inside the text (e.g. dCharIndex = -1 for a full line selection)
  mov eax, [xbx].$Obj(Editor).Lines.dCount
  dec eax
  .if BegLoc.dLineIndex > eax
    mov BegLoc.dLineIndex, eax
  .endif
  .if EndLoc.dLineIndex > eax
    mov EndLoc.dLineIndex, eax
  .endif
  .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, BegLoc.dLineIndex
    .if xax != NULL
      mov ecx, [xax].$Obj(EditorLine).dLength
      .if BegLoc.dCharIndex > ecx
        mov BegLoc.dCharIndex, ecx
      .endif
    .endif
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, EndLoc.dLineIndex
    .if xax != NULL
      mov ecx, [xax].$Obj(EditorLine).dLength
      .if EndLoc.dCharIndex > ecx
        mov EndLoc.dCharIndex, ecx
      .endif
    .endif
  .endif

  ;Line count
  mov eax, EndLoc.dLineIndex
  sub eax, BegLoc.dLineIndex
  inc eax
  mov dSelLines, eax

  ;Char count (without line breaks)
  .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
    ;Block: lines x columns
    mov eax, EndLoc.dCharIndex
    sub eax, BegLoc.dCharIndex
    .if SIGN?
      neg eax
    .endif
    mul dSelLines
    mov dSelChars, eax
  .else
    mov eax, BegLoc.dLineIndex
    .if eax == EndLoc.dLineIndex
      mov eax, EndLoc.dCharIndex
      sub eax, BegLoc.dCharIndex
      .if SIGN?
        xor eax, eax
      .endif
      mov dSelChars, eax
    .else
      ;Rest of the first line + middle lines + start of the last line
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, BegLoc.dLineIndex
      xor ecx, ecx
      .if xax != NULL
        mov ecx, [xax].$Obj(EditorLine).dLength
        sub ecx, BegLoc.dCharIndex
      .endif
      mov dSelChars, ecx
      mov eax, BegLoc.dLineIndex
      inc eax
      mov dIndex, eax
      .while TRUE
        mov eax, dIndex
        .break .if eax >= EndLoc.dLineIndex
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
        .if xax != NULL
          mov ecx, [xax].$Obj(EditorLine).dLength
          add dSelChars, ecx
        .endif
        inc dIndex
      .endw
      mov eax, EndLoc.dCharIndex
      add dSelChars, eax
    .endif
  .endif

  ;Begin and end as line:column (1-based)
  invoke HorzIndex2Pos, xbx, BegLoc.dCharIndex, BegLoc.dLineIndex
  inc eax
  mov dCol, eax
  mov eax, BegLoc.dLineIndex
  inc eax
  mov dLine, eax
  invoke HorzIndex2Pos, xbx, EndLoc.dCharIndex, EndLoc.dLineIndex
  inc eax
  mov dEndCol, eax
  mov eax, EndLoc.dLineIndex
  inc eax
  mov dEndLine, eax

  invoke SbLoadText, xbx, 142, addr cWord1, lengthof cWord1  ;"Selection"
  .if dSelLines == 1
    mov edx, 145                                        ;"line"
  .else
    mov edx, 146                                        ;"lines"
  .endif
  mov dIndex, edx
  invoke SbLoadText, xbx, dIndex, addr cWord2, lengthof cWord2
  .if dSelChars == 1
    mov edx, 143                                        ;"character"
  .else
    mov edx, 144                                        ;"characters"
  .endif
  mov dIndex, edx
  invoke SbLoadText, xbx, dIndex, addr cWord3, lengthof cWord3
  lea xdi, cText
  WriteF xdi, "吁T: 各D 吁T, 各D 吁T  (", addr cWord1, dSelLines, addr cWord2, dSelChars, addr cWord3
  WriteF xdi, "各D:各D - 各D:各D)", dLine, dCol, dEndLine, dEndCol
  mov xdi, pApp
  OCall [xdi].$Obj(Application).SBar::AdeStatusbar.SetPartText, 3, addr cText, SBT_SUNKEN
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.ModeToggle
; Purpose:    Switch INS/OVR (<INSERT>) or block mode on/off (<CTRL>+B). Also used by the status
;             panel (click, <CTRL>+click, menu).
; Arguments:  Arg1: EDF_OVERWRITE_MODE or EDF_BLOCK_MODE.
; Return:     Nothing.

Method EditorView.ModeToggle, uses xbx xsi, dMode:DWORD
  SetObject xsi
  mov xbx, [xsi].pEditor
  .if dMode == EDF_BLOCK_MODE
    OCall xbx::Editor.SelectionResetAll
    BitToggle [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      OCall xsi.CaretAdjustHorz, [xsi].CaretLocation.dLineIndex
      mov [xsi].CaretLocation.dCharIndex, eax           ;Back to a real text position
    .endif
    .if dAdeWordWrap != FALSE
      invoke EvWrapModeChanged, xbx                     ;The block mode is not wrapped
    .endif
  .else
    BitToggle [xbx].$Obj(Editor).dFlags, EDF_OVERWRITE_MODE
  .endif
  OCall xsi.CaretDestroy                                ;Caret shape follows the mode
  OCall xsi.CaretNew
  OCall xsi.CaretSet
  OCall xsi.CaretShow
  OCall xsi.UpdateStatusPanel
  mov xax, [xsi].pOwner                                 ;Cursors and selection change their look
  invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
MethodEnd
