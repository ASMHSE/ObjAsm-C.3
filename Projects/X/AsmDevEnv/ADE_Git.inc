; ==================================================================================================
; Title:      ADE_Git.inc
; Author:     G. Friedrich
; Version:    0.1.0
; Purpose:    ObjAsm Assembler Development Environment: run git.exe in the background.
; Notes:      Version 0.1.0, December 2026
;               - First prototype.
;             - A GITJOB is a list of git commands that belong together. They run one after the other in a
;               thread, without a window. The jobs wait in a queue: only one runs at a time.
;             - The finished job is posted to the main window (WM_ADE_GIT, lParam -> GITJOB). All other
;               procedures belong to the GUI thread.
;             - Output and error text of each command are kept apart, both are bytes (UTF-8).
;             - git never asks in a console and never starts an editor. A sign-in is done by the
;               credential manager of Git in its own window. ADE never sees a password.
; ==================================================================================================


GIT_CMDS            equ   8                             ;Commands of a job
GIT_LINE            equ   6000                          ;Characters of a command line
GIT_PIPE            equ   256*1024                      ;Bytes
GIT_OUT_MAX         equ   64*1024*1024                  ;More output is not kept

;Flags of a command
GCF_GOON            equ   BIT00                         ;Its failure does not matter
GCF_UNDO            equ   BIT01                         ;Runs only if a command before has failed
GCF_INDEX           equ   BIT02                         ;Works with the copy of the index (GITJOB.pEnv)
GCF_STDIN           equ   BIT03                         ;GITJOB.cFile2 is the standard input
GCF_COUNT           equ   BIT04                         ;Fails if the output has not GITJOB.dParam entries (-z)
GCF_TEXT            equ   BIT05                         ;Runs only in the last step (GitTextStep, ADE_GitText.inc)

GITCMD struct
  pLine             PSTRING   ?                         ;Command line without git.exe
  dFlags            DWORD     ?                         ;GCF_xxx
  dExit             DWORD     ?                         ;Exit code, -1 = not started
  pOut              POINTER   ?                         ;Output, zero terminated, or NULL
  dOut              DWORD     ?                         ;Bytes
  dOutCap           DWORD     ?
  pErr              POINTER   ?                         ;Error text, zero terminated, or NULL
  dErr              DWORD     ?
  dErrCap           DWORD     ?
GITCMD ends
PGITCMD typedef ptr GITCMD

GITJOB struct
  pNext             POINTER   ?                         ;Queue
  dKind             DWORD     ?                         ;GJ_xxx (ADE_GitHub.inc)
  dCount            DWORD     ?                         ;Commands
  dFailed           DWORD     ?                         ;Index of the command that failed or -1
  dParam            DWORD     ?                         ;For the creator
  dNumber           DWORD     ?                         ;GJ_DIFF: see dGitDiffNumber
  hJobObj           HANDLE    ?                         ;All processes of this job
  cRoot             CHR       ADE_PATH_CHARS dup(?)     ;Folder of the repository
  cPath             CHR       ADE_PATH_CHARS dup(?)     ;For the creator
  cHash             CHR       72 dup(?)                 ;For the creator
  cFile1            CHR       MAX_PATH dup(?)           ;Temporary files, deleted at the end
  cFile2            CHR       MAX_PATH dup(?)
  cFile3            CHR       MAX_PATH dup(?)
  cFile4            CHR       ADE_PATH_CHARS dup(?)     ;Copy of the index
  pEnv              POINTER   ?                         ;Environment for the copy of the index or NULL
  dOldSize          DWORD     ?                         ;.gitignore before the change, -1 = no file
  dNewSize          DWORD     ?                         ;.gitignore after the change, 0 = not changed
  pList             POINTER   ?                         ;Paths (UTF-8, a zero behind each) for GitTextStep or NULL
  dList             DWORD     ?                         ;Bytes of the list
  dFiles            DWORD     ?                         ;Files in the list
  pFlags            POINTER   ?                         ;A byte for each file: TRUE = it is text
  cConfig           CHR       1000 dup(?)               ;Git settings for it: the diff drivers of the files are text
  Cmd               GITCMD    GIT_CMDS dup({})
