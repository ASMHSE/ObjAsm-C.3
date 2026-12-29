; ==================================================================================================
; Title:      ADE_Breakpoints.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - storage of the breakpoints.
; Notes:      - Works like the bookmarks (ADE_Bookmarks.inc), which call the procedures of this file:
;               BmSync, BmApplyToEditor, BmClearAll, BmProjectRemoved, BmSaveToJson, BmLoadFromJson
;               and BmDone.
;             - While a file is open, the breakpoint is stored in the EditorLine (dDbgMark,
;               DBGM_BREAKPOINT), so it moves with the line when text is inserted or deleted.
;             - The table pBrkTable holds file and line of all breakpoints, also of closed files. It
;               is updated from the open Editors by BrkSync before it is used or saved.
;             - Each project file (.adeprj) stores the breakpoints of its files ("Breakpoints").
;               Breakpoints of other files (e.g. an object of Code\Objects) are stored in the active
;               project, see BrkOwner. Without a project they are not saved.
; ==================================================================================================


.const
CStr szBreakpoints, "Breakpoints"

.data
pBrkTable           POINTER   NULL                      ;-> BRK_ENTRY[DBG_BP_MAX], used without gaps
dBrkCount           DWORD     0

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkEntry
; Purpose:    Get the address of a table entry.
; Arguments:  Arg1: Index.
; Return:     xax -> BRK_ENTRY.

BrkEntry proc dIndex:DWORD
  mov eax, dIndex
  imul eax, eax, sizeof(BRK_ENTRY)
  add xax, pBrkTable
  ret
BrkEntry endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkFind
; Purpose:    Find a breakpoint in the table.
; Arguments:  Arg1: -> Full file name.
;             Arg2: Line index or -1 for any line.
; Return:     eax = Table index or -1 if not found.

BrkFind proc uses xbx xdi pFileName:PSTRING, dLineIndex:DWORD
  xor edi, edi
  .while edi < dBrkCount
    invoke BrkEntry, edi
    mov xbx, xax
    mov eax, dLineIndex
    .if eax == -1 || eax == [xbx].BRK_ENTRY.dLineIndex
      invoke StrIComp, [xbx].BRK_ENTRY.pFileName, pFileName
      .if eax == 0
        mov eax, edi
        ret
      .endif
    .endif
    inc edi
  .endw
  mov eax, -1
  ret
BrkFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkOwner
; Purpose:    Get the project that stores a breakpoint: the project it was loaded from, the project
;             that contains the file, the active project, the project selected in the tree or the
;             first project of the solution.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Table index.
; Return:     xax = Project HTREEITEM or 0 if there is no project.

BrkOwner proc uses xbx xdi xsi pSlnMgr:POINTER, dIndex:DWORD
  local hFirst:HTREEITEM, hItem:HTREEITEM

  mov xsi, pSlnMgr
  invoke BrkEntry, dIndex
  mov xbx, xax
  .ifBitSet [xsi].$Obj(SolutionManager).dFlags, SMF_EMPTY
    xor eax, eax
    ret
  .endif

  ;Is the stored project still in the solution? (compared only, the item may be deleted)
  mov hFirst, 0
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
  .while xax != 0
    mov hItem, xax
    invoke SlnIsProject, xsi, hItem
    .if eax != FALSE
      mov xax, hItem
      .if xax == [xbx].BRK_ENTRY.hProject
        ret
      .endif
      .if hFirst == 0
        mov hFirst, xax
      .endif
    .endif
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hItem
  .endw

  invoke BmProjectOfFile, xsi, [xbx].BRK_ENTRY.pFileName
  .if xax == 0
    mov xax, hSlnActiveProj
    .if xax == 0
      OCall xsi::SolutionManager.GetCaretProject
      .if xax == 0
        mov xax, hFirst
      .endif
    .endif
  .endif
  mov [xbx].BRK_ENTRY.hProject, xax
  ret
BrkOwner endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkMarkDirty
; Purpose:    Mark the project of a breakpoint as changed.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Table index.
; Return:     Nothing.

BrkMarkDirty proc uses xbx pSlnMgr:POINTER, dIndex:DWORD
  invoke BrkOwner, pSlnMgr, dIndex
  .if xax != 0
    mov xbx, xax
    OCall pSlnMgr::SolutionManager.MarkDirty, xbx
  .endif
  ret
