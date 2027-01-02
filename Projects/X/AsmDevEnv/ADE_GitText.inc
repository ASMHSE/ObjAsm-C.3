; ==================================================================================================
; Title:      ADE_GitText.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - text files that git calls binary (GitHub tool).
; Notes:      - Git calls a file binary if one of its two versions has a zero in the first 8000 bytes. Some
;               text files have a zero only behind their last line. ADE looks at both versions of these
;               files itself and asks git again, only for them. --text works for the differences, but git
;               2.29 ignores it for --numstat: there the diff drivers of the files are set to text.
;             - Text is a version without a zero, or with zeros only at the end and no other control
;               characters. UTF-16 files stay binary: git can't compare their lines.
;             - A file that .gitattributes marks as binary (-diff) stays binary.
;             - The list does not wait: a job of its own (GJ_COUNTS) brings the numbers. They are kept and
;               read again only if one of these files, .gitattributes or the last commit has changed.
;             - The procedures GitTextXxx belong to the thread of the job, the GitCountXxx to the GUI.
; ==================================================================================================


GIT_TEXT_MAX        equ   8*1024*1024                   ;[bytes] Larger files stay binary
GIT_TEXT_SUM        equ   48*1024*1024                  ;[bytes] Old versions read by one job, see GIT_OUT_MAX
GIT_TEXT_LINE       equ   24000                         ;Characters of a command line, Windows allows 32767

;Ways to use numbers (GitParseCounts)
GCM_ROWS            equ   0                             ;The files are already in the list
GCM_APPEND          equ   1                             ;Append the files
GCM_OLD             equ   2                             ;Numbers of the last job, better ones follow
GCM_FINAL           equ   3                             ;Result of GJ_COUNTS

.data
align ALIGN_DATA
GitNumCmd           GITCMD    {}                        ;Kept result of GJ_COUNTS, only its output is used
dGitNumHave         DWORD     0                         ;Check sum that belongs to it
dGitNumWant         DWORD     0                         ;Check sum of the last started job

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextJudge
; Purpose:    Find out if the content of a file is text.
; Arguments:  Arg1: -> Bytes.
;             Arg2: Number of bytes.
; Return:     eax = TRUE or FALSE.

GitTextJudge proc uses xbx xdi pBytes:POINTER, dBytes:DWORD
  mov xcx, pBytes
  mov edx, dBytes
  add xdx, xcx
  xor edi, edi                                          ;Zeros at the end
  .while xdx > xcx
    .break .if BYTE ptr [xdx - 1] != 0
    dec xdx
    inc edi
  .endw
  .if xdx == xcx                                        ;Empty or only zeros
    xor eax, eax
    .if edi == 0
      inc eax
    .endif
    ret
  .endif
  xor ebx, ebx                                          ;Other control characters
  .while xcx < xdx
    movzx eax, BYTE ptr [xcx]
    .if eax < 32
      .if eax == 0
        ret
      .endif
      .if eax < 7 || (eax > 13 && eax != 26 && eax != 27)  ;Not bell...carriage return, Ctrl+Z, Escape
        inc ebx
      .endif
    .endif
    inc xcx
  .endw
  xor eax, eax
  .if edi == 0 || ebx == 0
    inc eax
  .endif
  ret
GitTextJudge endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextDisk
; Purpose:    Find out if a file on the disk is text.
; Arguments:  Arg1: -> Full name.
; Return:     eax = TRUE or FALSE. A missing file is TRUE: it was deleted, only the old version counts.

GitTextDisk proc uses xbx xdi pName:PSTRING
  local dSize:DWORD, dRead:DWORD, pBuffer:POINTER

  invoke PathFileExists, pName
  .if eax == FALSE
    inc eax
    ret
  .endif
  xor edi, edi
  mov dSize, $32($invoke(GitFileSize, pName))
  .if eax <= GIT_TEXT_MAX
    invoke CreateFile, pName, GENERIC_READ, FILE_SHARE_READ or FILE_SHARE_WRITE or FILE_SHARE_DELETE, NULL, \
                       OPEN_EXISTING, 0, 0
    .if xax != INVALID_HANDLE_VALUE
      mov xbx, xax
      mov eax, dSize
      add eax, 4
      MemAlloc eax
      mov pBuffer, xax
      .if xax != NULL
        mov dRead, 0
        invoke ReadFile, xbx, pBuffer, dSize, addr dRead, NULL
        .if eax != FALSE
          mov edi, $32($invoke(GitTextJudge, pBuffer, dRead))
        .endif
        MemFree pBuffer
      .endif
      invoke CloseHandle, xbx
    .endif
  .endif
  mov eax, edi
  ret