GITJOB ends
PGITJOB typedef ptr GITJOB

GitTextStep         proto :PGITJOB                      ;ADE_GitText.inc

.data
align ALIGN_DATA
pGitQueue           POINTER   NULL                      ;-> GITJOB, waiting
pGitJob             POINTER   NULL                      ;-> GITJOB, running
hGitThread          HANDLE    0
hGitTarget          HWND      0                         ;Receives WM_ADE_GIT
pGitEnv             POINTER   NULL                      ;Environment of git.exe
dGitFound           DWORD     0                         ;0 = not searched, 1 = found, 2 = missing
dGitTemp            DWORD     0                         ;Counter for temporary files
dGitQuit            DWORD     FALSE                     ;ADE closes, a long GitTextStep ends

.data?
cGitExe             CHR       ADE_PATH_CHARS dup(?)

.const
CStr szGitEnvNew,   "GIT_TERMINAL_PROMPT=0|GIT_OPTIONAL_LOCKS=0|GIT_EDITOR=:|GIT_MERGE_AUTOEDIT=no|"

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFind
; Purpose:    Find git.exe.
; Arguments:  None.
; Return:     eax = TRUE if found.

GitFind proc
  local pName:POINTER

  .if dGitFound == 0
    mov dGitFound, 1
    invoke SearchPath, NULL, $OfsCStr("git.exe"), NULL, lengthof cGitExe, addr cGitExe, addr pName
    .if eax == 0 || eax >= lengthof cGitExe
      invoke ExpandEnvironmentStrings, $OfsCStr("%ProgramW6432%\Git\cmd\git.exe"), addr cGitExe, lengthof cGitExe
      invoke PathFileExists, addr cGitExe
      .if eax == FALSE
        invoke ExpandEnvironmentStrings, $OfsCStr("%LOCALAPPDATA%\Programs\Git\cmd\git.exe"), addr cGitExe, lengthof cGitExe
        invoke PathFileExists, addr cGitExe
        .if eax == FALSE
          mov dGitFound, 2
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  .if dGitFound == 1
    inc eax
  .endif
  ret
GitFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitEnvBuild
; Purpose:    Copy the environment of ADE and add the variables for git.exe.
; Arguments:  None.
; Return:     Nothing.

GitEnvBuild proc uses xbx xdi xsi
  local pBlock:POINTER, dLen:DWORD, dCopy:DWORD

  .if pGitEnv == NULL
    invoke GetEnvironmentStringsW
    mov pBlock, xax
    ;Length with both zeros
    mov xcx, xax
    xor edx, edx
    .while CHRW ptr [xcx] != 0 || CHRW ptr [xcx + sizeof(CHRW)] != 0
      add xcx, sizeof(CHRW)
      inc edx
    .endw
    lea eax, [2*edx + 1024]
    MemAlloc eax, MEM_INIT_ZERO
    mov pGitEnv, xax
    .if xax != NULL
      mov xdi, xax
      ;Own variables first
      lea xsi, szGitEnvNew
      .while CHR ptr [xsi] != 0
        mov ax, CHR ptr [xsi]
        .if ax == "|"
          xor eax, eax
        .endif
        mov CHRW ptr [xdi], ax
        add xsi, sizeof(CHR)
        add xdi, sizeof(CHRW)
      .endw
      ;The others, without those that would redirect git
      mov xsi, pBlock
      .while CHRW ptr [xsi] != 0
        mov dLen, $32($invoke(StrLengthW, xsi))
        invoke StrCComp, xsi, $OfsCStr("GIT_"), 4
        .if eax != 0
          mov ebx, dLen
          inc ebx
          lea eax, [2*ebx]
          mov dCopy, eax
          invoke MemClone, xdi, xsi, dCopy
          lea xdi, [xdi + sizeof(CHRW)*xbx]
        .endif
        mov ebx, dLen
        lea xsi, [xsi + sizeof(CHRW)*xbx + sizeof(CHRW)]
      .endw
      mov CHRW ptr [xdi], 0
    .endif
    invoke FreeEnvironmentStringsW, pBlock
  .endif
  ret
