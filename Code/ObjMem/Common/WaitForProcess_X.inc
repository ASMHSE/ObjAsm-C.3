; ==================================================================================================
; Title:      WaitForProcess_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  WaitForProcess
; Purpose:    Synchronisation procedure that waits until a process has finished.
; Arguments:  Arg1: Process ID.
;             Arg2: Timeout value in ms.
; Return:     eax = Wait result (WAIT_ABANDONED, WAIT_OBJECT_0 or WAIT_TIMEOUT) or -1 if failed.

.code
align ALIGN_CODE
WaitForProcess proc uses xdi xsi dProcessID:DWORD, dTimeOut:DWORD
  invoke OpenProcess, SYNCHRONIZE, FALSE, dProcessID
  .if xax == 0
    dec eax                                             ;-1 = failure
  .else
    mov xdi, xax                                        ;Save process HANDLE
    invoke WaitForSingleObject, xdi, dTimeOut
    mov esi, eax
    invoke CloseHandle, xdi
    mov eax, esi                                        ;eax = Wait result
  .endif
  ret
WaitForProcess endp
