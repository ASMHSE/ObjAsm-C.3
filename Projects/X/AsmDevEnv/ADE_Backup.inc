; ==================================================================================================
; Title:      ADE_Backup.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - automatic backup files.
; Notes:      - [Application] BackupInterval = minutes (0 = off), BackupDir = backup directory. A relative
;               directory is relative to the folder of ADE.ini. It is created if missing.
;             - Every minute (IDT_BACKUP) each named Editor with unsaved changes is checked. The
;               first backup is written BackupInterval minutes after the Editor became dirty, then
;               every BackupInterval minutes while it stays dirty. A backup is only written if the
;               text changed since the last backup (EDF_BACKUP_PENDING, set by Editor.SetDirty on
;               each change and cleared by a successful backup).
;             - File name: <BackupDir>\<name.ext>.<YYYYMMDDHHMMSS>.bak (local date and time of the
;               backup, ObjMem DateToStr / TimeToStr). The content is written like a normal save
;               (same encoding and line termination), but the Editor stays dirty.
;             - Crash: AdeCrashBackup is called before the exception report (ADE.asm) and writes a
;               backup of all changed files, also of new files without a name (Unnamed 1...), always
;               and independent of BackupInterval. Without BackupDir the folder is "Backup".
; ==================================================================================================


AdeCrashNeeded      proto :POINTER

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeBackupDirGet
; Purpose:    Build the full backup directory path and create the directory if needed.
; Arguments:  Arg1: -> Application.
;             Arg2: -> Buffer (ADE_PATH_CHARS characters).
; Return:     eax = TRUE if the path is usable.

AdeBackupDirGet proc uses xbx xdi xsi pApp:POINTER, pBuffer:PSTRING
  local pLastSep:POINTER, dFree:DWORD

  mov xsi, pApp
  mov xbx, [xsi].$Obj(Application).pBackupDir
  .if xbx == NULL || CHR ptr [xbx] == 0
    xor eax, eax
    ret
  .endif
  mov xdi, pBuffer
  ;Absolute: "X:..." or "\..." (UNC included)
  movzx eax, CHR ptr [xbx]
  movzx ecx, CHR ptr [xbx + sizeof(CHR)]
  .if ecx == ":" || eax == "\" || eax == "/"
    invoke StrCCopy, xdi, xbx, ADE_PATH_CHARS - 1
  .else
    ;Relative to the folder of ADE.ini
    invoke StrCCopy, xdi, [xsi].$Obj(Application).pIniFile, ADE_PATH_CHARS - 1
    mov pLastSep, NULL
    mov xcx, xdi
    .while CHR ptr [xcx] != 0
      movzx eax, CHR ptr [xcx]
      .if eax == "\" || eax == "/"
        mov pLastSep, xcx
      .endif
      add xcx, sizeof(CHR)
    .endw
    mov xcx, pLastSep
    .if xcx != NULL
      mov CHR ptr [xcx + sizeof(CHR)], 0                ;Keep the "\"
    .else
      mov CHR ptr [xdi], 0                              ;No folder => current directory
    .endif
    invoke StrLength, xdi
    mov ecx, ADE_PATH_CHARS - 1
    sub ecx, eax
    mov dFree, ecx
    lea xax, [xdi + sizeof(CHR)*xax]
    mov pLastSep, xax                                   ;-> End of the folder
    invoke StrCCopy, pLastSep, xbx, dFree
  .endif
  ;Remove a trailing separator
  invoke StrLength, xdi
  .if eax > 3
    movzx ecx, CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)]
    .if ecx == "\" || ecx == "/"
      mov CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)], 0
    .endif
  .endif
  invoke CreateDirectory, xdi, NULL                     ;Fails harmlessly if it exists
  invoke GetFileAttributes, xdi
  .if eax == INVALID_FILE_ATTRIBUTES || !(eax & FILE_ATTRIBUTE_DIRECTORY)
    xor eax, eax
  .else
    mov eax, TRUE
  .endif
  ret
AdeBackupDirGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeBackupWrite
; Purpose:    Write a backup file of an Editor.
; Arguments:  Arg1: -> Application.
;             Arg2: -> Editor.
; Return:     eax = TRUE if succeeded.

AdeBackupWrite proc uses xbx xdi xsi pApp:POINTER, pEditor:POINTER
  local cFileName[ADE_PATH_CHARS + 64]:CHR, LocalTime:SYSTEMTIME, pName:PSTRING, dFree:DWORD

  mov xbx, pEditor
  ;No new backup if the text did not change since the last one
  .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_BACKUP_PENDING
    xor eax, eax
    ret
  .endif
  invoke AdeBackupDirGet, pApp, addr cFileName
  .if eax == FALSE
    ret
  .endif

  ;<dir>\<name.ext>.
  lea xdi, cFileName
  invoke StrLength, xdi
  mov ecx, lengthof cFileName - 24                      ;Room for "\", ".YYYYMMDDHHMMSS.bak", ZTC
  sub ecx, eax
  mov dFree, ecx                                        ;Chars left for the file name
  lea xdi, [xdi + sizeof(CHR)*xax]
  mov CHR ptr [xdi], "\"
  add xdi, sizeof(CHR)
  mov pName, $invoke(PathFindFileName, [xbx].$Obj(Editor).pFullFileName)
  invoke StrLength, pName
  .if eax > dFree
    xor eax, eax                                        ;Path too long
    ret
  .endif
  invoke StrCopy, xdi, pName
  invoke StrLength, xdi
  lea xdi, [xdi + sizeof(CHR)*xax]
  mov CHR ptr [xdi], "."
  add xdi, sizeof(CHR)

  ;YYYYMMDDHHMMSS (local time, ObjMem)
  invoke GetLocalTime, addr LocalTime
  SysTime2DateTime LocalTime                                   ;SYSTEMTIME => DTL_DATETIME (in place)
  invoke DateToStr, xdi, DF_YYYYMMDD or DF_DATESEP_NONE, addr LocalTime
  .if eax == 0
    xor eax, eax
    ret
  .endif
  lea xdi, [xdi + xax - sizeof(CHR)]                    ;eax = bytes including the ZTC
  invoke TimeToStr, xdi, TF_HHMMSS or TF_TIMESEP_NONE, addr LocalTime.wHour
  .if eax == 0
    xor eax, eax
    ret
  .endif
  lea xdi, [xdi + xax - sizeof(CHR)]
  invoke StrCopy, xdi, $OfsCStr(".bak")

  ;Write like a normal save, but keep the Editor state
  BitSet [xbx].$Obj(Editor).dFlags, EDF_BACKUP
  OCall xbx::Editor.SaveTo, addr cFileName
  BitClr [xbx].$Obj(Editor).dFlags, EDF_BACKUP
  .if eax != FALSE
    BitClr [xbx].$Obj(Editor).dFlags, EDF_BACKUP_PENDING   ;A failed backup is retried
  .endif
  ret
AdeBackupWrite endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeCrashThread
; Purpose:    Write the backup of one Editor (see AdeCrashBackup).
; Arguments:  Arg1: -> Editor or NULL = show the result.
; Return:     Nothing.

CRASH_TIMEOUT       equ   5000                          ;ms per file

.data
align ALIGN_DATA
dCrashBusy          DWORD     FALSE
dCrashThreadID      DWORD     0                         ;Thread that writes a file
dCrashSaved         DWORD     0                         ;Number of files
dCrashFailed        DWORD     0
dCrashDone          DWORD     0                         ;AdeCrashThread: result of the current file
CStr szCrashDir,    "Backup"