GitTextDisk endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextNext
; Purpose:    Get the next entry of a list of zero terminated bytes.
; Arguments:  Arg1: -> Entry.
; Return:     xax -> Next entry.

GitTextNext proc pItem:POINTER
  mov xax, pItem
  .while BYTE ptr [xax] != 0
    inc xax
  .endw
  inc xax
  ret
GitTextNext endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextRun
; Purpose:    Append a command with a standard input to the job and run it.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> Command line.
;             Arg3: -> Input.
;             Arg4: Bytes of the input.
; Return:     xax -> GITCMD or NULL = failed.

GitTextRun proc uses xbx xdi pJob:PGITJOB, pLine:PSTRING, pInput:POINTER, dInput:DWORD
  mov xbx, pJob
  .if [xbx].GITJOB.cFile2[0] != 0
    invoke DeleteFile, addr [xbx].GITJOB.cFile2
  .endif
  invoke GitTempFile, addr [xbx].GITJOB.cFile2, pInput, dInput
  .if eax != FALSE
    mov edi, [xbx].GITJOB.dCount
    invoke GitCmdNew, xbx, GCF_GOON or GCF_STDIN, pLine
    mov xdi, $invoke(GitCmdPtr, xbx, edi)
    invoke GitExec, xbx, xdi
    .if [xdi].GITCMD.dExit == 0 && [xdi].GITCMD.pOut != NULL
      mov xax, xdi
      ret
    .endif
  .endif
  xor eax, eax
  ret
GitTextRun endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextAsk
; Purpose:    Write the names of the old versions, one line each: HEAD:path, or hash:path and hash^1:path
;             for a commit of the history.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> Buffer.
; Return:     eax = Number of bytes.

GitTextAsk proc uses xbx xdi xsi pJob:PGITJOB, pBuffer:POINTER
  local dFile:DWORD, dSide:DWORD, dSides:DWORD

  mov xbx, pJob
  mov xdi, pBuffer
  mov xsi, [xbx].GITJOB.pList
  mov dSides, 1
  .if [xbx].GITJOB.cHash[0] != 0
    mov dSides, 2
  .endif
  mov dFile, 0
  .while TRUE
    mov eax, dFile
    .break .if eax >= [xbx].GITJOB.dFiles
    mov xcx, [xbx].GITJOB.pFlags
    .if BYTE ptr [xcx + xax] != FALSE
      mov dSide, 0
      .while TRUE
        mov eax, dSide
        .break .if eax >= dSides
        .if [xbx].GITJOB.cHash[0] == 0
          mov DWORD ptr [xdi], "DAEH"                   ;"HEAD"
          add xdi, 4
        .else
          lea xcx, [xbx].GITJOB.cHash
          .while CHR ptr [xcx] != 0
            mov ax, CHR ptr [xcx]
            mov BYTE ptr [xdi], al
            add xcx, sizeof(CHR)
            inc xdi
          .endw
          .if dSide != 0
            mov WORD ptr [xdi], "1^"                    ;"^1", the first parent
            add xdi, 2
          .endif
        .endif
        mov BYTE ptr [xdi], ":"
        inc xdi
        mov xcx, xsi
        .while BYTE ptr [xcx] != 0
          mov al, BYTE ptr [xcx]
          mov BYTE ptr [xdi], al
          inc xcx
          inc xdi
        .endw
        mov BYTE ptr [xdi], 10
        inc xdi
        inc dSide
      .endw
    .endif
    mov xsi, $invoke(GitTextNext, xsi)
    inc dFile
  .endw
  mov xax, xdi
  sub xax, pBuffer
  ret
