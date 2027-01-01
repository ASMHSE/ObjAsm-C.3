; ==================================================================================================
; Title:      ADE_Undo.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - Undo/Redo history file (.adeudo).
; Notes:      - The history of the Editors is stored next to the workspace file with the extension
;               .adeudo. It is written with the workspace (UdoSave) and read after the workspace
;               was loaded (UdoLoad).
;             - Only Editors whose text matches their file (not dirty) and that have a history are
;               stored. On load, a history is only applied if the Editor of the same file is open
;               and its text has the same line count and checksum (FNV-1a). It replaces the
;               current history. Otherwise it is skipped. A missing or damaged file only loses the
;               history.
;             - ACTIONs reference EditorLines by pointer. They are stored as line IDs:
;                 -1                 = no line
;                 0..n-1             = line index in the Editor (in the current state)
;                 UDO_DETACHED or k  = k-th line that is not in the Editor (deleted line or undone
;                                      insertion, owned by an ACTION). Its text is stored once.
;
; File layout (DWORD unless noted, strings written with Stream.StrWrite):
;   UDO_MAGIC, UDO_VERSION
;   Per Editor: 1
;     Full file name (string), line count, text checksum
;     Editor.dSaveCount, Actions.dActionIndex, Actions.dActionGroup, Actions.dSaveIndex
;     Change flags of each line (dFlags and ELF_CHANGE_MASK)
;     Detached line count, per line: change flags, char count, chars (count * sizeof(CHR) bytes)
;     ACTION count, per ACTION: dAction, dGroup, then
;       AAT_SELECTION: SelBegLocation (dCharIndex, dLineIndex), SelEndLocation
;       others: line ID, dLineIndex, dPosIndex, dChrCount, dOwnsLine, dFlags, dPrevFlags,
;               dNextFlags, dSaveCount
;               AAT_xxxCHARS only: 1 + chars (dChrCount * sizeof(CHR) bytes) or 0 if no chars
;   0 = end
; ==================================================================================================


UDO_MAGIC           equ   4F445541h                     ;"AUDO"
UDO_VERSION         equ   1
UDO_DETACHED        equ   80000000h                     ;Line ID flag: line not in the Editor
UDO_NO_LINE         equ   -1                            ;Line ID: no line
UDO_UNKNOWN         equ   -2                            ;UdoLineID: line not found
UDO_MAX_COUNT       equ   10000000                      ;Sanity limit of counts in the file

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoFileName
; Purpose:    Build the history file name from the workspace file name (extension .adeudo).
; Arguments:  Arg1: -> Workspace file name.
;             Arg2: -> Buffer (ADE_PATH_CHARS characters).
; Return:     Nothing.

UdoFileName proc uses xdi pWspFile:PSTRING, pBuffer:PSTRING
  invoke StrCCopy, pBuffer, pWspFile, ADE_PATH_CHARS - 8
  ;Find the extension: last "." after the last path separator
  mov xcx, pBuffer
  xor edx, edx                                          ;xdx -> Last "." or NULL
  .while TRUE
    movzx eax, CHR ptr [xcx]
    .break .if eax == 0
    .if eax == "."
      mov xdx, xcx
    .elseif eax == "\" || eax == "/"
      xor edx, edx
    .endif
    add xcx, sizeof(CHR)
  .endw
  .if xdx == NULL
    mov xdx, xcx                                        ;No extension => append
  .endif
  mov xdi, xdx
  invoke StrCopy, xdi, $OfsCStr(".adeudo")
  ret
UdoFileName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoTextHash
; Purpose:    Compute a FNV-1a checksum of the text of an Editor (length and chars of each line).
; Arguments:  Arg1: -> Editor.
; Return:     eax = Checksum.

