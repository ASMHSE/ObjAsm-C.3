; ==================================================================================================
; Title:      ADE_GitTicked.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - commands for all ticked files of the GitHub tab.
; Notes:      - They work with the ticked files that the list shows. Files that are hidden by the filter
;               are left out, the question tells how many.
;             - The list can change while a question is open, so the paths are copied first (GitTickedGet).
; ==================================================================================================


GT_NAMES            equ   12                            ;Shown names
GT_NAME_CHARS       equ   90

GTITEM struct
  pPath             PSTRING   ?                         ;Path in the repository
  dMark             DWORD     ?                         ;M, A, D, T or ?
  dState            DWORD     ?                         ;GVS_xxx
GTITEM ends
PGTITEM typedef ptr GTITEM

;Kinds of lists for GitTickedFile
GTF_ALL             equ   0
GTF_TRACKED         equ   1                             ;Only files in the index
GTF_ADDED           equ   2                             ;Only files of "git add" that were never committed

.data
align ALIGN_DATA
dGtSkipped          DWORD     0                         ;GitTickedGet: ticked and shown, but not possible
dGtHidden           DWORD     0                         ;GitTickedGet: ticked and hidden by the filter

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTickedFits
; Purpose:    Find out if a command is possible for a file.
; Arguments:  Arg1: -> GVROW.
;             Arg2: TRUE = "Never commit", FALSE = "Delete".
; Return:     eax = TRUE or FALSE.

GitTickedFits proc uses xbx pRow:PGVROW, dNever:DWORD
  local cPath[ADE_PATH_CHARS]:CHR

  mov xbx, pRow
  xor eax, eax
  .if [xbx].GVROW.dGroup != GVG_CONFLICT
    invoke GitFullPath, addr cPath, [xbx].GVROW.pText
    invoke GetFileAttributes, addr cPath
    .if eax == INVALID_FILE_ATTRIBUTES
      xor eax, eax
    .elseif dNever == FALSE
      and eax, FILE_ATTRIBUTE_DIRECTORY                 ;Another repository
      xor eax, FILE_ATTRIBUTE_DIRECTORY
    .else
      invoke StrICompW, [xbx].GVROW.pText, $OfsCStr(".gitignore")
    .endif
    .if eax != 0
      mov eax, TRUE
    .endif
  .endif
  ret
GitTickedFits endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTickedGet
; Purpose:    Copy the ticked files that are shown and possible. Sets dGtSkipped and dGtHidden.
; Arguments:  Arg1: TRUE = "Never commit", FALSE = "Delete".
;             Arg2: TRUE = only count them.
; Return:     xax -> Array of GTITEMs (MemAlloc) or NULL, ecx = number.

