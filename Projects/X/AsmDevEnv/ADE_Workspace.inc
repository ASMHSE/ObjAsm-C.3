; ==================================================================================================
; Title:      ADE_Workspace.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
;             Workspace: the complete state of the application in a .adewsp stream file.
; Notes:      - Workspace menu: Load workspace..., Save workspace, Save workspace as..., Close workspace
;               "Save" asks for a name if the workspace was not saved or loaded before.
;             - On exit, a workspace that has a name (saved or loaded before) is saved automatically
;               if it changed. "Close workspace" does the same and closes the solution and the files.
;             - A workspace without a name is asked for only if a solution is open. With loose files
;               only, nothing is asked; "Save workspace" is still available.
;             - The Undo/Redo history is stored in a separate file (.adeudo, ADE_Undo.inc).
;             - Changes are detected with a hash of the stream (WspHashStream): the state is stored
;               into the hash stream and compared with the hash taken when the workspace was saved
;               or loaded. "Save workspace" is grayed when nothing changed.
;               Nothing is loaded automatically.
;             - The objects are not deserialized as raw memory. Solution, projects and files are
;               opened again and each object restores its state from the stream with its
;               WorkspaceLoad method (written by WorkspaceStore), so the stream stays valid when
;               files change on disk.
;             - Unsaved changes are not stored: the user is asked to save them first. Untitled
;               editors are not part of the workspace.
;             - File names: files below the folder of the workspace are stored as ".\...", the others
;               with variables ($(ObjAsmDir), %Name%), see AdePathToRel. Absolute names of older
;               workspaces are still read.
;
; Stream layout (all values DWORD unless noted, strings written with Stream.StrWrite):
;
;   WSP_MAGIC, WSP_VERSION
;   Application.WorkspaceStore:
;     WINDOWPLACEMENT of the main window, pinned (topmost) flag, solution manager width,
;     zoom factors (ASM, RES, TXT), language ID
;     SolutionManager.WorkspaceStore:
;       Solution file name (empty if untitled), project count, project file names (untitled)
;     Editor count, Editor records (bottom to top of the MDI z-order):
;       Editor.WorkspaceStore:
;         File name, WINDOWPLACEMENT, sdSplitX, sdSplitY, focused pane,
;         collapsed fold count, line indices,
;         pane count, for each pane: pane code (SPP_xxx) + EditorView.WorkspaceStore:
;           FirstVisChar.dLineIndex, FirstVisChar.dCharIndex,
;           CaretLocation.dLineIndex, CaretLocation.dCharIndex
;         selection valid flag, SelectionFst (line, char), SelectionLst (line, char)
;     MDI child maximized flag
;     Toolbars File, Edit, Window: button count, command IDs (-1 = separator)
;     Zoom factor of the output pane, content type OUT
;     View: hidden parts (VWH_xxx), toolbar Output: button count, command IDs
;     Signatures of the toolbar definitions File, Edit, Window, Output
;     Frame state of the output pane: 0 = normal, 1 = warning, 2 = error
;
;   WSP_VERSION 1 (November 2026) is the former version 6.
;   WSP_VERSION 2 (November 2026) adds the frame state of the output pane. Only this version is
;   loaded; the workspaces in the ObjAsm folder were converted.
; ==================================================================================================


;WSP_xxx constants are defined in ADE_Main.inc.


.code

; ==================================================================================================
;    WspHashStream
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Object:     WspHashStream
; Purpose:    Write only Stream that computes a FNV-1a hash of the written data. The workspace state
;             is stored into it to detect changes without writing a file.

Object WspHashStream, , Stream
  RedefineMethod    BinWrite,     POINTER, DWORD
  RedefineMethod    BinWrite8,    BYTE
  RedefineMethod    BinWrite16,   WORD
  RedefineMethod    BinWrite32,   DWORD
  RedefineMethod    BinWrite64,   QWORD
  RedefineMethod    Flush
  RedefineMethod    GetPos
  RedefineMethod    GetSize
  RedefineMethod    Seek,         SQWORD, DWORD
  RedefineMethod    Truncate

  DefineVariable    dHash,        DWORD,      811C9DC5h       ;FNV-1a offset basis
  DefineVariable    dSize,        DWORD,      0
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Method:     WspHashStream.BinWrite
; Purpose:    Add a memory block to the hash.
; Arguments:  Arg1: -> Data.
;             Arg2: Byte count.
; Return:     Nothing.

Method WspHashStream.BinWrite, uses xsi, pData:POINTER, dCount:DWORD
  SetObject xsi
  mov xcx, pData
  mov edx, dCount
  add [xsi].dSize, edx
  mov eax, [xsi].dHash
  .while edx != 0
    xor al, BYTE ptr [xcx]
    imul eax, eax, 01000193h                            ;FNV prime
    inc xcx
    dec edx
  .endw
  mov [xsi].dHash, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    WspHashStream.BinWrite8/16/32/64
; Purpose:    Add a value to the hash.
; Arguments:  Arg1: Value.
; Return:     Nothing.

Method WspHashStream.BinWrite8, uses xsi, bValue:BYTE
  local bData:BYTE

  SetObject xsi
  mov al, bValue
  mov bData, al
  OCall xsi.BinWrite, addr bData, sizeof(BYTE)
MethodEnd

Method WspHashStream.BinWrite16, uses xsi, wValue:WORD
  local wData:WORD

  SetObject xsi
  mov ax, wValue
  mov wData, ax
  OCall xsi.BinWrite, addr wData, sizeof(WORD)
MethodEnd

Method WspHashStream.BinWrite32, uses xsi, dValue:DWORD
  local dData:DWORD

  SetObject xsi
  mov eax, dValue
  mov dData, eax
  OCall xsi.BinWrite, addr dData, sizeof(DWORD)
MethodEnd

Method WspHashStream.BinWrite64, uses xsi, qValue:QWORD
  local qData:QWORD

  SetObject xsi
  mov eax, DWORD ptr qValue
  mov DWORD ptr qData, eax
  mov eax, DWORD ptr qValue[4]
  mov DWORD ptr qData[4], eax
  OCall xsi.BinWrite, addr qData, sizeof(QWORD)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    WspHashStream.Flush/GetPos/GetSize/Seek/Truncate
; Purpose:    Stream protocol. Nothing is buffered, the position is the written size.

Method WspHashStream.Flush
MethodEnd

Method WspHashStream.GetPos
  SetObject xcx
  mov eax, [xcx].dSize
  xor edx, edx
MethodEnd

Method WspHashStream.GetSize
  SetObject xcx
  mov eax, [xcx].dSize
  xor edx, edx
MethodEnd

Method WspHashStream.Seek,, sqOffset:SQWORD, dOrigin:DWORD
  ANNOTATION use:sqOffset dOrigin
  xor eax, eax
  xor edx, edx
MethodEnd

Method WspHashStream.Truncate
MethodEnd

; ==================================================================================================
;    EditorView
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.WorkspaceStore
; Purpose:    Store the scroll position and the caret of the View.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method EditorView.WorkspaceStore, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  OCall pStream::Stream.BinWrite32, [xsi].FirstVisChar.dLineIndex
  OCall pStream::Stream.BinWrite32, [xsi].FirstVisChar.dCharIndex
  OCall pStream::Stream.BinWrite32, [xsi].CaretLocation.dLineIndex
  OCall pStream::Stream.BinWrite32, [xsi].CaretLocation.dCharIndex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.WorkspaceLoad
; Purpose:    Restore the scroll position and the caret of the View. The values are limited to the
;             current text, which may have changed on disk.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method EditorView.WorkspaceLoad, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local FirstLoc:LOCATION, CaretLoc:LOCATION, dLast:DWORD

  SetObject xsi
  mov FirstLoc.dLineIndex, $32($OCall(pStream::Stream.BinRead32))
  mov FirstLoc.dCharIndex, $32($OCall(pStream::Stream.BinRead32))
  mov CaretLoc.dLineIndex, $32($OCall(pStream::Stream.BinRead32))
  mov CaretLoc.dCharIndex, $32($OCall(pStream::Stream.BinRead32))

  mov xbx, [xsi].pEditor                                ;xbx -> Editor
  mov eax, [xbx].$Obj(Editor).Lines.dCount
  .if eax == 0
    ExitMethod
  .endif
  dec eax
  mov dLast, eax

  ;Caret inside the text
  mov eax, CaretLoc.dLineIndex
  .if eax > dLast
    m2m CaretLoc.dLineIndex, dLast, eax
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, CaretLoc.dLineIndex
  .if xax != NULL
    mov ecx, [xax].$Obj(EditorLine).dLength
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      .if CaretLoc.dCharIndex > ecx
        mov CaretLoc.dCharIndex, ecx
      .endif
    .endif
  .endif

  ;First visible line: inside the text and not hidden by a collapsed block
  mov eax, FirstLoc.dLineIndex
  .if eax > dLast
    m2m FirstLoc.dLineIndex, dLast, eax
  .endif
  mov edi, FirstLoc.dLineIndex
  .while edi != 0
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
    .break .if xax == NULL
    .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
      .break
    .endif
    dec edi
  .endw
  mov FirstLoc.dLineIndex, edi

  m2m [xsi].FirstVisChar.dLineIndex, FirstLoc.dLineIndex, eax
  m2m [xsi].FirstVisChar.dCharIndex, FirstLoc.dCharIndex, eax
  m2m [xsi].CaretLocation.dLineIndex, CaretLoc.dLineIndex, eax
  m2m [xsi].CaretLocation.dCharIndex, CaretLoc.dCharIndex, eax
  mov [xsi].dLockedCharIndex, -1
  OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex  ;Recount dFirstVisLineCount
  OCall xsi.SelectBeginAtCaretLocation
MethodEnd


; ==================================================================================================
;    Editor
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Editor.WorkspaceStore
; Purpose:    Store the state of the Editor: file, window placement, split, collapsed blocks and the
;             state of each pane.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method Editor.WorkspaceStore, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local WP:WINDOWPLACEMENT, dCount:DWORD, dIndex:DWORD, dFocusPane:DWORD
  local cVarName[ADE_PATH_CHARS]:CHR

  SetObject xsi
  invoke AdePathToRel, [xsi].pFullFileName, addr cVarName, lengthof cVarName
  OCall pStream::Stream.StrWrite, addr cVarName       ;.\..., $(ObjAsmDir), %Name%
  mov WP.length_, sizeof(WINDOWPLACEMENT)
  invoke GetWindowPlacement, [xsi].hWnd, addr WP
  OCall pStream::Stream.BinWrite, addr WP, sizeof(WINDOWPLACEMENT)
  OCall pStream::Stream.BinWrite32, [xsi].sdSplitX
  OCall pStream::Stream.BinWrite32, [xsi].sdSplitY

  ;Pane with the focus
  mov dFocusPane, 0
  mov xdi, [xsi].pFocusedView
  .if xdi != NULL
    mov xax, [xdi].$Obj(EditorView).pOwner              ;xax -> EditorDisplay
    m2m dFocusPane, [xax].$Obj(EditorDisplay).dPane, ecx
  .endif
  OCall pStream::Stream.BinWrite32, dFocusPane

  ;Collapsed blocks: count, then the head line indices
  mov dCount, 0
  xor ebx, ebx
  .while ebx < [xsi].Lines.dCount
    OCall [xsi].Lines::Collection.ItemAt, ebx
    .ifBitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
      inc dCount
    .endif
    inc ebx
  .endw
  OCall pStream::Stream.BinWrite32, dCount
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].Lines.dCount
    OCall [xsi].Lines::Collection.ItemAt, dIndex
    .ifBitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
      OCall pStream::Stream.BinWrite32, dIndex
    .endif
    inc dIndex
  .endw

  ;Panes
  OCall pStream::Stream.BinWrite32, [xsi].Displays.dCount
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].Displays.dCount
    OCall [xsi].Displays::Collection.ItemAt, dIndex
    mov xdi, xax
    OCall pStream::Stream.BinWrite32, [xdi].$Obj(EditorDisplay).dPane
    OCall [xdi].$Obj(EditorDisplay).View::EditorView.WorkspaceStore, pStream
    inc dIndex
  .endw

  ;Text selection: valid flag, first and last LOCATION
  xor eax, eax
  .if [xsi].SelectionRange.pBegSelInfo != NULL && [xsi].SelectionRange.pEndSelInfo != NULL
    inc eax
  .endif
  mov dCount, eax
  OCall pStream::Stream.BinWrite32, dCount
  OCall pStream::Stream.BinWrite32, [xsi].SelectionFst.dLineIndex
  OCall pStream::Stream.BinWrite32, [xsi].SelectionFst.dCharIndex
  OCall pStream::Stream.BinWrite32, [xsi].SelectionLst.dLineIndex
  OCall pStream::Stream.BinWrite32, [xsi].SelectionLst.dCharIndex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  WspClampLocation
; Purpose:    Keep a stored LOCATION inside the text (the file may have changed since).
; Arguments:  Arg1: -> Editor.
;             Arg2: -> LOCATION.
; Return:     Nothing.

WspClampLocation proc uses xbx xdi pEditor:POINTER, pLocation:POINTER
  mov xbx, pEditor
  mov xdi, pLocation
  mov eax, [xbx].$Obj(Editor).Lines.dCount
  .if eax == 0
    mov [xdi].LOCATION.dLineIndex, 0
    mov [xdi].LOCATION.dCharIndex, 0
    ret
  .endif
  dec eax
  .if [xdi].LOCATION.dLineIndex > eax
    mov [xdi].LOCATION.dLineIndex, eax
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xdi].LOCATION.dLineIndex
  .if xax != NULL
    mov ecx, [xax].$Obj(EditorLine).dLength
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BLOCK_MODE
      .if [xdi].LOCATION.dCharIndex > ecx
        mov [xdi].LOCATION.dCharIndex, ecx
      .endif
    .endif
  .endif
  ret