.code
AdeCrashThread proc uses xbx xdi pEditor:POINTER
  local cText[ADE_PATH_CHARS + 256]:CHR, cPath[ADE_PATH_CHARS]:CHR

  lea xdi, $ObjTmpl(Application)
  mov xbx, pEditor
  .if xbx != NULL
    BitSet [xbx].$Obj(Editor).dFlags, EDF_BACKUP_PENDING
    invoke AdeBackupWrite, xdi, xbx
    mov dCrashDone, eax
  .else
    invoke AdeBackupDirGet, xdi, addr cPath
    lea xdi, cText
    .if dCrashFailed == 0
      WriteF xdi, "ADE has crashed. Changed files saved: ¦UD\n\nFolder: ¦ST", dCrashSaved, addr cPath
    .else
      WriteF xdi, "ADE has crashed. Changed files saved: ¦UD, not saved: ¦UD\n\nFolder: ¦ST", dCrashSaved, dCrashFailed, addr cPath
    .endif
    invoke MessageBox, 0, addr cText, $OfsCStr("ADE"), MB_OK or MB_ICONWARNING or MB_TOPMOST or MB_SETFOREGROUND
  .endif
  xor eax, eax
  ret
AdeCrashThread endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeCrashBackup
; Purpose:    Write a backup of all changed files after an unhandled exception.
; Arguments:  Arg1: -> EXCEPTION_POINTERS.
; Return:     eax = 0 => the exception report follows.
; Note:       Each file is written by an own thread: it has its own stack (stack overflow) and if it
;             also crashes, only this file is lost. If the thread hangs (e.g. the heap is locked by
;             the crashed thread), the files are written by the crashed thread itself.
;             No window messages are sent, the main thread may be the crashed one.

AdeCrashBackup proc uses xbx xdi xsi pExceptInfo:POINTER
  local hChild:HWND, hThread:HANDLE, dDirect:DWORD, cClass[32]:CHRW

  .if dCrashBusy != FALSE
    invoke GetCurrentThreadId
    .if eax == dCrashThreadID
      invoke ExitThread, 0                              ;Crash while writing: the next file follows
    .endif
    xor eax, eax
    ret
  .endif
  mov dCrashBusy, TRUE
  mov dDirect, FALSE

  lea xsi, $ObjTmpl(Application)
  mov xax, [xsi].$Obj(Application).pBackupDir
  .if xax == NULL || CHR ptr [xax] == 0
    lea xax, szCrashDir
    mov [xsi].$Obj(Application).pBackupDir, xax
  .endif

  mov xbx, [xsi].$Obj(Application).pClientWnd
  .if xbx == NULL || [xsi].$Obj(Application).pIniFile == NULL
    xor eax, eax                                        ;Crash at the start: nothing opened yet
    ret
  .endif
  invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
  .while xax != 0
    mov hChild, xax
    invoke GetClassNameW, hChild, addr cClass, lengthof cClass
    invoke StrCompW, addr cClass, offset szEditorClassName
    .if eax == 0
      invoke GetWindowLongPtr, hChild, GWLP_USERDATA
      mov xdi, xax
      .if xdi != NULL && [xdi].$Obj(Editor).pFullFileName != NULL
        invoke AdeCrashNeeded, xdi
        .if eax != FALSE
          mov dCrashDone, FALSE
          .if dDirect == FALSE
            invoke CreateThread, NULL, 0, offset AdeCrashThread, xdi, CREATE_SUSPENDED, addr dCrashThreadID
            .if xax == 0
              mov dDirect, TRUE
            .else
              mov hThread, xax
              invoke ResumeThread, hThread
              invoke WaitForSingleObject, hThread, CRASH_TIMEOUT
              .if eax != WAIT_OBJECT_0
                invoke TerminateThread, hThread, 0
                mov dDirect, TRUE
              .endif
              invoke CloseHandle, hThread
            .endif
          .endif
          .if dDirect != FALSE && dCrashDone == FALSE
            invoke AdeCrashThread, xdi
          .endif
          .if dCrashDone != FALSE
            inc dCrashSaved
          .else
            inc dCrashFailed
          .endif
        .endif
      .endif
    .endif
    invoke GetWindow, hChild, GW_HWNDNEXT
  .endw

  mov eax, dCrashSaved
  add eax, dCrashFailed
  .if eax != 0
    invoke CreateThread, NULL, 0, offset AdeCrashThread, NULL, 0, addr dCrashThreadID
    .if xax != 0
      mov hThread, xax
      invoke WaitForSingleObject, hThread, INFINITE
      invoke CloseHandle, hThread
    .endif
  .endif
  xor eax, eax
  ret
