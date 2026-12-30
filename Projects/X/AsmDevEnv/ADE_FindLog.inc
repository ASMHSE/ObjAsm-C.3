;                                    ADE - ObjAsm Assembler Development Environment
; ==================================================================================================
; Title:      ADE_FindLog.inc
; Purpose:    Timing log of the Find operation (ADE_FIND_LOG = TRUE): ADE_Find.log next to ADE.exe.
;             One line per Find: time of each step in microseconds since the previous mark,
;             then the total. Temporary diagnostic code.
; ==================================================================================================

ADE_FIND_LOG        equ   FALSE                         ;FALSE: no log code at all

if ADE_FIND_LOG
.const
rFindLog1e6         REAL8     1000000.0
cFindLogCrLf        CHRA      13, 10, 0
.data?
cFindLogPath        CHRA      MAX_PATH dup (?)
cFindLogLine        CHRA      2048 dup (?)
cFindLogItem        CHRA      128 dup (?)
qFindLogFreq        QWORD     ?
qFindLogStart       QWORD     ?
qFindLogLast        QWORD     ?
dFindLogOn          DWORD     ?
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  FindLogUs
; Purpose:    Microseconds between two QueryPerformanceCounter values.
; Arguments:  Arg1: -> Earlier QWORD counter.
;             Arg2: -> Later QWORD counter.
; Return:     eax = Microseconds.

FindLogUs proc pFrom:POINTER, pTo:POINTER
  local dUs:DWORD

  mov xax, pTo
  fild QWORD ptr [xax]
  mov xax, pFrom
  fild QWORD ptr [xax]
  fsubp st(1), st
  fmul rFindLog1e6
  fild qFindLogFreq
  fdivp st(1), st
  fistp dUs
  mov eax, dUs
  ret
FindLogUs endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FindLogBegin
; Purpose:    Start the timing of a Find operation.
; Arguments:  None.
; Return:     Nothing.

FindLogBegin proc
  .if DWORD ptr qFindLogFreq == 0 && DWORD ptr qFindLogFreq[4] == 0
    invoke QueryPerformanceFrequency, addr qFindLogFreq
  .endif
  invoke GetTickCount
  mov dFindLogOn, eax                                   ;Temporarily: tick for the line header
  invoke wsprintfA, addr cFindLogLine, $OfsCStrA("%010u Find:"), dFindLogOn
  invoke QueryPerformanceCounter, addr qFindLogStart
  mov eax, DWORD ptr qFindLogStart
  mov DWORD ptr qFindLogLast, eax
  mov eax, DWORD ptr qFindLogStart[4]
  mov DWORD ptr qFindLogLast[4], eax
  mov dFindLogOn, TRUE
  ret
FindLogBegin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FindLogMark
; Purpose:    Append " Tag=us" (and an optional value) to the current log line.
; Arguments:  Arg1: -> ANSI tag.
;             Arg2: Value or -1 for none.
; Return:     Nothing.

FindLogMark proc pTag:POINTER, dValue:DWORD
  local qNow:QWORD, dUs:DWORD

  .if dFindLogOn != FALSE
    invoke QueryPerformanceCounter, addr qNow
    mov dUs, $32($invoke(FindLogUs, addr qFindLogLast, addr qNow))
    .if dValue == -1
      invoke wsprintfA, addr cFindLogItem, $OfsCStrA(" %s=%u"), pTag, dUs
    .else
      invoke wsprintfA, addr cFindLogItem, $OfsCStrA(" %s=%u[%u]"), pTag, dUs, dValue
    .endif
    invoke lstrlenA, addr cFindLogLine
    .if eax < 2048 - 160
      invoke lstrcatA, addr cFindLogLine, addr cFindLogItem
    .endif
    invoke QueryPerformanceCounter, addr qFindLogLast   ;Exclude the logging time
  .endif
  ret
FindLogMark endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FindLogEnd
; Purpose:    Append the total time and write the line to ADE_Find.log.
; Arguments:  Arg1: Value logged with the total (e.g. scope).
; Return:     Nothing.

FindLogEnd proc uses xbx dValue:DWORD
  local qNow:QWORD, dWritten:DWORD, dUs:DWORD

  .if dFindLogOn != FALSE
    mov dFindLogOn, FALSE
    invoke QueryPerformanceCounter, addr qNow
    mov dUs, $32($invoke(FindLogUs, addr qFindLogStart, addr qNow))
    invoke wsprintfA, addr cFindLogItem, $OfsCStrA(" | total=%u us scope=%u"), dUs, dValue
    invoke lstrcatA, addr cFindLogLine, addr cFindLogItem
    invoke lstrcatA, addr cFindLogLine, addr cFindLogCrLf
    .if cFindLogPath == 0
      invoke GetModuleFileNameA, 0, addr cFindLogPath, MAX_PATH - 16
      lea xbx, cFindLogPath
      xor ecx, ecx                                      ;Position after the last "\"
      xor edx, edx
      .while BYTE ptr [xbx + xdx] != 0
        .if BYTE ptr [xbx + xdx] == 5Ch
          lea ecx, [edx + 1]
        .endif
        inc edx
      .endw
      add xbx, xcx
      invoke lstrcpyA, xbx, $OfsCStrA("ADE_Find.log")
    .endif
    invoke CreateFileA, addr cFindLogPath, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, \
                        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL
    .if xax != INVALID_HANDLE_VALUE
      mov xbx, xax
      invoke lstrlenA, addr cFindLogLine
      mov dWritten, eax
      invoke WriteFile, xbx, addr cFindLogLine, dWritten, addr dWritten, NULL
      invoke CloseHandle, xbx
    .endif
  .endif
  ret
FindLogEnd endp
endif

FindLog macro Tag:req, Value
  if ADE_FIND_LOG
    ifb <Value>
      invoke FindLogMark, $OfsCStrA(Tag), -1
    else
      invoke FindLogMark, $OfsCStrA(Tag), Value
    endif
  endif
endm

FindLogStart macro
  if ADE_FIND_LOG
    invoke FindLogBegin
  endif
endm

FindLogStop macro Value:req
  if ADE_FIND_LOG
    invoke FindLogEnd, Value
  endif
endm