WspClampLocation endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WspSkipEditor
; Purpose:    Read over an Editor record whose file could not be opened. The file name has
;             already been read.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

WspSkipEditor proc uses xbx pStream:POINTER
  local WP:WINDOWPLACEMENT, dCount:DWORD

  OCall pStream::Stream.BinRead, addr WP, sizeof(WINDOWPLACEMENT)
  OCall pStream::Stream.BinRead32                       ;sdSplitX
  OCall pStream::Stream.BinRead32                       ;sdSplitY
  OCall pStream::Stream.BinRead32                       ;Focused pane
  mov dCount, $32($OCall(pStream::Stream.BinRead32))   ;Collapsed blocks
  .while dCount != 0
    OCall pStream::Stream.BinRead32
    dec dCount
  .endw
  mov dCount, $32($OCall(pStream::Stream.BinRead32))   ;Panes
  .while dCount != 0
    mov ebx, 5                                          ;Pane code + 4 View values
    .while ebx != 0
      OCall pStream::Stream.BinRead32
      dec ebx
    .endw
    dec dCount
  .endw
  mov ebx, 5                                          ;Text selection
  .while ebx != 0
    OCall pStream::Stream.BinRead32
    dec ebx
  .endw
  ret
WspSkipEditor endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.WorkspaceLoad
; Purpose:    Restore the state of the Editor (the file name has already been read and opened).
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method Editor.WorkspaceLoad, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local WP:WINDOWPLACEMENT, dCount:DWORD, dLine:DWORD, dFocusPane:DWORD, dPane:DWORD
  local Sel1:LOCATION, Sel2:LOCATION

  SetObject xsi

  ;Window placement. Maximizing is done by the Application for the active child only.
  OCall pStream::Stream.BinRead, addr WP, sizeof(WINDOWPLACEMENT)
  mov WP.length_, sizeof(WINDOWPLACEMENT)
  .if WP.showCmd == SW_SHOWMAXIMIZED || WP.showCmd == SW_MAXIMIZE
    mov WP.showCmd, SW_SHOWNORMAL
  .endif
  invoke SetWindowPlacement, [xsi].hWnd, addr WP

  ;Split
  mov [xsi].sdSplitX, $32($OCall(pStream::Stream.BinRead32))
  mov [xsi].sdSplitY, $32($OCall(pStream::Stream.BinRead32))
  mov dFocusPane, $32($OCall(pStream::Stream.BinRead32))
  OCall xsi.SplitLayout                                 ;Creates the panes

  ;Collapsed blocks
  OCall xsi.FoldingUpdate
  mov dCount, $32($OCall(pStream::Stream.BinRead32))
  .while dCount != 0
    mov dLine, $32($OCall(pStream::Stream.BinRead32))
    mov eax, dLine
    .if eax < [xsi].Lines.dCount
      OCall [xsi].Lines::Collection.ItemAt, dLine
      .if xax != NULL && [xax].$Obj(EditorLine).dFoldEnd != -1   ;Still a head line?
        BitClr [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND
        BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
      .endif
    .endif
    dec dCount
  .endw
  OCall xsi.FoldingApplyHidden

  ;Panes
  mov dCount, $32($OCall(pStream::Stream.BinRead32))
  .while dCount != 0
    mov dPane, $32($OCall(pStream::Stream.BinRead32))
    invoke SplitFindPane, xsi, dPane
    .if xax != NULL
      mov xdi, xax
      OCall [xdi].$Obj(EditorDisplay).View::EditorView.WorkspaceLoad, pStream
    .else
      ;Pane not present => read over its values
      mov ebx, 4
      .while ebx != 0
        OCall pStream::Stream.BinRead32
        dec ebx
      .endw
    .endif
    dec dCount
  .endw

  ;Focused pane
  invoke SplitFindPane, xsi, dFocusPane
  .if xax == NULL
    OCall [xsi].Displays::Collection.ItemAt, 0
  .endif
  .if xax != NULL
    lea xdi, [xax].$Obj(EditorDisplay).View
    mov [xsi].pFocusedView, xdi
  .endif

  ;Text selection
  mov dCount, $32($OCall(pStream::Stream.BinRead32))  ;Valid flag
  mov Sel1.dLineIndex, $32($OCall(pStream::Stream.BinRead32))
  mov Sel1.dCharIndex, $32($OCall(pStream::Stream.BinRead32))
  mov Sel2.dLineIndex, $32($OCall(pStream::Stream.BinRead32))
  mov Sel2.dCharIndex, $32($OCall(pStream::Stream.BinRead32))
  .if dCount != FALSE
    invoke WspClampLocation, xsi, addr Sel1
    invoke WspClampLocation, xsi, addr Sel2
    s2s [xsi].SelectionFst, Sel1, xax, xcx
    s2s [xsi].SelectionLst, Sel2, xax, xcx
    OCall xsi.SelectionSet                            ;Empty range => no selection
  .endif

  .ColForEach [xsi].Displays, ebx
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
  .ColNext
MethodEnd


; ==================================================================================================
;    SolutionManager
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.WorkspaceStore
; Purpose:    Store the solution: its file name, or the project files of an untitled solution.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method SolutionManager.WorkspaceStore, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local hRoot:HTREEITEM, hItem:HTREEITEM, dCount:DWORD, pSlnName:PSTRING
  local cVarName[ADE_PATH_CHARS]:CHR

  SetObject xsi
  mov pSlnName, NULL
  mov hRoot, 0
  .ifBitClr [xsi].dFlags, SMF_EMPTY
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    mov hRoot, xax
    .if xax != 0
      OCall xsi.GetItemData, hRoot
      .if xax != NULL
        m2m pSlnName, [xax].PROJECTITEM.pFileName, xcx
      .endif
    .endif
  .endif
  .if pSlnName != NULL                                  ;.\..., $(ObjAsmDir), %Name%
    invoke AdePathToRel, pSlnName, addr cVarName, lengthof cVarName
    lea xax, cVarName
    mov pSlnName, xax
  .endif
  OCall pStream::Stream.StrWrite, pSlnName              ;NULL => no named solution

  ;Untitled solution: its projects
  mov dCount, 0
  .if pSlnName == NULL && hRoot != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hRoot
    .while xax != 0
      mov hItem, xax
      OCall xsi.GetItemData, hItem
      .if xax != NULL && [xax].PROJECTITEM.dType == PIT_PROJECT && [xax].PROJECTITEM.pFileName != NULL
        inc dCount
      .endif
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hItem
    .endw
  .endif
  OCall pStream::Stream.BinWrite32, dCount
  .if dCount != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hRoot
    .while xax != 0
      mov hItem, xax
      OCall xsi.GetItemData, hItem
      .if xax != NULL && [xax].PROJECTITEM.dType == PIT_PROJECT && [xax].PROJECTITEM.pFileName != NULL
        invoke AdePathToRel, [xax].PROJECTITEM.pFileName, addr cVarName, lengthof cVarName
        OCall pStream::Stream.StrWrite, addr cVarName
      .endif
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hItem
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.WorkspaceLoad
; Purpose:    Open the solution, or the projects of an untitled solution, stored in the stream.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method SolutionManager.WorkspaceLoad, uses xbx xsi, pStream:$ObjPtr(Stream)
  local pName:POINTER, dCount:DWORD, cExp[ADE_PATH_CHARS]:CHR

  SetObject xsi
  mov pName, $OCall(pStream::Stream.StrRead)            ;Allocated with GlobalAlloc or NULL
  .if pName != NULL
    invoke AdePathFromRel, pName, addr cExp, lengthof cExp  ;.\..., $(ObjAsmDir), %Name%
    invoke FileExist, addr cExp
    .if eax != FALSE
      OCall xsi.SolutionLoadFrom, addr cExp
    .endif
    invoke GlobalFree, pName
  .endif
  mov dCount, $32($OCall(pStream::Stream.BinRead32))
  .while dCount != 0
    mov pName, $OCall(pStream::Stream.StrRead)
    .if pName != NULL
      invoke AdePathFromRel, pName, addr cExp, lengthof cExp
      invoke FileExist, addr cExp
      .if eax != FALSE
        OCall xsi.ProjectLoadFrom, addr cExp, 0
      .endif
      invoke GlobalFree, pName
    .endif
    dec dCount
  .endw
MethodEnd


; ==================================================================================================
;    Application
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Toolbar configuration: the buttons of the toolbars File, Edit and Window, as changed
; with the customization dialog. Per toolbar: button count, then the command ID of each button
; (-1 for a separator). Buttons are taken from the DEF_TOOLBAR definition of the toolbar, so an
; unknown ID (e.g. a removed command) is simply skipped.

WSP_MAX_TBBUTTONS   equ   256                           ;Buttons per toolbar
WSP_TB_SEPARATOR    equ   -1                            ;Stored ID of a separator

; --------------------------------------------------------------------------------------------------
; Procedure:  WspToolbarSignature
; Purpose:    Signature of the button definition (DEF_TOOLBAR) of a toolbar. It is stored with the
;             workspace: if the definition changed in the meantime (buttons added or
;             removed by a new ADE version), the stored button layout is not used.
; Arguments:  Arg1: -> Toolbar.
; Return:     eax = Signature.

WspToolbarSignature proc uses xbx xdi pToolbar:POINTER
  mov xcx, pToolbar
  mov xdi, [xcx].$Obj(Toolbar).pDefStruc
  xor eax, eax
  .if xdi != NULL
    mov eax, [xdi].DEF_TOOLBAR.dCount
    xor ebx, ebx
    .while ebx < [xdi].DEF_TOOLBAR.dCount
      imul eax, eax, 31
      imul edx, ebx, sizeof(TBBUTTON)
      add eax, [xdi + xdx + sizeof(DEF_TOOLBAR)].TBBUTTON.idCommand
      inc ebx
    .endw
  .endif
  ret
WspToolbarSignature endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WspToolbarStore
; Purpose:    Store the buttons of a toolbar.
; Arguments:  Arg1: -> Stream.
;             Arg2: -> Toolbar.
; Return:     Nothing.

WspToolbarStore proc uses xbx xsi pStream:POINTER, pToolbar:POINTER
  local dCount:DWORD, dValue:DWORD, Btn:TBBUTTON

  mov xsi, pToolbar
  mov dCount, 0
  .if [xsi].$Obj(Toolbar).hWnd != 0
    invoke SendMessage, [xsi].$Obj(Toolbar).hWnd, TB_BUTTONCOUNT, 0, 0
    .if eax > WSP_MAX_TBBUTTONS
      mov eax, WSP_MAX_TBBUTTONS
    .endif
    mov dCount, eax
  .endif
  OCall pStream::Stream.BinWrite32, dCount
  xor ebx, ebx
  .while ebx < dCount
    invoke SendMessage, [xsi].$Obj(Toolbar).hWnd, TB_GETBUTTON, ebx, addr Btn
    mov eax, WSP_TB_SEPARATOR
    .ifBitClr Btn.fsStyle, BTNS_SEP
      mov eax, Btn.idCommand
    .endif
    mov dValue, eax
    OCall pStream::Stream.BinWrite32, dValue
    inc ebx
  .endw
  ret
WspToolbarStore endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WspToolbarLoad
; Purpose:    Restore the buttons of a toolbar. The state of a button (enabled, checked) is kept.
; Arguments:  Arg1: -> Stream.
;             Arg2: -> Toolbar.
; Return:     Nothing.
; Note:       The counts were checked by WspCheckFile.

WspToolbarLoad proc uses xbx xdi xsi pStream:POINTER, pToolbar:POINTER
  local dCount:DWORD, dIndex:DWORD, dId:DWORD, dDefIdx:DWORD, Btn:TBBUTTON, tbbi:TBBUTTONINFO
  local dIds[WSP_MAX_TBBUTTONS]:DWORD, dStates[WSP_MAX_TBBUTTONS]:DWORD

  mov xsi, pToolbar
  mov dCount, $32($OCall(pStream::Stream.BinRead32))
  .if dCount > WSP_MAX_TBBUTTONS
    ret                                                 ;Can not happen (WspCheckFile)
  .endif
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    OCall pStream::Stream.BinRead32
    mov ecx, dIndex
    lea xdx, dIds
    mov [xdx + sizeof(DWORD)*xcx], eax
    inc dIndex
  .endw

  mov xdi, [xsi].$Obj(Toolbar).pDefStruc                ;xdi -> DEF_TOOLBAR
  .if [xsi].$Obj(Toolbar).hWnd == 0 || xdi == NULL
    ret
  .endif

  ;Current states of the buttons (enabled, checked), before they are removed
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    mov ecx, eax
    lea xdx, dIds
    mov eax, [xdx + sizeof(DWORD)*xcx]
    mov dId, eax
    .if eax != WSP_TB_SEPARATOR
      invoke SendMessage, [xsi].$Obj(Toolbar).hWnd, TB_GETSTATE, dId, 0   ;-1 if not present
    .endif
    mov ecx, dIndex
    lea xdx, dStates
    mov [xdx + sizeof(DWORD)*xcx], eax
    inc dIndex
  .endw

  ;Remove all buttons
  invoke SendMessage, [xsi].$Obj(Toolbar).hWnd, TB_BUTTONCOUNT, 0, 0
  mov ebx, eax
  .while ebx > 0
    dec ebx
    invoke SendMessage, [xsi].$Obj(Toolbar).hWnd, TB_DELETEBUTTON, ebx, 0
  .endw

  ;Add the stored buttons, taken from the definition
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    mov ecx, eax
    lea xdx, dIds
    m2m dId, [xdx + sizeof(DWORD)*xcx], eax

    ;Find the button (or the first separator) in the definition
    mov dDefIdx, -1
    xor ebx, ebx
    .while ebx < [xdi].DEF_TOOLBAR.dCount
      imul eax, ebx, sizeof(TBBUTTON)
      lea xdx, [xdi + xax + sizeof(DEF_TOOLBAR)]        ;xdx -> TBBUTTON
      .if dId == WSP_TB_SEPARATOR
        .ifBitSet [xdx].TBBUTTON.fsStyle, BTNS_SEP
          mov dDefIdx, ebx
          .break
        .endif
      .else
        .ifBitClr [xdx].TBBUTTON.fsStyle, BTNS_SEP
          mov eax, [xdx].TBBUTTON.idCommand
          .if eax == dId
            mov dDefIdx, ebx
            .break
          .endif
        .endif
      .endif
      inc ebx
    .endw

    .if dDefIdx != -1
      imul eax, dDefIdx, sizeof(TBBUTTON)
      lea xax, [xdi + xax + sizeof(DEF_TOOLBAR)]
      invoke MemClone, addr Btn, xax, sizeof(TBBUTTON)
      mov ecx, dIndex
      lea xdx, dStates
      mov eax, [xdx + sizeof(DWORD)*xcx]
      .if eax != -1 && dId != WSP_TB_SEPARATOR
        mov Btn.fsState, al                             ;Keep enabled/checked
      .endif
      invoke SendMessage, [xsi].$Obj(Toolbar).hWnd, TB_ADDBUTTONS, 1, addr Btn
      ;Text of the button in the current language (kept by Toolbar.SetBtnText)
      .if dId != WSP_TB_SEPARATOR
        mov xcx, [xsi].$Obj(Toolbar).pBtnTexts
        .if xcx != NULL
          mov eax, dDefIdx
          mov xax, [xcx + sizeof(POINTER)*xax]
          .if xax != NULL
            mov tbbi.cbSize, sizeof(TBBUTTONINFO)
            mov tbbi.dwMask, TBIF_TEXT
            mov tbbi.pszText, xax
            invoke SendMessage, [xsi].$Obj(Toolbar).hWnd, TB_SETBUTTONINFO, dId, addr tbbi
          .endif
        .endif
      .endif
    .endif
    inc dIndex
  .endw
  invoke SendMessage, [xsi].$Obj(Toolbar).hWnd, TB_AUTOSIZE, 0, 0
  ret
WspToolbarLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WspIsStoredEditor
; Purpose:    Check if an MDI child is an Editor that belongs into the workspace (it has a file).
; Arguments:  Arg1: MDI child window HANDLE.
; Return:     xax -> Editor or NULL.

WspIsStoredEditor proc uses xbx hWnd:HWND
  invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    mov xbx, xax
    invoke GetObjectID, xbx
    .if eax == ADE_EditorID
      .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
        .if [xbx].$Obj(Editor).pFullFileName != NULL
          mov xax, xbx
          ret
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  ret
WspIsStoredEditor endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceStore
; Purpose:    Store the application state: main window, solution manager, zoom, solution and all
;             Editors.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method Application.WorkspaceStore, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local WP:WINDOWPLACEMENT, Rect:RECT, dValue:DWORD, dCount:DWORD, hChild:HWND, hClient:HWND

  SetObject xsi
  ;Main window
  mov WP.length_, sizeof(WINDOWPLACEMENT)
  invoke GetWindowPlacement, [xsi].hWnd, addr WP
  OCall pStream::Stream.BinWrite, addr WP, sizeof(WINDOWPLACEMENT)
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE
  and eax, WS_EX_TOPMOST
  mov dValue, eax
  OCall pStream::Stream.BinWrite32, dValue              ;Pinned

  ;Solution manager width (left aligned: the position of the vertical splitter)
  .if [xsi].SlnMgr.dAlignRight != FALSE
    OCall pStream::Stream.BinWrite32, [xsi].dSlnWidth
  .else
    invoke GetWindowRect, [xsi].SplitterVert.hWnd, addr Rect
    invoke ScreenToClient, [xsi].hWnd, addr Rect.left
    OCall pStream::Stream.BinWrite32, Rect.left
  .endif

  ;Zoom
  OCall pStream::Stream.BinWrite32, [xsi].AsmEditorResources.dZoomFactor
  OCall pStream::Stream.BinWrite32, [xsi].ResEditorResources.dZoomFactor
  OCall pStream::Stream.BinWrite32, [xsi].TxtEditorResources.dZoomFactor
  OCall pStream::Stream.BinWrite32, [xsi].dLangID

  ;Solution and projects
  OCall [xsi].SlnMgr::SolutionManager.WorkspaceStore, pStream

  ;Editors from the bottom to the top of the z-order, so that the last one becomes active again
  mov xax, [xsi].pClientWnd
  m2m hClient, [xax].$Obj(ClientWnd).hWnd, xcx
  mov dCount, 0
  invoke GetWindow, hClient, GW_CHILD
  .while xax != 0
    mov hChild, xax
    invoke WspIsStoredEditor, hChild
    .if xax != NULL
      inc dCount
    .endif
    invoke GetWindow, hChild, GW_HWNDNEXT
  .endw
  OCall pStream::Stream.BinWrite32, dCount
  .if dCount != 0
    mov hChild, $invoke(GetWindow, hClient, GW_CHILD)
    invoke GetWindow, hChild, GW_HWNDLAST
    .while xax != 0
      mov hChild, xax
      invoke WspIsStoredEditor, hChild
      .if xax != NULL
        OCall xax::Editor.WorkspaceStore, pStream
      .endif
      invoke GetWindow, hChild, GW_HWNDPREV
    .endw
  .endif

  ;Maximized MDI child?
  mov dValue, FALSE
  invoke SendMessage, hClient, WM_MDIGETACTIVE, 0, addr dValue
  OCall pStream::Stream.BinWrite32, dValue

  ;Toolbar buttons
  invoke WspToolbarStore, pStream, addr [xsi].TbFile
  invoke WspToolbarStore, pStream, addr [xsi].TbEdit
  invoke WspToolbarStore, pStream, addr [xsi].TbWindow

  ;Zoom of the output pane
  OCall pStream::Stream.BinWrite32, [xsi].OutEditorResources.dZoomFactor

  ;View menu: hidden parts, Output toolbar buttons
  OCall pStream::Stream.BinWrite32, [xsi].dViewHide
  invoke WspToolbarStore, pStream, addr [xsi].TbOutput

  ;Signatures of the toolbar definitions
  invoke WspToolbarSignature, addr [xsi].TbFile
  OCall pStream::Stream.BinWrite32, eax
  invoke WspToolbarSignature, addr [xsi].TbEdit
  OCall pStream::Stream.BinWrite32, eax
  invoke WspToolbarSignature, addr [xsi].TbWindow
  OCall pStream::Stream.BinWrite32, eax
  invoke WspToolbarSignature, addr [xsi].TbOutput
  OCall pStream::Stream.BinWrite32, eax

  ;Frame state of the output pane (error, warning, normal)
  invoke ScriptOutputGetStateCode
  OCall pStream::Stream.BinWrite32, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  WspPlacementCheck
; Purpose:    Make sure that a restored window can be reached: if its caption bar is not on any
;             monitor (e.g. a monitor was removed or the resolution changed), the window is centered
;             on the primary monitor. Its size is limited to the work area.
; Arguments:  Arg1: -> WINDOWPLACEMENT (rcNormalPosition is in workspace coordinates).
; Return:     eax = TRUE if the position was changed, otherwise FALSE.

WspPlacementCheck proc uses xbx pWP:POINTER
  local CaptionRect:RECT, WorkArea:RECT, dWidth:DWORD, dHeight:DWORD, dAreaW:DWORD, dAreaH:DWORD

  mov xbx, pWP
  ;Caption bar: the part the user needs to grab the window (at least 8 px of it)
  mov eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.left
  add eax, 8
  mov CaptionRect.left, eax
  mov eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.right
  sub eax, 8
  mov CaptionRect.right, eax
  mov eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.top
  mov CaptionRect.top, eax
  invoke AdeMetric, SM_CYCAPTION
  add eax, CaptionRect.top
  mov CaptionRect.bottom, eax
  mov eax, CaptionRect.left
  .if SDWORD ptr eax < SDWORD ptr CaptionRect.right
    invoke MonitorFromRect, addr CaptionRect, MONITOR_DEFAULTTONULL
    .if xax != 0
      xor eax, eax                                      ;Visible => nothing to do
      ret
    .endif
  .endif

  ;Center on the primary monitor (workspace coordinates: the work area begins at 0,0)
  invoke SystemParametersInfo, SPI_GETWORKAREA, 0, addr WorkArea, 0
  mov eax, WorkArea.right
  sub eax, WorkArea.left
  mov dAreaW, eax
  mov eax, WorkArea.bottom
  sub eax, WorkArea.top
  mov dAreaH, eax
  mov eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.right
  sub eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.left
  .if SDWORD ptr eax <= 0 || eax > dAreaW
    mov eax, dAreaW
  .endif
  mov dWidth, eax
  mov eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.bottom
  sub eax, [xbx].WINDOWPLACEMENT.rcNormalPosition.top
  .if SDWORD ptr eax <= 0 || eax > dAreaH
    mov eax, dAreaH
  .endif
  mov dHeight, eax
  mov eax, dAreaW
  sub eax, dWidth
  shr eax, 1
  mov [xbx].WINDOWPLACEMENT.rcNormalPosition.left, eax
  add eax, dWidth
  mov [xbx].WINDOWPLACEMENT.rcNormalPosition.right, eax
  mov eax, dAreaH
  sub eax, dHeight
  shr eax, 1
  mov [xbx].WINDOWPLACEMENT.rcNormalPosition.top, eax
  add eax, dHeight
  mov [xbx].WINDOWPLACEMENT.rcNormalPosition.bottom, eax
  ;A maximized window is maximized on the monitor of rcNormalPosition => primary monitor too
  mov [xbx].WINDOWPLACEMENT.ptMaxPosition.x, -1
  mov [xbx].WINDOWPLACEMENT.ptMaxPosition.y, -1
  mov eax, TRUE
  ret
WspPlacementCheck endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceLoad
; Purpose:    Restore the application state stored by WorkspaceStore.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method Application.WorkspaceLoad, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local WP:WINDOWPLACEMENT, Rect:RECT, dValue:DWORD, dCount:DWORD, pName:POINTER
  local dSplitX:DWORD, hClient:HWND, cExp[ADE_PATH_CHARS]:CHR

  SetObject xsi
  ;Main window
  OCall pStream::Stream.BinRead, addr WP, sizeof(WINDOWPLACEMENT)
  mov WP.length_, sizeof(WINDOWPLACEMENT)
  .if WP.showCmd == SW_SHOWMINIMIZED || WP.showCmd == SW_MINIMIZE
    mov WP.showCmd, SW_SHOWNORMAL                       ;Never start minimized
  .endif
  invoke WspPlacementCheck, addr WP                     ;Off-screen => primary monitor
  invoke SetWindowPlacement, [xsi].hWnd, addr WP
  .if [xsi].dWspFrozen != FALSE
    invoke AppCurtainCover, xsi                         ;The curtain covers the new size too
  .endif

  ;Pinned: same as the Pin command
  mov dValue, $32($OCall(pStream::Stream.BinRead32))
  lea xdi, [xsi].TbFile
  invoke SendMessage, [xdi].$Obj(Toolbar).hWnd, TB_GETSTATE, IDM_FILE_PIN, 0
  mov ebx, eax
  .if dValue != FALSE
    BitSet ebx, TBSTATE_CHECKED
    invoke SendMessage, [xdi].$Obj(Toolbar).hWnd, TB_SETSTATE, IDM_FILE_PIN, ebx
    invoke SetWindowPos, [xsi].hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE or SWP_NOMOVE
  .else
    BitClr ebx, TBSTATE_CHECKED
    invoke SendMessage, [xdi].$Obj(Toolbar).hWnd, TB_SETSTATE, IDM_FILE_PIN, ebx
    invoke SetWindowPos, [xsi].hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE or SWP_NOMOVE
  .endif

  ;Solution manager width
  mov dSplitX, $32($OCall(pStream::Stream.BinRead32))
  .if [xsi].SlnMgr.dAlignRight != FALSE
    m2m [xsi].dSlnWidth, dSplitX, eax                   ;Right aligned: OnSize places the splitter
    mov [xsi].dLayoutWidth, 0                           ;  using this width
  .endif
  invoke GetWindowRect, [xsi].SplitterVert.hWnd, addr Rect
  invoke ScreenToClient, [xsi].hWnd, addr Rect.left
  invoke ScreenToClient, [xsi].hWnd, addr Rect.right
  mov eax, Rect.right
  sub eax, Rect.left
  mov ecx, Rect.bottom
  sub ecx, Rect.top
  mov Rect.right, eax                                   ;Width
  mov Rect.bottom, ecx                                  ;Height
  invoke MoveWindow, [xsi].SplitterVert.hWnd, dSplitX, Rect.top, Rect.right, Rect.bottom, FALSE
  invoke GetClientRect, [xsi].hWnd, addr Rect
  mov eax, Rect.bottom
  shl eax, 16
  mov ax, WORD ptr Rect.right
  mov dValue, eax
  invoke SendMessage, [xsi].hWnd, WM_SIZE, SIZE_RESTORED, dValue   ;Layout with the new width

  ;Zoom, before the Editors are created
  mov dValue, $32($OCall(pStream::Stream.BinRead32))
  OCall [xsi].AsmEditorResources::EditorResources.Zoom, dValue
  mov dValue, $32($OCall(pStream::Stream.BinRead32))
  OCall [xsi].ResEditorResources::EditorResources.Zoom, dValue
  mov dValue, $32($OCall(pStream::Stream.BinRead32))
  OCall [xsi].TxtEditorResources::EditorResources.Zoom, dValue
  mov dValue, $32($OCall(pStream::Stream.BinRead32))   ;Language
  .if eax != [xsi].dLangID
    OCall xsi.ChangeLanguage, dValue
  .endif

  ;Solution and projects
  OCall [xsi].SlnMgr::SolutionManager.WorkspaceLoad, pStream

  ;Editors
  mov dCount, $32($OCall(pStream::Stream.BinRead32))
  .while dCount != 0
    mov pName, $OCall(pStream::Stream.StrRead)
    xor ebx, ebx
    .if pName != NULL
      invoke AdePathFromRel, pName, addr cExp, lengthof cExp  ;.\..., $(ObjAsmDir), %Name%
      invoke FileExist, addr cExp
      .if eax != FALSE
        OCall xsi.LaunchEditor, addr cExp, SW_SHOW
        mov xbx, xax
      .endif
      invoke GlobalFree, pName
    .endif
    .if xbx != NULL
      OCall xbx::Editor.WorkspaceLoad, pStream
    .else
      invoke WspSkipEditor, pStream                     ;File missing => skip its state
    .endif
    dec dCount
  .endw

  ;Maximized MDI child
  mov dValue, $32($OCall(pStream::Stream.BinRead32))
  mov xax, [xsi].pClientWnd
  m2m hClient, [xax].$Obj(ClientWnd).hWnd, xcx
  .if dValue != FALSE
    invoke SendMessage, hClient, WM_MDIGETACTIVE, 0, 0
    .if xax != 0
      invoke SendMessage, hClient, WM_MDIMAXIMIZE, xax, 0
    .endif
  .endif

  ;Toolbar buttons, the bands are adapted to the new toolbar sizes
  invoke WspToolbarLoad, pStream, addr [xsi].TbFile
  invoke WspToolbarLoad, pStream, addr [xsi].TbEdit
  invoke WspToolbarLoad, pStream, addr [xsi].TbWindow
  OCall [xsi].RBar::Rebar.UpdateBand, [xsi].TbFile.hWnd
  OCall [xsi].RBar::Rebar.UpdateBand, [xsi].TbEdit.hWnd
  OCall [xsi].RBar::Rebar.UpdateBand, [xsi].TbWindow.hWnd

  ;Zoom of the output pane, applied by UpdateEditors below
  mov dValue, $32($OCall(pStream::Stream.BinRead32))
  OCall [xsi].OutEditorResources::EditorResources.Zoom, dValue

  ;View menu: hidden parts, Output toolbar buttons
  mov dValue, $32($OCall(pStream::Stream.BinRead32))
  m2m [xsi].dViewHide, dValue, eax
  invoke WspToolbarLoad, pStream, addr [xsi].TbOutput
  OCall [xsi].RBar::Rebar.UpdateBand, [xsi].TbOutput.hWnd

  ;Signatures of the toolbar definitions. A toolbar whose definition changed since the workspace
  ;  was saved gets its default buttons.
  WspTbCheck macro Tb:req
    mov dValue, $32($OCall(pStream::Stream.BinRead32))
    invoke WspToolbarSignature, addr [xsi].&Tb
    .if eax != dValue
      OCall [xsi].&Tb&::Toolbar.ResetButtons
      OCall [xsi].RBar::Rebar.UpdateBand, [xsi].&Tb&.hWnd
    .endif
  endm
  WspTbCheck TbFile
  WspTbCheck TbEdit
  WspTbCheck TbWindow
  WspTbCheck TbOutput
  invoke ViewApply, xsi

  ;Frame state of the output pane: applied to the restored pane, otherwise when it is opened
  mov dValue, $32($OCall(pStream::Stream.BinRead32))
  invoke ScriptOutputSetStateCode, dValue

  ;The active Editor gets the focus
  invoke SendMessage, hClient, WM_MDIGETACTIVE, 0, 0
  .if xax != 0
    invoke SetFocus, xax
  .endif
  mov xax, [xsi].pClientWnd
  OCall xax::ClientWnd.UpdateEditors

  ;Command states of the active Editor. They were set when it was activated, before its selection
  ;  was restored and before the toolbars were reloaded (WspToolbarLoad, ResetButtons).
  invoke SendMessage, hClient, WM_MDIGETACTIVE, 0, 0
  .if xax != 0
    OCall xsi.ManageGuiCmds, xax
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.ManageEditCmds
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceSave
; Purpose:    Save the workspace to a file and remember it as the last workspace (ADE.ini).
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Application.WorkspaceSave, uses xbx xsi, pFileName:PSTRING
  local DskStream:$Obj(DiskStream), dResult:DWORD, cTmpName[ADE_PATH_CHARS]:CHR

  SetObject xsi
  mov dResult, FALSE
  ;The workspace is written to "<name>.tmp" first. Only a complete file replaces the existing
  ;  one: a write error (disk full, crash) can not leave a truncated workspace behind.
  invoke StrCCopy, addr cTmpName, pFileName, lengthof cTmpName - 5
  invoke StrLength, addr cTmpName
  lea xcx, cTmpName
  lea xcx, [xcx + sizeof(CHR)*xax]
  invoke StrCopy, xcx, $OfsCStr(".tmp")
  New DskStream::DiskStream
  OCall DskStream::DiskStream.Init, xsi, addr cTmpName, GENERIC_WRITE, \
                                    -1, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
  .if DskStream.dErrorCode == OBJ_OK
    OCall DskStream::DiskStream.BinWrite32, WSP_MAGIC
    OCall DskStream::DiskStream.BinWrite32, WSP_VERSION
    invoke AdeSetRelBase, pFileName                     ;Files below its folder: .\...
    OCall xsi.WorkspaceStore, addr DskStream
    invoke AdeSetRelBase, NULL
    .if DskStream.dErrorCode == OBJ_OK                  ;All written
      mov dResult, TRUE
    .endif
  .endif
  OCall DskStream::DiskStream.Done                      ;Closes the file
  .if dResult != FALSE
    invoke MoveFileEx, addr cTmpName, pFileName, MOVEFILE_REPLACE_EXISTING or MOVEFILE_WRITE_THROUGH
    .if eax == FALSE
      mov dResult, FALSE
    .endif
  .endif
  .if dResult == FALSE
    invoke DeleteFile, addr cTmpName                    ;The existing workspace stays untouched
  .endif
  .if dResult != FALSE
    invoke UdoSave, xsi, pFileName                      ;Undo/Redo history (.adeudo)
    OCall xsi.WorkspaceSetName, pFileName               ;Current workspace
    OCall xsi.WorkspaceHash
    mov [xsi].dWspHash, eax                             ;Not dirty
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  WspDetach
; Purpose:    Another solution is opened, created or the solution is closed (Solution menu, recent
;             solutions, Application.OpenSolution): the current named workspace is saved as it is
;             and its name is forgotten, so that the next automatic save (exit, switch) does not
;             write the other solution into it. ADE continues with an untitled workspace.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

WspDetach proc uses xsi pApp:POINTER
  mov xsi, pApp
  .if [xsi].$Obj(Application).pWspFile != NULL
    OCall xsi::Application.WorkspaceIsDirty
    .if eax != FALSE
      OCall xsi::Application.WorkspaceSave, [xsi].$Obj(Application).pWspFile
    .endif
    invoke StrDispose, [xsi].$Obj(Application).pWspFile
    mov [xsi].$Obj(Application).pWspFile, NULL
    mov [xsi].$Obj(Application).dWspHash, 0
  .endif
  ret
WspDetach endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceSetName
; Purpose:    Set the name of the current workspace file and put it at the top of the recent
;             workspaces (called after a successful save or load).
; Arguments:  Arg1: -> File name.
; Return:     Nothing.

Method Application.WorkspaceSetName, uses xbx xsi, pFileName:PSTRING
  SetObject xsi
  mov xbx, pFileName
  .if xbx != [xsi].pWspFile                             ;Not the own string
    invoke StrDispose, [xsi].pWspFile
    mov [xsi].pWspFile, $invoke(StrNew, xbx)
  .endif
  invoke MruAdd, xsi, MRU_WSP, [xsi].pWspFile           ;Recent workspaces (ADE_MRU.inc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceSaveAs
; Purpose:    Ask for a workspace file name and save the workspace.
; Arguments:  None.
; Return:     eax = TRUE if saved, otherwise FALSE.

Method Application.WorkspaceSaveAs, uses xbx xsi
  local dResult:DWORD, cDir[ADE_PATH_CHARS]:CHR, cName[MAX_PATH]:CHR

  SetObject xsi
  mov dResult, FALSE
  ;Start in the folder of the solution or of its first project
  invoke AppSaveDlgPlace, xsi, addr cDir, addr cName, $OfsCStr(".adewsp")
  OCall xsi.FileDialogSave, MSG_FD_SAVE_WSP_AS, $OfsCStrW("adewsp"), \
                            offset WspSpec, WspSpecCount, 1, addr cDir, addr cName
  .if xax != NULL
    mov xbx, xax
    OCall xsi.WorkspaceSave, xbx
    mov dResult, eax
    .if eax == FALSE
      invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_WSP_WRITE_FAIL, xbx, NULL, NULL
    .endif
    invoke StrDispose, xbx
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Curtain: while a workspace is switched, a snapshot of the main window is shown at its old place
; with a "Loading workspace..." panel and a spinner, and the main window itself is cloaked (DWM:
; invisible, but drawn and laid out normally). It is resized, filled and drawn unseen, then
; uncloaked and the snapshot removed: the finished result appears at once. No WM_SETREDRAW on the
; top level window, which breaks moving and resizing it.
; The curtain runs in its own thread with its own message loop: the spinner keeps turning while
; the main thread is busy loading.
; Without DWM cloaking (Windows 7), the snapshot only covers the window (AppCurtainCover).

.data
dCurtainClassReady  DWORD     FALSE
hCurtainWnd         HWND      0
hCurtainBmp         HBITMAP   0
hCurtainThread      HANDLE    0
hCurtainReady       HANDLE    0
CurtainRect         RECT      <0, 0, 0, 0>              ;Screen position of the curtain window
CurtainBmpPos       POINT     <0, 0>                    ;Snapshot position in the curtain
CurtainBmpSize      POINT     <0, 0>
dCurtainCloaked     DWORD     FALSE                     ;The main window is cloaked
dCurtainStep        DWORD     0                         ;Spinner position 0..11
dCurtainDpi         DWORD     96
hCurtainCaretWnd    HWND      0                         ;Window whose caret AppFreeze hid
hCurtainMainWnd     HWND      0                         ;Main window covered by the curtain
dCurtainFg          DWORD     TRUE                      ;The main window was the foreground window
dCurtainPanelW      DWORD     112                       ;Panel size in pixels (AppFreeze)
dCurtainPanelH      DWORD     112
CurtainTextSize     SIZE_     <0, 0>
cCurtainText        CHR       256 dup(0)                ;"Loading workspace..." or cCurtainCustom
cCurtainCustom      CHR       256 dup(0)                ;Text of the next AppFreeze (script) or empty
;Spinner dot directions (sin, cos) * 1000, clockwise from 12 o'clock
CurtainSin          SDWORD    0, 500, 866, 1000, 866, 500, 0, -500, -866, -1000, -866, -500
CurtainCos          SDWORD    1000, 866, 500, 0, -500, -866, -1000, -866, -500, 0, 500, 866
.code

AppDwmFlushProc     typedef proto
PAppDwmFlushProc    typedef ptr AppDwmFlushProc
AppDwmGetAttrProc   typedef proto :HWND, :DWORD, :POINTER, :DWORD
PAppDwmGetAttrProc  typedef ptr AppDwmGetAttrProc

CURTAIN_TIMER       equ   1
CURTAIN_PANEL_H     equ   72                            ;Panel height (96 DPI): spinner square left
CURTAIN_TEXT_GAP    equ   24                            ;Right margin of the text

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCloak
; Purpose:    Cloak or uncloak a top level window (DWMWA_CLOAK, Windows 8+). A cloaked window is
;             not shown, but it is visible for Windows: it is moved, resized and drawn normally.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: TRUE = cloak, FALSE = uncloak.
; Return:     eax = TRUE if succeeded.

AppCloak proc uses xbx hWnd:HWND, dCloak:DWORD
  local pDwmSetAttribute:PNCDwmSetAttributeProc, pDwmFlush:PAppDwmFlushProc, dValue:DWORD

  invoke GetModuleHandle, $OfsCStr("dwmapi.dll")
  .if xax == NULL
    invoke LoadLibrary, $OfsCStr("dwmapi.dll")
  .endif
  .if xax == NULL
    xor eax, eax
    ret
  .endif
  mov xbx, xax
  .if dCloak == FALSE
    invoke GetProcAddress, xbx, $OfsCStrA("DwmFlush")   ;Everything drawn is composed first
    .if xax != NULL
      mov pDwmFlush, xax
      invoke pDwmFlush
    .endif
  .endif
  invoke GetProcAddress, xbx, addr szNCDwmSetWindowAttribute
  .if xax == NULL
    xor eax, eax
    ret
  .endif
  mov pDwmSetAttribute, xax
  m2m dValue, dCloak, eax
  invoke pDwmSetAttribute, hWnd, 13, addr dValue, sizeof(DWORD)   ;DWMWA_CLOAK
  .if eax == S_OK
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
AppCloak endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppVisibleRect
; Purpose:    Get the visible screen rectangle of a top level window. Since Windows 10, the window
;             RECT includes the invisible resize borders (DWM shadow area). They are not drawn by
;             PrintWindow (black) and must not be covered by the curtain.
;             A window with a custom frame (NC_THEME, NCF_KEEP_SIZE) clips these borders away with
;             a window region: then the region box is the visible part. Otherwise the DWM reports
;             it (DWMWA_EXTENDED_FRAME_BOUNDS).
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> RECT.
; Return:     Nothing.

AppVisibleRect proc uses xbx hWnd:HWND, pRect:ptr RECT
  local pDwmGetAttribute:PAppDwmGetAttrProc, Bounds:RECT, WRect:RECT

  invoke GetWindowRect, hWnd, addr WRect
  invoke CopyRect, pRect, addr WRect

  ;Window region (window coordinates)
  invoke GetWindowRgnBox, hWnd, addr Bounds
  .if eax == SIMPLEREGION || eax == COMPLEXREGION
    mov eax, Bounds.right
    mov ecx, Bounds.bottom
    .if SDWORD ptr eax > Bounds.left && SDWORD ptr ecx > Bounds.top
      mov eax, WRect.left
      add Bounds.left, eax
      add Bounds.right, eax
      mov eax, WRect.top
      add Bounds.top, eax
      add Bounds.bottom, eax
      invoke IntersectRect, pRect, addr Bounds, addr WRect
      ret
    .endif
  .endif

  ;DWM frame bounds (screen coordinates)
  invoke GetModuleHandle, $OfsCStr("dwmapi.dll")
  .if xax == NULL
    invoke LoadLibrary, $OfsCStr("dwmapi.dll")
  .endif
  .if xax != NULL
    invoke GetProcAddress, xax, $OfsCStrA("DwmGetWindowAttribute")
    .if xax != NULL
      mov pDwmGetAttribute, xax
      invoke pDwmGetAttribute, hWnd, 9, addr Bounds, sizeof(RECT)   ;DWMWA_EXTENDED_FRAME_BOUNDS
      .if eax == S_OK
        mov eax, Bounds.right
        mov ecx, Bounds.bottom
        .if SDWORD ptr eax > Bounds.left && SDWORD ptr ecx > Bounds.top
          invoke CopyRect, pRect, addr Bounds
        .endif
      .endif
    .endif
  .endif
  ret
AppVisibleRect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCurtainFont
; Purpose:    Create the font of the curtain panel (Segoe UI, 10 pt at the screen DPI).
; Arguments:  None.
; Return:     xax = HFONT (DeleteObject when done).

AppCurtainFont proc
  mov eax, dCurtainDpi
  mov ecx, 10                                           ;10 pt
  mul ecx
  mov ecx, 72
  div ecx
  neg eax
  invoke CreateFont, eax, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, \
                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                     DEFAULT_PITCH, $OfsCStr("Segoe UI")
  ret
AppCurtainFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCurtainPanel
; Purpose:    Get the rectangle of the "Loading" panel in curtain client coordinates. It is centered
;             on the snapshot.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

AppCurtainPanel proc uses xbx pRect:ptr RECT
  local dPnlW:DWORD, dPnlH:DWORD

  m2m dPnlW, dCurtainPanelW, eax
  m2m dPnlH, dCurtainPanelH, eax
  mov xbx, pRect
  mov eax, CurtainBmpSize.x
  sub eax, dPnlW
  sar eax, 1
  add eax, CurtainBmpPos.x
  mov [xbx].RECT.left, eax
  add eax, dPnlW
  mov [xbx].RECT.right, eax
  mov eax, CurtainBmpSize.y
  sub eax, dPnlH
  sar eax, 1
  add eax, CurtainBmpPos.y
  mov [xbx].RECT.top, eax
  add eax, dPnlH
  mov [xbx].RECT.bottom, eax
  ret
AppCurtainPanel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCurtainDrawPanel
; Purpose:    Draw the panel: the snapshot below it, darkened in a rounded rectangle (translucent,
;             no opaque box), the spinner (12 dots, the newest one brightest) and the text.
; Arguments:  Arg1: DC (panel sized, origin = panel top left).
;             Arg2: -> Panel RECT in curtain client coordinates.
; Return:     Nothing.

AppCurtainDrawPanel proc uses xbx xdi hDC:HDC, pPanel:ptr RECT
  local Rct:RECT, hBrush:HBRUSH, hPrvPen:HPEN, hPrvBrush:HBRUSH, hFont:HFONT, hPrvFont:HFONT
  local dCentX:DWORD, dCentY:DWORD, dRadius:DWORD, dDotR:DWORD, dDotX:DWORD, dDotY:DWORD
  local dPnlW:DWORD, dPnlH:DWORD, dSrcX:DWORD, dSrcY:DWORD, dCorner:DWORD
  local hSrcDC:HDC, hPrvSrc:HBITMAP, hTmpBmp:HBITMAP, hRgn:HRGN, Blend:BLENDFUNCTION

  mov xbx, pPanel
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov dPnlW, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov dPnlH, eax

  ;What is below the panel: MDI color and the snapshot
  mov Rct.left, 0
  mov Rct.top, 0
  m2m Rct.right, dPnlW, eax
  m2m Rct.bottom, dPnlH, eax
  mov hBrush, $invoke(GetSysColorBrush, COLOR_APPWORKSPACE)
  invoke FillRect, hDC, addr Rct, hBrush
  .if hCurtainBmp != 0
    mov eax, [xbx].RECT.left
    sub eax, CurtainBmpPos.x
    mov dSrcX, eax
    mov eax, [xbx].RECT.top
    sub eax, CurtainBmpPos.y
    mov dSrcY, eax
    mov hSrcDC, $invoke(CreateCompatibleDC, hDC)
    mov hPrvSrc, $invoke(SelectObject, hSrcDC, hCurtainBmp)
    invoke BitBlt, hDC, 0, 0, dPnlW, dPnlH, hSrcDC, dSrcX, dSrcY, SRCCOPY
    invoke SelectObject, hSrcDC, hPrvSrc
    invoke DeleteDC, hSrcDC
  .endif

  ;Rounded, translucent dark area (everything below stays clipped to it)
  mov dCorner, $32($invoke(MulDiv, 16, dCurtainDpi, 96))
  mov eax, dPnlW
  inc eax
  mov Rct.right, eax                                    ;No registers as invoke arguments
  mov eax, dPnlH
  inc eax
  mov Rct.bottom, eax
  mov hRgn, $invoke(CreateRoundRectRgn, 0, 0, Rct.right, Rct.bottom, dCorner, dCorner)
  invoke SelectClipRgn, hDC, hRgn
  mov hSrcDC, $invoke(CreateCompatibleDC, hDC)
  mov hTmpBmp, $invoke(CreateCompatibleBitmap, hDC, 1, 1)
  mov hPrvSrc, $invoke(SelectObject, hSrcDC, hTmpBmp)
  invoke SetPixel, hSrcDC, 0, 0, 00585858h            ;Mid gray: visible on dark and light themes
  mov Blend.BlendOp, AC_SRC_OVER
  mov Blend.BlendFlags, 0
  mov Blend.SourceConstantAlpha, 225
  mov Blend.AlphaFormat, 0
  invoke AlphaBlend, hDC, 0, 0, dPnlW, dPnlH, hSrcDC, 0, 0, 1, 1, Blend
  invoke SelectObject, hSrcDC, hPrvSrc
  invoke DeleteObject, hTmpBmp
  invoke DeleteDC, hSrcDC
  mov hBrush, $invoke(CreateSolidBrush, 00909090h)      ;Light edge
  invoke FrameRgn, hDC, hRgn, hBrush, 1, 1
  invoke DeleteObject, hBrush

  ;Spinner
  mov dRadius, $32($invoke(MulDiv, 15, dCurtainDpi, 96)) ;Circle radius
  mov dDotR, $32($invoke(MulDiv, 3, dCurtainDpi, 96))    ;Dot radius
  ;Spinner in the square at the left, the text to its right
  mov eax, dPnlH
  shr eax, 1
  mov dCentY, eax
  mov dCentX, eax
  mov hPrvPen, $invoke(SelectObject, hDC, $invoke(GetStockObject, NULL_PEN))
  xor edi, edi
  .while edi < 12
    ;Age of the dot: 0 = newest (brightest)
    mov eax, dCurtainStep
    sub eax, edi
    add eax, 12
    xor edx, edx
    mov ecx, 12
    div ecx
    imul eax, edx, 14
    neg eax
    add eax, 255                                        ;255 .. 101
    mov ecx, eax
    shl ecx, 8
    or eax, ecx
    shl ecx, 8
    or eax, ecx                                         ;RGB(gray, gray, gray)
    mov hBrush, $invoke(CreateSolidBrush, eax)
    mov hPrvBrush, $invoke(SelectObject, hDC, hBrush)
    lea xbx, CurtainSin
    mov eax, [xbx + sizeof(SDWORD)*xdi]
    mov dDotX, $32($invoke(MulDiv, dRadius, eax, 1000))
    mov eax, dCentX
    add dDotX, eax
    lea xbx, CurtainCos
    mov eax, [xbx + sizeof(SDWORD)*xdi]
    mov dDotY, $32($invoke(MulDiv, dRadius, eax, 1000))
    mov eax, dCentY
    sub eax, dDotY
    mov dDotY, eax
    mov eax, dDotX
    sub eax, dDotR
    mov Rct.left, eax
    mov eax, dDotX
    add eax, dDotR
    inc eax
    mov Rct.right, eax
    mov eax, dDotY
    sub eax, dDotR
    mov Rct.top, eax
    mov eax, dDotY
    add eax, dDotR
    inc eax
    mov Rct.bottom, eax
    invoke Ellipse, hDC, Rct.left, Rct.top, Rct.right, Rct.bottom
    invoke SelectObject, hDC, hPrvBrush
    invoke DeleteObject, hBrush
    inc edi
  .endw
  invoke SelectObject, hDC, hPrvPen

  ;Text
  mov hFont, $invoke(AppCurtainFont)
  mov hPrvFont, $invoke(SelectObject, hDC, hFont)
  invoke SetBkMode, hDC, TRANSPARENT
  invoke SetTextColor, hDC, 00FFFFFFh
  m2m Rct.left, dPnlH, eax                              ;Right of the spinner square
  mov Rct.top, 0
  m2m Rct.right, dPnlW, eax
  m2m Rct.bottom, dPnlH, eax
  invoke DrawText, hDC, offset cCurtainText, -1, addr Rct, DT_SINGLELINE or DT_VCENTER or DT_LEFT
  invoke SelectObject, hDC, hPrvFont
  invoke DeleteObject, hFont

  invoke SelectClipRgn, hDC, NULL
  invoke DeleteObject, hRgn
  ret
AppCurtainDrawPanel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCurtainProc
; Purpose:    Window procedure of the curtain: snapshot, the rest with the MDI color, the panel.
; Arguments:  Window procedure arguments.
; Return:     Depends on the message.

AppCurtainProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, Rct:RECT, Panel:RECT, hMemDC:HDC, hPrvBmp:HBITMAP, hBrush:HBRUSH
  local hPnlBmp:HBITMAP, dPnlW:DWORD, dPnlH:DWORD

  .if uMsg == WM_PAINT
    invoke BeginPaint, hWnd, addr PS
    invoke AppCurtainPanel, addr Panel
    ;Everything except the panel (drawn at once below: no flicker)
    invoke SaveDC, PS.hdc
    invoke ExcludeClipRect, PS.hdc, Panel.left, Panel.top, Panel.right, Panel.bottom
    invoke GetClientRect, hWnd, addr Rct
    mov hBrush, $invoke(GetSysColorBrush, COLOR_APPWORKSPACE)
    invoke FillRect, PS.hdc, addr Rct, hBrush
    .if hCurtainBmp != 0
      mov hMemDC, $invoke(CreateCompatibleDC, PS.hdc)
      mov hPrvBmp, $invoke(SelectObject, hMemDC, hCurtainBmp)
      invoke BitBlt, PS.hdc, CurtainBmpPos.x, CurtainBmpPos.y, CurtainBmpSize.x, CurtainBmpSize.y, \
                     hMemDC, 0, 0, SRCCOPY
      invoke SelectObject, hMemDC, hPrvBmp
      invoke DeleteDC, hMemDC
    .endif
    invoke RestoreDC, PS.hdc, -1
    ;Panel, drawn in memory
    mov eax, Panel.right
    sub eax, Panel.left
    mov dPnlW, eax
    mov eax, Panel.bottom
    sub eax, Panel.top
    mov dPnlH, eax
    mov hMemDC, $invoke(CreateCompatibleDC, PS.hdc)
    mov hPnlBmp, $invoke(CreateCompatibleBitmap, PS.hdc, dPnlW, dPnlH)
    mov hPrvBmp, $invoke(SelectObject, hMemDC, hPnlBmp)
    invoke AppCurtainDrawPanel, hMemDC, addr Panel
    invoke BitBlt, PS.hdc, Panel.left, Panel.top, dPnlW, dPnlH, hMemDC, 0, 0, SRCCOPY
    invoke SelectObject, hMemDC, hPrvBmp
    invoke DeleteObject, hPnlBmp
    invoke DeleteDC, hMemDC
    invoke EndPaint, hWnd, addr PS
    xor eax, eax
  .elseif uMsg == WM_TIMER
    mov eax, dCurtainStep
    inc eax
    .if eax >= 12
      xor eax, eax
    .endif
    mov dCurtainStep, eax
    invoke AppCurtainPanel, addr Panel
    invoke InvalidateRect, hWnd, addr Panel, FALSE
    ;Taskbar button or Alt+Tab while the main thread is busy: the main window becomes the
    ;  foreground window, but it can't come to the front (cloaked, its thread doesn't process the
    ;  activation) and the curtain isn't owned by it. The curtain is brought to the front instead,
    ;  once per activation (it must not cover a dialog the main thread shows later).
    invoke GetForegroundWindow
    .if xax != 0 && xax == hCurtainMainWnd
      .if dCurtainFg == FALSE
        mov dCurtainFg, TRUE
        invoke SetWindowPos, hWnd, HWND_TOP, 0, 0, 0, 0, \
                             SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE or SWP_NOOWNERZORDER
      .endif
    .else
      mov dCurtainFg, FALSE
    .endif
    xor eax, eax
  .elseif uMsg == WM_ERASEBKGND
    mov eax, 1
  .elseif uMsg == WM_MOUSEACTIVATE
    ;A click on the curtain brings it to the front (WS_EX_NOACTIVATE: Windows doesn't do it).
    ;  The cloaked main window is raised too, asynchronously (its thread is busy): it is then
    ;  in front when it is uncloaked. Not without cloaking: it would cover the curtain.
    .if dCurtainCloaked != FALSE && hCurtainMainWnd != 0
      invoke SetWindowPos, hCurtainMainWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or \
                           SWP_NOACTIVATE or SWP_NOOWNERZORDER or SWP_ASYNCWINDOWPOS
    .endif
    invoke SetWindowPos, hWnd, HWND_TOP, 0, 0, 0, 0, \
                         SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE or SWP_NOOWNERZORDER
    mov eax, MA_NOACTIVATE
  .elseif uMsg == WM_SETCURSOR
    ;Normal arrow: this thread is responsive, so Windows shows no busy cursor over the curtain
    invoke SetCursor, $invoke(LoadCursor, NULL, IDC_ARROW)
    mov eax, TRUE
  .elseif uMsg == WM_DESTROY
    invoke KillTimer, hWnd, CURTAIN_TIMER
    invoke PostQuitMessage, 0
    xor eax, eax
  .else
    invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  .endif
  ret
AppCurtainProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCurtainThread
; Purpose:    Thread of the curtain window: create it, signal hCurtainReady and run its message
;             loop until it is closed (WM_CLOSE from AppThaw).
; Arguments:  Arg1: Not used.
; Return:     eax = Zero.

AppCurtainThread proc pParam:POINTER
  local WC:WNDCLASSEX, Msg:MSG, dPnlW:DWORD, dPnlH:DWORD

  ANNOTATION use:pParam

  .if dCurtainClassReady == FALSE
    invoke MemZero, addr WC, sizeof(WNDCLASSEX)
    mov WC.cbSize, sizeof(WNDCLASSEX)
    mov xax, offset AppCurtainProc
    mov WC.lpfnWndProc, xax
    m2m WC.hInstance, hInstance, xax
    mov WC.hCursor, $invoke(LoadCursor, NULL, IDC_ARROW)   ;Normal arrow (WM_SETCURSOR)
    mov xax, $OfsCStr("ADE_Curtain")
    mov WC.lpszClassName, xax
    invoke RegisterClassEx, addr WC
    mov dCurtainClassReady, TRUE
  .endif
  mov eax, CurtainRect.right
  sub eax, CurtainRect.left
  mov dPnlW, eax
  mov eax, CurtainRect.bottom
  sub eax, CurtainRect.top
  mov dPnlH, eax
  ;Not owned: the main window is cloaked and belongs to another thread
  invoke CreateWindowEx, WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE, $OfsCStr("ADE_Curtain"), NULL, \
                         WS_POPUP, CurtainRect.left, CurtainRect.top, dPnlW, dPnlH, \
                         NULL, 0, hInstance, NULL
  mov hCurtainWnd, xax
  .if xax != 0
    invoke SetWindowPos, hCurtainWnd, HWND_TOP, 0, 0, 0, 0, \
                         SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE or SWP_SHOWWINDOW
    invoke UpdateWindow, hCurtainWnd
    invoke SetTimer, hCurtainWnd, CURTAIN_TIMER, 80, NULL
  .endif
  invoke SetEvent, hCurtainReady
  .if hCurtainWnd != 0
    .while TRUE
      invoke GetMessage, addr Msg, 0, 0, 0
      .break .if eax == 0 || eax == -1
      invoke DispatchMessage, addr Msg
    .endw
  .endif
  xor eax, eax
  ret
AppCurtainThread endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCurtainMeasure
; Purpose:    Compute the panel size from cCurtainText: spinner square at the left + text width +
;             margin (square without text). dCurtainDpi must be set.
; Arguments:  None.
; Return:     Nothing.

AppCurtainMeasure proc
  local hScrDC:HDC, hFont:HFONT, hPrvFont:HFONT, dChars:DWORD

  mov dCurtainPanelH, $32($invoke(MulDiv, CURTAIN_PANEL_H, dCurtainDpi, 96))
  m2m dCurtainPanelW, dCurtainPanelH, eax
  mov CurtainTextSize.cx_, 0
  mov CurtainTextSize.cy, 0
  .if cCurtainText != 0
    mov hScrDC, $invoke(GetDC, NULL)
    mov hFont, $invoke(AppCurtainFont)
    mov hPrvFont, $invoke(SelectObject, hScrDC, hFont)
    invoke StrLength, offset cCurtainText
    mov dChars, eax
    invoke GetTextExtentPoint32, hScrDC, offset cCurtainText, dChars, offset CurtainTextSize
    invoke SelectObject, hScrDC, hPrvFont
    invoke DeleteObject, hFont
    invoke ReleaseDC, NULL, hScrDC
    mov eax, $32($invoke(MulDiv, CURTAIN_TEXT_GAP, dCurtainDpi, 96))
    add eax, CurtainTextSize.cx_
    add dCurtainPanelW, eax
  .endif
  ret
AppCurtainMeasure endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCurtainSetText
; Purpose:    Set the text of the curtain panel. Before AppFreeze, it replaces the default text
;             ("Loading workspace..."). While the curtain is shown, the panel is updated at once.
; Arguments:  Arg1: -> Text or NULL (back to the default text for the next AppFreeze).
; Return:     Nothing.

AppCurtainSetText proc pText:PSTRING
  .if pText != NULL
    invoke StrCCopy, offset cCurtainCustom, pText, lengthof cCurtainCustom - 1
  .else
    mov cCurtainCustom, 0
  .endif
  .if hCurtainWnd != 0 && pText != NULL
    invoke StrCCopy, offset cCurtainText, offset cCurtainCustom, lengthof cCurtainText - 1
    invoke AppCurtainMeasure
    invoke InvalidateRect, hCurtainWnd, NULL, FALSE     ;Snapshot + panel of the new size
  .endif
  ret
AppCurtainSetText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppFreeze
; Purpose:    Show the curtain (snapshot + "Loading" panel) and cloak the main window. Freezes
;             nest: only the first one acts, only the last AppThaw removes the curtain.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.
; Note:       A main window that is not visible yet (start) or minimized is not covered.

AppFreeze proc uses xbx xsi pApp:POINTER
  local hScrDC:HDC, hMemDC:HDC, hPrvBmp:HBITMAP, dWidth:DWORD, dHeight:DWORD
  local WndRect:RECT, hFullDC:HDC, hFullBmp:HBITMAP, hPrvFull:HBITMAP, dFullW:DWORD, dFullH:DWORD
  local sdSrcX:SDWORD, sdSrcY:SDWORD, dPrinted:DWORD

  mov xsi, pApp
  inc [xsi].$Obj(Application).dFrameFreeze
  .if [xsi].$Obj(Application).dFrameFreeze != 1
    ret
  .endif
  mov [xsi].$Obj(Application).dWspFrozen, FALSE
  invoke IsWindowVisible, [xsi].$Obj(Application).hWnd
  .if eax == FALSE
    ret
  .endif
  invoke IsIconic, [xsi].$Obj(Application).hWnd
  .if eax != FALSE
    ret
  .endif

  ;No blinking text caret in the snapshot (and none while the curtain is shown)
  mov hCurtainCaretWnd, $invoke(GetFocus)
  .if xax != 0
    invoke HideCaret, hCurtainCaretWnd
    .if eax == FALSE
      mov hCurtainCaretWnd, 0                           ;No caret there
    .endif
  .endif

  ;Snapshot of the visible screen area of the main window (without the invisible borders)
  invoke GetWindowRect, [xsi].$Obj(Application).hWnd, addr WndRect
  invoke AppVisibleRect, [xsi].$Obj(Application).hWnd, addr [xsi].$Obj(Application).FreezeRect
  invoke CopyRect, offset CurtainRect, addr [xsi].$Obj(Application).FreezeRect
  mov eax, CurtainRect.right
  sub eax, CurtainRect.left
  mov dWidth, eax
  mov CurtainBmpSize.x, eax
  mov eax, CurtainRect.bottom
  sub eax, CurtainRect.top
  mov dHeight, eax
  mov CurtainBmpSize.y, eax
  mov CurtainBmpPos.x, 0
  mov CurtainBmpPos.y, 0
  mov dCurtainStep, 0
  mov hScrDC, $invoke(GetDC, NULL)
  m2m dCurtainDpi, dAdeDpi, eax                         ;DPI of ADE (ADE_Dpi.inc)
  mov hMemDC, $invoke(CreateCompatibleDC, hScrDC)
  mov hCurtainBmp, $invoke(CreateCompatibleBitmap, hScrDC, dWidth, dHeight)
  mov hPrvBmp, $invoke(SelectObject, hMemDC, hCurtainBmp)
  ;The main window itself, not the screen: a menu that is still fading out (e.g. the selected
  ;  entry of the recent workspaces) or another window in front must not be in the snapshot.
  ;  PW_RENDERFULLCONTENT (2): DWM content, including the own non-client area.
  ;  PrintWindow draws the whole window RECT: the visible part is copied from it.
  mov eax, WndRect.right
  sub eax, WndRect.left
  mov dFullW, eax
  mov eax, WndRect.bottom
  sub eax, WndRect.top
  mov dFullH, eax
  mov hFullDC, $invoke(CreateCompatibleDC, hScrDC)
  mov hFullBmp, $invoke(CreateCompatibleBitmap, hScrDC, dFullW, dFullH)
  mov hPrvFull, $invoke(SelectObject, hFullDC, hFullBmp)
  invoke PrintWindow, [xsi].$Obj(Application).hWnd, hFullDC, 2
  mov dPrinted, eax
  .if eax != FALSE
    mov eax, CurtainRect.left
    sub eax, WndRect.left
    mov sdSrcX, eax                                     ;No registers as invoke arguments
    mov eax, CurtainRect.top
    sub eax, WndRect.top
    mov sdSrcY, eax
    invoke BitBlt, hMemDC, 0, 0, dWidth, dHeight, hFullDC, sdSrcX, sdSrcY, SRCCOPY
  .endif
  invoke SelectObject, hFullDC, hPrvFull
  invoke DeleteObject, hFullBmp
  invoke DeleteDC, hFullDC
  .if dPrinted == FALSE                                 ;Not supported => copy the screen
    invoke BitBlt, hMemDC, 0, 0, dWidth, dHeight, hScrDC, CurtainRect.left, CurtainRect.top, \
                   SRCCOPY or 40000000h              ;CAPTUREBLT: layered windows too
  .endif
  invoke SelectObject, hMemDC, hPrvBmp
  invoke DeleteDC, hMemDC
  invoke ReleaseDC, NULL, hScrDC
  ;Text: set by AppCurtainSetText (e.g. a script) or the default "Loading workspace..."
  .if cCurtainCustom != 0
    invoke StrCCopy, offset cCurtainText, offset cCurtainCustom, lengthof cCurtainText - 1
  .else
    invoke AppStrLoad, MSG_WSP_LOADING, offset cCurtainText, lengthof cCurtainText
  .endif
  invoke AppCurtainMeasure                              ;Panel size

  ;Curtain window in its own thread
  mov hCurtainWnd, 0
  m2m hCurtainMainWnd, [xsi].$Obj(Application).hWnd, xax
  mov dCurtainFg, TRUE                                  ;The curtain starts at the top
  mov hCurtainReady, $invoke(CreateEvent, NULL, TRUE, FALSE, NULL)
  mov hCurtainThread, $invoke(CreateThread, NULL, 0, offset AppCurtainThread, NULL, 0, NULL)
  .if hCurtainThread != 0
    invoke WaitForSingleObject, hCurtainReady, 3000
  .endif
  invoke CloseHandle, hCurtainReady
  mov hCurtainReady, 0

  .if hCurtainWnd != 0
    mov [xsi].$Obj(Application).dWspFrozen, TRUE
    mov dCurtainCloaked, $32($invoke(AppCloak, [xsi].$Obj(Application).hWnd, TRUE))
  .else
    .if hCurtainThread != 0
      invoke WaitForSingleObject, hCurtainThread, 3000
      invoke CloseHandle, hCurtainThread
      mov hCurtainThread, 0
    .endif
    invoke DeleteObject, hCurtainBmp
    mov hCurtainBmp, 0
    .if hCurtainCaretWnd != 0                           ;No curtain => caret back at once
      invoke ShowCaret, hCurtainCaretWnd
      mov hCurtainCaretWnd, 0
    .endif
  .endif
  ret
AppFreeze endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppCurtainCover
; Purpose:    Enlarge the curtain if the main window got bigger or moved (workspace placement).
;             Only needed without cloaking: then the snapshot must hide the window below.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppCurtainCover proc uses xsi pApp:POINTER
  local NewRect:RECT, UnionRct:RECT

  mov xsi, pApp
  .if hCurtainWnd == 0 || dCurtainCloaked != FALSE      ;Cloaked: the desktop shows around it
    ret
  .endif
  invoke AppVisibleRect, [xsi].$Obj(Application).hWnd, addr NewRect
  invoke UnionRect, addr UnionRct, addr NewRect, addr [xsi].$Obj(Application).FreezeRect
  mov eax, [xsi].$Obj(Application).FreezeRect.left
  sub eax, UnionRct.left
  mov CurtainBmpPos.x, eax
  mov eax, [xsi].$Obj(Application).FreezeRect.top
  sub eax, UnionRct.top
  mov CurtainBmpPos.y, eax
  mov eax, UnionRct.right
  sub eax, UnionRct.left
  mov UnionRct.right, eax                               ;Width
  mov eax, UnionRct.bottom
  sub eax, UnionRct.top
  mov UnionRct.bottom, eax                              ;Height
  invoke SetWindowPos, hCurtainWnd, HWND_TOP, UnionRct.left, UnionRct.top, \
                       UnionRct.right, UnionRct.bottom, SWP_NOACTIVATE
  invoke InvalidateRect, hCurtainWnd, NULL, FALSE
  ret
AppCurtainCover endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppThaw
; Purpose:    End an AppFreeze. The last one draws the main window completely, uncloaks it and
;             closes the curtain: the finished result appears at once.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppThaw proc uses xsi pApp:POINTER
  mov xsi, pApp
  .if [xsi].$Obj(Application).dFrameFreeze == 0
    ret
  .endif
  dec [xsi].$Obj(Application).dFrameFreeze
  .if ZERO? && [xsi].$Obj(Application).dWspFrozen != FALSE
    mov [xsi].$Obj(Application).dWspFrozen, FALSE
    invoke RedrawWindow, [xsi].$Obj(Application).hWnd, NULL, 0, \
                         RDW_ERASE or RDW_FRAME or RDW_INVALIDATE or RDW_ALLCHILDREN or RDW_UPDATENOW
    invoke GdiFlush
    .if dCurtainCloaked != FALSE
      invoke AppCloak, [xsi].$Obj(Application).hWnd, FALSE
      mov dCurtainCloaked, FALSE
    .endif
    .if hCurtainWnd != 0
      invoke PostMessage, hCurtainWnd, WM_CLOSE, 0, 0
    .endif
    .if hCurtainThread != 0
      invoke WaitForSingleObject, hCurtainThread, 3000
      invoke CloseHandle, hCurtainThread
      mov hCurtainThread, 0
    .endif
    mov hCurtainWnd, 0
    .if hCurtainBmp != 0
      invoke DeleteObject, hCurtainBmp
      mov hCurtainBmp, 0
    .endif
    ;The caret hidden by AppFreeze: only if that window still has it (it may be closed now,
    ;  the Editors of the new workspace create their own carets)
    .if hCurtainCaretWnd != 0
      invoke IsWindow, hCurtainCaretWnd
      .if eax != FALSE
        invoke ShowCaret, hCurtainCaretWnd
      .endif
      mov hCurtainCaretWnd, 0
    .endif
    ;The focus was set while the main window was cloaked
    mov xax, [xsi].$Obj(Application).pClientWnd
    invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    .if xax != 0
      invoke SetFocus, xax
    .endif
  .endif
  ret
AppThaw endp


; --------------------------------------------------------------------------------------------------
; Workspace file check
; DiskStream.BinRead32 returns an undefined value without an error when it reads behind the end of
; the file, and the counts in the file are used as loop counts. A truncated or damaged file would
; therefore load garbage. WspCheckFile walks through the complete file layout before anything is
; closed or loaded: all counts must be plausible and the data must end exactly at the file end.

WSP_MAX_FILE_SIZE   equ   16*1024*1024                  ;Plausibility limits
WSP_MAX_ITEMS       equ   4096                          ;Projects, Editors
WSP_MAX_FOLDS       equ   10000000                      ;Collapsed blocks of an Editor
WSP_MAX_PANES       equ   16                            ;Panes of an Editor
WSP_MAX_STR_BYTES   equ   65536                         ;Stored string (file name)

WSPCHECK struct
  pData             POINTER   ?                         ;File content
  dSize             DWORD     ?                         ;File size
  dPos              DWORD     ?                         ;Read position
  dError            DWORD     ?                         ;TRUE if damaged
WSPCHECK ends

; --------------------------------------------------------------------------------------------------
; Procedure:  WspChkSkip
; Purpose:    Advance the read position of a WSPCHECK.
; Arguments:  Arg1: -> WSPCHECK.
;             Arg2: Number of bytes.
; Return:     Nothing. dError is set if the bytes are not available.

WspChkSkip proc pChk:ptr WSPCHECK, dBytes:DWORD
  mov xcx, pChk
  mov eax, [xcx].WSPCHECK.dSize
  sub eax, [xcx].WSPCHECK.dPos                          ;Remaining bytes
  .if dBytes > eax
    mov [xcx].WSPCHECK.dError, TRUE
    mov eax, [xcx].WSPCHECK.dSize
    mov [xcx].WSPCHECK.dPos, eax
  .else
    mov eax, dBytes
    add [xcx].WSPCHECK.dPos, eax
  .endif
  ret
WspChkSkip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WspChkU32
; Purpose:    Read a DWORD of a WSPCHECK.
; Arguments:  Arg1: -> WSPCHECK.
; Return:     eax = Value (zero and dError set if it is not available).

WspChkU32 proc pChk:ptr WSPCHECK
  mov xcx, pChk
  mov eax, [xcx].WSPCHECK.dSize
  sub eax, [xcx].WSPCHECK.dPos
  .if eax < sizeof(DWORD)
    mov [xcx].WSPCHECK.dError, TRUE
    mov eax, [xcx].WSPCHECK.dSize
    mov [xcx].WSPCHECK.dPos, eax
    xor eax, eax
    ret
  .endif
  mov edx, [xcx].WSPCHECK.dPos
  add [xcx].WSPCHECK.dPos, sizeof(DWORD)
  mov xcx, [xcx].WSPCHECK.pData
  mov eax, [xcx + xdx]
  ret
WspChkU32 endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WspChkStr
; Purpose:    Read over a string written with Stream.StrWrite (byte size, then the bytes).
; Arguments:  Arg1: -> WSPCHECK.
; Return:     Nothing. dError is set if the string is not plausible.

WspChkStr proc pChk:ptr WSPCHECK
  local dBytes:DWORD

  invoke WspChkU32, pChk
  .if eax != 0
    mov dBytes, eax
    mov xcx, pChk
    .if eax > WSP_MAX_STR_BYTES || (eax & (sizeof(CHR) - 1))
      mov [xcx].WSPCHECK.dError, TRUE
    .else
      invoke WspChkSkip, pChk, dBytes
    .endif
  .endif
  ret
WspChkStr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WspCheckFile
; Purpose:    Check the complete layout of a workspace file (see the stream layout above).
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if the file can be loaded, otherwise FALSE.

WspCheckFile proc uses xbx xdi pFileName:PSTRING
  local Chk:WSPCHECK, hFile:HANDLE, dRead:DWORD, dCount:DWORD, dBytes:DWORD

  mov Chk.pData, NULL
  mov Chk.dSize, 0
  mov Chk.dPos, 0
  mov Chk.dError, TRUE                                  ;Until the file is read

  ;Read the whole file
  invoke CreateFile, pFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, \
                     FILE_ATTRIBUTE_NORMAL, 0
  .if xax == INVALID_HANDLE_VALUE
    xor eax, eax
    ret
  .endif
  mov hFile, xax
  invoke GetFileSize, hFile, NULL
  mov Chk.dSize, eax
  .if eax != 0FFFFFFFFh && eax >= 2*sizeof(DWORD) && eax <= WSP_MAX_FILE_SIZE
    MemAlloc eax
    mov Chk.pData, xax
    .if xax != NULL
      invoke ReadFile, hFile, Chk.pData, Chk.dSize, addr dRead, NULL
      mov ecx, dRead
      .if eax != FALSE && ecx == Chk.dSize
        mov Chk.dError, FALSE
      .endif
    .endif
  .endif
  invoke CloseHandle, hFile
  lea xbx, Chk                                          ;xbx -> WSPCHECK

  ;Header
  .if Chk.dError == FALSE
    invoke WspChkU32, xbx
    .if eax != WSP_MAGIC
      mov Chk.dError, TRUE
    .endif
    invoke WspChkU32, xbx
    .if eax != WSP_VERSION
      mov Chk.dError, TRUE
    .endif
  .endif

  ;Application: WINDOWPLACEMENT, pinned, splitter, 3 zoom factors, language
  .if Chk.dError == FALSE
    invoke WspChkSkip, xbx, sizeof(WINDOWPLACEMENT) + 6*sizeof(DWORD)
    ;Solution and projects
    invoke WspChkStr, xbx
    invoke WspChkU32, xbx
    mov dCount, eax
    .if eax > WSP_MAX_ITEMS
      mov Chk.dError, TRUE
    .endif
    .while dCount != 0 && Chk.dError == FALSE
      invoke WspChkStr, xbx
      dec dCount
    .endw
  .endif

  ;Editors
  .if Chk.dError == FALSE
    invoke WspChkU32, xbx
    mov dCount, eax
    .if eax > WSP_MAX_ITEMS
      mov Chk.dError, TRUE
    .endif
    .while dCount != 0 && Chk.dError == FALSE
      invoke WspChkStr, xbx                             ;File name
      invoke WspChkSkip, xbx, sizeof(WINDOWPLACEMENT) + 3*sizeof(DWORD)   ;+ split, focused pane
      invoke WspChkU32, xbx                             ;Collapsed blocks
      .if eax > WSP_MAX_FOLDS
        mov Chk.dError, TRUE
        .break
      .endif
      shl eax, 2
      mov dBytes, eax
      invoke WspChkSkip, xbx, dBytes
      invoke WspChkU32, xbx                             ;Panes: code + 4 View values each
      .if eax > WSP_MAX_PANES
        mov Chk.dError, TRUE
        .break
      .endif
      mov ecx, 5*sizeof(DWORD)
      mul ecx
      mov dBytes, eax
      invoke WspChkSkip, xbx, dBytes
      invoke WspChkSkip, xbx, 5*sizeof(DWORD)         ;Text selection
      dec dCount
    .endw
  .endif

  ;Maximized flag, toolbars, output zoom, View, signatures, then the end of the file
  .if Chk.dError == FALSE
    invoke WspChkU32, xbx
    mov dCount, 3                                     ;File, Edit, Window
    .while dCount != 0 && Chk.dError == FALSE
      invoke WspChkU32, xbx                           ;Button count
      .if eax > WSP_MAX_TBBUTTONS
        mov Chk.dError, TRUE
        .break
      .endif
      shl eax, 2
      mov dBytes, eax
      invoke WspChkSkip, xbx, dBytes
      dec dCount
    .endw
    invoke WspChkU32, xbx                             ;Zoom of the output pane
    .if Chk.dError == FALSE                           ;View, Output toolbar
      invoke WspChkU32, xbx                             ;View: hidden parts
      invoke WspChkU32, xbx                             ;Output toolbar: button count
      .if eax > WSP_MAX_TBBUTTONS
        mov Chk.dError, TRUE
      .else
        shl eax, 2
        mov dBytes, eax
        invoke WspChkSkip, xbx, dBytes
      .endif
    .endif
    .if Chk.dError == FALSE
      invoke WspChkSkip, xbx, 4*sizeof(DWORD)          ;Toolbar signatures
    .endif
    .if Chk.dError == FALSE
      invoke WspChkU32, xbx                             ;Frame state of the output pane
      .if eax > 2
        mov Chk.dError, TRUE
      .endif
    .endif
    mov eax, Chk.dPos
    .if eax != Chk.dSize
      mov Chk.dError, TRUE
    .endif
  .endif

  .if Chk.pData != NULL
    MemFree Chk.pData
  .endif
  xor eax, eax
  .if Chk.dError == FALSE
    inc eax
  .endif
  ret
WspCheckFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WspNeedsQuestions
; Purpose:    Check if closing the workspace may ask questions: an Editor with unsaved changes, a
;             solution or project with unsaved changes (an untitled solution is asked for) or an
;             untitled workspace with a solution (asked if it should be saved).
; Arguments:  Arg1: -> Application.
; Return:     eax = TRUE if a question may be shown, otherwise FALSE.

WspNeedsQuestions proc uses xbx xdi xsi pApp:POINTER
  mov xsi, pApp
  ;Solution and projects
  lea xbx, [xsi].$Obj(Application).SlnMgr
  .ifBitClr [xbx].$Obj(SolutionManager).dFlags, SMF_EMPTY
    .ifBitSet [xbx].$Obj(SolutionManager).dFlags, SMF_DIRTY
      mov eax, TRUE
      ret
    .endif
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .if xax != 0
      OCall xbx::SolutionManager.GetItemData, xax
      .if xax != NULL
        invoke SlnItemIsDirty, xbx, xax                 ;Solution or any of its projects
        .if eax != FALSE
          ret
        .endif
      .endif
    .endif
  .endif
  ;Untitled workspace with a solution (asked if it should be saved, see WorkspaceClose)
  .if [xsi].$Obj(Application).pWspFile == NULL
    .ifBitClr [xsi].$Obj(Application).SlnMgr.dFlags, SMF_EMPTY
      mov eax, TRUE
      ret
    .endif
  .endif
  ;Editors
  mov xbx, [xsi].$Obj(Application).pClientWnd
  invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
  .while xax != 0
    mov xdi, xax
    invoke SendMessage, xdi, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      invoke GetObjectID, xax
      .if eax == ADE_EditorID
        .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_DIRTY
          mov eax, TRUE
          ret
        .endif
      .endif
    .endif
    invoke GetWindow, xdi, GW_HWNDNEXT
  .endw
  xor eax, eax
  ret
WspNeedsQuestions endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceSwitch
; Purpose:    Close the current workspace (it is saved if it has a name) and load another one. The
;             main window is frozen for the switch: nothing in between is drawn. If closing may ask
;             questions (unsaved changes), it is frozen only after they are answered: a question
;             would otherwise be hidden by the curtain and ADE would seem to hang.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Application.WorkspaceSwitch, uses xsi, pFileName:PSTRING
  local dResult:DWORD, cName[ADE_PATH_CHARS]:CHR, dFrozen:DWORD

  SetObject xsi
  ;Own copy: the caller's string must not change while the current workspace is saved
  invoke StrCCopy, addr cName, pFileName, lengthof cName - 1

  ;A damaged file is rejected before anything is closed
  invoke WspCheckFile, addr cName
  .if eax == FALSE
    invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_WSP_LOAD_FAIL, addr cName, NULL, NULL
    xor eax, eax
    ExitMethod
  .endif

  mov dResult, FALSE
  mov dFrozen, FALSE
  invoke WspNeedsQuestions, xsi
  .if eax == FALSE                                      ;No questions: frozen at once
    invoke AppFreeze, xsi
    mov dFrozen, TRUE
  .endif
  mov dQOp, QOP_SWITCH                                  ;The questions name the switch
  OCall xsi.WorkspaceClose, TRUE                        ;Questions over the visible window
  mov dQOp, QOP_NONE
  .if eax != FALSE
    .if dFrozen == FALSE                                ;Answered: frozen for the loading
      invoke AppFreeze, xsi
      mov dFrozen, TRUE
    .endif
    ;The previous workspace is saved and closed. Its name is forgotten now: if the new one can
    ;  not be loaded, the next automatic save (exit) must not overwrite the previous file.
    invoke StrDispose, [xsi].pWspFile
    mov [xsi].pWspFile, NULL
    mov [xsi].dWspHash, 0
    OCall [xsi].SlnMgr::SolutionManager.SolutionClose
    OCall xsi.WorkspaceOpen, addr cName                 ;Shows a message if it fails
    mov dResult, eax
  .endif
  .if dFrozen != FALSE
    invoke AppThaw, xsi
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceOpen
; Purpose:    Load a workspace file.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       The current solution and Editors must have been closed before (WorkspaceClose).

Method Application.WorkspaceOpen, uses xbx xsi, pFileName:PSTRING
  local DskStream:$Obj(DiskStream), dResult:DWORD

  SetObject xsi
  mov dResult, FALSE
  invoke WspCheckFile, pFileName                        ;Missing or damaged file
  .if eax == FALSE
    invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_WSP_LOAD_FAIL, pFileName, NULL, NULL
    xor eax, eax
    ExitMethod
  .endif
  New DskStream::DiskStream
  OCall DskStream::DiskStream.Init, xsi, pFileName, GENERIC_READ, \
                                    -1, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
  .if DskStream.dErrorCode == OBJ_OK
    OCall DskStream::DiskStream.BinRead32
    .if eax == WSP_MAGIC
      OCall DskStream::DiskStream.BinRead32
      .if eax == WSP_VERSION
        ;Freeze the whole main window: it is resized (WorkspaceLoad), the Editors are created,
        ;  placed, split, scrolled and maximized and the tree is filled without being drawn.
        ;  Everything is drawn once when it is ready. The MDI client and the tree are locked too,
        ;  so that nothing in between (CwFreeze, a TreeView update) draws them early.
        invoke AppFreeze, xsi                           ;Nests with WorkspaceSwitch
        invoke CwLock, [xsi].pClientWnd                 ;Nests with CwFreeze (ADE_ClientWnd.inc)
        .if [xsi].SlnMgr.TView.hWnd != 0
          invoke SendMessage, [xsi].SlnMgr.TView.hWnd, WM_SETREDRAW, FALSE, 0
        .endif

        invoke AdeSetRelBase, pFileName                 ;.\... is relative to its folder
        OCall xsi.WorkspaceLoad, addr DskStream
        invoke AdeSetRelBase, NULL
        OCall [xsi].SlnMgr::SolutionManager.MarkOpenFiles  ;Bold open files before drawing

        .if [xsi].SlnMgr.TView.hWnd != 0
          invoke SendMessage, [xsi].SlnMgr.TView.hWnd, WM_SETREDRAW, TRUE, 0
        .endif
        .if [xsi].SlnMgr.hWnd != 0
          invoke RedrawWindow, [xsi].SlnMgr.hWnd, NULL, 0, \
                               RDW_ERASE or RDW_FRAME or RDW_INVALIDATE or RDW_ALLCHILDREN or RDW_UPDATENOW
        .endif
        invoke CwUnlock, [xsi].pClientWnd               ;Draws the client once
        invoke AppThaw, xsi                             ;The last one draws everything once
        mov dResult, TRUE
      .endif
    .endif
  .endif
  OCall DskStream::DiskStream.Done
  .if dResult == FALSE
    invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_WSP_LOAD_FAIL, pFileName, NULL, NULL
  .else
    invoke UdoLoad, xsi, pFileName                      ;Undo/Redo history (.adeudo)
    OCall xsi.WorkspaceSetName, pFileName               ;Current workspace
    OCall xsi.WorkspaceHash
    mov [xsi].dWspHash, eax                             ;Not dirty
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceClose
; Purpose:    Ask to save the solution and all Editors, then close them. The questions come in
;             this order: untitled solution, changed Editors, untitled workspace. They name the
;             operation set in dQOp by the caller (QOP_xxx), Cancel stops it.
; Arguments:  Arg1: TRUE to save the current workspace (if it has a name) before the Editors are
;                   closed.
; Return:     eax = FALSE if the user cancelled, otherwise TRUE.

Method Application.WorkspaceClose, uses xbx xdi xsi, dSaveWorkspace:DWORD
  local pChild:POINTER, cWspName[ADE_PATH_CHARS]:CHR
  local cOpA[64]:CHR, cOpB[64]:CHR

  SetObject xsi
  ;Save the solution and its projects first. The user can cancel.
  OCall xsi.SolutionQuerySave
  .if eax == FALSE
    ExitMethod
  .endif

  ;Ask all Editors to save their content. Nothing is closed before all have answered.
  mov xbx, [xsi].pClientWnd
  invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
  .while xax != 0
    mov xdi, xax
    invoke SendMessage, xdi, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov pChild, xax
      invoke GetObjectID, xax
      .if eax == ADE_EditorID
        OCall pChild::Editor.Save
        .if eax == IDCANCEL
          xor eax, eax                                  ;Cancelled
          ExitMethod
        .endif
      .endif
    .endif
    invoke GetWindow, xdi, GW_HWNDNEXT
  .endw

  ;Untitled workspace with a solution: ask if it should be saved (its content is lost otherwise).
  ;  Loose files only (e.g. opened from the Explorer): no question, WspNeedsQuestions must match.
  ;  Yes opens Save As; cancelling it returns to the question. Cancel stops the operation.
  .if dSaveWorkspace != FALSE && [xsi].pWspFile == NULL
    .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY
      invoke QopTexts, addr cOpA, addr cOpB, lengthof cOpA
      .while TRUE
        invoke AppMsgBoxF, [xsi].hWnd, MB_YESNOCANCEL or MB_ICONQUESTION, MSG_Q_WSP, \
                           NULL, addr cOpA, addr cOpB
        .if eax == IDCANCEL
          xor eax, eax
          ExitMethod
        .elseif eax == IDYES
          OCall xsi.WorkspaceSaveAs                     ;Names the workspace (saved below)
          .break .if eax != FALSE
        .else
          .break                                        ;No: discarded
        .endif
      .endw
    .endif
  .endif

  ;Workspace with a name, while all windows still exist
  .if dSaveWorkspace != FALSE && [xsi].pWspFile != NULL
    invoke StrCCopy, addr cWspName, [xsi].pWspFile, lengthof cWspName - 1
    OCall xsi.WorkspaceIsDirty
    .if eax != FALSE                                    ;Only if it changed
      OCall xsi.WorkspaceSave, addr cWspName            ;Includes the Undo/Redo history
    .else
      invoke UdoSave, xsi, addr cWspName                ;The history can change without the state
    .endif
  .endif

  ;Close the Editors at once, without drawing each step
  OCall xsi.EditorsDestroy, FALSE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.EditorsDestroy
; Purpose:    Close the MDI children with the GUI frozen: the main window gets WM_SETREDRAW FALSE,
;             so neither the next activated child nor the toolbars, statusbar, menu bar or
;             Solution Manager are drawn after each one. Everything is drawn once at the end.
;             The questions must have been asked before.
; Arguments:  Arg1: FALSE: Editors only, TRUE: also the other MDI children (WM_CLOSE).
; Return:     Nothing.

Method Application.EditorsDestroy, uses xbx xdi xsi, dAll:DWORD
  local hNextWnd:HWND, dFrozen:DWORD

  SetObject xsi
  mov xbx, [xsi].pClientWnd
  ;Freeze the GUI. Only a visible window: WM_SETREDRAW TRUE would make a hidden one visible.
  mov dFrozen, $32($invoke(IsWindowVisible, [xsi].hWnd))
  .if dFrozen != FALSE
    invoke SendMessage, [xsi].hWnd, WM_SETREDRAW, FALSE, 0
  .endif
  ;The next MDI child is retrieved before the current one is destroyed
  invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
  .while xax != 0
    mov xdi, xax
    invoke GetWindow, xdi, GW_HWNDNEXT
    mov hNextWnd, xax
    invoke SendMessage, xdi, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      invoke GetObjectID, xax
      .if eax == ADE_EditorID
        invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIDESTROY, xdi, 0
      .elseif dAll != FALSE
        invoke SendMessage, xdi, WM_CLOSE, 0, 0
      .endif
    .endif
    mov xax, hNextWnd
  .endw
  .if dFrozen != FALSE
    invoke SendMessage, [xsi].hWnd, WM_SETREDRAW, TRUE, 0
    invoke RedrawWindow, [xsi].hWnd, NULL, 0, \
                         RDW_ERASE or RDW_FRAME or RDW_INVALIDATE or RDW_ALLCHILDREN or RDW_UPDATENOW
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.EditorsCloseAll
; Purpose:    File > Close all: ask all changed Editors first (like Editor.OnClose), then close
;             all MDI children at once (EditorsDestroy). Cancel stops the operation, nothing is
;             closed.
; Arguments:  None.
; Return:     eax = FALSE if cancelled, otherwise TRUE.

Method Application.EditorsCloseAll, uses xbx xdi xsi
  local pChild:POINTER

  SetObject xsi
  mov xbx, [xsi].pClientWnd
  invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
  .while xax != 0
    mov xdi, xax
    invoke SendMessage, xdi, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov pChild, xax
      invoke GetObjectID, xax
      .if eax == ADE_EditorID
        invoke BmEditorSync, pChild                     ;Keep the bookmark lines of this file
        OCall pChild::Editor.Save
        .if eax == IDCANCEL
          xor eax, eax
          ExitMethod
        .endif
      .endif
    .endif
    invoke GetWindow, xdi, GW_HWNDNEXT
  .endw
  OCall xsi.EditorsDestroy, TRUE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceHash
; Purpose:    Compute a hash of the current workspace state (the data WorkspaceStore writes).
; Arguments:  None.
; Return:     eax = Hash.

Method Application.WorkspaceHash, uses xsi
  local HashStm:$Obj(WspHashStream), dHash:DWORD

  SetObject xsi
  New HashStm::WspHashStream
  OCall HashStm::WspHashStream.Init, xsi
  OCall xsi.WorkspaceStore, addr HashStm
  m2m dHash, HashStm.dHash, eax
  OCall HashStm::WspHashStream.Done
  mov eax, dHash
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceHasContent
; Purpose:    Check if there is something to store in a workspace: a solution or a stored Editor.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method Application.WorkspaceHasContent, uses xbx xsi
  local hChild:HWND

  SetObject xsi
  .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY
    mov eax, TRUE
    ExitMethod
  .endif
  mov xbx, [xsi].pClientWnd
  invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
  .while xax != 0
    mov hChild, xax
    invoke WspIsStoredEditor, hChild
    .if xax != NULL
      mov eax, TRUE
      ExitMethod
    .endif
    invoke GetWindow, hChild, GW_HWNDNEXT
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceIsDirty
; Purpose:    Check if the workspace changed since it was saved or loaded. A workspace without a
;             name is dirty if it has a content.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method Application.WorkspaceIsDirty, uses xsi
  SetObject xsi
  .if [xsi].pWspFile == NULL
    OCall xsi.WorkspaceHasContent
  .else
    OCall xsi.WorkspaceHash
    .if eax != [xsi].dWspHash
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceUpdateMenu
; Purpose:    Enable or gray the commands of the Workspace menu when it opens. "Save workspace"
;             is also enabled when the solution or a project has unsaved changes.
; Arguments:  Arg1: Workspace popup menu HANDLE.
; Return:     Nothing.

Method Application.WorkspaceUpdateMenu, uses xsi, hMenu:HMENU
  local dState:DWORD, dHasContent:DWORD

  SetObject xsi
  OCall xsi.WorkspaceHasContent
  mov dHasContent, eax
  OCall xsi.WorkspaceIsDirty
  mov dState, eax
  .if eax == FALSE
    OCall [xsi].SlnMgr::SolutionManager.IsDirty             ;Items moved, added or deleted
    mov dState, eax
  .endif
  invoke SetMenuCmdState, hMenu, IDM_WSP_SAVE, dState    ;Save workspace
  invoke SetMenuCmdState, hMenu, IDM_WSP_SAVEAS, dHasContent  ;Save workspace as...
  mov dState, TRUE
  .if [xsi].pWspFile == NULL && dHasContent == FALSE
    mov dState, FALSE
  .endif
  invoke SetMenuCmdState, hMenu, IDM_WSP_CLOSE, dState        ;Close workspace
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WorkspaceLoadDialog
; Purpose:    Workspace menu "Load workspace...": select a workspace file, close the current one
;             (saving it) and load the selected one.
; Arguments:  None.
; Return:     Nothing.

Method Application.WorkspaceLoadDialog, uses xbx xsi
  SetObject xsi
  OCall xsi.FileDialogOpen, MSG_FD_LOAD_WSP, offset WspSpec, WspSpecCount, 1
  .if xax != NULL
    mov xbx, xax
    OCall xsi.WorkspaceSwitch, xbx
    invoke StrDispose, xbx
  .endif
MethodEnd
