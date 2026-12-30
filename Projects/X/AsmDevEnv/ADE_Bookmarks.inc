; ==================================================================================================
; Title:      ADE_Bookmarks.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - bookmarks [1]..[9], [A]..[Z].
;             The marker colors are read from the BookmarkColors entry of the editor sections
;             (EditorResources.ConfigLoad).
; Notes:      - A bookmark key is unique in the solution. Jumping to a bookmark opens its file.
;             - While a file is open, the bookmark is stored in the EditorLine (dBookmark = key
;               char), so it moves with the line when text is inserted or deleted.
;             - The SolutionManager keeps a table (BOOKMARK) with the file and the line of each key.
;               It is updated from the open Editors by BmSync before it is used or saved.
;             - Each project file (.adeprj) stores the bookmarks of its own files ("Bookmarks").
;               Bookmarks of files that are not part of a project are not saved.
; ==================================================================================================


BOOKMARK_COUNT      equ   35                            ;[1]..[9] + [A]..[Z]

BM_CMD_REMOVE       equ   100                           ;Popup menu commands: key index + 1 or this
BM_STR_LINE         equ   187                           ;String "Line" (+ language)

BOOKMARK struct
  pFileName         PSTRING   ?                         ;Full file name or NULL if not used
  dLineIndex        DWORD     ?
BOOKMARK ends
PBOOKMARK typedef ptr BOOKMARK

.const
CStr szBookmarks,   "Bookmarks"
CStr szBmKey,       "Key"
CStr szBmLine,      "Line"

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  BmKeyStr
; Purpose:    Write the key char of a table index as a string (key + ZTC).
; Arguments:  Arg1: -> Buffer (at least 2 CHRs).
;             Arg2: Index.
; Return:     Nothing.

BmKeyStr proc pBuffer:POINTER, dIndex:DWORD
  invoke BmIndexToKey, dIndex
  mov xcx, pBuffer
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    mov CHRW ptr [xcx], ax
    mov CHRW ptr [xcx + sizeof(CHRW)], 0
  else
    mov CHRA ptr [xcx], al
    mov CHRA ptr [xcx + sizeof(CHRA)], 0
  endif
  ret
BmKeyStr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmKeyToIndex
; Purpose:    Convert a bookmark key char to a table index.
; Arguments:  Arg1: Key char ('1'..'9', 'A'..'Z', lower case accepted).
; Return:     eax = Index (0..34) or -1 if invalid.

BmKeyToIndex proc dKey:DWORD
  mov eax, dKey
  .if eax >= '1' && eax <= '9'
    sub eax, '1'
  .elseif eax >= 'a' && eax <= 'z'
    sub eax, 'a' - 9
  .elseif eax >= 'A' && eax <= 'Z'
    sub eax, 'A' - 9
  .else
    mov eax, -1
  .endif
  ret
BmKeyToIndex endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmIndexToKey
; Purpose:    Convert a table index to the bookmark key char.
; Arguments:  Arg1: Index (0..34).
; Return:     eax = Key char.

BmIndexToKey proc dIndex:DWORD
  mov eax, dIndex
  .if eax < 9
    add eax, '1'
  .else
    add eax, 'A' - 9
  .endif
  ret
BmIndexToKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmTable
; Purpose:    Get the bookmark table of the SolutionManager. It is allocated on first use.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: TRUE to allocate the table if it doesn't exist.
; Return:     xax -> BOOKMARK array or NULL.

BmTable proc uses xbx pSlnMgr:POINTER, dCreate:DWORD
  mov xbx, pSlnMgr
  mov xax, [xbx].$Obj(SolutionManager).pBookmarks
  .if xax == NULL && dCreate != FALSE
    MemAlloc BOOKMARK_COUNT*sizeof(BOOKMARK)
    .if xax != NULL
      mov [xbx].$Obj(SolutionManager).pBookmarks, xax
      invoke MemZero, xax, BOOKMARK_COUNT*sizeof(BOOKMARK)
      mov xax, [xbx].$Obj(SolutionManager).pBookmarks
    .endif
  .endif
  ret
BmTable endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmEntry
; Purpose:    Get the address of a table entry.
; Arguments:  Arg1: -> BOOKMARK array.
;             Arg2: Index.
; Return:     xax -> BOOKMARK.

BmEntry proc pTable:POINTER, dIndex:DWORD
  mov eax, dIndex
  imul eax, sizeof(BOOKMARK)
  add xax, pTable
  ret
BmEntry endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmNextEditor
; Purpose:    Iterate the Editors of the MDI client window.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Previous MDI child HANDLE or 0 to get the first Editor.
; Return:     xax -> Editor or NULL if no more Editors.
;             xcx = Editor window HANDLE (pass it as Arg2 to get the next one).

BmNextEditor proc uses xbx xdi pSlnMgr:POINTER, hPrev:HWND
  mov xax, hPrev
  .if xax == 0
    mov xcx, pSlnMgr
    mov xax, [xcx].$Obj(SolutionManager).pOwner         ;xax -> Application
    mov xcx, [xax].$Obj(Application).pClientWnd
    .if xcx == NULL                                     ;Not yet created or already destroyed
      xor eax, eax
      ret
    .endif
    invoke GetWindow, [xcx].$Obj(ClientWnd).hWnd, GW_CHILD
  .else
    invoke GetWindow, xax, GW_HWNDNEXT
  .endif
  .while xax != 0
    mov xdi, xax
    invoke SendMessage, xdi, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      invoke GetObjectID, xbx
      .if eax == ADE_EditorID
        mov xax, xbx
        mov xcx, xdi
        ret
      .endif
    .endif
    invoke GetWindow, xdi, GW_HWNDNEXT
  .endw
  xor eax, eax
  xor ecx, ecx
  ret
BmNextEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmFindEditor
; Purpose:    Find the open Editor of a file.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Full file name.
; Return:     xax -> Editor or NULL.

BmFindEditor proc uses xbx xdi pSlnMgr:POINTER, pFileName:PSTRING
  invoke BmNextEditor, pSlnMgr, 0
  .while xax != NULL
    mov xbx, xax
    mov xdi, xcx
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
      .if [xbx].$Obj(Editor).pFullFileName != NULL
        invoke StrIComp, [xbx].$Obj(Editor).pFullFileName, pFileName
        .if eax == 0
          mov xax, xbx
          ret
        .endif
      .endif
    .endif
    invoke BmNextEditor, pSlnMgr, xdi
  .endw
  ret
BmFindEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmEditorClearKey
; Purpose:    Remove a bookmark key from all lines of an Editor.
; Arguments:  Arg1: -> Editor.
;             Arg2: Key char.
; Return:     Nothing.

BmEditorClearKey proc uses xbx xdi pEditor:POINTER, dKey:DWORD
  mov xbx, pEditor
  .ColForEach [xbx].$Obj(Editor).Lines, edi
    mov ecx, dKey
    .if [xax].$Obj(EditorLine).dBookmark == ecx
      mov [xax].$Obj(EditorLine).dBookmark, 0
    .endif
  .ColNext
  ret
BmEditorClearKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmProjectOfFile
; Purpose:    Find the first project of the solution that contains a file.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Full file name.
; Return:     xax = Project HTREEITEM or 0.

BmProjectOfFile proc uses xbx xdi xsi pSlnMgr:POINTER, pFileName:PSTRING
  local hProject:HTREEITEM, hItem:HTREEITEM

  mov xsi, pSlnMgr
  xor eax, eax
  .if pFileName == NULL
    ret
  .endif
  .ifBitSet [xsi].$Obj(SolutionManager).dFlags, SMF_EMPTY
    xor eax, eax
    ret
  .endif
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
  .while xax != 0
    mov hProject, xax
    invoke SlnIsProject, xsi, hProject                  ;Bookmarks are stored in projects
    .if eax == FALSE
      xor eax, eax                                      ;Group of the solution => skip it
    .else
      OCall xsi::SolutionManager.GetNextFileItem, hProject, hProject
    .endif
    .while xax != 0
      mov hItem, xax
      OCall xsi::SolutionManager.GetItemFullFileName, hItem
      .if xax != NULL
        mov xbx, xax
        invoke StrIComp, xbx, pFileName
        mov edi, eax
        invoke StrDispose, xbx
        .if edi == 0
          mov xax, hProject
          ret
        .endif
      .endif
      OCall xsi::SolutionManager.GetNextFileItem, hItem, hProject
    .endw
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hProject
  .endw
  xor eax, eax
  ret
BmProjectOfFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmMarkFileProject
; Purpose:    Mark the project that contains a file as changed (its bookmarks changed).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Full file name or NULL.
; Return:     eax = TRUE if a project was marked.

BmMarkFileProject proc uses xbx pSlnMgr:POINTER, pFileName:PSTRING
  xor eax, eax
  .if pFileName != NULL
    invoke BmProjectOfFile, pSlnMgr, pFileName
    .if xax != 0
      mov xbx, xax
      OCall pSlnMgr::SolutionManager.MarkDirty, xbx
      mov eax, TRUE
    .endif
  .endif
  ret
BmMarkFileProject endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmFreeEntry
; Purpose:    Mark a table entry as unused. The project of its file is marked as changed.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> BOOKMARK.
; Return:     Nothing.

BmFreeEntry proc uses xbx pSlnMgr:POINTER, pEntry:PBOOKMARK
  mov xbx, pEntry
  .if [xbx].BOOKMARK.pFileName != NULL
    invoke BmMarkFileProject, pSlnMgr, [xbx].BOOKMARK.pFileName
    invoke StrDispose, [xbx].BOOKMARK.pFileName
    mov [xbx].BOOKMARK.pFileName, NULL
  .endif
  mov [xbx].BOOKMARK.dLineIndex, 0
  ret
BmFreeEntry endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmRedrawEditors
; Purpose:    Repaint all Editors (selection bar markers).
; Arguments:  Arg1: -> SolutionManager.
; Return:     Nothing.

BmRedrawEditors proc uses xbx pSlnMgr:POINTER
  invoke BmNextEditor, pSlnMgr, 0
  .while xax != NULL
    mov xbx, xcx
    invoke RedrawWindow, xbx, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
    invoke BmNextEditor, pSlnMgr, xbx
  .endw
  ret
BmRedrawEditors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmSync
; Purpose:    Update the bookmark table from the open Editors. Lines may have moved (edits) or
;             been deleted. Changed projects are marked as dirty.
; Arguments:  Arg1: -> SolutionManager.
; Return:     Nothing.

BmSync proc uses xbx xdi xsi pSlnMgr:POINTER
  local pTable:POINTER, hEdWnd:HWND, pEditor:POINTER, dLineIndex:DWORD, dKeyIndex:DWORD
  local dChanged:DWORD, bSeen[BOOKMARK_COUNT]:BYTE

  invoke BrkSync, pSlnMgr                               ;Breakpoints too (ADE_Breakpoints.inc)
  invoke BmTable, pSlnMgr, FALSE
  .if xax == NULL
    ret
  .endif
  mov pTable, xax
  mov dChanged, FALSE
  invoke MemZero, addr bSeen, sizeof(bSeen)

  ;1. The keys found in the open Editors are authoritative
  invoke BmNextEditor, pSlnMgr, 0
  .while xax != NULL
    mov pEditor, xax
    mov hEdWnd, xcx
    mov xbx, xax
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
      mov dLineIndex, 0
      .while TRUE
        mov eax, dLineIndex
        mov xbx, pEditor
        .break .if eax >= [xbx].$Obj(Editor).Lines.dCount
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, eax
        mov eax, [xax].$Obj(EditorLine).dBookmark
        .if eax != 0
          invoke BmKeyToIndex, eax
          .if eax != -1
            mov dKeyIndex, eax
            .if bSeen[xax] == 0                         ;A key restored by Undo can appear twice
              mov bSeen[xax], 1
              invoke BmEntry, pTable, dKeyIndex
              mov xdi, xax                              ;xdi -> BOOKMARK
              mov xbx, pEditor
              mov esi, TRUE                             ;Assume the entry must be updated
              .if [xdi].BOOKMARK.pFileName != NULL
                invoke StrIComp, [xdi].BOOKMARK.pFileName, [xbx].$Obj(Editor).pFullFileName
                .if eax == 0
                  mov eax, dLineIndex
                  .if eax == [xdi].BOOKMARK.dLineIndex
                    xor esi, esi                        ;Unchanged
                  .endif
                .endif
              .endif
              .if esi != FALSE
                invoke BmMarkFileProject, pSlnMgr, [xdi].BOOKMARK.pFileName   ;Old place
                mov xbx, pEditor
                invoke StrReplaceWithCopy, addr [xdi].BOOKMARK.pFileName, [xbx].$Obj(Editor).pFullFileName
                m2m [xdi].BOOKMARK.dLineIndex, dLineIndex, eax
                invoke BmMarkFileProject, pSlnMgr, [xdi].BOOKMARK.pFileName   ;New place
                mov dChanged, TRUE
              .endif
            .endif
          .endif
        .endif
        inc dLineIndex
      .endw
    .endif
    invoke BmNextEditor, pSlnMgr, hEdWnd
  .endw

  ;2. A key of an open file that is no longer found was deleted with its line
  mov dKeyIndex, 0
  .while dKeyIndex < BOOKMARK_COUNT
    mov eax, dKeyIndex
    .if bSeen[xax] == 0
      invoke BmEntry, pTable, dKeyIndex
      mov xdi, xax
      .if [xdi].BOOKMARK.pFileName != NULL
        invoke BmFindEditor, pSlnMgr, [xdi].BOOKMARK.pFileName
        .if xax != NULL
          invoke BmFreeEntry, pSlnMgr, xdi
          mov dChanged, TRUE
        .endif
      .endif
    .endif
    inc dKeyIndex
  .endw

  .if dChanged != FALSE
    OCall pSlnMgr::SolutionManager.UpdateGui
  .endif
  ret
BmSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmApplyToEditor
; Purpose:    Set the bookmarks of the table in the lines of a newly loaded Editor.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

BmApplyToEditor proc uses xbx xdi xsi pEditor:POINTER
  local pTable:POINTER, dKeyIndex:DWORD

  mov xbx, pEditor
  .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
    ret
  .endif
  .if [xbx].$Obj(Editor).pFullFileName == NULL
    ret
  .endif
  invoke BrkApplyToEditor, xbx                          ;Breakpoints too
  mov xax, [xbx].$Obj(Editor).pOwner                    ;xax -> ClientWnd
  mov xax, [xax].$Obj(ClientWnd).pOwner                 ;xax -> Application
  lea xsi, [xax].$Obj(Application).SlnMgr               ;xsi -> SolutionManager
  invoke BmTable, xsi, FALSE
  .if xax == NULL
    ret
  .endif
  mov pTable, xax
  mov dKeyIndex, 0
  .while dKeyIndex < BOOKMARK_COUNT
    invoke BmEntry, pTable, dKeyIndex
    mov xdi, xax
    .if [xdi].BOOKMARK.pFileName != NULL
      invoke StrIComp, [xdi].BOOKMARK.pFileName, [xbx].$Obj(Editor).pFullFileName
      .if eax == 0
        mov eax, [xdi].BOOKMARK.dLineIndex
        .if eax < [xbx].$Obj(Editor).Lines.dCount
          OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, eax
          mov xdi, xax
          invoke BmIndexToKey, dKeyIndex
          mov [xdi].$Obj(EditorLine).dBookmark, eax
        .endif
      .endif
    .endif
    inc dKeyIndex
  .endw
  ret
BmApplyToEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmSetLine
; Purpose:    Set or remove the bookmark of an Editor line. A key that is used elsewhere is moved.
; Arguments:  Arg1: -> Editor.
;             Arg2: Line index.
;             Arg3: Key index (0..34) or -1 to remove the bookmark of the line.
; Return:     Nothing.

BmSetLine proc uses xbx xdi xsi pEditor:POINTER, dLineIndex:DWORD, dKeyIndex:DWORD
  local pTable:POINTER, pLine:POINTER, dKey:DWORD, pOtherEditor:POINTER

  mov xbx, pEditor
  mov xax, [xbx].$Obj(Editor).pOwner
  mov xax, [xax].$Obj(ClientWnd).pOwner
  lea xsi, [xax].$Obj(Application).SlnMgr               ;xsi -> SolutionManager
  invoke BmTable, xsi, TRUE
  .if xax == NULL
    ret
  .endif
  mov pTable, xax
  invoke BmSync, xsi                                    ;Table = current state

  mov eax, dLineIndex
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    ret
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
  mov pLine, xax

  ;Remove the current bookmark of the line
  mov xdi, pLine
  mov eax, [xdi].$Obj(EditorLine).dBookmark
  .if eax != 0
    mov [xdi].$Obj(EditorLine).dBookmark, 0
    invoke BmKeyToIndex, eax
    .if eax != -1
      invoke BmEntry, pTable, eax
      invoke BmFreeEntry, xsi, xax
    .endif
  .endif

  .if dKeyIndex != -1
    invoke BmIndexToKey, dKeyIndex
    mov dKey, eax

    ;The key is unique in the solution => remove it from its previous place
    invoke BmEntry, pTable, dKeyIndex
    mov xdi, xax
    .if [xdi].BOOKMARK.pFileName != NULL
      invoke BmFindEditor, xsi, [xdi].BOOKMARK.pFileName
      .if xax != NULL
        invoke BmEditorClearKey, xax, dKey
      .endif
      invoke BmFreeEntry, xsi, xdi
    .endif
    invoke BmEditorClearKey, xbx, dKey                  ;E.g. an unnamed Editor

    ;Set the new one
    mov xax, pLine
    m2m [xax].$Obj(EditorLine).dBookmark, dKey, ecx
    .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
      invoke StrReplaceWithCopy, addr [xdi].BOOKMARK.pFileName, [xbx].$Obj(Editor).pFullFileName
      m2m [xdi].BOOKMARK.dLineIndex, dLineIndex, eax
      invoke BmMarkFileProject, xsi, [xdi].BOOKMARK.pFileName
    .endif
  .endif

  invoke BmRedrawEditors, xsi
  OCall xsi::SolutionManager.UpdateGui
  ret
BmSetLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmClearAll
; Purpose:    Remove all bookmarks (solution closed). Projects are not marked as changed.
; Arguments:  Arg1: -> SolutionManager.
; Return:     Nothing.

BmClearAll proc uses xbx xdi pSlnMgr:POINTER
  local dKeyIndex:DWORD, hEdWnd:HWND

  invoke BrkClearAll, pSlnMgr, FALSE                    ;Breakpoints too
  invoke BmTable, pSlnMgr, FALSE
  .if xax != NULL
    mov xdi, xax
    mov dKeyIndex, 0
    .while dKeyIndex < BOOKMARK_COUNT
      invoke BmEntry, xdi, dKeyIndex
      mov xbx, xax
      invoke StrDispose, [xbx].BOOKMARK.pFileName
      mov [xbx].BOOKMARK.pFileName, NULL
      inc dKeyIndex
    .endw
  .endif
  invoke BmNextEditor, pSlnMgr, 0
  .while xax != NULL
    mov xbx, xax
    mov hEdWnd, xcx
    .ColForEach [xbx].$Obj(Editor).Lines, edi
      mov [xax].$Obj(EditorLine).dBookmark, 0
    .ColNext
    invoke RedrawWindow, hEdWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
    invoke BmNextEditor, pSlnMgr, hEdWnd
  .endw
  ret
BmClearAll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmProjectRemoved
; Purpose:    Remove the bookmarks of the files of a project that leaves the solution.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Project HTREEITEM (still in the TreeView).
; Return:     Nothing.

BmProjectRemoved proc uses xbx xdi pSlnMgr:POINTER, hProject:HTREEITEM
  local pTable:POINTER, dKeyIndex:DWORD

  invoke BrkProjectRemoved, pSlnMgr, hProject           ;Breakpoints too
  invoke BmTable, pSlnMgr, FALSE
  .if xax == NULL
    ret
  .endif
  mov pTable, xax
  invoke BmSync, pSlnMgr
  mov dKeyIndex, 0
  .while dKeyIndex < BOOKMARK_COUNT
    invoke BmEntry, pTable, dKeyIndex
    mov xdi, xax
    .if [xdi].BOOKMARK.pFileName != NULL
      invoke BmProjectOfFile, pSlnMgr, [xdi].BOOKMARK.pFileName
      .if xax == hProject
        invoke BmFindEditor, pSlnMgr, [xdi].BOOKMARK.pFileName
        .if xax != NULL
          mov xbx, xax
          invoke BmIndexToKey, dKeyIndex
          invoke BmEditorClearKey, xbx, eax
        .endif
        invoke StrDispose, [xdi].BOOKMARK.pFileName     ;The project is removed => no dirty mark
        mov [xdi].BOOKMARK.pFileName, NULL
      .endif
    .endif
    inc dKeyIndex
  .endw
  invoke BmRedrawEditors, pSlnMgr
  ret
