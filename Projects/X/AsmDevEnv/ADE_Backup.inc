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
; ==================================================================================================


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