GitTickedGet proc uses xbx xdi xsi dNever:DWORD, dOnlyCount:DWORD
  local dRow:DWORD, dCount:DWORD, dChars:DWORD, pItems:POINTER, pText:POINTER, dFirst:DWORD

  mov dFirst, TRUE
  m2z pItems
  .while TRUE
    mov dGtSkipped, 0
    mov dGtHidden, 0
    mov dCount, 0
    mov dChars, 0
    mov dRow, 0
    .while TRUE
      invoke GvRowAll, pGitList, dRow
      .break .if xax == NULL
      mov xbx, xax
      .if [xbx].GVROW.dType == GVR_FILE && ([xbx].GVROW.dState & GVS_CHECKED)
        .if [xbx].GVROW.dState & GVS_HIDDEN
          inc dGtHidden
        .else
          invoke GitTickedFits, xbx, dNever
          .if eax == FALSE
            inc dGtSkipped
          .else
            invoke StrLengthW, [xbx].GVROW.pText
            inc eax
            mov esi, eax
            .if pItems != NULL
              mov xdi, pText
              invoke StrCopyW, xdi, [xbx].GVROW.pText
              mov eax, dCount
              mov ecx, sizeof(GTITEM)
              mul ecx
              add xax, pItems
              mov [xax].GTITEM.pPath, xdi
              m2m [xax].GTITEM.dMark, [xbx].GVROW.dMark, ecx
              m2m [xax].GTITEM.dState, [xbx].GVROW.dState, ecx
              lea xdi, [xdi + sizeof(CHR)*xsi]
              mov pText, xdi
            .endif
            add dChars, esi
            inc dCount
          .endif
        .endif
      .endif
      inc dRow
    .endw
    .break .if dOnlyCount != FALSE || dFirst == FALSE || dCount == 0
    ;A file could appear or disappear between the two rounds: room for all ticked files
    mov dFirst, FALSE
    mov eax, dCount
    add eax, dGtSkipped
    mov ecx, sizeof(GTITEM) + 2*ADE_PATH_CHARS
    .if dGtSkipped == 0
      mov ecx, sizeof(GTITEM)
    .endif
    mul ecx
    mov ebx, eax
    mov eax, dChars
    lea eax, [2*eax + ebx + 16]
    MemAlloc eax
    .break .if xax == NULL
    mov pItems, xax
    mov eax, dCount
    add eax, dGtSkipped
    mov ecx, sizeof(GTITEM)
    mul ecx
    add xax, pItems
    mov pText, xax
  .endw
  mov xax, pItems
  mov ecx, dCount
  ret
GitTickedGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTickedName
; Purpose:    Append a name and a line end to cGitText. A long path is shortened in the middle.
; Arguments:  Arg1: -> Path.
; Return:     Nothing.

GitTickedName proc pPath:PSTRING
  local cName[GT_NAME_CHARS + 2]:CHR

  invoke PathCompactPathExW, addr cName, pPath, GT_NAME_CHARS, 0
  .if eax == FALSE
    invoke StrCCopy, addr cName, pPath, GT_NAME_CHARS
  .endif
  invoke StrCat, offset cGitText, addr cName
  invoke StrCat, offset cGitText, $OfsCStr(13, 10)
  ret
GitTickedName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTickedNames
; Purpose:    Write the names of the first files and the number of the others into cGitText, then an
;             empty line.
; Arguments:  Arg1: -> GTITEMs.
;             Arg2: Number.
; Return:     Nothing.

GitTickedNames proc uses xbx xdi pItems:PGTITEM, dCount:DWORD
  local cLine[64]:CHR

  mov cGitText[0], 0
  mov xdi, pItems
  xor ebx, ebx
  .while ebx < dCount && ebx < GT_NAMES
    invoke GitTickedName, [xdi].GTITEM.pPath
    add xdi, sizeof(GTITEM)
    inc ebx
  .endw
  mov eax, dCount
  sub eax, ebx
  .if eax != 0
    mov ebx, eax
    invoke wsprintf, addr cLine, $OfsCStr("and %u more", 13, 10), ebx
    invoke StrCat, offset cGitText, addr cLine
  .endif
  invoke StrCat, offset cGitText, $OfsCStr(13, 10)
  ret
GitTickedNames endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTickedLeft
; Purpose:    Append to cGitText which ticked files are left out.
; Arguments:  Arg1: -> Reason for the files that are not possible.
; Return:     Nothing.

GitTickedLeft proc pReason:PSTRING
  local cLine[256]:CHR

  .if dGtHidden != 0
    invoke wsprintf, addr cLine, $OfsCStr(13, 10, "Ticked, but hidden by the filter: %u. Hidden files stay as they are.", 13, 10), dGtHidden
    invoke StrCat, offset cGitText, addr cLine
  .endif
  .if dGtSkipped != 0
    invoke wsprintf, addr cLine, $OfsCStr(13, 10, "Left out: %u. %s", 13, 10), dGtSkipped, pReason
    invoke StrCat, offset cGitText, addr cLine
  .endif
  ret
