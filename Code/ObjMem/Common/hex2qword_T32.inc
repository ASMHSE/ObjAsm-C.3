; ==================================================================================================
; Title:      hex2qword_T32.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  hex2qwordA / hex2qwordW
; Purpose:    Load a string hexadecimal representation of a QWORD.
; Arguments:  Arg1: -> Hexadecimal string with 16 characters.
; Return:     edx::eax = QWORD.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pHex:POINTER
  invoke hex2dword, POINTER ptr [esp + 4]
  push eax                                              ;High DWORD
  mov ecx, [esp + 8]
  add ecx, 8*sizeof(CHR)
  invoke hex2dword, ecx
  pop edx
  ret 4
ProcName endp

OPTION PROC:DEFAULT