GitEnvBuild endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitJobNew
; Purpose:    Create a job.
; Arguments:  Arg1: GJ_xxx.
;             Arg2: -> Folder of the repository.
; Return:     xax -> GITJOB.

GitJobNew proc uses xbx dKind:DWORD, pRoot:PSTRING
  MemAlloc sizeof(GITJOB), MEM_INIT_ZERO
  mov xbx, xax
  m2m [xbx].GITJOB.dKind, dKind, eax
  mov [xbx].GITJOB.dFailed, -1
  invoke StrCCopy, addr [xbx].GITJOB.cRoot, pRoot, ADE_PATH_CHARS - 1
  mov xax, xbx
  ret
GitJobNew endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCmdPtr
; Purpose:    Get a command of a job.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: Index.
; Return:     xax -> GITCMD.

GitCmdPtr proc pJob:PGITJOB, dIndex:DWORD
  mov eax, dIndex
  mov ecx, sizeof(GITCMD)
  mul ecx
  mov xcx, pJob
  lea xcx, [xcx].GITJOB.Cmd
  add xax, xcx
  ret
GitCmdPtr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCmdNew
; Purpose:    Append a command to a job.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: GCF_xxx.
;             Arg3: -> Start of the command line.
; Return:     Nothing.

GitCmdNew proc uses xbx xdi pJob:PGITJOB, dFlags:DWORD, pText:PSTRING
  mov xbx, pJob
  .if [xbx].GITJOB.dCount < GIT_CMDS
    invoke GitCmdPtr, xbx, [xbx].GITJOB.dCount
    mov xdi, xax
    inc [xbx].GITJOB.dCount
    m2m [xdi].GITCMD.dFlags, dFlags, eax
    mov [xdi].GITCMD.dExit, -1
    MemAlloc GIT_LINE*sizeof(CHR), MEM_INIT_ZERO
    mov [xdi].GITCMD.pLine, xax
    invoke StrCCopy, xax, pText, GIT_LINE - 1
  .endif
  ret
GitCmdNew endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCmdAdd
; Purpose:    Append a text to the last command line of a job.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> Text.
; Return:     Nothing.

GitCmdAdd proc uses xbx pJob:PGITJOB, pText:PSTRING
  mov xbx, pJob
  mov eax, [xbx].GITJOB.dCount
  .if eax != 0
    dec eax
    invoke GitCmdPtr, xbx, eax
    mov xcx, [xax].GITCMD.pLine
    invoke StrCCat, xcx, pText, GIT_LINE - 1
  .endif
  ret
GitCmdAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCmdArg
; Purpose:    Append a space and a quoted argument to the last command line of a job. The names of files
;             and branches can't contain quotation marks, they are left out.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> Argument.
; Return:     Nothing.

GitCmdArg proc uses xbx xdi pJob:PGITJOB, pText:PSTRING
  local cArg[2*ADE_PATH_CHARS]:CHR

  lea xdi, cArg
  mov CHR ptr [xdi], " "
  mov CHR ptr [xdi + sizeof(CHR)], 22h
  add xdi, 2*sizeof(CHR)
  mov xbx, pText
  xor ecx, ecx
  .while CHR ptr [xbx] != 0 && ecx < 2*ADE_PATH_CHARS - 8
    mov ax, CHR ptr [xbx]
    .if ax != 22h
      mov CHR ptr [xdi], ax
      add xdi, sizeof(CHR)
      inc ecx
    .endif
    add xbx, sizeof(CHR)
  .endw
  .if CHR ptr [xdi - sizeof(CHR)] == "\"                ;It would hide the quotation mark
    mov CHR ptr [xdi], "\"
    add xdi, sizeof(CHR)
  .endif
  mov CHR ptr [xdi], 22h
  mov CHR ptr [xdi + sizeof(CHR)], 0
  invoke GitCmdAdd, pJob, addr cArg
  ret