GitTextAsk endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextOld
; Purpose:    Look at the old versions, for a commit at both versions. Files that are not text lose their
;             flag.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: FALSE = only the sizes, TRUE = the contents.
; Return:     Nothing.

GitTextOld proc uses xbx xdi xsi pJob:PGITJOB, dContent:DWORD
  local pBuffer:POINTER, dBytes:DWORD, pCmd:POINTER, pEnd:POINTER, dFile:DWORD, dSide:DWORD, dSides:DWORD
  local dSize:DWORD, dSum:DWORD, dGood:DWORD, dKnown:DWORD

  mov xbx, pJob
  mov eax, [xbx].GITJOB.dFiles
  imul eax, eax, 76                                     ;Hash, ^1, colon and line feed
  add eax, [xbx].GITJOB.dList
  lea eax, [2*eax + 16]
  MemAlloc eax
  .if xax == NULL
    ret
  .endif
  mov pBuffer, xax
  m2z pCmd
  mov dBytes, $32($invoke(GitTextAsk, xbx, pBuffer))
  .if eax != 0
    mov xcx, $OfsCStr("cat-file --batch-check=%(objectsize)")
    .if dContent != FALSE
      mov xcx, $OfsCStr("cat-file --batch")
    .endif
    mov xdi, xcx
    mov pCmd, $invoke(GitTextRun, xbx, xdi, pBuffer, dBytes)
  .endif
  MemFree pBuffer
  .if dBytes == 0
    ret
  .endif

  xor edi, edi                                          ;-> Answer
  m2z pEnd
  mov xcx, pCmd
  .if xcx != NULL
    mov xdi, [xcx].GITCMD.pOut
    mov eax, [xcx].GITCMD.dOut
    add xax, xdi
    mov pEnd, xax
  .endif
  mov dSides, 1
  .if [xbx].GITJOB.cHash[0] != 0
    mov dSides, 2
  .endif
  mov dSum, 0
  mov dFile, 0
  .while TRUE
    mov eax, dFile
    .break .if eax >= [xbx].GITJOB.dFiles
    mov xcx, [xbx].GITJOB.pFlags
    .if BYTE ptr [xcx + xax] != FALSE
      mov dGood, TRUE
      mov dSide, 0
      .while TRUE
        mov eax, dSide
        .break .if eax >= dSides
        .if xdi >= pEnd                                 ;No answer
          mov dGood, FALSE
          .break
        .endif
        ;The line ends with the size, or with another word if the version does not exist
        mov xsi, xdi
        .while xdi < pEnd && BYTE ptr [xdi] != 10
          .if BYTE ptr [xdi] == " "
            lea xsi, [xdi + 1]
          .endif
          inc xdi
        .endw
        mov dKnown, FALSE
        mov dSize, $32($invoke(GitNumber, xsi))
        .if xcx == xdi && xcx != xsi
          mov dKnown, TRUE
        .endif
        inc xdi
        .if dKnown != FALSE
          .if dContent == FALSE
            .if dSize > GIT_TEXT_MAX
              mov dGood, FALSE
            .else
              mov eax, dSum
              add eax, dSize
              .if eax > GIT_TEXT_SUM
                mov dGood, FALSE
              .else
                mov dSum, eax
              .endif
            .endif
          .else
            mov eax, dSize
            add xax, xdi
            .if xax > pEnd                              ;Cut off
              mov dGood, FALSE
              mov xdi, pEnd
            .else
              invoke GitTextJudge, xdi, dSize
              .if eax == FALSE
                mov dGood, FALSE
              .endif
              mov eax, dSize
              lea xdi, [xdi + xax + 1]                  ;And a line feed
            .endif
          .endif
        .endif
        inc dSide
      .endw
      .if dGood == FALSE
        mov eax, dFile
        mov xcx, [xbx].GITJOB.pFlags
        mov BYTE ptr [xcx + xax], FALSE
      .endif
    .endif
    inc dFile
  .endw
  ret
GitTextOld endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextDriver
; Purpose:    Add the setting that the diff driver of a file is for text, if the job does not have it yet.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> Value of the attribute "diff".
; Return:     Nothing.