BrkMarkDirty endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkAdd
; Purpose:    Append a breakpoint to the table, unless it exists already.
; Arguments:  Arg1: -> Full file name.
;             Arg2: Line index.
;             Arg3: Project HTREEITEM or 0 (see BrkOwner).
; Return:     Nothing.

BrkAdd proc uses xbx pFileName:PSTRING, dLineIndex:DWORD, hProject:HTREEITEM
  .if pBrkTable == NULL
    mov pBrkTable, $MemAlloc(DBG_BP_MAX*sizeof(BRK_ENTRY))
    .if xax == NULL
      ret
    .endif
  .endif
  .if dBrkCount < DBG_BP_MAX
    invoke BrkFind, pFileName, dLineIndex
    .if eax == -1
      invoke BrkEntry, dBrkCount
      mov xbx, xax
      invoke StrNew, pFileName
      .if xax != NULL
        mov [xbx].BRK_ENTRY.pFileName, xax
        m2m [xbx].BRK_ENTRY.dLineIndex, dLineIndex, eax
        m2m [xbx].BRK_ENTRY.hProject, hProject, xax
        inc dBrkCount
      .endif
    .endif
  .endif
  ret
BrkAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkRemove
; Purpose:    Remove a table entry. The order of the other entries is kept.
; Arguments:  Arg1: Table index.
; Return:     Nothing.

BrkRemove proc uses xbx xdi dIndex:DWORD
  mov edi, dIndex
  invoke BrkEntry, edi
  mov xbx, xax
  invoke StrDispose, [xbx].BRK_ENTRY.pFileName
  dec dBrkCount
  .while edi < dBrkCount
    m2m [xbx].BRK_ENTRY.pFileName, [xbx + sizeof(BRK_ENTRY)].BRK_ENTRY.pFileName, xax
    m2m [xbx].BRK_ENTRY.hProject, [xbx + sizeof(BRK_ENTRY)].BRK_ENTRY.hProject, xax
    m2m [xbx].BRK_ENTRY.dLineIndex, [xbx + sizeof(BRK_ENTRY)].BRK_ENTRY.dLineIndex, eax
    add xbx, sizeof(BRK_ENTRY)
    inc edi
  .endw
  ret
BrkRemove endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkSync
; Purpose:    Update the table from the open Editors. Lines may have moved (edits) or been deleted.
;             Changed projects are marked as dirty.
; Arguments:  Arg1: -> SolutionManager.
; Return:     Nothing.

BrkSync proc uses xbx xdi xsi pSlnMgr:POINTER
  local hEdWnd:HWND, pName:PSTRING, dLines:DWORD, dEntries:DWORD, dChanged:DWORD, dAnyChanged:DWORD
  local hOwner:HTREEITEM

  mov dAnyChanged, FALSE
  invoke BmNextEditor, pSlnMgr, 0
  .while xax != NULL
    mov xbx, xax
    mov hEdWnd, xcx
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
      .if [xbx].$Obj(Editor).pFullFileName != NULL
        m2m pName, [xbx].$Obj(Editor).pFullFileName, xax

        ;1. Same breakpoints as in the table?
        mov dChanged, FALSE
        mov dLines, 0
        xor edi, edi
        .while edi < [xbx].$Obj(Editor).Lines.dCount
          OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
          .ifBitSet [xax].$Obj(EditorLine).dDbgMark, DBGM_BREAKPOINT
            inc dLines
            .if dLines > DBG_BP_MAX
              dec dLines                                ;The table is full anyway
            .else
              invoke BrkFind, pName, edi
              .if eax == -1
                mov dChanged, TRUE
              .endif
            .endif
          .endif
          inc edi
        .endw
        mov dEntries, 0
        xor edi, edi
        .while edi < dBrkCount
          invoke BrkEntry, edi
          invoke StrIComp, [xax].BRK_ENTRY.pFileName, pName
          .if eax == 0
            inc dEntries
          .endif
          inc edi
        .endw
        mov eax, dEntries
        .if eax != dLines
          mov dChanged, TRUE
        .endif

        ;2. No => the Editor is authoritative
        .if dChanged != FALSE
          mov hOwner, 0                                 ;The breakpoints stay in their project
          .while TRUE
            invoke BrkFind, pName, -1
            .break .if eax == -1
            mov edi, eax
            invoke BrkMarkDirty, pSlnMgr, edi
            invoke BrkEntry, edi
            .if hOwner == 0
              m2m hOwner, [xax].BRK_ENTRY.hProject, xcx
            .endif
            invoke BrkRemove, edi
          .endw
          xor edi, edi
          .while edi < [xbx].$Obj(Editor).Lines.dCount
            OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
            .ifBitSet [xax].$Obj(EditorLine).dDbgMark, DBGM_BREAKPOINT
              invoke BrkAdd, pName, edi, hOwner
            .endif
            inc edi
          .endw
          invoke BrkFind, pName, -1
          .if eax != -1
            invoke BrkMarkDirty, pSlnMgr, eax
          .endif
          mov dAnyChanged, TRUE
        .endif
      .endif
    .endif
    invoke BmNextEditor, pSlnMgr, hEdWnd
  .endw
  .if dAnyChanged != FALSE
    OCall pSlnMgr::SolutionManager.UpdateGui
  .endif
  ret
BrkSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkApplyToEditor
; Purpose:    Set the breakpoints of the table in the lines of an Editor.
; Arguments:  Arg1: -> Editor (with a file name).
; Return:     Nothing.

BrkApplyToEditor proc uses xbx xdi xsi pEditor:POINTER
  mov xbx, pEditor
  xor edi, edi
  .while edi < dBrkCount
    invoke BrkEntry, edi
    mov xsi, xax
    invoke StrIComp, [xsi].BRK_ENTRY.pFileName, [xbx].$Obj(Editor).pFullFileName
    .if eax == 0
      mov eax, [xsi].BRK_ENTRY.dLineIndex
      .if eax < [xbx].$Obj(Editor).Lines.dCount
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, eax
        BitSet [xax].$Obj(EditorLine).dDbgMark, DBGM_BREAKPOINT
      .endif
    .endif
    inc edi
  .endw
  ret
BrkApplyToEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkStep
; Purpose:    Jump to the previous or next breakpoint, starting at the caret of the active Editor. The
;             breakpoints are ordered by full file name and line, so the search continues in the next
;             (previous) file and wraps around after the last (first) one. Closed files are opened.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Active Editor or NULL (start at the beginning).
;             Arg3: Direction: 1 = next, -1 = previous.
; Return:     eax = TRUE if a breakpoint was found.

BrkStep proc uses xbx xdi xsi pSlnMgr:POINTER, pEditor:POINTER, sdDirection:SDWORD
  local pCurFile:PSTRING, dCurLine:DWORD, dIndex:DWORD, dBest:DWORD, dWrap:DWORD
  local pFileName:PSTRING, dLine:DWORD

  invoke BrkSync, pSlnMgr                               ;Lines of the open Editors
  .if dBrkCount == 0
    invoke MessageBeep, MB_OK
    xor eax, eax
    ret
  .endif

  ;Current position
  mov pCurFile, NULL
  mov dCurLine, 0
  mov xbx, pEditor
  .if xbx != NULL
    m2m pCurFile, [xbx].$Obj(Editor).pFullFileName, xax
    mov xdi, [xbx].$Obj(Editor).pFocusedView
    .if xdi != NULL
      m2m dCurLine, [xdi].$Obj(EditorView).CaretLocation.dLineIndex, eax
    .endif
  .endif

  mov dBest, -1                                         ;Nearest in the direction
  mov dWrap, 0                                          ;First (last) one for the wrap around
  mov dIndex, 0
  mov eax, dIndex
  .while eax < dBrkCount
    invoke BrkEntry, dIndex
    mov xdi, xax
    invoke BrkEntry, dWrap
    mov xbx, xax
    invoke BmCmpPos, [xdi].BRK_ENTRY.pFileName, [xdi].BRK_ENTRY.dLineIndex, \
                     [xbx].BRK_ENTRY.pFileName, [xbx].BRK_ENTRY.dLineIndex
    .if sdDirection < 0
      neg eax
    .endif
    .if SDWORD ptr eax < 0
      m2m dWrap, dIndex, eax
    .endif
    .if pCurFile != NULL
      invoke BmCmpPos, [xdi].BRK_ENTRY.pFileName, [xdi].BRK_ENTRY.dLineIndex, pCurFile, dCurLine
      .if sdDirection < 0
        neg eax
      .endif
      .if SDWORD ptr eax > 0
        .if dBest == -1
          m2m dBest, dIndex, eax
        .else
          invoke BrkEntry, dBest
          mov xbx, xax
          invoke BmCmpPos, [xdi].BRK_ENTRY.pFileName, [xdi].BRK_ENTRY.dLineIndex, \
                           [xbx].BRK_ENTRY.pFileName, [xbx].BRK_ENTRY.dLineIndex
          .if sdDirection < 0
            neg eax
          .endif
          .if SDWORD ptr eax < 0
            m2m dBest, dIndex, eax
          .endif
        .endif
      .endif
    .endif
    inc dIndex
    mov eax, dIndex
  .endw
  .if dBest == -1
    m2m dBest, dWrap, eax
  .endif

  ;Show it. LaunchEditor can change the table, so the name is copied
  invoke BrkEntry, dBest
  mov xdi, xax
  m2m dLine, [xdi].BRK_ENTRY.dLineIndex, eax
  invoke StrNew, [xdi].BRK_ENTRY.pFileName
  mov pFileName, xax
  mov xsi, pSlnMgr
  mov xax, [xsi].$Obj(SolutionManager).pOwner           ;xax -> Application
  OCall xax::Application.LaunchEditor, pFileName, SW_SHOW
  mov xbx, xax
  invoke StrDispose, pFileName
  .if xbx == NULL
    xor eax, eax
    ret
  .endif
  mov eax, [xbx].$Obj(Editor).Lines.dCount
  .if eax != 0
    dec eax
    .if dLine > eax
      mov dLine, eax
    .endif
  .endif
  invoke BmShowLine, xbx, dLine
  mov eax, TRUE
  ret
BrkStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkClearAll
; Purpose:    Remove all breakpoints, also those of closed files.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: TRUE = mark the projects as changed, FALSE = the solution is closed.
; Return:     Nothing.

BrkClearAll proc uses xbx pSlnMgr:POINTER, dMarkDirty:DWORD
  .if dMarkDirty != FALSE
    invoke BrkSync, pSlnMgr
  .endif
  .while dBrkCount != 0
    mov eax, dBrkCount
    dec eax
    mov ebx, eax
    .if dMarkDirty != FALSE
      invoke BrkMarkDirty, pSlnMgr, ebx
    .endif
    invoke BrkRemove, ebx
  .endw
  invoke DbgMarksClear, DBGM_BREAKPOINT
  .if dMarkDirty != FALSE
    OCall pSlnMgr::SolutionManager.UpdateGui
  .endif
  invoke DbgBpChanged
  ret
BrkClearAll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkProjectRemoved
; Purpose:    Remove the breakpoints of the files of a project that leaves the solution.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Project HTREEITEM (still in the TreeView).
; Return:     Nothing.

BrkProjectRemoved proc uses xbx xdi pSlnMgr:POINTER, hProject:HTREEITEM
  local pLine:POINTER, dLineIndex:DWORD

  invoke BrkSync, pSlnMgr
  xor edi, edi
  .while edi < dBrkCount
    invoke BrkEntry, edi
    mov xbx, xax
    invoke BrkOwner, pSlnMgr, edi
    .if xax == hProject
      m2m dLineIndex, [xbx].BRK_ENTRY.dLineIndex, eax
      invoke BmFindEditor, pSlnMgr, [xbx].BRK_ENTRY.pFileName
      .if xax != NULL
        mov xbx, xax
        mov eax, dLineIndex
        .if eax < [xbx].$Obj(Editor).Lines.dCount
          OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, eax
          BitClr [xax].$Obj(EditorLine).dDbgMark, DBGM_BREAKPOINT
          invoke DbgRedraw, xbx
        .endif
      .endif
      invoke BrkRemove, edi                             ;The next entry moves to this index
    .else
      inc edi
    .endif
  .endw
  invoke DbgBpChanged
  ret
BrkProjectRemoved endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkSaveToJson
; Purpose:    Add the "Breakpoints" array of a project to its JSON document.
;             File names are stored relative to the project directory if possible.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Json object.
;             Arg3: Project HTREEITEM.
; Return:     Nothing.