GitCmdArg endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTempFile
; Purpose:    Write bytes into a new temporary file.
; Arguments:  Arg1: -> Buffer for the file name, MAX_PATH characters.
;             Arg2: -> Bytes.
;             Arg3: Number of bytes.
; Return:     eax = TRUE if succeeded.

GitTempFile proc uses xbx xdi pName:PSTRING, pBytes:POINTER, dBytes:DWORD
  local cDir[MAX_PATH]:CHR, cName[64]:CHR, dDone:DWORD, dTick:DWORD, dProc:DWORD, dNumber:DWORD

  mov cDir[0], 0
  invoke GetTempPath, MAX_PATH - 48, addr cDir
  mov eax, 1                                            ;Used by the GUI and by the thread
  lock xadd dGitTemp, eax
  mov dNumber, eax
  mov dTick, $32($invoke(GetTickCount))
  mov dProc, $32($invoke(GetCurrentProcessId))
  invoke wsprintf, addr cName, $OfsCStr("ADE_Git_%u_%u_%u.txt"), dProc, dTick, dNumber
  invoke StrCopy, pName, addr cDir
  invoke StrCat, pName, addr cName
  xor edi, edi
  invoke CreateFile, pName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, 0
  .if xax != INVALID_HANDLE_VALUE
    mov xbx, xax
    mov dDone, 0
    invoke WriteFile, xbx, pBytes, dBytes, addr dDone, NULL
    mov ecx, dDone
    .if eax != FALSE && ecx == dBytes
      inc edi
    .endif
    invoke CloseHandle, xbx
  .endif
  mov eax, edi
  ret
GitTempFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitJobFree
; Purpose:    Release a job and delete its temporary files.
; Arguments:  Arg1: -> GITJOB.
; Return:     Nothing.

GitJobFree proc uses xbx xdi xsi pJob:PGITJOB
  mov xbx, pJob
  xor esi, esi
  .while esi < [xbx].GITJOB.dCount
    invoke GitCmdPtr, xbx, esi
    mov xdi, xax
    .if [xdi].GITCMD.pLine != NULL
      MemFree [xdi].GITCMD.pLine
    .endif
    .if [xdi].GITCMD.pOut != NULL
      MemFree [xdi].GITCMD.pOut
    .endif
    .if [xdi].GITCMD.pErr != NULL
      MemFree [xdi].GITCMD.pErr
    .endif
    inc esi
  .endw
  .if [xbx].GITJOB.cFile1[0] != 0
    invoke DeleteFile, addr [xbx].GITJOB.cFile1
  .endif
  .if [xbx].GITJOB.cFile2[0] != 0
    invoke DeleteFile, addr [xbx].GITJOB.cFile2
  .endif
  .if [xbx].GITJOB.cFile3[0] != 0
    invoke DeleteFile, addr [xbx].GITJOB.cFile3
  .endif
  .if [xbx].GITJOB.cFile4[0] != 0
    invoke DeleteFile, addr [xbx].GITJOB.cFile4
  .endif
  .if [xbx].GITJOB.pEnv != NULL
    MemFree [xbx].GITJOB.pEnv
  .endif
  .if [xbx].GITJOB.pList != NULL
    MemFree [xbx].GITJOB.pList
  .endif
  .if [xbx].GITJOB.pFlags != NULL
    MemFree [xbx].GITJOB.pFlags
  .endif
  .if [xbx].GITJOB.hJobObj != 0
    invoke CloseHandle, [xbx].GITJOB.hJobObj
  .endif
  MemFree xbx
  ret
GitJobFree endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPipeRead
; Purpose:    Append what waits in a pipe to a buffer. Used by the thread.
; Arguments:  Arg1: Pipe HANDLE.
;             Arg2: -> POINTER to the buffer.
;             Arg3: -> DWORD: used bytes, followed by a DWORD: size of the buffer.
; Return:     eax = Number of bytes.