UdoTextHash proc uses xbx xdi xsi pEditor:POINTER
  local dHash:DWORD, dIndex:DWORD

  mov xsi, pEditor
  mov dHash, 811C9DC5h                                  ;FNV-1a offset basis
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].$Obj(Editor).Lines.dCount
    OCall [xsi].$Obj(Editor).Lines::Collection.ItemAt, dIndex
    mov xbx, xax                                        ;xbx -> EditorLine
    mov edx, dHash
    mov ecx, [xbx].$Obj(EditorLine).dLength
    REPEAT 4                                            ;Line length (4 bytes)
      xor dl, cl
      imul edx, edx, 01000193h                          ;FNV prime
      shr ecx, 8
    ENDM
    mov xdi, [xbx].$Obj(EditorLine).pBuffer
    .if xdi != NULL
      mov ecx, [xbx].$Obj(EditorLine).dLength
      if sizeof(CHR) eq 2
        add ecx, ecx                                    ;Bytes
      endif
      .while ecx != 0
        xor dl, BYTE ptr [xdi]
        imul edx, edx, 01000193h
        inc xdi
        dec ecx
      .endw
    .endif
    mov dHash, edx
    inc dIndex
  .endw
  mov eax, dHash
  ret
UdoTextHash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoLineID
; Purpose:    Get the ID of an EditorLine referenced by an ACTION.
; Arguments:  Arg1: -> Editor.
;             Arg2: -> Array of detached EditorLine pointers.
;             Arg3: Number of detached lines in the array.
;             Arg4: -> EditorLine or NULL.
; Return:     eax = Line ID, UDO_NO_LINE or UDO_UNKNOWN if the line is neither in the Editor nor
;                   in the array.

UdoLineID proc uses xbx pEditor:POINTER, pDetached:POINTER, dDetCount:DWORD, pLine:POINTER
  mov xax, pLine
  .if xax == NULL
    mov eax, UDO_NO_LINE
    ret
  .endif
  mov xcx, pDetached
  xor edx, edx
  .while edx < dDetCount
    .if xax == [xcx + sizeof(POINTER)*xdx]
      mov eax, edx
      or eax, UDO_DETACHED
      ret
    .endif
    inc edx
  .endw
  mov xbx, pEditor
  OCall [xbx].$Obj(Editor).Lines::Collection.IndexOf, pLine
  .if eax == -1
    mov eax, UDO_UNKNOWN
  .endif
  ret
UdoLineID endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoStoreEditor
; Purpose:    Write the history of an Editor (with its leading 1 marker).
; Arguments:  Arg1: -> Stream.
;             Arg2: -> Editor.
; Return:     eax = TRUE if written, FALSE if nothing was written.