AdeCrashBackup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeCrashVectored
; Purpose:    Vectored exception handler. An exception inside a callback of Windows (e.g. a window
;             procedure called by CreateWindowEx or SetWindowPos) ends the application with this code,
;             possibly without calling the unhandled exception filter.
; Arguments:  Arg1: -> EXCEPTION_POINTERS.
; Return:     eax = EXCEPTION_CONTINUE_SEARCH.

STATUS_USER_CALLBACK_FATAL    equ   0C000041Dh          ;STATUS_FATAL_USER_CALLBACK_EXCEPTION

AdeCrashVectored proc pExceptInfo:POINTER
  mov xax, pExceptInfo
  mov xax, [xax].EXCEPTION_POINTERS.ExceptionRecord
  .if [xax].EXCEPTION_RECORD.ExceptionCode == STATUS_USER_CALLBACK_FATAL
    invoke AdeCrashBackup, pExceptInfo
  .endif
  xor eax, eax                                          ;EXCEPTION_CONTINUE_SEARCH
  ret
AdeCrashVectored endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeCrashNeeded
; Purpose:    Check if an Editor has changes. A new file counts only if something was typed, the output
;             pane does not count.
; Arguments:  Arg1: -> Editor.
; Return:     eax = TRUE or FALSE.

AdeCrashNeeded proc uses xbx pEditor:POINTER
  mov xbx, pEditor
  mov eax, [xbx].$Obj(Editor).dFlags
  .if !(eax & EDF_DIRTY)
    xor eax, eax
    ret
  .endif
  .if (eax & EDF_NEW_FILE) && !(eax & EDF_BACKUP_PENDING)
    xor eax, eax
    ret
  .endif
  invoke PathFindExtensionW, [xbx].$Obj(Editor).pFullFileName
  invoke StrICompW, xax, $OfsCStrW(".adeout")
  .if eax != 0
    mov eax, TRUE
  .endif
  ret
AdeCrashNeeded endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnTimer
; Purpose:    Event procedure for WM_TIMER message (IDT_BACKUP: automatic backups).
; Arguments:  Arg1: Timer ID.
;             Arg2: -> Callback.
; Return:     eax = Zero if handled.

Method Application.OnTimer, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local hChild:HWND, dNow:DWORD, dInterval:DWORD

  ANNOTATION use:lParam

  SetObject xsi
  .if wParam == IDT_HCFRAMES                            ;High contrast frames (ADE_Contrast.inc)
    invoke AppHighContrastFrames, xsi
    xor eax, eax
    ExitMethod
  .endif
  .if wParam != IDT_BACKUP
    xor eax, eax
    ExitMethod
  .endif
  mov eax, [xsi].dBackupInterval
  .if eax == 0
    xor eax, eax
    ExitMethod
  .endif
  mov ecx, 60*1000
  mul ecx
  mov dInterval, eax                                    ;Milliseconds
  invoke GetTickCount
  .if eax == 0
    inc eax                                             ;0 = "not dirty"
  .endif
  mov dNow, eax

  mov xbx, [xsi].pClientWnd
  invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
  .while xax != 0
    mov hChild, xax
    invoke WspIsStoredEditor, hChild                    ;Editors with a file name
    .if xax != NULL
      mov xdi, xax
      .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_DIRTY
        .if [xdi].$Obj(Editor).dBackupTick == 0
          m2m [xdi].$Obj(Editor).dBackupTick, dNow, eax ;Dirty since now
        .else
          mov eax, dNow
          sub eax, [xdi].$Obj(Editor).dBackupTick       ;Wrap-around safe
          .if eax >= dInterval
            invoke AdeBackupWrite, xsi, xdi
            m2m [xdi].$Obj(Editor).dBackupTick, dNow, eax
          .endif
        .endif
      .else
        mov [xdi].$Obj(Editor).dBackupTick, 0
      .endif
    .endif
    invoke GetWindow, hChild, GW_HWNDNEXT
  .endw
  xor eax, eax
MethodEnd