GitPipeRead proc uses xbx xdi xsi hPipe:HANDLE, ppBuffer:POINTER, pUsed:POINTER
  local dWait:DWORD, dDone:DWORD, pNew:POINTER, dNewCap:DWORD, cDrop[4096]:BYTE

  mov dWait, 0
  invoke PeekNamedPipe, hPipe, NULL, 0, NULL, addr dWait, NULL
  .if eax == FALSE || dWait == 0
    xor eax, eax
    ret
  .endif
  mov xdi, ppBuffer
  mov xsi, pUsed
  mov ebx, [xsi]                                        ;Used
  .if ebx >= GIT_OUT_MAX
    .if dWait > sizeof(cDrop)
      mov dWait, sizeof(cDrop)
    .endif
    mov dDone, 0
    invoke ReadFile, hPipe, addr cDrop, dWait, addr dDone, NULL
    mov eax, dDone
    ret
  .endif
  mov eax, ebx
  add eax, dWait
  add eax, 4                                            ;Zeros at the end
  .if eax > DWORD ptr [xsi + 4]
    shl eax, 1
    add eax, 4096
    mov dNewCap, eax
    MemAlloc dNewCap
    .if xax == NULL
      ret
    .endif
    mov pNew, xax
    .if POINTER ptr [xdi] != NULL
      invoke MemClone, pNew, POINTER ptr [xdi], ebx
      MemFree POINTER ptr [xdi]
    .endif
    m2m POINTER ptr [xdi], pNew, xax
    m2m DWORD ptr [xsi + 4], dNewCap, eax
  .endif
  mov dDone, 0
  mov xax, POINTER ptr [xdi]
  add xax, xbx
  mov pNew, xax
  invoke ReadFile, hPipe, pNew, dWait, addr dDone, NULL
  add ebx, dDone
  mov DWORD ptr [xsi], ebx
  mov xcx, POINTER ptr [xdi]
  mov DWORD ptr [xcx + xbx], 0
  mov eax, dDone
  ret
GitPipeRead endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitExec
; Purpose:    Run one command and wait for its end. Used by the thread.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> GITCMD.
; Return:     Nothing.