GitTickedLeft endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTickedFile
; Purpose:    Write the paths of the files into a temporary file for Git (--pathspec-from-file, --stdin).
; Arguments:  Arg1: -> Buffer for the name of the temporary file.
;             Arg2: -> GTITEMs.
;             Arg3: Number.
;             Arg4: GTF_xxx.
; Return:     eax = Number of paths, zero = no file was written, -1 = error.

GitTickedFile proc uses xbx xdi xsi pName:PSTRING, pItems:PGTITEM, dCount:DWORD, dWhich:DWORD
  local pBuffer:POINTER, dSize:DWORD, dUsed:DWORD, dDone:DWORD, pBytes:POINTER, dBytes:DWORD, dItem:DWORD

  mov pBuffer, NULL
  mov dSize, 16
  mov dDone, 0
  mov dUsed, 0
  .while TRUE
    mov xbx, pItems
    mov dItem, 0
    .while TRUE
      mov eax, dItem
      .break .if eax >= dCount
      mov ecx, [xbx].GTITEM.dMark
      mov eax, TRUE
      .if dWhich == GTF_TRACKED
        .if ecx == "?" || ([xbx].GTITEM.dState & GVS_UNTRACKED)
          xor eax, eax
        .endif
      .elseif dWhich == GTF_ADDED && ecx != "A"
        xor eax, eax
      .endif
      .if eax != FALSE
        .if pBuffer == NULL
          invoke StrLengthW, [xbx].GTITEM.pPath
          lea eax, [eax + 2*eax + 1]
          add dSize, eax
        .else
          mov pBytes, $invoke(GitUtf8, [xbx].GTITEM.pPath, addr dBytes)
          mov xcx, xax
          .while BYTE ptr [xcx] != 0
            .if BYTE ptr [xcx] == "\"
              mov BYTE ptr [xcx], "/"
            .endif
            inc xcx
          .endw
          inc dBytes                                    ;With the zero
          mov eax, dUsed
          mov xsi, pBuffer
          add xsi, xax
          invoke MemClone, xsi, pBytes, dBytes
          mov eax, dBytes
          add dUsed, eax
          MemFree pBytes
          inc dDone
        .endif
      .endif
      add xbx, sizeof(GTITEM)
      inc dItem
    .endw
    .break .if pBuffer != NULL
    MemAlloc dSize
    .if xax == NULL
      dec eax
      ret
    .endif
    mov pBuffer, xax
  .endw
  .if dDone != 0
    invoke GitTempFile, pName, pBuffer, dUsed
    .if eax == FALSE
      mov dDone, -1
    .endif
  .endif
  MemFree pBuffer
  mov eax, dDone
  ret
GitTickedFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitUnsaved
; Purpose:    Count or save the files that are open and have unsaved text.
; Arguments:  Arg1: -> GTITEMs.
;             Arg2: Number.
;             Arg3: TRUE = save them.
; Return:     eax = Number of files with unsaved text (after saving: the ones that were not saved).

GitUnsaved proc uses xbx xdi pItems:PGTITEM, dCount:DWORD, dSave:DWORD
  local cPath[ADE_PATH_CHARS]:CHR, dItem:DWORD, dUnsaved:DWORD

  mov xbx, pItems
  mov dUnsaved, 0
  m2m dItem, dCount, eax
  .while dItem != 0
    invoke GitFullPath, addr cPath, [xbx].GTITEM.pPath
    OCall $ObjTmpl(Application)::Application.FindEditorByFileName, addr cPath
    .if xcx != 0
      mov xdi, xax
      .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_DIRTY
        .if dSave != FALSE
          OCall xdi::Editor.SaveTo, [xdi].$Obj(Editor).pFullFileName
        .endif
        .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_DIRTY
          inc dUnsaved
          .break .if dSave != FALSE                     ;It has shown its own message
        .endif
      .endif
    .endif
    add xbx, sizeof(GTITEM)
    dec dItem
  .endw
  mov eax, dUnsaved
  ret
