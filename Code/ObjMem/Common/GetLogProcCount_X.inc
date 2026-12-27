; ==================================================================================================
; Title:      GetLogProcCount_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GetLogProcCount
; Purpose:    Return the number of logical CPUs on the current system.
; Arguments:  Arg1: -> DWORD array that receives the affinity mask of each available logical
;                   processor or NULL.
; Return:     eax = Number of logical processors.

.code
align ALIGN_CODE
GetLogProcCount proc uses xbx xdi xsi pMaskTable:POINTER
  local xProcessAffinity:XWORD, xSystemAffinity:XWORD, hCurrentProcessHandle:HANDLE

  invoke GetCurrentProcess
  mov hCurrentProcessHandle, xax
  invoke GetProcessAffinityMask, hCurrentProcessHandle, \
                                 addr xProcessAffinity, addr xSystemAffinity
  .if xax != FALSE
    xor edi, edi
    xor ebx, ebx
    inc edi
    mov xsi, pMaskTable
@@:
    test xdi, xSystemAffinity
    .if !ZERO?
      ;Check if this logical processor is available to this process
      invoke SetProcessAffinityMask, hCurrentProcessHandle, xdi
      .if eax != 0
        .if xsi != NULL
          mov DWORD ptr [xsi + 4*xbx], edi
        .endif
        invoke Sleep, 0                                 ;Give OS time to switch CPU
        inc xbx
      .endif
    .endif
    shl xdi, 1                                          ;Prepare mask for the next logical processor
    jz @F                                               ;Exit if the mask is above the XWORD size
    cmp xdi, xSystemAffinity
    jbe @B
@@:
    ;Set previous process affinity mask
    invoke SetProcessAffinityMask, hCurrentProcessHandle, xProcessAffinity

    mov xax, xbx
  .endif                                                ;Return 0 if GetProcessAffinityMask failed

  ret
GetLogProcCount endp
