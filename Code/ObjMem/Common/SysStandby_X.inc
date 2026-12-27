; ==================================================================================================
; Title:      SysStandby_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


CStrW wSysStandby_SeShutdownPrivilege, "SeShutdownPrivilege"

; --------------------------------------------------------------------------------------------------
; Procedure:  SysStandby
; Purpose:    Set the system in standby modus.
; Arguments:  None.
; Return:     Nothing.

.code
align ALIGN_CODE
SysStandby proc uses xdi
  invoke GetCurrentProcess
  mov xdi, xax
  invoke SetPrivilegeTokenW, xax, offset wSysStandby_SeShutdownPrivilege, TRUE
  .if xax != FALSE
    invoke SetSystemPowerState, TRUE, TRUE
  .endif
  invoke SetPrivilegeTokenW, xdi, offset wSysStandby_SeShutdownPrivilege, FALSE
  ret
SysStandby endp