GitUnsaved endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitRecycleAll
; Purpose:    Move files to the recycle bin in one step, so that Windows can undo it in one step too.
; Arguments:  Arg1: -> GTITEMs.
;             Arg2: Number.
; Return:     Nothing. The caller looks which files are still there.

GitRecycleAll proc uses xbx xdi xsi pItems:PGTITEM, dCount:DWORD
  local pList:POINTER, FileOp:SHFILEOPSTRUCTW, dItem:DWORD, dRoot:DWORD

  ;Size: full paths with a zero each, one more zero at the end
  mov dRoot, $32($invoke(StrLengthW, offset cGitRoot))
  xor edi, edi
  mov xbx, pItems
  m2m dItem, dCount, eax
  .while dItem != 0
    invoke StrLengthW, [xbx].GTITEM.pPath
    add edi, eax
    add edi, dRoot
    add edi, 2
    add xbx, sizeof(GTITEM)
    dec dItem
  .endw
  lea eax, [2*edi + 16]
  MemAlloc eax, MEM_INIT_ZERO
  .if xax != NULL
    mov pList, xax
    mov xdi, xax
    mov xbx, pItems
    m2m dItem, dCount, eax
    .while dItem != 0
      invoke StrCopyW, xdi, offset cGitRoot
      invoke StrCatW, xdi, $OfsCStr("\")
      invoke StrCatW, xdi, [xbx].GTITEM.pPath
      invoke GitSlashes, xdi, "/", "\"
      invoke StrLengthW, xdi
      lea xdi, [xdi + sizeof(CHRW)*xax + sizeof(CHRW)]
      add xbx, sizeof(GTITEM)
      dec dItem
    .endw
    invoke MemZero, addr FileOp, sizeof(SHFILEOPSTRUCTW)
    m2m FileOp.hwnd, $ObjTmpl(Application).hWnd, xax
    mov FileOp.wFunc, FO_DELETE
    m2m FileOp.pFrom, pList, xax
    mov FileOp.fFlags, FOF_ALLOWUNDO or FOF_NOCONFIRMATION or FOF_WANTNUKEWARNING
    invoke SHFileOperationW, addr FileOp
    MemFree pList
  .endif
  ret
GitRecycleAll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDeleteTicked
; Purpose:    Ask, then move all ticked files that are shown to the recycle bin.
; Arguments:  None.
; Return:     Nothing.

GitDeleteTicked proc uses xbx xdi xsi
  local pItems:POINTER, dCount:DWORD, dNew:DWORD, dUnsaved:DWORD, cLine[256]:CHR, cHead[96]:CHR
  local dItem:DWORD, dLeft:DWORD, dGone:DWORD, cPath[ADE_PATH_CHARS]:CHR, dCursor:DWORD

  invoke GitReady
  .if eax == FALSE
    ret
  .endif
  invoke GitTickedGet, FALSE, FALSE
  .if xax == NULL
    ret
  .endif
  mov pItems, xax
  mov dCount, ecx

  mov dNew, 0
  mov xbx, pItems
  m2m dItem, dCount, eax
  .while dItem != 0
    .if [xbx].GTITEM.dMark == "?" || [xbx].GTITEM.dMark == "A"
      inc dNew
    .endif
    add xbx, sizeof(GTITEM)
    dec dItem
  .endw
  mov dUnsaved, $32($invoke(GitUnsaved, pItems, dCount, FALSE))

  invoke GitTickedNames, pItems, dCount
  .if dNew != 0
    invoke wsprintf, addr cLine, $OfsCStr("%u new: never committed. The recycle bin has the only copy then.", 13, 10), dNew
    invoke StrCat, offset cGitText, addr cLine
  .endif
  mov eax, dCount
  sub eax, dNew
  .if eax != 0
    mov ebx, eax
    invoke wsprintf, addr cLine, $OfsCStr("%u already in Git: they disappear from the files on GitHub when you commit and push that. Older versions stay in the history.", 13, 10), ebx
    invoke StrCat, offset cGitText, addr cLine
  .endif
  .if dUnsaved != 0
    invoke wsprintf, addr cLine, $OfsCStr(13, 10, "Open files with unsaved text: %u. ADE saves them first, so that the recycle bin gets the newest text.", 13, 10), dUnsaved
    invoke StrCat, offset cGitText, addr cLine
  .endif
  invoke GitTickedLeft, $OfsCStr("Already deleted, in conflict or not a simple file.")
  .if dCount == 1
    invoke StrCopy, addr cHead, $OfsCStr("Move the ticked file to the recycle bin?")
  .else
    invoke wsprintf, addr cHead, $OfsCStr("Move %u ticked files to the recycle bin?"), dCount
  .endif
  invoke GitBox, addr cHead, offset cGitText, $OfsCStr("Delete|Cancel"), MB_OKCANCEL or MB_ICONWARNING or MB_DEFBUTTON2
  .if eax == IDOK
    invoke GitUnsaved, pItems, dCount, TRUE
    .if eax == 0
      invoke GitRecycleAll, pItems, dCount

      ;Which files are still there? The others lose their tick: it was for the file, not for its removal.
      ;  The ones that are gone move to the begin of the array
      mov cGitText[0], 0
      mov dLeft, 0
      mov dGone, 0
      mov dCursor, 0
      mov xbx, pItems
      mov xdi, pItems
      m2m dItem, dCount, eax
      .while dItem != 0
        invoke GitFullPath, addr cPath, [xbx].GTITEM.pPath
        invoke GetFileAttributes, addr cPath
        .if eax != INVALID_FILE_ATTRIBUTES
          inc dLeft
          .if dLeft <= GT_NAMES
            invoke GitTickedName, [xbx].GTITEM.pPath
          .endif
        .else
          invoke GitFindTicked, [xbx].GTITEM.pPath, [xbx].GTITEM.dState, dCursor
          .if xax != NULL
            mov dCursor, ecx
            and [xax].GVROW.dState, not GVS_CHECKED
          .endif
          .if xdi != xbx
            invoke MemClone, xdi, xbx, sizeof(GTITEM)
          .endif
          add xdi, sizeof(GTITEM)
          inc dGone
        .endif
        add xbx, sizeof(GTITEM)
        dec dItem
      .endw
      invoke GitCountChecked
      .if dGone != 0
        invoke GitDiffClose
        ;Files of "git add": also out of the index
        mov xbx, $invoke(GitJobNew, GJ_ACTION, addr cGitRoot)
        invoke GitTickedFile, addr [xbx].GITJOB.cFile2, pItems, dGone, GTF_ADDED
        .if SDWORD ptr eax > 0
          invoke StrCopy, addr [xbx].GITJOB.cPath, $OfsCStr("The new files are still marked for the next commit")
          invoke GitCmdNew, xbx, 0, $OfsCStr("--literal-pathspecs reset -q --pathspec-file-nul --pathspec-from-file")
          invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile2
          invoke GitJobStart, xbx
          invoke GitButtons
        .else
          invoke GitJobFree, xbx
        .endif
      .endif
      .if dLeft != 0
        .if dLeft > GT_NAMES
          mov eax, dLeft
          sub eax, GT_NAMES
          mov ebx, eax
          invoke wsprintf, addr cLine, $OfsCStr("and %u more"), ebx
          invoke StrCat, offset cGitText, addr cLine
        .endif
        .if dLeft == 1
          invoke StrCopy, addr cHead, $OfsCStr("1 file was not deleted")
        .else
          invoke wsprintf, addr cHead, $OfsCStr("%u files were not deleted"), dLeft
        .endif
        invoke GitBox, addr cHead, offset cGitText, NULL, MB_OK or MB_ICONWARNING
      .endif
    .endif
    invoke GitRefresh
  .endif
  MemFree pItems
  ret
GitDeleteTicked endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitNeverTicked
; Purpose:    Ask, then write all ticked files that are shown into .gitignore and take them out of the index.
;             The files stay on the disk.
; Arguments:  None.
; Return:     Nothing.

GitNeverTicked proc uses xbx xdi xsi
  local pItems:POINTER, dCount:DWORD, dTracked:DWORD, cLine[256]:CHR, cHead[96]:CHR
  local dItem:DWORD, pLines:POINTER, dOk:DWORD

  invoke GitReady
  .if eax != FALSE
    invoke GitIgnoreOpen
    xor eax, TRUE
  .endif
  .if eax == FALSE
    ret
  .endif
  invoke GitTickedGet, TRUE, FALSE
  .if xax == NULL
    ret
  .endif
  mov pItems, xax
  mov dCount, ecx

  mov dTracked, 0
  mov xbx, pItems
  m2m dItem, dCount, eax
  .while dItem != 0
    .if [xbx].GTITEM.dMark != "?" && [xbx].GTITEM.dMark != "A"
      inc dTracked
    .endif
    add xbx, sizeof(GTITEM)
    dec dItem
  .endw

  invoke GitTickedNames, pItems, dCount
  invoke StrCat, offset cGitText, $OfsCStr("The files stay on this PC. ADE adds one line for each file to .gitignore.", 13, 10, 13, 10)
  mov eax, dCount
  sub eax, dTracked
  .if eax != 0
    mov ebx, eax
    invoke wsprintf, addr cLine, $OfsCStr("%u new: Git does not list them any more then. Commit .gitignore too, so that the lines also count on other PCs.", 13, 10), ebx
    invoke StrCat, offset cGitText, addr cLine
  .endif
  .if dTracked != 0
    invoke wsprintf, addr cLine, $OfsCStr("%u already in Git: ADE lists them as deleted until you commit. Tick them and .gitignore, then commit and push.", 13, 10), dTracked
    invoke StrCat, offset cGitText, addr cLine
    invoke StrCat, offset cGitText, $OfsCStr("Older versions stay in the history, on GitHub too. Other copies of the repository lose the files when they pull this commit.", 13, 10)
  .endif
  invoke GitTickedLeft, $OfsCStr("Not on the disk, in conflict or .gitignore itself.")
  .if dCount == 1
    invoke StrCopy, addr cHead, $OfsCStr("Never commit the ticked file?")
  .else
    invoke wsprintf, addr cHead, $OfsCStr("Never commit %u ticked files?"), dCount
  .endif
  invoke GitBox, addr cHead, offset cGitText, $OfsCStr("Never commit|Cancel"), MB_OKCANCEL or MB_ICONWARNING or MB_DEFBUTTON2
  .if eax == IDOK
    ;All lines, separated by LF
    xor esi, esi
    mov xbx, pItems
    m2m dItem, dCount, eax
    .while dItem != 0
      invoke StrLengthW, [xbx].GTITEM.pPath
      lea esi, [esi + 2*eax + 4]                        ;[ and ] get a backslash
      add xbx, sizeof(GTITEM)
      dec dItem
    .endw
    lea eax, [2*esi + 16]
    MemAlloc eax, MEM_INIT_ZERO
    mov pLines, xax
    mov xdi, xax
    mov xbx, pItems
    m2m dItem, dCount, eax
    .while dItem != 0
      .if xdi != pLines
        mov CHR ptr [xdi], 10
        add xdi, sizeof(CHR)
      .endif
      invoke GitIgnoreLine, xdi, [xbx].GTITEM.pPath
      invoke StrLengthW, xdi
      lea xdi, [xdi + sizeof(CHR)*xax]
      add xbx, sizeof(GTITEM)
      dec dItem
    .endw

    mov xbx, $invoke(GitJobNew, GJ_IGNORE, addr cGitRoot)
    invoke StrCopy, addr [xbx].GITJOB.cPath, $OfsCStr("Nothing was changed")
    mov dOk, FALSE
    invoke GitTickedFile, addr [xbx].GITJOB.cFile2, pItems, dCount, GTF_ALL
    .if SDWORD ptr eax > 0
      mov [xbx].GITJOB.dParam, eax
      mov dTracked, $32($invoke(GitTickedFile, addr [xbx].GITJOB.cFile3, pItems, dCount, GTF_TRACKED))
      .if SDWORD ptr eax >= 0
        mov dOk, TRUE
      .endif
    .endif
    .if dOk == FALSE
      invoke GitJobFree, xbx
      invoke GitBox, $OfsCStr("Nothing was changed"), $OfsCStr("The temporary files for Git can't be written."), \
                     NULL, MB_OK or MB_ICONERROR
    .else
      invoke GitIgnoreAdd, xbx, pLines
      .if eax == FALSE
        invoke GitJobFree, xbx
        invoke GitIgnoreFailed
      .else
        ;Another line can take files back in: git must list all of them
        invoke GitCmdNew, xbx, GCF_STDIN or GCF_COUNT, $OfsCStr("check-ignore --no-index -z --stdin")
        .if dTracked != 0
          invoke GitCmdNew, xbx, 0, $OfsCStr("--literal-pathspecs rm --cached -q --pathspec-file-nul --pathspec-from-file")
          invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile3
        .endif
        invoke GitJobStart, xbx
        invoke GitButtons
      .endif
    .endif
    MemFree pLines
  .endif
  MemFree pItems
  ret
GitNeverTicked endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitIgnoreMissing
; Purpose:    Write the names of the files that are not ignored into cGitText: the ones of cFile2 that are
;             not in the output of check-ignore. Both have the same order.
; Arguments:  Arg1: -> GITJOB (GJ_IGNORE).
; Return:     Nothing.

GitIgnoreMissing proc uses xbx xdi xsi pJob:PGITJOB
  local hFile:HANDLE, dSize:DWORD, pList:POINTER, dDone:DWORD, pEnd:POINTER, pName:POINTER, dBytes:DWORD

  invoke StrCopy, offset cGitText, $OfsCStr("Another line in a .gitignore file takes these files back in:", 13, 10)
  mov xbx, pJob
  invoke CreateFile, addr [xbx].GITJOB.cFile2, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    mov dSize, $32($invoke(GetFileSize, hFile, NULL))
    add eax, 16
    MemAlloc eax, MEM_INIT_ZERO
    mov pList, xax
    mov dDone, 0
    invoke ReadFile, hFile, pList, dSize, addr dDone, NULL
    invoke CloseHandle, hFile
    mov xsi, pList
    mov eax, dDone
    add xax, xsi
    mov pEnd, xax
    invoke GitCmdPtr, xbx, 0
    mov xdi, [xax].GITCMD.pOut                          ;Ends with zeros
    xor ebx, ebx                                        ;Missing files
    .while xsi < pEnd
      mov dBytes, $32($invoke(StrLengthA, xsi))
      xor eax, eax
      .if xdi != NULL
        invoke StrCompA, xdi, xsi
        .if eax == 0
          mov eax, dBytes
          lea xdi, [xdi + xax + 1]
          mov eax, TRUE
        .else
          xor eax, eax
        .endif
      .endif
      .if eax == FALSE
        inc ebx
        .if ebx <= GT_NAMES
          mov pName, $invoke(GitText, xsi, dBytes)
          invoke GitTickedName, pName
          MemFree pName
        .endif
      .endif
      mov eax, dBytes
      lea xsi, [xsi + xax + 1]
    .endw
    MemFree pList
    .if ebx > GT_NAMES
      invoke StrCat, offset cGitText, $OfsCStr("...")
    .endif
  .endif
  ret
GitIgnoreMissing endp