GitExec proc uses xbx xdi xsi pJob:PGITJOB, pCmd:PGITCMD
  local SecAttr:SECURITY_ATTRIBUTES, StartInfo:STARTUPINFO, ProcInfo:PROCESS_INFORMATION
  local hOutRead:HANDLE, hOutWrite:HANDLE, hErrRead:HANDLE, hErrWrite:HANDLE, hNul:HANDLE
  local pLine:PSTRING, dGot:DWORD, dEnded:DWORD, dCode:DWORD, pEnv:POINTER

  mov xbx, pJob
  mov xdi, pCmd
  mov [xdi].GITCMD.dExit, -1

  mov SecAttr.nLength, sizeof(SECURITY_ATTRIBUTES)
  m2z SecAttr.lpSecurityDescriptor
  mov SecAttr.bInheritHandle, TRUE
  m2z hOutRead
  m2z hOutWrite
  m2z hErrRead
  m2z hErrWrite
  invoke CreatePipe, addr hOutRead, addr hOutWrite, addr SecAttr, GIT_PIPE
  invoke CreatePipe, addr hErrRead, addr hErrWrite, addr SecAttr, GIT_PIPE
  invoke SetHandleInformation, hOutRead, HANDLE_FLAG_INHERIT, 0
  invoke SetHandleInformation, hErrRead, HANDLE_FLAG_INHERIT, 0
  mov xcx, $OfsCStr("NUL")
  .if [xdi].GITCMD.dFlags & GCF_STDIN
    lea xcx, [xbx].GITJOB.cFile2
  .endif
  mov pLine, xcx
  invoke CreateFile, pLine, GENERIC_READ, FILE_SHARE_READ or FILE_SHARE_WRITE, addr SecAttr, \
                     OPEN_EXISTING, 0, 0
  mov hNul, xax

  invoke StrLength, [xdi].GITCMD.pLine
  lea eax, [sizeof(CHR)*eax + (ADE_PATH_CHARS + 8)*sizeof(CHR)]
  MemAlloc eax, MEM_INIT_ZERO
  mov pLine, xax
  invoke StrCopy, pLine, $OfsCStr(22h)
  invoke StrCat, pLine, addr cGitExe
  invoke StrCat, pLine, $OfsCStr(22h, " ")
  invoke StrCat, pLine, [xdi].GITCMD.pLine

  invoke MemZero, addr StartInfo, sizeof(STARTUPINFO)
  invoke MemZero, addr ProcInfo, sizeof(PROCESS_INFORMATION)
  mov StartInfo.cb, sizeof(STARTUPINFO)
  mov StartInfo.dwFlags, STARTF_USESTDHANDLES or STARTF_USESHOWWINDOW
  mov StartInfo.wShowWindow, SW_HIDE
  m2m StartInfo.hStdInput, hNul, xax
  m2m StartInfo.hStdOutput, hOutWrite, xax
  m2m StartInfo.hStdError, hErrWrite, xax
  m2m pEnv, pGitEnv, xax
  .if [xdi].GITCMD.dFlags & GCF_INDEX
    m2m pEnv, [xbx].GITJOB.pEnv, xax
  .endif
  invoke CreateProcess, addr cGitExe, pLine, NULL, NULL, TRUE, \
                        CREATE_NO_WINDOW or CREATE_UNICODE_ENVIRONMENT or CREATE_SUSPENDED, \
                        pEnv, addr [xbx].GITJOB.cRoot, addr StartInfo, addr ProcInfo
  mov esi, eax
  invoke CloseHandle, hOutWrite
  invoke CloseHandle, hErrWrite
  invoke CloseHandle, hNul
  .if esi != FALSE
    .if [xbx].GITJOB.hJobObj != 0
      invoke AssignProcessToJobObject, [xbx].GITJOB.hJobObj, ProcInfo.hProcess
    .endif
    invoke ResumeThread, ProcInfo.hThread
    ;Other programs that ADE starts at the same time can inherit the pipe too: its end is not a sign,
    ;  only the end of git.exe is
    mov dEnded, FALSE
    .while TRUE
      mov dGot, $32($invoke(GitPipeRead, hOutRead, addr [xdi].GITCMD.pOut, addr [xdi].GITCMD.dOut))
      invoke GitPipeRead, hErrRead, addr [xdi].GITCMD.pErr, addr [xdi].GITCMD.dErr
      add eax, dGot
      .if eax == 0
        .break .if dEnded != FALSE
        invoke WaitForSingleObject, ProcInfo.hProcess, 5
        .if eax == WAIT_OBJECT_0 || eax == WAIT_FAILED
          mov dEnded, TRUE                              ;Read the rest
        .endif
      .endif
    .endw
    mov dCode, -1
    invoke GetExitCodeProcess, ProcInfo.hProcess, addr dCode
    m2m [xdi].GITCMD.dExit, dCode, eax
    invoke CloseHandle, ProcInfo.hThread
    invoke CloseHandle, ProcInfo.hProcess
  .endif
  invoke CloseHandle, hOutRead
  invoke CloseHandle, hErrRead
  MemFree pLine
  ret
GitExec endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitThread
; Purpose:    Thread: run the commands of a job.
; Arguments:  Arg1: -> GITJOB.
; Return:     eax = Zero.