BmProjectRemoved endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmSaveToJson
; Purpose:    Add the "Bookmarks" array of a project to its JSON document.
;             File names are stored relative to the project directory if possible.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Json object.
;             Arg3: Project HTREEITEM.
; Return:     Nothing.

BmSaveToJson proc uses xbx xdi xsi pSlnMgr:POINTER, pJson:POINTER, hProject:HTREEITEM
  local pTable:POINTER, dKeyIndex:DWORD, pArray:POINTER, pChild:POINTER, pName:PSTRING
  local cProjDir[ADE_PATH_CHARS]:CHR, cRelName[MAX_PATH]:CHR, cKey[2]:CHR, cLine[16]:CHR

  invoke BrkSaveToJson, pSlnMgr, pJson, hProject        ;"Breakpoints"
  mov xsi, pSlnMgr
  invoke BmTable, xsi, FALSE
  .if xax == NULL
    ret
  .endif
  mov pTable, xax
  invoke BmSync, xsi
  OCall xsi::SolutionManager.GetProjectBaseDir, hProject, addr cProjDir

  mov xbx, pJson
  m2z pArray
  mov dKeyIndex, 0
  .while dKeyIndex < BOOKMARK_COUNT
    invoke BmEntry, pTable, dKeyIndex
    mov xdi, xax
    .if [xdi].BOOKMARK.pFileName != NULL
      invoke BmProjectOfFile, xsi, [xdi].BOOKMARK.pFileName
      .if xax == hProject
        .if pArray == NULL
          mov pArray, $OCall(xbx::Json.AddArray, addr [xbx].$Obj(Json).RootProperty, addr szBookmarks)
        .endif
        ;Key
        invoke BmKeyStr, addr cKey, dKeyIndex
        ;File name (relative if possible, otherwise with variables for the start)
        m2m pName, [xdi].BOOKMARK.pFileName, xax
        xor eax, eax
        .if cProjDir != 0
          invoke AdePathRelative, addr cRelName, addr cProjDir, FILE_ATTRIBUTE_DIRECTORY, \
                                     pName, FILE_ATTRIBUTE_NORMAL
        .endif
        .if eax == FALSE
          invoke AdePathToVars, pName, addr cRelName, lengthof cRelName
        .endif
        lea xax, cRelName
        mov pName, xax
        ;Line
        invoke dword2dec, addr cLine, [xdi].BOOKMARK.dLineIndex

        mov pChild, $OCall(xbx::Json.AddObject, pArray, NULL)
        OCall xbx::Json.AddData, pChild, addr szBmKey, JSON_TYPE_STRING, addr cKey
        OCall xbx::Json.AddData, pChild, addr szFileName, JSON_TYPE_STRING, pName
        OCall xbx::Json.AddData, pChild, addr szBmLine, JSON_TYPE_NUMBER, addr cLine
      .endif
    .endif
    inc dKeyIndex
  .endw
  ret
BmSaveToJson endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmLoadFromJson
; Purpose:    Read the "Bookmarks" array of a loaded project. A key that is already used in the
;             solution is ignored.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Json object.
;             Arg3: Project HTREEITEM.
; Return:     Nothing.

BmLoadFromJson proc uses xbx xdi xsi pSlnMgr:POINTER, pJson:POINTER, hProject:HTREEITEM
  local pTable:POINTER, pArray:POINTER, pChild:POINTER, dIndex:DWORD, dKeyIndex:DWORD
  local dLine:DWORD, pRelName:PSTRING, pLine:POINTER
  local cProjDir[ADE_PATH_CHARS]:CHR, cFullName[ADE_PATH_CHARS]:CHR, cExp[ADE_PATH_CHARS]:CHR

  invoke BrkLoadFromJson, pSlnMgr, pJson, hProject      ;"Breakpoints"
  mov xsi, pSlnMgr
  mov xbx, pJson                                        ;JsonValue uses xbx
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szBookmarks
  .if xax == NULL
    ret
  .endif
  mov pArray, xax
  invoke BmTable, xsi, TRUE
  .if xax == NULL
    ret
  .endif
  mov pTable, xax
  OCall xsi::SolutionManager.GetProjectBaseDir, hProject, addr cProjDir

  mov dIndex, 0
  .while TRUE
    OCall xbx::Json.GetArrayItem, pArray, dIndex
    .break .if xax == NULL
    mov pChild, xax
    inc dIndex

    JsonValue pChild, addr szBmKey
    .continue .if xax == NULL
    movzx eax, CHR ptr [xax]
    invoke BmKeyToIndex, eax
    .continue .if eax == -1
    mov dKeyIndex, eax

    JsonValue pChild, addr szFileName
    .continue .if xax == NULL
    mov pRelName, xax

    mov dLine, 0
    JsonValue pChild, addr szBmLine
    .if xax != NULL
      invoke dec2dword, xax
      mov dLine, eax
    .endif

    ;Full file name ($(ObjAsmDir), %Name% expanded first: such a name is absolute)
    invoke AdePathExpand, pRelName, addr cExp, lengthof cExp
    lea xax, cExp
    mov pRelName, xax
    mov cFullName, 0
    .if cProjDir != 0
      invoke AdePathCombine, addr cFullName, addr cProjDir, pRelName
    .else
      invoke GetFullPathName, pRelName, lengthof cFullName, addr cFullName, NULL
    .endif
    .continue .if cFullName == 0

    invoke BmEntry, pTable, dKeyIndex
    mov xdi, xax
    .continue .if [xdi].BOOKMARK.pFileName != NULL      ;Key already used in the solution
    invoke StrNew, addr cFullName
    mov [xdi].BOOKMARK.pFileName, xax
    m2m [xdi].BOOKMARK.dLineIndex, dLine, eax

    ;The file may already be open
    invoke BmFindEditor, xsi, addr cFullName
    .if xax != NULL
      mov xdi, xax
      mov eax, dLine
      .if eax < [xdi].$Obj(Editor).Lines.dCount
        invoke BmIndexToKey, dKeyIndex
        invoke BmEditorClearKey, xdi, eax
        OCall [xdi].$Obj(Editor).Lines::Collection.ItemAt, dLine
        mov pLine, xax
        invoke BmIndexToKey, dKeyIndex
        mov xcx, pLine
        mov [xcx].$Obj(EditorLine).dBookmark, eax
        invoke RedrawWindow, [xdi].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
      .endif
    .endif
  .endw
  ret
BmLoadFromJson endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmGoto
; Purpose:    Open the file of a bookmark and show its line.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Key index.
; Return:     eax = TRUE if succeeded.