GitTextDriver proc uses xbx xdi pJob:PGITJOB, pValue:POINTER
  local cItem[200]:CHR

  mov xbx, pJob
  mov xdi, pValue
  .if DWORD ptr [xdi] != "tes"                          ;"set" with its zero: it is text already
    invoke StrCopy, addr cItem, $OfsCStr("-c ", 22h, "diff.")
    .if DWORD ptr [xdi] == "psnu"  ;"unsp": "unspecified"
      invoke StrCat, addr cItem, $OfsCStr("default")
    .else
      invoke StrLengthA, xdi
      .if eax > 100                                     ;No real name, the file stays binary
        ret
      .endif
      mov xdi, $invoke(GitText, xdi, eax)
      invoke StrCat, addr cItem, xdi
      MemFree xdi
    .endif
    invoke StrCat, addr cItem, $OfsCStr(".binary=false", 22h, " ")
    invoke StrStrW, addr [xbx].GITJOB.cConfig, addr cItem
    .if xax == NULL
      invoke StrCCat, addr [xbx].GITJOB.cConfig, addr cItem, lengthof GITJOB.cConfig - 1
    .endif
  .endif
  ret
GitTextDriver endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextFlags
; Purpose:    Find out which files of the list are text (GITJOB.pFlags).
; Arguments:  Arg1: -> GITJOB.
; Return:     Nothing.