GitThread proc uses xbx xdi xsi pJob:PGITJOB
  mov xbx, pJob
  xor esi, esi
  .while esi < [xbx].GITJOB.dCount
    invoke GitCmdPtr, xbx, esi
    mov xdi, xax
    mov eax, [xdi].GITCMD.dFlags
    and eax, GCF_UNDO
    mov ecx, [xbx].GITJOB.dFailed
    .if [xdi].GITCMD.dFlags & GCF_TEXT
    .elseif (eax == 0 && ecx == -1) || (eax != 0 && ecx != -1)
      invoke GitExec, xbx, xdi
      .if ([xdi].GITCMD.dFlags & GCF_COUNT) && [xdi].GITCMD.dExit == 0
        xor ecx, ecx
        xor edx, edx
        mov xax, [xdi].GITCMD.pOut
        .while edx < [xdi].GITCMD.dOut
          .if BYTE ptr [xax + xdx] == 0
            inc ecx
          .endif
          inc edx
        .endw
        .if ecx != [xbx].GITJOB.dParam
          mov [xdi].GITCMD.dExit, 1
        .endif
      .endif
      .if [xdi].GITCMD.dExit != 0 && !([xdi].GITCMD.dFlags & (GCF_GOON or GCF_UNDO))
        mov [xbx].GITJOB.dFailed, esi
      .endif
    .endif
    inc esi
  .endw
  .if [xbx].GITJOB.pList != NULL && [xbx].GITJOB.dFailed == -1
    invoke GitTextStep, xbx
  .endif
  invoke PostMessage, hGitTarget, WM_ADE_GIT, 0, xbx
  xor eax, eax
  ret
GitThread endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitNext
; Purpose:    Start the next job of the queue if none is running.
; Arguments:  None.
; Return:     Nothing.

GitNext proc uses xbx
  local dThreadID:DWORD

  .if pGitJob == NULL && pGitQueue != NULL
    mov xbx, pGitQueue
    m2m pGitQueue, [xbx].GITJOB.pNext, xax
    m2z [xbx].GITJOB.pNext
    mov pGitJob, xbx
    invoke CreateJobObjectW, NULL, NULL
    mov [xbx].GITJOB.hJobObj, xax
    invoke CreateThread, NULL, 0, offset GitThread, xbx, 0, addr dThreadID
    mov hGitThread, xax
    .if xax == 0
      mov [xbx].GITJOB.dFailed, 0
      invoke PostMessage, hGitTarget, WM_ADE_GIT, 0, xbx
    .endif
  .endif
  ret
GitNext endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitJobStart
; Purpose:    Put a job into the queue. It belongs to the queue afterwards.
; Arguments:  Arg1: -> GITJOB.
; Return:     Nothing.

GitJobStart proc pJob:PGITJOB
  invoke GitFind
  .if eax == FALSE
    invoke GitJobFree, pJob
    ret
  .endif
  invoke GitEnvBuild
  .if pGitQueue == NULL
    m2m pGitQueue, pJob, xax
  .else
    mov xcx, pGitQueue
    .while [xcx].GITJOB.pNext != NULL
      mov xcx, [xcx].GITJOB.pNext
    .endw
    m2m [xcx].GITJOB.pNext, pJob, xax
  .endif
  invoke GitNext
  ret
GitJobStart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitJobPending
; Purpose:    Find out if a job of a kind waits or runs.
; Arguments:  Arg1: GJ_xxx.
;             Arg2: TRUE = also the running one.
; Return:     eax = TRUE or FALSE.

GitJobPending proc dKind:DWORD, dRunning:DWORD
  mov xcx, pGitQueue
  .while xcx != NULL
    mov eax, [xcx].GITJOB.dKind
    .if eax == dKind
      mov eax, TRUE
      ret
    .endif
    mov xcx, [xcx].GITJOB.pNext
  .endw
  mov xcx, pGitJob
  .if dRunning != FALSE && xcx != NULL
    mov eax, [xcx].GITJOB.dKind
    .if eax == dKind
      mov eax, TRUE
      ret
    .endif
  .endif
  xor eax, eax
  ret
GitJobPending endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitJobDrop
; Purpose:    Remove the waiting jobs of a kind. The running one goes on.
; Arguments:  Arg1: GJ_xxx.
; Return:     Nothing.

GitJobDrop proc uses xbx xdi dKind:DWORD
  lea xdi, pGitQueue                                    ;-> POINTER to the job
  .while POINTER ptr [xdi] != NULL
    mov xbx, POINTER ptr [xdi]
    mov eax, [xbx].GITJOB.dKind
    .if eax == dKind
      m2m POINTER ptr [xdi], [xbx].GITJOB.pNext, xax
      invoke GitJobFree, xbx
    .else
      lea xdi, [xbx].GITJOB.pNext
    .endif
  .endw
  ret