UdoStoreEditor proc uses xbx xdi xsi pStream:$ObjPtr(Stream), pEditor:POINTER
  local pDetached:POINTER, dDetCount:DWORD, dIndex:DWORD, dValue:DWORD, pLine:POINTER
  local dLineCount:DWORD, dActCount:DWORD, cVarName[ADE_PATH_CHARS]:CHR

  mov xbx, pEditor
  m2m dActCount, [xbx].$Obj(Editor).Actions.dCount, eax
  m2m dLineCount, [xbx].$Obj(Editor).Lines.dCount, eax

  ;Each ACTION references at most one line => array size
  mov eax, dActCount
  inc eax
  mov ecx, sizeof(POINTER)
  mul ecx
  MemAlloc eax
  .if xax == NULL
    xor eax, eax
    ret
  .endif
  mov pDetached, xax
  mov dDetCount, 0

  ;Pass 1: collect the lines that are not in the Editor
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dActCount
    OCall [xbx].$Obj(Editor).Actions::ActionCollection.ItemAt, dIndex
    .if [xax].ACTION.dAction != AAT_SELECTION && [xax].ACTION.pEditorLine != NULL
      m2m pLine, [xax].ACTION.pEditorLine, xcx
      invoke UdoLineID, xbx, pDetached, dDetCount, pLine
      .if eax == UDO_UNKNOWN
        mov xcx, pDetached
        mov edx, dDetCount
        mov xax, pLine
        mov [xcx + sizeof(POINTER)*xdx], xax
        inc dDetCount
      .endif
    .endif
    inc dIndex
  .endw

  ;Header
  OCall pStream::Stream.BinWrite32, 1                   ;Editor marker
  invoke AdePathToRel, [xbx].$Obj(Editor).pFullFileName, addr cVarName, lengthof cVarName
  OCall pStream::Stream.StrWrite, addr cVarName         ;.\..., $(ObjAsmDir), %Name%
  OCall pStream::Stream.BinWrite32, dLineCount
  invoke UdoTextHash, xbx
  mov dValue, eax
  OCall pStream::Stream.BinWrite32, dValue
  OCall pStream::Stream.BinWrite32, [xbx].$Obj(Editor).dSaveCount
  OCall pStream::Stream.BinWrite32, [xbx].$Obj(Editor).Actions.dActionIndex
  OCall pStream::Stream.BinWrite32, [xbx].$Obj(Editor).Actions.dActionGroup
  OCall pStream::Stream.BinWrite32, [xbx].$Obj(Editor).Actions.dSaveIndex

  ;Change flags of the lines
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dLineCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
    mov eax, [xax].$Obj(EditorLine).dFlags
    and eax, ELF_CHANGE_MASK
    mov dValue, eax
    OCall pStream::Stream.BinWrite32, dValue
    inc dIndex
  .endw

  ;Detached lines
  OCall pStream::Stream.BinWrite32, dDetCount
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dDetCount
    mov xcx, pDetached
    mov edx, dIndex
    mov xsi, [xcx + sizeof(POINTER)*xdx]                ;xsi -> EditorLine
    mov eax, [xsi].$Obj(EditorLine).dFlags
    and eax, ELF_CHANGE_MASK
    mov dValue, eax
    OCall pStream::Stream.BinWrite32, dValue
    mov eax, [xsi].$Obj(EditorLine).dLength
    .if [xsi].$Obj(EditorLine).pBuffer == NULL
      xor eax, eax
    .endif
    mov dValue, eax
    OCall pStream::Stream.BinWrite32, dValue
    .if dValue != 0
      mov eax, dValue
      if sizeof(CHR) eq 2
        add eax, eax                                    ;Bytes
      endif
      mov dValue, eax
      OCall pStream::Stream.BinWrite, [xsi].$Obj(EditorLine).pBuffer, dValue
    .endif
    inc dIndex
  .endw

  ;ACTIONs
  OCall pStream::Stream.BinWrite32, dActCount
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dActCount
    OCall [xbx].$Obj(Editor).Actions::ActionCollection.ItemAt, dIndex
    mov xdi, xax                                        ;xdi -> ACTION
    OCall pStream::Stream.BinWrite32, [xdi].ACTION.dAction
    OCall pStream::Stream.BinWrite32, [xdi].ACTION.dGroup
    .if [xdi].ACTION.dAction == AAT_SELECTION
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.SelBegLocation.dCharIndex
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.SelBegLocation.dLineIndex
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.SelEndLocation.dCharIndex
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.SelEndLocation.dLineIndex
    .else
      invoke UdoLineID, xbx, pDetached, dDetCount, [xdi].ACTION.pEditorLine
      mov dValue, eax
      OCall pStream::Stream.BinWrite32, dValue
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.dLineIndex
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.dPosIndex
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.dChrCount
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.dOwnsLine
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.dFlags
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.dPrevFlags
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.dNextFlags
      OCall pStream::Stream.BinWrite32, [xdi].ACTION.dSaveCount
      .if [xdi].ACTION.dAction == AAT_DELETECHARS || [xdi].ACTION.dAction == AAT_INSERTCHARS
        .if [xdi].ACTION.pChars != NULL
          OCall pStream::Stream.BinWrite32, 1
          mov eax, [xdi].ACTION.dChrCount
          if sizeof(CHR) eq 2
            add eax, eax                                ;Bytes
          endif
          mov dValue, eax
          .if dValue != 0
            OCall pStream::Stream.BinWrite, [xdi].ACTION.pChars, dValue
          .endif
        .else
          OCall pStream::Stream.BinWrite32, 0
        .endif
      .endif
    .endif
    inc dIndex
  .endw

  MemFree pDetached
  mov eax, TRUE
  ret
UdoStoreEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoScratch
; Purpose:    Make sure a scratch buffer has a minimum size.
; Arguments:  Arg1: -> Variable holding the buffer pointer (NULL at the beginning).
;             Arg2: -> Variable holding the buffer size.
;             Arg3: Required size in bytes.
; Return:     xax -> Buffer or NULL if failed.

UdoScratch proc uses xbx xdi ppBuffer:POINTER, pdSize:POINTER, dBytes:DWORD
  mov xbx, ppBuffer
  mov xdi, pdSize
  mov eax, dBytes
  .if eax > DWORD ptr [xdi] || POINTER ptr [xbx] == NULL
    mov xax, [xbx]
    .if xax != NULL
      MemFree xax
    .endif
    mov eax, dBytes
    add eax, 64
    mov DWORD ptr [xdi], eax
    MemAlloc eax
    mov [xbx], xax
    .if xax == NULL
      mov DWORD ptr [xdi], 0
    .endif
  .endif
  mov xax, [xbx]
  ret
UdoScratch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoFindEditor
; Purpose:    Find the open Editor of a file.
; Arguments:  Arg1: -> Application.
;             Arg2: -> Full file name.
; Return:     xax -> Editor or NULL.

UdoFindEditor proc uses xbx xdi pApp:POINTER, pFileName:PSTRING
  local hChild:HWND

  mov xbx, pApp
  mov xbx, [xbx].$Obj(Application).pClientWnd
  invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
  .while xax != 0
    mov hChild, xax
    invoke WspIsStoredEditor, hChild
    .if xax != NULL
      mov xdi, xax
      invoke StrIComp, [xdi].$Obj(Editor).pFullFileName, pFileName
      .if eax == 0
        mov xax, xdi
        ret
      .endif
    .endif
    invoke GetWindow, hChild, GW_HWNDNEXT
  .endw
  xor eax, eax
  ret
UdoFindEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoLoadEditor
; Purpose:    Read the history of an Editor (after its 1 marker) and apply it if it matches.
; Arguments:  Arg1: -> Stream.
;             Arg2: -> Application.
; Return:     eax = TRUE to continue, FALSE if the file is damaged (stop reading).