GitTextFlags proc uses xbx xdi xsi pJob:PGITJOB
  local pEnd:POINTER, dFile:DWORD, cPath[2*ADE_PATH_CHARS]:CHR, pName:POINTER, dLength:DWORD

  mov xbx, pJob
  ;Files that are binary for .gitattributes: "path, diff, unset", a zero behind each
  invoke GitTextRun, xbx, $OfsCStr("check-attr --stdin -z diff"), [xbx].GITJOB.pList, [xbx].GITJOB.dList
  .if xax == NULL
    ret
  .endif
  mov xdi, [xax].GITCMD.pOut
  mov ecx, [xax].GITCMD.dOut
  add xcx, xdi
  mov pEnd, xcx
  mov dFile, 0
  .while TRUE
    mov eax, dFile
    .break .if eax >= [xbx].GITJOB.dFiles || xdi >= pEnd
    invoke GitTextNext, xdi
    invoke GitTextNext, xax
    mov xdi, xax
    .break .if xdi >= pEnd
    .if DWORD ptr [xdi] != "esnu"                       ;"unse", not "unspecified"
      mov eax, dFile
      mov xcx, [xbx].GITJOB.pFlags
      mov BYTE ptr [xcx + xax], TRUE
      invoke GitTextDriver, xbx, xdi
    .endif
    mov xdi, $invoke(GitTextNext, xdi)
    inc dFile
  .endw

  ;Files on the disk
  .if [xbx].GITJOB.cHash[0] == 0
    mov xsi, [xbx].GITJOB.pList
    mov dFile, 0
    .while dGitQuit == FALSE
      mov eax, dFile
      .break .if eax >= [xbx].GITJOB.dFiles
      mov xdi, $invoke(GitTextNext, xsi)
      mov eax, dFile
      mov xcx, [xbx].GITJOB.pFlags
      .if BYTE ptr [xcx + xax] != FALSE
        mov xax, xdi
        sub xax, xsi
        dec eax
        mov dLength, eax
        mov pName, $invoke(GitText, xsi, dLength)
        invoke GitSlashes, pName, "/", "\"
        invoke StrCCopy, addr cPath, addr [xbx].GITJOB.cRoot, ADE_PATH_CHARS
        invoke StrCCat, addr cPath, $OfsCStr("\"), 2*ADE_PATH_CHARS - 1
        invoke StrCCat, addr cPath, pName, 2*ADE_PATH_CHARS - 1
        MemFree pName
        invoke GitTextDisk, addr cPath
        mov ecx, dFile
        mov xdx, [xbx].GITJOB.pFlags
        mov BYTE ptr [xdx + xcx], al
      .endif
      mov xsi, xdi
      inc dFile
    .endw
  .endif

  ;Versions in the repository, large ones are not read
  .if dGitQuit == FALSE
    invoke GitTextOld, xbx, FALSE
    .if dGitQuit == FALSE
      invoke GitTextOld, xbx, TRUE
    .endif
  .endif
  ret
GitTextFlags endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextCount
; Purpose:    Count the lines of the text files with command 0 of the job. The other files are appended to
;             its output as git does it for binary files: "-", "-", path.
; Arguments:  Arg1: -> GITJOB.
; Return:     Nothing.

GitTextCount proc uses xbx xdi xsi pJob:PGITJOB
  local pLine:POINTER, dStart:DWORD, dUsed:DWORD, dFile:DWORD, pName:POINTER, dLength:DWORD, pNew:POINTER

  mov xbx, pJob
  mov xdi, $invoke(GitCmdPtr, xbx, 0)
  ;Room for more names
  MemAlloc (GIT_TEXT_LINE + 2*ADE_PATH_CHARS)*sizeof(CHR), MEM_INIT_ZERO
  .if xax == NULL
    ret
  .endif
  mov pLine, xax
  invoke StrCopy, pLine, addr [xbx].GITJOB.cConfig
  invoke StrCat, pLine, [xdi].GITCMD.pLine
  MemFree [xdi].GITCMD.pLine
  m2m [xdi].GITCMD.pLine, pLine, xax
  mov dStart, $32($invoke(StrLength, pLine))
  mov dUsed, eax

  mov xsi, [xbx].GITJOB.pList
  mov dFile, 0
  .while dGitQuit == FALSE
    mov eax, dFile
    .break .if eax >= [xbx].GITJOB.dFiles
    mov xcx, [xbx].GITJOB.pFlags
    .if BYTE ptr [xcx + xax] != FALSE
      invoke GitTextNext, xsi
      sub xax, xsi
      dec eax
      mov dLength, eax
      mov pName, $invoke(GitText, xsi, dLength)
      mov dLength, $32($invoke(StrLength, pName))
      .if eax < ADE_PATH_CHARS
        ;  "name"
        mov xcx, pLine
        mov eax, dUsed
        lea xcx, [xcx + sizeof(CHR)*xax]
        mov CHR ptr [xcx], " "
        mov CHR ptr [xcx + sizeof(CHR)], 22h
        add xcx, 2*sizeof(CHR)
        invoke StrCopy, xcx, pName
        mov eax, dLength
        add eax, 2
        add dUsed, eax
        mov xcx, pLine
        mov eax, dUsed
        mov CHR ptr [xcx + sizeof(CHR)*xax], 22h
        mov CHR ptr [xcx + sizeof(CHR)*xax + sizeof(CHR)], 0
        inc dUsed
      .endif
      MemFree pName
      .if dUsed >= GIT_TEXT_LINE
        invoke GitExec, xbx, xdi                        ;Appends its output
        m2m dUsed, dStart, eax
      .endif
    .endif
    mov xsi, $invoke(GitTextNext, xsi)
    inc dFile
  .endw
  mov eax, dUsed
  .if eax != dStart && dGitQuit == FALSE
    invoke GitExec, xbx, xdi
  .endif

  ;The files that stay binary
  mov eax, [xbx].GITJOB.dFiles
  lea eax, [4*eax + 8]
  add eax, [xbx].GITJOB.dList
  add eax, [xdi].GITCMD.dOut
  mov dLength, eax
  MemAlloc dLength, MEM_INIT_ZERO
  mov pNew, xax
  .if xax != NULL
    .if [xdi].GITCMD.pOut != NULL
      invoke MemClone, pNew, [xdi].GITCMD.pOut, [xdi].GITCMD.dOut
      MemFree [xdi].GITCMD.pOut
    .endif
    m2m [xdi].GITCMD.pOut, pNew, xax
    m2m [xdi].GITCMD.dOutCap, dLength, eax
    mov ecx, [xdi].GITCMD.dOut
    mov xdx, pNew
    add xdx, xcx
    mov xsi, [xbx].GITJOB.pList
    xor ecx, ecx
    .while ecx < [xbx].GITJOB.dFiles
      mov xax, [xbx].GITJOB.pFlags
      .if BYTE ptr [xax + xcx] == FALSE
        mov DWORD ptr [xdx], 092D092Dh                  ;"-", tab, "-", tab
        add xdx, 4
        .repeat
          mov al, BYTE ptr [xsi]
          mov BYTE ptr [xdx], al
          inc xsi
          inc xdx
        .until al == 0
      .else
        .repeat
          mov al, BYTE ptr [xsi]
          inc xsi
        .until al == 0
      .endif
      inc ecx
    .endw
    sub xdx, pNew
    mov [xdi].GITCMD.dOut, edx
  .endif
  ret
GitTextCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextBinary
; Purpose:    Find out if a diff only tells that the files differ.
; Arguments:  Arg1: -> GITCMD.
; Return:     eax = TRUE or FALSE.

GitTextBinary proc uses xbx pCmd:PGITCMD
  mov xcx, pCmd
  mov xbx, [xcx].GITCMD.pOut
  .if xbx != NULL
    mov edx, [xcx].GITCMD.dOut
    add xdx, xbx
    .while xbx < xdx
      .break .if WORD ptr [xbx] == "@@"                 ;The lines begin
      .if DWORD ptr [xbx] == "aniB"                     ;"Binary files ... differ"
        mov eax, TRUE
        ret
      .endif
      .while xbx < xdx && BYTE ptr [xbx] != 10
        inc xbx
      .endw
      inc xbx
    .endw
  .endif
  xor eax, eax
  ret
GitTextBinary endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTextStep
; Purpose:    Last step of a job with a list of files: treat text files as text.
; Arguments:  Arg1: -> GITJOB: GJ_COUNTS or GJ_DIFF with one file. Its command 1 is command 0 with --text.
; Return:     Nothing.

GitTextStep proc uses xbx pJob:PGITJOB
  mov xbx, pJob
  mov eax, [xbx].GITJOB.dFiles
  add eax, 4
  MemAlloc eax, MEM_INIT_ZERO
  mov [xbx].GITJOB.pFlags, xax
  .if xax != NULL
    .if [xbx].GITJOB.dKind == GJ_COUNTS
      invoke GitTextFlags, xbx
      invoke GitTextCount, xbx
    .else
      invoke GitCmdPtr, xbx, 0
      invoke GitTextBinary, xax
      mov ecx, dGitDiffNumber                           ;Another file was chosen meanwhile?
      .if eax != FALSE && ecx == [xbx].GITJOB.dNumber
        invoke GitTextFlags, xbx
        mov xcx, [xbx].GITJOB.pFlags
        .if BYTE ptr [xcx] != FALSE
          invoke GitCmdPtr, xbx, 1
          invoke GitExec, xbx, xax
        .endif
      .endif
    .endif
  .endif
  ret
GitTextStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountPath
; Purpose:    Append a path to the list of a job. The list has room for it.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> Path in the repository.
; Return:     Nothing.

GitCountPath proc uses xbx xdi pJob:PGITJOB, pPath:PSTRING
  local dBytes:DWORD

  mov xbx, pJob
  mov xdi, $invoke(GitUtf8, pPath, addr dBytes)
  ;A slash between folders
  mov xcx, xdi
  .while BYTE ptr [xcx] != 0
    .if BYTE ptr [xcx] == "\"
      mov BYTE ptr [xcx], "/"
    .endif
    inc xcx
  .endw
  inc dBytes                                            ;With the zero
  mov xax, [xbx].GITJOB.pList
  mov ecx, [xbx].GITJOB.dList
  add xax, xcx
  mov ecx, dBytes
  add [xbx].GITJOB.dList, ecx
  invoke MemClone, xax, xdi, dBytes
  MemFree xdi
  inc [xbx].GITJOB.dFiles
  ret
GitCountPath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountStart
; Purpose:    Count the lines of the files that git calls binary (GVS_UNSURE).
; Arguments:  Arg1: -> GitView.
;             Arg2: -> Hash of a commit or NULL = files on the disk.
;             Arg3: Check sum, see GitCountSum.
; Return:     Nothing.

GitCountStart proc uses xbx xdi xsi pView:POINTER, pHash:PSTRING, dSum:DWORD
  local dRow:DWORD, dChars:DWORD

  ;Size of the list
  mov dChars, 0
  mov dRow, 0
  .while TRUE
    invoke GvRowAll, pView, dRow
    .break .if xax == NULL
    .if [xax].GVROW.dType == GVR_FILE && ([xax].GVROW.dState & GVS_UNSURE)
      invoke StrLength, [xax].GVROW.pText
      inc eax
      add dChars, eax
    .endif
    inc dRow
  .endw
  .if dChars != 0
    mov xbx, $invoke(GitJobNew, GJ_COUNTS, addr cGitRoot)
    m2m [xbx].GITJOB.dParam, dSum, eax
    mov eax, dChars
    lea eax, [eax + 2*eax + 4]                          ;UTF-8: 3 bytes for a character
    MemAlloc eax
    mov [xbx].GITJOB.pList, xax
    .if pHash == NULL
      invoke GitCmdNew, xbx, GCF_TEXT, $OfsCStr("-c diff.autoRefreshIndex=false --literal-pathspecs diff --numstat -z --no-renames --no-ext-diff --no-textconv HEAD --")
    .else
      invoke StrCCopy, addr [xbx].GITJOB.cHash, pHash, 71
      invoke GitCmdNew, xbx, GCF_TEXT, $OfsCStr("--literal-pathspecs show --format= --numstat -z -m --first-parent --no-renames --no-ext-diff --no-textconv")
      invoke GitCmdArg, xbx, pHash
      invoke GitCmdAdd, xbx, $OfsCStr(" --")
    .endif
    mov dRow, 0
    .while TRUE
      invoke GvRowAll, pView, dRow
      .break .if xax == NULL
      .if [xax].GVROW.dType == GVR_FILE && ([xax].GVROW.dState & GVS_UNSURE)
        invoke GitCountPath, xbx, [xax].GVROW.pText
      .endif
      inc dRow
    .endw
    invoke GitJobStart, xbx
  .endif
  ret
GitCountStart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountHash
; Purpose:    Continue a check sum (FNV-1a).
; Arguments:  Arg1: Check sum.
;             Arg2: -> Bytes.
;             Arg3: Number of bytes.
; Return:     eax = New check sum.

GitCountHash proc dSum:DWORD, pBytes:POINTER, dBytes:DWORD
  mov eax, dSum
  mov xcx, pBytes
  mov edx, dBytes
  add xdx, xcx
  .while xcx < xdx
    xor al, BYTE ptr [xcx]
    imul eax, eax, 01000193h                            ;FNV prime
    inc xcx
  .endw
  ret
GitCountHash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountFile
; Purpose:    Continue a check sum with size and time of a file.
; Arguments:  Arg1: Check sum.
;             Arg2: -> Path in the repository.
; Return:     eax = New check sum.

GitCountFile proc dSum:DWORD, pPath:PSTRING
  local cPath[2*ADE_PATH_CHARS]:CHR, Data:WIN32_FILE_ATTRIBUTE_DATA

  invoke StrLength, pPath
  add eax, eax
  mov dSum, $32($invoke(GitCountHash, dSum, pPath, eax))
  invoke MemZero, addr Data, sizeof(Data)
  invoke GitFullPath, addr cPath, pPath
  invoke GetFileAttributesEx, addr cPath, GetFileExInfoStandard, addr Data
  invoke GitCountHash, dSum, addr Data.ftLastWriteTime, 2*sizeof(DWORD)
  mov dSum, eax
  invoke GitCountHash, dSum, addr Data.nFileSizeLow, sizeof(DWORD)
  ret
GitCountFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountSum
; Purpose:    Compute a check sum of all that changes the numbers of the files in question.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> GITCMD with the output of "status", its first line has the last commit.
; Return:     eax = Check sum, 0 = there are no such files.

GitCountSum proc uses xbx xdi pView:POINTER, pCmd:PGITCMD
  local dRow:DWORD, dSum:DWORD

  xor ebx, ebx
  mov dSum, 811C9DC5h                                   ;FNV offset
  mov dRow, 0
  .while TRUE
    invoke GvRowAll, pView, dRow
    .break .if xax == NULL
    .if [xax].GVROW.dType == GVR_FILE && ([xax].GVROW.dState & GVS_UNSURE)
      inc ebx
      mov dSum, $32($invoke(GitCountFile, dSum, [xax].GVROW.pText))
    .endif
    inc dRow
  .endw
  xor eax, eax
  .if ebx != 0
    mov dSum, $32($invoke(GitCountFile, dSum, $OfsCStr(".gitattributes")))
    mov xcx, pCmd
    mov xdi, [xcx].GITCMD.pOut
    .if xdi != NULL
      invoke GitTextNext, xdi
      sub xax, xdi
      mov ebx, eax
      mov dSum, $32($invoke(GitCountHash, dSum, xdi, ebx))
    .endif
    mov eax, dSum
    .if eax == 0
      inc eax
    .endif
  .endif
  ret
GitCountSum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountRest
; Purpose:    The files without an answer are binary.
; Arguments:  Arg1: -> GitView.
; Return:     Nothing.

GitCountRest proc uses xbx pView:POINTER
  xor ebx, ebx
  .while TRUE
    invoke GvRowAll, pView, ebx
    .break .if xax == NULL
    .if [xax].GVROW.dType == GVR_FILE && ([xax].GVROW.dState & GVS_UNSURE)
      and [xax].GVROW.dState, not (GVS_UNSURE or GVS_COUNTED)
      or [xax].GVROW.dState, GVS_BINARY
    .endif
    inc ebx
  .endw
  ret
GitCountRest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountFiles
; Purpose:    The changed files were read: show the kept numbers and start a job if they are too old.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> GITCMD with the output of "status".
; Return:     Nothing.

GitCountFiles proc uses xbx pView:POINTER, pCmd:PGITCMD
  mov ebx, $32($invoke(GitCountSum, pView, pCmd))
  .if ebx != 0
    .if ebx == dGitNumHave
      invoke GitParseCounts, pView, addr GitNumCmd, GCM_FINAL
      invoke GitCountRest, pView
    .else
      invoke GitParseCounts, pView, addr GitNumCmd, GCM_OLD
      invoke GitJobPending, GJ_COUNTS, TRUE
      .if eax == FALSE || ebx != dGitNumWant
        mov dGitNumWant, ebx
        invoke GitCountStart, pView, NULL, ebx
      .endif
    .endif
  .endif
  ret
GitCountFiles endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountForget
; Purpose:    Release the kept numbers.
; Arguments:  None.
; Return:     Nothing.

GitCountForget proc
  .if GitNumCmd.pOut != NULL
    MemFree GitNumCmd.pOut
    m2z GitNumCmd.pOut
  .endif
  mov GitNumCmd.dOut, 0
  mov dGitNumHave, 0
  mov dGitNumWant, 0
  ret
GitCountForget endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountDone
; Purpose:    Show the numbers of a finished job.
; Arguments:  Arg1: -> GITJOB (GJ_COUNTS).
; Return:     Nothing.

GitCountDone proc uses xbx xdi xsi pJob:PGITJOB
  mov xbx, pJob
  mov xdi, $invoke(GitCmdPtr, xbx, 0)
  .if [xbx].GITJOB.cHash[0] == 0
    mov esi, dGitNumWant
    invoke GitCountForget
    mov dGitNumWant, esi
    m2m GitNumCmd.pOut, [xdi].GITCMD.pOut, xax
    m2m GitNumCmd.dOut, [xdi].GITCMD.dOut, eax
    m2z [xdi].GITCMD.pOut                               ;It belongs to GitNumCmd now
    m2m dGitNumHave, [xbx].GITJOB.dParam, eax
    .if hGitPanel != 0 && esi == eax
      mov xsi, pGitList
      invoke GitParseCounts, xsi, addr GitNumCmd, GCM_FINAL
      invoke GitCountRest, xsi
      OCall xsi::GitView.Invalidate
    .endif
  .elseif pGitHistWnd != NULL
    mov xsi, pGitHistWnd
    invoke StrCompW, addr [xsi].$Obj(GitWnd).cHash, addr [xbx].GITJOB.cHash
    .if eax == 0
      mov xsi, [xsi].$Obj(GitWnd).pFiles
      invoke GitParseCounts, xsi, xdi, GCM_FINAL
      invoke GitCountRest, xsi
      OCall xsi::GitView.Invalidate
    .endif
  .endif
  ret
GitCountDone endp