GitJobDrop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitJobEnded
; Purpose:    Take a finished job out of the engine (WM_ADE_GIT). The caller releases it with GitJobFree
;             and calls GitNext.
; Arguments:  Arg1: -> GITJOB.
; Return:     Nothing.

GitJobEnded proc pJob:PGITJOB
  .if hGitThread != 0
    invoke WaitForSingleObject, hGitThread, 1000        ;Its last step was the message
    invoke CloseHandle, hGitThread
    mov hGitThread, 0
  .endif
  m2z pGitJob
  ret
GitJobEnded endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCancel
; Purpose:    End the processes of the running job. Only for jobs that use the network and read the
;             repository: fetch and push.
; Arguments:  None.
; Return:     Nothing.

GitCancel proc
  mov xcx, pGitJob
  .if xcx != NULL && [xcx].GITJOB.hJobObj != 0
    invoke TerminateJobObject, [xcx].GITJOB.hJobObj, 1
  .endif
  ret
GitCancel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitStop
; Purpose:    ADE closes: forget the waiting jobs and give the running one time to end.
; Arguments:  None.
; Return:     Nothing.

GitStop proc uses xbx
  mov xbx, pGitQueue
  .while xbx != NULL
    mov xcx, xbx
    mov xbx, [xbx].GITJOB.pNext
    invoke GitJobFree, xcx
  .endw
  m2z pGitQueue
  mov dGitQuit, TRUE
  .if hGitThread != 0
    invoke WaitForSingleObject, hGitThread, 5000        ;A commit is never cut off
    .if eax == WAIT_OBJECT_0
      .if pGitJob != NULL
        invoke GitJobFree, pGitJob
      .endif
    .endif
    invoke CloseHandle, hGitThread
    mov hGitThread, 0
    m2z pGitJob
  .endif
  ;pGitEnv stays: a thread that needs more time still uses it
  ret
GitStop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitText
; Purpose:    Convert bytes to a new string. Bytes that are not UTF-8 are read as ANSI.
; Arguments:  Arg1: -> Bytes.
;             Arg2: Number of bytes.
; Return:     xax -> String (MemAlloc).

GitText proc uses xbx xdi pBytes:POINTER, dBytes:DWORD
  local dPage:DWORD, dChars:DWORD

  mov eax, dBytes
  lea eax, [2*eax + 8]
  MemAlloc eax
  mov xdi, xax
  .if xax != NULL
    mov dPage, CP_UTF8
    mov dChars, 0
    .if dBytes != 0
      invoke MultiByteToWideChar, CP_UTF8, MB_ERR_INVALID_CHARS, pBytes, dBytes, xdi, dBytes
      .if eax == 0
        invoke MultiByteToWideChar, CP_ACP, 0, pBytes, dBytes, xdi, dBytes
      .endif
      mov dChars, eax
    .endif
    mov ebx, dChars
    mov CHRW ptr [xdi + sizeof(CHRW)*xbx], 0
  .endif
  mov xax, xdi
  ret
GitText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitUtf8
; Purpose:    Convert a string to UTF-8.
; Arguments:  Arg1: -> String.
;             Arg2: -> DWORD that receives the number of bytes without the zero.
; Return:     xax -> Bytes (MemAlloc), zero terminated.

GitUtf8 proc uses xbx xdi pText:PSTRING, pBytes:POINTER
  local dSize:DWORD

  mov ebx, $32($invoke(StrLength, pText))
  lea eax, [ebx + 2*ebx + 4]
  mov dSize, eax
  MemAlloc dSize, MEM_INIT_ZERO
  mov xdi, xax
  xor eax, eax
  .if ebx != 0
    invoke WideCharToMultiByte, CP_UTF8, 0, pText, ebx, xdi, dSize, NULL, NULL
  .endif
  mov xcx, pBytes
  mov DWORD ptr [xcx], eax
  mov xax, xdi
  ret
GitUtf8 endp