BrkSaveToJson proc uses xbx xdi xsi pSlnMgr:POINTER, pJson:POINTER, hProject:HTREEITEM
  local pArray:POINTER, pChild:POINTER, dIndex:DWORD
  local cProjDir[ADE_PATH_CHARS]:CHR, cRelName[ADE_PATH_CHARS]:CHR, cLine[16]:CHR

  mov xsi, pSlnMgr
  invoke BrkSync, xsi
  .if dBrkCount == 0
    ret
  .endif
  OCall xsi::SolutionManager.GetProjectBaseDir, hProject, addr cProjDir

  mov xbx, pJson
  m2z pArray
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dBrkCount
    invoke BrkEntry, eax
    mov xdi, xax
    invoke BrkOwner, xsi, dIndex
    inc dIndex
    .continue .if xax != hProject
    .if pArray == NULL
      mov pArray, $OCall(xbx::Json.AddArray, addr [xbx].$Obj(Json).RootProperty, addr szBreakpoints)
    .endif
    ;File name (relative if possible, otherwise with variables for the start)
    xor eax, eax
    .if cProjDir != 0
      invoke AdePathRelative, addr cRelName, addr cProjDir, FILE_ATTRIBUTE_DIRECTORY, \
                              [xdi].BRK_ENTRY.pFileName, FILE_ATTRIBUTE_NORMAL
      .if eax != FALSE && cRelName[0] == "." && cRelName[sizeof(CHR)] == "."
        xor eax, eax                                    ;Outside of the project folder: with variables
      .endif
    .endif
    .if eax == FALSE
      invoke AdePathToVars, [xdi].BRK_ENTRY.pFileName, addr cRelName, lengthof cRelName
    .endif
    invoke dword2dec, addr cLine, [xdi].BRK_ENTRY.dLineIndex

    mov pChild, $OCall(xbx::Json.AddObject, pArray, NULL)
    OCall xbx::Json.AddData, pChild, addr szFileName, JSON_TYPE_STRING, addr cRelName
    OCall xbx::Json.AddData, pChild, addr szBmLine, JSON_TYPE_NUMBER, addr cLine
  .endw
  ret
BrkSaveToJson endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkLoadFromJson
; Purpose:    Read the "Breakpoints" array of a loaded project.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Json object.
;             Arg3: Project HTREEITEM.
; Return:     Nothing.

BrkLoadFromJson proc uses xbx xdi xsi pSlnMgr:POINTER, pJson:POINTER, hProject:HTREEITEM
  local pArray:POINTER, pChild:POINTER, dIndex:DWORD, dLine:DWORD, pName:PSTRING
  local cProjDir[ADE_PATH_CHARS]:CHR, cFullName[ADE_PATH_CHARS]:CHR, cExp[ADE_PATH_CHARS]:CHR

  mov xsi, pSlnMgr
  mov xbx, pJson                                        ;JsonValue uses xbx
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szBreakpoints
  .if xax == NULL
    ret
  .endif
  mov pArray, xax
  invoke BrkSync, xsi                                   ;Breakpoints set before the project was loaded
  OCall xsi::SolutionManager.GetProjectBaseDir, hProject, addr cProjDir

  mov dIndex, 0
  .while TRUE
    OCall xbx::Json.GetArrayItem, pArray, dIndex
    .break .if xax == NULL
    mov pChild, xax
    inc dIndex

    JsonValue pChild, addr szBmLine
    .continue .if xax == NULL
    invoke dec2dword, xax
    mov dLine, eax

    JsonValue pChild, addr szFileName
    .continue .if xax == NULL
    mov pName, xax

    ;Full file name ($(ObjAsmDir), %Name% expanded first: such a name is absolute)
    invoke AdePathExpand, pName, addr cExp, lengthof cExp
    mov cFullName, 0
    .if cProjDir != 0
      invoke AdePathCombine, addr cFullName, addr cProjDir, addr cExp
    .else
      invoke GetFullPathName, addr cExp, lengthof cFullName, addr cFullName, NULL
    .endif
    .continue .if cFullName == 0
    invoke BrkAdd, addr cFullName, dLine, hProject

    ;The file may already be open
    invoke BmFindEditor, xsi, addr cFullName
    .if xax != NULL
      mov xdi, xax
      invoke BrkApplyToEditor, xdi
      invoke DbgRedraw, xdi
    .endif
  .endw
  invoke DbgBpChanged
  ret
BrkLoadFromJson endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BrkDone
; Purpose:    Free the breakpoint table (SolutionManager.Done).
; Arguments:  None.
; Return:     Nothing.

BrkDone proc
  .while dBrkCount != 0
    mov eax, dBrkCount
    dec eax
    invoke BrkRemove, eax
  .endw
  .if pBrkTable != NULL
    MemFree pBrkTable
    mov pBrkTable, NULL
  .endif
  ret
BrkDone endp