BmGoto proc uses xbx xdi xsi pSlnMgr:POINTER, dKeyIndex:DWORD
  local pTable:POINTER, pFileName:PSTRING, dLine:DWORD, dKey:DWORD

  mov xsi, pSlnMgr
  invoke BmTable, xsi, FALSE
  .if xax == NULL
    xor eax, eax
    ret
  .endif
  mov pTable, xax
  invoke BmSync, xsi
  invoke BmEntry, pTable, dKeyIndex
  mov xdi, xax
  .if [xdi].BOOKMARK.pFileName == NULL
    xor eax, eax
    ret
  .endif
  invoke StrNew, [xdi].BOOKMARK.pFileName               ;LaunchEditor may change the table (BmSync)
  mov pFileName, xax
  m2m dLine, [xdi].BOOKMARK.dLineIndex, eax
  invoke BmIndexToKey, dKeyIndex
  mov dKey, eax

  mov xax, [xsi].$Obj(SolutionManager).pOwner          ;xax -> Application
  OCall xax::Application.LaunchEditor, pFileName, SW_SHOW
  mov xbx, xax                                          ;xbx -> Editor or NULL
  invoke StrDispose, pFileName
  .if xbx == NULL
    xor eax, eax
    ret
  .endif

  ;The line that carries the key (it can differ from the table if the file was edited)
  xor edi, edi
  .while edi < [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
    mov ecx, dKey
    .if [xax].$Obj(EditorLine).dBookmark == ecx
      mov dLine, edi
      .break
    .endif
    inc edi
  .endw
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
BmGoto endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmShowLine
; Purpose:    Put the caret at the beginning of a line of an Editor and scroll it into view.
; Arguments:  Arg1: -> Editor.
;             Arg2: Line index.
; Return:     Nothing.

BmShowLine proc uses xbx xdi pEditor:POINTER, dLine:DWORD
  mov xbx, pEditor
  OCall xbx::Editor.FoldReveal, dLine                   ;A folded line must be visible
  OCall xbx::Editor.SelectionResetAll
  mov xdi, [xbx].$Obj(Editor).pFocusedView
  .if xdi != NULL
    m2m [xdi].$Obj(EditorView).CaretLocation.dLineIndex, dLine, eax
    mov [xdi].$Obj(EditorView).CaretLocation.dCharIndex, 0
    mov [xdi].$Obj(EditorView).dLockedCharIndex, -1
    OCall xdi::EditorView.ScrollPageLeft, -1
    OCall xdi::EditorView.ScrollCaretInViewTop
    OCall xdi::EditorView.ScrollCaretInViewBottom
    OCall xdi::EditorView.CaretSet
    invoke SetFocus, [xdi].$Obj(EditorView).hWnd
  .endif
  invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
  ret
BmShowLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmStep
; Purpose:    Jump to the previous or next bookmark of the solution, starting at the caret of the
;             active Editor. The bookmarks are ordered by full file name and line, so the search
;             continues in the next (previous) file and wraps around after the last (first) one.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Active Editor or NULL (start at the beginning).
;             Arg3: Direction: 1 = next, -1 = previous.
; Return:     eax = TRUE if a bookmark was found.

BmStep proc uses xbx xdi xsi pSlnMgr:POINTER, pEditor:POINTER, sdDirection:SDWORD
  local pTable:POINTER, pCurFile:PSTRING, dCurLine:DWORD
  local dKeyIndex:DWORD, dBest:DWORD, dWrap:DWORD

  mov xsi, pSlnMgr
  invoke BmSync, xsi                                    ;Lines of the open Editors
  invoke BmTable, xsi, FALSE
  .if xax == NULL
    invoke MessageBeep, MB_OK
    xor eax, eax
    ret
  .endif
  mov pTable, xax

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
  mov dWrap, -1                                         ;First (last) one for the wrap around
  mov dKeyIndex, 0
  .while dKeyIndex < BOOKMARK_COUNT
    invoke BmEntry, pTable, dKeyIndex
    mov xdi, xax
    .if [xdi].BOOKMARK.pFileName != NULL
      ;Wrap candidate: smallest (next) or largest (previous) position
      .if dWrap == -1
        m2m dWrap, dKeyIndex, eax
      .else
        invoke BmEntry, pTable, dWrap
        mov xbx, xax                                    ;xbx -> Wrap candidate
        invoke BmCmpPos, [xdi].BOOKMARK.pFileName, [xdi].BOOKMARK.dLineIndex, \
                         [xbx].BOOKMARK.pFileName, [xbx].BOOKMARK.dLineIndex
        .if sdDirection < 0
          neg eax
        .endif
        .if SDWORD ptr eax < 0
          m2m dWrap, dKeyIndex, eax
        .endif
      .endif
      ;Candidate after (before) the caret
      .if pCurFile != NULL
        invoke BmCmpPos, [xdi].BOOKMARK.pFileName, [xdi].BOOKMARK.dLineIndex, pCurFile, dCurLine
        .if sdDirection < 0
          neg eax
        .endif
        .if SDWORD ptr eax > 0
          .if dBest == -1
            m2m dBest, dKeyIndex, eax
          .else
            invoke BmEntry, pTable, dBest
            mov xbx, xax                                ;xbx -> Best candidate
            invoke BmCmpPos, [xdi].BOOKMARK.pFileName, [xdi].BOOKMARK.dLineIndex, \
                             [xbx].BOOKMARK.pFileName, [xbx].BOOKMARK.dLineIndex
            .if sdDirection < 0
              neg eax
            .endif
            .if SDWORD ptr eax < 0
              m2m dBest, dKeyIndex, eax
            .endif
          .endif
        .endif
      .endif
    .endif
    inc dKeyIndex
  .endw

  .if dBest == -1
    m2m dBest, dWrap, eax                               ;Wrap around
  .endif
  .if dBest == -1
    invoke MessageBeep, MB_OK                           ;No bookmarks
    xor eax, eax
    ret
  .endif
  invoke BmGoto, xsi, dBest
  ret
BmStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmCmpPos
; Purpose:    Compare two bookmark positions (full file name, then line).
; Arguments:  Arg1: -> File name A.
;             Arg2: Line index A.
;             Arg3: -> File name B.
;             Arg4: Line index B.
; Return:     eax = < 0 if A is before B, 0 if equal, > 0 if A is after B.

BmCmpPos proc pFileA:PSTRING, dLineA:DWORD, pFileB:PSTRING, dLineB:DWORD
  invoke StrIComp, pFileA, pFileB
  .if eax == 0
    mov ecx, dLineA
    .if ecx < dLineB
      mov eax, -1
    .elseif ecx > dLineB
      mov eax, 1
    .endif
  .endif
  ret
BmCmpPos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmMenuCopy
; Purpose:    Copy a file name into an NeoMenu item text. The characters that NeoMenu interprets
;             ($ resource marker, ~ shortcut separator) are replaced by look-alikes.
; Arguments:  Arg1: -> Destination.
;             Arg2: -> Source.
;             Arg3: TRUE to double a "&" (menu text), FALSE for the help text.
; Return:     xax -> ZTC of the destination.

BmMenuCopy proc pDest:PSTRING, pSrc:PSTRING, dDoubleAmp:DWORD
  mov xdx, pDest
  mov xcx, pSrc
  .while TRUE
    movzx eax, CHR ptr [xcx]
    .break .if eax == 0
    .if eax == "$"
      if sizeof(CHR) eq 2
        mov eax, 0FF04h                                 ;Fullwidth dollar sign
      else
        mov eax, 0A4h                                   ;Currency sign
      endif
    .elseif eax == "~"
      if sizeof(CHR) eq 2
        mov eax, 0223Ch                                 ;Tilde operator
      else
        mov eax, 098h                                   ;Small tilde
      endif
    .elseif eax == "&"
      .if dDoubleAmp != FALSE
        mov CHR ptr [xdx], $SubReg(xax, sizeof(CHR))    ;"&&" = a literal "&"
        add xdx, sizeof(CHR)
      .endif
    .endif
    mov CHR ptr [xdx], $SubReg(xax, sizeof(CHR))
    add xdx, sizeof(CHR)
    add xcx, sizeof(CHR)
  .endw
  mov CHR ptr [xdx], 0
  mov xax, xdx
  ret
BmMenuCopy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmMenuArrow
; Purpose:    Write " -> " (">" can't be passed to the WriteF macro).
; Arguments:  Arg1: -> Destination.
; Return:     xax -> ZTC of the destination.

BmMenuArrow proc pDest:PSTRING
  mov xax, pDest
  mov CHR ptr [xax], " "
  mov CHR ptr [xax + 1*sizeof(CHR)], "-"
  mov CHR ptr [xax + 2*sizeof(CHR)], ">"
  mov CHR ptr [xax + 3*sizeof(CHR)], " "
  mov CHR ptr [xax + 4*sizeof(CHR)], 0
  add xax, 4*sizeof(CHR)
  ret
BmMenuArrow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmMenuTrack
; Purpose:    Show a bookmark popup menu drawn by the NeoMenu of the Application and destroy it.
;             The menu is tracked on the Application window, where NeoMenu intercepts the owner
;             draw messages and shows the help text of the selected item on the statusbar.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Popup menu HANDLE (NeoMenu item text format).
;             Arg3: Screen X position.
;             Arg4: Screen Y position.
; Return:     eax = Chosen command ID or zero.

BmMenuTrack proc uses xdi xsi pSlnMgr:POINTER, hMenu:HMENU, sdPosX:SDWORD, sdPosY:SDWORD
  local MII:MENUITEMINFO, dCount:DWORD, dCommand:DWORD

  mov xax, pSlnMgr
  mov xsi, [xax].$Obj(SolutionManager).pOwner          ;xsi -> Application
  lea xdi, [xsi].$Obj(Application).Menu                 ;xdi -> NeoMenu

  OCall xdi::NeoMenu.Convert, hMenu, FALSE                ;Owner drawn like all other menus
  invoke TrackPopupMenu, hMenu, TPM_LEFTALIGN or TPM_TOPALIGN or TPM_RIGHTBUTTON or \
                         TPM_RETURNCMD, sdPosX, sdPosY, 0, [xsi].$Obj(Application).hWnd, NULL
  mov dCommand, eax
  OCall xdi::NeoMenu.SendHelp, NULL                       ;Clear the help text

  ;Free the XMenuItems before the menu is destroyed
  invoke GetMenuItemCount, hMenu
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov dCount, eax
  mov MII.cbSize, sizeof(MENUITEMINFO)
  .while dCount != 0
    dec dCount
    mov MII.fMask, MIIM_DATA
    mov MII.dwItemData, 0
    invoke GetMenuItemInfo, hMenu, dCount, TRUE, addr MII
    .if eax != FALSE && MII.dwItemData != 0
      OCall [xdi].$Obj(NeoMenu).MenuItemColl::Collection.Dispose, MII.dwItemData
    .endif
  .endw
  invoke DestroyMenu, hMenu
  mov eax, dCommand
  ret
BmMenuTrack endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmSortUsed
; Purpose:    Get the used keys sorted by position (full file name, then line).
; Arguments:  Arg1: -> BOOKMARK array or NULL.
;             Arg2: -> DWORD array[BOOKMARK_COUNT] that receives the key indices.
; Return:     eax = Number of used keys.

BmSortUsed proc uses xbx xdi xsi pTable:POINTER, pOrder:POINTER
  local dCount:DWORD, dKeyIndex:DWORD, pNewName:PSTRING, dNewLine:DWORD, dPrevKey:DWORD

  mov dCount, 0
  .if pTable != NULL
    mov dKeyIndex, 0
    .while dKeyIndex < BOOKMARK_COUNT
      invoke BmEntry, pTable, dKeyIndex
      .if [xax].BOOKMARK.pFileName != NULL
        m2m pNewName, [xax].BOOKMARK.pFileName, xcx
        m2m dNewLine, [xax].BOOKMARK.dLineIndex, ecx
        ;Insertion sort: move the entries after the new one up
        mov ebx, dCount
        mov xsi, pOrder
        .while ebx != 0
          mov eax, [xsi + sizeof(DWORD)*xbx - sizeof(DWORD)]
          mov dPrevKey, eax
          invoke BmEntry, pTable, dPrevKey
          mov xdi, xax
          invoke BmCmpPos, [xdi].BOOKMARK.pFileName, [xdi].BOOKMARK.dLineIndex, pNewName, dNewLine
          .break .if SDWORD ptr eax <= 0
          mov eax, [xsi + sizeof(DWORD)*xbx - sizeof(DWORD)]
          mov [xsi + sizeof(DWORD)*xbx], eax
          dec ebx
        .endw
        mov eax, dKeyIndex
        mov [xsi + sizeof(DWORD)*xbx], eax
        inc dCount
      .endif
      inc dKeyIndex
    .endw
  .endif
  mov eax, dCount
  ret
BmSortUsed endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmMenuAppendGroups
; Purpose:    Append the set bookmarks grouped by file to a menu (NeoMenu text format):
;               --- File name ---           titled separator
;               [K]  Line n                 one item per bookmark, help: full path (line)
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Menu HANDLE.
;             Arg3: Command ID of key index 0. The ID of an item is this value + key index.
;             Arg4: Flags of the first appended item (e.g. MF_MENUBARBREAK).
;             Arg5: TRUE to append a grayed "No bookmarks" item if no bookmark is set.
; Return:     eax = Number of bookmarks.

BmMenuAppendGroups proc uses xbx xdi xsi pSlnMgr:POINTER, hMenu:HMENU, dFirstID:DWORD, \
                        dFirstFlags:DWORD, dEmptyItem:DWORD
  local Order[BOOKMARK_COUNT]:DWORD, dCount:DWORD, dPos:DWORD, dKeyIndex:DWORD, pTable:POINTER
  local pPrevFile:PSTRING, pName:PSTRING, dLineNum:DWORD, dFlags:DWORD, dNewFile:DWORD
  local dStrID:DWORD, dMenuFlags:DWORD, xID:XWORD, cKey[2]:CHR, cLine[32]:CHR, cText[2*ADE_PATH_CHARS + 64]:CHR

  mov xsi, pSlnMgr
  invoke BmTable, xsi, FALSE
  mov pTable, xax
  invoke BmSortUsed, pTable, addr Order
  mov dCount, eax

  ;"Line" in the current language
  mov xax, [xsi].$Obj(SolutionManager).pOwner          ;xax -> Application
  mov eax, [xax].$Obj(Application).dLangID
  add eax, BM_STR_LINE
  mov dStrID, eax
  invoke LoadString, hInstance, dStrID, addr cLine, lengthof cLine
  .if eax == 0
    invoke StrCopy, addr cLine, addr szBmLine
  .endif

  m2m dFlags, dFirstFlags, eax
  mov pPrevFile, NULL
  mov dPos, 0
  .while TRUE
    mov eax, dPos
    .break .if eax >= dCount
    lea xcx, Order
    mov eax, [xcx + sizeof(DWORD)*xax]
    mov dKeyIndex, eax
    invoke BmEntry, pTable, dKeyIndex
    mov xdi, xax                                        ;xdi -> BOOKMARK

    ;New file => titled separator "--- File name ---"
    mov dNewFile, TRUE
    .if pPrevFile != NULL
      invoke StrIComp, pPrevFile, [xdi].BOOKMARK.pFileName
      .if eax == 0
        mov dNewFile, FALSE
      .endif
    .endif
    .if dNewFile != FALSE
      lea xbx, cText
      mov CHR ptr [xbx], "-"
      mov CHR ptr [xbx + sizeof(CHR)], "|"
      add xbx, 2*sizeof(CHR)
      mov pName, $invoke(PathFindFileName, [xdi].BOOKMARK.pFileName)
      invoke BmMenuCopy, xbx, pName, TRUE
      mov eax, dFlags
      or eax, MF_STRING or MF_DISABLED
      mov dMenuFlags, eax
      invoke AppendMenu, hMenu, dMenuFlags, 0, addr cText
      mov dFlags, MF_STRING
      m2m pPrevFile, [xdi].BOOKMARK.pFileName, xax
    .endif

    ;Item "[K]  Line n", help: full path (line)
    invoke BmKeyStr, addr cKey, dKeyIndex
    mov eax, [xdi].BOOKMARK.dLineIndex
    inc eax
    mov dLineNum, eax
    lea xbx, cText
    WriteF xbx, "|[&¦ST]  ¦ST ¦UD|", addr cKey, addr cLine, dLineNum
    invoke BmMenuCopy, xbx, [xdi].BOOKMARK.pFileName, FALSE
    mov xbx, xax
    WriteF xbx, " (¦UD)", dLineNum
    mov eax, dKeyIndex
    add eax, dFirstID
    mov xID, xax
    mov eax, dFlags
    or eax, MF_STRING
    mov dMenuFlags, eax
    invoke AppendMenu, hMenu, dMenuFlags, xID, addr cText
    mov dFlags, MF_STRING
    inc dPos
  .endw

  .if dCount == 0 && dEmptyItem != FALSE
    mov eax, dFlags
    or eax, MF_STRING or MF_GRAYED
    mov dMenuFlags, eax
    invoke AppendMenu, hMenu, dMenuFlags, 0, $OfsCStr("$161")   ;"No bookmarks"
  .endif
  mov eax, dCount
  ret
BmMenuAppendGroups endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmLineMenu
; Purpose:    Show the bookmark menu of an Editor line (click into the bookmark column).
;             The free keys are listed in columns ("[K]"), the used keys in a further column,
;             grouped by file ("[K]  Line n" below the file name). Choosing a key sets it on this
;             line (a used key is moved). The key of the clicked line is drawn bold (default
;             item). "Remove" deletes the bookmark of the line.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Line index.
;             Arg3: -> POINT (client coordinates of the View).
; Return:     Nothing.

BM_FREE_ROWS        equ   12                            ;Free keys per column

BmLineMenu proc uses xbx xdi xsi pView:POINTER, dLineIndex:DWORD, pPoint:PPOINT
  local hMenu:HMENU, dKeyIndex:DWORD, dLineKey:DWORD, dFlags:DWORD, pTable:POINTER
  local ScrPos:POINT, cText[64]:CHR, cKey[2]:CHR, pEditor:POINTER
  local dFree:DWORD, xID:XWORD

  mov xbx, pView
  mov xdi, [xbx].$Obj(EditorView).pEditor               ;xdi -> Editor
  mov pEditor, xdi
  mov xax, [xdi].$Obj(Editor).pOwner
  mov xax, [xax].$Obj(ClientWnd).pOwner
  lea xsi, [xax].$Obj(Application).SlnMgr               ;xsi -> SolutionManager

  mov eax, dLineIndex
  .if eax >= [xdi].$Obj(Editor).Lines.dCount
    ret
  .endif
  OCall [xdi].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
  m2m dLineKey, [xax].$Obj(EditorLine).dBookmark, ecx
  invoke BmSync, xsi
  invoke BmTable, xsi, TRUE
  mov pTable, xax

  mov hMenu, $invoke(CreatePopupMenu)

  ;Free keys in columns of BM_FREE_ROWS
  mov dFree, 0
  mov dKeyIndex, 0
  .while dKeyIndex < BOOKMARK_COUNT
    .if pTable != NULL
      invoke BmEntry, pTable, dKeyIndex
      .if [xax].BOOKMARK.pFileName != NULL
        inc dKeyIndex
        .continue                                       ;Used => listed in the file groups
      .endif
    .endif
    invoke BmKeyStr, addr cKey, dKeyIndex
    lea xdi, cText
    WriteF xdi, "|[&¦ST]", addr cKey
    mov dFlags, MF_STRING
    mov eax, dFree
    .if eax != 0
      xor edx, edx
      mov ecx, BM_FREE_ROWS
      div ecx
      .if edx == 0
        BitSet dFlags, MF_MENUBARBREAK                  ;Next column
      .endif
    .endif
    mov eax, dKeyIndex
    inc eax
    mov xID, xax
    invoke AppendMenu, hMenu, dFlags, xID, addr cText
    inc dFree
    inc dKeyIndex
  .endw

  ;Used keys grouped by file, in their own column
  mov dFlags, 0
  .if dFree != 0
    mov dFlags, MF_MENUBARBREAK
  .endif
  invoke BmMenuAppendGroups, xsi, hMenu, 1, dFlags, FALSE   ;Command = key index + 1

  ;The key of this line is bold (default item)
  .if dLineKey != 0
    invoke BmKeyToIndex, dLineKey
    .if eax != -1
      inc eax
      mov dKeyIndex, eax                                ;Command ID
      invoke SetMenuDefaultItem, hMenu, dKeyIndex, FALSE
    .endif
  .endif

  invoke AppendMenu, hMenu, MF_STRING or MF_DISABLED, 0, $OfsCStr("-|")
  mov dFlags, MF_STRING
  .if dLineKey == 0
    BitSet dFlags, MF_GRAYED
  .endif
  invoke AppendMenu, hMenu, dFlags, BM_CMD_REMOVE, $OfsCStr("$160")   ;"Remove|help"

  mov xcx, pPoint
  m2m ScrPos.x, [xcx].POINT.x, eax
  m2m ScrPos.y, [xcx].POINT.y, eax
  mov xbx, pView
  invoke ClientToScreen, [xbx].$Obj(EditorView).hWnd, addr ScrPos
  invoke BmMenuTrack, xsi, hMenu, ScrPos.x, ScrPos.y
  mov dKeyIndex, eax

  .if dKeyIndex == BM_CMD_REMOVE
    invoke BmSetLine, pEditor, dLineIndex, -1
  .elseif dKeyIndex != 0 && dKeyIndex <= BOOKMARK_COUNT
    dec dKeyIndex
    invoke BmSetLine, pEditor, dLineIndex, dKeyIndex
  .endif
  ret
BmLineMenu endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmMenuAppendList
; Purpose:    Append the set bookmarks grouped by file to a menu (see BmMenuAppendGroups). If no
;             bookmark is set, a grayed "No bookmarks" item is appended.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Menu HANDLE.
;             Arg3: Command ID of key index 0. The ID of an item is this value + key index.
; Return:     eax = Number of bookmarks.

BmMenuAppendList proc uses xsi pSlnMgr:POINTER, hMenu:HMENU, dFirstID:DWORD
  mov xsi, pSlnMgr
  invoke BmSync, xsi
  invoke BmMenuAppendGroups, xsi, hMenu, dFirstID, MF_STRING, TRUE
  ret
BmMenuAppendList endp


; --------------------------------------------------------------------------------------------------
; Procedure:  BmGotoMenu
; Purpose:    Show the list of bookmarks and jump to the chosen one (Edit > Bookmarks...).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Toolbar HANDLE: the list opens below its button. 0 = at the mouse position.
; Return:     Nothing.

BmGotoMenu proc uses xsi pSlnMgr:POINTER, hToolbar:HWND
  local hMenu:HMENU, dKeyIndex:DWORD, ScrPos:POINT, BtnRect:RECT

  mov xsi, pSlnMgr
  mov hMenu, $invoke(CreatePopupMenu)
  invoke BmMenuAppendList, xsi, hMenu, 1                ;Command = key index + 1
  invoke GetCursorPos, addr ScrPos
  .if hToolbar != 0
    invoke SendMessage, hToolbar, TB_GETRECT, IDM_EDIT_BOOKMARKS, addr BtnRect
    .if eax != FALSE
      m2m ScrPos.x, BtnRect.left, eax
      m2m ScrPos.y, BtnRect.bottom, eax
      invoke ClientToScreen, hToolbar, addr ScrPos
    .endif
  .endif
  invoke BmMenuTrack, xsi, hMenu, ScrPos.x, ScrPos.y
  mov dKeyIndex, eax
  .if dKeyIndex != 0 && dKeyIndex <= BOOKMARK_COUNT
    dec dKeyIndex
    invoke BmGoto, xsi, dKeyIndex
  .endif
  ret
BmGotoMenu endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmInitMenuPopup
; Purpose:    If the popup menu that is opened is the Bookmarks submenu of the Editor context menu,
;             rebuild it with the set bookmarks (commands IDM_BM_FIRST + key index).
; Arguments:  Arg1: -> Application.
;             Arg2: Popup menu HANDLE.
; Return:     Nothing.

BmInitMenuPopup proc uses xbx xdi xsi pApp:POINTER, hPopup:HMENU
  local MII:MENUITEMINFO, dCount:DWORD

  mov xsi, pApp
  mov xax, [xsi].$Obj(Application).hMenuContextEditor
  .if xax == 0
    ret
  .endif
  mov MII.cbSize, sizeof(MENUITEMINFO)
  mov MII.fMask, MIIM_SUBMENU
  mov MII.hSubMenu, 0
  invoke GetMenuItemInfo, [xsi].$Obj(Application).hMenuContextEditor, IDM_BM_POPUP, FALSE, addr MII
  .if eax == FALSE
    ret
  .endif
  mov xax, MII.hSubMenu
  .if xax == 0 || xax != hPopup
    ret
  .endif

  ;Remove the old items and their XMenuItems
  lea xdi, [xsi].$Obj(Application).Menu                 ;xdi -> NeoMenu
  invoke GetMenuItemCount, hPopup
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov dCount, eax
  .while dCount != 0
    dec dCount
    mov MII.fMask, MIIM_DATA
    mov MII.dwItemData, 0
    invoke GetMenuItemInfo, hPopup, dCount, TRUE, addr MII
    .if eax != FALSE && MII.dwItemData != 0
      OCall [xdi].$Obj(NeoMenu).MenuItemColl::Collection.Dispose, MII.dwItemData
    .endif
    invoke DeleteMenu, hPopup, dCount, MF_BYPOSITION
  .endw

  invoke BmMenuAppendList, addr [xsi].$Obj(Application).SlnMgr, hPopup, IDM_BM_FIRST
  OCall xdi::NeoMenu.Convert, hPopup, FALSE               ;Owner drawn like all other items
  ret
BmInitMenuPopup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmEditorSync
; Purpose:    Update the bookmark table from the open Editors, called by an Editor before its lines
;             are discarded (close, reload).
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

BmEditorSync proc pEditor:POINTER
  mov xax, pEditor
  mov xax, [xax].$Obj(Editor).pOwner                    ;xax -> ClientWnd
  mov xax, [xax].$Obj(ClientWnd).pOwner                 ;xax -> Application
  lea xax, [xax].$Obj(Application).SlnMgr
  invoke BmSync, xax
  ret
BmEditorSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BmDone
; Purpose:    Free the bookmark table (SolutionManager.Done).
; Arguments:  Arg1: -> SolutionManager.
; Return:     Nothing.

BmDone proc uses xbx xdi pSlnMgr:POINTER
  local dKeyIndex:DWORD

  invoke BrkDone                                        ;Breakpoints too
  mov xdi, pSlnMgr
  mov xax, [xdi].$Obj(SolutionManager).pBookmarks
  .if xax != NULL
    mov dKeyIndex, 0
    .while dKeyIndex < BOOKMARK_COUNT
      invoke BmEntry, [xdi].$Obj(SolutionManager).pBookmarks, dKeyIndex
      mov xbx, xax
      invoke StrDispose, [xbx].BOOKMARK.pFileName
      inc dKeyIndex
    .endw
    MemFree [xdi].$Obj(SolutionManager).pBookmarks
    mov [xdi].$Obj(SolutionManager).pBookmarks, NULL
  .endif
  ret
BmDone endp