UdoLoadEditor proc uses xbx xdi xsi pStream:$ObjPtr(Stream), pApp:POINTER
  local Act:ACTION, pName:PSTRING, pEditor:POINTER, dResult:DWORD, dApply:DWORD
  local dLineCount:DWORD, dHash:DWORD, dSaveCount:DWORD, dActIndex:DWORD, dActGroup:DWORD
  local dSaveIndex:DWORD, pFlags:POINTER, pDetached:POINTER, dDetCount:DWORD, dDetMade:DWORD
  local pActions:POINTER, dActCount:DWORD, dActMade:DWORD, dIndex:DWORD, dValue:DWORD
  local dLength:DWORD, dBytes:DWORD, dLineID:DWORD, dHasChars:DWORD, pLine:POINTER
  local pScratch:POINTER, dScratchSize:DWORD, cExp[ADE_PATH_CHARS]:CHR

  mov dResult, TRUE
  mov dApply, FALSE
  mov pEditor, NULL
  mov pFlags, NULL
  mov pDetached, NULL
  mov pActions, NULL
  mov pScratch, NULL
  mov dScratchSize, 0
  mov dDetMade, 0
  mov dActMade, 0
  mov dDetCount, 0
  mov dActCount, 0

  ;Single pass block, .break on a damaged file
  .while TRUE
    ;Header
    mov pName, $OCall(pStream::Stream.StrRead)          ;Allocated with GlobalAlloc or NULL
    .if xax != NULL
      invoke AdePathFromRel, pName, addr cExp, lengthof cExp  ;.\..., $(ObjAsmDir), %Name%
      invoke UdoFindEditor, pApp, addr cExp
      mov pEditor, xax
      invoke GlobalFree, pName
    .endif
    mov dLineCount, $32($OCall(pStream::Stream.BinRead32))
    mov dHash, $32($OCall(pStream::Stream.BinRead32))
    mov dSaveCount, $32($OCall(pStream::Stream.BinRead32))
    mov dActIndex, $32($OCall(pStream::Stream.BinRead32))
    mov dActGroup, $32($OCall(pStream::Stream.BinRead32))
    mov dSaveIndex, $32($OCall(pStream::Stream.BinRead32))
    mov xax, pStream
    .if [xax].$Obj(Stream).dErrorCode != OBJ_OK || dLineCount > UDO_MAX_COUNT
      mov dResult, FALSE
      .break
    .endif

    ;Apply only to the unchanged file without a history
    mov xbx, pEditor
    .if xbx != NULL
      mov eax, dLineCount
      .if eax == [xbx].$Obj(Editor).Lines.dCount         ;Same text => the history fits
        invoke UdoTextHash, xbx
        .if eax == dHash
          mov dApply, TRUE
        .endif
      .endif
    .endif

    ;Change flags of the lines
    .if dApply != FALSE
      mov eax, dLineCount
      inc eax
      shl eax, 2
      MemAlloc eax
      mov pFlags, xax
      .if xax == NULL
        mov dApply, FALSE
      .endif
    .endif
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dLineCount
      OCall pStream::Stream.BinRead32
      mov xcx, pFlags
      .if xcx != NULL
        mov edx, dIndex
        mov [xcx + sizeof(DWORD)*xdx], eax
      .endif
      inc dIndex
    .endw

    ;Detached lines
    mov dDetCount, $32($OCall(pStream::Stream.BinRead32))
    .if dDetCount > UDO_MAX_COUNT
      mov dResult, FALSE
      .break
    .endif
    .if dApply != FALSE
      mov eax, dDetCount
      inc eax
      mov ecx, sizeof(POINTER)
      mul ecx
      MemAlloc eax
      mov pDetached, xax
      .if xax == NULL
        mov dApply, FALSE
      .endif
    .endif
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dDetCount
      mov dValue, $32($OCall(pStream::Stream.BinRead32))   ;Change flags
      mov dLength, $32($OCall(pStream::Stream.BinRead32))
      .if dLength > UDO_MAX_COUNT
        mov dResult, FALSE
        .break
      .endif
      mov eax, dLength
      if sizeof(CHR) eq 2
        add eax, eax
      endif
      mov dBytes, eax
      invoke UdoScratch, addr pScratch, addr dScratchSize, dBytes
      .if xax == NULL
        mov dResult, FALSE
        .break
      .endif
      .if dBytes != 0
        OCall pStream::Stream.BinRead, pScratch, dBytes
      .endif
      .if dApply != FALSE
        New EditorLine
        mov pLine, xax
        .if xax == NULL
          mov dApply, FALSE
        .else
          OCall pLine::EditorLine.Init, pEditor
          OCall pLine::EditorLine.BufferResize, dLength
          .if xax != NULL && dBytes != 0
            mov xdi, xax
            invoke MemClone, xdi, pScratch, dBytes
          .endif
          mov xcx, pLine
          mov xdx, [xcx].$Obj(EditorLine).pBuffer
          mov eax, dLength
          .if xdx != NULL
            mov CHR ptr [xdx + sizeof(CHR)*xax], 0      ;ZTC
          .else
            xor eax, eax
          .endif
          mov [xcx].$Obj(EditorLine).dLength, eax
          mov eax, dValue
          and eax, ELF_CHANGE_MASK
          or eax, ELF_WRAP_DIRTY
          mov [xcx].$Obj(EditorLine).dFlags, eax
          mov xdx, pDetached
          mov eax, dDetMade
          mov [xdx + sizeof(POINTER)*xax], xcx
          inc dDetMade
        .endif
      .endif
      inc dIndex
    .endw
    .break .if dResult == FALSE

    ;ACTIONs
    mov dActCount, $32($OCall(pStream::Stream.BinRead32))
    .if dActCount > UDO_MAX_COUNT
      mov dResult, FALSE
      .break
    .endif
    .if dApply != FALSE
      mov eax, dActCount
      inc eax
      mov ecx, sizeof(POINTER)
      mul ecx
      MemAlloc eax
      mov pActions, xax
      .if xax == NULL
        mov dApply, FALSE
      .endif
    .endif
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dActCount
      lea xdi, Act                                      ;Zero the ACTION
      mov ecx, sizeof(ACTION)
      xor eax, eax
      rep stosb
      mov Act.dAction, $32($OCall(pStream::Stream.BinRead32))
      mov Act.dGroup, $32($OCall(pStream::Stream.BinRead32))
      .if Act.dAction > AAT_SELECTION
        mov dResult, FALSE
        .break
      .endif
      .if Act.dAction == AAT_SELECTION
        mov Act.SelBegLocation.dCharIndex, $32($OCall(pStream::Stream.BinRead32))
        mov Act.SelBegLocation.dLineIndex, $32($OCall(pStream::Stream.BinRead32))
        mov Act.SelEndLocation.dCharIndex, $32($OCall(pStream::Stream.BinRead32))
        mov Act.SelEndLocation.dLineIndex, $32($OCall(pStream::Stream.BinRead32))
      .else
        mov dLineID, $32($OCall(pStream::Stream.BinRead32))
        mov Act.dLineIndex, $32($OCall(pStream::Stream.BinRead32))
        mov Act.dPosIndex, $32($OCall(pStream::Stream.BinRead32))
        mov Act.dChrCount, $32($OCall(pStream::Stream.BinRead32))
        mov Act.dOwnsLine, $32($OCall(pStream::Stream.BinRead32))
        mov Act.dFlags, $32($OCall(pStream::Stream.BinRead32))
        mov Act.dPrevFlags, $32($OCall(pStream::Stream.BinRead32))
        mov Act.dNextFlags, $32($OCall(pStream::Stream.BinRead32))
        mov Act.dSaveCount, $32($OCall(pStream::Stream.BinRead32))
        .if Act.dAction == AAT_DELETECHARS || Act.dAction == AAT_INSERTCHARS
          mov dHasChars, $32($OCall(pStream::Stream.BinRead32))
          .if dHasChars == 1
            .if Act.dChrCount > UDO_MAX_COUNT
              mov dResult, FALSE
              .break
            .endif
            mov eax, Act.dChrCount
            if sizeof(CHR) eq 2
              add eax, eax
            endif
            mov dBytes, eax
            invoke UdoScratch, addr pScratch, addr dScratchSize, dBytes
            .if xax == NULL
              mov dResult, FALSE
              .break
            .endif
            .if dBytes != 0
              OCall pStream::Stream.BinRead, pScratch, dBytes
            .endif
            .if dApply != FALSE
              mov Act.pChars, $invoke(StrCNew, pScratch, Act.dChrCount)
            .endif
          .endif
        .endif

        ;Line ID => EditorLine
        .if dApply != FALSE
          mov eax, dLineID
          .if eax == UDO_NO_LINE
            mov Act.pEditorLine, NULL
          .elseif eax & UDO_DETACHED
            and eax, not UDO_DETACHED
            .if eax < dDetMade
              mov xcx, pDetached
              mov xax, [xcx + sizeof(POINTER)*xax]
              mov Act.pEditorLine, xax
            .else
              mov dApply, FALSE                         ;Invalid ID
            .endif
          .elseif eax < dLineCount
            OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLineID
            mov Act.pEditorLine, xax
          .else
            mov dApply, FALSE                           ;Invalid ID
          .endif
          .if dApply != FALSE && Act.pEditorLine == NULL
            mov dApply, FALSE                           ;Text ACTIONs need a line
          .endif
          .if dApply == FALSE && Act.pChars != NULL
            invoke StrDispose, Act.pChars               ;Not stored in an ACTION
            mov Act.pChars, NULL
          .endif
        .endif
      .endif

      .if dApply != FALSE
        MemAlloc sizeof(ACTION)
        .if xax == NULL
          .if Act.pChars != NULL
            invoke StrDispose, Act.pChars
          .endif
          mov dApply, FALSE
        .else
          mov xdi, xax
          invoke MemClone, xdi, addr Act, sizeof(ACTION)
          mov xcx, pActions
          mov eax, dActMade
          mov [xcx + sizeof(POINTER)*xax], xdi
          inc dActMade
        .endif
      .endif
      inc dIndex
    .endw
    .break .if dResult == FALSE

    mov xax, pStream
    .if [xax].$Obj(Stream).dErrorCode != OBJ_OK
      mov dResult, FALSE
    .endif
    .break
  .endw

  ;Truncated file: DiskStream.BinRead32 returns an undefined value without an error behind the end
  ;  of the file. A complete record is always followed by at least the end marker (4 bytes).
  .if dResult != FALSE
    OCall pStream::Stream.GetSize
    mov dValue, eax
    OCall pStream::Stream.GetPos
    add eax, sizeof(DWORD)
    .if eax > dValue
      mov dResult, FALSE
    .endif
  .endif

  ;Consistency of the indices
  .if dResult == FALSE
    mov dApply, FALSE
  .endif
  .if dApply != FALSE
    mov eax, dActIndex
    .if eax > dActMade
      mov dApply, FALSE
    .endif
    mov eax, dSaveIndex
    .if eax != -1 && eax > dActMade
      mov dApply, FALSE
    .endif
  .endif

  .if dApply != FALSE
    ;Install the history
    mov xbx, pEditor
    OCall [xbx].$Obj(Editor).Actions::ActionCollection.DisposeAll
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dActMade
      mov xcx, pActions
      mov xax, [xcx + sizeof(POINTER)*xax]
      mov pLine, xax                                    ;-> ACTION
      OCall [xbx].$Obj(Editor).Actions::ActionCollection.InsertAt, dIndex, pLine  ;No merging
      inc dIndex
    .endw
    m2m [xbx].$Obj(Editor).Actions.dActionIndex, dActIndex, eax
    m2m [xbx].$Obj(Editor).Actions.dActionGroup, dActGroup, eax
    m2m [xbx].$Obj(Editor).Actions.dSaveIndex, dSaveIndex, eax
    m2m [xbx].$Obj(Editor).dSaveCount, dSaveCount, eax

    ;Change indicators of the lines
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dLineCount
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dIndex
      mov xcx, pFlags
      mov edx, dIndex
      mov edx, [xcx + sizeof(DWORD)*xdx]
      and edx, ELF_CHANGE_MASK
      mov ecx, [xax].$Obj(EditorLine).dFlags
      and ecx, not ELF_CHANGE_MASK
      or ecx, edx
      mov [xax].$Obj(EditorLine).dFlags, ecx
      inc dIndex
    .endw

    OCall xbx::Editor.ManageEditCmds
    invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN

  .else
    ;Discard what was created
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dActMade
      mov xcx, pActions
      mov xdi, [xcx + sizeof(POINTER)*xax]
      .if [xdi].ACTION.dAction == AAT_DELETECHARS || [xdi].ACTION.dAction == AAT_INSERTCHARS
        invoke StrDispose, [xdi].ACTION.pChars
      .endif
      MemFree xdi                                       ;The lines are freed below
      inc dIndex
    .endw
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dDetMade
      mov xcx, pDetached
      mov xax, [xcx + sizeof(POINTER)*xax]
      mov pLine, xax
      Destroy pLine::EditorLine.Done
      inc dIndex
    .endw
  .endif

  .if pFlags != NULL
    MemFree pFlags
  .endif
  .if pDetached != NULL
    MemFree pDetached
  .endif
  .if pActions != NULL
    MemFree pActions
  .endif
  .if pScratch != NULL
    MemFree pScratch
  .endif
  mov eax, dResult
  ret
UdoLoadEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoSave
; Purpose:    Write the Undo/Redo history of the open Editors next to the workspace file.
; Arguments:  Arg1: -> Application.
;             Arg2: -> Workspace file name.
; Return:     Nothing.

UdoSave proc uses xbx xdi xsi pApp:POINTER, pWspFile:PSTRING
  local DskStream:$Obj(DiskStream), cFileName[ADE_PATH_CHARS]:CHR, hChild:HWND
  local cTmpName[ADE_PATH_CHARS]:CHR, dResult:DWORD

  mov xsi, pApp
  mov dResult, FALSE
  invoke UdoFileName, pWspFile, addr cFileName
  ;Written to "<name>.tmp" first, only a complete file replaces the existing one. The file is
  ;  hidden: the temporary file is created hidden and keeps the attribute when it is renamed.
  invoke StrCCopy, addr cTmpName, addr cFileName, lengthof cTmpName - 5
  invoke StrLength, addr cTmpName
  lea xcx, cTmpName
  lea xcx, [xcx + sizeof(CHR)*xax]
  invoke StrCopy, xcx, $OfsCStr(".tmp")
  New DskStream::DiskStream
  OCall DskStream::DiskStream.Init, xsi, addr cTmpName, GENERIC_WRITE, \
                                    -1, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_HIDDEN, 0
  .if DskStream.dErrorCode == OBJ_OK
    OCall DskStream::DiskStream.BinWrite32, UDO_MAGIC
    OCall DskStream::DiskStream.BinWrite32, UDO_VERSION
    invoke AdeSetRelBase, pWspFile                      ;Files below its folder: .\...
    mov xbx, [xsi].$Obj(Application).pClientWnd
    invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
    .while xax != 0
      mov hChild, xax
      invoke WspIsStoredEditor, hChild
      .if xax != NULL
        mov xdi, xax
        ;Only a history that belongs to the file content (not dirty)
        mov eax, [xdi].$Obj(Editor).Actions.dActionIndex
        .if [xdi].$Obj(Editor).Actions.dCount != 0 && eax == [xdi].$Obj(Editor).Actions.dSaveIndex
          invoke UdoStoreEditor, addr DskStream, xdi
        .endif
      .endif
      invoke GetWindow, hChild, GW_HWNDNEXT
    .endw
    OCall DskStream::DiskStream.BinWrite32, 0           ;End
    invoke AdeSetRelBase, NULL
    .if DskStream.dErrorCode == OBJ_OK
      mov dResult, TRUE
    .endif
  .endif
  OCall DskStream::DiskStream.Done                      ;Closes the file
  .if dResult != FALSE
    invoke MoveFileEx, addr cTmpName, addr cFileName, MOVEFILE_REPLACE_EXISTING or MOVEFILE_WRITE_THROUGH
    mov dResult, eax
  .endif
  .if dResult == FALSE
    invoke DeleteFile, addr cTmpName
  .endif
  ret
UdoSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UdoLoad
; Purpose:    Read the Undo/Redo history file of a workspace and apply it to the open Editors.
;             Called after the workspace was loaded.
; Arguments:  Arg1: -> Application.
;             Arg2: -> Workspace file name.
; Return:     Nothing.

UdoLoad proc uses xsi pApp:POINTER, pWspFile:PSTRING
  local DskStream:$Obj(DiskStream), cFileName[ADE_PATH_CHARS]:CHR

  mov xsi, pApp
  invoke UdoFileName, pWspFile, addr cFileName
  invoke FileExist, addr cFileName
  .if eax == FALSE
    ret
  .endif
  New DskStream::DiskStream
  OCall DskStream::DiskStream.Init, xsi, addr cFileName, GENERIC_READ, \
                                    -1, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
  .if DskStream.dErrorCode == OBJ_OK
    OCall DskStream::DiskStream.BinRead32
    .if eax == UDO_MAGIC
      OCall DskStream::DiskStream.BinRead32
      .if eax == UDO_VERSION
        invoke AdeSetRelBase, pWspFile                  ;.\... is relative to its folder
        .while TRUE
          OCall DskStream::DiskStream.BinRead32
          .break .if eax != 1 || DskStream.dErrorCode != OBJ_OK
          invoke UdoLoadEditor, addr DskStream, xsi
          .break .if eax == FALSE
        .endw
        invoke AdeSetRelBase, NULL
      .endif
    .endif
  .endif
  OCall DskStream::DiskStream.Done
  ret
UdoLoad endp
